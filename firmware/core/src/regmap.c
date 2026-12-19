/* 레지스터 맵 v0.2 (docs/custom_ph_modbus_map.md) 구현.
 * 읽기: 블록 전체 스냅샷을 만든 뒤 요청 범위를 복사 → 32비트 값 일관성 보장.
 * 쓰기: 검증 패스 후 적용 패스 (중간에 실패해도 일부만 적용되는 일 없음). */

#include <math.h>
#include <string.h>

#include "app.h"
#include "fw_version.h"
#include "settings.h"
#include "temp.h"

typedef void (*fill_fn)(app_t *a, uint16_t *r);
typedef bool (*is32_fn)(uint16_t off);
typedef uint8_t (*wr_fn)(app_t *a, uint16_t off, uint32_t v, bool apply);

typedef struct {
    uint16_t base, len;
    fill_fn fill;
    is32_fn is32;
    wr_fn wr;
} blk_t;

/* ---------- 변환 도우미 ---------- */

static uint16_t i16v(float x, float scale)
{
    if (isnan(x)) return 0x7FFF;
    long v = lroundf(x * scale);
    if (v > 32766) v = 32766;
    if (v < -32768) v = -32768;
    return (uint16_t)(int16_t)v;
}

static uint16_t u16v(float x, float scale)
{
    if (isnan(x)) return 0xFFFF;
    long v = lroundf(x * scale);
    if (v > 65534) v = 65534;
    if (v < 0) v = 0;
    return (uint16_t)v;
}

static void put32(uint16_t *r, uint16_t off, uint32_t v)
{
    r[off] = (uint16_t)(v >> 16);
    r[off + 1] = (uint16_t)(v & 0xFFFFu);
}

static void putf(uint16_t *r, uint16_t off, float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    put32(r, off, u);
}

static float round_to(float x, float res) { return roundf(x / res) * res; }

static uint32_t stamp_unix(const app_t *a, uint32_t uptime)
{
    if (!a->time_synced) return 0x80000000u | uptime;
    return a->time_base_unix + (uptime - a->time_base_uptime);
}

static uint32_t or_invalid32(uint32_t v) { return v ? v : 0xFFFFFFFFu; }

/* ---------- BOQU 호환 영역 0x0000– ---------- */

static const uint16_t boqu_baud[4] = {4800, 9600, 19200, 38400};

static void fill_compat(app_t *a, uint16_t *r)
{
    float t = a->pub_temp;
    r[0] = a->pub_temp_valid ? (uint16_t)(t < 0 ? 0 : (t > 127.0f ? 1270 : lroundf(t * 10.0f))) : 0;
    if (a->pub_valid) {
        float ph = a->pub_ph;
        r[1] = (uint16_t)(ph < 0 ? 0 : (ph > 14.0f ? 1400 : lroundf(ph * 100.0f)));
    } else {
        r[1] = 0xFFFF; /* 범위(0–1400) 밖 값으로 무효 표시. 0.00으로 오인하지 않게 */
    }
    int16_t tm = g_i16(a->g, G_TEMP_MANUAL);
    r[2] = (uint16_t)(tm < 0 ? 0 : tm);
    r[3] = i16v(a->pub_mv, 10.0f);
    r[5] = (a->temp_status != TEMP_OK) ? 2 : ((a->alarm_active & (1u << AL_TEMP_OUT_OF_RANGE)) ? 1 : 0);
    r[8] = a->g[G_SLAVE_ADDR];
    r[9] = boqu_baud[a->g[G_BAUD] & 3];
    r[13] = a->compat_cal_reg;
    {
        long z = lroundf(a->p.cal.cur.e0_mv * 100.0f);
        if (z > 7000) z = 7000;
        if (z < -7000) z = -7000;
        r[14] = (uint16_t)(int16_t)z;
    }
    r[15] = (uint16_t)lroundf((a->p.cal.cur.slope_acid + a->p.cal.cur.slope_alk) / 2.0f);
    r[20] = a->p.cal.buffer_set;
    r[25] = (uint16_t)((a->g[G_PARITY] + 1u) % 4u);
    r[31] = a->g[G_FILTER_DEPTH];
    putf(r, 57, a->pub_temp_valid ? round_to(a->pub_temp, 0.1f) : NAN);
    putf(r, 59, a->pub_valid ? round_to(a->pub_ph, 0.01f) : NAN);
    putf(r, 61, a->pub_valid ? round_to(a->pub_mv, 0.1f) : NAN);
}

static bool is32_compat(uint16_t off) { return off == 57 || off == 59 || off == 61; }

static uint8_t wr_compat(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    switch (off) {
    case 8:
        if (v < 1 || v > 247) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            a->g[G_SLAVE_ADDR] = (uint16_t)v;
            a->p.g[G_SLAVE_ADDR] = (uint16_t)v;
            app_request_save(a);
            a->pending_comm = true;
        }
        return 0;
    case 9: {
        int e = (v == 4800) ? 0 : (v == 9600) ? 1 : (v == 19200) ? 2 : -1;
        if (e < 0) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            a->g[G_BAUD] = (uint16_t)e;
            a->p.g[G_BAUD] = (uint16_t)e;
            app_request_save(a);
            a->pending_comm = true;
        }
        return 0;
    }
    case 10:
        if (v != 1996) return MB_EX_ILLEGAL_VALUE;
        if (apply) { /* BOQU "Reset to default": 설정 + 교정값 초기화 (전극 정보는 유지) */
            persist_cal_defaults(&a->p.cal);
            app_factory_settings(a);
        }
        return 0;
    case 11:
        if (v != 1524) return MB_EX_ILLEGAL_VALUE;
        if (apply) a->pending_reboot = true;
        return 0;
    case 13:
        if (v < 1 || v > 3) return MB_EX_ILLEGAL_VALUE;
        if (apply) app_cal_immediate(a, (int)v); /* 즉시 확정. 결과는 레지스터 13 */
        return 0;
    case 14: {
        int16_t z = (int16_t)v;
        if (z < -7000 || z > 7000) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            a->p.cal.prev = a->p.cal.cur;
            a->p.cal.cur.e0_mv = z / 100.0f;
            app_request_save(a);
        }
        return 0;
    }
    case 20:
        if (v > 1) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            a->p.cal.buffer_set = (uint16_t)v;
            app_request_save(a);
        }
        return 0;
    case 25:
        if (v > 3) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            uint16_t par = (uint16_t)((v + 3u) % 4u);
            a->g[G_PARITY] = par;
            a->p.g[G_PARITY] = par;
            app_request_save(a);
            a->pending_comm = true;
        }
        return 0;
    case 31:
        if (v > 99) return MB_EX_ILLEGAL_VALUE;
        if (apply) {
            uint16_t d = (uint16_t)(v < 1 ? 1 : (v > 30 ? 30 : v));
            a->g[G_FILTER_DEPTH] = d;
            a->p.g[G_FILTER_DEPTH] = d;
            app_request_save(a);
        }
        return 0;
    default:
        return MB_EX_ILLEGAL_ADDRESS;
    }
}

/* ---------- A 기기 정보 ---------- */

static void fill_a(app_t *a, uint16_t *r)
{
    r[0x00] = FW_MODEL_ID;
    r[0x01] = FW_MAP_VERSION;
    r[0x02] = FW_HW_VERSION;
    r[0x03] = FW_VERSION;
    r[0x04] = FW_BUILD;
    for (int i = 0; i < 8; i++) {
        r[0x08 + i] = (uint16_t)(((uint8_t)a->device_sn[2 * i] << 8) | (uint8_t)a->device_sn[2 * i + 1]);
    }
    memcpy(&r[0x10], a->p.dev.electrode_sn, sizeof(a->p.dev.electrode_sn));
    put32(r, 0x18, a->p.dev.install_time);
    r[0x1A] = a->p.dev.electrode_type;
    r[0x1B] = a->p.dev.reservoir_volume;
    r[0x1C] = a->p.dev.solution_ground;
}

static bool is32_a(uint16_t off) { return off == 0x18; }

static uint8_t wr_a(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    devinfo_t *d = &a->p.dev;
    if (off >= 0x10 && off <= 0x17) {
        if (apply) d->electrode_sn[off - 0x10] = (uint16_t)v;
    } else if (off == 0x18) {
        if (apply) d->install_time = v;
    } else if (off == 0x1A) {
        if (v > 3) return MB_EX_ILLEGAL_VALUE;
        if (apply) d->electrode_type = (uint16_t)v;
    } else if (off == 0x1B) {
        if (apply) d->reservoir_volume = (uint16_t)v;
    } else if (off == 0x1C) {
        if (v > 2) return MB_EX_ILLEGAL_VALUE;
        if (apply) d->solution_ground = (uint16_t)v;
    } else {
        return MB_EX_ILLEGAL_ADDRESS;
    }
    if (apply) app_request_save(a);
    return 0;
}

/* ---------- B 측정값 ---------- */

static void fill_b(app_t *a, uint16_t *r)
{
    float slope = ph_slope_mv(100.0f, a->temp_used);
    bool full = meas_full(&a->win);
    r[0x00] = a->pub_valid ? i16v(a->pub_ph, 100.0f) : 0x7FFF;
    r[0x01] = a->pub_temp_valid ? i16v(a->pub_temp, 10.0f) : 0x7FFF;
    r[0x02] = i16v(a->pub_mv, 10.0f);
    r[0x03] = app_validity(a);
    r[0x04] = full ? u16v(a->noise_mv / slope, 1000.0f) : 0xFFFF;
    r[0x05] = full ? u16v(a->noise_mv, 100.0f) : 0xFFFF;
    r[0x06] = a->stable ? 1 : 0;
    r[0x07] = full ? i16v(-(a->drift_mv_per_s * 60.0f) / slope, 1000.0f) : 0x7FFF;
    r[0x08] = a->meas_seq;
    r[0x09] = a->meas_seq ? u16v((float)(a->uptime_s - a->pub_uptime), 1.0f) : 0xFFFF;
    r[0x0A] = 0; /* DIAG_ACTIVE: 2단계 */
    r[0x0B] = i16v(a->temp_used, 10.0f);
    put32(r, 0x0C, a->alarm_active);
    stats24_out_t s;
    stats24_get(&a->stats, &s);
    r[0x0E] = s.ph_ok ? i16v(s.ph_avg, 100.0f) : 0x7FFF;
    r[0x0F] = s.ph_ok ? i16v(s.ph_min, 100.0f) : 0x7FFF;
    r[0x10] = s.ph_ok ? i16v(s.ph_max, 100.0f) : 0x7FFF;
    r[0x11] = s.t_ok ? i16v(s.t_min, 10.0f) : 0x7FFF;
    r[0x12] = s.t_ok ? i16v(s.t_max, 10.0f) : 0x7FFF;
}

static bool is32_b(uint16_t off) { return off == 0x0C; }

/* ---------- C 상태 / 알람 ---------- */

static void fill_c(app_t *a, uint16_t *r)
{
    r[0] = app_health(a);
    r[1] = app_action_hint(a);
    put32(r, 2, a->alarm_active);
    put32(r, 4, a->alarm_latched);
    uint32_t first = 0xFFFFFFFFu;
    bool any = false;
    uint32_t oldest = 0;
    for (int i = 0; i < AL_COUNT; i++) {
        if ((a->alarm_active & (1u << i)) && (!any || a->alarm_start[i] < oldest)) {
            oldest = a->alarm_start[i];
            any = true;
        }
    }
    if (any) first = stamp_unix(a, oldest);
    put32(r, 6, first);
}

static bool is32_c(uint16_t off) { return off == 2 || off == 4 || off == 6; }

/* ---------- D 전극 / 전해액 진단 (2·3단계: 모두 무효값) ---------- */

static void fill_d(app_t *a, uint16_t *r)
{
    (void)a;
    memset(r, 0xFF, 0x40 * sizeof(uint16_t));
}

static bool is32_d(uint16_t off)
{
    return off == 0x05 || off == 0x0D || off == 0x10 || off == 0x12 || off == 0x15 || off == 0x17 ||
           off == 0x19;
}

/* ---------- E 교정 / 포터블 비교 ---------- */

static void fill_e(app_t *a, uint16_t *r)
{
    const calib_t *c = &a->p.cal;
    const refcmp_t *f = &a->p.ref;
    r[0x00] = a->cal_state;
    r[0x01] = a->cal_result;
    r[0x02] = i16v(c->cur.e0_mv, 10.0f);
    r[0x03] = u16v(c->cur.slope_acid, 10.0f);
    r[0x04] = u16v(c->cur.slope_alk, 10.0f);
    r[0x05] = c->points_used;
    put32(r, 0x06, or_invalid32(c->cal_time));
    {
        uint32_t now = app_now_unix(a);
        r[0x08] = (c->cal_time && now >= c->cal_time) ? (uint16_t)((now - c->cal_time) / 86400u) : 0xFFFF;
    }
    r[0x09] = c->cal_count;
    r[0x0A] = i16v(c->prev.e0_mv, 10.0f);
    r[0x0B] = u16v(c->prev.slope_acid, 10.0f);
    r[0x0C] = u16v(c->prev.slope_alk, 10.0f);
    r[0x0D] = (uint16_t)c->last_temp_x10;
    r[0x0E] = (uint16_t)c->last_buffer_x100;
    r[0x10] = c->buffer_set;
    r[0x11] = 0;
    r[0x12] = c->buffer_tcomp;
    r[0x20] = f->valid ? (uint16_t)f->ph_last : 0x7FFF;
    r[0x21] = f->valid ? (uint16_t)f->ph_last : 0x7FFF;
    r[0x22] = f->valid ? (uint16_t)f->sensor_at_input : 0x7FFF;
    r[0x23] = f->valid ? (uint16_t)f->diff_last : 0x7FFF;
    put32(r, 0x24, f->valid ? or_invalid32(f->time_last) : 0xFFFFFFFFu);
    r[0x26] = (f->valid && f->count > 1) ? (uint16_t)f->diff_prev : 0x7FFF;
    r[0x27] = f->count;
}

static bool is32_e(uint16_t off) { return off == 0x06 || off == 0x24; }

static uint8_t wr_e(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    calib_t *c = &a->p.cal;
    switch (off) {
    case 0x10:
        if (v > 1) return MB_EX_ILLEGAL_VALUE;
        if (apply) { c->buffer_set = (uint16_t)v; app_request_save(a); }
        return 0;
    case 0x11:
        if (!(v == 1 || v == 2 || v == 3 || v == 10 || v == 20 || v == 30 || v == 99)) return MB_EX_ILLEGAL_VALUE;
        if (v == 30 && !app_unlocked(a)) return MB_EX_ILLEGAL_VALUE;
        if (v == 10 && (!a->p.ref.valid || !a->mv_ok)) return MB_EX_DEVICE_FAILURE;
        if (apply) return (uint8_t)app_cal_start(a, (uint16_t)v);
        return 0;
    case 0x12:
        if (v > 1) return MB_EX_ILLEGAL_VALUE;
        if (apply) { c->buffer_tcomp = (uint16_t)v; app_request_save(a); }
        return 0;
    case 0x20: {
        int16_t ph = (int16_t)v;
        if (ph < 0 || ph > 1400) return MB_EX_ILLEGAL_VALUE;
        if (!a->mv_ok || isnan(a->ph_now)) return MB_EX_DEVICE_FAILURE;
        if (apply) {
            refcmp_t *f = &a->p.ref;
            int16_t sensor = (int16_t)lroundf(a->ph_now * 100.0f);
            if (f->valid) f->diff_prev = f->diff_last;
            f->ph_last = ph;
            f->sensor_at_input = sensor;
            f->diff_last = (int16_t)(sensor - ph);
            f->time_last = app_now_unix(a);
            f->count++;
            f->valid = 1;
            a->ref_alarm_cleared = false;
            app_request_save(a);
        }
        return 0;
    }
    default:
        return MB_EX_ILLEGAL_ADDRESS;
    }
}

/* ---------- F 기기 건강 / 통신 / 시간 ---------- */

static void fill_f(app_t *a, uint16_t *r)
{
    r[0x00] = 0xFFFF; /* 입력 전원: 절연 경계 너머라 측정 안 함 */
    r[0x01] = u16v(a->iso_v, 100.0f);
    r[0x02] = a->board_ok ? i16v(a->board_temp, 10.0f) : 0x7FFF;
    r[0x03] = a->board_ok ? u16v(a->board_rh, 10.0f) : 0xFFFF;
    r[0x04] = u16v(a->board_rh_max, 10.0f);
    r[0x05] = app_selftest(a);
    put32(r, 0x06, a->uptime_s);
    r[0x08] = a->p.reset_count;
    r[0x09] = a->reset_reason;
    r[0x0A] = a->mb.stats.rx_frames;
    r[0x0B] = a->mb.stats.crc_errors;
    r[0x0C] = a->mb.stats.exceptions;
    put32(r, 0x0D, a->p.flash_write_count);
    put32(r, 0x10, a->time_synced ? app_now_unix(a) : 0xFFFFFFFFu);
    put32(r, 0x12, a->time_synced ? a->uptime_s - a->time_base_uptime : 0xFFFFFFFFu);
}

static bool is32_f(uint16_t off) { return off == 0x06 || off == 0x0D || off == 0x10 || off == 0x12; }

static uint8_t wr_f(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    if (off != 0x10) return MB_EX_ILLEGAL_ADDRESS;
    if (apply) {
        a->time_base_unix = v;
        a->time_base_uptime = a->uptime_s;
        a->time_synced = true;
    }
    return 0;
}

/* ---------- G 설정 ---------- */

static void fill_g(app_t *a, uint16_t *r)
{
    memcpy(r, a->g, sizeof(a->g));
    r[G_UNLOCK] = app_unlocked(a) ? (uint16_t)(a->unlock_until - a->uptime_s) : 0;
}

static bool is32_none(uint16_t off) { (void)off; return false; }

static uint8_t wr_g(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    if (off == G_UNLOCK) {
        if (v != G_UNLOCK_KEY && v != 0) return MB_EX_ILLEGAL_VALUE;
        if (apply) a->unlock_until = (v == G_UNLOCK_KEY) ? a->uptime_s + UNLOCK_S : a->uptime_s;
        return 0;
    }
    if (!settings_find((uint8_t)off)) return MB_EX_ILLEGAL_ADDRESS;
    if (!app_unlocked(a)) return MB_EX_ILLEGAL_VALUE;
    if (!settings_valid((uint8_t)off, (uint16_t)v)) return MB_EX_ILLEGAL_VALUE;
    if (apply) {
        a->g[off] = (uint16_t)v;
        if (off == G_SLAVE_ADDR || off == G_BAUD || off == G_PARITY) a->pending_comm = true;
    }
    return 0;
}

/* ---------- H 명령 ---------- */

static void fill_h(app_t *a, uint16_t *r) { r[1] = a->cmd_result; }

static uint8_t wr_h(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    if (off != 0) return MB_EX_ILLEGAL_ADDRESS;
    bool needs_unlock = (v == 2 || v == 3 || v == 7);
    bool implemented = (v == 1 || v == 2 || v == 3 || v == 4 || v == 7 || v == 9);
    if (!implemented) { a->cmd_result = 2; return MB_EX_ILLEGAL_VALUE; }
    if (needs_unlock && !app_unlocked(a)) { a->cmd_result = 1; return MB_EX_ILLEGAL_VALUE; }
    if (!apply) return 0;
    switch (v) {
    case 1: a->pending_reboot = true; break;
    case 2: app_save_settings(a); break;
    case 3: app_factory_settings(a); break;
    case 4: a->alarm_latched = a->alarm_active; break;
    case 7:
        a->p.dev.install_time = a->time_synced ? app_now_unix(a) : 0xFFFFFFFFu;
        a->p.cal.cal_count = 0;
        app_request_save(a);
        break;
    case 9: stats24_reset(&a->stats, a->uptime_s / 3600u); break;
    default: break;
    }
    a->cmd_result = 0;
    return 0;
}

/* ---------- I 이벤트 로그 (2단계, 현재 비어 있음) ---------- */

static void fill_i(app_t *a, uint16_t *r) { r[3] = a->log_index; }

static bool is32_i(uint16_t off) { return off == 0x01 || (off >= 0x10 && off < 0x70 && (off - 0x10) % 6 == 0); }

static uint8_t wr_i(app_t *a, uint16_t off, uint32_t v, bool apply)
{
    if (off != 0x03) return MB_EX_ILLEGAL_ADDRESS;
    if (v > 255) return MB_EX_ILLEGAL_VALUE;
    if (apply) a->log_index = (uint16_t)v;
    return 0;
}

/* ---------- 블록 표 ---------- */

static const blk_t blocks[] = {
    {0x0000, 0x0100, fill_compat, is32_compat, wr_compat},
    {0x0100, 0x0040, fill_a, is32_a, wr_a},
    {0x0200, 0x0020, fill_b, is32_b, NULL},
    {0x0300, 0x0020, fill_c, is32_c, NULL},
    {0x0400, 0x0040, fill_d, is32_d, NULL},
    {0x0500, 0x0040, fill_e, is32_e, wr_e},
    {0x0600, 0x0040, fill_f, is32_f, wr_f},
    {0x0700, 0x0040, fill_g, is32_none, wr_g},
    {0x0800, 0x0010, fill_h, is32_none, wr_h},
    {0x0900, 0x0100, fill_i, is32_i, wr_i},
};

static const blk_t *find_block(const app_t *a, uint16_t addr, uint16_t n)
{
    for (size_t i = 0; i < sizeof(blocks) / sizeof(blocks[0]); i++) {
        const blk_t *b = &blocks[i];
        if (addr >= b->base && (uint32_t)addr + n <= (uint32_t)b->base + b->len) {
            if (b->base == 0x0000 && a->g[G_COMPAT_MODE] != 1) {
                return NULL;
            }
            return b;
        }
    }
    return NULL; /* 블록 밖이거나 블록 경계를 넘음 */
}

static bool splits_u32(const blk_t *b, uint16_t off0, uint16_t n)
{
    uint16_t offn = (uint16_t)(off0 + n - 1);
    if (off0 > 0 && b->is32((uint16_t)(off0 - 1))) return true; /* 하위 워드부터 시작 */
    if (b->is32(offn)) return true;                              /* 상위 워드에서 끝남 */
    return false;
}

static uint16_t snap[0x100];

uint8_t regmap_read(void *ctx, uint16_t addr, uint16_t n, uint16_t *out)
{
    app_t *a = (app_t *)ctx;
    const blk_t *b = find_block(a, addr, n);
    if (!b) return MB_EX_ILLEGAL_ADDRESS;
    uint16_t off0 = (uint16_t)(addr - b->base);
    if (splits_u32(b, off0, n)) return MB_EX_ILLEGAL_ADDRESS;
    memset(snap, 0, sizeof(snap));
    b->fill(a, snap);
    memcpy(out, &snap[off0], n * sizeof(uint16_t));
    return 0;
}

uint8_t regmap_write(void *ctx, uint16_t addr, uint16_t n, const uint16_t *vals)
{
    app_t *a = (app_t *)ctx;
    const blk_t *b = find_block(a, addr, n);
    if (!b) return MB_EX_ILLEGAL_ADDRESS;
    if (!b->wr) return MB_EX_ILLEGAL_ADDRESS;
    uint16_t off0 = (uint16_t)(addr - b->base);
    if (splits_u32(b, off0, n)) return MB_EX_ILLEGAL_ADDRESS;

    for (int pass = 0; pass < 2; pass++) {
        bool apply = (pass == 1);
        for (uint16_t i = 0; i < n;) {
            uint16_t off = (uint16_t)(off0 + i);
            uint8_t code;
            if (b->is32(off)) {
                uint32_t v = ((uint32_t)vals[i] << 16) | vals[i + 1];
                code = b->wr(a, off, v, apply);
                i = (uint16_t)(i + 2);
            } else {
                code = b->wr(a, off, vals[i], apply);
                i++;
            }
            if (code) return code;
        }
    }
    return 0;
}

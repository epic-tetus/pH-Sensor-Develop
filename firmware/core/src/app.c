#include "app.h"

#include <math.h>
#include <string.h>

#include "buffers.h"
#include "hal.h"
#include "settings.h"
#include "temp.h"

/* ---------- 공용 ---------- */

uint32_t app_now_unix(const app_t *a)
{
    if (!a->time_synced) {
        return 0;
    }
    return a->time_base_unix + (a->uptime_s - a->time_base_uptime);
}

void app_request_save(app_t *a)
{
    a->save_pending = true;
    a->save_due_ms = hal_millis() + SAVE_DELAY_MS;
}

bool app_unlocked(const app_t *a) { return (int32_t)(a->unlock_until - a->uptime_s) > 0; }

void app_save_settings(app_t *a)
{
    memcpy(a->p.g, a->g, sizeof(a->g));
    a->p.g[G_UNLOCK] = 0;
    app_request_save(a);
    a->save_due_ms = hal_millis(); /* 즉시 */
}

void app_factory_settings(app_t *a)
{
    settings_defaults(a->g);
    app_save_settings(a);
    a->pending_comm = true;
}

float app_buffer_ph(const app_t *a, int point, float temp_c)
{
    return buffer_value(a->p.cal.buffer_set, point, temp_c, a->p.cal.buffer_tcomp);
}

/* ---------- 초기화 ---------- */

void app_init(app_t *a, const app_init_t *init)
{
    memset(a, 0, sizeof(*a));
    int st = persist_load(&a->p);
    a->config_crc_error = (st == PERSIST_CORRUPT);
    memcpy(a->g, a->p.g, sizeof(a->g));
    a->g[G_UNLOCK] = 0;

    memcpy(a->device_sn, init->device_sn, sizeof(a->device_sn));
    a->reset_reason = init->reset_reason;
    a->p.reset_count++;
    app_request_save(a); /* 재부팅 횟수 기록 (첫 부팅이면 기본값도 저장) */

    a->last_ms = hal_millis();
    a->mv_filt = NAN;
    a->temp_meas = NAN;
    a->temp_status = TEMP_OK;
    a->temp_used = g_i16(a->g, G_TEMP_MANUAL) / 10.0f;
    a->ph_now = NAN;
    a->noise_mv = NAN;
    a->drift_mv_per_s = NAN;
    a->board_temp = a->board_rh = NAN;
    a->iso_v = NAN;
    stats24_reset(&a->stats, 0);

    a->mb.address = (uint8_t)a->g[G_SLAVE_ADDR];
    a->mb.read = regmap_read;
    a->mb.write = regmap_write;
    a->mb.ctx = a;
}

/* ---------- 샘플 입력 ---------- */

static float drift_ph_per_min(const app_t *a)
{
    return -(a->drift_mv_per_s * 60.0f) / ph_slope_mv(100.0f, a->temp_used);
}

void app_on_sample(app_t *a, bool mv_ok, float mv, float r_temp_ohm)
{
    /* 온도 */
    float r0 = (a->g[G_TEMP_SENSOR] == 1) ? 100.0f : 1000.0f;
    a->temp_status = temp_rtd_classify(r_temp_ohm, r0);
    if (a->temp_status == TEMP_OK) {
        a->temp_meas = temp_rtd_to_c(r_temp_ohm, r0) + g_i16(a->g, G_TEMP_OFFSET) / 10.0f;
    } else {
        a->temp_meas = NAN;
    }
    bool use_meas = (a->g[G_TEMP_MODE] == 1) && (a->temp_status == TEMP_OK);
    a->temp_used = use_meas ? a->temp_meas : g_i16(a->g, G_TEMP_MANUAL) / 10.0f;

    /* 전위 */
    a->mv_ok = mv_ok && !a->adc_fault;
    if (a->mv_ok) {
        meas_push(&a->win, mv);
        a->samples_since_reset++;
        a->mv_filt = meas_mean_last(&a->win, a->g[G_FILTER_DEPTH]);
        a->noise_mv = meas_std(&a->win);
        a->drift_mv_per_s = meas_slope_per_sample(&a->win);
        a->ph_now = ph_compute(&a->p.cal.cur, a->mv_filt, a->temp_used);
    }

    float slope = ph_slope_mv(100.0f, a->temp_used);
    a->stable = a->mv_ok && meas_full(&a->win) && fabsf(drift_ph_per_min(a)) <= STABLE_DRIFT_PH_PER_MIN &&
                (a->noise_mv / slope) * 1000.0f <= (float)a->g[G_TH_PH_NOISE];
}

void app_on_board(app_t *a, bool ok, float temp_c, float rh)
{
    a->board_ok = ok;
    if (ok) {
        a->board_temp = temp_c;
        a->board_rh = rh;
        if (rh > a->board_rh_max) {
            a->board_rh_max = rh;
        }
    }
}

void app_on_supply(app_t *a, bool ok, float iso_v)
{
    a->iso_ok = ok;
    a->iso_v = ok ? iso_v : NAN;
}

void app_set_adc_fault(app_t *a, bool fault) { a->adc_fault = fault; }

/* ---------- 교정 ---------- */

static uint16_t boqu_code(uint16_t r)
{
    if (r == 0) return 0x00;
    if (r & CAL_R_TEMP) return 0x80;
    if (r & (CAL_R_MV | CAL_R_DIAG | CAL_R_TIMEOUT)) return 0x40;
    if (r & CAL_R_SLOPE) return 0x20;
    return 0x10;
}

static void cal_finish(app_t *a, uint16_t r)
{
    a->cal_state = r ? CAL_FAIL : CAL_OK;
    a->cal_result = r;
    a->compat_cal_reg = boqu_code(r);
}

static uint16_t cal_capture(app_t *a, int point)
{
    uint16_t r;
    if (!a->mv_ok || a->adc_fault || (a->g[G_TEMP_MODE] == 1 && a->temp_status != TEMP_OK)) {
        r = CAL_R_DIAG;
    } else {
        calib_t *c = &a->p.cal;
        float t = a->temp_used;
        float buf = app_buffer_ph(a, point, t);
        uint16_t session = (point == CAL_PT_MID) ? 0 : c->points_used;
        cal_set_t before = c->cur;
        r = ph_cal_point(&c->cur, point, a->mv_filt, t, buf, session);
        if (r == 0) {
            if (point == CAL_PT_MID || c->points_used == 0) {
                c->prev = before;
            }
            c->points_used = (point == CAL_PT_MID) ? 1u : (uint16_t)(c->points_used | (1u << (point - 1)));
            c->cal_time = app_now_unix(a);
            c->cal_count++;
            c->last_temp_x10 = (int16_t)lroundf(t * 10.0f);
            c->last_buffer_x100 = (int16_t)lroundf(buf * 100.0f);
            app_request_save(a);
        }
    }
    cal_finish(a, r);
    return r;
}

uint16_t app_cal_immediate(app_t *a, int point) { return cal_capture(a, point); }

uint16_t app_cal_start(app_t *a, uint16_t cmd)
{
    calib_t *c = &a->p.cal;
    switch (cmd) {
    case 1:
    case 2:
    case 3:
        a->cal_state = CAL_BUSY;
        a->cal_result = 0;
        a->cal_point = cmd;
        a->cal_start_uptime = a->uptime_s;
        meas_reset(&a->win); /* 안정 판정은 명령 이후 샘플로만 */
        a->samples_since_reset = 0;
        return 0;
    case 10: {
        if (!a->p.ref.valid || !a->mv_ok) {
            return MB_EX_DEVICE_FAILURE;
        }
        cal_set_t before = c->cur;
        uint16_t r = ph_cal_offset_to(&c->cur, a->mv_filt, a->temp_used, a->p.ref.ph_last / 100.0f);
        if (r == 0) {
            c->prev = before;
            c->cal_time = app_now_unix(a);
            c->cal_count++;
            a->ref_alarm_cleared = true;
            app_request_save(a);
        }
        cal_finish(a, r);
        return 0;
    }
    case 20: {
        cal_set_t t = c->cur;
        c->cur = c->prev;
        c->prev = t;
        app_request_save(a);
        cal_finish(a, 0);
        return 0;
    }
    case 30:
        if (!app_unlocked(a)) {
            return MB_EX_ILLEGAL_VALUE;
        }
        {
            uint16_t set = c->buffer_set, tc = c->buffer_tcomp;
            persist_cal_defaults(c);
            c->buffer_set = set;
            c->buffer_tcomp = tc;
        }
        app_request_save(a);
        cal_finish(a, 0);
        return 0;
    case 99:
        if (a->cal_state == CAL_BUSY) {
            a->cal_state = CAL_IDLE;
        }
        return 0;
    default:
        return MB_EX_ILLEGAL_VALUE;
    }
}

static void cal_poll(app_t *a)
{
    if (a->cal_state != CAL_BUSY) {
        return;
    }
    if (a->uptime_s - a->cal_start_uptime >= CAL_TIMEOUT_S) {
        cal_finish(a, CAL_R_TIMEOUT);
        return;
    }
    if (a->stable && a->samples_since_reset >= MEAS_WIN) {
        cal_capture(a, a->cal_point);
    }
}

/* ---------- 주기 처리 ---------- */

static void publish(app_t *a)
{
    a->pub_valid = a->mv_ok && !a->adc_fault && !isnan(a->mv_filt);
    a->pub_mv = a->mv_filt;
    a->pub_ph = a->pub_valid ? ph_compute(&a->p.cal.cur, a->mv_filt, a->temp_used) : NAN;
    a->pub_temp_valid = !isnan(a->temp_meas);
    a->pub_temp = a->temp_meas;
    a->meas_seq++;
    a->pub_uptime = a->uptime_s;
    stats24_add(&a->stats, a->uptime_s / 3600u, a->pub_valid, a->pub_ph, a->pub_temp_valid, a->pub_temp);
}

void app_tick(app_t *a)
{
    uint32_t now = hal_millis();
    a->ms_accum += now - a->last_ms;
    a->last_ms = now;
    bool new_second = false;
    while (a->ms_accum >= 1000u) {
        a->ms_accum -= 1000u;
        a->uptime_s++;
        new_second = true;
    }

    if (new_second) {
        bool have_data = a->samples_since_reset > 0 || a->meas_seq > 0;
        if (have_data && (a->meas_seq == 0 || a->uptime_s - a->pub_uptime >= a->g[G_MEAS_INTERVAL])) {
            publish(a);
        }
        cal_poll(a);
        app_alarms_update(a);
    }

    if (a->save_pending && (int32_t)(now - a->save_due_ms) >= 0) {
        a->save_pending = false;
        if (persist_save(&a->p)) {
            a->config_crc_error = false;
        }
    }
}

/* ---------- Modbus ---------- */

size_t app_handle_frame(app_t *a, const uint8_t *req, size_t len, uint8_t *resp, size_t resp_max)
{
    return mb_process(&a->mb, req, len, resp, resp_max);
}

void app_after_tx(app_t *a)
{
    if (a->pending_comm) {
        a->pending_comm = false;
        a->mb.address = (uint8_t)a->g[G_SLAVE_ADDR];
        hal_uart_config(a->g[G_BAUD], a->g[G_PARITY]);
    }
    if (a->pending_reboot) {
        a->pending_reboot = false;
        if (a->save_pending) {
            a->save_pending = false;
            persist_save(&a->p);
        }
        hal_reboot();
    }
}

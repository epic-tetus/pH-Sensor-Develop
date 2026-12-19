/* 호스트 단위·통합 테스트. BOQU 매뉴얼의 예제 프레임을 그대로 써서 호환 영역을 검증한다. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "buffers.h"
#include "crc.h"
#include "mock_hal.h"
#include "phcalc.h"
#include "settings.h"

static int g_fail, g_pass;

#define CHECK(cond)                                                                \
    do {                                                                           \
        if (cond) {                                                                \
            g_pass++;                                                              \
        } else {                                                                   \
            g_fail++;                                                              \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);               \
        }                                                                          \
    } while (0)

#define CHECK_NEAR(a, b, tol) CHECK(fabs((double)(a) - (double)(b)) <= (tol))

/* ---------- 도우미 ---------- */

static size_t parse_hex(const char *s, uint8_t *out)
{
    size_t n = 0;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        unsigned v;
        sscanf(s, "%2x", &v);
        out[n++] = (uint8_t)v;
        s += 2;
    }
    return n;
}

static void to_hex(const uint8_t *b, size_t n, char *out)
{
    out[0] = 0;
    for (size_t i = 0; i < n; i++) {
        size_t L = strlen(out);
        snprintf(out + L, 600 - L, i ? " %02X" : "%02X", b[i]);
    }
}

/* CRC 포함 프레임 전송 → 응답 HEX 문자열 */
static size_t xfer_raw(app_t *a, const char *hex_with_crc, char *out)
{
    uint8_t req[300], resp[MB_RESP_MAX];
    size_t n = parse_hex(hex_with_crc, req);
    size_t r = app_handle_frame(a, req, n, resp, sizeof(resp));
    to_hex(resp, r, out);
    if (r) app_after_tx(a);
    return r;
}

/* CRC 없는 프레임 → CRC 붙여 전송, 응답 바이트 반환 */
static size_t xfer(app_t *a, const uint8_t *req, size_t n, uint8_t *resp)
{
    uint8_t buf[300];
    memcpy(buf, req, n);
    uint16_t c = crc16_modbus(buf, n);
    buf[n] = (uint8_t)(c & 0xFF);
    buf[n + 1] = (uint8_t)(c >> 8);
    size_t r = app_handle_frame(a, buf, n + 2, resp, MB_RESP_MAX);
    if (r) app_after_tx(a);
    return r;
}

static uint8_t g_addr = 2;

static int read_regs(app_t *a, uint16_t addr, uint16_t n, uint16_t *out)
{
    uint8_t req[6] = {g_addr, 0x03, (uint8_t)(addr >> 8), (uint8_t)addr, (uint8_t)(n >> 8), (uint8_t)n};
    uint8_t resp[MB_RESP_MAX];
    size_t r = xfer(a, req, 6, resp);
    if (r == 5 && (resp[1] & 0x80)) return -(int)resp[2];
    if (r != 5u + 2u * n) return -100;
    for (int i = 0; i < n; i++) out[i] = (uint16_t)((resp[3 + 2 * i] << 8) | resp[4 + 2 * i]);
    return 0;
}

static uint16_t rd(app_t *a, uint16_t addr)
{
    uint16_t v = 0xDEAD;
    read_regs(a, addr, 1, &v);
    return v;
}

static int write_reg(app_t *a, uint16_t addr, uint16_t v)
{
    uint8_t req[6] = {g_addr, 0x06, (uint8_t)(addr >> 8), (uint8_t)addr, (uint8_t)(v >> 8), (uint8_t)v};
    uint8_t resp[MB_RESP_MAX];
    size_t r = xfer(a, req, 6, resp);
    if (r == 5 && (resp[1] & 0x80)) return -(int)resp[2];
    return r == 8 ? 0 : -100;
}

static int write_regs(app_t *a, uint16_t addr, uint16_t n, const uint16_t *v)
{
    uint8_t req[300] = {g_addr, 0x10, (uint8_t)(addr >> 8), (uint8_t)addr, 0, (uint8_t)n, (uint8_t)(2 * n)};
    for (int i = 0; i < n; i++) {
        req[7 + 2 * i] = (uint8_t)(v[i] >> 8);
        req[8 + 2 * i] = (uint8_t)v[i];
    }
    uint8_t resp[MB_RESP_MAX];
    size_t r = xfer(a, req, 7u + 2u * n, resp);
    if (r == 5 && (resp[1] & 0x80)) return -(int)resp[2];
    return r == 8 ? 0 : -100;
}

static float rtd(float t) { return 1000.0f * (1.0f + 3.9083e-3f * t - 5.775e-7f * t * t); }

/* 가상 전극 */
typedef struct {
    float e0, slope, ph, temp, noise_mv, ramp_mv_per_s;
    int open_rtd;
} electrode_t;

static float electrode_mv(const electrode_t *e, int k)
{
    float mv = e->e0 - e->slope / 100.0f * NERNST_MV_PER_K * (e->temp + 273.15f) * (e->ph - 7.0f);
    if (e->noise_mv > 0) mv += ((k % 2) ? 1.0f : -1.0f) * e->noise_mv;
    mv += e->ramp_mv_per_s * (float)k;
    return mv;
}

static void run(app_t *a, const electrode_t *e, int seconds)
{
    for (int k = 0; k < seconds; k++) {
        mock_ms += 1000;
        app_on_sample(a, true, electrode_mv(e, k), e->open_rtd ? NAN : rtd(e->temp));
        app_tick(a);
    }
}

static void idle(app_t *a, int ms)
{
    mock_ms += (uint32_t)ms;
    app_tick(a);
}

static app_t A;

static void fresh(void)
{
    mock_reset();
    app_init_t init = {"PH0000000001TEST", 0};
    app_init(&A, &init);
    g_addr = 2;
}

static void reboot_keep_flash(void)
{
    app_init_t init = {"PH0000000001TEST", 0};
    app_init(&A, &init);
}

static void unlock(app_t *a) { write_reg(a, 0x0700, G_UNLOCK_KEY); }

/* ---------- 테스트 ---------- */

static void test_crc_vectors(void)
{
    puts("[CRC: BOQU 매뉴얼 예제 프레임]");
    const char *frames[] = {
        /* 매뉴얼 11쪽 온도 응답 "02 03 02 00 DF F9 DC"는 CRC 오타 → 올바른 값 BD DC */
        "02 03 00 00 00 01 84 39", "02 03 02 00 DF BD DC", "02 03 00 3B 00 02 B5 F5",
        "02 03 04 40 0E B8 52 4E CD", "02 03 00 14 00 01 C4 3D", "02 03 02 00 01 3D 84",
        "02 06 00 0D 00 01 D9 FA", "02 06 00 0D 00 02 99 FB", "02 06 00 0D 00 03 58 3B",
        "02 03 00 0D 00 01 15 FA", "02 03 02 00 00 FC 44", "02 03 02 00 40 FD B4",
    };
    for (size_t i = 0; i < sizeof(frames) / sizeof(frames[0]); i++) {
        uint8_t b[32];
        size_t n = parse_hex(frames[i], b);
        uint16_t c = crc16_modbus(b, n - 2);
        CHECK(b[n - 2] == (c & 0xFF) && b[n - 1] == (c >> 8));
    }
}

static void test_compat_frames(void)
{
    puts("[BOQU 호환: 매뉴얼 프레임 그대로 응답]");
    char out[600];

    fresh();
    electrode_t e = {0, 100, 7.0f, 22.3f, 0, 0, 0};
    run(&A, &e, 15);
    xfer_raw(&A, "02 03 00 00 00 01 84 39", out);
    CHECK(strcmp(out, "02 03 02 00 DF BD DC") == 0); /* 온도 22.3 ℃ (매뉴얼 예제의 CRC 오타 수정) */

    fresh();
    electrode_t e2 = {0, 100, 2.23f, 25.0f, 0, 0, 0};
    run(&A, &e2, 15);
    xfer_raw(&A, "02 03 00 3B 00 02 B5 F5", out);
    CHECK(strcmp(out, "02 03 04 40 0E B8 52 4E CD") == 0); /* pH float 2.23 */

    CHECK(write_reg(&A, 20, 1) == 0);
    xfer_raw(&A, "02 03 00 14 00 01 C4 3D", out);
    CHECK(strcmp(out, "02 03 02 00 01 3D 84") == 0); /* 표준액 그룹 1 */

    /* Modbus Poll 기본 설정: 0번부터 70개 읽기 */
    uint16_t regs[70];
    CHECK(read_regs(&A, 0, 70, regs) == 0);
    CHECK(regs[8] == 2 && regs[9] == 9600);
}

static void test_compat_calibration(void)
{
    puts("[BOQU 호환 교정: 레지스터 13 즉시 확정]");
    char out[600];
    fresh();
    CHECK(write_reg(&A, 20, 1) == 0); /* 4.00 / 6.86 / 9.18 */
    electrode_t e = {12.0f, 97.0f, 6.86f, 25.0f, 0, 0, 0};

    /* 잘못된 표준액(pH 4)에서 중간점 교정 → 0x40, 매뉴얼 실패 응답 프레임 */
    e.ph = 4.0f;
    run(&A, &e, 20);
    xfer_raw(&A, "02 06 00 0D 00 01 D9 FA", out);
    CHECK(strcmp(out, "02 06 00 0D 00 01 D9 FA") == 0);
    xfer_raw(&A, "02 03 00 0D 00 01 15 FA", out);
    CHECK(strcmp(out, "02 03 02 00 40 FD B4") == 0);

    e.ph = 6.86f;
    run(&A, &e, 20);
    xfer_raw(&A, "02 06 00 0D 00 01 D9 FA", out);
    CHECK(strcmp(out, "02 06 00 0D 00 01 D9 FA") == 0);
    xfer_raw(&A, "02 03 00 0D 00 01 15 FA", out);
    CHECK(strcmp(out, "02 03 02 00 00 FC 44") == 0); /* 성공 */

    e.ph = 4.00f;
    run(&A, &e, 20);
    xfer_raw(&A, "02 06 00 0D 00 02 99 FB", out);
    CHECK(rd(&A, 13) == 0);
    e.ph = 9.18f;
    run(&A, &e, 20);
    xfer_raw(&A, "02 06 00 0D 00 03 58 3B", out);
    CHECK(strcmp(out, "02 06 00 0D 00 03 58 3B") == 0);
    CHECK(rd(&A, 13) == 0);

    CHECK_NEAR(A.p.cal.cur.slope_acid, 97.0, 0.5);
    CHECK_NEAR(A.p.cal.cur.slope_alk, 97.0, 0.5);
    CHECK_NEAR(A.p.cal.cur.e0_mv, 12.0, 0.5);
    CHECK(rd(&A, 15) == 97);
    CHECK(rd(&A, 0x0505) == 7); /* 중간+산성+알칼리 */
    CHECK(rd(&A, 0x0509) == 3);

    for (float ph = 4.5f; ph <= 9.0f; ph += 1.5f) {
        e.ph = ph;
        run(&A, &e, 15);
        CHECK_NEAR((int16_t)rd(&A, 0x0200) / 100.0, ph, 0.02);
    }
}

static void test_buffer_temp_comp(void)
{
    puts("[표준액 온도 보정]");
    CHECK_NEAR(buffer_value(1, 3, 10.0f, 1), 9.33, 0.001);
    CHECK_NEAR(buffer_value(1, 3, 10.0f, 0), 9.18, 0.001);
    CHECK_NEAR(buffer_value(0, 3, 12.5f, 1), 10.15, 0.001);
    CHECK_NEAR(buffer_value(1, 2, 25.0f, 1), 4.00, 0.001); /* 라벨 4.00 */
    CHECK_NEAR(buffer_value(0, 2, 40.0f, 1), 4.03, 0.001);

    /* 10 ℃에서 실제 표준액으로 교정 → 측정이 정확한지 */
    fresh();
    CHECK(write_reg(&A, 0x0510, 1) == 0);
    electrode_t e = {-5.0f, 98.0f, 0, 10.0f, 0, 0, 0};
    float real[3] = {6.92f, 4.00f, 9.33f}; /* 10 ℃에서 6.86 / 4.00 / 9.18 표준액의 실제 pH */
    for (int p = 1; p <= 3; p++) {
        e.ph = real[p - 1];
        run(&A, &e, 20);
        CHECK(write_reg(&A, 13, (uint16_t)p) == 0);
        CHECK(rd(&A, 13) == 0);
    }
    e.ph = 8.50f;
    run(&A, &e, 15);
    CHECK_NEAR((int16_t)rd(&A, 0x0200) / 100.0, 8.50, 0.02);
    CHECK((int16_t)rd(&A, 0x050E) == 933);
    CHECK((int16_t)rd(&A, 0x050D) == 100);
}

static void test_async_calibration(void)
{
    puts("[비동기 교정: CAL_COMMAND]");
    fresh();
    electrode_t e = {3.0f, 99.0f, 7.00f, 25.0f, 0, 0, 0};
    run(&A, &e, 5);
    CHECK(write_reg(&A, 0x0511, 1) == 0);
    CHECK(rd(&A, 0x0500) == CAL_BUSY);
    run(&A, &e, 10);
    CHECK(rd(&A, 0x0500) == CAL_BUSY); /* 창이 아직 안 참 */
    run(&A, &e, 30);
    CHECK(rd(&A, 0x0500) == CAL_OK);
    CHECK_NEAR((int16_t)rd(&A, 0x0502) / 10.0, 3.0, 0.2);

    /* 계속 흐르는 전위 → 300초 뒤 시간 초과 */
    e.ramp_mv_per_s = 0.5f;
    CHECK(write_reg(&A, 0x0511, 2) == 0);
    run(&A, &e, 310);
    CHECK(rd(&A, 0x0500) == CAL_FAIL);
    CHECK(rd(&A, 0x0501) & CAL_R_TIMEOUT);

    /* 취소 */
    CHECK(write_reg(&A, 0x0511, 1) == 0);
    CHECK(write_reg(&A, 0x0511, 99) == 0);
    CHECK(rd(&A, 0x0500) == CAL_IDLE);

    /* 범위 밖 명령 */
    CHECK(write_reg(&A, 0x0511, 5) == -3);
    CHECK(write_reg(&A, 0x0511, 30) == -3); /* 잠금 필요 */
}

static void test_exceptions(void)
{
    puts("[예외 처리 / 주소 규칙]");
    char out[600];
    uint16_t v[4];
    fresh();
    electrode_t e = {0, 100, 7.0f, 25.0f, 0, 0, 0};
    run(&A, &e, 12);

    CHECK(read_regs(&A, 0x01FF, 2, v) == -2);  /* 블록 경계 넘음 */
    CHECK(read_regs(&A, 0x0A00, 1, v) == -2);  /* 블록 밖 */
    CHECK(read_regs(&A, 0x020D, 1, v) == -2);  /* u32 하위 워드만 */
    CHECK(read_regs(&A, 0x020C, 1, v) == -2);  /* u32 상위 워드만 */
    CHECK(read_regs(&A, 0x020C, 2, v) == 0);
    CHECK(read_regs(&A, 0x0213, 1, v) == 0 && v[0] == 0); /* 블록 안 빈 주소 = 0 */
    CHECK(read_regs(&A, 0x0200, 0, v) == -3);
    xfer_raw(&A, "02 05 00 00 FF 00 8C 09", out);                  /* FC05 미지원 */
    CHECK(strncmp(out, "02 85 01", 8) == 0);
    xfer_raw(&A, "02 03 00 00 00 01 84 38", out);                  /* CRC 오류 → 무응답 */
    CHECK(out[0] == 0);
    CHECK(rd(&A, 0x060B) == 1);
    xfer_raw(&A, "05 03 00 00 00 01 85 8E", out);                  /* 다른 주소 → 무응답 */
    CHECK(out[0] == 0);

    /* G블록 잠금 */
    CHECK(write_reg(&A, 0x0707, 10) == -3);
    unlock(&A);
    CHECK(rd(&A, 0x0700) == 60);
    CHECK(write_reg(&A, 0x0707, 10) == 0);
    CHECK(write_reg(&A, 0x0707, 31) == -3); /* 범위 밖 */
    CHECK(write_reg(&A, 0x070D, 1) == -2);  /* 정의 안 된 설정 */
    CHECK(write_reg(&A, 0x0200, 1) == -2);  /* 읽기 전용 블록 */

    /* 호환 끄기 → 0x0000 예외 02 (0을 돌려주지 않음) */
    CHECK(write_reg(&A, 0x070A, 0) == 0);
    CHECK(read_regs(&A, 0x0001, 1, v) == -2);
    CHECK(write_reg(&A, 0x070A, 1) == 0);
    CHECK(read_regs(&A, 0x0001, 1, v) == 0 && v[0] == 700);

    /* 32비트 값을 FC06으로 반쪽만 쓰기 → 예외 */
    CHECK(write_reg(&A, 0x0610, 1) == -2);

    /* H 명령: 미구현(2·3단계) / 잠금 */
    CHECK(write_reg(&A, 0x0800, 5) == -3);
    CHECK(rd(&A, 0x0801) == 2);
    write_reg(&A, 0x0700, 0); /* 다시 잠금 */
    CHECK(write_reg(&A, 0x0800, 2) == -3);
    CHECK(rd(&A, 0x0801) == 1);
}

static void test_evening_query(void)
{
    puts("[게이트웨이 저녁 정기 조회]");
    fresh();
    electrode_t e = {0, 100, 6.20f, 21.0f, 0, 0, 0};
    run(&A, &e, 40);
    uint16_t t[2] = {0x6767, 0x1A00};
    CHECK(write_regs(&A, 0x0610, 2, t) == 0);
    idle(&A, 1000);
    uint16_t b[19], c[8], d[28];
    CHECK(read_regs(&A, 0x0200, 19, b) == 0);
    CHECK(read_regs(&A, 0x0300, 8, c) == 0);
    CHECK(read_regs(&A, 0x0400, 28, d) == 0);
    CHECK((int16_t)b[0] == 620);
    CHECK((int16_t)b[1] == 210);
    CHECK(b[3] == 0 || b[3] == 1);
    CHECK(b[6] == 1);                 /* 안정 */
    CHECK((int16_t)b[0x0E] == 620);   /* 24시간 평균 */
    CHECK(d[0] == 0xFFFF && d[0x10] == 0xFFFF); /* 2단계 값은 무효 */
    CHECK(!(A.alarm_active & (1u << AL_TIME_NOT_SYNCED)));
    CHECK(A.alarm_active & (1u << AL_CAL_OVERDUE)); /* 교정 기록 없음 */
    uint16_t now[2];
    CHECK(read_regs(&A, 0x0610, 2, now) == 0);
    CHECK((((uint32_t)now[0] << 16) | now[1]) == 0x67671A01u);
}

static void test_persistence(void)
{
    puts("[플래시 저장 / 복구]");
    fresh();
    CHECK(!(A.config_crc_error)); /* 빈 플래시 = 첫 부팅, 오류 아님 */
    CHECK(write_reg(&A, 0x0510, 1) == 0);
    idle(&A, 2500);
    reboot_keep_flash();
    CHECK(A.p.cal.buffer_set == 1);
    CHECK(A.p.reset_count == 2);

    /* 저장 안 한 G 변경은 재부팅하면 사라짐, 명령 2로 저장하면 남음 */
    unlock(&A);
    CHECK(write_reg(&A, 0x0706, 30) == 0);
    idle(&A, 2500);
    reboot_keep_flash();
    CHECK(rd(&A, 0x0706) == 10);
    unlock(&A);
    CHECK(write_reg(&A, 0x0706, 30) == 0);
    CHECK(write_reg(&A, 0x0800, 2) == 0);
    idle(&A, 10);
    reboot_keep_flash();
    CHECK(rd(&A, 0x0706) == 30);

    /* 최신 슬롯 손상 → 이전 슬롯으로 복구 */
    idle(&A, 2500); /* 부팅 저장 완료 */
    int newest = (int)(A.p.seq & 1u);
    mock_flash[newest][20] ^= 0x55;
    reboot_keep_flash();
    CHECK(!A.config_crc_error);
    CHECK(A.p.cal.buffer_set == 1);

    /* 두 슬롯 모두 손상 → 기본값 + CONFIG_CRC_ERROR */
    mock_flash[0][24] ^= 0x5A;
    mock_flash[1][25] ^= 0x5A;
    reboot_keep_flash();
    CHECK(A.config_crc_error);
    idle(&A, 1000);
    CHECK(A.alarm_active & (1u << AL_CONFIG_CRC_ERROR));
    CHECK(rd(&A, 0x0300) == 2);
}

static void test_comm_change(void)
{
    puts("[주소·통신속도 변경 (응답 후 적용)]");
    char out[600];
    fresh();
    xfer_raw(&A, "02 06 00 08 00 05 C8 38", out); /* BOQU 레지스터 8 = 5 */
    CHECK(strcmp(out, "02 06 00 08 00 05 C8 38") == 0); /* 응답은 옛 주소 2로 */
    CHECK(A.mb.address == 5);
    CHECK(mock_uart_calls == 1);
    g_addr = 5;
    CHECK(rd(&A, 8) == 5);
    CHECK(write_reg(&A, 9, 19200) == 0);
    CHECK(mock_uart_baud == 2);
    CHECK(write_reg(&A, 9, 38400) == -3);
    idle(&A, 2500);
    reboot_keep_flash();
    CHECK(A.mb.address == 5);
    CHECK(rd(&A, 9) == 19200);

    /* 브로드캐스트 쓰기: 적용되지만 응답 없음 */
    uint8_t req[6] = {0, 0x06, 0x00, 0x14, 0x00, 0x01};
    uint8_t resp[MB_RESP_MAX];
    CHECK(xfer(&A, req, 6, resp) == 0);
    CHECK(rd(&A, 20) == 1);

    /* 재시작 명령 */
    CHECK(write_reg(&A, 11, 1524) == 0);
    CHECK(mock_reboots == 1);
}

static void test_portable_compare(void)
{
    puts("[포터블 비교와 1점 오프셋 보정]");
    fresh();
    uint16_t t[2] = {0x6767, 0x0000};
    write_regs(&A, 0x0610, 2, t);
    electrode_t e = {15.0f, 100.0f, 6.50f, 25.0f, 0, 0, 0}; /* 교정 안 된 오프셋 15 mV */
    run(&A, &e, 40);
    double sensor = (int16_t)rd(&A, 0x0200) / 100.0;
    CHECK(sensor < 6.30);
    CHECK(write_reg(&A, 0x0520, 650) == 0);
    CHECK((int16_t)rd(&A, 0x0523) == (int16_t)lround((sensor - 6.50) * 100));
    run(&A, &e, 2);
    CHECK(A.alarm_active & (1u << AL_REF_DRIFT_HIGH));
    CHECK(write_reg(&A, 0x0511, 10) == 0);
    CHECK(rd(&A, 0x0500) == CAL_OK);
    run(&A, &e, 12);
    CHECK_NEAR((int16_t)rd(&A, 0x0200) / 100.0, 6.50, 0.01);
    CHECK(!(A.alarm_active & (1u << AL_REF_DRIFT_HIGH)));
    CHECK(!(A.alarm_active & (1u << AL_CAL_OVERDUE)));
    CHECK(rd(&A, 0x0527) == 1);

    /* 되돌리기 */
    CHECK(write_reg(&A, 0x0511, 20) == 0);
    CHECK_NEAR(A.p.cal.cur.e0_mv, 0.0, 0.01);
}

static void test_temp_sensor_fault(void)
{
    puts("[온도센서 단선 → 수동 온도로 보상]");
    fresh();
    electrode_t e = {0, 100, 8.0f, 25.0f, 0, 0, 1};
    run(&A, &e, 15);
    CHECK(A.alarm_active & (1u << AL_TEMP_SENSOR_OPEN));
    CHECK(rd(&A, 5) == 2);
    CHECK(rd(&A, 0x0201) == 0x7FFF);
    CHECK((int16_t)rd(&A, 0x020B) == 250);
    CHECK((int16_t)rd(&A, 0x0200) == 800);
    CHECK(rd(&A, 0x0203) == 1);  /* 의심 */
    CHECK(rd(&A, 0x0301) == 6);  /* 배선 점검 */
    /* 자동 온도 모드에서 온도센서가 고장이면 교정 거부 */
    CHECK(write_reg(&A, 13, 1) == 0);
    CHECK(rd(&A, 13) == 0x40);
}

static void test_noise_and_adc(void)
{
    puts("[노이즈·ADC 이상 판정]");
    fresh();
    electrode_t e = {0, 100, 7.0f, 25.0f, 3.0f, 0, 0}; /* ±3 mV 교번 노이즈 ≈ 0.05 pH */
    run(&A, &e, 40);
    CHECK(A.alarm_active & (1u << AL_NOISE_HIGH));
    CHECK(rd(&A, 0x0206) == 0);
    app_set_adc_fault(&A, true);
    run(&A, &e, 12);
    CHECK(rd(&A, 0x0203) == 2);
    CHECK(rd(&A, 0x0200) == 0x7FFF);
    CHECK(rd(&A, 1) == 0xFFFF); /* 호환 영역 pH도 무효 표시 */
}

extern int drv_fail, drv_pass;
void test_drivers(void);

int main(void)
{
    test_drivers();
    test_crc_vectors();
    test_compat_frames();
    test_compat_calibration();
    test_buffer_temp_comp();
    test_async_calibration();
    test_exceptions();
    test_evening_query();
    test_persistence();
    test_comm_change();
    test_portable_compare();
    test_temp_sensor_fault();
    test_noise_and_adc();
    g_pass += drv_pass;
    g_fail += drv_fail;
    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}

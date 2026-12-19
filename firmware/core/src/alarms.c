#include <math.h>
#include <stdlib.h>

#include "app.h"
#include "settings.h"
#include "temp.h"

/* 측정 유효성: 0 유효, 1 의심, 2 무효 (맵 C블록 표) */
static const uint8_t validity_of[AL_COUNT] = {
    2, 0, 1, 1, 2, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 0, 2, 0, 0,
};

#define BIT(n) (1u << (n))

/* 1단계에서 판정하는 알람: 6–17, 19, 20. 나머지(0–5, 18, 21)는 2·3단계 */
void app_alarms_update(app_t *a)
{
    const uint16_t *g = a->g;
    const calib_t *c = &a->p.cal;
    uint32_t act = 0;

    if (c->cur.slope_acid * 10.0f < g[G_TH_SLOPE_MIN] || c->cur.slope_acid * 10.0f > g[G_TH_SLOPE_MAX] ||
        c->cur.slope_alk * 10.0f < g[G_TH_SLOPE_MIN] || c->cur.slope_alk * 10.0f > g[G_TH_SLOPE_MAX]) {
        act |= BIT(AL_SLOPE_OUT);
    }
    if (fabsf(c->cur.e0_mv) * 10.0f > g[G_TH_OFFSET_MAX]) {
        act |= BIT(AL_OFFSET_OUT);
    }
    if (a->time_synced) {
        uint32_t now = app_now_unix(a);
        if (c->cal_time == 0 || (now > c->cal_time && (now - c->cal_time) / 86400u > g[G_TH_CAL_DAYS])) {
            act |= BIT(AL_CAL_OVERDUE);
        }
    }
    if (a->p.ref.valid && !a->ref_alarm_cleared && abs(a->p.ref.diff_last) > g[G_TH_REF_DIFF]) {
        act |= BIT(AL_REF_DRIFT_HIGH);
    }
    if (meas_full(&a->win)) {
        float ph_noise = a->noise_mv / ph_slope_mv(100.0f, a->temp_used);
        if (ph_noise * 1000.0f > g[G_TH_PH_NOISE]) {
            act |= BIT(AL_NOISE_HIGH);
        }
    }
    if (a->stable || !meas_full(&a->win)) {
        a->unstable_since = a->uptime_s;
    } else if (a->uptime_s - a->unstable_since >= (uint32_t)g[G_TH_UNSTABLE_MIN] * 60u) {
        act |= BIT(AL_UNSTABLE);
    }
    if (a->temp_status == TEMP_OPEN) act |= BIT(AL_TEMP_SENSOR_OPEN);
    if (a->temp_status == TEMP_SHORT) act |= BIT(AL_TEMP_SENSOR_SHORT);
    if (!isnan(a->temp_meas) && (a->temp_meas < 0.0f || a->temp_meas > 60.0f)) {
        act |= BIT(AL_TEMP_OUT_OF_RANGE);
    }
    if (a->board_ok && a->board_rh * 10.0f > g[G_TH_BOARD_RH]) {
        act |= BIT(AL_HOUSING_RH_HIGH);
    }
    /* 절연 구조라 입력 전원(9–30 V)은 측정 불가 → 절연측 3.3 V로 판정 */
    if (a->iso_ok && (a->iso_v < 3.0f || a->iso_v > 3.6f)) {
        act |= BIT(AL_SUPPLY_FAULT);
    }
    if (a->adc_fault) act |= BIT(AL_ADC_SELFTEST_FAIL);
    if (a->config_crc_error) act |= BIT(AL_CONFIG_CRC_ERROR);
    if (!a->time_synced) act |= BIT(AL_TIME_NOT_SYNCED);

    uint32_t rising = act & ~a->alarm_active;
    for (int i = 0; i < AL_COUNT; i++) {
        if (rising & BIT(i)) {
            a->alarm_start[i] = a->uptime_s;
        }
    }
    a->alarm_active = act;
    a->alarm_latched |= act;
}

uint16_t app_validity(const app_t *a)
{
    uint16_t v = a->pub_valid ? 0 : 2;
    for (int i = 0; i < AL_COUNT; i++) {
        if ((a->alarm_active & BIT(i)) && validity_of[i] > v) {
            v = validity_of[i];
        }
    }
    return v;
}

uint16_t app_health(const app_t *a)
{
    for (int i = 0; i < AL_COUNT; i++) {
        if ((a->alarm_active & BIT(i)) && validity_of[i] == 2) {
            return 2;
        }
    }
    return (a->alarm_active & ~BIT(AL_TIME_NOT_SYNCED)) ? 1 : 0;
}

uint16_t app_action_hint(const app_t *a)
{
    uint32_t m = a->alarm_active;
    if (m & (BIT(AL_ADC_SELFTEST_FAIL) | BIT(AL_CONFIG_CRC_ERROR) | BIT(AL_HOUSING_RH_HIGH))) return 8;
    if (m & (BIT(AL_SUPPLY_FAULT) | BIT(AL_TEMP_SENSOR_OPEN) | BIT(AL_TEMP_SENSOR_SHORT))) return 6;
    if (m & BIT(AL_NOISE_HIGH)) return 7;
    if (m & BIT(AL_UNSTABLE)) return 3;
    if (m & (BIT(AL_SLOPE_OUT) | BIT(AL_OFFSET_OUT) | BIT(AL_REF_DRIFT_HIGH) | BIT(AL_CAL_OVERDUE))) return 4;
    return 0;
}

uint16_t app_selftest(const app_t *a)
{
    uint16_t s = 0;
    if (a->adc_fault) s |= 0x01;
    if (a->temp_status != TEMP_OK) s |= 0x04;
    if (!a->board_ok) s |= 0x10;
    if (a->config_crc_error) s |= 0x20;
    return s;
}

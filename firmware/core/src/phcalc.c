#include "phcalc.h"

#include <math.h>

void ph_cal_default(cal_set_t *c)
{
    c->e0_mv = 0.0f;
    c->slope_acid = 100.0f;
    c->slope_alk = 100.0f;
}

float ph_slope_mv(float slope_pct, float temp_c)
{
    return slope_pct / 100.0f * NERNST_MV_PER_K * (temp_c + 273.15f);
}

float ph_compute(const cal_set_t *c, float mv, float temp_c)
{
    float d = c->e0_mv - mv; /* 양수 → pH > 7 */
    float pct = (d >= 0.0f) ? c->slope_alk : c->slope_acid;
    return 7.0f + d / ph_slope_mv(pct, temp_c);
}

static uint16_t common_checks(float mv, float temp_c, float buffer_ph)
{
    uint16_t r = 0;
    if (!(temp_c >= CAL_ACCEPT_TEMP_MIN && temp_c <= CAL_ACCEPT_TEMP_MAX)) {
        r |= CAL_R_TEMP;
    }
    float ideal = -ph_slope_mv(100.0f, temp_c) * (buffer_ph - 7.0f);
    if (!(fabsf(mv - ideal) <= CAL_MV_WINDOW)) {
        r |= CAL_R_MV;
    }
    return r;
}

uint16_t ph_cal_point(cal_set_t *c, int point, float mv, float temp_c, float buffer_ph,
                      uint16_t session_points)
{
    uint16_t r = common_checks(mv, temp_c, buffer_ph);
    if (r) {
        return r;
    }
    cal_set_t n = *c;

    if (point == CAL_PT_MID) {
        float pct = (buffer_ph < 7.0f) ? n.slope_acid : n.slope_alk;
        n.e0_mv = mv + ph_slope_mv(pct, temp_c) * (buffer_ph - 7.0f);
        if (!(fabsf(n.e0_mv) <= CAL_ACCEPT_OFFSET_MV)) {
            return CAL_R_OFFSET;
        }
    } else if (point == CAL_PT_ACID || point == CAL_PT_ALK) {
        float dph = buffer_ph - 7.0f;
        if (fabsf(dph) < 1.0f) {
            return CAL_R_MV; /* 표준액이 중간점과 너무 가까움 */
        }
        float s_mv = (n.e0_mv - mv) / dph;
        float pct = s_mv / ph_slope_mv(100.0f, temp_c) * 100.0f;
        if (!(pct >= CAL_ACCEPT_SLOPE_MIN && pct <= CAL_ACCEPT_SLOPE_MAX)) {
            return CAL_R_SLOPE;
        }
        if (point == CAL_PT_ACID) {
            n.slope_acid = pct;
            if (!(session_points & 0x4u)) {
                n.slope_alk = pct; /* 알칼리점을 아직 안 했으면 같은 기울기 사용 */
            }
        } else {
            n.slope_alk = pct;
            if (!(session_points & 0x2u)) {
                n.slope_acid = pct;
            }
        }
    } else {
        return CAL_R_MV;
    }

    *c = n;
    return 0;
}

uint16_t ph_cal_offset_to(cal_set_t *c, float mv, float temp_c, float ref_ph)
{
    float pct = (ref_ph < 7.0f) ? c->slope_acid : c->slope_alk;
    float e0 = mv + ph_slope_mv(pct, temp_c) * (ref_ph - 7.0f);
    if (!(fabsf(e0) <= CAL_ACCEPT_OFFSET_MV)) {
        return CAL_R_OFFSET;
    }
    c->e0_mv = e0;
    return 0;
}

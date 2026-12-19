#ifndef PHCALC_H
#define PHCALC_H

#include <stdint.h>

/* pH 계산과 교정 (Nernst 식, 산성/알칼리 구간 기울기 분리)
 *   E = E0 − S(T)·(pH − 7),  S(T) = slope% / 100 · 0.198421 mV/K · T(K)
 *   E0 = pH 7에서의 전위(오프셋), 25 ℃ 100 % 기울기 = 59.16 mV/pH */

#define NERNST_MV_PER_K 0.198421f

/* 교정 결과 비트 (맵 E블록 CAL_RESULT) */
#define CAL_R_TEMP    0x0001u /* 온도 5–50 ℃ 밖 */
#define CAL_R_MV      0x0002u /* 전위가 해당 표준액 이론값에서 너무 멂 */
#define CAL_R_SLOPE   0x0004u /* 기울기 허용 범위 밖 */
#define CAL_R_OFFSET  0x0008u /* 오프셋 허용 범위 밖 */
#define CAL_R_TIMEOUT 0x0010u /* 안정 판정 시간 초과 */
#define CAL_R_DIAG    0x0020u /* 진단 알람 중 (ADC 이상, 온도센서 이상 등) */

/* 교정 수용 한계 (알람 임계값 G블록과 별개인 고정값) */
#define CAL_ACCEPT_TEMP_MIN   5.0f
#define CAL_ACCEPT_TEMP_MAX   50.0f
#define CAL_ACCEPT_SLOPE_MIN  80.0f   /* % */
#define CAL_ACCEPT_SLOPE_MAX  110.0f  /* % */
#define CAL_ACCEPT_OFFSET_MV  60.0f   /* |E0| 상한 */
#define CAL_MV_WINDOW         100.0f  /* 이론 전위와의 차이 상한 */

typedef struct {
    float e0_mv;      /* pH 7 전위 */
    float slope_acid; /* % */
    float slope_alk;  /* % */
} cal_set_t;

/* 교정점 */
enum { CAL_PT_MID = 1, CAL_PT_ACID = 2, CAL_PT_ALK = 3 };

void ph_cal_default(cal_set_t *c);
float ph_slope_mv(float slope_pct, float temp_c);
float ph_compute(const cal_set_t *c, float mv, float temp_c);

/* 한 점 교정. session_points: 이번 교정 세션에서 이미 끝난 점(bit0 중간, bit1 산성, bit2 알칼리).
 * 성공(반환 0)하면 c를 갱신한다. 실패하면 c는 그대로. */
uint16_t ph_cal_point(cal_set_t *c, int point, float mv, float temp_c, float buffer_ph,
                      uint16_t session_points);

/* 포터블 기준값으로 1점 오프셋 보정 */
uint16_t ph_cal_offset_to(cal_set_t *c, float mv, float temp_c, float ref_ph);

#endif

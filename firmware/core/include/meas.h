#ifndef MEAS_H
#define MEAS_H

#include <stdbool.h>
#include <stdint.h>

/* 1초 간격 샘플 창: 이동평균, 노이즈(표준편차), 드리프트(선형회귀 기울기), 안정 판정 */
#define MEAS_WIN 30

typedef struct {
    float mv[MEAS_WIN];
    uint8_t head;   /* 다음 쓸 위치 */
    uint8_t count;  /* 창 안 샘플 수 (≤ MEAS_WIN) */
} meas_win_t;

void meas_reset(meas_win_t *w);
void meas_push(meas_win_t *w, float mv);
bool meas_full(const meas_win_t *w);
float meas_mean_last(const meas_win_t *w, int n); /* 최근 n개 평균 */
float meas_std(const meas_win_t *w);
float meas_slope_per_sample(const meas_win_t *w); /* mV / 샘플(=초) */

/* 24시간 통계: 업타임 기준 시간 단위 버킷 24개 */
typedef struct {
    float ph_sum, ph_min, ph_max, t_min, t_max;
    uint16_t n_ph, n_t;
} hbucket_t;

typedef struct {
    hbucket_t b[24];
    uint32_t cur_hour;
} stats24_t;

typedef struct {
    bool ph_ok, t_ok;
    float ph_avg, ph_min, ph_max, t_min, t_max;
} stats24_out_t;

void stats24_reset(stats24_t *s, uint32_t hour);
void stats24_add(stats24_t *s, uint32_t hour, bool ph_ok, float ph, bool t_ok, float t);
void stats24_get(const stats24_t *s, stats24_out_t *o);

#endif

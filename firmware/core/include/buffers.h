#ifndef BUFFERS_H
#define BUFFERS_H

#include <stdint.h>

/* 표준액 온도 보정 (맵 E-4).
 * 값 = 공칭값(25 ℃) + [표(T) − 표(25 ℃)]  — 라벨 공칭값이 4.00이든 4.01이든 같은 온도 편차를 적용한다.
 * buffer_set: 0 = 4.01 / 7.00 / 10.01, 1 = 4.00 / 6.86 / 9.18
 * point: 1 중간, 2 산성, 3 알칼리 */
float buffer_nominal(uint16_t buffer_set, int point);
float buffer_value(uint16_t buffer_set, int point, float temp_c, int temp_comp);

#endif

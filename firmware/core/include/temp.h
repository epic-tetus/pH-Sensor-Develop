#ifndef TEMP_H
#define TEMP_H

/* 백금 측온저항(PT100/PT1000) 저항 → 온도. IEC 60751 Callendar–Van Dusen (T ≥ 0 식, 0 ℃ 아래는 근사) */

enum { TEMP_OK = 0, TEMP_OPEN = 1, TEMP_SHORT = 2 };

float temp_rtd_to_c(float r_ohm, float r0);
int temp_rtd_classify(float r_ohm, float r0); /* r_ohm이 NaN이면 OPEN */

#endif

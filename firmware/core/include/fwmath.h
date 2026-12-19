#ifndef FWMATH_H
#define FWMATH_H

#include <math.h>

/* newlib의 sqrtf()는 errno 처리를 double로 해서, FPU 없는 Cortex-M0+에 소프트 double 루틴(~2 KB)을 끌어온다.
 * ARM 빌드에서는 같은 newlib의 float 전용 코어(__ieee754_sqrtf)를 직접 부른다. 호스트는 표준 sqrtf. */
#if defined(__arm__) && defined(__NEWLIB__)
float __ieee754_sqrtf(float x);
static inline float fw_sqrtf(float x) { return __ieee754_sqrtf(x); }
#else
static inline float fw_sqrtf(float x) { return sqrtf(x); }
#endif

#endif

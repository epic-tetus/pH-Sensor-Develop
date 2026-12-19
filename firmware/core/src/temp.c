#include "temp.h"

#include <math.h>

#include "fwmath.h"

#define CVD_A 3.9083e-3f
#define CVD_B (-5.775e-7f)

float temp_rtd_to_c(float r_ohm, float r0)
{
    float x = 1.0f - r_ohm / r0;
    float disc = CVD_A * CVD_A - 4.0f * CVD_B * x;
    if (disc < 0.0f) {
        return NAN;
    }
    return (-CVD_A + fw_sqrtf(disc)) / (2.0f * CVD_B);
}

int temp_rtd_classify(float r_ohm, float r0)
{
    if (!(r_ohm == r_ohm)) { /* NaN */
        return TEMP_OPEN;
    }
    if (r_ohm < 0.70f * r0) { /* 약 −75 ℃ 아래 = 단락 */
        return TEMP_SHORT;
    }
    if (r_ohm > 1.60f * r0) { /* 약 +160 ℃ 위 = 단선 */
        return TEMP_OPEN;
    }
    return TEMP_OK;
}

#include "Swc_ImpactDetect.h"

/*==================================================================================================
 * Swc_ImpactDetect (10 ms Periodic Runnable — Pure C, Zero Hardware Headers)
 *
 * Reads 3-axis acceleration (in milli-g) via RTE and checks whether total acceleration magnitude
 * exceeds the 2.5g crash/harsh-impact threshold.
 *
 * Integer Math Trick:
 *   Instead of computing sqrt(ax^2 + ay^2 + az^2) in floating-point every 10 ms, we compare
 *   squared magnitude against the squared threshold:
 *     (2500 mg)^2 = 6,250,000 mg^2
 *   Normal 1g resting gravity gives (1000 mg)^2 = 1,000,000 mg^2.
 *================================================================================================*/

#define IMPACT_THRESHOLD_MG_SQ  (6250000L)  /* (2.5g = 2500 mg)^2 */

volatile uint32_t g_impactRunCount = 0U;
volatile int16_t  g_liveAccelXMg   = 0;
volatile int16_t  g_liveAccelYMg   = 0;
volatile int16_t  g_liveAccelZMg   = 0;
volatile int32_t  g_liveAccelMagSq = 0;

void Swc_ImpactDetect_Run10ms(void)
{
    int16_t ax = 0;
    int16_t ay = 0;
    int16_t az = 0;

    g_impactRunCount++;

    if (Rte_Call_IoHwAb_ReadAccelMg(&ax, &ay, &az))
    {
        int32_t magSq = ((int32_t)ax * (int32_t)ax) +
                        ((int32_t)ay * (int32_t)ay) +
                        ((int32_t)az * (int32_t)az);

        g_liveAccelXMg   = ax;
        g_liveAccelYMg   = ay;
        g_liveAccelZMg   = az;
        g_liveAccelMagSq = magSq;

        Rte_Write_ImpactDetected(magSq >= IMPACT_THRESHOLD_MG_SQ);
    }
}

#ifndef SWC_IMPACT_DETECT_H
#define SWC_IMPACT_DETECT_H

/*==================================================================================================
 * Swc_ImpactDetect.h (Application Layer — 10 ms Crash / Impact Detector)
 *
 * Pure C SWC (zero hardware headers). Samples 3-axis acceleration (milli-g) via RTE every 10 ms
 * and evaluates squared magnitude (ax^2 + ay^2 + az^2 >= 2500^2) to detect >= 2.5g crash events
 * without requiring floating-point square roots.
 *================================================================================================*/

#include "Rte.h"

void Swc_ImpactDetect_Run10ms(void);

#endif /* SWC_IMPACT_DETECT_H */

#ifndef SWC_HMI_LED_H
#define SWC_HMI_LED_H

/*==================================================================================================
 * Swc_HmiLed.h (Application Layer — 50 ms RGB LED HMI Controller)
 *
 * Pure C SWC (zero hardware headers). Translates the ECU supervisory mode and load demand from
 * RTE into visual RGB PWM patterns: Green (NORMAL), Blue (ECO), Yellow breathing (WARNING), and
 * fast Red flashing (SAFE_STATE).
 *================================================================================================*/

#include "Rte.h"

void Swc_HmiLed_Run50ms(void);

#endif /* SWC_HMI_LED_H */

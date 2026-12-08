#ifndef SWC_THERMAL_MONITOR_H
#define SWC_THERMAL_MONITOR_H

/*==================================================================================================
 * Swc_ThermalMonitor.h (Application Layer — 100 ms Thermal, Load & Plausibility Monitor)
 *
 * Pure C SWC (zero hardware headers). Samples temperature (tenths of degC) and load demand (%)
 * via RTE, checks physical plausibility ([-40.0, +125.0] degC + I2C status), and evaluates
 * thermal/load warnings with hysteresis to prevent mode chatter.
 *================================================================================================*/

#include "Rte.h"

void Swc_ThermalMonitor_Run100ms(void);

#endif /* SWC_THERMAL_MONITOR_H */

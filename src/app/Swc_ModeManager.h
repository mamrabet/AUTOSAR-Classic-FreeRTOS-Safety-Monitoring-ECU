#ifndef SWC_MODE_MANAGER_H
#define SWC_MODE_MANAGER_H

/*==================================================================================================
 * Swc_ModeManager.h (Application Layer — 50 ms ECU Supervisory State Machine)
 *
 * Pure C SWC (zero hardware headers). Arbitrates ECU operating mode by strict safety priority:
 *   SAFE_STATE (latched on impact or sensor fault) > WARNING (thermal/load) > NORMAL / ECO (SW2).
 *================================================================================================*/

#include "Rte.h"

void Swc_ModeManager_Run50ms(void);

#endif /* SWC_MODE_MANAGER_H */

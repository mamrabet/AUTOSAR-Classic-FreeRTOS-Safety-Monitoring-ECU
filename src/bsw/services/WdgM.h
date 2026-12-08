#ifndef WDGM_H
#define WDGM_H

#include <stdint.h>
#include <stdbool.h>

/*==================================================================================================
 * WdgM (BSW Services Layer — AUTOSAR Watchdog Manager & Alive Supervision)
 *
 * Supervises all periodic safety tasks (10 ms, 50 ms, 100 ms) via Alive Supervision checkpoints:
 *   - Each task calls WdgM_CheckpointReached(seId) every cycle.
 *   - WdgM_MainFunction() runs every 100 ms and checks that ALL supervised entities reported in
 *     within their expected alive window before kicking hardware SWT_0 via Wdg_43_Instance0_Service().
 *   - If any task freezes or starves, WdgM stops servicing SWT_0 -> automatic 2.0 s hardware reset.
 *================================================================================================*/

typedef enum
{
    WDGM_SE_TASK_10MS  = 0U,
    WDGM_SE_TASK_50MS  = 1U,
    WDGM_SE_TASK_100MS = 2U,
    WDGM_SE_COUNT      = 3U
} WdgM_SupervisedEntityIdType;

typedef enum
{
    WDGM_GLOBAL_STATUS_OK      = 0U,
    WDGM_GLOBAL_STATUS_FAILED  = 1U,
    WDGM_GLOBAL_STATUS_EXPIRED = 2U
} WdgM_GlobalStatusType;

void WdgM_CaptureBootResetReason(void);
void WdgM_Init(void);
void WdgM_CheckpointReached(WdgM_SupervisedEntityIdType seId);
void WdgM_MainFunction(void);

WdgM_GlobalStatusType WdgM_GetGlobalStatus(void);
uint32_t WdgM_GetKickCount(void);
const char *WdgM_GetResetReasonString(void);

void WdgM_TriggerHangTest(void);
bool WdgM_IsHangTestActive(void);

#endif /* WDGM_H */

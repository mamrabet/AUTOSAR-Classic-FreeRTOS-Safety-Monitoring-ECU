#include "WdgM.h"
#include "Wdg_43_Instance0.h"
#include "Wdg_CfgExt.h"
#include "Mcu.h"
#include "FreeRTOS.h"
#include "task.h"

/*==================================================================================================
 * WdgM (BSW Services Layer — Alive Supervision + SWT_0 Hardware Watchdog Servicing)
 *================================================================================================*/

/* Alive supervision window per 100 ms supervision cycle:
 *   - Task_10ms  : nominal 10 ticks -> valid [5..15]
 *   - Task_50ms  : nominal  2 ticks -> valid [1..4]
 *   - Task_100ms : nominal  1 tick  -> valid [1..3]
 */
static const uint16_t s_minAlive[WDGM_SE_COUNT] = { 5U, 1U, 1U };
static const uint16_t s_maxAlive[WDGM_SE_COUNT] = { 15U, 4U, 3U };

static volatile uint16_t              s_aliveCount[WDGM_SE_COUNT] = { 0U, 0U, 0U };
static volatile WdgM_GlobalStatusType s_globalStatus              = WDGM_GLOBAL_STATUS_OK;
static volatile uint32_t              s_kickCount                 = 0U;
static volatile bool                  s_hangTestActive            = false;
static uint8_t                        s_warmupCycles              = 0U;
static Mcu_ResetType                  s_bootResetReason           = MCU_POWER_ON_RESET;

void WdgM_CaptureBootResetReason(void)
{
    s_bootResetReason = Mcu_GetResetReason();
}

void WdgM_Init(void)
{
    uint8_t i;

    for (i = 0U; i < (uint8_t)WDGM_SE_COUNT; i++)
    {
        s_aliveCount[i] = 0U;
    }

    s_globalStatus   = WDGM_GLOBAL_STATUS_OK;
    s_kickCount      = 0U;
    s_hangTestActive = false;
    s_warmupCycles   = 0U;

    /* Start hardware SWT_0 in WDGIF_FAST_MODE (2.0 s timeout @ 32 kHz SIRC_CLK) */
    Wdg_43_Instance0_Init(&Wdg_Config_0);
}

void WdgM_CheckpointReached(WdgM_SupervisedEntityIdType seId)
{
    if ((uint8_t)seId < (uint8_t)WDGM_SE_COUNT)
    {
        taskENTER_CRITICAL();
        s_aliveCount[seId]++;
        taskEXIT_CRITICAL();
    }
}

void WdgM_MainFunction(void)
{
    uint16_t counts[WDGM_SE_COUNT];
    uint8_t  i;
    bool     allAlive = true;

    taskENTER_CRITICAL();
    for (i = 0U; i < (uint8_t)WDGM_SE_COUNT; i++)
    {
        counts[i]       = s_aliveCount[i];
        s_aliveCount[i] = 0U;
    }
    taskEXIT_CRITICAL();

    /* Allow first 2 supervision cycles (200 ms) for all tasks to finish startup */
    if (s_warmupCycles < 2U)
    {
        s_warmupCycles++;
        Wdg_43_Instance0_Service();
        s_kickCount++;
        return;
    }

    for (i = 0U; i < (uint8_t)WDGM_SE_COUNT; i++)
    {
        if ((counts[i] < s_minAlive[i]) || (counts[i] > s_maxAlive[i]))
        {
            allAlive = false;
        }
    }

    if (allAlive)
    {
        s_globalStatus = WDGM_GLOBAL_STATUS_OK;
        Wdg_43_Instance0_Service();
        s_kickCount++;
    }
    else
    {
        /* Stop servicing SWT_0 -> hardware will reset MCU within 2.0 s */
        s_globalStatus = WDGM_GLOBAL_STATUS_EXPIRED;
    }
}

WdgM_GlobalStatusType WdgM_GetGlobalStatus(void)
{
    return s_globalStatus;
}

uint32_t WdgM_GetKickCount(void)
{
    return s_kickCount;
}

const char *WdgM_GetResetReasonString(void)
{
    switch (s_bootResetReason)
    {
        case MCU_SWT0_RST_RESET:  return "WATCHDOG (SWT0)";
        case MCU_POWER_ON_RESET:  return "POWER_ON";
        case MCU_F_EXR_RESET:     return "EXTERNAL_PIN";
        case MCU_JTAG_RST_RESET:  return "DEBUGGER_JTAG";
        default:                  return "OTHER";
    }
}

void WdgM_TriggerHangTest(void)
{
    s_hangTestActive = true;
}

bool WdgM_IsHangTestActive(void)
{
    return s_hangTestActive;
}

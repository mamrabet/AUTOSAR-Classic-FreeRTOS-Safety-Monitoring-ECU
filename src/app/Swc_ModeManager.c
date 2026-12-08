#include "Swc_ModeManager.h"

/*==================================================================================================
 * Swc_ModeManager (50 ms Periodic Runnable — Pure C, Zero Hardware Headers)
 *
 * Central ECU supervisory state machine:
 *   INIT -> NORMAL <-> ECO (toggled by SW2)
 *             |         |
 *             +----+----+---> WARNING (while ThermalWarning is active)
 *                  |
 *                  +--------> SAFE_STATE (latched immediately on ImpactDetected!)
 *
 * Button Roles:
 *   - SW2 (rising edge): Toggles base driving mode between NORMAL (Green) and ECO (Blue).
 *   - SW3 (rising edge):
 *       * When in SAFE_STATE: Clears the latched fault back to the base mode (Fault Clear).
 *       * When not in SAFE_STATE: Injects a simulated 3.5g crash pulse via IoHwAb so crash
 *         detection and Safe-State latching can be verified end-to-end on boards with U17 DNP.
 *================================================================================================*/

static Ecu_ModeType s_baseDriveMode = ECU_MODE_NORMAL;
static bool         s_faultLatched  = false;
static bool         s_initialized   = false;
static bool         s_prevSw2       = false;
static bool         s_prevSw3       = false;

volatile Ecu_ModeType g_liveSystemMode = ECU_MODE_INIT;

void Swc_ModeManager_Run50ms(void)
{
    bool currSw2 = Rte_Call_IoHwAb_IsButtonPressed(IOHWAB_BTN_SW2);
    bool currSw3 = Rte_Call_IoHwAb_IsButtonPressed(IOHWAB_BTN_SW3);
    Ecu_ModeType effectiveMode;

    if (!s_initialized)
    {
        s_initialized   = true;
        s_baseDriveMode = ECU_MODE_NORMAL;
    }

    /* 1) Highest priority: crash/impact or sensor plausibility fault latches SAFE_STATE */
    if (Rte_Read_ImpactDetected())
    {
        s_faultLatched = true;
        Rte_Call_Dem_ReportEvent(DEM_EVENT_CRASH_IMPACT, true);
    }
    else
    {
        Rte_Call_Dem_ReportEvent(DEM_EVENT_CRASH_IMPACT, false);
    }

    if (Rte_Read_SensorFault())
    {
        s_faultLatched = true;
    }

    /* 1b) Allow UDS CLEAR_DTC command from CLI to clear latched SAFE_STATE */
    if (Rte_Read_FaultClearReq())
    {
        s_faultLatched = false;
        Rte_Write_FaultClearReq(false);
    }

    /* 2) SW2 press edge: toggle NORMAL <-> ECO when not fault-latched */
    if ((!s_prevSw2) && currSw2 && (!s_faultLatched))
    {
        s_baseDriveMode = (s_baseDriveMode == ECU_MODE_NORMAL) ? ECU_MODE_ECO : ECU_MODE_NORMAL;
    }
    s_prevSw2 = currSw2;

    /* 3) SW3 press edge: clear SAFE_STATE if latched, otherwise inject test impact */
    if ((!s_prevSw3) && currSw3)
    {
        if (s_faultLatched)
        {
            s_faultLatched = false;
        }
        else
        {
            Rte_Call_IoHwAb_TriggerSimulatedImpact();
        }
    }
    s_prevSw3 = currSw3;

    /* 4) Resolve effective ECU mode by priority: SAFE_STATE > WARNING > Base Mode */
    if (s_faultLatched)
    {
        effectiveMode = ECU_MODE_SAFE_STATE;
    }
    else if (Rte_Read_ThermalWarning())
    {
        effectiveMode = ECU_MODE_WARNING;
    }
    else
    {
        effectiveMode = s_baseDriveMode;
    }

    g_liveSystemMode = effectiveMode;
    Rte_Write_SystemMode(effectiveMode);
}

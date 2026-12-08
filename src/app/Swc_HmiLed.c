#include "Swc_HmiLed.h"

/*==================================================================================================
 * Swc_HmiLed (50 ms Periodic Runnable — Pure C, Zero Hardware Headers)
 *
 * Maps the current ECU SystemMode to automotive RGB PWM patterns:
 *   - ECU_MODE_NORMAL     : Solid Green  (brightness 15%-100% tracking load demand)
 *   - ECU_MODE_ECO        : Solid Blue   (brightness 15%-100% tracking load demand)
 *   - ECU_MODE_WARNING    : Yellow breathing/pulsing (Red + Green triangle wave, 1.0 s cycle)
 *   - ECU_MODE_SAFE_STATE : Fast Red flashing (100% Red toggling every 150 ms = 3 ticks)
 *================================================================================================*/

static uint8_t s_flashTick    = 0U;
static bool    s_flashOn      = false;
static uint8_t s_breathDuty   = 10U;
static bool    s_breathRising = true;

void Swc_HmiLed_Run50ms(void)
{
    Ecu_ModeType mode    = Rte_Read_SystemMode();
    uint8_t      loadPct = Rte_Read_LoadPercent();
    /* Keep minimum 15% brightness so NORMAL/ECO is always visible even when pot is at 0% */
    uint8_t      steady  = (uint8_t)(15U + (((uint16_t)loadPct * 85U) / 100U));

    switch (mode)
    {
        case ECU_MODE_NORMAL:
            Rte_Call_IoHwAb_SetLedRgb(0U, steady, 0U);
            break;

        case ECU_MODE_ECO:
            Rte_Call_IoHwAb_SetLedRgb(0U, 0U, steady);
            break;

        case ECU_MODE_WARNING:
            /* Smooth triangle-wave breathing (10% <-> 100% in steps of 9% every 50 ms = 1 s cycle) */
            if (s_breathRising)
            {
                s_breathDuty = (uint8_t)(s_breathDuty + 9U);
                if (s_breathDuty >= 100U)
                {
                    s_breathDuty   = 100U;
                    s_breathRising = false;
                }
            }
            else
            {
                if (s_breathDuty <= 19U)
                {
                    s_breathDuty   = 10U;
                    s_breathRising = true;
                }
                else
                {
                    s_breathDuty = (uint8_t)(s_breathDuty - 9U);
                }
            }
            /* Yellow = Red + Green mixed via PWM */
            Rte_Call_IoHwAb_SetLedRgb(s_breathDuty, (uint8_t)(s_breathDuty / 2U), 0U);
            break;

        case ECU_MODE_SAFE_STATE:
            /* Fast Red emergency flash: toggle every 3 x 50 ms = 150 ms */
            s_flashTick++;
            if (s_flashTick >= 3U)
            {
                s_flashTick = 0U;
                s_flashOn   = !s_flashOn;
            }
            Rte_Call_IoHwAb_SetLedRgb(s_flashOn ? 100U : 0U, 0U, 0U);
            break;

        case ECU_MODE_INIT:
        default:
            Rte_Call_IoHwAb_SetLedRgb(0U, 0U, 0U);
            break;
    }
}

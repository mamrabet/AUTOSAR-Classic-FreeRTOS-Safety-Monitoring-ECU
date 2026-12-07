/*
*   Copyright 2020 NXP
*
*   NXP Confidential and Proprietary. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
*
*   This file contains sample code only. It is not part of the production code deliverables.
*/

#ifdef __cplusplus
extern "C" {
#endif


/*==================================================================================================
*   Project              : RTD AUTOSAR 4.9
*   Platform             : CORTEXM
*   Peripheral           : SIUL2
*   Dependencies         : none
*
*   Autosar Version      : 4.9.0
*   Autosar Revision     : ASR_REL_4_9_REV_0000
*   Autosar Conf.Variant :
*   SW Version           : 7.0.1
*   Build Version        : S32K3_RTD_7_0_1_D2602_ASR_REL_4_9_REV_0000_20260206
*
*   Copyright 2020 - 2026 NXP
*
*   NXP Confidential and Proprietary. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
==================================================================================================*/
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "Platform.h"
#include "Gpt.h"

#define PIT0_CLK_HZ 40000000UL
#define LED_BLINK_TICKS (PIT0_CLK_HZ / 2U)
#define BTN_RELEASED STD_LOW
#define BTN_PRESSED STD_HIGH

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/


/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/


/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/
static volatile boolean g_timerTick = FALSE;
/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/


/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/



void TestDelay(uint32 delay);
void TestDelay(uint32 delay)
{
    static volatile uint32 DelayTimer = 0;
    while(DelayTimer < delay)
    {
        DelayTimer++;
    }
    DelayTimer = 0;
}

void Gpt_LedBlinkCallback(void);
void Gpt_LedBlinkCallback(void){
	g_timerTick = TRUE;
}

static void SetLedColor(uint8 color, boolean isOn);
static void SetLedColor(uint8 color, boolean isOn)
{
    /* Turn all 3 channels OFF first so colors never overlap */
    Dio_WriteChannel(DioConf_DioChannel_LED_RED,   STD_LOW);
    Dio_WriteChannel(DioConf_DioChannel_LED_GREEN, STD_LOW);
    Dio_WriteChannel(DioConf_DioChannel_LED_BLUE,  STD_LOW);

    if (isOn == TRUE)
    {
        switch (color)
        {
            case 0U:
                Dio_WriteChannel(DioConf_DioChannel_LED_RED, STD_HIGH);
                break;
            case 1U:
                Dio_WriteChannel(DioConf_DioChannel_LED_GREEN, STD_HIGH);
                break;
            case 2U:
                Dio_WriteChannel(DioConf_DioChannel_LED_BLUE, STD_HIGH);
                break;
            default:
                /* Invalid color index: keep LED off */
                break;
        }
    }
}

/**
* @brief        Main function of the example
* @details      Initialize the used drivers and uses the Dio
*               driver to toggle a LED on a push button
*/
int main(void)
{
    /* Initialize the Mcu driver */
#if (MCU_PRECOMPILE_SUPPORT == STD_ON)
    Mcu_Init(NULL_PTR);
#elif (MCU_PRECOMPILE_SUPPORT == STD_OFF)
    Mcu_Init(&Mcu_Config);
#endif /* (MCU_PRECOMPILE_SUPPORT == STD_ON) */

    /* Initialize the clock tree and apply PLL as system clock */
    Mcu_InitClock(McuClockSettingConfig_0);

    /* Apply a mode configuration */
    Mcu_SetMode(McuModeSettingConf_0);

    /* Initialize all pins using the Port driver */
    Port_Init(NULL_PTR);
    Platform_Init(NULL_PTR);
    Gpt_Init(&Gpt_Config);
    Gpt_EnableNotification(GptConf_GptChannelConfiguration_GptChannelConfiguration_0);
    Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannelConfiguration_0, LED_BLINK_TICKS);

    uint8 activeColor = 0U;          /* 0 = Red, 1 = Green, 2 = Blue */
    boolean ledOn = FALSE;
    Dio_LevelType prevSw2 = BTN_RELEASED;  /* match your UM12406 logic */
    Dio_LevelType prevSw3 = BTN_RELEASED;

    while (1)
    {
		/* 1) Handle hardware timer tick (non-blocking) */
		if (g_timerTick == TRUE)
		{
			g_timerTick = FALSE;
			ledOn = (ledOn == FALSE) ? TRUE : FALSE;
			SetLedColor(activeColor, ledOn);
		}

		/* 2) Edge-detect SW2 press (released -> pressed) */
		Dio_LevelType currSw2 = Dio_ReadChannel(DioConf_DioChannel_BTN_SW2);
		if ((prevSw2 == BTN_RELEASED) && (currSw2 == BTN_PRESSED))
		{
			activeColor = (activeColor + 1U) % 3U;  /* cycle forward */
			SetLedColor(activeColor, ledOn);        /* immediate feedback */
			/* brief debounce pause (e.g., ~20 ms) so contact bounce doesn't double-count */
			TestDelay(200000U);
		}
		prevSw2 = currSw2;

		/* Same pattern for SW3 (e.g., cycle backward: (activeColor + 2U) % 3U) */
		Dio_LevelType currSw3 = Dio_ReadChannel(DioConf_DioChannel_BTN_SW3);
		if ((prevSw3 == BTN_RELEASED) && (currSw3 == BTN_PRESSED))
		{
			activeColor = (activeColor + 1U) % 3U;  /* cycle forward */
			SetLedColor(activeColor, ledOn);        /* immediate feedback */
			/* brief debounce pause (e.g., ~20 ms) so contact bounce doesn't double-count */
			TestDelay(200000U);
		}
	   prevSw3 = currSw3;

    }



    return (0U);
}


#ifdef __cplusplus
}
#endif

/** @} */

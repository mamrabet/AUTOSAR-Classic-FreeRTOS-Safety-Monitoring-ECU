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
/*==================================================================================================
 * main.c — FRDM-A-S32K344 AUTOSAR Classic + FreeRTOS Safety & Monitoring ECU Entry Point
 *
 * Startup Sequence (strictly ordered for S32K344 hardware & safety):
 *   1. Mcu_Init() + WdgM_CaptureBootResetReason()  : Capture MC_RGM reset cause early.
 *   2. Mcu_InitClock() -> Wait PLL -> Distribute   : Bring Cortex-M7 to 160 MHz & AIPS_SLOW to 40 MHz.
 *   3. Mcu_SetMode() + Port_Init() + Platform_Init : Enable peripheral clock gates, pins, and NVIC IRQs.
 *   4. MCAL Driver Init                            : Mcl, Pwm, Adc, I2c, Uart, Mem_43_INFLS.
 *   5. ECUAL / BSW Services / RTE Init             : IoHwAb, AppDem, AppCom (FlexCAN_0), Rte, PerfBench.
 *   6. WdgM_Init()                                 : Arm SWT_0 (2.0 s hardware watchdog) right before RTOS.
 *   7. Os_Tasks_InitAndStart()                     : Launch FreeRTOS scheduler (never returns).
 *================================================================================================*/
#include "Mcu.h"
#include "Port.h"
#include "IoHwAb.h"
#include "Platform.h"
#include "Rte.h"
#include "Os_Tasks.h"
#include "CDD_Mcl.h"
#include "Pwm.h"
#include "Adc.h"
#include "CDD_I2c.h"
#include "CDD_Uart.h"
#include "Mem_43_INFLS.h"
#include "AppDem.h"
#include "AppCom.h"
#include "WdgM.h"
#include "PerfBench.h"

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

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/


/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/
/* Legacy M1 Gpt notification stub retained because Gpt_PBcfg.c references this symbol. */
void Gpt_LedBlinkCallback(void) {}

/**
 * @brief  ECU C entry point: initializes clocks, MCAL, BSW services, RTE, Watchdog, and FreeRTOS.
 */
int main(void)
{
    /* 1. Initialize MCU driver and capture hardware reset reason (POWER_ON vs WATCHDOG SWT0) */
#if (MCU_PRECOMPILE_SUPPORT == STD_ON)
    Mcu_Init(NULL_PTR);
#elif (MCU_PRECOMPILE_SUPPORT == STD_OFF)
    Mcu_Init(&Mcu_Config);
#endif /* (MCU_PRECOMPILE_SUPPORT == STD_ON) */

    WdgM_CaptureBootResetReason();

    /* 2. Configure 160 MHz PLL, wait for lock, and distribute to CPU + peripheral buses */
    Mcu_InitClock(McuClockSettingConfig_0);
    while (MCU_PLL_LOCKED != Mcu_GetPllStatus())
    {
        /* Wait for 160 MHz PLL to lock before switching from 48 MHz FIRC */
    }
    Mcu_DistributePllClock();

    /* 3. Apply power/clock-gate mode, pin muxing, and NVIC interrupt table */
    Mcu_SetMode(McuModeSettingConf);
    Port_Init(NULL_PTR);
    Platform_Init(NULL_PTR);

    /* 4. Initialize NXP RTD MCAL peripheral drivers */
    Mcl_Init(&Mcl_Config);          /* eMIOS_1 CH23 Master Bus (1 kHz PWM timebase) */
    Pwm_Init(&Pwm_Config);          /* RGB LED channels on PTA29 / PTA30 / PTA31 */
    Adc_Init(&Adc_Config);          /* 14-bit SAR ADC0_P7 on PTA9 (potentiometer) */
    I2c_Init(&I2c_Config);          /* LPI2C_1 on PTC6 / PTC7 (temp + accel bus) */
    Uart_Init(NULL_PTR);            /* LPUART_6 on PTA15 / PTA16 (115200 8N1 CLI) */
    Mem_43_INFLS_Init(NULL_PTR);    /* Internal Data Flash Sector 0 (0x10000000) */

    /* 5. Initialize ECU Abstraction, BSW Services, RTE, and Cortex-M7 DWT benchmarking */
    IoHwAb_Init();
    AppDem_Init();                  /* Load persisted DTCs from Data Flash */
    AppCom_Init();                  /* Start FLEXCAN_0 in internal loopback mode */
    Rte_Init();                     /* Create mutex-protected inter-SWC data bus */
    PerfBench_Init();               /* Unlock & start 160 MHz DWT->CYCCNT counter */

    /* 6. Arm SWT_0 hardware watchdog (2.0 s @ 32 kHz SIRC) and launch FreeRTOS scheduler */
    WdgM_Init();
    Os_Tasks_InitAndStart();

    /* Unreachable when FreeRTOS scheduler is running */
    return 0;
}


#ifdef __cplusplus
}
#endif

/** @} */

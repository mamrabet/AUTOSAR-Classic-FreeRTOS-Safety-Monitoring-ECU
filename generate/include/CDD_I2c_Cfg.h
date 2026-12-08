/*==================================================================================================
*   Project              : RTD AUTOSAR 4.9
*   Platform             : CORTEXM
*   Peripheral           : LPI2C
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

/**
*   @file
*
*   @addtogroup I2C_DRIVER_CONFIGURATION I2c Driver Configurations
*   @{
*/

#ifndef CDD_I2C_CFG_H
#define CDD_I2C_CFG_H

#ifdef __cplusplus
extern "C"
{
#endif


/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "CDD_I2c_PBcfg.h"
/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define CDD_I2C_VENDOR_ID_CFG                    43
#define CDD_I2C_MODULE_ID_CFG                    255
#define CDD_I2C_AR_RELEASE_MAJOR_VERSION_CFG     4
#define CDD_I2C_AR_RELEASE_MINOR_VERSION_CFG     9
#define CDD_I2C_AR_RELEASE_REVISION_VERSION_CFG  0
#define CDD_I2C_SW_MAJOR_VERSION_CFG             7
#define CDD_I2C_SW_MINOR_VERSION_CFG             0
#define CDD_I2C_SW_PATCH_VERSION_CFG             1

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/* Check if current file and CDD_I2c_PBcfg.h file are of the same module */
#if (CDD_I2C_MODULE_ID_CFG != CDD_I2C_PBCFG_MODULE_ID)
    #error "CDD_I2c_Cfg.h and CDD_I2c_PBcfg.h have different module ids"
#endif
/* Check if current file and CDD_I2c_PBcfg.h file are of the same vendor */
#if (CDD_I2C_VENDOR_ID_CFG != CDD_I2C_PBCFG_VENDOR_ID)
    #error "CDD_I2c_Cfg.h and CDD_I2c_PBcfg.h have different vendor ids"
#endif
/* Check if current file and CDD_I2c_PBcfg.h file are of the same Autosar version */
#if ((CDD_I2C_AR_RELEASE_MAJOR_VERSION_CFG    != CDD_I2C_PBCFG_AR_RELEASE_MAJOR_VERSION) || \
     (CDD_I2C_AR_RELEASE_MINOR_VERSION_CFG    != CDD_I2C_PBCFG_AR_RELEASE_MINOR_VERSION) || \
     (CDD_I2C_AR_RELEASE_REVISION_VERSION_CFG != CDD_I2C_PBCFG_AR_RELEASE_REVISION_VERSION) \
    )
    #error "AutoSar Version Numbers of CDD_I2c_Cfg.h and CDD_I2c_PBcfg.h are different"
#endif
/* Check if current file and CDD_I2c_PBcfg.h file are of the same Software version */
#if ((CDD_I2C_SW_MAJOR_VERSION_CFG != CDD_I2C_PBCFG_SW_MAJOR_VERSION) || \
     (CDD_I2C_SW_MINOR_VERSION_CFG != CDD_I2C_PBCFG_SW_MINOR_VERSION) || \
     (CDD_I2C_SW_PATCH_VERSION_CFG != CDD_I2C_PBCFG_SW_PATCH_VERSION)    \
    )
    #error "Software Version Numbers of CDD_I2c_Cfg.h and CDD_I2c_PBcfg.h are different"
#endif

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
/**
* @brief   macro contains all PB configuration macros.
*/
#define I2C_CONFIG_EXT \
I2C_CONFIG_PB
/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/


/**
* @brief            Pre-Compile structure from CDD_I2c_Cfg.c file.
*/
#define I2C_CONF_PB \
extern const I2c_ConfigType I2cGlobalConfig

/*==================================================================================================
*                                        ENUMS
==================================================================================================*/

/*==================================================================================================
*                                  STRUCTURES AND OTHERS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/


#ifdef __cplusplus
}
#endif

/** @} */

#endif /* CDD_I2C_CFG_H */


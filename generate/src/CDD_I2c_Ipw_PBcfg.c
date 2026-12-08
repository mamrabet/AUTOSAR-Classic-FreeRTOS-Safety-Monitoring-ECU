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


#ifdef __cplusplus
extern "C"
{
#endif


/*==================================================================================================
*                                          INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Lpi2c_Ip_PBcfg.h"
#include "CDD_I2c_Ipw_PBcfg.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define CDD_I2C_IPW_PBCFG_VENDOR_ID_C                     43
#define CDD_I2C_IPW_PBCFG_AR_RELEASE_MAJOR_VERSION_C      4
#define CDD_I2C_IPW_PBCFG_AR_RELEASE_MINOR_VERSION_C      9
#define CDD_I2C_IPW_PBCFG_AR_RELEASE_REVISION_VERSION_C   0
#define CDD_I2C_IPW_PBCFG_SW_MAJOR_VERSION_C              7
#define CDD_I2C_IPW_PBCFG_SW_MINOR_VERSION_C              0
#define CDD_I2C_IPW_PBCFG_SW_PATCH_VERSION_C              1

/*==================================================================================================
*                                       FILE VERSION CHECKS
==================================================================================================*/
/* Check if current file and Lpi2c_Ip_PBcfg.h header file are of the same vendor */
#if (CDD_I2C_IPW_PBCFG_VENDOR_ID_C != LPI2C_IP_PBCFG_VENDOR_ID)
    #error "CDD_I2c_Ipw_PBcfg.c and Lpi2c_Ip_PBcfg.h have different vendor ids"
#endif
/* Check if current file and Lpi2c_Ip_PBcfg.h header file are of the same Autosar version */
#if ((CDD_I2C_IPW_PBCFG_AR_RELEASE_MAJOR_VERSION_C    != LPI2C_IP_PBCFG_AR_RELEASE_MAJOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_AR_RELEASE_MINOR_VERSION_C    != LPI2C_IP_PBCFG_AR_RELEASE_MINOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_AR_RELEASE_REVISION_VERSION_C != LPI2C_IP_PBCFG_AR_RELEASE_REVISION_VERSION))
    #error "AutoSar Version Numbers of CDD_I2c_Ipw_PBcfg.c and Lpi2c_Ip_PBcfg.h are different"
#endif
/* Check if current file and Lpi2c_Ip_PBcfg.h header file are of the same Software version */
#if ((CDD_I2C_IPW_PBCFG_SW_MAJOR_VERSION_C != LPI2C_IP_PBCFG_SW_MAJOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_SW_MINOR_VERSION_C != LPI2C_IP_PBCFG_SW_MINOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_SW_PATCH_VERSION_C != LPI2C_IP_PBCFG_SW_PATCH_VERSION))
    #error "Software Version Numbers of CDD_I2c_Ipw_PBcfg.c and Lpi2c_Ip_PBcfg.h are different"
#endif

/* Check if current file and CDD_I2c_Ipw_PBcfg.h header file are of the same vendor */
#if (CDD_I2C_IPW_PBCFG_VENDOR_ID_C != CDD_I2C_IPW_PBCFG_VENDOR_ID)
    #error "CDD_I2c_Ipw_PBcfg.c and CDD_I2c_Ipw_PBcfg.h have different vendor ids"
#endif
/* Check if current file and CDD_I2c_Ipw_PBcfg.h header file are of the same Autosar version */
#if ((CDD_I2C_IPW_PBCFG_AR_RELEASE_MAJOR_VERSION_C    != CDD_I2C_IPW_PBCFG_AR_RELEASE_MAJOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_AR_RELEASE_MINOR_VERSION_C    != CDD_I2C_IPW_PBCFG_AR_RELEASE_MINOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_AR_RELEASE_REVISION_VERSION_C != CDD_I2C_IPW_PBCFG_AR_RELEASE_REVISION_VERSION))
    #error "AutoSar Version Numbers of CDD_I2c_Ipw_PBcfg.c and CDD_I2c_Ipw_PBcfg.h are different"
#endif
/* Check if current file and CDD_I2c_Ipw_PBcfg.h header file are of the same Software version */
#if ((CDD_I2C_IPW_PBCFG_SW_MAJOR_VERSION_C != CDD_I2C_IPW_PBCFG_SW_MAJOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_SW_MINOR_VERSION_C != CDD_I2C_IPW_PBCFG_SW_MINOR_VERSION) || \
     (CDD_I2C_IPW_PBCFG_SW_PATCH_VERSION_C != CDD_I2C_IPW_PBCFG_SW_PATCH_VERSION))
    #error "Software Version Numbers of CDD_I2c_Ipw_PBcfg.c and CDD_I2c_Ipw_PBcfg.h are different"
#endif
/*==================================================================================================
*                           LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                          LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                         LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                         LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                        GLOBAL CONSTANTS
==================================================================================================*/
#define I2C_START_SEC_CONFIG_DATA_UNSPECIFIED
#include "I2c_MemMap.h"

/* Config structure for channel LPI2C_1 */
const Lpi2c_Ipw_HwChannelConfigType I2c_Ipw_ChannelConfig0 =
{
    &I2c_Lpi2cMaster_HwChannel1_Channel0,
    NULL_PTR
};



#define I2C_STOP_SEC_CONFIG_DATA_UNSPECIFIED
#include "I2c_MemMap.h"

/*==================================================================================================
*                                        GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                    LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
*                                         LOCAL FUNCTIONS
==================================================================================================*/

/*==================================================================================================
*                                        GLOBAL FUNCTIONS
==================================================================================================*/


#ifdef __cplusplus
}
#endif

/** @} */



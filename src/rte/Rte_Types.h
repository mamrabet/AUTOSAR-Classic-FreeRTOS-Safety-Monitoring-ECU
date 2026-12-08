#ifndef RTE_TYPES_H
#define RTE_TYPES_H

/*==================================================================================================
 * Rte_Types.h (RTE Layer — Shared Application & BSW Data Types)
 *
 * Pure standard C types only (<stdint.h>, <stdbool.h>). Zero hardware or vendor headers so that
 * Application SWCs remain 100% portable and decoupled from the S32K344 silicon.
 *================================================================================================*/

#include <stdint.h>
#include <stdbool.h>

/** @brief Supervisory ECU operating modes (ordered from startup to highest-priority fault). */
typedef enum
{
    ECU_MODE_INIT       = 0U,
    ECU_MODE_NORMAL     = 1U,
    ECU_MODE_ECO        = 2U,
    ECU_MODE_WARNING    = 3U,
    ECU_MODE_SAFE_STATE = 4U
} Ecu_ModeType;

/** @brief Discrete RGB LED colors for basic indicator calls. */
typedef enum
{
    LED_COLOR_RED   = 0U,
    LED_COLOR_GREEN = 1U,
    LED_COLOR_BLUE  = 2U
} Led_ColorType;

/** @brief Logical push-button identifiers abstracted from physical GPIO pins. */
typedef enum
{
    IOHWAB_BTN_SW2 = 0U,   /* Toggles base drive mode: NORMAL <-> ECO */
    IOHWAB_BTN_SW3 = 1U    /* Clears SAFE_STATE when latched, or injects test crash pulse */
} IoHwAb_ButtonIdType;

/** @brief Diagnostic Event IDs tracked by AppDem and persisted to Data Flash. */
typedef enum
{
    DEM_EVENT_THERMAL_WARN = 0U,   /* DTC 0x0101: Thermal / Load overload */
    DEM_EVENT_CRASH_IMPACT = 1U,   /* DTC 0x0201: Crash impact >= 2.5g */
    DEM_EVENT_SENSOR_FAULT = 2U,   /* DTC 0x0301: Sensor plausibility / I2C fault */
    DEM_EVENT_COUNT        = 3U
} AppDem_EventIdType;

#endif /* RTE_TYPES_H */

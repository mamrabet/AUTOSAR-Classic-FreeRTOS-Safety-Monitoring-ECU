#include "Swc_ThermalMonitor.h"

/*==================================================================================================
 * Swc_ThermalMonitor (100 ms Periodic Runnable — Pure C, Zero Hardware Headers)
 *
 * Samples the onboard P3T1750DP temperature sensor (in tenths of degC) and rotary potentiometer
 * load demand (0-100%) via RTE, then evaluates thermal/load warning with hysteresis.
 *
 * Why Hysteresis?
 *   Without hysteresis, noise around a single threshold (e.g., 34.0 vs 33.9 degC) causes the
 *   ECU state and warning LED to chatter rapidly. Using separate enter/exit thresholds guarantees
 *   clean, stable transitions:
 *     - Enter WARNING when Temp >= 34.0 degC (340 deci-C) OR Load >= 80%
 *     - Exit  WARNING only when Temp <= 32.5 degC (325 deci-C) AND Load <= 70%
 *================================================================================================*/

#define TEMP_WARN_ENTER_DECIC      (340)   /* 34.0 degC (warm U18 with finger to trigger!) */
#define TEMP_WARN_EXIT_DECIC       (325)   /* 32.5 degC */
#define TEMP_PLAUSIBLE_MIN_DECIC   (-400)  /* -40.0 degC physical lower bound */
#define TEMP_PLAUSIBLE_MAX_DECIC   (1250)  /* +125.0 degC physical upper bound */
#define LOAD_WARN_ENTER_PCT        (80U)   /* 80% potentiometer load */
#define LOAD_WARN_EXIT_PCT         (70U)   /* 70% potentiometer load */

volatile uint32_t g_thermalRunCount = 0U;
volatile int16_t  g_liveTempDeciC   = 0;
volatile uint8_t  g_liveLoadPct     = 0U;

static bool s_isWarningActive = false;

void Swc_ThermalMonitor_Run100ms(void)
{
    uint8_t loadPct     = Rte_Call_IoHwAb_ReadLoadPercent();
    int16_t tempDeciC   = Rte_Read_TempDeciC();
    int16_t sampleDeciC = 0;
    bool    sensorFault = false;

    g_thermalRunCount++;
    g_liveLoadPct = loadPct;
    Rte_Write_LoadPercent(loadPct);

    /* Sensor plausibility check: I2C read must succeed AND stay within [-40.0, +125.0] degC */
    if (Rte_Call_IoHwAb_ReadTempDeciC(&sampleDeciC) &&
        (sampleDeciC >= TEMP_PLAUSIBLE_MIN_DECIC) &&
        (sampleDeciC <= TEMP_PLAUSIBLE_MAX_DECIC))
    {
        tempDeciC       = sampleDeciC;
        g_liveTempDeciC = tempDeciC;
        Rte_Write_TempDeciC(tempDeciC);
    }
    else
    {
        sensorFault = true;
    }

    Rte_Write_SensorFault(sensorFault);
    Rte_Call_Dem_ReportEvent(DEM_EVENT_SENSOR_FAULT, sensorFault);

    if (!s_isWarningActive)
    {
        if ((tempDeciC >= TEMP_WARN_ENTER_DECIC) || (loadPct >= LOAD_WARN_ENTER_PCT))
        {
            s_isWarningActive = true;
        }
    }
    else
    {
        if ((tempDeciC <= TEMP_WARN_EXIT_DECIC) && (loadPct <= LOAD_WARN_EXIT_PCT))
        {
            s_isWarningActive = false;
        }
    }

    Rte_Write_ThermalWarning(s_isWarningActive);
    Rte_Call_Dem_ReportEvent(DEM_EVENT_THERMAL_WARN, s_isWarningActive);
}

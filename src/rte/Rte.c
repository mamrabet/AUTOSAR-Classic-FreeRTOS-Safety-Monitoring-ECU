#include "Rte.h"
#include "IoHwAb.h"
#include "AppDem.h"
#include "FreeRTOS.h"
#include "semphr.h"

/*==================================================================================================
 * Runtime Environment (RTE)
 *
 * Provides thread-safe data exchange between periodic FreeRTOS tasks (10 ms, 50 ms, 100 ms)
 * using a mutex, and routes hardware I/O requests to IoHwAb so Application SWCs remain 100%
 * hardware-independent.
 *================================================================================================*/

static SemaphoreHandle_t s_rteMutex      = NULL;
static Ecu_ModeType      s_systemMode    = ECU_MODE_INIT;
static Led_ColorType     s_ledColor      = LED_COLOR_GREEN;
static uint8_t           s_loadPercent   = 0U;
static int16_t           s_tempDeciC     = 250;
static bool              s_thermalWarn   = false;
static bool              s_impactDetect  = false;
static bool              s_faultClearReq = false;
static bool              s_sensorFault   = false;

void Rte_Init(void)
{
    s_rteMutex = xSemaphoreCreateMutex();
}

void Rte_Write_SystemMode(Ecu_ModeType mode)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_systemMode = mode;
        xSemaphoreGive(s_rteMutex);
    }
}

Ecu_ModeType Rte_Read_SystemMode(void)
{
    Ecu_ModeType val = ECU_MODE_INIT;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_systemMode;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_LedColor(Led_ColorType color)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_ledColor = color;
        xSemaphoreGive(s_rteMutex);
    }
}

Led_ColorType Rte_Read_LedColor(void)
{
    Led_ColorType val = LED_COLOR_GREEN;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_ledColor;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_LoadPercent(uint8_t loadPct)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_loadPercent = loadPct;
        xSemaphoreGive(s_rteMutex);
    }
}

uint8_t Rte_Read_LoadPercent(void)
{
    uint8_t val = 0U;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_loadPercent;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_TempDeciC(int16_t tempDeciC)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_tempDeciC = tempDeciC;
        xSemaphoreGive(s_rteMutex);
    }
}

int16_t Rte_Read_TempDeciC(void)
{
    int16_t val = 0;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_tempDeciC;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_ThermalWarning(bool isWarning)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_thermalWarn = isWarning;
        xSemaphoreGive(s_rteMutex);
    }
}

bool Rte_Read_ThermalWarning(void)
{
    bool val = false;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_thermalWarn;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_ImpactDetected(bool isImpact)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_impactDetect = isImpact;
        xSemaphoreGive(s_rteMutex);
    }
}

bool Rte_Read_ImpactDetected(void)
{
    bool val = false;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_impactDetect;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_FaultClearReq(bool clearReq)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_faultClearReq = clearReq;
        xSemaphoreGive(s_rteMutex);
    }
}

bool Rte_Read_FaultClearReq(void)
{
    bool val = false;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_faultClearReq;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Write_SensorFault(bool isFault)
{
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        s_sensorFault = isFault;
        xSemaphoreGive(s_rteMutex);
    }
}

bool Rte_Read_SensorFault(void)
{
    bool val = false;
    if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE)
    {
        val = s_sensorFault;
        xSemaphoreGive(s_rteMutex);
    }
    return val;
}

void Rte_Call_Dem_ReportEvent(AppDem_EventIdType eventId, bool failed)
{
    AppDem_ReportEvent(eventId, failed);
}

void Rte_Call_IoHwAb_SetLed(Led_ColorType color, bool isOn)
{
    IoHwAb_SetLed(color, isOn);
}

void Rte_Call_IoHwAb_SetLedRgb(uint8_t redPct, uint8_t greenPct, uint8_t bluePct)
{
    IoHwAb_SetLedRgb(redPct, greenPct, bluePct);
}

bool Rte_Call_IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId)
{
    return IoHwAb_IsButtonPressed(btnId);
}

uint8_t Rte_Call_IoHwAb_ReadLoadPercent(void)
{
    return IoHwAb_ReadLoadPercent();
}

bool Rte_Call_IoHwAb_ReadTempDeciC(int16_t *outDeciC)
{
    return IoHwAb_ReadTempDeciC(outDeciC);
}

bool Rte_Call_IoHwAb_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg)
{
    return IoHwAb_ReadAccelMg(axMg, ayMg, azMg);
}

void Rte_Call_IoHwAb_TriggerSimulatedImpact(void)
{
    IoHwAb_TriggerSimulatedImpact();
}

void Rte_Call_IoHwAb_TriggerSimulatedSensorFault(void)
{
    IoHwAb_TriggerSimulatedSensorFault();
}

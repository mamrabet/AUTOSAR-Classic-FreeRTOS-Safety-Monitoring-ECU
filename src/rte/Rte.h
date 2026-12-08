#ifndef RTE_H
#define RTE_H

/*==================================================================================================
 * Rte.h (Runtime Environment — Thread-Safe Inter-SWC & BSW Communication Bus)
 *
 * All Application SWCs (src/app/) communicate ONLY through these Rte_* APIs:
 *   - Rte_Write_* / Rte_Read_* : Mutex-protected Sender-Receiver signals across FreeRTOS tasks.
 *   - Rte_Call_*               : Client-Server calls routed to IoHwAb (ECUAL) or AppDem (BSW).
 *================================================================================================*/

#include "Rte_Types.h"

/** @brief Creates the internal FreeRTOS mutex protecting all RTE shared signals. */
void Rte_Init(void);

/* --- Inter-SWC Sender-Receiver Interfaces (mutex-protected) --- */
void         Rte_Write_SystemMode(Ecu_ModeType mode);
Ecu_ModeType Rte_Read_SystemMode(void);

void          Rte_Write_LedColor(Led_ColorType color);
Led_ColorType Rte_Read_LedColor(void);

void    Rte_Write_LoadPercent(uint8_t loadPct);
uint8_t Rte_Read_LoadPercent(void);

void    Rte_Write_TempDeciC(int16_t tempDeciC);
int16_t Rte_Read_TempDeciC(void);

void Rte_Write_ThermalWarning(bool isWarning);
bool Rte_Read_ThermalWarning(void);

void Rte_Write_ImpactDetected(bool isImpact);
bool Rte_Read_ImpactDetected(void);

void Rte_Write_FaultClearReq(bool clearReq);
bool Rte_Read_FaultClearReq(void);

void Rte_Write_SensorFault(bool isFault);
bool Rte_Read_SensorFault(void);

/* --- Client-Server Calls to BSW Services (AppDem) & ECU Abstraction Layer (IoHwAb) --- */
void    Rte_Call_Dem_ReportEvent(AppDem_EventIdType eventId, bool failed);
void    Rte_Call_IoHwAb_SetLed(Led_ColorType color, bool isOn);
void    Rte_Call_IoHwAb_SetLedRgb(uint8_t redPct, uint8_t greenPct, uint8_t bluePct);
bool    Rte_Call_IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId);
uint8_t Rte_Call_IoHwAb_ReadLoadPercent(void);
bool    Rte_Call_IoHwAb_ReadTempDeciC(int16_t *outDeciC);
bool    Rte_Call_IoHwAb_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg);
void    Rte_Call_IoHwAb_TriggerSimulatedImpact(void);
void    Rte_Call_IoHwAb_TriggerSimulatedSensorFault(void);

#endif /* RTE_H */

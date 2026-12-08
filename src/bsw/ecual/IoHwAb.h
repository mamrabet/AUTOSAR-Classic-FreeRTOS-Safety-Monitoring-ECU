#ifndef IOHWAB_H
#define IOHWAB_H

#include "Rte_Types.h"

void IoHwAb_Init(void);
void IoHwAb_SetLed(Led_ColorType color, bool isOn);
void IoHwAb_SetLedRgb(uint8_t redPct, uint8_t greenPct, uint8_t bluePct);
bool IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId);
uint8_t IoHwAb_ReadLoadPercent(void);
bool IoHwAb_ReadTempDeciC(int16_t *outDeciC);
bool IoHwAb_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg);
void IoHwAb_TriggerSimulatedImpact(void);
void IoHwAb_TriggerSimulatedSensorFault(void);

#endif /* IOHWAB_H */

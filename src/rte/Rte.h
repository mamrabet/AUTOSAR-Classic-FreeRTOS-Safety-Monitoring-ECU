#ifndef RTE_H
#define RTE_H

#include "Rte_Types.h"

void Rte_Init(void);


void Rte_Write_SystemMode(Ecu_ModeType mode);
Ecu_ModeType Rte_Read_SystemMode(void);
void Rte_Write_LedColor(Led_ColorType color);
Led_ColorType Rte_Read_LedColor(void);
void Rte_Call_IoHwAb_SetLed(Led_ColorType color, bool isOn);
bool Rte_Call_IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId);

#endif /* RTE_H */

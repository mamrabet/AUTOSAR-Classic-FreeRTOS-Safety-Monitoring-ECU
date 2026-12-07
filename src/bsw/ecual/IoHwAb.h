#ifndef IOHWAB_H
#define IOHWAB_H

#include "Rte_Types.h"

void IoHwAb_Init(void);
void IoHwAb_SetLed(Led_ColorType color, bool isOn);
bool IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId);

#endif /* IOHWAB_H */

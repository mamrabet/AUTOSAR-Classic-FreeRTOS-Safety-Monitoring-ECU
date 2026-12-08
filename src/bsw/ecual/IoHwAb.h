#ifndef IOHWAB_H
#define IOHWAB_H

/*==================================================================================================
 * IoHwAb.h (BSW ECU Abstraction Layer — Hardware-Independent I/O Interface)
 *
 * Abstracts all FRDM-A-S32K344 onboard peripherals behind clean physical units (%, tenths of degC,
 * milli-g, logical buttons) and serializes shared LPI2C_1 access with a FreeRTOS mutex:
 *   - RGB LED (eMIOS_1 CH12/13/14 1 kHz PWM)
 *   - Push Buttons SW2 (PTB19) & SW3 (PTB26)
 *   - Potentiometer (ADC0_P7, 14-bit SAR -> 0..100%)
 *   - Temperature Sensor P3T1750DP (LPI2C_1 @ 0x48) & Accelerometer FXLS8964AF (LPI2C_1 @ 0x18)
 *================================================================================================*/

#include "Rte_Types.h"

void    IoHwAb_Init(void);
void    IoHwAb_SetLed(Led_ColorType color, bool isOn);
void    IoHwAb_SetLedRgb(uint8_t redPct, uint8_t greenPct, uint8_t bluePct);
bool    IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId);
uint8_t IoHwAb_ReadLoadPercent(void);
bool    IoHwAb_ReadTempDeciC(int16_t *outDeciC);
bool    IoHwAb_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg);
void    IoHwAb_TriggerSimulatedImpact(void);
void    IoHwAb_TriggerSimulatedSensorFault(void);

#endif /* IOHWAB_H */

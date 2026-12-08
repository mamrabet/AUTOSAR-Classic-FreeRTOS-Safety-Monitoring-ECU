#ifndef APP_COM_H
#define APP_COM_H

#include <stdint.h>
#include <stdbool.h>

/*==================================================================================================
 * AppCom (BSW Services Layer — FlexCAN Internal Loopback & ECU Status Frame Packing)
 *
 * CAN Frame Format (Standard 11-bit ID 0x120, DLC = 8):
 *   Byte 0   : ECU Mode (0=INIT, 1=NORMAL, 2=ECO, 3=WARNING, 4=SAFE_STATE)
 *   Byte 1-2 : Temperature in deci-degC (int16 big-endian, e.g. 305 -> 30.5 C)
 *   Byte 3   : Load percentage (0..100)
 *   Byte 4   : Status flags (bit0 = ThermalWarning, bit1 = ImpactDetected)
 *   Byte 5   : Rolling alive counter (0..255)
 *   Byte 6   : Sync signature (0xA5)
 *   Byte 7   : XOR checksum of Bytes 0..6
 *================================================================================================*/

#define APP_COM_STATUS_CAN_ID   (0x120U)
#define APP_COM_STATUS_DLC      (8U)

typedef struct
{
    bool     writeOk;
    bool     txConfirmed;
    bool     rxReceived;
    bool     dataMatch;
    uint32_t txId;
    uint32_t rxId;
    uint8_t  rxDlc;
    uint8_t  txData[APP_COM_STATUS_DLC];
    uint8_t  rxData[APP_COM_STATUS_DLC];
    uint8_t  pollLoops;
} AppCom_LoopbackResultType;

void AppCom_Init(void);
bool AppCom_RunLoopbackTest(AppCom_LoopbackResultType *res);

#endif /* APP_COM_H */

#include "AppCom.h"
#include "Can_43_FLEXCAN.h"
#include "SchM_Can_43_FLEXCAN.h"
#include "CanIf_Can.h"
#include "Rte.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

/*==================================================================================================
 * AppCom (BSW Services Layer — FlexCAN_0 Internal Loopback + CanIf Callbacks)
 *================================================================================================*/

#define APP_COM_MAX_POLL_LOOPS   (60U)

static volatile bool     s_txConfirmed = false;
static volatile bool     s_rxReceived  = false;
static volatile uint32_t s_rxId        = 0U;
static volatile uint8_t  s_rxDlc       = 0U;
static uint8_t           s_rxData[APP_COM_STATUS_DLC];
static uint8_t           s_rollingCounter = 0U;
static volatile Can_ControllerStateType s_ctrlMode = CAN_CS_UNINIT;

/*--------------------------------------------------------------------------------------------------
 * AUTOSAR CanIf Callbacks (invoked by Can_43_FLEXCAN_MainFunction_Read / _Write / SetControllerMode)
 *------------------------------------------------------------------------------------------------*/

void CanIf_RxIndication(const Can_HwType * Mailbox, const PduInfoType * PduInfoPtr)
{
    uint8_t copyLen;
    uint8_t i;

    if ((Mailbox == NULL_PTR) || (PduInfoPtr == NULL_PTR) || (PduInfoPtr->SduDataPtr == NULL_PTR))
    {
        return;
    }

    s_rxId  = (uint32_t)Mailbox->CanId;
    s_rxDlc = (uint8_t)PduInfoPtr->SduLength;

    copyLen = (s_rxDlc <= APP_COM_STATUS_DLC) ? s_rxDlc : APP_COM_STATUS_DLC;
    for (i = 0U; i < copyLen; i++)
    {
        s_rxData[i] = PduInfoPtr->SduDataPtr[i];
    }
    s_rxReceived = true;
}

void CanIf_TxConfirmation(PduIdType CanTxPduId)
{
    (void)CanTxPduId;
    s_txConfirmed = true;
}

void CanIf_ControllerModeIndication(uint8 ControllerId, Can_ControllerStateType ControllerMode)
{
    (void)ControllerId;
    s_ctrlMode = ControllerMode;
}

void CanIf_ControllerBusOff(uint8 ControllerId)
{
    (void)ControllerId;
}

Std_ReturnType CanIf_TriggerTransmit(PduIdType TxPduId, PduInfoType * PduInfoPtr)
{
    (void)TxPduId;
    (void)PduInfoPtr;
    return (Std_ReturnType)E_NOT_OK;
}

void CanIf_ControllerErrorStatePassive(uint8 ControllerId, uint16 RxErrorCounter, uint16 TxErrorCounter)
{
    (void)ControllerId;
    (void)RxErrorCounter;
    (void)TxErrorCounter;
}

void CanIf_ErrorNotification(uint8 ControllerId, Can_ErrorType ErrorId)
{
    (void)ControllerId;
    (void)ErrorId;
}

/*--------------------------------------------------------------------------------------------------
 * AppCom Public API
 *------------------------------------------------------------------------------------------------*/

void AppCom_Init(void)
{
    Can_43_FLEXCAN_Init(&Can_43_FLEXCAN_Config);
    (void)Can_43_FLEXCAN_SetControllerMode(
        Can_43_FLEXCANConf_CanController_CanController_0,
        CAN_CS_STARTED);
}

bool AppCom_RunLoopbackTest(AppCom_LoopbackResultType *res)
{
    Can_PduType pdu;
    uint8_t     txBuf[APP_COM_STATUS_DLC];
    uint8_t     xorSum = 0U;
    uint8_t     i;
    uint8_t     loop;

    Ecu_ModeType mode      = Rte_Read_SystemMode();
    int16_t      tempDeciC = Rte_Read_TempDeciC();
    uint8_t      loadPct   = Rte_Read_LoadPercent();
    bool         tWarn     = Rte_Read_ThermalWarning();
    bool         impact    = Rte_Read_ImpactDetected();

    if (res == NULL)
    {
        return false;
    }

    (void)memset(res, 0, sizeof(*res));

    /* Pack 8-byte ECU status frame (ID 0x120) */
    txBuf[0] = (uint8_t)mode;
    txBuf[1] = (uint8_t)(((uint16_t)tempDeciC >> 8U) & 0xFFU);
    txBuf[2] = (uint8_t)((uint16_t)tempDeciC & 0xFFU);
    txBuf[3] = loadPct;
    txBuf[4] = (uint8_t)((tWarn ? 0x01U : 0x00U) | (impact ? 0x02U : 0x00U));
    txBuf[5] = s_rollingCounter++;
    txBuf[6] = 0xA5U;
    for (i = 0U; i < 7U; i++)
    {
        xorSum ^= txBuf[i];
    }
    txBuf[7] = xorSum;

    (void)memcpy(res->txData, txBuf, APP_COM_STATUS_DLC);
    res->txId = APP_COM_STATUS_CAN_ID;

    /* Reset reception flags before transmitting */
    s_txConfirmed = false;
    s_rxReceived  = false;
    s_rxId        = 0U;
    s_rxDlc       = 0U;
    (void)memset(s_rxData, 0, sizeof(s_rxData));

    pdu.swPduHandle = (PduIdType)0U;
    pdu.length      = APP_COM_STATUS_DLC;
    pdu.id          = (Can_IdType)APP_COM_STATUS_CAN_ID;
    pdu.sdu         = txBuf;

    if (Can_43_FLEXCAN_Write(Can_43_FLEXCANConf_CanHardwareObject_CanHardwareObject_1, &pdu) == (Std_ReturnType)E_OK)
    {
        res->writeOk = true;
    }
    else
    {
        return false;
    }

    /* Poll TX confirmation and RX indication (1 ms ticks, covers both 20 kbps and 500 kbps) */
    for (loop = 1U; loop <= APP_COM_MAX_POLL_LOOPS; loop++)
    {
        Can_43_FLEXCAN_MainFunction_Write();
        Can_43_FLEXCAN_MainFunction_Read();

        if (s_txConfirmed && s_rxReceived)
        {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(1U));
    }

    res->txConfirmed = s_txConfirmed;
    res->rxReceived  = s_rxReceived;
    res->rxId        = s_rxId;
    res->rxDlc       = s_rxDlc;
    res->pollLoops   = loop;
    (void)memcpy(res->rxData, s_rxData, APP_COM_STATUS_DLC);

    if (res->txConfirmed && res->rxReceived &&
        (res->rxId == res->txId) &&
        (res->rxDlc == APP_COM_STATUS_DLC) &&
        (memcmp(res->txData, res->rxData, APP_COM_STATUS_DLC) == 0))
    {
        res->dataMatch = true;
        return true;
    }

    return false;
}

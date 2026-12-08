#ifndef CANIF_CAN_H
#define CANIF_CAN_H

/*==================================================================================================
 * CanIf_Can.h (BSW ECUAL — AUTOSAR 4.9 Callback Interface from Can_43_FLEXCAN to CanIf/AppCom)
 *================================================================================================*/

#include "Can_GeneralTypes.h"
#include "ComStackTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CANIF_CAN_AR_RELEASE_MAJOR_VERSION     4
#define CANIF_CAN_AR_RELEASE_MINOR_VERSION     9

void CanIf_RxIndication(const Can_HwType * Mailbox, const PduInfoType * PduInfoPtr);
void CanIf_TxConfirmation(PduIdType CanTxPduId);
void CanIf_ControllerModeIndication(uint8 ControllerId, Can_ControllerStateType ControllerMode);
void CanIf_ControllerBusOff(uint8 ControllerId);
Std_ReturnType CanIf_TriggerTransmit(PduIdType TxPduId, PduInfoType * PduInfoPtr);
void CanIf_ControllerErrorStatePassive(uint8 ControllerId, uint16 RxErrorCounter, uint16 TxErrorCounter);
void CanIf_ErrorNotification(uint8 ControllerId, Can_ErrorType ErrorId);

#ifdef __cplusplus
}
#endif

#endif /* CANIF_CAN_H */

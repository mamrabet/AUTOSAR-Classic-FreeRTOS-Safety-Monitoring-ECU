#ifndef APP_DEM_H
#define APP_DEM_H

/*==================================================================================================
 * AppDem.h (BSW Services Layer — Diagnostic Event Manager with Data Flash Persistence)
 *
 * Named AppDem to avoid colliding with NXP's stub RTD/include/Dem.h. Tracks ISO-14229-style DTC
 * status bytes and occurrence counters in RAM, and commits a magic + XOR-checksummed 32-byte
 * block to S32K344 internal Data Flash Sector 0 (0x10000000) via Mem_43_INFLS from Task_Cli.
 *================================================================================================*/

#include "Rte_Types.h"

/* ISO 14229 / AUTOSAR Dem DTC Status Bits */
#define DEM_STATUS_TEST_FAILED    (0x01U)  /* Fault is currently active */
#define DEM_STATUS_CONFIRMED_DTC  (0x08U)  /* Fault occurred and is stored in NVM */

typedef struct
{
    uint16_t    dtcCode;
    const char *name;
    uint8_t     status;
    uint16_t    occurrences;
} AppDem_DtcSnapshotType;

/** @brief Loads persisted DTC records from Data Flash (or initializes defaults if blank/corrupt). */
void     AppDem_Init(void);

/** @brief Reports a pass/fail diagnostic event from an SWC (thread-safe, non-blocking). */
void     AppDem_ReportEvent(AppDem_EventIdType eventId, bool failed);

/** @brief Clears all stored DTCs in RAM and schedules an asynchronous Data Flash commit. */
void     AppDem_ClearAllDtcs(void);

/** @brief Low-priority cyclic worker (called in Task_Cli) that erases/programs D-Flash when dirty. */
void     AppDem_MainFunction(void);

/** @brief Returns a thread-safe snapshot of a single DTC entry for CLI/diagnostic display. */
void     AppDem_GetSnapshot(AppDem_EventIdType eventId, AppDem_DtcSnapshotType *outSnap);

/** @brief Returns the total number of Data Flash write cycles since boot. */
uint32_t AppDem_GetFlashWriteCount(void);

#endif /* APP_DEM_H */

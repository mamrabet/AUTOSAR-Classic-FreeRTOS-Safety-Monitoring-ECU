#ifndef APP_DEM_H
#define APP_DEM_H

#include "Rte_Types.h"

/* ISO 14229 / AUTOSAR Dem DTC Status Bits */
#define DEM_STATUS_TEST_FAILED    (0x01U)
#define DEM_STATUS_CONFIRMED_DTC  (0x08U)

typedef struct
{
    uint16_t    dtcCode;
    const char *name;
    uint8_t     status;
    uint16_t    occurrences;
} AppDem_DtcSnapshotType;

void AppDem_Init(void);
void AppDem_ReportEvent(AppDem_EventIdType eventId, bool failed);
void AppDem_ClearAllDtcs(void);
void AppDem_MainFunction(void);
void AppDem_GetSnapshot(AppDem_EventIdType eventId, AppDem_DtcSnapshotType *outSnap);
uint32_t AppDem_GetFlashWriteCount(void);

#endif /* APP_DEM_H */

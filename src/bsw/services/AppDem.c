#include "AppDem.h"
#include "Mem_43_INFLS.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include <string.h>

/*==================================================================================================
 * Mini-Dem (AppDem) + Data Flash Persistence (Mem_43_INFLS @ 0x10000000)
 *
 * Named AppDem.h/.c to avoid header collision with NXP RTD's stub RTD/include/Dem.h.
 *================================================================================================*/

#define DEM_DFLASH_ADDR         (0x10000000UL)
#define DEM_DFLASH_SECTOR_SIZE  (8192UL)
#define DEM_NV_MAGIC            (0xDE17C0DEUL)
#define DEM_NV_SLOTS            (4U)

typedef struct
{
    uint32_t magic;
    uint8_t  status[DEM_NV_SLOTS];
    uint16_t occurrences[DEM_NV_SLOTS];
    uint32_t writeCount;
    uint32_t reserved[2];
    uint32_t checksum;
} Dem_NvBlockType;  /* 32 bytes (exact multiple of 8-byte D-Flash write page) */

static const uint16_t s_dtcCodes[DEM_EVENT_COUNT] =
{
    0x0101U, /* DEM_EVENT_THERMAL_WARN */
    0x0201U, /* DEM_EVENT_CRASH_IMPACT */
    0x0301U  /* DEM_EVENT_SENSOR_FAULT */
};

static const char *const s_dtcNames[DEM_EVENT_COUNT] =
{
    "THERMAL_OVERLOAD",
    "CRASH_IMPACT_DETECTED",
    "SENSOR_PLAUSIBILITY_FAULT"
};

static SemaphoreHandle_t s_demMutex  = NULL;
static Dem_NvBlockType   s_nvCache;
static bool              s_nvDirty   = false;

static uint32_t Dem_ComputeChecksum(const Dem_NvBlockType *blk)
{
    const uint32_t *words = (const uint32_t *)blk;
    uint32_t crc = 0xA5A55A5AUL;
    uint32_t i;

    for (i = 0U; i < ((sizeof(Dem_NvBlockType) / sizeof(uint32_t)) - 1U); i++)
    {
        crc ^= words[i];
    }
    return crc;
}

static bool Dem_WaitFlashJobDone(void)
{
    uint32_t guard = 2000000UL;
    Mem_43_INFLS_JobResultType res;

    do
    {
        Mem_43_INFLS_MainFunction();
        res = Mem_43_INFLS_GetJobResult(MEM_43_INFLS_INSTANCE_0_ID);
        guard--;
    } while ((res == MEM_43_INFLS_JOB_PENDING) && (guard > 0U));

    return (res == MEM_43_INFLS_JOB_OK);
}

static bool Dem_FlushToFlash(const Dem_NvBlockType *snapshot)
{
    if (Mem_43_INFLS_Erase(MEM_43_INFLS_INSTANCE_0_ID, DEM_DFLASH_ADDR, DEM_DFLASH_SECTOR_SIZE) != E_OK)
    {
        return false;
    }
    if (!Dem_WaitFlashJobDone())
    {
        return false;
    }

    if (Mem_43_INFLS_Write(MEM_43_INFLS_INSTANCE_0_ID,
                           DEM_DFLASH_ADDR,
                           (const Mem_43_INFLS_DataType *)snapshot,
                           (Mem_43_INFLS_LengthType)sizeof(Dem_NvBlockType)) != E_OK)
    {
        return false;
    }
    return Dem_WaitFlashJobDone();
}

void AppDem_Init(void)
{
    Dem_NvBlockType diskBlk;
    bool loaded = false;

    s_demMutex = xSemaphoreCreateMutex();
    (void)memset(&s_nvCache, 0, sizeof(s_nvCache));
    (void)memset(&diskBlk,   0, sizeof(diskBlk));

    if (Mem_43_INFLS_Read(MEM_43_INFLS_INSTANCE_0_ID,
                          DEM_DFLASH_ADDR,
                          (Mem_43_INFLS_DataType *)&diskBlk,
                          (Mem_43_INFLS_LengthType)sizeof(Dem_NvBlockType)) == E_OK)
    {
        if (Dem_WaitFlashJobDone() &&
            (diskBlk.magic == DEM_NV_MAGIC) &&
            (diskBlk.checksum == Dem_ComputeChecksum(&diskBlk)))
        {
            s_nvCache = diskBlk;
            for (uint8_t i = 0U; i < (uint8_t)DEM_EVENT_COUNT; i++)
            {
                s_nvCache.status[i] &= (uint8_t)(~DEM_STATUS_TEST_FAILED);
            }
            loaded = true;
        }
    }

    if (!loaded)
    {
        s_nvCache.magic      = DEM_NV_MAGIC;
        s_nvCache.writeCount = 0U;
        s_nvCache.checksum   = Dem_ComputeChecksum(&s_nvCache);
    }

    s_nvDirty = false;
}

void AppDem_ReportEvent(AppDem_EventIdType eventId, bool failed)
{
    uint8_t idx = (uint8_t)eventId;

    if ((idx >= (uint8_t)DEM_EVENT_COUNT) || (s_demMutex == NULL))
    {
        return;
    }

    if (xSemaphoreTake(s_demMutex, portMAX_DELAY) == pdTRUE)
    {
        bool wasFailed = ((s_nvCache.status[idx] & DEM_STATUS_TEST_FAILED) != 0U);

        if (failed)
        {
            s_nvCache.status[idx] |= (uint8_t)(DEM_STATUS_TEST_FAILED | DEM_STATUS_CONFIRMED_DTC);
            if (!wasFailed)
            {
                if (s_nvCache.occurrences[idx] < 65535U)
                {
                    s_nvCache.occurrences[idx]++;
                }
                s_nvDirty = true;
            }
        }
        else
        {
            s_nvCache.status[idx] &= (uint8_t)(~DEM_STATUS_TEST_FAILED);
        }

        xSemaphoreGive(s_demMutex);
    }
}

void AppDem_ClearAllDtcs(void)
{
    if (s_demMutex == NULL)
    {
        return;
    }

    if (xSemaphoreTake(s_demMutex, portMAX_DELAY) == pdTRUE)
    {
        for (uint8_t i = 0U; i < (uint8_t)DEM_NV_SLOTS; i++)
        {
            s_nvCache.status[i]      = 0U;
            s_nvCache.occurrences[i] = 0U;
        }
        s_nvDirty = true;
        xSemaphoreGive(s_demMutex);
    }
}

void AppDem_MainFunction(void)
{
    Dem_NvBlockType snapshot;
    bool needFlush = false;

    if (s_demMutex == NULL)
    {
        return;
    }

    if (xSemaphoreTake(s_demMutex, portMAX_DELAY) == pdTRUE)
    {
        if (s_nvDirty)
        {
            s_nvDirty = false;
            s_nvCache.magic = DEM_NV_MAGIC;
            s_nvCache.writeCount++;
            s_nvCache.checksum = Dem_ComputeChecksum(&s_nvCache);
            snapshot  = s_nvCache;
            needFlush = true;
        }
        xSemaphoreGive(s_demMutex);
    }

    if (needFlush)
    {
        (void)Dem_FlushToFlash(&snapshot);
    }
}

void AppDem_GetSnapshot(AppDem_EventIdType eventId, AppDem_DtcSnapshotType *outSnap)
{
    uint8_t idx = (uint8_t)eventId;

    if ((idx >= (uint8_t)DEM_EVENT_COUNT) || (outSnap == NULL))
    {
        return;
    }

    outSnap->dtcCode     = s_dtcCodes[idx];
    outSnap->name        = s_dtcNames[idx];
    outSnap->status      = 0U;
    outSnap->occurrences = 0U;

    if ((s_demMutex != NULL) && (xSemaphoreTake(s_demMutex, portMAX_DELAY) == pdTRUE))
    {
        outSnap->status      = s_nvCache.status[idx];
        outSnap->occurrences = s_nvCache.occurrences[idx];
        xSemaphoreGive(s_demMutex);
    }
}

uint32_t AppDem_GetFlashWriteCount(void)
{
    uint32_t cnt = 0U;

    if ((s_demMutex != NULL) && (xSemaphoreTake(s_demMutex, portMAX_DELAY) == pdTRUE))
    {
        cnt = s_nvCache.writeCount;
        xSemaphoreGive(s_demMutex);
    }
    return cnt;
}

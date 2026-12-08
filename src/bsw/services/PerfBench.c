#include "PerfBench.h"
#include <string.h>

/*==================================================================================================
 * PerfBench (BSW Services Layer — Cortex-M7 DWT->CYCCNT Implementation)
 *================================================================================================*/

#define COREDEBUG_DEMCR_ADDR    (0xE000EDFCUL)
#define DWT_CTRL_ADDR           (0xE0001000UL)
#define DWT_CYCCNT_ADDR         (0xE0001004UL)
#define DWT_LAR_ADDR            (0xE0001FB0UL)

#define COREDEBUG_DEMCR_TRCENA  (0x01000000UL)
#define DWT_CTRL_CYCCNTENA      (0x00000001UL)
#define DWT_LAR_UNLOCK_KEY      (0xC5ACCE55UL)

#define NOMINAL_10MS_CYCLES     (1600000UL)  /* 10.000 ms @ 160 MHz */

#define REG32_PTR(addr)         ((volatile uint32_t *)(addr))

static PerfBench_TaskStatsType    s_taskStats[PERF_TASK_COUNT];
static PerfBench_LatencyStatsType s_jitter10ms;
static PerfBench_LatencyStatsType s_isrLatency;

static uint32_t     s_prev10msWakeCycles = 0U;
static bool         s_has10msPrevWake    = false;

static volatile uint32_t s_isrStampCycles = 0U;
static volatile bool     s_isrStampValid  = false;

static TaskHandle_t s_taskHandles[PERF_TASK_COUNT]    = { NULL, NULL, NULL, NULL };
static uint16_t     s_taskStackWords[PERF_TASK_COUNT] = { 0U, 0U, 0U, 0U };

uint32_t PerfBench_GetCycles(void)
{
    return *REG32_PTR(DWT_CYCCNT_ADDR);
}

uint32_t PerfBench_CyclesToTenthsUs(uint32_t cycles)
{
    return (cycles + (PERF_BENCH_CYCLES_PER_01US / 2U)) / PERF_BENCH_CYCLES_PER_01US;
}

void PerfBench_ResetStats(void)
{
    uint8_t i;

    taskENTER_CRITICAL();
    for (i = 0U; i < (uint8_t)PERF_TASK_COUNT; i++)
    {
        s_taskStats[i].runCount    = 0U;
        s_taskStats[i].minCycles   = 0xFFFFFFFFUL;
        s_taskStats[i].maxCycles   = 0U;
        s_taskStats[i].totalCycles = 0ULL;
    }

    s_jitter10ms.samples     = 0U;
    s_jitter10ms.minCycles   = 0xFFFFFFFFUL;
    s_jitter10ms.maxCycles   = 0U;
    s_jitter10ms.totalCycles = 0ULL;
    s_has10msPrevWake        = false;

    s_isrLatency.samples     = 0U;
    s_isrLatency.minCycles   = 0xFFFFFFFFUL;
    s_isrLatency.maxCycles   = 0U;
    s_isrLatency.totalCycles = 0ULL;
    s_isrStampValid          = false;
    taskEXIT_CRITICAL();
}

void PerfBench_Init(void)
{
    /* Enable Trace (TRCENA), unlock DWT on Cortex-M7, reset and start CYCCNT */
    *REG32_PTR(COREDEBUG_DEMCR_ADDR) |= COREDEBUG_DEMCR_TRCENA;
    *REG32_PTR(DWT_LAR_ADDR)          = DWT_LAR_UNLOCK_KEY;
    *REG32_PTR(DWT_CYCCNT_ADDR)       = 0UL;
    *REG32_PTR(DWT_CTRL_ADDR)        |= DWT_CTRL_CYCCNTENA;

    /* Initialize stats without requiring FreeRTOS scheduler to be running yet */
    {
        uint8_t i;
        for (i = 0U; i < (uint8_t)PERF_TASK_COUNT; i++)
        {
            s_taskStats[i].runCount    = 0U;
            s_taskStats[i].minCycles   = 0xFFFFFFFFUL;
            s_taskStats[i].maxCycles   = 0U;
            s_taskStats[i].totalCycles = 0ULL;
        }
        s_jitter10ms.samples     = 0U;
        s_jitter10ms.minCycles   = 0xFFFFFFFFUL;
        s_jitter10ms.maxCycles   = 0U;
        s_jitter10ms.totalCycles = 0ULL;
        s_has10msPrevWake        = false;

        s_isrLatency.samples     = 0U;
        s_isrLatency.minCycles   = 0xFFFFFFFFUL;
        s_isrLatency.maxCycles   = 0U;
        s_isrLatency.totalCycles = 0ULL;
        s_isrStampValid          = false;
    }
}

void PerfBench_RegisterTaskHandle(PerfBench_TaskIdType taskId, TaskHandle_t handle, uint16_t stackWords)
{
    if ((uint8_t)taskId < (uint8_t)PERF_TASK_COUNT)
    {
        s_taskHandles[taskId]    = handle;
        s_taskStackWords[taskId] = stackWords;
    }
}

uint32_t PerfBench_TaskBegin(PerfBench_TaskIdType taskId)
{
    uint32_t now = PerfBench_GetCycles();

    if (taskId == PERF_TASK_10MS)
    {
        if (s_has10msPrevWake)
        {
            uint32_t periodCycles = now - s_prev10msWakeCycles;
            uint32_t jitterCycles = (periodCycles >= NOMINAL_10MS_CYCLES)
                                        ? (periodCycles - NOMINAL_10MS_CYCLES)
                                        : (NOMINAL_10MS_CYCLES - periodCycles);

            taskENTER_CRITICAL();
            s_jitter10ms.samples++;
            s_jitter10ms.totalCycles += (uint64_t)jitterCycles;
            if (jitterCycles < s_jitter10ms.minCycles)
            {
                s_jitter10ms.minCycles = jitterCycles;
            }
            if (jitterCycles > s_jitter10ms.maxCycles)
            {
                s_jitter10ms.maxCycles = jitterCycles;
            }
            taskEXIT_CRITICAL();
        }
        s_prev10msWakeCycles = now;
        s_has10msPrevWake    = true;
    }

    return now;
}

void PerfBench_TaskEnd(PerfBench_TaskIdType taskId, uint32_t startCycles)
{
    uint32_t elapsed = PerfBench_GetCycles() - startCycles;

    if ((uint8_t)taskId < (uint8_t)PERF_TASK_COUNT)
    {
        taskENTER_CRITICAL();
        s_taskStats[taskId].runCount++;
        s_taskStats[taskId].totalCycles += (uint64_t)elapsed;
        if (elapsed < s_taskStats[taskId].minCycles)
        {
            s_taskStats[taskId].minCycles = elapsed;
        }
        if (elapsed > s_taskStats[taskId].maxCycles)
        {
            s_taskStats[taskId].maxCycles = elapsed;
        }
        taskEXIT_CRITICAL();
    }
}

void PerfBench_IsrTimestampFromISR(void)
{
    s_isrStampCycles = PerfBench_GetCycles();
    s_isrStampValid  = true;
}

void PerfBench_IsrLatencyEnd(void)
{
    if (s_isrStampValid)
    {
        uint32_t latency = PerfBench_GetCycles() - s_isrStampCycles;
        s_isrStampValid  = false;

        taskENTER_CRITICAL();
        s_isrLatency.samples++;
        s_isrLatency.totalCycles += (uint64_t)latency;
        if (latency < s_isrLatency.minCycles)
        {
            s_isrLatency.minCycles = latency;
        }
        if (latency > s_isrLatency.maxCycles)
        {
            s_isrLatency.maxCycles = latency;
        }
        taskEXIT_CRITICAL();
    }
}

void PerfBench_GetTaskStats(PerfBench_TaskIdType taskId, PerfBench_TaskStatsType *outStats)
{
    if ((outStats == NULL) || ((uint8_t)taskId >= (uint8_t)PERF_TASK_COUNT))
    {
        return;
    }

    taskENTER_CRITICAL();
    *outStats = s_taskStats[taskId];
    taskEXIT_CRITICAL();
}

void PerfBench_GetJitter10msStats(PerfBench_LatencyStatsType *outStats)
{
    if (outStats == NULL)
    {
        return;
    }

    taskENTER_CRITICAL();
    *outStats = s_jitter10ms;
    taskEXIT_CRITICAL();
}

void PerfBench_GetIsrLatencyStats(PerfBench_LatencyStatsType *outStats)
{
    if (outStats == NULL)
    {
        return;
    }

    taskENTER_CRITICAL();
    *outStats = s_isrLatency;
    taskEXIT_CRITICAL();
}

uint32_t PerfBench_GetStackFreeBytes(PerfBench_TaskIdType taskId)
{
    if (((uint8_t)taskId < (uint8_t)PERF_TASK_COUNT) && (s_taskHandles[taskId] != NULL))
    {
        return (uint32_t)uxTaskGetStackHighWaterMark(s_taskHandles[taskId]) * (uint32_t)sizeof(StackType_t);
    }
    return 0U;
}

uint32_t PerfBench_GetStackTotalBytes(PerfBench_TaskIdType taskId)
{
    if ((uint8_t)taskId < (uint8_t)PERF_TASK_COUNT)
    {
        return (uint32_t)s_taskStackWords[taskId] * (uint32_t)sizeof(StackType_t);
    }
    return 0U;
}

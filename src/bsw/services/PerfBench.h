#ifndef PERF_BENCH_H
#define PERF_BENCH_H

#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"

/*==================================================================================================
 * PerfBench (BSW Services Layer — Cortex-M7 DWT->CYCCNT Real-Time Performance Benchmarking)
 *
 * Uses the ARM Cortex-M7 Data Watchpoint and Trace cycle counter (160 MHz = 6.25 ns/cycle)
 * and FreeRTOS stack/heap introspection to measure:
 *   - Per-task execution time (Min / Avg / WCET in 0.1 us resolution) & CPU utilization %
 *   - Task_10ms release period jitter (Min / Avg / Max deviation from 10.000 ms)
 *   - ISR-to-Task wake-up latency (LPUART6_IRQn -> Task_Cli)
 *   - FreeRTOS per-task stack high-water marks & heap usage
 *================================================================================================*/

#define PERF_BENCH_CPU_HZ            (160000000UL)
#define PERF_BENCH_CYCLES_PER_US     (160UL)
#define PERF_BENCH_CYCLES_PER_01US   (16UL)

typedef enum
{
    PERF_TASK_10MS  = 0U,
    PERF_TASK_50MS  = 1U,
    PERF_TASK_100MS = 2U,
    PERF_TASK_CLI   = 3U,
    PERF_TASK_COUNT = 4U
} PerfBench_TaskIdType;

typedef struct
{
    uint32_t runCount;
    uint32_t minCycles;
    uint32_t maxCycles;
    uint64_t totalCycles;
} PerfBench_TaskStatsType;

typedef struct
{
    uint32_t samples;
    uint32_t minCycles;
    uint32_t maxCycles;
    uint64_t totalCycles;
} PerfBench_LatencyStatsType;

void PerfBench_Init(void);
void PerfBench_ResetStats(void);
void PerfBench_RegisterTaskHandle(PerfBench_TaskIdType taskId, TaskHandle_t handle, uint16_t stackWords);

uint32_t PerfBench_GetCycles(void);
uint32_t PerfBench_TaskBegin(PerfBench_TaskIdType taskId);
void     PerfBench_TaskEnd(PerfBench_TaskIdType taskId, uint32_t startCycles);

void PerfBench_IsrTimestampFromISR(void);
void PerfBench_IsrLatencyEnd(void);

void PerfBench_GetTaskStats(PerfBench_TaskIdType taskId, PerfBench_TaskStatsType *outStats);
void PerfBench_GetJitter10msStats(PerfBench_LatencyStatsType *outStats);
void PerfBench_GetIsrLatencyStats(PerfBench_LatencyStatsType *outStats);
uint32_t PerfBench_GetStackFreeBytes(PerfBench_TaskIdType taskId);
uint32_t PerfBench_GetStackTotalBytes(PerfBench_TaskIdType taskId);
uint32_t PerfBench_CyclesToTenthsUs(uint32_t cycles);

#endif /* PERF_BENCH_H */

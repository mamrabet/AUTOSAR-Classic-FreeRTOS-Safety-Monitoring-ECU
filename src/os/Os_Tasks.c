#include "Os_Tasks.h"
#include "FreeRTOS.h"
#include "task.h"

#include "Swc_ImpactDetect.h"
#include "Swc_ModeManager.h"
#include "Swc_HmiLed.h"
#include "Swc_ThermalMonitor.h"
#include "UartCli.h"
#include "AppDem.h"
#include "WdgM.h"
#include "PerfBench.h"

/*==================================================================================================
 * Os_Tasks.c (OS Layer — Preemptive FreeRTOS Task Schedule)
 *
 * Task Table:
 *   Task_10ms  | Prio 3 (Highest) | 1024 B stack | Swc_ImpactDetect + WdgM checkpoint
 *   Task_50ms  | Prio 2           | 1024 B stack | Swc_ModeManager + Swc_HmiLed + WdgM checkpoint
 *   Task_100ms | Prio 1           | 1024 B stack | Swc_ThermalMonitor + WdgM Alive Supervision
 *   Task_Cli   | Prio 1           | 1536 B stack | Event-driven UART CLI + async D-Flash commits
 *
 * All periodic tasks use vTaskDelayUntil() for drift-free hard real-time release cadence.
 *================================================================================================*/

static void Task_10ms(void *pvParameters)
{
    TickType_t lastWake = xTaskGetTickCount();
    (void)pvParameters;

    for (;;)
    {
        uint32_t t0;

        if (WdgM_IsHangTestActive())
        {
            /* Deliberate high-priority lockup for HANG_TEST -> SWT_0 resets MCU in ~2.0 s */
            for (;;) {}
        }

        t0 = PerfBench_TaskBegin(PERF_TASK_10MS);
        Swc_ImpactDetect_Run10ms();
        WdgM_CheckpointReached(WDGM_SE_TASK_10MS);
        PerfBench_TaskEnd(PERF_TASK_10MS, t0);

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(10U));
    }
}

static void Task_50ms(void *pvParameters)
{
    TickType_t lastWake = xTaskGetTickCount();
    (void)pvParameters;

    for (;;)
    {
        uint32_t t0 = PerfBench_TaskBegin(PERF_TASK_50MS);
        Swc_ModeManager_Run50ms();
        Swc_HmiLed_Run50ms();
        WdgM_CheckpointReached(WDGM_SE_TASK_50MS);
        PerfBench_TaskEnd(PERF_TASK_50MS, t0);

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(50U));
    }
}

static void Task_100ms(void *pvParameters)
{
    TickType_t lastWake = xTaskGetTickCount();
    (void)pvParameters;

    for (;;)
    {
        uint32_t t0 = PerfBench_TaskBegin(PERF_TASK_100MS);
        Swc_ThermalMonitor_Run100ms();
        WdgM_CheckpointReached(WDGM_SE_TASK_100MS);
        WdgM_MainFunction();
        PerfBench_TaskEnd(PERF_TASK_100MS, t0);

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(100U));
    }
}

static void Task_Cli(void *pvParameters)
{
    (void)pvParameters;
    UartCli_Init();

    for (;;)
    {
        /* Blocks on FreeRTOS RX queue (0% CPU while idle); handles D-Flash writes asynchronously */
        UartCli_Poll();
        AppDem_MainFunction();
        vTaskDelay(pdMS_TO_TICKS(20U));
    }
}

/* FreeRTOS safety hook: trap stack overflow (SWT_0 watchdog will subsequently reset MCU) */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;) {}
}

/* FreeRTOS safety hook: trap heap allocation failure */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;) {}
}

void Os_Tasks_InitAndStart(void)
{
    TaskHandle_t xTask10msHandle  = NULL;
    TaskHandle_t xTask50msHandle  = NULL;
    TaskHandle_t xTask100msHandle = NULL;
    TaskHandle_t xTaskCliHandle   = NULL;

    BaseType_t xTask10ms = xTaskCreate(
        Task_10ms, "Task_10ms", 256U, NULL, 3U, &xTask10msHandle);
    BaseType_t xTask50ms = xTaskCreate(
        Task_50ms, "Task_50ms", 256U, NULL, 2U, &xTask50msHandle);
    BaseType_t xTask100ms = xTaskCreate(
        Task_100ms, "Task_100ms", 256U, NULL, 1U, &xTask100msHandle);
    BaseType_t xTaskCli = xTaskCreate(
        Task_Cli, "Task_Cli", 384U, NULL, 1U, &xTaskCliHandle);

    configASSERT(xTask10ms  == pdPASS);
    configASSERT(xTask50ms  == pdPASS);
    configASSERT(xTask100ms == pdPASS);
    configASSERT(xTaskCli   == pdPASS);

    PerfBench_RegisterTaskHandle(PERF_TASK_10MS,  xTask10msHandle,  256U);
    PerfBench_RegisterTaskHandle(PERF_TASK_50MS,  xTask50msHandle,  256U);
    PerfBench_RegisterTaskHandle(PERF_TASK_100MS, xTask100msHandle, 256U);
    PerfBench_RegisterTaskHandle(PERF_TASK_CLI,   xTaskCliHandle,   384U);

    vTaskStartScheduler();
}

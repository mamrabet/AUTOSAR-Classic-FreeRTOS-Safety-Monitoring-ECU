#include "UartCli.h"
#include "CDD_Uart.h"
#include "AppDem.h"
#include "AppCom.h"
#include "WdgM.h"
#include "PerfBench.h"
#include "Rte.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "queue.h"
#include <string.h>
#include <stdio.h>

/*==================================================================================================
 * UartCli (BSW Services Layer — Interrupt-Driven Diagnostic CLI over LPUART_6 @ 115200 8N1)
 *
 * RX Architecture (Zero Dropped Bytes + 0% Idle CPU):
 *   1. Uart_AsyncReceive() arms hardware RX for 1 byte at a time.
 *   2. LPUART6_IRQn fires -> NXP RTD calls UartCli_RxCallback() in ISR context.
 *   3. UartCli_RxCallback() pushes the received byte into a 64-byte FreeRTOS Queue via
 *      xQueueSendFromISR() and immediately re-arms Uart_AsyncReceive().
 *   4. Task_Cli blocks on xQueueReceive(), waking instantaneously when characters arrive.
 *================================================================================================*/

#define UART_CLI_CHANNEL        (0U)
#define UART_CLI_TX_TIMEOUT     (500000UL)
#define UART_CLI_RX_QUEUE_LEN   (64U)
#define UART_CLI_MAX_LINE_LEN   (64U)

static SemaphoreHandle_t s_uartTxMutex = NULL;
static QueueHandle_t     s_rxQueue     = NULL;
static uint8             s_rxByte      = 0U;
static char              s_lineBuf[UART_CLI_MAX_LINE_LEN];
static uint8_t           s_lineLen     = 0U;

static const char *ModeToString(Ecu_ModeType mode)
{
    switch (mode)
    {
        case ECU_MODE_INIT:       return "INIT";
        case ECU_MODE_NORMAL:     return "NORMAL";
        case ECU_MODE_ECO:        return "ECO";
        case ECU_MODE_WARNING:    return "WARNING";
        case ECU_MODE_SAFE_STATE: return "SAFE_STATE";
        default:                  return "UNKNOWN";
    }
}

/**
 * @brief  NXP RTD UART ISR Callback (called from LPUART_UART_IP_6_IRQHandler at NVIC Priority 6).
 */
void UartCli_RxCallback(uint8 Channel, Uart_EventType Event)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (Channel != UART_CLI_CHANNEL)
    {
        return;
    }

    if (Event == UART_EVENT_RX_FULL)
    {
        uint8_t rx = s_rxByte;
        PerfBench_IsrTimestampFromISR();
        if (s_rxQueue != NULL)
        {
            (void)xQueueSendFromISR(s_rxQueue, &rx, &xHigherPriorityTaskWoken);
        }
        /* Reset RX buffer in-place for gapless continuous reception (IsRxBusy stays TRUE) */
        Uart_SetBuffer(UART_CLI_CHANNEL, &s_rxByte, 1U, UART_RECEIVE);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    else if ((Event == UART_EVENT_ERROR) || (Event == UART_EVENT_END_TRANSFER))
    {
        /* Recover cleanly from idle-timeout or framing glitch by re-arming RX */
        (void)Uart_AsyncReceive(UART_CLI_CHANNEL, &s_rxByte, 1U);
    }
    else
    {
        /* TX events ignored (we use Uart_SyncSend for TX) */
    }
}

void UartCli_Print(const char *text)
{
    uint32_t len;

    if (text == NULL)
    {
        return;
    }

    len = (uint32_t)strlen(text);
    if (len == 0U)
    {
        return;
    }

    if ((s_uartTxMutex != NULL) && (xSemaphoreTake(s_uartTxMutex, portMAX_DELAY) == pdTRUE))
    {
        (void)Uart_SyncSend(UART_CLI_CHANNEL, (const uint8 *)text, len, UART_CLI_TX_TIMEOUT);
        xSemaphoreGive(s_uartTxMutex);
    }
    else
    {
        (void)Uart_SyncSend(UART_CLI_CHANNEL, (const uint8 *)text, len, UART_CLI_TX_TIMEOUT);
    }
}

void UartCli_Init(void)
{
    s_uartTxMutex = xSemaphoreCreateMutex();
    s_rxQueue     = xQueueCreate(UART_CLI_RX_QUEUE_LEN, sizeof(uint8_t));
    s_lineLen     = 0U;

    /* Arm interrupt-driven 1-byte RX before printing the prompt */
    (void)Uart_AsyncReceive(UART_CLI_CHANNEL, &s_rxByte, 1U);

    UartCli_Print("\r\n=================================================\r\n");
    UartCli_Print("  FRDM-A-S32K344 AUTOSAR + FreeRTOS Safety ECU\r\n");
    UartCli_Print("  Diagnostic CLI (115200 8N1) - Type HELP\r\n");
    UartCli_Print("  Boot Reset Reason: ");
    UartCli_Print(WdgM_GetResetReasonString());
    UartCli_Print("\r\n=================================================\r\n> ");
}

static void UartCli_ExecuteCommand(const char *cmd)
{
    char out[128];

    if (strcmp(cmd, "HELP") == 0)
    {
        UartCli_Print("Commands:\r\n");
        UartCli_Print("  HELP                - Show this list\r\n");
        UartCli_Print("  READ_LIVE           - Show live sensors, mode & WDG kicks\r\n");
        UartCli_Print("  INJECT_FAULT        - Inject 3.5g impact -> SAFE_STATE\r\n");
        UartCli_Print("  INJECT_SENSOR_FAULT - Inject +150 C fault -> DEM 0xC201 + SAFE_STATE\r\n");
        UartCli_Print("  READ_DTC            - Read stored DTCs from Data Flash\r\n");
        UartCli_Print("  CLEAR_DTC           - Clear stored DTCs & SAFE_STATE\r\n");
        UartCli_Print("  CAN_TEST            - FlexCAN_0 internal loopback test\r\n");
        UartCli_Print("  HANG_TEST           - Lock Task_10ms -> SWT_0 hardware reset\r\n");
        UartCli_Print("  BENCH_REPORT        - Cortex-M7 DWT timing & RTOS memory report\r\n");
        UartCli_Print("  BENCH_RESET         - Reset benchmark min/max/avg counters\r\n");
    }
    else if (strcmp(cmd, "READ_LIVE") == 0)
    {
        int16_t      tempDeciC = Rte_Read_TempDeciC();
        uint8_t      loadPct   = Rte_Read_LoadPercent();
        Ecu_ModeType mode      = Rte_Read_SystemMode();
        bool         tWarn     = Rte_Read_ThermalWarning();
        bool         impact    = Rte_Read_ImpactDetected();
        bool         sFault    = Rte_Read_SensorFault();
        int16_t      tWhole    = (int16_t)(tempDeciC / 10);
        int16_t      tFrac     = (int16_t)(tempDeciC % 10);

        if (tFrac < 0)
        {
            tFrac = (int16_t)(-tFrac);
        }

        (void)snprintf(out, sizeof(out),
                       "MODE=%s | TEMP=%d.%d C | LOAD=%u%% | T_WARN=%u | IMPACT=%u | S_FAULT=%u | WDG_KICKS=%lu\r\n",
                       ModeToString(mode), (int)tWhole, (int)tFrac,
                       (unsigned int)loadPct, tWarn ? 1U : 0U, impact ? 1U : 0U,
                       sFault ? 1U : 0U, (unsigned long)WdgM_GetKickCount());
        UartCli_Print(out);
    }
    else if (strcmp(cmd, "INJECT_FAULT") == 0)
    {
        Rte_Call_IoHwAb_TriggerSimulatedImpact();
        UartCli_Print("OK: Simulated 3.5g impact injected (press SW3 to clear SAFE_STATE)\r\n");
    }
    else if (strcmp(cmd, "INJECT_SENSOR_FAULT") == 0)
    {
        Rte_Call_IoHwAb_TriggerSimulatedSensorFault();
        UartCli_Print("OK: Out-of-range temp (+150.0 C) injected -> DEM 0xC201 + SAFE_STATE\r\n");
    }
    else if (strcmp(cmd, "HANG_TEST") == 0)
    {
        UartCli_Print("WARNING: Locking Task_10ms -> SWT_0 hardware reset in ~2.0 s...\r\n");
        WdgM_TriggerHangTest();
    }
    else if (strcmp(cmd, "BENCH_RESET") == 0)
    {
        PerfBench_ResetStats();
        UartCli_Print("OK: Benchmark counters reset\r\n");
    }
    else if (strcmp(cmd, "BENCH_REPORT") == 0)
    {
        static const char * const k_taskNames[PERF_TASK_COUNT] =
        {
            "Task_10ms", "Task_50ms", "Task_100ms", "Task_Cli"
        };
        static const uint32_t k_periodUs[3] = { 10000UL, 50000UL, 100000UL };
        PerfBench_TaskStatsType    tStats;
        PerfBench_LatencyStatsType jStats;
        PerfBench_LatencyStatsType iStats;
        uint32_t totalCpuCentPct = 0U;
        uint8_t  i;

        UartCli_Print("--- Cortex-M7 DWT Benchmark (160 MHz / 6.25 ns res) ---\r\n");
        UartCli_Print("Task       | Runs   | Min(us) | Avg(us) | WCET(us)| CPU%\r\n");

        for (i = 0U; i < 3U; i++)
        {
            uint32_t min01 = 0U;
            uint32_t avg01 = 0U;
            uint32_t max01 = 0U;
            uint32_t cpuCentPct = 0U;

            PerfBench_GetTaskStats((PerfBench_TaskIdType)i, &tStats);
            if (tStats.runCount > 0U)
            {
                uint32_t avgCycles = (uint32_t)(tStats.totalCycles / (uint64_t)tStats.runCount);
                min01      = PerfBench_CyclesToTenthsUs(tStats.minCycles);
                avg01      = PerfBench_CyclesToTenthsUs(avgCycles);
                max01      = PerfBench_CyclesToTenthsUs(tStats.maxCycles);
                /* cpuCentPct in 0.01% units = (avg01 * 1000) / periodUs */
                cpuCentPct = (uint32_t)(((uint64_t)avg01 * 1000ULL) / (uint64_t)k_periodUs[i]);
                totalCpuCentPct += cpuCentPct;
            }

            (void)snprintf(out, sizeof(out),
                           "%-10s | %-6lu | %4lu.%1lu  | %4lu.%1lu  | %4lu.%1lu  | %2lu.%02lu%%\r\n",
                           k_taskNames[i],
                           (unsigned long)tStats.runCount,
                           (unsigned long)(min01 / 10U), (unsigned long)(min01 % 10U),
                           (unsigned long)(avg01 / 10U), (unsigned long)(avg01 % 10U),
                           (unsigned long)(max01 / 10U), (unsigned long)(max01 % 10U),
                           (unsigned long)(cpuCentPct / 100U), (unsigned long)(cpuCentPct % 100U));
            UartCli_Print(out);
        }

        (void)snprintf(out, sizeof(out),
                       "Total Periodic CPU Load: %lu.%02lu%%\r\n",
                       (unsigned long)(totalCpuCentPct / 100U),
                       (unsigned long)(totalCpuCentPct % 100U));
        UartCli_Print(out);

        PerfBench_GetJitter10msStats(&jStats);
        if (jStats.samples > 0U)
        {
            uint32_t jMin = PerfBench_CyclesToTenthsUs(jStats.minCycles);
            uint32_t jAvg = PerfBench_CyclesToTenthsUs((uint32_t)(jStats.totalCycles / (uint64_t)jStats.samples));
            uint32_t jMax = PerfBench_CyclesToTenthsUs(jStats.maxCycles);
            (void)snprintf(out, sizeof(out),
                           "Task_10ms Jitter (%lu samples): min=%lu.%lu us | avg=%lu.%lu us | max=%lu.%lu us\r\n",
                           (unsigned long)jStats.samples,
                           (unsigned long)(jMin / 10U), (unsigned long)(jMin % 10U),
                           (unsigned long)(jAvg / 10U), (unsigned long)(jAvg % 10U),
                           (unsigned long)(jMax / 10U), (unsigned long)(jMax % 10U));
            UartCli_Print(out);
        }

        PerfBench_GetIsrLatencyStats(&iStats);
        if (iStats.samples > 0U)
        {
            uint32_t iMin = PerfBench_CyclesToTenthsUs(iStats.minCycles);
            uint32_t iAvg = PerfBench_CyclesToTenthsUs((uint32_t)(iStats.totalCycles / (uint64_t)iStats.samples));
            uint32_t iMax = PerfBench_CyclesToTenthsUs(iStats.maxCycles);
            (void)snprintf(out, sizeof(out),
                           "ISR->Task Latency (%lu samples): min=%lu.%lu us | avg=%lu.%lu us | max=%lu.%lu us\r\n",
                           (unsigned long)iStats.samples,
                           (unsigned long)(iMin / 10U), (unsigned long)(iMin % 10U),
                           (unsigned long)(iAvg / 10U), (unsigned long)(iAvg % 10U),
                           (unsigned long)(iMax / 10U), (unsigned long)(iMax % 10U));
            UartCli_Print(out);
        }

        UartCli_Print("Stack High-Water Marks (Free / Total bytes):\r\n");
        for (i = 0U; i < (uint8_t)PERF_TASK_COUNT; i++)
        {
            uint32_t freeB  = PerfBench_GetStackFreeBytes((PerfBench_TaskIdType)i);
            uint32_t totalB = PerfBench_GetStackTotalBytes((PerfBench_TaskIdType)i);
            uint32_t usedB  = (totalB >= freeB) ? (totalB - freeB) : 0U;
            (void)snprintf(out, sizeof(out),
                           "  %-10s : used=%4lu B | free=%4lu B / %4lu B\r\n",
                           k_taskNames[i],
                           (unsigned long)usedB,
                           (unsigned long)freeB,
                           (unsigned long)totalB);
            UartCli_Print(out);
        }

        (void)snprintf(out, sizeof(out),
                       "FreeRTOS Heap: free=%lu B | minEverFree=%lu B | total=%lu B\r\n",
                       (unsigned long)xPortGetFreeHeapSize(),
                       (unsigned long)xPortGetMinimumEverFreeHeapSize(),
                       (unsigned long)configTOTAL_HEAP_SIZE);
        UartCli_Print(out);
    }
    else if (strcmp(cmd, "READ_DTC") == 0)
    {
        AppDem_DtcSnapshotType snap;
        uint8_t i;

        (void)snprintf(out, sizeof(out), "Stored DTCs (D-Flash writes=%lu):\r\n",
                       (unsigned long)AppDem_GetFlashWriteCount());
        UartCli_Print(out);

        for (i = 0U; i < (uint8_t)DEM_EVENT_COUNT; i++)
        {
            AppDem_GetSnapshot((AppDem_EventIdType)i, &snap);
            (void)snprintf(out, sizeof(out),
                           "  0x%04X %-25s | STATUS=0x%02X (%s) | COUNT=%u\r\n",
                           (unsigned int)snap.dtcCode,
                           snap.name,
                           (unsigned int)snap.status,
                           ((snap.status & DEM_STATUS_TEST_FAILED) != 0U) ? "ACTIVE" :
                           (((snap.status & DEM_STATUS_CONFIRMED_DTC) != 0U) ? "STORED" : "OK"),
                           (unsigned int)snap.occurrences);
            UartCli_Print(out);
        }
    }
    else if (strcmp(cmd, "CLEAR_DTC") == 0)
    {
        AppDem_ClearAllDtcs();
        Rte_Write_FaultClearReq(true);
        UartCli_Print("OK: All DTCs cleared (committing to Data Flash) & SAFE_STATE cleared\r\n");
    }
    else if (strcmp(cmd, "CAN_TEST") == 0)
    {
        AppCom_LoopbackResultType canRes;
        bool ok = AppCom_RunLoopbackTest(&canRes);

        (void)snprintf(out, sizeof(out),
                       "CAN TX [ID=0x%03lX DLC=%u]: %02X %02X %02X %02X %02X %02X %02X %02X\r\n",
                       (unsigned long)canRes.txId, (unsigned int)APP_COM_STATUS_DLC,
                       canRes.txData[0], canRes.txData[1], canRes.txData[2], canRes.txData[3],
                       canRes.txData[4], canRes.txData[5], canRes.txData[6], canRes.txData[7]);
        UartCli_Print(out);

        (void)snprintf(out, sizeof(out),
                       "CAN RX [ID=0x%03lX DLC=%u]: %02X %02X %02X %02X %02X %02X %02X %02X\r\n",
                       (unsigned long)canRes.rxId, (unsigned int)canRes.rxDlc,
                       canRes.rxData[0], canRes.rxData[1], canRes.rxData[2], canRes.rxData[3],
                       canRes.rxData[4], canRes.rxData[5], canRes.rxData[6], canRes.rxData[7]);
        UartCli_Print(out);

        (void)snprintf(out, sizeof(out),
                       "RESULT: %s (write=%u txConf=%u rxInd=%u match=%u loops=%u)\r\n",
                       ok ? "PASS" : "FAIL",
                       canRes.writeOk ? 1U : 0U,
                       canRes.txConfirmed ? 1U : 0U,
                       canRes.rxReceived ? 1U : 0U,
                       canRes.dataMatch ? 1U : 0U,
                       (unsigned int)canRes.pollLoops);
        UartCli_Print(out);
    }
    else if (cmd[0] != '\0')
    {
        UartCli_Print("ERR: Unknown command. Type HELP\r\n");
    }
}

void UartCli_Poll(void)
{
    uint8_t ch  = 0U;
    uint32  rem = 0U;

    /* Self-healing guard: if RX ever stopped (e.g. idle timeout), re-arm immediately */
    if (Uart_GetStatus(UART_CLI_CHANNEL, &rem, UART_RECEIVE) != UART_STATUS_OPERATION_ONGOING)
    {
        (void)Uart_AsyncReceive(UART_CLI_CHANNEL, &s_rxByte, 1U);
    }

    /* Block efficiently until a byte arrives from LPUART6_IRQn (0% CPU while idle) */
    while ((s_rxQueue != NULL) && (xQueueReceive(s_rxQueue, &ch, pdMS_TO_TICKS(50U)) == pdTRUE))
    {
        PerfBench_IsrLatencyEnd();
        if ((ch == (uint8_t)'\r') || (ch == (uint8_t)'\n'))
        {
            if (s_lineLen > 0U)
            {
                UartCli_Print("\r\n");
                s_lineBuf[s_lineLen] = '\0';
                UartCli_ExecuteCommand(s_lineBuf);
                s_lineLen = 0U;
                UartCli_Print("> ");
            }
        }
        else if ((ch == 0x08U) || (ch == 0x7FU))  /* Backspace / Delete */
        {
            if (s_lineLen > 0U)
            {
                s_lineLen--;
                UartCli_Print("\b \b");
            }
        }
        else if ((ch >= 0x20U) && (ch <= 0x7EU))  /* Printable ASCII */
        {
            if (s_lineLen < (UART_CLI_MAX_LINE_LEN - 1U))
            {
                char echo[2] = { (char)ch, '\0' };
                if ((ch >= (uint8_t)'a') && (ch <= (uint8_t)'z'))
                {
                    s_lineBuf[s_lineLen] = (char)(ch - ('a' - 'A'));
                }
                else
                {
                    s_lineBuf[s_lineLen] = (char)ch;
                }
                s_lineLen++;
                UartCli_Print(echo);
            }
        }
        else
        {
            /* Ignore other control characters */
        }
    }
}

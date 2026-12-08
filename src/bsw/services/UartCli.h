#ifndef UART_CLI_H
#define UART_CLI_H

/*==================================================================================================
 * UartCli.h (BSW Services Layer — Interrupt-Driven Diagnostic CLI over LPUART_6 @ 115200 8N1)
 *
 * Provides interactive serial diagnostics on the FRDM-A-S32K344 OpenSDA Virtual COM Port:
 *   HELP, READ_LIVE, INJECT_FAULT, INJECT_SENSOR_FAULT, READ_DTC, CLEAR_DTC,
 *   CAN_TEST, HANG_TEST, BENCH_REPORT, BENCH_RESET.
 *================================================================================================*/

#include <stdint.h>

/** @brief Creates TX mutex & RX queue, arms LPUART_6 interrupt RX, and prints the boot banner. */
void UartCli_Init(void);

/** @brief Thread-safe blocking UART string transmit (mutex-protected across tasks). */
void UartCli_Print(const char *text);

/** @brief Drains received bytes from the FreeRTOS RX queue and dispatches complete CLI commands. */
void UartCli_Poll(void);

#endif /* UART_CLI_H */

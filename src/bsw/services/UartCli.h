#ifndef UART_CLI_H
#define UART_CLI_H

#include <stdint.h>

void UartCli_Init(void);
void UartCli_Print(const char *text);
void UartCli_Poll(void);

#endif /* UART_CLI_H */

#ifndef UART_H
#define UART_H

#define UART1_RXD 1
#define UART1_TXD 0
#define UART0_RXD 20
#define UART0_TXD 21
#define UART_TIMEOUT_CHAR 4

#include "esp_log.h"

void uart0Init();
void uart0_send(uint8_t *data,uint32_t length);
void uart1_send(uint8_t *data,uint32_t length);

#endif
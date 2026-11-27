#pragma once
#include <stdint.h>

void uart_init(uint32_t baud);          /* UART0 (consola USB) */
void uart_putc(char c);                 /* bloqueante si la FIFO esta llena */
void uart_write(const char *buf, uint32_t n);
int  uart_read(void);                   /* -1 si no hay dato (no bloqueante) */

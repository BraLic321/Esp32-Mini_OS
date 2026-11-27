#include "uart.h"
#include "soc.h"

#define UART0_BASE   0x3FF40000u
#define UART_FIFO    (UART0_BASE + 0x00)
#define UART_CLKDIV  (UART0_BASE + 0x14)
#define UART_STATUS  (UART0_BASE + 0x1C)   /* [7:0] RX count, [23:16] TX count */

void uart_init(uint32_t baud)
{
    /* La ROM ya deja UART0 a 115200. Solo se reprograma si se pide otra velocidad. */
    if (baud != 115200u) {
        uint32_t d16 = (g_cpu_hz * 16u) / baud;
        REG32(UART_CLKDIV) = (d16 >> 4) | ((d16 & 0xFu) << 20);
    }
}

void uart_putc(char c)
{
    while (((REG32(UART_STATUS) >> 16) & 0xFFu) >= 120u) {}
    REG32(UART_FIFO) = (uint8_t)c;
}

void uart_write(const char *buf, uint32_t n)
{
    while (n--) uart_putc(*buf++);
}

int uart_read(void)
{
    if ((REG32(UART_STATUS) & 0xFFu) == 0) return -1;
    return (int)(REG32(UART_FIFO) & 0xFFu);
}

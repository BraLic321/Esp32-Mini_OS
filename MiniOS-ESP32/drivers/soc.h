#pragma once
#include <stdint.h>

#define REG32(a)  (*(volatile uint32_t *)(a))
#define BIT(n)    (1u << (n))

extern uint32_t g_cpu_hz;       /* frecuencia del CPU/APB (XTAL tras el arranque de la ROM) */

void soc_init(void);            /* desactiva watchdogs y detecta el cristal */
void soc_reset(void);           /* reinicio por software */

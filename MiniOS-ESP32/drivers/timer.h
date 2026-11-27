#pragma once
#include <stdint.h>

extern volatile uint32_t g_ticks;        /* ticks del sistema (1 tick = 1 ms) */

void     timer_init(uint32_t hz);        /* programa CCOMPARE0 */
void     timer_enable(void);             /* habilita la interrupcion en INTENABLE */
void     timer_isr(void);                /* llamada desde el kernel en cada tick */
uint32_t timer_cycles(void);             /* contador de ciclos CCOUNT */
void     timer_delay_us(uint32_t us);    /* espera activa */

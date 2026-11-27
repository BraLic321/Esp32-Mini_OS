#include "timer.h"
#include "soc.h"
#include "xtensa.h"

volatile uint32_t g_ticks;
static uint32_t s_period, s_next;

void timer_init(uint32_t hz)
{
    s_period = g_cpu_hz / hz;
    s_next = XT_RSR(ccount) + s_period;
    XT_WSR(ccompare0, s_next);
}

void timer_enable(void)
{
    uint32_t en = XT_RSR(intenable);
    XT_WSR(intenable, en | BIT(IRQ_TIMER0));
}

void timer_isr(void)
{
    g_ticks++;
    s_next += s_period;
    if ((int32_t)(s_next - XT_RSR(ccount)) < 2000)     /* si vamos tarde, resincroniza */
        s_next = XT_RSR(ccount) + s_period;
    XT_WSR(ccompare0, s_next);                         /* escribir CCOMPARE limpia la IRQ */
}

uint32_t timer_cycles(void) { return XT_RSR(ccount); }

void timer_delay_us(uint32_t us)
{
    uint32_t t0 = XT_RSR(ccount), n = us * (g_cpu_hz / 1000000u);
    while ((XT_RSR(ccount) - t0) < n) {}
}

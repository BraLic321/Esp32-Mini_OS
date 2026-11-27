#include "soc.h"

#define WDT_KEY            0x50D83AA1u
#define RTC_CNTL_OPTIONS0  0x3FF48000u
#define RTC_WDTCONFIG0     0x3FF4808Cu
#define RTC_WDTWPROTECT    0x3FF480A4u
#define RTC_XTAL_FREQ_REG  0x3FF480C0u     /* RTC_CNTL_STORE4: MHz del cristal (lo guarda la ROM) */
#define TG0_WDTCONFIG0     0x3FF5F048u
#define TG0_WDTWPROTECT    0x3FF5F064u
#define TG1_WDTCONFIG0     0x3FF60048u
#define TG1_WDTWPROTECT    0x3FF60064u

/* Si el parpadeo/uptime van al doble o a la mitad, fuerza aqui la frecuencia real */
#define CPU_HZ_OVERRIDE    0u

uint32_t g_cpu_hz = 40000000u;

static void wdt_off(uint32_t cfg, uint32_t prot)
{
    REG32(prot) = WDT_KEY;
    REG32(cfg)  = 0;
    REG32(prot) = 0;
}

void soc_init(void)
{
    wdt_off(RTC_WDTCONFIG0, RTC_WDTWPROTECT);
    wdt_off(TG0_WDTCONFIG0, TG0_WDTWPROTECT);
    wdt_off(TG1_WDTCONFIG0, TG1_WDTWPROTECT);

    uint32_t v = REG32(RTC_XTAL_FREQ_REG);
    uint32_t mhz = v & 0xFFFFu;
    if (mhz == ((v >> 16) & 0xFFFFu) && (mhz == 26u || mhz == 40u))
        g_cpu_hz = mhz * 1000000u;
    if (CPU_HZ_OVERRIDE) g_cpu_hz = CPU_HZ_OVERRIDE;
}

void soc_reset(void)
{
    REG32(RTC_CNTL_OPTIONS0) |= BIT(31);    /* SW_SYS_RST */
    for (;;) {}
}

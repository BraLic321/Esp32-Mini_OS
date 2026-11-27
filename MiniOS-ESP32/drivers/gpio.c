#include "gpio.h"
#include "soc.h"

#define GPIO_BASE          0x3FF44000u
#define GPIO_OUT_REG       (GPIO_BASE + 0x04)
#define GPIO_OUT_W1TS      (GPIO_BASE + 0x08)
#define GPIO_OUT_W1TC      (GPIO_BASE + 0x0C)
#define GPIO_ENABLE_W1TS   (GPIO_BASE + 0x24)
#define GPIO_ENABLE_W1TC   (GPIO_BASE + 0x28)
#define GPIO_IN_REG        (GPIO_BASE + 0x3C)
#define GPIO_IN1_REG       (GPIO_BASE + 0x40)
#define GPIO_FUNC_OUT_SEL(n) (GPIO_BASE + 0x530u + 4u * (n))
#define IO_MUX_BASE        0x3FF49000u

/* Offset del registro IO_MUX de cada pin (0 = no soportado; se excluyen UART0 y flash) */
static const uint8_t iomux_off[40] = {
    [0] = 0x44, [2] = 0x40, [4] = 0x48, [5] = 0x6C,
    [12] = 0x34, [13] = 0x38, [14] = 0x30, [15] = 0x3C,
    [16] = 0x4C, [17] = 0x50, [18] = 0x70, [19] = 0x74,
    [21] = 0x7C, [22] = 0x80, [23] = 0x8C,
    [25] = 0x24, [26] = 0x28, [27] = 0x2C,
    [32] = 0x1C, [33] = 0x20, [34] = 0x14, [35] = 0x18, [36] = 0x04, [39] = 0x10,
};

int gpio_mode(int pin, gpio_mode_t m)
{
    if (pin < 0 || pin > 39 || !iomux_off[pin]) return -1;
    volatile uint32_t *mux = (volatile uint32_t *)(IO_MUX_BASE + iomux_off[pin]);
    uint32_t v = (2u << 12);                        /* MCU_SEL = funcion GPIO */
    if (m == GPIO_OUTPUT) {
        if (pin >= 32) return -1;
        *mux = v | (2u << 10);
        REG32(GPIO_FUNC_OUT_SEL(pin)) = 0x100;      /* salida simple (registro GPIO_OUT) */
        REG32(GPIO_ENABLE_W1TS) = BIT(pin);
    } else {
        v |= BIT(9);                                /* FUN_IE: habilita entrada */
        if (m == GPIO_INPUT_PULLUP)   v |= BIT(8);
        if (m == GPIO_INPUT_PULLDOWN) v |= BIT(7);
        *mux = v;
        if (pin < 32) REG32(GPIO_ENABLE_W1TC) = BIT(pin);
    }
    return 0;
}

void gpio_write(int pin, int level)
{
    if (pin < 0 || pin > 31) return;
    REG32(level ? GPIO_OUT_W1TS : GPIO_OUT_W1TC) = BIT(pin);
}

void gpio_toggle(int pin)
{
    if (pin < 0 || pin > 31) return;
    gpio_write(pin, !(REG32(GPIO_OUT_REG) & BIT(pin)));
}

int gpio_read(int pin)
{
    if (pin < 0 || pin > 39) return 0;
    if (pin < 32) return (REG32(GPIO_IN_REG) >> pin) & 1u;
    return (REG32(GPIO_IN1_REG) >> (pin - 32)) & 1u;
}

#pragma once
#include <stdint.h>

typedef enum { GPIO_OUTPUT, GPIO_INPUT, GPIO_INPUT_PULLUP, GPIO_INPUT_PULLDOWN } gpio_mode_t;

int  gpio_mode(int pin, gpio_mode_t m);   /* 0 ok, -1 pin no soportado */
void gpio_write(int pin, int level);      /* salidas: pines 0..31 */
void gpio_toggle(int pin);
int  gpio_read(int pin);

#pragma once
#include <stdint.h>

#define STACK_GUARD  128u        /* zona guarda al fondo de cada pila (bytes) */

uint32_t *stack_alloc(uint32_t usable_bytes);                 /* bloque = guarda + util, relleno 0xA5 */
int       stack_overflowed(const uint32_t *base, uint32_t usable, uint32_t frame_addr);
uint32_t  stack_used(const uint32_t *base, uint32_t usable);  /* marca de agua maxima */

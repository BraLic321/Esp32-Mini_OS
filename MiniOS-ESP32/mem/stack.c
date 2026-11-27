/* Pilas por tarea con deteccion de desbordamiento (sin MPU: deteccion a posteriori).
 * - La pila se rellena con 0xA5A5A5A5 para medir la marca de agua.
 * - Los primeros STACK_GUARD bytes son una zona guarda: si se modifican, o si el
 *   marco de contexto guardado cae dentro de ella, hubo desbordamiento. */
#include "stack.h"
#include "heap.h"

#define FILL 0xA5A5A5A5u

uint32_t *stack_alloc(uint32_t usable)
{
    uint32_t total = usable + STACK_GUARD;
    uint32_t *b = heap_alloc(total);
    if (!b) return 0;
    for (uint32_t i = 0; i < total / 4; i++) b[i] = FILL;
    return b;
}

int stack_overflowed(const uint32_t *base, uint32_t usable, uint32_t frame_addr)
{
    (void)usable;
    if (frame_addr < (uint32_t)base + STACK_GUARD) return 1;
    for (uint32_t i = 0; i < STACK_GUARD / 4; i++)
        if (base[i] != FILL) return 1;
    return 0;
}

uint32_t stack_used(const uint32_t *base, uint32_t usable)
{
    const uint32_t *p = base + STACK_GUARD / 4;
    uint32_t free_w = 0;
    while (free_w < usable / 4 && p[free_w] == FILL) free_w++;
    return usable - free_w * 4;
}

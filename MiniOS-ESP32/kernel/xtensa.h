#pragma once
/* Acceso a registros especiales del Xtensa LX6 e interrupciones */
#include <stdint.h>

#define XT_RSR(reg) ({ uint32_t _v; __asm__ volatile("rsr." #reg " %0" : "=a"(_v)); _v; })
#define XT_WSR(reg, val) do { uint32_t _w = (val); __asm__ volatile("wsr." #reg " %0; esync" :: "a"(_w)); } while (0)

#define IRQ_TIMER0  6          /* CCOMPARE0: interrupcion interna nivel 1 */

/* Seccion critica: sube INTLEVEL a 15 y devuelve el PS anterior */
static inline uint32_t irq_save(void)
{
    uint32_t old;
    __asm__ volatile("rsil %0, 15" : "=a"(old) :: "memory");
    return old;
}
static inline void irq_restore(uint32_t old)
{
    __asm__ volatile("wsr.ps %0; rsync" :: "a"(old) : "memory");
}

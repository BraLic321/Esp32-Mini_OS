#pragma once
#include "pcb.h"

#define TICK_HZ          1000
#define EXC_SYSCALL      1
#define EXC_LEVEL1_INT   4

extern pcb_t     g_tasks[MAX_TASKS];
extern pcb_t    *g_current;
extern uint32_t  g_switches;
extern uint8_t  *const g_kstack_top;   /* pila propia del kernel (usada por context.S) */

void kernel_init(void);
void kernel_start(void) __attribute__((noreturn));
int  kernel_running(void);
uint32_t *kernel_exc_dispatch(uint32_t *frame, uint32_t cause);
void kernel_double_fault(void);

/* context.S */
void _os_first_run(uint32_t *sp) __attribute__((noreturn));

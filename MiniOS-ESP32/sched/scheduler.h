#pragma once
#include "pcb.h"

enum { SCHED_RR = 0, SCHED_PRIO = 1, SCHED_PRIO_NP = 2 };

typedef struct sched_algo {
    int         id;
    const char *name;
    pcb_t *(*pick)(pcb_t *cur);     /* elige la siguiente tarea (cur puede ser NULL) */
    int    (*check)(pcb_t *cur);    /* 1 = hay que cambiar de tarea ahora */
} sched_algo_t;

extern const sched_algo_t sched_rr, sched_prio, sched_prio_np;
extern const sched_algo_t *g_algo;
extern uint32_t g_quantum;          /* quantum en ticks (ms) */

int         sched_select(int id);
const char *sched_name(void);
int         sched_max_ready_prio(void);   /* -1 si no hay tareas listas */

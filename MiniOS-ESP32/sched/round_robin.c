/* Round Robin con quantum configurable (g_quantum, en ms). Ignora prioridades.
 * La tarea idle (indice 0) solo corre si no hay nadie listo. */
#include "scheduler.h"
#include "kernel.h"

static pcb_t *rr_pick(pcb_t *cur)
{
    int start = cur ? cur->id : 0;
    for (int i = 1; i <= MAX_TASKS; i++) {
        int idx = (start + i) % MAX_TASKS;
        if (idx != 0 && g_tasks[idx].state == TASK_READY) return &g_tasks[idx];
    }
    return &g_tasks[0];
}

static int rr_check(pcb_t *cur)
{
    if (cur->state != TASK_RUNNING) return 1;
    if (cur == &g_tasks[0]) return sched_max_ready_prio() > 0;   /* idle cede ante cualquiera */
    return cur->quantum_left == 0;
}

const sched_algo_t sched_rr = { SCHED_RR, "Round Robin", rr_pick, rr_check };

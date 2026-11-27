/* Planificacion por prioridades (mayor numero = mayor prioridad).
 *  - sched_prio:    con expropiacion; entre iguales rota por quantum.
 *  - sched_prio_np: sin expropiacion; la tarea corre hasta bloquearse o terminar. */
#include "scheduler.h"
#include "kernel.h"

static pcb_t *prio_pick(pcb_t *cur)
{
    int start = cur ? cur->id : 0;
    pcb_t *best = 0;
    for (int i = 1; i <= MAX_TASKS; i++) {
        pcb_t *p = &g_tasks[(start + i) % MAX_TASKS];
        if (p->state != TASK_READY) continue;
        if (!best || p->prio > best->prio) best = p;      /* empates: el primero tras cur */
    }
    return best ? best : &g_tasks[0];
}

static int prio_check(pcb_t *cur)
{
    if (cur->state != TASK_RUNNING) return 1;
    int m = sched_max_ready_prio();
    if (m > (int)cur->prio) return 1;                              /* expropia */
    if (m == (int)cur->prio && cur->quantum_left == 0) return 1;   /* rota entre iguales */
    return 0;
}

static int prio_np_check(pcb_t *cur)
{
    if (cur->state != TASK_RUNNING) return 1;
    if (cur->prio == PRIO_IDLE && sched_max_ready_prio() > 0) return 1;
    return 0;
}

const sched_algo_t sched_prio    = { SCHED_PRIO,    "Prioridades (expropiativo)",    prio_pick, prio_check };
const sched_algo_t sched_prio_np = { SCHED_PRIO_NP, "Prioridades (no expropiativo)", prio_pick, prio_np_check };

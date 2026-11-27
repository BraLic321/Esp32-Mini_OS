#include "scheduler.h"
#include "kernel.h"

const sched_algo_t *g_algo = &sched_rr;
uint32_t g_quantum = 10;

int sched_select(int id)
{
    switch (id) {
    case SCHED_RR:      g_algo = &sched_rr;      break;
    case SCHED_PRIO:    g_algo = &sched_prio;    break;
    case SCHED_PRIO_NP: g_algo = &sched_prio_np; break;
    default: return -1;
    }
    return 0;
}

const char *sched_name(void) { return g_algo->name; }

int sched_max_ready_prio(void)
{
    int m = -1;
    for (int i = 0; i < MAX_TASKS; i++)
        if (g_tasks[i].state == TASK_READY && (int)g_tasks[i].prio > m)
            m = g_tasks[i].prio;
    return m;
}

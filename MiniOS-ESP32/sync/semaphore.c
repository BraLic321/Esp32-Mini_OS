#include "semaphore.h"
#include "kernel.h"
#include "task.h"

void sem_init(sem_t *s, int32_t initial) { s->count = initial; s->wq = 0; }

int ksem_wait(sem_t *s)
{
    if (s->count > 0) { s->count--; return 0; }
    task_block(g_current, BLK_SEM, &s->wq, s);
    return 1;
}

void ksem_post(sem_t *s)
{
    pcb_t *p = wq_pop(&s->wq);          /* despierta al de mayor prioridad (FIFO entre iguales) */
    if (p) task_wake(p); else s->count++;
}

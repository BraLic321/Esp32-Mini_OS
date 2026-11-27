#include "mutex.h"
#include "kernel.h"
#include "task.h"

void mutex_init(mutex_t *m) { m->owner = 0; m->wq = 0; }

int kmutex_lock(mutex_t *m)
{
    pcb_t *cur = g_current;
    if (!m->owner) { m->owner = cur; return 0; }
    if (m->owner == cur) return -1;                 /* bloqueo recursivo: no soportado */
    task_block(cur, BLK_MUTEX, &m->wq, m);          /* al despertar ya sera el dueno */
    return 0;
}

int kmutex_unlock(mutex_t *m)
{
    if (m->owner != g_current) return -1;
    pcb_t *p = wq_pop(&m->wq);
    m->owner = p;                                   /* traspaso directo */
    if (p) task_wake(p);
    return 0;
}

void kmutex_release_if_owner(mutex_t *m, pcb_t *p)
{
    if (m->owner != p) return;
    pcb_t *n = wq_pop(&m->wq);
    m->owner = n;
    if (n) task_wake(n);
}

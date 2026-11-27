#include "syscall.h"
#include "kernel.h"
#include "task.h"
#include "scheduler.h"
#include "heap.h"
#include "klib.h"
#include "timer.h"

mutex_t g_console_mx;
void os_console_init(void) { mutex_init(&g_console_mx); }

/* ================= lado kernel: despacho de llamadas ================= */
int syscall_handle(uint32_t *f)
{
    pcb_t *cur = g_current;
    uint32_t n = f[F_A(2)], a = f[F_A(3)], b = f[F_A(4)];
    int32_t ret = 0;
    int force = 0;

    switch (n) {
    case SYS_YIELD:   force = 1; break;
    case SYS_SLEEP:
        if (a == 0) { force = 1; break; }
        cur->wake_tick = g_ticks + a;
        task_block(cur, BLK_SLEEP, 0, 0);
        break;
    case SYS_EXIT:    task_terminate(cur); break;
    case SYS_CREATE: {
        const task_params_t *tp = (const task_params_t *)a;
        ret = task_create_k(tp->name, tp->fn, tp->arg, tp->prio, tp->stack_bytes);
        break; }
    case SYS_KILL:    ret = task_kill_k((int)a); break;
    case SYS_GETID:   ret = cur->id; break;
    case SYS_TICKS:   ret = (int32_t)g_ticks; break;
    case SYS_SEM_WAIT:      ksem_wait((sem_t *)a); break;
    case SYS_SEM_POST:      ksem_post((sem_t *)a); break;
    case SYS_MUTEX_LOCK:    ret = kmutex_lock((mutex_t *)a); break;
    case SYS_MUTEX_UNLOCK:  ret = kmutex_unlock((mutex_t *)a); break;
    case SYS_Q_SEND:        kqueue_send((queue_t *)a, b); break;
    case SYS_Q_RECV: {
        uint32_t m;
        if (kqueue_recv((queue_t *)a, &m) == 0) ret = (int32_t)m;   /* si bloquea, se rellena al despertar */
        break; }
    case SYS_SCHED_SET:     ret = sched_select((int)a); break;
    case SYS_QUANTUM_SET:   g_quantum = a ? a : 1; break;
    default: ret = -1; break;
    }
    f[F_A(2)] = (uint32_t)ret;                  /* valor de retorno en a2 */
    return force;
}

/* ================= lado usuario: envoltorios ================= */
int os_create_task(const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes)
{
    task_params_t tp = { name, fn, arg, prio, stack_bytes };
    return (int)os_syscall(SYS_CREATE, (uint32_t)&tp, 0, 0);
}
void os_sleep(uint32_t ms)          { os_syscall(SYS_SLEEP, ms, 0, 0); }
void os_yield(void)                 { os_syscall(SYS_YIELD, 0, 0, 0); }
void os_exit(void)                  { os_syscall(SYS_EXIT, 0, 0, 0); for (;;) {} }
int  os_kill(int id)                { return (int)os_syscall(SYS_KILL, (uint32_t)id, 0, 0); }
int  os_getpid(void)                { return (int)os_syscall(SYS_GETID, 0, 0, 0); }
uint32_t os_ticks(void)             { return (uint32_t)os_syscall(SYS_TICKS, 0, 0, 0); }
int  os_sched_select(int algo)      { return (int)os_syscall(SYS_SCHED_SET, (uint32_t)algo, 0, 0); }
void os_set_quantum(uint32_t ms)    { os_syscall(SYS_QUANTUM_SET, ms, 0, 0); }
void *os_malloc(uint32_t n)         { return heap_alloc(n); }
void os_free(void *p)               { heap_free(p); }

int  sem_wait(sem_t *s)             { return (int)os_syscall(SYS_SEM_WAIT, (uint32_t)s, 0, 0); }
void sem_signal(sem_t *s)           { os_syscall(SYS_SEM_POST, (uint32_t)s, 0, 0); }
int  mutex_lock(mutex_t *m)         { return (int)os_syscall(SYS_MUTEX_LOCK, (uint32_t)m, 0, 0); }
int  mutex_unlock(mutex_t *m)       { return (int)os_syscall(SYS_MUTEX_UNLOCK, (uint32_t)m, 0, 0); }
int  queue_send(queue_t *q, uint32_t msg) { return (int)os_syscall(SYS_Q_SEND, (uint32_t)q, msg, 0); }
uint32_t queue_recv(queue_t *q)     { return (uint32_t)os_syscall(SYS_Q_RECV, (uint32_t)q, 0, 0); }

void os_printf(const char *fmt, ...)
{
    va_list ap;
    int locked = kernel_running();
    va_start(ap, fmt);
    if (locked) mutex_lock(&g_console_mx);
    kvprintf(kputc, fmt, ap);
    if (locked) mutex_unlock(&g_console_mx);
    va_end(ap);
}

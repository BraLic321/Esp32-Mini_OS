#pragma once
/* API del kernel (llamadas al sistema). El codigo de usuario solo usa estas
 * funciones; cada una ejecuta la instruccion 'syscall' que entra al kernel. */
#include "pcb.h"
#include "semaphore.h"
#include "mutex.h"
#include "queue.h"

enum {
    SYS_YIELD = 0, SYS_SLEEP, SYS_EXIT, SYS_CREATE, SYS_KILL, SYS_GETID, SYS_TICKS,
    SYS_SEM_WAIT, SYS_SEM_POST, SYS_MUTEX_LOCK, SYS_MUTEX_UNLOCK,
    SYS_Q_SEND, SYS_Q_RECV, SYS_SCHED_SET, SYS_QUANTUM_SET
};

typedef struct {
    const char *name; task_fn fn; void *arg; uint8_t prio; uint32_t stack_bytes;
} task_params_t;

/* ---- lado usuario ---- */
static inline int32_t os_syscall(uint32_t n, uint32_t a, uint32_t b, uint32_t c)
{
    register uint32_t r2 __asm__("a2") = n;
    register uint32_t r3 __asm__("a3") = a;
    register uint32_t r4 __asm__("a4") = b;
    register uint32_t r5 __asm__("a5") = c;
    __asm__ volatile("syscall" : "+r"(r2) : "r"(r3), "r"(r4), "r"(r5) : "memory");
    return (int32_t)r2;
}

int      os_create_task(const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes);
void     os_sleep(uint32_t ms);
void     os_yield(void);
void     os_exit(void) __attribute__((noreturn));
int      os_kill(int id);
int      os_getpid(void);
uint32_t os_ticks(void);
int      os_sched_select(int algo);
void     os_set_quantum(uint32_t ms);
void    *os_malloc(uint32_t n);
void     os_free(void *p);
void     os_printf(const char *fmt, ...);        /* salida serializada con mutex */

int      sem_wait(sem_t *s);
void     sem_signal(sem_t *s);
int      mutex_lock(mutex_t *m);
int      mutex_unlock(mutex_t *m);
int      queue_send(queue_t *q, uint32_t msg);   /* bloquea si esta llena */
uint32_t queue_recv(queue_t *q);                 /* bloquea si esta vacia */

/* ---- lado kernel ---- */
extern mutex_t g_console_mx;
void os_console_init(void);
int  syscall_handle(uint32_t *frame);            /* 1 = forzar replanificacion */

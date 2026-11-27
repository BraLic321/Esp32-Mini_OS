#include "task.h"
#include "kernel.h"
#include "syscall.h"
#include "heap.h"
#include "stack.h"
#include "klib.h"
#include "timer.h"
#include "xtensa.h"

#define MIN_STACK 512u

pcb_t g_tasks[MAX_TASKS];
pcb_t *g_current;

/* Si la funcion de la tarea retorna, entra aqui (a0 del contexto inicial) */
static void task_return(void) { os_exit(); }

static void free_stack(pcb_t *p)
{
    if (p->stack_base) { void *s = p->stack_base; p->stack_base = 0; heap_free(s); }
}

int task_create_at(int idx, const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes)
{
    pcb_t *p = &g_tasks[idx];
    free_stack(p);
    if (stack_bytes < MIN_STACK) stack_bytes = MIN_STACK;
    stack_bytes = (stack_bytes + 15u) & ~15u;
    uint32_t *stk = stack_alloc(stack_bytes);
      if (!stk) { kprintf("[task] sin memoria para '%s' (%u bytes)\n", name, stack_bytes); return -1; }
    if (idx != 0) { if (prio < 1) prio = 1; if (prio > PRIO_MAX) prio = PRIO_MAX; }

    memset(p, 0, sizeof *p);
    p->id = (uint8_t)idx;
    p->prio = prio;
    p->state = TASK_NEW;
    strncpy(p->name, name, TASK_NAME_LEN - 1);
    p->entry = fn; p->arg = arg;
    p->stack_base = stk; p->stack_size = stack_bytes;
    p->created_tick = g_ticks;

    /* Contexto inicial: al "restaurarlo" la tarea arranca en fn(arg) */
    uint32_t top = ((uint32_t)stk + STACK_GUARD + stack_bytes) & ~15u;
    uint32_t *f = (uint32_t *)(top - CTX_BYTES);
    memset(f, 0, CTX_BYTES);
    f[F_PC]    = (uint32_t)fn;
    f[F_A(0)]  = (uint32_t)task_return;
    f[F_A(1)]  = top;
    f[F_A(2)]  = (uint32_t)arg;
    p->sp = f;

    p->state = TASK_READY;                      /* NEW -> READY (admision) */
    return idx;
}

int task_create_k(const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes)
{
  //  kprintf("[task] crear '%s'\n", name);
    for (int i = 1; i < MAX_TASKS; i++) {
        pcb_t *p = &g_tasks[i];
        uint32_t st = p->state;
//        kprintf("  slot %d addr=%08x st=%u\n", i, (uint32_t)p, st);
        if (st == TASK_UNUSED || (st == TASK_TERMINATED && p != g_current)) {
            int r = task_create_at(i, name, fn, arg, prio, stack_bytes);
            kprintf("[task] '%s' -> slot %d\n", name, r);
            return r;
        }
    }
    kprintf("[task] sin ranura libre para '%s'\n", name);
    return -1;
}

void task_terminate(pcb_t *p)
{
    wq_remove(p);
    p->state = TASK_TERMINATED;
    p->block = BLK_NONE;
    kmutex_release_if_owner(&g_console_mx, p);    /* no dejar la consola bloqueada */
    if (p != g_current) free_stack(p);            /* la propia tarea se libera en idle (task_reap) */
}

int task_kill_k(int id)
{
    if (id <= 0 || id >= MAX_TASKS) return -1;
    pcb_t *p = &g_tasks[id];
    if (p->state == TASK_UNUSED || p->state == TASK_TERMINATED) return -1;
    task_terminate(p);
    return 0;
}

void task_reap(void)
{
    for (int i = 1; i < MAX_TASKS; i++) {
        pcb_t *p = &g_tasks[i];
        if (p->state == TASK_TERMINATED && p != g_current) free_stack(p);
    }
}

void task_block(pcb_t *p, uint8_t why, pcb_t **q, void *obj)
{
    p->state = TASK_BLOCKED;
    p->block = why;
    p->wait_obj = obj;
    if (q) wq_push(q, p);
}

void task_wake(pcb_t *p)
{
    wq_remove(p);
    p->state = TASK_READY;
    p->block = BLK_NONE;
    p->wait_obj = 0;
}

int task_snapshot(int id, pcb_t *out)
{
    if (id < 0 || id >= MAX_TASKS) return 0;
    uint32_t f = irq_save();
    *out = g_tasks[id];
    irq_restore(f);
    return out->state != TASK_UNUSED;
}

const char *task_state_name(uint8_t s)
{
    switch (s) {
    case TASK_NEW:        return "NUEVO";
    case TASK_READY:      return "LISTO";
    case TASK_RUNNING:    return "EJEC";
    case TASK_BLOCKED:    return "BLOQ";
    case TASK_TERMINATED: return "TERM";
    default:              return "-";
    }
}

const char *task_block_name(uint8_t b)
{
    switch (b) {
    case BLK_SLEEP:    return "sleep";
    case BLK_SEM:      return "sem";
    case BLK_MUTEX:    return "mutex";
    case BLK_QUEUE_RX: return "q-rx";
    case BLK_QUEUE_TX: return "q-tx";
    default:           return "-";
    }
}

void wq_push(pcb_t **q, pcb_t *p)
{
    p->wait_next = 0; p->wait_q = q;
    pcb_t **pp = q;
    while (*pp) pp = &(*pp)->wait_next;
    *pp = p;
}

pcb_t *wq_pop(pcb_t **q)
{
    if (!*q) return 0;
    pcb_t **best = q;
    for (pcb_t **pp = &(*q)->wait_next; *pp; pp = &(*pp)->wait_next)
        if ((*pp)->prio > (*best)->prio) best = pp;
    pcb_t *p = *best;
    *best = p->wait_next;
    p->wait_next = 0; p->wait_q = 0;
    return p;
}

void wq_remove(pcb_t *p)
{
    if (!p->wait_q) return;
    pcb_t **pp = p->wait_q;
    while (*pp && *pp != p) pp = &(*pp)->wait_next;
    if (*pp) *pp = p->wait_next;
    p->wait_next = 0; p->wait_q = 0;
}

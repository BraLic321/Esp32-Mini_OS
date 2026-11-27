/* Nucleo: despachador de excepciones, tick del sistema y cambio de contexto. */
#include "kernel.h"
#include "task.h"
#include "scheduler.h"
#include "syscall.h"
#include "timer.h"
#include "stack.h"
#include "klib.h"
#include "xtensa.h"
#include "soc.h"

#define KSTACK_BYTES 2048
static uint8_t kstack[KSTACK_BYTES] __attribute__((aligned(16)));
uint8_t *const g_kstack_top = kstack + KSTACK_BYTES;

uint32_t g_switches;
static int s_running;

int kernel_running(void) { return s_running; }

/* Tarea idle: tarea 0, prioridad minima. Recupera pilas y duerme hasta la proxima IRQ. */
static void idle_task(void *arg)
{
    (void)arg;
    for (;;) { task_reap(); __asm__ volatile("waiti 0"); }
}

void kernel_init(void)
{
    memset(g_tasks, 0, sizeof g_tasks);
    sched_select(SCHED_RR);
    task_create_at(0, "idle", idle_task, 0, PRIO_IDLE, 1024);
}

void kernel_start(void)
{
    pcb_t *first = g_algo->pick(0);
    first->state = TASK_RUNNING;
    first->quantum_left = g_quantum;
    first->switches++;
    g_current = first;
    s_running = 1;
    //kprintf("Primera tarea: %s id=%d pc=%08x sp=%08x a1=%08x\n", first->name, first->id,
 //           first->sp[F_PC], (uint32_t)first->sp, first->sp[F_A(1)]);
        for (int i = 0; i < MAX_TASKS; i++)
        if (g_tasks[i].state)
//    kprintf("  slot %d %s estado=%d prio=%d\n", i, g_tasks[i].name, g_tasks[i].state, g_tasks[i].prio);        
    timer_init(TICK_HZ);
    timer_enable();                         /* con PS.EXCM=1 aun no se atiende */
    _os_first_run(first->sp);               /* 'rfe' habilita interrupciones y salta a la tarea */
}

/* ---- tick: se ejecuta con cada interrupcion de CCOMPARE0 ---- */
static void kernel_tick(void)
{
    timer_isr();
     //   { static int n; if (n < 5) { n++; kprintf("[tick] %u\n", g_ticks); } }
    pcb_t *cur = g_current;
    cur->cpu_ticks++;
    if (cur->quantum_left) cur->quantum_left--;
    for (int i = 1; i < MAX_TASKS; i++) {
        pcb_t *p = &g_tasks[i];
        if (p->state == TASK_BLOCKED && p->block == BLK_SLEEP &&
            (int32_t)(g_ticks - p->wake_tick) >= 0)
            task_wake(p);
    }
}

static void check_stack(pcb_t *cur, uint32_t *frame)
{
    if (cur == &g_tasks[0]) return;
    if (stack_overflowed(cur->stack_base, cur->stack_size, (uint32_t)frame)) {
        kprintf("\n[KERNEL] DESBORDAMIENTO DE PILA en tarea %d '%s' -> terminada\n", cur->id, cur->name);
        task_terminate(cur);
    }
}

/* ---- cambio de contexto: guarda sp de la saliente y devuelve el de la entrante ---- */
static uint32_t *kernel_switch(uint32_t *frame)
{
    pcb_t *cur = g_current;
    cur->sp = frame;
    if (cur->state == TASK_RUNNING) cur->state = TASK_READY;
    pcb_t *next = g_algo->pick(cur);
    if (next != cur) {
        next->switches++;
        g_switches++;
        next->quantum_left = g_quantum;
    } else if (cur->quantum_left == 0) {
        cur->quantum_left = g_quantum;
    }
    next->state = TASK_RUNNING;
    g_current = next;
    return next->sp;
}

static const char *cause_name(uint32_t c)
{
    switch (c) {
    case 0:  return "IllegalInstruction";
    case 2:  return "InstructionFetchError";
    case 3:  return "LoadStoreError";
    case 6:  return "IntegerDivideByZero";
    case 9:  return "LoadStoreAlignment";
    case 28: return "LoadProhibited";
    case 29: return "StoreProhibited";
    default: return "?";
    }
}

static void kernel_panic(uint32_t *f, uint32_t cause)
{
    kprintf("\n*** KERNEL PANIC *** causa=%u (%s) tarea='%s'\n", cause, cause_name(cause), g_current->name);
    kprintf("PC=%08x EXCVADDR=%08x SP=%08x\n", f[F_PC], XT_RSR(excvaddr), f[F_A(1)]);
    for (int i = 0; i < 16; i += 4)
        kprintf("a%d=%08x a%d=%08x a%d=%08x a%d=%08x\n",
                i, f[F_A(i)], i + 1, f[F_A(i + 1)], i + 2, f[F_A(i + 2)], i + 3, f[F_A(i + 3)]);
    for (;;) {}
}

void kernel_double_fault(void)
{
    kprintf("\n*** EXCEPCION DOBLE *** DEPC=%08x EXCCAUSE=%u EXCVADDR=%08x EPC1=%08x\n",
            XT_RSR(depc), XT_RSR(exccause), XT_RSR(excvaddr), XT_RSR(epc1));
    for (;;) {}
}

/* Punto unico de entrada desde context.S (corre en la pila del kernel, atomico). */
uint32_t *kernel_exc_dispatch(uint32_t *frame, uint32_t cause)
{
    pcb_t *cur = g_current;
    int force = 0;

    if (cause != EXC_SYSCALL && cause != EXC_LEVEL1_INT) kernel_panic(frame, cause);

    check_stack(cur, frame);

    if (cause == EXC_SYSCALL) {
        frame[F_PC] += 3;
        uint32_t st0 = cur->state;
        if (st0 != TASK_TERMINATED) force = syscall_handle(frame);
    } else {
        uint32_t pend = XT_RSR(interrupt) & XT_RSR(intenable);
        if (pend & BIT(IRQ_TIMER0)) kernel_tick();
    }

   if (force || cur->state != TASK_RUNNING || g_algo->check(cur))
        return kernel_switch(frame);
    return frame;
}
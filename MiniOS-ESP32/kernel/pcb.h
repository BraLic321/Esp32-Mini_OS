#pragma once
#include <stdint.h>

#define MAX_TASKS      16
#define TASK_NAME_LEN  12
#define PRIO_IDLE      0
#define PRIO_MAX       7          /* mayor numero = mayor prioridad */

/* Marco de contexto guardado en la pila de cada tarea (palabras de 32 bits).
 * Debe coincidir con kernel/context.S (offsets en bytes = indice * 4). */
#define F_PC       0
#define F_PS       1
#define F_SAR      2
#define F_LBEG     3
#define F_LEND     4
#define F_LCOUNT   5
#define F_A(n)     (6 + (n))      /* registros a0..a15 */
#define CTX_WORDS  24
#define CTX_BYTES  (CTX_WORDS * 4)

typedef enum {
    TASK_UNUSED = 0, TASK_NEW, TASK_READY, TASK_RUNNING, TASK_BLOCKED, TASK_TERMINATED
} task_state_t;

typedef enum {
    BLK_NONE = 0, BLK_SLEEP, BLK_SEM, BLK_MUTEX, BLK_QUEUE_RX, BLK_QUEUE_TX
} block_reason_t;

typedef void (*task_fn)(void *);

/* Bloque de Control de Proceso (PCB) */
typedef struct pcb {
    uint32_t     *sp;              /* puntero al contexto guardado (marco) */
       uint32_t      id;
    uint32_t      prio;
    uint32_t      state;           /* task_state_t */
    uint32_t      block;           /* block_reason_t */
    char          name[TASK_NAME_LEN];
    task_fn       entry;
    void         *arg;
    uint32_t     *stack_base;      /* bloque de pila (incluye zona guarda) */
    uint32_t      stack_size;      /* bytes utiles */
    uint32_t      quantum_left;    /* ticks restantes del quantum */
    uint32_t      wake_tick;       /* para os_sleep */
    struct pcb   *wait_next;       /* lista de espera */
    struct pcb  **wait_q;
    void         *wait_obj;
    uint32_t      xfer;            /* mensaje en transito (colas) */
    uint32_t      cpu_ticks;       /* ticks de CPU consumidos */
    uint32_t      switches;        /* veces que fue despachada */
    uint32_t      created_tick;
} pcb_t;

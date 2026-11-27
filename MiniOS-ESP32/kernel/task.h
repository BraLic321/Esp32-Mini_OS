#pragma once
#include "pcb.h"

int  task_create_at(int idx, const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes);
int  task_create_k(const char *name, task_fn fn, void *arg, uint8_t prio, uint32_t stack_bytes);
int  task_kill_k(int id);
void task_terminate(pcb_t *p);
void task_block(pcb_t *p, uint8_t why, pcb_t **q, void *obj);
void task_wake(pcb_t *p);
void task_reap(void);
int  task_snapshot(int id, pcb_t *out);            /* copia consistente de un PCB */
const char *task_state_name(uint8_t s);
const char *task_block_name(uint8_t b);

/* colas de espera (lista simple; despierta primero la de mayor prioridad) */
void   wq_push(pcb_t **q, pcb_t *p);
pcb_t *wq_pop(pcb_t **q);
void   wq_remove(pcb_t *p);

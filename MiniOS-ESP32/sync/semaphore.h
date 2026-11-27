#pragma once
#include "pcb.h"

typedef struct { int32_t count; pcb_t *wq; } sem_t;

void sem_init(sem_t *s, int32_t initial);
/* Lado kernel (solo desde contexto de excepcion): 0 = adquirido, 1 = la tarea actual se bloqueo */
int  ksem_wait(sem_t *s);
void ksem_post(sem_t *s);

#pragma once
#include "pcb.h"

typedef struct { pcb_t *owner; pcb_t *wq; } mutex_t;

void mutex_init(mutex_t *m);
int  kmutex_lock(mutex_t *m);                       /* 0 ok (o bloqueado hasta recibirlo), -1 error */
int  kmutex_unlock(mutex_t *m);                     /* -1 si no es el dueno */
void kmutex_release_if_owner(mutex_t *m, pcb_t *p); /* limpieza si el dueno muere */

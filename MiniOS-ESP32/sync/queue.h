#pragma once
#include "pcb.h"

/* Buzon/cola de mensajes de 32 bits (enteros o punteros), con bloqueo */
typedef struct {
    uint32_t *buf;
    uint32_t cap, head, count;
    pcb_t *rx_wq, *tx_wq;
} queue_t;

void queue_init(queue_t *q, uint32_t *storage, uint32_t cap);
int  kqueue_send(queue_t *q, uint32_t msg);        /* 0 ok, 1 bloqueado */
int  kqueue_recv(queue_t *q, uint32_t *out);       /* 0 ok, 1 bloqueado */

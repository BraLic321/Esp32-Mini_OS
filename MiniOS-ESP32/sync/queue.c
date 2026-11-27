#include "queue.h"
#include "kernel.h"
#include "task.h"

void queue_init(queue_t *q, uint32_t *storage, uint32_t cap)
{
    q->buf = storage; q->cap = cap; q->head = q->count = 0;
    q->rx_wq = q->tx_wq = 0;
}

int kqueue_send(queue_t *q, uint32_t msg)
{
    pcb_t *r = wq_pop(&q->rx_wq);
    if (r) {                                        /* hay receptor esperando: entrega directa */
        r->sp[F_A(2)] = msg;                        /* valor de retorno de su queue_recv */
        task_wake(r);
        return 0;
    }
    if (q->count < q->cap) {
        q->buf[(q->head + q->count) % q->cap] = msg;
        q->count++;
        return 0;
    }
    g_current->xfer = msg;
    task_block(g_current, BLK_QUEUE_TX, &q->tx_wq, q);
    return 1;
}

int kqueue_recv(queue_t *q, uint32_t *out)
{
    if (q->count) {
        *out = q->buf[q->head];
        q->head = (q->head + 1) % q->cap;
        q->count--;
        pcb_t *s = wq_pop(&q->tx_wq);               /* hay un emisor bloqueado: ya cabe */
        if (s) {
            q->buf[(q->head + q->count) % q->cap] = s->xfer;
            q->count++;
            task_wake(s);
        }
        return 0;
    }
    task_block(g_current, BLK_QUEUE_RX, &q->rx_wq, q);
    return 1;
}

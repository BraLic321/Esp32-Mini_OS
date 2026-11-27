/* Gestor de memoria dinamica: lista enlazada de bloques ordenada por direccion,
 * primer ajuste o mejor ajuste, division de bloques y coalescencia al liberar. */
#include "heap.h"
#include "xtensa.h"

#define MAGIC_USED 0xA110CA7Eu
#define MAGIC_FREE 0xF4EEB10Cu
#define HDR        16u
#define MIN_SPLIT  32u

typedef struct hblk {
    uint32_t magic;
    uint32_t size;               /* bytes utiles */
    struct hblk *next;
    uint32_t pad;
} hblk_t;

static hblk_t *s_head;
static uint32_t s_total, s_fail, s_corrupt;
static heap_policy_t s_policy = HEAP_FIRST_FIT;

void heap_init(void *start, void *end)
{
    uint32_t a = ((uint32_t)start + 15u) & ~15u;
    uint32_t b = (uint32_t)end & ~15u;
    s_head = (hblk_t *)a;
    s_head->magic = MAGIC_FREE;
    s_head->size = b - a - HDR;
    s_head->next = 0;
    s_total = b - a;
}

void heap_set_policy(heap_policy_t p) { s_policy = p; }

void *heap_alloc(uint32_t n)
{
    if (!n) return 0;
    n = (n + 15u) & ~15u;
    uint32_t f = irq_save();
    hblk_t *best = 0;
    for (hblk_t *b = s_head; b; b = b->next) {
        if (b->magic != MAGIC_FREE || b->size < n) continue;
        if (s_policy == HEAP_FIRST_FIT) { best = b; break; }
        if (!best || b->size < best->size) best = b;
        if (b->size == n) break;
    }
    if (!best) { s_fail++; irq_restore(f); return 0; }
    if (best->size >= n + HDR + MIN_SPLIT) {
        hblk_t *r = (hblk_t *)((uint8_t *)best + HDR + n);
        r->magic = MAGIC_FREE;
        r->size = best->size - n - HDR;
        r->next = best->next;
        best->next = r;
        best->size = n;
    }
    best->magic = MAGIC_USED;
    irq_restore(f);
    return (uint8_t *)best + HDR;
}

void heap_free(void *p)
{
    if (!p) return;
    hblk_t *b = (hblk_t *)((uint8_t *)p - HDR);
    uint32_t f = irq_save();
    if (b->magic != MAGIC_USED) { s_corrupt++; irq_restore(f); return; }
    b->magic = MAGIC_FREE;
    for (hblk_t *x = s_head; x; x = x->next)
        while (x->magic == MAGIC_FREE && x->next && x->next->magic == MAGIC_FREE) {
            x->size += HDR + x->next->size;
            x->next = x->next->next;
        }
    irq_restore(f);
}

void heap_get_stats(heap_stats_t *s)
{
    uint32_t f = irq_save();
    s->total = s_total; s->used = s->free = s->largest_free = 0;
    s->blocks_used = s->blocks_free = 0;
    s->alloc_fail = s_fail; s->corrupt = s_corrupt; s->policy = s_policy;
    for (hblk_t *b = s_head; b; b = b->next) {
        if (b->magic == MAGIC_USED) { s->used += b->size; s->blocks_used++; }
        else if (b->magic == MAGIC_FREE) {
            s->free += b->size; s->blocks_free++;
            if (b->size > s->largest_free) s->largest_free = b->size;
        } else { s->corrupt++; break; }          /* cabecera danada: se detiene */
    }
    irq_restore(f);
}

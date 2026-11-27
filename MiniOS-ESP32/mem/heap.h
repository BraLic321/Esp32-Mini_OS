#pragma once
#include <stdint.h>

typedef enum { HEAP_FIRST_FIT, HEAP_BEST_FIT } heap_policy_t;

typedef struct {
    uint32_t total, used, free, largest_free;
    uint32_t blocks_used, blocks_free, alloc_fail, corrupt;
    heap_policy_t policy;
} heap_stats_t;

void  heap_init(void *start, void *end);
void *heap_alloc(uint32_t n);
void  heap_free(void *p);
void  heap_set_policy(heap_policy_t p);
void  heap_get_stats(heap_stats_t *s);

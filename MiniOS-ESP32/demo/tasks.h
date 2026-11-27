#pragma once
#include "pcb.h"

typedef struct {
    const char *name; task_fn fn; uint8_t prio; uint32_t stack; const char *desc;
} program_t;

extern const program_t demo_programs[];
extern const int       demo_program_count;
extern volatile int    demo_trace;

void demo_init(void);

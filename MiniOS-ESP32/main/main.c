/* Punto de entrada en C. startup.S salta aqui tras preparar PS/VECBASE/pila/.bss */
#include "kernel.h"
#include "soc.h"
#include "uart.h"
#include "heap.h"
#include "syscall.h"
#include "klib.h"
#include "shell.h"
#include "tasks.h"

extern char _heap_start[], _heap_end[];

void boot_main(void)
{
    soc_init();
    uart_init(115200);
    kprintf("\n\n=== MiniOS-ESP32 v0.1 (kernel didactico) ===\n");
    kprintf("CPU %u MHz, heap %u bytes\n", g_cpu_hz / 1000000u, (uint32_t)(_heap_end - _heap_start));
        extern char _bss_start[], _bss_end[];
    kprintf("bss=%08x..%08x heap=%08x..%08x\n", (uint32_t)_bss_start, (uint32_t)_bss_end,
            (uint32_t)_heap_start, (uint32_t)_heap_end);
    heap_init(_heap_start, _heap_end);
    kernel_init();
    os_console_init();
    demo_init();
    shell_init();

    kprintf("Iniciando planificador...\n");
    kernel_start();
}

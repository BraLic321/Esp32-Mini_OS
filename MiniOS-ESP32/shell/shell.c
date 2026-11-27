/* Shell por UART0 (115200 8N1). Corre como una tarea mas y solo usa la API del kernel. */
#include "shell.h"
#include "syscall.h"
#include "kernel.h"
#include "task.h"
#include "heap.h"
#include "stack.h"
#include "scheduler.h"
#include "gpio.h"
#include "timer.h"
#include "soc.h"
#include "uart.h"
#include "klib.h"
#include "tasks.h"

#define LINE_MAX 80
#define ARGV_MAX 6

typedef struct { const char *name; const char *help; void (*fn)(int, char **); } cmd_t;

static void cmd_help(int, char **);   static void cmd_ps(int, char **);
static void cmd_kill(int, char **);   static void cmd_mem(int, char **);
static void cmd_uptime(int, char **); static void cmd_run(int, char **);
static void cmd_sched(int, char **);  static void cmd_quantum(int, char **);
static void cmd_regs(int, char **);   static void cmd_led(int, char **);
static void cmd_trace(int, char **);  static void cmd_clear(int, char **);
static void cmd_reboot(int, char **);

static const cmd_t cmds[] = {
    { "help",    "lista de comandos",                      cmd_help },
    { "ps",      "tabla de procesos (PCB)",                cmd_ps },
    { "kill",    "kill <id>: termina una tarea",           cmd_kill },
    { "mem",     "mem [ff|bf]: estado del heap / politica",cmd_mem },
    { "uptime",  "tiempo desde el arranque",               cmd_uptime },
    { "run",     "run [prog] [prio]: lanza un programa",   cmd_run },
    { "sched",   "sched [rr|prio|prionp]: algoritmo",      cmd_sched },
    { "quantum", "quantum <ms>: quantum de Round Robin",   cmd_quantum },
    { "regs",    "regs <id>: contexto guardado de la tarea", cmd_regs },
    { "led",     "led <pin> <0|1|t>: controla un GPIO",    cmd_led },
    { "trace",   "trace on|off: salida del productor/consumidor", cmd_trace },
    { "clear",   "limpia la pantalla",                     cmd_clear },
    { "reboot",  "reinicia la placa",                      cmd_reboot },
};
#define NCMDS ((int)(sizeof cmds / sizeof cmds[0]))

static void cmd_help(int argc, char **argv)
{
    (void)argc; (void)argv;
    for (int i = 0; i < NCMDS; i++) os_printf("  %-8s %s\n", cmds[i].name, cmds[i].help);
}

static void cmd_ps(int argc, char **argv)
{
    (void)argc; (void)argv;
    uint32_t t = g_ticks;
    os_printf("ID NOMBRE       ESTADO RAZON PRI CPU%%  PILA(uso/tot) CAMBIOS\n");
    for (int i = 0; i < MAX_TASKS; i++) {
        pcb_t p;
        if (!task_snapshot(i, &p)) continue;
        uint32_t used = p.stack_base ? stack_used(p.stack_base, p.stack_size) : 0;
        os_printf("%-2d %-12s %-6s %-6s %-3d %3u%%  %4u/%-4u    %u\n",
                  p.id, p.name, task_state_name(p.state),
                  p.state == TASK_BLOCKED ? task_block_name(p.block) : "-",
                  p.prio, p.cpu_ticks / (t / 100 + 1), used, p.stack_size, p.switches);
    }
    os_printf("Planificador: %s, quantum=%u ms, cambios de contexto=%u\n", sched_name(), g_quantum, g_switches);
}

static void cmd_kill(int argc, char **argv)
{
    if (argc < 2) { os_printf("uso: kill <id>\n"); return; }
    int id = kstrtoi(argv[1]);
    os_printf(os_kill(id) == 0 ? "tarea %d terminada\n" : "no se pudo terminar la tarea %d\n", id);
}

static void cmd_mem(int argc, char **argv)
{
    if (argc > 1) {
        if (!strcmp(argv[1], "ff")) heap_set_policy(HEAP_FIRST_FIT);
        else if (!strcmp(argv[1], "bf")) heap_set_policy(HEAP_BEST_FIT);
        else { os_printf("uso: mem [ff|bf]\n"); return; }
    }
    heap_stats_t s;
    heap_get_stats(&s);
    os_printf("Heap: total=%u usado=%u libre=%u mayor_libre=%u (bytes)\n", s.total, s.used, s.free, s.largest_free);
    os_printf("Bloques: usados=%u libres=%u fallos=%u corruptos=%u politica=%s\n",
              s.blocks_used, s.blocks_free, s.alloc_fail, s.corrupt,
              s.policy == HEAP_FIRST_FIT ? "primer ajuste" : "mejor ajuste");
}

static void cmd_uptime(int argc, char **argv)
{
    (void)argc; (void)argv;
    uint32_t t = g_ticks, s = t / 1000;
    os_printf("uptime %u:%02u:%02u.%03u  (%u ticks, CPU %u MHz)\n",
              s / 3600, (s / 60) % 60, s % 60, t % 1000, t, g_cpu_hz / 1000000u);
}

static void cmd_run(int argc, char **argv)
{
    if (argc < 2) {
        for (int i = 0; i < demo_program_count; i++)
            os_printf("  %-9s %s\n", demo_programs[i].name, demo_programs[i].desc);
        return;
    }
    for (int i = 0; i < demo_program_count; i++) {
        const program_t *p = &demo_programs[i];
        if (strcmp(argv[1], p->name)) continue;
        int prio = argc > 2 ? kstrtoi(argv[2]) : p->prio;
        int id = os_create_task(p->name, p->fn, 0, (uint8_t)prio, p->stack);
        if (id < 0) os_printf("no hay memoria o ranuras libres\n");
        else        os_printf("'%s' creada con id %d\n", p->name, id);
        return;
    }
    os_printf("programa desconocido (usa 'run' para listar)\n");
}

static void cmd_sched(int argc, char **argv)
{
    if (argc > 1) {
        int id = -1;
        if (!strcmp(argv[1], "rr")) id = SCHED_RR;
        else if (!strcmp(argv[1], "prio")) id = SCHED_PRIO;
        else if (!strcmp(argv[1], "prionp")) id = SCHED_PRIO_NP;
        if (id < 0 || os_sched_select(id) < 0) { os_printf("uso: sched [rr|prio|prionp]\n"); return; }
    }
    os_printf("Planificador: %s\n", sched_name());
}

static void cmd_quantum(int argc, char **argv)
{
    if (argc < 2) { os_printf("quantum = %u ms\n", g_quantum); return; }
    os_set_quantum((uint32_t)kstrtoi(argv[1]));
    os_printf("quantum = %u ms\n", g_quantum);
}

static void cmd_regs(int argc, char **argv)
{
    if (argc < 2) { os_printf("uso: regs <id>\n"); return; }
    pcb_t t;
    if (!task_snapshot(kstrtoi(argv[1]), &t) || t.state == TASK_TERMINATED) { os_printf("tarea invalida\n"); return; }
    if (t.state == TASK_RUNNING) os_printf("(tarea en ejecucion: se muestra el ultimo contexto guardado)\n");
    uint32_t *f = t.sp;
    os_printf("'%s' PC=%08x SP=%08x SAR=%08x\n", t.name, f[F_PC], f[F_A(1)], f[F_SAR]);
    for (int i = 0; i < 16; i += 4)
        os_printf("a%d=%08x a%d=%08x a%d=%08x a%d=%08x\n",
                  i, f[F_A(i)], i + 1, f[F_A(i + 1)], i + 2, f[F_A(i + 2)], i + 3, f[F_A(i + 3)]);
}

static void cmd_led(int argc, char **argv)
{
    if (argc < 3) { os_printf("uso: led <pin> <0|1|t>\n"); return; }
    int pin = kstrtoi(argv[1]);
    if (gpio_mode(pin, GPIO_OUTPUT) < 0) { os_printf("pin %d no soportado como salida\n", pin); return; }
    if (argv[2][0] == 't') gpio_toggle(pin); else gpio_write(pin, kstrtoi(argv[2]));
    os_printf("GPIO%d = %d\n", pin, gpio_read(pin));
}

static void cmd_trace(int argc, char **argv)
{
    if (argc < 2) { os_printf("trace %s\n", demo_trace ? "on" : "off"); return; }
    demo_trace = !strcmp(argv[1], "on");
    os_printf("trace %s\n", demo_trace ? "on" : "off");
}

static void cmd_clear(int argc, char **argv) { (void)argc; (void)argv; os_printf("\x1b[2J\x1b[H"); }
static void cmd_reboot(int argc, char **argv) { (void)argc; (void)argv; os_printf("reiniciando...\n"); soc_reset(); }

static int tokenize(char *line, char **argv, int max)
{
    int n = 0;
    while (*line && n < max) {
        while (*line == ' ') *line++ = 0;
        if (!*line) break;
        argv[n++] = line;
        while (*line && *line != ' ') line++;
    }
    return n;
}

static void execute(char *line)
{
    char *argv[ARGV_MAX];
    int argc = tokenize(line, argv, ARGV_MAX);
    if (argc == 0) return;
    for (int i = 0; i < NCMDS; i++)
        if (!strcmp(argv[0], cmds[i].name)) { cmds[i].fn(argc, argv); return; }
    os_printf("comando desconocido: %s (prueba 'help')\n", argv[0]);
}

static void shell_task(void *arg)
{
    (void)arg;
    char line[LINE_MAX];
    int n = 0, prev = 0;
    os_printf("\nMiniOS-ESP32 listo. Escribe 'help'.\n> ");
    for (;;) {
        int c;
        while ((c = uart_read()) >= 0) {
            if (c == '\n' && prev == '\r') { prev = c; continue; }
            prev = c;
            if (c == '\r' || c == '\n') {
                os_printf("\n");
                line[n] = 0; n = 0;
                execute(line);
                os_printf("> ");
            } else if (c == 0x7F || c == 0x08) {
                if (n) { n--; os_printf("\b \b"); }
            } else if (c >= 32 && c < 127 && n < LINE_MAX - 1) {
                line[n++] = (char)c;
                os_printf("%c", c);
            }
        }
        os_sleep(5);
    }
}

void shell_init(void)
{
    task_create_k("shell", shell_task, 0, PRIO_MAX, 3072);
}

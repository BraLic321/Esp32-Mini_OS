/* Demostracion fisica. Cableado (LED + resistor 220R a GND):
 *   GPIO2  LED de la placa  -> task_heartbeat
 *   GPIO4  LED externo      -> productor
 *   GPIO5  LED externo      -> consumidor
 *   GPIO18 LED externo      -> eventos (tarea que recibe del boton)
 *   GPIO0  boton BOOT (activo en bajo) -> task_button
 * Problema clasico: PRODUCTOR-CONSUMIDOR con buffer acotado (semaforos + mutex). */
#include "tasks.h"
#include "syscall.h"
#include "kernel.h"
#include "task.h"
#include "scheduler.h"
#include "gpio.h"

#define LED_BOARD  2
#define LED_PROD   4
#define LED_CONS   5
#define LED_EVT    18
#define PIN_BTN    19
#define BUF_N      5

volatile int demo_trace = 0;       /* 'trace on' en el shell: imprime produce/consume */

static int     buf[BUF_N];
static int     in_idx, out_idx;
static sem_t   sem_empty, sem_full;
static mutex_t mx_buf;
static queue_t ev_q;
static uint32_t ev_storage[8];

static void task_heartbeat(void *a)
{
    (void)a;
    for (;;) { gpio_toggle(LED_BOARD); os_sleep(1500); }
}

static void task_producer(void *a)
{
    (void)a;
    int item = 0;
    for (;;) {
        sem_wait(&sem_empty);                    /* hay hueco? */
        mutex_lock(&mx_buf);
        buf[in_idx] = item; in_idx = (in_idx + 1) % BUF_N;
        mutex_unlock(&mx_buf);
        sem_signal(&sem_full);                   /* hay un elemento mas */
        gpio_toggle(LED_PROD);
        if (demo_trace) os_printf("[prod] item %d\n", item);
        item++;
        os_sleep(1200);                           /* produce mas rapido que consume */
    }
}

static void task_consumer(void *a)
{
    (void)a;
    for (;;) {
        sem_wait(&sem_full);                     /* hay algo? */
        mutex_lock(&mx_buf);
        int item = buf[out_idx]; out_idx = (out_idx + 1) % BUF_N;
        mutex_unlock(&mx_buf);
        sem_signal(&sem_empty);
        gpio_toggle(LED_CONS);
        if (demo_trace) os_printf("[cons] item %d\n", item);
        os_sleep(2000);
    }
}

/* Lee el boton con antirrebote y manda un evento por la cola */
static void task_button(void *a)
{
    (void)a;
    uint32_t n = 0;
    int last = 1;
    for (;;) {
        int v = gpio_read(PIN_BTN);
        if (last == 1 && v == 0) {
            os_sleep(20);
            if (gpio_read(PIN_BTN) == 0) queue_send(&ev_q, ++n);
        }
        last = v;
        os_sleep(20);
    }
}

static void coop_task(void *a)
{
    (void)a;
    volatile uint32_t x = 0;
    for (;;) {
        x++;
        if ((x & 0xFFFFF) == 0) os_yield();   /* cede la CPU cada ~1M iteraciones */
    }
}


/* Cada pulsacion rota el algoritmo de planificacion */
static void task_events(void *a)
{
    (void)a;
    int algo = SCHED_RR;
    for (;;) {
        uint32_t n = queue_recv(&ev_q);
        algo = (algo + 1) % 3;
        os_sched_select(algo);
        gpio_toggle(LED_EVT);
        os_printf("\n[evt] boton #%u -> planificador: %s\n", n, sched_name());
    }
}

/* ---- programas lanzables con 'run' ---- */
static void hog_task(void *a)
{
    (void)a;
    volatile uint32_t x = 0;
    for (;;) x++;
}

static void ticker_task(void *a)
{
    (void)a;
    uint32_t n = 0;
    for (;;) { os_printf("[ticker %d] n=%u\n", os_getpid(), n++); os_sleep(1000); }
}

static void blink_task(void *a)
{
    (void)a;
    for (;;) { gpio_toggle(LED_EVT); os_sleep(100); }
}

static int __attribute__((noinline)) recurse(int depth)
{
    volatile char pad[32];
    pad[0] = (char)depth;
    os_sleep(1);                                 /* deja que el kernel vigile la pila */
    return recurse(depth + 1) + pad[0];
}

static void overflow_task(void *a)
{
    (void)a;
    os_printf("[overflow] recursion infinita...\n");
    recurse(0);
}

const program_t demo_programs[] = {
    { "hog",      hog_task,      3, 1024, "bucle intensivo de CPU (ver reparto en ps)" },
    { "ticker",   ticker_task,   3, 2048, "imprime un contador cada 1 s" },
    { "blink",    blink_task,    3, 1024, "parpadea el LED de GPIO18 a 5 Hz" },
    { "overflow", overflow_task, 3, 1024, "provoca un desbordamiento de pila" },
    { "coop",     coop_task,     3, 1024, "como hog pero cede la CPU (para probar prionp)" },
     { "heartbeat", task_heartbeat, 3, 1024, "parpadea LED de placa (GPIO2) cada 1.5 s" },
    { "producer",  task_producer,  4, 2048, "productor buffer acotado (LED GPIO4)" },
    { "consumer",  task_consumer,  4, 2048, "consumidor buffer acotado (LED GPIO5)" },
    { "button",    task_button,    5, 1024, "lee boton en GPIO19 y envia evento" },
    { "events",    task_events,    4, 2048, "recibe evento y rota planificador (LED GPIO18)" },
};
const int demo_program_count = sizeof(demo_programs) / sizeof(demo_programs[0]);

void demo_init(void)
{
    gpio_mode(LED_BOARD, GPIO_OUTPUT);
    gpio_mode(LED_PROD,  GPIO_OUTPUT);
    gpio_mode(LED_CONS,  GPIO_OUTPUT);
    gpio_mode(LED_EVT,   GPIO_OUTPUT);
    gpio_mode(PIN_BTN,   GPIO_INPUT_PULLUP);

    sem_init(&sem_empty, BUF_N);
    sem_init(&sem_full, 0);
    mutex_init(&mx_buf);
    queue_init(&ev_q, ev_storage, 8);

    task_create_k("heartbeat", task_heartbeat, 0, 3, 1024);
    task_create_k("producer",  task_producer,  0, 4, 2048);
    task_create_k("consumer",  task_consumer,  0, 4, 2048);
    task_create_k("button",    task_button,    0, 5, 1024);
    task_create_k("events",    task_events,    0, 4, 2048);
}

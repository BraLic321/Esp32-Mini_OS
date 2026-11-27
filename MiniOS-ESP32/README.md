# MiniOS-ESP32

Kernel didáctico bare-metal para **ESP32 DevKit v1** (Xtensa LX6, núcleo PRO_CPU), escrito en C y
ensamblador, sin RTOS ni ESP-IDF en tiempo de ejecución (solo se usa el *toolchain* y `esptool` de ESP-IDF 5.5.6).

## Estructura
| Carpeta | Contenido |
|---|---|
| `boot/` | `startup.S` (arranque), `vectors.S` (tabla de vectores) |
| `linker/` | `esp32_baremetal.ld` (IRAM 0x40080000, DRAM 0x3FFB0000) |
| `kernel/` | PCB, tareas, despachador, cambio de contexto (`context.S`), syscalls, `klib` (printf, mem*) |
| `sched/` | Round Robin (quantum configurable), prioridades expropiativo y no expropiativo |
| `mem/` | Heap propio (primer/mejor ajuste, coalescencia) y pilas con zona guarda |
| `sync/` | Semáforos, mutex, colas de mensajes |
| `drivers/` | GPIO, UART0, temporizador (CCOUNT/CCOMPARE0), SoC (watchdogs, reloj) |
| `shell/` | Shell por UART con 13 comandos |
| `demo/` | Productor–consumidor + botón + LEDs |

## Compilar y cargar (cmd)
Abrir **"ESP-IDF 5.5 CMD"** (o ejecutar `%IDF_PATH%\export.bat`), ir a la carpeta del proyecto y:

    build            :: compila -> build\kernel.bin
    build flash      :: graba en 0x1000 (editar PORT en build.bat)
    build monitor    :: miniterm a 115200 (Ctrl+] para salir)
    build run        :: compila + graba + monitor
    build clean

La imagen se graba en **0x1000**, donde la ROM espera el bootloader: el kernel *es* el bootloader.
Para volver a un proyecto ESP-IDF normal basta con volver a grabar su bootloader/app.

## Cableado de la demo (LED + 220 Ω a GND)
GPIO2 (LED de la placa, heartbeat) · GPIO4 (productor) · GPIO5 (consumidor) · GPIO18 (eventos) · botón BOOT = GPIO0.
Cada pulsación del botón envía un mensaje por una cola y **rota el algoritmo de planificación**.

## Shell
`help ps kill mem uptime run sched quantum regs led trace clear reboot`

Pruebas sugeridas:

    ps                      :: PCB, estados, CPU%, uso de pila
    trace on                :: ver productor/consumidor (el productor se bloquea en 'sem')
    run hog 3 / run hog 3   :: dos hogs: reparto con 'sched rr' vs 'sched prio'
    run hog 6               :: con 'sched prio' deja sin CPU a las tareas de menor prioridad
    quantum 2               :: cambia el quantum de Round Robin
    mem bf / mem ff         :: política del heap
    regs 3                  :: registros guardados en el contexto de la tarea 3
    run overflow            :: el kernel detecta y termina la tarea que desborda su pila

## Diseño en una página
* **Entrada al kernel**: toda excepción (tick = causa 4, `syscall` = causa 1) entra por `_exc_common`, que guarda el
  contexto completo en la pila de la tarea, cambia a una pila de kernel de 2 KB y llama a `kernel_exc_dispatch`.
  Como `PS.EXCM=1` enmascara el nivel 1, **el kernel es atómico**: no necesita secciones críticas internas.
* **Cambio de contexto**: `kernel_exc_dispatch` devuelve el `sp` de la tarea que debe continuar; el ensamblador restaura
  ese marco y ejecuta `rfe`.
* **Tick**: 1 kHz con `CCOMPARE0` (interrupción 6, nivel 1). Controla quantum, `os_sleep` y contabilidad de CPU.
* **Llamadas al sistema**: `syscall.h` (`os_create_task`, `os_sleep`, `sem_wait`, `sem_signal`, …).
  Separación por convención de API (el ESP32 no tiene MMU/MPU útil para aislar).
* **Estados**: NUEVO → LISTO ⇄ EJEC → BLOQ (sleep/sem/mutex/cola) → TERM.

## Limitaciones conocidas
* El CPU corre a la frecuencia del cristal (40 MHz) sin PLL. Si `uptime` no coincide con el tiempo real, ajustar
  `CPU_HZ_OVERRIDE` en `drivers/soc.c`.
* Sin herencia de prioridad en el mutex (se puede mostrar inversión de prioridades como extensión).
* El desbordamiento de pila se detecta a posteriori (zona guarda + sp), no se previene.
* Solo se usa el PRO_CPU; el APP_CPU permanece detenido.

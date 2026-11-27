/* context.S - entrada/salida de excepciones y cambio de contexto (Xtensa call0)
 *
 * Todas las entradas al kernel (interrupcion de timer = causa 4, 'syscall' =
 * causa 1, fallos) pasan por _exc_common:
 *   1. guarda TODO el contexto de la tarea en su propia pila (marco de 96 B),
 *   2. cambia a la pila del kernel y llama a kernel_exc_dispatch(frame, cause),
 *   3. el valor devuelto es el marco de la tarea que debe continuar:
 *      se restaura y se vuelve con 'rfe'.  Ese es el cambio de contexto.
 *
 * Marco (offsets en bytes):
 *   0 PC(EPC1)  4 PS  8 SAR  12 LBEG  16 LEND  20 LCOUNT  24..84 a0..a15
 */
#define CTX_BYTES 96

/* Marcadores de diagnostico: 'build trace' define ASM_TRACE y cada punto
 * escribe un caracter directo al FIFO de UART0 (usa a3,a4,a5). */
#ifdef ASM_TRACE
    .macro DBG ch
    movi    a3, 0x3FF40000
    movi    a5, 120
1:  l32i    a4, a3, 0x1C
    extui   a4, a4, 16, 8
    bgeu    a4, a5, 1b
    movi    a4, \ch
    s32i    a4, a3, 0
    .endm
#else
    .macro DBG ch
    .endm
#endif

    .text
    .align  4
    .global _exc_common
_exc_common:
    addi    a1, a1, -CTX_BYTES
    s32i    a0,  a1, 24
    s32i    a2,  a1, 32
    s32i    a3,  a1, 36
    s32i    a4,  a1, 40
    s32i    a5,  a1, 44
    s32i    a6,  a1, 48
    s32i    a7,  a1, 52
    s32i    a8,  a1, 56
    s32i    a9,  a1, 60
    s32i    a10, a1, 64
    s32i    a11, a1, 68
    s32i    a12, a1, 72
    s32i    a13, a1, 76
    s32i    a14, a1, 80
    s32i    a15, a1, 84
    addi    a2, a1, CTX_BYTES
    s32i    a2, a1, 28              /* a1 original (SP de la tarea) */
    rsr.epc1 a2
    s32i    a2, a1, 0
    rsr.ps  a2
    s32i    a2, a1, 4
    rsr.sar a2
    s32i    a2, a1, 8
    rsr.lbeg a2
    s32i    a2, a1, 12
    rsr.lend a2
    s32i    a2, a1, 16
    rsr.lcount a2
    s32i    a2, a1, 20
    DBG     0x45                    /* 'E': entrada a la excepcion */
    rsr.exccause a3                 /* arg2 = causa */
    mov     a2, a1                  /* arg1 = marco guardado */
    movi    a1, g_kstack_top        /* pila del kernel */
    l32i    a1, a1, 0
    call0   kernel_exc_dispatch     /* devuelve en a2 el marco a restaurar */
    DBG     0x44                    /* 'D': dispatch devolvio */

    .global _ctx_restore
_ctx_restore:
    mov     a1, a2
    l32i    a3, a1, 0
    wsr.epc1 a3
    l32i    a3, a1, 8
    wsr.sar a3
    l32i    a3, a1, 12
    wsr.lbeg a3
    l32i    a3, a1, 16
    wsr.lend a3
    l32i    a3, a1, 20
    wsr.lcount a3
    rsync
    DBG     0x52                    /* 'R': restaurando contexto */
    l32i    a0,  a1, 24
    l32i    a2,  a1, 32
    l32i    a3,  a1, 36
    l32i    a4,  a1, 40
    l32i    a5,  a1, 44
    l32i    a6,  a1, 48
    l32i    a7,  a1, 52
    l32i    a8,  a1, 56
    l32i    a9,  a1, 60
    l32i    a10, a1, 64
    l32i    a11, a1, 68
    l32i    a12, a1, 72
    l32i    a13, a1, 76
    l32i    a14, a1, 80
    l32i    a15, a1, 84
    l32i    a1,  a1, 28
    rfe                              /* PC <- EPC1, PS.EXCM <- 0 */

/* void _os_first_run(uint32_t *sp): lanza la primera tarea */
    .global _os_first_run
_os_first_run:
    movi    a3, 0x10                 /* PS: INTLEVEL=0, EXCM=1 (rfe lo limpia) */
    wsr.ps  a3
    rsync
    DBG     0x31                    /* '1': _os_first_run */
    j       _ctx_restore

/* Excepcion doble: se informa y se detiene */
    .global _double_fault
_double_fault:
    DBG     0x58                    /* 'X' */
    movi    a1, _boot_stack_top
    call0   kernel_double_fault
1:  j       1b

/* startup.S - punto de entrada (_start). La ROM del ESP32 carga la imagen
 * desde 0x1000 y salta aqui. Configuracion minima del Xtensa LX6 (PRO_CPU):
 *   - ABI call0 (sin ventanas de registros): PS.WOE = 0
 *   - VECBASE -> nuestra tabla de vectores
 *   - pila de arranque, limpieza de .bss, salto a boot_main()
 */
    .text
    .align  4
    .global _start
_start:
    movi    a0, 0
    movi    a2, 0x1F            /* PS: INTLEVEL=15, EXCM=1, UM=0, WOE=0 */
    wsr.ps  a2
    rsync
    movi    a2, _vector_table
    wsr.vecbase a2
    movi    a2, 0
    wsr.intenable a2            /* todas las interrupciones deshabilitadas */
    movi    a1, _boot_stack_top
    movi    a2, _bss_start
    movi    a3, _bss_end
    movi    a4, 0
1:  bgeu    a2, a3, 2f
    s32i    a4, a2, 0
    addi    a2, a2, 4
    j       1b
2:  call0   boot_main
3:  j       3b

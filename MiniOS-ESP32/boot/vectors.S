/* vectors.S - tabla de vectores del Xtensa LX6 (offsets fijos respecto a VECBASE).
 * Con PS.UM=0 las excepciones/interrupciones de nivel 1 y las llamadas
 * 'syscall' entran por KernelExceptionVector (+0x300). Tambien se enlaza el
 * UserExceptionVector por si acaso.
 */
    .section .vectors, "ax"
    .balign 1024
    .global _vector_table
_vector_table:
    .org    0x180
    j       .                   /* nivel 2 (no usado) */
    .org    0x1C0
    j       .                   /* nivel 3 */
    .org    0x200
    j       .                   /* nivel 4 */
    .org    0x240
    j       .                   /* nivel 5 */
    .org    0x280
    j       .                   /* debug */
    .org    0x300
_KernelExceptionVector:
    j       _exc_common
    .org    0x340
_UserExceptionVector:
    j       _exc_common
    .org    0x3C0
_DoubleExceptionVector:
    j       _double_fault

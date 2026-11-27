/* Mapa de memoria bare-metal para ESP32 (solo PRO_CPU, todo en RAM interna).
 * La ROM carga la imagen (flash 0x1000) directamente en IRAM/DRAM. */
ENTRY(_start)

MEMORY
{
    iram (RX) : ORIGIN = 0x40080000, LENGTH = 0x20000   /* 128 KB codigo   */
    dram (RW) : ORIGIN = 0x3FFB0000, LENGTH = 0x30000   /* 192 KB datos    */
}

SECTIONS
{
    .iram : ALIGN(1024)
    {
        KEEP(*(.vectors))                 /* _vector_table queda al inicio */
        . = ALIGN(4);
        *(.literal .literal.*)
        *(.text .text.*)
        . = ALIGN(4);
    } > iram

    .data : ALIGN(16)
    {
        _data_start = .;
        *(.data .data.*)
        *(.rodata .rodata.* .srodata .srodata.*)
        . = ALIGN(4);
        _data_end = .;
    } > dram

    .bss (NOLOAD) : ALIGN(16)
    {
        _bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(16);
        _bss_end = .;
    } > dram

    _heap_start     = .;
    _boot_stack_top = ORIGIN(dram) + LENGTH(dram);   /* pila de arranque 4 KB */
    _heap_end       = _boot_stack_top - 0x1000;

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}

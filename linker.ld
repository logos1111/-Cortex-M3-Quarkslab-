/*
 * Linker script for the ARM MPS2 AN385 (Cortex-M3) FPGA image.
 *
 * Memory map used here (see ARM AN385 and the MPS2 TRM):
 *   0x00000000 - 0x003fffff : ZBT SSRAM1, 4 MiB, boot / code
 *   0x20000000 - 0x203fffff : ZBT SSRAM 2+3, 4 MiB, data / stack
 *
 * The vector table is kept as the very first section so that address
 * 0x00000000 contains the initial MSP and the reset vector.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector :
    {
        KEEP(*(.isr_vector))
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx*)
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    . = ALIGN(8);
    _end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
    }
}

ASSERT(_estack == 0x20400000, "unexpected stack top")
ASSERT(_sidata >= ORIGIN(FLASH), "data load address outside FLASH")

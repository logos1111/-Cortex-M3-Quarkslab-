/*
 * Reset handler and exception vector table for the MPS2 AN385
 * (Cortex-M3).  Written from scratch for this project: no CMSIS,
 * no vendor startup file.
 *
 * The vector table lives at address 0x00000000, which is the start of
 * the ZBT SSRAM1 that QEMU maps at 0x00000000 and that the AN385 FPGA
 * image uses as boot memory.
 */

    .syntax unified
    .cpu cortex-m3
    .thumb

/* ------------------------------------------------------------------ */
/* Exception vector table                                              */
/* ------------------------------------------------------------------ */
    .section .isr_vector, "a", %progbits
    .global g_vectors
    .type   g_vectors, %object
g_vectors:
    .word   _estack                 /* 0x00: initial main stack pointer  */
    .word   Reset_Handler           /* 0x04: reset                       */
    .word   NMI_Handler             /* 0x08: NMI                         */
    .word   HardFault_Handler       /* 0x0c: hard fault                  */
    .word   MemManage_Handler       /* 0x10: MPU fault                   */
    .word   BusFault_Handler        /* 0x14: bus fault                   */
    .word   UsageFault_Handler      /* 0x18: usage fault                 */
    .word   0                       /* 0x1c: reserved                    */
    .word   0                       /* 0x20: reserved                    */
    .word   0                       /* 0x24: reserved                    */
    .word   0                       /* 0x28: reserved                    */
    .word   SVC_Handler             /* 0x2c: SVCall                      */
    .word   DebugMon_Handler        /* 0x30: debug monitor               */
    .word   0                       /* 0x34: reserved                    */
    .word   PendSV_Handler          /* 0x38: PendSV                      */
    .word   SysTick_Handler         /* 0x3c: SysTick                     */
    /* 32 external interrupts of the AN385 image (IRQ0..IRQ31). */
    .rept   32
    .word   Default_Handler
    .endr
    .size   g_vectors, . - g_vectors

/* ------------------------------------------------------------------ */
/* Reset handler                                                       */
/* ------------------------------------------------------------------ */
    .section .text.Reset_Handler, "ax", %progbits
    .global Reset_Handler
    .type   Reset_Handler, %function
    .thumb_func
Reset_Handler:
    /*
     * Both real silicon and QEMU's M-profile reset load MSP from
     * g_vectors[0] before fetching the reset vector.  Set it again
     * here so that the code also works when a debugger or a boot
     * loader jumps directly to Reset_Handler without going through
     * the architectural reset sequence.  Harmless in the normal path.
     */
    ldr     r0, =_estack
    msr     msp, r0

    /* Copy .data from its load address in FLASH to its run address in RAM. */
    ldr     r0, =_sidata
    ldr     r1, =_sdata
    ldr     r2, =_edata
    b       2f
1:
    ldr     r3, [r0], #4
    str     r3, [r1], #4
2:
    cmp     r1, r2
    bcc     1b

    /* Zero .bss. */
    ldr     r0, =_sbss
    ldr     r1, =_ebss
    movs    r3, #0
    b       4f
3:
    str     r3, [r0], #4
4:
    cmp     r0, r1
    bcc     3b

    bl      SystemInit
    bl      main

5:
    b       5b

    .size Reset_Handler, . - Reset_Handler
    .ltorg

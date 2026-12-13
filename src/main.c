/*
 * MPS2 AN385 (Cortex-M3) bare-metal environment probe.
 *
 * Build:  make
 * Run:    make run
 *
 * The firmware uses only the memory-mapped CMSDK APB UART at
 * 0x40004000 for output.  It never executes a semihosting instruction.
 */

#include <stdint.h>

#include "checks.h"
#include "mps2.h"
#include "uart.h"

extern const uint32_t g_vectors[];
extern uint32_t _estack;

/* Deliberately initialised / uninitialised globals so that the reset
 * code has real .data and .bss work to do.  Their values are printed
 * below as a visible proof that the copy/zero loops ran. */
static volatile uint32_t g_data_probe = 0xA5C3E10Fu;
static volatile uint32_t g_bss_probe;

static void system_reset(void) __attribute__((noreturn));

static void system_reset(void)
{
    REG32(SCB_AIRCR) = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    __asm__ volatile ("dsb 0xf" ::: "memory");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

int main(void)
{
    uint32_t sp;

    __asm__ volatile ("mrs %0, msp" : "=r"(sp));

    uart_init();

    kprintf("\n\n");
    kprintf("==========================================================\n");
    kprintf(" MPS2-AN385 bare-metal environment probe (Cortex-M3)\n");
    kprintf(" no vendor SDK / HAL / IDE / RTOS / semihosting\n");
    kprintf("==========================================================\n");

    uint32_t cpuid = REG32(SCB_CPUID);
    kprintf("[BOOT]  MSP=0x%08x  _estack=0x%08x  VTOR=0x%08x\n",
            sp, (uint32_t)(uintptr_t)&_estack, REG32(SCB_VTOR));
    kprintf("[CPU ]  CPUID=0x%08x  implementer=0x%02x variant=0x%x part=0x%03x revision=0x%x\n",
            cpuid,
            (unsigned)((cpuid >> 24) & 0xFFu),
            (unsigned)((cpuid >> 20) & 0xFu),
            (unsigned)((cpuid >> 4) & 0xFFFu),
            (unsigned)(cpuid & 0xFu));
    kprintf("[BOARD] SCC_ID=0x%08x  SCC_AID=0x%08x  SCC_CFG4=0x%08x\n",
            REG32(SCC_ID), REG32(SCC_AID), REG32(SCC_CFG4));
    kprintf("[BOARD] MPU_TYPE=0x%08x (DREGION=%u)\n",
            REG32(SCB_MPU_TYPE), (unsigned)(REG32(SCB_MPU_TYPE) >> 8));
    kprintf("[BOOT]  .data probe=0x%08x (expect 0xa5c3e10f)  .bss probe=0x%08x (expect 0)\n",
            g_data_probe, g_bss_probe);
    kprintf("----------------------------------------------------------\n\n");

    int verdict = run_environment_checks();

    kprintf("==========================================================\n");
    if (verdict == VERDICT_EMULATOR) {
        kprintf("[VERDICT] EMULATOR: QEMU mps2-an385 model detected.\n");
        kprintf("          All raw values match QEMU's device models, not silicon.\n");
    } else if (verdict == VERDICT_REAL) {
        kprintf("[VERDICT] REAL HARDWARE: physical MPS2 AN385 / real Cortex-M3.\n");
        kprintf("          Debug units exist and SysTick obeys the reload rules.\n");
    } else {
        kprintf("[VERDICT] INCONCLUSIVE: checks disagree, inspect raw values.\n");
    }
    kprintf("==========================================================\n");
    kprintf("[DONE] requesting SYSRESETREQ (QEMU runs with -no-reboot)\n");

    /* Give the UART time to drain, then reset.  On real hardware this
     * restarts the board; under QEMU -no-reboot it makes QEMU exit. */
    for (volatile uint32_t i = 0; i < 1000000u; i++) {
        __asm__ volatile ("nop");
    }
    system_reset();
}

/*
 * Exception handlers and system initialisation.
 *
 * A fault handler is deliberately verbose: if an environment probe
 * touches something that faults on real hardware, the reason (CFSR /
 * HFSR / fault address) is printed on the UART before resetting.
 */

#include <stdint.h>

#include "mps2.h"
#include "uart.h"

extern const uint32_t g_vectors[];

void SystemInit(void)
{
    /* Relocate the vector table to the beginning of SSRAM1.  This is
     * also the reset value of VTOR on the M3, but setting it makes the
     * firmware independent of any boot loader left in place. */
    REG32(SCB_VTOR) = (uint32_t)(uintptr_t)g_vectors;
}

static void system_reset(void) __attribute__((noreturn));

static void system_reset(void)
{
    REG32(SCB_AIRCR) = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    __asm__ volatile ("dsb 0xf" ::: "memory");
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

static void fault_report(const char *name) __attribute__((noreturn));

static void fault_report(const char *name)
{
    uint32_t cfsr = REG32(SCB_CFSR);
    uint32_t hfsr = REG32(SCB_HFSR);

    uart_init();
    kprintf("\n[FAULT] %s: CFSR=0x%08x HFSR=0x%08x MMFAR=0x%08x BFAR=0x%08x\n",
            name, cfsr, hfsr, REG32(SCB_MMFAR), REG32(SCB_BFAR));
    kprintf("[FAULT] resetting\n");
    system_reset();
}

void NMI_Handler(void)        { fault_report("NMI"); }
void HardFault_Handler(void)  { fault_report("HardFault"); }
void MemManage_Handler(void)  { fault_report("MemManage"); }
void BusFault_Handler(void)   { fault_report("BusFault"); }
void UsageFault_Handler(void) { fault_report("UsageFault"); }
void SVC_Handler(void)        { fault_report("SVCall"); }
void DebugMon_Handler(void)   { fault_report("DebugMon"); }
void PendSV_Handler(void)     { fault_report("PendSV"); }
void SysTick_Handler(void)    { fault_report("SysTick"); }
void Default_Handler(void)    { fault_report("IRQ"); }

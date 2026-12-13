#ifndef MPS2_H
#define MPS2_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

/* ------------------------------------------------------------------ */
/* Cortex-M3 System Control Space (SCS)                                */
/* ------------------------------------------------------------------ */
#define SCB_CPUID       0xE000ED00u
#define SCB_ICSR        0xE000ED04u
#define SCB_VTOR        0xE000ED08u
#define SCB_AIRCR       0xE000ED0Cu
#define SCB_CCR         0xE000ED14u
#define SCB_SHCSR       0xE000ED24u
#define SCB_CFSR        0xE000ED28u
#define SCB_HFSR        0xE000ED2Cu
#define SCB_MMFAR       0xE000ED34u
#define SCB_BFAR        0xE000ED38u
#define SCB_MPU_TYPE    0xE000ED90u
#define SCB_MPU_CTRL    0xE000ED94u
#define SCB_MPU_RNR     0xE000ED98u
#define SCB_MPU_RBAR    0xE000ED9Cu
#define SCB_MPU_RASR    0xE000EDA0u

#define SCB_AIRCR_VECTKEY       (0x5FAu << 16)
#define SCB_AIRCR_SYSRESETREQ   (1u << 2)

/* SysTick ---------------------------------------------------------- */
#define SYST_CSR        0xE000E010u
#define SYST_RVR        0xE000E014u
#define SYST_CVR        0xE000E018u
#define SYST_CALIB      0xE000E01Cu

#define SYST_CSR_ENABLE         (1u << 0)
#define SYST_CSR_TICKINT        (1u << 1)
#define SYST_CSR_CLKSOURCE      (1u << 2)
#define SYST_CSR_COUNTFLAG      (1u << 16)

#define SYST_CALIB_NOREF        (1u << 31)
#define SYST_CALIB_SKEW         (1u << 30)
#define SYST_CALIB_TENMS_MASK   0x00FFFFFFu

/* CoreSight debug units ------------------------------------------- */
/* Present on a real Cortex-M3; deliberately RAZ/WI by QEMU's PPB     */
/* default region (see hw/arm/armv7m.c in QEMU).                       */
#define DWT_CTRL        0xE0001000u
#define DWT_CYCCNT      0xE0001004u
#define FPB_CTRL        0xE0002000u
#define DEMCR           0xE000EDFCu
#define DHCSR           0xE000EDF0u

/* NVIC ------------------------------------------------------------ */
#define NVIC_ISER0      0xE000E100u
#define NVIC_ICER0      0xE000E180u
#define NVIC_ISPR0      0xE000E200u
#define NVIC_ICPR0      0xE000E280u
#define NVIC_IPR0       0xE000E400u
#define NVIC_STIR       0xE000EF00u

/* ------------------------------------------------------------------ */
/* MPS2 / AN385 board                                                  */
/* ------------------------------------------------------------------ */
#define SYSCLK_HZ       25000000u
#define UART_BAUD       115200u
#define UART_BAUDDIV    (SYSCLK_HZ / UART_BAUD)

/* CMSDK APB UART0 */
#define MPS2_UART0_BASE     0x40004000u
#define UART_DATA           (MPS2_UART0_BASE + 0x000u)
#define UART_STATE          (MPS2_UART0_BASE + 0x004u)
#define UART_CTRL           (MPS2_UART0_BASE + 0x008u)
#define UART_INTSTATUS      (MPS2_UART0_BASE + 0x00Cu)
#define UART_BAUDDIV_REG    (MPS2_UART0_BASE + 0x010u)

#define UART_STATE_TXFULL   (1u << 0)
#define UART_STATE_RXFULL   (1u << 1)
#define UART_CTRL_TXEN      (1u << 0)
#define UART_CTRL_RXEN      (1u << 1)

/* FPGA system control (SCC) */
#define MPS2_SCC_BASE       0x4002F000u
#define SCC_CFG4            (MPS2_SCC_BASE + 0x010u)
#define SCC_AID             (MPS2_SCC_BASE + 0xFF8u)
#define SCC_ID              (MPS2_SCC_BASE + 0xFFCu)

/* FPGA IO */
#define MPS2_FPGAIO_BASE    0x40028000u
#define FPGAIO_LED0         (MPS2_FPGAIO_BASE + 0x000u)
#define FPGAIO_BUTTON       (MPS2_FPGAIO_BASE + 0x008u)
#define FPGAIO_CLK0         (MPS2_FPGAIO_BASE + 0x010u)

/* SMSC LAN9220 (real board) / LAN9118 (QEMU model) at 0x40200000. */
#define MPS2_ETH_BASE       0x40200000u
#define MPS2_ETH_ID_REV     (MPS2_ETH_BASE + 0x50u)
#define MPS2_ETH_BYTE_TEST  (MPS2_ETH_BASE + 0x64u)

/* Memory map, for documentation / sanity checks */
#define MPS2_SSRAM1_BASE    0x00000000u
#define MPS2_SSRAM1_SIZE    0x00400000u
#define MPS2_SSRAM23_BASE   0x20000000u
#define MPS2_SSRAM23_SIZE   0x00400000u

#endif /* MPS2_H */

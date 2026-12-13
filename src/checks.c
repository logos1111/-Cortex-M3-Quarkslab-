/*
 * Environment checks: decide whether this firmware is running under
 * QEMU's mps2-an385 model or on a physical MPS2 AN385 board.
 *
 * Three independent observations are used:
 *
 *  1. SysTick calibration register / CLKSOURCE behaviour.
 *     QEMU's mps2 machine invents a 1 MHz SysTick reference clock
 *     (hw/arm/mps2.c, REFCLK_FRQ), so SYST_CALIB reads 0x0000270f
 *     (NOREF=0, SKEW=0, TENMS=9999) and CLKSOURCE is writable.
 *     The AN385 application note does not specify a SysTick reference
 *     clock; a real FPGA image without one reports NOREF=1
 *     (0x80000000) and ties CLKSOURCE high.
 *
 *  2. CoreSight DWT and FPB presence.
 *     QEMU leaves the whole 0xE0001000..0xE0002fff range to the PPB
 *     default region, which is RAZ/WI for privileged accesses
 *     (hw/arm/armv7m.c).  A real Cortex-M3 with the standard debug
 *     implementation reports DWT_CTRL.NUMCOMP=4 (0x40000000) and a
 *     non-zero FPB_CTRL.
 *
 *  3. Ethernet controller identity.
 *     The MPS2 AN385 board wires an SMSC LAN9220 at 0x40200000, whose
 *     ID_REV register (offset 0x50) reads 0x92200000.  QEMU explicitly
 *     substitutes the software-compatible LAN9118 model, whose ID_REV
 *     is 0x01180001 (hw/net/lan9118.c).
 *
 * Each check prints the raw values it read and its own verdict; the
 * combined result is a simple majority so that one inconclusive check
 * cannot flip the answer.
 */

#include <stdint.h>

#include "checks.h"
#include "mps2.h"
#include "uart.h"

typedef struct {
    uint32_t csr_raw;
    uint32_t calib;
    uint32_t csr_after_clear;
    int clk_source_writable;
    int verdict;
} calib_check_t;

typedef struct {
    uint32_t dwt_ctrl;
    uint32_t fpb_ctrl;
    int verdict;
} debug_check_t;

typedef struct {
    uint32_t id_rev;
    uint32_t byte_test;
    int verdict;
} eth_check_t;

static const char *verdict_text(int verdict)
{
    switch (verdict) {
    case VERDICT_EMULATOR:
        return "EMULATOR";
    case VERDICT_REAL:
        return "REAL";
    default:
        return "UNKNOWN";
    }
}

static void check_systick_calibration(calib_check_t *r)
{
    r->csr_raw = REG32(SYST_CSR);
    r->calib = REG32(SYST_CALIB);

    /* Clear CLKSOURCE and see whether the bit sticks.  With NOREF=1
     * the architecture makes CLKSOURCE read-only-high. */
    REG32(SYST_CSR) = 0;
    r->csr_after_clear = REG32(SYST_CSR);
    r->clk_source_writable =
        ((r->csr_after_clear & SYST_CSR_CLKSOURCE) == 0) ? 1 : 0;

    REG32(SYST_CSR) = r->csr_raw & ~(SYST_CSR_TICKINT | SYST_CSR_ENABLE);

    uint32_t tenms = r->calib & SYST_CALIB_TENMS_MASK;
    int noref = (r->calib & SYST_CALIB_NOREF) != 0;

    if (tenms == 9999u && !noref && r->clk_source_writable) {
        /* This is the exact signature of QEMU's invented 1 MHz refclk. */
        r->verdict = VERDICT_EMULATOR;
    } else if (noref || !r->clk_source_writable) {
        /* No reference clock: expected on an FPGA image without one. */
        r->verdict = VERDICT_REAL;
    } else {
        r->verdict = VERDICT_ERROR;
    }

    kprintf("[CHECK 1] SysTick reference clock / calibration\n");
    kprintf("  SYST_CSR (raw)          = 0x%08x\n", r->csr_raw);
    kprintf("  SYST_CALIB              = 0x%08x  (NOREF=%u SKEW=%u TENMS=%u)\n",
            r->calib,
            (r->calib & SYST_CALIB_NOREF) ? 1u : 0u,
            (r->calib & SYST_CALIB_SKEW) ? 1u : 0u,
            tenms);
    kprintf("  SYST_CSR after write 0  = 0x%08x\n", r->csr_after_clear);
    kprintf("  CLKSOURCE writable      = %s\n",
            r->clk_source_writable ? "yes" : "no");
    kprintf("  => %s%s\n", verdict_text(r->verdict),
            r->verdict == VERDICT_EMULATOR
                ? " (QEMU's 1 MHz refclk fingerprint)"
                : "");
    kprintf("\n");
}

static void check_debug_units(debug_check_t *r)
{
    r->dwt_ctrl = REG32(DWT_CTRL);
    r->fpb_ctrl = REG32(FPB_CTRL);

    if (r->dwt_ctrl == 0u && r->fpb_ctrl == 0u) {
        /* QEMU's PPB default region returns zero for both. */
        r->verdict = VERDICT_EMULATOR;
    } else if (r->dwt_ctrl != 0u) {
        r->verdict = VERDICT_REAL;
    } else {
        r->verdict = VERDICT_ERROR;
    }

    kprintf("[CHECK 2] CoreSight debug units (DWT / FPB)\n");
    kprintf("  DWT_CTRL (0xE0001000)   = 0x%08x\n", r->dwt_ctrl);
    kprintf("  FPB_CTRL (0xE0002000)   = 0x%08x\n", r->fpb_ctrl);
    kprintf("  expected on real M3     DWT_CTRL=0x40000000, FPB_CTRL!=0\n");
    kprintf("  => %s%s\n", verdict_text(r->verdict),
            r->verdict == VERDICT_EMULATOR
                ? " (debug units are RAZ/WI)"
                : "");
    kprintf("\n");
}

static void check_ethernet(eth_check_t *r)
{
    r->id_rev = REG32(MPS2_ETH_ID_REV);
    r->byte_test = REG32(MPS2_ETH_BYTE_TEST);

    uint32_t chip_id = (r->id_rev >> 16) & 0xFFFFu;

    if (chip_id == 0x9220u) {
        /* The LAN9220 that the real AN385 board uses. */
        r->verdict = VERDICT_REAL;
    } else if (chip_id == 0x0118u) {
        /* QEMU's LAN9118 stand-in. */
        r->verdict = VERDICT_EMULATOR;
    } else {
        r->verdict = VERDICT_ERROR;
    }

    kprintf("[CHECK 3] Ethernet controller identity (0x40200050 ID_REV)\n");
    kprintf("  ID_REV                  = 0x%08x  (chip ID 0x%04x)\n",
            r->id_rev, chip_id);
    kprintf("  BYTE_TEST               = 0x%08x\n", r->byte_test);
    kprintf("  expected on real MPS2   0x92200000 (LAN9220)\n");
    kprintf("  => %s%s\n", verdict_text(r->verdict),
            r->verdict == VERDICT_EMULATOR
                ? " (QEMU models LAN9118 instead)"
                : "");
    kprintf("\n");
}

int run_environment_checks(void)
{
    calib_check_t calib;
    debug_check_t debug;
    eth_check_t eth;
    unsigned emulator_votes = 0;
    unsigned real_votes = 0;
    unsigned unknown_votes = 0;

    check_systick_calibration(&calib);
    check_debug_units(&debug);
    check_ethernet(&eth);

    const int results[3] = { calib.verdict, debug.verdict, eth.verdict };
    for (unsigned i = 0; i < 3; i++) {
        if (results[i] == VERDICT_EMULATOR) {
            emulator_votes++;
        } else if (results[i] == VERDICT_REAL) {
            real_votes++;
        } else {
            unknown_votes++;
        }
    }

    kprintf("[SUMMARY] emulator=%u real=%u unknown=%u\n",
            emulator_votes, real_votes, unknown_votes);

    if (emulator_votes > real_votes) {
        return VERDICT_EMULATOR;
    }
    if (real_votes > emulator_votes) {
        return VERDICT_REAL;
    }
    return VERDICT_ERROR;
}

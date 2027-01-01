/*
 * NeurOne SW-02 Platform Layer — the STM32N657 clock setup, as a sequence
 * Document: NP-SW-CI-001 §4.17; NP-SW-001 REQ-SW02-26
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Brings the core to 600 MHz from the crystal, through PLL1.  It is written
 * against a register read and a register write, so the host test runs the same
 * code on a model of the clock controller (np_clock_n657_tests.c).  The device
 * passes the real registers (np_platform_clock.c), which also checks every offset
 * and bit below against ST's header at compile time.
 *
 * ── Why the crystal and not the internal oscillator ─────────────────────────
 *
 * The internal oscillator drifts by up to 5% over voltage and temperature
 * (DS14791 Rev 12, Table 56, p. 166).  A nominal 600 MHz could be 630 MHz, above
 * the 600 MHz maximum at the core voltage used (Table 25, p. 140), and reading the
 * registers back would not show it.
 *
 * Sequence: RM0486 Rev 5, pp. 428-429, 434, 438-442, 485-486, 498-500, 510, 569,
 * and ST's stm32n6xx_hal_rcc.c v1.4.0 (RCC_PLL_Config), read 2026-12-22 and not
 * vendored.
 */

#ifndef NP_CLOCK_N657_H
#define NP_CLOCK_N657_H

#include <stdbool.h>
#include <stdint.h>

#include "np_board_clock.h"

/* ── Targets ─────────────────────────────────────────────────────────────── */
#define NP_CLK_CPU_HZ        600000000UL   /* CLAUDE.md §4.1 */
#define NP_CLK_AXI_HZ        400000000UL   /* its maximum: DS14791 p. 140 */
#define NP_CLK_AHB_HZ        200000000UL   /* its maximum: DS14791 p. 140 */
#define NP_CLK_APB_HZ        NP_CLK_AHB_HZ /* undivided; APB's maximum is also 200 MHz */

/* ── PLL1, derived from the crystal ──────────────────────────────────────── */
/* The lowest VCO frequency that divides to both 600 and 400 MHz. */
#define NP_CLK_VCO_HZ        1200000000UL
#define NP_CLK_PLL_DIVM      1UL
#define NP_CLK_PLL_DIVN      (NP_CLK_VCO_HZ / (NP_BOARD_HSE_HZ / NP_CLK_PLL_DIVM))
#define NP_CLK_IC_CPU_DIV    (NP_CLK_VCO_HZ / NP_CLK_CPU_HZ)
#define NP_CLK_IC_AXI_DIV    (NP_CLK_VCO_HZ / NP_CLK_AXI_HZ)

_Static_assert(NP_BOARD_HSE_HZ >= 16000000UL && NP_BOARD_HSE_HZ <= 48000000UL,
               "the crystal is outside 16 to 48 MHz (DS14791 p. 162)");
#define NP_CLK_USB_REF_OK(hz)  ((hz) == 19200000UL || (hz) == 20000000UL || (hz) == 24000000UL)
_Static_assert(NP_CLK_USB_REF_OK(NP_BOARD_HSE_HZ) || NP_CLK_USB_REF_OK(NP_BOARD_HSE_HZ / 2UL),
               "neither the crystal nor half of it is 19.2, 20 or 24 MHz, so USB would have no reference (RM0486 p. 459)");
_Static_assert(NP_BOARD_HSE_HZ / NP_CLK_PLL_DIVM >= 5000000UL &&
               NP_BOARD_HSE_HZ / NP_CLK_PLL_DIVM <= 50000000UL,
               "the PLL's phase detector input is outside 5 to 50 MHz (DS14791 Table 59)");
_Static_assert(NP_CLK_PLL_DIVN * (NP_BOARD_HSE_HZ / NP_CLK_PLL_DIVM) == NP_CLK_VCO_HZ,
               "this crystal cannot give the VCO frequency exactly in integer mode");
_Static_assert(NP_CLK_PLL_DIVN >= 16UL && NP_CLK_PLL_DIVN <= 640UL,
               "DIVN is outside 16 to 640 (RM0486 p. 437)");
_Static_assert(NP_CLK_VCO_HZ >= 800000000UL && NP_CLK_VCO_HZ <= 3200000000UL,
               "the VCO is outside 800 to 3200 MHz (RM0486 p. 437)");
_Static_assert(NP_CLK_IC_CPU_DIV * NP_CLK_CPU_HZ == NP_CLK_VCO_HZ &&
               NP_CLK_IC_AXI_DIV * NP_CLK_AXI_HZ == NP_CLK_VCO_HZ,
               "the CPU or AXI clock is not a whole division of the VCO");
_Static_assert(NP_CLK_AXI_HZ == 2UL * NP_CLK_AHB_HZ, "AHB is AXI divided by 2 below");

/* ── RCC register offsets and fields ─────────────────────────────────────── */
#define NP_RCC_CR            0x0000U
#define NP_RCC_SR            0x0004U
#define NP_RCC_CFGR1         0x0020U
#define NP_RCC_CFGR2         0x0024U
#define NP_RCC_HSECFGR       0x0054U
#define NP_RCC_PLL1CFGR1     0x0080U
#define NP_RCC_PLL1CFGR2     0x0084U
#define NP_RCC_PLL1CFGR3     0x0088U
#define NP_RCC_IC1CFGR       0x00C4U
#define NP_RCC_IC2CFGR       0x00C8U
#define NP_RCC_IC6CFGR       0x00D8U
#define NP_RCC_IC11CFGR      0x00ECU
#define NP_RCC_CIER          0x0124U
#define NP_RCC_DIVENR        0x0240U
#define NP_RCC_CSR           0x0800U   /* write 1 to set a CR bit       */
#define NP_RCC_DIVENSR       0x0A40U   /* write 1 to set a DIVENR bit   */
#define NP_RCC_CCR           0x1000U   /* write 1 to clear a CR bit     */
#define NP_RCC_DIVENCR       0x1240U   /* write 1 to clear a DIVENR bit */

/* CR, CSR, CCR and SR use the same bit for one oscillator. */
#define NP_RCC_HSI           (1UL << 3)
#define NP_RCC_HSE           (1UL << 4)
#define NP_RCC_PLL1          (1UL << 8)

#define NP_RCC_CPUSW_POS     16U
#define NP_RCC_CPUSWS_POS    20U
#define NP_RCC_SYSSW_POS     24U
#define NP_RCC_SYSSWS_POS    28U
#define NP_RCC_SW_HSI        0UL
#define NP_RCC_SW_IC         3UL       /* CPU: ic1.  Buses: ic2, ic6 and ic11 */
#define NP_RCC_SW_FIELDS     ((3UL << NP_RCC_CPUSW_POS) | (3UL << NP_RCC_SYSSW_POS))
#define NP_RCC_SWS_FIELDS    ((3UL << NP_RCC_CPUSWS_POS) | (3UL << NP_RCC_SYSSWS_POS))

#define NP_RCC_PPRE_FIELDS   ((7UL << 0) | (7UL << 4) | (7UL << 12) | (7UL << 16))
#define NP_RCC_HPRE_FIELD    (7UL << 20)
#define NP_RCC_HPRE_DIV2     (1UL << 20)

#define NP_RCC_HSECSSON      (1UL << 7)
#define NP_RCC_HSECSSBYP     (1UL << 10)
#define NP_RCC_HSEBYP        (1UL << 15)
#define NP_RCC_HSECSSIE      (1UL << 17)

#define NP_RCC_DIVN_POS      8U
#define NP_RCC_DIVN_FIELD    (0xFFFUL << NP_RCC_DIVN_POS)
#define NP_RCC_DIVM_POS      20U
#define NP_RCC_DIVM_FIELD    (0x3FUL << NP_RCC_DIVM_POS)
#define NP_RCC_PLLBYP        (1UL << 27)
#define NP_RCC_PLLSEL_FIELD  (7UL << 28)
#define NP_RCC_PLLSEL_HSE    (2UL << 28)
#define NP_RCC_DIVNFRAC      0xFFFFFFUL
#define NP_RCC_MODSSRST      (1UL << 0)
#define NP_RCC_MODSSDIS      (1UL << 2)
#define NP_RCC_MODDSEN       (1UL << 3)
#define NP_RCC_PDIV_FIELDS   ((7UL << 24) | (7UL << 27))
#define NP_RCC_PDIV_BOTH_1   ((1UL << 24) | (1UL << 27))
#define NP_RCC_PDIVEN        (1UL << 30)

#define NP_RCC_ICINT_POS     16U
#define NP_RCC_IC_FIELDS     ((0xFFUL << NP_RCC_ICINT_POS) | (3UL << 28))
#define NP_RCC_IC1EN         (1UL << 0)
#define NP_RCC_IC2EN         (1UL << 1)
#define NP_RCC_IC6EN         (1UL << 5)
#define NP_RCC_IC11EN        (1UL << 10)
#define NP_RCC_ICS           (NP_RCC_IC1EN | NP_RCC_IC2EN | NP_RCC_IC6EN | NP_RCC_IC11EN)

/* ── The sequence ────────────────────────────────────────────────────────── */

typedef struct {
    uint32_t (*rd)(void *ctx, uint32_t offset);
    void     (*wr)(void *ctx, uint32_t offset, uint32_t value);
    void      *ctx;
} np_clk_ops_t;

/* Which wait ran out.  Every one but the last leaves the CPU on the internal
 * oscillator or on the clock it arrived with. */
typedef enum {
    NP_CLK_OK = 0,
    NP_CLK_HSI_NOT_READY,
    NP_CLK_NOT_ON_HSI,
    NP_CLK_PLL_NOT_OFF,
    NP_CLK_HSE_NOT_OFF,
    NP_CLK_HSE_NOT_READY,
    NP_CLK_HSE_NOT_STEADY,
    NP_CLK_PLL_NOT_LOCKED,
    NP_CLK_NOT_ON_PLL,
} np_clk_result_t;

/* Polls before a wait gives up (UC-432).  Not a measurement: it only has to
 * outlast the slowest wait, the crystal's start-up, typically 2 ms (DS14791
 * Table 50).  A poll takes at least one cycle, and the CPU is at 64 MHz by then,
 * so this is at least 31 ms. */
#define NP_CLK_MAX_POLLS     2000000UL

/* Polls that last at least the crystal's settling time.  A poll takes at least one
 * cycle, and the internal oscillator the CPU runs from here is at most 67.2 MHz (64
 * MHz + 5%, DS14791 Table 56), rounded up.  A real poll takes several cycles, so
 * the wait is several times longer than asked. */
#define NP_CLK_HSE_SETTLE_POLLS  (NP_BOARD_HSE_SETTLE_US * 68UL)

static inline void np_clk_modify(const np_clk_ops_t *o, uint32_t reg, uint32_t clear, uint32_t set)
{
    o->wr(o->ctx, reg, (o->rd(o->ctx, reg) & ~clear) | set);
}

static inline bool np_clk_wait(const np_clk_ops_t *o, uint32_t reg, uint32_t mask, uint32_t want)
{
    for (uint32_t i = 0U; i < NP_CLK_MAX_POLLS; i++) {
        if ((o->rd(o->ctx, reg) & mask) == want) {
            return true;
        }
    }
    return false;
}

static inline np_clk_result_t np_clk_start_600mhz(const np_clk_ops_t *o)
{
    /* 1. CPU and buses to the internal oscillator, so nothing runs from the PLL
     *    or the dividers while they change. */
    o->wr(o->ctx, NP_RCC_CSR, NP_RCC_HSI);
    if (!np_clk_wait(o, NP_RCC_SR, NP_RCC_HSI, NP_RCC_HSI)) {
        return NP_CLK_HSI_NOT_READY;
    }
    np_clk_modify(o, NP_RCC_CFGR1, NP_RCC_SW_FIELDS, 0U);
    if (!np_clk_wait(o, NP_RCC_CFGR1, NP_RCC_SWS_FIELDS, 0U)) {
        return NP_CLK_NOT_ON_HSI;
    }

    /* 2. PLL1 off before its source: the boot ROM may have left it running. */
    o->wr(o->ctx, NP_RCC_CCR, NP_RCC_PLL1);
    if (!np_clk_wait(o, NP_RCC_SR, NP_RCC_PLL1, 0U)) {
        return NP_CLK_PLL_NOT_OFF;
    }

    /* 3. The crystal: off, not bypassed, on. */
    o->wr(o->ctx, NP_RCC_CCR, NP_RCC_HSE);
    if (!np_clk_wait(o, NP_RCC_SR, NP_RCC_HSE, 0U)) {
        return NP_CLK_HSE_NOT_OFF;
    }
    np_clk_modify(o, NP_RCC_HSECFGR, NP_RCC_HSEBYP | NP_RCC_HSECSSBYP, 0U);
    o->wr(o->ctx, NP_RCC_CSR, NP_RCC_HSE);
    if (!np_clk_wait(o, NP_RCC_SR, NP_RCC_HSE, NP_RCC_HSE)) {
        return NP_CLK_HSE_NOT_READY;
    }
    /* Ready means the first cycles were seen, not a stable clock (ES0620 §2.2.24).
     * Nothing uses the crystal until it has had time to settle. */
    for (uint32_t i = 0U; i < NP_CLK_HSE_SETTLE_POLLS; i++) {
        if ((o->rd(o->ctx, NP_RCC_SR) & NP_RCC_HSE) == 0U) {
            return NP_CLK_HSE_NOT_STEADY;
        }
    }

    /* 4. Watch the crystal from here on.  If it fails, the hardware turns PLL1 off
     *    (RM0486 p. 438), so assume the CPU stops: the heartbeat stops with it and
     *    the safety MCU cuts stimulation, with no software involved.  HSECSSBYP
     *    stays 0 to keep it that way.  With it set, the PLL would relock on a slower
     *    clock and the halt would depend on the NMI handler (p. 434). */
    np_clk_modify(o, NP_RCC_CIER, 0U, NP_RCC_HSECSSIE);
    np_clk_modify(o, NP_RCC_HSECFGR, 0U, NP_RCC_HSECSSON);

    /* 5. PLL1, integer mode, both post-dividers at 1.  Its bypass is on at reset. */
    np_clk_modify(o, NP_RCC_PLL1CFGR3, 0U, NP_RCC_MODSSDIS);
    np_clk_modify(o, NP_RCC_PLL1CFGR1,
                  NP_RCC_PLLBYP | NP_RCC_PLLSEL_FIELD | NP_RCC_DIVM_FIELD | NP_RCC_DIVN_FIELD,
                  NP_RCC_PLLSEL_HSE | (NP_CLK_PLL_DIVM << NP_RCC_DIVM_POS) |
                      (NP_CLK_PLL_DIVN << NP_RCC_DIVN_POS));
    np_clk_modify(o, NP_RCC_PLL1CFGR2, NP_RCC_DIVNFRAC, 0U);
    np_clk_modify(o, NP_RCC_PLL1CFGR3, NP_RCC_MODDSEN | NP_RCC_PDIV_FIELDS,
                  NP_RCC_PDIV_BOTH_1 | NP_RCC_MODSSRST | NP_RCC_PDIVEN);
    o->wr(o->ctx, NP_RCC_CSR, NP_RCC_PLL1);
    if (!np_clk_wait(o, NP_RCC_SR, NP_RCC_PLL1, NP_RCC_PLL1)) {
        return NP_CLK_PLL_NOT_LOCKED;
    }

    /* 6. The dividers, each off while it changes, all from PLL1 (selector 0).  The
     *    buses need ic2, ic6 and ic11 all on to switch (RM0486 p. 442). */
    o->wr(o->ctx, NP_RCC_DIVENCR, NP_RCC_ICS);
    np_clk_modify(o, NP_RCC_IC1CFGR,  NP_RCC_IC_FIELDS, (NP_CLK_IC_CPU_DIV - 1UL) << NP_RCC_ICINT_POS);
    np_clk_modify(o, NP_RCC_IC2CFGR,  NP_RCC_IC_FIELDS, (NP_CLK_IC_AXI_DIV - 1UL) << NP_RCC_ICINT_POS);
    np_clk_modify(o, NP_RCC_IC6CFGR,  NP_RCC_IC_FIELDS, (NP_CLK_IC_AXI_DIV - 1UL) << NP_RCC_ICINT_POS);
    np_clk_modify(o, NP_RCC_IC11CFGR, NP_RCC_IC_FIELDS, (NP_CLK_IC_AXI_DIV - 1UL) << NP_RCC_ICINT_POS);
    o->wr(o->ctx, NP_RCC_DIVENSR, NP_RCC_ICS);

    /* 7. The bus prescalers BEFORE the buses speed up.  APB stays undivided: its
     *    prescalers do not work on this part (ES0620 §2.2.1, p. 7). */
    np_clk_modify(o, NP_RCC_CFGR2, NP_RCC_HPRE_FIELD | NP_RCC_PPRE_FIELDS, NP_RCC_HPRE_DIV2);

    /* 8. Switch. */
    np_clk_modify(o, NP_RCC_CFGR1, NP_RCC_SW_FIELDS,
                  (NP_RCC_SW_IC << NP_RCC_CPUSW_POS) | (NP_RCC_SW_IC << NP_RCC_SYSSW_POS));
    if (!np_clk_wait(o, NP_RCC_CFGR1, NP_RCC_SWS_FIELDS, NP_RCC_SWS_FIELDS)) {
        return NP_CLK_NOT_ON_PLL;
    }
    return NP_CLK_OK;
}

#endif /* NP_CLOCK_N657_H */

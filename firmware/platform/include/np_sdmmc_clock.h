/*
 * NeurOne SW-02 Platform Layer — the SDMMC's input clock and its divider
 * Document: NP-SW-CI-001 §4.20; NP-SW-001 REQ-SW02-19
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The driver runs the SDMMC from the AHB clock.  That clock always runs while the
 * CPU does, and needs no divider that the clock setup or the boot ROM owns.
 *
 * It differs between the images: the bootloader keeps the clocks the boot ROM left,
 * and the application runs its AHB at 200 MHz.  So it is worked out from RCC as it
 * reads now.  The result is the HIGHEST frequency the clock can have: the internal
 * oscillator counts at its upper tolerance and a fractional PLL factor is rounded
 * up.  A divider chosen from it cannot exceed the card's limit.
 *
 * 0 means "cannot be determined", and the driver then refuses to clock the card:
 * a source that is not ready, the MSI or the I2S pin (no tolerance or frequency is
 * on record here), a bypassed or spread-spectrum PLL, or a factor out of range.
 *
 * Field positions are checked against ST's header where the driver is compiled.
 * The clock tree is ST RM0486 Rev 5's, and matches ST's stm32n6xx_hal_rcc.c.
 */

#ifndef NP_SDMMC_CLOCK_H
#define NP_SDMMC_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#include "np_board_clock.h"
#include "np_clock_n657.h"

/* The internal oscillator: 64 MHz before HSIDIV, up to 5% fast over voltage and
 * temperature (DS14791 Rev 12, Table 56, p. 166). */
#define NP_HSI_MAX_HZ            (64000000UL / 100UL * 105UL)

#define NP_RCC_HSICFGR           0x0048U
#define NP_RCC_HSIDIV_POS        7U
#define NP_RCC_PLL_STRIDE        0x10U     /* PLL2 to PLL4 repeat PLL1's registers */
#define NP_RCC_HPRE_POS          20U
#define NP_RCC_PDIV2_POS         24U
#define NP_RCC_PDIV1_POS         27U
#define NP_RCC_ICSEL_POS         28U

typedef struct {
    uint32_t sr;
    uint32_t cfgr1;
    uint32_t cfgr2;
    uint32_t hsicfgr;
    uint32_t ic2cfgr;
    uint32_t divenr;
    uint32_t pll[4][3];         /* PLLnCFGR1 to PLLnCFGR3 */
} np_ahb_clk_regs_t;

/* n / d by shift and subtract: the bootloader links with -nostdlib, so there is no
 * __aeabi_uldivmod.  d is not 0. */
static inline uint64_t np_udiv64_32(uint64_t n, uint32_t d)
{
    uint64_t q = 0U;
    uint64_t r = 0U;
    for (int i = 63; i >= 0; i--) {
        r = (r << 1U) | ((n >> 63U) & 1U);
        n <<= 1U;
        q <<= 1U;
        if (r >= d) {
            r -= d;
            q |= 1U;
        }
    }
    return q;
}

static inline uint32_t np_hsi_max_hz(const np_ahb_clk_regs_t *r)
{
    return ((r->sr & NP_RCC_HSI) != 0U) ? (NP_HSI_MAX_HZ >> ((r->hsicfgr >> NP_RCC_HSIDIV_POS) & 3UL)) : 0U;
}

static inline uint32_t np_hse_hz(const np_ahb_clk_regs_t *r)
{
    return ((r->sr & NP_RCC_HSE) != 0U) ? NP_BOARD_HSE_HZ : 0U;
}

/* ic2, the bus clock's divider, as the highest frequency it can have. */
static inline uint32_t np_ic2_max_hz(const np_ahb_clk_regs_t *r)
{
    uint32_t n = (r->ic2cfgr >> NP_RCC_ICSEL_POS) & 3UL;
    const uint32_t *pll = r->pll[n];
    uint32_t ref;
    uint32_t divm  = (pll[0] & NP_RCC_DIVM_FIELD) >> NP_RCC_DIVM_POS;
    uint32_t divn  = (pll[0] & NP_RCC_DIVN_FIELD) >> NP_RCC_DIVN_POS;
    uint32_t pdiv1 = (pll[2] >> NP_RCC_PDIV1_POS) & 7UL;
    uint32_t pdiv2 = (pll[2] >> NP_RCC_PDIV2_POS) & 7UL;
    uint32_t icdiv = ((r->ic2cfgr >> NP_RCC_ICINT_POS) & 0xFFUL) + 1UL;

    switch (pll[0] & NP_RCC_PLLSEL_FIELD) {
    case 0UL:               ref = np_hsi_max_hz(r); break;
    case NP_RCC_PLLSEL_HSE: ref = np_hse_hz(r);     break;
    default:                ref = 0U;               break;
    }
    if ((r->divenr & NP_RCC_IC2EN) == 0U || (r->sr & (NP_RCC_PLL1 << n)) == 0U ||
        (pll[0] & NP_RCC_PLLBYP) != 0U || (pll[2] & NP_RCC_PDIVEN) == 0U ||
        (pll[2] & NP_RCC_MODSSDIS) == 0U ||
        ref == 0U || divm == 0U || divn == 0U || pdiv1 == 0U || pdiv2 == 0U) {
        return 0U;
    }
    if ((pll[1] & NP_RCC_DIVNFRAC) != 0U) {
        divn++;
    }
    uint32_t d  = divm * pdiv1 * pdiv2 * icdiv;     /* at most 63 x 7 x 7 x 256 */
    uint64_t hz = np_udiv64_32((uint64_t)ref * divn + (d - 1U), d);
    return (hz > UINT32_MAX) ? 0U : (uint32_t)hz;
}

/* The AHB clock's highest possible frequency, or 0 when it cannot be determined. */
static inline uint32_t np_ahb_max_hz(const np_ahb_clk_regs_t *r)
{
    uint32_t bus;
    switch ((r->cfgr1 >> NP_RCC_SYSSWS_POS) & 3UL) {
    case NP_RCC_SW_HSI: bus = np_hsi_max_hz(r); break;
    case 2UL:           bus = np_hse_hz(r);     break;
    case NP_RCC_SW_IC:  bus = np_ic2_max_hz(r); break;
    default:            bus = 0U;               break;      /* the MSI */
    }
    uint32_t shift = (r->cfgr2 & NP_RCC_HPRE_FIELD) >> NP_RCC_HPRE_POS;
    uint32_t down  = bus >> shift;
    return down + (((down << shift) != bus) ? 1U : 0U);
}

/* ── The divider: card clock = input / (2 x CLKDIV), or the input when 0 ─── */
#define NP_SDMMC_CLKDIV_MAX      1023UL    /* CLKCR.CLKDIV is 10 bits, RM0486 p. 1434 */

typedef struct {
    uint32_t clkdiv;
    uint32_t card_hz;           /* highest possible */
} np_sdmmc_div_t;

/* The fastest card clock at or under max_hz.  False when either is 0, or no divider
 * is large enough. */
static inline bool np_sdmmc_div_select(uint32_t in_hz, uint32_t max_hz, np_sdmmc_div_t *out)
{
    if (in_hz == 0U || max_hz == 0U || max_hz > UINT32_MAX / 2U) {
        return false;
    }
    uint32_t div = 0U;
    if (in_hz > max_hz) {
        div = in_hz / (2U * max_hz) + (((in_hz % (2U * max_hz)) != 0U) ? 1U : 0U);
    }
    if (div > NP_SDMMC_CLKDIV_MAX) {
        return false;
    }
    out->clkdiv  = div;
    out->card_hz = (div == 0U) ? in_hz : (in_hz / (2U * div) + (((in_hz % (2U * div)) != 0U) ? 1U : 0U));
    return true;
}

#endif /* NP_SDMMC_CLOCK_H */

/*
 * NeurOne Bootloader — USDHC2 clock: root frequency and SD clock divider (OI-RESET-01)
 * Document: NP-FW-EMMC-002 §B.3 (R-5, R-7a), NP-SW-001 REQ-SW02-19
 *
 * ── Why this exists ─────────────────────────────────────────────────────────
 *
 * Until 2026-12-01 np_emmc_init() wrote two fixed dividers and assumed a
 * 200 MHz USDHC2 root that nothing in the tree sets.  Both were wrong.  The
 * identification value, SDCLKFS 0xFF, is not an encoding the controller
 * defines: the field holds the prescaler halved, and the prescaler is a power
 * of two.  The "200 MHz / 4 = 50 MHz" value was SDCLKFS 0x01, DVS 0, which is
 * divide by 2: 100 MHz from a 200 MHz root, twice the JEDEC ceiling.
 *
 * Now the root is read back from the clock controller's own registers, and the
 * divider is chosen so the SD clock never exceeds its ceiling.  A root that
 * cannot be determined, or a ceiling no divider reaches, is refused: the
 * driver never clocks the card at a guessed rate.
 *
 * ── The ceilings (JEDEC JESD84-B51) ─────────────────────────────────────────
 *
 *   identification (open drain)  fOD <= 400 kHz   §6.4, Tables 208 and 209
 *   backward-compatible timing   fPP <= 26 MHz    Table 209
 *   high-speed timing            fPP <= 52 MHz    Table 208, only after
 *                                                 HS_TIMING is set (§6.6.2.1)
 *                                                 and only on a device whose
 *                                                 DEVICE_TYPE [196] bit 1 says
 *                                                 52 MHz (§7.4.59, Table 137)
 *
 * ── Where the root comes from ───────────────────────────────────────────────
 *
 * The formulas are NXP's, from the MCUXpresso SDK 2.16.0 clock driver
 * (devices/MIMXRT1062/drivers/fsl_clock.c, CLOCK_GetPllFreq(kCLOCK_PllSys) and
 * CLOCK_GetSysPfdFreq(); fsl_clock.h, CLOCK_GetOscFreq()), read 2026-12-01 and
 * not vendored.  The register fields are from the vendored MIMXRT1062.h:
 *
 *   PLL2 (528 PLL) = Fref x (DIV_SELECT ? 22 : 20) + Fref x NUM / DENOM,
 *                    or Fref itself when BYPASS is set
 *   PLL2 PFDn      = PLL2 x 18 / PFDn_FRAC
 *   USDHC2 root    = (CSCMR1.USDHC2_CLK_SEL ? PFD0 : PFD2) / (CSCDR1.USDHC2_PODF + 1)
 *   Fref           = 24 MHz when XTALOSC24M LOWPWR_CTRL.OSC_SEL selects the RC
 *                    oscillator, else the board's crystal
 *
 * This header is stricter than the SDK, which computes a frequency whatever
 * the state.  It returns 0, "unknown", for a PLL that is powered down, not
 * enabled or not locked, a bypass source other than the 24 MHz oscillator, a
 * gated PFD, a PFD fraction outside 12..35 (the range the SDK's own
 * CLOCK_InitSysPfd() asserts), or a zero DENOM.
 *
 * The board crystal is a board decision that has not been made: the caller
 * passes it, and np_emmc.c passes NP_BOARD_XTAL_HZ, PROVISIONAL (UC-247).
 *
 * ── The divider (MCUXpresso SDK 2.16.0 fsl_usdhc.c, USDHC_SetSdClock()) ─────
 *
 *   SD clock = root / (prescaler x divisor)
 *   prescaler in {1, 2, 4, ... 256}; SYS_CTRL.SDCLKFS = prescaler >> 1
 *   divisor   in 1..16;              SYS_CTRL.DVS     = divisor - 1
 *
 * SDCLKFS 0 divides by 1 in single data rate and by 2 in dual data rate.  This
 * driver never enables DDR, so 0 is divide by 1 here.  The search takes the
 * smallest prescaler with a divisor that brings the clock to or under the
 * ceiling, so the result is never over the ceiling.  It is not always the
 * nearest frequency under it, and does not need to be.
 */
#ifndef NP_USDHC_CLOCK_H
#define NP_USDHC_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* JESD84-B51 Tables 208 and 209. */
#define NP_EMMC_FOD_MAX_HZ          400000UL
#define NP_EMMC_FPP_BC_MAX_HZ       26000000UL
#define NP_EMMC_FPP_HS_MAX_HZ       52000000UL
#define NP_EMMC_EXTCSD_DEVICE_TYPE  196U
#define NP_EMMC_DEVICE_TYPE_HS52    0x02U       /* bit 1: High-Speed at 52 MHz */

/* MIMXRT1062.h field definitions, restated because the bootloader does not
 * include the device header (np_emmc.c's file comment). */
#define NP_PLL_SYS_DIV_SELECT       0x00000001U
#define NP_PLL_SYS_POWERDOWN        0x00001000U
#define NP_PLL_SYS_ENABLE           0x00002000U
#define NP_PLL_SYS_BYPASS_CLK_SRC   0x0000C000U    /* 0: 24 MHz oscillator */
#define NP_PLL_SYS_BYPASS           0x00010000U
#define NP_PLL_SYS_LOCK             0x80000000U
#define NP_PLL_SYS_FRACTION_MASK    0x3FFFFFFFU    /* NUM.A and DENOM.B    */
#define NP_PFD_528_PFD0_FRAC_SHIFT  0U
#define NP_PFD_528_PFD0_CLKGATE     0x00000080U
#define NP_PFD_528_PFD2_FRAC_SHIFT  16U
#define NP_PFD_528_PFD2_CLKGATE     0x00800000U
#define NP_PFD_FRAC_MASK            0x3FUL
#define NP_PFD_FRAC_MIN             12UL
#define NP_PFD_FRAC_MAX             35UL
#define NP_CSCMR1_USDHC2_CLK_SEL    0x00020000U    /* 1: PFD0, 0: PFD2     */
#define NP_CSCDR1_USDHC2_PODF_SHIFT 16U
#define NP_CSCDR1_USDHC2_PODF_MASK  0x7UL
#define NP_LOWPWR_CTRL_OSC_SEL      0x00000010U    /* 1: RC oscillator     */
#define NP_RC_OSC_HZ                24000000UL

#define NP_USDHC_SDCLKFS_SHIFT      8U
#define NP_USDHC_SDCLKFS_MASK       0x0000FF00U
#define NP_USDHC_DVS_SHIFT          4U
#define NP_USDHC_DVS_MASK           0x000000F0U
#define NP_USDHC_PRESCALER_MAX      256UL
#define NP_USDHC_DIVISOR_MAX        16UL

/* The registers the root depends on, as read. */
typedef struct {
    uint32_t pll_sys;
    uint32_t pll_sys_num;
    uint32_t pll_sys_denom;
    uint32_t pfd_528;
    uint32_t cscmr1;
    uint32_t cscdr1;
    uint32_t lowpwr_ctrl;
} np_usdhc_clk_regs_t;

/* n / d for a 64-bit n and a non-zero 32-bit d, by shift and subtract.  The
 * bootloader links with -nostdlib, so there is no __aeabi_uldivmod; every
 * shift here is by one bit, which the compiler emits inline. */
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

/* The USDHC2 root in Hz, or 0 when it cannot be determined. */
static inline uint32_t np_usdhc2_root_hz(const np_usdhc_clk_regs_t *r, uint32_t board_xtal_hz)
{
    uint32_t fref = ((r->lowpwr_ctrl & NP_LOWPWR_CTRL_OSC_SEL) != 0U) ? NP_RC_OSC_HZ : board_xtal_hz;
    uint64_t pll;
    uint32_t frac;
    uint32_t podf;
    uint64_t root;

    if (fref == 0U) {
        return 0U;
    }
    if ((r->pll_sys & NP_PLL_SYS_BYPASS) != 0U) {
        if ((r->pll_sys & NP_PLL_SYS_BYPASS_CLK_SRC) != 0U) {
            return 0U;                                  /* CLK1_N/P: unknown */
        }
        pll = fref;
    } else {
        uint32_t num   = r->pll_sys_num & NP_PLL_SYS_FRACTION_MASK;
        uint32_t denom = r->pll_sys_denom & NP_PLL_SYS_FRACTION_MASK;
        if ((r->pll_sys & NP_PLL_SYS_POWERDOWN) != 0U ||
            (r->pll_sys & NP_PLL_SYS_ENABLE) == 0U ||
            (r->pll_sys & NP_PLL_SYS_LOCK) == 0U || denom == 0U) {
            return 0U;
        }
        pll = (uint64_t)fref * (((r->pll_sys & NP_PLL_SYS_DIV_SELECT) != 0U) ? 22U : 20U) +
              np_udiv64_32((uint64_t)fref * num, denom);
    }

    if ((r->cscmr1 & NP_CSCMR1_USDHC2_CLK_SEL) != 0U) {
        if ((r->pfd_528 & NP_PFD_528_PFD0_CLKGATE) != 0U) {
            return 0U;
        }
        frac = (r->pfd_528 >> NP_PFD_528_PFD0_FRAC_SHIFT) & NP_PFD_FRAC_MASK;
    } else {
        if ((r->pfd_528 & NP_PFD_528_PFD2_CLKGATE) != 0U) {
            return 0U;
        }
        frac = (r->pfd_528 >> NP_PFD_528_PFD2_FRAC_SHIFT) & NP_PFD_FRAC_MASK;
    }
    if (frac < NP_PFD_FRAC_MIN || frac > NP_PFD_FRAC_MAX) {
        return 0U;
    }
    podf = (r->cscdr1 >> NP_CSCDR1_USDHC2_PODF_SHIFT) & NP_CSCDR1_USDHC2_PODF_MASK;
    root = np_udiv64_32(np_udiv64_32(pll * 18U, frac), podf + 1U);
    return (root > UINT32_MAX) ? 0U : (uint32_t)root;
}

/* The data-transfer ceiling after HS_TIMING is set: 52 MHz only on a device
 * that declares it, otherwise 26 MHz. */
static inline uint32_t np_emmc_fpp_max_hz(const uint8_t *ext_csd)
{
    return ((ext_csd[NP_EMMC_EXTCSD_DEVICE_TYPE] & NP_EMMC_DEVICE_TYPE_HS52) != 0U)
               ? NP_EMMC_FPP_HS_MAX_HZ : NP_EMMC_FPP_BC_MAX_HZ;
}

/* A divider as chosen: the SYS_CTRL field bits and the clock it gives. */
typedef struct {
    uint32_t sys_ctrl_bits;     /* SDCLKFS | DVS, ready to OR into SYS_CTRL */
    uint32_t sd_hz;             /* root / (prescaler x divisor)             */
} np_usdhc_div_t;

/* Chooses a divider for which root / (prescaler x divisor) <= max_hz.  False,
 * and nothing chosen, when root or max_hz is 0 or no divider reaches max_hz. */
static inline bool np_usdhc_div_select(uint32_t root_hz, uint32_t max_hz, np_usdhc_div_t *out)
{
    if (root_hz == 0U || max_hz == 0U) {
        return false;
    }
    /* ceil(root / (pre x max)) = ceil(ceil(root / pre) / max), so every step
     * stays in 32 bits. */
    for (uint32_t pre = 1U; pre <= NP_USDHC_PRESCALER_MAX; pre <<= 1U) {
        uint32_t q   = (root_hz / pre) + (((root_hz % pre) != 0U) ? 1U : 0U);
        uint32_t div = (q / max_hz) + (((q % max_hz) != 0U) ? 1U : 0U);
        if (div == 0U) {
            div = 1U;
        }
        if (div <= NP_USDHC_DIVISOR_MAX) {
            out->sys_ctrl_bits = (((pre >> 1U) << NP_USDHC_SDCLKFS_SHIFT) & NP_USDHC_SDCLKFS_MASK) |
                                 (((div - 1U) << NP_USDHC_DVS_SHIFT) & NP_USDHC_DVS_MASK);
            out->sd_hz = root_hz / (pre * div);
            return true;
        }
    }
    return false;
}

#endif /* NP_USDHC_CLOCK_H */

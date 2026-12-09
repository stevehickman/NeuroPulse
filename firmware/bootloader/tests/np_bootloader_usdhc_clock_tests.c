/*
 * NeurOne Bootloader — USDHC2 clock root and divider, host tests (OI-RESET-01)
 * Document: NP-FW-EMMC-002 §B.3, NP-SW-001 REQ-SW02-19
 *
 * np_emmc_init() reads the clock registers on the target.  What it computes
 * from them is in np_usdhc_clock.h and is checked here: the root frequency by
 * NXP's formulas (MCUXpresso SDK 2.16.0 fsl_clock.c), the states in which it is
 * unknown, and a divider that never takes the SD clock over the JEDEC
 * JESD84-B51 ceiling (Tables 208 and 209).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_usdhc_clock.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

#define XTAL 24000000UL

/* PLL2 at 528 MHz (DIV_SELECT 1, NUM 0, DENOM 1), enabled and locked; PFD2
 * FRAC 24 (396 MHz), PFD0 FRAC 27 (352 MHz); USDHC2 from PFD2, PODF 1 (/2):
 * the reset values of the USDHC2 selectors, giving 198 MHz. */
static np_usdhc_clk_regs_t regs_198(void)
{
    np_usdhc_clk_regs_t r;
    memset(&r, 0, sizeof(r));
    r.pll_sys       = NP_PLL_SYS_DIV_SELECT | NP_PLL_SYS_ENABLE | NP_PLL_SYS_LOCK;
    r.pll_sys_num   = 0U;
    r.pll_sys_denom = 1U;
    r.pfd_528       = (24UL << NP_PFD_528_PFD2_FRAC_SHIFT) | (27UL << NP_PFD_528_PFD0_FRAC_SHIFT);
    r.cscmr1        = 0U;
    r.cscdr1        = 1UL << NP_CSCDR1_USDHC2_PODF_SHIFT;
    r.lowpwr_ctrl   = 0U;
    return r;
}

/* @verifies REQ-SW02-19#a */
static void test_root_from_pfd2_and_pfd0(void)
{
    np_usdhc_clk_regs_t r = regs_198();
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 198000000UL, "PLL2 528 MHz, PFD2 FRAC 24, PODF /2: 198 MHz");
    r.cscmr1 = NP_CSCMR1_USDHC2_CLK_SEL;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 176000000UL, "CLK_SEL 1 takes PFD0 (FRAC 27, 352 MHz): 176 MHz");
    r.cscmr1 = 0U;
    r.cscdr1 = 0U;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 396000000UL, "PODF 0 divides by 1");
    r.cscdr1 = 7UL << NP_CSCDR1_USDHC2_PODF_SHIFT;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 49500000UL, "PODF 7 divides by 8");
}

/* @verifies REQ-SW02-19#a */
static void test_root_pll_fraction_and_div_select(void)
{
    np_usdhc_clk_regs_t r = regs_198();
    r.pll_sys &= ~NP_PLL_SYS_DIV_SELECT;
    r.cscdr1 = 0U;
    /* PLL2 = 24 x 20 = 480 MHz; PFD2 = 480 x 18 / 24 = 360 MHz. */
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 360000000UL, "DIV_SELECT 0 multiplies by 20");
    r.pll_sys_num = 1U;
    r.pll_sys_denom = 2U;
    /* PLL2 = 480 + 12 = 492 MHz; PFD2 = 492 x 18 / 24 = 369 MHz. */
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 369000000UL, "NUM / DENOM adds Fref x 1/2");
}

/* @verifies REQ-SW02-19#a */
static void test_root_reference_and_bypass(void)
{
    np_usdhc_clk_regs_t r = regs_198();
    CHECK(np_usdhc2_root_hz(&r, 0U) == 0U, "a crystal of unknown frequency: unknown");
    r.lowpwr_ctrl = NP_LOWPWR_CTRL_OSC_SEL;
    CHECK(np_usdhc2_root_hz(&r, 0U) == 198000000UL, "OSC_SEL RC: 24 MHz whatever the crystal");
    r = regs_198();
    r.pll_sys = NP_PLL_SYS_BYPASS;
    r.cscdr1  = 0U;
    /* Bypass: PLL2 = Fref = 24 MHz; PFD2 = 24 x 18 / 24 = 18 MHz. */
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 18000000UL, "bypassed from the 24 MHz oscillator: Fref");
    r.pll_sys = NP_PLL_SYS_BYPASS | (1UL << 14);
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "bypassed from CLK1_N/P: unknown");
}

/* @verifies REQ-SW02-19#a */
static void test_root_unknown_states(void)
{
    np_usdhc_clk_regs_t r;
    r = regs_198(); r.pll_sys |= NP_PLL_SYS_POWERDOWN;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PLL powered down: unknown");
    r = regs_198(); r.pll_sys &= ~NP_PLL_SYS_ENABLE;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PLL output not enabled: unknown");
    r = regs_198(); r.pll_sys &= ~NP_PLL_SYS_LOCK;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PLL not locked: unknown");
    r = regs_198(); r.pll_sys_denom = 0U;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "DENOM 0: unknown, never a division by zero");
    r = regs_198(); r.pfd_528 |= NP_PFD_528_PFD2_CLKGATE;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PFD2 gated: unknown");
    r = regs_198(); r.cscmr1 = NP_CSCMR1_USDHC2_CLK_SEL; r.pfd_528 |= NP_PFD_528_PFD0_CLKGATE;
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PFD0 gated when selected: unknown");
    r = regs_198(); r.pfd_528 = (11UL << NP_PFD_528_PFD2_FRAC_SHIFT);
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PFD FRAC 11, below 12: unknown");
    r = regs_198(); r.pfd_528 = (36UL << NP_PFD_528_PFD2_FRAC_SHIFT);
    CHECK(np_usdhc2_root_hz(&r, XTAL) == 0U, "PFD FRAC 36, above 35: unknown");
}

/* @verifies REQ-SW02-19#b */
static void test_divider_encoding(void)
{
    np_usdhc_div_t d;
    /* 198 MHz to <= 400 kHz needs 495; prescaler 32, divisor 16 gives 512. */
    CHECK(np_usdhc_div_select(198000000UL, NP_EMMC_FOD_MAX_HZ, &d), "198 MHz reaches 400 kHz");
    CHECK(d.sys_ctrl_bits == ((16UL << NP_USDHC_SDCLKFS_SHIFT) | (15UL << NP_USDHC_DVS_SHIFT)),
          "prescaler 32 is SDCLKFS 0x10, divisor 16 is DVS 15");
    CHECK(d.sd_hz == 386718UL, "198 MHz / 512 = 386.7 kHz");
    /* 198 MHz to <= 52 MHz: prescaler 1, divisor 4. */
    CHECK(np_usdhc_div_select(198000000UL, NP_EMMC_FPP_HS_MAX_HZ, &d), "198 MHz reaches 52 MHz");
    CHECK(d.sys_ctrl_bits == (3UL << NP_USDHC_DVS_SHIFT), "prescaler 1 is SDCLKFS 0, divisor 4 is DVS 3");
    CHECK(d.sd_hz == 49500000UL, "198 MHz / 4 = 49.5 MHz");
    /* Root at or under the ceiling: divide by 1. */
    CHECK(np_usdhc_div_select(18000000UL, NP_EMMC_FPP_BC_MAX_HZ, &d) && d.sys_ctrl_bits == 0U &&
          d.sd_hz == 18000000UL, "an 18 MHz root under 26 MHz: SDCLKFS 0, DVS 0, undivided");
}

/* @verifies REQ-SW02-19#b */
static void test_divider_never_over_the_ceiling(void)
{
    static const uint32_t ROOTS[] = { 18000000UL, 49500000UL, 99000000UL, 176000000UL, 198000000UL,
                                      200000000UL, 264000000UL, 396000000UL, 500000000UL };
    static const uint32_t CEILS[] = { NP_EMMC_FOD_MAX_HZ, NP_EMMC_FPP_BC_MAX_HZ, NP_EMMC_FPP_HS_MAX_HZ };
    int ok = 1;
    for (size_t i = 0; i < sizeof(ROOTS) / sizeof(ROOTS[0]); i++) {
        for (size_t j = 0; j < sizeof(CEILS) / sizeof(CEILS[0]); j++) {
            np_usdhc_div_t d;
            if (!np_usdhc_div_select(ROOTS[i], CEILS[j], &d)) { ok = 0; continue; }
            uint32_t pre = ((d.sys_ctrl_bits & NP_USDHC_SDCLKFS_MASK) >> NP_USDHC_SDCLKFS_SHIFT) << 1U;
            uint32_t div = ((d.sys_ctrl_bits & NP_USDHC_DVS_MASK) >> NP_USDHC_DVS_SHIFT) + 1U;
            if (pre == 0U) pre = 1U;
            if ((pre & (pre - 1U)) != 0U) ok = 0;               /* a power of two */
            if ((uint64_t)ROOTS[i] > (uint64_t)CEILS[j] * pre * div) ok = 0;   /* <= ceiling */
        }
    }
    CHECK(ok, "every root from 18 to 500 MHz gets a power-of-two prescaler and a clock at or under each ceiling");
}

/* @verifies REQ-SW02-19#b */
static void test_divider_refuses_what_it_cannot_reach(void)
{
    np_usdhc_div_t d;
    CHECK(!np_usdhc_div_select(0U, NP_EMMC_FOD_MAX_HZ, &d), "an unknown root is refused");
    CHECK(!np_usdhc_div_select(198000000UL, 0U, &d), "a zero ceiling is refused");
    /* 256 x 16 = 4096: a root over 4096 x 400 kHz = 1.6384 GHz cannot reach fOD. */
    CHECK(!np_usdhc_div_select(1638400001UL, NP_EMMC_FOD_MAX_HZ, &d), "a root past 4096 x fOD is refused");
    CHECK(np_usdhc_div_select(1638400000UL, NP_EMMC_FOD_MAX_HZ, &d) && d.sd_hz == NP_EMMC_FOD_MAX_HZ,
          "exactly 4096 x fOD takes the largest divider");
}

/* @verifies REQ-SW02-19#c */
static void test_data_ceiling_from_device_type(void)
{
    uint8_t e[512];
    memset(e, 0, sizeof(e));
    e[NP_EMMC_EXTCSD_DEVICE_TYPE] = 0x01U;
    CHECK(np_emmc_fpp_max_hz(e) == NP_EMMC_FPP_BC_MAX_HZ, "DEVICE_TYPE 0x01, 26 MHz only: 26 MHz");
    e[NP_EMMC_EXTCSD_DEVICE_TYPE] = 0x03U;
    CHECK(np_emmc_fpp_max_hz(e) == NP_EMMC_FPP_HS_MAX_HZ, "DEVICE_TYPE 0x03: 52 MHz");
    e[NP_EMMC_EXTCSD_DEVICE_TYPE] = 0x00U;
    CHECK(np_emmc_fpp_max_hz(e) == NP_EMMC_FPP_BC_MAX_HZ, "DEVICE_TYPE 0, no high speed: 26 MHz");
}

int main(void)
{
    test_root_from_pfd2_and_pfd0();
    test_root_pll_fraction_and_div_select();
    test_root_reference_and_bypass();
    test_root_unknown_states();
    test_divider_encoding();
    test_divider_never_over_the_ceiling();
    test_divider_refuses_what_it_cannot_reach();
    test_data_ceiling_from_device_type();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}

/*
 * NeurOne SW-02 Platform Layer — the core clock
 * Document: NP-SW-CI-001 §4.17; NP-SW-001 REQ-SW02-26
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The sequence, its sources and its limits are np_clock_n657.h's.  This file
 * gives it the real registers, proves its register map against ST's header, and
 * handles the crystal failing later.  It has never run on the part.
 */

#include <stddef.h>
#include <stdint.h>

#include "np_board_supply.h"
#include "np_clock_n657.h"
#include "np_platform_device.h"
#include "np_platform_trap.h"
#include "np_sw02_platform_hal.h"
#include "FreeRTOSConfig.h"

_Static_assert(NP_CLK_CPU_HZ == configCPU_CLOCK_HZ,
               "the clock set here is not the one every FreeRTOS interval assumes");

/* ── np_clock_n657.h against ST's header ─────────────────────────────────── */
#define NP_CHECK_REG(reg) \
    _Static_assert(NP_RCC_##reg == offsetof(RCC_TypeDef, reg), "NP_RCC_" #reg " is not ST's offset")
NP_CHECK_REG(CR);        NP_CHECK_REG(SR);        NP_CHECK_REG(CFGR1);    NP_CHECK_REG(CFGR2);
NP_CHECK_REG(HSECFGR);   NP_CHECK_REG(PLL1CFGR1); NP_CHECK_REG(PLL1CFGR2); NP_CHECK_REG(PLL1CFGR3);
NP_CHECK_REG(IC1CFGR);   NP_CHECK_REG(IC2CFGR);   NP_CHECK_REG(IC6CFGR);  NP_CHECK_REG(IC11CFGR);
NP_CHECK_REG(CIER);      NP_CHECK_REG(DIVENR);    NP_CHECK_REG(CSR);      NP_CHECK_REG(DIVENSR);
NP_CHECK_REG(CCR);       NP_CHECK_REG(DIVENCR);

#define NP_CHECK_BITS(ours, st)  _Static_assert((ours) == (st), #ours " is not ST's " #st)
NP_CHECK_BITS(NP_RCC_HSI,  RCC_CR_HSION);    NP_CHECK_BITS(NP_RCC_HSI,  RCC_SR_HSIRDY);
NP_CHECK_BITS(NP_RCC_HSI,  RCC_CSR_HSIONS);
NP_CHECK_BITS(NP_PWR_CR1_SDEN, PWR_CR1_SDEN);
NP_CHECK_BITS(NP_RCC_HSE,  RCC_CR_HSEON);    NP_CHECK_BITS(NP_RCC_HSE,  RCC_SR_HSERDY);
NP_CHECK_BITS(NP_RCC_HSE,  RCC_CSR_HSEONS);  NP_CHECK_BITS(NP_RCC_HSE,  RCC_CCR_HSEONC);
NP_CHECK_BITS(NP_RCC_PLL1, RCC_CR_PLL1ON);   NP_CHECK_BITS(NP_RCC_PLL1, RCC_SR_PLL1RDY);
NP_CHECK_BITS(NP_RCC_PLL1, RCC_CSR_PLL1ONS); NP_CHECK_BITS(NP_RCC_PLL1, RCC_CCR_PLL1ONC);
NP_CHECK_BITS(NP_RCC_SW_FIELDS,   RCC_CFGR1_CPUSW | RCC_CFGR1_SYSSW);
NP_CHECK_BITS(NP_RCC_SWS_FIELDS,  RCC_CFGR1_CPUSWS | RCC_CFGR1_SYSSWS);
NP_CHECK_BITS(NP_RCC_PPRE_FIELDS, RCC_CFGR2_PPRE1 | RCC_CFGR2_PPRE2 | RCC_CFGR2_PPRE4 | RCC_CFGR2_PPRE5);
NP_CHECK_BITS(NP_RCC_HPRE_FIELD,  RCC_CFGR2_HPRE);
NP_CHECK_BITS(NP_RCC_HPRE_DIV2,   RCC_CFGR2_HPRE_0);
NP_CHECK_BITS(NP_RCC_HSECSSON,    RCC_HSECFGR_HSECSSON);
NP_CHECK_BITS(NP_RCC_HSECSSBYP,   RCC_HSECFGR_HSECSSBYP);
NP_CHECK_BITS(NP_RCC_HSEBYP,      RCC_HSECFGR_HSEBYP);
NP_CHECK_BITS(NP_RCC_HSECSSIE,    RCC_CIER_HSECSSIE);
NP_CHECK_BITS(NP_RCC_DIVN_FIELD,  RCC_PLL1CFGR1_PLL1DIVN);
NP_CHECK_BITS(NP_RCC_DIVM_FIELD,  RCC_PLL1CFGR1_PLL1DIVM);
NP_CHECK_BITS(NP_RCC_PLLBYP,      RCC_PLL1CFGR1_PLL1BYP);
NP_CHECK_BITS(NP_RCC_PLLSEL_FIELD, RCC_PLL1CFGR1_PLL1SEL);
NP_CHECK_BITS(NP_RCC_PLLSEL_HSE,  RCC_PLL1CFGR1_PLL1SEL_1);
NP_CHECK_BITS(NP_RCC_DIVNFRAC,    RCC_PLL1CFGR2_PLL1DIVNFRAC);
NP_CHECK_BITS(NP_RCC_MODSSRST,    RCC_PLL1CFGR3_PLL1MODSSRST);
NP_CHECK_BITS(NP_RCC_MODSSDIS,    RCC_PLL1CFGR3_PLL1MODSSDIS);
NP_CHECK_BITS(NP_RCC_MODDSEN,     RCC_PLL1CFGR3_PLL1MODDSEN);
NP_CHECK_BITS(NP_RCC_PDIV_FIELDS, RCC_PLL1CFGR3_PLL1PDIV1 | RCC_PLL1CFGR3_PLL1PDIV2);
NP_CHECK_BITS(NP_RCC_PDIV_BOTH_1, (1UL << RCC_PLL1CFGR3_PLL1PDIV1_Pos) | (1UL << RCC_PLL1CFGR3_PLL1PDIV2_Pos));
NP_CHECK_BITS(NP_RCC_PDIVEN,      RCC_PLL1CFGR3_PLL1PDIVEN);
NP_CHECK_BITS(NP_RCC_IC_FIELDS,   RCC_IC1CFGR_IC1INT | RCC_IC1CFGR_IC1SEL);
NP_CHECK_BITS(NP_RCC_IC_FIELDS,   RCC_IC2CFGR_IC2INT | RCC_IC2CFGR_IC2SEL);
NP_CHECK_BITS(NP_RCC_IC_FIELDS,   RCC_IC6CFGR_IC6INT | RCC_IC6CFGR_IC6SEL);
NP_CHECK_BITS(NP_RCC_IC_FIELDS,   RCC_IC11CFGR_IC11INT | RCC_IC11CFGR_IC11SEL);
NP_CHECK_BITS(NP_RCC_ICS, RCC_DIVENSR_IC1ENS | RCC_DIVENSR_IC2ENS | RCC_DIVENSR_IC6ENS | RCC_DIVENSR_IC11ENS);
NP_CHECK_BITS(NP_RCC_ICS, RCC_DIVENCR_IC1ENC | RCC_DIVENCR_IC2ENC | RCC_DIVENCR_IC6ENC | RCC_DIVENCR_IC11ENC);

/* ── The registers ───────────────────────────────────────────────────────── */

static uint32_t rcc_rd(void *ctx, uint32_t offset)
{
    (void)ctx;
    return *(volatile uint32_t *)(RCC_BASE_S + offset);
}

static void rcc_wr(void *ctx, uint32_t offset, uint32_t value)
{
    (void)ctx;
    *(volatile uint32_t *)(RCC_BASE_S + offset) = value;
}

uint32_t np_platform_clock_init(void)
{
    static const np_clk_ops_t RCC_OPS = { rcc_rd, rcc_wr, 0 };
    static const char *const FAIL_LABELS[] = {
        [NP_CLK_HSI_NOT_READY]  = "clock:hsi-not-ready",
        [NP_CLK_NOT_ON_HSI]     = "clock:not-on-hsi",
        [NP_CLK_PLL_NOT_OFF]    = "clock:pll-not-off",
        [NP_CLK_HSE_NOT_OFF]    = "clock:hse-not-off",
        [NP_CLK_HSE_NOT_READY]  = "clock:hse-not-ready",
        [NP_CLK_HSE_NOT_STEADY] = "clock:hse-not-steady",
        [NP_CLK_PLL_NOT_LOCKED] = "clock:pll-not-locked",
        [NP_CLK_NOT_ON_PLL]     = "clock:not-on-pll",
    };

    /* Before any clock change (RM0486 p. 358).  Halts today: the board's core
     * supply is not chosen (np_board_supply.h). */
    if (!np_core_supply_ok(NP_BOARD_CORE_SUPPLY, PWR->CR1)) {
        np_platform_unimplemented("clock:core-supply-not-chosen-or-mismatched");
    }

    np_clk_result_t r = np_clk_start_600mhz(&RCC_OPS);
    if (r != NP_CLK_OK) {
        np_platform_unimplemented(FAIL_LABELS[r]);
    }
    return NP_CLK_CPU_HZ;
}

/*
 * The one NMI this image enables is the crystal failing.  IT MAY NEVER RUN: the
 * hardware also turns off the PLL the CPU runs from (RM0486 p. 438), so expect the
 * CPU to stop.  Either way the heartbeat stops, and the safety MCU's watchdog cuts
 * every stimulation enable line (CLAUDE.md §4.2); nothing relies on this handler.
 * It is here in case the CPU keeps a clock, when every interval would be wrong.
 * Replaces the weak handler in ST's startup file, which spins but records nothing.
 */
void NMI_Handler(void);

void NMI_Handler(void)
{
    np_platform_unimplemented("nmi:hse-failed-or-unknown");
}

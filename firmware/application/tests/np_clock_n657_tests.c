/*
 * NeurOne SW-02 — the STM32N657 clock setup, on a model of its clock controller
 * Document: NP-SW-CI-001 §4.17; NP-SW-001 REQ-SW02-26
 *
 * Runs the device's own sequence (np_clock_n657.h) against a model of the RCC.
 * The model works out every clock after every write, and records a breach when
 * one exceeds its maximum or a register changes while RM0486 forbids it.
 *
 * It does not prove the model is the part: it is written from the same manual
 * pages as the code.  The register map is checked against ST's header where the
 * driver is compiled (np_platform_clock.c).
 *
 * Return convention: 0 = PASS, non-zero = failure count.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_board_supply.h"
#include "np_clock_n657.h"

#ifndef NP_APP_CMAKE_PATH
#error "NP_APP_CMAKE_PATH must be defined by the build"
#endif

static int g_fail_count = 0;

#define ASSERT(cond, msg)                                            \
    do {                                                             \
        if (!(cond)) {                                               \
            printf("FAIL [%s:%d] %s\n", __func__, __LINE__, (msg));  \
            g_fail_count++;                                          \
        }                                                            \
    } while (0)

/* ── The model ───────────────────────────────────────────────────────────── */

#define HSI_HZ        64000000ULL
#define SETTLE_READS  3U    /* a status bit follows its request after this many polls */

typedef struct {
    uint32_t    reg[0x250U / 4U];
    uint32_t    stuck_low;      /* SR bits that never become ready   */
    uint32_t    stuck_high;     /* SR bits that never clear          */
    bool        switch_stuck;   /* CFGR1's status fields never follow */
    unsigned    settle;
    const char *breach;         /* the first rule broken, or NULL    */
    bool        pll_started_unwatched;
    uint32_t    hse_polls;      /* status polls that saw the crystal ready */
    uint32_t    hse_lost_after; /* the ready flag drops after this many; 0 = never */
    uint32_t    polls_at_watch, polls_at_pll;
} rcc_t;

static uint32_t *R(rcc_t *m, uint32_t off) { return &m->reg[off / 4U]; }

static void breach(rcc_t *m, const char *what)
{
    if (m->breach == NULL) m->breach = what;
}

static uint64_t pll_hz(rcc_t *m)
{
    uint32_t c1 = *R(m, NP_RCC_PLL1CFGR1), c3 = *R(m, NP_RCC_PLL1CFGR3);
    uint64_t in = ((c1 & NP_RCC_PLLSEL_FIELD) == NP_RCC_PLLSEL_HSE) ? NP_BOARD_HSE_HZ : HSI_HZ;
    uint32_t p1 = (c3 >> 27) & 7U, p2 = (c3 >> 24) & 7U, dm = (c1 >> 20) & 0x3FU;

    if ((*R(m, NP_RCC_SR) & NP_RCC_PLL1) == 0U) return 0U;
    if ((c1 & NP_RCC_PLLBYP) != 0U) return in;
    if ((c3 & NP_RCC_PDIVEN) == 0U || p1 == 0U || p2 == 0U || dm == 0U) return 0U;
    return in / dm * ((c1 >> 8) & 0xFFFU) / p1 / p2;
}

static uint64_t ic_hz(rcc_t *m, uint32_t cfg, uint32_t en)
{
    if ((*R(m, NP_RCC_DIVENR) & en) == 0U) return 0U;
    return pll_hz(m) / (((*R(m, cfg) >> 16) & 0xFFU) + 1U);
}

static uint64_t cpu_hz(rcc_t *m)
{
    return ((*R(m, NP_RCC_CFGR1) >> 20) & 3U) == NP_RCC_SW_IC ? ic_hz(m, NP_RCC_IC1CFGR, NP_RCC_IC1EN) : HSI_HZ;
}

static uint64_t axi_hz(rcc_t *m)
{
    return ((*R(m, NP_RCC_CFGR1) >> 28) & 3U) == NP_RCC_SW_IC ? ic_hz(m, NP_RCC_IC2CFGR, NP_RCC_IC2EN) : HSI_HZ;
}

static uint64_t ahb_hz(rcc_t *m) { return axi_hz(m) >> ((*R(m, NP_RCC_CFGR2) >> 20) & 7U); }

static uint64_t apb_max_hz(rcc_t *m)
{
    static const unsigned POS[] = { 0U, 4U, 12U, 16U };
    uint64_t max = 0U;
    for (size_t i = 0U; i < 4U; i++) {
        uint64_t f = ahb_hz(m) >> ((*R(m, NP_RCC_CFGR2) >> POS[i]) & 7U);
        if (f > max) max = f;
    }
    return max;
}

static void check_clocks(rcc_t *m)
{
    if (cpu_hz(m) == 0U)            breach(m, "the CPU has no clock");
    if (axi_hz(m) == 0U)            breach(m, "the buses have no clock");
    if (cpu_hz(m) > 600000000ULL)   breach(m, "the CPU is above 600 MHz");
    if (axi_hz(m) > 400000000ULL)   breach(m, "AXI is above 400 MHz");
    if (ahb_hz(m) > 200000000ULL)   breach(m, "AHB is above 200 MHz");
    if (apb_max_hz(m) > 200000000ULL) breach(m, "an APB is above 200 MHz");
}

/* The hardware catching up with what was asked of it. */
static void settle(rcc_t *m)
{
    uint32_t *sr = R(m, NP_RCC_SR), *c1 = R(m, NP_RCC_CFGR1);
    uint32_t  want = *R(m, NP_RCC_CR), ics = *R(m, NP_RCC_DIVENR);
    uint32_t  cpu = (*c1 >> 16) & 3U, sys = (*c1 >> 24) & 3U;
    uint32_t  bus = NP_RCC_IC2EN | NP_RCC_IC6EN | NP_RCC_IC11EN;

    *sr = (want & ~m->stuck_low) | (*sr & m->stuck_high);
    if (m->switch_stuck) return;
    if (cpu != NP_RCC_SW_IC || (pll_hz(m) != 0U && (ics & NP_RCC_IC1EN) != 0U))
        *c1 = (*c1 & ~(3UL << 20)) | (cpu << 20);
    if (sys != NP_RCC_SW_IC || (pll_hz(m) != 0U && (ics & bus) == bus))
        *c1 = (*c1 & ~(3UL << 28)) | (sys << 28);
}

static uint32_t model_rd(void *ctx, uint32_t off)
{
    rcc_t *m = ctx;
    if ((off == NP_RCC_SR || off == NP_RCC_CFGR1) && ++m->settle >= SETTLE_READS) {
        m->settle = 0U;
        settle(m);
        check_clocks(m);
    }
    if (off == NP_RCC_SR && (*R(m, off) & NP_RCC_HSE) != 0U && (*R(m, NP_RCC_CR) & NP_RCC_HSE) != 0U &&
        ++m->hse_polls == m->hse_lost_after) {
        m->stuck_low |= NP_RCC_HSE;
        *R(m, off) &= ~NP_RCC_HSE;
    }
    return *R(m, off);
}

static void model_wr(void *ctx, uint32_t off, uint32_t v)
{
    rcc_t   *m    = ctx;
    uint32_t live = *R(m, NP_RCC_CR) | *R(m, NP_RCC_SR);
    m->settle = 0U;

    if (off == NP_RCC_CSR) {
        if ((v & NP_RCC_PLL1) != 0U &&
            ((*R(m, NP_RCC_HSECFGR) & NP_RCC_HSECSSON) == 0U || (*R(m, NP_RCC_CIER) & NP_RCC_HSECSSIE) == 0U))
            m->pll_started_unwatched = true;
        if ((v & NP_RCC_HSE) != 0U)  m->hse_polls = 0U;
        if ((v & NP_RCC_PLL1) != 0U) m->polls_at_pll = m->hse_polls;
        *R(m, NP_RCC_CR) |= v;
    } else if (off == NP_RCC_CCR) {
        if ((v & NP_RCC_HSE) != 0U && (live & NP_RCC_PLL1) != 0U &&
            (*R(m, NP_RCC_PLL1CFGR1) & NP_RCC_PLLSEL_FIELD) == NP_RCC_PLLSEL_HSE)
            breach(m, "the crystal was stopped under a running PLL");
        *R(m, NP_RCC_CR) &= ~v;
    } else if (off == NP_RCC_DIVENSR) {
        *R(m, NP_RCC_DIVENR) |= v;
    } else if (off == NP_RCC_DIVENCR) {
        *R(m, NP_RCC_DIVENR) &= ~v;
    } else {
        uint32_t en = off == NP_RCC_IC1CFGR ? NP_RCC_IC1EN : off == NP_RCC_IC2CFGR ? NP_RCC_IC2EN :
                      off == NP_RCC_IC6CFGR ? NP_RCC_IC6EN : off == NP_RCC_IC11CFGR ? NP_RCC_IC11EN : 0U;
        if (off >= NP_RCC_PLL1CFGR1 && off <= NP_RCC_PLL1CFGR3 && (live & NP_RCC_PLL1) != 0U)
            breach(m, "PLL1 was reconfigured while on");
        if ((*R(m, NP_RCC_DIVENR) & en) != 0U)
            breach(m, "a divider changed while enabled");
        if (off == NP_RCC_HSECFGR && (v & (NP_RCC_HSECSSBYP | NP_RCC_HSEBYP)) != 0U &&
            (v & NP_RCC_HSECSSON) != 0U)
            breach(m, "the crystal is watched with a bypass on");
        if (off == NP_RCC_HSECFGR && (v & NP_RCC_HSECSSON) != 0U) m->polls_at_watch = m->hse_polls;
        *R(m, off) = v;
    }
    check_clocks(m);
}

/* ── Starting points ─────────────────────────────────────────────────────── */

static uint32_t ic(uint32_t div) { return (div - 1U) << 16; }

/* Reset values from ST's stm32n6xx_hal_rcc.c, HAL_RCC_DeInit().  The bus
 * prescaler starts at 1 here, not its reset value of 2, so that the sequence has
 * to set it before the buses speed up. */
static void start_on_hsi(rcc_t *m)
{
    memset(m, 0, sizeof(*m));
    *R(m, NP_RCC_CR) = *R(m, NP_RCC_SR) = NP_RCC_HSI;
    *R(m, NP_RCC_PLL1CFGR1) = 0x08202500U;
    *R(m, NP_RCC_PLL1CFGR2) = 0x00800000U;
    *R(m, NP_RCC_PLL1CFGR3) = 0x4900000DU;
    *R(m, NP_RCC_HSECFGR)   = 0x00000800U | NP_RCC_HSEBYP | NP_RCC_HSECSSBYP;
}

/* What the boot ROM leaves after a cold boot: CPU 400 MHz, AXI 300, AHB 150, on
 * PLL1 (UM3234 Rev 6, pp. 26-27).  Its source and factors are not stated there;
 * these give those clocks from the internal oscillator. */
static void start_as_boot_rom_leaves_it(rcc_t *m)
{
    start_on_hsi(m);
    *R(m, NP_RCC_CR) = *R(m, NP_RCC_SR) = NP_RCC_HSI | NP_RCC_PLL1;
    *R(m, NP_RCC_PLL1CFGR1) = (4U << 20) | (75U << 8);
    *R(m, NP_RCC_IC1CFGR) = ic(3U);
    *R(m, NP_RCC_IC2CFGR) = *R(m, NP_RCC_IC6CFGR) = *R(m, NP_RCC_IC11CFGR) = ic(4U);
    *R(m, NP_RCC_DIVENR) = NP_RCC_ICS;
    *R(m, NP_RCC_CFGR2)  = NP_RCC_HPRE_DIV2;
    *R(m, NP_RCC_CFGR1)  = NP_RCC_SW_FIELDS | NP_RCC_SWS_FIELDS;
}

static np_clk_result_t run(rcc_t *m)
{
    np_clk_ops_t ops = { model_rd, model_wr, m };
    return np_clk_start_600mhz(&ops);
}

static void expect_final_clocks(rcc_t *m, const char *from)
{
    ASSERT(m->breach == NULL, "a rule was broken on the way to 600 MHz");
    if (m->breach != NULL) printf("       from %s: %s\n", from, m->breach);
    ASSERT(cpu_hz(m) == 600000000ULL, "the CPU is not at 600 MHz");
    ASSERT(axi_hz(m) == 400000000ULL, "AXI is not at 400 MHz");
    ASSERT(ahb_hz(m) == 200000000ULL, "AHB is not at 200 MHz");
    ASSERT(apb_max_hz(m) == 200000000ULL, "APB is not at 200 MHz");
    ASSERT((*R(m, NP_RCC_PLL1CFGR1) & NP_RCC_PLLSEL_FIELD) == NP_RCC_PLLSEL_HSE,
           "PLL1 does not run from the crystal");
}

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-26#a,b */
static void test_reaches_600mhz_from_every_start(void)
{
    static rcc_t m;

    start_on_hsi(&m);
    ASSERT(run(&m) == NP_CLK_OK, "failed from the internal oscillator");
    expect_final_clocks(&m, "the internal oscillator");

    start_as_boot_rom_leaves_it(&m);
    ASSERT(cpu_hz(&m) == 400000000ULL && axi_hz(&m) == 300000000ULL && ahb_hz(&m) == 150000000ULL,
           "the model's boot ROM state is not the one UM3234 states");
    ASSERT(run(&m) == NP_CLK_OK, "failed from the boot ROM's clocks");
    expect_final_clocks(&m, "the boot ROM's clocks");

    /* A warm start that kept the clocks: run it again on its own result. */
    ASSERT(run(&m) == NP_CLK_OK, "failed when run a second time");
    expect_final_clocks(&m, "its own result");
}

/* @verifies REQ-SW02-26#c */
static void test_crystal_is_watched_before_anything_uses_it(void)
{
    static rcc_t m;

    start_as_boot_rom_leaves_it(&m);
    (void)run(&m);
    ASSERT(!m.pll_started_unwatched, "the PLL started before the crystal was watched");
    ASSERT((*R(&m, NP_RCC_HSECFGR) & NP_RCC_HSECSSBYP) == 0U,
           "with the bypass on, a failed crystal need not stop the CPU, so the halt "
           "would depend on software");
    ASSERT((*R(&m, NP_RCC_HSECFGR) & NP_RCC_HSEBYP) == 0U,
           "the oscillator is bypassed, so a crystal would not start");
}

/* A poll is at least one cycle of an internal oscillator that can run 5% fast. */
/* @verifies REQ-SW02-26#f */
static void test_crystal_settles_before_anything_uses_it(void)
{
    static rcc_t m;
    const uint64_t cycles = (uint64_t)NP_BOARD_HSE_SETTLE_US * (HSI_HZ + HSI_HZ / 20U) / 1000000U;

    start_as_boot_rom_leaves_it(&m);
    ASSERT(run(&m) == NP_CLK_OK, "failed with a crystal that stays ready");
    ASSERT(cycles > 0U && m.polls_at_watch >= cycles, "the crystal is watched before it has settled");
    ASSERT(m.polls_at_pll >= cycles, "the PLL started before the crystal had settled");

    start_as_boot_rom_leaves_it(&m);
    m.hse_lost_after = (uint32_t)(cycles / 2U);
    ASSERT(run(&m) == NP_CLK_HSE_NOT_STEADY, "a crystal that drops out while settling is not reported as itself");
    ASSERT(m.polls_at_pll == 0U && cpu_hz(&m) == HSI_HZ, "something used a crystal that dropped out");
}

/* @verifies REQ-SW02-26#d */
static void test_every_wait_is_bounded_and_reported(void)
{
    static rcc_t m;
    struct { uint32_t low, high; bool sw; np_clk_result_t want; const char *what; } cases[] = {
        { NP_RCC_HSI,  0U,          false, NP_CLK_HSI_NOT_READY,  "internal oscillator never ready" },
        { 0U,          0U,          true,  NP_CLK_NOT_ON_HSI,     "switch to it never completes" },
        { 0U,          NP_RCC_PLL1, false, NP_CLK_PLL_NOT_OFF,    "PLL never stops" },
        { 0U,          NP_RCC_HSE,  false, NP_CLK_HSE_NOT_OFF,    "crystal never stops" },
        { NP_RCC_HSE,  0U,          false, NP_CLK_HSE_NOT_READY,  "crystal dead or missing" },
        { NP_RCC_PLL1, 0U,          false, NP_CLK_PLL_NOT_LOCKED, "PLL never locks" },
    };

    for (size_t i = 0U; i < sizeof(cases) / sizeof(cases[0]); i++) {
        start_as_boot_rom_leaves_it(&m);
        /* The crystal has to be running for "never stops" to mean anything. */
        *R(&m, NP_RCC_CR) |= NP_RCC_HSE;
        *R(&m, NP_RCC_SR) |= NP_RCC_HSE;
        m.stuck_low    = cases[i].low;
        *R(&m, NP_RCC_SR) &= ~(cases[i].low & NP_RCC_HSI);   /* it was never ready */
        m.stuck_high   = cases[i].high;
        m.switch_stuck = cases[i].sw;
        np_clk_result_t got = run(&m);
        ASSERT(got == cases[i].want, "a failure was not reported as itself");
        if (got != cases[i].want) printf("       %s: got %d, want %d\n", cases[i].what, (int)got, (int)cases[i].want);
    }

    /* The last switch: the same fault as the second case, but only at the end. */
    start_on_hsi(&m);
    m.switch_stuck = true;
    ASSERT(run(&m) == NP_CLK_NOT_ON_PLL, "a switch to the PLL that never completes is not reported");
    ASSERT(cpu_hz(&m) == HSI_HZ, "after that failure the CPU is not on the internal oscillator");
}

/* SystemCoreClockUpdate() turns the registers into a frequency with HSE_VALUE.
 * If that were not this crystal, the read-back in main() would prove nothing. */
/* @verifies REQ-SW02-26#a */
static void test_st_system_file_gets_this_crystal(void)
{
    static char text[64U * 1024U];
    FILE *f = fopen(NP_APP_CMAKE_PATH, "rb");

    ASSERT(HSE_VALUE == NP_BOARD_HSE_HZ, "HSE_VALUE is not the board's crystal");
    ASSERT(f != NULL, "cannot open the application's CMakeLists.txt");
    if (f == NULL) return;
    size_t n = fread(text, 1U, sizeof(text) - 1U, f);
    fclose(f);
    text[n] = '\0';
    ASSERT(strstr(text, "COMPILE_OPTIONS \"-include;np_board_clock.h\"") != NULL,
           "ST's system file is not built with np_board_clock.h, so "
           "SystemCoreClockUpdate() would use ST's own default crystal");
}

/* @verifies REQ-SW02-26#e */
static void test_core_supply_must_be_declared_and_match(void)
{
    const uint32_t ON = NP_PWR_CR1_SDEN, OFF = 0U, OTHERS = ~NP_PWR_CR1_SDEN;

    ASSERT(!np_core_supply_ok(NP_CORE_SUPPLY_NOT_CHOSEN, ON) &&
               !np_core_supply_ok(NP_CORE_SUPPLY_NOT_CHOSEN, OFF),
           "the clock may change with no supply declared");
    ASSERT(np_core_supply_ok(NP_CORE_SUPPLY_SMPS, ON) && !np_core_supply_ok(NP_CORE_SUPPLY_SMPS, OFF),
           "the converter supply is not checked against the part");
    ASSERT(np_core_supply_ok(NP_CORE_SUPPLY_EXTERNAL, OFF) && !np_core_supply_ok(NP_CORE_SUPPLY_EXTERNAL, ON),
           "an external supply is accepted with the part's converter running");
    ASSERT(np_core_supply_ok(NP_CORE_SUPPLY_EXTERNAL, OTHERS),
           "another PWR_CR1 field changes the answer");
}

int main(void)
{
    printf("np_clock_n657_tests (NP-SW-CI-001 §4.17, REQ-SW02-26)\n");

    test_reaches_600mhz_from_every_start();
    test_crystal_is_watched_before_anything_uses_it();
    test_crystal_settles_before_anything_uses_it();
    test_every_wait_is_bounded_and_reported();
    test_st_system_file_gets_this_crystal();
    test_core_supply_must_be_declared_and_match();

    if (g_fail_count == 0) {
        printf("PASS: 600/400/200 MHz from every start, no limit exceeded on the way\n");
    } else {
        printf("FAILED: %d assertion(s)\n", g_fail_count);
    }
    return g_fail_count;
}

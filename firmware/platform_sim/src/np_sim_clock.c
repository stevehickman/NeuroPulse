/*
 * The clock domains (NP-SIM-FW-001 §36, OI-SIMFW-04, REQ-SIMFW-22 (b) to (d)).  HOST ONLY; see np_sim_clock.h for what each domain is, which
 * part of the twin reads it, and what is not modelled.
 *
 * Each domain is the line through one anchor: from the timeline instant its rate took effect, its count grows num/den microseconds for every
 * timeline microsecond.  The count is kept in microseconds, so TIM2's 1 MHz reading and SysTick's 1 kHz one are two divisions of the same
 * number, and in 64 bits, so it never wraps where the device's counters would not; the 32-bit readings wrap as theirs do.
 */
#include "np_sim_clock.h"
#include "np_sim_bus.h"

#include <string.h>

/* 128 bits for the product of an elapsed time and a 32-bit numerator, so no rate and no run length the timeline can reach overflows it. */
__extension__ typedef unsigned __int128 u128;

typedef struct {
    uint32_t num, den;          /* the rate: num/den of the timeline's                                   */
    uint64_t anchor_tl_ms;      /* the timeline millisecond the rate took effect at                      */
    uint64_t anchor_us;         /* the domain's count, in its microseconds, at that instant              */
} domain_t;

static domain_t g_dom[NP_SIM_CLOCK_COUNT] = { { 1U, 1U, 0U, 0U }, { 1U, 1U, 0U, 0U }, { 1U, 1U, 0U, 0U } };

static const char *const K_NAME[NP_SIM_CLOCK_COUNT] = { "hub", "sysclk", "lsi" };
static const char *const K_SCENARIO[NP_SIM_CLOCK_COUNT] = { "hub_drift", "sysclk_drift", "lsi_spread" };

static bool valid(np_sim_clock_t d) { return (unsigned)d < (unsigned)NP_SIM_CLOCK_COUNT; }

static uint64_t count_us(const domain_t *x, uint64_t tl_ms)
{
    /* A timeline behind the anchor only happens when a scenario hands the clock back to the host (np_sim_use_real_clock), which resets the
     * domains; until it does, the domain holds rather than run backwards. */
    if (tl_ms <= x->anchor_tl_ms) { return x->anchor_us; }
    const uint64_t e = tl_ms - x->anchor_tl_ms;
    if (x->num == x->den) { return x->anchor_us + e * 1000U; }          /* exact: the reading the one counter gave */
    return x->anchor_us + (uint64_t)(((u128)e * 1000U * x->num) / x->den);
}

void np_sim_clock_reset(void)
{
    /* Anchored at zero, an exact domain reads the timeline itself, whatever the timeline's origin (the host's clock until the first advance). */
    for (unsigned i = 0U; i < (unsigned)NP_SIM_CLOCK_COUNT; i++) {
        g_dom[i].num = 1U;
        g_dom[i].den = 1U;
        g_dom[i].anchor_tl_ms = 0U;
        g_dom[i].anchor_us = 0U;
    }
}

bool np_sim_clock_set_rate(np_sim_clock_t d, uint32_t num, uint32_t den)
{
    if (!valid(d) || num == 0U || den == 0U) { return false; }
    np_sim_advance_ms_raw(0U);                      /* virtual from here: a rate is a property of the deterministic timeline */
    const uint64_t now = np_sim_now_ms64();
    domain_t *x = &g_dom[d];
    x->anchor_us = count_us(x, now);                /* continuous: the new line starts where the old one is */
    x->anchor_tl_ms = now;
    x->num = num;
    x->den = den;
    return true;
}

void np_sim_clock_rate(np_sim_clock_t d, uint32_t *num, uint32_t *den)
{
    const domain_t *x = valid(d) ? &g_dom[d] : &g_dom[0];
    if (num != NULL) { *num = valid(d) ? x->num : 0U; }
    if (den != NULL) { *den = valid(d) ? x->den : 0U; }
}

bool np_sim_clock_exact(np_sim_clock_t d) { return valid(d) && g_dom[d].num == g_dom[d].den; }

uint64_t np_sim_clock_us(np_sim_clock_t d)
{
    const uint64_t now = np_sim_now_ms64();
    return valid(d) ? count_us(&g_dom[d], now) : now * 1000U;
}

uint64_t np_sim_clock_ms64(np_sim_clock_t d) { return np_sim_clock_us(d) / 1000U; }

uint32_t np_sim_clock_ms(np_sim_clock_t d) { return (uint32_t)np_sim_clock_ms64(d); }

uint64_t np_sim_clock_timeline_at(np_sim_clock_t d, uint64_t domain_ms)
{
    const uint64_t now = np_sim_now_ms64();
    if (!valid(d)) { return now; }
    const domain_t *x = &g_dom[d];
    const u128 want = (u128)domain_ms * 1000U;       /* the domain reads domain_ms once its count reaches want microseconds */
    if ((u128)count_us(x, now) >= want) { return now; }
    /* count(t) = anchor_us + floor(e * 1000 * num / den) for e = t - anchor_tl_ms, which reaches `want` first at
     * e = ceil((want - anchor_us) * den / (1000 * num)). */
    const u128 need = want - (u128)x->anchor_us;
    const u128 step = (u128)1000U * x->num;
    const u128 e = (need * x->den + step - 1U) / step;
    const u128 t = (u128)x->anchor_tl_ms + e;
    if (t > (u128)UINT64_MAX) { return UINT64_MAX; }
    return ((uint64_t)t > now) ? (uint64_t)t : now;
}

uint32_t np_sim_hub_now_ms(void) { return np_sim_clock_ms(NP_SIM_CLOCK_HUB); }

uint32_t np_sim_hub_advance_to(uint64_t hub_ms)
{
    const uint64_t now = np_sim_now_ms64();
    const uint64_t at = np_sim_clock_timeline_at(NP_SIM_CLOCK_HUB, hub_ms);
    uint64_t span = (at > now) ? (at - now) : 0U;
    if (span > UINT32_MAX) { span = UINT32_MAX; }
    if (span > 0U) { np_sim_advance_ms((uint32_t)span); }
    return (uint32_t)span;
}

bool np_sim_clock_scenario(const char *name, uint32_t num, uint32_t den)
{
    if (name == NULL) { return false; }
    for (unsigned i = 0U; i < (unsigned)NP_SIM_CLOCK_COUNT; i++) {
        if (strcmp(name, K_SCENARIO[i]) == 0) { return np_sim_clock_set_rate((np_sim_clock_t)i, num, den); }
    }
    return false;
}

const char *np_sim_clock_name(np_sim_clock_t d) { return valid(d) ? K_NAME[d] : "?"; }

const char *np_sim_clock_scenario_name(np_sim_clock_t d) { return valid(d) ? K_SCENARIO[d] : "?"; }

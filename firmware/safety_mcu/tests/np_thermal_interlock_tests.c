/*
 * NeurOne Safety MCU — SW01-M04 Thermal Interlock Host Tests
 * Document: NP-SW-001 Rev 1 §SW01-M04, NP-HW-HUB-001 Rev 3 §7.2
 *
 * Why this file exists.  np_thermal_interlock.c is compiled only into the ARM
 * cross target, so nothing executable covered it.  It also contained the one
 * place where an NTC channel index was used as an enable-BIT POSITION:
 *
 *     state->granted_mask &= ~(1U << ch);        // ch = 0..4
 *
 * That was correct only while bits 0–4 were the five per-zone PBM enables.
 * After the §7.2 collapse to a single NP_SAFETY_EN_PBM_CRANIAL at bit 0, the
 * same expression would clear RESERVED bits 1–4 for sense domains 1–4 — cutting
 * nothing at all while reporting a thermal cutoff.  An over-temp on four of the
 * five cranial sense domains would have left the emitters energised.
 *
 * The decisive test below is test_every_cranial_domain_cuts_pbm: it fails
 * against the pre-§7.2 expression for domains 1–4 and passes against the fix.
 *
 * IEC 62304 Class C — SW-01 safety MCU.
 */

#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_safety_config.h"
#include "../include/np_safety_hal.h"
#include "../include/np_safety_protocol.h"

/* ── Unit under test ─────────────────────────────────────────────────────────── */
extern np_safe_status_t np_thermal_interlock_init(void);
extern void             np_thermal_interlock_tick(np_safety_state_t *state);

/* ── HAL stubs ─────────────────────────────────────────────────────────────────
 * Definitions of symbols declared in np_safety_hal.h — drift from the
 * production contract is a compile error (OI-SWCI-18).                       */

static uint32_t s_now_ms;
static uint16_t s_adc[NP_NTC_CHANNEL_COUNT];

uint32_t np_hal_get_tick_ms(void)
{
    return s_now_ms;
}

uint16_t np_hal_adc_read_channel(uint8_t channel)
{
    return (channel < NP_NTC_CHANNEL_COUNT) ? s_adc[channel] : 0U;
}

/* Fixture counts on the stated circuit (NTC_ADC[] derivation in
 * np_thermal_interlock.c; np_safety_config.h NP_NTC_*).  They are constants
 * because C initialisers need them; test_fixture_counts_are_their_temperatures
 * recomputes both from the circuit, so they cannot silently stop meaning what
 * they say (as 660 and 900 did when the table was regenerated, OI-SIMFW-24).
 *   770 counts  = a true 62.0 °C (770.34), at NP_NTC_CUTOFF_DEG_C;
 *  1081 counts  = a true 50.0 °C (1081.36), below NP_NTC_REARM_DEG_C = 55.     */
#define ADC_HOT   770U
#define ADC_COOL  1081U

/* The ADC count a sensor at a true temperature t_c produces on the stated
 * circuit: the same equation the table is computed from, truncated as an
 * ideal ADC truncates.  Kept here, not shared with the firmware, because the
 * firmware has no floating point; the inputs are the shared NP_NTC_* macros. */
static uint16_t counts_at(double t_c)
{
    double r = NP_NTC_R25_OHM *
               exp(NP_NTC_B_K * (1.0 / (t_c + 273.15) - 1.0 / 298.15));
    return (uint16_t)floor(NP_NTC_ADC_FULL_SCALE * r / (r + NP_NTC_RFIXED_OHM));
}

/* The table entry for whole degree t: ceil of the exact count. */
static uint16_t entry_at(unsigned t)
{
    double r = NP_NTC_R25_OHM *
               exp(NP_NTC_B_K * (1.0 / ((double)t + 273.15) - 1.0 / 298.15));
    return (uint16_t)ceil(NP_NTC_ADC_FULL_SCALE * r / (r + NP_NTC_RFIXED_OHM));
}

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* Advance past NP_THERMAL_POLL_MS (10ms) so the tick actually samples. */
static void tick(np_safety_state_t *state)
{
    s_now_ms += 20U;
    np_thermal_interlock_tick(state);
}

static np_safety_state_t fresh(void)
{
    np_safety_state_t s;
    memset(&s, 0, sizeof(s));
    s.requested_mask = NP_SAFETY_EN_ALL_MASK;
    s.granted_mask   = NP_SAFETY_EN_ALL_MASK;
    s.fault_slot     = NP_FAULT_SLOT_NONE;
    s.session_active = true;
    return s;
}

static void all_cool(void)
{
    uint8_t i;
    for (i = 0U; i < NP_NTC_CHANNEL_COUNT; i++) {
        s_adc[i] = ADC_COOL;
    }
}

static void reset_module(void)
{
    s_now_ms = 0U;
    all_cool();
    (void)np_thermal_interlock_init();
}

/* ── Test: a cool device grants everything and latches nothing ──────────────── */

/* @verifies DI-SAFE-08 */
static void test_cool_is_quiet(void)
{
    reset_module();
    np_safety_state_t s = fresh();
    tick(&s);

    check(s.granted_mask == NP_SAFETY_EN_ALL_MASK,
          "all channels cool: granted_mask untouched");
    check((s.status & NP_SAFETY_STATUS_THERMAL) == 0U,
          "all channels cool: THERMAL not set");
    check(s.fault_slot == NP_FAULT_SLOT_NONE,
          "all channels cool: fault_slot stays NONE");
}

/* ── Test (decisive): EVERY cranial sense domain cuts cranial PBM ───────────────
 *
 * Domains 1–4 are the regression.  Under the retired `~(1U << ch)` expression
 * these cleared reserved bits 1–4 — a no-op — leaving NP_SAFETY_EN_PBM_CRANIAL
 * set while the status byte claimed a thermal cutoff.
 */

/* @verifies DI-SAFE-08 */
static void test_every_cranial_domain_cuts_pbm(void)
{
    uint8_t domain;
    for (domain = 0U; domain < NP_NTC_CRANIAL_CHANNELS; domain++) {
        char name[96];

        reset_module();
        np_safety_state_t s = fresh();

        s_adc[domain] = ADC_HOT;
        tick(&s);

        (void)snprintf(name, sizeof(name),
                       "cranial domain %u over-temp clears EN_PBM_CRANIAL", domain);
        check((s.granted_mask & NP_SAFETY_EN_PBM_CRANIAL) == 0U, name);

        (void)snprintf(name, sizeof(name),
                       "cranial domain %u over-temp sets THERMAL+CUTOFF", domain);
        check((s.status & (NP_SAFETY_STATUS_THERMAL | NP_SAFETY_STATUS_CUTOFF)) ==
                  (NP_SAFETY_STATUS_THERMAL | NP_SAFETY_STATUS_CUTOFF), name);

        (void)snprintf(name, sizeof(name),
                       "cranial domain %u reported in fault_slot", domain);
        check(s.fault_slot == domain, name);

        /* Reserved bits must never appear in granted_mask as a side effect. */
        (void)snprintf(name, sizeof(name),
                       "cranial domain %u leaves reserved bits 1-4 clear", domain);
        check((s.granted_mask & 0x001EU) == 0U, name);
    }
}

/* ── Test: a cranial cut is scoped to PBM, not to every modality ────────────── */

/* @verifies DI-SAFE-08 */
static void test_cranial_cut_spares_other_modalities(void)
{
    reset_module();
    np_safety_state_t s = fresh();

    s_adc[2] = ADC_HOT;
    tick(&s);

    check((s.granted_mask & NP_SAFETY_EN_PBM_CRANIAL) == 0U,
          "cranial over-temp: PBM cut");
    check((s.granted_mask & NP_SAFETY_EN_CVNS) != 0U,
          "cranial over-temp: CVNS untouched");
    check((s.granted_mask & NP_SAFETY_EN_CLIN_STIM) != 0U,
          "cranial over-temp: CLIN_STIM untouched");
    check((s.granted_mask & NP_SAFETY_EN_PBM_1170NM) != 0U,
          "cranial over-temp: 1170nm laser is its own bit, untouched");
}

/* ── Test: the hub NTC still cuts everything ────────────────────────────────── */

/* @verifies DI-SAFE-08 */
static void test_hub_ntc_cuts_all(void)
{
    reset_module();
    np_safety_state_t s = fresh();

    s_adc[NP_NTC_CRANIAL_CHANNELS] = ADC_HOT;   /* channel 5 = hub */
    tick(&s);

    check(s.granted_mask == 0U, "hub NTC over-temp: granted_mask cleared entirely");
    check(s.fault_slot == NP_FAULT_SLOT_HUB_NTC,
          "hub NTC over-temp: fault_slot == NP_FAULT_SLOT_HUB_NTC");
}

/* ── Test: hysteresis — THERMAL clears only when every domain has cooled ────── */

/* @verifies DI-SAFE-08 */
static void test_rearm_requires_all_domains_cool(void)
{
    reset_module();
    np_safety_state_t s = fresh();

    s_adc[0] = ADC_HOT;
    s_adc[3] = ADC_HOT;
    tick(&s);
    check((s.status & NP_SAFETY_STATUS_THERMAL) != 0U,
          "two domains hot: THERMAL set");

    /* One cools; the other is still latched. */
    s_adc[0] = ADC_COOL;
    tick(&s);
    check((s.status & NP_SAFETY_STATUS_THERMAL) != 0U,
          "one of two domains cooled: THERMAL still asserted");

    /* Both cool: the module releases. */
    s_adc[3] = ADC_COOL;
    tick(&s);
    check((s.status & NP_SAFETY_STATUS_THERMAL) == 0U,
          "both domains cooled: THERMAL released");
}

/* ── Test: polling is rate-limited to NP_THERMAL_POLL_MS ────────────────────── */

/* @verifies DI-SAFE-08 */
static void test_poll_rate_limited(void)
{
    reset_module();
    np_safety_state_t s = fresh();

    s_adc[1] = ADC_HOT;
    s_now_ms += 5U;                  /* under the 10ms poll interval */
    np_thermal_interlock_tick(&s);

    check((s.granted_mask & NP_SAFETY_EN_PBM_CRANIAL) != 0U,
          "tick inside poll interval does not sample");

    tick(&s);                        /* now past the interval */
    check((s.granted_mask & NP_SAFETY_EN_PBM_CRANIAL) == 0U,
          "tick past poll interval samples and cuts");
}

/* ── Tests: the table is the circuit (OI-SIMFW-24) ─────────────────────────────
 *
 * The table is static, so it is checked through the only thing that reads it:
 * whether a channel at a given count is cut.  The firmware cuts on a reading
 * of NP_NTC_CUTOFF_DEG_C (62), which adc_to_celsius() gives for any count
 * below the 61 °C entry, i.e. any true temperature above 61 °C.             */

/* One fresh tick of one cranial channel at `adc`: is PBM cut? */
static bool cuts_at(uint16_t adc)
{
    reset_module();
    np_safety_state_t s = fresh();
    s_adc[0] = adc;
    tick(&s);
    return (s.granted_mask & NP_SAFETY_EN_PBM_CRANIAL) == 0U;
}

/* Latch channel 0 hot, then cool it to `adc`: does it re-arm? */
static bool rearms_at(uint16_t adc)
{
    reset_module();
    np_safety_state_t s = fresh();
    s_adc[0] = ADC_HOT;
    tick(&s);
    s_adc[0] = adc;
    tick(&s);
    return (s.status & NP_SAFETY_STATUS_THERMAL) == 0U;
}

/* @verifies DI-SAFE-08 */
static void test_fixture_counts_are_their_temperatures(void)
{
    check(ADC_HOT == counts_at(62.0), "ADC_HOT is the count of a true 62.0 C");
    check(ADC_COOL == counts_at(50.0), "ADC_COOL is the count of a true 50.0 C");
}

/* The temperatures the brief and the bench name: 25 (room), 42 (the scalp
 * limit, which the safety MCU does not compare against), 55 (re-arm), 60
 * (between re-arm and cutoff), 62 (cutoff) and 70.  Each is fed as the count a
 * sensor at that true temperature produces on the stated circuit.          */
/* @verifies DI-SAFE-08 */
static void test_checked_temperatures(void)
{
    check(!cuts_at(counts_at(25.0)), "true 25 C (2048 counts): not cut");
    check(counts_at(25.0) == 2048U,  "true 25 C is 2048 counts on the stated divider");
    check(!cuts_at(counts_at(42.0)), "true 42 C: not cut");
    check(!cuts_at(counts_at(55.0)), "true 55 C: not cut");
    check(!cuts_at(counts_at(60.0)), "true 60 C: not cut");
    check(!cuts_at(counts_at(60.9)), "true 60.9 C: not cut");
    check(cuts_at(counts_at(61.1)),  "true 61.1 C: cut (reads 62)");
    check(cuts_at(counts_at(62.0)),  "true 62 C: cut");
    check(cuts_at(counts_at(70.0)),  "true 70 C: cut");
    /* The count the old table needed before it cut (below 670) is a true
     * 66.9 C; a true 63 to 66 C was not cut.  Each is now. */
    check(cuts_at(counts_at(63.0)) && cuts_at(counts_at(66.0)),
          "true 63 C and 66 C: cut (the old table let both through)");
}

/* The two entries the interlock compares against, to the count. */
/* @verifies DI-SAFE-08 */
static void test_cutoff_and_rearm_entries_are_the_derived_counts(void)
{
    uint16_t e61 = entry_at(61U);    /* 793 */
    uint16_t e55 = entry_at(55U);    /* 940 */

    check(e61 == 793U && e55 == 940U, "derived entries: 61 C = 793, 55 C = 940");
    check(!cuts_at(e61),              "count at the 61 C entry: reads 61, not cut");
    check(cuts_at((uint16_t)(e61 - 1U)), "one count below the 61 C entry: reads 62, cut");
    check(rearms_at(e55),             "count at the 55 C entry: reads 55, re-arms");
    check(!rearms_at((uint16_t)(e55 - 1U)), "one count below the 55 C entry: reads 56, stays latched");
}

/* Every quarter-degree off the whole degrees, 0.25 to 109.75 C: cut exactly
 * when the true temperature is above 61 C.  A quarter degree is about five
 * counts near the cutoff, so no point sits on a boundary.                  */
/* @verifies DI-SAFE-08 */
static void test_cut_matches_the_circuit_across_the_range(void)
{
    unsigned n;
    int wrong = 0;
    char name[96];

    for (n = 0U; n < 110U; n++) {
        double lo = (double)n + 0.25;
        double hi = (double)n + 0.75;
        if (cuts_at(counts_at(lo)) != (lo > 61.0)) { wrong++; }
        if (cuts_at(counts_at(hi)) != (hi > 61.0)) { wrong++; }
    }
    (void)snprintf(name, sizeof(name),
                   "0.25..109.75 C: cut iff above 61 C (%d point(s) wrong)", wrong);
    check(wrong == 0, name);
}

/* The re-arm side of the same sweep, 50.25 to 61.75 C after a latch. */
/* @verifies DI-SAFE-08 */
static void test_rearm_matches_the_circuit(void)
{
    unsigned n;
    int wrong = 0;
    char name[96];

    for (n = 50U; n < 62U; n++) {
        double lo = (double)n + 0.25;
        double hi = (double)n + 0.75;
        if (rearms_at(counts_at(lo)) != (lo <= 55.0)) { wrong++; }
        if (rearms_at(counts_at(hi)) != (hi <= 55.0)) { wrong++; }
    }
    (void)snprintf(name, sizeof(name),
                   "50.25..61.75 C after a latch: re-arms iff at or below 55 C (%d wrong)", wrong);
    check(wrong == 0, name);
}

int main(void)
{
    printf("=== np_thermal_interlock_tests ===\n");

    test_cool_is_quiet();
    test_every_cranial_domain_cuts_pbm();
    test_cranial_cut_spares_other_modalities();
    test_hub_ntc_cuts_all();
    test_rearm_requires_all_domains_cool();
    test_poll_rate_limited();
    test_fixture_counts_are_their_temperatures();
    test_checked_temperatures();
    test_cutoff_and_rearm_entries_are_the_derived_counts();
    test_cut_matches_the_circuit_across_the_range();
    test_rearm_matches_the_circuit();

    printf("\n%s: %d failure(s)\n",
           (g_failures == 0) ? "PASS" : "FAIL", g_failures);
    return (g_failures == 0) ? 0 : 1;
}

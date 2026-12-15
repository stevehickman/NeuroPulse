/*
 * NeurOne Hub Control — Commanded-versus-Delivered Cross-Check Host Tests
 * OI-FMEA-09 / NP-FMEA-001 §3.3 FMEA-M03-02; NP-FW-HUB-001 Rev 9 §8.3.1
 *
 * The safety MCU's charge monitor integrates COMMANDED current, so it cannot
 * see a driver delivering more than it was told to.  np_stim_xcheck.c is the
 * control FMEA-M03-02's residual score depends on.  These tests pin its two
 * obligations in both directions: it flags a sustained excess, once, and it
 * does NOT flag what the driver is supposed to do, such as a tDCS ramp-down,
 * a within-tolerance reading, or one noisy sample.
 *
 * The thresholds are UNVALIDATED placeholders (np_hub_config.h).  The tests
 * are written against the macros, not their values, so replacing the numbers
 * with derived ones leaves these tests valid.
 *
 * IEC 62304 Class B — SW-02 hub control.
 */
/* @verifies-file REQ-FWHUB-41 */

#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_stim_xcheck.h"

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

static np_telem_record_t rec(np_hub_mod_type_t type, float delivered_ua)
{
    np_telem_record_t r;
    memset(&r, 0, sizeof r);
    r.mod_type = type;
    r.data.stim.current_ua = delivered_ua;
    return r;
}

/* Observe the same reading n times, 1 s apart from t0; count flags raised. */
static int observe_n(np_hub_mod_type_t type, float delivered_ua,
                     uint32_t t0, unsigned n)
{
    np_telem_record_t r = rec(type, delivered_ua);
    int raised = 0;
    for (unsigned i = 0U; i < n; i++) {
        if (np_stim_xcheck_observe(&r, t0 + i * 1000U)) {
            raised++;
        }
    }
    return raised;
}

/* The smallest reading over the bound for a commanded level. */
static float just_over(uint16_t commanded_ua)
{
    float margin = (float)commanded_ua * (float)NP_STIM_XCHECK_TOL_PCT / 100.0f;
    if (margin < (float)NP_STIM_XCHECK_FLOOR_UA) {
        margin = (float)NP_STIM_XCHECK_FLOOR_UA;
    }
    return (float)commanded_ua + margin + 1.0f;
}

static float just_under(uint16_t commanded_ua)
{
    return just_over(commanded_ua) - 2.0f;
}

static void test_within_bound_is_not_flagged(void)
{
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 1500U, 0U);
    check(observe_n(NP_MOD_TDCS, just_under(1500U), 0U, 10U) == 0,
          "within bound: delivered at the edge of tolerance is never flagged");
    check(observe_n(NP_MOD_TDCS, 1500.0f, 20000U, 10U) == 0,
          "within bound: delivered == commanded is never flagged");
    check(observe_n(NP_MOD_TDCS, 200.0f, 40000U, 10U) == 0,
          "within bound: under-delivery is not the FMEA-M03-02 hazard");
}

static void test_sustained_excess_is_flagged_once(void)
{
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_BES_TACS, 800U, 0U);

    check(observe_n(NP_MOD_BES_TACS, just_over(800U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE - 1U) == 0,
          "debounce: fewer than CONSECUTIVE excess snapshots raise nothing");
    check(observe_n(NP_MOD_BES_TACS, just_over(800U), 10000U, 1U) == 1,
          "debounce: the CONSECUTIVE-th excess snapshot raises the flag");
    check(np_stim_xcheck_latched(NP_SAFETY_CH_BES_TACS),
          "latch: the channel reports latched after the flag");
    check(observe_n(NP_MOD_BES_TACS, just_over(800U) * 2.0f, 20000U, 20U) == 0,
          "latch: a continuing excess raises no second flag this session");
}

static void test_one_noisy_sample_resets_the_run(void)
{
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 1000U, 0U);

    int raised = 0;
    for (unsigned i = 0U; i < 5U; i++) {
        raised += observe_n(NP_MOD_TDCS, just_over(1000U), i * 10000U,
                            NP_STIM_XCHECK_CONSECUTIVE - 1U);
        raised += observe_n(NP_MOD_TDCS, 1000.0f, i * 10000U + 5000U, 1U);
    }
    check(raised == 0 && !np_stim_xcheck_latched(NP_SAFETY_CH_TDCS),
          "debounce: excesses separated by an in-bound snapshot never "
          "accumulate into a flag");
}

static void test_floor_applies_at_low_current(void)
{
    /* At low commanded current the percentage is smaller than the floor; the
     * floor is what stops read-back noise at 0-200 µA from flagging. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 100U, 0U);
    check(observe_n(NP_MOD_TDCS, 100.0f + (float)NP_STIM_XCHECK_FLOOR_UA - 1.0f,
                    0U, 10U) == 0,
          "floor: an excess below the absolute floor is not flagged");
    check(observe_n(NP_MOD_TDCS, 100.0f + (float)NP_STIM_XCHECK_FLOOR_UA + 1.0f,
                    20000U, NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "floor: an excess above the absolute floor is flagged");
}

static void test_stuck_on_driver_is_flagged(void)
{
    /* Commanded zero (never driven, or stopped with no ramp): any delivered
     * current beyond the floor is a driver that is on when it should be off. */
    np_stim_xcheck_clear();
    check(observe_n(NP_MOD_BES_TACS, just_over(0U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "stuck on: current on a channel commanded to zero is flagged");

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_BES_TACS, 900U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_BES_TACS, 0U, 0U);   /* BES steps */
    check(observe_n(NP_MOD_BES_TACS, 900.0f, 0U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "stuck on: BES still delivering after a stop is flagged at once "
          "(no ramp to hold through)");
}

static void test_ramp_down_is_held(void)
{
    const uint32_t ramp_ms = 60000U;

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 500U, ramp_ms);

    /* The hold is anchored at the FIRST observation after the command (t=5 s
     * here), so it lasts until 65 s, never less. */
    check(observe_n(NP_MOD_TDCS, 1900.0f, 5000U, 60U) == 0,
          "ramp: delivery above the new target during the ramp is not flagged");

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 500U, ramp_ms);
    check(observe_n(NP_MOD_TDCS, just_over(2000U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "ramp: the hold bounds at the PREVIOUS level, it does not suspend "
          "the check; exceeding that level is flagged mid-ramp");

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 500U, ramp_ms);
    (void)observe_n(NP_MOD_TDCS, 1000.0f, 0U, 1U);        /* anchors the hold */
    check(observe_n(NP_MOD_TDCS, 1900.0f, ramp_ms + 1000U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "ramp: after the ramp window the bound drops to the new target");
}

static void test_increase_is_not_held(void)
{
    /* An increase takes effect as the bound at once: a hold only ever widens
     * the bound for a decrease the driver is still ramping through. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 500U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 1500U, 30000U);
    check(observe_n(NP_MOD_TDCS, 1500.0f, 0U, 10U) == 0,
          "increase: the new, higher command is the bound immediately");
}

static void test_readings_that_cannot_be_trusted(void)
{
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 1000U, 0U);
    check(observe_n(NP_MOD_TDCS, -just_over(1000U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "magnitude: reverse-polarity excess is flagged like forward");

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 1000U, 0U);
    check(observe_n(NP_MOD_TDCS, NAN, 0U, NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "non-finite: a NaN read-back counts against the channel, since it "
          "cannot show delivery is in bounds");
}

static void test_scope(void)
{
    np_stim_xcheck_clear();
    check(observe_n(NP_MOD_CVNS, 1.0e6f, 0U, 10U) == 0,
          "scope: cervical VNS reports COMMANDED current in current_ua, so "
          "it is not cross-checked (it would compare a number with itself)");
    check(observe_n(NP_MOD_PBM_BASE, 1.0e6f, 0U, 10U) == 0,
          "scope: a non-electrical record is ignored");
    check(!np_stim_xcheck_observe(NULL, 0U), "scope: NULL record is ignored");

    np_stim_xcheck_commanded(NP_SAFETY_MAX_CHANNELS, 1U, 0U);   /* no-op */
    check(!np_stim_xcheck_latched(NP_SAFETY_MAX_CHANNELS),
          "scope: an out-of-range channel is ignored, not written");
}

static void test_channels_and_sessions_are_independent(void)
{
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_BES_TACS, 800U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);

    (void)observe_n(NP_MOD_BES_TACS, just_over(800U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE);
    check(np_stim_xcheck_latched(NP_SAFETY_CH_BES_TACS) &&
          !np_stim_xcheck_latched(NP_SAFETY_CH_TDCS),
          "independence: a BES flag does not latch tDCS");
    check(observe_n(NP_MOD_TDCS, 2000.0f, 0U, 10U) == 0,
          "independence: tDCS keeps its own, higher bound");

    np_stim_xcheck_reset();
    check(!np_stim_xcheck_latched(NP_SAFETY_CH_BES_TACS),
          "session: reset clears the latch, so the next session can flag");
    check(observe_n(NP_MOD_BES_TACS, just_over(800U), 0U,
                    NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "session: after reset the same fault raises its own flag again");
    check(observe_n(NP_MOD_TDCS, 2000.0f, 0U, 10U) == 0,
          "session: reset keeps the commanded level; it is the driver's "
          "state, not the session's");
}

static void test_no_hold_crosses_a_session_boundary(void)
{
    /* The runner's shutdown withdraws every enable request, so a stop cuts every line at the next heartbeat, and then it
     * waits NP_RUNNER_SHUTDOWN_MS.  No hold is still in force when the next session starts, so none is carried into it:
     * a channel still delivering then is flagged from that session's first snapshot.  A running hold used to be
     * re-anchored at a session start for its full duration again. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    (void)observe_n(NP_MOD_TDCS, 2000.0f, 100000U, 3U);   /* old session clock */
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 0U, 30000U);   /* a pause's ramp-down... */
    (void)observe_n(NP_MOD_TDCS, 1800.0f, 104000U, 1U);        /* ...anchored */
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);                     /* and the shutdown's stop */

    np_stim_xcheck_reset();                                    /* new session, clock 0 */
    check(observe_n(NP_MOD_TDCS, 1500.0f, 0U, NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "boundary: delivery still on when the next session starts is flagged "
          "from its first snapshot; the stopped session's hold is not carried");

    /* A ramp-down that ended before the shutdown, so no stop cut it: its hold is not carried either. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 0U, 30000U);
    (void)observe_n(NP_MOD_TDCS, 1800.0f, 100000U, 1U);
    np_stim_xcheck_reset();
    check(observe_n(NP_MOD_TDCS, 1500.0f, 0U, NP_STIM_XCHECK_CONSECUTIVE) == 1,
          "boundary: nor is a ramp-down's hold carried into the next session");
}

/* ── A stop: np_stim_xcheck_cut() ────────────────────────────────────────────── */

/* The 1-based index of the observation that raises the flag, observing `delivered_ua` on tDCS at each of the n times, or
 * 0 if none does.  The index pins where the bound changed: a hold one millisecond longer or shorter moves it. */
static unsigned flag_index(float delivered_ua, const uint32_t *t, unsigned n)
{
    np_telem_record_t r = rec(NP_MOD_TDCS, delivered_ua);
    for (unsigned i = 0U; i < n; i++) {
        if (np_stim_xcheck_observe(&r, t[i])) {
            return i + 1U;
        }
    }
    return 0U;
}

/* `held` observations at the given times, then NP_STIM_XCHECK_CONSECUTIVE a millisecond apart from `from`. */
static unsigned times_then_run(uint32_t *t, const uint32_t *held, unsigned n_held, uint32_t from)
{
    unsigned n = 0U;
    for (unsigned i = 0U; i < n_held; i++) { t[n++] = held[i]; }
    for (unsigned i = 0U; i < NP_STIM_XCHECK_CONSECUTIVE; i++) { t[n++] = from + i; }
    return n;
}

static void test_a_stop_holds_the_previous_level_only_until_the_line_is_cut(void)
{
    /* The line goes within NP_STIM_XCHECK_CUT_HOLD_MS of the stop, counted from the first observation after it, as a
     * ramp-down's hold is.  Delivery under the previous level is not an excess until then, and is one from then on. */
    const uint32_t h = NP_STIM_XCHECK_CUT_HOLD_MS;
    uint32_t t[2U + NP_STIM_XCHECK_CONSECUTIVE];

    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const uint32_t held[] = { 10000U, 10000U + h - 1U };
    const unsigned n = times_then_run(t, held, 2U, 10000U + h);
    check(flag_index(1900.0f, t, n) == n,
          "cut: the previous level bounds delivery for the cut hold from the first observation after the stop, and the "
          "commanded zero bounds it from the end of that hold");

    /* The hold is a bound, not a pause in the check: above the previous level is an excess at once. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const unsigned m = times_then_run(t, NULL, 0U, 10000U);
    check(flag_index(just_over(2000U), t, m) == m,
          "cut: inside the hold, delivery above the previous level is flagged after CONSECUTIVE observations");
}

static void test_a_stop_during_a_ramp_down_ends_its_hold_at_the_cut(void)
{
    const uint32_t h = NP_STIM_XCHECK_CUT_HOLD_MS;
    uint32_t t[2U + NP_STIM_XCHECK_CONSECUTIVE];

    /* A pause: 2 mA ramping down over 30 s with the enable held, its hold anchored at 1 s.  A stop at 5 s cuts the ramp. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 0U, 30000U);
    check(observe_n(NP_MOD_TDCS, 1900.0f, 1000U, 4U) == 0, "cut: the pause's ramp-down holds the previous level (a pause ramps)");
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const uint32_t held[] = { 5000U, 5000U + h - 1U };
    unsigned n = times_then_run(t, held, 2U, 5000U + h);
    check(flag_index(1900.0f, t, n) == n,
          "cut: a stop during a ramp-down ends its hold at the cut, not at the end of the 30 s ramp");

    /* A hold that ends sooner than the cut's keeps its own end: a cut never lengthens a hold. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 0U, 30000U);
    (void)observe_n(NP_MOD_TDCS, 1900.0f, 1000U, 1U);          /* anchored: the hold ends at 31 s */
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const uint32_t late[] = { 31000U - 1U };                   /* the cut would run to 31 s - 1 ms + h */
    n = times_then_run(t, late, 1U, 31000U);
    check(flag_index(1900.0f, t, n) == n, "cut: a hold ending before the cut's would keeps its own end");

    /* A ramp-down not yet anchored when the stop comes: the cut replaces it. */
    np_stim_xcheck_clear();
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 2000U, 0U);
    np_stim_xcheck_commanded(NP_SAFETY_CH_TDCS, 0U, 30000U);
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const uint32_t first[] = { 7000U, 7000U + h - 1U };
    n = times_then_run(t, first, 2U, 7000U + h);
    check(flag_index(1900.0f, t, n) == n, "cut: a ramp-down's hold not yet anchored is replaced by the cut's");
}

static void test_a_stop_with_nothing_on_holds_nothing(void)
{
    uint32_t t[NP_STIM_XCHECK_CONSECUTIVE];
    np_stim_xcheck_clear();
    np_stim_xcheck_cut(NP_SAFETY_CH_TDCS);
    const unsigned n = times_then_run(t, NULL, 0U, 0U);
    check(flag_index(just_over(0U), t, n) == n, "cut: a stop on a channel commanded to zero holds nothing; current on it is flagged");

    np_stim_xcheck_cut(NP_SAFETY_MAX_CHANNELS);   /* no-op */
    check(!np_stim_xcheck_latched(NP_SAFETY_MAX_CHANNELS), "cut: an out-of-range channel is ignored, not written");
}

int main(void)
{
    test_within_bound_is_not_flagged();
    test_sustained_excess_is_flagged_once();
    test_one_noisy_sample_resets_the_run();
    test_floor_applies_at_low_current();
    test_stuck_on_driver_is_flagged();
    test_ramp_down_is_held();
    test_increase_is_not_held();
    test_readings_that_cannot_be_trusted();
    test_scope();
    test_channels_and_sessions_are_independent();
    test_no_hold_crosses_a_session_boundary();
    test_a_stop_holds_the_previous_level_only_until_the_line_is_cut();
    test_a_stop_during_a_ramp_down_ends_its_hold_at_the_cut();
    test_a_stop_with_nothing_on_holds_nothing();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d TEST(S) FAILED\n", g_failures);
    return 1;
}

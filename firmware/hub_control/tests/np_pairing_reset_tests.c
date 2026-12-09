/*
 * np_pairing_reset_tests.c — the physical pairing reset (NP-FW-HUB-001 §2.6, REQ-FWHUB-103)
 * SW item: SW-02 — IEC 62304 Class B.  Host test (NPTEST_HOST).
 *
 * Real: the hold detector (np_pairing_reset.c) and the pairing table it clears
 * (np_pairing_table.c).  Doubles: the rear toggle (a scripted reader) and the Config store (an
 * in-memory record per file, so a write to any record other than the pairing table shows).
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_pairing_reset.h"
#include "np_pairing_table.h"
#include "np_cfg_store.h"
#include "np_hub_types.h"

/* ── Harness ─────────────────────────────────────────────────────────────────── */

static int g_failures;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) { g_failures++; }
}

/* ── The store stand-in ──────────────────────────────────────────────────────── */

static struct {
    uint8_t         rec[NP_PAIRING_RECORD_LEN];
    bool            exists;
    np_hub_status_t write_rc;     /* forced write result; NP_HUB_OK = store it */
    unsigned        writes;       /* writes to the pairing record                */
    unsigned        other_writes; /* writes to any other Config record           */
} g_st;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    if (file != NP_CFG_FILE_PAIRING) { return NP_HUB_ERR_NOT_PRESENT; }
    if (!g_st.exists) { return NP_HUB_ERR_NOT_PRESENT; }
    if (len != sizeof g_st.rec) { return NP_HUB_ERR_STORE_INTEGRITY; }
    memcpy(payload, g_st.rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (file != NP_CFG_FILE_PAIRING) { g_st.other_writes++; return NP_HUB_OK; }
    if (len != sizeof g_st.rec) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_st.write_rc != NP_HUB_OK) { return g_st.write_rc; }
    memcpy(g_st.rec, payload, len);
    g_st.exists = true;
    g_st.writes++;
    return NP_HUB_OK;
}

/* ── The toggle stand-in ─────────────────────────────────────────────────────── */

typedef enum { T_RELEASED, T_PRESSED, T_NO_READING } toggle_state_t;
static toggle_state_t g_toggle;

static bool scripted_read(void *ctx, bool *pressed)
{
    (void)ctx;
    if (g_toggle == T_NO_READING) { return false; }
    *pressed = (g_toggle == T_PRESSED);
    return true;
}

static const np_rear_toggle_t SCRIPTED = { scripted_read, NULL };

/* ── Fixtures ────────────────────────────────────────────────────────────────── */

static const uint8_t *key(uint8_t tag)
{
    static uint8_t k[8][NP_PAIRING_KEY_LEN];
    uint8_t *p = k[tag % 8U];
    for (size_t i = 0U; i < NP_PAIRING_KEY_LEN; i++) { p[i] = (uint8_t)(tag ^ (uint8_t)(i * 7U + 1U)); }
    return p;
}

static size_t paired(void)
{
    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 0U;
    return (np_pairing_list(e, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_OK) ? n : 0U;
}

/* A hub with an admin and a user paired, the toggle released, and the reset armed by one released
 * reading at t = 0 (as at any boot where the toggle is not held). */
static uint32_t g_now;

static void hub_with_two_pairings(void)
{
    memset(&g_st, 0, sizeof g_st);
    np_pairing_init();
    (void)np_pairing_load();
    (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, key(1), key(5), key(11));
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, key(2), NULL, key(12));
    g_st.writes = 0U;
    np_pairing_reset_init(&SCRIPTED);
    g_toggle = T_RELEASED;
    g_now    = 0U;
    (void)np_pairing_reset_poll(g_now);
}

/* Hold the toggle in `state` for `ms`, polling every NP_PAIRING_RESET_POLL_MS; the last event that
 * was not NONE, or NONE. */
static np_pairing_reset_event_t hold(toggle_state_t state, uint32_t ms)
{
    np_pairing_reset_event_t last = NP_PAIRING_RESET_NONE;
    g_toggle = state;
    for (uint32_t t = 0U; t <= ms; t += NP_PAIRING_RESET_POLL_MS) {
        np_pairing_reset_event_t ev = np_pairing_reset_poll(g_now);
        if (ev != NP_PAIRING_RESET_NONE) { last = ev; }
        g_now += NP_PAIRING_RESET_POLL_MS;
    }
    return last;
}

/* ── Tests ───────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-103#a */
static void test_a_full_hold_clears_the_pairings_and_nothing_else(void)
{
    hub_with_two_pairings();
    check(paired() == 2U, "full hold: two apps paired before");
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEARED,
          "full hold: a hold of the threshold reports the table cleared");
    check(paired() == 0U && np_pairing_trusted(), "full hold: the table is empty and trusted");
    check(!np_pairing_is_admin_signing_key(key(5)), "full hold: the old admin's key signs no factory reset");
    check(g_st.writes == 1U, "full hold: the pairing record is written once");
    check(g_st.other_writes == 0U, "full hold: no other Config record is written");
    np_pairing_init();
    check(np_pairing_load() == NP_PAIRING_OK && paired() == 0U, "full hold: the table stays empty after a reboot");
}

/* @verifies REQ-FWHUB-103#b */
static void test_a_short_or_broken_hold_clears_nothing(void)
{
    hub_with_two_pairings();
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS - 2U * NP_PAIRING_RESET_POLL_MS) == NP_PAIRING_RESET_NONE,
          "short hold: a hold just short of the threshold reports nothing");
    check(paired() == 2U && g_st.writes == 0U, "short hold: the pairings are kept and nothing is written");

    /* Two holds that add up to more than the threshold, broken by one released reading. */
    hub_with_two_pairings();
    (void)hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS / 2U + NP_PAIRING_RESET_POLL_MS);
    (void)hold(T_RELEASED, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS / 2U + NP_PAIRING_RESET_POLL_MS) == NP_PAIRING_RESET_NONE
              && paired() == 2U,
          "broken hold: a release in the middle starts the count again");

    /* A reading that goes missing in the middle counts as a release. */
    hub_with_two_pairings();
    (void)hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS / 2U + NP_PAIRING_RESET_POLL_MS);
    (void)hold(T_NO_READING, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS / 2U + NP_PAIRING_RESET_POLL_MS) == NP_PAIRING_RESET_NONE
              && paired() == 2U,
          "missing reading: a poll with no reading counts as a release");

    /* The hub's binding, a toggle that never has a reading, never clears. */
    hub_with_two_pairings();
    np_pairing_reset_init(&NP_REAR_TOGGLE_NONE);
    check(hold(T_PRESSED, 3U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE && paired() == 2U,
          "no toggle: NP_REAR_TOGGLE_NONE never clears the table");
    np_pairing_reset_init(NULL);
    check(hold(T_PRESSED, 3U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE && paired() == 2U,
          "no toggle: binding NULL binds NP_REAR_TOGGLE_NONE");
}

/* @verifies REQ-FWHUB-103#c */
static void test_one_clear_per_press(void)
{
    hub_with_two_pairings();
    (void)hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS);
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, key(3), NULL, key(13));   /* an app paired while the toggle is still held */
    unsigned writes = g_st.writes;
    check(hold(T_PRESSED, 3U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE,
          "one per press: holding on reports nothing more");
    check(paired() == 1U && g_st.writes == writes, "one per press: holding on clears nothing more");
    (void)hold(T_RELEASED, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEARED && paired() == 0U,
          "one per press: after a release, the next full hold clears again");
}

/* @verifies REQ-FWHUB-103#d */
static void test_a_toggle_held_at_boot_clears_nothing_until_released(void)
{
    hub_with_two_pairings();
    np_pairing_reset_init(&SCRIPTED);   /* a reboot, with the toggle already down */
    check(hold(T_PRESSED, 3U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE && paired() == 2U,
          "held at boot: a toggle held from power-on clears nothing");
    np_pairing_reset_init(&SCRIPTED);   /* and again: a latched toggle never clears at a later boot */
    check(hold(T_PRESSED, 3U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE && paired() == 2U,
          "held at boot: still nothing at the next boot while it stays down");
    (void)hold(T_RELEASED, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEARED && paired() == 0U,
          "held at boot: once released, a full hold clears");
}

/* @verifies REQ-FWHUB-103#e */
static void test_a_refused_clear_trusts_nothing_and_is_not_retried(void)
{
    hub_with_two_pairings();
    g_st.write_rc = NP_HUB_ERR_STORE_INTEGRITY;
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEAR_FAILED,
          "refused: a clear the store refuses is reported");
    check(!np_pairing_trusted() && !np_pairing_is_admin_signing_key(key(5)),
          "refused: the table is untrusted, so the old admin's key signs nothing");
    g_st.write_rc = NP_HUB_OK;
    check(hold(T_PRESSED, 2U * NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_NONE,
          "refused: it is not retried while the same press is held");
    (void)hold(T_RELEASED, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEARED && np_pairing_trusted() && paired() == 0U,
          "refused: the next full press clears and the table is trusted again");
}

/* @verifies REQ-FWHUB-103#a */
static void test_the_hold_is_timed_across_a_clock_wrap(void)
{
    hub_with_two_pairings();
    g_now = UINT32_MAX - NP_PAIRING_RESET_HOLD_MS / 2U;
    (void)hold(T_RELEASED, 0U);
    check(hold(T_PRESSED, NP_PAIRING_RESET_HOLD_MS) == NP_PAIRING_RESET_CLEARED && paired() == 0U,
          "wrap: a hold that spans the millisecond clock's wrap still clears at the threshold");
}

int main(void)
{
    printf("np_pairing_reset_tests — NP-FW-HUB-001 §2.6 (REQ-FWHUB-103)\n");
    test_a_full_hold_clears_the_pairings_and_nothing_else();
    test_a_short_or_broken_hold_clears_nothing();
    test_one_clear_per_press();
    test_a_toggle_held_at_boot_clears_nothing_until_released();
    test_a_refused_clear_trusts_nothing_and_is_not_retried();
    test_the_hold_is_timed_across_a_clock_wrap();
    if (g_failures == 0) {
        printf("ALL PASS\n");
        return 0;
    }
    printf("%d FAILURE(S)\n", g_failures);
    return 1;
}

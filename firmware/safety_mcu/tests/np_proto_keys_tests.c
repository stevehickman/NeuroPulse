/*
 * NeurOne Safety MCU — SW01-M12 Protocol-Key List Host Tests
 * Document: NP-FW-HUB-001 §7.3; the principal's ruling of 2026-12-09
 *           (OI-FWHUB-48); built under OI-FWHUB-49
 *
 * Drives the REAL key list (src/np_proto_keys.c) and the REAL session-signature
 * gate (src/np_session_sig.c, linked against np_crypto, so "verifies" means
 * RFC 8032 verifies) over a RAM double of the two PKEY flash pages that obeys
 * NOR rules: erase sets all-ones, programming succeeds only on an erased
 * double-word, and a failure or a TORN write (a non-erased, invalid double-word,
 * what a power loss mid-program leaves) can be injected.
 *
 * "Power cycle" is np_proto_keys_init() + np_session_sig_init() re-reading the
 * pages, which is exactly what boot does.  The enrolment window is driven
 * through np_proto_keys_tick(), which np_safety_main calls every iteration with
 * the MCU's own tick and np_hal_proto_key_action().
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "np_crypto.h"
#include "np_proto_keys.h"
#include "np_safety_config.h"
#include "np_safety_hal.h"
#include "np_safety_protocol.h"

#include "monocypher-ed25519.h"

/* Session-signature gate (no header; np_safety_main declares these the same way). */
extern np_safe_status_t np_session_sig_init(void);
extern void np_session_sig_reset(np_safety_state_t *state);
extern void np_session_sig_reenable(np_safety_state_t *state);
extern np_safe_status_t np_session_sig_verify(np_safety_state_t *state,
                                               const uint8_t *signer_key,
                                               const uint8_t *hash,
                                               const uint8_t *sig);
/* Host-test hook in np_proto_keys.c (NP_PROTO_KEYS_HOST_TEST). */
extern void np_proto_keys_test_flip_ram_bit(void);

/* ── NOR flash double of the two PKEY pages ─────────────────────────────────── */
static uint32_t g_flash[NP_PKEY_PAGE_COUNT][NP_PKEY_SLOTS_PER_PAGE][2];
static int      g_fail_erase_next;     /* next erase: return false, no change         */
static int      g_tear_program_at;     /* tear the Nth program from now (1-based); 0 off */
static int      g_stop_program_at;     /* power lost before the Nth program: it and all later fail */
static int      g_corrupt_readback;    /* flip a bit of every read of dw2 (read-back check) */
static int      g_erase_count;

static void flash_blank(void)
{
    memset(g_flash, 0xFF, sizeof(g_flash));
    g_fail_erase_next  = 0;
    g_tear_program_at  = 0;
    g_stop_program_at  = 0;
    g_corrupt_readback = 0;
    g_erase_count      = 0;
}

void np_hal_pkey_read_dword(uint8_t page, uint16_t slot, uint32_t *lo, uint32_t *hi)
{
    *lo = g_flash[page][slot][0];
    *hi = g_flash[page][slot][1];
    if (g_corrupt_readback && (slot == 2U)) {
        *lo ^= 0x00000100UL;
    }
}

bool np_hal_pkey_erase_page(uint8_t page)
{
    if (g_fail_erase_next) { g_fail_erase_next = 0; return false; }
    memset(g_flash[page], 0xFF, sizeof(g_flash[page]));
    g_erase_count++;
    return true;
}

bool np_hal_pkey_program_dword(uint8_t page, uint16_t slot, uint32_t lo, uint32_t hi)
{
    if ((g_flash[page][slot][0] != 0xFFFFFFFFUL) || (g_flash[page][slot][1] != 0xFFFFFFFFUL)) {
        return false;   /* PROGERR: programming a non-erased double-word */
    }
    if (g_stop_program_at > 0) {
        if (g_stop_program_at == 1) { return false; }
        g_stop_program_at--;
    }
    if (g_tear_program_at > 0) {
        g_tear_program_at--;
        if (g_tear_program_at == 0) {
            g_flash[page][slot][0] = lo & 0x0F0F0F0FUL;
            g_flash[page][slot][1] = hi & 0x00FF00FFUL;
            return false;
        }
    }
    g_flash[page][slot][0] = lo;
    g_flash[page][slot][1] = hi;
    return true;
}

/* ── Harness ────────────────────────────────────────────────────────────────── */
static int g_failures = 0;
static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); }
    else      { printf("FAIL: %s\n", name); g_failures++; }
}

static uint32_t          g_now;
static np_safety_state_t g_idle;     /* no session, nothing granted */

#define N_KEYS (NP_PROTO_KEY_CAPACITY + 2U)
static uint8_t g_sk[N_KEYS][64];
static uint8_t g_pk[N_KEYS][NP_ED25519_PUBKEY_SIZE];
static const uint8_t ZERO_KEY[NP_ED25519_PUBKEY_SIZE] = { 0 };

static void make_keys(void)
{
    uint8_t i;
    for (i = 0U; i < N_KEYS; i++) {
        uint8_t seed[32];
        memset(seed, (int)(0x30U + i), sizeof(seed));
        crypto_ed25519_key_pair(g_sk[i], g_pk[i], seed);   /* wipes seed */
    }
}

static void boot(void)
{
    (void)np_proto_keys_init();
    (void)np_session_sig_init();
    memset(&g_idle, 0, sizeof(g_idle));
    g_idle.fault_slot = NP_FAULT_SLOT_NONE;
    g_now = 1000U;
    np_proto_keys_tick(g_now, false);     /* the input reads released */
}

/* One press and release of the physical action. */
static void press(void)
{
    g_now += 10U; np_proto_keys_tick(g_now, true);
    g_now += 10U; np_proto_keys_tick(g_now, false);
}

static uint8_t cmd(uint8_t op, const uint8_t *key)
{
    return np_proto_keys_command(&g_idle, op, key);
}

static uint8_t enrol_with_action(uint8_t i)
{
    press();
    return cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[i]);
}

/* A session start, the way np_safety_main does it, then a signed hash. */
static np_safety_state_t g_sess;
static np_safe_status_t verify_session(const uint8_t *signer, const uint8_t *signing_sk)
{
    uint8_t hash[NP_SESSION_HASH_LEN];
    uint8_t sig[NP_ED25519_SIG_SIZE];
    memset(hash, 0x5A, sizeof(hash));
    crypto_ed25519_sign(sig, signing_sk, hash, sizeof(hash));
    g_sess.session_active = true;
    np_session_sig_reenable(&g_sess);
    np_session_sig_reset(&g_sess);
    return np_session_sig_verify(&g_sess, signer, hash, sig);
}

static void session_state_fresh(void)
{
    memset(&g_sess, 0, sizeof(g_sess));
    g_sess.fault_slot = NP_FAULT_SLOT_NONE;
}

/* ── (a) the list in the MCU's own flash; trusted and untrusted ───────────── */

/* @verifies REQ-FWHUB-108#a */
static void test_blank_pages_load_as_trusted_empty_list(void)
{
    flash_blank(); boot();
    check(np_proto_keys_trusted(), "blank: list trusted");
    check(np_proto_keys_count() == 0U, "blank: no keys");
    check(np_proto_keys_lookup(g_pk[0], NULL) == NP_PROTO_KEYS_EMPTY, "blank: lookup reports empty");
}

/* @verifies REQ-FWHUB-108#a */
static void test_enrolled_keys_survive_power_cycle(void)
{
    flash_blank(); boot();
    check(enrol_with_action(0U) == NP_SAFETY_KEY_RESULT_OK, "persist: first key enrolled");
    check(enrol_with_action(1U) == NP_SAFETY_KEY_RESULT_OK, "persist: second key enrolled");
    boot();
    check(np_proto_keys_trusted(), "persist: trusted after reboot");
    check(np_proto_keys_count() == 2U, "persist: both keys after reboot");
    check(np_proto_keys_find(g_pk[0]) && np_proto_keys_find(g_pk[1]), "persist: both keys found");
    check(!np_proto_keys_find(g_pk[2]), "persist: a key never enrolled is not found");
    check(g_erase_count == 2, "persist: each write erased one page");
}

/* @verifies REQ-FWHUB-108#a */
static void test_capacity_then_full(void)
{
    uint8_t i;
    bool    all_ok = true;
    flash_blank(); boot();
    for (i = 0U; i < NP_PROTO_KEY_CAPACITY; i++) {
        all_ok = all_ok && (enrol_with_action(i) == NP_SAFETY_KEY_RESULT_OK);
    }
    check(all_ok, "capacity: NP_PROTO_KEY_CAPACITY keys enrolled");
    check(np_proto_keys_count() == NP_PROTO_KEY_CAPACITY, "capacity: count is the capacity");
    check(enrol_with_action(NP_PROTO_KEY_CAPACITY) == NP_SAFETY_KEY_RESULT_FULL, "capacity: one more is FULL");
    check(np_proto_keys_window_open(), "capacity: a refused key leaves the window open");
    boot();
    check(np_proto_keys_count() == NP_PROTO_KEY_CAPACITY, "capacity: full list survives reboot");
}

/* @verifies REQ-FWHUB-108#a */
static void test_both_pages_corrupt_is_untrusted(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    (void)enrol_with_action(1U);
    g_flash[0][3][0] ^= 0x1U;
    g_flash[1][3][0] ^= 0x1U;
    boot();
    check(!np_proto_keys_trusted(), "corrupt: both pages bad leaves the list untrusted");
    check(np_proto_keys_count() == 0U, "corrupt: untrusted reports no keys");
    check(np_proto_keys_lookup(g_pk[0], NULL) == NP_PROTO_KEYS_UNTRUSTED, "corrupt: no key matches");
    press();
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[2]) == NP_SAFETY_KEY_RESULT_UNTRUSTED,
          "corrupt: ENROL refused UNTRUSTED");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_REMOVE, g_pk[0]) == NP_SAFETY_KEY_RESULT_UNTRUSTED,
          "corrupt: REMOVE refused UNTRUSTED");
}

/* A page with something on it that is not a snapshot, and no valid page, is not a new part. */
/* @verifies REQ-FWHUB-108#a */
static void test_garbage_with_blank_page_is_untrusted(void)
{
    flash_blank();
    g_flash[1][0][0] = 0x12345678UL;
    boot();
    check(!np_proto_keys_trusted(), "garbage: one non-blank, invalid page is untrusted");
}

/* @verifies REQ-FWHUB-108#a */
static void test_torn_write_keeps_old_snapshot(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    /* The next write lands on the other page; tear its commit double-word (dw34,
     * the 35th program). */
    press();
    g_tear_program_at = 35;
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_STORE,
          "torn: the failed write reports STORE");
    check(!np_proto_keys_trusted(), "torn: a failed write leaves the list untrusted");
    boot();
    check(np_proto_keys_trusted(), "torn: reboot finds the old snapshot");
    check(np_proto_keys_count() == 1U && np_proto_keys_find(g_pk[0]) && !np_proto_keys_find(g_pk[1]),
          "torn: the list is the old one, not a mixture");

    /* Power lost halfway through the body: same outcome. */
    press();
    g_stop_program_at = 10;
    (void)cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]);
    g_stop_program_at = 0;
    boot();
    check(np_proto_keys_count() == 1U && np_proto_keys_find(g_pk[0]),
          "torn: a half-written body is ignored at boot");
}

/* @verifies REQ-FWHUB-108#a */
static void test_failed_erase_or_readback_is_untrusted(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    press();
    g_fail_erase_next = 1;
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_STORE,
          "store: failed erase reports STORE");
    check(!np_proto_keys_trusted(), "store: failed erase leaves the list untrusted");

    boot();
    press();
    g_corrupt_readback = 1;
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_STORE,
          "store: a write that reads back wrong reports STORE");
    g_corrupt_readback = 0;
    check(!np_proto_keys_trusted(), "store: read-back mismatch leaves the list untrusted");
}

/* @verifies REQ-FWHUB-108#a */
static void test_higher_seq_wins_and_equal_seq_is_untrusted(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);                         /* page 0, seq 1 */
    (void)enrol_with_action(1U);                         /* page 1, seq 2 */
    (void)cmd(NP_SAFETY_PROTO_KEY_OP_REMOVE, g_pk[0]);   /* page 0, seq 3 */
    boot();
    check(np_proto_keys_count() == 1U && np_proto_keys_find(g_pk[1]) && !np_proto_keys_find(g_pk[0]),
          "seq: the page with the higher seq is the list");

    /* Copy page 0 over page 1: two valid pages with one seq. */
    memcpy(g_flash[1], g_flash[0], sizeof(g_flash[1]));
    boot();
    check(!np_proto_keys_trusted(), "seq: two pages with one seq are untrusted");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_OK, "seq: CLEAR recovers");
    boot();
    check(np_proto_keys_trusted() && np_proto_keys_count() == 0U,
          "seq: the CLEAR is not undone at the next boot");
}

/* ── (b) the window: MCU-sensed action, one key per window, timeout ───────── */

/* @verifies REQ-FWHUB-108#b */
static void test_enrol_refused_with_window_closed(void)
{
    flash_blank(); boot();
    check(!np_proto_keys_window_open(), "window: closed at boot");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[0]) == NP_SAFETY_KEY_RESULT_NO_WINDOW,
          "window: ENROL with no action is NO_WINDOW");
    check(np_proto_keys_count() == 0U && g_erase_count == 0, "window: nothing written");
}

/* @verifies REQ-FWHUB-108#b */
static void test_action_opens_window_for_one_key(void)
{
    flash_blank(); boot();
    press();
    check(np_proto_keys_window_open(), "one key: the action opens the window");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[0]) == NP_SAFETY_KEY_RESULT_OK, "one key: first key accepted");
    check(!np_proto_keys_window_open(), "one key: the window closes at the first key");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_NO_WINDOW,
          "one key: a second key needs a new action");
    press();
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_OK,
          "one key: a new action admits the second key");
    check(np_proto_keys_count() == 2U, "one key: two keys after two actions");
}

/* @verifies REQ-FWHUB-108#b */
static void test_window_times_out(void)
{
    flash_blank(); boot();
    press();
    g_now += NP_PROTO_KEY_ENROL_WINDOW_MS - 30U;
    np_proto_keys_tick(g_now, false);
    check(np_proto_keys_window_open(), "timeout: still open just before the timeout");
    g_now += 20U;
    np_proto_keys_tick(g_now, false);
    check(!np_proto_keys_window_open(), "timeout: closed at the timeout");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[0]) == NP_SAFETY_KEY_RESULT_NO_WINDOW,
          "timeout: ENROL after the timeout is NO_WINDOW");

    /* Holding the action does not keep the window open, or re-open it. */
    g_now += 10U; np_proto_keys_tick(g_now, true);
    g_now += NP_PROTO_KEY_ENROL_WINDOW_MS; np_proto_keys_tick(g_now, true);
    check(!np_proto_keys_window_open(), "timeout: a held action does not extend the window");
}

/* @verifies REQ-FWHUB-108#b */
static void test_action_held_from_power_on_opens_nothing(void)
{
    flash_blank();
    (void)np_proto_keys_init();
    memset(&g_idle, 0, sizeof(g_idle));
    np_proto_keys_tick(5U, true);
    np_proto_keys_tick(15U, true);
    check(!np_proto_keys_window_open(), "stuck: an input high from power-on opens no window");
    np_proto_keys_tick(25U, false);
    np_proto_keys_tick(35U, true);
    check(np_proto_keys_window_open(), "stuck: release then press opens it");
}

/* @verifies REQ-FWHUB-108#b */
static void test_duplicate_enrol_is_ok_and_closes_window(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    press();
    int erases = g_erase_count;
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[0]) == NP_SAFETY_KEY_RESULT_OK, "duplicate: OK");
    check(!np_proto_keys_window_open(), "duplicate: closes the window");
    check(np_proto_keys_count() == 1U && g_erase_count == erases, "duplicate: no second copy, no write");
}

/* ── (c) remove and clear without an action ───────────────────────────────── */

/* @verifies REQ-FWHUB-108#c */
static void test_remove_needs_no_action(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    (void)enrol_with_action(1U);
    check(!np_proto_keys_window_open(), "remove: window closed");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_REMOVE, g_pk[0]) == NP_SAFETY_KEY_RESULT_OK, "remove: OK with no action");
    check(!np_proto_keys_find(g_pk[0]) && np_proto_keys_find(g_pk[1]), "remove: only that key is gone");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_REMOVE, g_pk[0]) == NP_SAFETY_KEY_RESULT_NOT_FOUND,
          "remove: a key not held is NOT_FOUND");
    boot();
    check(np_proto_keys_count() == 1U && np_proto_keys_find(g_pk[1]), "remove: survives reboot");
}

/* @verifies REQ-FWHUB-108#c */
static void test_clear_works_over_untrusted_list(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    (void)enrol_with_action(1U);
    check(cmd(NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_OK, "clear: OK with no action");
    check(np_proto_keys_count() == 0U && np_proto_keys_trusted(), "clear: empty and trusted");

    (void)enrol_with_action(2U);
    memset(g_flash, 0x00, sizeof(g_flash));   /* both pages unreadable */
    boot();
    check(!np_proto_keys_trusted(), "clear: list untrusted before");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_OK, "clear: OK over an untrusted list");
    check(np_proto_keys_trusted() && np_proto_keys_count() == 0U, "clear: trusted and empty after");
    boot();
    check(np_proto_keys_trusted() && np_proto_keys_count() == 0U, "clear: holds across reboot");
}

/* @verifies REQ-FWHUB-108#b,c */
static void test_invalid_ops(void)
{
    flash_blank(); boot();
    press();
    check(cmd(0x00U, g_pk[0]) == NP_SAFETY_KEY_RESULT_INVALID, "invalid: op 0");
    check(cmd(0x04U, g_pk[0]) == NP_SAFETY_KEY_RESULT_INVALID, "invalid: op 4");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, ZERO_KEY) == NP_SAFETY_KEY_RESULT_INVALID, "invalid: ENROL of zero key");
    check(np_proto_keys_window_open(), "invalid: a refused ENROL leaves the window open");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_REMOVE, ZERO_KEY) == NP_SAFETY_KEY_RESULT_INVALID, "invalid: REMOVE of zero key");
    check(cmd(NP_SAFETY_PROTO_KEY_OP_CLEAR, g_pk[0]) == NP_SAFETY_KEY_RESULT_INVALID, "invalid: CLEAR with a key");
    check(np_proto_keys_command(NULL, NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_INVALID,
          "invalid: no state");
    check(g_erase_count == 0, "invalid: nothing written");
}

/* ── (d) ops only between sessions ────────────────────────────────────────── */

/* @verifies REQ-FWHUB-108#d */
static void test_ops_busy_during_session(void)
{
    np_safety_state_t live;
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    memset(&live, 0, sizeof(live));
    live.session_active = true;
    press();
    check(np_proto_keys_command(&live, NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_BUSY,
          "busy: ENROL during a session");
    check(np_proto_keys_command(&live, NP_SAFETY_PROTO_KEY_OP_REMOVE, g_pk[0]) == NP_SAFETY_KEY_RESULT_BUSY,
          "busy: REMOVE during a session");
    check(np_proto_keys_command(&live, NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_BUSY,
          "busy: CLEAR during a session");
    live.session_active = false;
    live.granted_mask   = NP_SAFETY_EN_PBM_CRANIAL;
    check(np_proto_keys_command(&live, NP_SAFETY_PROTO_KEY_OP_CLEAR, ZERO_KEY) == NP_SAFETY_KEY_RESULT_BUSY,
          "busy: CLEAR with a line granted");
    check(np_proto_keys_count() == 1U && np_proto_keys_window_open(), "busy: list and window unchanged");
}

/* ── (e) the session signature, with the named enrolled key only ──────────── */

/* @verifies REQ-FWHUB-108#e */
static void test_session_verified_with_enrolled_key(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    (void)enrol_with_action(1U);
    session_state_fresh();
    check(verify_session(g_pk[1], g_sk[1]) == NP_SAFE_OK, "sig: enrolled signer verifies");
    check((g_sess.status & NP_SAFETY_STATUS_SIG_PENDING) == 0U, "sig: SIG_PENDING cleared");
    check((g_sess.status & NP_SAFETY_STATUS_FAULT) == 0U, "sig: no fault");
}

/* @verifies REQ-FWHUB-108#e */
static void test_session_signer_not_enrolled_is_sig_fail(void)
{
    uint8_t n;
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    session_state_fresh();
    check(verify_session(g_pk[5], g_sk[5]) == NP_SAFE_ERR_FAULT, "sig: unenrolled signer refused");
    check(g_sess.fault_slot == NP_FAULT_SLOT_SIG_FAIL, "sig: unenrolled signer is SIG_FAIL");
    check((g_sess.status & NP_SAFETY_STATUS_CUTOFF) != 0U, "sig: SIG_FAIL cuts off");
    check((g_sess.status & NP_SAFETY_STATUS_SIG_PENDING) != 0U, "sig: SIG_PENDING stays set");

    /* The enrolled key named, a signature by another key: one verify, refused. */
    session_state_fresh();
    check(verify_session(g_pk[0], g_sk[5]) == NP_SAFE_ERR_FAULT &&
          g_sess.fault_slot == NP_FAULT_SLOT_SIG_FAIL, "sig: named key that did not sign is SIG_FAIL");

    /* Below the hard lock, the next session start clears a SIG_FAIL, as before. */
    boot();
    session_state_fresh();
    for (n = 0U; n < (uint8_t)(NP_SIG_FAIL_MAX - 1U); n++) {
        g_sess.session_active = false;
        (void)verify_session(g_pk[5], g_sk[5]);
    }
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_OK &&
          (g_sess.status & NP_SAFETY_STATUS_FAULT) == 0U,
          "sig: below NP_SIG_FAIL_MAX the enrolled signer verifies at the next session");
}

/* @verifies REQ-FWHUB-108#e */
static void test_sig_fail_hard_lock_counts_unenrolled_signers(void)
{
    uint8_t n;
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    session_state_fresh();
    for (n = 0U; n < NP_SIG_FAIL_MAX; n++) {
        g_sess.session_active = false;
        (void)verify_session(g_pk[5], g_sk[5]);
    }
    /* NP_SIG_FAIL_MAX failures: reenable no longer clears the fault. */
    np_session_sig_reenable(&g_sess);
    check(g_sess.fault_slot == NP_FAULT_SLOT_SIG_FAIL && (g_sess.status & NP_SAFETY_STATUS_FAULT) != 0U,
          "lock: NP_SIG_FAIL_MAX unenrolled signers hard-lock the gate");
}

/* @verifies REQ-FWHUB-108#e */
static void test_session_with_empty_list_is_unprov(void)
{
    flash_blank(); boot();
    session_state_fresh();
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_ERR_FAULT, "unprov: refused");
    check(g_sess.fault_slot == NP_FAULT_SLOT_UNPROV, "unprov: empty list is UNPROV");
    /* A key enrolled between sessions removes the cause: the next session verifies. */
    g_sess.session_active = false;
    (void)enrol_with_action(0U);
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_OK, "unprov: after enrolment the next session verifies");
    check(g_sess.fault_slot == NP_FAULT_SLOT_NONE && (g_sess.status & NP_SAFETY_STATUS_FAULT) == 0U,
          "unprov: the fault is cleared at the session start");
}

/* @verifies REQ-FWHUB-108#e */
static void test_session_with_untrusted_list_is_key_crc(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    memset(g_flash, 0x00, sizeof(g_flash));
    boot();
    session_state_fresh();
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_ERR_FAULT, "key crc: refused");
    check(g_sess.fault_slot == NP_FAULT_SLOT_KEY_CRC, "key crc: untrusted list is KEY_CRC");
    /* It does not escalate toward the SIG_FAIL hard lock. */
    g_sess.session_active = false;
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_ERR_FAULT &&
          g_sess.fault_slot == NP_FAULT_SLOT_KEY_CRC, "key crc: repeats as itself");
}

/* ── (f) the RAM copy re-checked before every verification ────────────────── */

/* @verifies REQ-FWHUB-108#f */
static void test_ram_crc_rechecked_before_every_verify(void)
{
    flash_blank(); boot();
    (void)enrol_with_action(0U);
    session_state_fresh();
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_OK, "ram crc: good copy verifies");
    np_proto_keys_test_flip_ram_bit();
    g_sess.session_active = false;
    check(verify_session(g_pk[0], g_sk[0]) == NP_SAFE_ERR_FAULT, "ram crc: flipped copy refused");
    check(g_sess.fault_slot == NP_FAULT_SLOT_KEY_CRC, "ram crc: reported as KEY_CRC");
    check(!np_proto_keys_trusted(), "ram crc: the list is untrusted");
    press();
    check(cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]) == NP_SAFETY_KEY_RESULT_UNTRUSTED,
          "ram crc: ENROL refused after the flip");
    boot();
    check(np_proto_keys_trusted() && np_proto_keys_find(g_pk[0]), "ram crc: reboot re-reads good flash");
}

/* ── (g) the key report ───────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-108#g */
static void test_key_report_bytes(void)
{
    np_safety_key_report_t r;
    uint8_t                b[NP_SAFETY_KEY_REPORT_LEN];

    flash_blank(); boot();
    np_proto_keys_build_report(&r);
    memcpy(b, &r, sizeof(b));
    check(b[0] == NP_SAFETY_KEY_REPORT_MAGIC, "report: magic");
    check(b[1] == NP_SAFETY_KEY_FLAG_TRUSTED, "report: trusted, window closed");
    check(b[2] == 0U && b[3] == NP_SAFETY_KEY_RESULT_NONE, "report: no keys, no command yet");
    check(((uint16_t)b[4] | ((uint16_t)b[5] << 8)) == (uint16_t)(b[0] + b[1] + b[2] + b[3]),
          "report: checksum is the LE sum of bytes 0..3");

    press();
    np_proto_keys_build_report(&r);
    memcpy(b, &r, sizeof(b));
    check(b[1] == (NP_SAFETY_KEY_FLAG_TRUSTED | NP_SAFETY_KEY_FLAG_WINDOW_OPEN), "report: window flag");
    (void)cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[0]);
    np_proto_keys_build_report(&r);
    memcpy(b, &r, sizeof(b));
    check(b[1] == NP_SAFETY_KEY_FLAG_TRUSTED && b[2] == 1U && b[3] == NP_SAFETY_KEY_RESULT_OK,
          "report: one key, last result OK, window closed");
    (void)cmd(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk[1]);
    np_proto_keys_build_report(&r);
    memcpy(b, &r, sizeof(b));
    check(b[3] == NP_SAFETY_KEY_RESULT_NO_WINDOW, "report: last result NO_WINDOW");
    check(((uint16_t)b[4] | ((uint16_t)b[5] << 8)) == (uint16_t)(b[0] + b[1] + b[2] + b[3]),
          "report: checksum tracks the fields");

    memset(g_flash, 0x00, sizeof(g_flash));
    boot();
    np_proto_keys_build_report(&r);
    memcpy(b, &r, sizeof(b));
    check(b[1] == 0U && b[2] == 0U, "report: untrusted clears the flag and reports no keys");
    check(NP_SAFETY_KEY_REPORT_OFFSET == 42U, "report: sits at window byte 42");
}

int main(void)
{
    make_keys();

    test_blank_pages_load_as_trusted_empty_list();
    test_enrolled_keys_survive_power_cycle();
    test_capacity_then_full();
    test_both_pages_corrupt_is_untrusted();
    test_garbage_with_blank_page_is_untrusted();
    test_torn_write_keeps_old_snapshot();
    test_failed_erase_or_readback_is_untrusted();
    test_higher_seq_wins_and_equal_seq_is_untrusted();

    test_enrol_refused_with_window_closed();
    test_action_opens_window_for_one_key();
    test_window_times_out();
    test_action_held_from_power_on_opens_nothing();
    test_duplicate_enrol_is_ok_and_closes_window();

    test_remove_needs_no_action();
    test_clear_works_over_untrusted_list();
    test_invalid_ops();

    test_ops_busy_during_session();

    test_session_verified_with_enrolled_key();
    test_session_signer_not_enrolled_is_sig_fail();
    test_sig_fail_hard_lock_counts_unenrolled_signers();
    test_session_with_empty_list_is_unprov();
    test_session_with_untrusted_list_is_key_crc();

    test_ram_crc_rechecked_before_every_verify();

    test_key_report_bytes();

    if (g_failures == 0) { printf("ALL TESTS PASSED\n"); return 0; }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}

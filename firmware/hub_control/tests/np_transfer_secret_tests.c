/*
 * np_transfer_secret_tests — the helmet's transfer secret and the hand-over its commit owes
 * (REQ-FWHUB-145, REQ-FWHUB-146; NP-FW-HUB-001 §6.13 (c), (d); OI-PRIV-119)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Linked for real: np_transfer_secret.c; np_modref_book.c, np_module_ref.c and np_warranty_token.c, which the
 * hand-over drives; and the host build of common/npps-boot (np_transfer_digest, np_module_ref_derive).  Doubles: the
 * store outside Config (np_xfer_hal_store_*: one record, a status each way, and a write that fails after it landed),
 * the Config store's replicated record for the module book, the module_ref key and the warranty token, the TRNG (a
 * counter, so every draw differs unless a test says otherwise) and np_log_session_count().
 *
 * Every digest a test names is computed here with np_transfer_digest() from the secret the TRNG double handed out, so
 * a module that named secrets any other way would fail.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_cfg_store.h"
#include "np_modref_book.h"
#include "np_module_ref.h"
#include "np_session_log.h"
#include "np_transfer_secret.h"
#include "np_warranty_token.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) {
        g_failures++;
    }
}

/* ── The store outside Config ───────────────────────────────────────────────── */
static uint8_t         g_x_rec[NP_XFER_RECORD_LEN];
static bool            g_x_present;
static np_hub_status_t g_x_read_rc;
static np_hub_status_t g_x_write_rc;
static bool            g_x_fail_after_landing;   /* the next failing write still lands */
static bool            g_x_fail_once;            /* only the next write fails */
static unsigned        g_x_writes;

np_hub_status_t np_xfer_hal_store_read(uint8_t *buf, size_t len)
{
    if (g_x_read_rc != NP_HUB_OK) {
        return g_x_read_rc;
    }
    if (!g_x_present) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    if (len != sizeof g_x_rec) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    memcpy(buf, g_x_rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_xfer_hal_store_write(const uint8_t *buf, size_t len)
{
    g_x_writes++;
    if (len != sizeof g_x_rec) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (g_x_write_rc != NP_HUB_OK) {
        np_hub_status_t rc = g_x_write_rc;
        if (g_x_fail_once) {
            g_x_fail_once = false;
            g_x_write_rc = NP_HUB_OK;
        }
        if (g_x_fail_after_landing) {
            g_x_fail_after_landing = false;
            memcpy(g_x_rec, buf, len);
            g_x_present = true;
        }
        return rc;
    }
    memcpy(g_x_rec, buf, len);
    g_x_present = true;
    return NP_HUB_OK;
}

static np_hub_status_t g_x_discard_rc;
static unsigned        g_x_discards;

np_hub_status_t np_xfer_hal_store_discard(void)
{
    g_x_discards++;
    if (g_x_discard_rc == NP_HUB_OK) {
        g_x_present = false;
        g_x_read_rc = NP_HUB_OK;
    }
    return g_x_discard_rc;
}

/* ── Config: the module book, the module_ref key and the warranty token ──────── */
static uint8_t         g_book[NP_MODREF_BOOK_BYTES];
static bool            g_book_present;
static np_hub_status_t g_book_write_rc;
static uint8_t         g_key[NP_MODULE_REF_KEY_LEN];
static bool            g_key_present;
static uint8_t         g_tok[NP_WARRANTY_RECORD_LEN];
static bool            g_tok_present;
static np_hub_status_t g_tok_write_rc;
static unsigned        g_tok_writes;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    uint8_t *src = NULL;
    bool present = false;
    size_t n = 0u;
    if (file == NP_CFG_FILE_MODREF_BOOK) { src = g_book; present = g_book_present; n = sizeof g_book; }
    if (file == NP_CFG_FILE_MODULE_REF_KEY) { src = g_key; present = g_key_present; n = sizeof g_key; }
    if (file == NP_CFG_FILE_WARRANTY_TOKEN) { src = g_tok; present = g_tok_present; n = sizeof g_tok; }
    if (src == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (!present) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    if (len != n) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    memcpy(payload, src, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (file == NP_CFG_FILE_MODREF_BOOK) {
        if (g_book_write_rc != NP_HUB_OK) {
            return g_book_write_rc;
        }
        memcpy(g_book, payload, len < sizeof g_book ? len : sizeof g_book);
        g_book_present = true;
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_MODULE_REF_KEY) {
        memcpy(g_key, payload, sizeof g_key);
        g_key_present = true;
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_WARRANTY_TOKEN) {
        g_tok_writes++;
        if (g_tok_write_rc != NP_HUB_OK) {
            return g_tok_write_rc;
        }
        memcpy(g_tok, payload, sizeof g_tok);
        g_tok_present = true;
        return NP_HUB_OK;
    }
    return NP_HUB_ERR_INVALID_ARG;
}

/* ── The TRNG: a counter, so each draw differs, unless g_trng_fixed says what the next draw is ── */
static uint8_t         g_trng_ctr = 1u;
static bool            g_trng_fixed;
static uint8_t         g_trng_next[32];
static np_hub_status_t g_trng_rc;
static unsigned        g_trng_draws;
static uint8_t         g_last_draw[32];

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    g_trng_draws++;
    if (g_trng_rc != NP_HUB_OK) {
        return g_trng_rc;
    }
    for (size_t i = 0u; i < len; i++) {
        buf[i] = g_trng_fixed && i < sizeof g_trng_next ? g_trng_next[i] : (uint8_t)(g_trng_ctr * 31u + i * 7u);
    }
    g_trng_fixed = false;
    g_trng_ctr++;
    if (len == sizeof g_last_draw) {
        memcpy(g_last_draw, buf, len);
    }
    return NP_HUB_OK;
}

uint32_t np_log_session_count(void)
{
    return 0u;
}

static void reset_all(void)
{
    memset(g_x_rec, 0, sizeof g_x_rec);
    g_x_present = false;
    g_x_read_rc = g_x_write_rc = NP_HUB_OK;
    g_x_fail_after_landing = false;
    g_x_fail_once = false;
    g_x_writes = 0u;
    g_x_discard_rc = NP_HUB_OK;
    g_x_discards = 0u;
    memset(g_book, 0, sizeof g_book);
    g_book_present = false;
    g_book_write_rc = NP_HUB_OK;
    memset(g_key, 0, sizeof g_key);
    g_key_present = false;
    memset(g_tok, 0, sizeof g_tok);
    g_tok_present = false;
    g_tok_write_rc = NP_HUB_OK;
    g_tok_writes = 0u;
    g_trng_fixed = false;
    g_trng_rc = NP_HUB_OK;
    g_trng_draws = 0u;
    np_warranty_token_reset_cache();
    (void)np_modref_book_boot();
    (void)np_xfer_boot();
}

static void digest(const uint8_t *secret, uint8_t out[32])
{
    (void)np_transfer_digest(secret, out);
}

static const uint8_t ZERO[32];

/* Register once from nothing: prepare names no current secret, commit names the pending digest.  Returns e. */
static void first_registration(uint8_t e_out[32])
{
    uint8_t d[32];
    (void)np_xfer_prepare(ZERO, d);
    memcpy(e_out, g_last_draw, 32);
    (void)np_xfer_commit(d, NULL);
}

/* ── REQ-FWHUB-145 ─────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-145#a */
static void test_the_secrets_are_kept_in_one_record_across_a_reboot(void)
{
    reset_all();
    uint8_t d_pending[32], d_again[32], e[32], d_e[32];
    check(np_xfer_current_digest(d_again) == NP_HUB_ERR_NOT_PRESENT, "145a: a helmet never registered holds no e");
    check(np_xfer_prepare(ZERO, d_pending) == NP_HUB_OK && g_x_writes == 1u, "145a: a prepare writes one record");
    memcpy(e, g_last_draw, 32);
    digest(e, d_e);
    check(memcmp(d_pending, d_e, 32) == 0, "145a: the pending secret is named by SHA-256 of the 32 bytes drawn");
    check(g_x_rec[0] == 'N' && g_x_rec[3] == 'S' && g_x_rec[4] == 1u && g_x_rec[5] == NP_XFER_FLAG_PENDING &&
          memcmp(&g_x_rec[40], e, 32) == 0, "145a: magic, version, flags and e' as np_transfer_secret.h lays out");
    check(np_xfer_boot() == NP_HUB_OK && np_xfer_pending_digest(d_again) == NP_HUB_OK &&
          memcmp(d_again, d_pending, 32) == 0, "145a: the pending secret survives a reboot");
    check(np_xfer_commit(d_pending, NULL) == NP_HUB_OK && np_xfer_boot() == NP_HUB_OK &&
          np_xfer_current_digest(d_again) == NP_HUB_OK && memcmp(d_again, d_e, 32) == 0 &&
          np_xfer_pending_digest(d_again) == NP_HUB_ERR_NOT_PRESENT,
          "145a: once committed, e' is the current secret after a reboot and nothing is pending");

    /* A record the store cannot read, or that fails its content check, is never written over. */
    static const struct { size_t off; uint8_t val; const char *name; } bad[] = {
        { 0u,  'X',  "145a: a wrong magic leaves the state unknown" },
        { 4u,  2u,   "145a: an unknown version leaves the state unknown" },
        { 5u,  0x09u, "145a: an undefined flag bit leaves the state unknown" },
        { 6u,  1u,   "145a: a reserved byte set leaves the state unknown" },
        { 50u, 1u,   "145a: bytes where no e' is held leave the state unknown" },
    };
    for (size_t i = 0u; i < sizeof bad / sizeof bad[0]; i++) {
        reset_all();
        first_registration(e);
        g_x_rec[bad[i].off] = bad[i].val;
        unsigned writes = g_x_writes;
        uint8_t d[32];
        digest(e, d_e);
        check(np_xfer_boot() == NP_HUB_ERR_STORE_INTEGRITY && np_xfer_prepare(d_e, d) == NP_HUB_ERR_STORE_INTEGRITY &&
              np_xfer_current_secret(d) == NP_HUB_ERR_STORE_INTEGRITY && g_x_writes == writes, bad[i].name);
    }
    reset_all();
    first_registration(e);
    g_x_read_rc = NP_HUB_ERR_STORE_IO;
    unsigned writes = g_x_writes;
    digest(e, d_e);
    check(np_xfer_boot() == NP_HUB_ERR_STORE_IO && np_xfer_prepare(d_e, d_pending) == NP_HUB_ERR_STORE_IO &&
          g_x_writes == writes, "145a: a store that cannot be read is answered as such and nothing is written");
    g_x_read_rc = NP_HUB_OK;
    check(np_xfer_prepare(d_e, d_pending) == NP_HUB_OK, "145a: once it reads again, the secret it held is there");
}

/* @verifies REQ-FWHUB-145#b */
static void test_a_prepare_names_the_current_secret_and_keeps_a_pending_one(void)
{
    reset_all();
    uint8_t e[32], d_e[32], d1[32], d2[32], wrong[32];
    first_registration(e);
    digest(e, d_e);
    memset(wrong, 0x5a, sizeof wrong);

    unsigned writes = g_x_writes, draws = g_trng_draws;
    check(np_xfer_prepare(wrong, d1) == NP_HUB_ERR_TOKEN_MISMATCH && g_x_writes == writes && g_trng_draws == draws,
          "145b: a prepare naming another secret draws and writes nothing");
    check(np_xfer_prepare(ZERO, d1) == NP_HUB_ERR_TOKEN_MISMATCH && g_x_writes == writes,
          "145b: zero bytes name no secret once one is held");
    check(np_xfer_prepare(d_e, d1) == NP_HUB_OK && g_x_writes == writes + 1u, "145b: naming e draws e' and writes it");
    draws = g_trng_draws;
    writes = g_x_writes;
    check(np_xfer_prepare(d_e, d2) == NP_HUB_OK && memcmp(d1, d2, 32) == 0 && g_trng_draws == draws &&
          g_x_writes == writes, "145b: a retried prepare gets the same e', drawing and writing nothing");
    uint8_t cur[32];
    check(np_xfer_current_secret(cur) == NP_HUB_OK && memcmp(cur, e, 32) == 0,
          "145b: a prepare leaves e in force");

    /* A draw that fails, is degenerate, or equals e writes nothing. */
    reset_all();
    first_registration(e);
    digest(e, d_e);
    writes = g_x_writes;
    g_trng_rc = NP_HUB_ERR_GENERIC;
    check(np_xfer_prepare(d_e, d1) == NP_HUB_ERR_GENERIC && g_x_writes == writes, "145b: a failed draw writes nothing");
    g_trng_rc = NP_HUB_OK;
    g_trng_fixed = true;
    memset(g_trng_next, 0x00, sizeof g_trng_next);
    check(np_xfer_prepare(d_e, d1) == NP_HUB_ERR_GENERIC && g_x_writes == writes,
          "145b: a draw whose bytes are all one value writes nothing");
    g_trng_fixed = true;
    memcpy(g_trng_next, e, sizeof g_trng_next);
    check(np_xfer_prepare(d_e, d1) == NP_HUB_ERR_GENERIC && g_x_writes == writes,
          "145b: a draw equal to e writes nothing");

    /* A write that fails writes the old record back and answers the next call from the store. */
    reset_all();
    first_registration(e);
    digest(e, d_e);
    g_x_write_rc = NP_HUB_ERR_STORE_IO;
    g_x_fail_after_landing = true;
    g_x_fail_once = true;
    check(np_xfer_prepare(d_e, d1) == NP_HUB_ERR_STORE_IO, "145b: a prepare whose write fails reports it");
    check(np_xfer_pending_digest(d1) == NP_HUB_ERR_NOT_PRESENT && np_xfer_current_secret(cur) == NP_HUB_OK &&
          memcmp(cur, e, 32) == 0, "145b: after a write that failed after landing, the old record is back");
}

/* @verifies REQ-FWHUB-145#c */
static void test_a_commit_makes_only_the_named_pending_secret_current(void)
{
    reset_all();
    uint8_t e[32], d_e[32], d_p[32], e2[32], cur[32];
    first_registration(e);
    digest(e, d_e);
    unsigned writes = g_x_writes;
    check(np_xfer_commit(d_e, NULL) == NP_HUB_ERR_TOKEN_MISMATCH && g_x_writes == writes,
          "145c: a commit with nothing pending writes nothing");
    (void)np_xfer_prepare(d_e, d_p);
    memcpy(e2, g_last_draw, 32);
    writes = g_x_writes;
    check(np_xfer_commit(d_e, NULL) == NP_HUB_ERR_TOKEN_MISMATCH && g_x_writes == writes,
          "145c: a commit naming the current secret, not the pending one, writes nothing");
    bool replaced = false;
    check(np_xfer_commit(d_p, &replaced) == NP_HUB_OK && replaced && np_xfer_current_secret(cur) == NP_HUB_OK &&
          memcmp(cur, e2, 32) == 0, "145c: a commit naming e' makes it current, and says it replaced e");
    writes = g_x_writes;
    check(np_xfer_commit(d_p, NULL) == NP_HUB_ERR_TOKEN_MISMATCH && g_x_writes == writes,
          "145c: the same commit sent again is refused and changes nothing");

    reset_all();
    uint8_t d0[32];
    (void)np_xfer_prepare(ZERO, d0);
    replaced = true;
    check(np_xfer_commit(d0, &replaced) == NP_HUB_OK && !replaced, "145c: a first registration replaces nothing");
}

/* @verifies REQ-FWHUB-145#d */
static void test_a_discard_drops_only_the_named_pending_secret(void)
{
    reset_all();
    uint8_t e[32], d_e[32], d_p[32], wrong[32], cur[32];
    first_registration(e);
    digest(e, d_e);
    (void)np_xfer_prepare(d_e, d_p);
    memset(wrong, 0x33, sizeof wrong);
    check(np_xfer_discard(wrong) == NP_HUB_ERR_TOKEN_MISMATCH && np_xfer_pending_digest(wrong) == NP_HUB_OK,
          "145d: a discard naming another digest leaves e' pending");
    check(np_xfer_discard(d_p) == NP_HUB_OK && np_xfer_pending_digest(wrong) == NP_HUB_ERR_NOT_PRESENT &&
          np_xfer_current_secret(cur) == NP_HUB_OK && memcmp(cur, e, 32) == 0,
          "145d: a discard naming e' drops it and leaves e current");
    uint8_t d_new[32];
    check(np_xfer_prepare(d_e, d_new) == NP_HUB_OK && memcmp(d_new, d_p, 32) != 0,
          "145d: after a discard the next prepare draws a new e'");
}

/* ── REQ-FWHUB-146 ─────────────────────────────────────────────────────────── */

static void fit_a_module(uint8_t ref[NP_MODULE_REF_LEN])
{
    static const uint8_t FIT_UID[NP_MODULE_REF_UID_LEN] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    (void)np_modref_book_note(FIT_UID, ref);
}

/* @verifies REQ-FWHUB-146#a */
static void test_a_commit_over_an_earlier_secret_clears_the_book_and_renews_the_token(void)
{
    reset_all();
    uint8_t e[32], d_e[32], d_p[32], ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN];
    uint8_t tok_before[32], tok_after[32];
    check(np_warranty_token_get(tok_before) == NP_HUB_OK, "146a: the helmet has a token");
    first_registration(e);
    check(np_xfer_settle() == NP_HUB_OK && np_warranty_token_get(tok_after) == NP_HUB_OK &&
          memcmp(tok_before, tok_after, 32) == 0, "146a: a first registration renews no token");
    fit_a_module(ref);
    check(np_modref_book_lookup(ref, uid) == NP_HUB_OK, "146a: the book resolves the seller's module");

    digest(e, d_e);
    (void)np_xfer_prepare(d_e, d_p);
    check(np_xfer_commit(d_p, NULL) == NP_HUB_OK && (g_x_rec[5] & NP_XFER_FLAG_HANDOVER) != 0u,
          "146a: the commit that replaced e records the hand-over owed in the same write");
    check(np_xfer_settle() == NP_HUB_OK, "146a: the hand-over settles");
    check(np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT, "146a: the book no longer names the seller's module");
    check(np_warranty_token_get(tok_after) == NP_HUB_OK && memcmp(tok_before, tok_after, 32) != 0,
          "146a: the warranty token is new, so the fleet begins a new era");
    check((g_x_rec[5] & NP_XFER_FLAG_HANDOVER) == 0u, "146a: the flag is cleared once both steps are done");
    unsigned tok_writes = g_tok_writes;
    check(np_xfer_settle() == NP_HUB_OK && g_tok_writes == tok_writes, "146a: nothing more is owed");
}

/* @verifies REQ-FWHUB-146#b */
static void test_a_hand_over_cut_short_is_finished_by_the_next_settle(void)
{
    reset_all();
    uint8_t e[32], d_e[32], d_p[32], ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN], tok0[32], tok1[32];
    (void)np_warranty_token_get(tok0);
    first_registration(e);
    fit_a_module(ref);
    digest(e, d_e);
    (void)np_xfer_prepare(d_e, d_p);
    (void)np_xfer_commit(d_p, NULL);

    /* A power cut after the commit: the reboot finds the hand-over owed and does it. */
    np_warranty_token_reset_cache();
    check(np_xfer_boot() == NP_HUB_OK && (g_x_rec[5] & NP_XFER_FLAG_HANDOVER) != 0u,
          "146b: the hand-over is still owed after a reboot");

    g_book_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_xfer_settle() == NP_HUB_ERR_STORE_IO && (g_x_rec[5] & NP_XFER_FLAG_HANDOVER) != 0u,
          "146b: a book that could not be cleared leaves the hand-over owed");
    check(np_xfer_current_digest(d_e) == NP_HUB_OK, "146b: and does not undo the commit");
    g_book_write_rc = NP_HUB_OK;
    g_tok_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_xfer_settle() == NP_HUB_ERR_STORE_IO && (g_x_rec[5] & NP_XFER_FLAG_HANDOVER) != 0u,
          "146b: a token that could not be renewed leaves the hand-over owed");
    g_tok_write_rc = NP_HUB_OK;
    check(np_xfer_settle() == NP_HUB_OK && (g_x_rec[5] & NP_XFER_FLAG_HANDOVER) == 0u &&
          np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT && np_warranty_token_get(tok1) == NP_HUB_OK &&
          memcmp(tok0, tok1, 32) != 0, "146b: the next settle finishes it");
}

/* Starting over: only for a record the store read and refused, the hand-over's steps first, and the record last.
 * @verifies REQ-FWHUB-152#a,b */
static void test_starting_over_hands_over_first_and_clears_last(void)
{
    uint8_t e[32], ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN], d[NP_XFER_DIGEST_LEN], tok[32];
    reset_all();
    check(np_xfer_start_over() == NP_HUB_ERR_TOKEN_MISMATCH && g_x_discards == 0u, "no registration: there is nothing to start over");
    (void)np_warranty_token_get(tok);               /* the helmet has a token to renew */
    first_registration(e);
    fit_a_module(ref);
    unsigned toks = g_tok_writes;
    check(np_xfer_start_over() == NP_HUB_ERR_TOKEN_MISMATCH && g_x_discards == 0u && g_tok_writes == toks &&
              np_modref_book_lookup(ref, uid) == NP_HUB_OK,
          "a record that reads: refused, and nothing is touched");
    g_x_read_rc = NP_HUB_ERR_STORE_IO;
    check(np_xfer_start_over() == NP_HUB_ERR_STORE_IO && g_x_discards == 0u && g_tok_writes == toks, "nor one that could not be read");
    g_x_read_rc = NP_HUB_OK;
    g_x_rec[0] ^= 1u;
    check(np_xfer_start_over() == NP_HUB_ERR_TOKEN_MISMATCH && g_x_discards == 0u,
          "nor one that opened and is not this version's: another firmware may read it");
    g_x_rec[0] ^= 1u;

    g_x_read_rc = NP_HUB_ERR_STORE_INTEGRITY;
    g_book_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_xfer_start_over() == NP_HUB_ERR_STORE_IO && g_x_discards == 0u, "the module book could not be emptied: the record stays");
    g_book_write_rc = NP_HUB_OK;
    g_tok_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_xfer_start_over() == NP_HUB_ERR_STORE_IO && g_x_discards == 0u, "nor the token renewed: the record stays");
    g_tok_write_rc = NP_HUB_OK;
    toks = g_tok_writes;
    check(np_xfer_start_over() == NP_HUB_OK && g_x_discards == 1u && g_tok_writes == toks + 1u &&
              np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT,
          "sent again, it empties the book, renews the token and clears the record");
    check(np_xfer_current_digest(d) == NP_HUB_ERR_NOT_PRESENT, "and the next registration is a first one");
}

int main(void)
{
    printf("── np_transfer_secret_tests (REQ-FWHUB-145, REQ-FWHUB-146; NP-FW-HUB-001 6.13) ──\n");
    test_the_secrets_are_kept_in_one_record_across_a_reboot();
    test_a_prepare_names_the_current_secret_and_keeps_a_pending_one();
    test_a_commit_makes_only_the_named_pending_secret_current();
    test_a_discard_drops_only_the_named_pending_secret();
    test_a_commit_over_an_earlier_secret_clears_the_book_and_renews_the_token();
    test_a_hand_over_cut_short_is_finished_by_the_next_settle();
    test_starting_over_hands_over_first_and_clears_last();
    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

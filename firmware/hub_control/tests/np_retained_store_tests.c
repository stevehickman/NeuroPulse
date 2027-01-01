/*
 * np_retained_store_tests — the store a factory reset leaves alone (REQ-FWHUB-148; NP-FW-NVRAM-001 §3.6; OI-PRIV-127)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Linked for real: np_retained_store.c; np_transfer_secret.c over it, through np_xfer_hal_store_read() and _write();
 * the host build of common/npps-boot (np_transfer_digest).  Doubles: the medium (two slots, which can fail to read,
 * fail to write, drop a write it acknowledged, and lose power after any number of bytes), the seal, the TRNG, and the
 * module book and warranty token the hand-over calls.
 *
 * The seal double is not cryptography.  It masks the payload and appends a checksum over header and payload, which is
 * what the store relies on: a changed header or payload does not open.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_modref_book.h"
#include "np_retained_store.h"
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

#define REC NP_RETAINED_TRANSFER_SECRET
#define LEN NP_XFER_RECORD_LEN

/* ── The medium ───────────────────────────────────────────────────────────────── */
static uint8_t  g_slot[NP_RETAINED_SLOTS][NP_RETAINED_SLOT_LEN];
static bool     g_unreadable[NP_RETAINED_SLOTS];
static bool     g_write_fails[NP_RETAINED_SLOTS];
static bool     g_drop_writes;          /* acknowledged, never kept */
static bool     g_powered = true;
static int      g_cut_at = -1;          /* the write that loses power, counted from 0; -1 for none */
static size_t   g_cut_bytes;            /* how much of it lands */
static unsigned g_writes;

np_hub_status_t np_retained_hal_slot_read(np_retained_id_t id, unsigned slot, uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    if (!g_powered || id != REC || slot >= NP_RETAINED_SLOTS || g_unreadable[slot]) {
        return NP_HUB_ERR_STORE_IO;
    }
    memcpy(buf, g_slot[slot], NP_RETAINED_SLOT_LEN);
    return NP_HUB_OK;
}

np_hub_status_t np_retained_hal_slot_write(np_retained_id_t id, unsigned slot, const uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    if (!g_powered || id != REC || slot >= NP_RETAINED_SLOTS || g_write_fails[slot]) {
        return NP_HUB_ERR_STORE_IO;
    }
    g_writes++;
    if (g_cut_at >= 0 && (int)g_writes - 1 == g_cut_at) {
        memcpy(g_slot[slot], buf, g_cut_bytes);
        g_powered = false;
        return NP_HUB_ERR_STORE_IO;
    }
    if (!g_drop_writes) {
        memcpy(g_slot[slot], buf, NP_RETAINED_SLOT_LEN);
        g_unreadable[slot] = false;     /* rewriting a sector is what heals it */
    }
    return NP_HUB_OK;
}

/* ── The seal ─────────────────────────────────────────────────────────────────── */
static bool g_key_available = true;

static uint32_t sum(const uint8_t *h, const uint8_t *pt, size_t len)
{
    uint32_t a = 2166136261u;
    for (size_t i = 0u; i < NP_RETAINED_HEADER_LEN; i++) { a = (a ^ h[i]) * 16777619u; }
    for (size_t i = 0u; i < len; i++) { a = (a ^ pt[i]) * 16777619u; }
    return a;
}

np_hub_status_t np_retained_hal_seal(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *pt, size_t len,
                                     uint8_t *sealed)
{
    if (!g_key_available) {
        return NP_HUB_ERR_GENERIC;
    }
    memset(sealed, 0x5A, len + NP_RETAINED_SEAL_OVERHEAD);
    for (size_t i = 0u; i < len; i++) { sealed[i] ^= pt[i]; }
    uint32_t a = sum(header, pt, len);
    memcpy(&sealed[len], &a, sizeof a);
    return NP_HUB_OK;
}

np_hub_status_t np_retained_hal_open(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *sealed, size_t len,
                                     uint8_t *pt)
{
    if (!g_key_available) {
        return NP_HUB_ERR_GENERIC;
    }
    for (size_t i = 0u; i < len; i++) { pt[i] = sealed[i] ^ 0x5Au; }
    uint32_t a = sum(header, pt, len);
    if (memcmp(&sealed[len], &a, sizeof a) != 0) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    for (size_t i = len + sizeof a; i < len + NP_RETAINED_SEAL_OVERHEAD; i++) {
        if (sealed[i] != 0x5Au) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
    }
    return NP_HUB_OK;
}

/* ── What np_transfer_secret.c calls besides the store ────────────────────────── */
static uint8_t  g_trng_ctr;
static unsigned g_book_clears;
static unsigned g_token_renewals;

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    g_trng_ctr++;
    for (size_t i = 0u; i < len; i++) { buf[i] = (uint8_t)(g_trng_ctr * 31u + i * 7u); }
    return NP_HUB_OK;
}
np_hub_status_t np_modref_book_clear(void) { g_book_clears++; return NP_HUB_OK; }
np_hub_status_t np_warranty_token_renew(void) { g_token_renewals++; return NP_HUB_OK; }

/* ── Helpers ──────────────────────────────────────────────────────────────────── */
static void power_on(void)
{
    g_powered = true;
    g_cut_at = -1;
    g_writes = 0u;
}

static void reset_all(uint8_t fill)
{
    memset(g_slot, fill, sizeof g_slot);
    memset(g_unreadable, 0, sizeof g_unreadable);
    memset(g_write_fails, 0, sizeof g_write_fails);
    g_drop_writes = false;
    g_key_available = true;
    g_trng_ctr = 0u;
    g_book_clears = g_token_renewals = 0u;
    power_on();
}

static void fill_rec(uint8_t r[LEN], uint8_t seed)
{
    for (size_t i = 0u; i < LEN; i++) { r[i] = (uint8_t)(seed + i); }
}

static bool holds(const uint8_t want[LEN])
{
    uint8_t got[LEN];
    return np_retained_read(REC, got, LEN) == NP_HUB_OK && memcmp(got, want, LEN) == 0;
}

static bool all_zero(const uint8_t *p, size_t n)
{
    for (size_t i = 0u; i < n; i++) { if (p[i] != 0u) { return false; } }
    return true;
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-148#a */
static void test_only_named_records(void)
{
    uint8_t a[LEN], buf[NP_RETAINED_PAYLOAD_MAX];
    reset_all(0x00u);
    fill_rec(a, 1u);
    memset(buf, 1, sizeof buf);
    check(np_retained_write((np_retained_id_t)NP_RETAINED_COUNT, a, LEN) == NP_HUB_ERR_INVALID_ARG &&
          np_retained_write((np_retained_id_t)-1, a, LEN) == NP_HUB_ERR_INVALID_ARG, "a record outside the list is refused");
    check(np_retained_write(REC, a, LEN - 1u) == NP_HUB_ERR_INVALID_ARG &&
          np_retained_write(REC, buf, LEN + 1u) == NP_HUB_ERR_INVALID_ARG &&
          np_retained_write(REC, NULL, LEN) == NP_HUB_ERR_INVALID_ARG, "a record of another length is refused");
    check(g_writes == 0u, "and none of them reaches the medium");
    check(np_retained_read((np_retained_id_t)NP_RETAINED_COUNT, buf, LEN) == NP_HUB_ERR_INVALID_ARG && all_zero(buf, LEN) &&
          np_retained_read(REC, buf, LEN + 1u) == NP_HUB_ERR_INVALID_ARG &&
          np_retained_read(REC, NULL, LEN) == NP_HUB_ERR_INVALID_ARG, "a read is held to the same list, and leaves zeros");
}

/* @verifies REQ-FWHUB-148#b */
static void test_write_lands_in_both(void)
{
    uint8_t a[LEN], b[LEN];
    reset_all(0xFFu);
    fill_rec(a, 1u);
    fill_rec(b, 99u);
    check(np_retained_write(REC, a, LEN) == NP_HUB_OK && g_writes == 2u && holds(a), "a write lands in two copies");
    check(memcmp(g_slot[0], g_slot[1], NP_RETAINED_SLOT_LEN) == 0, "the two copies are the same record");
    for (unsigned lost = 0u; lost < NP_RETAINED_SLOTS; lost++) {
        reset_all(0x00u);
        (void)np_retained_write(REC, a, LEN);
        (void)np_retained_write(REC, b, LEN);
        g_slot[lost][40] ^= 1u;
        check(holds(b), "one damaged copy loses nothing");
        check(memcmp(g_slot[0], g_slot[1], NP_RETAINED_SLOT_LEN) == 0, "and the read repairs it");
        g_unreadable[lost] = true;
        check(holds(b) && !g_unreadable[lost], "a copy the medium cannot read is repaired the same way");
        g_unreadable[lost] = g_write_fails[lost] = true;
        check(holds(b), "a repair that fails does not fail the read");
        g_write_fails[lost] = false;
        g_writes = 0u;
        check(np_retained_write(REC, a, LEN) == NP_HUB_ERR_STORE_IO && g_writes == 0u,
              "a write is refused while a copy cannot be read");
    }
    reset_all(0x00u);
    (void)np_retained_write(REC, a, LEN);
    g_drop_writes = true;
    check(np_retained_write(REC, b, LEN) != NP_HUB_OK, "a write the medium acknowledged and dropped is not reported done");
    g_drop_writes = false;
    check(holds(a), "and the old record stands");
}

/* Every cut: before, within and after each of the writes, over a first record and over an earlier one.
 * @verifies REQ-FWHUB-148#b */
static void test_power_cut_sweep(void)
{
    uint8_t  a[LEN], b[LEN], got[LEN];
    unsigned bad_first = 0u, bad_over = 0u, stuck = 0u, saw_old = 0u, saw_new = 0u;
    fill_rec(a, 1u);
    fill_rec(b, 99u);
    for (unsigned stale = 0u; stale < 3u; stale++) {        /* over: two good copies, or one already damaged */
        for (int cut = 0; cut < 2; cut++) {
            for (size_t n = 0u; n <= NP_RETAINED_SLOT_LEN; n++) {
                reset_all(0xFFu);
                g_cut_at = cut;
                g_cut_bytes = n;
                if (np_retained_write(REC, b, LEN) == NP_HUB_OK) { bad_first++; }
                power_on();
                np_hub_status_t st = np_retained_read(REC, got, LEN);
                if (!(st == NP_HUB_ERR_NOT_PRESENT || (st == NP_HUB_OK && memcmp(got, b, LEN) == 0))) { bad_first++; }
                if (np_retained_write(REC, a, LEN) != NP_HUB_OK || !holds(a)) { stuck++; }

                reset_all(0xFFu);
                (void)np_retained_write(REC, a, LEN);
                if (stale > 0u) { g_slot[stale - 1u][60] ^= 0x80u; }
                g_writes = 0u;
                g_cut_at = cut;
                g_cut_bytes = n;
                if (np_retained_write(REC, b, LEN) == NP_HUB_OK) { bad_over++; }
                power_on();
                st = np_retained_read(REC, got, LEN);
                const bool old = memcmp(got, a, LEN) == 0;
                const bool new_ = memcmp(got, b, LEN) == 0;
                saw_old += old ? 1u : 0u;
                saw_new += new_ ? 1u : 0u;
                if (st != NP_HUB_OK || !(old || new_)) { bad_over++; }
                if (np_retained_write(REC, b, LEN) != NP_HUB_OK || !holds(b)) { stuck++; }
            }
        }
    }
    reset_all(0xFFu);
    (void)np_retained_write(REC, a, LEN);
    g_writes = 0u;
    g_cut_at = 0;
    g_cut_bytes = NP_RETAINED_SLOT_LEN;
    (void)np_retained_write(REC, b, LEN);
    power_on();
    check(holds(b) && memcmp(g_slot[0], g_slot[1], NP_RETAINED_SLOT_LEN) == 0,
          "of two whole copies the later one is the record, and the earlier is brought up to it");
    check(bad_first == 0u, "a cut in the first write leaves no record or the whole one");
    check(bad_over == 0u, "a cut in a later write leaves the old record or the new one");
    check(saw_old > 0u && saw_new > 0u, "and the sweep reached both outcomes");
    check(stuck == 0u, "after any cut the record can be written again");
}

/* @verifies REQ-FWHUB-148#c */
static void test_absent_is_not_unknown(void)
{
    uint8_t a[LEN], got[LEN];
    fill_rec(a, 1u);
    for (unsigned f = 0u; f < 2u; f++) {
        reset_all(f == 0u ? 0x00u : 0xFFu);
        check(np_retained_read(REC, got, LEN) == NP_HUB_ERR_NOT_PRESENT, "a medium never written holds no record");
    }
    g_unreadable[1] = true;
    check(np_retained_read(REC, got, LEN) == NP_HUB_ERR_STORE_IO && np_retained_write(REC, a, LEN) == NP_HUB_ERR_STORE_IO,
          "an unreadable copy beside a blank one is unknown, and nothing is written");
    reset_all(0x00u);
    (void)np_retained_write(REC, a, LEN);
    g_slot[0][20] ^= 1u;
    g_slot[1][20] ^= 1u;
    uint8_t before[NP_RETAINED_SLOTS][NP_RETAINED_SLOT_LEN];
    memcpy(before, g_slot, sizeof before);
    memset(got, 1, sizeof got);
    check(np_retained_read(REC, got, LEN) == NP_HUB_ERR_STORE_INTEGRITY && all_zero(got, LEN),
          "two damaged copies are unknown, not absent, and give nothing back");
    check(np_retained_write(REC, a, LEN) == NP_HUB_ERR_STORE_INTEGRITY && memcmp(before, g_slot, sizeof before) == 0,
          "and are never written over");
    reset_all(0x00u);
    (void)np_retained_write(REC, a, LEN);
    g_key_available = false;
    memcpy(before, g_slot, sizeof before);
    check(np_retained_read(REC, got, LEN) == NP_HUB_ERR_STORE_IO && np_retained_write(REC, a, LEN) == NP_HUB_ERR_STORE_IO &&
          memcmp(before, g_slot, sizeof before) == 0, "without the key the record is unknown, not damaged, and left alone");
    g_key_available = true;
    check(holds(a), "and reads again once the key is back");
}

/* Starting over clears a record both of whose copies were read and refused, and no other; and a cut inside it leaves the
 * record unreadable still, or cleared.
 * @verifies REQ-FWHUB-155#a */
static void test_discard_only_what_cannot_be_read(void)
{
    uint8_t  a[LEN], got[LEN];
    unsigned bad = 0u;
    fill_rec(a, 1u);
    reset_all(0x00u);
    check(np_retained_discard(REC) == NP_HUB_ERR_INVALID_ARG && g_writes == 0u, "a record never written is not cleared");
    (void)np_retained_write(REC, a, LEN);
    check(np_retained_discard(REC) == NP_HUB_ERR_INVALID_ARG && holds(a), "nor one that reads");
    g_slot[0][20] ^= 1u;
    check(np_retained_discard(REC) == NP_HUB_ERR_INVALID_ARG && holds(a), "nor one with a good copy left");
    g_slot[0][20] ^= 1u;
    g_slot[1][20] ^= 1u;
    g_unreadable[0] = true;
    g_writes = 0u;
    check(np_retained_discard(REC) == NP_HUB_ERR_STORE_IO && g_writes == 0u, "nor one the medium could not read");
    g_unreadable[0] = false;
    g_key_available = false;
    check(np_retained_discard(REC) == NP_HUB_ERR_STORE_IO && g_writes == 0u, "nor one whose key is not available");
    check(np_retained_discard((np_retained_id_t)NP_RETAINED_COUNT) == NP_HUB_ERR_INVALID_ARG, "nor one outside the list");
    for (int cut = -1; cut < 2; cut++) {
        for (size_t n = 0u; n <= NP_RETAINED_SLOT_LEN; n++) {
            reset_all(0x00u);
            (void)np_retained_write(REC, a, LEN);
            g_slot[0][20] ^= 1u;
            g_slot[1][20] ^= 1u;
            g_writes = 0u;
            g_cut_at = cut;
            g_cut_bytes = n;
            const np_hub_status_t st = np_retained_discard(REC);
            if ((st == NP_HUB_OK) != (cut < 0)) { bad++; }
            power_on();
            np_hub_status_t r = np_retained_read(REC, got, LEN);
            if (r == NP_HUB_ERR_STORE_INTEGRITY) { r = np_retained_discard(REC) == NP_HUB_OK ? np_retained_read(REC, got, LEN) : r; }
            if (r != NP_HUB_ERR_NOT_PRESENT || np_retained_write(REC, a, LEN) != NP_HUB_OK || !holds(a)) { bad++; }
        }
    }
    check(bad == 0u, "two damaged copies are cleared, through a cut at any byte, and the record can be written again");
}

/* A generation that wrapped to a low number would lose to the older copy it replaces.
 * @verifies REQ-FWHUB-148#b */
static void test_generation_never_wraps(void)
{
    uint8_t a[LEN], b[LEN];
    reset_all(0x00u);
    fill_rec(a, 1u);
    fill_rec(b, 99u);
    (void)np_retained_write(REC, a, LEN);
    for (unsigned i = 0u; i < NP_RETAINED_SLOTS; i++) {
        memset(&g_slot[i][8], 0xFF, 4u);
        (void)np_retained_hal_seal(g_slot[i], a, LEN, &g_slot[i][NP_RETAINED_HEADER_LEN]);
    }
    check(holds(a) && np_retained_write(REC, b, LEN) == NP_HUB_ERR_STORE_INTEGRITY && holds(a),
          "with the last generation used, a write is refused and the record stands");
}

/* Every byte of a copy that is not checked is a byte someone can change unseen.
 * @verifies REQ-FWHUB-148#c */
static void test_every_byte_is_checked(void)
{
    uint8_t  a[LEN], got[LEN];
    unsigned accepted = 0u;
    fill_rec(a, 1u);
    for (size_t i = 0u; i < NP_RETAINED_SLOT_LEN; i++) {
        reset_all(0x00u);
        (void)np_retained_write(REC, a, LEN);
        g_slot[0][i] ^= 0x04u;
        g_slot[1][i] ^= 0x04u;
        if (np_retained_read(REC, got, LEN) != NP_HUB_ERR_STORE_INTEGRITY) { accepted++; }
    }
    check(accepted == 0u, "a change to any byte of a copy refuses it");
}

/* The transfer secret over the real store: a cut anywhere in a commit leaves the earlier secret with its successor still
 * pending, or the new one with the hand-over owed.
 * @verifies REQ-FWHUB-145#a REQ-FWHUB-148#b */
static void test_transfer_secret_over_the_store(void)
{
    static const uint8_t NO_DIGEST[NP_XFER_DIGEST_LEN];
    uint8_t  d1[NP_XFER_DIGEST_LEN], d2[NP_XFER_DIGEST_LEN], now[NP_XFER_DIGEST_LEN], pend[NP_XFER_DIGEST_LEN];
    unsigned bad = 0u, olds = 0u, news = 0u;
    bool     replaced = false;

    reset_all(0x00u);
    check(np_xfer_boot() == NP_HUB_ERR_NOT_PRESENT && np_xfer_prepare(NO_DIGEST, d1) == NP_HUB_OK &&
          np_xfer_commit(d1, &replaced) == NP_HUB_OK && !replaced, "a first registration commits over the store");
    check(np_xfer_boot() == NP_HUB_OK && np_xfer_current_digest(now) == NP_HUB_OK && memcmp(now, d1, sizeof now) == 0,
          "and its secret is there after a restart");
    for (int cut = 0; cut < 2; cut++) {
        for (size_t n = 0u; n <= NP_RETAINED_SLOT_LEN; n++) {
            reset_all(0x00u);
            (void)np_xfer_boot();
            (void)np_xfer_prepare(NO_DIGEST, d1);
            (void)np_xfer_commit(d1, NULL);
            (void)np_xfer_prepare(d1, d2);
            g_writes = 0u;
            g_cut_at = cut;
            g_cut_bytes = n;
            if (np_xfer_commit(d2, NULL) == NP_HUB_OK) { bad++; }
            power_on();
            if (np_xfer_boot() != NP_HUB_OK || np_xfer_current_digest(now) != NP_HUB_OK) { bad++; continue; }
            np_hub_status_t p = np_xfer_pending_digest(pend);
            if (memcmp(now, d1, sizeof now) == 0 && p == NP_HUB_OK && memcmp(pend, d2, sizeof pend) == 0) {
                olds++;
            } else if (memcmp(now, d2, sizeof now) == 0 && p == NP_HUB_ERR_NOT_PRESENT && np_xfer_settle() == NP_HUB_OK &&
                       g_book_clears == 1u && g_token_renewals == 1u) {
                news++;
            } else {
                bad++;
            }
        }
    }
    check(bad == 0u && olds > 0u && news > 0u, "a cut in a commit leaves the old pair, or the new secret with its hand-over owed");
}

int main(void)
{
    test_only_named_records();
    test_write_lands_in_both();
    test_power_cut_sweep();
    test_absent_is_not_unknown();
    test_discard_only_what_cannot_be_read();
    test_generation_never_wraps();
    test_every_byte_is_checked();
    test_transfer_secret_over_the_store();
    printf("%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

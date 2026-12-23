/*
 * NeurOne Bootloader — RPMB key source on the STM32N657, host tests (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 * Requirements: REQ-RPMBK-09, REQ-RPMBK-10 (NP-REG-UPG-001 §7.10)
 *
 * Runs the real np_rpmb_key_n6.c and the real Rust derivation (the host build
 * of common/npps-boot) against a fake BSEC and SAES:
 *   - the fake DHUK depends on the root key, the epoch and the HDPL, and is a
 *     fixed value when the hardware key is not usable, as RM0486 Rev 5 states
 *     (§4.3.8, §4.3.10, §4.3.15, §3.4; quoted in np_rpmb_key_n6.h). That the silicon
 *     does so is a bench check;
 *   - the fake "encrypts" with a stand-in keyed mixing function. No AES is
 *     written in C (CLAUDE.md §22): the tests check which key, when, and what
 *     is left behind. The construction's vectors are the crate's own.
 * Switches make the fake fail each way the key source must refuse.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_rpmb_kdf.h"
#include "np_rpmb_key_n6.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── Fake ────────────────────────────────────────────────────────────────── */

static struct {
    np_bsec_status_t st;
    uint8_t  root, epoch;
    uint8_t  key[16];           /* SAES's key registers */
    bool     loaded;
    uint8_t  cid[16];
    int      dhuk_loads, blocks, resets, resets_before_load, increments, bsec_reads;
    /* failure switches */
    bool     bsec_fails, load_fails, load_kei, cid_fails, incr_ignored;
    int      block_fails_at, kei_at_block, change_at_bsec_read;   /* 1-based, 0: never */
    int      change;            /* which field changes there */
    bool     kei;
} F;

static void fake_reset(void)
{
    memset(&F, 0, sizeof F);
    F.st = (np_bsec_status_t){ true, true, false, NP_RPMB_KEY_HDPL, 0U, NP_RPMB_KEY_EPOCH_SEL };
    F.root = 0x3CU;
    for (uint8_t i = 0U; i < 16U; i++) {
        F.cid[i] = (uint8_t)(0x10U + i);
    }
}

static void fake_dhuk(uint8_t out[16])
{
    bool usable = F.st.closed && F.st.hvalid && !F.st.hklock;
    for (uint8_t i = 0U; i < 16U; i++) {
        out[i] = usable ? (uint8_t)(F.root * (i + 1U) + 31U * F.epoch + 101U * (F.st.hdpl + F.st.next_hdpl_incr) + 59U * F.st.epoch_sel) : 0x77U;
    }
}

static void cipher(const uint8_t k[16], const uint8_t in[16], uint8_t out[16])
{
    uint8_t c = 0x5AU;
    for (uint8_t i = 0U; i < 16U; i++) {
        c = (uint8_t)((c ^ in[i] ^ k[i]) * 167U + k[(i + 5U) % 16U]);
        out[i] = c;
    }
}

static np_status_t f_bsec_read(void *ctx, np_bsec_status_t *out)
{
    (void)ctx;
    if (++F.bsec_reads == F.change_at_bsec_read) {
        if (F.change == 0) F.st.hvalid = false;
        if (F.change == 1) F.st.hdpl++;
        if (F.change == 2) F.st.next_hdpl_incr = 1U;
        if (F.change == 3) F.st.epoch_sel++;
    }
    if (F.bsec_fails) return NP_ERR_GENERIC;
    *out = F.st;
    return NP_OK;
}
static void f_hdpl_increment(void *ctx) { (void)ctx; F.increments++; if (!F.incr_ignored) F.st.hdpl++; }
static void f_saes_reset(void *ctx)
{
    (void)ctx;
    F.resets++;
    F.loaded = false;
    memset(F.key, 0, sizeof F.key);
}
static np_status_t f_load_dhuk(void *ctx)
{
    (void)ctx;
    F.dhuk_loads++;
    F.resets_before_load = F.resets;
    fake_dhuk(F.key);
    F.loaded = true;
    F.kei = F.load_kei;
    return F.load_fails ? NP_ERR_TIMEOUT : NP_OK;
}
static np_status_t f_block(void *ctx, const uint8_t in[16], uint8_t out[16])
{
    (void)ctx;
    F.blocks++;
    cipher(F.key, in, out);     /* the failing cases leave output behind too */
    if (F.blocks == F.kei_at_block) F.kei = true;
    return (!F.loaded || F.blocks == F.block_fails_at) ? NP_ERR_TIMEOUT : NP_OK;
}
static bool f_key_error(void *ctx) { (void)ctx; return F.kei; }
static np_status_t f_cid(void *ctx, uint8_t cid[16])
{
    (void)ctx;
    memcpy(cid, F.cid, 16U);
    return F.cid_fails ? NP_ERR_EMMC_READ : NP_OK;
}
static const np_rpmb_key_n6_ops_t OPS = {
    f_bsec_read, f_hdpl_increment, f_saes_reset, f_load_dhuk,
    f_block, f_key_error, f_cid, NULL
};

/* ── Helpers ─────────────────────────────────────────────────────────────── */

static bool all(const uint8_t *p, size_t n, uint8_t v)
{
    for (size_t i = 0U; i < n; i++) if (p[i] != v) return false;
    return true;
}

static int32_t ref_block(void *ctx, const uint8_t *in, uint8_t *out)
{
    cipher((const uint8_t *)ctx, in, out);
    return 0;
}

/* What REQ-RPMBK-07's construction gives under `prf` for the fake's CID. */
static void expected(uint8_t prf[16], uint8_t key[32])
{
    if (np_rpmb_key_derive(ref_block, prf, F.cid, key) != NP_OK) g_fail++;
}

/* The derivation refuses, leaves no key with the caller and none in SAES. */
static bool refuses(void)
{
    uint8_t key[32];
    memset(key, 0xA5, sizeof key);
    return np_rpmb_key_n6_derive(&OPS, key) == NP_ERR_ROLLBACK_STORE &&
           all(key, sizeof key, 0U) && !F.loaded;
}

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-RPMBK-09#a */
static void test_closed_part_derives_under_the_dhuk(void)
{
    uint8_t dhuk[16], want[32], key[32], again[32];
    fake_reset();
    fake_dhuk(dhuk);
    expected(dhuk, want);
    CHECK(np_rpmb_key_n6_derive(&OPS, key) == NP_OK, "a closed part derives a key");
    CHECK(memcmp(key, want, 32U) == 0, "it is REQ-RPMBK-07's construction under the DHUK");
    CHECK(F.dhuk_loads == 1, "the DHUK was loaded once");
    CHECK(F.resets_before_load == 1, "SAES was reset before the DHUK was loaded, whatever the boot ROM left in it");
    CHECK(np_rpmb_key_n6_derive(&OPS, again) == NP_OK && memcmp(key, again, 32U) == 0,
          "a second derivation in the same boot gives the same key");
}

/* @verifies REQ-RPMBK-09#b */
static void test_only_the_keys_own_level_derives(void)
{
    for (uint32_t l = 0U; l <= NP_BSEC_HDPL_MAX; l++) {
        if (l == NP_RPMB_KEY_HDPL) continue;
        fake_reset();
        F.st.hdpl = l;
        CHECK(refuses() && F.dhuk_loads == 0, "any other HDPL is refused before a key is loaded");
    }
    fake_reset();
    F.st.next_hdpl_incr = 1U;
    CHECK(refuses() && F.dhuk_loads == 0, "a next-level increment (another level's DHUK) is refused, though the HDPL is right");
    fake_reset();
    F.st.epoch_sel = NP_RPMB_KEY_EPOCH_SEL + 1U;
    CHECK(refuses() && F.dhuk_loads == 0, "another epoch selection is refused before a key is loaded");
}

/* @verifies REQ-RPMBK-09#c */
static void test_saes_is_reset_after_every_derivation(void)
{
    uint8_t key[32];
    fake_reset();
    (void)np_rpmb_key_n6_derive(&OPS, key);
    CHECK(F.resets == 2 && !F.loaded && all(F.key, 16U, 0U), "after a success SAES holds no key");
    fake_reset();
    F.block_fails_at = 2;
    (void)np_rpmb_key_n6_derive(&OPS, key);
    CHECK(F.resets == 2 && !F.loaded && all(F.key, 16U, 0U), "nor after a failed block");
    fake_reset();
    F.load_fails = true;
    (void)np_rpmb_key_n6_derive(&OPS, key);
    CHECK(F.resets == 2 && !F.loaded && all(F.key, 16U, 0U), "nor after a load that failed");
}

/* @verifies REQ-RPMBK-09#d */
static void test_seal_closes_the_level_and_reads_it_back(void)
{
    uint8_t at_level[16], after[16];
    fake_reset();
    fake_dhuk(at_level);
    CHECK(np_rpmb_key_n6_seal(&OPS) == NP_OK && F.st.hdpl == NP_RPMB_KEY_HDPL + 1U, "the seal raises the HDPL by one");
    fake_dhuk(after);
    CHECK(memcmp(at_level, after, 16U) != 0, "(fake) the DHUK is another one at the next level");
    CHECK(refuses(), "after the seal the key source refuses");
    CHECK(np_rpmb_key_n6_seal(&OPS) == NP_OK && F.increments == 1, "sealing again succeeds and raises nothing");

    fake_reset();
    F.incr_ignored = true;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a raise that does not read back is an error");
    fake_reset();
    F.bsec_fails = true;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK && F.increments == 0, "an unreadable level is an error");
    fake_reset();
    F.st.hdpl = NP_RPMB_KEY_HDPL - 1U;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a level below the key's is an error");
    F.st.hdpl = NP_BSEC_HDPL_MAX + 1U;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a value that is no level is an error");
    CHECK(np_rpmb_key_n6_seal(NULL) != NP_OK, "no binding: nothing was sealed, an error");
}

/* @verifies REQ-RPMBK-10#a */
static void test_unusable_hardware_key_is_never_loaded(void)
{
    fake_reset();
    F.st.hvalid = false;
    CHECK(refuses() && F.dhuk_loads == 0, "HVALID = 0: refused, the DHUK is not loaded");
    fake_reset();
    F.st.hklock = true;
    CHECK(refuses() && F.dhuk_loads == 0, "HKLOCK = 1: refused, the DHUK is not loaded");
    fake_reset();
    F.st.closed = false;
    CHECK(refuses() && F.dhuk_loads == 0, "a part that is not BSEC-closed: refused, the DHUK is not loaded");
    fake_reset();
    F.bsec_fails = true;
    CHECK(refuses() && F.dhuk_loads == 0, "BSEC unreadable: refused, no key loaded");
    fake_reset();
    np_rpmb_key_n6_ops_t partial = OPS;
    partial.saes_key_error = NULL;
    uint8_t key[32];
    CHECK(np_rpmb_key_n6_derive(&partial, key) != NP_OK && F.dhuk_loads == 0, "an incomplete binding: refused");
    CHECK(np_rpmb_key_n6_derive(NULL, key) != NP_OK, "no binding: refused");
    CHECK(np_rpmb_key_n6_derive(&OPS, NULL) != NP_OK, "a null buffer is an error, not a crash");
}

/* @verifies REQ-RPMBK-10#b */
static void test_key_error_or_failed_block_gives_no_key(void)
{
    uint8_t key[32];
    fake_reset();
    (void)np_rpmb_key_n6_derive(&OPS, key);
    const int blocks = F.blocks;
    CHECK(blocks > 0, "the derivation runs SAES blocks");
    bool ok = true;
    for (int n = 1; n <= blocks; n++) {
        fake_reset();
        F.kei_at_block = n;
        ok = ok && refuses();
        fake_reset();
        F.block_fails_at = n;
        ok = ok && refuses();
    }
    CHECK(ok, "a key error (KEIF) or a failed block at any block: no key");
    fake_reset();
    F.load_kei = true;
    CHECK(refuses() && F.blocks == 0, "a key error at the load: refused before any block runs");
    fake_reset();
    F.load_fails = true;
    CHECK(refuses() && F.blocks == 0, "a key that never becomes valid: refused before any block");
    fake_reset();
    F.cid_fails = true;
    CHECK(refuses() && F.dhuk_loads == 0, "an unreadable CID: refused, no key loaded");
    fake_reset();
    memset(F.cid, 0xFF, 16U);
    CHECK(refuses() && F.dhuk_loads == 0, "a blank CID: refused, no key loaded");
    fake_reset();
    memset(F.cid, 0x00, 16U);
    F.cid[15] = 0x01U;
    CHECK(refuses() && F.dhuk_loads == 0, "blank but for the last byte's fixed bit: refused, no key loaded");
    fake_reset();
    memset(F.cid, 0xFF, 16U);
    F.cid[15] = 0x01U;
    F.cid[9] = 0x00U;
    CHECK(refuses() && F.dhuk_loads == 0, "all ones but for PRV and CRC: refused, no key loaded");
}

/* @verifies REQ-RPMBK-10#c */
static void test_status_changing_during_the_derivation_gives_no_key(void)
{
    bool ok = true;
    for (int f = 0; f < 4; f++) {
        fake_reset();
        F.change_at_bsec_read = 2;
        F.change = f;
        ok = ok && refuses() && F.blocks > 0;
    }
    CHECK(ok, "HVALID, the level, the next level or the epoch changing during the derivation: the key is discarded");
}

int np_rpmb_key_regs_tests(void);   /* np_bootloader_rpmb_key_regs_tests.c */

int main(void)
{
    test_closed_part_derives_under_the_dhuk();
    test_only_the_keys_own_level_derives();
    test_saes_is_reset_after_every_derivation();
    test_seal_closes_the_level_and_reads_it_back();
    test_unusable_hardware_key_is_never_loaded();
    test_key_error_or_failed_block_gives_no_key();
    test_status_changing_during_the_derivation_gives_no_key();
    g_fail += np_rpmb_key_regs_tests();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "OK", g_fail);
    return g_fail ? 1 : 0;
}

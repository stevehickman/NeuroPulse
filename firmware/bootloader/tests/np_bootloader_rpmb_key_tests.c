/*
 * NeurOne Bootloader — RPMB key source on the STM32N657, host tests (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 * Requirements: REQ-RPMBK-01 (a), REQ-RPMBK-09 to -12 (NP-REG-UPG-001 §7.10)
 *
 * Runs the real np_rpmb_key_n6.c and the real Rust derivation (the host build
 * of common/npps-boot) against a fake BSEC and SAES:
 *   - the fake DHUK depends on the root key, the epoch and the HDPL, and is a
 *     fixed value when the hardware key is not usable, as RM0486 Rev 5 states
 *     (§4.3.8, §4.3.15, §3.4; quoted in np_rpmb_key_n6.h). That the silicon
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
#include "np_rpmb_key.h"
#include "np_rpmb_key_n6.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── Fake ────────────────────────────────────────────────────────────────── */

static struct {
    np_bsec_status_t st;
    uint8_t  root, epoch;
    uint8_t  key[16];           /* SAES's key registers */
    bool     loaded;
    uint8_t  cid[16], secret[16];
    int      dhuk_loads, soft_loads, secret_reads, blocks, resets, increments, bsec_reads;
    /* failure switches */
    bool     bsec_fails, load_fails, load_kei, cid_fails, secret_fails, incr_ignored;
    int      block_fails_at, kei_at_block, change_at_bsec_read;   /* 1-based, 0: never */
    bool     kei;
} F;

static void fake_reset(np_bsec_state_t state)
{
    memset(&F, 0, sizeof F);
    F.st = (np_bsec_status_t){ state, true, false, NP_RPMB_KEY_HDPL };
    F.root = 0x3CU;
    for (uint8_t i = 0U; i < 16U; i++) {
        F.cid[i] = (uint8_t)(0x10U + i);
        F.secret[i] = (uint8_t)(0xC1U + 7U * i);
    }
}

static void fake_dhuk(uint8_t out[16])
{
    bool usable = F.st.state == NP_BSEC_STATE_CLOSED && F.st.hvalid && !F.st.hklock;
    for (uint8_t i = 0U; i < 16U; i++) {
        out[i] = usable ? (uint8_t)(F.root * (i + 1U) + 31U * F.epoch + 101U * F.st.hdpl) : 0x77U;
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
    if (++F.bsec_reads == F.change_at_bsec_read) F.st.hvalid = !F.st.hvalid;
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
static np_status_t loaded(void)
{
    F.loaded = true;
    F.kei = F.load_kei;
    return F.load_fails ? NP_ERR_TIMEOUT : NP_OK;
}
static np_status_t f_load_dhuk(void *ctx) { (void)ctx; F.dhuk_loads++; fake_dhuk(F.key); return loaded(); }
static np_status_t f_load_soft(void *ctx, const uint8_t k[16])
{
    (void)ctx;
    F.soft_loads++;
    memcpy(F.key, k, 16U);
    return loaded();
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
static np_status_t f_secret(void *ctx, uint8_t s[16])
{
    (void)ctx;
    F.secret_reads++;
    memcpy(s, F.secret, 16U);
    return F.secret_fails ? NP_ERR_GENERIC : NP_OK;
}

static const np_rpmb_key_n6_ops_t OPS = {
    f_bsec_read, f_hdpl_increment, f_saes_reset, f_load_dhuk, f_load_soft,
    f_block, f_key_error, f_cid, f_secret, NULL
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
static bool refuses(bool allow_dev)
{
    uint8_t key[32];
    memset(key, 0xA5, sizeof key);
    return np_rpmb_key_n6_derive(&OPS, allow_dev, key) == NP_ERR_ROLLBACK_STORE &&
           all(key, sizeof key, 0U) && !F.loaded;
}

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-RPMBK-01#a */
static void test_device_key_source_fails_closed_until_bound(void)
{
    uint8_t key[32];
    memset(key, 0xA5, sizeof key);
    CHECK(np_rpmb_key_n6_device_ops() == NULL, "the device build has no register binding yet");
    CHECK(np_rpmb_key_get(key) == NP_ERR_ROLLBACK_STORE, "so the device's key source fails");
    CHECK(all(key, sizeof key, 0U), "on failure the key buffer holds no key material (what was there is wiped)");
    CHECK(np_rpmb_key_get(NULL) != NP_OK, "a null buffer is an error, not a crash");
}

/* @verifies REQ-RPMBK-09#a */
static void test_closed_part_derives_under_the_dhuk(void)
{
    uint8_t dhuk[16], want[32], key[32], again[32];
    fake_reset(NP_BSEC_STATE_CLOSED);
    fake_dhuk(dhuk);
    expected(dhuk, want);
    CHECK(np_rpmb_key_n6_derive(&OPS, false, key) == NP_OK, "a closed part derives a key");
    CHECK(memcmp(key, want, 32U) == 0, "it is REQ-RPMBK-07's construction under the DHUK");
    CHECK(F.dhuk_loads == 1 && F.soft_loads == 0, "the DHUK was loaded once and no software key was");
    CHECK(np_rpmb_key_n6_derive(&OPS, false, again) == NP_OK && memcmp(key, again, 32U) == 0,
          "a second derivation in the same boot gives the same key");
}

/* @verifies REQ-RPMBK-09#b */
static void test_only_the_keys_own_level_derives(void)
{
    for (uint32_t l = 0U; l <= NP_BSEC_HDPL_MAX; l++) {
        if (l == NP_RPMB_KEY_HDPL) continue;
        fake_reset(NP_BSEC_STATE_CLOSED);
        F.st.hdpl = l;
        CHECK(refuses(true) && F.dhuk_loads == 0, "any other HDPL is refused before a key is loaded");
    }
}

/* @verifies REQ-RPMBK-09#c */
static void test_saes_is_reset_after_every_derivation(void)
{
    uint8_t key[32];
    fake_reset(NP_BSEC_STATE_CLOSED);
    (void)np_rpmb_key_n6_derive(&OPS, false, key);
    CHECK(F.resets == 1 && !F.loaded && all(F.key, 16U, 0U), "after a success SAES holds no key");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.block_fails_at = 2;
    (void)np_rpmb_key_n6_derive(&OPS, false, key);
    CHECK(F.resets == 1 && !F.loaded && all(F.key, 16U, 0U), "nor after a failed block");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.load_fails = true;
    (void)np_rpmb_key_n6_derive(&OPS, false, key);
    CHECK(F.resets == 1 && !F.loaded && all(F.key, 16U, 0U), "nor after a load that failed");
}

/* @verifies REQ-RPMBK-09#d */
static void test_seal_closes_the_level_and_reads_it_back(void)
{
    uint8_t at_level[16], after[16];
    fake_reset(NP_BSEC_STATE_CLOSED);
    fake_dhuk(at_level);
    CHECK(np_rpmb_key_n6_seal(&OPS) == NP_OK && F.st.hdpl == NP_RPMB_KEY_HDPL + 1U, "the seal raises the HDPL by one");
    fake_dhuk(after);
    CHECK(memcmp(at_level, after, 16U) != 0, "(fake) the DHUK is another one at the next level");
    CHECK(refuses(true), "after the seal the key source refuses");
    CHECK(np_rpmb_key_n6_seal(&OPS) == NP_OK && F.increments == 1, "sealing again succeeds and raises nothing");

    fake_reset(NP_BSEC_STATE_CLOSED);
    F.incr_ignored = true;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a raise that does not read back is an error");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.bsec_fails = true;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK && F.increments == 0, "an unreadable level is an error");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.st.hdpl = NP_RPMB_KEY_HDPL - 1U;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a level below the key's is an error");
    F.st.hdpl = NP_BSEC_HDPL_MAX + 1U;
    CHECK(np_rpmb_key_n6_seal(&OPS) != NP_OK, "a value that is no level is an error");
    CHECK(np_rpmb_key_n6_seal(NULL) != NP_OK, "no binding: nothing was sealed, an error");
}

/* @verifies REQ-RPMBK-10#a */
static void test_unusable_hardware_key_is_never_loaded(void)
{
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.st.hvalid = false;
    CHECK(refuses(true) && F.dhuk_loads == 0, "HVALID = 0: refused, the DHUK is not loaded");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.st.hklock = true;
    CHECK(refuses(true) && F.dhuk_loads == 0, "HKLOCK = 1: refused, the DHUK is not loaded");
    fake_reset(NP_BSEC_STATE_INVALID);
    CHECK(refuses(true) && F.dhuk_loads + F.soft_loads == 0, "an unknown life-cycle state: refused, no key loaded");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.bsec_fails = true;
    CHECK(refuses(true) && F.dhuk_loads == 0, "BSEC unreadable: refused, no key loaded");
    fake_reset(NP_BSEC_STATE_CLOSED);
    np_rpmb_key_n6_ops_t partial = OPS;
    partial.saes_key_error = NULL;
    uint8_t key[32];
    CHECK(np_rpmb_key_n6_derive(&partial, true, key) != NP_OK && F.dhuk_loads == 0, "an incomplete binding: refused");
}

/* @verifies REQ-RPMBK-10#b */
static void test_key_error_or_failed_block_gives_no_key(void)
{
    uint8_t key[32];
    fake_reset(NP_BSEC_STATE_CLOSED);
    (void)np_rpmb_key_n6_derive(&OPS, false, key);
    const int blocks = F.blocks;
    CHECK(blocks > 0, "the derivation runs SAES blocks");
    bool ok = true;
    for (int n = 1; n <= blocks; n++) {
        fake_reset(NP_BSEC_STATE_CLOSED);
        F.kei_at_block = n;
        ok = ok && refuses(false);
        fake_reset(NP_BSEC_STATE_CLOSED);
        F.block_fails_at = n;
        ok = ok && refuses(false);
    }
    CHECK(ok, "a key error (KEIF) or a failed block at any block: no key");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.load_kei = true;
    CHECK(refuses(false) && F.blocks == 0, "a key error at the load: refused before any block runs");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.load_fails = true;
    CHECK(refuses(false) && F.blocks == 0, "a key that never becomes valid: refused before any block");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.cid_fails = true;
    CHECK(refuses(false) && F.dhuk_loads == 0, "an unreadable CID: refused, no key loaded");
    fake_reset(NP_BSEC_STATE_CLOSED);
    memset(F.cid, 0xFF, 16U);
    CHECK(refuses(false) && F.dhuk_loads == 0, "a blank CID: refused, no key loaded");
}

/* @verifies REQ-RPMBK-10#c */
static void test_status_changing_during_the_derivation_gives_no_key(void)
{
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.change_at_bsec_read = 2;
    CHECK(refuses(false) && F.blocks > 0, "HVALID dropping during the derivation: the key is discarded");
}

/* @verifies REQ-RPMBK-11#a */
static void test_production_build_refuses_an_open_part(void)
{
    CHECK(NP_RPMB_DEV_KEY_PATH == 0, "the development path is off unless a build asks for it");
    fake_reset(NP_BSEC_STATE_OPEN);
    CHECK(refuses(false), "with it off, an open part is refused");
    CHECK(F.dhuk_loads + F.soft_loads + F.secret_reads == 0, "and neither the DHUK nor the secret is touched");
}

/* @verifies REQ-RPMBK-11#b */
static void test_development_path_is_never_active_on_a_closed_part(void)
{
    uint8_t dhuk[16], want[32], key[32];
    fake_reset(NP_BSEC_STATE_CLOSED);
    fake_dhuk(dhuk);
    expected(dhuk, want);
    CHECK(np_rpmb_key_n6_derive(&OPS, true, key) == NP_OK && memcmp(key, want, 32U) == 0,
          "a development build on a closed part still uses the DHUK");
    CHECK(F.secret_reads == 0 && F.soft_loads == 0, "and never reads the development secret");
    fake_reset(NP_BSEC_STATE_CLOSED);
    F.st.hvalid = false;
    CHECK(refuses(true) && F.secret_reads == 0, "nor falls back to it when the DHUK is unusable");
}

/* @verifies REQ-RPMBK-11#c */
static void test_development_key_is_the_units_own_secret(void)
{
    uint8_t want[32], key[32], prod[32];
    fake_reset(NP_BSEC_STATE_CLOSED);
    (void)np_rpmb_key_n6_derive(&OPS, false, prod);
    fake_reset(NP_BSEC_STATE_OPEN);
    expected(F.secret, want);
    CHECK(np_rpmb_key_n6_derive(&OPS, true, key) == NP_OK && memcmp(key, want, 32U) == 0,
          "an open part in a development build derives under its own secret");
    CHECK(F.dhuk_loads == 0 && memcmp(key, prod, 32U) != 0, "not under the DHUK, and the key differs from a closed part's");
    fake_reset(NP_BSEC_STATE_OPEN);
    memset(F.secret, 0x00, 16U);
    CHECK(refuses(true) && F.soft_loads == 0, "an unburnt (all-zero) secret is refused, not used");
    memset(F.secret, 0xFF, 16U);
    CHECK(refuses(true) && F.soft_loads == 0, "an all-one secret is refused, not used");
    fake_reset(NP_BSEC_STATE_OPEN);
    F.secret_fails = true;
    CHECK(refuses(true) && F.soft_loads == 0, "a secret that cannot be read is refused");
}

int main(void)
{
    test_device_key_source_fails_closed_until_bound();
    test_closed_part_derives_under_the_dhuk();
    test_only_the_keys_own_level_derives();
    test_saes_is_reset_after_every_derivation();
    test_seal_closes_the_level_and_reads_it_back();
    test_unusable_hardware_key_is_never_loaded();
    test_key_error_or_failed_block_gives_no_key();
    test_status_changing_during_the_derivation_gives_no_key();
    test_production_build_refuses_an_open_part();
    test_development_path_is_never_active_on_a_closed_part();
    test_development_key_is_the_units_own_secret();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "OK", g_fail);
    return g_fail ? 1 : 0;
}

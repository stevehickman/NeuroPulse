/*
 * NeurOne Bootloader — the RPMB key's register code and the locked-part check, host tests
 * Requirements: REQ-RPMBK-01 (a), -09 (e), -12 (NP-REG-UPG-001 §7.10); REQ-SW02-31 (NP-SW-001 §5.2.2)
 *
 * Part of np_bootloader_rpmb_key_tests.  Runs the real np_rpmb_key_saes.c,
 * np_rpmb_key_n6.c and Rust derivation on a model of SAES, BSEC and their clocks,
 * and the real rule of np_boot_lifecycle.h on a model of the fuse reload.
 *
 * The model is np_key_regs_model.h.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_boot_lifecycle.h"
#include "np_emmc.h"
#include "np_rpmb_key.h"
#include "np_rpmb_key_n6.h"
#include "np_rpmb_key_regs.h"
#include "np_trng.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

#include "np_key_regs_model.h"

/* No key, none left with the caller, and none in the engine. */
static bool refused(void)
{
    uint8_t key[32];
    memset(key, 0xA5, sizeof key);
    if (np_rpmb_key_get(key) != NP_ERR_ROLLBACK_STORE) return false;
    for (unsigned i = 0U; i < 32U; i++) if (key[i] != 0U) return false;
    return (M.key[0] >> 28) != 0xDU;
}

/* ── The key ──────────────────────────────────────────────────────────────── */

/* @verifies REQ-RPMBK-01#a */
/* @verifies REQ-RPMBK-12#a,b */
static void test_a_good_part_gives_one_key(void)
{
    uint8_t a[32], b[32];
    unsigned set = 0U;
    model_reset();
    CHECK(np_rpmb_key_get(a) == NP_OK && np_rpmb_key_get(b) == NP_OK && memcmp(a, b, 32U) == 0,
          "a good part gives a key, and the same one again");
    for (unsigned i = 0U; i < 32U; i++) set |= a[i];
    CHECK(set != 0U && M.dhuk_loads == 2U, "derived under the hidden key, loaded once for each");
    CHECK(M.key[0] == 0U && !M.keyvalid, "and nothing is left in the engine");
    model_reset(); M.valid_late = 40U;
    CHECK(np_rpmb_key_get(b) == NP_OK && memcmp(a, b, 32U) == 0, "a key that becomes valid some time after BUSY falls is waited for");
    CHECK(np_rpmb_key_get(NULL) != NP_OK, "a null buffer is an error, not a crash");
}

/* @verifies REQ-RPMBK-12#a */
static void test_no_random_numbers_no_key(void)
{
    model_reset(); M.trng_fails = true;
    CHECK(refused() && M.dhuk_loads == 0U && M.blocks == 0U, "the generator did not start: SAES is not touched");
    model_reset(); M.rng_dies_at_reset = true;
    CHECK(refused() && M.dhuk_loads == 0U, "the draw after the reset failed: the hidden key is not loaded");
}

/* @verifies REQ-RPMBK-12#b */
static void test_the_self_test_stops_a_wrong_engine(void)
{
    model_reset(); M.swapped = true;
    CHECK(refused() && M.dhuk_loads == 0U && M.blocks == 1U,
          "output in another byte order: refused before the hidden key is loaded");
}

/* @verifies REQ-RPMBK-01#a */
/* @verifies REQ-RPMBK-12#c */
static void test_every_hardware_error_refuses(void)
{
    model_reset(); M.no_saes_clock = true;  CHECK(refused(), "no SAES clock");
    model_reset(); M.no_bsec_clock = true;  CHECK(refused(), "no BSEC clock");
    model_reset(); M.never_idle = true;     CHECK(refused(), "an engine that stays busy: bounded, refused");
    model_reset(); M.never_done = true;     CHECK(refused(), "a block that never completes: bounded, refused");
    model_reset(); M.load_invalid = true;   CHECK(refused() && M.blocks == 1U, "a hidden key that does not become valid");
    model_reset(); M.load_invalid = true; M.en_always = true;
    CHECK(refused() && M.blocks == 1U, "nor when the engine would run with it");
    model_reset(); M.no_reset_at = 1U;
    CHECK(refused() && M.blocks == 0U, "a reset that did not take, before the self-test");
    model_reset(); M.no_reset_at = 2U;
    CHECK(refused() && M.dhuk_loads == 0U, "and one that did not take before the hidden key: it is not loaded");
    model_reset(); M.cr_ignored = true;     CHECK(refused() && M.blocks == 1U, "a key selection the engine ignored");
    model_reset(); M.cr_wrong_keysize = true; CHECK(refused() && M.blocks == 1U, "a context that reads back different");
    model_reset(); M.cid_fails = true;      CHECK(refused(), "a CID that cannot be read");

    model_reset();
    uint8_t key[32];
    (void)np_rpmb_key_get(key);
    const unsigned blocks = M.blocks;
    bool ok = blocks > 2U;
    for (unsigned n = 1U; n <= blocks; n++) {
        model_reset(); M.rng_error_at_block = n; ok = ok && refused();
        model_reset(); M.key_error_at_block = n; ok = ok && refused();
        model_reset(); M.rw_error_at_block = n;  ok = ok && refused();
    }
    CHECK(ok, "a random-number, key or access error at any block, the self-test's included");
}

/* @verifies REQ-RPMBK-10#a */
static void test_bsec_is_decoded_not_trusted(void)
{
    static const uint32_t BAD[] = { 0x00U, 0xFFU, 0x01U, 0x50U };
    bool ok = true;
    for (unsigned i = 0U; i < 4U; i++) {
        model_reset(); M.hdplsr = BAD[i];
        ok = ok && refused() && M.dhuk_loads == 0U && np_rpmb_key_seal() != NP_OK && M.seals == 0U;
    }
    CHECK(ok, "a level code the manual does not define is no level: no key and no seal");
    model_reset(); M.bsec_sr = (0x16UL << 26) | 2U; CHECK(refused() && M.dhuk_loads == 0U, "an open part");
    model_reset(); M.bsec_sr = 0x0DUL << 26;        CHECK(refused() && M.dhuk_loads == 0U, "HVALID clear");
    model_reset(); M.lockr = 4U;                    CHECK(refused() && M.dhuk_loads == 0U, "HKLOCK set");
    model_reset(); M.nextlr = 1U;                   CHECK(refused() && M.dhuk_loads == 0U, "a next-level increment");
    model_reset(); M.epochsel = 1U;                 CHECK(refused() && M.dhuk_loads == 0U, "the other epoch");
}

/* @verifies REQ-RPMBK-09#d,e */
static void test_the_seal_on_the_registers(void)
{
    model_reset();
    CHECK(np_rpmb_key_seal() == NP_OK && level_now() == NP_RPMB_KEY_HDPL + 1U, "the seal raises the level");
    CHECK(refused() && M.dhuk_loads == 0U, "and no key can be derived after it");
    model_reset(); M.incr_ignored = true;
    CHECK(np_rpmb_key_seal() != NP_OK, "a raise that did not take is reported");
    model_reset(); M.no_bsec_clock = true;
    CHECK(np_rpmb_key_seal() != NP_OK, "so is a BSEC without its clock");
    model_reset();
    uint8_t key[32];
    (void)np_rpmb_key_get(key);
    M.key[0] = 0xD0000000U; M.keyvalid = true;            /* the hidden key is loaded... */
    M.no_reset_at = M.resets + 1U;                        /* ...and the seal's reset does not take */
    CHECK(np_rpmb_key_seal() != NP_OK, "a hidden key still in the engine is reported, though the level was raised");
    model_reset(); M.trng_fails = true;
    CHECK(np_rpmb_key_seal() == NP_OK, "a dead random generator does not stop the seal, or the boot with it");
}

/* ── The locked-part check ────────────────────────────────────────────────── */

static struct { uint32_t sr, otpsr, word18, shadow, polls; int reads; bool stuck, late; uint32_t error; } L;

static uint32_t l_rd(uint32_t off)
{
    if (off == NP_BSEC_SR) return L.sr;
    if (off == NP_BSEC_OTPSR) {
        if (L.late) { L.late = false; return L.otpsr; }     /* BUSY has not risen yet */
        if (L.polls > 0U) { if (!L.stuck) L.polls--; return L.otpsr | 1U; }
        return L.otpsr;
    }
    if (off == NP_BSEC_FVR18) { uint32_t v = (L.polls > 0U) ? 0U : L.shadow; if (L.polls == 0U) L.shadow = 0U; L.reads++; return v; }
    return 0U;
}
static void l_wr(uint32_t off, uint32_t v)
{
    if (off == NP_BSEC_OTPCR && v == 18U) { L.shadow = L.word18; L.polls = 4U; L.otpsr |= L.error; }
}
static const np_bsec_io_t L_IO = { l_rd, l_wr };

static void part(uint32_t word18)
{
    memset(&L, 0, sizeof L);
    L.sr = 0x0DUL << 26;
    L.otpsr = 2U;
    L.word18 = word18;
}

/* @verifies REQ-SW02-31#a */
static void test_a_locked_part_needs_the_roms_word(void)
{
    static const uint32_t LOCKED[] = { 0x00FU, 0x1EFU, 0x1FFU, 0x001U, 0x008U, 0x0400000FU };
    bool ok = true;
    for (unsigned i = 0U; i < sizeof LOCKED / sizeof LOCKED[0]; i++) {
        for (uint32_t auth = 0U; auth < 4U; auth++) {
            part(LOCKED[i]);
            ok = ok && np_boot_rom_auth_ok(&L_IO, auth) == (auth == 2U);
        }
    }
    CHECK(ok, "locked, or partly blown: only authStatus 2 goes on");
    ok = true;
    for (uint32_t auth = 0U; auth < 4U; auth++) {
        part(0x040001E0U);          /* other fields set, secure_boot clear */
        ok = ok && np_boot_rom_auth_ok(&L_IO, auth) && L.reads == 2;
    }
    CHECK(ok, "not locked: goes on, after two reloads with one read each");
}

/* @verifies REQ-SW02-31#b */
static void test_a_doubt_counts_as_locked(void)
{
    part(0U); L.stuck = true;              CHECK(np_boot_part_is_locked(&L_IO) && L.reads == 0, "a reload that does not finish");
    part(0x0FU); L.late = true;            CHECK(np_boot_part_is_locked(&L_IO), "a locked part whose BUSY rises late");
    part(0U); L.otpsr = 0U;                CHECK(np_boot_part_is_locked(&L_IO), "a BSEC that has not initialised");
    part(0U); L.sr = 0x16UL << 26;         CHECK(np_boot_part_is_locked(&L_IO), "an open part");
    part(0U); L.sr = 0U;                   CHECK(np_boot_part_is_locked(&L_IO), "a BSEC that reads 0");
    for (unsigned bit = 17U; bit <= 22U; bit = (bit == 17U) ? 18U : bit + 4U) {
        part(0U); L.error = 1UL << bit;    CHECK(np_boot_part_is_locked(&L_IO) && L.reads == 0, "a reload error");
    }
    part(0U);                              CHECK(!np_boot_part_is_locked(&L_IO), "(and without a doubt, not locked)");
}

int np_rpmb_key_regs_tests(void);
int np_rpmb_key_regs_tests(void)
{
    test_a_good_part_gives_one_key();
    test_no_random_numbers_no_key();
    test_the_self_test_stops_a_wrong_engine();
    test_every_hardware_error_refuses();
    test_bsec_is_decoded_not_trusted();
    test_the_seal_on_the_registers();
    test_a_locked_part_needs_the_roms_word();
    test_a_doubt_counts_as_locked();
    return g_fail;
}

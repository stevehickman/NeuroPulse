/*
 * NeurOne Bootloader — the RPMB key's register code and the locked-part check, host tests
 * Requirements: REQ-RPMBK-01 (a), -09 (e), -12 (NP-REG-UPG-001 §7.10); REQ-SW02-31 (NP-SW-001 §5.2.2)
 *
 * Part of np_bootloader_rpmb_key_tests.  Runs the real np_rpmb_key_saes.c,
 * np_rpmb_key_n6.c and Rust derivation on a model of SAES, BSEC and their clocks,
 * and the real rule of np_boot_lifecycle.h on a model of the fuse reload.
 *
 * The model follows what RM0486 Rev 5 says of the registers (pages in the
 * sources).  It holds no AES (CLAUDE.md §22).  It answers FIPS 197's published
 * example only when the key and the plaintext arrive in the documented word order,
 * and mixes the words in some other way for every other input.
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

/* ── The model ────────────────────────────────────────────────────────────── */

static struct {
    uint32_t ahb3, apb4_2, in_reset;
    uint32_t cr, key[4], din[4], dout[4], isr, sr_err;
    unsigned nin, nout, busy;
    bool     keyvalid;
    uint32_t bsec_sr, lockr, hdplsr, nextlr, epochsel;
    bool     rng_on;
    unsigned dhuk_loads, blocks, seals;
    uint8_t  cid[16];
    /* switches */
    bool     trng_fails, no_saes_clock, no_bsec_clock, cid_fails, never_idle, never_done;
    bool     load_invalid, cr_ignored, cr_wrong_keysize, incr_ignored, swapped, rng_dies_at_reset, en_always;
    unsigned valid_late;             /* reads of SR before KEYVALID follows BUSY */
    unsigned resets, no_reset_at;    /* 1-based, 0: never */
    unsigned rng_error_at_block, rw_error_at_block, key_error_at_block;   /* 1-based, 0: never */
} M;

static const uint32_t LEVEL[4] = { 0xB4U, 0x51U, 0x8AU, 0x6FU };

static void model_reset(void)
{
    memset(&M, 0, sizeof M);
    M.bsec_sr = (0x0DUL << 26) | (1UL << 1);
    M.hdplsr = 0xFFFFFF00U | LEVEL[NP_RPMB_KEY_HDPL];     /* reserved bits must be masked */
    M.cr = 0x00000067U;                                   /* something the boot ROM left */
    M.keyvalid = true;
    for (uint8_t i = 0U; i < 16U; i++) M.cid[i] = (uint8_t)(0x10U + i);
}

static void saes_clear(void)
{
    M.cr = 0U; M.isr = 0U; M.sr_err = 0U; M.nin = 0U; M.nout = 0U; M.keyvalid = false;
    memset(M.key, 0, sizeof M.key);
}

static uint32_t swap32(uint32_t v)
{
    return (v << 24) | ((v & 0xFF00U) << 8) | ((v >> 8) & 0xFF00U) | (v >> 24);
}

static void run_block(void)
{
    static const uint32_t K[4] = { 0x0C0D0E0FU, 0x08090A0BU, 0x04050607U, 0x00010203U };   /* KEYR0.. */
    static const uint32_t P[4] = { 0x00112233U, 0x44556677U, 0x8899AABBU, 0xCCDDEEFFU };
    static const uint32_t C[4] = { 0x69C4E0D8U, 0x6A7B0430U, 0xD8CDB780U, 0x70B4C55AU };

    M.blocks++;
    bool fips = memcmp(M.key, K, sizeof K) == 0 && memcmp(M.din, P, sizeof P) == 0;
    uint32_t c = 0x9E3779B9U;
    for (unsigned i = 0U; i < 4U; i++) {
        c = (c ^ M.din[i] ^ M.key[i]) * 0x01000193U + M.key[(i + 1U) % 4U];
        M.dout[i] = fips ? C[i] : c;
        if (M.swapped) M.dout[i] = swap32(M.dout[i]);
    }
    M.nout = 0U;
    if (!M.never_done) M.isr |= 1U;
    if (M.blocks == M.rng_error_at_block) M.isr |= 8U;
    if (M.blocks == M.key_error_at_block) M.isr |= 4U;
    if (M.blocks == M.rw_error_at_block) M.sr_err = 2U;
}

uint32_t np_host_key_rd(np_key_reg_t r)
{
    bool saes = M.ahb3 != 0U, bsec = M.apb4_2 != 0U;
    switch (r) {
    case NP_KEY_REG_AHB3ENR:   return M.ahb3;
    case NP_KEY_REG_APB4ENR2:  return M.apb4_2;
    case NP_KEY_REG_AHB3RSTR:  return M.in_reset;
    case NP_KEY_REG_CR:        return saes ? M.cr : 0U;
    case NP_KEY_REG_SR:
        if (!saes) return 0U;
        if (M.busy > 0U) { if (!M.never_idle) M.busy--; return 8U | (M.keyvalid ? 0x80U : 0U); }
        if (M.valid_late > 0U && M.keyvalid) { M.valid_late--; return M.sr_err; }
        return M.sr_err | (M.keyvalid ? 0x80U : 0U);
    case NP_KEY_REG_ISR:       return saes ? M.isr : 0U;
    case NP_KEY_REG_DOUTR:     return M.dout[M.nout++ % 4U];
    case NP_KEY_REG_BSEC_SR:   return bsec ? M.bsec_sr : 0U;
    case NP_KEY_REG_LOCKR:     return bsec ? M.lockr : 0U;
    case NP_KEY_REG_HDPLSR:    return bsec ? M.hdplsr : 0U;
    case NP_KEY_REG_NEXTLR:    return bsec ? M.nextlr : 0U;
    case NP_KEY_REG_EPOCHSELR: return bsec ? M.epochsel : 0U;
    default:                   return 0U;
    }
}

static unsigned level_now(void)
{
    for (unsigned l = 0U; l < 4U; l++) if ((M.hdplsr & 0xFFU) == LEVEL[l]) return l;
    return 99U;
}

void np_host_key_wr(np_key_reg_t r, uint32_t v)
{
    switch (r) {
    case NP_KEY_REG_AHB3ENSR:  if (!M.no_saes_clock) M.ahb3 |= v; return;
    case NP_KEY_REG_APB4ENSR2: if (!M.no_bsec_clock) M.apb4_2 |= v; return;
    case NP_KEY_REG_AHB3RSTSR:
        if (++M.resets == M.no_reset_at) return;         /* the engine keeps its state */
        M.in_reset |= v; saes_clear(); return;
    case NP_KEY_REG_AHB3RSTCR:
        M.in_reset &= ~v;
        M.busy = 3U;                                    /* the draw from the RNG */
        if (!M.rng_on || M.rng_dies_at_reset) M.isr |= 8U;
        return;
    case NP_KEY_REG_HDPLCR:
        if (v == 0x60B166E7U && !M.incr_ignored) { M.seals++; M.hdplsr = LEVEL[level_now() + 1U]; }
        return;
    default: break;
    }
    if (M.ahb3 == 0U || M.in_reset != 0U || M.busy > 0U) return;   /* ignored */
    switch (r) {
    case NP_KEY_REG_CR:
        if ((v >> 28) == 1U && (M.cr >> 28) != 1U) {               /* the DHUK is selected */
            if (M.cr_ignored) { M.keyvalid = true; return; }
            M.dhuk_loads++;
            M.busy = 5U;
            for (unsigned i = 0U; i < 4U; i++) M.key[i] = 0xD0000000U + 0x01010101U * (level_now() * 7U + i);
            M.keyvalid = !M.load_invalid;
            v |= 1UL << 19;                                        /* KEYPROT, by the hardware */
            if (M.cr_wrong_keysize) v |= 1UL << 18;
        }
        M.cr = (v & 1U) != 0U && !M.keyvalid && !M.en_always ? (v & ~1U) : v;      /* EN needs a valid key */
        return;
    case NP_KEY_REG_KEYR0: case NP_KEY_REG_KEYR1: case NP_KEY_REG_KEYR2: case NP_KEY_REG_KEYR3:
        M.key[r - NP_KEY_REG_KEYR0] = v;
        M.keyvalid = true;
        return;
    case NP_KEY_REG_DINR:
        if ((M.cr & 1U) == 0U) return;
        M.din[M.nin++ % 4U] = v;
        if (M.nin % 4U == 0U) run_block();
        return;
    case NP_KEY_REG_ICR: M.isr &= ~v; return;
    default: return;
    }
}

np_status_t np_trng_start(void)
{
    if (M.trng_fails) return NP_ERR_TRNG;
    M.rng_on = true;
    return NP_OK;
}

np_status_t np_emmc_read_cid(uint8_t cid[16])
{
    memcpy(cid, M.cid, 16U);
    return M.cid_fails ? NP_ERR_EMMC_INIT : NP_OK;
}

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

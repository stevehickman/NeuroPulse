/*
 * NeurOne Bootloader — a model of SAES, BSEC and their clocks, for the host tests of np_rpmb_key_saes.c
 *
 * Shared by the RPMB key's tests and the application key's (np_app_key.h); each includes it in one file.
 *
 * It follows what RM0486 Rev 5 says of the registers (pages in the sources).  It
 * holds no AES (CLAUDE.md §22).  It answers FIPS 197's published example only when
 * the key and the plaintext arrive in the documented word order, and mixes the
 * words in some other way for every other input.
 */
#ifndef NP_KEY_REGS_MODEL_H
#define NP_KEY_REGS_MODEL_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "np_emmc.h"
#include "np_rpmb_key_n6.h"
#include "np_rpmb_key_regs.h"
#include "np_trng.h"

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

#endif /* NP_KEY_REGS_MODEL_H */

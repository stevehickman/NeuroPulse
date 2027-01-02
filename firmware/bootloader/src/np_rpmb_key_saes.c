/*
 * NeurOne Bootloader — the RPMB key source's registers, STM32N657 (OI-PRIV-32, NP-PRIV-ANALYSIS-004; OI-PRIV-117)
 * Requirements: REQ-RPMBK-01, -09, -10, -12 (NP-REG-UPG-001 §7.10)
 *
 * The binding np_rpmb_key_n6.h asks for, np_rpmb_key_get() and
 * np_rpmb_key_seal().  Which key, when, and what is refused is decided in
 * np_rpmb_key_n6.c.  This file moves words, and refuses what the hardware reports
 * as an error.  Pages are ST RM0486 Rev 5.  It has never run on the part.
 *
 * The application links the same binding, built with NP_KEY_APPLICATION, for its
 * own key (np_app_key.h) and not for these two.
 *
 * ── The random number generator (REQ-RPMBK-12) ───────────────────────────────
 * After every SAES reset the engine draws from the RNG by itself (p. 2308).  So
 * np_trng_start() is called before the first reset, and nothing here stops,
 * resets or configures the RNG.  A failed draw sets RNGEIF, and no key comes out.
 * The seal resets SAES too.  There a failed draw does no harm: the reset has
 * already removed the key.
 *
 * ── The self-test ───────────────────────────────────────────────────────────
 * A wrong byte order would pass every other check: it gives a different key, and
 * the same one each time, so a helmet keyed with it could never be corrected.  So
 * a published AES-128 example under a software key has to come out right before
 * the hidden key is used, on every derivation.
 */

#include <stddef.h>

#include "np_app_key.h"
#include "np_emmc.h"
#include "np_rpmb_key.h"
#include "np_rpmb_key_n6.h"
#include "np_rpmb_key_regs.h"
#include "np_trng.h"

/* ── Bits (p. 2345-2350, 2356-2357; BSEC pp. 210-227) ─────────────────────── */
#define CR_EN           (1UL << 0)
#define CR_KEYPROT      (1UL << 19)
#define CR_KEYSEL_DHUK  (1UL << 28)
/* The rest of the usage context is 0 in every field: encryption, ECB, normal key,
 * no key sharing, 128-bit key, no data swapping (np_rpmb_key_n6.h). */
#define CR_CONTEXT      0UL
#define SR_ERRORS       ((1UL << 1) | (1UL << 2))   /* RDERR, WRERR */
#define SR_BUSY         (1UL << 3)
#define SR_KEYVALID     (1UL << 7)
#define ISR_CCF         (1UL << 0)
#define ISR_RWEIF       (1UL << 1)
#define ISR_KEIF        (1UL << 2)
#define ISR_RNGEIF      (1UL << 3)
#define SAES_CLK        (1UL << 4)      /* RCC_AHB3: enable and reset */
#define BSEC_CLK        (1UL << 1)      /* RCC_APB4 word 2 */
#define BSEC_HVALID     (1UL << 1)
#define BSEC_NVSTATE_SHIFT 26
#define BSEC_NVSTATE_CLOSED 0x0DUL
#define BSEC_HKLOCK     (1UL << 2)

/* How many times a flag is read before the engine counts as stuck.  NO DERIVATION
 * (UC-451): a block takes 480 clocks (p. 2343) and no time is given for a key load
 * or a random draw.  Too few refuses a good engine; too many only delays that. */
#define NP_SAES_MAX_POLLS   1000000UL

#ifndef NP_RPMB_KEY_HOST_TEST

#include "np_platform_device.h"

#define NP_CHECK_BITS(ours, st)  _Static_assert((ours) == (st), #ours " is not ST's " #st)
NP_CHECK_BITS(CR_EN, SAES_CR_EN);
NP_CHECK_BITS(CR_KEYPROT, SAES_CR_KEYPROT);
NP_CHECK_BITS(CR_KEYSEL_DHUK, SAES_CR_KEYSEL_0);
NP_CHECK_BITS(SR_ERRORS, SAES_SR_RDERR | SAES_SR_WRERR);
NP_CHECK_BITS(SR_BUSY, SAES_SR_BUSY);
NP_CHECK_BITS(SR_KEYVALID, SAES_SR_KEYVALID);
NP_CHECK_BITS(ISR_CCF, SAES_ISR_CCF);
NP_CHECK_BITS(ISR_CCF, SAES_ICR_CCF);
NP_CHECK_BITS(ISR_RWEIF, SAES_ISR_RWEIF);
NP_CHECK_BITS(ISR_KEIF, SAES_ISR_KEIF);
NP_CHECK_BITS(ISR_RNGEIF, SAES_ISR_RNGEIF);
NP_CHECK_BITS(SAES_CLK, RCC_AHB3ENR_SAESEN);
NP_CHECK_BITS(SAES_CLK, RCC_AHB3ENSR_SAESENS);
NP_CHECK_BITS(SAES_CLK, RCC_AHB3RSTSR_SAESRSTS);
NP_CHECK_BITS(SAES_CLK, RCC_AHB3RSTCR_SAESRSTC);
NP_CHECK_BITS(BSEC_CLK, RCC_APB4ENR2_BSECEN);
NP_CHECK_BITS(BSEC_CLK, RCC_APB4ENSR2_BSECENS);
NP_CHECK_BITS(BSEC_HVALID, BSEC_SR_HVALID);
NP_CHECK_BITS(BSEC_NVSTATE_SHIFT, BSEC_SR_NVSTATE_Pos);
NP_CHECK_BITS(BSEC_HKLOCK, BSEC_LOCKR_HKLOCK);

static volatile uint32_t *reg_addr(np_key_reg_t reg)
{
    switch (reg) {
    case NP_KEY_REG_AHB3ENSR:  return &RCC->AHB3ENSR;
    case NP_KEY_REG_AHB3ENR:   return &RCC->AHB3ENR;
    case NP_KEY_REG_APB4ENSR2: return &RCC->APB4ENSR2;
    case NP_KEY_REG_APB4ENR2:  return &RCC->APB4ENR2;
    case NP_KEY_REG_AHB3RSTSR: return &RCC->AHB3RSTSR;
    case NP_KEY_REG_AHB3RSTCR: return &RCC->AHB3RSTCR;
    case NP_KEY_REG_AHB3RSTR:  return &RCC->AHB3RSTR;
    case NP_KEY_REG_CR:        return &SAES->CR;
    case NP_KEY_REG_SR:        return &SAES->SR;
    case NP_KEY_REG_DINR:      return &SAES->DINR;
    case NP_KEY_REG_DOUTR:     return &SAES->DOUTR;
    case NP_KEY_REG_KEYR0:     return &SAES->KEYR0;
    case NP_KEY_REG_KEYR1:     return &SAES->KEYR1;
    case NP_KEY_REG_KEYR2:     return &SAES->KEYR2;
    case NP_KEY_REG_KEYR3:     return &SAES->KEYR3;
    case NP_KEY_REG_ISR:       return &SAES->ISR;
    case NP_KEY_REG_ICR:       return &SAES->ICR;
    case NP_KEY_REG_BSEC_SR:   return &BSEC->SR;
    case NP_KEY_REG_LOCKR:     return &BSEC->LOCKR;
    case NP_KEY_REG_HDPLSR:    return &BSEC->HDPLSR;
    case NP_KEY_REG_HDPLCR:    return &BSEC->HDPLCR;
    case NP_KEY_REG_NEXTLR:    return &BSEC->NEXTLR;
    default:                   return &BSEC->EPOCHSELR;
    }
}
static uint32_t rd(np_key_reg_t reg)                { return *reg_addr(reg); }
static void     wr(np_key_reg_t reg, uint32_t v)    { *reg_addr(reg) = v; __DSB(); }

#else
static uint32_t rd(np_key_reg_t reg)                { return np_host_key_rd(reg); }
static void     wr(np_key_reg_t reg, uint32_t v)    { np_host_key_wr(reg, v); }
#endif

/* ── SAES ─────────────────────────────────────────────────────────────────── */

/* The last reset finished and its random draw worked.  saes_reset() returns
 * nothing, so the next load reports it. */
static bool s_engine_ok;

static bool wait_idle(void)
{
    for (uint32_t n = 0U; (rd(NP_KEY_REG_SR) & SR_BUSY) != 0U; n++) {
        if (n >= NP_SAES_MAX_POLLS) {
            return false;
        }
    }
    return true;
}

static bool any_error(void)
{
    return (rd(NP_KEY_REG_ISR) & (ISR_RWEIF | ISR_KEIF | ISR_RNGEIF)) != 0U ||
           (rd(NP_KEY_REG_SR) & SR_ERRORS) != 0U;
}

/* A valid key may follow the end of BUSY and not come with it (p. 2315 step 6). */
static bool wait_key_valid(void)
{
    for (uint32_t n = 0U; (rd(NP_KEY_REG_SR) & SR_KEYVALID) == 0U; n++) {
        if (n >= NP_SAES_MAX_POLLS || any_error()) {
            return false;
        }
    }
    return true;
}

/* The clock controller's reset and not SAES's own IPRST: it also recovers the
 * engine from a tamper event, and clears whatever the boot ROM left (pp. 2308,
 * 2341). */
static void saes_reset(void *ctx)
{
    (void)ctx;
    wr(NP_KEY_REG_AHB3RSTSR, SAES_CLK);
    bool held = (rd(NP_KEY_REG_AHB3RSTR) & SAES_CLK) != 0U;
    wr(NP_KEY_REG_AHB3RSTCR, SAES_CLK);
    bool released = (rd(NP_KEY_REG_AHB3RSTR) & SAES_CLK) == 0U;
    bool idle = wait_idle();
    s_engine_ok = held && released && idle && !any_error();
}

/* With the key selected or written: it is valid, and the context is the one asked
 * for, because a write the engine ignored would give another key.  KEYPROT may
 * read as set under a hardware key (p. 2339) and is not part of the context. */
static np_status_t start_engine(uint32_t cr)
{
    if (!wait_idle() || !wait_key_valid() || any_error() ||
        (rd(NP_KEY_REG_CR) & ~CR_KEYPROT) != cr) {
        return NP_ERR_GENERIC;
    }
    wr(NP_KEY_REG_CR, cr | CR_EN);
    return ((rd(NP_KEY_REG_CR) & ~CR_KEYPROT) == (cr | CR_EN)) ? NP_OK : NP_ERR_GENERIC;
}

static np_status_t saes_load_dhuk(void *ctx)
{
    (void)ctx;
    if (!s_engine_ok) {
        return NP_ERR_GENERIC;
    }
    /* The context first and the key selection second: the key is computed for the
     * key size in force when it is selected (pp. 2338-2339). */
    wr(NP_KEY_REG_CR, CR_CONTEXT);
    wr(NP_KEY_REG_CR, CR_CONTEXT | CR_KEYSEL_DHUK);
    return start_engine(CR_CONTEXT | CR_KEYSEL_DHUK);
}

/* Byte 0 of a block is the most significant byte of the first word (p. 2335). */
static uint32_t be32(const uint8_t *b)
{
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | (uint32_t)b[3];
}

static np_status_t saes_block(void *ctx, const uint8_t in[16], uint8_t out[16])
{
    (void)ctx;
    for (uint32_t i = 0U; i < 4U; i++) {
        wr(NP_KEY_REG_DINR, be32(&in[4U * i]));
    }
    for (uint32_t n = 0U; (rd(NP_KEY_REG_ISR) & ISR_CCF) == 0U; n++) {
        if (n >= NP_SAES_MAX_POLLS || any_error()) {
            return NP_ERR_TIMEOUT;
        }
    }
    for (uint32_t i = 0U; i < 4U; i++) {
        uint32_t w = rd(NP_KEY_REG_DOUTR);
        out[4U * i]      = (uint8_t)(w >> 24);
        out[4U * i + 1U] = (uint8_t)(w >> 16);
        out[4U * i + 2U] = (uint8_t)(w >> 8);
        out[4U * i + 3U] = (uint8_t)w;
    }
    wr(NP_KEY_REG_ICR, ISR_CCF);
    return any_error() ? NP_ERR_GENERIC : NP_OK;
}

/* KEIF, and RNGEIF with it: the engine may not be used while either is set. */
static bool saes_key_error(void *ctx)
{
    (void)ctx;
    return (rd(NP_KEY_REG_ISR) & (ISR_KEIF | ISR_RNGEIF)) != 0U;
}

/* FIPS 197 Appendix C.1: key 00 01 .. 0f, plaintext 00 11 .. ff. */
static bool saes_self_test(void)
{
    static const uint8_t PLAIN[16] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
    static const uint8_t WANT[16] = {
        0x69, 0xC4, 0xE0, 0xD8, 0x6A, 0x7B, 0x04, 0x30, 0xD8, 0xCD, 0xB7, 0x80, 0x70, 0xB4, 0xC5, 0x5A };
    uint8_t got[16];

    saes_reset(NULL);
    if (!s_engine_ok) {
        return false;
    }
    wr(NP_KEY_REG_CR, CR_CONTEXT);
    wr(NP_KEY_REG_KEYR0, 0x0C0D0E0FUL);     /* KEYR3 holds the key's first word (p. 2338) */
    wr(NP_KEY_REG_KEYR1, 0x08090A0BUL);
    wr(NP_KEY_REG_KEYR2, 0x04050607UL);
    wr(NP_KEY_REG_KEYR3, 0x00010203UL);
    if (start_engine(CR_CONTEXT) != NP_OK || saes_block(NULL, PLAIN, got) != NP_OK) {
        return false;
    }
    uint8_t diff = 0U;
    for (uint32_t i = 0U; i < 16U; i++) {
        diff |= (uint8_t)(got[i] ^ WANT[i]);
    }
    return diff == 0U;
}

/* ── BSEC ─────────────────────────────────────────────────────────────────── */

static np_status_t bsec_read(void *ctx, np_bsec_status_t *out)
{
    (void)ctx;
    const uint32_t sr = rd(NP_KEY_REG_BSEC_SR);

    out->closed         = (sr >> BSEC_NVSTATE_SHIFT) == BSEC_NVSTATE_CLOSED;
    out->hvalid         = (sr & BSEC_HVALID) != 0U;
    out->hklock         = (rd(NP_KEY_REG_LOCKR) & BSEC_HKLOCK) != 0U;
    out->next_hdpl_incr = rd(NP_KEY_REG_NEXTLR) & 0x3U;
    out->epoch_sel      = rd(NP_KEY_REG_EPOCHSELR) & 0x1U;
    switch (rd(NP_KEY_REG_HDPLSR) & 0xFFU) {    /* Table 13, p. 210 */
    case 0xB4U: out->hdpl = 0U; break;
    case 0x51U: out->hdpl = 1U; break;
    case 0x8AU: out->hdpl = 2U; break;
    case 0x6FU: out->hdpl = 3U; break;
    default:    return NP_ERR_GENERIC;          /* 0 included: the clock is off */
    }
    return NP_OK;
}

static void hdpl_increment(void *ctx)
{
    (void)ctx;
    wr(NP_KEY_REG_HDPLCR, NP_BSEC_HDPLCR_INCR);
}

static np_status_t emmc_cid(void *ctx, uint8_t cid[16])
{
    (void)ctx;
    return np_emmc_read_cid(cid);
}

static const np_rpmb_key_n6_ops_t OPS = {
    .bsec_read = bsec_read,         .hdpl_increment = hdpl_increment,
    .saes_reset = saes_reset,       .saes_load_dhuk = saes_load_dhuk,
    .saes_block = saes_block,       .saes_key_error = saes_key_error,
    .emmc_cid = emmc_cid,           .ctx = NULL,
};

static bool clocks_on(void)
{
    wr(NP_KEY_REG_AHB3ENSR, SAES_CLK);
    wr(NP_KEY_REG_APB4ENSR2, BSEC_CLK);
    return (rd(NP_KEY_REG_AHB3ENR) & SAES_CLK) != 0U &&
           (rd(NP_KEY_REG_APB4ENR2) & BSEC_CLK) != 0U;
}

static np_status_t get(np_status_t (*derive)(const np_rpmb_key_n6_ops_t *, uint8_t *), uint8_t key[32])
{
    if (key == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    for (uint32_t i = 0U; i < 32U; i++) {
        ((volatile uint8_t *)key)[i] = 0U;
    }
    if (np_trng_start() != NP_OK || !clocks_on() || !saes_self_test()) {
        return NP_ERR_ROLLBACK_STORE;
    }
    return derive(&OPS, key);
}

#ifdef NP_KEY_APPLICATION

np_status_t np_app_key_retained(uint8_t key[32])
{
    return get(np_app_key_n6_retained, key);
}

#else

/* ── np_rpmb_key.h ────────────────────────────────────────────────────────── */

np_status_t np_rpmb_key_get(uint8_t key[32])
{
    return get(np_rpmb_key_n6_derive, key);
}

np_status_t np_rpmb_key_seal(void)
{
    if (!clocks_on() || np_rpmb_key_n6_seal(&OPS) != NP_OK) {
        return NP_ERR_GENERIC;
    }
    /* The seal reset SAES.  If that did not take, the hidden key is still loaded,
     * and the application could use it whatever the level says now.  Only this
     * flag counts here: a failed random draw leaves no key behind. */
    return ((rd(NP_KEY_REG_SR) & SR_KEYVALID) == 0U) ? NP_OK : NP_ERR_GENERIC;
}

#endif /* NP_KEY_APPLICATION */

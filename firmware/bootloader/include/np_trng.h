/*
 * NeurOne Bootloader — i.MX RT1062 TRNG: configuration, read and health tests (OI-RESET-04, OI-SW02-03)
 * Document: NP-FW-EMMC-002 §A.3, §B.3 (R-8, R-9); NP-SW-001 REQ-SW02-20
 *
 * One driver for every random byte the main processor draws: the bootloader's
 * RPMB nonce (np_entropy_get(), OI-SW02-03) and the application's three TRNG
 * seams (factory reset, warranty token, UHDR key; the fourth, the research
 * anonymisation Scratch key, went with firmware/anon/, NP-FW-ANON-001 OI-ANON-07).
 * This header holds what can be checked on a host: the register values, the
 * read sequence through an ops table, and the health tests.  np_trng.c binds
 * the ops to the peripheral.
 *
 * ── Configuration (NXP MCUXpresso SDK 2.16.0, drivers/trng/fsl_trng.c) ──────
 *
 * The values are NXP's defaults for this TRNG on parts outside the KW, KV, KL,
 * K32L, MCXN and RW61x families, which includes the i.MX RT1062
 * (TRNG_GetDefaultConfig(), the TRNG_USER_CONFIG_DEFAULT_* block; read
 * 2026-12-03, not vendored).  The RT1062 feature file sets no override
 * (vendored MIMXRT1062_features.h: FSL_FEATURE_TRNG_HAS_NO_TRNG_ACC only).
 * The sequence is TRNG_Init()'s: program mode with errors cleared and
 * registers reset to defaults, the limits written, run mode, then a read of
 * ENT[15] (and the dummy read of ENT[0] the SDK makes as a defect workaround)
 * to start the first generation.  Register offsets and fields are from the
 * vendored MIMXRT1062.h.  The clock gate is CCM_CCGR6 CG6 (fsl_clock.h,
 * kCLOCK_Trng).
 *
 * Sample mode is raw (MCTL.SAMP_MODE = 1): "Use raw data into both Entropy
 * shifter and Statistical Checker" (fsl_trng.h).  So the ENT words are noise
 * source samples, not conditioned output, which is what SP 800-90B §4.3
 * item 6 requires the health tests to run on.
 *
 * ── Health tests ────────────────────────────────────────────────────────────
 *
 * Two layers, and a failure of either refuses output until the next reset.
 *
 *   1. The peripheral's own statistical checks on every 512-bit entropy block
 *      (monobit, runs of 1 to 6+, long run, poker, sparse bit, frequency
 *      count) with NXP's limits.  A failure sets MCTL.ERR.
 *   2. NIST SP 800-90B (January 2018) §4.4.1 Repetition Count Test and §4.4.2
 *      Adaptive Proportion Test, in software, over every bit of every block
 *      read, each bit one binary sample (so W = 1024, §4.4.2).  NP-FW-EMMC-002
 *      §A.3 asks for "health tests per NIST SP 800-90B", and the peripheral's
 *      checks are not those two.  §4.3 item 4: the start-up test runs them
 *      over at least 1024 consecutive samples, here two blocks that are then
 *      discarded.  §4.3 item 2: a source that fails "shall not produce any
 *      outputs"; here the failure is sticky until reset.
 *
 * The cutoffs come from the false-positive probability α and the assessed
 * min-entropy per sample H (§4.4).  α = 2^-20, the value §4.4 uses and the
 * least strict of the 2^-20 to 2^-40 range §4.3 item 3 recommends.  H has not
 * been assessed for this source (OI-RESET-06), so it is PROVISIONAL (UC-250):
 * 1/2 bit per bit.  The RCT cutoff is computed from it here; the APT cutoff
 * needs a binomial tail and is a constant, which the host test recomputes from
 * H and α and checks against §4.4.2 Table 2.
 */
#ifndef NP_TRNG_H
#define NP_TRNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "np_types.h"

/* ── Registers (vendored MIMXRT1062.h, TRNG_Type) ─────────────────────────── */
#define NP_TRNG_MCTL                0x00U
#define NP_TRNG_SCMISC              0x04U
#define NP_TRNG_PKRRNG              0x08U
#define NP_TRNG_PKRMAX              0x0CU
#define NP_TRNG_SDCTL               0x10U
#define NP_TRNG_SBLIM               0x14U
#define NP_TRNG_FRQMIN              0x18U
#define NP_TRNG_FRQMAX              0x1CU
#define NP_TRNG_SCML                0x20U
#define NP_TRNG_SCR1L               0x24U
#define NP_TRNG_SCR2L               0x28U
#define NP_TRNG_SCR3L               0x2CU
#define NP_TRNG_SCR4L               0x30U
#define NP_TRNG_SCR5L               0x34U
#define NP_TRNG_SCR6PL              0x38U
#define NP_TRNG_ENT0                0x40U   /* ENT[0..15], step 4 */
#define NP_TRNG_ENT_WORDS           16U     /* 512 bits per block */

#define NP_TRNG_MCTL_SAMP_MODE_MASK 0x00000003U
#define NP_TRNG_MCTL_SAMP_MODE_RAW  0x00000001U
#define NP_TRNG_MCTL_OSC_DIV_MASK   0x0000000CU   /* 0: no divide */
#define NP_TRNG_MCTL_RST_DEF        0x00000040U
#define NP_TRNG_MCTL_FOR_SCLK       0x00000080U   /* 0: ring oscillator */
#define NP_TRNG_MCTL_ENT_VAL        0x00000400U
#define NP_TRNG_MCTL_ERR            0x00001000U   /* write 1 to clear */
#define NP_TRNG_MCTL_PRGM           0x00010000U

/* Field packing: limit registers hold the maximum in the low half and the
 * range (maximum - minimum) in the high half (fsl_trng.c,
 * trng_SetStatisticalCheckLimit(): "Registers use range instead of minimum"). */
#define NP_TRNG_LIMIT(max, min)     ((uint32_t)(max) | ((uint32_t)((max) - (min)) << 16U))

/* NXP's defaults (fsl_trng.c TRNG_USER_CONFIG_DEFAULT_*, the RT1062 branch). */
#define NP_TRNG_ENTROPY_DELAY       3200U
#define NP_TRNG_SAMPLE_SIZE         512U
#define NP_TRNG_SPARSE_BIT_LIMIT    63U
#define NP_TRNG_RETRY_COUNT         1U
#define NP_TRNG_RUN_MAX_LIMIT       32U
#define NP_TRNG_MONOBIT_MAX         317U
#define NP_TRNG_MONOBIT_MIN         (NP_TRNG_MONOBIT_MAX - 122U)
#define NP_TRNG_RUNBIT1_MAX         107U
#define NP_TRNG_RUNBIT1_MIN         (NP_TRNG_RUNBIT1_MAX - 80U)
#define NP_TRNG_RUNBIT2_MAX         62U
#define NP_TRNG_RUNBIT2_MIN         (NP_TRNG_RUNBIT2_MAX - 55U)
#define NP_TRNG_RUNBIT3_MAX         39U
#define NP_TRNG_RUNBIT3_MIN         (NP_TRNG_RUNBIT3_MAX - 39U)
#define NP_TRNG_RUNBIT4_MAX         26U
#define NP_TRNG_RUNBIT4_MIN         (NP_TRNG_RUNBIT4_MAX - 26U)
#define NP_TRNG_RUNBIT5_MAX         18U
#define NP_TRNG_RUNBIT5_MIN         (NP_TRNG_RUNBIT5_MAX - 18U)
#define NP_TRNG_RUNBIT6PLUS_MAX     17U
#define NP_TRNG_RUNBIT6PLUS_MIN     (NP_TRNG_RUNBIT6PLUS_MAX - 17U)
#define NP_TRNG_POKER_MAX           1600U
#define NP_TRNG_POKER_MIN           (NP_TRNG_POKER_MAX - 570U)
#define NP_TRNG_FREQUENCY_MAX       30000U
#define NP_TRNG_FREQUENCY_MIN       1600U

typedef struct { uint32_t offset; uint32_t value; } np_trng_reg_t;

/* Written in program mode, after MCTL.RST_DEF, in TRNG_Init()'s order. */
static const np_trng_reg_t NP_TRNG_CONFIG[] = {
    { NP_TRNG_SCMISC, (NP_TRNG_RETRY_COUNT << 16U) | NP_TRNG_RUN_MAX_LIMIT },
    { NP_TRNG_SCML,   NP_TRNG_LIMIT(NP_TRNG_MONOBIT_MAX, NP_TRNG_MONOBIT_MIN) },
    { NP_TRNG_SCR1L,  NP_TRNG_LIMIT(NP_TRNG_RUNBIT1_MAX, NP_TRNG_RUNBIT1_MIN) },
    { NP_TRNG_SCR2L,  NP_TRNG_LIMIT(NP_TRNG_RUNBIT2_MAX, NP_TRNG_RUNBIT2_MIN) },
    { NP_TRNG_SCR3L,  NP_TRNG_LIMIT(NP_TRNG_RUNBIT3_MAX, NP_TRNG_RUNBIT3_MIN) },
    { NP_TRNG_SCR4L,  NP_TRNG_LIMIT(NP_TRNG_RUNBIT4_MAX, NP_TRNG_RUNBIT4_MIN) },
    { NP_TRNG_SCR5L,  NP_TRNG_LIMIT(NP_TRNG_RUNBIT5_MAX, NP_TRNG_RUNBIT5_MIN) },
    { NP_TRNG_SCR6PL, NP_TRNG_LIMIT(NP_TRNG_RUNBIT6PLUS_MAX, NP_TRNG_RUNBIT6PLUS_MIN) },
    { NP_TRNG_PKRMAX, NP_TRNG_POKER_MAX },
    { NP_TRNG_PKRRNG, NP_TRNG_POKER_MAX - NP_TRNG_POKER_MIN },
    { NP_TRNG_FRQMAX, NP_TRNG_FREQUENCY_MAX },
    { NP_TRNG_FRQMIN, NP_TRNG_FREQUENCY_MIN },
    { NP_TRNG_SDCTL,  (NP_TRNG_ENTROPY_DELAY << 16U) | NP_TRNG_SAMPLE_SIZE },
    { NP_TRNG_SBLIM,  NP_TRNG_SPARSE_BIT_LIMIT },
};

/* ── SP 800-90B §4.4 cutoffs ──────────────────────────────────────────────── */
/* α = 2^-20: -log2(α) = 20. */
#define NP_TRNG_NEG_LOG2_ALPHA      20U
/* H, min-entropy per bit, as NUM/DEN: PROVISIONAL (UC-250), 1/2, until the
 * SP 800-90B assessment of this source sets it (OI-RESET-06). */
#define NP_TRNG_H_NUM               1U
#define NP_TRNG_H_DEN               2U
/* §4.4.1: C = 1 + ceil(-log2(α) / H). */
#define NP_TRNG_RCT_CUTOFF          (1U + ((NP_TRNG_NEG_LOG2_ALPHA * NP_TRNG_H_DEN) + NP_TRNG_H_NUM - 1U) / NP_TRNG_H_NUM)
/* §4.4.2: binary source, W = 1024; C is the least c with Pr(B >= c) <= α for
 * B ~ Binomial(W, 2^-H): 793 at H = 1/2 (recomputed by the host test, which
 * also reproduces Table 2's 941, 840, 748, 664, 589 for H = 0.2 to 1). */
#define NP_TRNG_APT_WINDOW          1024U
#define NP_TRNG_APT_CUTOFF          793U
/* §4.3 item 4: start-up over at least 1024 consecutive samples, whole blocks. */
#define NP_TRNG_STARTUP_BLOCKS      ((NP_TRNG_APT_WINDOW + (NP_TRNG_ENT_WORDS * 32U) - 1U) / (NP_TRNG_ENT_WORDS * 32U))

_Static_assert(NP_TRNG_RCT_CUTOFF == 41U, "RCT cutoff at H = 1/2, alpha = 2^-20");

/* The continuous tests' state.  It holds two sample bits and three counts,
 * never output. */
typedef struct {
    uint8_t  rct_a;     /* last sample                                  */
    uint32_t rct_b;     /* its run length                               */
    uint8_t  apt_a;     /* the window's first sample                    */
    uint32_t apt_b;     /* its count in the window                      */
    uint32_t apt_i;     /* samples seen in the window, 0 = none yet     */
    bool     seen;      /* a first sample has been taken                */
    bool     started;   /* the start-up test passed                     */
    bool     failed;    /* sticky until reset                           */
} np_trng_health_t;

/* One sample through both tests (§4.4.1 and §4.4.2 as written).  False on a
 * failure, which is then sticky. */
static inline bool np_trng_health_sample(np_trng_health_t *h, uint8_t x)
{
    if (h->failed) {
        return false;
    }
    if (!h->seen) {
        h->seen = true;
        h->rct_a = x; h->rct_b = 1U;
    } else if (x == h->rct_a) {
        h->rct_b++;
        if (h->rct_b >= NP_TRNG_RCT_CUTOFF) {
            h->failed = true;
            return false;
        }
    } else {
        h->rct_a = x; h->rct_b = 1U;
    }
    if (h->apt_i == 0U) {
        h->apt_a = x; h->apt_b = 1U; h->apt_i = 1U;
    } else {
        if (x == h->apt_a) {
            h->apt_b++;
            if (h->apt_b >= NP_TRNG_APT_CUTOFF) {
                h->failed = true;
                return false;
            }
        }
        h->apt_i++;
        if (h->apt_i == NP_TRNG_APT_WINDOW) {
            h->apt_i = 0U;
        }
    }
    return true;
}

/* A 32-bit entropy word, least significant bit first. */
static inline bool np_trng_health_word(np_trng_health_t *h, uint32_t w)
{
    for (uint32_t i = 0U; i < 32U; i++) {
        if (!np_trng_health_sample(h, (uint8_t)((w >> i) & 1U))) {
            return false;
        }
    }
    return true;
}

/* ── The sequence, through an ops table ──────────────────────────────────── */
typedef struct {
    uint32_t (*read)(void *ctx, uint32_t offset);
    void     (*write)(void *ctx, uint32_t offset, uint32_t value);
    void     (*wait_poll)(void *ctx);
    void      *ctx;
} np_trng_ops_t;

/* Program mode, errors cleared, registers to default; NXP's limits; raw
 * sampling from the undivided ring oscillator; run mode; first generation
 * started (TRNG_Init()). */
static inline void np_trng_configure(const np_trng_ops_t *o)
{
    uint32_t m = o->read(o->ctx, NP_TRNG_MCTL);
    o->write(o->ctx, NP_TRNG_MCTL, m | NP_TRNG_MCTL_PRGM | NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_RST_DEF);
    for (size_t i = 0U; i < sizeof(NP_TRNG_CONFIG) / sizeof(NP_TRNG_CONFIG[0]); i++) {
        o->write(o->ctx, NP_TRNG_CONFIG[i].offset, NP_TRNG_CONFIG[i].value);
    }
    m = o->read(o->ctx, NP_TRNG_MCTL) & ~(NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_RST_DEF);
    m &= ~(NP_TRNG_MCTL_SAMP_MODE_MASK | NP_TRNG_MCTL_OSC_DIV_MASK | NP_TRNG_MCTL_FOR_SCLK);
    m |= NP_TRNG_MCTL_SAMP_MODE_RAW;
    o->write(o->ctx, NP_TRNG_MCTL, m);
    o->write(o->ctx, NP_TRNG_MCTL, m & ~NP_TRNG_MCTL_PRGM);
    (void)o->read(o->ctx, NP_TRNG_ENT0 + 4U * (NP_TRNG_ENT_WORDS - 1U));
    (void)o->read(o->ctx, NP_TRNG_ENT0);
}

/* One 512-bit block into w[], every bit through the health tests.  Waits at
 * most max_polls polls for ENT_VAL.  Reading ENT[15] starts the next block;
 * ENT[0] is read again after it, as fsl_trng.c does ("TRNG could not clear
 * ENT_VAL flag automatically").  Any failure is sticky. */
static inline np_status_t np_trng_block(const np_trng_ops_t *o, np_trng_health_t *h,
                                        uint32_t w[NP_TRNG_ENT_WORDS], uint32_t max_polls)
{
    uint32_t polls = 0U;
    uint32_t m;
    for (;;) {
        m = o->read(o->ctx, NP_TRNG_MCTL);
        if ((m & NP_TRNG_MCTL_ERR) != 0U) {
            o->write(o->ctx, NP_TRNG_MCTL, (m & ~NP_TRNG_MCTL_PRGM) | NP_TRNG_MCTL_ERR);
            h->failed = true;
            return NP_ERR_TRNG;
        }
        if ((m & NP_TRNG_MCTL_ENT_VAL) != 0U) {
            break;
        }
        if (polls++ >= max_polls) {
            return NP_ERR_TIMEOUT;
        }
        o->wait_poll(o->ctx);
    }
    for (uint32_t i = 0U; i < NP_TRNG_ENT_WORDS; i++) {
        w[i] = o->read(o->ctx, NP_TRNG_ENT0 + 4U * i);
    }
    (void)o->read(o->ctx, NP_TRNG_ENT0);
    for (uint32_t i = 0U; i < NP_TRNG_ENT_WORDS; i++) {
        if (!np_trng_health_word(h, w[i])) {
            return NP_ERR_TRNG;
        }
    }
    return NP_OK;
}

static inline void np_trng_wipe(volatile uint32_t *w, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        w[i] = 0U;
    }
}

/* §4.3 item 4: the continuous tests over NP_TRNG_STARTUP_BLOCKS blocks, which
 * are discarded.  Refused once the tests have failed. */
static inline np_status_t np_trng_startup(const np_trng_ops_t *o, np_trng_health_t *h, uint32_t max_polls)
{
    uint32_t w[NP_TRNG_ENT_WORDS];
    np_status_t st = NP_OK;
    if (h->failed) {
        return NP_ERR_TRNG;
    }
    for (uint32_t b = 0U; b < NP_TRNG_STARTUP_BLOCKS && st == NP_OK; b++) {
        st = np_trng_block(o, h, w, max_polls);
    }
    np_trng_wipe(w, NP_TRNG_ENT_WORDS);
    if (st == NP_OK) {
        h->started = true;
    }
    return st;
}

/* len bytes into buf, NP_OK only if every block they came from passed both
 * layers of tests.  The unused rest of the last block is discarded and wiped,
 * never kept for the next call.  On failure buf is wiped. */
static inline np_status_t np_trng_read(const np_trng_ops_t *o, np_trng_health_t *h,
                                       uint8_t *buf, size_t len, uint32_t max_polls)
{
    uint32_t w[NP_TRNG_ENT_WORDS];
    size_t done = 0U;
    np_status_t st = NP_OK;
    if (buf == NULL || len == 0U) {
        return NP_ERR_INVALID_ARG;
    }
    if (h->failed || !h->started) {
        return NP_ERR_TRNG;
    }
    while (done < len) {
        st = np_trng_block(o, h, w, max_polls);
        if (st != NP_OK) {
            break;
        }
        for (size_t b = 0U; b < sizeof(w) && done < len; b++) {
            buf[done++] = (uint8_t)(w[b / 4U] >> (8U * (b % 4U)));
        }
    }
    np_trng_wipe(w, NP_TRNG_ENT_WORDS);
    if (st != NP_OK) {
        for (size_t i = 0U; i < len; i++) {
            ((volatile uint8_t *)buf)[i] = 0U;
        }
    }
    return st;
}

/* ── The device driver (np_trng.c) ───────────────────────────────────────── */
/* len bytes from the TRNG.  The first call turns on the clock gate, configures
 * the peripheral and runs the start-up test.  NP_OK only if every block the
 * bytes came from passed both layers of tests; any other return leaves buf
 * wiped and gives nothing. */
np_status_t np_trng_get(uint8_t *buf, size_t len);

/* Start the generator without drawing from it.  For code that uses SAES, which
 * draws random numbers in hardware after every SAES reset: call this first, then
 * reset SAES.  Nothing else may configure, reset or stop the generator
 * (REQ-RPMBK-12). */
np_status_t np_trng_start(void);

#endif /* NP_TRNG_H */

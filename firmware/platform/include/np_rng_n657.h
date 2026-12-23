/*
 * NeurOne SW-02 Platform Layer — the STM32N657 random number generator
 * Document: NP-SW-001 REQ-SW02-20; NP-FW-EMMC-002 §A.3; OI-RESET-06
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Written against a register read and a register write, so the host test runs
 * the same code on a model of the peripheral (np_bootloader_trng_tests.c).
 * np_trng_n657.c passes the real registers and checks every offset and bit
 * below against ST's header at compile time.
 *
 * ── Who tests the noise ─────────────────────────────────────────────────────
 *
 * The peripheral does, not this code.  RNG_DR gives conditioned output and the
 * noise samples cannot be read (RM0486 Rev 5 pp. 2291-2292).  The repetition
 * count and adaptive proportion tests of NIST SP 800-90B must see the samples, so
 * run in software on RNG_DR they would prove nothing, and they are not run.  The
 * peripheral runs both on the noise source, at start-up and all the time, with
 * the thresholds RNG_HTCR sets, plus a self-test of its conditioning at start-up
 * and a check of its clock.  A failure stops the output and sets a bit in RNG_SR.
 *
 * This code adds two checks on the path those tests do not cover, from the
 * conditioning to the CPU:
 *   - a word that reads 0 is refused.  RNG_DR reads 0 when it has nothing to
 *     give, and ST asks for this check (p. 2294);
 *   - a 128-bit block equal to the one before it is refused (FIPS 140-2 §4.9.2,
 *     which "tests for failure to a constant value").  Each call draws one block
 *     only to compare with, so nothing is kept between calls.
 *
 * ── Failure ─────────────────────────────────────────────────────────────────
 *
 * Any failure refuses all output until a reset.  ARDIS = 1 stops the peripheral
 * clearing a seed error by itself, and nothing here clears a flag, so a failure
 * the peripheral flagged in the bootloader is still seen by the application:
 * see np_rng_adopt().
 *
 * A fault inside the generator also raises internal tamper 9 (pp. 196, 3064),
 * shared with SAES, AES and PKA.  It counts only if ITAMP9E is set, and our
 * firmware sets no tamper enable.  Were it set, the bootloader would halt at the
 * next reset while the flag stands: np_warm_store_open() refuses any tamper flag.
 * Flagged or not, the generator stops and no word becomes ready.
 *
 * ── Configuration C ─────────────────────────────────────────────────────────
 *
 * RM0486 Table 398 (p. 2299).  A is the only one that can be NIST-certified, but
 * its values are in ST's AN4230, which has not been read (OI-RESET-06).  B is not
 * for keys.
 *
 * CLKDIV is 1 (divide by 2), where the table prints 0.  The table's own footnote
 * says to sample the noise at 32 MHz or less, and 64 MHz undivided is 64
 * (UC-445).
 *
 * ── Clock ───────────────────────────────────────────────────────────────────
 *
 * Hard-wired to the HSIS oscillator, 64 MHz, the frequency ST validated with
 * (Table 72 p. 452; p. 2298).  There is no selector to set or read back.  The
 * clock check (CED = 0) reports one that falls below the bus clock / 32.
 */

#ifndef NP_RNG_N657_H
#define NP_RNG_N657_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_types.h"

/* ── Registers ───────────────────────────────────────────────────────────── */
typedef enum { NP_RNG_BLOCK_RCC, NP_RNG_BLOCK_RNG } np_rng_block_t;

#define NP_RNG_RCC_RSTR      0x0218U   /* AHB3RSTR                    */
#define NP_RNG_RCC_ENR       0x0258U   /* AHB3ENR                     */
#define NP_RNG_RCC_RSTSR     0x0A18U   /* write 1 to set a RSTR bit   */
#define NP_RNG_RCC_ENSR      0x0A58U   /* write 1 to set an ENR bit   */
#define NP_RNG_RCC_RSTCR     0x1218U   /* write 1 to clear a RSTR bit */
#define NP_RNG_RCC_BIT       (1UL << 0)

#define NP_RNG_CR            0x00U
#define NP_RNG_SR            0x04U
#define NP_RNG_DR            0x08U
#define NP_RNG_NSCR          0x0CU     /* reserved in ST's header; RM0486 p. 2303 */
#define NP_RNG_HTCR          0x10U

#define NP_RNG_CR_RNGEN      (1UL << 2)
#define NP_RNG_CR_IE         (1UL << 3)
#define NP_RNG_CR_CED        (1UL << 5)    /* 0: clock check on */
#define NP_RNG_CR_ARDIS      (1UL << 7)
#define NP_RNG_CR_CONFIG3(x) ((uint32_t)(x) << 8)
#define NP_RNG_CR_NISTC      (1UL << 12)
#define NP_RNG_CR_CONFIG2(x) ((uint32_t)(x) << 13)
#define NP_RNG_CR_CLKDIV(x)  ((uint32_t)(x) << 16)
#define NP_RNG_CR_CONFIG1(x) ((uint32_t)(x) << 20)
#define NP_RNG_CR_CONDRST    (1UL << 30)
#define NP_RNG_CR_LOCK       (1UL << 31)   /* CONFIGLOCK: until the RNG is reset */

#define NP_RNG_SR_DRDY       (1UL << 0)
#define NP_RNG_SR_CECS       (1UL << 1)
#define NP_RNG_SR_SECS       (1UL << 2)
#define NP_RNG_SR_CEIS       (1UL << 5)
#define NP_RNG_SR_SEIS       (1UL << 6)
/* The IS bits stay set after a fault that has passed.  It is refused too. */
#define NP_RNG_SR_ERRORS     (NP_RNG_SR_CECS | NP_RNG_SR_SECS | NP_RNG_SR_CEIS | NP_RNG_SR_SEIS)

/* ── Configuration C ─────────────────────────────────────────────────────── */
#define NP_RNG_CLKDIV        1U            /* PROVISIONAL (UC-445) */
#define NP_RNG_CR_CONFIG     (NP_RNG_CR_ARDIS | NP_RNG_CR_CONFIG3(0xDU) | NP_RNG_CR_CONFIG2(0U) | \
                              NP_RNG_CR_CLKDIV(NP_RNG_CLKDIV) | NP_RNG_CR_CONFIG1(0xFU))
#define NP_RNG_HTCR_VALUE    0xAAC7UL
#define NP_RNG_NSCR_DEFAULT  0x3FFFFUL     /* never written: C asks for the reset value */

/* What CR reads once started.  CONFIG1 is compared over the manual's eight bits
 * (27:20, pp. 2299-2300).  ST's header masks six, but Zephyr's device tree for
 * this part sets bit 27 (0x08F00F00), which needs the wider field. */
#define NP_RNG_CR_RUNNING    (NP_RNG_CR_CONFIG | NP_RNG_CR_RNGEN | NP_RNG_CR_LOCK)
#define NP_RNG_CR_FIELDS     (NP_RNG_CR_RNGEN | NP_RNG_CR_IE | NP_RNG_CR_CED | NP_RNG_CR_ARDIS | \
                              NP_RNG_CR_CONFIG3(0xFU) | NP_RNG_CR_NISTC | NP_RNG_CR_CONFIG2(7U) | \
                              NP_RNG_CR_CLKDIV(0xFU) | NP_RNG_CR_CONFIG1(0xFFU) | \
                              NP_RNG_CR_CONDRST | NP_RNG_CR_LOCK)

#define NP_RNG_BLOCK_WORDS   4U            /* 128 bits per block (p. 2291) */

/* ── How long a wait may last ────────────────────────────────────────────── */
/* ST's driver gives up after 4 ms (RNG_TIMEOUT_VALUE, stm32n6xx_hal_rng.c).  A
 * poll takes at least one CPU cycle, so this many polls last at least that long
 * at the fastest clock.  The first block of configuration C is ready in about
 * 56 us at 48 MHz (p. 2298). */
#define NP_RNG_TIMEOUT_MS    4UL
#define NP_RNG_MAX_CPU_HZ    600000000UL
#define NP_RNG_MAX_POLLS     (NP_RNG_TIMEOUT_MS * (NP_RNG_MAX_CPU_HZ / 1000UL))

/* ── The driver ──────────────────────────────────────────────────────────── */
typedef struct {
    uint32_t (*rd)(void *ctx, np_rng_block_t block, uint32_t offset);
    void     (*wr)(void *ctx, np_rng_block_t block, uint32_t offset, uint32_t value);
    void      *ctx;
    bool       started;
    bool       failed;      /* until a reset */
} np_rng_t;

static inline bool np_rng_wait(np_rng_t *r, np_rng_block_t block, uint32_t offset,
                               uint32_t mask, uint32_t want)
{
    for (uint32_t i = 0U; i < NP_RNG_MAX_POLLS; i++) {
        if ((r->rd(r->ctx, block, offset) & mask) == want) {
            return true;
        }
    }
    return false;
}

static inline bool np_rng_running_as_configured(np_rng_t *r)
{
    return (r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_CR) & NP_RNG_CR_FIELDS) == NP_RNG_CR_RUNNING &&
           r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_HTCR) == NP_RNG_HTCR_VALUE;
}

/* True if the generator already runs, locked, as this code sets it: the
 * bootloader started it.  The application then leaves it alone.  Resetting it
 * would clear an error the peripheral has flagged. */
static inline bool np_rng_adopt(np_rng_t *r)
{
    return (r->rd(r->ctx, NP_RNG_BLOCK_RCC, NP_RNG_RCC_ENR) & NP_RNG_RCC_BIT) != 0U &&
           np_rng_running_as_configured(r) &&
           r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_NSCR) == NP_RNG_NSCR_DEFAULT;
}

/* Reset and configure.  The reset removes whatever the boot ROM left, a lock
 * included, and it is the only way to restart a generator that a fault stopped
 * (p. 2296). */
static inline bool np_rng_configure(np_rng_t *r)
{
    r->wr(r->ctx, NP_RNG_BLOCK_RCC, NP_RNG_RCC_ENSR, NP_RNG_RCC_BIT);
    if (!np_rng_wait(r, NP_RNG_BLOCK_RCC, NP_RNG_RCC_ENR, NP_RNG_RCC_BIT, NP_RNG_RCC_BIT)) {
        return false;
    }
    r->wr(r->ctx, NP_RNG_BLOCK_RCC, NP_RNG_RCC_RSTSR, NP_RNG_RCC_BIT);
    if (!np_rng_wait(r, NP_RNG_BLOCK_RCC, NP_RNG_RCC_RSTR, NP_RNG_RCC_BIT, NP_RNG_RCC_BIT)) {
        return false;
    }
    r->wr(r->ctx, NP_RNG_BLOCK_RCC, NP_RNG_RCC_RSTCR, NP_RNG_RCC_BIT);
    if (!np_rng_wait(r, NP_RNG_BLOCK_RCC, NP_RNG_RCC_RSTR, NP_RNG_RCC_BIT, 0U)) {
        return false;
    }

    /* The configuration bits and HTCR take a write only with CONDRST set, and
     * CLKDIV and CED only while the generator is off (pp. 2300-2304). */
    r->wr(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_CR, NP_RNG_CR_CONFIG | NP_RNG_CR_CONDRST);
    r->wr(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_HTCR, NP_RNG_HTCR_VALUE);
    r->wr(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_CR, NP_RNG_CR_CONFIG | NP_RNG_CR_RNGEN);
    if (!np_rng_wait(r, NP_RNG_BLOCK_RNG, NP_RNG_CR, NP_RNG_CR_CONDRST, 0U)) {
        return false;
    }
    r->wr(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_CR, NP_RNG_CR_RUNNING);
    return np_rng_running_as_configured(r);
}

static inline np_status_t np_rng_start(np_rng_t *r)
{
    if (!r->failed && !r->started) {
        r->started = np_rng_adopt(r) || np_rng_configure(r);
        r->failed = !r->started;
    }
    if (!r->failed &&
        (r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_SR) & NP_RNG_SR_ERRORS) != 0U) {
        r->failed = true;
    }
    return r->failed ? NP_ERR_TRNG : NP_OK;
}

/* One block.  The status is checked before every word and after the last, because
 * an error can come between a status read and a data read (p. 2294). */
static inline bool np_rng_block(np_rng_t *r, uint32_t w[NP_RNG_BLOCK_WORDS])
{
    for (uint32_t i = 0U; i < NP_RNG_BLOCK_WORDS; i++) {
        uint32_t sr = 0U;
        for (uint32_t n = 0U; n < NP_RNG_MAX_POLLS && sr == 0U; n++) {
            sr = r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_SR) & (NP_RNG_SR_ERRORS | NP_RNG_SR_DRDY);
        }
        if (sr != NP_RNG_SR_DRDY) {
            return false;
        }
        w[i] = r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_DR);
        if (w[i] == 0U) {
            return false;
        }
    }
    return (r->rd(r->ctx, NP_RNG_BLOCK_RNG, NP_RNG_SR) & NP_RNG_SR_ERRORS) == 0U;
}

static inline void np_rng_wipe(volatile uint8_t *p, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        p[i] = 0U;
    }
}

static inline np_status_t np_rng_get(np_rng_t *r, uint8_t *buf, size_t len)
{
    if (buf == NULL || len == 0U) {
        return NP_ERR_INVALID_ARG;
    }
    uint32_t w[2][NP_RNG_BLOCK_WORDS];
    uint32_t now = 0U;
    size_t   done = 0U;

    /* The first block is only for comparison and is never given out. */
    bool ok = np_rng_start(r) == NP_OK && np_rng_block(r, w[now]);
    while (ok && done < len) {
        const uint32_t *before = w[now];
        now ^= 1U;
        ok = np_rng_block(r, w[now]);
        if (ok) {
            uint32_t diff = 0U;
            for (uint32_t i = 0U; i < NP_RNG_BLOCK_WORDS; i++) {
                diff |= w[now][i] ^ before[i];
            }
            ok = diff != 0U;
        }
        for (size_t b = 0U; ok && b < sizeof(w[0]) && done < len; b++) {
            buf[done++] = (uint8_t)(w[now][b / 4U] >> (8U * (b % 4U)));
        }
    }
    np_rng_wipe((volatile uint8_t *)w, sizeof(w));
    if (!ok) {
        r->failed = true;
        np_rng_wipe(buf, len);
        return NP_ERR_TRNG;
    }
    return NP_OK;
}

#endif /* NP_RNG_N657_H */

/*
 * NeurOne — the random number driver on a model of the STM32N657's generator
 * Document: NP-SW-001 REQ-SW02-20; NP-FW-EMMC-002 §A.3
 *
 * Runs the device's own code (np_rng_n657.h).  The model records a breach when
 * the driver does something RM0486 forbids: a register access with the clock off,
 * a configuration bit changed without CONDRST or while the generator runs, a
 * write to a locked configuration, or a data read with no word ready.
 *
 * It does not prove the model is the part: both are written from the same pages.
 * It says nothing about the quality of the random numbers (OI-RESET-06).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_rng_n657.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

#define SETTLE   3U     /* polls before a status bit follows */
#define NEVER    0xFFFFFFFFU
#define CONFIG_BITS (NP_RNG_CR_FIELDS & ~(NP_RNG_CR_RNGEN | NP_RNG_CR_IE | NP_RNG_CR_CONDRST | NP_RNG_CR_LOCK))

typedef struct {
    uint32_t enr, rstr;
    uint32_t cr, sr, htcr, nscr;
    uint32_t condrst_polls;
    uint32_t drdy_polls;
    uint64_t x;
    uint32_t words;             /* read from DR since the model was made  */
    uint32_t rcc_resets;
    uint32_t configs;           /* writes with CONDRST set                */
    const char *breach;
    /* faults to inject */
    uint32_t enr_stuck, rstr_stuck_low, rstr_stuck_high, condrst_stuck;
    uint32_t cr_wrong;          /* bits flipped when CR is read back      */
    uint32_t cr_drop;           /* bits a write to CR never sets          */
    uint32_t htcr_wrong;
    uint32_t dead_at;           /* no word is ever ready from this one on */
    uint32_t zero_at;           /* this word reads 0                      */
    uint32_t err_at;            /* these bits are set once word n has been */
    uint32_t err_bits;          /*   reported ready, before it is read    */
    uint32_t stuck_at;          /* from this word on, blocks repeat       */
    uint32_t last[4];
} model_t;

static model_t M;
static np_rng_t R;

static void breach(const char *w) { if (M.breach == NULL) { M.breach = w; printf("breach: %s\n", w); } }

static uint32_t next_word(void)
{
    uint64_t z = (M.x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return (uint32_t)(z ^ (z >> 31)) | 1U;
}

static void rng_reset(void)
{
    M.cr = 0x00800D00U; M.sr = 0U; M.htcr = 0x72ACU; M.nscr = 0x3FFFFU;
    M.drdy_polls = 0U; M.condrst_polls = 0U;
}

static uint32_t m_rd(void *ctx, np_rng_block_t block, uint32_t off)
{
    (void)ctx;
    if (block == NP_RNG_BLOCK_RCC) {
        if (off == NP_RNG_RCC_ENR)  return M.enr_stuck ? 0U : M.enr;
        if (off == NP_RNG_RCC_RSTR) return M.rstr_stuck_low ? 0U : (M.rstr_stuck_high && M.rcc_resets) ? 1U : M.rstr;
        breach("an RCC register the driver has no business reading");
        return 0U;
    }
    if ((M.enr & 1U) == 0U) { breach("RNG read with its clock off"); return 0U; }
    switch (off) {
    case NP_RNG_CR:
        if ((M.cr & NP_RNG_CR_CONDRST) == 0U && M.condrst_polls > 0U) {
            if (!M.condrst_stuck) M.condrst_polls--;
            return M.cr | NP_RNG_CR_CONDRST;
        }
        return M.cr ^ M.cr_wrong;
    case NP_RNG_HTCR: return M.htcr ^ M.htcr_wrong;
    case NP_RNG_NSCR: return M.nscr;
    case NP_RNG_SR:
        if ((M.cr & NP_RNG_CR_RNGEN) != 0U && (M.sr & (NP_RNG_SR_SECS | NP_RNG_SR_CECS)) == 0U &&
            M.words < M.dead_at && (M.sr & NP_RNG_SR_DRDY) == 0U && ++M.drdy_polls >= SETTLE) {
            M.sr |= NP_RNG_SR_DRDY; M.drdy_polls = 0U;
        }
        if (M.words == M.err_at && (M.sr & NP_RNG_SR_DRDY) != 0U) {
            uint32_t seen = M.sr;       /* the status read still looks good */
            M.sr |= M.err_bits;
            M.err_at = NEVER;
            return seen;
        }
        return M.sr;
    case NP_RNG_DR: {
        if ((M.sr & NP_RNG_SR_DRDY) == 0U) breach("RNG_DR read with no word ready");
        uint32_t i = M.words % 4U;
        uint32_t v = (M.words >= M.stuck_at) ? M.last[i] : next_word();
        M.last[i] = v;
        if (M.words == M.zero_at) v = 0U;
        M.words++;
        if (M.words % 4U == 0U) M.sr &= ~NP_RNG_SR_DRDY;
        return v;
    }
    default: breach("unknown RNG register"); return 0U;
    }
}

static void m_wr(void *ctx, np_rng_block_t block, uint32_t off, uint32_t v)
{
    (void)ctx;
    if (block == NP_RNG_BLOCK_RCC) {
        if (v != 1U) breach("an RCC write to another peripheral's bit");
        if (off == NP_RNG_RCC_ENSR) M.enr |= 1U;
        else if (off == NP_RNG_RCC_RSTSR) { M.rstr |= 1U; rng_reset(); }
        else if (off == NP_RNG_RCC_RSTCR) { M.rstr &= ~1U; M.rcc_resets++; }
        else breach("an RCC register the driver has no business writing");
        return;
    }
    if ((M.enr & 1U) == 0U || (M.rstr & 1U) != 0U) { breach("RNG written with its clock off or in reset"); return; }
    if (off == NP_RNG_HTCR) {
        if ((M.cr & NP_RNG_CR_LOCK) != 0U || (M.cr & NP_RNG_CR_CONDRST) == 0U) breach("HTCR written without CONDRST, or locked");
        M.htcr = v;
    } else if (off == NP_RNG_CR) {
        if (((v ^ M.cr) & CONFIG_BITS) != 0U) {
            if ((M.cr & NP_RNG_CR_LOCK) != 0U) breach("a locked configuration written");
            if ((v & NP_RNG_CR_CONDRST) == 0U) breach("configuration bits changed without CONDRST");
            if ((M.cr & NP_RNG_CR_RNGEN) != 0U) breach("configuration changed while the generator runs");
        }
        if ((v & NP_RNG_CR_CONDRST) != 0U) { M.configs++; M.condrst_polls = SETTLE; }
        M.cr = v & ~M.cr_drop;
    } else {
        breach("a write to a register the driver must leave alone");
    }
}

static void image_start(void)   /* a new image: its statics are fresh, the part is not */
{
    memset(&R, 0, sizeof(R));
    R.rd = m_rd; R.wr = m_wr;
}

static void power_on(void)
{
    memset(&M, 0, sizeof(M));
    rng_reset();
    M.x = 0x0123456789ABCDEFULL;
    M.dead_at = M.zero_at = M.err_at = M.stuck_at = NEVER;
    image_start();
}

static void heal(void)          /* the part recovers, with no reset */
{
    M.enr_stuck = M.rstr_stuck_low = M.rstr_stuck_high = M.condrst_stuck = 0U;
    M.cr_wrong = M.cr_drop = M.htcr_wrong = 0U;
    M.dead_at = M.zero_at = M.err_at = M.stuck_at = NEVER;
    M.sr = 0U;
}

static bool all_zero(const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++) if (p[i] != 0U) return false;
    return true;
}

/* A 40-byte draw must fail, wipe, and stay failed after the fault is gone. */
static void expect_latched_failure(const char *what)
{
    uint8_t buf[42];
    char msg[160];
    memset(buf, 0xA5, sizeof(buf));
    np_status_t st = np_rng_get(&R, buf, 40U);
    snprintf(msg, sizeof(msg), "%s: refused, NP_ERR_TRNG", what);
    CHECK(st == NP_ERR_TRNG, msg);
    snprintf(msg, sizeof(msg), "%s: the whole buffer is wiped, and nothing past it", what);
    CHECK(all_zero(buf, 40U) && buf[40] == 0xA5U && buf[41] == 0xA5U, msg);
    CHECK(M.breach == NULL, "no rule of the part broken");

    heal();
    uint32_t words = M.words;
    memset(buf, 0xA5, sizeof(buf));
    CHECK(np_rng_get(&R, buf, 40U) == NP_ERR_TRNG && all_zero(buf, 40U) && M.words == words,
          "and refused for good, without a word drawn");
}

/* ── Configuration ───────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#a */
static void test_configuration_c_is_what_the_part_runs(void)
{
    power_on();
    CHECK(np_rng_start(&R) == NP_OK, "starts from power-on");
    CHECK(M.cr == 0x80F10D84U, "CR: CONFIG1 0x0F, CLKDIV 1, CONFIG2 0, CONFIG3 0xD, NISTC 0, ARDIS 1, clock check on, running, locked");
    CHECK(M.htcr == 0xAAC7U && M.nscr == 0x3FFFFU, "HTCR 0xAAC7, NSCR at its reset value");
    CHECK(64U / (1U << NP_RNG_CLKDIV) <= 32U, "the noise is sampled at 32 MHz or less (Table 398, footnote 3)");
    CHECK(M.breach == NULL, "no rule of the part broken");
    CHECK(M.rcc_resets == 1U && M.configs == 1U, "reset once, configured once");
    uint8_t b[4];
    CHECK(np_rng_get(&R, b, 4U) == NP_OK && np_rng_get(&R, b, 4U) == NP_OK && M.configs == 1U,
          "later calls do not configure again");
}

/* @verifies REQ-SW02-20#a */
static void test_a_locked_foreign_configuration_is_removed(void)
{
    power_on();
    M.enr = 1U;
    M.cr = NP_RNG_CR_RUNNING ^ NP_RNG_CR_CONFIG1(1U);   /* what a boot ROM might leave */
    CHECK(np_rng_start(&R) == NP_OK && M.cr == NP_RNG_CR_RUNNING && M.rcc_resets == 1U && M.breach == NULL,
          "the peripheral is reset first, so an earlier lock does not hold");
    for (uint32_t bit = 26U; bit <= 27U; bit++) {
        power_on();
        M.enr = 1U; M.htcr = NP_RNG_HTCR_VALUE;
        M.cr = NP_RNG_CR_RUNNING | (1UL << bit);
        CHECK(np_rng_start(&R) == NP_OK && M.cr == NP_RNG_CR_RUNNING && M.rcc_resets == 1U,
              "CONFIG1's top two bits, outside ST's mask, are not taken for ours");
    }
    power_on();
    M.enr = 1U; M.cr = NP_RNG_CR_RUNNING; M.htcr = NP_RNG_HTCR_VALUE; M.nscr = 0x3FFFEU;
    CHECK(np_rng_start(&R) == NP_OK && M.rcc_resets == 1U && M.nscr == 0x3FFFFU,
          "one noise oscillator off is not configuration C either");
}

/* @verifies REQ-SW02-20#a */
static void test_a_configuration_that_does_not_read_back_is_refused(void)
{
    static const uint32_t BITS[] = {
        NP_RNG_CR_CED, NP_RNG_CR_ARDIS, NP_RNG_CR_NISTC, NP_RNG_CR_CONFIG3(1U), NP_RNG_CR_CONFIG2(1U),
        NP_RNG_CR_CLKDIV(1U), NP_RNG_CR_CONFIG1(1U), 1UL << 26, 1UL << 27,
        NP_RNG_CR_RNGEN, NP_RNG_CR_LOCK,
    };
    for (size_t i = 0; i < sizeof(BITS) / sizeof(BITS[0]); i++) {
        power_on();
        M.cr_wrong = BITS[i];
        expect_latched_failure("a CR bit that reads back wrong");
    }
    power_on(); M.htcr_wrong = 1U;         expect_latched_failure("HTCR reads back wrong");
    power_on(); M.cr_drop = NP_RNG_CR_LOCK; expect_latched_failure("the lock does not take");
}

/* ── Waits ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#c */
static void test_every_wait_ends(void)
{
    power_on(); M.enr_stuck = 1U;       expect_latched_failure("the clock never comes on");
    power_on(); M.rstr_stuck_low = 1U;  expect_latched_failure("the reset never takes");
    power_on(); M.rstr_stuck_high = 1U; expect_latched_failure("the reset never ends");
    power_on(); M.condrst_stuck = 1U;   expect_latched_failure("CONDRST never clears");
    power_on(); M.dead_at = 0U;         expect_latched_failure("no first word, as after an internal fault");
    power_on(); M.dead_at = 8U;         expect_latched_failure("words stop part way through a call");
    CHECK(NP_RNG_MAX_POLLS == 2400000UL, "4 ms at one cycle a poll and 600 MHz");
}

/* ── Status ──────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#c */
static void test_every_status_combination(void)
{
    static const uint32_t BIT[5] = { NP_RNG_SR_DRDY, NP_RNG_SR_CECS, NP_RNG_SR_SECS, NP_RNG_SR_CEIS, NP_RNG_SR_SEIS };
    for (uint32_t c = 0; c < 32U; c++) {
        uint32_t sr = 0U;
        for (uint32_t b = 0; b < 5U; b++) if ((c >> b) & 1U) sr |= BIT[b];
        power_on();
        CHECK(np_rng_start(&R) == NP_OK, "started");
        M.sr = sr;
        if ((sr & ~NP_RNG_SR_DRDY) == 0U) {
            uint8_t b[40];
            CHECK(np_rng_get(&R, b, sizeof(b)) == NP_OK, "no error bit: output");
        } else {
            uint32_t words = M.words;
            uint8_t b[1];
            CHECK(np_rng_get(&R, b, 1U) == NP_ERR_TRNG && M.words == words, "an error bit: no word is even read");
            M.sr = sr;
            expect_latched_failure("an error bit, with or without a word ready");
        }
    }
}

/* @verifies REQ-SW02-20#c */
static void test_an_error_between_the_status_and_the_data(void)
{
    static const uint32_t ERR[4] = { NP_RNG_SR_CECS, NP_RNG_SR_SECS, NP_RNG_SR_CEIS, NP_RNG_SR_SEIS };
    /* 40 bytes take a comparison block and three blocks: 16 words. */
    for (uint32_t e = 0; e < 4U; e++) {
        for (uint32_t n = 0; n < 16U; n++) {
            power_on();
            M.err_at = n; M.err_bits = ERR[e];
            uint8_t b[40];
            CHECK(np_rng_get(&R, b, sizeof(b)) == NP_ERR_TRNG && all_zero(b, sizeof(b)) && M.words == n + 1U,
                  "an error after the status read: refused, and no further word is read");
            power_on();
            M.err_at = n; M.err_bits = ERR[e];
            expect_latched_failure("an error after the status read");
        }
    }
}

/* ── Data ────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#c */
static void test_a_zero_word_is_refused(void)
{
    for (uint32_t n = 0; n < 16U; n++) {
        power_on(); M.zero_at = n;
        expect_latched_failure("a word that reads 0");
    }
}

/* @verifies REQ-SW02-20#b */
static void test_a_repeated_block_is_refused(void)
{
    for (uint32_t n = 4U; n < 16U; n += 4U) {
        power_on(); M.stuck_at = n;
        expect_latched_failure("a block equal to the one before");
    }
    /* Stuck since before the call: only the comparison block can show it. */
    uint8_t b[16];
    power_on();
    CHECK(np_rng_get(&R, b, 16U) == NP_OK, "healthy call");
    M.stuck_at = M.words;
    CHECK(np_rng_get(&R, b, 16U) == NP_ERR_TRNG && all_zero(b, 16U),
          "a constant output is refused even for a one-block call");
}

/* @verifies REQ-SW02-20#d */
static void test_nothing_is_kept_between_calls(void)
{
    uint8_t got[3][5], want[16];
    power_on();
    model_t before = M;
    for (int c = 0; c < 3; c++) CHECK(np_rng_get(&R, got[c], 5U) == NP_OK, "a 5-byte draw");
    CHECK(M.words == 24U, "each call reads two whole blocks: one to compare, one to use");
    uint64_t x = before.x;
    for (uint32_t c = 0; c < 3U; c++) {
        M.x = x;
        for (uint32_t i = 0; i < 4U; i++) (void)next_word();
        for (uint32_t i = 0; i < 4U; i++) {
            uint32_t w = next_word();
            for (uint32_t b = 0; b < 4U; b++) want[4U * i + b] = (uint8_t)(w >> (8U * b));
        }
        x = M.x;
        CHECK(memcmp(got[c], want, 5U) == 0, "its bytes are the second block's, never an earlier call's rest");
    }
    CHECK(M.breach == NULL, "no rule of the part broken");
}

/* @verifies REQ-SW02-20#d */
static void test_lengths(void)
{
    static const size_t LEN[] = { 1U, 3U, 4U, 15U, 16U, 17U, 32U, 100U };
    for (size_t i = 0; i < sizeof(LEN) / sizeof(LEN[0]); i++) {
        uint8_t b[104];
        power_on();
        memset(b, 0xA5, sizeof(b));
        CHECK(np_rng_get(&R, b, LEN[i]) == NP_OK && b[LEN[i]] == 0xA5U &&
              M.words == 4U * (1U + (uint32_t)((LEN[i] + 15U) / 16U)), "the length asked for, whole blocks, nothing past the end");
    }
    uint8_t b[1];
    power_on();
    CHECK(np_rng_get(&R, NULL, 4U) == NP_ERR_INVALID_ARG && np_rng_get(&R, b, 0U) == NP_ERR_INVALID_ARG && !R.failed,
          "no buffer or no length: refused, and the generator is not blamed");
}

/* ── The bootloader, then the application ────────────────────────────────── */

/* @verifies REQ-SW02-20#c */
static void test_the_application_takes_over_what_the_bootloader_started(void)
{
    uint8_t b[16];
    power_on();
    CHECK(np_rng_get(&R, b, 16U) == NP_OK, "bootloader draws");
    image_start();
    CHECK(np_rng_get(&R, b, 16U) == NP_OK && M.rcc_resets == 1U && M.configs == 1U && M.breach == NULL,
          "the application uses the running generator and does not reset it");

    static const uint32_t LEFT[] = { NP_RNG_SR_SEIS, NP_RNG_SR_CEIS, NP_RNG_SR_SECS | NP_RNG_SR_SEIS };
    for (size_t i = 0; i < sizeof(LEFT) / sizeof(LEFT[0]); i++) {
        power_on();
        CHECK(np_rng_get(&R, b, 16U) == NP_OK, "bootloader draws");
        M.sr = LEFT[i];         /* flagged before or during the hand-over */
        image_start();
        CHECK(np_rng_start(&R) == NP_ERR_TRNG && np_rng_get(&R, b, 16U) == NP_ERR_TRNG && M.rcc_resets == 1U,
              "a fault the peripheral has flagged is not cleared by the change of image");
    }
}

int main(void)
{
    test_configuration_c_is_what_the_part_runs();
    test_a_locked_foreign_configuration_is_removed();
    test_a_configuration_that_does_not_read_back_is_refused();
    test_every_wait_ends();
    test_every_status_combination();
    test_an_error_between_the_status_and_the_data();
    test_a_zero_word_is_refused();
    test_a_repeated_block_is_refused();
    test_nothing_is_kept_between_calls();
    test_lengths();
    test_the_application_takes_over_what_the_bootloader_started();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}

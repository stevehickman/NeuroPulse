/*
 * NeurOne Bootloader — TRNG configuration, read and health tests, host tests (OI-RESET-04, OI-SW02-03)
 * Document: NP-FW-EMMC-002 §A.3, NP-SW-001 REQ-SW02-20
 *
 * np_trng.c drives the i.MX RT1062 TRNG.  What it does with it is in
 * np_trng.h and is checked here against a model of the peripheral: the
 * register values (NXP MCUXpresso SDK 2.16.0 fsl_trng.c defaults), the
 * NIST SP 800-90B §4.4 cutoffs, recomputed from H and alpha, and what happens
 * when a block fails the peripheral's checks or the software tests.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_trng.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

/* ── A model of the peripheral ───────────────────────────────────────────── */
typedef enum { SRC_RANDOM, SRC_ZEROS, SRC_PATTERN } src_t;

typedef struct {
    uint32_t reg[64];           /* by offset / 4 */
    uint32_t ent[NP_TRNG_ENT_WORDS];
    src_t    src;
    uint32_t pattern;           /* SRC_PATTERN: bits repeated, period plen */
    uint32_t plen;
    uint32_t pbit;
    uint64_t x;                 /* SRC_RANDOM state (splitmix64) */
    int      err_next;          /* next block raises MCTL.ERR */
    int      never_valid;
    uint32_t blocks;            /* blocks generated */
    uint32_t reads[256];
    uint32_t nreads;
    uint32_t writes[256][2];
    uint32_t nwrites;
} model_t;

static uint64_t splitmix(uint64_t *x)
{
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static void gen_block(model_t *m)
{
    for (uint32_t i = 0; i < NP_TRNG_ENT_WORDS; i++) {
        uint32_t w = 0;
        if (m->src == SRC_RANDOM) {
            w = (uint32_t)splitmix(&m->x);
        } else if (m->src == SRC_PATTERN) {
            for (uint32_t b = 0; b < 32; b++) {
                w |= ((m->pattern >> m->pbit) & 1U) << b;
                m->pbit = (m->pbit + 1U) % m->plen;
            }
        }
        m->ent[i] = w;
    }
    m->blocks++;
    m->reg[NP_TRNG_MCTL / 4] &= ~NP_TRNG_MCTL_ENT_VAL;
    if (m->err_next) {
        m->reg[NP_TRNG_MCTL / 4] |= NP_TRNG_MCTL_ERR;
        m->err_next = 0;
    } else if (!m->never_valid) {
        m->reg[NP_TRNG_MCTL / 4] |= NP_TRNG_MCTL_ENT_VAL;
    }
}

static uint32_t m_read(void *ctx, uint32_t off)
{
    model_t *m = ctx;
    if (m->nreads < 256) m->reads[m->nreads++] = off;
    if (off >= NP_TRNG_ENT0 && off < NP_TRNG_ENT0 + 4U * NP_TRNG_ENT_WORDS) {
        uint32_t i = (off - NP_TRNG_ENT0) / 4U;
        uint32_t v = m->ent[i];
        if (i == NP_TRNG_ENT_WORDS - 1U && (m->reg[NP_TRNG_MCTL / 4] & NP_TRNG_MCTL_PRGM) == 0U) {
            gen_block(m);       /* reading ENT[15] starts the next block */
        }
        return v;
    }
    return m->reg[off / 4];
}

static void m_write(void *ctx, uint32_t off, uint32_t v)
{
    model_t *m = ctx;
    if (m->nwrites < 256) { m->writes[m->nwrites][0] = off; m->writes[m->nwrites][1] = v; m->nwrites++; }
    if (off == NP_TRNG_MCTL) {
        uint32_t cur = m->reg[0];
        if ((v & NP_TRNG_MCTL_ERR) != 0U) cur &= ~NP_TRNG_MCTL_ERR;       /* w1c */
        cur = (cur & (NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_ENT_VAL)) |
              (v & ~(NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_ENT_VAL | NP_TRNG_MCTL_RST_DEF));
        m->reg[0] = cur;
        return;
    }
    m->reg[off / 4] = v;
}

static void m_wait(void *ctx) { (void)ctx; }

static model_t g_m;
static const np_trng_ops_t OPS = { m_read, m_write, m_wait, &g_m };

static void model_reset(src_t src)
{
    memset(&g_m, 0, sizeof(g_m));
    g_m.src = src;
    g_m.x = 0x0123456789ABCDEFULL;
}

static uint32_t reg_written(uint32_t off)
{
    for (uint32_t i = 0; i < g_m.nwrites; i++) {
        if (g_m.writes[i][0] == off) return g_m.writes[i][1];
    }
    return 0xFFFFFFFFU;
}

/* ── Configuration ───────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#a */
static void test_configuration_is_nxps_defaults(void)
{
    model_reset(SRC_RANDOM);
    np_trng_configure(&OPS);
    CHECK((g_m.writes[0][0] == NP_TRNG_MCTL) &&
          ((g_m.writes[0][1] & (NP_TRNG_MCTL_PRGM | NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_RST_DEF)) ==
           (NP_TRNG_MCTL_PRGM | NP_TRNG_MCTL_ERR | NP_TRNG_MCTL_RST_DEF)),
          "first write: program mode, errors cleared, registers reset to default");
    CHECK(reg_written(NP_TRNG_SCMISC) == ((1U << 16) | 32U), "SCMISC: retry count 1, long run max 32");
    CHECK(reg_written(NP_TRNG_SCML)   == (317U | (122U << 16)), "SCML: monobit max 317, range 122");
    CHECK(reg_written(NP_TRNG_SCR1L)  == (107U | (80U << 16)), "SCR1L: 107, range 80");
    CHECK(reg_written(NP_TRNG_SCR2L)  == (62U | (55U << 16)), "SCR2L: 62, range 55");
    CHECK(reg_written(NP_TRNG_SCR3L)  == (39U | (39U << 16)), "SCR3L: 39, range 39");
    CHECK(reg_written(NP_TRNG_SCR4L)  == (26U | (26U << 16)), "SCR4L: 26, range 26");
    CHECK(reg_written(NP_TRNG_SCR5L)  == (18U | (18U << 16)), "SCR5L: 18, range 18");
    CHECK(reg_written(NP_TRNG_SCR6PL) == (17U | (17U << 16)), "SCR6PL: 17, range 17");
    CHECK(reg_written(NP_TRNG_PKRMAX) == 1600U && reg_written(NP_TRNG_PKRRNG) == 570U, "poker: max 1600, range 570");
    CHECK(reg_written(NP_TRNG_FRQMAX) == 30000U && reg_written(NP_TRNG_FRQMIN) == 1600U, "frequency count 1600 to 30000");
    CHECK(reg_written(NP_TRNG_SDCTL)  == ((3200U << 16) | 512U), "SDCTL: entropy delay 3200, sample size 512");
    CHECK(reg_written(NP_TRNG_SBLIM)  == 63U, "SBLIM: sparse bit limit 63");
    uint32_t mctl = g_m.reg[0];
    CHECK((mctl & NP_TRNG_MCTL_PRGM) == 0U, "ends in run mode");
    CHECK((mctl & NP_TRNG_MCTL_SAMP_MODE_MASK) == NP_TRNG_MCTL_SAMP_MODE_RAW, "raw sampling: the tests see noise samples");
    CHECK((mctl & (NP_TRNG_MCTL_OSC_DIV_MASK | NP_TRNG_MCTL_FOR_SCLK)) == 0U, "ring oscillator, undivided");
    CHECK(g_m.nreads >= 2 && g_m.reads[g_m.nreads - 2] == NP_TRNG_ENT0 + 60U && g_m.reads[g_m.nreads - 1] == NP_TRNG_ENT0,
          "generation started by reading ENT[15], then the ENT[0] dummy read");
}

/* ── SP 800-90B §4.4 cutoffs ─────────────────────────────────────────────── */

/* Least c with Pr(B >= c) <= 2^-20, B ~ Binomial(w, 2^-h), in log space. */
static unsigned apt_cutoff(double h, unsigned w)
{
    double p = pow(2.0, -h), lp = log(p), lq = log1p(-p), alpha = pow(2.0, -20.0), tail = 0.0;
    unsigned c = w + 1;
    for (int k = (int)w; k >= 0; k--) {
        double lt = lgamma(w + 1.0) - lgamma(k + 1.0) - lgamma(w - k + 1.0) + k * lp + (w - k) * lq;
        double t = exp(lt);
        if (tail + t > alpha) break;
        tail += t;
        c = (unsigned)k;
    }
    return c;
}

/* @verifies REQ-SW02-20#b */
static void test_cutoffs_follow_from_h_and_alpha(void)
{
    double h = (double)NP_TRNG_H_NUM / (double)NP_TRNG_H_DEN;
    CHECK(NP_TRNG_RCT_CUTOFF == 1U + (unsigned)ceil(20.0 / h), "RCT cutoff = 1 + ceil(20 / H) (§4.4.1)");
    CHECK(apt_cutoff(h, NP_TRNG_APT_WINDOW) == NP_TRNG_APT_CUTOFF, "APT cutoff recomputed from H and alpha (§4.4.2)");
    CHECK(apt_cutoff(0.2, 1024) == 941 && apt_cutoff(0.4, 1024) == 840 && apt_cutoff(0.6, 1024) == 748 &&
          apt_cutoff(0.8, 1024) == 664 && apt_cutoff(1.0, 1024) == 589,
          "the same computation reproduces §4.4.2 Table 2 (binary, W = 1024)");
    CHECK(NP_TRNG_STARTUP_BLOCKS * NP_TRNG_ENT_WORDS * 32U >= 1024U, "start-up covers at least 1024 samples (§4.3 item 4)");
}

/* ── Read ────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-20#b */
static void test_startup_is_required_and_discarded(void)
{
    np_trng_health_t h = {0};
    uint8_t buf[8];
    model_reset(SRC_RANDOM);
    np_trng_configure(&OPS);
    CHECK(np_trng_read(&OPS, &h, buf, sizeof(buf), 10) == NP_ERR_TRNG, "no output before the start-up test");
    uint32_t before = g_m.blocks;
    CHECK(np_trng_startup(&OPS, &h, 10) == NP_OK, "start-up passes on a good source");
    CHECK(g_m.blocks - before == NP_TRNG_STARTUP_BLOCKS, "start-up draws two blocks");
    uint32_t next0 = g_m.ent[0];
    CHECK(np_trng_read(&OPS, &h, buf, sizeof(buf), 10) == NP_OK, "then output is given");
    uint32_t got0 = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    CHECK(got0 == next0, "the output is the block after the start-up blocks, little-endian");
}

/* @verifies REQ-SW02-20#d */
static void test_no_output_is_kept_between_calls(void)
{
    np_trng_health_t h = {0};
    uint8_t a[4], b[4];
    model_reset(SRC_RANDOM);
    np_trng_configure(&OPS);
    (void)np_trng_startup(&OPS, &h, 10);
    uint32_t before = g_m.blocks;
    (void)np_trng_read(&OPS, &h, a, 4, 10);
    (void)np_trng_read(&OPS, &h, b, 4, 10);
    CHECK(g_m.blocks - before == 2U, "each call takes a fresh block; the rest of the last one is dropped");
    CHECK(memcmp(a, b, 4) != 0, "two calls never return the same bytes from one block");
    uint8_t big[100];
    before = g_m.blocks;
    CHECK(np_trng_read(&OPS, &h, big, sizeof(big), 10) == NP_OK && g_m.blocks - before == 2U,
          "100 bytes take two 64-byte blocks");
}

/* @verifies REQ-SW02-20#c */
static void test_stuck_source_fails_the_repetition_count_test(void)
{
    np_trng_health_t h = {0};
    uint8_t buf[16];
    model_reset(SRC_ZEROS);
    np_trng_configure(&OPS);
    CHECK(np_trng_startup(&OPS, &h, 10) == NP_ERR_TRNG && h.failed && h.rct_b == NP_TRNG_RCT_CUTOFF,
          "a stuck source fails at the RCT cutoff, 41 equal samples");
    model_reset(SRC_RANDOM);
    np_trng_configure(&OPS);
    memset(buf, 0xAA, sizeof(buf));
    CHECK(np_trng_read(&OPS, &h, buf, sizeof(buf), 10) == NP_ERR_TRNG, "after a failure nothing is given, even from a good source");
    CHECK(np_trng_startup(&OPS, &h, 10) == NP_ERR_TRNG, "and the start-up test cannot clear it: sticky until reset");
}

/* @verifies REQ-SW02-20#c */
static void test_biased_source_fails_the_adaptive_proportion_test(void)
{
    np_trng_health_t h = {0};
    /* 11110: four ones in five, so 819 of 1024 against a cutoff of 793, with
     * no run longer than 4, far under the RCT cutoff. */
    model_reset(SRC_PATTERN);
    g_m.pattern = 0x0FU; g_m.plen = 5U;
    np_trng_configure(&OPS);
    CHECK(np_trng_startup(&OPS, &h, 10) == NP_ERR_TRNG && h.failed && h.rct_b < NP_TRNG_RCT_CUTOFF,
          "a 4-in-5 bias fails the APT, not the RCT");
    np_trng_health_t h2 = {0};
    /* 1110: 768 of 1024, under 793: passes. */
    model_reset(SRC_PATTERN);
    g_m.pattern = 0x07U; g_m.plen = 4U;
    np_trng_configure(&OPS);
    CHECK(np_trng_startup(&OPS, &h2, 10) == NP_OK, "a 3-in-4 bias is under the cutoff at H = 1/2");
}

/* @verifies REQ-SW02-20#c */
static void test_hardware_check_failure_is_refused_and_cleared(void)
{
    np_trng_health_t h = {0};
    uint8_t buf[8];
    model_reset(SRC_RANDOM);
    np_trng_configure(&OPS);
    (void)np_trng_startup(&OPS, &h, 10);
    g_m.reg[0] |= NP_TRNG_MCTL_ERR;
    g_m.reg[0] &= ~NP_TRNG_MCTL_ENT_VAL;
    memset(buf, 0x55, sizeof(buf));
    CHECK(np_trng_read(&OPS, &h, buf, sizeof(buf), 10) == NP_ERR_TRNG, "MCTL.ERR: the read fails");
    static const uint8_t ZERO[8] = {0};
    CHECK(memcmp(buf, ZERO, sizeof(buf)) == 0, "the buffer is wiped on failure");
    CHECK((g_m.reg[0] & NP_TRNG_MCTL_ERR) == 0U, "ERR is cleared (write 1 to clear)");
    CHECK(h.failed, "and the failure is sticky");
}

/* @verifies REQ-SW02-20#c */
static void test_no_block_within_the_bound_is_a_timeout(void)
{
    np_trng_health_t h = {0};
    model_reset(SRC_RANDOM);
    g_m.never_valid = 1;
    np_trng_configure(&OPS);
    CHECK(np_trng_startup(&OPS, &h, 5) == NP_ERR_TIMEOUT, "no ENT_VAL within the bound: timeout");
}

int main(void)
{
    test_configuration_is_nxps_defaults();
    test_cutoffs_follow_from_h_and_alpha();
    test_startup_is_required_and_discarded();
    test_no_output_is_kept_between_calls();
    test_stuck_source_fails_the_repetition_count_test();
    test_biased_source_fails_the_adaptive_proportion_test();
    test_hardware_check_failure_is_refused_and_cleared();
    test_no_block_within_the_bound_is_a_timeout();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}

/*
 * NeurOne — eMMC command protocol, host tests (OI-RESET-01)
 * Document: NP-FW-EMMC-002 §B.3; NP-SW-001 REQ-SW02-18
 *
 * np_emmc.c drives USDHC2 and cannot run on a host.  The sequences it runs are
 * in np_emmc_proto.h, and here they are driven against a model of the device's
 * state machine (JEDEC JESD84-B51 Table 60): a command that is not legal in the
 * current state gets no response, as on the bus, so a sequence that skips a
 * state fails here the way it would on silicon.  This checks the protocol, not
 * the controller: USDHC2's registers, clocks and pins are bench work.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_emmc_proto.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

typedef enum { S_IDLE, S_READY, S_IDENT, S_STBY, S_TRAN, S_PRG } st_t;

typedef struct {
    st_t     state;
    uint16_t rca;
    uint32_t ocr_ready;          /* CMD1 answer once ready                     */
    uint32_t busy_cmd1;          /* CMD1 answers busy this many times          */
    uint32_t prg_polls;          /* CMD13 sees prg this many times after a busy command */
    uint32_t prg_left;
    uint32_t pending_error;      /* error bits the next CMD13 reports          */
    uint32_t switch_error_on;    /* CMD6 index that fails with SWITCH_ERROR    */
    uint32_t erase_error;        /* error bits reported after CMD38            */
    uint32_t illegal;            /* commands refused for their state           */
    char     trace[128];
} card_model_t;

static void tr(card_model_t *d, const char *s)
{
    size_t n = strlen(d->trace);
    if (n + strlen(s) + 2U < sizeof d->trace) {
        if (n) { d->trace[n++] = ','; d->trace[n] = '\0'; }
        strcat(d->trace, s);
    }
}

static uint32_t r1(const card_model_t *d, st_t s)
{
    uint32_t code = (s == S_IDLE) ? 0U : (s == S_READY) ? 1U : (s == S_IDENT) ? 2U :
                    (s == S_STBY) ? 3U : (s == S_TRAN) ? 4U : 7U;
    uint32_t w = code << NP_EMMC_R1_STATE_SHIFT;
    if (s == S_TRAN) w |= NP_EMMC_R1_READY_FOR_DATA;
    (void)d;
    return w;
}

static np_status_t m_cmd(void *ctx, uint8_t idx, uint32_t arg, np_emmc_rsp_t rsp, uint32_t resp[4])
{
    card_model_t *d = ctx;
    char b[8];
    snprintf(b, sizeof b, "%u", (unsigned)idx);
    tr(d, b);
    (void)rsp;
    memset(resp, 0, 4 * sizeof resp[0]);
#define ILLEGAL() do { d->illegal++; return NP_ERR_TIMEOUT; } while (0)
    switch (idx) {
    case 0: d->state = S_IDLE; d->rca = 0U; return NP_OK;
    case 1:
        if (d->state != S_IDLE) ILLEGAL();
        if (d->busy_cmd1) { d->busy_cmd1--; resp[0] = d->ocr_ready & ~NP_EMMC_OCR_READY; return NP_OK; }
        resp[0] = d->ocr_ready; d->state = S_READY; return NP_OK;
    case 2:
        if (d->state != S_READY) ILLEGAL();
        resp[0] = 0x15000100U; resp[1] = 0x4E50434FU; resp[2] = 0x524E4500U; resp[3] = 0x12345678U;
        d->state = S_IDENT; return NP_OK;
    case 3:
        if (d->state != S_IDENT || (arg >> 16) == 0U) ILLEGAL();
        resp[0] = r1(d, S_IDENT); d->rca = (uint16_t)(arg >> 16); d->state = S_STBY; return NP_OK;
    case 7:
        if (d->state != S_STBY || (arg >> 16) != d->rca) ILLEGAL();
        resp[0] = r1(d, S_STBY); d->state = S_TRAN; return NP_OK;
    case 13:
        if (d->rca == 0U || (arg >> 16) != d->rca) ILLEGAL();
        if (d->state == S_PRG) {
            if (d->prg_left) { d->prg_left--; resp[0] = r1(d, S_PRG); return NP_OK; }
            d->state = S_TRAN;
        }
        resp[0] = r1(d, d->state) | d->pending_error;
        d->pending_error = 0U;
        return NP_OK;
    case 6:
        if (d->state != S_TRAN) ILLEGAL();
        resp[0] = r1(d, S_TRAN);
        if (((arg >> 16) & 0xFFU) == d->switch_error_on) d->pending_error = NP_EMMC_R1_SWITCH_ERROR;
        d->state = S_PRG; d->prg_left = d->prg_polls; return NP_OK;
    case 35: case 36:
        if (d->state != S_TRAN) ILLEGAL();
        resp[0] = r1(d, S_TRAN); return NP_OK;
    case 38:
        if (d->state != S_TRAN) ILLEGAL();
        resp[0] = r1(d, S_TRAN); d->pending_error = d->erase_error;
        d->state = S_PRG; d->prg_left = d->prg_polls; return NP_OK;
    default: ILLEGAL();
    }
#undef ILLEGAL
}

static uint32_t g_waits;
static void m_wait(void *ctx) { (void)ctx; g_waits++; }

static card_model_t dev_ok(void)
{
    card_model_t d;
    memset(&d, 0, sizeof d);
    d.state = S_IDLE;
    d.ocr_ready = 0xC0FF8080U;   /* §5.3: ready, above 2 GB, sector mode */
    d.busy_cmd1 = 3U;
    d.prg_polls = 2U;
    return d;
}

static np_emmc_bus_ops_t ops_for(card_model_t *d) { np_emmc_bus_ops_t o = { m_cmd, m_wait, d }; return o; }

/* @verifies REQ-SW02-18#a,b */
static void test_identify_reaches_tran_by_the_standard_sequence(void)
{
    card_model_t d = dev_ok();
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t c;
    CHECK(np_emmc_identify(&o, &c) == NP_OK, "identification succeeds on a JESD84 device");
    CHECK(strcmp(d.trace, "0,1,1,1,1,2,3,7,13") == 0,
          "CMD0, CMD1 until not busy, CMD2, CMD3, CMD7, then CMD13 confirms tran");
    CHECK(c.rca == NP_EMMC_RCA && c.rca != 0U && d.rca == NP_EMMC_RCA, "a non-zero RCA is assigned and used");
    CHECK(c.ocr == 0xC0FF8080U && c.cid[3] == 0x12345678U, "the OCR and CID are kept");
    CHECK(d.state == S_TRAN && d.illegal == 0U, "the device ends in tran and no command was refused");
}

/* @verifies REQ-SW02-18#b */
static void test_the_old_sequence_is_refused_by_the_device(void)
{
    /* CMD0, CMD1, CMD6 with no CMD2, CMD3 or CMD7: what np_emmc_init() sent. */
    card_model_t d = dev_ok();
    d.busy_cmd1 = 0U;
    uint32_t r[4];
    (void)m_cmd(&d, 0, 0U, NP_EMMC_RSP_NONE, r);
    (void)m_cmd(&d, 1, NP_EMMC_OCR_ARG, NP_EMMC_RSP_R3, r);
    CHECK(m_cmd(&d, 6, np_emmc_switch_arg(183U, 2U), NP_EMMC_RSP_R1B, r) != NP_OK && d.illegal == 1U,
          "CMD6 in ready is not answered: the old init could never switch the bus width");
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t none = { 0U, 0U, { 0U, 0U, 0U, 0U } };
    CHECK(np_emmc_switch(&o, &none, 183U, 2U, 10U) == NP_ERR_INVALID_ARG,
          "a switch on a card with no RCA is refused before any command");
}

/* @verifies REQ-SW02-18#a */
static void test_identify_refuses_byte_addressing_and_a_device_that_stays_busy(void)
{
    card_model_t d = dev_ok();
    d.ocr_ready = 0x80FF8080U;   /* ready, 2 GB or less: byte addressing */
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t c;
    CHECK(np_emmc_identify(&o, &c) == NP_ERR_EMMC_INIT && strstr(d.trace, "2") == NULL,
          "a byte-addressed device is refused before CMD2: every address here is a sector");

    card_model_t e = dev_ok();
    e.busy_cmd1 = 1000000U;
    o = ops_for(&e);
    g_waits = 0U;
    CHECK(np_emmc_identify(&o, &c) == NP_ERR_TIMEOUT, "a device busy past 1 s is a timeout");
    CHECK(g_waits == np_emmc_sanitize_max_polls(NP_EMMC_INIT_TIMEOUT_MS, NP_EMMC_POLL_MS),
          "the CMD1 wait is the standard's 1 s at the poll interval");
}

/* @verifies REQ-SW02-18#c */
static void test_switch_is_complete_only_when_status_says_so(void)
{
    card_model_t d = dev_ok();
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t c;
    (void)np_emmc_identify(&o, &c);
    d.trace[0] = '\0';
    CHECK(np_emmc_switch(&o, &c, 183U, 2U, 10U) == NP_OK && strcmp(d.trace, "6,13,13,13") == 0,
          "CMD6, then CMD13 through prg until tran");

    d.switch_error_on = 185U;
    CHECK(np_emmc_switch(&o, &c, 185U, 1U, 10U) == NP_ERR_EMMC_WRITE,
          "SWITCH_ERROR in the status after busy fails the switch");

    d.prg_polls = 50U;
    CHECK(np_emmc_switch(&o, &c, 175U, 1U, 10U) == NP_ERR_TIMEOUT,
          "a device still busy at the bound is a timeout, never success");

    uint8_t x[NP_EMMC_EXT_CSD_SIZE];
    memset(x, 0, sizeof x);
    CHECK(np_emmc_cmd6_polls(x) == 255U, "GENERIC_CMD6_TIME not defined: the field's largest value, 2550 ms");
    x[NP_EMMC_EXTCSD_GENERIC_CMD6_TIME] = 5U;
    CHECK(np_emmc_cmd6_polls(x) == 5U, "GENERIC_CMD6_TIME 5: 50 ms, 5 polls");
}

/* @verifies REQ-SW02-18#d */
static void test_erase_is_checked_and_waited(void)
{
    uint8_t x[NP_EMMC_EXT_CSD_SIZE];
    memset(x, 0, sizeof x);
    x[NP_EMMC_EXTCSD_ERASE_GROUP_DEF] = NP_EMMC_ERASE_GROUP_DEF_ENABLE;
    x[NP_EMMC_EXTCSD_HC_ERASE_GRP_SIZE] = 2U;   /* 1 MiB */
    x[NP_EMMC_EXTCSD_ERASE_TIMEOUT_MULT] = 2U;

    card_model_t d = dev_ok();
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t c;
    (void)np_emmc_identify(&o, &c);
    d.trace[0] = '\0';
    CHECK(np_emmc_erase_run(&o, &c, x, NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA) == NP_OK &&
          strcmp(d.trace, "35,36,38,13,13,13") == 0,
          "CMD35, CMD36, CMD38, then CMD13 through prg until tran");

    d.trace[0] = '\0';
    CHECK(np_emmc_erase_run(&o, &c, x, NP_UHDR_LBA_START + 1U, 2048U) == NP_ERR_EMMC_ERASE_UNALIGNED &&
          d.trace[0] == '\0', "an unaligned range is refused before CMD35");

    d.erase_error = (1UL << 15);   /* WP_ERASE_SKIP */
    CHECK(np_emmc_erase_run(&o, &c, x, NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA) == NP_ERR_EMMC_WRITE,
          "WP_ERASE_SKIP after the erase fails it: a partial erase is never reported done");

    CHECK(np_emmc_erase_polls(x, 10U) == 600U, "10 groups x 2 x 300 ms = 6 s, 600 polls (§7.4.45)");
    x[NP_EMMC_EXTCSD_ERASE_TIMEOUT_MULT] = 0U;
    CHECK(np_emmc_erase_polls(x, 1U) == 7650U, "ERASE_TIMEOUT_MULT 0: the field's largest value, 255 x 300 ms");
    CHECK(np_emmc_erase_polls(x, UINT32_MAX) == UINT32_MAX, "a huge erase saturates, never wraps to a short bound");
}

/* A writer for np_emmc_zero_run(): records what it was asked to write and puts
 * the card in prg, as a CMD24 sequence does. */
typedef struct {
    card_model_t *d;
    uint32_t next;          /* the next lba expected: every sector exactly once */
    uint32_t calls;
    uint32_t max_n;
    uint32_t gaps;          /* a call that skipped or repeated a sector */
    uint32_t fail_at;       /* call number that fails, 0 = none */
    uint32_t error_at;      /* call after which CMD13 reports an error bit */
} zw_t;

static np_status_t zw_write(void *ctx, uint32_t lba, uint32_t n)
{
    zw_t *z = ctx;
    z->calls++;
    if (lba != z->next) z->gaps++;
    z->next = lba + n;
    if (n > z->max_n) z->max_n = n;
    if (z->fail_at == z->calls) return NP_ERR_EMMC_WRITE;
    z->d->state = S_PRG; z->d->prg_left = z->d->prg_polls;
    if (z->error_at == z->calls) z->d->pending_error = (1UL << 26); /* WP_VIOLATION, JESD84-B51 Table 68 */
    return NP_OK;
}

static card_model_t dev_tran(void)
{
    card_model_t d = dev_ok();
    d.state = S_TRAN; d.rca = NP_EMMC_RCA;
    return d;
}

/* @verifies REQ-SW02-21#a */
static void test_zero_writes_every_sector_once_and_checks_each_chunk(void)
{
    card_model_t d = dev_tran();
    np_emmc_bus_ops_t o = ops_for(&d);
    np_emmc_card_t c = { NP_EMMC_RCA, 0U, { 0U, 0U, 0U, 0U } };
    zw_t z = { &d, 1000U, 0U, 0U, 0U, 0U, 0U };
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &z, 1000U, 21U, 8U, 10U) == NP_OK, "a 21-sector range in chunks of 8 is zeroed");
    CHECK(z.calls == 3U && z.max_n == 8U && z.gaps == 0U && z.next == 1021U,
          "8 + 8 + 5: every sector written once, none outside the range");
    CHECK(d.state == S_TRAN && d.illegal == 0U, "the card is back in tran after each chunk");
    zw_t w = { &d, NP_SHDR_LBA_START, 0U, 0U, 0U, 0U, 0U };
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &w, NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA, 8U, 10U) == NP_OK &&
          w.next == NP_SHDR_LBA_START + NP_SHDR_SIZE_LBA && w.gaps == 0U,
          "the whole SHDR partition is covered exactly");
}

/* @verifies REQ-SW02-21#b */
static void test_zero_stops_at_the_first_failure(void)
{
    np_emmc_card_t c = { NP_EMMC_RCA, 0U, { 0U, 0U, 0U, 0U } };
    card_model_t d = dev_tran();
    np_emmc_bus_ops_t o = ops_for(&d);
    zw_t z = { &d, 0U, 0U, 0U, 0U, 2U, 0U };
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &z, 0U, 64U, 8U, 10U) == NP_ERR_EMMC_WRITE && z.calls == 2U,
          "a failed write stops the run there and is returned");
    card_model_t e = dev_tran();
    o = ops_for(&e);
    zw_t y = { &e, 0U, 0U, 0U, 0U, 0U, 3U };
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &y, 0U, 64U, 8U, 10U) == NP_ERR_EMMC_WRITE && y.calls == 3U,
          "an error bit in the status after a chunk (WP_VIOLATION) fails the run");
    card_model_t f = dev_tran();
    f.prg_polls = 100U;
    o = ops_for(&f);
    zw_t x = { &f, 0U, 0U, 0U, 0U, 0U, 0U };
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &x, 0U, 64U, 8U, 5U) == NP_ERR_TIMEOUT && x.calls == 1U,
          "a card still programming past the bound is a timeout");
    CHECK(np_emmc_zero_run(&o, &c, zw_write, &x, 0U, 0U, 8U, 5U) == NP_ERR_INVALID_ARG &&
          np_emmc_zero_run(&o, &c, zw_write, &x, UINT32_MAX, 2U, 8U, 5U) == NP_ERR_INVALID_ARG &&
          np_emmc_zero_run(&o, &c, zw_write, &x, 0U, 8U, 0U, 5U) == NP_ERR_INVALID_ARG,
          "an empty range, a range past 2^32 - 1 and a zero chunk are refused");
}

int main(void)
{
    test_identify_reaches_tran_by_the_standard_sequence();
    test_the_old_sequence_is_refused_by_the_device();
    test_identify_refuses_byte_addressing_and_a_device_that_stays_busy();
    test_switch_is_complete_only_when_status_says_so();
    test_erase_is_checked_and_waited();
    test_zero_writes_every_sector_once_and_checks_each_chunk();
    test_zero_stops_at_the_first_failure();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

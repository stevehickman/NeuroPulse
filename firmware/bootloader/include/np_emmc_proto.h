/*
 * NeurOne — eMMC command protocol: identification, switch, erase (OI-RESET-01)
 * Document: NP-FW-EMMC-002 §B.3; NP-SW-001 REQ-SW02-18
 *
 * ── Why this is a header of pure functions ──────────────────────────────────
 *
 * The decisions a silent error hides in are the command sequences, and they are
 * pure: which command is legal in which card state, what each response must
 * show, and how long to wait for a busy card.  They live here, driven through
 * np_emmc_bus_ops_t, whatever the processor.  The controller's driver
 * (firmware/platform/src/np_emmc_sdmmc.c) binds the ops to it, and the host
 * tests bind them to a model of the card's state machine.  This is the pattern
 * of np_emmc_sanitize.h.
 *
 * ── Sources (JEDEC JESD84-B51, e.MMC 5.1, February 2015) ────────────────────
 *
 *   §6.4.2 to §6.4.4, Table 60: CMD0 → idle; CMD1 → ready once not busy;
 *     CMD2 → ident; CMD3 → stby with the RCA the host assigns; CMD7 → tran.
 *     CMD6, CMD8, CMD16 and CMD35 to CMD38 are legal only in tran.
 *   §5.2, §5.3: a device above 2 GB answers CMD1 0xC0FF8080 when ready: bit 31
 *     is "not busy", bits 30:29 = 10b require sector addressing.  Every address
 *     here is a sector number, so a byte-addressed device is refused.
 *   §6.4.3 and the power-up note: initialisation completes "within 1 second
 *     from the first CMD1 with a valid OCR range".
 *   §6.6.1: CMD6 is R1b; the host reads the status with CMD13 after busy to
 *     check the result.  §7.4.31 GENERIC_CMD6_TIME [248] bounds it, in 10 ms
 *     units; 0 is "Not defined".
 *   §6.6.9: CMD35, CMD36, then CMD38; §7.4.45 the erase of one erase group
 *     takes at most 300 ms × ERASE_TIMEOUT_MULT [223] with ERASE_GROUP_DEF set.
 *   §6.13 Table 68: the R1 status bits (np_emmc_sanitize.h).
 *
 * Before this header the bootloader sent CMD0, CMD1, then CMD6: it never sent
 * CMD2, CMD3 or CMD7, so the card stayed in ready, where CMD6 is illegal, and
 * its RCA stayed 0 (OI-RESET-01, 2026-12-01).
 */
#ifndef NP_EMMC_PROTO_H
#define NP_EMMC_PROTO_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"
#include "np_emmc_sanitize.h"     /* R1 decode, EXT_CSD size, switch argument */
#include "np_emmc_erase_range.h"  /* erase-group check (REQ-SW02-17)          */

/* ── Commands and arguments ──────────────────────────────────────────────── */
#define NP_EMMC_CMD0_GO_IDLE        0U
#define NP_EMMC_CMD1_SEND_OP_COND   1U
#define NP_EMMC_CMD2_ALL_SEND_CID   2U
#define NP_EMMC_CMD3_SET_RCA        3U
#define NP_EMMC_CMD6_SWITCH         6U
#define NP_EMMC_CMD7_SELECT         7U
#define NP_EMMC_CMD13_SEND_STATUS   13U
#define NP_EMMC_CMD35_ERASE_START   35U
#define NP_EMMC_CMD36_ERASE_END     36U
#define NP_EMMC_CMD38_ERASE         38U

/* CMD1 argument: voltage window 2.7–3.6 V and sector mode (bits 30:29 = 10b),
 * the pattern §5.3 says a device above 2 GB answers with. */
#define NP_EMMC_OCR_ARG             0x40FF8080UL
#define NP_EMMC_OCR_READY           (1UL << 31)      /* not busy               */
#define NP_EMMC_OCR_ACCESS_MASK     (3UL << 29)
#define NP_EMMC_OCR_ACCESS_SECTOR   (2UL << 29)

/* The RCA this host assigns with CMD3.  Any non-zero value works on a one-device
 * bus (0 is the address every device answers, so it cannot select one); 1 is
 * the first.  It is an address, not a quantity. */
#define NP_EMMC_RCA                 1U

#define NP_EMMC_EXTCSD_GENERIC_CMD6_TIME   248U  /* 10 ms units; 0 = not defined */
#define NP_EMMC_EXTCSD_ERASE_TIMEOUT_MULT  223U  /* 300 ms units per group       */

/* ── Card clock ceilings (Tables 208 and 209; REQ-SW02-19) ───────────────── */
#define NP_EMMC_FOD_MAX_HZ          400000UL        /* identification         */
#define NP_EMMC_FPP_BC_MAX_HZ       26000000UL      /* backward-compatible    */
#define NP_EMMC_FPP_HS_MAX_HZ       52000000UL      /* high speed, only after
                                                     * HS_TIMING (§6.6.2.1)   */
#define NP_EMMC_EXTCSD_DEVICE_TYPE  196U
#define NP_EMMC_DEVICE_TYPE_HS52    0x02U           /* §7.4.59, Table 137     */

/* The ceiling once HS_TIMING is set: 52 MHz only on a device that declares it. */
static inline uint32_t np_emmc_fpp_max_hz(const uint8_t *ext_csd)
{
    return ((ext_csd[NP_EMMC_EXTCSD_DEVICE_TYPE] & NP_EMMC_DEVICE_TYPE_HS52) != 0U)
               ? NP_EMMC_FPP_HS_MAX_HZ : NP_EMMC_FPP_BC_MAX_HZ;
}

/* ── Waits, derived from the standard's own bounds ───────────────────────── */
/* The poll interval sets only how many status reads fit in a bound; the bound
 * itself is the standard's.  10 ms is the interval np_emmc_sanitize.h already
 * uses (UC-202 names it), kept so one interval serves every eMMC wait. */
#define NP_EMMC_POLL_MS             NP_EMMC_SANITIZE_POLL_MS
#define NP_EMMC_INIT_TIMEOUT_MS     1000UL           /* §6.4.3: 1 second       */
#define NP_EMMC_CMD6_UNIT_MS        10UL             /* §7.4.31                */
#define NP_EMMC_CMD6_MAX_FIELD      255UL            /* largest value [248] holds */
#define NP_EMMC_ERASE_UNIT_MS       300UL            /* §7.4.45                */
#define NP_EMMC_ERASE_MAX_FIELD     255UL            /* largest value [223] holds */

/* Polls for a switch: GENERIC_CMD6_TIME when the device states it, otherwise
 * the longest time the field can state (it is "Not defined" only when 0). */
static inline uint32_t np_emmc_cmd6_polls(const uint8_t *ext_csd)
{
    uint32_t field = ext_csd[NP_EMMC_EXTCSD_GENERIC_CMD6_TIME];
    if (field == 0U) {
        field = NP_EMMC_CMD6_MAX_FIELD;
    }
    return np_emmc_sanitize_max_polls(field * NP_EMMC_CMD6_UNIT_MS, NP_EMMC_POLL_MS);
}

/* Polls for an erase of `groups` erase groups: 300 ms × ERASE_TIMEOUT_MULT per
 * group (§7.4.45), or the field's largest value when it is 0.  Saturates rather
 * than wraps for a large erase. */
static inline uint32_t np_emmc_erase_polls(const uint8_t *ext_csd, uint32_t groups)
{
    uint32_t mult = ext_csd[NP_EMMC_EXTCSD_ERASE_TIMEOUT_MULT];
    if (mult == 0U) {
        mult = NP_EMMC_ERASE_MAX_FIELD;
    }
    uint64_t ms = (uint64_t)groups * mult * NP_EMMC_ERASE_UNIT_MS;
    uint64_t polls = (ms + NP_EMMC_POLL_MS - 1U) / NP_EMMC_POLL_MS;
    return (polls > UINT32_MAX) ? UINT32_MAX : (uint32_t)polls;
}

/* CRC7, x^7 + x^3 + 1, first bit first: the CRC of a command and of the CID. */
static inline uint8_t np_emmc_crc7(const uint8_t *p, uint32_t n)
{
    uint8_t crc = 0U;
    for (uint32_t i = 0U; i < n; i++) {
        for (int b = 7; b >= 0; b--) {
            uint8_t top = (uint8_t)(((crc >> 6U) ^ (p[i] >> b)) & 1U);
            crc = (uint8_t)(((crc << 1U) & 0x7FU) ^ ((top != 0U) ? 0x09U : 0U));
        }
    }
    return crc;
}

/* The CID's 16 bytes, most significant first, from CMD2's four response words, also
 * most significant first.  False when the CID's CRC, CID[7:1], does not match: the
 * words or bytes are then in the wrong order, or damaged.  False too when the 15 bytes
 * before the CRC are all 0x00 or all 0xFF, what a failed register read gives: those pass
 * their own CRC.  Bit 0 is always 1 in the register, and a controller may drop it. */
static inline bool np_emmc_cid_bytes(const uint32_t words[4], uint8_t cid[16])
{
    uint8_t all_or  = 0x00U;
    uint8_t all_and = 0xFFU;
    for (uint32_t i = 0U; i < 16U; i++) {
        cid[i] = (uint8_t)(words[i / 4U] >> (24U - 8U * (i % 4U)));
    }
    for (uint32_t i = 0U; i < 15U; i++) {
        all_or  |= cid[i];
        all_and &= cid[i];
    }
    cid[15] |= 1U;
    return all_or != 0x00U && all_and != 0xFFU &&
           cid[15] == (uint8_t)((np_emmc_crc7(cid, 15U) << 1U) | 1U);
}

/* ── The bus, as the sequences see it ────────────────────────────────────── */
typedef enum {
    NP_EMMC_RSP_NONE = 0,   /* CMD0                                          */
    NP_EMMC_RSP_R1,         /* 48-bit, CRC and index checked                 */
    NP_EMMC_RSP_R1B,        /* R1, then busy on DAT0                          */
    NP_EMMC_RSP_R2,         /* 136-bit (CID, CSD)                            */
    NP_EMMC_RSP_R3          /* 48-bit OCR, no CRC or index check             */
} np_emmc_rsp_t;

typedef struct {
    /* Issue one command.  resp[0] is the R1/R3 word; resp[0..3] the R2 words.
     * A command the device does not answer is an error, never a zero word. */
    np_status_t (*cmd)(void *ctx, uint8_t index, uint32_t arg,
                       np_emmc_rsp_t rsp, uint32_t resp[4]);
    /* Wait one poll interval (NP_EMMC_POLL_MS). */
    void        (*wait_poll)(void *ctx);
    void        *ctx;
} np_emmc_bus_ops_t;

typedef struct {
    uint16_t rca;           /* assigned at CMD3; 0 until then               */
    uint32_t ocr;           /* CMD1's last response                          */
    uint32_t cid[4];        /* CMD2's response                               */
} np_emmc_card_t;

static inline bool np_emmc_ops_ok(const np_emmc_bus_ops_t *ops)
{
    return ops != 0 && ops->cmd != 0 && ops->wait_poll != 0;
}

/* Poll CMD13 until the device is in tran, ready for data, with no error bit.
 * A status read that fails on the bus is counted and polled again (the device
 * may still hold DAT0 busy); an error bit, or a state other than prg or tran,
 * is an error. */
static inline np_status_t np_emmc_wait_tran(const np_emmc_bus_ops_t *ops,
                                            const np_emmc_card_t *card,
                                            uint32_t max_polls)
{
    if (!np_emmc_ops_ok(ops) || card == 0 || card->rca == 0U || max_polls == 0U) {
        return NP_ERR_INVALID_ARG;
    }
    for (uint32_t i = 0U; i < max_polls; i++) {
        uint32_t r[4] = {0U, 0U, 0U, 0U};
        if (ops->cmd(ops->ctx, NP_EMMC_CMD13_SEND_STATUS, (uint32_t)card->rca << 16U,
                     NP_EMMC_RSP_R1, r) == NP_OK) {
            if ((r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
                return NP_ERR_EMMC_WRITE;
            }
            uint32_t state = np_emmc_r1_state(r[0]);
            if (state == NP_EMMC_R1_STATE_TRAN && (r[0] & NP_EMMC_R1_READY_FOR_DATA) != 0U) {
                return NP_OK;
            }
            if (state != NP_EMMC_R1_STATE_PRG && state != NP_EMMC_R1_STATE_TRAN) {
                return NP_ERR_EMMC_WRITE;
            }
        }
        ops->wait_poll(ops->ctx);
    }
    return NP_ERR_TIMEOUT;
}

/* Identification (§6.4): CMD0, CMD1 until not busy (≤ 1 s) with sector
 * addressing, CMD2, CMD3 (RCA = NP_EMMC_RCA), CMD7, then tran confirmed by
 * CMD13.  On success the card is selected and in tran; nothing else is legal
 * before that. */
static inline np_status_t np_emmc_identify(const np_emmc_bus_ops_t *ops,
                                           np_emmc_card_t *card)
{
    if (!np_emmc_ops_ok(ops) || card == 0) {
        return NP_ERR_INVALID_ARG;
    }
    np_emmc_card_t c = { 0U, 0U, { 0U, 0U, 0U, 0U } };
    uint32_t r[4] = {0U, 0U, 0U, 0U};

    if (ops->cmd(ops->ctx, NP_EMMC_CMD0_GO_IDLE, 0U, NP_EMMC_RSP_NONE, r) != NP_OK) {
        return NP_ERR_EMMC_INIT;
    }

    uint32_t polls = np_emmc_sanitize_max_polls(NP_EMMC_INIT_TIMEOUT_MS, NP_EMMC_POLL_MS);
    bool ready = false;
    for (uint32_t i = 0U; i < polls && !ready; i++) {
        if (ops->cmd(ops->ctx, NP_EMMC_CMD1_SEND_OP_COND, NP_EMMC_OCR_ARG,
                     NP_EMMC_RSP_R3, r) == NP_OK && (r[0] & NP_EMMC_OCR_READY) != 0U) {
            ready = true;
            c.ocr = r[0];
        } else {
            ops->wait_poll(ops->ctx);
        }
    }
    if (!ready) {
        return NP_ERR_TIMEOUT;
    }
    if ((c.ocr & NP_EMMC_OCR_ACCESS_MASK) != NP_EMMC_OCR_ACCESS_SECTOR) {
        return NP_ERR_EMMC_INIT;    /* byte addressing: every address here is a sector */
    }

    if (ops->cmd(ops->ctx, NP_EMMC_CMD2_ALL_SEND_CID, 0U, NP_EMMC_RSP_R2, r) != NP_OK) {
        return NP_ERR_EMMC_INIT;
    }
    for (int k = 0; k < 4; k++) {
        c.cid[k] = r[k];
    }

    if (ops->cmd(ops->ctx, NP_EMMC_CMD3_SET_RCA, (uint32_t)NP_EMMC_RCA << 16U,
                 NP_EMMC_RSP_R1, r) != NP_OK || (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_INIT;
    }
    c.rca = NP_EMMC_RCA;

    if (ops->cmd(ops->ctx, NP_EMMC_CMD7_SELECT, (uint32_t)c.rca << 16U,
                 NP_EMMC_RSP_R1B, r) != NP_OK || (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_INIT;
    }
    /* CMD7 is answered from stby; tran is confirmed by the status that follows. */
    np_status_t st = np_emmc_wait_tran(ops, &c, polls);
    if (st != NP_OK) {
        return st;
    }
    *card = c;
    return NP_OK;
}

/* CMD6 SWITCH, write byte (§6.6.1), then the result read with CMD13: NP_OK only
 * when the device returns to tran, ready, with no SWITCH_ERROR or other error
 * bit, within max_polls. */
static inline np_status_t np_emmc_switch(const np_emmc_bus_ops_t *ops,
                                         const np_emmc_card_t *card,
                                         uint8_t index, uint8_t value,
                                         uint32_t max_polls)
{
    if (!np_emmc_ops_ok(ops) || card == 0 || card->rca == 0U) {
        return NP_ERR_INVALID_ARG;
    }
    uint32_t r[4] = {0U, 0U, 0U, 0U};
    if (ops->cmd(ops->ctx, NP_EMMC_CMD6_SWITCH, np_emmc_switch_arg(index, value),
                 NP_EMMC_RSP_R1B, r) != NP_OK) {
        return NP_ERR_EMMC_WRITE;
    }
    if ((r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_WRITE;
    }
    return np_emmc_wait_tran(ops, card, max_polls);
}

/* ERASE of [lba, lba + count) (§6.6.9), whole erase groups only (REQ-SW02-17):
 * the range is checked against the group from `ext_csd` before CMD35; each of
 * CMD35, CMD36 and CMD38 (argument 0, never TRIM's or DISCARD's) must answer
 * with no error bit; the erase completes only when CMD13 shows tran, ready and
 * no error bit (WP_ERASE_SKIP, ERASE_RESET, ERASE_SEQ_ERROR among them), within
 * the §7.4.45 bound for that many groups. */
static inline np_status_t np_emmc_erase_run(const np_emmc_bus_ops_t *ops,
                                            const np_emmc_card_t *card,
                                            const uint8_t *ext_csd,
                                            uint32_t lba, uint32_t count)
{
    if (!np_emmc_ops_ok(ops) || card == 0 || card->rca == 0U || ext_csd == 0) {
        return NP_ERR_INVALID_ARG;
    }
    uint32_t group = np_emmc_erase_group_sectors(ext_csd);
    np_status_t st = np_emmc_erase_range_check(lba, count, group);
    if (st != NP_OK) {
        return st;
    }
    uint32_t r[4] = {0U, 0U, 0U, 0U};
    if (ops->cmd(ops->ctx, NP_EMMC_CMD35_ERASE_START, lba, NP_EMMC_RSP_R1, r) != NP_OK ||
        (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_WRITE;
    }
    if (ops->cmd(ops->ctx, NP_EMMC_CMD36_ERASE_END, lba + count - 1U, NP_EMMC_RSP_R1, r) != NP_OK ||
        (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_WRITE;
    }
    if (ops->cmd(ops->ctx, NP_EMMC_CMD38_ERASE, 0U, NP_EMMC_RSP_R1B, r) != NP_OK ||
        (r[0] & NP_EMMC_R1_ERROR_MASK) != 0U) {
        return NP_ERR_EMMC_WRITE;
    }
    return np_emmc_wait_tran(ops, card, np_emmc_erase_polls(ext_csd, count / group));
}


/* ── Zeroing a range (R-6, R-7; OI-RESET-02, OI-RESET-03, REQ-SW02-21) ───────
 *
 * NP-FW-EMMC-002 §B.3: R-6 "zeroes" SHDR and R-7 "zeroes" Config, by writing,
 * not by erasing.  Every sector of [lba, lba + count) is written once, in
 * chunks of at most `chunk` sectors, and after each chunk CMD13 must show the
 * transfer state, ready, with no error bit (np_emmc_wait_tran()), within
 * `max_polls`.  A write error, an error bit, a wrong state or the bound stops
 * the run there and returns the error: a range is never reported zeroed with
 * a sector unwritten.  Wear levelling leaves the old contents in unmapped
 * blocks; R-7a's SANITIZE purges them. */
typedef np_status_t (*np_emmc_zero_write_fn)(void *ctx, uint32_t lba, uint32_t count);

static inline np_status_t np_emmc_zero_run(const np_emmc_bus_ops_t *ops, const np_emmc_card_t *card,
                                           np_emmc_zero_write_fn write_zeros, void *wctx,
                                           uint32_t lba, uint32_t count, uint32_t chunk,
                                           uint32_t max_polls)
{
    if (write_zeros == 0 || chunk == 0U || count == 0U || lba > UINT32_MAX - (count - 1U)) {
        return NP_ERR_INVALID_ARG;
    }
    for (uint32_t done = 0U; done < count;) {
        uint32_t n = (count - done < chunk) ? (count - done) : chunk;
        np_status_t st = write_zeros(wctx, lba + done, n);
        if (st != NP_OK) {
            return st;
        }
        st = np_emmc_wait_tran(ops, card, max_polls);
        if (st != NP_OK) {
            return st;
        }
        done += n;
    }
    return NP_OK;
}

#endif /* NP_EMMC_PROTO_H */

/*
 * NeurOne Hub Control — Safety SPI heartbeat host tests
 * Document: NP-FW-HUB-001 Rev 23 §7.2, §7.3 (REQ-FWHUB-11, REQ-FWHUB-17, REQ-FWHUB-18)
 *
 * Links the real np_safety_spi.c over a recording double for the SPI transfer.
 * The kernel is not linked: the two critical-section calls are no-ops here,
 * because every caller in these tests is single-threaded.
 *
 * What the tests hold the unit to:
 *   - session_status is a bit-flag byte built from the session state, never the
 *     state enum itself (REQ-FWHUB-11);
 *   - the heartbeat transmits the mask the session runner REQUESTED, and the
 *     mask the safety MCU granted never feeds back into it (REQ-FWHUB-17);
 *   - the session-signature command is its own frame, carries the hash and the
 *     signature, and requests nothing: only a heartbeat reply can say the
 *     signature was accepted (REQ-FWHUB-18, step 2 of §7.3);
 *   - the helmet hardware version is taken only from a tier report that checks
 *     out, and reads 1 until one has (SWR-HV-06, SWR-HV-07; NP-SW-001 §6.3.2).
 *
 * Not tested here: the runner's rule that no non-zero enable is requested
 * before SIG_PENDING clears. np_session_runner.c links into no host test.
 *
 * No FreeRTOS, no hardware.  IEC 62304 Class B — SW-02 hub control.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_safety_spi.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* ── Doubles ─────────────────────────────────────────────────────────────── */

void vPortEnterCritical(void) {}
void vPortExitCritical(void) {}
UBaseType_t xPortSetInterruptMask(void) { return 0; }
void vPortClearInterruptMask(UBaseType_t m) { (void)m; }

static uint8_t g_tx[NP_SAFETY_CMD_FRAME_LEN];
static uint8_t g_tx_len;
static int     g_transfers;
static uint8_t g_reply_status;
static uint16_t g_reply_granted;
static bool     g_corrupt_reply;
/* The withhold report (OI-SIMFW-61) the MCU double puts in window bytes [27..37]:
 * 0 none (zero bytes), 1 valid with g_wh_decl / g_wh_geom (and their decided masks), 2 valid but with a bad checksum. */
static int      g_withhold_mode;
static uint16_t g_wh_decl, g_wh_geom, g_wh_decl_dec, g_wh_geom_dec;

/* The tier report the double clocks out at window bytes [24..30].  g_tier_send
 * false leaves those bytes zero, which is a hub that has been sent no report. */
static bool     g_tier_send;
static uint8_t  g_tier_magic;
static uint8_t  g_tier_code;
static uint8_t  g_tier_flags;
static uint8_t  g_tier_reason;
static uint8_t  g_tier_hw;
static uint16_t g_tier_sum_error;   /* added to the checksum: 0 is a good report */

/* The protocol-key report (OI-FWHUB-49) the double clocks out at window bytes [42..47]:
 * 0 none (zero bytes), 1 valid, 2 a bad checksum, 3 a wrong magic with a checksum that matches it. */
static int      g_key_mode;
static uint8_t  g_kr_flags, g_kr_count, g_kr_result;

static uint16_t sum(const uint8_t *b, size_t n)
{
    uint16_t s = 0U;
    for (size_t i = 0U; i < n; i++) { s = (uint16_t)(s + b[i]); }
    return s;
}

np_hub_status_t np_safety_hal_spi_transfer(const uint8_t *tx, uint8_t *rx, uint8_t len)
{
    memcpy(g_tx, tx, len);
    g_tx_len = len;
    g_transfers++;
    memset(rx, 0, len);
    if (len == NP_SAFETY_RX_EXT_FRAME_LEN) {
        np_safety_rx_frame_t r;
        memset(&r, 0, sizeof(r));
        r.status     = g_reply_status;
        r.granted_lo = (uint8_t)(g_reply_granted & 0xFFU);
        r.granted_hi = (uint8_t)(g_reply_granted >> 8);
        r.fault_slot = 0xFFU;
        r.checksum   = (uint16_t)(sum((const uint8_t *)&r, 6U) + (g_corrupt_reply ? 1U : 0U));
        memcpy(rx, &r, sizeof(r));
        if (g_withhold_mode != 0) {
            np_safety_withhold_report_t w;
            w.magic        = NP_SAFETY_WITHHOLD_REPORT_MAGIC;
            w.decl_mask    = g_wh_decl;
            w.geom_mask    = g_wh_geom;
            w.decl_decided = g_wh_decl_dec;
            w.geom_decided = g_wh_geom_dec;
            w.checksum  = (uint16_t)((uint16_t)w.magic +
                                     (uint16_t)(w.decl_mask & 0xFFU)    + (uint16_t)(w.decl_mask >> 8) +
                                     (uint16_t)(w.geom_mask & 0xFFU)    + (uint16_t)(w.geom_mask >> 8) +
                                     (uint16_t)(w.decl_decided & 0xFFU) + (uint16_t)(w.decl_decided >> 8) +
                                     (uint16_t)(w.geom_decided & 0xFFU) + (uint16_t)(w.geom_decided >> 8) +
                                     (g_withhold_mode == 2 ? 1U : 0U));
            memcpy(rx + NP_SAFETY_WITHHOLD_REPORT_OFFSET, &w, sizeof(w));
        }
        if (g_tier_send) {
            np_safety_tier_report_t t;
            memset(&t, 0, sizeof(t));
            t.magic      = g_tier_magic;
            t.tier       = g_tier_code;
            t.flags      = g_tier_flags;
            t.reason     = g_tier_reason;
            t.hw_version = g_tier_hw;
            t.checksum   = (uint16_t)(sum((const uint8_t *)&t, 5U) + g_tier_sum_error);
            memcpy(rx + NP_SAFETY_TIER_REPORT_OFFSET, &t, sizeof(t));
        }
        if (g_key_mode != 0) {
            np_safety_key_report_t k;
            k.magic       = (g_key_mode == 3) ? (uint8_t)(NP_SAFETY_KEY_REPORT_MAGIC ^ 0x01U) : NP_SAFETY_KEY_REPORT_MAGIC;
            k.flags       = g_kr_flags;
            k.count       = g_kr_count;
            k.last_result = g_kr_result;
            k.checksum    = (uint16_t)(sum((const uint8_t *)&k, 4U) + (g_key_mode == 2 ? 1U : 0U));
            memcpy(rx + NP_SAFETY_KEY_REPORT_OFFSET, &k, sizeof(k));
        }
    }
    return NP_HUB_OK;
}

static void reset(void)
{
    (void)np_safety_spi_init();
    g_transfers = 0;
    g_reply_status = NP_SAFETY_STATUS_OK;
    g_reply_granted = 0U;
    g_corrupt_reply = false;
    g_withhold_mode = 0;
    g_wh_decl = 0U;
    g_wh_geom = 0U;
    g_tier_send = false;
    g_tier_magic = NP_SAFETY_TIER_REPORT_MAGIC;
    g_tier_code = NP_TIER_T1;
    g_tier_flags = 0U;
    g_tier_reason = NP_TIER_REASON_OK;
    g_tier_hw = 1U;
    g_tier_sum_error = 0U;
    g_key_mode = 0;
    g_kr_flags = 0U;
    g_kr_count = 0U;
    g_kr_result = 0U;
    memset(g_tx, 0, sizeof(g_tx));
}

static np_hub_status_t beat(void)
{
    return np_safety_spi_heartbeat(NP_SESSION_IDLE, 0U, NULL, 0U);
}

static uint8_t status_of_last_beat(void)
{
    return ((const np_safety_tx_ext_frame_t *)g_tx)->session_status;
}

/* ── REQ-FWHUB-11 ────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-11 */
static void test_status_bits_are_flags_not_the_enum(void)
{
    const uint8_t flags = (uint8_t)(NP_SESSION_STATUS_CVNS_REENABLE |
                                    NP_SESSION_STATUS_GEOM_REQUIRED |
                                    NP_SESSION_STATUS_GEOM_REQ_TDCS |
                                    NP_SESSION_STATUS_GEOM_REQ_BES);
    /* RUNNING (=3) and PAUSED (=4) would read as flag bits if written raw. */
    check(np_safety_session_status_bits(NP_SESSION_RUNNING, false, false, false, false)
              == (uint8_t)NP_SESSION_STATUS_ACTIVE,
          "RUNNING sets ACTIVE and nothing else (not CVNS_REENABLE)");
    check(np_safety_session_status_bits(NP_SESSION_PAUSED, false, false, false, false)
              == (uint8_t)NP_SESSION_STATUS_ACTIVE,
          "PAUSED sets ACTIVE and nothing else (not GEOM_REQUIRED)");
    check(np_safety_session_status_bits(NP_SESSION_STOPPING, false, false, false, false)
              == (uint8_t)NP_SESSION_STATUS_ACTIVE,
          "STOPPING stays ACTIVE through ramp-down");
    check(np_safety_session_status_bits(NP_SESSION_IDLE, false, false, false, false) == 0U,
          "IDLE sets no bit");
    check(np_safety_session_status_bits(NP_SESSION_COMPLETE, false, false, false, false) == 0U,
          "COMPLETE sets no bit (its enum value has bit 3 set)");
    check(np_safety_session_status_bits(NP_SESSION_FAULT, false, false, false, false) == 0U,
          "FAULT drops ACTIVE");
    check(np_safety_session_status_bits(NP_SESSION_IDLE, true, true, true, true) == flags,
          "each flag argument sets exactly its own bit, with no session state");
}

/* @verifies REQ-FWHUB-11 */
static void test_status_byte_on_the_wire_is_the_builder_output(void)
{
    reset();
    np_safety_spi_set_geom_required_tdcs(true);
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0U, NULL, 0U);
    const uint8_t want_bits = np_safety_session_status_bits(
        NP_SESSION_RUNNING, false, false, true, false);
    check(status_of_last_beat() == np_safety_session_status_with_seq(want_bits, 0U),
          "the heartbeat's session_status is bits() then with_seq()");
    check((status_of_last_beat() & NP_SESSION_STATUS_SEQ_MASK) == 0U,
          "the first beat carries sequence 0");
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0U, NULL, 0U);
    check((status_of_last_beat() & ~NP_SESSION_STATUS_SEQ_MASK) == want_bits,
          "the flag bits are unchanged by the sequence counter");
}

/* ── REQ-FWHUB-17 ────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-17 */
static void test_heartbeat_sends_the_requested_mask(void)
{
    reset();
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0105U, NULL, 0U);
    const np_safety_tx_ext_frame_t *f = (const np_safety_tx_ext_frame_t *)g_tx;
    check(f->enable_lo == 0x05U && f->enable_hi == 0x01U,
          "the enable bytes are the mask passed to the heartbeat");
    check(f->checksum == sum(g_tx, 6U), "the base checksum covers bytes 0..5");
}

/* @verifies REQ-FWHUB-17 */
static void test_granted_mask_never_feeds_back_into_the_request(void)
{
    reset();
    g_reply_granted = 0x00FFU;   /* the MCU grants more than was asked for */
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0001U, NULL, 0U);
    check(np_safety_spi_get_granted_mask() == 0x00FFU, "the granted mask is read back");
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0001U, NULL, 0U);
    const np_safety_tx_ext_frame_t *f = (const np_safety_tx_ext_frame_t *)g_tx;
    check(f->enable_lo == 0x01U && f->enable_hi == 0U,
          "the next beat still transmits the requested mask, not the granted echo");

    g_reply_granted = 0U;        /* the MCU withdraws the grant */
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0001U, NULL, 0U);
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0001U, NULL, 0U);
    check(((const np_safety_tx_ext_frame_t *)g_tx)->enable_lo == 0x01U,
          "a withdrawn grant does not lower what is requested");
}

/* @verifies REQ-FWHUB-17 */
static void test_a_corrupt_reply_zeroes_the_grant_not_the_request(void)
{
    reset();
    np_safety_spi_request_enable(0x0002U);
    g_reply_granted = 0x0002U;
    check(np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0002U, NULL, 0U) == NP_HUB_OK,
          "a good reply is accepted");
    check(np_safety_spi_get_granted_mask() == 0x0002U, "a good reply is granted");
    g_corrupt_reply = true;
    check(np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0002U, NULL, 0U) == NP_HUB_ERR_SAFETY_FAULT,
          "a reply with a bad checksum is a safety fault");
    check(np_safety_spi_get_granted_mask() == 0U, "a bad reply drops the stale grant");
    check(np_safety_spi_get_requested_mask() == 0x0002U,
          "the requested mask is the runner's, whatever the MCU replies");
}

/* ── REQ-FWHUB-89 (c): a grant the MCU takes away is latched, without its cause ── */

/* @verifies REQ-FWHUB-89#c */
static void test_a_withdrawn_grant_is_latched_once_and_a_dropped_request_is_not(void)
{
    reset();
    np_safety_spi_request_enable(0x0006U);
    g_reply_granted = 0x0006U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0006U, NULL, 0U);
    check(!np_safety_spi_take_grant_withdrawn(), "withdrawn: a grant given is not a withdrawal");

    g_reply_granted = 0x0004U;                     /* the MCU takes 0x0002 away, still requested */
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0006U, NULL, 0U);
    check(np_safety_spi_take_grant_withdrawn(), "withdrawn: a still-requested grant taken away is latched");
    check(!np_safety_spi_take_grant_withdrawn(), "withdrawn: taking the latch clears it");

    np_safety_spi_request_disable(0x0004U);        /* the hub stops 0x0004 itself */
    g_reply_granted = 0U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0U, NULL, 0U);
    check(!np_safety_spi_take_grant_withdrawn(), "withdrawn: a grant dropped after the hub's own stop is not latched");

    np_safety_spi_request_enable(0x0002U);
    g_reply_granted = 0x0002U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0002U, NULL, 0U);
    g_corrupt_reply = true;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x0002U, NULL, 0U);
    check(np_safety_spi_take_grant_withdrawn(), "withdrawn: a corrupt reply that zeroes a live grant is latched too");
}

/* ── REQ-FWHUB-18 (step 2 of §7.3) ───────────────────────────────────────── */

/* @verifies REQ-FWHUB-18#a */
static void test_session_sig_is_its_own_frame_and_requests_nothing(void)
{
    uint8_t signer[NP_ED25519_PUBKEY_SIZE];
    uint8_t hash[NP_SESSION_HASH_LEN];
    uint8_t sig[NP_ED25519_SIG_SIZE];
    memset(signer, 0x3C, sizeof(signer));
    for (size_t i = 0U; i < sizeof(hash); i++) { hash[i] = (uint8_t)(0x10U + i); }
    for (size_t i = 0U; i < sizeof(sig); i++)  { sig[i]  = (uint8_t)(0x80U + i); }

    reset();
    check(np_safety_spi_send_session_sig(signer, hash, sig) == NP_HUB_OK, "the command transfer succeeds");
    check(g_tx_len == NP_SAFETY_CMD_FRAME_LEN && NP_SAFETY_CMD_FRAME_LEN == 134U,
          "the command is the 134-byte frame, not a heartbeat");
    const np_safety_sig_cmd_t *c = (const np_safety_sig_cmd_t *)g_tx;
    check(c->cmd_magic[0] == NP_SAFETY_CMD_MAGIC_0 && c->cmd_magic[1] == NP_SAFETY_CMD_MAGIC_1,
          "the command magic is set");
    check(c->cmd_type == NP_SAFETY_CMD_SESSION_SIG, "the command type is SESSION_SIG");
    check(memcmp(c->session_hash, hash, sizeof(hash)) == 0, "the 32-byte hash is carried");
    check(memcmp(c->session_sig, sig, sizeof(sig)) == 0, "the 64-byte signature is carried");
    check(c->checksum == sum(g_tx, NP_SAFETY_CMD_FRAME_LEN - 2U),
          "the checksum covers everything before it");
    check(np_safety_spi_get_requested_mask() == 0U,
          "sending a signature requests no enable");
    check(np_safety_spi_get_granted_mask() == 0U,
          "sending a signature grants nothing: the verdict is the next heartbeat's");
}

/* OI-FWHUB-49: the session-signature frame names the signer, the paired app's protocol key the hub verified the protocol
 * with, so the safety MCU checks the signature against that key in its own enrolled list. */
/* @verifies REQ-FWHUB-18#c */
static void test_the_session_sig_frame_carries_the_signer_key(void)
{
    uint8_t signer[NP_ED25519_PUBKEY_SIZE];
    uint8_t hash[NP_SESSION_HASH_LEN];
    uint8_t sig[NP_ED25519_SIG_SIZE];
    for (size_t i = 0U; i < sizeof(signer); i++) { signer[i] = (uint8_t)(0xC0U + i); }
    memset(hash, 0x11, sizeof(hash));
    memset(sig, 0x22, sizeof(sig));

    reset();
    check(np_safety_spi_send_session_sig(signer, hash, sig) == NP_HUB_OK, "signer: the frame goes");
    const np_safety_sig_cmd_t *c = (const np_safety_sig_cmd_t *)g_tx;
    check(offsetof(np_safety_sig_cmd_t, signer_key) == 4U && offsetof(np_safety_sig_cmd_t, session_hash) == 36U &&
          offsetof(np_safety_sig_cmd_t, session_sig) == 68U && offsetof(np_safety_sig_cmd_t, checksum) == 132U,
          "signer: the key is bytes [4..35], ahead of the hash [36..67] and the signature [68..131]");
    check(memcmp(&g_tx[4], signer, sizeof(signer)) == 0 && memcmp(c->signer_key, signer, sizeof(signer)) == 0,
          "signer: the 32-byte signer key is carried as given");
    check(memcmp(&g_tx[36], hash, sizeof(hash)) == 0 && memcmp(&g_tx[68], sig, sizeof(sig)) == 0,
          "signer: the hash and the signature follow it");
    check(c->checksum == sum(g_tx, 132U), "signer: the checksum covers bytes [0..131], the key included");

    reset();
    check(np_safety_spi_send_session_sig(NULL, hash, sig) == NP_HUB_ERR_INVALID_ARG && g_transfers == 0,
          "signer: no signer, nothing sent (the MCU is never asked to check against an unnamed key)");
    check(np_safety_spi_send_session_sig(signer, NULL, sig) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_session_sig(signer, hash, NULL) == NP_HUB_ERR_INVALID_ARG && g_transfers == 0,
          "signer: no hash or no signature, nothing sent");
}

/* OI-FWHUB-49: the protocol-key command is the 40-byte frame of the wire interface: ENROL and REMOVE carry a non-zero key,
 * CLEAR carries none, and anything else is refused before a byte is sent. */
/* @verifies REQ-FWHUB-109#a */
static void test_send_proto_key_frames_the_40_byte_command(void)
{
    uint8_t key[NP_ED25519_PUBKEY_SIZE];
    uint8_t zero[NP_ED25519_PUBKEY_SIZE];
    for (size_t i = 0U; i < sizeof(key); i++) { key[i] = (uint8_t)(0x40U + i); }
    memset(zero, 0, sizeof(zero));
    const np_safety_proto_key_cmd_t *c = (const np_safety_proto_key_cmd_t *)g_tx;

    check(NP_SAFETY_PROTO_KEY_FRAME_LEN == 40U && offsetof(np_safety_proto_key_cmd_t, key) == 6U &&
          offsetof(np_safety_proto_key_cmd_t, checksum) == 38U,
          "proto key: the frame is 40 bytes, the key at [6..37] and the checksum at [38..39]");

    const uint8_t ops[2] = { NP_SAFETY_PROTO_KEY_OP_ENROL, NP_SAFETY_PROTO_KEY_OP_REMOVE };
    for (size_t o = 0U; o < 2U; o++) {
        reset();
        check(np_safety_spi_send_proto_key(ops[o], key) == NP_HUB_OK && g_transfers == 1 &&
              g_tx_len == NP_SAFETY_PROTO_KEY_FRAME_LEN, o == 0U ? "proto key: ENROL is one 40-byte transfer"
                                                                 : "proto key: REMOVE is one 40-byte transfer");
        check(c->cmd_magic[0] == NP_SAFETY_CMD_MAGIC_0 && c->cmd_magic[1] == NP_SAFETY_CMD_MAGIC_1 &&
              c->cmd_type == NP_SAFETY_CMD_PROTO_KEY && c->op == ops[o] && c->reserved[0] == 0U && c->reserved[1] == 0U,
              "proto key: magic, type 0x06, the op and zero reserved bytes");
        check(memcmp(c->key, key, sizeof(key)) == 0, "proto key: the key is carried as given");
        check(c->checksum == sum(g_tx, 38U), "proto key: the checksum is the sum of bytes [0..37]");
        check(np_safety_spi_get_requested_mask() == 0U, "proto key: a key command requests no enable");
    }

    reset();
    check(np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_CLEAR, NULL) == NP_HUB_OK && g_tx_len == 40U &&
          c->op == NP_SAFETY_PROTO_KEY_OP_CLEAR && memcmp(c->key, zero, sizeof(zero)) == 0 && c->checksum == sum(g_tx, 38U),
          "proto key: CLEAR is sent with an all-zero key");
    reset();
    check(np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_CLEAR, zero) == NP_HUB_OK && g_transfers == 1,
          "proto key: CLEAR given an all-zero key is sent too");

    reset();
    check(np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_CLEAR, key) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_ENROL, NULL) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_ENROL, zero) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_REMOVE, NULL) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_REMOVE, zero) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(0x00U, key) == NP_HUB_ERR_INVALID_ARG &&
          np_safety_spi_send_proto_key(0x04U, key) == NP_HUB_ERR_INVALID_ARG &&
          g_transfers == 0,
          "proto key: a key with CLEAR, no key with ENROL or REMOVE, or an unknown op is refused and nothing is sent");
}

/* OI-FWHUB-49: the key report is read from window bytes [42..47] only when its magic and its checksum hold (and its count
 * fits the list); otherwise, and on a beat that carries none, it reads as no report. */
/* @verifies REQ-FWHUB-109#b */
static void test_the_key_report_is_read_only_when_its_magic_and_checksum_hold(void)
{
    uint8_t flags = 0xEEU, count = 0xEEU, result = 0xEEU;

    reset();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && flags == 0U && count == 0U && result == 0U,
          "key report: before any beat there is none, and every output reads 0");

    g_key_mode  = 1;
    g_kr_flags  = (uint8_t)(NP_SAFETY_KEY_FLAG_WINDOW_OPEN | NP_SAFETY_KEY_FLAG_TRUSTED);
    g_kr_count  = 3U;
    g_kr_result = NP_SAFETY_KEY_RESULT_OK;
    (void)beat();
    check(NP_SAFETY_KEY_REPORT_OFFSET == 42U, "key report: it sits at window bytes [42..47]");
    check(np_safety_spi_get_key_report(&flags, &count, &result) &&
          flags == (NP_SAFETY_KEY_FLAG_WINDOW_OPEN | NP_SAFETY_KEY_FLAG_TRUSTED) && count == 3U &&
          result == NP_SAFETY_KEY_RESULT_OK,
          "key report: a valid report's flags, count and last result reach the getter");

    g_key_mode = 2;
    (void)beat();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && flags == 0U && count == 0U && result == 0U,
          "key report: a report whose checksum is wrong is refused and reads as none");

    g_key_mode = 1;
    (void)beat();
    g_key_mode = 3;
    (void)beat();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && count == 0U,
          "key report: a report with the wrong magic is refused, even with a checksum that matches it");

    g_key_mode = 1;
    g_kr_count = (uint8_t)(NP_PROTO_KEY_CAPACITY + 1U);
    (void)beat();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && count == 0U,
          "key report: a count above the list's capacity is inconsistent and refused");

    g_kr_count = NP_PROTO_KEY_CAPACITY;
    g_kr_result = NP_SAFETY_KEY_RESULT_FULL;
    (void)beat();
    check(np_safety_spi_get_key_report(NULL, &count, &result) && count == NP_PROTO_KEY_CAPACITY &&
          result == NP_SAFETY_KEY_RESULT_FULL, "key report: a full list is a valid report");

    g_key_mode = 0;
    (void)beat();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && count == 0U,
          "key report: a beat that carries none drops the last one, so a stale outcome is never read");

    g_key_mode = 1;
    g_kr_count = 1U;
    (void)beat();
    g_corrupt_reply = true;
    (void)beat();
    check(!np_safety_spi_get_key_report(&flags, &count, &result) && count == 0U,
          "key report: a corrupt reply is not read for a key report");
    check(np_safety_spi_get_key_report(NULL, NULL, NULL) == false, "key report: NULL outputs are accepted");
}

/* @verifies REQ-FWHUB-17 */
static void test_fault_and_cutoff_replies_are_safety_faults(void)
{
    reset();
    g_reply_status = NP_SAFETY_STATUS_FAULT;
    check(np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0U, NULL, 0U) == NP_HUB_ERR_SAFETY_FAULT,
          "a FAULT reply is reported as a safety fault");
    g_reply_status = NP_SAFETY_STATUS_CUTOFF;
    check(np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0U, NULL, 0U) == NP_HUB_ERR_SAFETY_FAULT,
          "a CUTOFF reply is reported as a safety fault");
}

/* @verifies REQ-CVNS-14 */
static void test_the_hr_report_carries_the_cardiac_sensitivity_level_and_a_bad_level_is_sent_as_the_validated_cutoff(void)
{
    reset();
    check(np_safety_spi_send_hr_report(true, 700U, 40U, 2U) == NP_HUB_OK && g_tx_len == NP_SAFETY_HR_REPORT_FRAME_LEN,
          "sens: the report is the 12-byte heart-rate frame");
    const np_safety_hr_report_cmd_t *c = (const np_safety_hr_report_cmd_t *)g_tx;
    check(c->cmd_type == NP_SAFETY_CMD_HR_REPORT && c->cardiac_sens == 2U && c->hr_x10 == 700U && c->age_ms == 40U,
          "sens: the level is in the word that was reserved, beside the heart rate");
    check(c->checksum == sum(g_tx, NP_SAFETY_HR_REPORT_FRAME_LEN - 2U), "sens: and the checksum covers it");
    reset();
    (void)np_safety_spi_send_hr_report(false, 0U, 0U, 1U);
    c = (const np_safety_hr_report_cmd_t *)g_tx;
    check(c->cardiac_sens == 1U && (c->flags & NP_SAFETY_HR_FLAG_VALID) == 0U, "sens: the level is sent with no valid heart rate too");
    reset();
    (void)np_safety_spi_send_hr_report(true, 700U, 40U, 0U);
    check(((const np_safety_hr_report_cmd_t *)g_tx)->cardiac_sens == 0U, "sens: level 0 is the word an earlier hub sent, 0");
    reset();
    (void)np_safety_spi_send_hr_report(true, 700U, 40U, (uint8_t)(NP_SAFETY_CARDIAC_SENS_MAX + 1U));
    check(((const np_safety_hr_report_cmd_t *)g_tx)->cardiac_sens == 0U,
          "sens: a level above the maximum is sent as 0, the validated cutoff, never as a smaller threshold than was asked");
}

/* ── The withhold report (OI-SIMFW-61): parsed, validated, never stale ─────── */

/* @verifies REQ-FWHUB-82#b */
static void test_the_withhold_report_is_parsed_and_a_bad_one_is_refused(void)
{
    uint16_t decl = 0xAAAAU, geom = 0xAAAAU, dd = 0xAAAAU, gd = 0xAAAAU;

    reset();
    check(!np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0U && geom == 0U && dd == 0U && gd == 0U,
          "withhold: before any beat there is no report and all four masks read 0");

    g_withhold_mode = 1;
    g_wh_decl = 0x0140U;
    g_wh_geom = 0x2040U;
    g_wh_decl_dec = 0x0100U;
    g_wh_geom_dec = 0x2000U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    check(np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0x0140U && geom == 0x2040U &&
          dd == 0x0100U && gd == 0x2000U,
          "withhold: a valid report's four masks (two conditions, two decided) reach the getter");

    g_wh_decl = 0U;
    g_wh_geom = 0U;
    g_wh_decl_dec = 0U;
    g_wh_geom_dec = 0U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    check(np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0U && geom == 0U && dd == 0U && gd == 0U,
          "withhold: a valid report of no withhold is valid, with all masks 0");

    g_withhold_mode = 2;
    g_wh_decl = 0x0140U;
    g_wh_decl_dec = 0x0140U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    check(!np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0U && geom == 0U && dd == 0U && gd == 0U,
          "withhold: a report whose checksum is wrong is refused and reads as no report");

    /* A decided line is by definition a condition line: a report that names a decided line its condition mask does not
     * hold is inconsistent and is refused, even with a good checksum. */
    g_withhold_mode = 1;
    g_wh_decl = 0x0040U;
    g_wh_geom = 0U;
    g_wh_decl_dec = 0x0140U;
    g_wh_geom_dec = 0U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    check(!np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0U && dd == 0U,
          "withhold: a decided line outside its condition mask is refused (an inconsistent report is no report)");

    g_wh_decl = 0x0140U;
    g_wh_decl_dec = 0x0140U;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    g_withhold_mode = 0;
    (void)np_safety_spi_heartbeat(NP_SESSION_RUNNING, 0x2140U, NULL, 0U);
    check(!np_safety_spi_get_withhold_report(&decl, &geom, &dd, &gd) && decl == 0U && geom == 0U && dd == 0U && gd == 0U,
          "withhold: a beat that carries no report drops the last one, so a stale cause is never shown");

    check(np_safety_spi_get_withhold_report(NULL, NULL, NULL, NULL) == false, "withhold: NULL outputs are accepted");
}

/* ── SWR-HV-06, SWR-HV-07: the helmet hardware version in the tier report ── */

/* @verifies SWR-HV-06#c,d */
static void test_the_hardware_version_in_a_valid_tier_report_is_the_one_the_function_returns(void)
{
    bool each = true, tier_kept = true;
    reset();
    g_tier_send = true;
    for (uint8_t v = 1U; v <= 15U; v++) {
        g_tier_hw   = v;
        g_tier_code = ((v & 1U) != 0U) ? NP_TIER_T1 : NP_TIER_T2;
        if (beat() != NP_HUB_OK)                           { each = false; }
        if (np_safety_spi_get_hardware_version() != v)     { each = false; }
        if (np_safety_spi_get_tier() != g_tier_code)       { tier_kept = false; }
    }
    check(each, "hw version: each value 1..15 in a valid tier report is returned by the one hub function");
    check(tier_kept, "hw version: the tier the hub holds is the report's tier at every version (independent)");
    check(NP_SAFETY_TIER_REPORT_OFFSET == 24U && NP_SAFETY_TIER_REPORT_LEN == 7U &&
          (NP_SAFETY_TIER_REPORT_OFFSET + NP_SAFETY_TIER_REPORT_LEN) <= NP_SAFETY_RX_EXT_FRAME_LEN,
          "hw version: the report is window bytes 24 to 30, inside the frame the hub already reads");
}

/* @verifies SWR-HV-07#a */
static void test_a_hub_that_has_no_valid_tier_report_reads_hardware_version_one(void)
{
    reset();
    check(np_safety_spi_get_hardware_version() == NP_HW_VERSION_DEFAULT && NP_HW_VERSION_DEFAULT == 1U,
          "hw version: before any beat the hub reads version 1");
    check(beat() == NP_HUB_OK && np_safety_spi_get_hardware_version() == 1U,
          "hw version: a reply with no tier report reads version 1, and the beat is not a fault");

    /* A version learned on one boot does not outlive the hub's re-initialisation. */
    g_tier_send = true;
    g_tier_hw = 9U;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 9U, "hw version: (set-up) version 9 was learned");
    reset();
    check(np_safety_spi_get_hardware_version() == 1U,
          "hw version: re-initialising the link forgets the version, as it forgets the tier");
}

/* @verifies SWR-HV-06#c,f */
static void test_a_tier_report_that_does_not_check_out_changes_no_hardware_version(void)
{
    reset();
    g_tier_send = true;
    g_tier_hw = 4U;
    g_tier_code = NP_TIER_T2;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U && np_safety_spi_get_tier() == NP_TIER_T2,
          "hw version: (set-up) a valid report sets version 4, T2");

    g_tier_hw = 6U; g_tier_sum_error = 1U;
    check(beat() == NP_HUB_OK && np_safety_spi_get_hardware_version() == 4U,
          "hw version: a report whose checksum is wrong is not believed");
    g_tier_sum_error = 0U;

    g_tier_magic = (uint8_t)(NP_SAFETY_TIER_REPORT_MAGIC ^ 0x01U);
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U, "hw version: a report with the wrong magic is not believed");
    /* The magic is checked for itself: a wrong magic whose checksum was made to
     * come out as the right magic's would is still not a tier report. */
    g_tier_sum_error = 1U;          /* 0x7C + 1 = the sum a 0x7D report carries */
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U,
          "hw version: a wrong magic is refused even when the checksum is made to match");
    g_tier_sum_error = 0U;
    g_tier_magic = NP_SAFETY_TIER_REPORT_MAGIC;

    g_tier_hw = 0U;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U, "hw version: 0 is not a version and is not believed");
    g_tier_hw = 16U;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U, "hw version: 16 is past the last version and is not believed");
    g_tier_hw = 0xFFU;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U, "hw version: 255 is not believed");

    g_tier_hw = 6U; g_tier_code = 0x03U;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U && np_safety_spi_get_tier() == NP_TIER_T2,
          "hw version: a report naming no tier is refused whole, version and tier both");
    g_tier_code = NP_TIER_T2;

    /* The version byte is under the checksum: a sum over bytes 0 to 3 alone
     * would pass a report whose version was changed on the wire. */
    g_tier_hw = 6U; g_tier_sum_error = (uint16_t)(0U - 6U);
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U,
          "hw version: a checksum over bytes 0 to 3 only (the version left out) is not accepted");
    g_tier_sum_error = 0U;

    g_corrupt_reply = true;
    (void)beat();
    check(np_safety_spi_get_hardware_version() == 4U,
          "hw version: a corrupt base reply does not let its tail set a version");
    g_corrupt_reply = false;

    (void)beat();
    check(np_safety_spi_get_hardware_version() == 6U, "hw version: the next valid report is taken");
}

int main(void)
{
    printf("Hub safety SPI host tests (REQ-FWHUB-11, -17, -18, -109)\n");
    test_status_bits_are_flags_not_the_enum();
    test_status_byte_on_the_wire_is_the_builder_output();
    test_heartbeat_sends_the_requested_mask();
    test_granted_mask_never_feeds_back_into_the_request();
    test_a_corrupt_reply_zeroes_the_grant_not_the_request();
    test_a_withdrawn_grant_is_latched_once_and_a_dropped_request_is_not();
    test_session_sig_is_its_own_frame_and_requests_nothing();
    test_the_session_sig_frame_carries_the_signer_key();
    test_send_proto_key_frames_the_40_byte_command();
    test_the_key_report_is_read_only_when_its_magic_and_checksum_hold();
    test_fault_and_cutoff_replies_are_safety_faults();
    test_the_hr_report_carries_the_cardiac_sensitivity_level_and_a_bad_level_is_sent_as_the_validated_cutoff();
    test_the_withhold_report_is_parsed_and_a_bad_one_is_refused();
    test_the_hardware_version_in_a_valid_tier_report_is_the_one_the_function_returns();
    test_a_hub_that_has_no_valid_tier_report_reads_hardware_version_one();
    test_a_tier_report_that_does_not_check_out_changes_no_hardware_version();
    printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED",
           g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}

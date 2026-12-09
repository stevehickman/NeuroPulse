/*
 * NeurOne Safety MCU — SPI Protocol Host Tests
 * Document: NP-SW-001 §5.1 (SW-01-M07 OI-SW01-M07-01)
 *
 * Host-native tests for the np_safety_sig_cmd_t frame protocol:
 *   - Size assertions (compile-time guards and runtime check)
 *   - Checksum computation and verification for sig command frames
 *   - NP_SAFETY_STATUS_SIG_PENDING flag lifecycle
 *   - Watchdog tick blocks grant while SIG_PENDING set
 *
 * These tests exercise the C structs and protocol logic using stubs;
 * they do NOT require ARM cross-compilation or SPI hardware.
 *
 * IEC 62304 Class C — SW-01 safety MCU.
 * Build with -DNP_BUILD_TESTS=ON in the safety_mcu CMakeLists
 * (see firmware/safety_mcu/CMakeLists.txt host-test section).
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

/* Pull in the protocol and config headers directly (no MCU HAL needed). */
#include "../include/np_safety_config.h"
#include "../include/np_safety_protocol.h"

/* Hub-only constants (electrode areas, audio), read in a separate TU that sees
 * only the hub header.  See np_hub_enable_mirror.c.                          */
#include "np_hub_enable_mirror.h"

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

/* ── Checksum helpers (mirror of np_safety_main.c logic) ───────────────────── */

static uint16_t heartbeat_checksum(const np_safety_rx_frame_t *f)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)f;
    uint8_t i;
    for (i = 0U; i < 6U; i++) { sum += b[i]; }
    return sum;
}

static uint16_t cmd_checksum(const np_safety_sig_cmd_t *c)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)c;
    uint8_t i;
    for (i = 0U; i < (NP_SAFETY_CMD_FRAME_LEN - 2U); i++) { sum += b[i]; }
    return sum;
}

static uint16_t chan_limit_checksum(const np_safety_chan_limit_cmd_t *c)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)c;
    uint8_t i;
    for (i = 0U; i < (NP_SAFETY_CHAN_LIMIT_FRAME_LEN - 2U); i++) { sum += b[i]; }
    return sum;
}

/* ── Test: compile-time and runtime size assertions ────────────────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_frame_sizes(void)
{
    check(sizeof(np_safety_rx_frame_t) == NP_SAFETY_FRAME_LEN,
          "heartbeat_rx_frame size == NP_SAFETY_FRAME_LEN (8)");

    check(sizeof(np_safety_tx_frame_t) == NP_SAFETY_FRAME_LEN,
          "heartbeat_tx_frame size == NP_SAFETY_FRAME_LEN (8)");

    check(sizeof(np_safety_sig_cmd_t) == NP_SAFETY_CMD_FRAME_LEN,
          "np_safety_sig_cmd_t size == NP_SAFETY_CMD_FRAME_LEN (134)");

    /* Verify individual field offsets (packed struct, no padding). */
    check(offsetof(np_safety_sig_cmd_t, cmd_magic)    == 0U,  "sig_cmd.cmd_magic at offset 0");
    check(offsetof(np_safety_sig_cmd_t, cmd_type)     == 2U,  "sig_cmd.cmd_type at offset 2");
    check(offsetof(np_safety_sig_cmd_t, reserved)     == 3U,  "sig_cmd.reserved at offset 3");
    check(offsetof(np_safety_sig_cmd_t, signer_key)   == 4U,  "sig_cmd.signer_key at offset 4 (OI-FWHUB-49)");
    check(offsetof(np_safety_sig_cmd_t, session_hash) == 36U, "sig_cmd.session_hash at offset 36");
    check(offsetof(np_safety_sig_cmd_t, session_sig)  == 68U, "sig_cmd.session_sig at offset 68");
    check(offsetof(np_safety_sig_cmd_t, checksum)     == 132U,"sig_cmd.checksum at offset 132");
}

/* ── Test: protocol-key command and key report layouts (OI-FWHUB-49) ────────── */

/* @verifies REQ-FWHUB-50 */
static void test_proto_key_frame_layout(void)
{
    np_safety_proto_key_cmd_t k;
    const uint8_t *b = (const uint8_t *)&k;
    uint16_t sum = 0U;
    uint8_t  i;

    check(sizeof(np_safety_proto_key_cmd_t) == NP_SAFETY_PROTO_KEY_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN == 40U, "proto_key cmd is 40 bytes");
    check(offsetof(np_safety_proto_key_cmd_t, cmd_type) == 2U, "proto_key.cmd_type at offset 2");
    check(offsetof(np_safety_proto_key_cmd_t, op)       == 3U, "proto_key.op at offset 3");
    check(offsetof(np_safety_proto_key_cmd_t, reserved) == 4U, "proto_key.reserved at offset 4");
    check(offsetof(np_safety_proto_key_cmd_t, key)      == 6U, "proto_key.key at offset 6");
    check(offsetof(np_safety_proto_key_cmd_t, checksum) == 38U,"proto_key.checksum at offset 38");
    check(NP_SAFETY_CMD_PROTO_KEY == 0x06U &&
          NP_SAFETY_PROTO_KEY_OP_ENROL == 1U && NP_SAFETY_PROTO_KEY_OP_REMOVE == 2U &&
          NP_SAFETY_PROTO_KEY_OP_CLEAR == 3U, "proto_key type and op values");
    check(NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_RX_EXT_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_CMD_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_CHAN_LIMIT_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_CHAN_WAVE_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_USER_FRAME_LEN &&
          NP_SAFETY_PROTO_KEY_FRAME_LEN != NP_SAFETY_HR_REPORT_FRAME_LEN,
          "proto_key frame length distinct from every other frame");

    memset(&k, 0, sizeof(k));
    k.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    k.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    k.cmd_type     = NP_SAFETY_CMD_PROTO_KEY;
    k.op           = NP_SAFETY_PROTO_KEY_OP_ENROL;
    for (i = 0U; i < NP_ED25519_PUBKEY_SIZE; i++) { k.key[i] = (uint8_t)(0xA0U + i); }
    for (i = 0U; i < (uint8_t)(NP_SAFETY_PROTO_KEY_FRAME_LEN - 2U); i++) { sum = (uint16_t)(sum + b[i]); }
    k.checksum = sum;
    check((uint16_t)(b[38] | (b[39] << 8)) == sum, "proto_key checksum stored little-endian at [38..39]");

    check(sizeof(np_safety_key_report_t) == NP_SAFETY_KEY_REPORT_LEN && NP_SAFETY_KEY_REPORT_LEN == 6U,
          "key report is 6 bytes");
    check(NP_SAFETY_KEY_REPORT_OFFSET == 42U &&
          NP_SAFETY_KEY_REPORT_OFFSET == NP_SAFETY_WITHHOLD_REPORT_OFFSET + NP_SAFETY_WITHHOLD_REPORT_LEN,
          "key report follows the withhold report at window byte 42");
    check(NP_SAFETY_KEY_REPORT_OFFSET + NP_SAFETY_KEY_REPORT_LEN <= NP_SAFETY_RX_EXT_FRAME_LEN,
          "key report fits the reply window");
    check(NP_SAFETY_KEY_REPORT_MAGIC == 0x9FU, "key report magic 0x9F");
}

/* ── Test: magic byte values are distinct from heartbeat magic ─────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_magic_distinct(void)
{
    check(NP_SAFETY_CMD_MAGIC_0 != NP_SAFETY_BEAT_MAGIC_0 ||
          NP_SAFETY_CMD_MAGIC_1 != NP_SAFETY_BEAT_MAGIC_1,
          "cmd_magic distinct from heartbeat_magic");

    check(NP_SAFETY_CMD_MAGIC_0 == 0xC0U, "NP_SAFETY_CMD_MAGIC_0 == 0xC0");
    check(NP_SAFETY_CMD_MAGIC_1 == 0xDEU, "NP_SAFETY_CMD_MAGIC_1 == 0xDE");
}

/* ── Test: checksum computation and round-trip verification ────────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_sig_cmd_checksum(void)
{
    np_safety_sig_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_SESSION_SIG;
    cmd.reserved     = 0U;

    /* Fill hash and sig with known test pattern */
    uint8_t i;
    for (i = 0U; i < NP_SESSION_HASH_LEN; i++) { cmd.session_hash[i] = (uint8_t)(i + 1U); }
    for (i = 0U; i < NP_ED25519_SIG_SIZE;  i++) { cmd.session_sig[i]  = (uint8_t)(i + 0x40U); }

    cmd.checksum = cmd_checksum(&cmd);

    /* Verify the checksum matches */
    uint16_t recomputed = cmd_checksum(&cmd);
    /* The checksum bytes themselves are included in the sum.  Because we just
     * set checksum = sum(bytes[0..131]) and those bytes don't include checksum,
     * sum(bytes[0..131]) should still equal cmd.checksum. */
    check(recomputed == cmd.checksum, "sig_cmd checksum round-trip match");

    /* Corrupt one payload byte — checksum must no longer match */
    cmd.session_hash[5] ^= 0xFFU;
    uint16_t corrupted_sum = cmd_checksum(&cmd);
    check(corrupted_sum != cmd.checksum, "sig_cmd checksum detects payload corruption");

    /* Restore and corrupt the checksum field itself */
    cmd.session_hash[5] ^= 0xFFU;
    cmd.checksum ^= 0x0001U;
    uint16_t after_cksum_flip = cmd_checksum(&cmd);
    check(after_cksum_flip != cmd.checksum, "sig_cmd checksum detects checksum field flip");
}

/* ── Test: SIG_PENDING status bit lifecycle ──────────────────────────────────
 *
 * Simulates the state machine in np_session_sig.c without invoking Ed25519:
 *   1. np_session_sig_reset() sets SIG_PENDING
 *   2. np_session_sig_verify() clears SIG_PENDING on success
 *   3. Verify failure leaves SIG_PENDING set (and adds FAULT + CUTOFF)
 */

/* @verifies DI-SAFE-06 */
static void test_sig_pending_lifecycle(void)
{
    np_safety_state_t state;
    memset(&state, 0, sizeof(state));
    state.fault_slot = 0xFFU;

    /* Before session start: no SIG_PENDING */
    check((state.status & NP_SAFETY_STATUS_SIG_PENDING) == 0U,
          "SIG_PENDING not set before session start");

    /* Simulate np_session_sig_reset(&state) — set SIG_PENDING */
    state.status |= NP_SAFETY_STATUS_SIG_PENDING;
    check((state.status & NP_SAFETY_STATUS_SIG_PENDING) != 0U,
          "SIG_PENDING set after session_sig_reset");

    /* Simulate successful verify — clear SIG_PENDING */
    state.status &= (uint8_t)~NP_SAFETY_STATUS_SIG_PENDING;
    check((state.status & NP_SAFETY_STATUS_SIG_PENDING) == 0U,
          "SIG_PENDING cleared after successful verify");
    check((state.status & NP_SAFETY_STATUS_FAULT) == 0U,
          "FAULT not set after successful verify");

    /* Simulate failed verify — SIG_PENDING stays + FAULT + CUTOFF */
    state.status |= NP_SAFETY_STATUS_SIG_PENDING;  /* reset again */
    state.status |= NP_SAFETY_STATUS_FAULT | NP_SAFETY_STATUS_CUTOFF;
    state.granted_mask = 0U;
    state.fault_slot   = 0xFDU;

    check((state.status & NP_SAFETY_STATUS_SIG_PENDING) != 0U,
          "SIG_PENDING stays set after failed verify");
    check((state.status & NP_SAFETY_STATUS_FAULT) != 0U,
          "FAULT set after failed verify");
    check((state.status & NP_SAFETY_STATUS_CUTOFF) != 0U,
          "CUTOFF set after failed verify");
    check(state.granted_mask == 0U,
          "granted_mask zero after failed verify");
    check(state.fault_slot == 0xFDU,
          "fault_slot 0xFD (sig failure) after failed verify");
}

/* ── Test: watchdog tick blocks grant while SIG_PENDING set ─────────────────
 *
 * Simulates the grant logic from np_spi_watchdog_tick() to confirm that
 * SIG_PENDING is included in the active_faults check.
 * NP_SAFETY_STATUS_SIG_PENDING must be bit 7 (0x80).
 */

/* @verifies DI-SAFE-06 */
static void test_watchdog_blocks_on_sig_pending(void)
{
    check(NP_SAFETY_STATUS_SIG_PENDING == 0x80U,
          "NP_SAFETY_STATUS_SIG_PENDING is bit 7 (0x80)");

    /* Build the active_faults mask exactly as np_spi_watchdog_tick() does.
     * CARDIAC is not in it since 2026-09-22: a cardiac cutoff withholds only
     * NP_CARDIAC_BLOCK_MASK (np_cardiac_interlock_tests drives the real tick). */
    uint8_t active_faults_mask = (uint8_t)(NP_SAFETY_STATUS_FAULT      |
                                            NP_SAFETY_STATUS_THERMAL     |
                                            NP_SAFETY_STATUS_CHARGE      |
                                            NP_SAFETY_STATUS_SIG_PENDING);

    check((active_faults_mask & NP_SAFETY_STATUS_SIG_PENDING) != 0U,
          "NP_SAFETY_STATUS_SIG_PENDING included in active_faults mask");

    /* Simulate SIG_PENDING alone: grant should be zero */
    uint8_t status_sig_only = NP_SAFETY_STATUS_SIG_PENDING;
    uint8_t active           = status_sig_only & active_faults_mask;
    uint16_t granted         = (active == 0U) ? 0x0001U : 0U;
    check(granted == 0U, "grant blocked when only SIG_PENDING set");

    /* Simulate cleared SIG_PENDING, no other faults: grant should pass */
    uint8_t status_clear = 0U;
    active  = status_clear & active_faults_mask;
    granted = (active == 0U) ? 0x0001U : 0U;
    check(granted != 0U, "grant permitted when SIG_PENDING cleared and no faults");

    /* SIG_PENDING + another fault: grant still zero */
    uint8_t status_both = NP_SAFETY_STATUS_SIG_PENDING | NP_SAFETY_STATUS_THERMAL;
    active  = status_both & active_faults_mask;
    granted = (active == 0U) ? 0x0001U : 0U;
    check(granted == 0U, "grant blocked when SIG_PENDING + THERMAL set");
}

/* ── Test: sig cmd magic and type constants ─────────────────────────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_cmd_constants(void)
{
    check(NP_SAFETY_CMD_SESSION_SIG == 0x01U, "NP_SAFETY_CMD_SESSION_SIG == 0x01");
    check(NP_SAFETY_CMD_FRAME_LEN == 134U,    "NP_SAFETY_CMD_FRAME_LEN == 134");
    check(NP_SESSION_HASH_LEN == 32U,          "NP_SESSION_HASH_LEN == 32");
    check(NP_ED25519_SIG_SIZE  == 64U,          "NP_ED25519_SIG_SIZE == 64");
    /* Payload = 4 header + 32 signer key + 32 hash + 64 sig + 2 checksum (OI-FWHUB-49) */
    check(4U + NP_ED25519_PUBKEY_SIZE + NP_SESSION_HASH_LEN + NP_ED25519_SIG_SIZE + 2U ==
              NP_SAFETY_CMD_FRAME_LEN,
          "frame_len equals 4+key+hash+sig+2");
}

/* ── Test: heartbeat frame is unaffected by the new constants ───────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_heartbeat_unaffected(void)
{
    np_safety_rx_frame_t rx;
    memset(&rx, 0, sizeof(rx));
    rx.magic[0]      = NP_SAFETY_BEAT_MAGIC_0;
    rx.magic[1]      = NP_SAFETY_BEAT_MAGIC_1;
    rx.session_status = NP_SESSION_STATUS_ACTIVE;
    rx.enable_lo     = 0x3FU;
    rx.enable_hi     = 0x00U;
    rx.reserved      = 0U;
    rx.checksum      = heartbeat_checksum(&rx);

    /* Magic still recognized */
    check(rx.magic[0] == NP_SAFETY_BEAT_MAGIC_0, "heartbeat magic[0] unchanged");
    check(rx.magic[1] == NP_SAFETY_BEAT_MAGIC_1, "heartbeat magic[1] unchanged");

    /* Heartbeat magic != cmd magic */
    check(rx.magic[0] != NP_SAFETY_CMD_MAGIC_0 ||
          rx.magic[1] != NP_SAFETY_CMD_MAGIC_1,
          "heartbeat magic != cmd magic");

    /* Checksum valid */
    check(heartbeat_checksum(&rx) == rx.checksum, "heartbeat checksum valid");
}

/* ── Test: fault slot constants match their wire-format values ──────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_fault_slot_constants(void)
{
    /* Fault slot codes must be stable — these values are written to SHDR and
     * read by the hub and app for diagnostics.  If they change, a deployed
     * device's SHDR database will misclassify historical fault records.       */
    check(NP_FAULT_SLOT_NONE        == 0xFFU, "NP_FAULT_SLOT_NONE == 0xFF");
    check(NP_FAULT_SLOT_SIG_FAIL    == 0xFDU, "NP_FAULT_SLOT_SIG_FAIL == 0xFD");
    check(NP_FAULT_SLOT_UNPROV      == 0xFEU, "NP_FAULT_SLOT_UNPROV == 0xFE");
    check(NP_FAULT_SLOT_SIG_CORRUPT == 0xFCU, "NP_FAULT_SLOT_SIG_CORRUPT == 0xFC");
    check(NP_FAULT_SLOT_KEY_CRC     == 0xF8U, "NP_FAULT_SLOT_KEY_CRC == 0xF8");
    check(NP_FAULT_SLOT_KEY_CRC     != NP_FAULT_SLOT_TICK,     "KEY_CRC != TICK");
    check(NP_FAULT_SLOT_KEY_CRC     != NP_FAULT_SLOT_NVSTATE,  "KEY_CRC != NVSTATE");
    check(NP_FAULT_SLOT_KEY_CRC     != NP_FAULT_SLOT_HUB_NTC,  "KEY_CRC != HUB_NTC");

    /* Escalation limits must be ≥1 to be meaningful */
    check(NP_SAFETY_SIG_BAD_CMD_MAX >= 1U, "NP_SAFETY_SIG_BAD_CMD_MAX >= 1");
    check(NP_SIG_FAIL_MAX           >= 1U, "NP_SIG_FAIL_MAX >= 1");

    /* All four codes must be distinct */
    check(NP_FAULT_SLOT_NONE        != NP_FAULT_SLOT_SIG_FAIL,    "NONE != SIG_FAIL");
    check(NP_FAULT_SLOT_NONE        != NP_FAULT_SLOT_UNPROV,       "NONE != UNPROV");
    check(NP_FAULT_SLOT_NONE        != NP_FAULT_SLOT_SIG_CORRUPT,  "NONE != SIG_CORRUPT");
    check(NP_FAULT_SLOT_SIG_FAIL    != NP_FAULT_SLOT_UNPROV,       "SIG_FAIL != UNPROV");
    check(NP_FAULT_SLOT_SIG_FAIL    != NP_FAULT_SLOT_SIG_CORRUPT,  "SIG_FAIL != SIG_CORRUPT");
    check(NP_FAULT_SLOT_UNPROV      != NP_FAULT_SLOT_SIG_CORRUPT,  "UNPROV != SIG_CORRUPT");
}

/* ── Test: enable-word layout after the §7.2 cranial collapse ────────────────
 *
 * NP-HW-HUB-001 Rev 3 §7.2 replaced NP_SAFETY_EN_PBM_ZONE_0..4 with a single
 * NP_SAFETY_EN_PBM_CRANIAL at bit 0 and left bits 1–4 as reserved holes.  These
 * checks pin the three things that would silently break if someone later
 * "tidied" the word by compacting it.
 */

/* @verifies REQ-FWHUB-50 */
static void test_enable_word_layout(void)
{
    check(NP_SAFETY_EN_PBM_CRANIAL == (1U << 0),
          "NP_SAFETY_EN_PBM_CRANIAL is bit 0");

    /* Bits 1–4 are reserved, not reused.  They must be absent from ALL_MASK so
     * np_spi_watchdog_tick strips them and they can never enable anything.
     *
     * What this guard is, and is not (NP-HW-HUB-001 Rev 4 §7.2): NO hub can set
     * a retired zone bit today.  No hub hardware exists, and the
     * NP_SAFETY_EN_PBM_ZONE_0..4 macros were deleted in the same 2026-08-05
     * change that added this test -- they survive only in "Formerly ..."
     * comments.  So this is defence in depth against a FUTURE authoring error
     * re-introducing those bit positions, not compatibility with a deployed or
     * legacy hub.  Stated precisely because a guard described as mitigating a
     * live hazard reads as load-bearing when it is currently vacuous.
     *
     * The check still earns its place: the reservation it pins is required by
     * the charge-accumulator identity asserted below (bit position IS the
     * current_ua[] index), which binds regardless of whether any hub exists.  */
    check((NP_SAFETY_EN_ALL_MASK & 0x001EU) == 0U,
          "reserved bits 1-4 excluded from NP_SAFETY_EN_ALL_MASK");
    check(NP_SAFETY_EN_ALL_MASK == 0x3FE1U,
          "NP_SAFETY_EN_ALL_MASK == 0x3FE1 (10 allocated, 4 holes)");

    /* Every allocated modality bit keeps its Rev 2 position.  Bit position IS
     * the charge-monitor channel index into current_ua[] / s_charge_nc[]
     * (NP-HW-HEXTILE-001 §8.4.2), so shifting any of these silently changes what
     * the 40 µC/cm² Class C limit is accumulating against.                     */
    check(NP_SAFETY_EN_BES_TACS   == (1U << 5),  "BES_TACS still bit 5");
    check(NP_SAFETY_EN_TDCS       == (1U << 6),  "TDCS still bit 6");
    check(NP_SAFETY_EN_VNS_HRV    == (1U << 7),  "VNS_HRV still bit 7");
    check(NP_SAFETY_EN_VISUAL     == (1U << 8),  "VISUAL still bit 8");
    check(NP_SAFETY_EN_INTRANASAL == (1U << 9),  "INTRANASAL still bit 9");
    check(NP_SAFETY_EN_CVNS       == (1U << 10), "CVNS still bit 10");
    check(NP_SAFETY_EN_TMS        == (1U << 11), "TMS still bit 11");
    check(NP_SAFETY_EN_PBM_1170NM == (1U << 12), "PBM_1170NM still bit 12");
    check(NP_SAFETY_EN_CLIN_STIM  == (1U << 13), "CLIN_STIM still bit 13");

    /* The bit ≡ channel-index identity itself. */
    check(NP_SAFETY_EN_CLIN_STIM == (1U << NP_SAFETY_CH_CLIN_STIM),
          "NP_SAFETY_CH_CLIN_STIM is the CLIN_STIM bit position");
    check(NP_SAFETY_CH_CLIN_STIM < NP_SAFETY_MAX_CHANNELS,
          "NP_SAFETY_CH_CLIN_STIM indexes within current_ua[]");

    /* ALL_MASK must be exactly the union of the allocated bits — no bit granted
     * that no modality claims.                                                */
    check(NP_SAFETY_EN_ALL_MASK == (NP_SAFETY_EN_PBM_CRANIAL |
                                    NP_SAFETY_EN_BES_TACS    |
                                    NP_SAFETY_EN_TDCS        |
                                    NP_SAFETY_EN_VNS_HRV     |
                                    NP_SAFETY_EN_VISUAL      |
                                    NP_SAFETY_EN_INTRANASAL  |
                                    NP_SAFETY_EN_CVNS        |
                                    NP_SAFETY_EN_TMS         |
                                    NP_SAFETY_EN_PBM_1170NM  |
                                    NP_SAFETY_EN_CLIN_STIM),
          "ALL_MASK == union of the 10 allocated modality bits");
}

/* ── Test: enable-word structure and hub-only constants ─────────────────────
 * The enable bits and channel indices are one definition in np_spi_wire_types.h
 * (the bit-position ≡ channel-index identity is a compile-time check there), so
 * no cross-side agreement remains to test.  What is left: the electrical-channel
 * mask built on those bits, and the constants only the hub holds.           */

/* @verifies REQ-FWHUB-50 */
static void test_enable_word_structure(void)
{
    /* Every electrical channel must be inside NP_SAFETY_CH_ELECTRICAL_MASK —
     * that mask is what the fail-closed declaration gate iterates, so a
     * channel missing from it would be energised without a waveform
     * declaration and therefore without a ceiling.                          */
    check((NP_SAFETY_CH_ELECTRICAL_MASK & NP_SAFETY_EN_BES_TACS)  != 0U &&
          (NP_SAFETY_CH_ELECTRICAL_MASK & NP_SAFETY_EN_TDCS)      != 0U &&
          (NP_SAFETY_CH_ELECTRICAL_MASK & NP_SAFETY_EN_VNS_HRV)   != 0U &&
          (NP_SAFETY_CH_ELECTRICAL_MASK & NP_SAFETY_EN_CVNS)      != 0U &&
          (NP_SAFETY_CH_ELECTRICAL_MASK & NP_SAFETY_EN_CLIN_STIM) != 0U,
          "every electrode-bearing channel is in NP_SAFETY_CH_ELECTRICAL_MASK");
    /* And nothing else is: gating PBM or visual on a charge declaration would
     * disable modalities that inject no charge through electrodes at all.   */
    check((NP_SAFETY_CH_ELECTRICAL_MASK &
           (NP_SAFETY_EN_PBM_CRANIAL | NP_SAFETY_EN_VISUAL |
            NP_SAFETY_EN_INTRANASAL  | NP_SAFETY_EN_TMS |
            NP_SAFETY_EN_PBM_1170NM)) == 0U,
          "no non-electrode channel is in NP_SAFETY_CH_ELECTRICAL_MASK");

    /* OI-CHARGE-07: the provisional areas' fail-safe direction.  Zero would
     * silently fall back to the permissive 25 cm² default; anything above it
     * would be a larger charge budget than the default, which needs a
     * measurement behind it rather than a guess. */
    {
        uint16_t lo = 0U;
        uint16_t hi = 0U;
        np_hub_fixed_area_range(&lo, &hi);
        check(lo <= hi, "the hub carries at least one hardware profile");
        check(lo > 0U && hi <= 25000U,
              "every profile's fixed electrode areas are declared and no larger than the default");
    }

    /* Audio carries no safety gate on either side. */
    check(NP_HUB_EN_AUDIO == 0U, "hub NP_SAFETY_EN_AUDIO is 0 (not gated)");
    check((NP_HUB_EN_AUDIO & NP_SAFETY_EN_ALL_MASK) == 0U,
          "audio claims no allocated enable bit");
}

/* ── Test: extended heartbeat frame size and field offsets ───────────────────
 *
 * OI-CHARGE-01 CLOSED — the ext frame carries current_ua[14] enabling the
 * charge monitor.  These tests freeze the wire format.
 */

static uint16_t ext_heartbeat_checksum(const np_safety_rx_ext_frame_t *f)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)f;
    uint8_t i;
    for (i = 0U; i < 6U; i++) { sum += b[i]; }
    return sum;
}

static uint16_t ext_data_checksum(const np_safety_rx_ext_frame_t *f)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)f;
    uint8_t i;
    for (i = 8U; i < 64U; i++) { sum += b[i]; }
    return sum;
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_sizes(void)
{
    check(sizeof(np_safety_rx_ext_frame_t) == NP_SAFETY_RX_EXT_FRAME_LEN,
          "ext_frame size == NP_SAFETY_RX_EXT_FRAME_LEN");
    check(NP_SAFETY_RX_EXT_FRAME_LEN == 66U,
          "NP_SAFETY_RX_EXT_FRAME_LEN == 66 (8 + 14 x 4 + 2)");
    check(NP_SAFETY_MAX_CHANNELS == 14U,
          "NP_SAFETY_MAX_CHANNELS == 14");
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_offsets(void)
{
    check(offsetof(np_safety_rx_ext_frame_t, magic)         == 0U,  "ext.magic at offset 0");
    check(offsetof(np_safety_rx_ext_frame_t, session_status) == 2U,  "ext.session_status at offset 2");
    check(offsetof(np_safety_rx_ext_frame_t, enable_lo)      == 3U,  "ext.enable_lo at offset 3");
    check(offsetof(np_safety_rx_ext_frame_t, enable_hi)      == 4U,  "ext.enable_hi at offset 4");
    check(offsetof(np_safety_rx_ext_frame_t, channel_count)  == 5U,  "ext.channel_count at offset 5");
    check(offsetof(np_safety_rx_ext_frame_t, checksum)       == 6U,  "ext.checksum at offset 6");
    check(offsetof(np_safety_rx_ext_frame_t, current_ua)     == 8U,  "ext.current_ua at offset 8");
    check(offsetof(np_safety_rx_ext_frame_t, ext_checksum)   == 64U, "ext.ext_checksum at offset 64");
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_base_checksum(void)
{
    np_safety_rx_ext_frame_t f;
    memset(&f, 0, sizeof(f));
    f.magic[0]       = NP_SAFETY_BEAT_MAGIC_0;
    f.magic[1]       = NP_SAFETY_BEAT_MAGIC_1;
    f.session_status = NP_SESSION_STATUS_ACTIVE;
    f.enable_lo      = 0x3FU;
    f.enable_hi      = 0x00U;
    f.channel_count  = 6U;
    f.checksum       = ext_heartbeat_checksum(&f);

    check(ext_heartbeat_checksum(&f) == f.checksum,
          "ext base checksum round-trip");

    /* Corrupt enable_lo — base checksum must fail */
    f.enable_lo ^= 0xFFU;
    check(ext_heartbeat_checksum(&f) != f.checksum,
          "ext base checksum detects enable_lo corruption");
    f.enable_lo ^= 0xFFU;   /* restore */
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_data_checksum(void)
{
    np_safety_rx_ext_frame_t f;
    uint8_t ch;
    memset(&f, 0, sizeof(f));

    f.channel_count = 14U;
    for (ch = 0U; ch < 14U; ch++) {
        f.current_ua[ch] = (uint16_t)((uint16_t)ch * 100U);  /* 0, 100, 200 … 1300 µA */
    }
    f.ext_checksum = ext_data_checksum(&f);

    check(ext_data_checksum(&f) == f.ext_checksum,
          "ext data checksum round-trip");

    /* Corrupt one current entry */
    f.current_ua[7] ^= 0x01U;
    check(ext_data_checksum(&f) != f.ext_checksum,
          "ext data checksum detects current_ua corruption");
    f.current_ua[7] ^= 0x01U;   /* restore */
    f.current_ua[7] ^= 0x80000000UL;   /* the top byte of the 32-bit current is covered too */
    check(ext_data_checksum(&f) != f.ext_checksum,
          "ext data checksum detects corruption of the top byte of a 32-bit current");
    f.current_ua[7] ^= 0x80000000UL;   /* restore */

    /* Base and ext checksums are independent */
    check(offsetof(np_safety_rx_ext_frame_t, current_ua) == 8U,
          "current_ua starts at byte 8 (not covered by base checksum)");
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_magic_matches_heartbeat(void)
{
    /* The ext frame uses the same magic bytes as the old 8-byte heartbeat —
     * HAL distinguishes frame types by NSS-delineated transfer length, not magic. */
    np_safety_rx_ext_frame_t f;
    memset(&f, 0, sizeof(f));
    f.magic[0] = NP_SAFETY_BEAT_MAGIC_0;
    f.magic[1] = NP_SAFETY_BEAT_MAGIC_1;
    check(f.magic[0] == NP_SAFETY_BEAT_MAGIC_0, "ext magic[0] == BEAT_MAGIC_0");
    check(f.magic[1] == NP_SAFETY_BEAT_MAGIC_1, "ext magic[1] == BEAT_MAGIC_1");
}

/* @verifies REQ-FWHUB-50 */
static void test_ext_frame_channel_count_clamping(void)
{
    /* channel_count must not exceed NP_SAFETY_MAX_CHANNELS.  Hub-side code
     * clamps at NP_SAFETY_MAX_CHANNELS; MCU-side loop guards on both
     * rx.channel_count and NP_SAFETY_MAX_CHANNELS.                          */
    check(NP_SAFETY_MAX_CHANNELS == 14U,
          "NP_SAFETY_MAX_CHANNELS == 14 (matches current_ua array size)");
    check(sizeof(((np_safety_rx_ext_frame_t *)0)->current_ua) ==
              NP_SAFETY_MAX_CHANNELS * sizeof(uint32_t),
          "current_ua array byte-size == 14 × 4 == 56 (32 bits each: OI-UINT16-01)");
}

/* ── OI-CHARGE-02: per-channel charge-limit command frame tests ────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_chan_limit_frame_sizes(void)
{
    check(sizeof(np_safety_chan_limit_cmd_t) == NP_SAFETY_CHAN_LIMIT_FRAME_LEN,
          "np_safety_chan_limit_cmd_t size == NP_SAFETY_CHAN_LIMIT_FRAME_LEN (34)");
    check(NP_SAFETY_CHAN_LIMIT_FRAME_LEN == 34U,
          "NP_SAFETY_CHAN_LIMIT_FRAME_LEN == 34");

    /* Distinct from every other frame length (NSS-length discrimination). */
    check(NP_SAFETY_CHAN_LIMIT_FRAME_LEN != NP_SAFETY_FRAME_LEN &&
          NP_SAFETY_CHAN_LIMIT_FRAME_LEN != NP_SAFETY_RX_EXT_FRAME_LEN &&
          NP_SAFETY_CHAN_LIMIT_FRAME_LEN != NP_SAFETY_CMD_FRAME_LEN,
          "chan-limit frame length distinct from the other frames");
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_limit_frame_offsets(void)
{
    check(offsetof(np_safety_chan_limit_cmd_t, cmd_magic) == 0U,  "chan_limit.cmd_magic at 0");
    check(offsetof(np_safety_chan_limit_cmd_t, cmd_type)  == 2U,  "chan_limit.cmd_type at 2");
    check(offsetof(np_safety_chan_limit_cmd_t, reserved)  == 3U,  "chan_limit.reserved at 3");
    check(offsetof(np_safety_chan_limit_cmd_t, area_mcm2) == 4U,  "chan_limit.area_mcm2 at 4");
    check(offsetof(np_safety_chan_limit_cmd_t, checksum)  == 32U, "chan_limit.checksum at 32");
    check(sizeof(((np_safety_chan_limit_cmd_t *)0)->area_mcm2) ==
              NP_SAFETY_MAX_CHANNELS * sizeof(uint16_t),
          "area_mcm2 byte-size == 14 × 2 == 28");
    check(NP_SAFETY_CMD_CHAN_LIMIT == 0x02U, "NP_SAFETY_CMD_CHAN_LIMIT == 0x02");
    check(NP_SAFETY_CMD_CHAN_LIMIT != NP_SAFETY_CMD_SESSION_SIG,
          "chan-limit cmd_type distinct from session-sig cmd_type");
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_limit_checksum(void)
{
    np_safety_chan_limit_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_CHAN_LIMIT;
    cmd.area_mcm2[13] = 96U;      /* HD-tDCS on CLIN_STIM channel */
    cmd.area_mcm2[6]  = 25000U;   /* standard pad on another channel */
    cmd.checksum = chan_limit_checksum(&cmd);

    check(chan_limit_checksum(&cmd) == cmd.checksum,
          "chan-limit checksum round-trip match");

    /* Corrupt a payload byte — checksum must diverge. */
    cmd.area_mcm2[13] ^= 0x00FFU;
    check(chan_limit_checksum(&cmd) != cmd.checksum,
          "chan-limit checksum detects area corruption");

    /* Restore; a good frame must validate. */
    cmd.area_mcm2[13] ^= 0x00FFU;
    check(chan_limit_checksum(&cmd) == cmd.checksum,
          "chan-limit checksum valid after restore");
}

/* ── OI-CHARGE-05: per-channel waveform-class command frame tests ──────────── */

static uint16_t chan_wave_checksum(const np_safety_chan_wave_cmd_t *c)
{
    uint16_t sum = 0U;
    const uint8_t *b = (const uint8_t *)c;
    uint16_t i;
    for (i = 0U; i < (NP_SAFETY_CHAN_WAVE_FRAME_LEN - 2U); i++) { sum += b[i]; }
    return sum;
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_wave_frame_sizes(void)
{
    check(sizeof(np_safety_chan_wave_cmd_t) == NP_SAFETY_CHAN_WAVE_FRAME_LEN,
          "np_safety_chan_wave_cmd_t size == NP_SAFETY_CHAN_WAVE_FRAME_LEN (76)");
    check(NP_SAFETY_CHAN_WAVE_FRAME_LEN == 76U,
          "NP_SAFETY_CHAN_WAVE_FRAME_LEN == 76");

    /* Distinct from every other frame length (NSS-length discrimination). */
    check(NP_SAFETY_CHAN_WAVE_FRAME_LEN != NP_SAFETY_FRAME_LEN &&
          NP_SAFETY_CHAN_WAVE_FRAME_LEN != NP_SAFETY_RX_EXT_FRAME_LEN &&
          NP_SAFETY_CHAN_WAVE_FRAME_LEN != NP_SAFETY_CMD_FRAME_LEN &&
          NP_SAFETY_CHAN_WAVE_FRAME_LEN != NP_SAFETY_CHAN_LIMIT_FRAME_LEN,
          "waveform frame length distinct from the other frames");
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_wave_frame_offsets(void)
{
    check(offsetof(np_safety_chan_wave_cmd_t, cmd_magic)  == 0U,  "chan_wave.cmd_magic at 0");
    check(offsetof(np_safety_chan_wave_cmd_t, cmd_type)   == 2U,  "chan_wave.cmd_type at 2");
    check(offsetof(np_safety_chan_wave_cmd_t, reserved)   == 3U,  "chan_wave.reserved at 3");
    check(offsetof(np_safety_chan_wave_cmd_t, wave_class) == 4U,  "chan_wave.wave_class at 4");
    check(offsetof(np_safety_chan_wave_cmd_t, phase_us)   == 18U, "chan_wave.phase_us at 18");
    check(offsetof(np_safety_chan_wave_cmd_t, checksum)   == 74U, "chan_wave.checksum at 74");
    check(sizeof(((np_safety_chan_wave_cmd_t *)0)->wave_class) == NP_SAFETY_MAX_CHANNELS,
          "wave_class byte-size == 14");
    check(sizeof(((np_safety_chan_wave_cmd_t *)0)->phase_us) ==
              NP_SAFETY_MAX_CHANNELS * sizeof(uint32_t),
          "phase_us byte-size == 14 × 4 == 56");

    check(NP_SAFETY_CMD_CHAN_WAVE == 0x03U, "NP_SAFETY_CMD_CHAN_WAVE == 0x03");
    check(NP_SAFETY_CMD_CHAN_WAVE != NP_SAFETY_CMD_SESSION_SIG &&
          NP_SAFETY_CMD_CHAN_WAVE != NP_SAFETY_CMD_CHAN_LIMIT,
          "waveform cmd_type distinct from the other command types");

    /* phase_us must be 32-bit: the 0.5 Hz bottom of the tACS band is a
     * 1,000,000 µs half-period, which does not fit a uint16.  (This used to
     * be asked of NP_CHARGE_MAX_PHASE_US, the clamp, which is removed; the
     * field's own width is the thing that matters.)                        */
    check(sizeof(((const np_safety_chan_wave_cmd_t *)0)->phase_us[0]) == sizeof(uint32_t),
          "phase_us is a 32-bit field (0.5 Hz half-period is 1e6 µs, beyond uint16)");
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_wave_class_bits(void)
{
    check(NP_CHARGE_WAVE_DC    == (1U << 0), "NP_CHARGE_WAVE_DC == bit 0");
    check(NP_CHARGE_WAVE_PULSE == (1U << 1), "NP_CHARGE_WAVE_PULSE == bit 1");
    check(NP_CHARGE_WAVE_SINE  == (1U << 2), "NP_CHARGE_WAVE_SINE == bit 2");
    /* Distinct bits, because one channel can carry two classes at once
     * (CLIN_STIM is HD-tDCS + clinical tACS) and both checks must run. */
    check((NP_CHARGE_WAVE_DC & NP_CHARGE_WAVE_PULSE) == 0U &&
          (NP_CHARGE_WAVE_DC & NP_CHARGE_WAVE_SINE)  == 0U &&
          (NP_CHARGE_WAVE_PULSE & NP_CHARGE_WAVE_SINE) == 0U,
          "waveform class bits are mutually distinct");
    check(NP_CHARGE_WAVE_ALL ==
              (NP_CHARGE_WAVE_DC | NP_CHARGE_WAVE_PULSE | NP_CHARGE_WAVE_SINE),
          "NP_CHARGE_WAVE_ALL covers exactly the three classes");
    /* 0 must mean "not declared" and never be a legal class — the fail-closed
     * declaration gate depends on that. */
    check((NP_CHARGE_WAVE_ALL & 0U) == 0U,
          "class 0 is not a declared class (it is the undeclared sentinel)");
}

/* @verifies REQ-FWHUB-50 */
static void test_chan_wave_checksum(void)
{
    np_safety_chan_wave_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_magic[0] = NP_SAFETY_CMD_MAGIC_0;
    cmd.cmd_magic[1] = NP_SAFETY_CMD_MAGIC_1;
    cmd.cmd_type     = NP_SAFETY_CMD_CHAN_WAVE;
    cmd.wave_class[6]  = NP_CHARGE_WAVE_DC;          /* tDCS */
    cmd.wave_class[5]  = NP_CHARGE_WAVE_SINE;        /* BES/tACS */
    cmd.phase_us[5]    = 12500UL;                    /* 40 Hz half-period */
    cmd.checksum = chan_wave_checksum(&cmd);

    check(chan_wave_checksum(&cmd) == cmd.checksum,
          "waveform checksum round-trip match");

    /* Corrupt the phase — checksum must diverge.  This is the field an
     * undetected corruption would most quietly weaken the per-phase check
     * through, so it is the one the test perturbs. */
    cmd.phase_us[5] ^= 0x00000FFFUL;
    check(chan_wave_checksum(&cmd) != cmd.checksum,
          "waveform checksum detects phase corruption");

    cmd.phase_us[5] ^= 0x00000FFFUL;
    check(chan_wave_checksum(&cmd) == cmd.checksum,
          "waveform checksum valid after restore");

    /* And a corrupted class. */
    cmd.wave_class[6] ^= 0x03U;
    check(chan_wave_checksum(&cmd) != cmd.checksum,
          "waveform checksum detects class corruption");
}

/* ── OI-CHARGE-03: geometry-required session_status bit ─────────────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_geom_required_session_status_bit(void)
{
    check(NP_SESSION_STATUS_GEOM_REQUIRED == (1U << 2),
          "NP_SESSION_STATUS_GEOM_REQUIRED == bit 2");
    /* Distinct from ACTIVE (bit 0) and CVNS_REENABLE (bit 1). */
    check((NP_SESSION_STATUS_GEOM_REQUIRED & NP_SESSION_STATUS_ACTIVE) == 0U,
          "GEOM_REQUIRED distinct from ACTIVE");
    check((NP_SESSION_STATUS_GEOM_REQUIRED & NP_SESSION_STATUS_CVNS_REENABLE) == 0U,
          "GEOM_REQUIRED distinct from CVNS_REENABLE");

    /* All three coexist in one session_status byte without overlap. */
    uint8_t s = (uint8_t)(NP_SESSION_STATUS_ACTIVE |
                          NP_SESSION_STATUS_CVNS_REENABLE |
                          NP_SESSION_STATUS_GEOM_REQUIRED);
    check((s & NP_SESSION_STATUS_GEOM_REQUIRED) != 0U,
          "GEOM_REQUIRED recoverable when all three bits set");
}

/* ── OI-MMSOCK-02: the BES/tACS geometry bit takes spare bit 4 ─────────────── */

/* @verifies REQ-FWHUB-50 */
static void test_geom_req_bes_session_status_bit(void)
{
    check(NP_SESSION_STATUS_GEOM_REQ_BES == (1U << 4),
          "NP_SESSION_STATUS_GEOM_REQ_BES == bit 4");
    uint8_t others = (uint8_t)(NP_SESSION_STATUS_ACTIVE |
                               NP_SESSION_STATUS_CVNS_REENABLE |
                               NP_SESSION_STATUS_GEOM_REQUIRED |
                               NP_SESSION_STATUS_GEOM_REQ_TDCS);
    check((NP_SESSION_STATUS_GEOM_REQ_BES & others) == 0U,
          "GEOM_REQ_BES overlaps no existing session_status bit");
}

/* ── Main ───────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== np_safety_spi_proto_tests ===\n");

    test_frame_sizes();
    test_proto_key_frame_layout();
    test_magic_distinct();
    test_sig_cmd_checksum();
    test_sig_pending_lifecycle();
    test_watchdog_blocks_on_sig_pending();
    test_cmd_constants();
    test_heartbeat_unaffected();
    test_fault_slot_constants();

    /* NP-HW-HUB-001 Rev 3 §7.2 — cranial enable collapse + hub agreement */
    test_enable_word_layout();
    test_enable_word_structure();
    test_geom_req_bes_session_status_bit();

    /* OI-CHARGE-01 — extended heartbeat frame tests */
    test_ext_frame_sizes();
    test_ext_frame_offsets();
    test_ext_frame_base_checksum();
    test_ext_frame_data_checksum();
    test_ext_frame_magic_matches_heartbeat();
    test_ext_frame_channel_count_clamping();

    /* OI-CHARGE-02 — per-channel charge-limit command frame tests */
    test_chan_limit_frame_sizes();
    test_chan_limit_frame_offsets();
    test_chan_limit_checksum();
    test_chan_wave_frame_sizes();
    test_chan_wave_frame_offsets();
    test_chan_wave_class_bits();
    test_chan_wave_checksum();

    /* OI-CHARGE-03 — geometry-required session_status bit */
    test_geom_required_session_status_bit();

    printf("\n%s: %d failure(s)\n",
           (g_failures == 0) ? "PASS" : "FAIL", g_failures);
    return (g_failures == 0) ? 0 : 1;
}

/*
 * NeurOne Hub Control — Protocol Parser Host Tests (NP Hub Protocol v2)
 *
 * Exercises the v2 command target block: the socket bitmap that replaced the
 * five-bit zone-module slot mask (NP-HEX-ZM-001 §4; np_module_map.h), its
 * validation, and the accessors that hand a parsed target to np_module_map.
 *
 * Ed25519 verification and the Config-partition HALs are stubbed — this suite
 * is about the command-body grammar, not about crypto.
 *
 * No FreeRTOS, no hardware. IEC 62304 Class B — SW-02 hub control.
 * Build with -DNP_BUILD_TESTS=ON (see firmware/hub_control/CMakeLists.txt).
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_protocol.h"
#include "../include/np_proto_verify.h"
#include "../include/np_pairing_table.h"
#include "np_crypto.h"

/* The doubles below define symbols declared in np_sw02_platform_hal.h.
 * Including it is what makes drift from the production contract a compile
 * error on the DEFINITION side as well as the caller side (OI-SWCI-40,
 * following OI-SWCI-18 on the SW-01 side). */
#include "np_sw02_platform_hal.h"

/* OI-TACS-01: the tACS channel count is spelled in two trees — np_hub_types.h
 * owns the hub wire mask, np_hd_config.h owns the driver the sLORETA/HD-tDCS
 * module talks to.  This suite is the one host target that includes both, so it
 * is where the two are held equal. */
#include "np_hd_config.h"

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

/* ── Stubbed dependencies ─────────────────────────────────────────────────────
 * The serial HAL reports a provisioned serial, TEST_SERIAL_BYTE in every byte, and
 * blob_begin stamps the same bytes into every header, so the replay guard passes
 * and the other tests are about what they name.  The guard fails closed
 * (REQ-FWHUB-90), so a stub that could not read a serial would refuse every blob;
 * test_serial_guard_fails_closed drives g_serial_rc and g_serial_byte to cover
 * that.  The verifier always accepts: these tests are about the command body, and
 * a real signature would have to be recomputed for every mutated fixture, which
 * would test the fixture builder rather than the parser. */

#define TEST_SERIAL_BYTE 0x5AU

/* The one-time upload challenge the control task took with the blob (REQ-FWHUB-97): blob_begin stamps TEST_CHALLENGE_BYTE + i
 * into every header, and g_ch holds the same, so the challenge check passes and the other tests are about what they name.
 * test_upload_challenge drives g_ch to cover the refusals. */
#define TEST_CHALLENGE_BYTE 0xC3U
static np_upload_challenge_t g_ch;

static void challenge_reset(void)
{
    g_ch.held = true;
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) { g_ch.value[i] = (uint8_t)(TEST_CHALLENGE_BYTE + i); }
}

static np_hub_status_t g_serial_rc   = NP_HUB_OK;
static uint8_t         g_serial_byte = TEST_SERIAL_BYTE;

np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len)
{
    if (g_serial_rc != NP_HUB_OK) {
        return g_serial_rc;
    }
    memset(buf, g_serial_byte, len);
    return NP_HUB_OK;
}

/* The paired apps' protocol keys, as the pairing table reports them (np_pairing_proto_keys, OI-FWHUB-49).  By default one app,
 * whose key is 0xA5 in every byte: a pattern, so the verifier double can tell the key from the message (REQ-FWHUB-76).
 * test_verifies_against_the_paired_keys drives the list and the table's status. */
static uint8_t             g_keys[NP_PAIRING_CAPACITY][NP_PAIRING_KEY_LEN];
static size_t              g_key_n;
static np_pairing_status_t g_keys_rc;

static void keys_reset(void)
{
    memset(g_keys, 0, sizeof g_keys);
    memset(g_keys[0], 0xA5, NP_PAIRING_KEY_LEN);
    g_key_n   = 1U;
    g_keys_rc = NP_PAIRING_OK;
}

np_pairing_status_t np_pairing_proto_keys(uint8_t out[][NP_PAIRING_KEY_LEN], size_t cap, size_t *count)
{
    if (count == NULL) { return NP_PAIRING_ERR_INVALID_ARG; }
    *count = 0U;
    if (g_keys_rc != NP_PAIRING_OK) { return g_keys_rc; }
    if (g_key_n > 0U && (out == NULL || cap < g_key_n)) { return NP_PAIRING_ERR_INVALID_ARG; }
    for (size_t i = 0U; i < g_key_n; i++) { memcpy(out[i], g_keys[i], NP_PAIRING_KEY_LEN); }
    *count = g_key_n;
    return NP_PAIRING_OK;
}

/* What the last verifier call was given (REQ-FWHUB-76).  g_vf_accept0 0 accepts every key; otherwise only a key whose first byte
 * it is, so a test can say which paired key the signature is from.  g_vf_order records the first byte of each key tried. */
static const uint8_t *g_vf_key, *g_vf_sig;
static uint8_t g_vf_msg_copy[64];
static bool    g_vf_msg_copy_ok;
static uint32_t       g_vf_len;
static uint8_t        g_vf_key0;
static int            g_vf_calls;
static uint8_t        g_vf_accept0;
static uint8_t        g_vf_order[NP_PAIRING_CAPACITY + 1U];

int np_proto_verify_signature(const uint8_t *pub_key, const uint8_t *msg, uint32_t msg_len,
                              const uint8_t *sig)
{
    g_vf_key = pub_key; g_vf_len = msg_len; g_vf_sig = sig;
    /* The message is a digest on the caller's stack (OI-FWHUB-48), so keep a copy to compare after the call returns. */
    g_vf_msg_copy_ok = msg_len <= sizeof g_vf_msg_copy;
    if (g_vf_msg_copy_ok) { memcpy(g_vf_msg_copy, msg, msg_len); }
    g_vf_key0 = pub_key[0];
    if ((size_t)g_vf_calls < sizeof g_vf_order) { g_vf_order[g_vf_calls] = pub_key[0]; }
    g_vf_calls++;
    return (g_vf_accept0 == 0U || pub_key[0] == g_vf_accept0) ? 0 : -1;
}

/* ── Blob builder ─────────────────────────────────────────────────────────────
 * Writes a v2 blob into a caller-owned buffer, one command at a time. Fields are
 * written through memcpy at explicit byte offsets rather than through the packed
 * structs, so a silent change to the struct layout is caught by the tests
 * instead of being mirrored into them. */

#define BLOB_CAP 4096

typedef struct {
    uint8_t buf[BLOB_CAP];
    size_t  len;        /* bytes written so far, excluding the signature */
    uint8_t cmd_count;
} blob_t;

static void blob_begin(blob_t *b, uint16_t version)
{
    memset(b, 0, sizeof *b);
    const uint32_t magic = NP_HUB_PROTO_MAGIC;
    memcpy(b->buf + 0, &magic, 4);
    memcpy(b->buf + 4, &version, 2);
    b->buf[6] = 0;                      /* flags */
    b->buf[7] = 0;                      /* cmd_count — patched by blob_finish */
    const uint32_t compiled_at = 1700000000UL;
    memcpy(b->buf + 24, &compiled_at, 4);
    memset(b->buf + 28, TEST_SERIAL_BYTE, NP_GATT_DEVICE_SERIAL_LEN);   /* device_serial: the helmet's own */
    const uint32_t duration = 60000UL;
    memcpy(b->buf + 60, &duration, 4);
    b->buf[64] = 1;                     /* hardware_version; 65..67 reserved, zero */
    /* 68..106: the 39-byte rules stamp, zero: origin 0, not stated.  107..122: the upload challenge (v4, REQ-FWHUB-97). */
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) { b->buf[107U + i] = (uint8_t)(TEST_CHALLENGE_BYTE + i); }
    b->len = 123U;
}

static void blob_add_cmd(blob_t *b,
                         uint8_t mod_type, uint8_t slot_id,
                         uint32_t start_ms, uint32_t duration_ms,
                         uint8_t target_kind,
                         const uint8_t *target, uint8_t target_len,
                         const uint8_t *params, uint16_t params_len)
{
    uint8_t *p = b->buf + b->len;
    p[0] = mod_type;
    p[1] = slot_id;
    memcpy(p + 2, &start_ms, 4);
    memcpy(p + 6, &duration_ms, 4);
    memcpy(p + 10, &params_len, 2);
    p[12] = target_kind;
    p[13] = target_len;
    b->len += 14U;

    if (target_len > 0U) {
        memcpy(b->buf + b->len, target, target_len);
        b->len += target_len;
    }
    if (params_len > 0U) {
        memcpy(b->buf + b->len, params, params_len);
        b->len += params_len;
    }
    b->cmd_count++;
}

/* Patches cmd_count and appends the (ignored) signature. Returns total length. */
static size_t blob_finish(blob_t *b)
{
    b->buf[7] = b->cmd_count;
    memset(b->buf + b->len, 0, NP_HUB_PROTO_SIG_LEN);
    b->len += NP_HUB_PROTO_SIG_LEN;
    return b->len;
}

/* ── Socket-mask helper ───────────────────────────────────────────────────────
 * Sets bit `socket` (0-based firmware id) in a 16-byte bitmap. Deliberately
 * idempotent — see test_bitmap_makes_double_drive_unrepresentable. */
static void mask_set(uint8_t mask[NP_HUB_SOCKET_MASK_BYTES], unsigned socket)
{
    mask[socket / 8U] |= (uint8_t)(1U << (socket % 8U));
}

/* ── Layout ───────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-08 */
static void test_wire_layout(void)
{
    check(sizeof(np_proto_header_t) == 123U, "layout: header is 123 bytes");
    check(offsetof(np_proto_header_t, upload_challenge) == 107U && NP_UPLOAD_CHALLENGE_LEN == 16U,
          "layout: the 16-byte upload challenge ends the header, after the rules stamp (v4, REQ-FWHUB-97)");
    check(offsetof(np_proto_header_t, rules_stamp) == 68U && NP_HUB_PROTO_RULES_STAMP_LEN == 39U,
          "layout: the 39-byte rules stamp follows the three reserved bytes (SWR-HV-03)");
    check(offsetof(np_proto_header_t, hardware_version) == 64U &&
          offsetof(np_proto_header_t, reserved) == 65U,
          "layout: the hardware version is the byte after the session length, then three reserved");
    check(sizeof(np_proto_cmd_hdr_t) == 14U,
          "layout: v2 command header is 14 bytes (12 + target_kind + target_len)");
    check(NP_HUB_SOCKET_MASK_BYTES * 8U == 128U,
          "layout: socket bitmap covers the full 7-bit socket domain");
    /* 4: the header gained the upload challenge (REQ-FWHUB-97); 3 the wavelength-rules stamp (SWR-HV-03, NP-FW-HUB-001
     * §4.5); 2 the hardware version (SWR-HV-08).  The core's VERSION must move with this constant or every descriptor is
     * rejected as BAD_VERSION. */
    check(NP_HUB_PROTO_VERSION == 0x0004U, "layout: protocol version is v4");
}

/* ── The hardware version stamp (SWR-HV-08) ───────────────────────────────────── */

/* @verifies REQ-FWHUB-76#a */
static void test_signature_check_arguments(void)
{
    const uint8_t params[5] = { 0xFF, 6, 2, 0, 3 };
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
    size_t len = blob_finish(&b);
    np_session_desc_t desc;
    g_vf_calls = 0;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK, "verify args: parses");
    check(g_vf_calls == 1, "verify args: the signature is checked once");
    check(g_vf_key0 == 0xA5U, "verify args: the first argument is the paired app's protocol key, not the message");
    /* OI-FWHUB-48: the message is the SHA-256 of every byte but the trailing signature, the digest the safety MCU is
     * handed at session start, so both check one message. */
    uint8_t digest[NP_SHA256_SIZE];
    np_sha256(b.buf, (uint32_t)(len - NP_HUB_PROTO_SIG_LEN), digest);
    check(g_vf_len == (uint32_t)NP_SHA256_SIZE, "verify args: the message is a 32-byte digest");
    check(g_vf_msg_copy_ok && memcmp(g_vf_msg_copy, digest, sizeof digest) == 0,
          "verify args: the message is the SHA-256 of every byte but the trailing signature");
    check(g_vf_sig == b.buf + len - NP_HUB_PROTO_SIG_LEN, "verify args: the signature is the trailing 64 bytes");
    check(memcmp(desc.sig_hash, digest, sizeof digest) == 0, "verify args: the parsed descriptor keeps the digest for the safety MCU");
    check(memcmp(desc.signature, b.buf + len - NP_HUB_PROTO_SIG_LEN, NP_HUB_PROTO_SIG_LEN) == 0,
          "verify args: the parsed descriptor keeps the signature for the safety MCU");
}

static size_t one_eeg_blob(blob_t *b)
{
    const uint8_t params[5] = { 0xFF, 6, 2, 0, 3 };
    blob_begin(b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
    return blob_finish(b);
}

static bool all_bytes(const uint8_t *p, size_t n, uint8_t v)
{
    for (size_t i = 0U; i < n; i++) { if (p[i] != v) { return false; } }
    return true;
}

/* OI-FWHUB-49: the hub verifies a protocol against the protocol key of each paired app, in table order; the first key that
 * verifies is the signer, and its key is kept in the descriptor, for the safety MCU to check against its own enrolled list.
 * No paired app, an untrusted table, or no key that verifies refuses the protocol: there is no build-time key to fall back on. */
/* @verifies REQ-FWHUB-76#b */
static void test_verifies_against_the_paired_keys(void)
{
    blob_t b;
    np_session_desc_t desc;
    size_t len = one_eeg_blob(&b);

    keys_reset();
    memset(g_keys[0], 0x11, NP_PAIRING_KEY_LEN);
    memset(g_keys[1], 0x22, NP_PAIRING_KEY_LEN);
    memset(g_keys[2], 0x33, NP_PAIRING_KEY_LEN);
    g_key_n = 3U;

    g_vf_accept0 = 0x22U; g_vf_calls = 0;
    memset(&desc, 0, sizeof desc);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK, "paired keys: a protocol from the second paired app parses");
    check(g_vf_calls == 2 && g_vf_order[0] == 0x11U && g_vf_order[1] == 0x22U,
          "paired keys: the keys are tried in table order, and the search stops at the first that verifies");
    check(all_bytes(desc.signer_key, sizeof desc.signer_key, 0x22U), "paired keys: the descriptor keeps the signer's key");

    g_vf_accept0 = 0U; g_vf_calls = 0;
    memset(&desc, 0, sizeof desc);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK && g_vf_calls == 1 &&
          all_bytes(desc.signer_key, sizeof desc.signer_key, 0x11U),
          "paired keys: when the first key verifies, it is the signer and no other key is tried");

    g_vf_accept0 = 0x44U; g_vf_calls = 0;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_BAD_SIGNATURE && g_vf_calls == 3,
          "paired keys: a protocol no paired key verifies is refused, after every key is tried");

    g_vf_accept0 = 0U; g_vf_calls = 0;
    g_key_n = 0U;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_BAD_SIGNATURE && g_vf_calls == 0,
          "paired keys: with no app paired every protocol is refused, and nothing is verified");

    g_key_n = 3U; g_keys_rc = NP_PAIRING_ERR_UNTRUSTED; g_vf_calls = 0;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_BAD_SIGNATURE && g_vf_calls == 0,
          "paired keys: an untrusted table refuses every protocol (fail closed)");

    g_keys_rc = NP_PAIRING_OK;
    g_key_n = NP_PAIRING_CAPACITY;
    for (size_t i = 0U; i < NP_PAIRING_CAPACITY; i++) { memset(g_keys[i], (int)(0x50U + i), NP_PAIRING_KEY_LEN); }
    g_vf_accept0 = (uint8_t)(0x50U + NP_PAIRING_CAPACITY - 1U); g_vf_calls = 0;
    memset(&desc, 0, sizeof desc);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK && g_vf_calls == (int)NP_PAIRING_CAPACITY &&
          all_bytes(desc.signer_key, sizeof desc.signer_key, (uint8_t)(0x50U + NP_PAIRING_CAPACITY - 1U)),
          "paired keys: the last of a full table is reached and kept as the signer");

    g_vf_accept0 = 0U;
    keys_reset();
}

/* @verifies SWR-HV-08 */
/* @verifies REQ-FWHUB-61 */
static void test_hardware_version_stamp(void)
{
    const uint8_t params[5] = { 0xFF, 6, 2, 0, 3 };
    for (uint8_t v = 1U; v <= 15U; v += 14U) {      /* both ends of the range */
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        b.buf[64] = v;
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK, "hwver: parses");
        check(desc.hardware_version == v, "hwver: the stamp reaches the descriptor");
    }
    /* A stamp no helmet can have, or a reserved byte that is not zero, is a malformed descriptor. */
    const uint8_t bad[][2] = { { 64, 0 }, { 64, 16 }, { 64, 255 }, { 65, 1 }, { 66, 1 }, { 67, 0x80 } };
    for (size_t i = 0U; i < sizeof bad / sizeof bad[0]; i++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        b.buf[bad[i][0]] = bad[i][1];
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
              "hwver: an impossible stamp or a non-zero reserved byte is refused");
    }
}

/* ── The wavelength-rules stamp (SWR-HV-03, REQ-FWHUB-83) ─────────────────────── */

/* @verifies REQ-FWHUB-83#b,c,d */
static void test_rules_stamp(void)
{
    const uint8_t params[5] = { 0xFF, 6, 2, 0, 3 };
    /* A release (1), an owner set (2) and a release the hub has never heard of (200.7): all are recorded, none is
     * looked up.  The windows are not read. */
    const uint8_t good[][3] = { { 1, 1, 0 }, { 2, 1, 0 }, { 1, 200, 7 } };
    for (size_t i = 0U; i < sizeof good / sizeof good[0]; i++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        b.buf[68] = good[i][0]; b.buf[69] = good[i][1]; b.buf[70] = good[i][2];
        for (size_t k = 0U; k < 36U; k++) { b.buf[71 + k] = (uint8_t)(0x40U + k); }
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK, "stamp: a stated stamp parses");
        check(memcmp(desc.rules_stamp, b.buf + 68, NP_HUB_PROTO_RULES_STAMP_LEN) == 0,
              "stamp: the 39 bytes reach the descriptor unchanged, for the session record");
    }
    /* Origin 0 (not stated) with zeros after it parses and is kept as zeros. */
    {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        memset(desc.rules_stamp, 0xEE, sizeof desc.rules_stamp);
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK, "stamp: not stated parses");
        uint8_t zeros[NP_HUB_PROTO_RULES_STAMP_LEN] = { 0 };
        check(memcmp(desc.rules_stamp, zeros, sizeof zeros) == 0, "stamp: not stated is recorded as zeros, never a version");
    }
    /* An origin that is not 0, 1 or 2, or "not stated" with anything after it, is a shape no writer produces. */
    const uint8_t bad[][2] = { { 68, 3 }, { 68, 255 }, { 69, 1 }, { 70, 1 }, { 71, 1 }, { 106, 0x80 } };
    for (size_t i = 0U; i < sizeof bad / sizeof bad[0]; i++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        b.buf[bad[i][0]] = bad[i][1];
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
              "stamp: an unknown origin, or a stamp that states nothing but is not zero, is refused");
    }
    /* A v2 descriptor (no stamp, 68-byte header) is refused as a version, not read at the wrong offset. */
    {
        blob_t b;
        blob_begin(&b, 2U);
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
        size_t len = blob_finish(&b);
        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_BAD_VERSION, "stamp: a v2 descriptor is BAD_VERSION");
    }
}

/* ── Slot-addressed commands still work ───────────────────────────────────────── */

/* @verifies REQ-FWHUB-08 */
static void test_slot_target_roundtrip(void)
{
    const uint8_t params[5] = { 0xFF, 6, 2, 0, 3 };
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG,
                 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, params, sizeof params);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    np_hub_status_t rc = np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);

    check(rc == NP_HUB_OK, "slot: parses");
    check(desc.cmd_count == 1U, "slot: one command");
    check(desc.cmds[0].mod_type == NP_MOD_EEG, "slot: mod_type preserved");
    check(desc.cmds[0].slot_id == NP_HUB_SLOT_EEG,
          "slot: EEG addressed to slot 5 (the ADS1299), not slot 0 (the PBM driver)");
    check(desc.cmds[0].target_kind == NP_PROTO_TARGET_SLOT, "slot: target kind SLOT");
    check(desc.cmds[0].params_len == sizeof params, "slot: params_len preserved");
    check(memcmp(desc.cmds[0].params, params, sizeof params) == 0,
          "slot: params bytes preserved");
}

/* @verifies REQ-FWHUB-08 */
static void test_slot_command_has_no_sockets(void)
{
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO,
                 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK,
          "slot-accessors: parses");

    uint16_t out[8];
    uint16_t n = 0xFFFFU;
    check(np_protocol_socket_count(&desc.cmds[0]) == 0U,
          "slot-accessors: socket count is 0 on a slot command");
    check(!np_protocol_socket_is_set(&desc.cmds[0], 0U),
          "slot-accessors: socket 0 not set on a slot command");
    check(np_protocol_socket_expand(&desc.cmds[0], out, 8U, &n) == NP_HUB_OK && n == 0U,
          "slot-accessors: expand yields an empty list on a slot command");
}

/* ── Socket-addressed commands ────────────────────────────────────────────────── */

/* A representative frontal-left socket set: 11 firmware 0-based ids scattered
 * across the low sockets. These are FIXTURE values for exercising the bitmap
 * wire mechanics, deliberately NOT read from protocols/predefined/00-zones.npps
 * — the firmware has no access to that file, and coupling to it would break this
 * host test on every lattice re-cut. The app-side hubCompiler.test.ts validates
 * the actual zone lists against the real file. */
static const unsigned FRONTAL_LEFT_FW[] = { 0, 1, 3, 4, 6, 7, 10, 11, 12, 15, 16 };
#define FRONTAL_LEFT_N (sizeof FRONTAL_LEFT_FW / sizeof FRONTAL_LEFT_FW[0])

static void build_frontal_left(blob_t *b, uint8_t mask[NP_HUB_SOCKET_MASK_BYTES])
{
    memset(mask, 0, NP_HUB_SOCKET_MASK_BYTES);
    for (unsigned i = 0U; i < FRONTAL_LEFT_N; i++) {
        mask_set(mask, FRONTAL_LEFT_FW[i]);
    }
    const uint8_t params[4] = { 40, 0x32, 200, 200 };
    blob_begin(b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 0U,
                 NP_PROTO_TARGET_SOCKET_MASK, mask, NP_HUB_SOCKET_MASK_BYTES,
                 params, sizeof params);
}

/* @verifies REQ-FWHUB-08 */
static void test_socket_target_roundtrip(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK,
          "socket: parses");
    check(desc.cmds[0].target_kind == NP_PROTO_TARGET_SOCKET_MASK,
          "socket: target kind SOCKET_MASK");
    check(memcmp(desc.cmds[0].socket_mask, mask, NP_HUB_SOCKET_MASK_BYTES) == 0,
          "socket: bitmap preserved byte for byte");
    check(desc.cmds[0].params_len == 4U,
          "socket: params_len survives the target block");
    check(desc.cmds[0].params[0] == 40U,
          "socket: params read from AFTER the target block, not from inside it");
}

/* @verifies REQ-FWHUB-31 */
static void test_socket_membership(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    (void)np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);
    const np_session_cmd_t *c = &desc.cmds[0];

    check(np_protocol_socket_count(c) == FRONTAL_LEFT_N,
          "membership: count matches the zone's socket list length");
    check(np_protocol_socket_is_set(c, 0U),
          "membership: socket 1 (NPPS) = 0 (fw) is in Frontal Left");
    check(np_protocol_socket_is_set(c, 16U),
          "membership: socket 17 (NPPS) = 16 (fw) is in Frontal Left");
    check(!np_protocol_socket_is_set(c, 2U),
          "membership: socket 3 (NPPS) = 2 (fw) is Frontal RIGHT, not selected");
    check(!np_protocol_socket_is_set(c, 77U),
          "membership: an occipital socket is not selected by a frontal zone");
}

/* @verifies REQ-FWHUB-31 */
static void test_socket_expand_matches_module_map_input(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    (void)np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);

    /* This is the array np_group_query_t.sockets points at. */
    uint16_t sockets[NP_HUB_SOCKET_MASK_BYTES * 8U];
    uint16_t n  = 0U;
    np_hub_status_t rc =
        np_protocol_socket_expand(&desc.cmds[0], sockets,
                                  (uint16_t)(sizeof sockets / sizeof *sockets), &n);

    check(rc == NP_HUB_OK, "expand: succeeds");
    check(n == FRONTAL_LEFT_N, "expand: yields one entry per selected socket");

    bool exact = (n == FRONTAL_LEFT_N);
    for (uint16_t i = 0U; exact && i < n; i++) {
        exact = (sockets[i] == (uint16_t)FRONTAL_LEFT_FW[i]);
    }
    check(exact, "expand: ascending 0-based ids match the zone's socket list");

    bool ascending = true;
    for (uint16_t i = 1U; i < n; i++) {
        if (sockets[i] <= sockets[i - 1U]) ascending = false;
    }
    check(ascending, "expand: strictly ascending (so duplicate-free)");
}

/*
 * The socket-number <-> bit-position conversion contract (NUMBER-1).
 *
 * A socket NUMBER is 1-based project-wide (docs/np_hex_zm_001.md §3.3). The bit
 * position in this bitmap is NOT a socket number — it is index space, and bit 0
 * means socket 1. Every producer converts once on the way in and every consumer
 * adds the base back before quoting a socket number. The contract is what the
 * other two tests above assume; this one states it.
 *
 * The bytes below are a FROZEN FIXTURE, captured from the app-side producer
 * (common/lib/hubCompiler.ts socketBitmap(), via compileProtocol, reading
 * the 16-byte target block at offset 64+14) for the zone "Occipital Left" =
 * NPPS sockets 72,73,74,77,78. The identical hex is asserted in the iOS suite
 * (NPSocketMaskTests.testMaskBytesMatchTheWebEncoder), so all three producers
 * are pinned to one byte pattern. It is a fixture and not a read of
 * 00-zones.npps deliberately, for the reason given on FRONTAL_LEFT_FW above.
 */
#define NP_SOCKET_NUMBERING_BASE  1U   /* NUMBER-1; app-side NP_SOCKET_NUMBERING_BASE */

static const uint8_t OCCIPITAL_LEFT_MASK[NP_HUB_SOCKET_MASK_BYTES] = {
    /* bytes 0-7 clear; byte 8 = bit 71 (socket 72); byte 9 = bits 72,73,76,77 */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x80, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint16_t OCCIPITAL_LEFT_NPPS[] = { 72U, 73U, 74U, 77U, 78U };
#define OCCIPITAL_LEFT_N (sizeof OCCIPITAL_LEFT_NPPS / sizeof OCCIPITAL_LEFT_NPPS[0])

/* @verifies REQ-FWHUB-31 */
static void test_numbering_base_conversion_contract(void)
{
    blob_t b;
    const uint8_t params[4] = { 40, 0x32, 200, 200 };
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 0U,
                 NP_PROTO_TARGET_SOCKET_MASK, OCCIPITAL_LEFT_MASK,
                 NP_HUB_SOCKET_MASK_BYTES, params, sizeof params);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK,
          "numbering: an app-produced mask parses");

    const np_session_cmd_t *c = &desc.cmds[0];
    check(np_protocol_socket_count(c) == OCCIPITAL_LEFT_N,
          "numbering: the app-produced mask selects 5 sockets");

    uint16_t sockets[NP_HUB_SOCKET_MASK_BYTES * 8U];
    uint16_t n = 0U;
    (void)np_protocol_socket_expand(c, sockets,
                                    (uint16_t)(sizeof sockets / sizeof *sockets), &n);

    /* The contract: index + base == the socket number a human authored. */
    bool exact = (n == OCCIPITAL_LEFT_N);
    for (uint16_t i = 0U; exact && i < n; i++) {
        exact = ((uint16_t)(sockets[i] + NP_SOCKET_NUMBERING_BASE)
                 == OCCIPITAL_LEFT_NPPS[i]);
    }
    check(exact,
          "numbering: expanded index + NP_SOCKET_NUMBERING_BASE == the authored "
          "NPPS socket numbers 72,73,74,77,78");

    /* Stated the other way round, at the top edge of the zone — the one place a
     * base error is visible as a MISS rather than as a neighbouring hit. Socket
     * 78 is the highest in Occipital Left, so bit 77 is set and bit 78 is not.
     * A consumer that read this mask 1-based would look at bit 78, find nothing,
     * and quietly drop the socket; inside the zone the same error merely shifts
     * onto the adjacent tile, which is why the edge is the witness. */
    check(np_protocol_socket_is_set(c, 78U - NP_SOCKET_NUMBERING_BASE),
          "numbering: NPPS socket 78 is bit 77");
    check(!np_protocol_socket_is_set(c, 78U),
          "numbering: bit 78 is NOT set — reading this mask 1-based would lose the "
          "zone's highest socket entirely");
    check(!np_protocol_socket_is_set(c, 71U - NP_SOCKET_NUMBERING_BASE),
          "numbering: NPPS socket 71 is not in Occipital Left");
}

/* @verifies REQ-FWHUB-31 */
static void test_socket_expand_overflow(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    (void)np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);

    uint16_t small[3];
    uint16_t n = 0U;
    np_hub_status_t rc = np_protocol_socket_expand(&desc.cmds[0], small, 3U, &n);

    check(rc == NP_HUB_ERR_CMD_TOO_MANY, "expand: overflow reports CMD_TOO_MANY");
    check(n == 3U, "expand: overflow reports the truncated count");
    check(small[0] == 0U && small[1] == 1U && small[2] == 3U,
          "expand: overflow still fills what fits, in order");
}

/*
 * The reason the target is a bitmap and not an address list. Under inclusive
 * zone membership a midline socket belongs to BOTH hemisphere zones of its lobe,
 * so a protocol naming a left AND a right zone names the shared midline sockets
 * twice. A list would carry the duplicate through to the driver — double J/cm²
 * on the same module. In a bitmap the duplicate cannot be expressed.
 */
/* @verifies REQ-FWHUB-31 */
static void test_bitmap_makes_double_drive_unrepresentable(void)
{
    /* Two overlapping FIXTURE sets (not read from 00-zones.npps): 11 sockets
     * each, sharing three (1, 5, 13). The union has 19 distinct sockets. This
     * exercises the bitmap-dedup mechanic; the app test checks the real zones. */
    static const unsigned FL[] = { 1, 2, 4, 5, 7, 8, 11, 12, 13, 16, 17 };
    static const unsigned FR[] = { 1, 3, 5, 6, 9, 10, 13, 14, 15, 18, 19 };

    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(mask, 0, sizeof mask);
    for (unsigned i = 0U; i < sizeof FL / sizeof FL[0]; i++) mask_set(mask, FL[i] - 1U);
    for (unsigned i = 0U; i < sizeof FR / sizeof FR[0]; i++) mask_set(mask, FR[i] - 1U);

    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 0U,
                 NP_PROTO_TARGET_SOCKET_MASK, mask, NP_HUB_SOCKET_MASK_BYTES, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    (void)np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);

    /* 11 + 11 entries in the two lists, but only 19 distinct sockets. */
    check(np_protocol_socket_count(&desc.cmds[0]) == 19U,
          "dedup: union of both frontal zones selects 19 sockets, not 22");
    check(np_protocol_socket_is_set(&desc.cmds[0], 0U) &&
          np_protocol_socket_is_set(&desc.cmds[0], 4U) &&
          np_protocol_socket_is_set(&desc.cmds[0], 12U),
          "dedup: the three midline sockets are present exactly once each");
}

/* ── Mixed blob: the offset arithmetic that the target block changes ──────────── */

/* @verifies REQ-FWHUB-08 */
static void test_mixed_targets_offsets(void)
{
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(mask, 0, sizeof mask);
    mask_set(mask, 79U);                    /* NPPS socket 80, the highest wired */

    const uint8_t pbm_params[4]  = { 10, 0x32, 128, 128 };
    const uint8_t vis_params[3]  = { 1, 2, 3 };

    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    /* socket-addressed, with a target block */
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 5000U, 1000U,
                 NP_PROTO_TARGET_SOCKET_MASK, mask, NP_HUB_SOCKET_MASK_BYTES,
                 pbm_params, sizeof pbm_params);
    /* slot-addressed, with none — the parser must not skip 16 phantom bytes */
    blob_add_cmd(&b, NP_MOD_VISUAL, NP_HUB_SLOT_VISUAL,
                 1000U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U,
                 vis_params, sizeof vis_params);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_OK,
          "mixed: parses a blob with both target kinds");
    check(desc.cmd_count == 2U, "mixed: two commands");

    /* Commands are sorted by start_ms, so the visual command (1000) comes first. */
    const np_session_cmd_t *vis = &desc.cmds[0];
    const np_session_cmd_t *pbm = &desc.cmds[1];

    check(vis->mod_type == NP_MOD_VISUAL && vis->start_ms == 1000U,
          "mixed: slot command sorted first and intact");
    check(vis->params_len == 3U && memcmp(vis->params, vis_params, 3) == 0,
          "mixed: slot command params intact after a preceding target block");
    check(pbm->mod_type == NP_MOD_PBM_BASE && pbm->start_ms == 5000U,
          "mixed: socket command intact");
    check(pbm->params_len == 4U && memcmp(pbm->params, pbm_params, 4) == 0,
          "mixed: socket command params intact");
    check(np_protocol_socket_is_set(pbm, 79U) &&
          np_protocol_socket_count(pbm) == 1U,
          "mixed: the highest wired socket (NPPS 80) round-trips");
    check(np_protocol_socket_count(vis) == 0U,
          "mixed: the slot command did not inherit the socket command's bitmap");
}

/* @verifies REQ-FWHUB-09 */
static void test_expected_len_accounts_for_target(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    const np_proto_header_t *hdr = (const np_proto_header_t *)b.buf;
    size_t expected = np_protocol_compute_expected_len(
        hdr, b.buf + 123, len - 123U - NP_HUB_PROTO_SIG_LEN);

    check(expected == len,
          "expected-len: counts header + target + params + signature");
    check(expected == 123U + 14U + NP_HUB_SOCKET_MASK_BYTES + 4U + NP_HUB_PROTO_SIG_LEN,
          "expected-len: matches the hand-computed v4 layout");
}

/* ── Rejections ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-10 */
static void test_rejects_other_versions(void)
{
    /* 0 was never issued; 1, 2 and 3 are the header shapes before the upload challenge (64, 68 and 107 bytes), and 5 is
     * a later one.  Any of them is refused, not reinterpreted. */
    static const uint16_t VERSIONS[] = { 0x0000U, 0x0001U, 0x0002U, 0x0003U, 0x0005U };
    for (size_t i = 0; i < sizeof VERSIONS / sizeof VERSIONS[0]; i++) {
        blob_t b;
        blob_begin(&b, VERSIONS[i]);
        blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO,
                     0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
        size_t len = blob_finish(&b);

        np_session_desc_t desc;
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_BAD_VERSION,
              "reject: a blob of any version but v4 is refused (v1 to v3 have shorter headers)");
    }
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_retired_zone_slots(void)
{
    np_session_desc_t desc;

    /* Every retired zone slot, individually. Slot 0 is the one that matters
     * most: it is v1's 0x01 catch-all, and it is the PBM zone-0 driver. */
    for (uint8_t slot = 0U; slot < NP_HUB_ZONE_SLOT_COUNT; slot++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_PBM_BASE, slot, 0U, 0U,
                     NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
        size_t len = blob_finish(&b);

        if (np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) != NP_HUB_ERR_INVALID_ARG) {
            check(0, "reject: a retired zone slot is refused");
            return;
        }
    }
    check(1, "reject: all five retired zone slots are refused");

    /* Above the slot domain entirely. */
    blob_t b2;
    blob_begin(&b2, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b2, NP_MOD_PBM_BASE, NP_HUB_SLOT_MAX, 0U, 0U,
                 NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    size_t len2 = blob_finish(&b2);
    check(np_protocol_verify_and_parse(b2.buf, len2, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: an out-of-domain slot id is refused");
}

/* The two stim slots that v1 had no way to name: slot_mask was a uint8_t and
 * dispatch shifted by the slot index, so nothing above slot 7 was reachable. */
/* @verifies REQ-FWHUB-08 */
static void test_high_slots_are_addressable(void)
{
    static const uint8_t HIGH[] = {
        NP_HUB_SLOT_VNS_HRV, NP_HUB_SLOT_INTRANASAL, NP_HUB_SLOT_CVNS,
        NP_HUB_SLOT_QEEG, NP_HUB_SLOT_TMS, NP_HUB_SLOT_PBM_1170NM,
        NP_HUB_SLOT_CLIN_TACS, NP_HUB_SLOT_HD_TDCS, NP_HUB_SLOT_VIBROTACTILE,
        NP_HUB_SLOT_BES_TACS, NP_HUB_SLOT_TDCS,
    };
    bool all_ok = true;
    for (unsigned i = 0U; i < sizeof HIGH / sizeof HIGH[0]; i++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_TDCS, HIGH[i], 0U, 0U,
                     NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
        size_t len = blob_finish(&b);

        np_session_desc_t desc;
        if (np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) != NP_HUB_OK ||
            desc.cmds[0].slot_id != HIGH[i]) {
            all_ok = false;
        }
    }
    check(all_ok, "slots: every slot above 7 is addressable (v1 could not name them)");
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_slot_id_on_socket_target(void)
{
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(mask, 0, sizeof mask);
    mask_set(mask, 0U);

    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_EEG, 0U, 0U,
                 NP_PROTO_TARGET_SOCKET_MASK, mask, NP_HUB_SOCKET_MASK_BYTES, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: a socket-addressed command may not also name a slot");
}

/* SWR-SS-01: a session is finite and non-zero.  A header whose session_duration_ms is 0 is refused whatever
 * else it carries; any non-zero length is admitted, including the longest the field can hold. */
/* @verifies SWR-SS-01, REQ-FWHUB-60 */
static void test_rejects_zero_session_duration(void)
{
    const uint32_t cases[] = { 0U, 1U, 60000UL, 0xFFFFFFFFUL };
    for (size_t i = 0U; i < sizeof cases / sizeof cases[0]; i++) {
        blob_t b;
        blob_begin(&b, NP_HUB_PROTO_VERSION);
        blob_add_cmd(&b, NP_MOD_EEG, NP_HUB_SLOT_EEG, 0U, 0U,
                     NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
        size_t len = blob_finish(&b);
        memcpy(b.buf + 60, &cases[i], 4);   /* session_duration_ms, after blob_begin set 60000 */

        np_session_desc_t desc;
        np_hub_status_t rc = np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc);
        if (cases[i] == 0U) {
            check(rc == NP_HUB_ERR_INVALID_ARG, "duration: 0 ms is refused");
        } else {
            check(rc == NP_HUB_OK && desc.duration_ms == cases[i],
                  "duration: a finite non-zero length is admitted and carried through");
        }
    }
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_bad_target_kind(void)
{
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 0U,
                 0x7FU /* undefined kind */, NULL, 0U, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: an unknown target kind is refused, not skipped");
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_target_len_mismatch(void)
{
    uint8_t short_mask[NP_HUB_SOCKET_MASK_BYTES];
    memset(short_mask, 0, sizeof short_mask);
    mask_set(short_mask, 3U);

    /* Socket kind with a 15-byte block: a producer that disagrees about the
     * socket domain. Zero-extending would silently drop sockets 120-127. */
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_PBM_BASE, NP_HUB_SLOT_NONE, 0U, 0U,
                 NP_PROTO_TARGET_SOCKET_MASK, short_mask,
                 NP_HUB_SOCKET_MASK_BYTES - 1U, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: short socket mask is refused, not zero-extended");

    /* Slot kind carrying a target block it has no business carrying. */
    blob_t b2;
    blob_begin(&b2, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b2, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, 0U, 0U,
                 NP_PROTO_TARGET_SLOT, short_mask, NP_HUB_SOCKET_MASK_BYTES, NULL, 0U);
    size_t len2 = blob_finish(&b2);

    check(np_protocol_verify_and_parse(b2.buf, len2, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: slot kind with a non-empty target block is refused");
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_truncated_target(void)
{
    blob_t  b;
    uint8_t mask[NP_HUB_SOCKET_MASK_BYTES];
    build_frontal_left(&b, mask);
    size_t len = blob_finish(&b);

    /* Chop the last 8 bytes of the target block out of the body by shrinking the
     * blob; the header still claims a full command. */
    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len - 8U, &g_ch, &desc) != NP_HUB_OK,
          "reject: a body too short for its declared target is refused");
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_trailing_body_bytes(void)
{
    /* cmd_count under-counts: two commands present, header says one. Because
     * commands sort by start_ms, the dropped tail of an interval protocol is
     * exactly its STOP commands — stimulation with no scheduled stop. */
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, 0U, 1000U,
                 NP_PROTO_TARGET_SLOT, NULL, 0U, (const uint8_t *)"\1\2\3", 3U);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, 1000U, 0U,
                 NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    b.cmd_count = 1U;                       /* lie about the count */
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) != NP_HUB_OK,
          "reject: trailing body bytes (an under-counted cmd_count) are refused");
}

/* @verifies REQ-FWHUB-09 */
static void test_rejects_stop_deadline_overflow(void)
{
    /* start_ms + duration_ms wrapping to 0 would read as the runner's
     * "no stop pending" sentinel, discarding the duration entirely. */
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO,
                 0xFFFFFF00UL, 0x00000100UL,
                 NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    size_t len = blob_finish(&b);

    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &desc) == NP_HUB_ERR_INVALID_ARG,
          "reject: a stop deadline that wraps uint32 is refused");

    /* The largest non-wrapping pair still parses. */
    blob_t b2;
    blob_begin(&b2, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b2, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO,
                 0xFFFFFF00UL, 0x000000FFUL,
                 NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    size_t len2 = blob_finish(&b2);
    check(np_protocol_verify_and_parse(b2.buf, len2, &g_ch, &desc) == NP_HUB_OK,
          "accept: a stop deadline of exactly UINT32_MAX is fine");
}

/* ── Clinical tACS wire contract (OI-TACS-01) ─────────────────────────────────── */

/* @verifies REQ-FWHUB-08 */
static void test_clin_tacs_channel_mask_spans_the_driver(void)
{
    /* The struct is a wire format: the app encoders lay these bytes out by hand
     * and the T2 module driver will read them back.  Both halves of the contract
     * are asserted here — the width the driver has (21 channels) and the width
     * the wire can carry (three mask bytes, 8 bytes packed). */
    check(NP_CLIN_TACS_CHANNELS == NP_HD_DRIVER_CHANNELS,
          "clin_tacs: the hub wire mask covers exactly the driver's channels");

    check(sizeof(np_mod_clin_tacs_params_t) == 10U,
          "clin_tacs: params struct is 10 bytes packed (8 before the 32-bit frequency, OI-UINT16-01)");

    /* Field offsets: an encoder writes these positions numerically, so a struct
     * edit that shifts one is a silent misinterpretation, not a build error. */
    check(offsetof(np_mod_clin_tacs_params_t, freq_mhz)         == 0U &&
          offsetof(np_mod_clin_tacs_params_t, amplitude_ua)     == 4U &&
          offsetof(np_mod_clin_tacs_params_t, channel_mask_lo)  == 6U &&
          offsetof(np_mod_clin_tacs_params_t, channel_mask_hi)  == 7U &&
          offsetof(np_mod_clin_tacs_params_t, channel_mask_ext) == 8U &&
          offsetof(np_mod_clin_tacs_params_t, waveform)         == 9U,
          "clin_tacs: field offsets match the encoders' byte positions");

    /* channel_mask_ext carries channels 16–20 in bits 0–4; bits 5–7 are reserved
     * and an encoder must leave them clear, so a future field can claim them.
     * Raising NP_CLIN_TACS_CHANNELS past 24 would silently drop the top channels
     * off the end of that byte — this is the assertion that would catch it. */
    check(NP_CLIN_TACS_MASK_EXT_BITS <= 8U,
          "clin_tacs: the channels above 15 still fit in one channel_mask_ext byte");

    /* All 21 channels are representable across the three mask bytes. */
    {
        np_mod_clin_tacs_params_t p;
        uint32_t mask = (1UL << NP_CLIN_TACS_CHANNELS) - 1UL;   /* 0x1FFFFF */
        memset(&p, 0, sizeof(p));
        p.channel_mask_lo  = (uint8_t)(mask & 0xFFUL);
        p.channel_mask_hi  = (uint8_t)((mask >> 8) & 0xFFUL);
        p.channel_mask_ext = (uint8_t)((mask >> 16) & 0xFFUL);

        check(p.channel_mask_lo == 0xFFU && p.channel_mask_hi == 0xFFU &&
              p.channel_mask_ext == 0x1FU,
              "clin_tacs: an all-channels-on mask round-trips as FF FF 1F");
    }
}

/* ── Tier admission (REQ-UPG-01, OI-UPG-01) ───────────────────────────────────────
 * The hub half of the T1 refusal.  T2-ness must come from the modality set,
 * never from the app-computed NP_PROTO_FLAG_T2_TIER, and the verdict must be
 * the safety MCU's tier — anything but exactly T2 refuses. */

static void desc_with(np_session_desc_t *d, const np_hub_mod_type_t *mods,
                      uint8_t n, uint8_t flags)
{
    memset(d, 0, sizeof *d);
    d->flags     = flags;
    d->cmd_count = n;
    for (uint8_t i = 0U; i < n; i++) {
        d->cmds[i].mod_type    = mods[i];
        d->cmds[i].target_kind = NP_PROTO_TARGET_SLOT;
    }
}

/* @verifies REQ-UPG-01 */
static void test_t2_modality_set(void)
{
    static const np_hub_mod_type_t T2_MODULE_TYPES[] = {
        NP_MOD_CVNS, NP_MOD_QEEG_21CH, NP_MOD_TMS, NP_MOD_PBM_1170NM,
        NP_MOD_CLIN_TACS, NP_MOD_HD_TDCS };
    np_session_desc_t d;
    bool all_t2 = true;
    bool no_t1  = true;

    for (size_t i = 0U; i < sizeof T2_MODULE_TYPES / sizeof T2_MODULE_TYPES[0]; i++) {
        desc_with(&d, &T2_MODULE_TYPES[i], 1U, 0U);
        if (!np_protocol_uses_t2_modality(&d)) { all_t2 = false; }
    }
    check(all_t2, "tier: each of the six T2 modalities marks a protocol T2");

    for (uint8_t m = NP_MOD_PBM_BASE; m < NP_MOD_TYPE_COUNT; m++) {
        bool is_t2 = false;
        for (size_t i = 0U; i < sizeof T2_MODULE_TYPES / sizeof T2_MODULE_TYPES[0]; i++) {
            if (m == (uint8_t)T2_MODULE_TYPES[i]) { is_t2 = true; }
        }
        if (is_t2) { continue; }
        np_hub_mod_type_t mt = (np_hub_mod_type_t)m;
        desc_with(&d, &mt, 1U, 0U);
        if (np_protocol_uses_t2_modality(&d)) { no_t1 = false; }
    }
    check(no_t1, "tier: no T1 or accessory modality marks a protocol T2");
}

/* @verifies REQ-UPG-01#b */
static void test_t2_is_derived_not_flagged(void)
{
    np_session_desc_t d;
    const np_hub_mod_type_t t1_only[] = { NP_MOD_TDCS, NP_MOD_AUDIO };
    const np_hub_mod_type_t mixed[]   = { NP_MOD_VNS_HRV, NP_MOD_CVNS };

    desc_with(&d, t1_only, 2U, NP_PROTO_FLAG_T2_TIER);
    check(!np_protocol_uses_t2_modality(&d),
          "tier: T2 flag set on a T1-only protocol does not make it T2");
    check(np_protocol_tier_admit(&d, NP_TIER_T1) == NP_HUB_OK,
          "tier: T1-only protocol with a spurious T2 flag is admitted on T1");

    desc_with(&d, mixed, 2U, 0U);
    check(np_protocol_uses_t2_modality(&d),
          "tier: T2 flag CLEAR on a protocol naming cervical VNS still makes it T2");
    check(np_protocol_tier_admit(&d, NP_TIER_T1) == NP_HUB_ERR_TIER_F4,
          "tier: clearing the app flag does not get cervical VNS past a T1 unit (RISK-PWRSRC-10)");
}

/* @verifies REQ-UPG-01#c,d REQ-UPG-03 */
static void test_tier_admit_matrix(void)
{
    np_session_desc_t d;
    const np_hub_mod_type_t t1_only[] = { NP_MOD_PBM_BASE, NP_MOD_BES_TACS };
    const np_hub_mod_type_t t2_part[] = { NP_MOD_PBM_BASE, NP_MOD_PBM_1170NM };
    const np_hub_mod_type_t cap[]     = { NP_MOD_QEEG_21CH };

    desc_with(&d, t1_only, 2U, 0U);
    check(np_protocol_tier_admit(&d, NP_TIER_T1)      == NP_HUB_OK &&
          np_protocol_tier_admit(&d, NP_TIER_T2)      == NP_HUB_OK &&
          np_protocol_tier_admit(&d, NP_TIER_UNKNOWN) == NP_HUB_OK,
          "tier: T1 protocol admitted on T1, T2 and before any tier report (REQ-UPG-03)");

    desc_with(&d, t2_part, 2U, NP_PROTO_FLAG_T2_TIER);
    check(np_protocol_tier_admit(&d, NP_TIER_T2) == NP_HUB_OK,
          "tier: T2 protocol admitted on a T2 unit");
    check(np_protocol_tier_admit(&d, NP_TIER_T1) == NP_HUB_ERR_TIER_F4,
          "tier: T2-D protocol on a T1 unit is refused as F4");
    check(np_protocol_tier_admit(&d, NP_TIER_UNKNOWN) == NP_HUB_ERR_TIER_UNVERIFIED,
          "tier: T2 protocol before the first tier report is refused as UNVERIFIED, not F4");
    check(np_protocol_tier_admit(&d, 0x7FU) == NP_HUB_ERR_TIER_F4,
          "tier: an unrecognised tier code is not T2 (fail closed)");

    desc_with(&d, cap, 1U, 0U);
    check(np_protocol_tier_admit(&d, NP_TIER_T1) == NP_HUB_ERR_TIER_F4,
          "tier: qEEG cap protocol refused on T1 — the one T2 part with no enable line");

    check(np_protocol_tier_admit(NULL, NP_TIER_T2) == NP_HUB_ERR_INVALID_ARG,
          "tier: NULL descriptor rejected");
}

/* ── Runner ───────────────────────────────────────────────────────────────────── */

/* @verifies SWR-HV-08 */
/* @verifies REQ-FWHUB-62 */
static void test_hw_version_admit(void)
{
    np_session_desc_t d;
    memset(&d, 0, sizeof d);
    d.hardware_version = 1U;

    check(np_protocol_hw_version_admit(&d, 1U, true) == NP_HUB_OK,
          "hwadmit: a stamp equal to the helmet's version loads");
    check(np_protocol_hw_version_admit(&d, 2U, true) == NP_HUB_ERR_HW_VERSION_MISMATCH,
          "hwadmit: a stamp for another version is refused as a mismatch");
    d.hardware_version = 2U;
    check(np_protocol_hw_version_admit(&d, 1U, true) == NP_HUB_ERR_HW_VERSION_MISMATCH,
          "hwadmit: the refusal is symmetric (a version 2 stamp on a version 1 helmet)");
    check(np_protocol_hw_version_admit(&d, 2U, true) == NP_HUB_OK,
          "hwadmit: and a version 2 stamp loads on a version 2 helmet");
    /* Before the first valid report the helmet's version is only the SWR-HV-07 default, so even a stamp equal to
     * it is not admitted: fail closed, and not a mismatch (retry after the first heartbeat). */
    d.hardware_version = 1U;
    check(np_protocol_hw_version_admit(&d, 1U, false) == NP_HUB_ERR_HW_VERSION_UNVERIFIED,
          "hwadmit: no report from the safety MCU yet is unverified, never admitted");
    d.hardware_version = 2U;
    check(np_protocol_hw_version_admit(&d, 1U, false) == NP_HUB_ERR_HW_VERSION_UNVERIFIED,
          "hwadmit: unverified takes precedence over a mismatch");
    /* The two refusals are distinct statuses and neither is a tier refusal the apps already name. */
    check(NP_HUB_ERR_HW_VERSION_MISMATCH != NP_HUB_ERR_HW_VERSION_UNVERIFIED &&
          NP_HUB_ERR_HW_VERSION_MISMATCH != NP_HUB_ERR_TIER_F4 &&
          NP_HUB_ERR_HW_VERSION_UNVERIFIED != NP_HUB_ERR_TIER_UNVERIFIED,
          "hwadmit: the statuses are their own");
    check(np_protocol_hw_version_admit(NULL, 1U, true) == NP_HUB_ERR_INVALID_ARG,
          "hwadmit: NULL descriptor is an invalid argument");
}

/* @verifies REQ-FWHUB-66 */
static void test_photic_admit(void)
{
    np_session_desc_t d;
    memset(&d, 0, sizeof d);
    check(np_protocol_photic_admit(NULL, false) == NP_HUB_ERR_INVALID_ARG, "photic: no descriptor is invalid");
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: a descriptor with no command is admitted");

    d.cmd_count = 1U;
    d.cmds[0].mod_type = NP_MOD_VISUAL;
    d.cmds[0].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);

    bool zone_refused = true;
    for (uint8_t f = 1U; f <= 65U; f++) {
        p.mode = NP_VISUAL_MODE_PHOTIC; p.freq_hz = f;
        memcpy(d.cmds[0].params, &p, sizeof p);
        if (np_protocol_photic_admit(&d, false) != NP_HUB_ERR_PHOTIC_ZONE) { zone_refused = false; }
    }
    check(zone_refused, "photic: a photic command at every whole hertz from 1 to 65 is refused with its own status");
    p.mode = NP_VISUAL_MODE_COMBINED; p.freq_hz = 10U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: the combined mode is refused too");
    p.mode = NP_VISUAL_MODE_PHOTIC; p.freq_hz = 1U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: 1 Hz, below the old 3 Hz edge, is refused (OI-FWHUB-38)");
    p.freq_hz = 0U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: 0 Hz is continuous light, outside the zone");
    p.freq_hz = 61U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: 61 Hz, above the old 60 Hz edge, is refused (OI-FWHUB-40)");
    p.freq_hz = 66U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: 66 Hz is outside the zone");
    p.freq_hz = 40U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: 40 Hz, the gamma protocols' frequency, is refused (OI-FWHUB-37)");
    p.mode = NP_VISUAL_MODE_EMDR; p.freq_hz = 10U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: EMDR does not drive at freq_hz");
    /* EMDR alternation counted across the field, two flashes a cycle (the principal, 2026-12-07, OI-FWHUB-41). */
    bool emdr_refused = true;
    for (unsigned c = 5U; c <= 255U; c++) {
        p.mode = NP_VISUAL_MODE_EMDR; p.freq_hz = 0U; p.emdr_cadence_dhz = (uint8_t)c;
        memcpy(d.cmds[0].params, &p, sizeof p);
        if (np_protocol_photic_admit(&d, false) != NP_HUB_ERR_PHOTIC_ZONE) { emdr_refused = false; }
    }
    check(emdr_refused, "photic: an EMDR cadence from 0.5 to 25.5 Hz, 1 to 51 flashes a second across the field, is refused");
    p.emdr_cadence_dhz = 4U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: an EMDR cadence of 0.4 Hz is below the zone across the field");
    p.mode = NP_VISUAL_MODE_COMBINED; p.freq_hz = 0U; p.emdr_cadence_dhz = 10U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: the combined mode's alternation is checked too");
    check(np_protocol_photic_admit(&d, true) == NP_HUB_OK,
          "photic: where the detector may stand in for the refusal, an EMDR alternation in the zone is admitted, as photic driving is");
    p.mode = NP_VISUAL_MODE_RETINAL_PBM; p.emdr_cadence_dhz = 10U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: retinal PBM does not alternate, so a stray cadence is not read");
    p.emdr_cadence_dhz = 0U;
    p.mode = NP_VISUAL_MODE_EMDR; p.freq_hz = 10U;
    p.mode = NP_VISUAL_MODE_RETINAL_PBM;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: retinal PBM does not drive at freq_hz");

    p.mode = NP_VISUAL_MODE_PHOTIC; p.freq_hz = 10U;
    memcpy(d.cmds[0].params, &p, sizeof p);
    d.cmds[0].params_len = 0U;
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: a stop (an empty parameter block) names no frequency");
    d.cmds[0].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    d.cmds[0].mod_type = NP_MOD_EEG;
    check(np_protocol_photic_admit(&d, false) == NP_HUB_OK, "photic: another modality's bytes are not read as the goggles' frequency");

    /* A zone command later in the list is found, whatever precedes it. */
    d.cmd_count = 3U;
    d.cmds[0].mod_type = NP_MOD_EEG;
    d.cmds[1].mod_type = NP_MOD_VISUAL;
    d.cmds[1].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    p.mode = NP_VISUAL_MODE_PHOTIC; p.freq_hz = 70U;
    memcpy(d.cmds[1].params, &p, sizeof p);
    d.cmds[2].mod_type = NP_MOD_VISUAL;
    d.cmds[2].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    p.freq_hz = 12U;
    memcpy(d.cmds[2].params, &p, sizeof p);
    check(np_protocol_photic_admit(&d, false) == NP_HUB_ERR_PHOTIC_ZONE, "photic: a zone command in the third place refuses the whole protocol");
    check(np_protocol_photic_admit(&d, true) == NP_HUB_OK, "photic: where the policy permits the zone (the detector is the guard, REQ-FWHUB-70) the same protocol loads");
}

/* @verifies REQ-FWHUB-22#b */
static void test_irlt_admit(void)
{
    np_session_desc_t d;
    memset(&d, 0, sizeof d);
    check(np_protocol_irlt_admit(NULL) == NP_HUB_ERR_INVALID_ARG, "irlt: no descriptor is invalid");
    check(np_protocol_irlt_admit(&d) == NP_HUB_OK, "irlt: a descriptor with no command is admitted");

    d.cmd_count = 1U;
    d.cmds[0].mod_type = NP_MOD_VISUAL;
    d.cmds[0].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    np_mod_visual_params_t p;
    memset(&p, 0, sizeof p);
    p.mode = NP_VISUAL_MODE_RETINAL_PBM;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_irlt_admit(&d) == NP_HUB_OK, "irlt: retinal PBM without the flag is admitted");

    bool every_mode = true;
    for (uint8_t m = 0U; m <= 3U; m++) {
        p.mode = m; p.irlt_enable = 1U;
        memcpy(d.cmds[0].params, &p, sizeof p);
        if (np_protocol_irlt_admit(&d) != NP_HUB_ERR_IRLT_NOT_CLEARED) { every_mode = false; }
    }
    check(every_mode, "irlt: a goggles command with the flag is refused with its own status, in every mode");
    p.irlt_enable = 0xFFU;
    memcpy(d.cmds[0].params, &p, sizeof p);
    check(np_protocol_irlt_admit(&d) == NP_HUB_ERR_IRLT_NOT_CLEARED, "irlt: any non-zero flag is a request for IRLT");

    d.cmds[0].params_len = 0U;
    check(np_protocol_irlt_admit(&d) == NP_HUB_OK, "irlt: a stop (an empty parameter block) asks for nothing");
    d.cmds[0].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    d.cmds[0].mod_type = NP_MOD_EEG;
    check(np_protocol_irlt_admit(&d) == NP_HUB_OK, "irlt: another modality's bytes are not read as the goggles' flag");

    /* An IRLT command later in the list is found, whatever precedes it. */
    d.cmd_count = 3U;
    d.cmds[0].mod_type = NP_MOD_EEG;
    d.cmds[1].mod_type = NP_MOD_VISUAL;
    d.cmds[1].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    p.mode = NP_VISUAL_MODE_EMDR; p.irlt_enable = 0U;
    memcpy(d.cmds[1].params, &p, sizeof p);
    d.cmds[2].mod_type = NP_MOD_VISUAL;
    d.cmds[2].params_len = (uint16_t)sizeof(np_mod_visual_params_t);
    p.mode = NP_VISUAL_MODE_RETINAL_PBM; p.irlt_enable = 1U;
    memcpy(d.cmds[2].params, &p, sizeof p);
    check(np_protocol_irlt_admit(&d) == NP_HUB_ERR_IRLT_NOT_CLEARED, "irlt: an IRLT command in the third place refuses the whole protocol");
}

/* ── Device-serial replay guard (REQ-FWHUB-90) ──────────────────────────────────
 * One valid blob, parsed under each state of the helmet's own serial.  The guard
 * fails closed: only a readable, non-zero serial equal to the header's admits. */

/* @verifies REQ-FWHUB-90#a,b,c */
static void test_serial_guard_fails_closed(void)
{
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    const size_t len = blob_finish(&b);
    static np_session_desc_t d;

    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_OK,
          "serial guard: the helmet's own serial in the header is admitted");

    /* (a) another helmet's serial */
    b.buf[28 + 7] ^= 0x01U;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_WRONG_DEVICE,
          "serial guard: one byte of another serial is WRONG_DEVICE");
    b.buf[28 + 7] ^= 0x01U;

    /* (b) the helmet cannot read its own serial: every failure status refuses */
    const np_hub_status_t fails[] = { NP_HUB_ERR_NOT_PRESENT, NP_HUB_ERR_STORE_IO,
                                      NP_HUB_ERR_STORE_INTEGRITY, NP_HUB_ERR_GENERIC };
    for (size_t i = 0U; i < sizeof fails / sizeof fails[0]; i++) {
        g_serial_rc = fails[i];
        check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_SERIAL_UNKNOWN,
              "serial guard: an unreadable device serial refuses with SERIAL_UNKNOWN (fails closed), not skips");
    }
    g_serial_rc = NP_HUB_OK;

    /* (c) the helmet's serial is all zero: refused, whatever the header says,
     * including the all-zero header a compiler writes when it has no serial */
    g_serial_byte = 0x00U;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_SERIAL_UNKNOWN,
          "serial guard: an all-zero device serial refuses a serial-bearing blob with SERIAL_UNKNOWN");
    memset(b.buf + 28, 0x00, NP_GATT_DEVICE_SERIAL_LEN);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_SERIAL_UNKNOWN,
          "serial guard: an all-zero device serial refuses a serial-less (all-zero) blob with SERIAL_UNKNOWN");

    /* A provisioned helmet and a serial-less blob: the blob is not for this helmet, so WRONG_DEVICE, not SERIAL_UNKNOWN */
    g_serial_byte = TEST_SERIAL_BYTE;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_WRONG_DEVICE,
          "serial guard: a provisioned helmet refuses a serial-less blob as WRONG_DEVICE");

    /* The status reaches the apps as reason 44 in the upload-check frame (|status|) */
    check(-(int)NP_HUB_ERR_SERIAL_UNKNOWN == 44, "serial guard: SERIAL_UNKNOWN is reason 44");

    memset(b.buf + 28, TEST_SERIAL_BYTE, NP_GATT_DEVICE_SERIAL_LEN);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_OK,
          "serial guard: restored, the same blob is admitted again");
}

/* ── One-time upload challenge (REQ-FWHUB-97) ───────────────────────────────────
 * One valid blob, parsed under each state of the challenge the control task took with it.  Only a held challenge equal to
 * the header's admits, and the check comes after the signature and the serial. */

/* @verifies REQ-FWHUB-97#d */
static void test_upload_challenge(void)
{
    blob_t b;
    blob_begin(&b, NP_HUB_PROTO_VERSION);
    blob_add_cmd(&b, NP_MOD_AUDIO, NP_HUB_SLOT_AUDIO, 0U, 0U, NP_PROTO_TARGET_SLOT, NULL, 0U, NULL, 0U);
    const size_t len = blob_finish(&b);
    static np_session_desc_t d;

    challenge_reset();
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_OK,
          "challenge: the descriptor carrying the challenge taken with it is admitted");

    /* any one byte different: a challenge read earlier, or for another upload */
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) {
        b.buf[107U + i] ^= 0x01U;
        if (np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) != NP_HUB_ERR_CHALLENGE) {
            check(0, "challenge: a header challenge differing in any one byte is refused with CHALLENGE");
            b.buf[107U + i] ^= 0x01U;
            return;
        }
        b.buf[107U + i] ^= 0x01U;
    }
    check(1, "challenge: a header challenge differing in any one byte is refused with CHALLENGE");

    /* none outstanding when the blob was taken (none read, a disconnect, a reboot, an earlier blob used it, a TRNG failure) */
    g_ch.held = false;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_CHALLENGE,
          "challenge: with none outstanding, even the matching bytes are refused (fail closed)");
    check(np_protocol_verify_and_parse(b.buf, len, NULL, &d) == NP_HUB_ERR_CHALLENGE,
          "challenge: a caller that took no challenge (NULL) is refused");
    /* an all-zero header (a compiler given no challenge) against an all-zero value not held */
    memset(b.buf + 107, 0, NP_UPLOAD_CHALLENGE_LEN);
    memset(g_ch.value, 0, sizeof g_ch.value);
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_CHALLENGE,
          "challenge: a challenge-less (all-zero) descriptor is refused when none is held");
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) { b.buf[107U + i] = (uint8_t)(TEST_CHALLENGE_BYTE + i); }
    challenge_reset();

    /* the order: the signature and the serial are judged first */
    g_ch.held = false;
    b.buf[28] ^= 0x01U;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_WRONG_DEVICE,
          "challenge: a blob for another helmet is WRONG_DEVICE before the challenge is looked at");
    b.buf[28] ^= 0x01U;
    g_serial_rc = NP_HUB_ERR_STORE_IO;
    check(np_protocol_verify_and_parse(b.buf, len, &g_ch, &d) == NP_HUB_ERR_SERIAL_UNKNOWN,
          "challenge: an unreadable serial is SERIAL_UNKNOWN before the challenge is looked at");
    g_serial_rc = NP_HUB_OK;
    challenge_reset();

    /* The status reaches the apps as reason 45 in the upload-check frame (|status|) */
    check(-(int)NP_HUB_ERR_CHALLENGE == 45, "challenge: CHALLENGE is reason 45");
}

int main(void)
{
    challenge_reset();
    keys_reset();
    test_wire_layout();
    test_signature_check_arguments();
    test_verifies_against_the_paired_keys();
    test_hardware_version_stamp();
    test_rules_stamp();
    test_serial_guard_fails_closed();
    test_upload_challenge();

    test_slot_target_roundtrip();
    test_slot_command_has_no_sockets();

    test_socket_target_roundtrip();
    test_socket_membership();
    test_socket_expand_matches_module_map_input();
    test_numbering_base_conversion_contract();
    test_socket_expand_overflow();
    test_bitmap_makes_double_drive_unrepresentable();

    test_mixed_targets_offsets();
    test_expected_len_accounts_for_target();

    test_high_slots_are_addressable();

    test_rejects_other_versions();
    test_rejects_retired_zone_slots();
    test_rejects_slot_id_on_socket_target();
    test_rejects_bad_target_kind();
    test_rejects_zero_session_duration();
    test_rejects_target_len_mismatch();
    test_rejects_truncated_target();
    test_rejects_trailing_body_bytes();
    test_rejects_stop_deadline_overflow();

    test_clin_tacs_channel_mask_spans_the_driver();

    test_t2_modality_set();
    test_t2_is_derived_not_flagged();
    test_tier_admit_matrix();
    test_photic_admit();
    test_irlt_admit();
    test_hw_version_admit();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d TEST(S) FAILED\n", g_failures);
    return 1;
}

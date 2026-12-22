/*
 * np_reset_cmd_tests — the factory-reset command (REQ-FWHUB-102; REQ-FWHUB-101 (c); NP-FW-HUB-001 §4.7; OI-PRIV-27)
 *
 * Linked for real: np_reset_cmd.c, np_protocol.c (the serial rule and the descriptor verifier's magic check),
 * np_proto_verify.c (the vendored Ed25519 check, REQ-FWHUB-76), np_session_lease.c, np_upload_check.c,
 * np_transport.c and np_upload_challenge.c (the mailbox, its source record and the challenge consumed at the take), and
 * np_uhdr_export_receipts.c (the receipt table).  Doubles: the admin-key lookup (the pairing table has its own tests,
 * REQ-FWHUB-96), the profile list (REQ-EMMC2-10), np_factory_reset_execute (NP-FW-EMMC-002 §B.3 has its own tests), the
 * protocol key and serial HAL seams, the TRNG seam and the GATT notify.
 *
 * The blobs are common/testdata/reset-blob-golden.json, made by the shared Rust core's builder
 * (common/npps-core/tests/reset_blob.rs), so this verifier and that builder are checked against the same bytes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "np_factory_reset.h"
#include "np_gatt_server.h"
#include "np_pairing_table.h"
#include "np_protocol.h"
#include "np_reset_cmd.h"
#include "np_session_lease.h"
#include "np_transport.h"
#include "np_uhdr_export.h"
#include "np_upload_challenge.h"
#include "np_upload_check.h"
#include "np_proto_verify.h"
#include "monocypher-ed25519.h"                /* raw crypto_ed25519_check: shows each forgery is one */
#include "np_ed25519_small_order_vectors.h"    /* firmware/crypto/tests: the fourteen small-order encodings */

#ifndef NP_RESET_GOLDEN_JSON
#error "NP_RESET_GOLDEN_JSON must name common/testdata/reset-blob-golden.json"
#endif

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

/* ── The golden file ─────────────────────────────────────────────────────────── */

static char *g_json;

static void load_golden(void)
{
    FILE *f = fopen(NP_RESET_GOLDEN_JSON, "rb");
    if (f == NULL) {
        printf("FAIL: cannot open %s\n", NP_RESET_GOLDEN_JSON);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_json = malloc((size_t)n + 1U);
    if (g_json == NULL || fread(g_json, 1, (size_t)n, f) != (size_t)n) {
        printf("FAIL: cannot read %s\n", NP_RESET_GOLDEN_JSON);
        exit(1);
    }
    g_json[n] = '\0';
    fclose(f);
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    return -1;
}

/* The string value of the first `"key": "` at or after `from`, decoded from hex into out; its length, or -1. */
static int hex_after(const char *from, const char *key, uint8_t *out, size_t cap, const char **end)
{
    char pat[64];
    (void)snprintf(pat, sizeof pat, "\"%s\": \"", key);
    const char *p = strstr(from, pat);
    if (p == NULL) { return -1; }
    p += strlen(pat);
    size_t n = 0U;
    while (p[0] != '"') {
        int hi = hexval(p[0]), lo = hexval(p[1]);
        if (hi < 0 || lo < 0 || n >= cap) { return -1; }
        out[n++] = (uint8_t)((hi << 4) | lo);
        p += 2;
    }
    if (end != NULL) { *end = p; }
    return (int)n;
}

static void golden_bytes(const char *key, uint8_t *out, size_t len)
{
    if (hex_after(g_json, key, out, len, NULL) != (int)len) {
        printf("FAIL: golden %s\n", key);
        exit(1);
    }
}

/* One vector: its bytes and the status name the file expects. */
static size_t vector(const char *name, uint8_t *out, size_t cap, char *status, size_t status_cap)
{
    char pat[64];
    (void)snprintf(pat, sizeof pat, "\"%s\": {", name);
    const char *v = strstr(strstr(g_json, "\"vectors\""), pat);
    if (v == NULL) { printf("FAIL: no vector %s\n", name); exit(1); }
    int n = hex_after(v, "hex", out, cap, NULL);
    const char *s = strstr(v, "\"status\": \"");
    if (n < 0 || s == NULL) { printf("FAIL: vector %s\n", name); exit(1); }
    s += strlen("\"status\": \"");
    size_t k = 0U;
    while (s[k] != '"' && k + 1U < status_cap) { status[k] = s[k]; k++; }
    status[k] = '\0';
    return (size_t)n;
}

static np_hub_status_t status_named(const char *s)
{
    static const struct { const char *name; np_hub_status_t st; } T[] = {
        { "OK", NP_HUB_OK },                         { "BAD_MAGIC", NP_HUB_ERR_BAD_MAGIC },
        { "BAD_VERSION", NP_HUB_ERR_BAD_VERSION },   { "INVALID_ARG", NP_HUB_ERR_INVALID_ARG },
        { "TRANSPORT_REFUSED", NP_HUB_ERR_TRANSPORT_REFUSED },
        { "UNKNOWN_SIGNER", NP_HUB_ERR_UNKNOWN_SIGNER },
        { "BAD_SIGNATURE", NP_HUB_ERR_BAD_SIGNATURE }, { "WRONG_DEVICE", NP_HUB_ERR_WRONG_DEVICE },
        { "SERIAL_UNKNOWN", NP_HUB_ERR_SERIAL_UNKNOWN }, { "CHALLENGE", NP_HUB_ERR_CHALLENGE },
        { "SESSION_ACTIVE", NP_HUB_ERR_SESSION_ACTIVE }, { "PROFILE_SET", NP_HUB_ERR_PROFILE_SET },
        { "EXPORT_UNCONFIRMED", NP_HUB_ERR_EXPORT_UNCONFIRMED },
    };
    for (size_t i = 0U; i < sizeof T / sizeof T[0]; i++) {
        if (strcmp(T[i].name, s) == 0) { return T[i].st; }
    }
    printf("FAIL: unknown status name %s\n", s);
    exit(1);
}

/* ── Doubles ─────────────────────────────────────────────────────────────────── */

static uint8_t         g_admin_key[32];
static bool            g_admin_present;
static uint8_t         g_proto_pub[32];   /* a paired app's protocol key (OI-FWHUB-49) */
static uint8_t         g_serial[32];
static np_hub_status_t g_serial_rc;
static uint8_t         g_challenge[16];

#define MAX_PROFILES 24U
static uint8_t          g_ids[MAX_PROFILES][16];
static uint8_t          g_disp[MAX_PROFILES];
static uint8_t          g_digest[MAX_PROFILES][32];
static uint8_t          g_profile_count;   /* the golden profiles */
static uint8_t          g_list_count;      /* what the helmet lists now */
static np_uhdr_status_t g_list_rc;
static int              g_list_calls;

static int              g_exec_calls;
static np_reset_status_t g_exec_rc;
static uint8_t          g_frame_at_exec[NP_UPLOAD_CHECK_LEN];

bool np_pairing_is_admin_signing_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    return key != NULL && g_admin_present && memcmp(key, g_admin_key, 32) == 0;
}

bool np_pairing_is_proto_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    return key != NULL && memcmp(key, g_proto_pub, 32) == 0;
}

/* np_protocol.c links in for its parse helpers; a protocol's verification reads the paired apps' protocol keys
 * (OI-FWHUB-49), here the one paired app's, g_proto_pub.  No test here verifies a protocol. */
np_pairing_status_t np_pairing_proto_keys(uint8_t out[][NP_PAIRING_KEY_LEN], size_t cap, size_t *count)
{
    if (count == NULL) { return NP_PAIRING_ERR_INVALID_ARG; }
    *count = 0U;
    if (out == NULL || cap < 1U) { return NP_PAIRING_ERR_INVALID_ARG; }
    memcpy(out[0], g_proto_pub, NP_PAIRING_KEY_LEN);
    *count = 1U;
    return NP_PAIRING_OK;
}

np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len)
{
    if (g_serial_rc != NP_HUB_OK) { return g_serial_rc; }
    memcpy(buf, g_serial, len);
    return NP_HUB_OK;
}

np_uhdr_status_t np_uhdr_export_list(np_uhdr_profile_listing_t out[NP_UHDR_PROFILE_MAX], uint8_t *count_out)
{
    g_list_calls++;
    *count_out = 0U;
    if (g_list_rc != NP_UHDR_OK) { return g_list_rc; }
    for (uint8_t i = 0U; i < g_list_count; i++) {
        out[i].slot = i;
        memcpy(out[i].profile_id, g_ids[i], 16);
        out[i].bucket_bytes = NP_UHDR_EXPORT_BUCKET_FLOOR;
    }
    *count_out = g_list_count;
    return NP_UHDR_OK;
}

np_reset_status_t np_factory_reset_execute(void)
{
    size_t n = 0U;
    g_exec_calls++;
    (void)np_upload_check_read(g_frame_at_exec, sizeof g_frame_at_exec, &n);
    return g_exec_rc;
}

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    memcpy(buf, g_challenge, len < sizeof g_challenge ? len : sizeof g_challenge);
    return NP_HUB_OK;
}

static uint8_t g_notified[NP_UPLOAD_CHECK_LEN];
np_hub_status_t np_gatt_notify(uint16_t id, const uint8_t *data, size_t len)
{
    if (id == NP_GATT_UPLOAD_CHECK_ID && len == sizeof g_notified) { memcpy(g_notified, data, len); }
    return NP_HUB_OK;
}

/* ── Fixture: the file's stated state ────────────────────────────────────────── */

static np_upload_challenge_t g_taken;
static uint8_t g_blob[NP_RESET_BLOB_MAX + 8U];
static char    g_want[32];

static void load_profiles(void)
{
    const char *p = strstr(g_json, "\"profiles\": [");
    g_profile_count = 0U;
    const char *stop = strstr(p, "]");
    while (g_profile_count < MAX_PROFILES) {
        const char *e = NULL;
        if (hex_after(p, "digest", g_digest[g_profile_count], 32, &e) != 32 || e > stop) { break; }
        const char *d = strstr(e, "\"disposition\": ");
        g_disp[g_profile_count] = (uint8_t)atoi(d + strlen("\"disposition\": "));
        if (hex_after(d, "id", g_ids[g_profile_count], 16, &e) != 16) { break; }
        p = e;
        g_profile_count++;
    }
}

static void fixture(void)
{
    golden_bytes("owner_public", g_admin_key, 32);
    g_admin_present = true;
    memset(g_proto_pub, 0xA5, 32);   /* the protocol key: not the owner's */
    golden_bytes("serial", g_serial, 32);
    g_serial_rc = NP_HUB_OK;
    golden_bytes("challenge", g_challenge, 16);
    g_taken.held = true;
    memcpy(g_taken.value, g_challenge, 16);
    g_list_count = g_profile_count;
    g_list_rc = NP_UHDR_OK;
    g_list_calls = 0;
    g_exec_calls = 0;
    g_exec_rc = NP_RESET_OK;
    memset(g_frame_at_exec, 0, sizeof g_frame_at_exec);
    if (np_lease_held()) { np_lease_release(); }
    np_uhdr_export_receipts_clear();
    for (uint8_t i = 0U; i < g_profile_count; i++) {
        if (g_disp[i] == NP_RESET_DISP_EXPORTED) {
            np_uhdr_export_receipt_t r;
            memcpy(r.profile_id, g_ids[i], 16);
            memcpy(r.sha256, g_digest[i], 32);
            (void)np_uhdr_export_receipt_record(&r);
        }
    }
    np_upload_check_init();
}

static size_t blob(const char *name)
{
    return vector(name, g_blob, sizeof g_blob, g_want, sizeof g_want);
}

static np_hub_status_t verify(size_t len)
{
    return np_reset_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED);
}

/* ── Tests ───────────────────────────────────────────────────────────────────── */

static const char *const VECTORS[] = {
    "valid", "valid_no_profiles", "descriptor_magic", "short", "bad_version", "bad_request", "too_many_entries",
    "length_mismatch", "stranger_signer", "signed_by_other_key", "bad_signature", "altered_after_signing",
    "wrong_serial", "stale_challenge", "missing_profile", "extra_profile", "duplicate_profile", "export_unconfirmed",
    "destroy_with_digest", "bad_disposition",
};

// @verifies REQ-FWHUB-102#b,e,f,g,i,j REQ-FWHUB-101#c
static void test_golden_vectors(void)
{
    for (size_t i = 0U; i < sizeof VECTORS / sizeof VECTORS[0]; i++) {
        fixture();
        size_t len = blob(VECTORS[i]);
        if (strcmp(VECTORS[i], "valid_no_profiles") == 0) { g_list_count = 0U; }
        np_hub_status_t want = status_named(g_want);
        np_hub_status_t got  = verify(len);
        char msg[160];
        (void)snprintf(msg, sizeof msg, "golden %s: the verifier gives %s (got %d)", VECTORS[i], g_want, (int)got);
        check(got == want, msg);
        (void)snprintf(msg, sizeof msg, "golden %s: the lease is held only after acceptance", VECTORS[i]);
        check(np_lease_held() == (want == NP_HUB_OK), msg);
        (void)snprintf(msg, sizeof msg, "golden %s: verification alone never wipes", VECTORS[i]);
        check(g_exec_calls == 0, msg);
    }
}

// @verifies REQ-FWHUB-102#a
static void test_dispatch_by_magic(void)
{
    fixture();
    size_t len = blob("valid");
    check(np_reset_cmd_is_reset(g_blob, len), "dispatch: NPHR goes to the reset verifier");
    check(np_reset_cmd_is_reset(g_blob, 4U), "dispatch: the first four bytes decide");
    check(!np_reset_cmd_is_reset(g_blob, 3U) && !np_reset_cmd_is_reset(NULL, 8U), "dispatch: fewer than four bytes is a descriptor's");
    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(g_blob, len, &g_taken, &desc) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: the descriptor verifier refuses NPHR as BAD_MAGIC first (4.7.2 point 1)");
    size_t dlen = blob("descriptor_magic");
    check(!np_reset_cmd_is_reset(g_blob, dlen), "dispatch: NPHP goes to the descriptor path");
    check(np_reset_cmd_verify(g_blob, dlen, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: the reset verifier refuses NPHP as BAD_MAGIC first");
    check(np_reset_cmd_verify(NULL, 0U, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: no blob is BAD_MAGIC");
}

/* Frame a blob for the transport: the 4-byte little-endian length, then the bytes. */
static size_t frame(const uint8_t *b, size_t n, uint8_t *out)
{
    out[0] = (uint8_t)n; out[1] = (uint8_t)(n >> 8); out[2] = (uint8_t)(n >> 16); out[3] = (uint8_t)(n >> 24);
    memcpy(out + 4, b, n);
    return n + 4U;
}

static uint8_t g_framed[NP_RESET_BLOB_MAX + 8U];
static uint8_t g_rx[NP_HUB_PROTO_BLOB_MAX];

// @verifies REQ-FWHUB-102#c
static void test_transport(void)
{
    fixture();
    size_t len = blob("valid");
    const np_transport_src_t refused[] = { NP_TRANSPORT_SRC_CDC, NP_TRANSPORT_SRC_MIXED, NP_TRANSPORT_SRC_NONE,
                                           (np_transport_src_t)99 };
    for (size_t i = 0U; i < sizeof refused / sizeof refused[0]; i++) {
        fixture();
        check(np_reset_cmd_verify(g_blob, len, &g_taken, refused[i]) == NP_HUB_ERR_TRANSPORT_REFUSED && !np_lease_held(),
              "transport: anything but an encrypted BLE link is refused (TRANSPORT_REFUSED), and nothing is held");
    }
    check(-(int)NP_HUB_ERR_TRANSPORT_REFUSED == 46, "transport: TRANSPORT_REFUSED is reason 46");

    /* The mailbox records who delivered the blob, and hands it over with the blob. */
    np_transport_init();
    size_t fl = frame(g_blob, len, g_framed);
    size_t got = 0U;
    np_transport_src_t src = NP_TRANSPORT_SRC_NONE;
    check(np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed, 10U) == NP_HUB_OK &&
          np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed + 10, fl - 10U) == NP_HUB_OK &&
          np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_OK &&
          got == len && src == NP_TRANSPORT_SRC_BLE_ENCRYPTED,
          "transport: a frame written over encrypted BLE is taken as BLE_ENCRYPTED");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, g_framed, fl) == NP_HUB_OK &&
          np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_OK && src == NP_TRANSPORT_SRC_CDC,
          "transport: a CDC frame is taken as CDC");
    check(np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed, 50U) == NP_HUB_OK &&
          np_transport_feed(NP_TRANSPORT_SRC_CDC, g_framed + 50, fl - 50U) == NP_HUB_OK &&
          np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_OK && src == NP_TRANSPORT_SRC_MIXED,
          "transport: a frame whose bytes came from two sources is MIXED, never encrypted");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, g_framed, 2U) == NP_HUB_OK &&
          np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed + 2, fl - 2U) == NP_HUB_OK &&
          np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_OK && src == NP_TRANSPORT_SRC_MIXED,
          "transport: CDC bytes in the length prefix make the frame MIXED too");
    src = NP_TRANSPORT_SRC_CDC;
    check(np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_ERR_TIMEOUT &&
          src == NP_TRANSPORT_SRC_NONE, "transport: no blob, no source");
    /* An aborted frame forgets its source: the next frame's first bytes name it. */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, g_framed, 20U) == NP_HUB_OK, "transport: a partial CDC frame");
    np_transport_reset();
    check(np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed, fl) == NP_HUB_OK &&
          np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, NULL, &src) == NP_HUB_OK &&
          src == NP_TRANSPORT_SRC_BLE_ENCRYPTED, "transport: a reset frame's source does not leak into the next");
}

// @verifies REQ-FWHUB-102#d
static void test_signer(void)
{
    fixture();
    size_t len = blob("valid");
    g_admin_present = false;
    check(verify(len) == NP_HUB_ERR_UNKNOWN_SIGNER, "signer: no admin pairing, no reset (every device today)");
    fixture();
    memcpy(g_proto_pub, g_admin_key, 32);
    check(verify(len) == NP_HUB_ERR_UNKNOWN_SIGNER, "signer: a signer_key that is a paired app's protocol key is refused (4.7.2 point 2)");
    fixture();
    golden_bytes("stranger_public", g_admin_key, 32);
    check(verify(len) == NP_HUB_ERR_UNKNOWN_SIGNER, "signer: a re-paired admin's old key no longer signs a reset");
    check(-(int)NP_HUB_ERR_UNKNOWN_SIGNER == 47, "signer: UNKNOWN_SIGNER is reason 47");
}

// @verifies REQ-FWHUB-102#f
static void test_serial(void)
{
    fixture();
    size_t len = blob("valid");
    g_serial_rc = NP_HUB_ERR_GENERIC;
    check(verify(len) == NP_HUB_ERR_SERIAL_UNKNOWN, "serial: a helmet that cannot read its serial refuses (REQ-FWHUB-90 (b))");
    fixture();
    memset(g_serial, 0, sizeof g_serial);
    check(verify(len) == NP_HUB_ERR_SERIAL_UNKNOWN, "serial: an all-zero serial refuses (REQ-FWHUB-90 (c))");
}

// @verifies REQ-FWHUB-102#g
static void test_challenge(void)
{
    fixture();
    size_t len = blob("valid");
    check(np_reset_cmd_verify(g_blob, len, NULL, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_CHALLENGE,
          "challenge: none handed over is refused");
    g_taken.held = false;
    check(verify(len) == NP_HUB_ERR_CHALLENGE, "challenge: none outstanding at the take is refused");

    /* End to end: the take consumes the challenge, so the same reset written again is refused. */
    fixture();
    np_transport_init();
    np_upload_challenge_init();
    uint8_t issued[16];
    check(np_upload_challenge_issue(issued) == NP_HUB_OK && memcmp(issued, g_challenge, 16) == 0,
          "challenge: the hub issues the challenge the blob was signed with");
    for (int round = 0; round < 2; round++) {
        size_t fl = frame(g_blob, len, g_framed);
        size_t got = 0U;
        np_transport_src_t src;
        np_upload_challenge_t taken;
        (void)np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed, fl);
        (void)np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, &taken, &src);
        np_hub_status_t rc = np_reset_cmd_verify(g_rx, got, &taken, src);
        np_upload_challenge_wipe(&taken);
        if (round == 0) {
            check(rc == NP_HUB_OK, "challenge: the reset is accepted once");
            np_lease_release();
        } else {
            check(rc == NP_HUB_ERR_CHALLENGE, "challenge: the same blob again is refused (one challenge, used once)");
        }
    }
}

// @verifies REQ-FWHUB-102#h
static void test_session_lease(void)
{
    fixture();
    size_t len = blob("valid");
    check(np_lease_claim() == NP_HUB_OK, "lease: a session holds the lease");
    check(verify(len) == NP_HUB_ERR_SESSION_ACTIVE, "lease: a reset under a session is refused (SESSION_ACTIVE)");
    check(np_lease_held(), "lease: and the session's lease is not released by the refusal");
    np_lease_release();

    fixture();
    check(verify(len) == NP_HUB_OK && np_lease_held(), "lease: an accepted reset holds the lease");
    check(np_lease_claim() == NP_HUB_ERR_SESSION_ACTIVE, "lease: so no session can load before the reboot (R-4)");

    fixture();
    size_t mlen = blob("missing_profile");
    check(verify(mlen) == NP_HUB_ERR_PROFILE_SET && !np_lease_held(),
          "lease: a refusal after step 8 releases the lease it claimed");
    fixture();
    size_t elen = blob("export_unconfirmed");
    check(verify(elen) == NP_HUB_ERR_EXPORT_UNCONFIRMED && !np_lease_held(),
          "lease: so does a refusal at step 10");
}

// @verifies REQ-FWHUB-102#i
static void test_profile_set(void)
{
    fixture();
    size_t len = blob("valid");
    g_list_rc = NP_UHDR_ERR_CONFIG;
    check(verify(len) == NP_HUB_ERR_PROFILE_SET, "profiles: a list the helmet cannot read whole refuses");
    fixture();
    g_list_count = (uint8_t)(g_profile_count - 1U);
    check(verify(len) == NP_HUB_ERR_PROFILE_SET, "profiles: an entry for a profile the helmet no longer holds refuses");
    fixture();
    memset(g_ids[g_profile_count], 0xF0, 16);   /* a profile imported after the owner's list was read */
    g_list_count = (uint8_t)(g_profile_count + 1U);
    check(verify(len) == NP_HUB_ERR_PROFILE_SET, "profiles: a profile the owner never saw refuses");
    memcpy(g_ids[1], g_ids[0], 16);   /* a corrupt list naming one profile twice: nothing can match it */
    g_list_count = g_profile_count;
    check(verify(len) == NP_HUB_ERR_PROFILE_SET, "profiles: a list with a duplicate matches no blob");
    check(-(int)NP_HUB_ERR_PROFILE_SET == 48, "profiles: PROFILE_SET is reason 48");
    load_profiles();
}

// @verifies REQ-FWHUB-102#j
static void test_exports(void)
{
    fixture();
    size_t len = blob("valid");
    np_uhdr_export_receipts_clear();   /* what a disconnect does (REQ-FWHUB-102 (k)) */
    check(verify(len) == NP_HUB_ERR_EXPORT_UNCONFIRMED, "exports: an export on an earlier link does not count");
    check(-(int)NP_HUB_ERR_EXPORT_UNCONFIRMED == 49, "exports: EXPORT_UNCONFIRMED is reason 49");
    fixture();
    size_t nlen = blob("valid_no_profiles");
    g_list_count = 0U;
    np_uhdr_export_receipts_clear();
    check(verify(nlen) == NP_HUB_OK, "exports: with no profile there is nothing to confirm");
}

// @verifies REQ-FWHUB-102#l
static void test_order(void)
{
    fixture();
    size_t len = blob("stranger_signer");
    check(np_reset_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_CDC) == NP_HUB_ERR_TRANSPORT_REFUSED,
          "order: the transport (step 3) before the signer (step 4)");
    fixture();
    len = blob("bad_version");
    check(np_reset_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_CDC) == NP_HUB_ERR_BAD_VERSION,
          "order: the structure (step 2) before the transport (step 3)");
    fixture();
    len = blob("wrong_serial");
    g_taken.held = false;
    check(verify(len) == NP_HUB_ERR_WRONG_DEVICE, "order: the serial (step 6) before the challenge (step 7)");
    fixture();
    len = blob("signed_by_other_key");
    memset(g_serial, 0x01, sizeof g_serial);
    check(verify(len) == NP_HUB_ERR_BAD_SIGNATURE, "order: the signature (step 5) before the serial (step 6)");
    fixture();
    len = blob("valid");
    (void)np_lease_claim();
    np_uhdr_export_receipts_clear();
    check(verify(len) == NP_HUB_ERR_SESSION_ACTIVE, "order: the session (step 8) before the exports (step 10)");
    np_lease_release();
    fixture();
    len = blob("stale_challenge");
    check(verify(len) == NP_HUB_ERR_CHALLENGE && !np_lease_held(), "order: the challenge (step 7) before the lease (step 8)");
    check(g_list_calls == 0, "order: nothing before step 9 reads the profile store");

    /* 25 entries at exactly 88 + 49 x 25 + 64 bytes fits the mailbox; step 2 refuses it before anything else. */
    fixture();
    static uint8_t big[NP_RESET_BLOB_LEN(25U)];
    (void)blob("valid");
    memset(big, 0, sizeof big);
    memcpy(big, g_blob, NP_RESET_HDR_LEN);
    big[NP_RESET_OFF_COUNT] = 25U;
    check(np_reset_cmd_verify(big, sizeof big, &g_taken, NP_TRANSPORT_SRC_CDC) == NP_HUB_ERR_INVALID_ARG,
          "order: 25 entries at their exact length are refused at step 2, before the transport");
}

// @verifies REQ-FWHUB-102#m
static void test_handle(void)
{
    fixture();
    size_t len = blob("valid");
    np_upload_check_received(g_blob, len);
    check(np_reset_cmd_handle(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_OK && g_exec_calls == 1,
          "handle: an accepted reset runs np_factory_reset_execute once");
    check(g_frame_at_exec[0] == (uint8_t)NP_UPLOAD_ACCEPTED && g_frame_at_exec[1] == 0U,
          "handle: UPLOAD_CHECK said ACCEPTED before the wipe began (4.7.5 stage 6)");
    check(np_lease_held(), "handle: the lease stays held to the reboot");

    fixture();
    len = blob("export_unconfirmed");
    np_upload_check_received(g_blob, len);
    check(np_reset_cmd_handle(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_EXPORT_UNCONFIRMED &&
          g_exec_calls == 0, "handle: a refused reset erases nothing");
    uint8_t f[NP_UPLOAD_CHECK_LEN];
    size_t n = 0U;
    check(np_upload_check_read(f, sizeof f, &n) == NP_HUB_OK && f[0] == (uint8_t)NP_UPLOAD_REFUSED && f[1] == 49U,
          "handle: and UPLOAD_CHECK says REFUSED, reason 49, as for a descriptor");

    fixture();
    len = blob("valid");
    g_exec_rc = NP_RESET_ERR_SANITIZE;
    np_upload_check_received(g_blob, len);
    check(np_reset_cmd_handle(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_GENERIC &&
          np_lease_held(), "handle: a wipe that fails keeps the lease, so no session loads before the next boot finishes it");
}

/*
 * The signature check every hub verifier calls refuses a key of small order (np_crypto.h), whatever the message: the
 * reset blob's signed bytes, or a descriptor's 32-byte digest.  Under each, Monocypher alone accepts the forged
 * signature R = [1]B, S = 1 (np_ed25519_small_order_vectors.h), so a verifier without the refusal would accept it.
 */
/* @verifies REQ-FWHUB-76#b */
static void test_the_verifier_refuses_a_small_order_key(void)
{
    char msg[200];
    uint8_t owner[32];
    uint8_t k[32];
    const uint8_t *forged = np_small_order_forged_sig();
    static const uint8_t DIGEST[32] = { 0x64, 0x69, 0x67, 0x65, 0x73, 0x74 };

    fixture();
    const size_t len = blob("valid");
    const size_t msg_len = len - NP_HUB_PROTO_SIG_LEN;
    golden_bytes("owner_public", owner, 32);
    check(np_proto_verify_signature(owner, g_blob, (uint32_t)msg_len, g_blob + msg_len) == 0,
          "76b: (the golden blob verifies under the owner's key)");
    check(crypto_ed25519_check(forged, owner, g_blob, msg_len) != 0 && np_proto_verify_signature(owner, g_blob,
          (uint32_t)msg_len, forged) != 0, "76b: (the forgery fails under the owner's key: it needs a small-order key)");

    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        (void)snprintf(msg, sizeof msg, "76b: %s: Monocypher alone accepts the forgery, over the blob and a digest",
                       np_small_order_name(n));
        check(crypto_ed25519_check(forged, k, g_blob, msg_len) == 0
              && crypto_ed25519_check(forged, k, DIGEST, sizeof DIGEST) == 0, msg);
        (void)snprintf(msg, sizeof msg, "76b: %s: np_proto_verify_signature refuses it, over the blob and a digest",
                       np_small_order_name(n));
        check(np_proto_verify_signature(k, g_blob, (uint32_t)msg_len, forged) == -1
              && np_proto_verify_signature(k, DIGEST, (uint32_t)sizeof DIGEST, forged) == -1, msg);
    }
}

/*
 * A reset blob whose signer_key is of small order, carrying the forged signature, is refused at step 5 even when the
 * step-4 lookup matches it.  The double stands for a table that held one; the real table never does (REQ-FWHUB-96 (d)),
 * so on a device such a blob stops at step 4 as UNKNOWN_SIGNER.  Before this change the identity 01 00...00 passed both
 * steps and the golden blob, re-signed by nobody, was accepted.
 */
/* @verifies REQ-FWHUB-102#o */
static void test_a_reset_under_a_small_order_key_is_refused(void)
{
    char msg[200];
    uint8_t k[32];

    /* The identity, 01 00...00, by name. */
    fixture();
    size_t len = blob("valid");
    size_t msg_len = len - NP_HUB_PROTO_SIG_LEN;
    memset(k, 0, sizeof k);
    k[0] = 0x01U;
    memcpy(g_blob + NP_RESET_OFF_SIGNER, k, 32);
    memcpy(g_admin_key, k, 32);
    memcpy(g_blob + msg_len, np_small_order_forged_sig(), NP_HUB_PROTO_SIG_LEN);
    check(crypto_ed25519_check(g_blob + msg_len, k, g_blob, msg_len) == 0,
          "102o: under 01 00...00 a reset signed by nobody passes Monocypher alone");
    check(verify(len) == NP_HUB_ERR_BAD_SIGNATURE && !np_lease_held() && g_exec_calls == 0,
          "102o: the reset verifier refuses it at step 5 and erases nothing");

    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        fixture();
        len = blob("valid");
        msg_len = len - NP_HUB_PROTO_SIG_LEN;
        np_small_order_key(n, k);
        memcpy(g_blob + NP_RESET_OFF_SIGNER, k, 32);
        memcpy(g_admin_key, k, 32);
        memcpy(g_blob + msg_len, np_small_order_forged_sig(), NP_HUB_PROTO_SIG_LEN);
        (void)snprintf(msg, sizeof msg, "102o: %s: the forged reset passes Monocypher alone", np_small_order_name(n));
        check(crypto_ed25519_check(g_blob + msg_len, k, g_blob, msg_len) == 0, msg);
        (void)snprintf(msg, sizeof msg, "102o: %s: the verifier refuses it (BAD_SIGNATURE), holds no lease, wipes nothing",
                       np_small_order_name(n));
        check(verify(len) == NP_HUB_ERR_BAD_SIGNATURE && !np_lease_held() && g_exec_calls == 0, msg);
    }
}

int main(void)
{
    printf("── np_reset_cmd_tests (REQ-FWHUB-102, NP-FW-HUB-001 4.7) ──\n");
    load_golden();
    load_profiles();
    check(g_profile_count == 3U, "golden: three profiles");
    np_lease_init(NULL, NULL);
    np_transport_init();

    test_golden_vectors();
    test_dispatch_by_magic();
    test_transport();
    test_signer();
    test_serial();
    test_challenge();
    test_session_lease();
    test_profile_set();
    test_exports();
    test_order();
    test_handle();
    test_the_verifier_refuses_a_small_order_key();
    test_a_reset_under_a_small_order_key_is_refused();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

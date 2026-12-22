/*
 * np_token_cmd_tests — the new-token command (REQ-FWHUB-110; REQ-FWHUB-111 (c); NP-FW-HUB-001 §4.8; OI-PRIV-108)
 *
 * Linked for real: np_token_cmd.c, np_warranty_token.c (the replacement and the read), np_reset_cmd.c (the cross-kind
 * refusals), np_protocol.c (the serial rule), np_proto_verify.c (the vendored Ed25519 check, REQ-FWHUB-76),
 * np_session_lease.c, np_upload_check.c, np_transport.c and np_upload_challenge.c (the mailbox, its source record and the
 * challenge consumed at the take), and np_uhdr_export_receipts.c (the reset verifier's receipts).  Doubles: the admin-key
 * lookup (the pairing table has its own tests, REQ-FWHUB-96), the protocol keys, the serial HAL seam, the TRNG seam, the
 * GATT notify, the session count, the reset's profile list and wipe, and the Config store's replicated record.
 *
 * The store double is a model of np_cfg_store's REPLICATED policy as np_cfg_store.h states it and np_cfg_store_tests
 * shows on real littlefs: two copies, each with a generation; a write gives generation newest + 1 and writes copy A, then
 * copy B, each whole or not at all, and stops at the first failure; a read keeps the valid copy with the higher
 * generation (A on a tie).  It can fail before A, or after A and before B, and fail a read with a chosen status.
 *
 * The blobs are common/testdata/token-blob-golden.json, made by the shared Rust core's builder
 * (common/npps-core/tests/token_blob.rs), so this verifier and that builder are checked against the same bytes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "np_cfg_store.h"
#include "np_factory_reset.h"
#include "np_gatt_server.h"
#include "np_pairing_table.h"
#include "np_protocol.h"
#include "np_reset_cmd.h"
#include "np_session_lease.h"
#include "np_session_log.h"
#include "np_token_cmd.h"
#include "np_transport.h"
#include "np_uhdr_export.h"
#include "np_upload_challenge.h"
#include "np_upload_check.h"
#include "np_warranty_token.h"
#include "monocypher-ed25519.h"                /* raw crypto_ed25519_check: shows each forgery is one */
#include "np_ed25519_small_order_vectors.h"    /* firmware/crypto/tests: the fourteen small-order encodings */

#ifndef NP_TOKEN_GOLDEN_JSON
#error "NP_TOKEN_GOLDEN_JSON must name common/testdata/token-blob-golden.json"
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
    FILE *f = fopen(NP_TOKEN_GOLDEN_JSON, "rb");
    if (f == NULL) {
        printf("FAIL: cannot open %s\n", NP_TOKEN_GOLDEN_JSON);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_json = malloc((size_t)n + 1U);
    if (g_json == NULL || fread(g_json, 1, (size_t)n, f) != (size_t)n) {
        printf("FAIL: cannot read %s\n", NP_TOKEN_GOLDEN_JSON);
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

static int hex_after(const char *from, const char *key, uint8_t *out, size_t cap)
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
    return (int)n;
}

static void golden_bytes(const char *key, uint8_t *out, size_t len)
{
    if (hex_after(g_json, key, out, len) != (int)len) {
        printf("FAIL: golden %s\n", key);
        exit(1);
    }
}

static size_t vector(const char *name, uint8_t *out, size_t cap, char *status, size_t status_cap)
{
    char pat[64];
    (void)snprintf(pat, sizeof pat, "\"%s\": {", name);
    const char *v = strstr(strstr(g_json, "\"vectors\""), pat);
    if (v == NULL) { printf("FAIL: no vector %s\n", name); exit(1); }
    int n = hex_after(v, "hex", out, cap);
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
        { "OK", NP_HUB_OK },                           { "BAD_MAGIC", NP_HUB_ERR_BAD_MAGIC },
        { "BAD_VERSION", NP_HUB_ERR_BAD_VERSION },     { "INVALID_ARG", NP_HUB_ERR_INVALID_ARG },
        { "TRANSPORT_REFUSED", NP_HUB_ERR_TRANSPORT_REFUSED },
        { "UNKNOWN_SIGNER", NP_HUB_ERR_UNKNOWN_SIGNER },
        { "BAD_SIGNATURE", NP_HUB_ERR_BAD_SIGNATURE }, { "WRONG_DEVICE", NP_HUB_ERR_WRONG_DEVICE },
        { "SERIAL_UNKNOWN", NP_HUB_ERR_SERIAL_UNKNOWN }, { "CHALLENGE", NP_HUB_ERR_CHALLENGE },
        { "TOKEN_MISMATCH", NP_HUB_ERR_TOKEN_MISMATCH },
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
static uint8_t         g_old_token[32];

bool np_pairing_is_admin_signing_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    return key != NULL && g_admin_present && memcmp(key, g_admin_key, 32) == 0;
}

bool np_pairing_is_proto_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    return key != NULL && memcmp(key, g_proto_pub, 32) == 0;
}

/* np_protocol.c links in for its serial rule; a protocol's verification reads the paired apps' protocol keys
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

uint32_t np_log_session_count(void) { return 0x01020304U; }

/* The reset verifier's seams: the cross-kind tests never get past its step 2. */
np_uhdr_status_t np_uhdr_export_list(np_uhdr_profile_listing_t out[NP_UHDR_PROFILE_MAX], uint8_t *count_out)
{
    (void)out;
    *count_out = 0U;
    return NP_UHDR_OK;
}
static int g_wipes;
np_reset_status_t np_factory_reset_execute(void)
{
    g_wipes++;
    return NP_RESET_OK;
}

/* TRNG: the challenge on a 16-byte draw; the next queued token on a 32-byte draw. */
static uint8_t         g_draw[32];
static np_hub_status_t g_draw_rc;
static int             g_token_draws;
np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    if (len == 16U) {
        memcpy(buf, g_challenge, 16);
        return NP_HUB_OK;
    }
    g_token_draws++;
    memcpy(buf, g_draw, len < sizeof g_draw ? len : sizeof g_draw);
    return g_draw_rc;
}

static uint8_t g_notified[NP_UPLOAD_CHECK_LEN];
np_hub_status_t np_gatt_notify(uint16_t id, const uint8_t *data, size_t len)
{
    if (id == NP_GATT_UPLOAD_CHECK_ID && len == sizeof g_notified) { memcpy(g_notified, data, len); }
    return NP_HUB_OK;
}

/* The token's lock: counts, and whether the store is touched only while it is held. */
static int  g_lock_depth;
static int  g_locks;
static bool g_store_unlocked_access;
static void t_lock(void)   { g_lock_depth++; g_locks++; }
static void t_unlock(void) { g_lock_depth--; }

/* The replicated-record model (see the header). */
typedef struct { bool valid; uint32_t gen; uint8_t rec[NP_WARRANTY_RECORD_LEN]; } copy_t;
static copy_t          g_copy[2];
static np_hub_status_t g_read_rc;        /* NP_HUB_OK: answer from the copies */
#define NO_FAIL (-1)
static int             g_fail_plan[4];   /* the i-th write since the fixture: NO_FAIL, 0 (before copy A) or 1 (after A) */
static int             g_writes;
static int             g_other_writes;   /* a write to any record but the token */

static int newest(void)
{
    if (g_copy[0].valid && (!g_copy[1].valid || g_copy[0].gen >= g_copy[1].gen)) { return 0; }
    return g_copy[1].valid ? 1 : -1;
}

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    if (g_lock_depth <= 0) { g_store_unlocked_access = true; }
    if (file != NP_CFG_FILE_WARRANTY_TOKEN || len != NP_WARRANTY_RECORD_LEN) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_read_rc != NP_HUB_OK) { return g_read_rc; }
    int c = newest();
    if (c < 0) { return NP_HUB_ERR_NOT_PRESENT; }
    memcpy(payload, g_copy[c].rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (g_lock_depth <= 0) { g_store_unlocked_access = true; }
    if (file != NP_CFG_FILE_WARRANTY_TOKEN) { g_other_writes++; return NP_HUB_ERR_INVALID_ARG; }
    g_writes++;
    int      c   = newest();
    uint32_t gen = (c < 0 ? 0U : g_copy[c].gen) + 1U;
    int      fail_at = (g_writes <= 4) ? g_fail_plan[g_writes - 1] : NO_FAIL;
    for (int k = 0; k < 2; k++) {
        if (fail_at == k) { return NP_HUB_ERR_STORE_IO; }
        g_copy[k].valid = true;
        g_copy[k].gen   = gen;
        memcpy(g_copy[k].rec, payload, len);
    }
    return NP_HUB_OK;
}

/* ── Fixture: the file's stated state ────────────────────────────────────────── */

static np_upload_challenge_t g_taken;
static uint8_t g_blob[NP_TOKEN_BLOB_LEN + 64U];
static char    g_want[32];

static void store_token(const uint8_t token[32])
{
    memset(g_copy, 0, sizeof g_copy);
    for (int k = 0; k < 2; k++) {
        g_copy[k].valid = true;
        g_copy[k].gen   = 7U;
        memcpy(g_copy[k].rec, token, 32);
    }
}

/* The token every read answers with, from the store (the RAM copy forgotten first, as at a reboot). */
static np_hub_status_t stored(uint8_t out[32])
{
    np_warranty_token_reset_cache();
    return np_warranty_token_get(out);
}

static void fixture(void)
{
    golden_bytes("owner_public", g_admin_key, 32);
    g_admin_present = true;
    memset(g_proto_pub, 0xA5, 32);
    golden_bytes("serial", g_serial, 32);
    g_serial_rc = NP_HUB_OK;
    golden_bytes("challenge", g_challenge, 16);
    golden_bytes("old_token", g_old_token, 32);
    g_taken.held = true;
    memcpy(g_taken.value, g_challenge, 16);
    store_token(g_old_token);
    g_read_rc = NP_HUB_OK;
    for (int i = 0; i < 4; i++) { g_fail_plan[i] = NO_FAIL; }
    g_writes = 0;
    g_other_writes = 0;
    for (size_t i = 0U; i < sizeof g_draw; i++) { g_draw[i] = (uint8_t)(0xC0U + i); }
    g_draw_rc = NP_HUB_OK;
    g_token_draws = 0;
    g_wipes = 0;
    g_locks = 0;
    g_lock_depth = 0;
    g_store_unlocked_access = false;
    np_warranty_token_set_lock(t_lock, t_unlock);
    np_warranty_token_reset_cache();
    if (np_lease_held()) { np_lease_release(); }
    np_upload_check_init();
}

static size_t blob(const char *name)
{
    return vector(name, g_blob, sizeof g_blob, g_want, sizeof g_want);
}

static np_hub_status_t handle(size_t len)
{
    return np_token_cmd_handle(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED);
}

static bool holds(const uint8_t token[32])
{
    uint8_t t[32];
    return stored(t) == NP_HUB_OK && memcmp(t, token, 32) == 0;
}

/* ── Tests ───────────────────────────────────────────────────────────────────── */

static const char *const VECTORS[] = {
    "valid", "descriptor_magic", "reset_magic", "short", "bad_version", "bad_request", "reserved_set",
    "length_mismatch", "stranger_signer", "signed_by_other_key", "bad_signature", "altered_after_signing",
    "wrong_serial", "stale_challenge", "token_mismatch",
};

// @verifies REQ-FWHUB-110#b,d,e REQ-FWHUB-111#c
static void test_golden_vectors(void)
{
    for (size_t i = 0U; i < sizeof VECTORS / sizeof VECTORS[0]; i++) {
        fixture();
        size_t len = blob(VECTORS[i]);
        np_hub_status_t want = status_named(g_want);
        np_hub_status_t got  = handle(len);
        char msg[160];
        (void)snprintf(msg, sizeof msg, "golden %s: the command gives %s (got %d)", VECTORS[i], g_want, (int)got);
        check(got == want, msg);
        (void)snprintf(msg, sizeof msg, "golden %s: the token is replaced only on acceptance", VECTORS[i]);
        check(holds(g_old_token) == (want != NP_HUB_OK), msg);
        (void)snprintf(msg, sizeof msg, "golden %s: no other record is written, and nothing is wiped", VECTORS[i]);
        check(g_other_writes == 0 && g_wipes == 0 && !np_lease_held(), msg);
    }
}

// @verifies REQ-FWHUB-110#a
static void test_dispatch_by_magic(void)
{
    fixture();
    size_t len = blob("valid");
    check(np_token_cmd_is_token(g_blob, len), "dispatch: NPHT goes to the new-token verifier");
    check(np_token_cmd_is_token(g_blob, 4U), "dispatch: the first four bytes decide");
    check(!np_token_cmd_is_token(g_blob, 3U) && !np_token_cmd_is_token(NULL, 8U), "dispatch: fewer than four bytes is a descriptor's");
    check(!np_reset_cmd_is_reset(g_blob, len), "dispatch: NPHT is not a reset");
    np_session_desc_t desc;
    check(np_protocol_verify_and_parse(g_blob, len, &g_taken, &desc) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: the descriptor verifier refuses NPHT as BAD_MAGIC first (4.8.2 point 1)");
    check(np_reset_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: the reset verifier refuses NPHT as BAD_MAGIC first");
    size_t rlen = blob("reset_magic");
    check(!np_token_cmd_is_token(g_blob, rlen) && np_reset_cmd_is_reset(g_blob, rlen), "dispatch: NPHR goes to the reset path");
    check(np_token_cmd_verify(NULL, 0U, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_BAD_MAGIC,
          "dispatch: no blob is BAD_MAGIC");
}

// @verifies REQ-FWHUB-110#b
static void test_no_type_confusion(void)
{
    /* A valid token blob relabelled as a reset: the reset verifier refuses it before its signer check, and the
     * signature, which covers the magic, would refuse it after. */
    fixture();
    size_t len = blob("valid");
    g_blob[0] = 0x52;   /* "NPHT" -> "NPHR" */
    np_hub_status_t rc = np_reset_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED);
    check(rc != NP_HUB_OK && g_wipes == 0 && !np_lease_held(),
          "kinds: a token blob relabelled NPHR is refused by the reset verifier, and nothing is wiped");
    check(rc == NP_HUB_ERR_INVALID_ARG, "kinds: (184 bytes is no reset length: 152 + 49n)");
    /* The same bytes with the magic put back and the verifier told it is a token: the edit broke nothing else. */
    g_blob[0] = 0x54;
    check(np_token_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_OK, "kinds: (control)");
    /* A token blob whose magic was changed to NPHR and back is still valid; one changed in its signed body is not. */
    fixture();
    len = blob("reset_magic");
    g_blob[0] = 0x54;   /* signed as "NPHR", relabelled "NPHT" */
    check(handle(len) == NP_HUB_ERR_BAD_SIGNATURE && holds(g_old_token),
          "kinds: bytes signed under another magic and relabelled NPHT fail the signature (4.8.2 point 3)");
}

// @verifies REQ-FWHUB-110#c
static void test_transport(void)
{
    const np_transport_src_t refused[] = { NP_TRANSPORT_SRC_CDC, NP_TRANSPORT_SRC_MIXED, NP_TRANSPORT_SRC_NONE,
                                           (np_transport_src_t)99 };
    for (size_t i = 0U; i < sizeof refused / sizeof refused[0]; i++) {
        fixture();
        size_t len = blob("valid");
        check(np_token_cmd_handle(g_blob, len, &g_taken, refused[i]) == NP_HUB_ERR_TRANSPORT_REFUSED &&
              holds(g_old_token) && g_writes == 0,
              "transport: anything but an encrypted BLE link is refused (TRANSPORT_REFUSED), and nothing is written");
    }
    fixture();
    size_t len = blob("bad_version");
    check(np_token_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_CDC) == NP_HUB_ERR_BAD_VERSION,
          "order: the structure (step 2) before the transport (step 3)");
    len = blob("stranger_signer");
    check(np_token_cmd_verify(g_blob, len, &g_taken, NP_TRANSPORT_SRC_CDC) == NP_HUB_ERR_TRANSPORT_REFUSED,
          "order: the transport (step 3) before the signer (step 4)");
}

// @verifies REQ-FWHUB-110#d
static void test_signer(void)
{
    fixture();
    size_t len = blob("valid");
    g_admin_present = false;
    check(handle(len) == NP_HUB_ERR_UNKNOWN_SIGNER && holds(g_old_token),
          "signer: no admin pairing, no new token (every device today)");
    fixture();
    memcpy(g_proto_pub, g_admin_key, 32);
    check(handle(len) == NP_HUB_ERR_UNKNOWN_SIGNER, "signer: a signer_key that is a paired app's protocol key is refused");
    fixture();
    golden_bytes("stranger_public", g_admin_key, 32);
    check(handle(len) == NP_HUB_ERR_UNKNOWN_SIGNER, "signer: a re-paired admin's old key no longer signs a new token");
    fixture();
    len = blob("signed_by_other_key");
    memset(g_serial, 0x01, sizeof g_serial);
    check(handle(len) == NP_HUB_ERR_BAD_SIGNATURE, "order: the signature (step 5) before the serial (step 6)");
    fixture();
    g_serial_rc = NP_HUB_ERR_GENERIC;
    len = blob("valid");
    check(handle(len) == NP_HUB_ERR_SERIAL_UNKNOWN && holds(g_old_token),
          "serial: a helmet that cannot read its serial refuses (REQ-FWHUB-90 (b))");
    fixture();
    len = blob("wrong_serial");
    g_taken.held = false;
    check(handle(len) == NP_HUB_ERR_WRONG_DEVICE, "order: the serial (step 6) before the challenge (step 7)");
}

/* Frame a blob for the transport: the 4-byte little-endian length, then the bytes. */
static size_t frame(const uint8_t *b, size_t n, uint8_t *out)
{
    out[0] = (uint8_t)n; out[1] = (uint8_t)(n >> 8); out[2] = (uint8_t)(n >> 16); out[3] = (uint8_t)(n >> 24);
    memcpy(out + 4, b, n);
    return n + 4U;
}

static uint8_t g_framed[NP_TOKEN_BLOB_LEN + 8U];
static uint8_t g_rx[NP_HUB_PROTO_BLOB_MAX];

// @verifies REQ-FWHUB-110#d
static void test_replay(void)
{
    fixture();
    size_t len = blob("valid");
    check(np_token_cmd_handle(g_blob, len, NULL, NP_TRANSPORT_SRC_BLE_ENCRYPTED) == NP_HUB_ERR_CHALLENGE,
          "replay: no challenge handed over is refused");
    g_taken.held = false;
    check(handle(len) == NP_HUB_ERR_CHALLENGE && holds(g_old_token), "replay: none outstanding at the take is refused");

    /* End to end: the take consumes the challenge, so the same command written again is refused. */
    fixture();
    np_transport_init();
    np_upload_challenge_init();
    uint8_t issued[16];
    check(np_upload_challenge_issue(issued) == NP_HUB_OK && memcmp(issued, g_challenge, 16) == 0,
          "replay: the hub issues the challenge the blob was signed with");
    for (int round = 0; round < 2; round++) {
        size_t fl = frame(g_blob, len, g_framed);
        size_t got = 0U;
        np_transport_src_t src;
        np_upload_challenge_t taken;
        (void)np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, g_framed, fl);
        (void)np_hal_proto_queue_receive(g_rx, sizeof g_rx, &got, 0U, &taken, &src);
        np_hub_status_t rc = np_token_cmd_handle(g_rx, got, &taken, src);
        np_upload_challenge_wipe(&taken);
        if (round == 0) {
            check(rc == NP_HUB_OK && holds(g_draw), "replay: the command is accepted once, and the token is the draw");
        } else {
            check(rc == NP_HUB_ERR_CHALLENGE && holds(g_draw) && g_token_draws == 1,
                  "replay: the same blob again is refused, and the new token stays (one challenge, used once)");
        }
    }
}

// @verifies REQ-FWHUB-110#e
static void test_old_token(void)
{
    /* A lost verdict: the command was accepted, the app did not hear it and signs another naming the old token. */
    fixture();
    size_t len = blob("valid");
    check(handle(len) == NP_HUB_OK, "old token: accepted");
    uint8_t first[32];
    check(stored(first) == NP_HUB_OK && memcmp(first, g_draw, 32) == 0, "old token: the helmet now holds the draw");
    g_taken.held = true;   /* a fresh challenge, as a second upload would carry: the same bytes stand in for it */
    memcpy(g_taken.value, g_challenge, 16);
    g_draw[0] ^= 0xFF;
    check(handle(len) == NP_HUB_ERR_TOKEN_MISMATCH && holds(first),
          "old token: a second command naming the replaced token is refused, and the token stays");
    check(-(int)NP_HUB_ERR_TOKEN_MISMATCH == 52, "old token: TOKEN_MISMATCH is reason 52");

    fixture();
    memset(g_copy, 0, sizeof g_copy);   /* no token was ever drawn */
    check(handle(len) == NP_HUB_ERR_TOKEN_MISMATCH && g_writes == 0 && g_token_draws == 0,
          "old token: a helmet with no token refuses, and provisions nothing");
    fixture();
    g_read_rc = NP_HUB_ERR_STORE_IO;
    check(handle(len) == NP_HUB_ERR_STORE_IO && g_writes == 0, "old token: a token that cannot be read is never replaced (A.3)");
    fixture();
    g_read_rc = NP_HUB_ERR_STORE_INTEGRITY;
    check(handle(len) == NP_HUB_ERR_STORE_INTEGRITY && g_writes == 0, "old token: nor one the store refused");
    fixture();
    g_copy[0].rec[40] = 0x01;   /* a reserved byte set in the newer copy */
    g_copy[0].gen = 8U;
    check(handle(len) == NP_HUB_ERR_STORE_INTEGRITY && g_writes == 0, "old token: nor a record whose content is refused");
}

// @verifies REQ-FWHUB-110#f
static void test_draw(void)
{
    fixture();
    size_t len = blob("valid");
    g_draw_rc = NP_HUB_ERR_GENERIC;
    check(handle(len) == NP_HUB_ERR_GENERIC && holds(g_old_token) && g_writes == 0,
          "draw: a failed TRNG draw writes nothing and keeps the old token");
    fixture();
    memset(g_draw, 0x00, sizeof g_draw);
    check(handle(len) == NP_HUB_ERR_GENERIC && holds(g_old_token) && g_writes == 0, "draw: an all-zero draw is no token");
    fixture();
    memcpy(g_draw, g_old_token, 32);
    check(handle(len) == NP_HUB_ERR_GENERIC && g_writes == 0, "draw: a draw equal to the old token is no new token");

    fixture();
    check(handle(len) == NP_HUB_OK, "write: accepted");
    uint8_t rec[NP_WARRANTY_RECORD_LEN];
    check(np_cfg_store_replicated_read(NP_CFG_FILE_WARRANTY_TOKEN, rec, sizeof rec) == NP_HUB_OK, "write: (read back)");
    uint8_t want_session[4] = { 0x04, 0x03, 0x02, 0x01 };
    uint8_t zeros[NP_WARRANTY_RECORD_LEN - NP_WARRANTY_OFF_RESERVED];
    memset(zeros, 0, sizeof zeros);
    check(memcmp(rec, g_draw, 32) == 0 && memcmp(rec + NP_WARRANTY_OFF_SESSION, want_session, 4) == 0 &&
          memcmp(rec + NP_WARRANTY_OFF_RESERVED, zeros, sizeof zeros) == 0,
          "write: the record is the draw, the session count and zero reserved bytes (A.2)");
    check(g_copy[0].valid && g_copy[1].valid && memcmp(g_copy[0].rec, g_copy[1].rec, NP_WARRANTY_RECORD_LEN) == 0,
          "write: both copies hold it");
    check(g_writes == 1 && g_other_writes == 0, "write: one write, of the token's record only");
    uint8_t now[32];
    check(np_warranty_token_get(now) == NP_HUB_OK && memcmp(now, g_draw, 32) == 0,
          "write: the next WARRANTY_TOKEN read answers with the new token");
}

// @verifies REQ-FWHUB-110#g
static void test_fails_closed(void)
{
    uint8_t got[32];
    uint8_t warm[32];

    /* The write fails before copy A: nothing landed, and the write back leaves the old token. */
    fixture();
    size_t len = blob("valid");
    (void)np_warranty_token_get(warm);   /* the RAM copy holds the old token */
    g_fail_plan[0] = 0;
    check(handle(len) == NP_HUB_ERR_STORE_IO, "fail closed: a write that fails is the verdict");
    check(np_warranty_token_get(got) == NP_HUB_OK && memcmp(got, g_old_token, 32) == 0,
          "fail closed: failed before copy A, the old token stays");
    check(g_other_writes == 0, "fail closed: no other record is written");

    /* The write fails after copy A landed: without the write back the store would now answer with the new token. */
    fixture();
    (void)np_warranty_token_get(warm);
    g_fail_plan[0] = 1;
    check(handle(len) == NP_HUB_ERR_STORE_IO, "fail closed: failed after copy A");
    check(g_writes == 2 && np_warranty_token_get(got) == NP_HUB_OK && memcmp(got, g_old_token, 32) == 0,
          "fail closed: the old record is written back, and the old token stays");
    check(memcmp(g_copy[0].rec, g_old_token, 32) == 0 && memcmp(g_copy[1].rec, g_old_token, 32) == 0,
          "fail closed: both copies hold the old token again");

    /* The write fails after copy A, and the write back fails before A: the store's newer copy (A) holds the new token
     * and a read resolves to it.  The verdict is still a refusal, the RAM copy is gone, and the next read reports the
     * store's token: the hub never answers with a token its store does not hold. */
    fixture();
    (void)np_warranty_token_get(warm);
    g_fail_plan[0] = 1;
    g_fail_plan[1] = 0;
    check(handle(len) == NP_HUB_ERR_STORE_IO, "fail closed: the write and the write back both failed: a refusal");
    uint8_t in_store[NP_WARRANTY_RECORD_LEN];
    check(np_cfg_store_replicated_read(NP_CFG_FILE_WARRANTY_TOKEN, in_store, sizeof in_store) == NP_HUB_OK,
          "fail closed: (the store still reads)");
    g_store_unlocked_access = false;   /* that read was the test's own */
    check(np_warranty_token_get(got) == NP_HUB_OK && memcmp(got, in_store, 32) == 0 && memcmp(got, warm, 32) != 0,
          "fail closed: and the next read answers with what the store holds, not the RAM copy it held before");
    check(!g_store_unlocked_access, "fail closed: the store was touched only under the token's lock");
}

// @verifies REQ-FWHUB-110#g
static void test_lock(void)
{
    fixture();
    size_t len = blob("valid");
    check(handle(len) == NP_HUB_OK, "lock: accepted");
    check(g_locks >= 1 && g_lock_depth == 0 && !g_store_unlocked_access,
          "lock: the replacement reads, draws and writes only while the token's lock is held, and releases it");
    fixture();
    uint8_t t[32];
    g_locks = 0;
    check(np_warranty_token_get(t) == NP_HUB_OK && g_locks == 1 && g_lock_depth == 0 && !g_store_unlocked_access,
          "lock: a read holds the same lock");
    fixture();
    g_read_rc = NP_HUB_ERR_STORE_IO;
    (void)handle(len);
    check(g_lock_depth == 0, "lock: a refusal releases it too");
    check(np_warranty_token_replace(NULL, NULL) == NP_HUB_ERR_INVALID_ARG && g_lock_depth == 0,
          "lock: no old token is INVALID_ARG, and takes nothing");
}

// @verifies REQ-FWHUB-110#h
static void test_verdict(void)
{
    fixture();
    size_t len = blob("valid");
    np_upload_check_received(g_blob, len);
    check(handle(len) == NP_HUB_OK, "verdict: accepted");
    uint8_t f[NP_UPLOAD_CHECK_LEN];
    size_t n = 0U;
    check(np_upload_check_read(f, sizeof f, &n) == NP_HUB_OK && f[0] == (uint8_t)NP_UPLOAD_ACCEPTED && f[1] == 0U,
          "verdict: UPLOAD_CHECK says ACCEPTED");
    fixture();
    len = blob("token_mismatch");
    np_upload_check_received(g_blob, len);
    check(handle(len) == NP_HUB_ERR_TOKEN_MISMATCH, "verdict: refused");
    check(np_upload_check_read(f, sizeof f, &n) == NP_HUB_OK && f[0] == (uint8_t)NP_UPLOAD_REFUSED && f[1] == 52U,
          "verdict: UPLOAD_CHECK says REFUSED, reason 52");
    fixture();
    len = blob("valid");
    g_fail_plan[0] = 0;
    np_upload_check_received(g_blob, len);
    (void)handle(len);
    check(np_upload_check_read(f, sizeof f, &n) == NP_HUB_OK && f[0] == (uint8_t)NP_UPLOAD_REFUSED &&
          f[1] == (uint8_t)(-(int)NP_HUB_ERR_STORE_IO),
          "verdict: a failed write is published as a refusal, after the write (never ACCEPTED first)");
}

/*
 * The new-token command calls the same signature check (REQ-FWHUB-76), so a token blob whose signer_key is of small
 * order, carrying the forged signature R = [1]B, S = 1, is refused at its signature step even when the lookup double
 * matches the key (the real table never holds one, REQ-FWHUB-96 (d)).  Without the refusal, anyone could replace the
 * helmet's warranty token.
 */
/* @verifies REQ-FWHUB-76#b */
static void test_a_token_blob_under_a_small_order_key_is_refused(void)
{
    char msg[200];
    uint8_t k[32];

    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        fixture();
        const size_t len = blob("valid");
        np_small_order_key(n, k);
        memcpy(g_blob + NP_TOKEN_OFF_SIGNER, k, 32);
        memcpy(g_admin_key, k, 32);
        memcpy(g_blob + NP_TOKEN_MSG_LEN, np_small_order_forged_sig(), NP_HUB_PROTO_SIG_LEN);
        (void)snprintf(msg, sizeof msg, "76b token: %s: the forged token blob passes Monocypher alone",
                       np_small_order_name(n));
        check(crypto_ed25519_check(g_blob + NP_TOKEN_MSG_LEN, k, g_blob, NP_TOKEN_MSG_LEN) == 0, msg);
        (void)snprintf(msg, sizeof msg, "76b token: %s: refused (BAD_SIGNATURE); the token stays, nothing is written",
                       np_small_order_name(n));
        check(handle(len) == NP_HUB_ERR_BAD_SIGNATURE && holds(g_old_token) && g_writes == 0 && g_other_writes == 0
              && g_token_draws == 0, msg);
    }
}

int main(void)
{
    printf("── np_token_cmd_tests (REQ-FWHUB-110, NP-FW-HUB-001 4.8) ──\n");
    load_golden();
    np_lease_init(NULL, NULL);
    np_transport_init();

    test_golden_vectors();
    test_dispatch_by_magic();
    test_no_type_confusion();
    test_transport();
    test_signer();
    test_replay();
    test_old_token();
    test_draw();
    test_fails_closed();
    test_lock();
    test_verdict();
    test_a_token_blob_under_a_small_order_key_is_refused();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

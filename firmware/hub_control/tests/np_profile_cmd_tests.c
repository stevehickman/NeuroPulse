/*
 * np_profile_cmd_tests — the profile-unlock command (REQ-FWHUB-139; NP-FW-HUB-001 §4.9; OI-PRIV-34 of NP-PRIV-ANALYSIS-004)
 *
 * Linked for real: np_profile_cmd.c and np_profile_open.c (the command and the open profile), np_uhdr_profile.c and
 * np_uhdr_key.c (the profile store, its unlock and its per-profile attempt limit, over their own NPTEST_HOST models of the
 * TRNG, KDF, fused-key bind, AEAD and Config record: models, not cryptography), np_protocol.c (the serial rule),
 * np_session_lease.c, np_upload_check.c, np_transport.c and np_upload_challenge.c (the mailbox, its source and link
 * records), and the other two command verifiers (np_reset_cmd.c, np_token_cmd.c, for the cross-kind refusals).  Doubles:
 * the serial and protocol-key HAL seams, the GATT notify (it records the UPLOAD_CHECK frame), and the seams only the
 * other verifiers reach.  The link's end closing the open profile is np_gatt_server_tests' (REQ-FWHUB-139 (e)).
 *
 * Every blob is lent by the real mailbox (np_transport_feed, then np_transport_take), as task_protocol_rx lends it, so
 * step 9's question about the link is asked of the blob that is being handled.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "np_cfg_store.h"
#include "np_factory_reset.h"
#include "np_gatt_server.h"       /* NP_GATT_UPLOAD_CHECK_ID */
#include "np_pairing_table.h"
#include "np_profile_cmd.h"
#include "np_profile_open.h"
#include "np_protocol.h"
#include "np_reset_cmd.h"
#include "np_session_lease.h"
#include "np_session_log.h"
#include "np_token_cmd.h"
#include "np_transport.h"
#include "np_uhdr_export.h"
#include "np_uhdr_profile.h"
#include "np_upload_challenge.h"
#include "np_upload_check.h"

extern void     np_uhdr_host_reset(void);
extern void     np_uhdr_host_profile_reset(void);
extern void     np_uhdr_host_set_uptime_ms(uint64_t ms);
extern np_uhdr_profile_record_t *np_uhdr_host_profile_slot_mut(uint8_t slot);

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

/* ── Doubles ─────────────────────────────────────────────────────────────────── */

static uint8_t         g_serial[32];
static np_hub_status_t g_serial_rc;

np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len)
{
    if (g_serial_rc != NP_HUB_OK) { return g_serial_rc; }
    memcpy(buf, g_serial, len);
    return NP_HUB_OK;
}

bool np_pairing_is_proto_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    uint8_t proto_key[NP_PAIRING_KEY_LEN];
    memset(proto_key, 0xA5, sizeof proto_key);
    return key != NULL && memcmp(key, proto_key, sizeof proto_key) == 0;
}

/* np_protocol.c links in; no test here verifies a protocol (OI-FWHUB-49). */
np_pairing_status_t np_pairing_proto_keys(uint8_t out[][NP_PAIRING_KEY_LEN], size_t cap, size_t *count)
{
    if (count == NULL) { return NP_PAIRING_ERR_INVALID_ARG; }
    *count = 0U;
    if (out == NULL || cap < 1U) { return NP_PAIRING_ERR_INVALID_ARG; }
    memset(out[0], 0xA5, NP_PAIRING_KEY_LEN);
    *count = 1U;
    return NP_PAIRING_OK;
}

static uint8_t g_frame[NP_UPLOAD_CHECK_LEN];
np_hub_status_t np_gatt_notify(uint16_t id, const uint8_t *data, size_t len)
{
    if (id == NP_GATT_UPLOAD_CHECK_ID && len == sizeof g_frame) { memcpy(g_frame, data, len); }
    return NP_HUB_OK;
}

/* Seams only the reset and token verifiers reach: no test here gets past their step 2. */
bool np_pairing_is_admin_signing_key(const uint8_t key[NP_PAIRING_KEY_LEN]) { (void)key; return false; }
uint32_t np_log_session_count(void) { return 1U; }
np_uhdr_status_t np_uhdr_export_list(np_uhdr_profile_listing_t out[NP_UHDR_PROFILE_MAX], uint8_t *count_out)
{
    (void)out;
    *count_out = 0U;
    return NP_UHDR_OK;
}
np_reset_status_t np_factory_reset_execute(void) { return NP_RESET_OK; }
np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len) { memset(buf, 0x5A, len); return NP_HUB_OK; }
np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    (void)file; (void)payload; (void)len;
    return NP_HUB_ERR_NOT_PRESENT;
}
np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    (void)file; (void)payload; (void)len;
    return NP_HUB_ERR_STORE_IO;
}


/* ── The golden file (common/testdata/profile-blob-golden.json, made by the shared core's builder) ─────────────── */

#ifndef NP_PROFILE_GOLDEN_JSON
#error "NP_PROFILE_GOLDEN_JSON must name common/testdata/profile-blob-golden.json"
#endif

static char *g_json;

static void load_golden(void)
{
    FILE *f = fopen(NP_PROFILE_GOLDEN_JSON, "rb");
    if (f == NULL) { printf("FAIL: cannot open %s\n", NP_PROFILE_GOLDEN_JSON); exit(1); }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_json = malloc((size_t)n + 1U);
    if (g_json == NULL || fread(g_json, 1, (size_t)n, f) != (size_t)n) { printf("FAIL: cannot read golden\n"); exit(1); }
    g_json[n] = '\0';
    fclose(f);
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    return -1;
}

/* The hex string after `"key": "` searched from `from`; returns its length in bytes, or -1. */
static int hex_after(const char *from, const char *key, uint8_t *out, size_t cap)
{
    char pat[64];
    (void)snprintf(pat, sizeof pat, "\"%s\": \"", key);
    const char *p = from != NULL ? strstr(from, pat) : NULL;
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

static void golden_bytes(const char *from, const char *key, uint8_t *out, size_t len)
{
    if (hex_after(from, key, out, len) != (int)len) { printf("FAIL: golden %s\n", key); exit(1); }
}

/* ── Fixture ─────────────────────────────────────────────────────────────────── */

static const uint8_t CRED_A[32] = { 0xA1, 0xA2, 0xA3, 0xA4, 0xA5 };
static const uint8_t CRED_B[32] = { 0xB1, 0xB2, 0xB3, 0xB4, 0xB5 };
static uint8_t       g_id_a[16];
static uint8_t       g_id_b[16];
static uint8_t       g_challenge[16];
static np_upload_challenge_t g_taken;
static uint8_t       g_blob[NP_PROFILE_BLOB_LEN + 8U];

static void make_profile(uint8_t slot, const uint8_t cred[32], uint8_t id_out[16])
{
    np_uhdr_profile_ctx_t ctx;
    uint8_t code[NP_UHDR_RECOVERY_CODE_LEN];
    if (np_uhdr_profile_create(slot, cred, 32U, &ctx, code) != NP_UHDR_OK) {
        printf("FAIL: fixture: create profile %u\n", (unsigned)slot);
        exit(1);
    }
    memcpy(id_out, ctx.profile_id, 16);
    np_uhdr_profile_close(&ctx);
}

static void fixture(void)
{
    np_uhdr_host_reset();
    np_uhdr_host_profile_reset();
    np_uhdr_host_set_uptime_ms(1000U);
    make_profile(0U, CRED_A, g_id_a);
    make_profile(3U, CRED_B, g_id_b);
    for (size_t i = 0U; i < sizeof g_serial; i++) { g_serial[i] = (uint8_t)(0x30U + i); }
    g_serial_rc = NP_HUB_OK;
    for (size_t i = 0U; i < sizeof g_challenge; i++) { g_challenge[i] = (uint8_t)(0xC0U + i); }
    g_taken.held = true;
    memcpy(g_taken.value, g_challenge, 16);
    if (np_lease_held()) { np_lease_release(); }
    np_transport_init();
    np_profile_open_close();
    np_upload_check_init();
}

static void wr_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

/* A well-formed blob: open `id` with `cred`, or a close when id is NULL. */
static void build(const uint8_t *id, const uint8_t *cred)
{
    memset(g_blob, 0, sizeof g_blob);
    wr_u32(g_blob + NP_PROFILE_OFF_MAGIC, (uint32_t)NP_HUB_PROFILE_MAGIC);
    g_blob[NP_PROFILE_OFF_VERSION] = (uint8_t)NP_PROFILE_VERSION;
    g_blob[NP_PROFILE_OFF_REQUEST] = id != NULL ? NP_PROFILE_REQUEST_OPEN : NP_PROFILE_REQUEST_CLOSE;
    memcpy(g_blob + NP_PROFILE_OFF_SERIAL, g_serial, 32);
    memcpy(g_blob + NP_PROFILE_OFF_CHALLENGE, g_challenge, 16);
    if (id != NULL) {
        memcpy(g_blob + NP_PROFILE_OFF_ID, id, 16);
        memcpy(g_blob + NP_PROFILE_OFF_CREDENTIAL, cred, 32);
    }
}

/* Feed `len` bytes of g_blob through the real mailbox as `src`, lend it, and hand it to the command as task_protocol_rx
 * does.  `drop_link` ends the link after the take and before the command runs (np_transport_reset, as the disconnect
 * callback calls it).  Returns the verdict; the blob is released either way. */
static np_hub_status_t send_as(size_t len, np_transport_src_t src, bool drop_link)
{
    uint8_t prefix[4];
    wr_u32(prefix, (uint32_t)len);
    if (np_transport_feed(src, prefix, 4U) != NP_HUB_OK || np_transport_feed(src, g_blob, len) != NP_HUB_OK) {
        printf("FAIL: feed\n");
        exit(1);
    }
    const uint8_t *lent = NULL;
    size_t lent_len = 0U;
    np_transport_src_t got = NP_TRANSPORT_SRC_NONE;
    if (np_transport_take(0U, &lent, &lent_len, NULL, &got) != NP_HUB_OK) {
        printf("FAIL: take\n");
        exit(1);
    }
    if (drop_link) { np_transport_reset(); }
    np_upload_check_received(lent, lent_len);
    np_hub_status_t rc = np_profile_cmd_handle(lent, lent_len, &g_taken, got);
    np_transport_release();
    return rc;
}

static np_hub_status_t send(void) { return send_as(NP_PROFILE_BLOB_LEN, NP_TRANSPORT_SRC_BLE_ENCRYPTED, false); }

static bool open_is(const uint8_t id[16])
{
    uint8_t got[16];
    return np_profile_open_id(got) && memcmp(got, id, 16) == 0;
}

static uint32_t failed_count(uint8_t slot) { return np_uhdr_host_profile_slot_mut(slot)->failed_attempts; }

/* ── Tests ───────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-139#a */
static void test_dispatch_by_magic(void)
{
    fixture();
    build(g_id_a, CRED_A);
    check(np_profile_cmd_is_profile(g_blob, NP_PROFILE_BLOB_LEN), "an NPHU blob is the profile command's");
    check(!np_reset_cmd_is_reset(g_blob, NP_PROFILE_BLOB_LEN) && !np_token_cmd_is_token(g_blob, NP_PROFILE_BLOB_LEN),
          "an NPHU blob is neither a reset nor a token blob");
    wr_u32(g_blob, (uint32_t)NP_HUB_TOKEN_MAGIC);
    check(!np_profile_cmd_is_profile(g_blob, NP_PROFILE_BLOB_LEN), "a token blob is not the profile command's");
    check(np_profile_cmd_verify(g_blob, NP_PROFILE_BLOB_LEN, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) ==
          NP_HUB_ERR_BAD_MAGIC, "the verifier refuses another kind's magic first");
    wr_u32(g_blob, (uint32_t)NP_HUB_PROTO_MAGIC);
    check(np_profile_cmd_verify(g_blob, NP_PROFILE_BLOB_LEN, &g_taken, NP_TRANSPORT_SRC_BLE_ENCRYPTED) ==
          NP_HUB_ERR_BAD_MAGIC, "the verifier refuses a descriptor");
    check(!np_profile_cmd_is_profile(g_blob, 3U) && !np_profile_cmd_is_profile(NULL, 104U), "short or NULL is not one");
}

/* @verifies REQ-FWHUB-139#b */
static void test_refusals_before_the_store(void)
{
    static const struct { const char *name; int field; np_hub_status_t want; } C[] = {
        { "a short blob", 0, NP_HUB_ERR_INVALID_ARG },
        { "a long blob", 1, NP_HUB_ERR_INVALID_ARG },
        { "version 2", 2, NP_HUB_ERR_BAD_VERSION },
        { "request 0x03", 3, NP_HUB_ERR_INVALID_ARG },
        { "a reserved byte set", 4, NP_HUB_ERR_INVALID_ARG },
        { "a close carrying an id", 5, NP_HUB_ERR_INVALID_ARG },
        { "a close carrying a credential byte", 6, NP_HUB_ERR_INVALID_ARG },
        { "over USB-C CDC", 7, NP_HUB_ERR_TRANSPORT_REFUSED },
        { "over a mixed frame", 8, NP_HUB_ERR_TRANSPORT_REFUSED },
        { "for another helmet", 9, NP_HUB_ERR_WRONG_DEVICE },
        { "on a helmet that cannot read its serial", 10, NP_HUB_ERR_SERIAL_UNKNOWN },
        { "with another challenge", 11, NP_HUB_ERR_CHALLENGE },
        { "with no challenge outstanding", 12, NP_HUB_ERR_CHALLENGE },
    };
    for (size_t i = 0U; i < sizeof C / sizeof C[0]; i++) {
        fixture();
        uint8_t prior[16];
        build(g_id_b, CRED_B);
        (void)send();                          /* B is open before the refused blob */
        build(g_id_a, CRED_A);
        size_t len = NP_PROFILE_BLOB_LEN;
        np_transport_src_t src = NP_TRANSPORT_SRC_BLE_ENCRYPTED;
        switch (C[i].field) {
        case 0: len = NP_PROFILE_BLOB_LEN - 1U; break;
        case 1: len = NP_PROFILE_BLOB_LEN + 1U; break;
        case 2: g_blob[NP_PROFILE_OFF_VERSION] = 2U; break;
        case 3: g_blob[NP_PROFILE_OFF_REQUEST] = 3U; break;
        case 4: g_blob[NP_PROFILE_OFF_RESERVED] = 1U; break;
        case 5: build(NULL, NULL); g_blob[NP_PROFILE_OFF_ID] = 1U; break;
        case 6: build(NULL, NULL); g_blob[NP_PROFILE_BLOB_LEN - 1U] = 1U; break;
        case 7: src = NP_TRANSPORT_SRC_CDC; break;
        case 8: src = NP_TRANSPORT_SRC_MIXED; break;
        case 9: g_blob[NP_PROFILE_OFF_SERIAL] ^= 1U; break;
        case 10: g_serial_rc = NP_HUB_ERR_GENERIC; break;
        case 11: g_blob[NP_PROFILE_OFF_CHALLENGE] ^= 1U; break;
        default: g_taken.held = false; break;
        }
        np_hub_status_t rc = send_as(len, src, false);
        char name[128];
        (void)snprintf(name, sizeof name, "%s is refused with its status", C[i].name);
        check(rc == C[i].want, name);
        (void)snprintf(name, sizeof name, "%s leaves the open profile as it was and charges no attempt", C[i].name);
        check(np_profile_open_id(prior) && memcmp(prior, g_id_b, 16) == 0 && failed_count(0U) == 0U, name);
        (void)snprintf(name, sizeof name, "%s is published REFUSED with its reason", C[i].name);
        check(g_frame[0] == (uint8_t)NP_UPLOAD_REFUSED && g_frame[1] == (uint8_t)(-(int)C[i].want), name);
    }
}

/* @verifies REQ-FWHUB-139#c */
static void test_open_with_the_credential(void)
{
    fixture();
    build(g_id_a, CRED_A);
    check(send() == NP_HUB_OK, "the named profile opens with its credential");
    check(open_is(g_id_a), "the open profile is the one named");
    check(g_frame[0] == (uint8_t)NP_UPLOAD_ACCEPTED, "the verdict is ACCEPTED");

    fixture();
    build(g_id_b, CRED_B);
    check(send() == NP_HUB_OK && open_is(g_id_b), "a profile in another slot opens by its id");
}

/* @verifies REQ-FWHUB-139#c */
static void test_open_refusals(void)
{
    fixture();
    build(g_id_a, CRED_B);
    check(send() == NP_HUB_ERR_CREDENTIAL, "another profile's credential is refused CREDENTIAL");
    check(!np_profile_open_id(NULL), "nothing is open after a wrong credential");
    check(failed_count(0U) == 1U && failed_count(3U) == 0U, "the attempt is charged to the named profile only");

    fixture();
    uint8_t unknown[16];
    memset(unknown, 0x77, 16);
    build(unknown, CRED_A);
    check(send() == NP_HUB_ERR_PROFILE_UNKNOWN, "an id on no slot is refused PROFILE_UNKNOWN");
    check(failed_count(0U) == 0U && failed_count(3U) == 0U, "an unknown id charges no profile");

    fixture();
    for (int i = 0; i < (int)NP_UHDR_UNLOCK_FREE_ATTEMPTS; i++) {
        build(g_id_a, CRED_B);
        (void)send();
    }
    build(g_id_a, CRED_A);
    check(send() == NP_HUB_ERR_LOCKOUT, "inside the back-off, even the right credential is refused LOCKOUT");
    check(failed_count(0U) == NP_UHDR_UNLOCK_FREE_ATTEMPTS && !np_profile_open_id(NULL),
          "a LOCKOUT charges nothing and opens nothing");
    build(g_id_b, CRED_B);
    check(send() == NP_HUB_OK, "another profile is not locked out by the first one's failures");

    fixture();
    np_uhdr_profile_export_t ex;
    if (np_uhdr_profile_export(0U, &ex) != NP_UHDR_OK || np_uhdr_profile_delete(0U, NULL) != NP_UHDR_OK ||
        np_uhdr_profile_import(0U, &ex) != NP_UHDR_OK) {
        printf("FAIL: fixture: export and import\n");
        exit(1);
    }
    build(g_id_a, CRED_A);
    check(send() == NP_HUB_ERR_PROFILE_DORMANT, "an imported profile is refused PROFILE_DORMANT");
    check(failed_count(0U) == 0U && !np_profile_open_id(NULL), "a dormant profile is not charged and nothing opens");

    fixture();
    np_uhdr_host_profile_slot_mut(0U)->magic ^= 1U;   /* slot 0 unreadable; the id it held cannot be ruled out */
    build(g_id_a, CRED_A);
    check(send() == NP_HUB_ERR_STORE_IO, "an unreadable slot is STORE_IO, never PROFILE_UNKNOWN");
    build(g_id_b, CRED_B);
    check(send() == NP_HUB_OK, "a profile in a readable slot still opens");
}

/* @verifies REQ-FWHUB-139#d */
static void test_one_open_profile(void)
{
    fixture();
    build(g_id_a, CRED_A);
    (void)send();
    build(g_id_b, CRED_B);
    check(send() == NP_HUB_OK && open_is(g_id_b), "a second open replaces the first");

    build(g_id_a, CRED_B);
    check(send() == NP_HUB_ERR_CREDENTIAL && !np_profile_open_id(NULL),
          "a refused open closes what was open: nothing is left open");

    build(g_id_a, CRED_A);
    (void)send();
    build(NULL, NULL);
    check(send() == NP_HUB_OK && !np_profile_open_id(NULL), "a close closes the open profile");
    check(g_frame[0] == (uint8_t)NP_UPLOAD_ACCEPTED, "a close is ACCEPTED");
    check(send() == NP_HUB_OK, "a close with nothing open is ACCEPTED");
}

/* @verifies REQ-FWHUB-139#f */
static void test_open_for_a_link_that_ended(void)
{
    fixture();
    build(g_id_a, CRED_A);
    check(send_as(NP_PROFILE_BLOB_LEN, NP_TRANSPORT_SRC_BLE_ENCRYPTED, true) == NP_HUB_ERR_CHALLENGE,
          "an open whose link ended before it committed is refused");
    check(!np_profile_open_id(NULL), "and leaves no profile open for the next link");
    check(failed_count(0U) == 0U, "the credential it tested was right, so the count is clear");

    build(g_id_a, CRED_A);
    check(send() == NP_HUB_OK && open_is(g_id_a), "a blob sent on the link now up opens it");
}

/* @verifies REQ-FWHUB-139#g */
static void test_refused_during_a_session(void)
{
    fixture();
    build(g_id_b, CRED_B);
    (void)send();
    check(np_lease_claim() == NP_HUB_OK, "fixture: a session holds the lease");
    build(g_id_a, CRED_A);
    check(send() == NP_HUB_ERR_SESSION_ACTIVE, "an open during a session is refused SESSION_ACTIVE");
    check(open_is(g_id_b) && failed_count(0U) == 0U, "the open profile is unchanged and nothing is charged");
    build(NULL, NULL);
    check(send() == NP_HUB_ERR_SESSION_ACTIVE && open_is(g_id_b), "a close during a session is refused too");
    np_lease_release();
}

/* The shared core's builder (common/npps-core/src/profile_credential.rs) makes the bytes this verifier reads: its open
 * is byte for byte this test's well-formed open of the same id and credential, and its close is accepted. */
/* @verifies REQ-EMMC2-11#c */
static void test_golden_vectors(void)
{
    load_golden();
    fixture();
    golden_bytes(g_json, "serial", g_serial, 32);
    golden_bytes(g_json, "challenge", g_challenge, 16);
    memcpy(g_taken.value, g_challenge, 16);
    uint8_t id[16], cred[32], blob[NP_PROFILE_BLOB_LEN];
    golden_bytes(g_json, "profile_id", id, 16);
    golden_bytes(g_json, "credential", cred, 32);
    const char *vectors = strstr(g_json, "\"vectors\"");
    golden_bytes(strstr(vectors, "\"open\": {"), "hex", blob, sizeof blob);
    build(id, cred);
    check(memcmp(blob, g_blob, sizeof blob) == 0, "golden open: the core's blob is the hub's layout, byte for byte");
    golden_bytes(strstr(vectors, "\"close\": {"), "hex", g_blob, sizeof blob);
    check(send() == NP_HUB_OK, "golden close: the core's close is accepted");
    free(g_json);
}

int main(void)
{
    test_dispatch_by_magic();
    test_refusals_before_the_store();
    test_open_with_the_credential();
    test_open_refusals();
    test_one_open_profile();
    test_open_for_a_link_that_ended();
    test_refused_during_a_session();
    test_golden_vectors();
    printf("\n%d failure(s)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}

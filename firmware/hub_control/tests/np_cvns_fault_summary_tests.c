/*
 * Host tests — np_cvns_fault_summary (NP-SW-FAULTMSG-001 §9.6)
 *
 * Models the three platform seams (UHDR blob store, GATT notify) and the two
 * hub entry points the ATT write handlers call.  The critical section is the
 * host model in np_transport.c.
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_cvns_fault_summary.h"

/* np_transport.c consumes the one-time upload challenge at the take (REQ-FWHUB-97), so np_upload_challenge.c is linked and
 * needs the hub's TRNG seam.  Nothing here reads a challenge; the GATT server tests cover it. */
#include "np_warranty_token.h"
np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    for (size_t i = 0U; i < len; i++) { buf[i] = (uint8_t)(i * 37U + 1U); }
    return NP_HUB_OK;
}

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

/* ── Seam models ──────────────────────────────────────────────────────────── */

static uint8_t  g_store[NP_CVFS_BLOB_MAX];
static size_t   g_store_len;
static bool     g_save_fails;
static int      g_saves;
static int      g_loads;

static uint8_t  g_notified[NP_CVFS_FRAME_MAX];
static size_t   g_notified_len;
static int      g_notifies;

static uint32_t        g_posted_user;
static int             g_posted_users;
static np_hub_status_t g_confirm_rc = NP_HUB_OK;
static int             g_confirms;

np_hub_status_t np_cvfs_hal_load(uint8_t *buf, size_t cap, size_t *len_out)
{
    g_loads++;
    if (g_store_len > cap) { return NP_HUB_ERR_GENERIC; }
    memcpy(buf, g_store, g_store_len);
    *len_out = g_store_len;
    return NP_HUB_OK;
}

np_hub_status_t np_cvfs_hal_save(const uint8_t *buf, size_t len)
{
    g_saves++;
    if (g_save_fails || (len > sizeof g_store)) { return NP_HUB_ERR_GENERIC; }
    memcpy(g_store, buf, len);
    g_store_len = len;
    return NP_HUB_OK;
}

void np_cvfs_hal_notify(const uint8_t *frame, size_t len)
{
    memcpy(g_notified, frame, len);
    g_notified_len = len;
    g_notifies++;
}

np_hub_status_t np_hub_set_active_user(uint32_t user_tag)
{
    g_posted_user = user_tag;
    g_posted_users++;
    return NP_HUB_OK;
}

np_hub_status_t np_hub_cvns_reenable_confirm(void)
{
    g_confirms++;
    return g_confirm_rc;
}

static void reset_world(void)
{
    g_store_len = 0u;
    g_save_fails = false;
    g_saves = 0;
    g_notified_len = 0u;
    g_notifies = 0;
    g_posted_user = 0u;
    g_posted_users = 0;
    g_confirm_rc = NP_HUB_OK;
    g_confirms = 0;
    np_cvfs_init();
}

static size_t frame_now(uint8_t state, bool valid, uint8_t flags, uint8_t *out)
{
    size_t len = 0u;
    (void)np_cvfs_build_frame(state, valid, flags, out, NP_CVFS_FRAME_MAX, &len);
    return len;
}

/* A session's UHDR ID as the logger draws it (REQ-FWHUB-121).  sid(n) carries n in its first four bytes, so a test reads
 * back which session a record names, and twelve bytes that differ, so it is never the one-byte ID the summary refuses.
 * Four buffers rotate, so two IDs can be held at once. */
static const uint8_t *sid(uint32_t n)
{
    static uint8_t  ids[4][NP_CVFS_SESSION_ID_LEN];
    static unsigned next;
    uint8_t        *id = ids[next];
    size_t          i;
    next = (next + 1u) % 4u;
    id[0] = (uint8_t)(n & 0xFFu);
    id[1] = (uint8_t)((n >> 8) & 0xFFu);
    id[2] = (uint8_t)((n >> 16) & 0xFFu);
    id[3] = (uint8_t)((n >> 24) & 0xFFu);
    for (i = 4u; i < NP_CVFS_SESSION_ID_LEN; i++) { id[i] = (uint8_t)(0xA0u + i); }
    return id;
}

static const uint8_t *record_at(const uint8_t *f, unsigned rec)
{
    return &f[NP_CVFS_HEADER_LEN + (rec * NP_CVFS_RECORD_LEN)];
}

/* Which sid(n) record `rec` names: n when all sixteen bytes match sid(n), else 0xFFFFFFFF. */
static uint32_t session_at(const uint8_t *f, unsigned rec)
{
    const uint8_t *p = record_at(f, rec);
    uint32_t n = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    return (memcmp(p, sid(n), NP_CVFS_SESSION_ID_LEN) == 0) ? n : 0xFFFFFFFFu;
}

static uint8_t kind_at(const uint8_t *f, unsigned rec) { return record_at(f, rec)[NP_CVFS_SESSION_ID_LEN]; }
static uint8_t sides_at(const uint8_t *f, unsigned rec) { return record_at(f, rec)[NP_CVFS_SESSION_ID_LEN + 1u]; }

/* CRC-32 (IEEE, reflected), the blob's own, so a test can write a blob the version check alone refuses. */
static uint32_t test_crc32(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0u; i < n; i++) {
        c ^= p[i];
        for (unsigned b = 0u; b < 8u; b++) { c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1); }
    }
    return ~c;
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

/* ── Tests ────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-55 */
static void test_empty(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  len = 0u;
    reset_world();
    check(np_cvfs_read(f, sizeof f, &len) == NP_HUB_OK && len == 4u &&
          f[0] == NP_CVFS_WIRE_VERSION && f[1] == 0u && f[2] == 0u && f[3] == 0u,
          "empty: read before any poll is an empty frame whose flags are not marked valid");
    check(np_cvfs_current_user() == 0u, "empty: no user named");
    check(np_cvfs_build_frame(0u, false, 0u, f, NP_CVFS_FRAME_MAX - 1u, &len) == NP_HUB_ERR_INVALID_ARG,
          "empty: short buffer refused");
}

/* The same bytes CervicalFaultStatusTests.parsesTheHubsGoldenFrame (common/core) parses, plus the blanket-warning flag.
 * The IDs are written out, high bytes included, so the apps parse every byte of an ID and not only a counter's four. */
/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#c */
static void test_golden_frame_matches_app_parser(void)
{
    static const uint8_t ID_A[NP_CVFS_SESSION_ID_LEN] = {
        0x9F, 0x1C, 0x4E, 0x07, 0xD2, 0x88, 0x31, 0xB5, 0x6A, 0xE0, 0x13, 0x7C, 0x55, 0x02, 0xFB, 0x4D };
    static const uint8_t ID_B[NP_CVFS_SESSION_ID_LEN] = {
        0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10 };
    static const uint8_t ID_C[NP_CVFS_SESSION_ID_LEN] = {
        0xC3, 0x5A, 0x00, 0xFF, 0x11, 0x22, 0x33, 0x44, 0x80, 0x7F, 0x01, 0xFE, 0x10, 0xEF, 0x99, 0x66 };
    static const uint8_t EXPECTED[] = {
        0x03, 0x02, 0x03, 0x82,
        0x9F, 0x1C, 0x4E, 0x07, 0xD2, 0x88, 0x31, 0xB5, 0x6A, 0xE0, 0x13, 0x7C, 0x55, 0x02, 0xFB, 0x4D, 2, 0x00, 0, 0,
        0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10, 1, 0x00, 0, 0,
        0xC3, 0x5A, 0x00, 0xFF, 0x11, 0x22, 0x33, 0x44, 0x80, 0x7F, 0x01, 0xFE, 0x10, 0xEF, 0x99, 0x66, 4, 0x02, 0, 0,
    };
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  len;
    reset_world();
    np_cvfs_set_user(0x01020304u);
    (void)np_cvfs_record_fault(ID_A, NP_CVNS_FAULT_DATA_LOSS, 0u);
    (void)np_cvfs_record_fault(ID_B, NP_CVNS_FAULT_HR_CHANGE, 0u);
    (void)np_cvfs_record_fault(ID_C, NP_CVNS_FAULT_IMPEDANCE, NP_CVFS_SIDE_RIGHT);
    len = frame_now(2u, true, 0x02u, f);
    check(len == sizeof EXPECTED && memcmp(f, EXPECTED, len) == 0,
          "golden: bytes equal the version 3 frame the app parser is tested against");
    check(NP_CVFS_WIRE_VERSION == 3u && NP_CVFS_RECORD_LEN == 20u && NP_CVFS_SESSION_ID_LEN == 16u,
          "golden: version 3, a 20-byte record whose first 16 bytes are the session ID");
}

/* @verifies REQ-FWHUB-55 REQ-FAULTMSG-01#d */
static void test_flags_and_state(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    reset_world();
    (void)frame_now(4u, true, 0xFFu, f);
    check(f[1] == 4u && f[3] == 0x83u, "flags: only bits 0-1 of the NV report reach the wire, with the valid bit");
    (void)frame_now(4u, false, 0x03u, f);
    check(f[3] == 0u, "flags: no valid NV report -> flags 0 and the valid bit clear");
    (void)frame_now(4u, true, 0u, f);
    check(f[3] == NP_CVFS_FLAG_REPORT_VALID,
          "flags: a valid report of nothing outstanding sets only the valid bit, so it differs from no report");
    (void)frame_now(9u, true, 0u, f);
    check(f[1] == 0u, "state: an out-of-range state is sent as idle, never as a value the app rejects");
}

/* @verifies REQ-FWHUB-55 */
static void test_per_user_scope(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  len;
    reset_world();
    (void)np_cvfs_record_fault(sid(1u), NP_CVNS_FAULT_HR_CHANGE, 0u);   /* unattributed */
    np_cvfs_set_user(0xA);
    (void)np_cvfs_record_fault(sid(2u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    np_cvfs_set_user(0xB);
    (void)np_cvfs_record_fault(sid(3u), NP_CVNS_FAULT_DATA_LOSS, 0u);

    len = frame_now(0u, true, 0u, f);
    check(len == NP_CVFS_HEADER_LEN + 2u * NP_CVFS_RECORD_LEN && f[2] == 2u &&
          session_at(f, 0) == 1u && session_at(f, 1) == 3u,
          "scope: B sees the unattributed record and B's own, never A's");
    np_cvfs_set_user(0xA);
    len = frame_now(0u, true, 0u, f);
    check(len == NP_CVFS_HEADER_LEN + 2u * NP_CVFS_RECORD_LEN && session_at(f, 0) == 1u && session_at(f, 1) == 2u,
          "scope: A sees the unattributed record and A's own, never B's");
    np_cvfs_set_user(0u);
    np_cvfs_set_user(0xFFFFFFFFu);
    check(np_cvfs_current_user() == 0xAu, "scope: reserved tags never become the attribution");
}

/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#c */
static void test_newest_four_oldest_first_and_eviction(void)
{
    uint8_t  f[NP_CVFS_FRAME_MAX];
    uint32_t c;
    size_t   len;
    reset_world();
    for (c = 1u; c <= 10u; c++) {
        (void)np_cvfs_record_fault(sid(c), NP_CVNS_FAULT_WATCHDOG, 0u);
    }
    len = frame_now(0u, true, 0u, f);
    check(f[2] == 4u && session_at(f, 0) == 7u && session_at(f, 3) == 10u,
          "window: the four newest, oldest first");
    check(len == NP_CVFS_FRAME_MAX && len == 84u,
          "window: four records of a 16-byte ID make the largest frame, 84 bytes");

    /* Only 8 are kept: after persisting and reloading, 3..10 remain. */
    np_cvfs_poll(0u, true, 0u);
    np_cvfs_init();
    np_cvfs_set_user(0x77u);   /* a user with nothing of their own */
    (void)np_cvfs_record_fault(sid(11u), NP_CVNS_FAULT_WATCHDOG, 0u);  /* evicts 3 */
    np_cvfs_set_user(0x78u);
    (void)frame_now(0u, true, 0u, f);
    check(f[2] == 4u && session_at(f, 0) == 7u && session_at(f, 3) == 10u,
          "eviction: store holds 8 across users; oldest drops first");
}

/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#b */
static void test_record_validation(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    uint8_t same[NP_CVFS_SESSION_ID_LEN];
    reset_world();
    check(np_cvfs_record_fault(sid(1u), NP_CVNS_FAULT_NONE, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: NONE refused");
    check(np_cvfs_record_fault(sid(1u), (np_cvns_fault_reason_t)6, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: unknown kind refused");
    check(np_cvfs_record_fault(NULL, NP_CVNS_FAULT_HR_CHANGE, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: no session ID refused");
    memset(same, 0x00, sizeof same);
    check(np_cvfs_record_fault(same, NP_CVNS_FAULT_HR_CHANGE, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: an all-zero ID, what an absent ID reads as, refused");
    memset(same, 0xFF, sizeof same);
    check(np_cvfs_record_fault(same, NP_CVNS_FAULT_HR_CHANGE, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: an all-0xFF ID, what erased flash reads as, refused");
    memset(same, 0x5A, sizeof same);
    check(np_cvfs_record_fault(same, NP_CVNS_FAULT_HR_CHANGE, 0u) == NP_HUB_ERR_INVALID_ARG,
          "record: any ID of one repeated byte is refused, as the logger never names a file by one");
    check(frame_now(0u, true, 0u, f) == NP_CVFS_HEADER_LEN && g_notifies == 0,
          "record: nothing refused reached the list");

    (void)np_cvfs_record_fault(sid(2u), NP_CVNS_FAULT_HR_CHANGE, NP_CVFS_SIDE_LEFT);
    (void)np_cvfs_record_fault(sid(3u), NP_CVNS_FAULT_IMPEDANCE, 0xFFu);
    (void)frame_now(0u, true, 0u, f);
    check(f[2] == 2u && sides_at(f, 0) == 0u && kind_at(f, 0) == (uint8_t)NP_CVNS_FAULT_HR_CHANGE,
          "record: a side mask on a non-pad fault is dropped");
    check(sides_at(f, 1) == 0x03u && kind_at(f, 1) == (uint8_t)NP_CVNS_FAULT_IMPEDANCE,
          "record: reserved side bits are dropped");
    check(record_at(f, 1)[NP_CVFS_SESSION_ID_LEN + 2u] == 0u && record_at(f, 1)[NP_CVFS_SESSION_ID_LEN + 3u] == 0u,
          "record: the two reserved bytes are zero");
}

/* @verifies REQ-FWHUB-55 */
static void test_side_mask(void)
{
    check(np_cvfs_pad_side_mask(9.0f, 2.0f) == NP_CVFS_SIDE_LEFT, "sides: left out of window");
    check(np_cvfs_pad_side_mask(2.0f, 9.0f) == NP_CVFS_SIDE_RIGHT, "sides: right out of window");
    check(np_cvfs_pad_side_mask(9.0f, 9.0f) == 0x03u, "sides: both out of window");
    check(np_cvfs_pad_side_mask(NAN, 2.0f) == NP_CVFS_SIDE_LEFT, "sides: NaN counts as failing");
    check(np_cvfs_pad_side_mask(0.0f, 2.0f) == NP_CVFS_SIDE_LEFT, "sides: zero counts as failing");
    check(np_cvfs_pad_side_mask(2.0f, 3.0f) == 0x03u,
          "sides: a pad fault with both in window names both, never neither");
}

/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#d */
static void test_persistence_round_trip(void)
{
    uint8_t a[NP_CVFS_FRAME_MAX];
    uint8_t b[NP_CVFS_FRAME_MAX];
    size_t  la;
    size_t  lb;
    reset_world();
    np_cvfs_set_user(0xC0FFEEu);
    (void)np_cvfs_record_fault(sid(5u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    (void)np_cvfs_record_fault(sid(6u), NP_CVNS_FAULT_IMPEDANCE, NP_CVFS_SIDE_LEFT);
    la = frame_now(1u, true, 0x01u, a);
    np_cvfs_poll(1u, true, 0x01u);
    check(g_saves == 1 && g_store_len == 6u + 2u * NP_CVFS_BLOB_ENTRY_LEN + 4u && NP_CVFS_BLOB_ENTRY_LEN == 22u &&
          g_store[0] == NP_CVFS_BLOB_VERSION && NP_CVFS_BLOB_VERSION == 2u,
          "persist: one save of a version 2 blob whose entries carry the 16-byte ID");

    np_cvfs_init();   /* power cycle */
    lb = frame_now(1u, true, 0x01u, b);
    check(np_cvfs_current_user() == 0xC0FFEEu, "persist: the named user survives a power cycle");
    check(la == lb && memcmp(a, b, la) == 0 && session_at(b, 0) == 5u && session_at(b, 1) == 6u,
          "persist: the frame, each session ID whole, is identical after reload");

    np_cvfs_poll(1u, true, 0x01u);
    check(g_saves == 1, "persist: nothing changed -> no second save");
}

/* @verifies REQ-FWHUB-55 REQ-FWHUB-122#d */
static void test_corrupt_blob_starts_empty(void)
{
    uint8_t good[NP_CVFS_BLOB_MAX];
    size_t  good_len;
    uint8_t f[NP_CVFS_FRAME_MAX];

    reset_world();
    np_cvfs_set_user(0x55u);
    (void)np_cvfs_record_fault(sid(9u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    np_cvfs_poll(0u, true, 0u);
    memcpy(good, g_store, g_store_len);
    good_len = g_store_len;

    g_store[good_len - 1u] ^= 0x01u;
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == 4u && np_cvfs_current_user() == 0u, "corrupt: CRC mismatch -> empty");

    memcpy(g_store, good, good_len);
    g_store[0] = 0x03u;
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == 4u, "corrupt: unknown version -> empty");

    memcpy(g_store, good, good_len);
    g_store_len = good_len - 1u;
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == 4u, "corrupt: truncated -> empty");

    g_store_len = 3u;
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == 4u, "corrupt: runt -> empty");

    /* A stored ID of one repeated byte is no ID: the blob is not half-used. */
    memcpy(g_store, good, good_len);
    g_store_len = good_len;
    memset(&g_store[6u + 4u], 0x00, NP_CVFS_SESSION_ID_LEN);
    put_le32(&g_store[good_len - 4u], test_crc32(g_store, good_len - 4u));
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == 4u && np_cvfs_current_user() == 0u,
          "corrupt: a stored all-zero session ID, CRC good -> empty");

    memcpy(g_store, good, good_len);
    g_store_len = good_len;
    np_cvfs_init();
    check(frame_now(0u, true, 0u, f) == NP_CVFS_HEADER_LEN + NP_CVFS_RECORD_LEN &&
          np_cvfs_current_user() == 0x55u && session_at(f, 0) == 9u,
          "corrupt: the untouched blob still loads (the checks above were the corruption)");
}

/* A version 1 blob held the device session count where version 2 holds the session's UHDR ID (REQ-FWHUB-122).  A
 * well-formed one, CRC good, starts the list empty: a count is not converted to an ID, and nothing is half-used. */
/* @verifies REQ-FWHUB-122#d */
static void test_version_1_blob_starts_empty(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  o = 0u;

    reset_world();
    g_store[o++] = 0x01u;                       /* version 1 */
    put_le32(&g_store[o], 0x55u); o += 4u;      /* current user */
    g_store[o++] = 1u;                          /* one entry */
    put_le32(&g_store[o], 0x55u); o += 4u;      /* entry: user tag */
    put_le32(&g_store[o], 9u); o += 4u;         /*        device session count */
    g_store[o++] = (uint8_t)NP_CVNS_FAULT_HR_CHANGE;
    g_store[o++] = 0u;
    put_le32(&g_store[o], test_crc32(g_store, o)); o += 4u;
    g_store_len = o;

    g_loads = 0;
    np_cvfs_init();
    check(g_loads == 1 && frame_now(0u, true, 0u, f) == NP_CVFS_HEADER_LEN && np_cvfs_current_user() == 0u,
          "v1: a well-formed version 1 blob is read and discarded: no record, no user named");

    np_cvfs_set_user(0x55u);
    (void)np_cvfs_record_fault(sid(12u), NP_CVNS_FAULT_DATA_LOSS, 0u);
    np_cvfs_poll(0u, true, 0u);
    check(g_store[0] == NP_CVFS_BLOB_VERSION && g_store_len == 6u + NP_CVFS_BLOB_ENTRY_LEN + 4u,
          "v1: the next save replaces it with a version 2 blob");
}

/* @verifies REQ-FWHUB-55 */
static void test_failed_save_retries(void)
{
    reset_world();
    (void)np_cvfs_record_fault(sid(1u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    g_save_fails = true;
    np_cvfs_poll(0u, true, 0u);
    check(g_saves == 1 && g_store_len == 0u, "retry: first save failed");
    g_save_fails = false;
    np_cvfs_poll(0u, true, 0u);
    check(g_saves == 2 && g_store_len > 0u, "retry: the next poll saves it");
}

/* @verifies REQ-FWHUB-55 */
static void test_notify_only_on_change(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  len = 0u;
    reset_world();
    np_cvfs_poll(0u, true, 0u);
    check(g_notifies == 1 && g_notified_len == 4u, "notify: first poll publishes");
    np_cvfs_poll(0u, true, 0u);
    check(g_notifies == 1, "notify: unchanged -> silent");
    np_cvfs_poll(2u, true, 0u);
    check(g_notifies == 2 && g_notified[1] == 2u, "notify: re-enable state change publishes");
    np_cvfs_poll(2u, true, 0x02u);
    check(g_notifies == 3 && g_notified[3] == (0x02u | NP_CVFS_FLAG_REPORT_VALID), "notify: flag change publishes");
    (void)np_cvfs_record_fault(sid(8u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    np_cvfs_poll(2u, true, 0x02u);
    check(g_notifies == 4 && g_notified[2] == 1u, "notify: a new fault publishes");
    check(np_cvfs_read(f, sizeof f, &len) == NP_HUB_OK && len == g_notified_len &&
          memcmp(f, g_notified, len) == 0, "read: returns the last published frame");
}

/* @verifies REQ-FWHUB-55 */
static void test_active_user_write(void)
{
    const uint8_t ok[4]   = { 0x04, 0x03, 0x02, 0x01 };
    const uint8_t zero[4] = { 0, 0, 0, 0 };
    const uint8_t any[4]  = { 0xFF, 0xFF, 0xFF, 0xFF };
    reset_world();
    check(np_cvfs_on_active_user_write(ok, 3u) == NP_HUB_ERR_INVALID_ARG, "user write: 3 bytes refused");
    check(np_cvfs_on_active_user_write(ok, 5u) == NP_HUB_ERR_INVALID_ARG, "user write: 5 bytes refused");
    check(np_cvfs_on_active_user_write(zero, 4u) == NP_HUB_ERR_INVALID_ARG, "user write: 0 refused");
    check(np_cvfs_on_active_user_write(any, 4u) == NP_HUB_ERR_INVALID_ARG, "user write: 0xFFFFFFFF refused");
    check(np_cvfs_on_active_user_write(NULL, 4u) == NP_HUB_ERR_INVALID_ARG, "user write: NULL refused");
    check(g_posted_users == 0, "user write: nothing refused reached the hub");
    check(np_cvfs_on_active_user_write(ok, 4u) == NP_HUB_OK && g_posted_user == 0x01020304u,
          "user write: little-endian tag posted to the hub (same tag the apps derive)");
    check(np_cvfs_current_user() == 0u,
          "user write: attribution waits until the heartbeat forwards the tag to the safety MCU");
}

/* @verifies REQ-CVNS-09#f */
static void test_reenable_confirm_write(void)
{
    const uint8_t one = 0x01u;
    const uint8_t two = 0x02u;
    reset_world();
    check(np_cvfs_on_reenable_confirm_write(&two, 1u) == NP_HUB_ERR_INVALID_ARG, "confirm: 0x02 refused");
    check(np_cvfs_on_reenable_confirm_write(&one, 2u) == NP_HUB_ERR_INVALID_ARG, "confirm: 2 bytes refused");
    check(np_cvfs_on_reenable_confirm_write(NULL, 1u) == NP_HUB_ERR_INVALID_ARG, "confirm: NULL refused");
    check(g_confirms == 0, "confirm: nothing refused reached the re-enable manager");
    check(np_cvfs_on_reenable_confirm_write(&one, 1u) == NP_HUB_OK && g_confirms == 1, "confirm: 0x01 forwarded");
    g_confirm_rc = NP_HUB_ERR_SAFETY_REJECTED;
    check(np_cvfs_on_reenable_confirm_write(&one, 1u) == NP_HUB_ERR_SAFETY_REJECTED,
          "confirm: a rejection outside the confirm window reaches the app as a failed write");
}

/* OI-NVRAM-17: the boot check refused UHDR.  The summary still works from
 * RAM, but nothing is loaded from UHDR and no poll saves to it. */
/* @verifies REQ-FWHUB-55 */
static void test_unpersisted_never_touches_uhdr(void)
{
    uint8_t f[NP_CVFS_FRAME_MAX];
    size_t  len;
    reset_world();
    np_cvfs_set_user(0xC0FFEEu);
    (void)np_cvfs_record_fault(sid(5u), NP_CVNS_FAULT_HR_CHANGE, 0u);
    np_cvfs_poll(1u, true, 0x01u);             /* a stored blob exists */
    check(g_saves == 1 && g_store_len > 0u, "unpersisted: setup stored a blob");

    g_loads = 0;
    g_saves = 0;
    g_notifies = 0;
    np_cvfs_init_unpersisted();
    check(g_loads == 0, "unpersisted: the stored blob is not loaded");
    len = frame_now(1u, true, 0x01u, f);
    check(len == NP_CVFS_HEADER_LEN && np_cvfs_current_user() == 0u,
          "unpersisted: starts empty with no user named");

    (void)np_cvfs_record_fault(sid(7u), NP_CVNS_FAULT_IMPEDANCE, NP_CVFS_SIDE_LEFT);
    np_cvfs_poll(1u, true, 0x01u);
    np_cvfs_poll(1u, true, 0x01u);
    check(g_saves == 0, "unpersisted: no poll saves to UHDR");
    len = frame_now(1u, true, 0x01u, f);
    check(len == NP_CVFS_HEADER_LEN + NP_CVFS_RECORD_LEN && session_at(f, 0u) == 7u,
          "unpersisted: the fault is still framed from RAM");
    check(g_notifies == 1, "unpersisted: and still notified");

    np_cvfs_init();                            /* the next permitted boot */
    len = frame_now(1u, true, 0x01u, f);
    check(g_loads == 1 && np_cvfs_current_user() == 0xC0FFEEu &&
          len == NP_CVFS_HEADER_LEN + NP_CVFS_RECORD_LEN && session_at(f, 0u) == 5u,
          "unpersisted: the next np_cvfs_init() loads the blob the refused boot left alone");
}

int main(void)
{
    printf("── np_cvns_fault_summary_tests (NP-SW-FAULTMSG-001 §9.6) ──\n");
    test_empty();
    test_golden_frame_matches_app_parser();
    test_flags_and_state();
    test_per_user_scope();
    test_newest_four_oldest_first_and_eviction();
    test_record_validation();
    test_side_mask();
    test_persistence_round_trip();
    test_corrupt_blob_starts_empty();
    test_version_1_blob_starts_empty();
    test_failed_save_retries();
    test_notify_only_on_change();
    test_active_user_write();
    test_reenable_confirm_write();
    test_unpersisted_never_touches_uhdr();
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}

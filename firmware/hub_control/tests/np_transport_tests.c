/*
 * NeurOne Hub Control — Protocol Transport Host Tests (OI-HUB-MAIN-01)
 * Document: NP-FW-HUB-001 Rev 1 §2
 *
 * Host-native tests for the length-prefixed reassembly + single-slot mailbox:
 *   - single-chunk and fragmented delivery reassemble identically
 *   - split length prefix
 *   - malformed length (0 / > NP_HUB_PROTO_BLOB_MAX) discarded
 *   - receive timeout when nothing is ready
 *   - busy backpressure (second blob refused until pickup)
 *   - reset() aborts a partial frame without corrupting the next
 *   - undersized receive buffer drops the blob and frees the mailbox
 *   - max-size blob round-trips through the buffers
 *   - the mailbox lease: a lent blob holds the slot, and release zeroes it
 *
 * The wait/signal/critical HAL is host-modeled in np_transport.c (NPTEST_HOST):
 * wait() reports whether a blob is latched, so tests feed-then-receive.
 * IEC 62304 Class B — SW-02 hub control.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_transport.h"

/* np_transport.c consumes the one-time upload challenge at the take (REQ-FWHUB-97), so np_upload_challenge.c is linked and
 * needs the hub's TRNG seam.  The lease tests below check that the take consumes it; the GATT server tests cover the read. */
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

/* Build a framed stream: 4-byte LE length prefix + `len` bytes of pattern. */
static size_t frame(uint8_t *out, size_t payload_len)
{
    out[0] = (uint8_t)(payload_len & 0xFFU);
    out[1] = (uint8_t)((payload_len >> 8) & 0xFFU);
    out[2] = (uint8_t)((payload_len >> 16) & 0xFFU);
    out[3] = (uint8_t)((payload_len >> 24) & 0xFFU);
    for (size_t i = 0; i < payload_len; i++) {
        out[NP_TRANSPORT_LEN_PREFIX + i] = (uint8_t)((i * 3U + 1U) & 0xFFU);
    }
    return NP_TRANSPORT_LEN_PREFIX + payload_len;
}

/* True if `buf` holds the pattern payload of `len` produced by frame(). */
static bool payload_ok(const uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (buf[i] != (uint8_t)((i * 3U + 1U) & 0xFFU)) { return false; }
    }
    return true;
}

static uint8_t g_out[NP_HUB_PROTO_BLOB_MAX];

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-04 */
static void test_single_chunk(void)
{
    np_transport_init();
    uint8_t framed[4 + 64];
    size_t  n = frame(framed, 64U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n) == NP_HUB_OK, "single: feed ok");

    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK,
          "single: receive ok");
    check(got == 64U, "single: length correct");
    check(payload_ok(g_out, 64U), "single: payload correct");
}

/* @verifies REQ-FWHUB-04 */
static void test_fragmented(void)
{
    np_transport_init();
    uint8_t framed[4 + 200];
    size_t  n = frame(framed, 200U);
    /* Deliver in awkward fragments: 2, 5, 100, remainder. */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, 2U) == NP_HUB_OK, "frag: chunk 1 (split prefix)");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed + 2, 5U) == NP_HUB_OK, "frag: chunk 2");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed + 7, 100U) == NP_HUB_OK, "frag: chunk 3");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed + 107, n - 107) == NP_HUB_OK, "frag: chunk 4");

    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK,
          "frag: receive ok");
    check(got == 200U && payload_ok(g_out, 200U), "frag: reassembled payload correct");
}

/* @verifies REQ-FWHUB-04 */
static void test_bad_length_zero(void)
{
    np_transport_init();
    uint8_t prefix[4] = { 0, 0, 0, 0 };  /* length 0 */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, prefix, sizeof prefix) == NP_HUB_ERR_INVALID_ARG,
          "bad-zero: zero length rejected");
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 0U, NULL, NULL) == NP_HUB_ERR_TIMEOUT,
          "bad-zero: nothing latched");
}

/* @verifies REQ-FWHUB-04 */
static void test_bad_length_too_big(void)
{
    np_transport_init();
    uint32_t big = (uint32_t)NP_HUB_PROTO_BLOB_MAX + 1U;
    uint8_t prefix[4] = {
        (uint8_t)(big & 0xFFU), (uint8_t)((big >> 8) & 0xFFU),
        (uint8_t)((big >> 16) & 0xFFU), (uint8_t)((big >> 24) & 0xFFU)
    };
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, prefix, sizeof prefix) == NP_HUB_ERR_INVALID_ARG,
          "bad-big: over-max length rejected");
    /* After discard, a valid frame still parses. */
    uint8_t framed[4 + 16];
    size_t  n = frame(framed, 16U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n) == NP_HUB_OK, "bad-big: recovers for next frame");
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == 16U, "bad-big: next frame received");
}

/* @verifies REQ-FWHUB-04 */
static void test_receive_timeout(void)
{
    np_transport_init();
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 5U, NULL, NULL) == NP_HUB_ERR_TIMEOUT,
          "timeout: no data → timeout");
}

/* @verifies REQ-FWHUB-04 */
static void test_busy_backpressure(void)
{
    np_transport_init();
    uint8_t a[4 + 32];
    uint8_t b[4 + 48];
    (void)frame(a, 32U);
    size_t nb = frame(b, 48U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, a, sizeof a) == NP_HUB_OK, "busy: blob A completes");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, b, nb) == NP_HUB_ERR_SESSION_ACTIVE,
          "busy: blob B refused while A pending");

    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == 32U, "busy: A received");
    /* Mailbox now free — resend B. */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, b, nb) == NP_HUB_OK, "busy: B accepted after pickup");
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == 48U && payload_ok(g_out, 48U), "busy: B received");
}

/* @verifies REQ-FWHUB-04 */
static void test_reset_aborts_partial(void)
{
    np_transport_init();
    uint8_t framed[4 + 100];
    size_t  n = frame(framed, 100U);
    /* Feed prefix + half the payload, then abort. */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, 4U + 40U) == NP_HUB_OK, "reset: partial fed");
    np_transport_reset();
    /* A fresh frame must parse cleanly against the reset state. */
    uint8_t fresh[4 + 24];
    size_t  fn = frame(fresh, 24U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, fresh, fn) == NP_HUB_OK, "reset: fresh frame fed");
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == 24U && payload_ok(g_out, 24U),
          "reset: fresh frame received (no stale bytes)");
    (void)n;
}

/* @verifies REQ-FWHUB-04 */
static void test_receive_buffer_too_small(void)
{
    np_transport_init();
    uint8_t framed[4 + 80];
    size_t  n = frame(framed, 80U);
    (void)np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n);

    uint8_t small[40];
    size_t  got = 999;
    check(np_hal_proto_queue_receive(small, sizeof small, &got, 10U, NULL, NULL) ==
          NP_HUB_ERR_PARAMS_TOO_LONG, "small-buf: oversized blob rejected");
    /* Mailbox freed — a later receive must not re-deliver the dropped blob. */
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 0U, NULL, NULL) == NP_HUB_ERR_TIMEOUT,
          "small-buf: mailbox freed after drop");
}

/* @verifies REQ-FWHUB-04 */
static void test_null_args(void)
{
    np_transport_init();
    size_t got = 0;
    check(np_hal_proto_queue_receive(NULL, 10U, &got, 0U, NULL, NULL) == NP_HUB_ERR_INVALID_ARG,
          "null: receive NULL buf rejected");
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, NULL, 0U, NULL, NULL) == NP_HUB_ERR_INVALID_ARG,
          "null: receive NULL out-len rejected");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, NULL, 4U) == NP_HUB_ERR_INVALID_ARG,
          "null: feed NULL data rejected");
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, NULL, 0U) == NP_HUB_OK, "null: zero-length feed is a no-op");
}

/* @verifies REQ-FWHUB-04 */
static void test_max_size_blob(void)
{
    np_transport_init();
    static uint8_t framed[NP_TRANSPORT_LEN_PREFIX + NP_HUB_PROTO_BLOB_MAX];
    size_t payload = NP_HUB_PROTO_BLOB_MAX;
    size_t n = frame(framed, payload);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n) == NP_HUB_OK, "max: full-size blob fed");
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == payload && payload_ok(g_out, payload),
          "max: full-size blob received intact");
}

/* ── REQ-FWHUB-84 (a): no protocol byte stays in the reassembly buffer ─────────── */

static bool blob_all_zero(void)
{
    size_t n = 0;
    const uint8_t *b = np_transport_test_blob(&n);
    for (size_t i = 0; i < n; i++) {
        if (b[i] != 0U) { return false; }
    }
    return true;
}

/* @verifies REQ-FWHUB-84#a */
static void test_wipe_after_receive(void)
{
    np_transport_init();
    uint8_t framed[4 + 200];
    size_t  n = frame(framed, 200U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n) == NP_HUB_OK, "wipe: blob fed");
    check(!blob_all_zero(), "wipe: the latched blob is in the buffer before pickup");
    size_t got = 0;
    check(np_hal_proto_queue_receive(g_out, sizeof g_out, &got, 10U, NULL, NULL) == NP_HUB_OK &&
          got == 200U && payload_ok(g_out, 200U), "wipe: the consumer receives it intact");
    check(blob_all_zero(), "wipe: the buffer is zero once the consumer has the blob");
}

/* @verifies REQ-FWHUB-84#a */
static void test_wipe_after_drop(void)
{
    np_transport_init();
    uint8_t framed[4 + 80];
    size_t  n = frame(framed, 80U);
    (void)np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n);
    uint8_t small[40];
    size_t  got = 0;
    check(np_hal_proto_queue_receive(small, sizeof small, &got, 10U, NULL, NULL) == NP_HUB_ERR_PARAMS_TOO_LONG,
          "wipe-drop: oversized blob refused");
    check(blob_all_zero(), "wipe-drop: a dropped blob is zeroed too");
}

/* @verifies REQ-FWHUB-84#a */
static void test_wipe_partial_on_reset(void)
{
    np_transport_init();
    uint8_t framed[4 + 100];
    (void)frame(framed, 100U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, 4U + 60U) == NP_HUB_OK, "wipe-reset: partial fed");
    check(!blob_all_zero(), "wipe-reset: the partial payload is in the buffer");
    np_transport_reset();
    check(blob_all_zero(), "wipe-reset: an abandoned partial frame is zeroed");
}

/* ── The mailbox lease (np_transport_take / np_transport_release) ──────────────
 * task_protocol_rx verifies the blob in the mailbox's own buffer instead of a
 * copy (NP-FW-HUB-001 §2.3).  The single slot must hold for the whole lease:
 * nothing may write the lent bytes, and no second blob may be latched. */

/* @verifies REQ-FWHUB-04 */
static void test_lease_holds_the_slot(void)
{
    np_transport_init();
    uint8_t framed[4 + 120];
    size_t  n = frame(framed, 120U);
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n) == NP_HUB_OK, "lease: blob fed");

    const uint8_t *blob = NULL;
    size_t         len  = 0U;
    check(np_transport_take(10U, &blob, &len, NULL, NULL) == NP_HUB_OK && blob != NULL && len == 120U &&
          payload_ok(blob, 120U), "lease: the blob is lent intact, in place");

    uint8_t other[4 + 30];
    size_t  m = frame(other, 30U);
    other[NP_TRANSPORT_LEN_PREFIX] = 0xEEU;   /* a byte that would show if it landed in the lent buffer */
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, other, m) == NP_HUB_ERR_SESSION_ACTIVE,
          "lease: a second blob is refused while the first is lent");
    check(payload_ok(blob, 120U), "lease: and the lent bytes are unchanged");

    const uint8_t *again = NULL;
    size_t         alen  = 0U;
    check(np_transport_take(0U, &again, &alen, NULL, NULL) == NP_HUB_ERR_TIMEOUT && again == NULL && alen == 0U,
          "lease: a second take is refused while the blob is lent");

    np_transport_release();
    check(np_transport_feed(NP_TRANSPORT_SRC_CDC, other, m) == NP_HUB_OK, "lease: the next blob is accepted once released");
    check(np_transport_take(10U, &blob, &len, NULL, NULL) == NP_HUB_OK && len == 30U && blob[0] == 0xEEU,
          "lease: and it is lent in its turn");
    np_transport_release();
}

/* @verifies REQ-FWHUB-04 */
static void test_lease_timeout_and_args(void)
{
    np_transport_init();
    const uint8_t *blob = (const uint8_t *)1;
    size_t         len  = 99U;
    check(np_transport_take(0U, &blob, &len, NULL, NULL) == NP_HUB_ERR_TIMEOUT && blob == NULL && len == 0U,
          "lease: nothing to take times out and lends nothing");
    check(np_transport_take(0U, NULL, &len, NULL, NULL) == NP_HUB_ERR_INVALID_ARG, "lease: NULL blob_out refused");
    check(np_transport_take(0U, &blob, NULL, NULL, NULL) == NP_HUB_ERR_INVALID_ARG, "lease: NULL len_out refused");
}

/* @verifies REQ-FWHUB-84#a */
static void test_wipe_after_release(void)
{
    np_transport_init();
    uint8_t framed[4 + 150];
    size_t  n = frame(framed, 150U);
    (void)np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n);
    const uint8_t *blob = NULL;
    size_t         len  = 0U;
    check(np_transport_take(10U, &blob, &len, NULL, NULL) == NP_HUB_OK && len == 150U, "wipe-lease: blob lent");
    check(!blob_all_zero(), "wipe-lease: the lent blob is in the buffer during the lease");
    np_transport_release();
    check(blob_all_zero(), "wipe-lease: the buffer is zero once the lease is released");
}

/* The take is where task_protocol_rx consumes the one-time upload challenge and learns who sent the blob: both in the
 * take's critical section, whatever then becomes of the blob, and a take that finds no blob consumes nothing. */
/* @verifies REQ-FWHUB-97#c */
static void test_lease_take_consumes_challenge(void)
{
    np_transport_init();
    np_upload_challenge_init();
    uint8_t issued[NP_UPLOAD_CHALLENGE_LEN];
    check(np_upload_challenge_issue(issued) == NP_HUB_OK && np_upload_challenge_test_outstanding(),
          "lease-chal: a challenge is outstanding");

    const uint8_t        *blob  = NULL;
    size_t                len   = 0U;
    np_upload_challenge_t taken;
    memset(&taken, 0, sizeof taken);
    check(np_transport_take(0U, &blob, &len, &taken, NULL) == NP_HUB_ERR_TIMEOUT && !taken.held &&
          np_upload_challenge_test_outstanding(), "lease-chal: a take with no blob consumes nothing");

    uint8_t framed[4 + 50];
    size_t  n = frame(framed, 50U);
    (void)np_transport_feed(NP_TRANSPORT_SRC_CDC, framed, n);
    check(np_transport_take(10U, &blob, &len, &taken, NULL) == NP_HUB_OK && len == 50U,
          "lease-chal: the blob is lent");
    check(taken.held && memcmp(taken.value, issued, sizeof issued) == 0,
          "lease-chal: the take hands over the challenge that was outstanding");
    check(!np_upload_challenge_test_outstanding(), "lease-chal: and none is left outstanding");
    np_transport_release();
    np_upload_challenge_wipe(&taken);
}

/* @verifies REQ-FWHUB-102#c */
static void test_lease_take_reports_source(void)
{
    np_transport_init();
    uint8_t framed[4 + 40];
    size_t  n = frame(framed, 40U);
    const uint8_t     *blob = NULL;
    size_t             len  = 0U;
    np_transport_src_t src  = NP_TRANSPORT_SRC_MIXED;

    check(np_transport_take(0U, &blob, &len, NULL, &src) == NP_HUB_ERR_TIMEOUT && src == NP_TRANSPORT_SRC_NONE,
          "lease-src: no blob reports no source");
    (void)np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, framed, n);
    check(np_transport_take(10U, &blob, &len, NULL, &src) == NP_HUB_OK && src == NP_TRANSPORT_SRC_BLE_ENCRYPTED,
          "lease-src: the take reports the encrypted-BLE source");
    np_transport_release();

    (void)np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, framed, 10U);
    (void)np_transport_feed(NP_TRANSPORT_SRC_CDC, framed + 10, n - 10U);
    check(np_transport_take(10U, &blob, &len, NULL, &src) == NP_HUB_OK && src == NP_TRANSPORT_SRC_MIXED,
          "lease-src: a frame from two transports is reported MIXED");
    np_transport_release();
}

int main(void)
{
    printf("── np_transport_tests (OI-HUB-MAIN-01) ──\n");

    test_single_chunk();
    test_fragmented();
    test_bad_length_zero();
    test_bad_length_too_big();
    test_receive_timeout();
    test_busy_backpressure();
    test_reset_aborts_partial();
    test_receive_buffer_too_small();
    test_null_args();
    test_max_size_blob();
    test_wipe_after_receive();
    test_wipe_after_drop();
    test_wipe_partial_on_reset();
    test_lease_holds_the_slot();
    test_lease_timeout_and_args();
    test_wipe_after_release();
    test_lease_take_consumes_challenge();
    test_lease_take_reports_source();

    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}

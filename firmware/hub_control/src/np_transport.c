/*
 * NeurOne Hub Control Program — App Protocol Transport (OI-HUB-MAIN-01)
 * Document: NP-FW-HUB-001 Rev 1 §2
 *
 * Length-prefixed reassembly of a protocol blob arriving in fragments over BLE
 * GATT or USB-C CDC, into a single-slot mailbox drained by task_protocol_rx.
 * See np_transport.h for the wire framing and the producer/consumer contract.
 *
 * The reassembly + mailbox logic here is transport-agnostic and host-tested; the
 * wait/signal/critical primitives (OI-HUB-MAIN-01a..e) are the only platform
 * boundary.
 */

#include "np_transport.h"
#include <string.h>

#include "np_upload_challenge.h"   /* REQ-FWHUB-97: taking a blob consumes the one-time upload challenge */

/* ── Shared reassembly + mailbox state (guarded by the critical-section HAL) ──── */

static uint8_t s_blob[NP_HUB_PROTO_BLOB_MAX]; /* reassembly + latched blob        */
static uint8_t s_hdr[NP_TRANSPORT_LEN_PREFIX];/* length-prefix accumulator         */
static size_t  s_hdr_got;                     /* prefix bytes received so far      */
static size_t  s_expected;                    /* blob length once prefix parsed    */
static size_t  s_received;                    /* blob bytes received so far        */
static bool    s_complete;                    /* a whole blob awaits pickup        */
static size_t  s_complete_len;                /* latched blob length               */
static bool    s_leased;                      /* the latched blob is lent to the consumer (np_transport_take):
                                               * s_complete stays true while it is, so the producer is refused
                                               * as it is while the blob waits; the single slot is the lent buffer */
static np_transport_src_t s_frame_src;        /* who sent the frame being collected (REQ-FWHUB-102 (c)) */
static np_transport_src_t s_complete_src;     /* who sent the latched blob          */
/* The link a blob came over (NP-FW-HUB-001 4.9.5, REQ-FWHUB-139 (f)).  s_link_epoch counts np_transport_reset() calls,
 * which the link layer makes at every disconnect; s_complete_epoch is its value when the latched blob completed.  A reset
 * drops any partial frame, so every byte of a latched blob arrived after the reset that set its epoch. */
static uint32_t s_link_epoch;
static uint32_t s_complete_epoch;

/* ── Non-elidable zeroing (OI-PRIV-39, REQ-FWHUB-84) ─────────────────────────────
 * memset_explicit() is C23 and the firmware is built -std=c11: call memset
 * through a volatile function pointer the compiler cannot prove dead, as
 * firmware/uhdr_key does, so a clear of a buffer that is not read again is not
 * removed. */
static void *(*const volatile np_transport_memset_fn)(void *, int, size_t) = memset;

static void wipe(void *dst, size_t len)
{
    np_transport_memset_fn(dst, 0, len);
}

/* Reset the reassembly cursors, and zero the payload bytes of a frame that was
 * still being collected (a malformed, abandoned or reset frame), so a partial
 * protocol is not left in RAM (REQ-FWHUB-84 (a)).  Never touches a latched,
 * completed blob: s_received is 0 once a blob is latched, because latching
 * calls this.  Caller holds the critical section. */
static void reset_frame(void)
{
    if (s_received > 0U) {
        wipe(s_blob, s_received);
    }
    wipe(s_hdr, sizeof s_hdr);
    s_hdr_got  = 0U;
    s_expected = 0U;
    s_received = 0U;
    s_frame_src = NP_TRANSPORT_SRC_NONE;
}

/* ── Init ─────────────────────────────────────────────────────────────────────── */

void np_transport_init(void)
{
    np_transport_hal_init();
    reset_frame();
    s_complete     = false;
    s_complete_len = 0U;
    s_leased       = false;
    s_complete_src = NP_TRANSPORT_SRC_NONE;
}

/* ── Producer ─────────────────────────────────────────────────────────────────── */

np_hub_status_t np_transport_feed(np_transport_src_t src, const uint8_t *data, size_t len)
{
    if (len == 0U) {
        return NP_HUB_OK;
    }
    if (data == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    np_transport_hal_enter_critical();

    /* Single-slot mailbox: refuse new bytes until the consumer takes the last
     * completed blob.  Backpressures a client that pipelines protocols. */
    if (s_complete) {
        np_transport_hal_exit_critical();
        return NP_HUB_ERR_SESSION_ACTIVE;
    }

    np_hub_status_t rc = NP_HUB_OK;
    bool signal = false;

    /* REQ-FWHUB-102 (c), NP-FW-HUB-001 4.7.4 step 3: record who sent the frame.  The first bytes of a frame name its
     * source; bytes from any other source make it MIXED, which nothing treats as encrypted. */
    if (s_hdr_got == 0U && s_received == 0U) {
        s_frame_src = src;
    } else if (s_frame_src != src) {
        s_frame_src = NP_TRANSPORT_SRC_MIXED;
    }

    while (len > 0U) {
        /* Phase 1 — accumulate the 4-byte little-endian length prefix. */
        if (s_hdr_got < NP_TRANSPORT_LEN_PREFIX) {
            size_t need = NP_TRANSPORT_LEN_PREFIX - s_hdr_got;
            size_t n    = (len < need) ? len : need;
            memcpy(s_hdr + s_hdr_got, data, n);
            s_hdr_got += n;
            data      += n;
            len       -= n;

            if (s_hdr_got == NP_TRANSPORT_LEN_PREFIX) {
                s_expected = (size_t)s_hdr[0]
                           | ((size_t)s_hdr[1] << 8)
                           | ((size_t)s_hdr[2] << 16)
                           | ((size_t)s_hdr[3] << 24);
                if (s_expected == 0U || s_expected > NP_HUB_PROTO_BLOB_MAX) {
                    reset_frame();               /* discard the malformed frame */
                    rc = NP_HUB_ERR_INVALID_ARG;
                    break;
                }
            }
            continue;
        }

        /* Phase 2 — collect the blob payload. */
        size_t need = s_expected - s_received;
        size_t n    = (len < need) ? len : need;
        memcpy(s_blob + s_received, data, n);
        s_received += n;
        data       += n;
        len        -= n;

        if (s_received == s_expected) {
            s_complete_len = s_expected;
            s_complete_src = s_frame_src;
            s_complete_epoch = s_link_epoch;
            s_complete     = true;
            s_received     = 0U;   /* the bytes are the latched blob now: reset_frame must not clear them */
            reset_frame();
            signal = true;
            /* Any trailing bytes belong to a pipelined next frame; drop them —
             * the mailbox is full and the client must wait for pickup. */
            break;
        }
    }

    np_transport_hal_exit_critical();

    if (signal) {
        np_transport_hal_signal();
    }
    return rc;
}

void np_transport_reset(void)
{
    np_transport_hal_enter_critical();
    reset_frame();
    s_link_epoch++;   /* REQ-FWHUB-139 (f): a blob latched before this came over a link that has ended */
    np_transport_hal_exit_critical();
}

bool np_transport_lent_link_current_locked(void)
{
    return s_complete && s_leased && s_complete_epoch == s_link_epoch;
}

/* ── Consumer (OI-HUB-MAIN-01) ────────────────────────────────────────────────── */

np_hub_status_t np_transport_take(uint32_t               timeout_ms,
                                  const uint8_t        **blob_out,
                                  size_t                *len_out,
                                  np_upload_challenge_t *challenge_out,
                                  np_transport_src_t    *source_out)
{
    if (source_out != NULL) {
        *source_out = NP_TRANSPORT_SRC_NONE;
    }
    if (blob_out == NULL || len_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    *blob_out = NULL;
    *len_out  = 0U;

    if (!np_transport_hal_wait(timeout_ms)) {
        return NP_HUB_ERR_TIMEOUT;
    }

    np_transport_hal_enter_critical();
    if (!s_complete || s_leased) {
        /* Spurious wake with no blob latched, or one already lent: one
         * consumer, one lease. */
        np_transport_hal_exit_critical();
        return NP_HUB_ERR_TIMEOUT;
    }
    /* REQ-FWHUB-97 (c), NP-FW-HUB-001 4.7.4 step 0: taking ANY blob from the mailbox consumes the current upload
     * challenge, whatever the blob's kind, size or outcome, inside the same critical section as the take, so a refused
     * upload cannot be retried with the same challenge and no read can slip between the take and the consumption.  A
     * caller that passes NULL still consumes it. */
    np_upload_challenge_take_locked(challenge_out);
    if (source_out != NULL) {
        *source_out = s_complete_src;   /* REQ-FWHUB-102 (c): taken with the blob, in the same critical section */
    }
    s_leased  = true;
    *blob_out = s_blob;
    *len_out  = s_complete_len;
    np_transport_hal_exit_critical();
    return NP_HUB_OK;
}

void np_transport_release(void)
{
    np_transport_hal_enter_critical();
    if (s_complete) {
        /* REQ-FWHUB-84 (a): the consumer is done with the blob; it is zeroed
         * before the mailbox is freed, so the plaintext protocol is not left
         * in RAM. */
        wipe(s_blob, s_complete_len);
    }
    s_leased       = false;
    s_complete     = false;
    s_complete_len = 0U;
    s_complete_src = NP_TRANSPORT_SRC_NONE;
    reset_frame();
    np_transport_hal_exit_critical();
}

np_hub_status_t np_hal_proto_queue_receive(uint8_t               *buf,
                                           size_t                 buf_len,
                                           size_t                *recv_len_out,
                                           uint32_t               timeout_ms,
                                           np_upload_challenge_t *challenge_out,
                                           np_transport_src_t    *source_out)
{
    if (source_out != NULL) {
        *source_out = NP_TRANSPORT_SRC_NONE;
    }
    if (buf == NULL || recv_len_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    const uint8_t  *blob = NULL;
    size_t          n    = 0U;
    np_hub_status_t rc   = np_transport_take(timeout_ms, &blob, &n, challenge_out, source_out);
    if (rc != NP_HUB_OK) {
        return rc;
    }

    if (n > buf_len) {
        rc = NP_HUB_ERR_PARAMS_TOO_LONG;
    } else {
        memcpy(buf, blob, n);
        *recv_len_out = n;
    }

    /* REQ-FWHUB-84 (a): the blob has been handed over (or dropped) and is
     * zeroed as the mailbox is freed — regardless: a too-large blob is
     * dropped, not retried. */
    np_transport_release();
    return rc;
}

/* ── Host stubs (NPTEST_HOST) ─────────────────────────────────────────────────── */

#ifdef NPTEST_HOST

/* Single-threaded deterministic model: the "wait" simply reports whether a blob
 * is already latched, so tests feed-then-receive without real blocking. */
void np_transport_hal_init(void)           { }
bool np_transport_hal_wait(uint32_t t)     { (void)t; return s_complete; }
void np_transport_hal_signal(void)         { }
void np_transport_hal_enter_critical(void) { }
void np_transport_hal_exit_critical(void)  { }

const uint8_t *np_transport_test_blob(size_t *len_out)
{
    if (len_out != NULL) {
        *len_out = sizeof s_blob;
    }
    return s_blob;
}

#else  /* target: FreeRTOS binary semaphore + task-level critical section */

#include "FreeRTOS.h"
#include "semphr.h"

static SemaphoreHandle_t s_blob_ready;

void np_transport_hal_init(void)
{
    if (s_blob_ready == NULL) {
        s_blob_ready = xSemaphoreCreateBinary();
        configASSERT(s_blob_ready != NULL);
    }
}

bool np_transport_hal_wait(uint32_t timeout_ms)
{
    if (s_blob_ready == NULL) {
        return false;
    }
    /* A UINT32_MAX timeout means block forever — a caller may pass
     * portMAX_DELAY, which equals UINT32_MAX for the 32-bit-tick target
     * (task_protocol_rx now passes NP_PAIRING_RESET_POLL_MS, REQ-FWHUB-103 (f)).  Route
     * it straight to the port's max-delay value; pdMS_TO_TICKS() would overflow
     * it into a short finite wait instead.  INCLUDE_vTaskSuspend=1 makes the
     * indefinite block valid.  (Comparing against UINT32_MAX rather than
     * portMAX_DELAY avoids a width mismatch under the 64-bit-tick POSIX port.) */
    TickType_t ticks = (timeout_ms == UINT32_MAX)
                           ? portMAX_DELAY
                           : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTake(s_blob_ready, ticks) == pdTRUE;
}

void np_transport_hal_signal(void)
{
    if (s_blob_ready != NULL) {
        (void)xSemaphoreGive(s_blob_ready);
    }
}

void np_transport_hal_enter_critical(void)
{
    taskENTER_CRITICAL();
}

void np_transport_hal_exit_critical(void)
{
    taskEXIT_CRITICAL();
}

#endif /* NPTEST_HOST */

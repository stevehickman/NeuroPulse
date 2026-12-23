/*
 * NeurOne Hub Control Program — App Protocol Transport (OI-HUB-MAIN-01)
 * Document: NP-FW-HUB-001 Rev 1 §2
 *
 * Reassembles a complete, length-prefixed protocol blob from the fragmented
 * chunks delivered by either transport and hands it to the hub control task:
 *
 *   - BLE 5.3 LE GATT: the app writes the blob to a protocol characteristic in
 *     ATT-MTU-sized fragments (typically 20–512 bytes each).
 *   - USB-C CDC-ACM:   the app streams the blob over the bulk endpoint.
 *
 * Wire framing (identical on both transports):
 *
 *     ┌───────────────────────────┬────────────────────────────────────────┐
 *     │ length prefix (4 B, LE)   │ protocol blob (`length` bytes)          │
 *     └───────────────────────────┴────────────────────────────────────────┘
 *
 * `length` is the exact byte count of the signed protocol blob that follows
 * (np_proto_header_t + commands + Ed25519 signature); it must be in
 * [1, NP_HUB_PROTO_BLOB_MAX].  The blob's own signature is verified later by
 * np_protocol_verify_and_parse(); this layer only reassembles bytes.
 *
 * Producer side (BLE write handler / CDC RX) calls np_transport_feed(); the
 * single consumer (task_protocol_rx, via np_transport_take) blocks until one
 * whole blob is ready.  A single-slot mailbox holds one completed blob: the
 * producer is refused (NP_HUB_ERR_SESSION_ACTIVE) until the consumer releases
 * it, which naturally backpressures a client that pipelines protocols.
 */

#ifndef NP_TRANSPORT_H
#define NP_TRANSPORT_H

#include "np_hub_types.h"
#include "np_upload_challenge.h"

/* Length prefix width, in bytes (little-endian uint32). */
#define NP_TRANSPORT_LEN_PREFIX 4U

/*
 * Which transport delivered a blob (NP-FW-HUB-001 4.7.4 step 3, REQ-FWHUB-102 (c)).  The mailbox records it with the
 * blob, so a verifier that must know how a blob arrived does not have to trust anything the blob says.
 *
 *   NONE           no blob, or a source nobody stated
 *   BLE_ENCRYPTED  every byte of the frame arrived as a write to PROTOCOL_UPLOAD on the one BLE link while the stack
 *                  reported it encrypted (np_gatt_server.c passes it only then; the row is NP_GATT_PROP_ENC)
 *   CDC            USB-C CDC-ACM, which has no link encryption (CLAUDE.md section 23)
 *   MIXED          the bytes of one frame came from more than one source: the weakest is assumed, so it is never
 *                  treated as encrypted
 *
 * Only BLE_ENCRYPTED is ever treated as encrypted; every other value, including one outside this list, is not.
 */
typedef enum {
    NP_TRANSPORT_SRC_NONE          = 0,
    NP_TRANSPORT_SRC_BLE_ENCRYPTED = 1,
    NP_TRANSPORT_SRC_CDC           = 2,
    NP_TRANSPORT_SRC_MIXED         = 3,
} np_transport_src_t;

/*
 * np_transport_init — reset reassembly + mailbox state and initialize the
 * consumer wait primitive.  Call once at hub bring-up before starting tasks.
 */
void np_transport_init(void);

/*
 * np_transport_feed — producer entry point (BLE GATT write handler / USB-C CDC
 * RX callback).  Appends `len` bytes of the framed stream.  `src` is the
 * transport the bytes came from (np_transport_src_t): the BLE handler passes
 * NP_TRANSPORT_SRC_BLE_ENCRYPTED only on an encrypted link, and a CDC caller
 * passes NP_TRANSPORT_SRC_CDC.  A frame whose bytes come from two sources is
 * recorded as NP_TRANSPORT_SRC_MIXED (REQ-FWHUB-102 (c)).  When a whole blob
 * has arrived it is latched into the mailbox and the consumer is signalled.
 *
 *   NP_HUB_OK               bytes accepted (blob may or may not be complete)
 *   NP_HUB_ERR_INVALID_ARG  data==NULL with len>0, or a malformed length prefix
 *                           (0 or > NP_HUB_PROTO_BLOB_MAX) — the partial frame
 *                           is discarded and reassembly restarts
 *   NP_HUB_ERR_SESSION_ACTIVE  a completed blob is still awaiting pickup; the
 *                           new bytes are dropped (client must wait)
 *
 * Contract: called from a task context — the BLE host-stack callback task or
 * the USB-C CDC RX task — NOT a raw ISR.  The mailbox handoff is guarded by a
 * task-level critical section (np_transport_hal_enter/exit_critical); most BLE
 * and USB stacks already defer received data to a task, so this holds.
 */
np_hub_status_t np_transport_feed(np_transport_src_t src, const uint8_t *data, size_t len);

/*
 * np_transport_reset — abort any in-progress reassembly (e.g. on BLE disconnect
 * or CDC line-state drop).  A completed-but-unread blob is preserved.
 */
void np_transport_reset(void);

/*
 * np_transport_lent_link_current_locked — true while a blob is lent (np_transport_take) and np_transport_reset() has not
 * been called since that blob completed: the link it came over has not ended (NP-FW-HUB-001 4.9.5, REQ-FWHUB-139 (f)).
 * The link layer calls np_transport_reset() at every disconnect (np_gatt_on_disconnect), so a false here means the link
 * that sent the blob is gone, whatever link is up now.  The caller must hold np_transport_hal_enter_critical(): the
 * answer is good only for as long as the critical section is held, which is what lets a caller act on it atomically.
 */
bool np_transport_lent_link_current_locked(void);

/*
 * np_transport_take / np_transport_release — the consumer's lease on the
 * mailbox (OI-HUB-MAIN-01).  task_protocol_rx uses these: it hashes, verifies
 * and loads the blob where it lies, so the hub holds one copy of a protocol,
 * not two (NP-FW-HUB-001 §2.3).
 *
 * np_transport_take blocks up to `timeout_ms` for one complete blob and lends
 * it: *blob_out points at the mailbox's own buffer and *len_out is its length.
 * The mailbox stays OCCUPIED for the whole lease — np_transport_feed() refuses
 * new bytes with NP_HUB_ERR_SESSION_ACTIVE exactly as it does while the blob
 * waits for pickup — so the single-slot rule holds by construction and nothing
 * writes the lent bytes.  The pointer is valid only until release.
 *
 *   NP_HUB_OK               a blob is lent
 *   NP_HUB_ERR_TIMEOUT      no blob within timeout_ms (or one is already lent)
 *   NP_HUB_ERR_INVALID_ARG  blob_out/len_out NULL
 *
 * A successful take also CONSUMES the one-time upload challenge (REQ-FWHUB-97 (c),
 * np_upload_challenge.h), in the same critical section: it is copied to
 * *challenge_out (held = false when none was outstanding) and none is left
 * outstanding, whatever then becomes of the blob; `challenge_out` may be NULL
 * and it is consumed all the same.  A take that lends nothing consumes nothing.
 *
 * The transport that delivered the blob (np_transport_src_t, recorded by
 * np_transport_feed) is copied to *source_out in the same critical section
 * (REQ-FWHUB-102 (c)); NONE on every return but NP_HUB_OK.  `source_out` may be
 * NULL.
 *
 * np_transport_release ends the lease: the blob is zeroed (REQ-FWHUB-84 (a))
 * and the mailbox freed for the next one.  Every successful take must be
 * followed by exactly one release, whatever became of the blob.
 */
np_hub_status_t np_transport_take(uint32_t               timeout_ms,
                                  const uint8_t        **blob_out,
                                  size_t                *len_out,
                                  np_upload_challenge_t *challenge_out,
                                  np_transport_src_t    *source_out);
void np_transport_release(void);

/*
 * np_hal_proto_queue_receive — consumer entry point that copies (a take, a
 * copy into the caller's buffer, and a release).  Blocks
 * up to `timeout_ms` for one complete blob, copies it into `buf`, and writes the
 * byte count to *recv_len_out.  Consuming the blob frees the mailbox for the
 * next one.
 *
 * Taking a blob also CONSUMES the one-time upload challenge (REQ-FWHUB-97 (c),
 * np_upload_challenge.h), in the same critical section: it is copied to
 * *challenge_out (held = false when none was outstanding) and none is left
 * outstanding.  It is consumed whatever happens to the blob, including a blob
 * dropped as too long; `challenge_out` may be NULL and it is consumed all the
 * same.  A wake with no blob consumes nothing.
 *
 * The transport that delivered the blob (np_transport_src_t, recorded by
 * np_transport_feed) is copied to *source_out in the same step; NONE on every
 * return but NP_HUB_OK and NP_HUB_ERR_PARAMS_TOO_LONG.  `source_out` may be NULL.
 *
 *   NP_HUB_OK                  a blob was delivered
 *   NP_HUB_ERR_TIMEOUT         no blob within timeout_ms
 *   NP_HUB_ERR_INVALID_ARG     buf/recv_len_out NULL
 *   NP_HUB_ERR_PARAMS_TOO_LONG buf_len smaller than the completed blob
 */
np_hub_status_t np_hal_proto_queue_receive(uint8_t               *buf,
                                           size_t                 buf_len,
                                           size_t                *recv_len_out,
                                           uint32_t               timeout_ms,
                                           np_upload_challenge_t *challenge_out,
                                           np_transport_src_t    *source_out);

/* ── Platform HAL (OI-HUB-MAIN-01a..e) ────────────────────────────────────────
 *
 * Implemented by the platform on target (FreeRTOS binary semaphore + task-level
 * critical section), host-modeled in np_transport.c under NPTEST_HOST.
 */

/* OI-HUB-MAIN-01a: create the consumer wait primitive.  Called by
 * np_transport_init() before any task is running. */
extern void np_transport_hal_init(void);

/* OI-HUB-MAIN-01b: block the calling task until signalled or timeout elapses.
 * Returns true if signalled (a blob is ready), false on timeout. */
extern bool np_transport_hal_wait(uint32_t timeout_ms);

/* OI-HUB-MAIN-01c: signal the waiting consumer that a blob is ready.
 * Called from np_transport_feed() in task context. */
extern void np_transport_hal_signal(void);

/* OI-HUB-MAIN-01d/e: guard the shared reassembly/mailbox state.  Task-level
 * critical section — feed() and receive() run in different tasks. */
extern void np_transport_hal_enter_critical(void);
extern void np_transport_hal_exit_critical(void);

#ifdef NPTEST_HOST
/* Host-test inspection (REQ-FWHUB-84 (a)): the reassembly buffer as it stands,
 * so a test can show no protocol byte is left in it. */
const uint8_t *np_transport_test_blob(size_t *len_out);
#endif

#endif /* NP_TRANSPORT_H */

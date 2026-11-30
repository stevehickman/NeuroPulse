/*
 * NeurOne Hub Control Program — One-Time Upload Challenge (REQ-FWHUB-97, OI-PRIV-31 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.2, §2.5; GitHub #959
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The principal's decision (2026-11-23, option A; docs/human-input/oi-priv-31-protocol-freshness.md §5): a copy of a
 * signed descriptor uploaded again is refused.  Before each upload the app reads a fresh random challenge from the hub
 * (the UPLOAD_CHALLENGE GATT characteristic, encrypted link only), puts it in the signed descriptor header, and the hub
 * accepts the descriptor only if it carries the challenge that was outstanding when the hub took the blob.
 *
 * The properties, which the factory-reset blob (NP-FW-HUB-001 §4.7.4 steps 0 and 7; np_reset_cmd.c, REQ-FWHUB-98 (g)) relies on unchanged:
 *
 *   - ONE outstanding.  A read issues a fresh challenge and replaces any earlier one.
 *   - USED ONCE.  Taking ANY blob from the transport mailbox consumes the current challenge, whatever the blob's kind and
 *     whatever its verification then decides (np_upload_challenge_take_locked, called by np_hal_proto_queue_receive under
 *     the mailbox's critical section).  So a refused upload cannot be retried with the same challenge, and one challenge
 *     never serves two blobs.
 *   - RAM ONLY.  Nothing is written to storage: no flash wear, and no record of when the person uploaded (CLAUDE.md §5).
 *   - DISCARDED at disconnect (np_gatt_on_disconnect) and at boot (np_upload_challenge_init).
 *   - FAIL CLOSED.  A TRNG failure, or a draw whose bytes are all the same (a stuck source), issues nothing and discards
 *     any earlier challenge, so every upload is refused until a later read succeeds.
 *
 * What it gates: accepting an UPLOAD, and nothing else.  The helmet runs the last uploaded protocol repeatedly with no
 * other device involved (the principal, 2026-11-23, brief §1a), so a repeat run must never pass through this check.  No
 * repeat-run path exists in the firmware today (NP_PROTO_FLAG_AUTONOMOUS is read by nothing); the check lives in the
 * upload path only (task_protocol_rx -> np_runner_load -> np_protocol_verify_and_parse), and a re-run path, when it is
 * built, must not call np_runner_load with a taken challenge or reuse this module.
 *
 * USB-C CDC has no request/response path in this tree (the CDC driver is a platform seam not built), so a CDC upload
 * cannot carry a challenge and is refused (NP_HUB_ERR_CHALLENGE): fail closed, listed as a known gap in §2.5.
 */

#ifndef NP_UPLOAD_CHALLENGE_H
#define NP_UPLOAD_CHALLENGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

/* 16 bytes (common/npps/constants.json GattSizes.UPLOAD_CHALLENGE_LEN): 2^-128 per guess, NIST SP 800-57 Part 1's
 * 128-bit strength (NP-FW-HUB-001 §4.7.1; the check of that citation is OI-EMMC2-02). */
#define NP_UPLOAD_CHALLENGE_LEN  NP_GATT_UPLOAD_CHALLENGE_LEN

/* A challenge as the control task took it from the mailbox: `held` is false when none was outstanding. */
typedef struct {
    bool    held;
    uint8_t value[NP_UPLOAD_CHALLENGE_LEN];
} np_upload_challenge_t;

/* Boot: none outstanding.  Called at bring-up before the GATT service is published. */
void np_upload_challenge_init(void);

/*
 * Issue a fresh challenge from the TRNG, replacing any earlier one, and copy it to `out`.
 *   NP_HUB_OK               `out` holds the challenge now outstanding
 *   NP_HUB_ERR_INVALID_ARG  out == NULL (nothing changed)
 *   NP_HUB_ERR_GENERIC      the TRNG failed or drew a degenerate value: NONE is outstanding now (any earlier one is
 *                           discarded too), `out` is zeroed
 */
np_hub_status_t np_upload_challenge_issue(uint8_t out[NP_UPLOAD_CHALLENGE_LEN]);

/*
 * Consume the outstanding challenge into `out` (held = false when there was none) and leave none outstanding.  `out`
 * may be NULL: the challenge is consumed all the same.  The CALLER HOLDS the transport's critical section: it is called
 * only by np_hal_proto_queue_receive() as it takes a blob, so the take and the consumption are one step.
 */
void np_upload_challenge_take_locked(np_upload_challenge_t *out);

/* Discard the outstanding challenge (the link went down). */
void np_upload_challenge_clear(void);

/*
 * True only when `taken` holds a challenge and `carried` equals it.  Constant time over the 16 bytes.  False for a NULL
 * `taken`, a `taken` with held == false, or a NULL `carried`.  Inline, so np_protocol.c (the verifier, linked alone into
 * several host tests) needs nothing else of this module.
 */
static inline bool np_upload_challenge_matches(const np_upload_challenge_t *taken,
                                               const uint8_t carried[NP_UPLOAD_CHALLENGE_LEN])
{
    if (taken == NULL || carried == NULL || !taken->held) {
        return false;
    }
    uint8_t diff = 0U;
    for (size_t i = 0U; i < NP_UPLOAD_CHALLENGE_LEN; i++) {
        diff |= (uint8_t)(taken->value[i] ^ carried[i]);
    }
    return diff == 0U;
}

/* Zero a taken challenge once it has been checked. */
void np_upload_challenge_wipe(np_upload_challenge_t *taken);

/* The GATT read handler of UPLOAD_CHALLENGE (0x0024): issues a fresh challenge (np_upload_challenge_issue). */
np_hub_status_t np_upload_challenge_read(uint8_t *buf, size_t cap, size_t *len_out);

#ifdef NPTEST_HOST
/* Host-test inspection: whether a challenge is outstanding. */
bool np_upload_challenge_test_outstanding(void);
#endif

#endif /* NP_UPLOAD_CHALLENGE_H */

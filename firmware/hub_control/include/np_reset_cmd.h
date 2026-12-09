/*
 * NeurOne Hub Control Program — the factory-reset command (REQ-FWHUB-102, REQ-FWHUB-101; OI-PRIV-27 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.7 (the reset blob, its verification and hand-off); NP-FW-EMMC-002 §B.2, §B.3 R-1, R-2;
 *           docs/human-input/oi-priv-27-factory-reset-command.md §8, §11, §13 to §15; GitHub #955
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The second blob kind on PROTOCOL_UPLOAD (0x0008).  The warranty owner's app lists every profile on the helmet,
 * exports the ones it keeps on this link, then signs one blob naming every profile (exported, with the export's
 * SHA-256, or to be destroyed) with the Ed25519 key its admin pairing holds, and writes it to the upload path.  The hub
 * takes it from the same mailbox a descriptor comes from, verifies it here (R-1, R-2), reports the verdict on
 * UPLOAD_CHECK exactly as for a descriptor, and on acceptance runs np_factory_reset_execute() (R-3 to R-12).
 *
 * ── Layout (NP-FW-HUB-001 §4.7.1; all integers little-endian, packed) ──────────
 *   0    4   magic          NP_HUB_RESET_MAGIC ("NPHR", np_hub_config.h)
 *   4    2   version        NP_RESET_VERSION (1)
 *   6    1   request        NP_RESET_REQUEST_FACTORY (0x01)
 *   7    1   entry_count    0..NP_RESET_ENTRY_MAX (24)
 *   8   32   device_serial
 *  40   16   challenge      the one-time upload challenge (REQ-FWHUB-97)
 *  56   32   signer_key     Ed25519 public key
 *  88   49n  entries        profile_id (16), disposition (1: 0x01 exported, 0x02 destroy), export_digest (32)
 *  ..   64   signature      Ed25519 over every preceding byte, by signer_key
 *
 * ── Verification (§4.7.4), in this order, before anything else is done ──────
 *   step 0  the take consumed the challenge (np_transport_take, REQ-FWHUB-97 (c))
 *   step 1  magic                      BAD_MAGIC
 *   step 2  length >= 152, version 1, request 0x01, entry_count <= 24, length exact
 *                                      INVALID_ARG / BAD_VERSION
 *   step 3  delivered over encrypted BLE (the mailbox's record)       TRANSPORT_REFUSED
 *   step 4  signer_key is the admin pairing's key, not the protocol key   UNKNOWN_SIGNER
 *   step 5  the signature verifies under signer_key                   BAD_SIGNATURE
 *   step 6  the device-serial replay guard (REQ-FWHUB-90's rule)      WRONG_DEVICE / SERIAL_UNKNOWN
 *   step 7  challenge equals the one taken, and one was outstanding  CHALLENGE
 *   step 8  the session lease is claimed, and kept to the reboot     SESSION_ACTIVE
 *   step 9  the entries are exactly the helmet's profiles, each once  PROFILE_SET
 *   step 10 each exported entry's digest is a receipt of this link; each destroy entry's digest is all zero, and no
 *           entry has another disposition                             EXPORT_UNCONFIRMED / INVALID_ARG
 * Steps 1 to 5 read only the length, the fixed header and the key; the entries are read only after the signature.
 *
 * ── What it does not do ──────────────────────────────────────────────────────
 * A reset is not a session: no command is parsed, nothing reaches the runner or the safety MCU, and no session
 * signature frame is sent (§4.7.2 point 4).  It holds no secret and signs nothing.  Today no hub accepts a reset: no wire
 * path adds an admin entry to the pairing table (the OI-SIMFW-71 secure channel is not built), so step 4 refuses every
 * blob on a device.
 *
 * Not reentrant: called only from task_protocol_rx (and the simulator's stand-in for it).
 */

#ifndef NP_RESET_CMD_H
#define NP_RESET_CMD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_transport.h"
#include "np_upload_challenge.h"

#define NP_RESET_VERSION            1U
#define NP_RESET_REQUEST_FACTORY    0x01U

#define NP_RESET_OFF_MAGIC          0U
#define NP_RESET_OFF_VERSION        4U
#define NP_RESET_OFF_REQUEST        6U
#define NP_RESET_OFF_COUNT          7U
#define NP_RESET_OFF_SERIAL         8U
#define NP_RESET_OFF_CHALLENGE      40U
#define NP_RESET_OFF_SIGNER         56U
#define NP_RESET_HDR_LEN            88U

#define NP_RESET_KEY_LEN            32U   /* Ed25519 public key (RFC 8032) */
#define NP_RESET_ID_LEN             16U   /* NP_UHDR_PROFILE_ID_LEN (NP-FW-EMMC-002 §C.8.2) */
#define NP_RESET_DIGEST_LEN         32U   /* SHA-256 */
#define NP_RESET_ENTRY_LEN          (NP_RESET_ID_LEN + 1U + NP_RESET_DIGEST_LEN)   /* 49 */
/* One entry per profile the helmet can hold: NP_UHDR_PROFILE_MAX, 24 (UC-204).  np_reset_cmd.c asserts the two equal. */
#define NP_RESET_ENTRY_MAX          24U

#define NP_RESET_DISP_EXPORTED      0x01U
#define NP_RESET_DISP_DESTROY       0x02U

#define NP_RESET_BLOB_LEN(n)        (NP_RESET_HDR_LEN + (size_t)(n) * NP_RESET_ENTRY_LEN + NP_HUB_PROTO_SIG_LEN)
#define NP_RESET_BLOB_MIN           NP_RESET_BLOB_LEN(0)                    /* 152 */
#define NP_RESET_BLOB_MAX           NP_RESET_BLOB_LEN(NP_RESET_ENTRY_MAX)   /* 1,328 */

/*
 * The dispatch rule (§4.7.2 point 1, REQ-FWHUB-102 (a)): true when the blob's first four bytes are NP_HUB_RESET_MAGIC,
 * read as NP_HUB_PROTO_MAGIC is.  The caller sends such a blob to np_reset_cmd_handle() and every other blob to the
 * descriptor path, whose verifier refuses anything but "NPHP" as BAD_MAGIC.
 */
bool np_reset_cmd_is_reset(const uint8_t *buf, size_t len);

/*
 * Steps 1 to 10 of §4.7.4, in order.  `taken` is the challenge the take consumed (step 0); `src` the transport the
 * mailbox recorded for the blob.  NP_HUB_OK means every check passed AND the session lease is now held by this call, and
 * stays held: nothing may load a session between here and the reboot (R-4 by exclusion).  On any refusal nothing is
 * erased, nothing is changed, and the lease is not held by this call (a lease claimed at step 8 is released when step 9
 * or 10 refuses).  Returns the first refusal's status.
 */
np_hub_status_t np_reset_cmd_verify(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src);

/*
 * The whole command: np_reset_cmd_verify(), then the verdict on UPLOAD_CHECK (np_upload_check_result(), so the hash the
 * caller reported with np_upload_check_received() gets its ACCEPTED or REFUSED), then, only on acceptance,
 * np_factory_reset_execute() (NP-FW-EMMC-002 §B.3 R-3 to R-12).  Acceptance is published before the wipe begins
 * (§4.7.5 stage 6); after it nothing the app sends stops the wipe.
 *
 *   the refusal          verification refused (nothing erased; the verdict says why)
 *   NP_HUB_OK            accepted and np_factory_reset_execute() returned NP_RESET_OK (host builds only: on the target
 *                        R-12 reboots and this never returns)
 *   NP_HUB_ERR_GENERIC   accepted, and np_factory_reset_execute() returned a failure.  Its flag and marker make the next
 *                        boot finish the wipe (np_factory_reset_boot_check); the lease stays held, so no session loads
 *                        on a half-reset helmet before that boot.
 */
np_hub_status_t np_reset_cmd_handle(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src);

#endif /* NP_RESET_CMD_H */

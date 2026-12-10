/*
 * NeurOne Hub Control Program — the new-token command (REQ-FWHUB-110, REQ-FWHUB-111; OI-PRIV-108)
 * Document: NP-FW-HUB-001 §4.8 (the token blob, its verification and the replacement); NP-FW-EMMC-002 §A.3, §A.4a (3);
 *           docs/human-input/oi-priv-104-warranty-registration-api.md §11 (the user's ruling of 2026-12-09, Q3)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The third blob kind on PROTOCOL_UPLOAD (0x0008).  When the warranty registry refuses a registration because the
 * helmet's token is already registered, or its registration has ended (REQ-WARR-08: one token per registration), the
 * warranty owner's app offers to give the helmet a new token.  On the owner's choice it reads the one-time upload
 * challenge, signs one blob naming the token the registry refused with the Ed25519 key its admin pairing holds, and
 * writes it.  The hub verifies it here, replaces the token (np_warranty_token_replace) and reports the verdict on
 * UPLOAD_CHECK.  It is the one exception to NP-FW-EMMC-002 §A.3's rule that a readable token is never replaced, and it
 * is never automatic: nothing on the hub issues it.
 *
 * ── Layout (NP-FW-HUB-001 §4.8.1; all integers little-endian, packed; 184 bytes exactly) ──────────
 *   0    4   magic          NP_HUB_TOKEN_MAGIC ("NPHT", np_hub_config.h)
 *   4    2   version        NP_TOKEN_VERSION (1)
 *   6    1   request        NP_TOKEN_REQUEST_NEW (0x01)
 *   7    1   reserved       0
 *   8   32   device_serial
 *  40   16   challenge      the one-time upload challenge (REQ-FWHUB-97)
 *  56   32   signer_key     Ed25519 public key: the admin pairing's
 *  88   32   old_token      the warranty token the registry refused, as the app read it from this helmet
 * 120   64   signature      Ed25519 over every preceding byte, by signer_key
 *
 * ── Verification (§4.8.4), in this order ─────────────────────────────────────
 *   step 0  the take consumed the challenge (np_transport_take, REQ-FWHUB-97 (c))
 *   step 1  magic                                                    BAD_MAGIC
 *   step 2  length >= 184, version 1, request 0x01, reserved 0, length 184
 *                                                                    INVALID_ARG / BAD_VERSION
 *   step 3  delivered over encrypted BLE (the mailbox's record)       TRANSPORT_REFUSED
 *   step 4  signer_key is the admin pairing's key, not the protocol key   UNKNOWN_SIGNER
 *   step 5  the signature verifies under signer_key                   BAD_SIGNATURE
 *   step 6  the device-serial replay guard (REQ-FWHUB-90's rule)      WRONG_DEVICE / SERIAL_UNKNOWN
 *   step 7  challenge equals the one taken, and one was outstanding  CHALLENGE
 *   step 8  old_token is the helmet's readable token                  TOKEN_MISMATCH / STORE_IO / STORE_INTEGRITY
 *   step 9  a new token from the TRNG                                 GENERIC
 *   step 10 the replicated write of wtoken.rec, failing closed        the write's status
 * Steps 1 to 7 are np_token_cmd_verify(); 8 to 10 are np_warranty_token_replace(), under the token's own lock.
 *
 * ── What it does not do ──────────────────────────────────────────────────────
 * It is not a session and not a reset: no command is parsed, nothing reaches the runner, the safety MCU or the wipe, and
 * it claims no session lease (a session neither reads nor writes the token).  It writes one Config record and nothing
 * else.  Today no hub accepts one: no wire path adds an admin entry to the pairing table (the OI-SIMFW-71 secure channel
 * is not built), so step 4 refuses every blob on a device, as it does every reset blob (§4.7.3).
 *
 * Not reentrant: called only from task_protocol_rx (and the simulator's stand-in for it).
 */

#ifndef NP_TOKEN_CMD_H
#define NP_TOKEN_CMD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_transport.h"
#include "np_upload_challenge.h"

#define NP_TOKEN_VERSION            1U
#define NP_TOKEN_REQUEST_NEW        0x01U

#define NP_TOKEN_OFF_MAGIC          0U
#define NP_TOKEN_OFF_VERSION        4U
#define NP_TOKEN_OFF_REQUEST        6U
#define NP_TOKEN_OFF_RESERVED       7U
#define NP_TOKEN_OFF_SERIAL         8U
#define NP_TOKEN_OFF_CHALLENGE      40U
#define NP_TOKEN_OFF_SIGNER         56U
#define NP_TOKEN_OFF_OLD_TOKEN      88U
#define NP_TOKEN_MSG_LEN            120U   /* the signed region */

#define NP_TOKEN_KEY_LEN            32U    /* Ed25519 public key (RFC 8032) */
#define NP_TOKEN_BLOB_LEN           (NP_TOKEN_MSG_LEN + NP_HUB_PROTO_SIG_LEN)   /* 184 */

/*
 * The dispatch rule (§4.8.2 point 1, REQ-FWHUB-110 (a)): true when the blob's first four bytes are NP_HUB_TOKEN_MAGIC,
 * read as NP_HUB_PROTO_MAGIC is.  The caller sends such a blob to np_token_cmd_handle(), a reset blob to
 * np_reset_cmd_handle() and every other blob to the descriptor path.
 */
bool np_token_cmd_is_token(const uint8_t *buf, size_t len);

/*
 * Steps 1 to 7 of §4.8.4, in order.  `taken` is the challenge the take consumed (step 0); `src` the transport the
 * mailbox recorded for the blob.  NP_HUB_OK means every check passed; nothing is read from or written to the store.
 * Returns the first refusal's status.
 */
np_hub_status_t np_token_cmd_verify(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src);

/*
 * The whole command: np_token_cmd_verify(), then, only if it passed, np_warranty_token_replace() with the blob's
 * old_token (steps 8 to 10), then the verdict on UPLOAD_CHECK (np_upload_check_result(), so the hash the caller reported
 * with np_upload_check_received() gets its ACCEPTED or REFUSED).  The verdict is published after the write, so ACCEPTED
 * means the new token is durable; any other verdict tells the app to read the token again before it registers.
 * Returns the verdict's status.
 */
np_hub_status_t np_token_cmd_handle(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src);

#endif /* NP_TOKEN_CMD_H */

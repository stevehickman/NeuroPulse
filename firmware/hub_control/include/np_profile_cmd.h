/*
 * NeurOne Hub Control Program — the profile-unlock command (REQ-FWHUB-139; OI-PRIV-34 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.9 (the profile blob, its verification and the open profile); NP-FW-EMMC-002 §C.8.2, §C.8.3,
 *           §C.8.6; docs/human-input/oi-priv-34-several-users-one-helmet.md §8, §10
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The fourth blob kind on PROTOCOL_UPLOAD (0x0008).  It opens one person's profile on this helmet for the link it came
 * over, or closes it.  The app names the profile by its opaque id and sends the person's credential after the phone's
 * memory-hard stage (NP-FW-EMMC-002 §C.8.2, REQ-EMMC2-08); the hub finds the slot, runs np_uhdr_profile_unlock() (the hub
 * stage, the fused-key bind and the per-profile attempt limit, REQ-EMMC2-05) and holds the open profile until the link
 * ends, a close arrives, or another open arrives (np_profile_open.h).  The verdict is reported on UPLOAD_CHECK as for any
 * upload.
 *
 * ── Layout (NP-FW-HUB-001 §4.9.1; all integers little-endian, packed; 104 bytes exactly) ──────────
 *   0    4   magic          NP_HUB_PROFILE_MAGIC ("NPHU", np_hub_config.h)
 *   4    2   version        NP_PROFILE_VERSION (1)
 *   6    1   request        NP_PROFILE_REQUEST_OPEN (0x01) or NP_PROFILE_REQUEST_CLOSE (0x02)
 *   7    1   reserved       0
 *   8   32   device_serial
 *  40   16   challenge      the one-time upload challenge (REQ-FWHUB-97)
 *  56   16   profile_id     open: the profile to open; close: all zero
 *  72   32   credential     open: the phone stage's output; close: all zero
 * There is no signature: nothing an app holds signs for a person (a user pairing has no signing key, np_pairing_table.h),
 * and what proves the person is the credential itself.
 *
 * ── Verification (§4.9.4), in this order ─────────────────────────────────────
 *   step 0  the take consumed the challenge (np_transport_take, REQ-FWHUB-97 (c))
 *   step 1  magic                                                    BAD_MAGIC
 *   step 2  length >= 104, version 1, request 0x01 or 0x02, reserved 0, length 104; a close's id and credential zero
 *                                                                    INVALID_ARG / BAD_VERSION
 *   step 3  delivered over encrypted BLE (the mailbox's record)       TRANSPORT_REFUSED
 *   step 4  the device-serial replay guard (REQ-FWHUB-90's rule)      WRONG_DEVICE / SERIAL_UNKNOWN
 *   step 5  challenge equals the one taken, and one was outstanding  CHALLENGE
 *   step 6  no session is loaded or running (the session lease)       SESSION_ACTIVE
 * Then a close closes; an open closes whatever is open and then:
 *   step 7  the profile id is on this helmet                          PROFILE_UNKNOWN / STORE_IO
 *   step 8  np_uhdr_profile_unlock(): LIVE, back-off elapsed, credential opens it
 *                                                                    PROFILE_DORMANT / LOCKOUT / CREDENTIAL / STORE_IO
 *   step 9  the link the blob came over has not ended                 CHALLENGE (nothing is left open)
 *
 * ── What it does not do ──────────────────────────────────────────────────────
 * It is not a session: no command is parsed and nothing reaches the runner or the safety MCU.  It writes nothing but the
 * profile's own attempt count (np_uhdr_profile.c).  Nothing reads the open profile yet: the log backend does not seal
 * under it and no list is served by it (NP-FW-EMMC-002 §C.8.8 "Not built").  The salt the phone stage needs is not
 * served yet either (§4.9.6), so no app can build a credential the hub accepts.
 *
 * Concurrency: np_profile_cmd_handle() is called only from task_protocol_rx (and the simulator's stand-in for it).  The
 * open profile is np_profile_open.c's, which the link layer also closes at a disconnect; see np_profile_open.h.
 */

#ifndef NP_PROFILE_CMD_H
#define NP_PROFILE_CMD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_config.h"
#include "np_hub_types.h"
#include "np_transport.h"
#include "np_upload_challenge.h"

#define NP_PROFILE_VERSION          1U
#define NP_PROFILE_REQUEST_OPEN     0x01U
#define NP_PROFILE_REQUEST_CLOSE    0x02U

#define NP_PROFILE_OFF_MAGIC        0U
#define NP_PROFILE_OFF_VERSION      4U
#define NP_PROFILE_OFF_REQUEST      6U
#define NP_PROFILE_OFF_RESERVED     7U
#define NP_PROFILE_OFF_SERIAL       8U
#define NP_PROFILE_OFF_CHALLENGE    40U
#define NP_PROFILE_OFF_ID           56U
#define NP_PROFILE_OFF_CREDENTIAL   72U

#define NP_PROFILE_ID_LEN           16U   /* NP_UHDR_PROFILE_ID_LEN (NP-FW-EMMC-002 §C.8.2); np_profile_cmd.c asserts it */
#define NP_PROFILE_CREDENTIAL_LEN   32U   /* the phone stage's output: Argon2id tag length (REQ-EMMC2-08, §C.4 step 2) */
#define NP_PROFILE_BLOB_LEN         104U

/*
 * The dispatch rule (§4.9.2 point 1, REQ-FWHUB-139 (a)): true when the blob's first four bytes are NP_HUB_PROFILE_MAGIC,
 * read as NP_HUB_PROTO_MAGIC is.  The caller sends such a blob to np_profile_cmd_handle().
 */
bool np_profile_cmd_is_profile(const uint8_t *buf, size_t len);

/*
 * Steps 1 to 5 of §4.9.4, in order.  `taken` is the challenge the take consumed (step 0); `src` the transport the
 * mailbox recorded for the blob.  NP_HUB_OK means every check passed; nothing is read from the store and nothing opened or
 * closed.  Returns the first refusal's status.
 */
np_hub_status_t np_profile_cmd_verify(const uint8_t *buf, size_t len,
                                      const np_upload_challenge_t *taken, np_transport_src_t src);

/*
 * The whole command: np_profile_cmd_verify(), step 6, then the close or the open (steps 7 to 9), then the verdict on
 * UPLOAD_CHECK (np_upload_check_result()).  The verdict is published after the profile is open, so ACCEPTED on an open
 * means it is.  Any refusal leaves no profile open, except one at steps 1 to 6, which changes nothing.  The blob must be
 * the one lent by np_transport_take() (step 9 asks the mailbox about it).  Returns the verdict's status.
 */
np_hub_status_t np_profile_cmd_handle(const uint8_t *buf, size_t len,
                                      const np_upload_challenge_t *taken, np_transport_src_t src);

#endif /* NP_PROFILE_CMD_H */

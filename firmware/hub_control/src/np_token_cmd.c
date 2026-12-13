/*
 * NeurOne Hub Control Program — the new-token command (REQ-FWHUB-110, REQ-FWHUB-111; OI-PRIV-108)
 * Document: NP-FW-HUB-001 §4.8; NP-FW-EMMC-002 §A.3, §A.4a (3)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_token_cmd.h.  The Ed25519 check is np_proto_verify_signature (the descriptor's, REQ-FWHUB-76); the serial rule is
 * np_protocol_check_serial (REQ-FWHUB-90); the owner's key is np_pairing_is_admin_signing_key (REQ-FWHUB-96); the token's
 * replacement is np_warranty_token_replace (np_warranty_token.c).  This file adds the order and the parsing.
 */

#include "np_token_cmd.h"

#include <string.h>

#include "np_pairing_table.h"
#include "np_proto_verify.h"
#include "np_protocol.h"
#include "np_sw02_platform_hal.h"
#include "np_upload_check.h"
#include "np_warranty_token.h"

_Static_assert(NP_TOKEN_KEY_LEN == NP_PAIRING_KEY_LEN, "signer_key is the admin entry's Ed25519 key (4.8.1)");
_Static_assert(NP_TOKEN_OFF_SERIAL + NP_GATT_DEVICE_SERIAL_LEN == NP_TOKEN_OFF_CHALLENGE, "serial is 32 bytes (4.8.1)");
_Static_assert(NP_TOKEN_OFF_CHALLENGE + NP_UPLOAD_CHALLENGE_LEN == NP_TOKEN_OFF_SIGNER, "challenge is 16 bytes (4.8.1)");
_Static_assert(NP_TOKEN_OFF_SIGNER + NP_TOKEN_KEY_LEN == NP_TOKEN_OFF_OLD_TOKEN, "signer_key is 32 bytes (4.8.1)");
_Static_assert(NP_TOKEN_OFF_OLD_TOKEN + NP_WARRANTY_TOKEN_LEN == NP_TOKEN_MSG_LEN, "old_token is the 32-byte token (4.8.1)");
_Static_assert(NP_TOKEN_BLOB_LEN == 184U, "4.8.1: 184 bytes");
_Static_assert(NP_TOKEN_BLOB_LEN <= NP_HUB_PROTO_BLOB_MAX, "a token blob fits the transport mailbox (4.8.1)");
_Static_assert(NP_HUB_TOKEN_MAGIC != NP_HUB_PROTO_MAGIC && NP_HUB_TOKEN_MAGIC != NP_HUB_RESET_MAGIC,
               "three blob kinds, three magics (4.8.2 point 1)");

static uint32_t rd_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool np_token_cmd_is_token(const uint8_t *buf, size_t len)
{
    return buf != NULL && len >= 4U && rd_u32(buf + NP_TOKEN_OFF_MAGIC) == (uint32_t)NP_HUB_TOKEN_MAGIC;
}

np_hub_status_t np_token_cmd_verify(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src)
{
    /* Step 1: this verifier checks its own magic first (4.8.2 point 1). */
    if (!np_token_cmd_is_token(buf, len)) {
        return NP_HUB_ERR_BAD_MAGIC;
    }

    /* Step 2: every field's length is pinned before anything else is read. */
    if (len < NP_TOKEN_BLOB_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const uint16_t version = (uint16_t)((uint16_t)buf[NP_TOKEN_OFF_VERSION] |
                                        ((uint16_t)buf[NP_TOKEN_OFF_VERSION + 1U] << 8));
    if (version != NP_TOKEN_VERSION) {
        return NP_HUB_ERR_BAD_VERSION;
    }
    if (buf[NP_TOKEN_OFF_REQUEST] != NP_TOKEN_REQUEST_NEW || buf[NP_TOKEN_OFF_RESERVED] != 0U ||
        len != NP_TOKEN_BLOB_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* Step 3: over an encrypted BLE link only, as the mailbox recorded it, until USB-C carries payload encryption
     * (CLAUDE.md section 23; OI-SIMFW-71).  CDC, a mixed frame and an unstated source are all refused. */
    if (src != NP_TRANSPORT_SRC_BLE_ENCRYPTED) {
        return NP_HUB_ERR_TRANSPORT_REFUSED;
    }

    /* Step 4: the warranty owner's key (the admin pairing's), and never the protocol key (4.8.2 point 2).  A protocol
     * key the helmet cannot read cannot be shown to differ, so the blob is refused. */
    const uint8_t *signer = buf + NP_TOKEN_OFF_SIGNER;
    if (!np_pairing_is_admin_signing_key(signer)) {
        return NP_HUB_ERR_UNKNOWN_SIGNER;
    }
    uint8_t proto_pub[NP_TOKEN_KEY_LEN];
    if (np_proto_hal_get_proto_pubkey(proto_pub) != NP_HUB_OK ||
        memcmp(proto_pub, signer, NP_TOKEN_KEY_LEN) == 0) {
        return NP_HUB_ERR_UNKNOWN_SIGNER;
    }

    /* Step 5: Ed25519 over the 120 signed bytes, by signer_key: the descriptor's verifier (REQ-FWHUB-76). */
    if (np_proto_verify_signature(signer, buf, (uint32_t)NP_TOKEN_MSG_LEN, buf + NP_TOKEN_MSG_LEN) != 0) {
        return NP_HUB_ERR_BAD_SIGNATURE;
    }

    /* Step 6: signed for this helmet, by REQ-FWHUB-90's rule unchanged. */
    np_hub_status_t rc = np_protocol_check_serial(buf + NP_TOKEN_OFF_SERIAL);
    if (rc != NP_HUB_OK) {
        return rc;
    }

    /* Step 7: signed for this upload (REQ-FWHUB-97): the challenge the take consumed, and one was outstanding. */
    if (!np_upload_challenge_matches(taken, buf + NP_TOKEN_OFF_CHALLENGE)) {
        return NP_HUB_ERR_CHALLENGE;
    }
    return NP_HUB_OK;
}

np_hub_status_t np_token_cmd_handle(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src)
{
    np_hub_status_t rc = np_token_cmd_verify(buf, len, taken, src);
    if (rc == NP_HUB_OK) {
        /* Steps 8 to 10, under the token's lock: the named token, the draw, the one write, failing closed. */
        rc = np_warranty_token_replace(buf + NP_TOKEN_OFF_OLD_TOKEN, NULL);
    }
    np_upload_check_result(rc);   /* after the write: ACCEPTED means the new token is durable (4.8.5) */
    return rc;
}

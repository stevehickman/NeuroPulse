/*
 * NeurOne Hub Control Program — the factory-reset command (REQ-FWHUB-102, REQ-FWHUB-101; OI-PRIV-27 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.7; NP-FW-EMMC-002 §B.3 R-1, R-2
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_reset_cmd.h.  The Ed25519 check is np_proto_verify_signature (the descriptor's, REQ-FWHUB-76); the serial rule is
 * np_protocol_check_serial (REQ-FWHUB-90); the owner's key is np_pairing_is_admin_signing_key (REQ-FWHUB-96); the profile
 * list and the export receipts are np_uhdr_export.h's (REQ-EMMC2-10).  This file adds the order and the parsing.
 */

#include "np_reset_cmd.h"

#include <string.h>

#include "np_factory_reset.h"
#include "np_pairing_table.h"
#include "np_proto_verify.h"
#include "np_protocol.h"
#include "np_session_lease.h"
#include "np_sw02_platform_hal.h"
#include "np_uhdr_export.h"
#include "np_upload_check.h"

_Static_assert(NP_RESET_ENTRY_MAX == NP_UHDR_PROFILE_MAX, "one reset entry per profile the helmet can hold (4.7.1)");
_Static_assert(NP_RESET_ID_LEN == NP_UHDR_PROFILE_ID_LEN, "a reset entry names a profile by its opaque id (4.7.1)");
_Static_assert(NP_RESET_DIGEST_LEN == NP_SHA256_SIZE, "a reset entry's digest is the export's SHA-256 (4.7.1)");
_Static_assert(NP_RESET_KEY_LEN == NP_PAIRING_KEY_LEN, "signer_key is the admin entry's Ed25519 key (4.7.3)");
_Static_assert(NP_RESET_OFF_CHALLENGE + NP_UPLOAD_CHALLENGE_LEN == NP_RESET_OFF_SIGNER, "challenge is 16 bytes (4.7.1)");
_Static_assert(NP_RESET_OFF_SERIAL + NP_GATT_DEVICE_SERIAL_LEN == NP_RESET_OFF_CHALLENGE, "serial is 32 bytes (4.7.1)");
_Static_assert(NP_RESET_BLOB_MIN == 152U && NP_RESET_BLOB_MAX == 1328U, "4.7.1: 152 bytes with no entry, 1,328 with 24");
_Static_assert(NP_RESET_BLOB_MAX <= NP_HUB_PROTO_BLOB_MAX, "a reset blob fits the transport mailbox (4.7.1)");

static uint32_t rd_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool np_reset_cmd_is_reset(const uint8_t *buf, size_t len)
{
    return buf != NULL && len >= 4U && rd_u32(buf + NP_RESET_OFF_MAGIC) == (uint32_t)NP_HUB_RESET_MAGIC;
}

static bool all_zero(const uint8_t *p, size_t n)
{
    uint8_t acc = 0U;
    for (size_t i = 0U; i < n; i++) {
        acc |= p[i];
    }
    return acc == 0U;
}

/* Step 9: the entries name every profile the helmet lists, each exactly once, and no other. */
static np_hub_status_t check_profile_set(const uint8_t *entries, uint8_t n)
{
    np_uhdr_profile_listing_t list[NP_UHDR_PROFILE_MAX];
    uint8_t m = 0U;
    np_hub_status_t rc = NP_HUB_OK;

    /* A list the helmet cannot read whole is not a list the owner saw (np_uhdr_export_list fails closed itself). */
    if (np_uhdr_export_list(list, &m) != NP_UHDR_OK || m > NP_UHDR_PROFILE_MAX || m != n) {
        rc = NP_HUB_ERR_PROFILE_SET;
    }
    for (uint8_t i = 0U; rc == NP_HUB_OK && i < n; i++) {
        const uint8_t *id = entries + (size_t)i * NP_RESET_ENTRY_LEN;
        /* each entry names a profile the helmet holds ... */
        uint8_t hits = 0U;
        for (uint8_t j = 0U; j < m; j++) {
            if (memcmp(list[j].profile_id, id, NP_RESET_ID_LEN) == 0) {
                hits++;
            }
        }
        if (hits != 1U) {
            rc = NP_HUB_ERR_PROFILE_SET;
        }
        /* ... and no other entry names it too: with as many entries as profiles, that makes the two sets equal. */
        for (uint8_t k = 0U; rc == NP_HUB_OK && k < i; k++) {
            if (memcmp(entries + (size_t)k * NP_RESET_ENTRY_LEN, id, NP_RESET_ID_LEN) == 0) {
                rc = NP_HUB_ERR_PROFILE_SET;
            }
        }
    }
    memset(list, 0, sizeof list);
    return rc;
}

/* Step 10: what each entry says was done with its profile is shown. */
static np_hub_status_t check_exports(const uint8_t *entries, uint8_t n)
{
    for (uint8_t i = 0U; i < n; i++) {
        const uint8_t *e      = entries + (size_t)i * NP_RESET_ENTRY_LEN;
        const uint8_t  disp   = e[NP_RESET_ID_LEN];
        const uint8_t *digest = e + NP_RESET_ID_LEN + 1U;
        if (disp == NP_RESET_DISP_EXPORTED) {
            if (!np_uhdr_export_receipt_matches(e, digest)) {
                return NP_HUB_ERR_EXPORT_UNCONFIRMED;
            }
        } else if (disp == NP_RESET_DISP_DESTROY) {
            if (!all_zero(digest, NP_RESET_DIGEST_LEN)) {
                return NP_HUB_ERR_INVALID_ARG;   /* 4.7.1: all zero for 0x02; a blob that says otherwise is malformed */
            }
        } else {
            return NP_HUB_ERR_INVALID_ARG;       /* one of two dispositions, nothing else */
        }
    }
    return NP_HUB_OK;
}

np_hub_status_t np_reset_cmd_verify(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src)
{
    /* Step 1: the reset verifier checks its own magic first (4.7.2 point 1). */
    if (buf == NULL || len < 4U || rd_u32(buf + NP_RESET_OFF_MAGIC) != (uint32_t)NP_HUB_RESET_MAGIC) {
        return NP_HUB_ERR_BAD_MAGIC;
    }

    /* Step 2: every field's length is pinned before anything else is read. */
    if (len < NP_RESET_BLOB_MIN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const uint16_t version = (uint16_t)((uint16_t)buf[NP_RESET_OFF_VERSION] |
                                        ((uint16_t)buf[NP_RESET_OFF_VERSION + 1U] << 8));
    if (version != NP_RESET_VERSION) {
        return NP_HUB_ERR_BAD_VERSION;
    }
    if (buf[NP_RESET_OFF_REQUEST] != NP_RESET_REQUEST_FACTORY) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const uint8_t n = buf[NP_RESET_OFF_COUNT];
    if (n > NP_RESET_ENTRY_MAX || len != NP_RESET_BLOB_LEN(n)) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* Step 3: over an encrypted BLE link only, as the mailbox recorded it, until USB-C carries payload encryption
     * (CLAUDE.md section 23; OI-SIMFW-71).  CDC, a mixed frame and an unstated source are all refused. */
    if (src != NP_TRANSPORT_SRC_BLE_ENCRYPTED) {
        return NP_HUB_ERR_TRANSPORT_REFUSED;
    }

    /* Step 4: the warranty owner's key, and never a protocol key (4.7.2 point 2).  The protocol keys are the paired
     * apps' (NP-FW-HUB-001 §7.3, OI-FWHUB-49): a signer that is any of them is refused.  The table already refuses a
     * protocol key equal to the admin's reset key (REQ-FWHUB-94 (f)), so this is the same rule checked where it is used.
     * Both lookups read one table, so an untrusted table refuses at the first. */
    const uint8_t *signer = buf + NP_RESET_OFF_SIGNER;
    if (!np_pairing_is_admin_signing_key(signer) || np_pairing_is_proto_key(signer)) {
        return NP_HUB_ERR_UNKNOWN_SIGNER;
    }

    /* Step 5: Ed25519 over every byte before the signature, by signer_key: the descriptor's verifier (REQ-FWHUB-76). */
    const size_t msg_len = len - NP_HUB_PROTO_SIG_LEN;
    if (np_proto_verify_signature(signer, buf, (uint32_t)msg_len, buf + msg_len) != 0) {
        return NP_HUB_ERR_BAD_SIGNATURE;
    }

    /* Step 6: signed for this helmet, by REQ-FWHUB-90's rule unchanged. */
    np_hub_status_t rc = np_protocol_check_serial(buf + NP_RESET_OFF_SERIAL);
    if (rc != NP_HUB_OK) {
        return rc;
    }

    /* Step 7: signed for this upload (REQ-FWHUB-97): the challenge the take consumed, and one was outstanding. */
    if (!np_upload_challenge_matches(taken, buf + NP_RESET_OFF_CHALLENGE)) {
        return NP_HUB_ERR_CHALLENGE;
    }

    /* Step 8: no session, and none from here to the reboot: the lease is claimed and, on acceptance, never released. */
    if (np_lease_claim() != NP_HUB_OK) {
        return NP_HUB_ERR_SESSION_ACTIVE;
    }

    /* Steps 9 and 10 read the entries, now that the signature covers them. */
    const uint8_t *entries = buf + NP_RESET_HDR_LEN;
    rc = check_profile_set(entries, n);
    if (rc == NP_HUB_OK) {
        rc = check_exports(entries, n);
    }
    if (rc != NP_HUB_OK) {
        np_lease_release();   /* refused: the helmet is as it was */
    }
    return rc;
}

np_hub_status_t np_reset_cmd_handle(const uint8_t *buf, size_t len,
                                    const np_upload_challenge_t *taken, np_transport_src_t src)
{
    const np_hub_status_t rc = np_reset_cmd_verify(buf, len, taken, src);
    np_upload_check_result(rc);   /* the verdict first, refused or accepted (4.7.5 stage 6) */
    if (rc != NP_HUB_OK) {
        return rc;
    }
    /* R-1 and R-2 are the verification above.  R-3 to R-12: on the target R-12 reboots and this does not return. */
    return (np_factory_reset_execute() == NP_RESET_OK) ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}

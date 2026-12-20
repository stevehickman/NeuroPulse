/*
 * NeurOne Hub Control Program — the profile-unlock command (REQ-FWHUB-139; OI-PRIV-34 of NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-HUB-001 §4.9; NP-FW-EMMC-002 §C.8.2, §C.8.6
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_profile_cmd.h.  The serial rule is np_protocol_check_serial (REQ-FWHUB-90); the challenge is
 * np_upload_challenge_matches (REQ-FWHUB-97); the profile's lookup, hub stage, fused-key bind and attempt limit are
 * np_uhdr_profile_find and np_uhdr_profile_unlock (NP-FW-EMMC-002 §C.8.6, REQ-EMMC2-02, REQ-EMMC2-05); the open profile
 * is np_profile_open.c's.  This file adds the order and the parsing.
 */

#include "np_profile_cmd.h"

#include <string.h>

#include "np_profile_open.h"
#include "np_protocol.h"
#include "np_session_lease.h"
#include "np_upload_check.h"
#include "np_uhdr_profile.h"

_Static_assert(NP_PROFILE_ID_LEN == NP_UHDR_PROFILE_ID_LEN, "profile_id is the store's opaque id (4.9.1)");
_Static_assert(NP_PROFILE_OFF_SERIAL + NP_GATT_DEVICE_SERIAL_LEN == NP_PROFILE_OFF_CHALLENGE, "serial is 32 bytes (4.9.1)");
_Static_assert(NP_PROFILE_OFF_CHALLENGE + NP_UPLOAD_CHALLENGE_LEN == NP_PROFILE_OFF_ID, "challenge is 16 bytes (4.9.1)");
_Static_assert(NP_PROFILE_OFF_ID + NP_PROFILE_ID_LEN == NP_PROFILE_OFF_CREDENTIAL, "profile_id is 16 bytes (4.9.1)");
_Static_assert(NP_PROFILE_OFF_CREDENTIAL + NP_PROFILE_CREDENTIAL_LEN == NP_PROFILE_BLOB_LEN, "4.9.1: 104 bytes");
_Static_assert(NP_PROFILE_BLOB_LEN <= NP_HUB_PROTO_BLOB_MAX, "a profile blob fits the transport mailbox (4.9.1)");
_Static_assert(NP_HUB_PROFILE_MAGIC != NP_HUB_PROTO_MAGIC && NP_HUB_PROFILE_MAGIC != NP_HUB_RESET_MAGIC &&
               NP_HUB_PROFILE_MAGIC != NP_HUB_TOKEN_MAGIC, "four blob kinds, four magics (4.9.2 point 1)");

static uint32_t rd_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool all_zero(const uint8_t *p, size_t n)
{
    uint8_t acc = 0U;
    for (size_t i = 0U; i < n; i++) {
        acc |= p[i];
    }
    return acc == 0U;
}

bool np_profile_cmd_is_profile(const uint8_t *buf, size_t len)
{
    return buf != NULL && len >= 4U && rd_u32(buf + NP_PROFILE_OFF_MAGIC) == (uint32_t)NP_HUB_PROFILE_MAGIC;
}

np_hub_status_t np_profile_cmd_verify(const uint8_t *buf, size_t len,
                                      const np_upload_challenge_t *taken, np_transport_src_t src)
{
    /* Step 1: this verifier checks its own magic first (4.9.2 point 1). */
    if (!np_profile_cmd_is_profile(buf, len)) {
        return NP_HUB_ERR_BAD_MAGIC;
    }

    /* Step 2: every field's length and value is pinned before anything else is read. */
    if (len < NP_PROFILE_BLOB_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const uint16_t version = (uint16_t)((uint16_t)buf[NP_PROFILE_OFF_VERSION] |
                                        ((uint16_t)buf[NP_PROFILE_OFF_VERSION + 1U] << 8));
    if (version != NP_PROFILE_VERSION) {
        return NP_HUB_ERR_BAD_VERSION;
    }
    const uint8_t request = buf[NP_PROFILE_OFF_REQUEST];
    if ((request != NP_PROFILE_REQUEST_OPEN && request != NP_PROFILE_REQUEST_CLOSE) ||
        buf[NP_PROFILE_OFF_RESERVED] != 0U || len != NP_PROFILE_BLOB_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (request == NP_PROFILE_REQUEST_CLOSE &&
        !all_zero(buf + NP_PROFILE_OFF_ID, NP_PROFILE_ID_LEN + NP_PROFILE_CREDENTIAL_LEN)) {
        return NP_HUB_ERR_INVALID_ARG;      /* a close carries no id and no credential (4.9.1) */
    }

    /* Step 3: over an encrypted BLE link only, as the mailbox recorded it.  The blob carries a credential, and USB-C CDC
     * has no encryption (CLAUDE.md section 23; OI-SIMFW-71).  CDC, a mixed frame and an unstated source are refused. */
    if (src != NP_TRANSPORT_SRC_BLE_ENCRYPTED) {
        return NP_HUB_ERR_TRANSPORT_REFUSED;
    }

    /* Step 4: written for this helmet, by REQ-FWHUB-90's rule unchanged. */
    np_hub_status_t rc = np_protocol_check_serial(buf + NP_PROFILE_OFF_SERIAL);
    if (rc != NP_HUB_OK) {
        return rc;
    }

    /* Step 5: written for this upload (REQ-FWHUB-97): the challenge the take consumed, and one was outstanding. */
    if (!np_upload_challenge_matches(taken, buf + NP_PROFILE_OFF_CHALLENGE)) {
        return NP_HUB_ERR_CHALLENGE;
    }
    return NP_HUB_OK;
}

static np_hub_status_t map_unlock(np_uhdr_status_t st)
{
    switch (st) {
    case NP_UHDR_OK:          return NP_HUB_OK;
    case NP_UHDR_ERR_AUTH:    return NP_HUB_ERR_CREDENTIAL;
    case NP_UHDR_ERR_LOCKOUT: return NP_HUB_ERR_LOCKOUT;
    case NP_UHDR_ERR_STATE:   return NP_HUB_ERR_PROFILE_DORMANT;
    case NP_UHDR_ERR_EMPTY:   return NP_HUB_ERR_PROFILE_UNKNOWN;   /* erased between the find and the unlock */
    case NP_UHDR_ERR_CONFIG:
    case NP_UHDR_ERR_PARAM:   return NP_HUB_ERR_STORE_IO;          /* unreadable, malformed or rolled-back record */
    default:                  return NP_HUB_ERR_GENERIC;
    }
}

static np_hub_status_t do_open(const uint8_t *buf)
{
    /* Step 7: the app names the profile by its opaque id; the slot is the hub's. */
    uint8_t slot = 0U;
    np_uhdr_status_t st = np_uhdr_profile_find(buf + NP_PROFILE_OFF_ID, &slot);
    if (st == NP_UHDR_ERR_EMPTY) {
        return NP_HUB_ERR_PROFILE_UNKNOWN;
    }
    if (st != NP_UHDR_OK) {
        return NP_HUB_ERR_STORE_IO;
    }

    /* Step 8: the hub stage, the fused-key bind and that profile's own attempt limit (REQ-EMMC2-05).  The key lands in a
     * local context, not the open one, so nothing is open until step 9 says the link is still the blob's. */
    np_uhdr_profile_ctx_t opened;
    memset(&opened, 0, sizeof opened);
    st = np_uhdr_profile_unlock(slot, buf + NP_PROFILE_OFF_CREDENTIAL, NP_PROFILE_CREDENTIAL_LEN, &opened);
    np_hub_status_t rc = map_unlock(st);
    if (rc != NP_HUB_OK) {
        np_uhdr_profile_close(&opened);
        return rc;
    }

    /* Step 9: the link that sent the blob has not ended while the KDF ran (REQ-FWHUB-139 (f)).  The check and the commit
     * are one critical section, the one np_transport_reset() takes at a disconnect, so a profile is never left open for a
     * link that is gone, or handed to the next one. */
    const bool committed = np_profile_open_commit(&opened);
    np_uhdr_profile_close(&opened);          /* the local copy, committed or not */
    return committed ? NP_HUB_OK : NP_HUB_ERR_CHALLENGE;
}

np_hub_status_t np_profile_cmd_handle(const uint8_t *buf, size_t len,
                                      const np_upload_challenge_t *taken, np_transport_src_t src)
{
    np_hub_status_t rc = np_profile_cmd_verify(buf, len, taken, src);
    if (rc == NP_HUB_OK && np_lease_held()) {
        /* Step 6: a command never changes whose session is loaded or running (4.9.5). */
        rc = NP_HUB_ERR_SESSION_ACTIVE;
    }
    if (rc == NP_HUB_OK) {
        /* An open closes what is open first, so a refused open leaves nothing open (REQ-FWHUB-139 (d)). */
        np_profile_open_close();
        if (buf[NP_PROFILE_OFF_REQUEST] == NP_PROFILE_REQUEST_OPEN) {
            rc = do_open(buf);
        }
    }
    np_upload_check_result(rc);   /* after the open: ACCEPTED means the profile is open (4.9.5) */
    return rc;
}

/*
 * NeurOne Hub Control Program — BLE GATT Server (OI-WA-03, GitHub #381)
 * Document: NP-APP-ROADMAP-001 §5
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_gatt_server.h.
 */

#include "np_gatt_server.h"

#include <string.h>

#include "np_consumables.h"
#include "np_cvns_fault_summary.h"
#include "np_hub_config.h"
#include "np_cardiac_sens.h"
#include "np_char_window.h"
#include "np_pause_limit.h"
#include "np_status_led.h"
#include "np_session_hold.h"
#include "np_ppx_config.h"
#include "np_prediction_store.h"
#include "np_safety_spi.h"
#include "np_session_progress.h"
#include "np_session_stop.h"
#include "np_transport.h"
#include "np_upload_check.h"
#include "np_upload_challenge.h"
#include "np_uhdr_export.h"       /* REQ-FWHUB-102 (k): the export receipts end with the link */
#include "np_profile_open.h"      /* REQ-FWHUB-139 (e): the open profile ends with the link */
#include "np_sw02_platform_hal.h"
#include "np_warranty_token.h"

/* Whether the link to the central is encrypted, as the stack last said (np_gatt_set_link_encrypted).  False until it does:
 * the refusal is the default and the encrypted link is what has to be shown (CLAUDE.md §23). */
static bool s_link_encrypted = false;

/* How many links the stack has reported up (np_gatt_on_connect) and not yet down (np_gatt_on_disconnect).  The hub serves
 * one central at a time, and s_link_encrypted describes that one link: it is honoured only while exactly one is up, so a
 * second central can never inherit the first one's encryption (OI-PRIV-41 (NP-PRIV-ANALYSIS-004) point 6,
 * REQ-FWHUB-81 (d)).  Saturates, so a stack that over-reports connects cannot wrap it back to one. */
static uint8_t s_links = 0U;

/* The UUID base, least-significant byte first (np_app_wire_constants.h, generated from common/npps/constants.json). */
static const uint8_t UUID_BASE[16] = NP_GATT_UUID_BASE_INIT;

/* ── Handlers ───────────────────────────────────────────────────────────────── */

static np_hub_status_t read_warranty_token(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (cap < NP_WARRANTY_TOKEN_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = np_warranty_token_get(buf);
    if (st == NP_HUB_OK) {
        *len_out = NP_WARRANTY_TOKEN_LEN;
    }
    return st;
}

/* The replay-guard serial the hub checks descriptors against (np_protocol.c,
 * NP-FW-HUB-001 §4.2), so an app can stamp it into the descriptor header
 * (OI-AND-WIRE-02).  Same source, same bytes: the value read here is by
 * construction the value np_protocol_verify_and_parse() compares with. */
static np_hub_status_t read_device_serial(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (cap < NP_GATT_DEVICE_SERIAL_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    np_hub_status_t st = np_proto_hal_get_device_serial(buf, NP_GATT_DEVICE_SERIAL_LEN);
    if (st == NP_HUB_OK) {
        *len_out = NP_GATT_DEVICE_SERIAL_LEN;
    }
    return st;
}

/* SWR-HV-06: the helmet hardware version, from the safety MCU's verified tier-identity record (1 when it holds none,
 * SWR-HV-07), so the app states the layout the helmet actually has and not the one it assumes.  One byte, never written
 * in the field. */
static np_hub_status_t read_hardware_version(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (cap < NP_GATT_HARDWARE_VERSION_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    buf[0] = np_safety_spi_get_hardware_version();
    *len_out = NP_GATT_HARDWARE_VERSION_LEN;
    return NP_HUB_OK;
}

/* OI-HWFIT-01 (REQ-UPG-01): the unit's tier as the safety MCU established it from its signed OTP tier identity.  The hub
 * only relays the verdict.  One byte on the wire: 0 until the first valid report, 1 for T1, 2 for T2; any other value the
 * safety MCU path might one day hold reads as 0, so the app never believes a tier the wire does not define.  The app uses
 * it to say what the helmet can run and decides nothing: np_protocol_tier_admit and the safety MCU gate a T2 protocol
 * whatever the app believes.  Never written in the field. */
static np_hub_status_t read_device_tier(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (cap < NP_GATT_DEVICE_TIER_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    const uint8_t tier = np_safety_spi_get_tier();
    buf[0] = (tier == NP_TIER_T1) ? (uint8_t)NP_GATT_DEVICE_TIER_T1
           : (tier == NP_TIER_T2) ? (uint8_t)NP_GATT_DEVICE_TIER_T2
                                  : (uint8_t)NP_GATT_DEVICE_TIER_UNKNOWN;
    *len_out = NP_GATT_DEVICE_TIER_LEN;
    return NP_HUB_OK;
}

/* The protocol upload (0x0008): each write is the next bytes of the transport's framed stream, a 4-byte little-endian
 * length and then the blob.  np_transport_feed reassembles it and its status says what happened to the bytes: accepted
 * (the blob may or may not be complete), a malformed length (the partial frame is dropped and reassembly restarts), or
 * the last blob still waiting to be taken (REQ-FWHUB-80). */
static np_hub_status_t write_protocol_upload(const uint8_t *data, size_t len)
{
    /* REQ-FWHUB-102 (c): the bytes are recorded as delivered over an encrypted BLE link only when they are.  The row is
     * NP_GATT_PROP_ENC, so np_gatt_on_write reaches here only on such a link; the flag is read again so that a call by
     * any other route is not recorded as encrypted. */
    const np_transport_src_t src = (s_link_encrypted && s_links == 1U) ? NP_TRANSPORT_SRC_BLE_ENCRYPTED
                                                                      : NP_TRANSPORT_SRC_NONE;
    return np_transport_feed(src, data, len);
}

/* ── The table ───────────────────────────────────────────────────────────────
 * One row per characteristic the hub answers.  Add a row only with its
 * producer (np_gatt_server.h, "only what the hub produces"). */
static const np_gatt_char_t TABLE[] = {
    { NP_GATT_CONSUMABLE_STATUS_ID,
      NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY | NP_GATT_PROP_ENC,
      (uint8_t)NP_CONS_WIRE_LEN, (uint8_t)NP_CONS_RESET_LEN,
      np_cons_read, np_cons_on_reset_write },

    { NP_GATT_WARRANTY_TOKEN_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_WARRANTY_TOKEN_LEN, 0u, read_warranty_token, NULL },

    { NP_GATT_DEVICE_SERIAL_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_DEVICE_SERIAL_LEN, 0u, read_device_serial, NULL },

    { NP_GATT_CVNS_FAULT_STATUS_ID, NP_GATT_PROP_READ | NP_GATT_PROP_NOTIFY | NP_GATT_PROP_ENC,
      (uint8_t)NP_CVFS_FRAME_MAX, 0u, np_cvfs_read, NULL },

    { NP_GATT_CVNS_REENABLE_CONFIRM_ID, NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      0u, 1u, NULL, np_cvfs_on_reenable_confirm_write },

    { NP_GATT_ACTIVE_USER_ID, NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      0u, 4u, NULL, np_cvfs_on_active_user_write },

    /* SWR-UP-01: the hash of the protocol bytes the hub received, and whether it accepted them. */
    { NP_GATT_UPLOAD_CHECK_ID, NP_GATT_PROP_READ | NP_GATT_PROP_NOTIFY | NP_GATT_PROP_ENC,
      (uint8_t)NP_UPLOAD_CHECK_LEN, 0u, np_upload_check_read, NULL },

    /* SWR-SS-06: a stop request from the app ends the session at the hub.  NOT encrypted, on purpose (REQ-FWHUB-81 (c),
     * OI-SIMFW-73): it carries one command byte and no data, and a stop that a failed pairing could refuse is a stop that
     * does not stop. */
    { NP_GATT_SESSION_STOP_ID, NP_GATT_PROP_WRITE,
      0u, 1u, NULL, np_session_stop_on_write },

    /* SWR-SS-05: pause (0x01) or resume (0x02) the session; SWR-SS-09: panic (0x03).  The row is NOT encrypted, for the
     * reason of the stop write above: a panic must never wait on a key.  Pause and resume are a pair and both need an
     * encrypted link: np_gatt_on_write refuses either on a link that is not (REQ-FWHUB-81 (e), OI-PRIV-24
     * (NP-PRIV-ANALYSIS-004); the principal, 2026-11-23). */
    { NP_GATT_SESSION_PAUSE_ID, NP_GATT_PROP_WRITE,
      0u, 1u, NULL, np_session_pause_on_write },

    /* SWR-SS-07: where the session is. */
    { NP_GATT_SESSION_PROGRESS_ID, NP_GATT_PROP_READ | NP_GATT_PROP_NOTIFY | NP_GATT_PROP_ENC,
      (uint8_t)NP_PROGRESS_LEN, 0u, np_progress_read, NULL },

    /* REQ-FWHUB-68: how sensitive the detector is (read: level and highest level; write: level). 0 is the validated floor. */
    { NP_GATT_PPX_SENSITIVITY_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_PPX_SENSITIVITY_LEN, (uint8_t)NP_GATT_PPX_SENSITIVITY_WRITE_LEN, np_ppx_sensitivity_read, np_ppx_sensitivity_write },

    /* REQ-FWHUB-74: how sensitive the cervical VNS cardiac cutoff is (read: level and highest level; write: level). 0 is the
     * validated cutoff and there is none below it. */
    { NP_GATT_CARDIAC_SENSITIVITY_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_CARDIAC_SENSITIVITY_LEN, (uint8_t)NP_GATT_CARDIAC_SENSITIVITY_WRITE_LEN, np_cardiac_sens_read, np_cardiac_sens_write },

    /* SWR-SS-09: why a session is held paused (a person's pause or panic, or the detector's halt). */
    { NP_GATT_SESSION_HOLD_ID, NP_GATT_PROP_READ | NP_GATT_PROP_NOTIFY | NP_GATT_PROP_ENC,
      (uint8_t)NP_HOLD_LEN, 0u, np_hold_read, NULL },

    /* SWR-HV-06: the helmet hardware version, 1..15. */
    { NP_GATT_HARDWARE_VERSION_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_HARDWARE_VERSION_LEN, 0u, read_hardware_version, NULL },

    /* OI-HWFIT-01: the unit's tier, 0 unknown, 1 T1, 2 T2. */
    { NP_GATT_DEVICE_TIER_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_DEVICE_TIER_LEN, 0u, read_device_tier, NULL },

    /* REQ-FWHUB-99, OI-NVRAM-26: whether this helmet's characterisation window has ended (programme id, then 0 or 1).
     * Encrypted: it says whether the warranty owner's enrolment ran out (CLAUDE.md section 23). */
    { NP_GATT_CHAR_WINDOW_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_CHAR_WINDOW_LEN, 0u, np_char_window_read, NULL },

    /* SWR-SS-05: the owner's pause time limit, seconds; 0 is no limit (the default). */
    { NP_GATT_PAUSE_LIMIT_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_PAUSE_LIMIT_LEN, 4u, np_pause_limit_read, np_pause_limit_write },

    /* OI-SIMFW-49, REQ-FWHUB-80: the app's protocol upload, the transport's byte stream in writes of up to 512 bytes.  The
     * hub loads a session from it, so the link must be encrypted. */
    { NP_GATT_PROTOCOL_UPLOAD_ID, NP_GATT_PROP_WRITE | NP_GATT_PROP_STREAM | NP_GATT_PROP_ENC,
      0u, 0u, NULL, write_protocol_upload },

    /* REQ-FWHUB-86, OI-PRIV-37 (NP-PRIV-ANALYSIS-004): stealth mode, bit 0.  Encrypted: whether the wearer hides the
     * indicators is a fact about the person (CLAUDE.md section 5.1, section 23).  A fault shows regardless. */
    { NP_GATT_STEALTH_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_STEALTH_LEN, (uint8_t)NP_GATT_STEALTH_LEN, np_status_led_read, np_status_led_write },

    /* REQ-FWHUB-97, OI-PRIV-31 (NP-PRIV-ANALYSIS-004): the one-time upload challenge.  Each read issues a fresh one from
     * the TRNG and replaces any earlier one; the app reads it right before it signs each upload.  Encrypted: it is a
     * credential for one upload, and an upload needs an encrypted link anyway (REQ-FWHUB-80).  16 bytes fit in one read
     * response at the default ATT_MTU (22 bytes), so no read with an offset is needed; one would issue a fresh
     * challenge and its halves would not match, so that upload is refused (fail closed). */
    { NP_GATT_UPLOAD_CHALLENGE_ID, NP_GATT_PROP_READ | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_UPLOAD_CHALLENGE_LEN, 0u, np_upload_challenge_read, NULL },

    /* REQ-FWHUB-71: the detector's two clinician switches (read: flags and evidence level; write: flags). */
    { NP_GATT_PPX_CONFIG_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_PPX_CONFIG_LEN, (uint8_t)NP_GATT_PPX_CONFIG_WRITE_LEN, np_ppx_config_read, np_ppx_config_write },

    /* REQ-FWHUB-150, OI-PRIV-126: the faults the fleet predicts for this helmet, in pages: the write names the page to
     * read and changes nothing the hub keeps.  Encrypted: a prediction is about the owner's device, and the set names the
     * modules the helmet knows (CLAUDE.md section 23). */
    { NP_GATT_PREDICTED_FAULTS_ID, NP_GATT_PROP_READ | NP_GATT_PROP_WRITE | NP_GATT_PROP_ENC,
      (uint8_t)NP_GATT_PREDICTED_FAULTS_LEN, (uint8_t)NP_GATT_PREDICTED_FAULTS_SELECT_LEN, np_pred_read_page, np_pred_select_page },
};

#define K_TABLE_LEN (sizeof(TABLE) / sizeof(TABLE[0]))

_Static_assert(NP_CVFS_FRAME_MAX <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the CVNS_FAULT_STATUS frame");
_Static_assert(NP_WARRANTY_TOKEN_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the warranty token");
_Static_assert(NP_GATT_DEVICE_SERIAL_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the device serial");
_Static_assert(NP_GATT_UPLOAD_CHALLENGE_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the upload challenge");
_Static_assert(NP_UPLOAD_CHECK_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the upload check");
_Static_assert(NP_GATT_PREDICTED_FAULTS_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold a page of the predicted faults");
_Static_assert(NP_PROGRESS_LEN <= NP_GATT_VALUE_MAX,
               "NP_GATT_VALUE_MAX must hold the session progress frame");

static const np_gatt_char_t *find(uint16_t id)
{
    for (size_t i = 0U; i < K_TABLE_LEN; i++) {
        if (TABLE[i].id == id) {
            return &TABLE[i];
        }
    }
    return NULL;
}

/* ── API ────────────────────────────────────────────────────────────────────── */

void np_gatt_uuid128(uint16_t id, uint8_t out[16])
{
    memcpy(out, UUID_BASE, sizeof(UUID_BASE));
    out[NP_GATT_UUID_ID_OFFSET] = (uint8_t)(id & 0xFFu);
    out[NP_GATT_UUID_ID_OFFSET + 1] = (uint8_t)(id >> 8);
}

const np_gatt_char_t *np_gatt_table(size_t *count_out)
{
    if (count_out != NULL) {
        *count_out = K_TABLE_LEN;
    }
    return TABLE;
}

np_hub_status_t np_gatt_init(void)
{
    return np_gatt_hal_register(TABLE, K_TABLE_LEN);
}

np_att_status_t np_gatt_on_read(uint16_t id, uint16_t offset,
                                uint8_t *buf, size_t cap, size_t *len_out)
{
    const np_gatt_char_t *c = find(id);
    if (c == NULL) {
        return NP_ATT_ATTRIBUTE_NOT_FOUND;
    }
    if ((c->props & NP_GATT_PROP_READ) == 0U || c->read == NULL) {
        return NP_ATT_READ_NOT_PERMITTED;
    }
    if ((c->props & NP_GATT_PROP_ENC) != 0U && !s_link_encrypted) {
        return NP_ATT_INSUFFICIENT_ENCRYPTION;
    }
    if (buf == NULL || len_out == NULL) {
        return NP_ATT_UNLIKELY_ERROR;
    }

    uint8_t value[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    np_hub_status_t st = c->read(value, sizeof(value), &len);
    if (st != NP_HUB_OK) {
        memset(value, 0, sizeof(value));
        return NP_ATT_APP_UNAVAILABLE;
    }
    if (len > c->max_len) {
        /* A producer overran its own row: a defect, never a value to send. */
        memset(value, 0, sizeof(value));
        return NP_ATT_UNLIKELY_ERROR;
    }
    if (offset > len) {
        memset(value, 0, sizeof(value));
        return NP_ATT_INVALID_OFFSET;
    }
    size_t n = len - offset;
    if (n > cap) {
        n = cap;   /* the stack asks again from offset + n */
    }
    memcpy(buf, value + offset, n);
    *len_out = n;
    memset(value, 0, sizeof(value));
    return NP_ATT_OK;
}

np_att_status_t np_gatt_on_write(uint16_t id, const uint8_t *data, size_t len)
{
    const np_gatt_char_t *c = find(id);
    if (c == NULL) {
        return NP_ATT_ATTRIBUTE_NOT_FOUND;
    }
    if ((c->props & NP_GATT_PROP_WRITE) == 0U || c->write == NULL) {
        return NP_ATT_WRITE_NOT_PERMITTED;
    }
    if ((c->props & NP_GATT_PROP_ENC) != 0U && !s_link_encrypted) {
        return NP_ATT_INSUFFICIENT_ENCRYPTION;
    }
    const bool stream = (c->props & NP_GATT_PROP_STREAM) != 0U;
    if (data == NULL || (stream ? (len == 0U || len > NP_GATT_STREAM_WRITE_MAX) : (len != c->write_len))) {
        return NP_ATT_INVALID_VALUE_LENGTH;
    }
    /* REQ-FWHUB-81 (e), OI-PRIV-24 (NP-PRIV-ANALYSIS-004): the pause row is open so that a panic never waits on a key.  A
     * resume restarts stimulation, which that reason does not cover; and a pause is the first half of a pause and resume, so
     * it needs the same pairing as its resume (the principal, 2026-11-23: a person who pauses means to resume, or they would
     * stop).  On a link that is not encrypted either is refused here, before it reaches a handler, and whatever the session
     * is in or held for: a refusal that depended on it would tell a stranger in range about the wearer's session, a
     * detector halt included (CLAUDE.md §5.1 rule 2). */
    if (id == NP_GATT_SESSION_PAUSE_ID && !s_link_encrypted &&
        (data[0] == NP_SESSION_RESUME_VALUE || data[0] == NP_SESSION_PAUSE_VALUE)) {
        return NP_ATT_INSUFFICIENT_ENCRYPTION;
    }
    /* REQ-FWHUB-81 (f), OI-PRIV-72: on a link that is not encrypted, a well-formed stop or panic is acted on as always but
     * answered OK whatever came of it.  Its refusal codes say whether a session is running (0x80): a fact about the wearer,
     * given to anyone in range who never paired (CLAUDE.md §5.1 rule 2).  A malformed one is refused as before; that answer depends
     * only on the bytes sent.  On an encrypted link the app gets the exact answer. */
    if (!s_link_encrypted && (id == NP_GATT_SESSION_STOP_ID || id == NP_GATT_SESSION_PAUSE_ID)) {
        const bool well_formed = (id == NP_GATT_SESSION_STOP_ID)
            ? (data[0] == NP_SESSION_STOP_VALUE)
            : (data[0] == NP_SESSION_PANIC_VALUE);
        if (!well_formed) {
            return NP_ATT_APP_REFUSED;
        }
        (void)c->write(data, len);
        return NP_ATT_OK;
    }
    const np_hub_status_t rc = c->write(data, len);
    if (rc == NP_HUB_OK) {
        return NP_ATT_OK;
    }
    if (stream && rc == NP_HUB_ERR_SESSION_ACTIVE) {
        return NP_ATT_APP_BUSY;
    }
    return (rc == NP_HUB_ERR_RAMPING) ? NP_ATT_APP_RAMPING : NP_ATT_APP_REFUSED;
}

bool np_gatt_on_connect(void)
{
    if (s_links < UINT8_MAX) {
        s_links++;
    }
    /* A new link is not encrypted until the stack says so; and with two up, the flag no longer says which one it
     * describes, so neither is treated as encrypted (fail closed). */
    s_link_encrypted = false;
    return s_links == 1U;
}

uint8_t np_gatt_link_count(void)
{
    return s_links;
}

void np_gatt_set_link_encrypted(bool encrypted)
{
    s_link_encrypted = encrypted && (s_links == 1U);
}

void np_gatt_on_disconnect(void)
{
    if (s_links > 0U) {
        s_links--;
    }
    s_link_encrypted = false;
    np_transport_reset();
    /* REQ-FWHUB-97 (e): a challenge belongs to the link it was read on; the next link reads its own. */
    np_upload_challenge_clear();
    /* REQ-FWHUB-102 (k), NP-FW-HUB-001 4.7.4 "What the hub keeps": an export counts for a reset only on the link that
     * carried it, so the receipts end with the link. */
    np_uhdr_export_receipts_clear();
    /* REQ-FWHUB-139 (e), NP-FW-HUB-001 4.9.5: a profile is open for the link that opened it, and no longer.  After
     * np_transport_reset() above, so an open still waiting on its KDF finds the link ended and commits nothing. */
    np_profile_open_close();
    np_pred_link_ended();   /* REQ-FWHUB-150 (d): the page selected was this link's */
}

np_hub_status_t np_gatt_notify(uint16_t id, const uint8_t *data, size_t len)
{
    const np_gatt_char_t *c = find(id);
    if (c == NULL || (c->props & NP_GATT_PROP_NOTIFY) == 0U ||
        data == NULL || len == 0U || len > c->max_len) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if ((c->props & NP_GATT_PROP_ENC) != 0U && !s_link_encrypted) {
        return NP_HUB_OK;   /* nobody entitled to it: nothing is sent */
    }
    np_gatt_hal_notify(id, data, len);
    return NP_HUB_OK;
}

/* ── np_cvns_fault_summary's notification seam ──────────────────────────────
 * Declared in np_cvns_fault_summary.h, and until this server existed a platform
 * trap.  It is not a driver: it is a row of the table above, so it is defined
 * here and the SW-02 census drops by one (np_sw02_platform_hal.h). */
void np_cvfs_hal_notify(const uint8_t *frame, size_t len)
{
    (void)np_gatt_notify(NP_GATT_CVNS_FAULT_STATUS_ID, frame, len);
}

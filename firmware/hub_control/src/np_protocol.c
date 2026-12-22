/*
 * NeurOne Hub Control Program — Protocol Parser and Verifier
 * Document: NP-FW-HUB-001 Rev 1 §4
 *
 * Ed25519 verification is np_proto_verify_signature (np_proto_verify.h): the
 * vendored Monocypher RFC 8032 check.  The keys it is tried against are the protocol-signing
 * keys of the apps paired with the helmet (np_pairing_proto_keys(); NP-FW-HUB-001 §7.3, the
 * principal, 2026-12-09, OI-FWHUB-48; built OI-FWHUB-49).  The first that verifies is the
 * signer, and it is kept with the digest and the signature so the runner can name it to the
 * safety MCU, which verifies against its own list.  The single Config key this replaced,
 * NP_CFG_PROTO_PUB_KEY, read through the HAL stub np_proto_hal_get_proto_pubkey, was defined
 * nowhere; both are retired.  With no app paired, or a table that is not trusted, nothing
 * verifies, so no protocol loads (fail closed): on a device that is every protocol until
 * pairing stage 2 is built (OI-SIMFW-71).
 *
 * OI-PROTO-01 (HAL stub): np_proto_hal_get_device_serial(buf, NP_GATT_DEVICE_SERIAL_LEN)
 *   Reads the device serial from Config partition.
 * OI-PROTO-02 (closed by OI-FWHUB-49): np_proto_hal_get_proto_pubkey(buf, 32), the HAL stub for
 *   the single protocol key described above.  Retired: the keys are the paired apps'.
 */

#include "np_protocol.h"
#include <string.h>

#include "np_sw02_platform_hal.h"

/* The signature check has one declaration, shared with its definition (np_proto_verify.h).  An earlier local
 * `extern` of np_ed25519_verify here had the message first and the library defines the key first, so no signed
 * protocol verified, and the library refuses a message over 256 bytes (OI-SIMFW-42). */
#include "np_proto_verify.h"
#include "np_crypto.h"      /* np_sha256: the signature covers the SHA-256 of the signed portion (OI-FWHUB-48) */
#include "np_pairing_table.h" /* np_pairing_proto_keys: the paired apps' protocol keys (OI-FWHUB-49) */

/* ── Internal helpers ─────────────────────────────────────────────────────────── */

/*
 * target_len_for_kind — the exact target-block length a target kind requires.
 *
 * Exact, not maximum: a socket-mask command carrying 15 bytes is not a short
 * mask to be zero-extended, it is a producer that disagrees with this firmware
 * about the socket domain. Zero-extending it would silently drop the top
 * sockets from the target. Returns false for an unknown kind so the caller
 * rejects rather than guesses.
 */
static bool target_len_for_kind(uint8_t kind, uint8_t *len_out)
{
    switch (kind) {
        case NP_PROTO_TARGET_SLOT:
            *len_out = 0U;
            return true;
        case NP_PROTO_TARGET_SOCKET_MASK:
            *len_out = NP_HUB_SOCKET_MASK_BYTES;
            return true;
        default:
            return false;
    }
}

/*
 * Walk the command body, validating each command header, and report the total
 * byte count consumed by cmd_count commands via *consumed_out.
 *
 * Returns the specific reason on failure so a malformed target is not reported
 * as an over-long params block; *consumed_out is only valid on NP_HUB_OK.
 */
static np_hub_status_t measure_cmd_body(const uint8_t *body, size_t body_len,
                                         uint8_t cmd_count, size_t *consumed_out)
{
    size_t offset = 0U;

    for (uint8_t i = 0U; i < cmd_count; i++) {
        if (offset + sizeof(np_proto_cmd_hdr_t) > body_len) {
            return NP_HUB_ERR_PARAMS_TOO_LONG;
        }
        const np_proto_cmd_hdr_t *hdr = (const np_proto_cmd_hdr_t *)(body + offset);

        if (hdr->params_len > NP_HUB_PROTO_PARAMS_MAX) {
            return NP_HUB_ERR_PARAMS_TOO_LONG;
        }

        uint8_t expect_len = 0U;
        if (!target_len_for_kind(hdr->target_kind, &expect_len)) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        if (hdr->target_len != expect_len) {
            return NP_HUB_ERR_INVALID_ARG;
        }

        /* slot_id must agree with the target kind.
         *
         * A slot target naming a retired zone slot (0-4) is a v1 zone target
         * that survived the socket migration — slot 0 is the PBM zone-0 driver,
         * so honouring it would drive a module the protocol never named. A
         * socket target carrying anything but NP_HUB_SLOT_NONE is a producer
         * asking for two destinations at once. Both are rejected. */
        if (hdr->target_kind == NP_PROTO_TARGET_SLOT) {
            if (hdr->slot_id < NP_HUB_SLOT_FIRST_VALID ||
                hdr->slot_id >= NP_HUB_SLOT_MAX) {
                return NP_HUB_ERR_INVALID_ARG;
            }
        } else if (hdr->slot_id != NP_HUB_SLOT_NONE) {
            return NP_HUB_ERR_INVALID_ARG;
        }

        /* The auto-stop deadline is computed as start_ms + duration_ms in a
         * uint32 (np_session_runner). If that sum wraps it can land on 0, which
         * the runner reads as "no stop pending" — the module would then run to
         * session end with its duration silently discarded. Reject the wrap
         * here, where the blob is still rejectable. */
        if (hdr->duration_ms > (UINT32_MAX - hdr->start_ms)) {
            return NP_HUB_ERR_INVALID_ARG;
        }

        offset += sizeof(np_proto_cmd_hdr_t) + hdr->target_len + hdr->params_len;
        if (offset > body_len) {
            return NP_HUB_ERR_PARAMS_TOO_LONG;
        }
    }

    /* The body must be fully consumed. A cmd_count that under-counts the
     * commands actually present would otherwise parse cleanly with the tail
     * silently dropped — and because commands sort by start_ms, the tail of an
     * interval protocol is exactly its STOP commands. Dropping those leaves
     * stimulation running with no scheduled stop. */
    if (offset != body_len) {
        return NP_HUB_ERR_PARAMS_TOO_LONG;
    }

    *consumed_out = offset;
    return NP_HUB_OK;
}

/* ── Public API ───────────────────────────────────────────────────────────────── */

/* The device-serial replay guard's rule, one definition for both blob kinds (REQ-FWHUB-90; the factory-reset blob's
 * step 6, NP-FW-HUB-001 4.7.4, REQ-FWHUB-102 (f)). */
np_hub_status_t np_protocol_check_serial(const uint8_t carried[NP_GATT_DEVICE_SERIAL_LEN])
{
    if (carried == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    uint8_t stored_serial[NP_GATT_DEVICE_SERIAL_LEN];
    if (np_proto_hal_get_device_serial(stored_serial,
                                        NP_GATT_DEVICE_SERIAL_LEN) != NP_HUB_OK) {
        memset(stored_serial, 0, sizeof stored_serial);
        return NP_HUB_ERR_SERIAL_UNKNOWN;
    }
    uint8_t any_set = 0U;
    for (size_t k = 0U; k < NP_GATT_DEVICE_SERIAL_LEN; k++) {
        any_set |= stored_serial[k];
    }
    if (any_set == 0U) {
        return NP_HUB_ERR_SERIAL_UNKNOWN;
    }
    if (memcmp(carried, stored_serial, NP_GATT_DEVICE_SERIAL_LEN) != 0) {
        return NP_HUB_ERR_WRONG_DEVICE;
    }
    return NP_HUB_OK;
}

np_hub_status_t np_protocol_verify_and_parse(const uint8_t               *buf,
                                              size_t                       len,
                                              const np_upload_challenge_t *challenge,
                                              np_session_desc_t           *desc_out)
{
    if (buf == NULL || desc_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* Minimum: header + signature */
    if (len < sizeof(np_proto_header_t) + NP_HUB_PROTO_SIG_LEN) {
        return NP_HUB_ERR_BAD_MAGIC;
    }

    const np_proto_header_t *hdr = (const np_proto_header_t *)buf;

    /* Magic and version */
    if (hdr->magic != NP_HUB_PROTO_MAGIC) {
        return NP_HUB_ERR_BAD_MAGIC;
    }
    if (hdr->version != NP_HUB_PROTO_VERSION) {
        return NP_HUB_ERR_BAD_VERSION;
    }
    if (hdr->cmd_count > NP_HUB_PROTO_CMD_MAX) {
        return NP_HUB_ERR_CMD_TOO_MANY;
    }
    /* A session is finite and non-zero (SWR-SS-01).  The compiler writes the real total
     * length, computed from the commands for an interval-count session, so a zero here is
     * an unfinished descriptor and not a session with no limit. */
    if (hdr->session_duration_ms == 0U) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* The helmet layout the descriptor was compiled for (SWR-HV-08): a nibble of the tier byte, so 1 to 15, and the
     * three bytes after it are reserved and zero.  This only reads the stamp; the load step compares it with the
     * helmet's own version. */
    if (hdr->hardware_version < 1U || hdr->hardware_version > 15U ||
        hdr->reserved[0] != 0U || hdr->reserved[1] != 0U || hdr->reserved[2] != 0U) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* The wavelength-rules stamp (SWR-HV-03): origin 0 (not stated), 1 (a NeurOne release) or 2 (an owner set).  The hub
     * does not look the release up or read the windows: it records what the descriptor states.  It refuses only a shape
     * no writer produces: an unknown origin, or "not stated" with anything but zeros after it, so a bare zero stamp
     * cannot be mistaken for a version. */
    if (hdr->rules_stamp[0] > 2U) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (hdr->rules_stamp[0] == 0U) {
        for (size_t k = 1U; k < NP_HUB_PROTO_RULES_STAMP_LEN; k++) {
            if (hdr->rules_stamp[k] != 0U) {
                return NP_HUB_ERR_INVALID_ARG;
            }
        }
    }

    /* Ed25519 signature is the last NP_HUB_PROTO_SIG_LEN bytes of buf. */
    const uint8_t *sig = buf + len - NP_HUB_PROTO_SIG_LEN;
    size_t         msg_len = len - NP_HUB_PROTO_SIG_LEN;

    /* The keys a protocol may be signed with: the paired apps' protocol keys (REQ-FWHUB-76 (c), NP-FW-HUB-001 §7.3).  An
     * untrusted table or none paired verifies nothing (fail closed). */
    uint8_t keys[NP_PAIRING_CAPACITY][NP_PAIRING_KEY_LEN];
    size_t  key_count = 0U;
    if (np_pairing_proto_keys(keys, NP_PAIRING_CAPACITY, &key_count) != NP_PAIRING_OK || key_count == 0U) {
        return NP_HUB_ERR_BAD_SIGNATURE;
    }

    /* The app signs the SHA-256 of the signed portion, not the portion itself, so that the safety MCU, which is handed
     * only that digest and the signature (REQ-FWHUB-18, NP-FW-HUB-001 §7.3), checks the same message the hub does
     * (OI-FWHUB-48). The digest, the signature and the key that verified it are kept for the runner to send at session
     * start.  Each paired key is tried; the first that verifies is the signer.  A key that verifies is a paired app's by
     * construction, so the order cannot make the hub accept a protocol another order would refuse. */
    uint8_t digest[NP_SHA256_SIZE];
    np_sha256(buf, (uint32_t)msg_len, digest);
    size_t signer = key_count;
    for (size_t k = 0U; k < key_count && signer == key_count; k++) {
        if (np_proto_verify_signature(keys[k], digest, (uint32_t)sizeof digest, sig) == 0) {
            signer = k;
        }
    }
    if (signer == key_count) {
        return NP_HUB_ERR_BAD_SIGNATURE;
    }

    /* Device serial replay guard (REQ-FWHUB-90, NP-FW-HUB-001 §4.2).  Fails closed: a helmet that cannot read its own
     * serial, or reads back all zero (unprovisioned, or a blank Config value), cannot show the descriptor was signed
     * for it, so it refuses.  Until OI-PRIV-31 (NP-PRIV-ANALYSIS-004) both were skipped, so such a helmet accepted a
     * descriptor signed for any other.  All zero is also what a compiler writes when it has no serial, so accepting a
     * zero stored serial would accept every serial-less descriptor.  Those two refuse with SERIAL_UNKNOWN (this helmet
     * does not know which helmet it is; the principal, 2026-11-24), and a serial that differs with WRONG_DEVICE. */
    np_hub_status_t serial_rc = np_protocol_check_serial(hdr->device_serial);
    if (serial_rc != NP_HUB_OK) {
        return serial_rc;
    }

    /* One-time upload challenge (REQ-FWHUB-97 (d), OI-PRIV-31 (NP-PRIV-ANALYSIS-004); the principal, 2026-11-23, option A).
     * The descriptor must carry the challenge the control task consumed when it took this blob from the mailbox; with
     * none outstanding then, every descriptor is refused.  A copy of a descriptor this helmet already took, or one signed
     * before the last upload, carries a challenge that is no longer outstanding.  After the signature and the serial, so
     * a forged blob or one for another helmet is refused for that first. */
    if (!np_upload_challenge_matches(challenge, hdr->upload_challenge)) {
        return NP_HUB_ERR_CHALLENGE;
    }

    /* Validate command body length */
    const uint8_t *cmd_body     = buf + sizeof(np_proto_header_t);
    size_t         cmd_body_len = msg_len - sizeof(np_proto_header_t);

    size_t          measured = 0U;
    np_hub_status_t body_rc  =
        measure_cmd_body(cmd_body, cmd_body_len, hdr->cmd_count, &measured);
    if (body_rc != NP_HUB_OK) {
        return body_rc;
    }

    /* Populate desc_out */
    memcpy(desc_out->session_uuid, hdr->session_uuid, NP_HUB_PROTO_UUID_LEN);
    desc_out->compiled_at_unix = hdr->compiled_at_unix;
    desc_out->duration_ms      = hdr->session_duration_ms;
    desc_out->flags            = hdr->flags;
    desc_out->cmd_count        = hdr->cmd_count;
    desc_out->hardware_version = hdr->hardware_version;
    memcpy(desc_out->rules_stamp, hdr->rules_stamp, NP_HUB_PROTO_RULES_STAMP_LEN);
    memcpy(desc_out->sig_hash, digest, sizeof digest);
    memcpy(desc_out->signature, sig, NP_HUB_PROTO_SIG_LEN);
    memcpy(desc_out->signer_key, keys[signer], NP_PAIRING_KEY_LEN);

    size_t offset = 0U;
    for (uint8_t i = 0U; i < hdr->cmd_count; i++) {
        const np_proto_cmd_hdr_t *ch =
            (const np_proto_cmd_hdr_t *)(cmd_body + offset);

        desc_out->cmds[i].mod_type   = (np_hub_mod_type_t)ch->mod_type;
        desc_out->cmds[i].slot_id    = ch->slot_id;
        desc_out->cmds[i].start_ms   = ch->start_ms;
        desc_out->cmds[i].duration_ms= ch->duration_ms;
        desc_out->cmds[i].params_len = ch->params_len;
        desc_out->cmds[i].target_kind = ch->target_kind;

        const uint8_t *target = (const uint8_t *)ch + sizeof(np_proto_cmd_hdr_t);

        /* Always zero the mask first: a non-socket command must not expose the
         * previous session's bits to a caller that skipped the kind check. */
        memset(desc_out->cmds[i].socket_mask, 0,
               sizeof desc_out->cmds[i].socket_mask);
        if (ch->target_kind == NP_PROTO_TARGET_SOCKET_MASK) {
            /* measure_cmd_body already pinned target_len to exactly
             * NP_HUB_SOCKET_MASK_BYTES for this kind. */
            memcpy(desc_out->cmds[i].socket_mask, target, NP_HUB_SOCKET_MASK_BYTES);
        }

        if (ch->params_len > 0U) {
            memcpy(desc_out->cmds[i].params, target + ch->target_len, ch->params_len);
        }
        offset += sizeof(np_proto_cmd_hdr_t) + ch->target_len + ch->params_len;
    }

    np_protocol_sort_cmds(desc_out);
    return NP_HUB_OK;
}

size_t np_protocol_compute_expected_len(const np_proto_header_t *hdr,
                                         const uint8_t           *cmd_body,
                                         size_t                   cmd_body_len)
{
    if (hdr == NULL) {
        return 0U;
    }
    size_t cmd_size = 0U;
    if (measure_cmd_body(cmd_body, cmd_body_len, hdr->cmd_count, &cmd_size) != NP_HUB_OK) {
        return 0U;
    }
    return sizeof(np_proto_header_t) + cmd_size + NP_HUB_PROTO_SIG_LEN;
}

/* ── Socket-target accessors ──────────────────────────────────────────────────── */

/* Total sockets the bitmap can express — the wire domain, not this shell's count. */
#define PROTO_SOCKET_DOMAIN  (NP_HUB_SOCKET_MASK_BYTES * 8U)

bool np_protocol_socket_is_set(const np_session_cmd_t *cmd, uint8_t socket_id)
{
    if (cmd == NULL || cmd->target_kind != NP_PROTO_TARGET_SOCKET_MASK) {
        return false;
    }
    if ((unsigned)socket_id >= PROTO_SOCKET_DOMAIN) {
        return false;
    }
    return ((cmd->socket_mask[socket_id / 8U] >> (socket_id % 8U)) & 1U) != 0U;
}

uint16_t np_protocol_socket_count(const np_session_cmd_t *cmd)
{
    if (cmd == NULL || cmd->target_kind != NP_PROTO_TARGET_SOCKET_MASK) {
        return 0U;
    }
    uint16_t n = 0U;
    for (unsigned byte = 0U; byte < NP_HUB_SOCKET_MASK_BYTES; byte++) {
        uint8_t bits = cmd->socket_mask[byte];
        while (bits != 0U) {
            bits &= (uint8_t)(bits - 1U);   /* clear lowest set bit */
            n++;
        }
    }
    return n;
}

np_hub_status_t np_protocol_photic_admit(const np_session_desc_t *desc, bool zone_permitted)
{
    if (desc == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (zone_permitted) {
        return NP_HUB_OK;   /* the detector is the guard; the goggles still refuse to start if it cannot see (REQ-FWHUB-69) */
    }
    for (uint8_t i = 0U; i < desc->cmd_count && i < NP_HUB_PROTO_CMD_MAX; i++) {
        const np_session_cmd_t *c = &desc->cmds[i];
        if (c->mod_type != NP_MOD_VISUAL || c->params_len < sizeof(np_mod_visual_params_t)) {
            continue;
        }
        np_mod_visual_params_t p;
        memcpy(&p, c->params, sizeof p);          /* the block is packed and the buffer is byte-aligned */
        if (NP_VISUAL_PPX_ZONE(p.mode, p.freq_hz, p.emdr_cadence_dhz)) {
            return NP_HUB_ERR_PHOTIC_ZONE;
        }
    }
    return NP_HUB_OK;
}

np_hub_status_t np_protocol_irlt_admit(const np_session_desc_t *desc)
{
    if (desc == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    for (uint8_t i = 0U; i < desc->cmd_count && i < NP_HUB_PROTO_CMD_MAX; i++) {
        const np_session_cmd_t *c = &desc->cmds[i];
        if (c->mod_type != NP_MOD_VISUAL || c->params_len < sizeof(np_mod_visual_params_t)) {
            continue;
        }
        np_mod_visual_params_t p;
        memcpy(&p, c->params, sizeof p);          /* the block is packed and the buffer is byte-aligned */
        if (NP_VISUAL_IRLT_REFUSED(p.irlt_enable)) {
            return NP_HUB_ERR_IRLT_NOT_CLEARED;
        }
    }
    return NP_HUB_OK;
}

np_hub_status_t np_protocol_socket_expand(const np_session_cmd_t *cmd,
                                           uint16_t               *out,
                                           uint16_t                max,
                                           uint16_t               *count_out)
{
    if (cmd == NULL || out == NULL || count_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    uint16_t n = 0U;
    if (cmd->target_kind != NP_PROTO_TARGET_SOCKET_MASK) {
        *count_out = 0U;
        return NP_HUB_OK;
    }

    for (unsigned s = 0U; s < PROTO_SOCKET_DOMAIN; s++) {
        if (((cmd->socket_mask[s / 8U] >> (s % 8U)) & 1U) == 0U) {
            continue;
        }
        if (n >= max) {
            *count_out = max;
            return NP_HUB_ERR_CMD_TOO_MANY;
        }
        out[n++] = (uint16_t)s;
    }

    *count_out = n;
    return NP_HUB_OK;
}

/* Insertion sort on start_ms — cmd_count ≤ 64 so O(n²) is fine. */
void np_protocol_sort_cmds(np_session_desc_t *desc)
{
    for (uint8_t i = 1U; i < desc->cmd_count; i++) {
        np_session_cmd_t key = desc->cmds[i];
        int8_t j = (int8_t)(i - 1U);
        while (j >= 0 && desc->cmds[j].start_ms > key.start_ms) {
            desc->cmds[j + 1] = desc->cmds[j];
            j--;
        }
        desc->cmds[j + 1] = key;
    }
}

/* ── Tier admission (REQ-UPG-01, OI-UPG-01) ─────────────────────────────────── */

static bool is_t2_modality(np_hub_mod_type_t m)
{
    switch (m) {
        case NP_MOD_CVNS:
        case NP_MOD_QEEG_21CH:
        case NP_MOD_TMS:
        case NP_MOD_PBM_1170NM:
        case NP_MOD_CLIN_TACS:
        case NP_MOD_HD_TDCS:
            return true;
        default:
            return false;
    }
}

bool np_protocol_uses_t2_modality(const np_session_desc_t *desc)
{
    if (desc == NULL) {
        return false;
    }
    for (uint8_t i = 0U; i < desc->cmd_count && i < NP_HUB_PROTO_CMD_MAX; i++) {
        if (is_t2_modality(desc->cmds[i].mod_type)) {
            return true;
        }
    }
    return false;
}

np_hub_status_t np_protocol_tier_admit(const np_session_desc_t *desc,
                                        uint8_t                  device_tier)
{
    if (desc == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (!np_protocol_uses_t2_modality(desc)) {
        return NP_HUB_OK;
    }
    if (device_tier == NP_TIER_T2) {
        return NP_HUB_OK;
    }
    if (device_tier == NP_TIER_UNKNOWN) {
        return NP_HUB_ERR_TIER_UNVERIFIED;
    }
    return NP_HUB_ERR_TIER_F4;   /* T1, or any code that is not exactly T2 */
}

np_hub_status_t np_protocol_hw_version_admit(const np_session_desc_t *desc,
                                              uint8_t                  device_hw_version,
                                              bool                     report_received)
{
    if (desc == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (!report_received) {
        return NP_HUB_ERR_HW_VERSION_UNVERIFIED;
    }
    if (desc->hardware_version != device_hw_version) {
        return NP_HUB_ERR_HW_VERSION_MISMATCH;
    }
    return NP_HUB_OK;
}

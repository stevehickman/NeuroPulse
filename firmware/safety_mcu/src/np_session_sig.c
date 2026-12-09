/*
 * NeurOne Safety MCU — SW01-M07: Session Descriptor Signature Gate
 * Document: NP-SW-001 Rev 1, NP-FMEA-001 Rev 1 §SW01-M07
 *
 * Verifies the Ed25519 signature on the session descriptor before allowing
 * stimulation enable.  The main processor sends the 32-byte session hash
 * (SHA-256 of the serialized session descriptor) and the 64-byte Ed25519
 * signature via SPI before requesting enables.
 *
 * Ed25519 is provided by firmware/crypto (np_crypto static library, backed
 * by Monocypher 4.0.2 — RFC 8032 §5.1.7, SHA-512).  OI-SW01-M07-02 CLOSED.
 *
 * OI-SW01-M07-01 CLOSED: np_safety_sig_cmd_t command frame delivers the signer
 * key, hash and sig from hub to safety MCU (134 bytes since OI-FWHUB-49; 102,
 * with no signer key, before).  np_session_sig_reset() sets
 * NP_SAFETY_STATUS_SIG_PENDING; verify clears it; watchdog tick blocks
 * granted_mask while SIG_PENDING is set.  See np_safety_protocol.h.
 *
 * WHICH KEY VERIFIES (OI-FWHUB-49; the principal's ruling of 2026-12-09,
 * OI-FWHUB-48; NP-FW-HUB-001 §7.3).  Each paired app signs with its own key, and
 * the frame names the key that signed.  The MCU verifies ONLY with a key from
 * its own enrolled list (np_proto_keys.c), and only with the copy it stores, so
 * a signer key the hub names but the MCU never enrolled is refused like a bad
 * signature: one verify, no loop over keys.
 *   signer not enrolled        → NP_FAULT_SLOT_SIG_FAIL (counted; hard lock at
 *                                NP_SIG_FAIL_MAX, like any bad signature)
 *   list trusted but empty     → NP_FAULT_SLOT_UNPROV   (nothing enrolled yet)
 *   list untrusted, or its RAM
 *   copy fails its CRC-32      → NP_FAULT_SLOT_KEY_CRC  (re-checked on every
 *                                verify, FMEA-M07-02)
 * The OTP root key no longer verifies protocols.  np_hal_otp_read_pubkey() and
 * its platform test stay, with no caller, until the OTP layout is decided
 * (OI-FWHUB-51, OI-SWCI-30).
 *
 * UNPROV and KEY_CRC are cleared at the next session start (np_session_sig_reenable),
 * because enrolling or clearing keys can now remove their cause without a power
 * cycle.  Clearing them grants nothing: the new session is SIG_PENDING until a
 * signature verifies, and the same fault returns if the cause has not gone.
 */

#include "np_crypto.h"
#include "np_proto_keys.h"
#include "np_safety_config.h"
#include "np_safety_hal.h"
#include "np_safety_protocol.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ── Module state ─────────────────────────────────────────────────────────── */
static bool     s_session_verified;
static uint8_t  s_sig_fail_count;  /* consecutive Ed25519 failures this power-cycle */

static void sig_fail(np_safety_state_t *state)
{
    if (s_sig_fail_count < 0xFFU) {
        s_sig_fail_count++;
    }
    state->status       |= NP_SAFETY_STATUS_FAULT | NP_SAFETY_STATUS_CUTOFF;
    state->granted_mask  = 0U;
    state->fault_slot    = NP_FAULT_SLOT_SIG_FAIL;
    /* Leave SIG_PENDING set — hub must not receive enables. */
}

/* The key list is loaded by np_proto_keys_init(), which np_safety_main calls first. */
np_safe_status_t np_session_sig_init(void)
{
    s_session_verified = false;
    s_sig_fail_count   = 0U;
    return NP_SAFE_OK;
}

/*
 * np_session_sig_reset — called when session_active transitions 0→1.
 * Marks SIG_PENDING in state so that np_spi_watchdog_tick() blocks the
 * granted_mask until the hub delivers the session descriptor signature
 * via a np_safety_sig_cmd_t command frame.
 */
void np_session_sig_reset(np_safety_state_t *state)
{
    s_session_verified  = false;
    state->status      |= NP_SAFETY_STATUS_SIG_PENDING;
}

/*
 * np_session_sig_verify — called when the main processor supplies the signer's
 * public key, the 32-byte session hash and the 64-byte signature via a
 * dedicated SPI command frame.
 *
 * Returns NP_SAFE_OK if verification passes; NP_SAFE_ERR_FAULT otherwise.
 * Sets state->status NP_SAFETY_STATUS_FAULT on failure.
 */
np_safe_status_t np_session_sig_verify(np_safety_state_t *state,
                                        const uint8_t *signer_key,
                                        const uint8_t *hash,
                                        const uint8_t *sig)
{
    uint8_t key[NP_ED25519_PUBKEY_SIZE];
    int     ok;

    /* FMEA-M07-02: the lookup re-checks the list's RAM copy against its CRC
     * before it is used, every time. */
    switch (np_proto_keys_lookup(signer_key, key)) {
    case NP_PROTO_KEYS_FOUND:
        break;
    case NP_PROTO_KEYS_EMPTY:
        state->fault_slot = NP_FAULT_SLOT_UNPROV;     /* nothing enrolled */
        state->status    |= NP_SAFETY_STATUS_FAULT;
        return NP_SAFE_ERR_FAULT;
    case NP_PROTO_KEYS_NOT_FOUND:
        sig_fail(state);                              /* a key the MCU never enrolled */
        return NP_SAFE_ERR_FAULT;
    case NP_PROTO_KEYS_UNTRUSTED:
    default:
        state->fault_slot = NP_FAULT_SLOT_KEY_CRC;    /* list unreadable or corrupt */
        state->status    |= NP_SAFETY_STATUS_FAULT;
        return NP_SAFE_ERR_FAULT;
    }

    ok = np_ed25519_verify(key, hash, NP_SESSION_HASH_LEN, sig);
    if (ok != 0) {
        sig_fail(state);
        return NP_SAFE_ERR_FAULT;
    }

    s_sig_fail_count    = 0U;  /* reset on success */
    s_session_verified  = true;
    state->status      &= (uint8_t)~NP_SAFETY_STATUS_SIG_PENDING;
    return NP_SAFE_OK;
}

bool np_session_sig_is_verified(void)
{
    return s_session_verified;
}

/*
 * np_session_sig_reenable — called by np_safety_main BEFORE np_session_sig_reset()
 * on a session 0→1 transition when the previous session ended with a sig fault.
 *
 * Clears the FAULT+CUTOFF bits if the fail count is still below NP_SIG_FAIL_MAX,
 * and clears an UNPROV or KEY_CRC fault (see the header comment).
 * After NP_SIG_FAIL_MAX consecutive failures the device is hard-locked — only
 * a power-cycle can clear s_sig_fail_count and re-enable the reset path.
 *
 * The caller must still call np_session_sig_reset() afterward to set SIG_PENDING
 * for the new session.
 */
void np_session_sig_reenable(np_safety_state_t *state)
{
    if ((state->fault_slot == NP_FAULT_SLOT_UNPROV) ||
        (state->fault_slot == NP_FAULT_SLOT_KEY_CRC)) {
        /* OI-FWHUB-49: the key list can change between sessions (a key enrolled,
         * the list cleared), so these are re-decided at the next verify rather
         * than held to a power cycle.  Neither set CUTOFF. */
        state->status    &= (uint8_t)~NP_SAFETY_STATUS_FAULT;
        state->fault_slot = NP_FAULT_SLOT_NONE;
        return;
    }
    if (state->fault_slot != NP_FAULT_SLOT_SIG_FAIL) {
        return;  /* not a sig fault — don't touch other fault bits */
    }
    if (s_sig_fail_count >= NP_SIG_FAIL_MAX) {
        return;  /* hard lock — require device power-cycle */
    }
    state->status    &= (uint8_t)~(NP_SAFETY_STATUS_FAULT | NP_SAFETY_STATUS_CUTOFF);
    state->fault_slot = NP_FAULT_SLOT_NONE;
    /* np_session_sig_reset() will set SIG_PENDING for the new session */
}

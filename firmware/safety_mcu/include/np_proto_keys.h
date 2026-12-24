/*
 * NeurOne Safety MCU — SW01-M12: Protocol-Key List
 * Document: NP-FW-HUB-001 §7.3 (the protocol-signing keys, decided by the
 *           principal 2026-12-09, OI-FWHUB-48; built under OI-FWHUB-49)
 *
 * The safety MCU's own list of the protocol keys it trusts, one per paired app,
 * in its own flash.  The session-signature gate (np_session_sig.c) verifies a
 * session only with a key from this list, so the MCU's trust in a protocol does
 * not reduce to the hub's.  A key enters the list only while a physical action
 * at the helmet, sensed on the MCU's own input, has opened the enrolment window;
 * a key leaves it on the hub's word, because that only narrows trust.  See
 * src/np_proto_keys.c for the snapshot format and why it fails closed.
 *
 * IEC 62304 Class C — MISRA C:2012.  C11, no GNU extensions.
 */

#ifndef NP_PROTO_KEYS_H
#define NP_PROTO_KEYS_H

#include "np_safety_protocol.h"
#include <stdbool.h>
#include <stdint.h>

/* What a lookup for verification found (np_proto_keys_lookup). */
typedef enum {
    NP_PROTO_KEYS_FOUND = 0,    /* the key is held; *key_out is the stored copy        */
    NP_PROTO_KEYS_NOT_FOUND,    /* the list is trusted, holds keys, and not this one   */
    NP_PROTO_KEYS_EMPTY,        /* the list is trusted and holds no key                */
    NP_PROTO_KEYS_UNTRUSTED     /* the list could not be read, a write failed, or its
                                   RAM copy no longer matches its CRC                  */
} np_proto_keys_lookup_t;

/* Read the list from its two flash pages.  Call once at boot.  Non-blocking
 * (reads only).  The window starts closed. */
np_safe_status_t np_proto_keys_init(void);

/* Once per main-loop iteration: a rising edge of `action` (the physical action,
 * np_hal_proto_key_action()) opens the enrolment window until
 * now_ms + NP_PROTO_KEY_ENROL_WINDOW_MS; the window closes when that passes. */
void np_proto_keys_tick(uint32_t now_ms, bool action);

/* Apply one protocol-key command (np_safety_proto_key_cmd_t's op and key).
 * Returns, and records for the report, an NP_SAFETY_KEY_RESULT_* code.  A flash
 * write is BLOCKING and CORE-STALLING, so every op is refused (BUSY) while a
 * session is active or any line is granted. */
uint8_t np_proto_keys_command(const np_safety_state_t *state, uint8_t op,
                              const uint8_t key[NP_ED25519_PUBKEY_SIZE]);

/* For the session-signature gate: is `key` held?  Re-checks the RAM copy
 * against its CRC first (FMEA-M07-02, "before every signature verification");
 * a mismatch makes the list untrusted.  On FOUND copies the stored key into
 * key_out.  Compares every slot, with no early exit. */
np_proto_keys_lookup_t np_proto_keys_lookup(const uint8_t key[NP_ED25519_PUBKEY_SIZE],
                                            uint8_t key_out[NP_ED25519_PUBKEY_SIZE]);

/* true if `key` is held (np_proto_keys_lookup() == FOUND). */
bool np_proto_keys_find(const uint8_t key[NP_ED25519_PUBKEY_SIZE]);

/* The key report for the reply window (np_safety_key_report_t). */
void np_proto_keys_build_report(np_safety_key_report_t *out);

bool    np_proto_keys_trusted(void);
bool    np_proto_keys_window_open(void);
uint8_t np_proto_keys_count(void);      /* 0 when untrusted */

#endif /* NP_PROTO_KEYS_H */

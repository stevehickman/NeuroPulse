/*
 * NeurOne Bootloader — RPMB authentication key (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 *
 * np_rpmb_key_get() returns the 32-byte key the eMMC's RPMB was programmed
 * with, or an error. On the STM32N657 it is derived inside the secure AES engine
 * from a hardware key no software can read and the eMMC's CID (np_rpmb_key_n6.h;
 * np_rpmb_key_saes.c). The factory step that programs it is NP-REG-UPG-001 §7.10.
 *
 * Contract:
 *   - NP_OK only with all 32 bytes of the key written to `key`.
 *   - Any other return is an error, and leaves no key material in `key`. The
 *     floor store treats it as an unreadable floor: np_rollback_admit() refuses
 *     every image. There is no default, constant, all-zero or build-time key in
 *     any build, test mode or bench mode (REQ-RPMBK-01).
 *   - The caller wipes its copy (np_rpmb_wipe) when it is done.
 *   - Whoever links this calls np_rpmb_key_seal() before it starts other code.
 *     The bootloader's CI job fails an image that can derive the key and does not
 *     seal it.
 */
#ifndef NP_RPMB_KEY_H
#define NP_RPMB_KEY_H

#include <stdint.h>
#include "np_types.h"

np_status_t np_rpmb_key_get(uint8_t key[32]);

/* Close the level the key is derived at, until the next reset. NP_OK only when it
 * reads back as closed; after any other return, start nothing. Call it after the
 * last use of the key and after every copy is wiped (REQ-RPMBK-09 (e)). */
np_status_t np_rpmb_key_seal(void);

#endif /* NP_RPMB_KEY_H */

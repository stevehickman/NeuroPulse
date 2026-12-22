/*
 * NeurOne Bootloader — RPMB authentication key, HAL seam (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 *
 * np_rpmb_key_get() returns the 32-byte key the eMMC's RPMB was programmed
 * with, or an error. The key source is np_rpmb_key_n6.c: derived on the
 * STM32N657 inside its secure AES engine, under the derived hardware unique key,
 * from the eMMC CID (docs/human-input/oi-priv-32-rpmb-key-source.md §11). The
 * factory step that programs it is NP-REG-UPG-001 §7.10 (REQ-RPMBK-01 to -06).
 *
 * Contract for every implementation:
 *   - NP_OK only with all 32 bytes of the key written to `key`.
 *   - Any other return is an error, and leaves no key material in `key`. The
 *     floor store treats it as an unreadable floor: np_rollback_admit() refuses
 *     every image. There is no default, constant, all-zero or build-time key in
 *     any build, test mode or bench mode (REQ-RPMBK-01).
 *   - The caller wipes its copy (np_rpmb_wipe) when it is done.
 *
 * The device build has no register binding yet (np_rpmb_key_n6_unbound.c), so
 * this fails there: the floor is unreadable and the device installs no OTA or
 * DFU image (fail closed). After np_rpmb_key_n6_seal() it fails on every device
 * until the next reset.
 */
#ifndef NP_RPMB_KEY_H
#define NP_RPMB_KEY_H

#include <stdint.h>
#include "np_types.h"

np_status_t np_rpmb_key_get(uint8_t key[32]);

#endif /* NP_RPMB_KEY_H */

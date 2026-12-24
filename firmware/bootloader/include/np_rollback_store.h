/*
 * NeurOne Bootloader — rollback-floor store, HAL seam (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 *
 * The monotonic minimum firmware version lives in the eMMC's RPMB (decided by
 * the principal, 2026-11-23: docs/human-input/oi-priv-32-firmware-rollback-
 * floor-and-dfu.md §8). The device implementation is np_rollback_store_rpmb.c
 * (REQ-SW02-16): the floor's place and record are np_rollback_rpmb.h, the
 * frame protocol np_emmc_rpmb.h.
 *
 * Only the bootloader calls this store (np_rollback.c, np_ota_boot.c): every
 * call needs the RPMB key, and the application is never given it (OI-PRIV-32,
 * REQ-SW02-15 (d); the principal, 2026-12-20).
 *
 * Contract for every implementation:
 *   - np_rollback_store_read() reports the floor, or an error. It never
 *     invents a value: an unprovisioned or unreadable store is an error, and
 *     np_rollback.c refuses every image on an error.
 *   - np_rollback_store_raise() stores `floor` only if it is greater than the
 *     stored floor; a lower or equal value leaves the store unchanged and is
 *     NP_OK. The store must not be lowerable by any software path, which is
 *     why it is an authenticated store (RPMB), not an ordinary eMMC sector.
 *   - A blank RPMB, or one whose key does not authenticate (a replaced eMMC,
 *     say), is an error like any other: it refuses every image, never reads
 *     as floor 0. A restore from NeurOne's registry, if one is built, only
 *     ever raises the floor (brief §4.1, §8).
 *
 * The store has three seams, all built: the nonce entropy (np_entropy.h, the
 * TRNG, OI-SW02-03), the HMAC-SHA256 primitive (np_rpmb_mac.h, no_std Rust from
 * common/npps-boot, OI-SW02-01) and the RPMB key (np_rpmb_key.h,
 * np_rpmb_key_saes.c on the STM32N657), which refuses until the board declares
 * the eMMC's connection (OI-FWHUB-62); until then the device installs no
 * firmware update and no DFU image.
 *
 * The floor's record also names the last confirmed image (option D,
 * REQ-SW02-24 (i); np_rollback_rpmb.h): read_image() and commit_image() below. np_bootloader_rollback_tests links a fake store;
 * np_bootloader_rpmb_tests runs the RPMB store against a fake RPMB device.
 */
#ifndef NP_ROLLBACK_STORE_H
#define NP_ROLLBACK_STORE_H

#include "np_types.h"

np_status_t np_rollback_store_read(uint32_t *floor);
np_status_t np_rollback_store_raise(uint32_t floor);

/* Option D (REQ-SW02-24 (i)).  The floor and, when one has been recorded, the
 * SHA-256 of the last confirmed image: *has_image is false for a record that
 * holds none (as the factory writes it).  An error is what read() reports. */
np_status_t np_rollback_store_read_image(uint32_t *floor, bool *has_image, uint8_t image[32]);

/* Record `image`, signed version `version`, as the confirmed image: the floor
 * becomes the greater of the stored floor and `version`, in the same RPMB write
 * as the image, so the two never disagree.  A version below the stored floor is
 * NP_ERR_ROLLBACK and writes nothing.  A record that already says so is NP_OK
 * and writes nothing.  raise() keeps a recorded image. */
np_status_t np_rollback_store_commit_image(uint32_t version, const uint8_t image[32]);

/* Zero every key copy and RPMB session buffer the store holds in RAM. Called
 * by the bootloader before it hands over to the application
 * (np_ota_boot_handover, REQ-SW02-15 (f)), so the application finds no RPMB
 * key in the bootloader's memory. Safe to call at any time. */
void np_rollback_store_wipe(void);

#endif /* NP_ROLLBACK_STORE_H */

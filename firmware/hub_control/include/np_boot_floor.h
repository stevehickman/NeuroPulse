/*
 * NeurOne Hub Control Program — the running image against the rollback floor (REQ-FWHUB-140)
 * Document: NP-FW-HUB-001 §5.1b; NP-SW-001 REQ-SW02-15 (g), (h)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 * Open item: OI-PRIV-32 (NP-PRIV-ANALYSIS-004), GitHub #960
 *
 * The bootloader reads the firmware rollback floor at every boot and prefers a bank at or above
 * it; when only a bank below it boots, it still boots it and says so in the hand-over block
 * (np_boot_handoff.h; the principal, 2026-12-20, option C of docs/human-input/oi-priv-32-normal-
 * boot-floor.md). The principal also ruled what the hub then does: report the fault and refuse
 * stimulation sessions until a current image is installed. This module holds that one fact for
 * the rest of the hub:
 *
 *   NP_BOOT_IMAGE_AT_OR_ABOVE    the bootloader checked the image against the floor: sessions run
 *   NP_BOOT_IMAGE_BELOW_FLOOR    no current image booted: every session is refused
 *                                (NP_HUB_ERR_FIRMWARE_BELOW_FLOOR) and the fault indicator is lit
 *   NP_BOOT_IMAGE_FLOOR_UNKNOWN  the floor could not be read (every unit today: the RPMB key source
 *                                is unbuilt), or there is no hand-over record: NOT below the floor,
 *                                so sessions run, as before the floor existed (the principal's ruling)
 *
 * The status is read once, at boot, from the block the bootloader wrote before any hub code ran,
 * and never changes until the next boot: a current image is installed by an update, and an update
 * takes effect only at a reset. Nothing the app sends changes it, and nothing here re-reads the
 * block, so the image cannot talk itself out of the refusal after start-up.
 *
 * This refusal is in addition to the safety MCU's gates, never a substitute: the safety MCU owns
 * every stimulation enable line (CLAUDE.md §4.2) and does not read this.
 *
 * Pure C, host-testable (np_runner_load_tests).
 */
#ifndef NP_BOOT_FLOOR_H
#define NP_BOOT_FLOOR_H

#include <stdbool.h>
#include <stdint.h>

/* Read the hand-over block at `block` (np_boot_handoff_t, NP_BOOT_HANDOFF_ADDR on the device) and
 * keep its image status. NULL, or anything that is not a sealed record of the current format,
 * keeps NP_BOOT_IMAGE_FLOOR_UNKNOWN. Called once, by the device image's main() before the hub
 * starts; a build that never calls it (the simulator, a host test) reads FLOOR_UNKNOWN. */
void np_boot_floor_capture(const void *block);

/* The status captured: an NP_BOOT_IMAGE_* value (np_boot_handoff.h). */
uint32_t np_boot_floor_image(void);

/* False exactly when the running image is below the floor: np_runner_load() then refuses every
 * protocol with NP_HUB_ERR_FIRMWARE_BELOW_FLOOR. */
bool np_boot_floor_admits_sessions(void);

#endif /* NP_BOOT_FLOOR_H */

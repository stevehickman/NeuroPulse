/*
 * NeurOne Hub Control Program — sessions on an image below the rollback floor
 * REQ-SW02-24 (g) (NP-SW-001 §5.2.2); OI-PRIV-32 (NP-PRIV-ANALYSIS-004);
 * docs/human-input/oi-priv-32-normal-boot-floor.md §6, Q2.2 (b)
 *
 * ── Why ─────────────────────────────────────────────────────────────────────
 *
 * The bootloader's normal boot prefers a bank at or above the rollback floor,
 * but never refuses one (option C, the principal, 2026-12-20): when no bank at
 * or above the floor will boot, the best bank that verifies still boots, and
 * the hand-over block says so (NP_BOOT_HANDOFF_FLOOR_READ_BELOW,
 * firmware/bootloader/include/np_boot_handoff.h). Such an image is signed but
 * older than one this unit has confirmed, and may carry a flaw a later release
 * fixed. The principal's ruling (Q2.2 (b)): the hub reports the fault and runs
 * no stimulation session until a current image is installed.
 *
 * ── What this module does ───────────────────────────────────────────────────
 *
 * np_image_floor_set() is called once at bring-up with what the bootloader
 * handed over (np_image_floor_read_handoff() on the device). When the image is
 * below the floor it writes one SHDR fault record (no slot, no module; fault code 58,
 * the refusal's reason) and from then on np_image_floor_admit() is not
 * NP_HUB_OK, so np_runner_load() refuses every protocol with
 * NP_HUB_ERR_IMAGE_BELOW_FLOOR (reason 58 in the upload-check frame), which the
 * app shows as its own cause. Only a restart on a current image clears it: the
 * state is set at bring-up and never again.
 *
 * The same holds for an image whose OTA trial failed, which the bootloader
 * boots only as the last resort when no other bank verifies (REQ-SW02-24 (h);
 * the principal, 2026-12-21, a durable trial-failed record): the hand-over
 * carries NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED, the hub writes a fault record
 * with code 59 and refuses every protocol with NP_HUB_ERR_IMAGE_TRIAL_FAILED.
 * That image was never confirmed healthy; it runs so that an update can still
 * be installed, not to stimulate. (The refusal of sessions on it is this
 * build's reading of "reported as such"; it is listed for the principal.)
 *
 * "Unknown" admits sessions: an unreadable floor runs normally (Q2.1 (a)), and
 * a block the bootloader never wrote (no magic) means a bootloader that
 * predates the hand-over, which has no floor to compare with either. A block
 * the bootloader did write, in a layout this hub cannot read (the two updated
 * apart), counts as below the floor: it might say so, and an unreadable block
 * must never hide a boot below the floor (np_boot_handoff_layout_foreign). The status is advisory
 * RAM, as the floor beside it is (np_boot_handoff.h): this is the hub honouring
 * the bootloader's report, not a control an exploited application cannot skip.
 * The report is device condition (which image runs), so it is SHDR (CLAUDE.md
 * §5.1).
 */
#ifndef NP_IMAGE_FLOOR_H
#define NP_IMAGE_FLOOR_H

#include <stdbool.h>
#include "np_hub_types.h"

/* Bring-up, once: record what the bootloader handed over. When `below_floor`,
 * or `trial_failed` (the image is a candidate whose OTA trial failed, booted as
 * the last resort, REQ-SW02-24 (h)), write one SHDR fault record for each
 * (after np_log_init(), so it carries the session count) and refuse every
 * later session; a boot below the floor is the refusal reported first. */
void np_image_floor_set(bool below_floor, bool trial_failed);

/* NP_HUB_OK, or the refusal np_runner_load() returns before anything else is
 * touched: NP_HUB_ERR_IMAGE_BELOW_FLOOR, else NP_HUB_ERR_IMAGE_TRIAL_FAILED. */
np_hub_status_t np_image_floor_admit(void);

/* Device only (np_image_floor_handoff.c): true when the bootloader's block at
 * NP_BOOT_HANDOFF_ADDR reads NP_BOOT_IMAGE_BELOW_FLOOR, or carries the
 * hand-over magic in a layout this hub cannot read; "at or above", an
 * unreadable floor and a block never written are false.
 * Host tests and the simulator pass a value to np_image_floor_set() directly,
 * so this header names nothing of the bootloader's. */
bool np_image_floor_read_handoff(void);

/* Device only, likewise: true only when a sealed block of this layout carries
 * NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED (np_boot_handoff_trial_failed()). */
bool np_image_trial_failed_read_handoff(void);

#endif /* NP_IMAGE_FLOOR_H */

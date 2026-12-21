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
 * the refusal's reason) and from then on np_image_floor_admits_sessions() is
 * false, so np_runner_load() refuses every protocol with
 * NP_HUB_ERR_IMAGE_BELOW_FLOOR (reason 58 in the upload-check frame), which the
 * app shows as its own cause. Only a restart on a current image clears it: the
 * state is set at bring-up and never again.
 *
 * "Unknown" admits sessions: an unreadable floor runs normally (Q2.1 (a)), and
 * a block the bootloader did not seal means a bootloader that predates the
 * hand-over, which has no floor to compare with either. The status is advisory
 * RAM, as the floor beside it is (np_boot_handoff.h): this is the hub honouring
 * the bootloader's report, not a control an exploited application cannot skip.
 * The report is device condition (which image runs), so it is SHDR (CLAUDE.md
 * §5.1).
 */
#ifndef NP_IMAGE_FLOOR_H
#define NP_IMAGE_FLOOR_H

#include <stdbool.h>

/* Bring-up, once: record what the bootloader handed over; when `below_floor`,
 * write the SHDR fault record (after np_log_init(), so it carries the session
 * count) and refuse every later session. */
void np_image_floor_set(bool below_floor);

/* False once np_image_floor_set() was given true (below the floor). Checked
 * by np_runner_load() before anything else is touched. */
bool np_image_floor_admits_sessions(void);

/* Device only (np_image_floor_handoff.c): true only when the bootloader's block
 * at NP_BOOT_HANDOFF_ADDR reads NP_BOOT_IMAGE_BELOW_FLOOR through
 * np_boot_handoff_image_vs_floor(); "at or above" and "unknown" are false.
 * Host tests and the simulator pass a value to np_image_floor_set() directly,
 * so this header names nothing of the bootloader's. */
bool np_image_floor_read_handoff(void);

#endif /* NP_IMAGE_FLOOR_H */

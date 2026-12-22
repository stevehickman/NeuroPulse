/*
 * NeurOne Bootloader — OTA Update State Machine
 * Document: NP-FW-EMMC-001 Rev 1 §8.3 (9-step OTA sequence)
 *
 * OTA flow (steps 1–9 from spec):
 *  Step 1  App signals OTA intent → Safety MCU confirmed
 *  Step 2  App downloads firmware image into Scratch partition (via USB-C or BT)
 *  Step 3  App calls np_ota_verify_scratch() → Ed25519 + SHA-256 verification,
 *          and an ADVISORY floor check against the floor the bootloader
 *          handed over (np_boot_handoff.h); the app never reads the floor store
 *  Step 4  App calls np_ota_write_bank() → write Scratch → inactive bank
 *          with sector-level SHA-256 readback verification
 *  Step 5  App calls np_ota_stage_swap(target_bank) → sets SNVS_LPGPR0 flags
 *          (refused while a step-9 confirmation still awaits the bootloader)
 *  Step 6  np_ota_stage_swap() also writes np_ota_state_t into the target
 *          bank's tail (OI-NVRAM-33)
 *  Step 7  App triggers system reset
 *  Step 8  Bootloader reads SNVS, verifies new bank, checks it against the
 *          floor it reads from the RPMB itself, boots if good; rolls back
 *          automatically after NP_BOOT_MAX_ATTEMPTS failures
 *  Step 9  App calls np_ota_confirm_boot(), which only RECORDS "confirmed" in
 *          the running bank's tail (bank + header SHA-256, no version). At the next boot the
 *          bootloader raises the floor to the signed version of the bank it
 *          booted and re-authenticated, if that is the bank and image
 *          recorded, before it hands over (np_ota_boot_handover)
 *
 * Steps 1–7 and the step-9 record are application-side (np_ota.c), and never
 * read or raise the rollback floor, so the application never needs the RPMB
 * key (OI-PRIV-32, REQ-SW02-15 (d); the principal, 2026-12-20). Step 8, the
 * raise, USB DFU's floor check and the hand-over are bootloader-side
 * (np_ota_boot.c). USB DFU runs in the bootloader and uses the
 * np_ota_bl_* functions, which read the real floor.
 */

#ifndef NP_OTA_H
#define NP_OTA_H

#include "np_types.h"

/* ── Application-side OTA API ────────────────────────────────────────────── */

/* Step 3: Verify a complete firmware image staged in the Scratch partition.  */
/* Returns NP_OK, or NP_ERR_BAD_MAGIC / _SIGNATURE / _IMAGE_HASH on failure, */
/* NP_ERR_ROLLBACK below the handed-over floor, NP_ERR_ROLLBACK_STORE when   */
/* no floor was handed over. The floor check is ADVISORY: the bootloader's  */
/* trial is the enforcement (REQ-SW02-15 (e)).                               */
np_status_t np_ota_verify_scratch(void);

/* Step 4: Copy verified image from Scratch to `target` bank with readback.  */
/* Erases the target bank first, then writes and verifies every sector.       */
/* Returns NP_ERR_EMMC_WRITE on any write failure.                           */
np_status_t np_ota_write_bank(np_bank_t target);

/* Step 5+6: Arm the SNVS swap flag and persist OTA state in the target bank. */
/* After this call, the system should be reset immediately.                   */
np_status_t np_ota_stage_swap(np_bank_t target);

/* Step 9 (app side): Confirm that the booted OTA firmware is healthy.        */
/* Writes the confirmation record (running bank + its header SHA-256) into   */
/* the running bank's tail, clears any older confirmation in the other bank, */
/* then clears OTA_PENDING. Raises nothing: the bootloader raises the floor  */
/* at the next boot. Idempotent.                                             */
/* Must be called within NP_OTA_CONFIRM_TIMEOUT_S seconds of system reset.   */
np_status_t np_ota_confirm_boot(void);

/* ── Shared by both sides ────────────────────────────────────────────────── */

/* Authenticate the image staged in Scratch (header CRC, streamed SHA-256,    */
/* Ed25519) and copy out its header. No floor check.                         */
np_status_t np_ota_scratch_authenticate(np_image_header_t *out);

/* Read the step-9 confirmation record, from whichever bank holds one.       */
np_status_t np_ota_read_confirmation(np_ota_state_t *record);
bool        np_ota_confirmation_pending(void);

/* ── Bootloader-side OTA API (np_ota_boot.c; never linked into the app) ──── */

/* Every boot, after the image to run has been re-authenticated and before   */
/* the jump: raise the floor from a matching confirmation, write the         */
/* hand-over block, wipe the RPMB key state. Returns the raise's result; the */
/* boot goes ahead whatever it is (np_ota_boot.c, edge cases).              */
np_status_t np_ota_boot_handover(np_bank_t bank, const np_image_header_t *authenticated_hdr);

/* Every boot with no OTA trial pending: the bank to boot, from the banks'  */
/* commit markers, after committing any pending confirmation; SNVS_LPGPR0's */
/* bank only when neither bank carries a valid marker (REQ-SW02-24).         */
np_bank_t   np_ota_boot_select_bank(void);

/* USB DFU: act on a pending confirmation before staging over it.            */
np_status_t np_ota_bl_settle_confirmation(void);

/* USB DFU: authenticate Scratch and admit it against the RPMB floor.        */
np_status_t np_ota_bl_verify_scratch(void);

/* Step 8+9 (bootloader side): Called by main boot flow when OTA_PENDING set. */
/* Reads the target bank's OTA state, verifies the staged bank, rolls back    */
/* if attempt counter >= NP_BOOT_MAX_ATTEMPTS.                                */
/* Returns NP_OK and sets *boot_bank if a valid bank was selected.            */
/* Returns NP_ERR_MAX_ATTEMPTS after rollback is performed, and                */
/* NP_ERR_TRIAL_UNCOUNTED, having run nothing, when the attempt count does not */
/* read back; *boot_bank is then the normal boot's choice, which the caller  */
/* boots as after NP_ERR_MAX_ATTEMPTS (REQ-SW02-27 (c)).                     */
np_status_t np_ota_handle_boot_verification(np_bank_t *boot_bank);

/* OTA records live in the tail of the bank they name (np_config.h,          */
/* NP_OTA_RECORD_LBA; OI-NVRAM-33, REQ-SW02-25), not in Config, which the     */
/* Config LittleFS instance owns whole.                                       */

/* Read `bank`'s staged-swap record. NP_OK and *state, or an error if absent  */
/* or corrupt (both copies).                                                  */
np_status_t np_ota_read_state(np_bank_t bank, np_ota_state_t *state);

/* Write the staged-swap record into the bank state->target_bank names.       */
np_status_t np_ota_write_state(const np_ota_state_t *state);

/* Erase `bank`'s OTA record, mirror first (called when a trial is abandoned, */
/* and by the bootloader once it has acted on a confirmation).               */
np_status_t np_ota_erase_state(np_bank_t bank);

#endif /* NP_OTA_H */

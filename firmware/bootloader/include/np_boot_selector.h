/*
 * NeurOne Bootloader — Boot Bank Selector (the warm-reset boot word)
 * Document: NP-FW-EMMC-001 Rev 1 §8.2; NP-SW-001 REQ-SW02-27
 *
 * The word is SNVS_LPGPR0 on the i.MX RT1062 and TAMP_BKP8R on the STM32N657
 * (np_warm_word.h).  Below, "SNVS_LPGPR0" names that word on either part.
 *
 * SNVS_LPGPR0 persists through warm resets ONLY: the headset has no battery
 * or VBAT, so a power removal resets it to bank A (NP-FW-NVRAM-001 §3.4). It
 * is authoritative for the OTA trial (OTA_PENDING, the attempt counter and the
 * candidate's bank), which a power removal is allowed to abandon. Which bank
 * boots when no trial is pending is decided from the eMMC instead
 * (np_ota_boot_select_bank, np_bank_commit.h; OI-NVRAM-32, REQ-SW02-24).
 */

#ifndef NP_BOOT_SELECTOR_H
#define NP_BOOT_SELECTOR_H

#include "np_types.h"

/* ── Public API ───────────────────────────────────────────────────────────── */

/* Read current requested boot bank from SNVS_LPGPR0.                         */
np_bank_t   np_boot_selector_get_bank(void);

/* Write `bank` into BOOT_BANK, leaving OTA_PENDING, the attempt counter and */
/* DFU_FORCED as they are. The bootloader calls it just before it jumps, so   */
/* the bank the application reads is the bank that was booted, which after   */
/* a power removal or a fallback is not what the register held (REQ-SW02-24). */
void        np_boot_selector_set_bank(np_bank_t bank);

/* Return the bank opposite to the current active bank.                       */
np_bank_t   np_boot_selector_other_bank(np_bank_t bank);

/* Read the current OTA boot-attempt counter (0–3) from SNVS_LPGPR0.         */
uint8_t     np_boot_selector_get_attempts(void);

/* Increment the OTA boot-attempt counter. Called by bootloader on each       */
/* boot of an OTA candidate that has not yet been confirmed by the app.       */
/* True only if the word reads back with the new count and OTA_PENDING still */
/* set; on false the candidate must not run (REQ-SW02-27 (c)).                */
bool        np_boot_selector_inc_attempts(void);

/* Reset the attempt counter and OTA_PENDING flag.                            */
/* Called after rollback decision is made.                                    */
void        np_boot_selector_clear_ota_pending(void);

/* Stage an OTA swap: set BOOT_BANK to `target`, set OTA_PENDING, clear       */
/* attempt counter.  Called by application before triggering system reset.   */
void        np_boot_selector_stage_ota(np_bank_t target);

/* Confirm a successful OTA boot. Clears OTA_PENDING and attempt counter.     */
/* Called by application firmware after successful startup + self-test.       */
void        np_boot_selector_confirm_boot(void);

/* Query whether OTA_PENDING is set (new candidate awaiting boot trial).      */
bool        np_boot_selector_ota_pending(void);

/* Query whether DFU_FORCED is set (app or test jig requested DFU entry).     */
bool        np_boot_selector_dfu_forced(void);

/* Clear the DFU_FORCED flag.                                                 */
void        np_boot_selector_clear_dfu_forced(void);

/* Perform rollback: switch BOOT_BANK to the stable (non-OTA) bank, clear     */
/* OTA_PENDING and attempt counter.                                           */
void        np_boot_selector_rollback(np_bank_t stable_bank);

#endif /* NP_BOOT_SELECTOR_H */

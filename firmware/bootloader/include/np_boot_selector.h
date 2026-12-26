/*
 * NeurOne Bootloader — boot bank selector
 * Document: NP-FW-EMMC-001 Rev 1 §8.2; NP-SW-CI-001 §4.19
 *
 * What survives a warm reset and nothing more (np_warm_store.h): the OTA trial
 * (pending, attempts, the candidate's bank), which a power removal is allowed to
 * abandon, and the bank that is running. Which bank boots when no trial is
 * pending is decided from the eMMC instead (np_ota_boot_select_bank,
 * np_bank_commit.h; OI-NVRAM-32, REQ-SW02-24).
 *
 * After a power removal or a tamper nothing is known. The readers below then say
 * no trial, no DFU request, bank A; np_boot_selector_running_bank() alone says
 * that the bank is not known.
 */
#ifndef NP_BOOT_SELECTOR_H
#define NP_BOOT_SELECTOR_H

#include "np_types.h"

/* ── Public API ───────────────────────────────────────────────────────────── */

/* Open the store (np_warm_store_open()). Call it before anything else here,  */
/* once in each image. False when the store cannot be written: the bootloader */
/* then halts before it reads a bank, because it could not tell the           */
/* application which bank it runs from.                                       */
bool        np_boot_selector_ready(void);

/* Factory reset in progress, set by the application at R-3 and lost on a     */
/* power removal; the durable marker in Config covers that case               */
/* (NP-FW-NVRAM-001 §3.4.1).                                                  */
bool        np_boot_selector_reset_in_progress(void);
void        np_boot_selector_clear_reset_in_progress(void);

/* The bank this image was booted from, or false when it is not known. THE    */
/* APPLICATION USES THIS ONE to name the running bank and to choose the bank  */
/* an update may overwrite: after a tamper np_boot_selector_get_bank() says A */
/* whichever bank is running.                                                 */
bool        np_boot_selector_running_bank(np_bank_t *bank);

/* The bank in the store, A when nothing is known (bootloader use).           */
np_bank_t   np_boot_selector_get_bank(void);

/* Write `bank` into BOOT_BANK, leaving OTA_PENDING, the attempt counter and */
/* DFU_FORCED as they are. The bootloader calls it just before it jumps, so   */
/* the bank the application reads is the bank that was booted, which after   */
/* a power removal or a fallback is not what the register held (REQ-SW02-24). */
void        np_boot_selector_set_bank(np_bank_t bank);

/* Return the bank opposite to the current active bank.                       */
np_bank_t   np_boot_selector_other_bank(np_bank_t bank);

/* Read the current OTA boot-attempt counter (0–3).                          */
uint8_t     np_boot_selector_get_attempts(void);

/* Increment the OTA boot-attempt counter. Called by bootloader on each       */
/* boot of an OTA candidate that has not yet been confirmed by the app.       */
/* True only if the store then reads back the new count with the trial still   */
/* pending (REQ-SW02-28 (e)); on false the candidate must not run.             */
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

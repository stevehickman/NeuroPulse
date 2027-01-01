/*
 * NeurOne Bootloader — Main Boot Flow
 * Document: NP-FW-EMMC-001 Rev 1 §8, §11
 *
 * Target: ST STM32N657 (NP-SW-CI-001 §4.18)
 *
 * NOT RUNNABLE YET, and it stops itself: the board's core supply
 * (OI-FWHUB-58) and the eMMC's pins (OI-FWHUB-62) are not declared, and USB DFU
 * has a stand-in that refuses (NP-SW-CI-001 §4.18.4).  np_boot_main() halts at the first.
 *
 * Boot sequence (B-1 through B-9 from spec):
 *
 *  B-1  Power-on reset → the boot ROM loads the first-stage image from eMMC boot
 *       partition 1 into AXISRAM2 and jumps to Bootloader_Reset
 *       (np_boot_startup.c), which calls np_boot_main().
 *
 *  B-2  Read the warm-reset store for OTA pending status.  With an OTA trial pending
 *       the candidate's bank is the store's; with none, the bank is the
 *       last confirmed one, from the commit markers in the banks
 *       (np_ota_boot_select_bank; OI-NVRAM-32), because the store does not
 *       survive a power removal.
 *
 *  B-3  If OTA_PENDING is set: run np_ota_handle_boot_verification() which
 *       checks the attempt counter, verifies the candidate bank's Ed25519
 *       signature, and performs automatic rollback at NP_BOOT_MAX_ATTEMPTS.
 *
 *       If OTA_PENDING is NOT set: verify the selected bank's signature.
 *
 *  B-4  If verification passes → copy the image to AXISRAM1 → hash the
 *       staged copy and re-verify its header (OI-SWCI-15) → check its first
 *       two vectors → hand over (np_handover.c).
 *
 *  B-5  If the primary bank fails → try the other bank.
 *
 *  B-6  If both banks fail → enter USB-C DFU recovery.
 *
 *  B-7  [OTA download — application side, not in this file]
 *
 *  B-8  [Post-OTA: next boot → B-3 handles the new candidate]
 *
 *  B-9  [After NP_BOOT_MAX_ATTEMPTS failures: rollback handled in B-3]
 *
 * Safety constraints:
 *  - No heap allocation. All buffers are static or stack-allocated.
 *  - The stack is in the first-stage image space, with a hardware limit.
 *  - The Scratch partition is zeroed on every boot to prevent stale data.
 *  - The bootloader never trusts data from the firmware banks without
 *    Ed25519 + SHA-256 verification.
 *  - No firmware from a bank is executed if its signature does not verify.
 */

#include "np_config.h"
#include "np_types.h"
#include "np_app_image.h"
#include "np_emmc.h"
#include "np_boot_selector.h"
#include "np_signature.h"
#include "np_ota.h"
#include "np_rpmb_key.h"
#include "np_dfu.h"
#include "np_boot_lifecycle.h"
#include "np_boot_startup.h"
#include "np_boot_supply.h"
#include "np_handover.h"
#include <string.h>

/* ── Scratch partition zero ──────────────────────────────────────────────── */
/* Zero the scratch partition at every boot to prevent stale OTA data from   */
/* being used across power cycles.                                           */
static void zero_scratch_partition(void)
{
    /* Erase via eMMC TRIM/erase command — faster than sector-by-sector zero. */
    /* Errors are ignored: if scratch erase fails, OTA verify will reject     */
    /* any stale image via hash check.                                        */
    np_emmc_erase(NP_SCRATCH_LBA_START, NP_SCRATCH_SIZE_LBA);
}

/* ── Read and verify a firmware bank ──────────────────────────────────────── */
/* Returns NP_OK if the bank's Ed25519 signature and header CRC are valid.    */
/* The image SHA-256 is NOT computed here: this is the cheap early check that */
/* decides whether a bank is worth copying.  The image itself is hashed after */
/* the copy, in load_and_jump(), over the bytes that will execute — the only */
/* place the hash means what the boot record says (OI-SWCI-15).              */
/* (This comment used to say the Ed25519 signature was "sufficient to        */
/* authenticate the image without re-hashing 128 MiB at boot".  It was not:  */
/* the signature covers a hash, and nothing compared that hash with the      */
/* bytes executed.  What is hashed is image_size bytes, at most the staging   */
/* area, not the 128 MiB bank.)                                              */
static np_status_t verify_bank_header(np_bank_t bank)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_image_header_t hdr;

    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) return ret;

    ret = np_emmc_read(np_emmc_bank_lba(bank), sector_buf, 1U);
    if (ret != NP_OK) return ret;

    memcpy(&hdr, sector_buf, sizeof(hdr));

    if (hdr.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;

    /* np_signature_verify with NULL image_data: verifies header CRC +        */
    /* Ed25519 signature only (no SHA-256 image recomputation).               */
    return np_signature_verify(&hdr, NULL);
}

/* ── Jump to application firmware ─────────────────────────────────────────── */
/* Load the firmware entry point from the bank's vector table and jump.      */
/* The firmware image starts at offset NP_IMAGE_HEADER_SIZE in the bank.    */
/* Its first word (offset 0) is the initial stack pointer.                   */
/* Its second word (offset 4) is the reset handler address.                  */
/*                                                                            */
/* The image is copied to AXISRAM1 and runs there.  The staging area's base  */
/* and size are the linker script's, read through np_app_image.h: C holds no */
/* copy of either (Defect C, NP-SW-CI-001 §4.3).                             */

/* Zero the bootloader's stack below the current stack pointer: every byte of
 * it is dead, and the RPMB MAC (and the key copies np_rollback_store_wipe()
 * does not own) ran there.  Naked, and in caller-saved registers only: written
 * in C, the compiler saved r4 below the stack pointer the loop had already read,
 * the loop cleared that copy too, and the caller got r4 back as 0 (found in the
 * disassembly, 2026-12-22).  noipa, so that no caller is compiled on a guess
 * about which registers it leaves alone.  Device only; the key buffers the host tests can see
 * are wiped by np_rollback_store_wipe(). */
__attribute__((naked, noipa))
static void wipe_dead_stack(void)
{
    __asm volatile(
        "ldr    r0, =_stack_base   \n"
        "mov    r1, sp             \n"
        "movs   r2, #0             \n"
        "1: cmp r0, r1             \n"
        "bhs    2f                 \n"
        "str    r2, [r0], #4       \n"
        "b      1b                 \n"
        "2: bx  lr                 \n"
        ".ltorg                    \n"
    );
}

static np_status_t load_and_jump(np_bank_t bank)
{
    static uint8_t hdr_buf[NP_EMMC_SECTOR_SIZE];
    np_image_header_t hdr;

    np_status_t ret = np_emmc_read(np_emmc_bank_lba(bank), hdr_buf, 1U);
    if (ret != NP_OK) return ret;
    memcpy(&hdr, hdr_buf, sizeof(hdr));

    /* Validate header one more time before loading */
    if (hdr.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;

    /* Bank capacity — the image must fit the partition it was read from. */
    if (hdr.image_size > NP_FW_MAX_SIZE) return NP_ERR_IMAGE_TOO_LARGE;

    /* Staging capacity — rejects an empty image and anything that would run
     * past the end of the reservation.  The limit comes from the linker. */
    uint8_t *app_dest = np_app_staging_base();
    ret = np_app_image_size_check(hdr.image_size, np_app_max_image_size());
    if (ret != NP_OK) return ret;

    /* Read firmware sectors from the bank into AXISRAM1                     */
    /* Firmware starts at bank LBA + 1 (first sector after header).          */
    /* The staging area is a whole number of sectors, so rounding up stays in it. */
    uint32_t app_sectors = (hdr.image_size + NP_EMMC_SECTOR_SIZE - 1U) / NP_EMMC_SECTOR_SIZE;

    ret = np_emmc_read(np_emmc_bank_lba(bank) + 1U, app_dest, app_sectors);
    if (ret != NP_OK) return ret;

    /* OI-SWCI-15: verify what will EXECUTE, not what was in the bank.
     * verify_bank_header() authenticated the bank's header only; this hashes
     * the staged copy and re-authenticates the header this function read.  On
     * failure the caller falls through to the other bank or DFU exactly as for
     * a bank whose header failed. */
    ret = np_app_image_verify_staged(&hdr, app_dest, np_app_max_image_size());
    if (ret != NP_OK) return ret;

    /* A signed image linked for another address or another part is refused here,
     * before the floor can rise to its version. */
    ret = np_app_image_vectors_check(app_dest, hdr.image_size, (uint32_t)(uintptr_t)app_dest);
    if (ret != NP_OK) return ret;

    /* OI-PRIV-32, REQ-SW02-15 (c)-(f): the bootloader alone raises the floor.
     * `hdr` is now re-authenticated over the bytes that will execute, so its
     * signed version is the one the floor may rise to, if the application
     * confirmed this bank and image before the reset.  The same call writes
     * the advisory floor into the hand-over block and wipes the RPMB key
     * state.  Its result does not stop the boot: a failed raise leaves the
     * floor where it was and is retried at the next boot (np_ota_boot.c). */
    (void)np_ota_boot_handover(bank, &hdr);

    /* OI-NVRAM-32, REQ-SW02-24 (d): the application reads the running bank
     * from the warm-reset store (np_ota_confirm_boot names it; OTA writes the
     * OTHER one).  After a power removal or a fallback the store does not hold
     * the bank being booted, and the application would confirm the wrong bank
     * or overwrite the running one.  So it is written, and read back: a store
     * that did not take it stops the hand-over.  OTA_PENDING and the counter
     * are kept. */
    np_boot_selector_set_bank(bank);
    if (np_boot_selector_get_bank() != bank) return NP_ERR_GENERIC;

    /* ...and the MAC's working state on the bootloader's own stack.  The
     * application never addresses the bootloader's RAM apart from the hand-over
     * block, but it can, so nothing derived from the RPMB key is left there. */
    wipe_dead_stack();

    /* REQ-RPMBK-09 (e): the key has had its last use and every copy is wiped.
     * Close its level, so that the application cannot derive it, and hand over
     * only if that took. */
    if (np_rpmb_key_seal() != NP_OK) return NP_ERR_GENERIC;

    return np_handover_jump(app_dest);
}

/* ── Bootloader main entry point ──────────────────────────────────────────── */

/* Called by np_boot_start() (np_boot_startup.c), with interrupts masked. */
__attribute__((noreturn))
void np_boot_main(uint32_t rom_context)
{
    /* Before anything is read from the eMMC: a locked part whose boot ROM did not
     * authenticate this image goes no further (REQ-SW02-31). */
    if (!np_boot_authorised(rom_context)) {
        goto halt;
    }

    /* Before anything can change a clock.  Halts today: the board's core
     * supply is not chosen (OI-FWHUB-58). */
    if (!np_boot_supply_set()) {
        goto halt;
    }

    /* Before a bank is read or a partition written: see
     * np_boot_selector_ready(). */
    if (!np_boot_selector_ready()) {
        goto halt;
    }

    /* B-1: Initialize eMMC ──────────────────────────────────────────────── */
    np_status_t ret = np_emmc_init();
    if (ret != NP_OK) {
        /* eMMC init failure — enter DFU (cannot read either bank) */
        goto enter_dfu;
    }

    /* B-1: Zero the Scratch partition (power-loss safety) ──────────────── */
    zero_scratch_partition();

    /* No anonymisation recovery step.  The in-progress check of            */
    /* NP-FW-EMMC-002 §D.6 went with firmware/anon/, the only code that set   */
    /* the flag (NP-FW-ANON-001 OI-ANON-07): research anonymisation runs in   */
    /* the app.  B-1 above still erases Scratch on every boot (EMMC-SCR-01),  */
    /* for OTA staging.                                                       */

    /* Check for interrupted factory reset — re-run SANITIZE before completing boot */
    if (np_boot_selector_reset_in_progress()) {
        /* A WARM reset (watchdog, software) interrupted factory reset R-4..R-9.
         * A POWER LOSS in the same window clears the flag and does not reach
         * this branch; the application's np_factory_reset_boot_check() finds
         * it instead, from the durable marker in Config (NP-FW-NVRAM-001
         * §3.4.1 option A, OI-NVRAM-05).
         * Re-sanitize all data partitions: ERASE each of the three, which
         * unmaps it, then eMMC SANITIZE, which purges every unmapped block,
         * including the stale copies wear levelling kept (NP-FW-EMMC-002
         * §B.3 R-5..R-7a; OI-PRIV-27, NP-PRIV-ANALYSIS-004 H7: until then this
         * step was the three erases alone, which is not a purge).  This
         * leaves Config with no filesystem, which
         * np_factory_reset_boot_check() reads as a reset still running, so the
         * application completes R-5..R-10 (new salt, new warranty token)
         * before it mounts UHDR or SHDR. */
        np_status_t wipe = np_emmc_switch_partition(NP_EMMC_USER_AREA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_erase(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA);
        if (wipe == NP_OK) wipe = np_emmc_sanitize();

        /* Only clear the in-progress flag if every wipe step succeeded.  If any
         * step failed, leave the flag SET so the next boot retries — the device
         * must never come up with user data half-erased after an interrupted
         * factory reset. */
        if (wipe == NP_OK) {
            np_boot_selector_clear_reset_in_progress();
        }
        /* Fall through — boot from active bank; app will detect factory state */
    }

    /* B-2: Read boot bank and OTA status from the warm-reset store ─────── */
    {
        bool dfu_forced = np_boot_selector_dfu_forced();
        if (dfu_forced) {
            goto enter_dfu;
        }

        bool     ota_pending = np_boot_selector_ota_pending();
        np_bank_t boot_bank;

        if (ota_pending) {
            /* B-3: OTA candidate boot verification (steps 8–9 from spec) ─ */
            ret = np_ota_handle_boot_verification(&boot_bank);

            /* An attempt the store did not count runs no trial: boot_bank is  */
            /* the normal boot's choice, and the candidate is not tried as a  */
            /* fallback (REQ-SW02-28 (e)).                                     */
            if (ret == NP_ERR_MAX_ATTEMPTS || ret == NP_ERR_TRIAL_UNCOUNTED) {
                /* Rolled back to stable bank — boot it */
                ret = verify_bank_header(boot_bank);
                if (ret == NP_OK) {
                    ret = load_and_jump(boot_bank);
                }
                /* If rollback bank also fails, fall through to DFU */
                goto enter_dfu;
            }

            if (ret != NP_OK) {
                /* Verification failure already handled rollback in np_ota_  */
                /* handle_boot_verification(); try the stable bank.          */
                np_bank_t stable = np_boot_selector_get_bank();
                ret = verify_bank_header(stable);
                if (ret == NP_OK) {
                    ret = load_and_jump(stable);
                }
                goto enter_dfu;
            }

            /* B-4: OTA bank verified — boot it */
            ret = load_and_jump(boot_bank);
            /* load_and_jump should not return; if it does, fall through */
            goto enter_dfu;
        }

        /* B-2: No OTA pending — normal boot ─────────────────────────────── */
        /* The bank is the last confirmed one, read from the banks' commit     */
        /* markers in the eMMC, not from the warm-reset store, which a power   */
        /* removal clears (OI-NVRAM-32, REQ-SW02-24).                         */
        boot_bank = np_ota_boot_select_bank();

        /* B-3: Verify selected bank signature */
        ret = verify_bank_header(boot_bank);
        if (ret == NP_OK) {
            /* B-4: Jump to firmware */
            ret = load_and_jump(boot_bank);
            /* Should not return */
        }

        /* B-5: Primary bank failed — try the other bank */
        np_bank_t fallback = np_boot_selector_other_bank(boot_bank);
        ret = verify_bank_header(fallback);
        if (ret == NP_OK) {
            ret = load_and_jump(fallback);
            /* Should not return */
        }

        /* B-6: Both banks failed → DFU */
    }

enter_dfu:
    /* B-6: USB-C DFU recovery mode ─────────────────────────────────────── */
    /* np_dfu_enter() either never returns (successful flash + reset)        */
    /* or returns NP_ERR_TIMEOUT if no host connected within 5 minutes.     */
    np_dfu_enter();

halt:
    /* Nothing can be booted: DFU timed out or is not built, or the core  */
    /* supply or the warm-reset store is missing.  The heartbeat never starts, so the safety MCU keeps  */
    /* every stimulation enable line off.  Factory service is needed.          */
    __asm volatile("cpsid i" ::: "memory");
    while (1) {
        __asm volatile("wfi");
    }
}

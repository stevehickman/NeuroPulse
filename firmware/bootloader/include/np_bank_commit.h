/*
 * NeurOne Bootloader — which bank boots after a power removal (OI-NVRAM-32)
 * Requirement: REQ-SW02-24 (NP-SW-001 §5.2.2)
 *
 * ── Why ─────────────────────────────────────────────────────────────────────
 *
 * The bank to boot was held only in the warm-reset store, and the headset has no
 * battery, coin cell or VBAT rail, so that register reads 0 (bank A) after
 * every cable pull (NP-FW-NVRAM-001 §3.4, D-4: "every durability property must
 * be carried in the eMMC record itself"). A unit whose confirmed release was in
 * bank B booted the older image in bank A at the next power-up, and the update
 * was undone without a word.
 *
 * ── The marker ──────────────────────────────────────────────────────────────
 *
 * Each bank's LAST TWO sectors hold a commit marker, in two identical copies:
 * "the image in this bank, with this SHA-256, was confirmed healthy, as the Nth
 * confirmation". Two copies, written one after the other, so one damaged or
 * torn copy leaves the other: a bank whose only marker was damaged would lose
 * the choice to the other bank's older marker, which can be an image below the
 * rollback floor (review of PR #1500, P1). It lives in the
 * bank and not in Config because Config is erased by a factory reset
 * (np_main.c, np_platform_emmc.c) and the bank selection must survive one; and
 * because np_ota_write_bank() erases the whole bank, so writing a new image
 * there removes the old image's marker with it. NP_FW_MAX_SIZE keeps every
 * image clear of the sector (np_config.h).
 *
 *   [0..3]   magic       0x4E504243 "NPBC"
 *   [4..5]   format      1
 *   [6..7]   0
 *   [8..11]  generation  one above the other bank's valid generation
 *   [12..43] image_sha256, equal to the bank header's when written
 *   [44..47] CRC-32 over [0..43]
 *   [48..511] 0
 *
 * A copy is VALID only if its magic, format and CRC hold AND its SHA-256 is
 * the SHA-256 in the bank's current header: a copy left behind by anything
 * else names an image that is not there and counts for nothing. A bank's
 * marker is the higher generation of its valid copies.
 *
 * ── Who writes it ───────────────────────────────────────────────────────────
 *
 * The bootloader, never the application: from the application's confirmation
 * record (np_ota_confirm_boot, OI-PRIV-32), once the bank it names carries a
 * signed header whose SHA-256 is the recorded one and whose version is at or
 * above the rollback floor (np_ota_boot.c). That happens at bank selection on
 * the next boot, so a cable pull between the confirmation and that boot does
 * not lose it. The floor is raised only after the marker is written, so it
 * never exceeds the version of the bank a cold boot runs.
 *
 * ── The rule ────────────────────────────────────────────────────────────────
 *
 * With no OTA trial pending, boot the bank whose marker is valid with the higher
 * generation; with only one valid, that one. With none (a unit that has never
 * confirmed an update, or both copies of both markers damaged), the bank whose
 * header is signed with the higher version, bank A on a tie, passing over a
 * pending unconfirmed candidate (the staged-swap record names it) while the
 * other bank holds a signed image. An unconfirmed candidate never has a marker,
 * so a trial cut short by a power removal boots the last confirmed bank: a
 * rollback, the safe direction.
 */
#ifndef NP_BANK_COMMIT_H
#define NP_BANK_COMMIT_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"

#define NP_BANK_COMMIT_MAGIC    0x4E504243UL   /* "NPBC" */
#define NP_BANK_COMMIT_FORMAT   1U
#define NP_BANK_COMMIT_CRC_LEN  44U
#define NP_BANK_COMMIT_COPIES   2U

/* Copy 0 is the bank's last sector, copy 1 the one before it. */
#define NP_BANK_COMMIT_LBA(bank_lba, copy)  ((bank_lba) + NP_BANK_SIZE_LBA - 1UL - (uint32_t)(copy))

/* ── The trial-failed record (REQ-SW02-24 (h); the principal, 2026-12-21) ────
 *
 * "The image in this bank, with this SHA-256, failed its OTA trial." Written by
 * the bootloader when it abandons a trial (np_ota_boot.c, abandon_trial), in
 * two identical copies, BEFORE it erases the staged-swap record, so at every
 * moment the candidate is named either by the staged record or by a valid
 * copy of this record, and is never preferred as if it had been tried. A bank
 * whose image carries a valid copy is never the bank the normal boot prefers;
 * it boots only when no other bank verifies (the last resort), and the
 * hand-over then says so (NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED).
 *
 *   [0..3]   magic       0x4E505446 "NPTF"
 *   [4..5]   format      1
 *   [6..7]   0
 *   [8..39]  image_sha256 of the image whose trial failed
 *   [40..43] CRC-32 over [0..39]
 *   [44..511] 0
 *
 * A copy is VALID only if its magic, format and CRC hold AND its SHA-256 is the
 * SHA-256 in the bank's current header, so the record never outlives the image.
 *
 * WHERE, and why (CLAUDE.md §18): the two sectors below the commit markers,
 * inside the bank, for three reasons. (1) The record must die with the image:
 * np_ota_write_bank() erases the whole bank before it writes a new image, so a
 * new image never inherits an old image's failure, and no second write is
 * needed to clear it. (2) It must not be in Config: a factory reset erases
 * Config, which would forget a failure and let an untried image be preferred,
 * and the raw sectors at the start of Config overlap the Config filesystem
 * (OI-NVRAM-33). (3) It sits beside the markers it qualifies, which are in the
 * bank for reason (1) too. NP_FW_MAX_SIZE keeps every image clear of all four
 * reserved sectors (np_config.h). Two copies, written one after the other, so
 * a cut or one damaged sector leaves the other (the markers' pattern). */
#define NP_BANK_TRIAL_FAILED_MAGIC    0x4E505446UL   /* "NPTF" */
#define NP_BANK_TRIAL_FAILED_FORMAT   1U
#define NP_BANK_TRIAL_FAILED_CRC_LEN  40U
#define NP_BANK_TRIAL_FAILED_COPIES   2U

/* Copy 0 is the sector below the markers, copy 1 the one below that. */
#define NP_BANK_TRIAL_FAILED_LBA(bank_lba, copy) \
    ((bank_lba) + NP_BANK_SIZE_LBA - 1UL - NP_BANK_COMMIT_COPIES - (uint32_t)(copy))

/* ── The bank's OTA record (OI-NVRAM-33, REQ-SW02-25) ──────────────────────
 * The staged-swap record that targets this bank, or the application's
 * confirmation of this bank's image (np_ota.c, np_ota_state_t): a primary and
 * a mirror, below the trial-failed record. WHERE, and why: these records were
 * raw sectors at Config +0/+1, inside the Config LittleFS instance's
 * superblock pair (EMMC-FS-01 makes that instance the whole partition), and
 * the partition map is locked (EMMC-PT-03); the bank is the bootloader's raw
 * space, and a record here goes with the image it names (np_ota_write_bank()
 * erases the bank). Written primary then mirror, erased mirror then primary,
 * read from the mirror when the primary is not a valid record. */
#define NP_OTA_RECORD_COPIES  2U

/* Copy 0 (primary) is the sector below the trial-failed record, copy 1 (the
 * mirror) the one below that. */
#define NP_OTA_RECORD_LBA(bank_lba, copy) \
    ((bank_lba) + NP_BANK_SIZE_LBA - 1UL - NP_BANK_COMMIT_COPIES - NP_BANK_TRIAL_FAILED_COPIES - (uint32_t)(copy))

/* Every sector at the end of a bank that no image may reach. */
#define NP_BANK_RESERVED_SECTORS  (NP_BANK_COMMIT_COPIES + NP_BANK_TRIAL_FAILED_COPIES + NP_OTA_RECORD_COPIES)

/* Pure rule. `valid_x` says bank X has a valid marker of generation `gen_x`. */
static inline np_bank_t np_bank_commit_choose(bool valid_a, uint32_t gen_a,
                                              bool valid_b, uint32_t gen_b,
                                              np_bank_t fallback)
{
    if (valid_a && valid_b) {
        if (gen_a == gen_b) return fallback;   /* cannot be written so; no preference */
        return (gen_b > gen_a) ? NP_BANK_B : NP_BANK_A;
    }
    if (valid_a) return NP_BANK_A;
    if (valid_b) return NP_BANK_B;
    return fallback;
}

#endif /* NP_BANK_COMMIT_H */

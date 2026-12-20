/*
 * NeurOne Bootloader — which bank boots after a power removal (OI-NVRAM-32)
 * Requirement: REQ-SW02-24 (NP-SW-001 §5.2.2)
 *
 * ── Why ─────────────────────────────────────────────────────────────────────
 *
 * The bank to boot was held only in SNVS_LPGPR0, and the headset has no
 * battery, coin cell or VBAT rail, so that register reads 0 (bank A) after
 * every cable pull (NP-FW-NVRAM-001 §3.4, D-4: "every durability property must
 * be carried in the eMMC record itself"). A unit whose confirmed release was in
 * bank B booted the older image in bank A at the next power-up, and the update
 * was undone without a word.
 *
 * ── The marker ──────────────────────────────────────────────────────────────
 *
 * Each bank's LAST sector holds a commit marker: "the image in this bank, with
 * this SHA-256, was confirmed healthy, as the Nth confirmation". It lives in the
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
 * A marker is VALID only if its magic, format and CRC hold AND its SHA-256 is
 * the SHA-256 in the bank's current header: a marker left behind by anything
 * else names an image that is not there and counts for nothing.
 *
 * ── Who writes it ───────────────────────────────────────────────────────────
 *
 * The bootloader, never the application: from the application's confirmation
 * record (np_ota_confirm_boot, OI-PRIV-32), once the bank it names carries a
 * signed header whose SHA-256 is the recorded one (np_ota_boot.c). That
 * happens at bank selection on the next boot, so a cable pull between the
 * confirmation and that boot does not lose it.
 *
 * ── The rule ────────────────────────────────────────────────────────────────
 *
 * With no OTA trial pending, boot the bank whose marker is valid with the higher
 * generation; with only one valid, that one; with none, the bank SNVS_LPGPR0
 * names (bank A after a cable pull, which is where the factory installs the
 * first image). An unconfirmed candidate never has a marker, so a trial cut
 * short by a power removal boots the last confirmed bank: a rollback, the safe
 * direction.
 */
#ifndef NP_BANK_COMMIT_H
#define NP_BANK_COMMIT_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"

#define NP_BANK_COMMIT_MAGIC    0x4E504243UL   /* "NPBC" */
#define NP_BANK_COMMIT_FORMAT   1U
#define NP_BANK_COMMIT_CRC_LEN  44U

/* The marker's sector: the bank's last. */
#define NP_BANK_COMMIT_LBA(bank_lba)  ((bank_lba) + NP_BANK_SIZE_LBA - 1UL)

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

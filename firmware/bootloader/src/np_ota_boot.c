/*
 * NeurOne Bootloader — OTA, bootloader side: every read and raise of the rollback floor
 * Document: NP-FW-EMMC-001 Rev 1 §8.3; OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-15
 *
 * Every read and every write of the rollback floor needs the RPMB key, and
 * whoever holds the key can write a lower floor. So the floor is read and
 * raised here, in code only the bootloader runs, and nowhere else (the
 * principal, 2026-12-20, accepting docs/human-input/oi-priv-32-rpmb-key-
 * source.md §2.3). np_ota.c, the application-side half, never touches it.
 *
 *   np_ota_handle_boot_verification()  the trial of a staged bank (step 8):
 *                                      reads the floor, rolls back below it
 *   np_ota_bl_verify_scratch()         USB DFU's manifest check: reads the floor
 *   np_ota_bl_settle_confirmation()    USB DFU, before it stages: acts on a
 *                                      pending confirmation first
 *   np_ota_boot_handover()             every boot, after the image to run is
 *                                      re-authenticated and before the jump:
 *                                      raises the floor from the application's
 *                                      confirmation, hands the floor over
 *                                      (advisory), wipes the RPMB key state
 *
 * ── The raise (REQ-SW02-15 (c)) ─────────────────────────────────────────────
 *
 * The application records "confirmed" (np_ota_confirm_boot): a record naming
 * the running bank and the SHA-256 in that bank's header. At the next boot the
 * bootloader raises the floor to the signed version of the image it is about
 * to hand over to, if and only if that image is the one recorded: same bank,
 * same SHA-256, and a header the bootloader has itself re-authenticated
 * (signature, and the hash of the bytes that will execute). The number raised
 * to is never one the application supplied; the record carries no version. An
 * application that lies about "confirmed" can only have the floor raised to the
 * signed version of the image already running, which is not a weakening.
 *
 * ── Edge cases ──────────────────────────────────────────────────────────────
 *
 *   Power loss between the confirmation and the raise. The record is on the
 *     eMMC and survives; the next boot acts on it. Power loss during the raise:
 *     the RPMB write is the eMMC's own reliable write, and the record is
 *     erased only after the raise is read back, so the next boot repeats the
 *     raise, which is then "nothing to raise" (the store never lowers).
 *   Rollback to the other bank before the raise. The bank booted is not the
 *     bank recorded, so nothing is raised and the record is erased: it spoke
 *     for an image that is no longer the one running. The floor stays where it
 *     was. (After a cable pull SNVS_LPGPR0 reads bank A whatever was confirmed,
 *     NP-FW-NVRAM-001 §3.4; a confirmed bank B is then also "the other bank".)
 *   A raise that fails (store error). The image still boots: it was admitted
 *     when installed, and refusing to boot on a store error would strand every
 *     unit whose store is unbuilt. The floor is unchanged, never lowered, and
 *     nothing is admitted that was not admitted before. The record is kept, so
 *     the next boot tries again, and np_ota_stage_swap() refuses to stage over
 *     it in the meantime.
 *   A confirmed record left behind after the bank changes. Same as a rollback:
 *     a record whose bank or hash does not match the image being handed over is
 *     erased and raises nothing. A record that does not parse (a torn write) is
 *     not a confirmation: nothing is raised, and it is left for the staging
 *     path to overwrite.
 *
 * ── Which bank boots (OI-NVRAM-32, REQ-SW02-24) ─────────────────────────────
 *
 * np_ota_boot_select_bank() picks the bank for a boot with no trial pending
 * from the commit markers in the banks (np_bank_commit.h), not from
 * SNVS_LPGPR0, which a power removal resets to bank A. A confirmation also
 * commits its bank (settle(), and at selection before anything is chosen).
 *
 * ── Key material (REQ-SW02-15 (f)) ──────────────────────────────────────────
 *
 * np_ota_boot_handover() ends with np_rollback_store_wipe(), which zeroes the
 * store's key buffer and the RPMB transport buffers, so the application finds
 * no RPMB key in the bootloader's RAM. np_main.c also zeroes the bootloader's
 * dead stack before the jump (the MAC's working state lives there). Locking the
 * hardware path to the key's secret (the DCP key-mux lock of option A in the
 * key-source brief) belongs to the key-source build, which is not built.
 */
#include "np_ota.h"
#include "np_boot_selector.h"
#include "np_boot_handoff.h"
#include "np_emmc.h"
#include "np_signature.h"
#include "np_config.h"
#include "np_rollback.h"
#include "np_rollback_store.h"
#include "np_bank_commit.h"
#include <string.h>

static np_status_t read_bank_header(np_bank_t bank, np_image_header_t *hdr)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) return ret;
    ret = np_emmc_read(np_emmc_bank_lba(bank), sector_buf, 1U);
    if (ret != NP_OK) return ret;
    memcpy(hdr, sector_buf, sizeof(*hdr));
    return NP_OK;
}

/* ── Bank commit markers (OI-NVRAM-32, REQ-SW02-24; np_bank_commit.h) ────── */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t format;
    uint16_t reserved;
    uint32_t generation;
    uint8_t  image_sha256[NP_SHA256_SIZE];
    uint32_t crc32;                         /* over the first 44 bytes */
} np_bank_marker_t;

typedef char _np_bank_marker_size_check[
    (sizeof(np_bank_marker_t) == NP_BANK_COMMIT_CRC_LEN + 4U) ? 1 : -1];

/* The SHA-256 in `bank`'s header, if the header has the image magic. */
static bool bank_header_sha(np_bank_t bank, uint8_t sha[NP_SHA256_SIZE])
{
    np_image_header_t hdr;
    if (read_bank_header(bank, &hdr) != NP_OK || hdr.magic != NP_IMAGE_MAGIC) {
        return false;
    }
    memcpy(sha, hdr.image_sha256, NP_SHA256_SIZE);
    return true;
}

/* True, with *gen set, if `bank`'s marker is valid for an image whose header
 * carries `sha`: intact record, and the same SHA-256. */
static bool read_marker(np_bank_t bank, const uint8_t sha[NP_SHA256_SIZE], uint32_t *gen)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_bank_marker_t m;
    if (np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK ||
        np_emmc_read(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank)), sector_buf, 1U) != NP_OK) {
        return false;
    }
    memcpy(&m, sector_buf, sizeof(m));
    if (m.magic != NP_BANK_COMMIT_MAGIC || m.format != NP_BANK_COMMIT_FORMAT || m.reserved != 0U ||
        np_crc32((const uint8_t *)&m, NP_BANK_COMMIT_CRC_LEN) != m.crc32) {
        return false;
    }
    for (uint32_t i = sizeof(m); i < NP_EMMC_SECTOR_SIZE; i++) {
        if (sector_buf[i] != 0U) return false;
    }
    uint8_t diff = 0U;
    for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
        diff |= (uint8_t)(m.image_sha256[i] ^ sha[i]);
    }
    if (diff != 0U) return false;           /* names an image that is not there */
    *gen = m.generation;
    return true;
}

static bool bank_marker_gen(np_bank_t bank, uint32_t *gen)
{
    uint8_t sha[NP_SHA256_SIZE];
    return bank_header_sha(bank, sha) && read_marker(bank, sha, gen);
}

/* Mark `bank` (header `hdr`, already authenticated) as the last confirmed
 * bank: a marker one generation above every valid marker. Nothing is written
 * if its own valid marker is already the highest, so a confirmation acted on
 * at every boot costs no write after the first. */
static np_status_t commit_bank(np_bank_t bank, const np_image_header_t *hdr)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    uint32_t own = 0U, other = 0U;
    bool own_ok   = read_marker(bank, hdr->image_sha256, &own);
    bool other_ok = bank_marker_gen(np_boot_selector_other_bank(bank), &other);

    if (own_ok && (!other_ok || own > other)) {
        return NP_OK;                       /* already the last confirmed bank */
    }
    uint32_t top = other_ok ? other : 0U;
    if (own_ok && own > top) top = own;
    if (top == UINT32_MAX) {
        return NP_ERR_GENERIC;              /* 2^32 confirmations: not reachable */
    }

    np_bank_marker_t m;
    memset(&m, 0, sizeof(m));
    m.magic      = NP_BANK_COMMIT_MAGIC;
    m.format     = (uint16_t)NP_BANK_COMMIT_FORMAT;
    m.generation = top + 1U;
    memcpy(m.image_sha256, hdr->image_sha256, NP_SHA256_SIZE);
    m.crc32      = np_crc32((const uint8_t *)&m, NP_BANK_COMMIT_CRC_LEN);
    memset(sector_buf, 0, sizeof(sector_buf));
    memcpy(sector_buf, &m, sizeof(m));

    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) return ret;
    return np_emmc_write_verify(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank)), sector_buf, 1U);
}

/* A pending confirmation, checked against the bank it names: a signed header
 * whose SHA-256 is the recorded one. */
static bool confirmed_bank(np_bank_t *bank, np_image_header_t *hdr)
{
    np_ota_state_t record;
    if (np_ota_read_confirmation(&record) != NP_OK) {
        return false;
    }
    *bank = (record.target_bank == (uint8_t)NP_BANK_B) ? NP_BANK_B : NP_BANK_A;
    if (record.target_bank > (uint8_t)NP_BANK_B) return false;
    if (read_bank_header(*bank, hdr) != NP_OK || hdr->magic != NP_IMAGE_MAGIC ||
        np_signature_verify(hdr, NULL) != NP_OK) {
        return false;
    }
    uint8_t diff = 0U;
    for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
        diff |= (uint8_t)(record.staged_sha256[i] ^ hdr->image_sha256[i]);
    }
    return diff == 0U;
}

np_bank_t np_ota_boot_select_bank(void)
{
    /* A confirmation not yet acted on is committed first, so a cable pull
     * between np_ota_confirm_boot() and this boot does not lose it. */
    np_bank_t cbank;
    np_image_header_t chdr;
    if (confirmed_bank(&cbank, &chdr)) {
        (void)commit_bank(cbank, &chdr);    /* a failed write leaves the old choice */
    }

    uint32_t ga = 0U, gb = 0U;
    bool va = bank_marker_gen(NP_BANK_A, &ga);
    bool vb = bank_marker_gen(NP_BANK_B, &gb);
    return np_bank_commit_choose(va, ga, vb, gb, np_boot_selector_get_bank());
}

/* Act on a pending confirmation for `bank`, whose header `hdr` the caller has
 * authenticated. See the edge cases above. */
static np_status_t settle(np_bank_t bank, const np_image_header_t *hdr)
{
    np_ota_state_t record;
    if (np_ota_read_confirmation(&record) != NP_OK) {
        return NP_OK;                           /* nothing confirmed          */
    }

    uint8_t diff = (uint8_t)(record.target_bank ^ (uint8_t)bank);
    for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
        diff |= (uint8_t)(record.staged_sha256[i] ^ hdr->image_sha256[i]);
    }
    if (diff != 0U) {
        (void)np_ota_erase_state();             /* stale: speaks for another image */
        return NP_OK;
    }

    /* The bank commit (REQ-SW02-24) needs no key and does not wait on the
     * floor store: the bank that boots after a cable pull is the confirmed
     * one whether or not the raise succeeds. */
    np_status_t cret = commit_bank(bank, hdr);
    np_status_t ret  = np_rollback_commit(hdr->version);  /* never lowers */
    if (ret == NP_OK && cret == NP_OK) {
        (void)np_ota_erase_state();             /* a failed erase repeats no-op writes */
    }
    return (ret != NP_OK) ? ret : cret;         /* error: record kept, retried */
}

np_status_t np_ota_boot_handover(np_bank_t bank, const np_image_header_t *authenticated_hdr)
{
    np_status_t ret = NP_ERR_INVALID_ARG;
    if (authenticated_hdr != NULL) {
        ret = settle(bank, authenticated_hdr);
    }

    uint32_t floor = 0U;
    if (np_rollback_store_read(&floor) == NP_OK) {
        np_boot_handoff_seal(np_boot_handoff_slot(), NP_BOOT_HANDOFF_FLOOR_READ, floor);
    } else {
        np_boot_handoff_seal(np_boot_handoff_slot(), NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 0U);
    }

    np_rollback_store_wipe();
    return ret;
}

np_status_t np_ota_bl_settle_confirmation(void)
{
    np_ota_state_t record;
    np_image_header_t hdr;
    if (np_ota_read_confirmation(&record) != NP_OK) {
        return NP_OK;
    }
    np_bank_t bank = (record.target_bank == (uint8_t)NP_BANK_B) ? NP_BANK_B : NP_BANK_A;
    np_status_t ret = read_bank_header(bank, &hdr);
    if (ret == NP_OK && hdr.magic != NP_IMAGE_MAGIC) ret = NP_ERR_BAD_MAGIC;
    if (ret == NP_OK) ret = np_signature_verify(&hdr, NULL);
    if (ret != NP_OK) {
        /* The bank recorded no longer holds a signed image: nothing to raise
         * to, and the record speaks for an image that is gone. */
        (void)np_ota_erase_state();
        return NP_OK;
    }
    return settle(bank, &hdr);
}

np_status_t np_ota_bl_verify_scratch(void)
{
    np_image_header_t hdr;
    np_status_t ret = np_ota_scratch_authenticate(&hdr);
    if (ret != NP_OK) return ret;
    /* Anti-rollback (REQ-SW02-15 (a)): the version is trusted only now that */
    /* the signature over it has verified, and the floor is the RPMB's.      */
    return np_rollback_admit(hdr.version);
}

/* ── Bootloader-side OTA verification (step 8) ──────────────────────────── */

np_status_t np_ota_handle_boot_verification(np_bank_t *boot_bank)
{
    np_bank_t  target_bank = np_boot_selector_get_bank();
    np_bank_t  stable_bank = np_boot_selector_other_bank(target_bank);
    uint8_t    attempts    = np_boot_selector_get_attempts();

    /* Check attempt counter before trying OTA bank */
    if (attempts >= NP_BOOT_MAX_ATTEMPTS) {
        /* Rollback: revert to the stable (non-OTA) bank */
        np_boot_selector_rollback(stable_bank);
        np_ota_erase_state();
        *boot_bank = stable_bank;
        return NP_ERR_MAX_ATTEMPTS;
    }

    /* Increment attempt counter */
    np_boot_selector_inc_attempts();

    /* Attempt to verify the OTA target bank */
    np_image_header_t hdr;
    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) {
        np_boot_selector_rollback(stable_bank);
        return ret;
    }

    ret = read_bank_header(target_bank, &hdr);
    if (ret != NP_OK) {
        np_boot_selector_rollback(stable_bank);
        np_ota_erase_state();
        *boot_bank = stable_bank;
        return ret;
    }

    if (hdr.magic != NP_IMAGE_MAGIC) {
        np_boot_selector_rollback(stable_bank);
        np_ota_erase_state();
        *boot_bank = stable_bank;
        return NP_ERR_BAD_MAGIC;
    }

    /* Cross-check header sha256 against the OTA state record */
    np_ota_state_t state;
    np_status_t state_ret = np_ota_read_state(&state);
    if (state_ret == NP_OK) {
        uint8_t hash_diff = 0U;
        for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
            hash_diff |= hdr.image_sha256[i] ^ state.staged_sha256[i];
        }
        if (hash_diff != 0U) {
            /* Hash mismatch: someone tampered with the bank between staging   */
            /* and this boot. Rollback unconditionally.                       */
            np_boot_selector_rollback(stable_bank);
            np_ota_erase_state();
            *boot_bank = stable_bank;
            return NP_ERR_BAD_IMAGE_HASH;
        }
    }
    /* If state is absent/corrupt, proceed with Ed25519 as the sole guard.   */
    /* (A confirmation record is not a staged-swap record and reads as      */
    /* absent here: a reset between the application's confirmation and its  */
    /* clearing OTA_PENDING retries the trial, and np_ota_boot_handover()   */
    /* then acts on the confirmation.)                                      */

    /* Verify Ed25519 signature of the OTA bank header */
    ret = np_signature_verify(&hdr, NULL);  /* signature-only path            */
    if (ret != NP_OK) {
        np_boot_selector_rollback(stable_bank);
        np_ota_erase_state();
        *boot_bank = stable_bank;
        return ret;
    }

    /* Anti-rollback (REQ-SW02-15, OI-PRIV-32): a staged bank below the floor */
    /* is not booted, whoever wrote it. Same handling as a bad signature.     */
    ret = np_rollback_admit(hdr.version);
    if (ret != NP_OK) {
        np_boot_selector_rollback(stable_bank);
        np_ota_erase_state();
        *boot_bank = stable_bank;
        return ret;
    }

    /* OTA bank passes all checks: proceed to boot it */
    *boot_bank = target_bank;
    return NP_OK;
}

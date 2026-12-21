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
 *   np_ota_boot_run()                  every boot (np_main.c B-2 to B-5): the
 *                                      trial, or the normal boot, which reads
 *                                      the floor and tries a bank at or above
 *                                      it first (REQ-SW02-15 (g))
 *   np_ota_boot_handover()             every boot, after the image to run is
 *                                      re-authenticated and before the jump:
 *                                      raises the floor from the application's
 *                                      confirmation, hands the floor and the
 *                                      image's status over, wipes the RPMB key
 *                                      state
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
 *     bank recorded, so nothing is raised. The record is KEPT while the bank it
 *     names still holds the signed image it names at or above the floor, so a
 *     later boot of that bank (or the next bank selection) acts on it; it is
 *     erased only when it can never be committed (OI-NVRAM-32 review, P3).
 *   A raise that fails (store error). The image still boots: it was admitted
 *     when installed, and refusing to boot on a store error would strand every
 *     unit whose store is unbuilt. The floor is unchanged, never lowered, and
 *     nothing is admitted that was not admitted before. The record is kept, so
 *     the next boot tries again, and np_ota_stage_swap() refuses to stage over
 *     it in the meantime.
 *   A confirmed record left behind after the bank changes. A record whose bank
 *     no longer holds a signed image, or holds another image, or one below the
 *     floor, can never be committed: it is erased and raises nothing. A record
 *     that does not parse (a torn write) is not a confirmation: nothing is
 *     raised, and it is left for the staging path to overwrite.
 *
 * ── Which bank boots (OI-NVRAM-32, REQ-SW02-24) ─────────────────────────────
 *
 * np_ota_boot_select_bank() picks the bank for a boot with no trial pending
 * from the commit markers in the banks (np_bank_commit.h, two copies each),
 * not from SNVS_LPGPR0, which a power removal resets to bank A. A confirmation
 * commits its bank only once that bank's signed image is the recorded one and
 * at or above the floor, at selection (before anything is chosen) and at the
 * hand-over. The order is the marker, then the raise, then the record's
 * erasure, so a cut or failure at any step leaves the floor no higher than the
 * version of the bank a cold boot then runs. With no valid marker the higher
 * signed version boots, passing over a pending unconfirmed candidate.
 *
 * ── The floor on the normal boot (REQ-SW02-15 (g), (h)) ─────────────────────
 *
 * The principal, 2026-12-20, option C of docs/human-input/oi-priv-32-normal-
 * boot-floor.md: prefer, then report. np_ota_boot_run() reads the floor once
 * before it chooses. A bank whose signed version is below the floor is tried
 * after the other bank whenever the other bank's header is signed with a
 * version at or above it; that covers the bank selection and the B-5
 * fallback, which are the same two tries in this order. If no bank at or
 * above the floor boots, the bank that verifies still boots (the unit is never
 * left without firmware for want of a current image), and the hand-over says
 * NP_BOOT_IMAGE_BELOW_FLOOR, so the application reports the fault and refuses
 * stimulation sessions (NP-FW-HUB-001 REQ-FWHUB-140). A floor that cannot be
 * read changes nothing about the choice (option A: the selection's order) and
 * hands over NP_BOOT_IMAGE_FLOOR_UNKNOWN, which is not "below the floor".
 *
 * The trial's rollback (attempts run out, or the candidate fails a check)
 * boots the stable bank whatever its version, as before. The candidate it
 * abandons is not "a bank that boots": its trial is the evidence that it did
 * not, and booting it with no trial left would be the crash loop the trial
 * exists to end. If the stable bank is below the floor, that is reported like
 * any other below-floor boot. (A rejected candidate is below the floor or does
 * not verify, so the preference rule has nothing to prefer there anyway.)
 *
 * The status describes the header load_and_jump() re-authenticated, against
 * the highest floor any read in this boot returned (the floor never falls, so
 * each successful read is a lower bound on it). It is decided once, here, and
 * the application never recomputes it.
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

static bool sha_equal(const uint8_t a[NP_SHA256_SIZE], const uint8_t b[NP_SHA256_SIZE])
{
    uint8_t diff = 0U;
    for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0U;
}

/* `bank`'s header, if it carries the image magic and its Ed25519 signature
 * verifies (header only; the image bytes are hashed where they will run,
 * load_and_jump). */
static bool bank_header_signed(np_bank_t bank, np_image_header_t *hdr)
{
    return read_bank_header(bank, hdr) == NP_OK && hdr->magic == NP_IMAGE_MAGIC &&
           np_signature_verify(hdr, NULL) == NP_OK;
}

/* One copy of `bank`'s marker: true, with *gen set, if the record is intact and
 * names the image whose header carries `sha`. */
static bool read_marker_copy(np_bank_t bank, uint32_t copy, const uint8_t sha[NP_SHA256_SIZE],
                             uint32_t *gen)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_bank_marker_t m;
    if (np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK ||
        np_emmc_read(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), copy), sector_buf, 1U) != NP_OK) {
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
    if (!sha_equal(m.image_sha256, sha)) return false;   /* names an image that is not there */
    *gen = m.generation;
    return true;
}

/* `bank`'s marker for the image `sha`: the higher generation of its valid
 * copies. *both says both copies are valid at that generation (nothing to
 * repair). */
static bool read_marker(np_bank_t bank, const uint8_t sha[NP_SHA256_SIZE], uint32_t *gen, bool *both)
{
    uint32_t g0 = 0U, g1 = 0U;
    bool v0 = read_marker_copy(bank, 0U, sha, &g0);
    bool v1 = read_marker_copy(bank, 1U, sha, &g1);
    if (!v0 && !v1) return false;
    *gen  = (v0 && (!v1 || g0 >= g1)) ? g0 : g1;
    *both = v0 && v1 && g0 == g1;
    return true;
}

static bool bank_marker_gen(np_bank_t bank, uint32_t *gen)
{
    np_image_header_t hdr;
    bool both = false;
    return read_bank_header(bank, &hdr) == NP_OK && hdr.magic == NP_IMAGE_MAGIC &&
           read_marker(bank, hdr.image_sha256, gen, &both);
}

/* Write both copies, copy 0 then copy 1. A cut during either leaves the other
 * as it was, so a marker that was valid stays valid until its replacement is. */
static np_status_t write_marker(np_bank_t bank, const uint8_t sha[NP_SHA256_SIZE], uint32_t gen)
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_bank_marker_t m;
    memset(&m, 0, sizeof(m));
    m.magic      = NP_BANK_COMMIT_MAGIC;
    m.format     = (uint16_t)NP_BANK_COMMIT_FORMAT;
    m.generation = gen;
    memcpy(m.image_sha256, sha, NP_SHA256_SIZE);
    m.crc32      = np_crc32((const uint8_t *)&m, NP_BANK_COMMIT_CRC_LEN);
    memset(sector_buf, 0, sizeof(sector_buf));
    memcpy(sector_buf, &m, sizeof(m));

    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    for (uint32_t copy = 0U; ret == NP_OK && copy < NP_BANK_COMMIT_COPIES; copy++) {
        ret = np_emmc_write_verify(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), copy), sector_buf, 1U);
    }
    return ret;
}

/* Mark `bank` (header `hdr`, already authenticated and admitted) as the last
 * confirmed bank: a marker one generation above every valid marker. Nothing is
 * written if both its copies already hold the highest generation, so a
 * confirmation acted on at every boot costs no write after the first; a
 * damaged copy of the highest marker is rewritten. */
static np_status_t commit_bank(np_bank_t bank, const np_image_header_t *hdr)
{
    uint32_t own = 0U, other = 0U;
    bool both = false;
    bool own_ok   = read_marker(bank, hdr->image_sha256, &own, &both);
    bool other_ok = bank_marker_gen(np_boot_selector_other_bank(bank), &other);

    if (own_ok && (!other_ok || own > other)) {
        return both ? NP_OK : write_marker(bank, hdr->image_sha256, own);
    }
    uint32_t top = other_ok ? other : 0U;
    if (own_ok && own > top) top = own;
    if (top == UINT32_MAX) {
        return NP_ERR_GENERIC;              /* 2^32 confirmations: not reachable */
    }
    return write_marker(bank, hdr->image_sha256, top + 1U);
}

/* What a pending confirmation record is worth (REQ-SW02-24 (a)):
 *   NONE         no record (or a torn one, which is not a confirmation)
 *   STALE        it can never be committed: the bank it names holds no signed
 *                image, or another image, or one below the rollback floor
 *   UNDECIDED    the eMMC or the floor store could not be read: keep it
 *   COMMITTABLE  the bank holds the signed image it names, at or above the floor */
typedef enum { CONF_NONE, CONF_STALE, CONF_UNDECIDED, CONF_COMMITTABLE } conf_t;

static conf_t classify_confirmation(np_bank_t *bank, np_image_header_t *hdr)
{
    np_ota_state_t record;
    if (np_ota_read_confirmation(&record) != NP_OK) {
        return CONF_NONE;
    }
    if (record.target_bank > (uint8_t)NP_BANK_B) return CONF_STALE;
    *bank = (record.target_bank == (uint8_t)NP_BANK_B) ? NP_BANK_B : NP_BANK_A;
    if (read_bank_header(*bank, hdr) != NP_OK) return CONF_UNDECIDED;
    if (hdr->magic != NP_IMAGE_MAGIC || np_signature_verify(hdr, NULL) != NP_OK ||
        !sha_equal(record.staged_sha256, hdr->image_sha256)) {
        return CONF_STALE;
    }
    np_status_t a = np_rollback_admit(hdr->version);
    if (a == NP_ERR_ROLLBACK) return CONF_STALE;      /* below the floor: never committed */
    return (a == NP_OK) ? CONF_COMMITTABLE : CONF_UNDECIDED;
}

/* The order that keeps "the floor never exceeds the bank a cold boot runs":
 * the marker durable first, then the raise, then the record erased. A cut or
 * a failure at any step leaves the record, and the next boot repeats the
 * steps; each is a no-op once done. */
static np_status_t commit_raise_erase(np_bank_t bank, const np_image_header_t *hdr)
{
    np_status_t ret = commit_bank(bank, hdr);
    if (ret != NP_OK) return ret;                     /* no raise without the marker */
    ret = np_rollback_commit(hdr->version);           /* never lowers */
    if (ret != NP_OK) return ret;
    (void)np_ota_erase_state();                       /* a failed erase repeats no-ops */
    return NP_OK;
}

/* No valid marker on either bank (a unit that has never confirmed an update,
 * or markers both damaged): the bank with the higher signed version, bank A on
 * a tie, never one with a lower version than the other; a bank that is a
 * pending, unconfirmed candidate (the staged-swap record names it and its
 * image) is passed over while the other bank holds a signed image. */
static np_bank_t choose_without_markers(void)
{
    np_image_header_t ha, hb;
    bool sa = bank_header_signed(NP_BANK_A, &ha);
    bool sb = bank_header_signed(NP_BANK_B, &hb);
    if (sa && sb) {
        np_ota_state_t staged;
        if (np_ota_read_state(&staged) == NP_OK) {
            if (staged.target_bank == (uint8_t)NP_BANK_B && sha_equal(staged.staged_sha256, hb.image_sha256)) {
                return NP_BANK_A;
            }
            if (staged.target_bank == (uint8_t)NP_BANK_A && sha_equal(staged.staged_sha256, ha.image_sha256)) {
                return NP_BANK_B;
            }
        }
        return (hb.version > ha.version) ? NP_BANK_B : NP_BANK_A;
    }
    if (sb) return NP_BANK_B;
    if (sa) return NP_BANK_A;
    return np_boot_selector_get_bank();               /* neither: the boot goes to DFU */
}

np_bank_t np_ota_boot_select_bank(void)
{
    /* A confirmation not yet acted on is committed first, so a cable pull
     * between np_ota_confirm_boot() and this boot does not lose it. Only the
     * marker is written here; the floor rises at the hand-over of that bank. */
    np_bank_t cbank = NP_BANK_A;
    np_image_header_t chdr;
    switch (classify_confirmation(&cbank, &chdr)) {
    case CONF_COMMITTABLE: (void)commit_bank(cbank, &chdr); break;  /* kept: retried */
    case CONF_STALE:       (void)np_ota_erase_state();      break;
    default:                                                break;
    }

    uint32_t ga = 0U, gb = 0U;
    bool va = bank_marker_gen(NP_BANK_A, &ga);
    bool vb = bank_marker_gen(NP_BANK_B, &gb);
    if (!va && !vb) {
        return choose_without_markers();
    }
    return np_bank_commit_choose(va, ga, vb, gb, np_boot_selector_get_bank());
}

/* Act on a pending confirmation at the hand-over of `bank`, whose header `hdr`
 * load_and_jump() has re-authenticated. See the edge cases above. The floor
 * rises only for the bank being handed over, so it never exceeds the version
 * of the image running. */
static np_status_t settle(np_bank_t bank, const np_image_header_t *hdr)
{
    np_bank_t cbank = bank;
    np_image_header_t chdr;
    switch (classify_confirmation(&cbank, &chdr)) {
    case CONF_NONE:
        return NP_OK;
    case CONF_STALE:
        (void)np_ota_erase_state();             /* can never be committed */
        return NP_OK;
    case CONF_UNDECIDED:
        return NP_ERR_ROLLBACK_STORE;           /* kept for the next boot */
    case CONF_COMMITTABLE:
    default:
        break;
    }
    if (cbank != bank || !sha_equal(chdr.image_sha256, hdr->image_sha256)) {
        /* It names the other bank, which still holds the signed image it
         * names (a fallback, or a marker write that failed at selection):
         * kept, so the next boot can commit it. Nothing is raised. */
        return NP_OK;
    }
    return commit_raise_erase(bank, hdr);
}

/* The floor np_ota_boot_run() read before it chose, for the hand-over of the
 * same boot; cleared by the hand-over, so no later boot inherits it. */
static bool     s_boot_floor_known;
static uint32_t s_boot_floor;

np_status_t np_ota_boot_handover(np_bank_t bank, const np_image_header_t *authenticated_hdr)
{
    np_status_t ret = NP_ERR_INVALID_ARG;
    if (authenticated_hdr != NULL) {
        ret = settle(bank, authenticated_hdr);
    }

    /* The highest floor read this boot: this read (after any raise), or the
     * one np_ota_boot_run() made before it chose. */
    uint32_t floor = 0U;
    bool known = (np_rollback_store_read(&floor) == NP_OK);
    if (s_boot_floor_known && (!known || s_boot_floor > floor)) {
        floor = s_boot_floor;
        known = true;
    }
    s_boot_floor_known = false;
    s_boot_floor = 0U;

    if (known) {
        uint32_t image = (authenticated_hdr != NULL && np_rollback_version_ok(authenticated_hdr->version, floor))
                       ? NP_BOOT_IMAGE_AT_OR_ABOVE : NP_BOOT_IMAGE_BELOW_FLOOR;
        np_boot_handoff_seal(np_boot_handoff_slot(), NP_BOOT_HANDOFF_FLOOR_READ, floor, image);
    } else {
        np_boot_handoff_seal(np_boot_handoff_slot(), NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 0U,
                             NP_BOOT_IMAGE_FLOOR_UNKNOWN);
    }

    np_rollback_store_wipe();
    return ret;
}

/* `bank`'s header is signed and its version is at or above `floor`. */
static bool bank_at_or_above(np_bank_t bank, uint32_t floor)
{
    np_image_header_t hdr;
    return bank_header_signed(bank, &hdr) && np_rollback_version_ok(hdr.version, floor);
}

void np_ota_boot_normal_order(np_bank_t order[2])
{
    /* Read first, so the floor that orders the banks is the one the hand-over
     * reports at least; the key state is wiped at once (the hand-over and the
     * selection read the store again, each deriving the key afresh). */
    uint32_t floor = 0U;
    s_boot_floor_known = (np_rollback_store_read(&floor) == NP_OK);
    s_boot_floor = s_boot_floor_known ? floor : 0U;
    np_rollback_store_wipe();

    np_bank_t chosen = np_ota_boot_select_bank();
    np_bank_t other  = np_boot_selector_other_bank(chosen);
    order[0] = chosen;
    order[1] = other;
    if (s_boot_floor_known && !bank_at_or_above(chosen, s_boot_floor) && bank_at_or_above(other, s_boot_floor)) {
        order[0] = other;                    /* set the bank below the floor aside */
        order[1] = chosen;                   /* tried only if `other` does not boot */
    }
}

void np_ota_boot_run(np_boot_try_fn try_bank)
{
    s_boot_floor_known = false;
    s_boot_floor = 0U;
    if (try_bank == NULL) {
        return;
    }

    if (np_boot_selector_ota_pending()) {
        /* B-3: the trial. A candidate below the floor never passes it
         * (REQ-SW02-15 (a)); its rollback boots the stable bank (see above). */
        np_bank_t bank = NP_BANK_A;
        np_status_t ret = np_ota_handle_boot_verification(&bank);
        if (ret != NP_OK && ret != NP_ERR_MAX_ATTEMPTS) {
            bank = np_boot_selector_get_bank();   /* rolled back: the stable bank */
        }
        (void)try_bank(bank);                     /* on the device, returns only if it did not boot */
        return;                                   /* B-6: DFU */
    }

    /* B-2 to B-5: the normal boot, at most two tries. */
    np_bank_t order[2];
    np_ota_boot_normal_order(order);
    for (uint32_t i = 0U; i < 2U; i++) {
        if (try_bank(order[i]) == NP_OK) {        /* on the device, a jump: never returns */
            return;
        }
    }
    s_boot_floor_known = false;                   /* B-6: DFU; nothing was handed over */
    s_boot_floor = 0U;
}

np_status_t np_ota_bl_settle_confirmation(void)
{
    np_bank_t bank = NP_BANK_A;
    np_image_header_t hdr;
    switch (classify_confirmation(&bank, &hdr)) {
    case CONF_NONE:        return NP_OK;
    case CONF_STALE:       (void)np_ota_erase_state(); return NP_OK;
    case CONF_UNDECIDED:   return NP_ERR_ROLLBACK_STORE;
    case CONF_COMMITTABLE:
    default:               return commit_raise_erase(bank, &hdr);
    }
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

/* Abandon the trial: the selector goes back to the stable bank and the
 * staged-swap record is erased. The stable bank is also committed (if it holds
 * a signed image at or above the floor), so a unit that has never confirmed an
 * update does not choose the abandoned candidate by its higher version after
 * a cable pull (np_bank_commit.h; the candidate would boot with no trial and
 * no way back). REQ-SW02-24 (c). */
static void abandon_trial(np_bank_t stable_bank)
{
    np_image_header_t hdr;
    np_boot_selector_rollback(stable_bank);
    (void)np_ota_erase_state();
    if (bank_header_signed(stable_bank, &hdr) && np_rollback_admit(hdr.version) == NP_OK) {
        (void)commit_bank(stable_bank, &hdr);
    }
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
        abandon_trial(stable_bank);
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
        abandon_trial(stable_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    if (hdr.magic != NP_IMAGE_MAGIC) {
        abandon_trial(stable_bank);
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
            abandon_trial(stable_bank);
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
        abandon_trial(stable_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    /* Anti-rollback (REQ-SW02-15, OI-PRIV-32): a staged bank below the floor */
    /* is not booted, whoever wrote it. Same handling as a bad signature.     */
    ret = np_rollback_admit(hdr.version);
    if (ret != NP_OK) {
        abandon_trial(stable_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    /* OTA bank passes all checks: proceed to boot it */
    *boot_bank = target_bank;
    return NP_OK;
}

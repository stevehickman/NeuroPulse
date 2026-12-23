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
 * not from the warm-reset store, which a power removal clears. A confirmation
 * commits its bank only once that bank's signed image is the recorded one and
 * at or above the floor, at selection (before anything is chosen) and at the
 * hand-over. The order is the marker, then the raise, then the record's
 * erasure, so a cut or failure at any step leaves the floor no higher than the
 * version of the bank a cold boot then runs. With no valid marker the higher
 * signed version boots, passing over a pending unconfirmed candidate.
 *
 * ── The floor at the normal boot: option C (REQ-SW02-24 (f)) ────────────────
 *
 * The principal, 2026-12-20 (docs/human-input/oi-priv-32-normal-boot-floor.md
 * §6): the normal boot prefers a bank at or above the floor and reports a boot
 * below it; it does not refuse one. prefer_at_or_above_floor() sets aside the
 * markers' choice when its signed version is below the floor and the other
 * bank's is at or above it (a lost or forged marker, while the newer bank is
 * intact). When no bank at or above the floor boots (it fails to verify or
 * load), the best bank that verifies still boots, and np_ota_boot_handover()
 * seals NP_BOOT_HANDOFF_FLOOR_READ_BELOW, on which the application reports the
 * fault and refuses stimulation sessions (Q2.2 (b); not built application-side).
 * An unreadable floor changes nothing (Q2.1 (a)). The other bank is never
 * preferred while it is a candidate still waiting on its trial (the staged-swap
 * record names it), as choose_without_markers() also holds. Option D (the
 * confirmed image's hash in the RPMB floor record, REQ-SW02-24 (i)) comes
 * first when the record can be read: see recorded_image() below.
 *
 * ── Key material (REQ-SW02-15 (f)) ──────────────────────────────────────────
 *
 * np_ota_boot_handover() ends with np_rollback_store_wipe(), which zeroes the
 * store's key buffer and the RPMB transport buffers, so the application finds
 * no RPMB key in the bootloader's RAM. np_main.c also zeroes the bootloader's
 * dead stack before the jump (the MAC's working state lives there). Closing the
 * hardware path to the key is np_rpmb_key_seal()'s, after that wipe.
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
    /* np_ota.c accepts a record only in the bank it names (OI-NVRAM-33). */
    *bank = (record.target_bank == (uint8_t)NP_BANK_B) ? NP_BANK_B : NP_BANK_A;
    if (read_bank_header(*bank, hdr) != NP_OK) return CONF_UNDECIDED;
    if (hdr->magic != NP_IMAGE_MAGIC || np_signature_verify(hdr, NULL) != NP_OK ||
        !sha_equal(record.staged_sha256, hdr->image_sha256)) {
        return CONF_STALE;
    }
    uint32_t floor = 0U;
    bool     has_image = false;
    uint8_t  image[NP_SHA256_SIZE];
    if (np_rollback_store_read_image(&floor, &has_image, image) != NP_OK) {
        return CONF_UNDECIDED;
    }
    if (!np_rollback_version_ok(hdr->version, floor)) {
        return CONF_STALE;                            /* below the floor: never committed */
    }
    /* (i): at the floor's own version, another image than the recorded one is
     * a second signed build of one version, which the release process does not
     * make; the recorded build stays, and the record is discarded rather than
     * kept pending (a forged one would otherwise block staging). */
    if (has_image && hdr->version == floor && !sha_equal(hdr->image_sha256, image)) {
        return CONF_STALE;
    }
    return CONF_COMMITTABLE;
}

/* The order that keeps "the floor never exceeds the bank a cold boot runs":
 * the marker durable first, then the raise, then the record erased. A cut or
 * a failure at any step leaves the record, and the next boot repeats the
 * steps; each is a no-op once done. */
static np_status_t commit_raise_erase(np_bank_t bank, const np_image_header_t *hdr)
{
    np_status_t ret = commit_bank(bank, hdr);
    if (ret != NP_OK) return ret;                     /* no raise without the marker */
    ret = np_rollback_commit_image(hdr->version, hdr->image_sha256);  /* never lowers; (i) */
    if (ret != NP_OK) return ret;
    (void)np_ota_erase_state(bank);                   /* a failed erase repeats no-ops */
    return NP_OK;
}

/* No valid marker on either bank (a unit that has never confirmed an update,
 * or markers both damaged): the bank with the higher signed version, bank A on
 * a tie, never one with a lower version than the other; a bank that is a
 * pending, unconfirmed candidate (the staged-swap record names it and its
 * image) is passed over while the other bank holds a signed image. */
/* ── The trial-failed record (REQ-SW02-24 (h); np_bank_commit.h) ──────────── */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t format;
    uint16_t reserved;
    uint8_t  image_sha256[NP_SHA256_SIZE];
    uint32_t crc32;                         /* over the first 40 bytes */
} np_bank_trial_failed_t;

typedef char _np_bank_trial_failed_size_check[
    (sizeof(np_bank_trial_failed_t) == NP_BANK_TRIAL_FAILED_CRC_LEN + 4U) ? 1 : -1];

static bool trial_failed_copy(np_bank_t bank, uint32_t copy, const uint8_t sha[NP_SHA256_SIZE])
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_bank_trial_failed_t r;
    if (np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK ||
        np_emmc_read(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(bank), copy), sector_buf, 1U) != NP_OK) {
        return false;
    }
    memcpy(&r, sector_buf, sizeof(r));
    if (r.magic != NP_BANK_TRIAL_FAILED_MAGIC || r.format != NP_BANK_TRIAL_FAILED_FORMAT || r.reserved != 0U ||
        np_crc32((const uint8_t *)&r, NP_BANK_TRIAL_FAILED_CRC_LEN) != r.crc32) {
        return false;
    }
    for (uint32_t i = sizeof(r); i < NP_EMMC_SECTOR_SIZE; i++) {
        if (sector_buf[i] != 0U) return false;
    }
    return sha_equal(r.image_sha256, sha);   /* only for the image still in the bank */
}

/* The image whose header is `hdr` failed its trial: either copy holds. */
static bool trial_failed(np_bank_t bank, const np_image_header_t *hdr)
{
    return trial_failed_copy(bank, 0U, hdr->image_sha256) || trial_failed_copy(bank, 1U, hdr->image_sha256);
}

/* Both copies, copy 0 then copy 1, each read back. A cut before copy 0 is
 * whole leaves no valid copy, but the staged-swap record is still on the eMMC
 * (abandon_trial erases it only after this), so the candidate is still set
 * aside; a cut after leaves copy 0, which is enough. */
static np_status_t write_trial_failed(np_bank_t bank, const uint8_t sha[NP_SHA256_SIZE])
{
    static uint8_t sector_buf[NP_EMMC_SECTOR_SIZE];
    np_bank_trial_failed_t r;
    memset(&r, 0, sizeof(r));
    r.magic  = NP_BANK_TRIAL_FAILED_MAGIC;
    r.format = (uint16_t)NP_BANK_TRIAL_FAILED_FORMAT;
    memcpy(r.image_sha256, sha, NP_SHA256_SIZE);
    r.crc32  = np_crc32((const uint8_t *)&r, NP_BANK_TRIAL_FAILED_CRC_LEN);
    memset(sector_buf, 0, sizeof(sector_buf));
    memcpy(sector_buf, &r, sizeof(r));

    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    for (uint32_t copy = 0U; ret == NP_OK && copy < NP_BANK_TRIAL_FAILED_COPIES; copy++) {
        ret = np_emmc_write_verify(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(bank), copy), sector_buf, 1U);
    }
    return ret;
}

/* A bank the normal boot does not prefer: a candidate still waiting on its
 * trial (the staged-swap record names its image), or one whose trial failed
 * (REQ-SW02-24 (c), (h)). It still boots when no other bank verifies. */
static bool set_aside(np_bank_t bank, const np_image_header_t *hdr)
{
    np_ota_state_t staged;
    if (np_ota_read_state(bank, &staged) == NP_OK &&
        sha_equal(staged.staged_sha256, hdr->image_sha256)) {
        return true;
    }
    return trial_failed(bank, hdr);
}

static np_bank_t choose_without_markers(void)
{
    np_image_header_t ha, hb;
    bool sa = bank_header_signed(NP_BANK_A, &ha);
    bool sb = bank_header_signed(NP_BANK_B, &hb);
    if (sa && sb) {
        bool xa = set_aside(NP_BANK_A, &ha);
        bool xb = set_aside(NP_BANK_B, &hb);
        if (xb && !xa) return NP_BANK_A;
        if (xa && !xb) return NP_BANK_B;
        return (hb.version > ha.version) ? NP_BANK_B : NP_BANK_A;
    }
    if (sb) return NP_BANK_B;
    if (sa) return NP_BANK_A;
    return np_boot_selector_get_bank();               /* neither: the boot goes to DFU */
}

/* Option C (REQ-SW02-24 (f); docs/human-input/oi-priv-32-normal-boot-
 * floor.md, the principal, 2026-12-20). The markers choose `chosen`. If its
 * signed version is below the floor and the other bank's header is signed at
 * or above it, the other bank is tried first; np_main.c's B-5 still falls back
 * to `chosen` if the other bank fails to load, and the hand-over then reports
 * the boot below the floor. A floor that cannot be read changes nothing
 * (Q2.1 (a)): the device build, whose RPMB key source refuses until the board
 * declares the eMMC's connection (OI-FWHUB-62), boots as before. The other bank is never preferred while the staged-swap record names
 * it (a candidate whose trial has not run). Nothing is written here: a bank
 * set aside keeps its marker, so the preference is re-decided at every boot
 * from the floor and the headers. */
/* The floor read at selection, kept for this boot's hand-over: if the
 * hand-over's own read fails, the image it hands over is still compared with
 * a floor, so a boot below the floor is never reported "floor unknown" just
 * because the second read failed (REQ-SW02-24 (f)). Cleared at the hand-over. */
static bool     s_sel_floor_known;
static uint32_t s_sel_floor;

/* Option D (REQ-SW02-24 (i); the principal, 2026-12-20, brief §6).  The RPMB
 * record names the last confirmed image, and only the bootloader can write it,
 * so a forged commit marker cannot outvote it: the bank holding that image,
 * signed and not marked trial-failed, is booted.  Nothing is decided here
 * when no bank holds it (it failed, or was overwritten), when the record
 * names no image (the factory's format), or when a confirmation is pending,
 * which the record has not caught up with yet (a cut between the marker and
 * the RPMB write): option C then decides, as before. */
static bool recorded_image(np_bank_t bank, const np_image_header_t *hdr, bool hdr_ok, uint32_t floor,
                           bool has_image, const uint8_t image[NP_SHA256_SIZE])
{
    /* The record is written with a floor no higher than its image's version,
     * but the floor can be raised alone (np_rollback_store_raise()): a recorded
     * image below it is not preferred, and option C decides. */
    return hdr_ok && has_image && sha_equal(hdr->image_sha256, image) &&
           np_rollback_version_ok(hdr->version, floor) && !trial_failed(bank, hdr);
}

static np_bank_t prefer_at_or_above_floor(np_bank_t chosen, bool confirmation_pending)
{
    np_image_header_t hc, ho;
    np_bank_t other = np_boot_selector_other_bank(chosen);
    bool hc_ok = bank_header_signed(chosen, &hc);
    bool ho_ok = bank_header_signed(other, &ho);

    uint32_t floor = 0U;
    bool     has_image = false;
    uint8_t  image[NP_SHA256_SIZE];
    bool     floor_ok = (np_rollback_store_read_image(&floor, &has_image, image) == NP_OK);
    if (floor_ok) {
        s_sel_floor_known = true;
        s_sel_floor = floor;
        if (!confirmation_pending) {
            if (recorded_image(chosen, &hc, hc_ok, floor, has_image, image)) return chosen;
            if (recorded_image(other, &ho, ho_ok, floor, has_image, image)) return other;
        }
    }

    /* (h): an image whose trial failed is never preferred while the other
     * bank verifies and is not itself set aside (the principal, 2026-12-21). */
    if (hc_ok && trial_failed(chosen, &hc) && ho_ok && !set_aside(other, &ho)) {
        np_bank_t t = chosen; chosen = other; other = t;
        np_image_header_t th = hc; hc = ho; ho = th;
    }

    if (!floor_ok) {
        return chosen;   /* Q2.1 (a): an unreadable floor changes nothing */
    }
    if (hc_ok && np_rollback_version_ok(hc.version, floor)) {
        return chosen;
    }
    if (ho_ok && np_rollback_version_ok(ho.version, floor) && !set_aside(other, &ho)) {
        return other;
    }
    return chosen;   /* neither at or above the floor: the markers' choice */
}

np_bank_t np_ota_boot_select_bank(void)
{
    s_sel_floor_known = false;   /* this boot's selection reads its own floor */
    /* A confirmation not yet acted on is committed first, so a cable pull
     * between np_ota_confirm_boot() and this boot does not lose it. Only the
     * marker is written here; the floor rises at the hand-over of that bank. */
    np_bank_t cbank = NP_BANK_A;
    np_image_header_t chdr;
    bool pending = false;
    switch (classify_confirmation(&cbank, &chdr)) {
    case CONF_COMMITTABLE: (void)commit_bank(cbank, &chdr); pending = true; break;  /* kept: retried */
    case CONF_STALE:       (void)np_ota_erase_state(cbank); break;
    case CONF_UNDECIDED:   pending = true; break;   /* not judged: the record must not outvote it */
    default:                                                break;
    }

    uint32_t ga = 0U, gb = 0U;
    bool va = bank_marker_gen(NP_BANK_A, &ga);
    bool vb = bank_marker_gen(NP_BANK_B, &gb);
    np_bank_t chosen = (!va && !vb) ? choose_without_markers()
                                    : np_bank_commit_choose(va, ga, vb, gb, np_boot_selector_get_bank());
    return prefer_at_or_above_floor(chosen, pending);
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
        (void)np_ota_erase_state(cbank);        /* can never be committed */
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

np_status_t np_ota_boot_handover(np_bank_t bank, const np_image_header_t *authenticated_hdr)
{
    np_status_t ret = NP_ERR_INVALID_ARG;
    if (authenticated_hdr != NULL) {
        ret = settle(bank, authenticated_hdr);
    }

    /* Whether the image handed over is below the floor, on every path that */
    /* reaches here (the selected bank, B-5's fallback, a trial's rollback): */
    /* REQ-SW02-24 (f), Q2.2 (b). With no header to compare, "at" is not   */
    /* claimed: the status is "below".                                      */
    /* If the hand-over's own read fails, the floor read at selection this    */
    /* boot stands in for it (s_sel_floor), so a fallback below the floor is */
    /* not reported "unknown".                                               */
    /* (h): an image whose trial failed boots only as the last resort, and   */
    /* the hand-over says so.                                                */
    uint32_t flags = (authenticated_hdr != NULL && trial_failed(bank, authenticated_hdr))
                     ? NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED : 0U;
    uint32_t floor = 0U;
    bool floor_ok = (np_rollback_store_read(&floor) == NP_OK);
    if (!floor_ok && s_sel_floor_known) {
        floor = s_sel_floor;
        floor_ok = true;
    }
    if (floor_ok) {
        bool at_or_above = authenticated_hdr != NULL &&
                           np_rollback_version_ok(authenticated_hdr->version, floor);
        np_boot_handoff_seal_flags(np_boot_handoff_slot(),
                                   at_or_above ? NP_BOOT_HANDOFF_FLOOR_READ : NP_BOOT_HANDOFF_FLOOR_READ_BELOW,
                                   floor, flags);
    } else {
        np_boot_handoff_seal_flags(np_boot_handoff_slot(), NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 0U, flags);
    }
    s_sel_floor_known = false;
    s_sel_floor = 0U;

    np_rollback_store_wipe();
    return ret;
}

np_status_t np_ota_bl_settle_confirmation(void)
{
    np_bank_t bank = NP_BANK_A;
    np_image_header_t hdr;
    switch (classify_confirmation(&bank, &hdr)) {
    case CONF_NONE:        return NP_OK;
    case CONF_STALE:       (void)np_ota_erase_state(bank); return NP_OK;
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
/* The trial of `target_bank` is over and failed. In this order (REQ-SW02-24
 * (c), (h); the principal, 2026-12-21):
 *   T-1  the store: back to the stable bank for this power-up (warm-reset state);
 *   T-2  the trial-failed record for the candidate's image, both copies, if
 *        the candidate has an image header to bind it to;
 *   T-3  the stable bank's marker, if it is signed at or above the floor;
 *   T-4  the staged-swap record erased.
 * The staged record is erased last, so the candidate is named by the staged
 * record until a copy of the trial-failed record is durable: a cut at any step
 * leaves it set aside, never preferred untried (set_aside). */
static void abandon_trial(np_bank_t stable_bank, np_bank_t target_bank)
{
    np_image_header_t hdr, thdr;
    np_boot_selector_rollback(stable_bank);
    if (read_bank_header(target_bank, &thdr) == NP_OK && thdr.magic == NP_IMAGE_MAGIC) {
        (void)write_trial_failed(target_bank, thdr.image_sha256);
    }
    if (bank_header_signed(stable_bank, &hdr) && np_rollback_admit(hdr.version) == NP_OK) {
        (void)commit_bank(stable_bank, &hdr);
    }
    (void)np_ota_erase_state(target_bank);            /* the candidate's record (OI-NVRAM-33) */
}

/* ── Bootloader-side OTA verification (step 8) ──────────────────────────── */

np_status_t np_ota_handle_boot_verification(np_bank_t *boot_bank)
{
    s_sel_floor_known = false;   /* a trial boot makes no selection: no stand-in floor */
    np_bank_t  target_bank = np_boot_selector_get_bank();
    np_bank_t  stable_bank = np_boot_selector_other_bank(target_bank);
    uint8_t    attempts    = np_boot_selector_get_attempts();

    /* Check attempt counter before trying OTA bank */
    if (attempts >= NP_BOOT_MAX_ATTEMPTS) {
        /* Rollback: revert to the stable (non-OTA) bank */
        abandon_trial(stable_bank, target_bank);
        *boot_bank = stable_bank;
        return NP_ERR_MAX_ATTEMPTS;
    }

    /* Increment attempt counter */
    if (!np_boot_selector_inc_attempts()) {
        /* REQ-SW02-28 (e): an attempt the store did not count ends the trial.
         * Nothing is recorded against the candidate (it has not failed), and
         * the bank is the normal boot's, from the eMMC, which passes over a
         * staged candidate while the other bank holds a signed image; with none
         * there, its last resort is the candidate ((c), (h)), uncounted, rather
         * than a unit that boots nothing.  The rollback is a best effort on a
         * store that may refuse it too. */
        np_boot_selector_rollback(stable_bank);
        *boot_bank = np_ota_boot_select_bank();
        return NP_ERR_TRIAL_UNCOUNTED;
    }

    /* Attempt to verify the OTA target bank */
    np_image_header_t hdr;
    np_status_t ret = np_emmc_switch_partition(NP_EMMC_USER_AREA);
    if (ret != NP_OK) {
        np_boot_selector_rollback(stable_bank);
        return ret;
    }

    ret = read_bank_header(target_bank, &hdr);
    if (ret != NP_OK) {
        abandon_trial(stable_bank, target_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    if (hdr.magic != NP_IMAGE_MAGIC) {
        abandon_trial(stable_bank, target_bank);
        *boot_bank = stable_bank;
        return NP_ERR_BAD_MAGIC;
    }

    /* Cross-check header sha256 against the OTA state record */
    np_ota_state_t state;
    np_status_t state_ret = np_ota_read_state(target_bank, &state);
    if (state_ret == NP_OK) {
        uint8_t hash_diff = 0U;
        for (uint32_t i = 0U; i < NP_SHA256_SIZE; i++) {
            hash_diff |= hdr.image_sha256[i] ^ state.staged_sha256[i];
        }
        if (hash_diff != 0U) {
            /* Hash mismatch: someone tampered with the bank between staging   */
            /* and this boot. Rollback unconditionally.                       */
            abandon_trial(stable_bank, target_bank);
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
        abandon_trial(stable_bank, target_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    /* Anti-rollback (REQ-SW02-15, OI-PRIV-32): a staged bank below the floor */
    /* is not booted, whoever wrote it. Same handling as a bad signature.     */
    ret = np_rollback_admit(hdr.version);
    if (ret != NP_OK) {
        abandon_trial(stable_bank, target_bank);
        *boot_bank = stable_bank;
        return ret;
    }

    /* OTA bank passes all checks: proceed to boot it */
    *boot_bank = target_bank;
    return NP_OK;
}

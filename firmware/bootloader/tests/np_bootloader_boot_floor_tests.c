/*
 * NeurOne Bootloader — the rollback floor on the normal boot, host tests
 * OI-PRIV-32 (NP-PRIV-ANALYSIS-004); REQ-SW02-15 (g), (h) (NP-SW-001 §5.2.2)
 *
 * The principal, 2026-12-20, option C of docs/human-input/oi-priv-32-normal-
 * boot-floor.md ("prefer, then report"):
 *   - the normal boot reads the floor;
 *   - a bank below the floor is set aside whenever the other bank verifies and
 *     is at or above the floor;
 *   - if no such bank boots, the best bank that verifies still boots, and the
 *     hand-over says "below the floor";
 *   - a floor that cannot be read behaves as before the floor existed (option
 *     A) and hands over "floor unknown", which is not "below the floor";
 *   - the unit never refuses to boot for want of a floor or a current image.
 *
 * The REAL np_ota_boot.c (np_ota_boot_run, the order, the selection, the
 * hand-over), np_ota.c, np_rollback.c and np_signature.c, against:
 *   - a sparse in-memory eMMC (unwritten sectors read 0xFF);
 *   - an in-memory SNVS_LPGPR0;
 *   - an in-memory hand-over block, read back with the application's own
 *     readers (np_boot_handoff_image, np_boot_handoff_floor);
 *   - an in-memory floor store that can be unreadable, or fail from its n-th
 *     read on, and that logs every call so the key wipe can be checked;
 *   - try_bank(), np_main.c's try_boot_bank(): the header's signature, then
 *     the load, which can be made to fail per bank (a staged copy whose hash
 *     does not match), then the hand-over. It records each bank tried.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_types.h"
#include "np_bootloader_fake_emmc.h"
#include "np_config.h"
#include "np_emmc.h"
#include "np_boot_selector.h"
#include "np_bank_commit.h"
#include "np_ota.h"
#include "np_boot_handoff.h"
#include "np_rollback.h"
#include "np_rollback_store.h"
#include "np_signature.h"
#include "monocypher-ed25519.h"

static int g_fail;
static int g_checks;
#define CHECK(c, m) do { g_checks++; if (!(c)) { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)
#define SAY(m) printf("PASS: %s\n", m)

/* ── Sparse fake eMMC ─────────────────────────────────────────────────────── */
static struct { int used; uint32_t lba; uint8_t d[NP_EMMC_SECTOR_SIZE]; } g_disk[FAKE_SECTORS];

static int find_sector(uint32_t lba)
{
    for (uint32_t i = 0U; i < FAKE_SECTORS; i++) {
        if (g_disk[i].used && g_disk[i].lba == lba) return (int)i;
    }
    return -1;
}

static int alloc_sector(uint32_t lba)
{
    int i = find_sector(lba);
    if (i >= 0) return i;
    for (uint32_t k = 0U; k < FAKE_SECTORS; k++) {
        if (!g_disk[k].used) {
            g_disk[k].used = 1; g_disk[k].lba = lba;
            memset(g_disk[k].d, 0xFF, NP_EMMC_SECTOR_SIZE);
            return (int)k;
        }
    }
    return -1;
}

np_status_t np_emmc_init(void) { return NP_OK; }
np_status_t np_emmc_switch_partition(uint8_t part) { (void)part; return NP_OK; }

np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count)
{
    uint8_t *p = buf;
    for (uint32_t s = 0U; s < count; s++) {
        int i = find_sector(lba + s);
        if (i < 0) memset(p + s * NP_EMMC_SECTOR_SIZE, 0xFF, NP_EMMC_SECTOR_SIZE);
        else memcpy(p + s * NP_EMMC_SECTOR_SIZE, g_disk[i].d, NP_EMMC_SECTOR_SIZE);
    }
    return NP_OK;
}

np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    const uint8_t *p = buf;
    for (uint32_t s = 0U; s < count; s++) {
        int i = alloc_sector(lba + s);
        if (i < 0) return NP_ERR_EMMC_WRITE;
        memcpy(g_disk[i].d, p + s * NP_EMMC_SECTOR_SIZE, NP_EMMC_SECTOR_SIZE);
    }
    return NP_OK;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    return np_emmc_write(lba, buf, count);
}

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    for (uint32_t i = 0U; i < FAKE_SECTORS; i++) {
        if (g_disk[i].used && g_disk[i].lba >= lba && (g_disk[i].lba - lba) < count) g_disk[i].used = 0;
    }
    return NP_OK;
}

/* ── Fake SNVS_LPGPR0 ─────────────────────────────────────────────────────── */
static np_bank_t g_bank;
static uint8_t   g_attempts;
static int       g_ota_pending;

np_bank_t np_boot_selector_get_bank(void) { return g_bank; }
void      np_boot_selector_set_bank(np_bank_t b) { g_bank = b; }
np_bank_t np_boot_selector_other_bank(np_bank_t b) { return (b == NP_BANK_A) ? NP_BANK_B : NP_BANK_A; }
uint8_t   np_boot_selector_get_attempts(void) { return g_attempts; }
void      np_boot_selector_inc_attempts(void) { g_attempts++; }
void      np_boot_selector_clear_ota_pending(void) { g_ota_pending = 0; g_attempts = 0U; }
void      np_boot_selector_stage_ota(np_bank_t t) { g_bank = t; g_ota_pending = 1; g_attempts = 0U; }
void      np_boot_selector_confirm_boot(void) { g_ota_pending = 0; g_attempts = 0U; }
bool      np_boot_selector_ota_pending(void) { return g_ota_pending != 0; }
bool      np_boot_selector_dfu_forced(void) { return false; }
void      np_boot_selector_clear_dfu_forced(void) { }
void      np_boot_selector_rollback(np_bank_t stable) { g_bank = stable; g_ota_pending = 0; g_attempts = 0U; }

/* ── Fake hand-over block ─────────────────────────────────────────────────── */
static np_boot_handoff_t g_handoff;
np_boot_handoff_t *np_boot_handoff_slot(void) { return &g_handoff; }

/* ── Fake floor store ─────────────────────────────────────────────────────── */
/* g_readable 0: every read fails. g_fail_from_read n > 0: reads 1..n-1        */
/* succeed and every later one fails (the store failing part-way through a   */
/* boot). Every call is numbered, so "the last call was a wipe" is checkable. */
static uint32_t g_floor;
static int      g_readable;
static int      g_reads, g_fail_from_read;
static int      g_calls, g_last_wipe_call, g_last_use_call;

np_status_t np_rollback_store_read(uint32_t *floor)
{
    g_reads++; g_last_use_call = ++g_calls;
    if (!g_readable || (g_fail_from_read > 0 && g_reads >= g_fail_from_read)) return NP_ERR_ROLLBACK_STORE;
    *floor = g_floor;
    return NP_OK;
}

np_status_t np_rollback_store_raise(uint32_t floor)
{
    g_last_use_call = ++g_calls;
    if (!g_readable) return NP_ERR_ROLLBACK_STORE;
    if (floor > g_floor) g_floor = floor;
    return NP_OK;
}

void np_rollback_store_wipe(void) { g_last_wipe_call = ++g_calls; }

/* ── Signed test images: each version has its own bytes ──────────────────── */
#define FLOOR_IMG_LEN 600U
static uint8_t g_sk[64];

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8U); p[2] = (uint8_t)(v >> 16U); p[3] = (uint8_t)(v >> 24U);
}

static void image_bytes(uint32_t version, uint8_t img[FLOOR_IMG_LEN])
{
    for (uint32_t i = 0U; i < FLOOR_IMG_LEN; i++) img[i] = (uint8_t)(i * 5U + 1U + version * 29U);
}

static void make_header(np_image_header_t *h, uint32_t version)
{
    uint8_t img[FLOOR_IMG_LEN], msg[40];
    image_bytes(version, img);
    memset(h, 0, sizeof(*h));
    h->magic = NP_IMAGE_MAGIC;
    h->version = version;
    h->image_size = FLOOR_IMG_LEN;
    h->header_crc32 = np_crc32((const uint8_t *)h, 12U);
    np_sha256(img, FLOOR_IMG_LEN, h->image_sha256);
    memcpy(msg, h->image_sha256, 32U);
    le32(&msg[32], version);
    le32(&msg[36], FLOOR_IMG_LEN);
    crypto_ed25519_sign(h->signature, g_sk, msg, sizeof(msg));
}

static void put_image(uint32_t lba, uint32_t version)
{
    np_image_header_t h;
    uint8_t img[FLOOR_IMG_LEN], sec[NP_EMMC_SECTOR_SIZE];
    make_header(&h, version);
    image_bytes(version, img);
    memset(sec, 0, sizeof(sec));
    memcpy(sec, &h, sizeof(h));
    np_emmc_write(lba, sec, 1U);
    for (uint32_t off = 0U, s = 1U; off < FLOOR_IMG_LEN; off += NP_EMMC_SECTOR_SIZE, s++) {
        uint32_t n = (FLOOR_IMG_LEN - off < NP_EMMC_SECTOR_SIZE) ? FLOOR_IMG_LEN - off : NP_EMMC_SECTOR_SIZE;
        memset(sec, 0, sizeof(sec));
        memcpy(sec, img + off, n);
        np_emmc_write(lba + s, sec, 1U);
    }
}

static void put_bank(np_bank_t bank, uint32_t version) { put_image(np_emmc_bank_lba(bank), version); }

static np_image_header_t bank_header(np_bank_t bank)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), sec, 1U);
    memcpy(&h, sec, sizeof(h));
    return h;
}

/* The header's signature no longer verifies (its SHA-256 is unchanged, so a */
/* marker naming it stays valid: the bank is chosen and then fails B-3).     */
static void unsign_bank(np_bank_t bank)
{
    int i = alloc_sector(np_emmc_bank_lba(bank));
    g_disk[i].d[offsetof(np_image_header_t, signature)] ^= 0x01U;
}

/* A commit marker (np_bank_commit.h), both copies, for the image in `bank`. */
static void put_marker(np_bank_t bank, uint32_t gen)
{
    np_image_header_t h = bank_header(bank);
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    memset(sec, 0, sizeof(sec));
    uint32_t magic = NP_BANK_COMMIT_MAGIC;
    uint16_t fmt = (uint16_t)NP_BANK_COMMIT_FORMAT;
    memcpy(sec, &magic, 4U);
    memcpy(sec + 4, &fmt, 2U);
    memcpy(sec + 8, &gen, 4U);
    memcpy(sec + 12, h.image_sha256, NP_SHA256_SIZE);
    uint32_t crc = np_crc32(sec, NP_BANK_COMMIT_CRC_LEN);
    memcpy(sec + 44, &crc, 4U);
    for (uint32_t c = 0U; c < NP_BANK_COMMIT_COPIES; c++) {
        np_emmc_write(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), c), sec, 1U);
    }
}

/* ── try_bank(): np_main.c's try_boot_bank() ──────────────────────────────── */
static int g_booted;                 /* bank jumped to, -1 none */
static int g_tried[4];
static int g_ntried;
static int g_load_fails[2];          /* per bank: the staged copy does not verify */

static np_status_t try_bank(np_bank_t bank)
{
    if (g_ntried < 4) g_tried[g_ntried++] = (int)bank;
    np_image_header_t h = bank_header(bank);                 /* verify_bank_header() */
    if (h.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;
    np_status_t ret = np_signature_verify(&h, NULL);
    if (ret != NP_OK) return ret;
    if (g_load_fails[bank]) return NP_ERR_BAD_IMAGE_HASH;    /* load_and_jump(): staged hash */
    (void)np_ota_boot_handover(bank, &h);                    /* ... hand over */
    np_boot_selector_set_bank(bank);
    g_booted = (int)bank;                                    /* ... and jump */
    return NP_OK;
}

/* ── The world ────────────────────────────────────────────────────────────── */
static void reset_world(void)
{
    memset(g_disk, 0, sizeof(g_disk));
    memset(&g_handoff, 0, sizeof(g_handoff));
    g_bank = NP_BANK_A; g_attempts = 0U; g_ota_pending = 0;
    g_floor = 0U; g_readable = 1; g_reads = 0; g_fail_from_read = 0;
    g_calls = 0; g_last_wipe_call = 0; g_last_use_call = 0;
    g_load_fails[0] = g_load_fails[1] = 0;
}

/* Floors: FLOOR_UNREADABLE stands for a store whose every read fails. */
#define FLOOR_UNREADABLE 0xFFFFFFFFUL

static void set_floor(uint32_t floor)
{
    g_readable = (floor != FLOOR_UNREADABLE);
    g_floor = g_readable ? floor : 0U;
}

/* One power-up; the bank jumped to, or -1 (DFU). */
static int boot(void)
{
    g_booted = -1; g_ntried = 0;
    memset(&g_handoff, 0, sizeof(g_handoff));
    g_reads = 0;
    np_ota_boot_run(try_bank);
    return g_booted;
}

static uint32_t handed_image(void) { return np_boot_handoff_image(&g_handoff); }

static const char *bank_name(int b) { return b == 0 ? "A" : b == 1 ? "B" : "DFU"; }
static const char *image_name(uint32_t s)
{
    return s == NP_BOOT_IMAGE_AT_OR_ABOVE ? "at-or-above" : s == NP_BOOT_IMAGE_BELOW_FLOOR ? "below"
         : s == NP_BOOT_IMAGE_FLOOR_UNKNOWN ? "unknown" : "?";
}

static void setup_key(void)
{
    uint8_t seed[32], pk[32];
    for (uint32_t i = 0U; i < 32U; i++) seed[i] = (uint8_t)(NP_FW_TEST_SEED_FIRST + i);
    crypto_ed25519_key_pair(g_sk, pk, seed);
    if (memcmp(pk, NP_FW_PUBLIC_KEY, 32U) != 0) {
        printf("FAIL: test seed does not derive the key compiled into np_signature.c\n");
        g_fail++;
    }
}

/* ── Tests ────────────────────────────────────────────────────────────────── */

/* The task's matrix: two installed banks, the selection choosing one, and the
 * floor below both, above the selected bank only, above the other only, above
 * both, and unreadable. A v3, B v5; the markers choose `sel`. */
static void run_case(np_bank_t sel, uint32_t floor, int expect_bank, uint32_t expect_image, const char *what)
{
    reset_world();
    put_bank(NP_BANK_A, 3U);
    put_bank(NP_BANK_B, 5U);
    put_marker(sel, 2U);
    put_marker(np_boot_selector_other_bank(sel), 1U);
    set_floor(floor);
    int b = boot();
    uint32_t im = handed_image();
    char m[240];
    snprintf(m, sizeof m, "%s: boots %s (got %s), hands over \"%s\" (got \"%s\")", what, bank_name(expect_bank),
             bank_name(b), image_name(expect_image), image_name(im));
    CHECK(b == expect_bank && im == expect_image, m);
    if (b == expect_bank && im == expect_image) SAY(m);
    uint32_t f = 0U;
    if (floor == FLOOR_UNREADABLE) {
        CHECK(!np_boot_handoff_floor(&g_handoff, &f), "an unreadable floor hands over no floor");
    } else {
        CHECK(np_boot_handoff_floor(&g_handoff, &f) && f == floor, "the floor read is handed over with the status");
    }
    CHECK(g_last_wipe_call > g_last_use_call, "the RPMB key state is wiped after the last store call");
}

/* @verifies REQ-SW02-15#g */
/* @verifies REQ-SW02-15#h */
static void test_selection_against_every_floor(void)
{
    /* The selection chooses A (v3), the lower bank. */
    run_case(NP_BANK_A, 2U, NP_BANK_A, NP_BOOT_IMAGE_AT_OR_ABOVE, "A selected, floor 2 below both");
    run_case(NP_BANK_A, 3U, NP_BANK_A, NP_BOOT_IMAGE_AT_OR_ABOVE, "A selected, floor 3 equal to A");
    run_case(NP_BANK_A, 4U, NP_BANK_B, NP_BOOT_IMAGE_AT_OR_ABOVE,
             "A selected, floor 4 above A only: A is set aside for B");
    run_case(NP_BANK_A, 6U, NP_BANK_A, NP_BOOT_IMAGE_BELOW_FLOOR,
             "A selected, floor 6 above both: the selected A still boots, reported below");
    run_case(NP_BANK_A, FLOOR_UNREADABLE, NP_BANK_A, NP_BOOT_IMAGE_FLOOR_UNKNOWN,
             "A selected, floor unreadable: as before the floor (A), reported unknown");
    /* The selection chooses B (v5), the higher bank. */
    run_case(NP_BANK_B, 2U, NP_BANK_B, NP_BOOT_IMAGE_AT_OR_ABOVE, "B selected, floor 2 below both");
    run_case(NP_BANK_B, 4U, NP_BANK_B, NP_BOOT_IMAGE_AT_OR_ABOVE, "B selected, floor 4 above A only: B, untouched");
    run_case(NP_BANK_B, 5U, NP_BANK_B, NP_BOOT_IMAGE_AT_OR_ABOVE, "B selected, floor 5 equal to B");
    run_case(NP_BANK_B, 6U, NP_BANK_B, NP_BOOT_IMAGE_BELOW_FLOOR, "B selected, floor 6 above both: B, reported below");
    run_case(NP_BANK_B, FLOOR_UNREADABLE, NP_BANK_B, NP_BOOT_IMAGE_FLOOR_UNKNOWN, "B selected, floor unreadable");

    /* "Above B only": B the lower bank this time (A v5, B v3), B selected. */
    reset_world();
    put_bank(NP_BANK_A, 5U);
    put_bank(NP_BANK_B, 3U);
    put_marker(NP_BANK_B, 2U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE,
          "B (v3) selected, floor 4 above B only: B is set aside for A (v5)");
    CHECK(g_ntried == 1 && g_tried[0] == NP_BANK_A, "and B is never tried");
}

/* @verifies REQ-SW02-15#g */
/* @verifies REQ-SW02-15#h */
static void test_fallback_against_the_floor(void)
{
    /* B-5 with the selected bank at or above the floor failing to load: the  */
    /* other bank, below the floor, is the best that verifies and boots.      */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_B, 2U); put_marker(NP_BANK_A, 1U);
    set_floor(5U);
    g_load_fails[NP_BANK_B] = 1;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "B (at the floor) fails to load: A (below) still boots, reported below the floor");
    CHECK(g_ntried == 2 && g_tried[0] == NP_BANK_B && g_tried[1] == NP_BANK_A, "B was tried first, then A");

    /* The selected bank is below; the other, at or above, is tried first and  */
    /* fails to load: the selected bank boots, reported below.                */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 2U); put_marker(NP_BANK_B, 1U);
    set_floor(4U);
    g_load_fails[NP_BANK_B] = 1;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "A (below) selected, B (above) fails to load: A boots, reported below");
    CHECK(g_ntried == 2 && g_tried[0] == NP_BANK_B && g_tried[1] == NP_BANK_A, "B, at or above, was tried first");

    /* The other bank's header does not verify: it is not "at or above", so    */
    /* the selection's order stands.                                          */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 2U); put_marker(NP_BANK_B, 1U);
    unsign_bank(NP_BANK_B);
    set_floor(4U);
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "B (v5) unsigned: A (below) boots, reported below");
    CHECK(g_ntried == 1 && g_tried[0] == NP_BANK_A, "and the unsigned B is not preferred");

    /* The selected bank (at or above) does not verify; the other is below.    */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_B, 2U); put_marker(NP_BANK_A, 1U);
    unsign_bank(NP_BANK_B);
    set_floor(5U);
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "B selected and unsigned, A below: A boots, reported below (case 1 of the brief, now reported)");

    /* Unreadable floor: B-5 as before, reported unknown. */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_B, 2U); put_marker(NP_BANK_A, 1U);
    set_floor(FLOOR_UNREADABLE);
    g_load_fails[NP_BANK_B] = 1;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_FLOOR_UNKNOWN,
          "floor unreadable, B fails to load: A boots (option A), reported unknown, not below");

    /* Nothing boots: DFU, nothing handed over, no key state left. */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    set_floor(4U);
    g_load_fails[NP_BANK_A] = g_load_fails[NP_BANK_B] = 1;
    CHECK(boot() == -1, "neither bank loads: DFU");
    CHECK(g_handoff.magic == 0U, "and nothing is handed over");
    CHECK(g_last_wipe_call > g_last_use_call, "and the RPMB key state is wiped after the last store call");
    SAY("B-5 fallback: every floor case");
}

/* @verifies REQ-SW02-15#g */
static void test_no_marker_selection_against_the_floor(void)
{
    /* A unit that has never confirmed an update: the higher signed version is */
    /* selected; damage it and the lower one boots, reported.                 */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    set_floor(5U);
    CHECK(boot() == NP_BANK_B && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE, "no markers, floor 5: B (v5)");

    /* Case 2 of the brief: the newer bank's marker is lost and the older     */
    /* bank's marker wins the selection; the floor now sets the older aside.  */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 7U);              /* a valid older marker, or a forged one (case 4) */
    set_floor(5U);
    CHECK(boot() == NP_BANK_B && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE,
          "the older A holds the only marker, floor 5: B boots (cases 2 and 4 of the brief)");
    SAY("selection by marker or by version, against the floor");
}

/* @verifies REQ-SW02-15#g */
/* @verifies REQ-SW02-15#h */
static void test_trial_and_its_rollback(void)
{
    /* A trial of B (v5) over A (v4), floor 4: the candidate boots. */
    reset_world();
    put_bank(NP_BANK_A, 4U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(boot() == NP_BANK_B && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE, "trial: the candidate B boots");

    /* A candidate below the floor: rolled back to the stable bank. */
    reset_world();
    put_bank(NP_BANK_A, 4U); put_bank(NP_BANK_B, 3U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE,
          "trial of a candidate below the floor: rolled back, the stable A boots at the floor");

    /* The attempts run out with the stable bank below the floor (it was       */
    /* already a below-floor boot): the stable bank boots, reported, and the   */
    /* abandoned candidate is not run again.                                   */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);
    np_boot_selector_stage_ota(NP_BANK_B);
    g_attempts = NP_BOOT_MAX_ATTEMPTS;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "attempts run out, stable A below the floor: A boots, reported below");
    CHECK(g_ntried == 1, "and the abandoned candidate is not tried");

    /* The floor unreadable during a trial: the trial refuses (REQ-SW02-15 (b)) */
    /* and the stable bank boots, reported unknown.                            */
    reset_world();
    put_bank(NP_BANK_A, 4U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(FLOOR_UNREADABLE);
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_FLOOR_UNKNOWN,
          "trial with the floor unreadable: rolled back, A boots, reported unknown");
    CHECK(g_last_wipe_call > g_last_use_call, "and the RPMB key state is wiped after the last store call");
    SAY("the trial and its rollback, against the floor");
}

/* REQ-SW02-24 (c) under option C: after a trial is abandoned, the next cold  */
/* boot runs the stable bank, unless the stable bank is below the floor and  */
/* the abandoned candidate is signed at or above it; then the rule prefers   */
/* the candidate (OI-PRIV-32 asks the principal whether that should stand).  */
/* @verifies REQ-SW02-24#c */
/* @verifies REQ-SW02-15#g */
static void test_an_abandoned_candidate_at_the_next_cold_boot(void)
{
    reset_world();
    put_bank(NP_BANK_A, 4U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);
    np_boot_selector_stage_ota(NP_BANK_B);
    g_attempts = NP_BOOT_MAX_ATTEMPTS;
    CHECK(boot() == NP_BANK_A, "the attempts run out: the stable A (at the floor) boots");
    g_bank = NP_BANK_A; g_ota_pending = 0; g_attempts = 0U;      /* a cable pull */
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE,
          "the next cold boot runs A again, never the abandoned B");

    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(4U);                                               /* A was already a below-floor boot */
    np_boot_selector_stage_ota(NP_BANK_B);
    g_attempts = NP_BOOT_MAX_ATTEMPTS;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "stable A below the floor: the rollback boots A, reported below");
    g_bank = NP_BANK_A; g_ota_pending = 0; g_attempts = 0U;
    CHECK(boot() == NP_BANK_B && handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE,
          "the next cold boot sets A aside for B, signed at or above the floor, with no trial left");
    SAY("an abandoned candidate at the next cold boot");
}

/* @verifies REQ-SW02-15#h */
static void test_the_handed_over_floor_is_the_highest_read(void)
{
    /* The store fails after the first read (the order's): the hand-over    */
    /* still reports against that floor, never "unknown" for a floor read.   */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_B, 2U); put_marker(NP_BANK_A, 1U);
    set_floor(5U);
    g_load_fails[NP_BANK_B] = 1;
    g_fail_from_read = 2;
    CHECK(boot() == NP_BANK_A && handed_image() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "the store fails after the first read: A is still reported below the floor read");

    /* A confirmation raises the floor at the hand-over: the status is against */
    /* the raised floor, which is the booted image's own version.             */
    reset_world();
    put_bank(NP_BANK_A, 3U); put_bank(NP_BANK_B, 5U);
    put_marker(NP_BANK_A, 1U);
    set_floor(3U);
    np_boot_selector_set_bank(NP_BANK_B);
    CHECK(np_ota_confirm_boot() == NP_OK, "a confirmation for B (v5) is recorded");
    CHECK(boot() == NP_BANK_B && g_floor == 5U, "the next boot runs B and raises the floor to 5");
    uint32_t f = 0U;
    CHECK(handed_image() == NP_BOOT_IMAGE_AT_OR_ABOVE && np_boot_handoff_floor(&g_handoff, &f) && f == 5U,
          "and hands over floor 5, B at or above it");
    SAY("the hand-over reports against the highest floor read this boot");
}

/* @verifies REQ-SW02-15#h */
static void test_handoff_record_format(void)
{
    np_boot_handoff_t h;
    uint32_t f = 0U;

    memset(&h, 0, sizeof h);
    CHECK(np_boot_handoff_image(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "a block never written reads as unknown");
    CHECK(!np_boot_handoff_floor(&h, &f), "and hands over no floor");
    CHECK(np_boot_handoff_image(NULL) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "no block reads as unknown");

    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_READ, 7U, NP_BOOT_IMAGE_BELOW_FLOOR);
    CHECK(np_boot_handoff_image(&h) == NP_BOOT_IMAGE_BELOW_FLOOR, "a sealed BELOW reads back");
    CHECK(h.layout == ((2UL << 16) | 24UL), "the layout word is format 2, 24 bytes");

    np_boot_handoff_t t = h;
    t.layout = (1UL << 16) | 24UL;
    t.check = np_boot_handoff_check(t.magic, t.layout, t.status, t.floor, t.image);
    CHECK(np_boot_handoff_image(&t) == NP_BOOT_IMAGE_FLOOR_UNKNOWN && !np_boot_handoff_floor(&t, &f),
          "another format, even correctly checked, reads as nothing");

    t = h; t.image = NP_BOOT_IMAGE_AT_OR_ABOVE;
    CHECK(np_boot_handoff_image(&t) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "a changed image word breaks the check");

    t = h; t.status = NP_BOOT_HANDOFF_FLOOR_UNREADABLE;
    t.check = np_boot_handoff_check(t.magic, t.layout, t.status, t.floor, t.image);
    CHECK(np_boot_handoff_image(&t) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "an inconsistent pair reads as unknown");

    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 9U, NP_BOOT_IMAGE_AT_OR_ABOVE);
    CHECK(np_boot_handoff_image(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN && h.floor == 0U,
          "the seal never claims a status without a floor");
    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_READ, 9U, 99U);
    CHECK(np_boot_handoff_image(&h) == NP_BOOT_IMAGE_BELOW_FLOOR, "the seal stores any other value as BELOW");
    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_READ, 9U, NP_BOOT_IMAGE_FLOOR_UNKNOWN);
    CHECK(np_boot_handoff_image(&h) == NP_BOOT_IMAGE_BELOW_FLOOR, "even UNKNOWN, with a floor read");
    SAY("the hand-over record's format and seal");
}

/* Exhaustive: every pair of versions, every floor, every selection, every
 * failure. The oracle is the principal's rule, not the code's structure. */
/* @verifies REQ-SW02-15#g */
/* @verifies REQ-SW02-15#h */
static void test_exhaustive_against_the_rule(void)
{
    static const uint32_t FLOORS[] = { 0U, 1U, 2U, 3U, 4U, 5U, FLOOR_UNREADABLE };
    int cases = 0, bad = 0;
    for (uint32_t va = 1U; va <= 4U; va++)
    for (uint32_t vb = 1U; vb <= 4U; vb++)
    for (uint32_t fi = 0U; fi < sizeof FLOORS / sizeof FLOORS[0]; fi++)
    for (int mk = 0; mk < 3; mk++)          /* markers: none, A wins, B wins */
    for (int lf = 0; lf < 4; lf++)          /* load fails: none, A, B, both */
    for (int us = 0; us < 3; us++) {        /* unsigned header: none, A, B */
        reset_world();
        put_bank(NP_BANK_A, va); put_bank(NP_BANK_B, vb);
        if (mk == 1) { put_marker(NP_BANK_A, 2U); put_marker(NP_BANK_B, 1U); }
        if (mk == 2) { put_marker(NP_BANK_B, 2U); put_marker(NP_BANK_A, 1U); }
        if (us == 1) unsign_bank(NP_BANK_A);
        if (us == 2) unsign_bank(NP_BANK_B);
        g_load_fails[NP_BANK_A] = (lf == 1 || lf == 3);
        g_load_fails[NP_BANK_B] = (lf == 2 || lf == 3);
        uint32_t floor = FLOORS[fi];
        set_floor(floor);
        bool known = (floor != FLOOR_UNREADABLE);

        np_bank_t sel = np_ota_boot_select_bank();     /* no confirmation: no side effect */
        np_bank_t oth = np_boot_selector_other_bank(sel);
        uint32_t v[2] = { va, vb };
        bool sig[2]   = { us != 1, us != 2 };
        bool boots[2] = { sig[0] && !g_load_fails[0], sig[1] && !g_load_fails[1] };
        bool above[2] = { known && v[0] >= floor, known && v[1] >= floor };

        int b = boot();
        uint32_t im = handed_image();
        bool ok = true;
        /* Something boots whenever a bank verifies: the floor never bricks the unit. */
        if ((boots[0] || boots[1]) != (b >= 0)) ok = false;
        /* A bank below the floor never boots while one at or above it boots. */
        if (b >= 0 && known && !above[b] && ((boots[0] && above[0]) || (boots[1] && above[1]))) ok = false;
        /* Unreadable: the selection's order, as before the floor (option A). */
        if (b >= 0 && !known) {
            int expect = boots[sel] ? (int)sel : (int)oth;
            if (b != expect) ok = false;
        }
        /* With a floor, a selected bank at or above it that boots is the one booted. */
        if (b >= 0 && known && above[sel] && boots[sel] && b != (int)sel) ok = false;
        /* The status says exactly what booted. */
        if (b >= 0) {
            uint32_t want = !known ? NP_BOOT_IMAGE_FLOOR_UNKNOWN
                          : above[b] ? NP_BOOT_IMAGE_AT_OR_ABOVE : NP_BOOT_IMAGE_BELOW_FLOOR;
            if (im != want) ok = false;
        } else if (g_handoff.magic != 0U) {
            ok = false;
        }
        if (g_last_wipe_call <= g_last_use_call) ok = false;
        cases++;
        if (!ok) {
            bad++;
            if (bad <= 10) {
                printf("FAIL: A v%u B v%u floor %d (-1 unreadable) markers %d loadfail %d unsigned %d: "
                       "booted %s, \"%s\"\n", va, vb, known ? (int)floor : -1, mk, lf, us, bank_name(b),
                       image_name(im));
            }
        }
    }
    char m[120];
    snprintf(m, sizeof m, "exhaustive: %d boots against the rule, %d wrong", cases, bad);
    CHECK(bad == 0, m);
    if (bad == 0) SAY(m);
}

int main(void)
{
    setup_key();
    test_selection_against_every_floor();
    test_fallback_against_the_floor();
    test_no_marker_selection_against_the_floor();
    test_trial_and_its_rollback();
    test_an_abandoned_candidate_at_the_next_cold_boot();
    test_the_handed_over_floor_is_the_highest_read();
    test_handoff_record_format();
    test_exhaustive_against_the_rule();
    printf("%d checks\n", g_checks);
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

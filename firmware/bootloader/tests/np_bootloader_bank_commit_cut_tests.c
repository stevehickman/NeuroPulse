/*
 * NeurOne Bootloader — power cuts at every step of the bank commit, host tests
 * OI-NVRAM-32; REQ-SW02-24 (NP-SW-001 §5.2.2), REQ-SW02-15 (c)
 *
 * Written in review of PR #1500 against its head 003c0f38
 * (review/oi-nvram-32-cut-point-tests) and ported to the two-copy marker
 * (np_bank_commit.h): "B's marker corrupt" damages one copy, the case two
 * copies exist to survive; "both markers corrupt" damages every copy.
 *
 * The REAL np_ota_boot.c (np_ota_boot_select_bank, the commit markers, the
 * raise and the hand-over), np_ota.c (staging and the application's
 * confirmation), np_rollback.c and np_signature.c, against:
 *   - a sparse in-memory eMMC that can CUT THE POWER at any step: the cut
 *     step's sector is torn (its first 8 bytes new, the rest as it was) or not
 *     written at all, and nothing later lands; an erase is one step;
 *   - an in-memory SNVS_LPGPR0 that a power removal resets (no VBAT rail,
 *     NP-FW-NVRAM-001 §3.4) and a warm reset keeps;
 *   - an in-memory floor store whose raise is one step of the same count;
 *   - boot(), which mirrors np_main.c B-2 to B-6 on #1500 (trial, or select,
 *     verify, load = re-authenticate + np_ota_boot_handover + set the register,
 *     then the other bank).
 *
 * The checks marked [P1] to [P4] failed on 003c0f38 and pass with the fixes
 * from the review of #1500:
 *   [P1] a lost or corrupt marker on the newer bank selects the older bank
 *        (the register's A, or the older bank's own marker);
 *   [P2] settle() raises the floor although the marker write failed, so a
 *        cold boot runs a bank below the floor and the update is erased;
 *   [P3] a transient marker-write failure at selection boots A, and settle()
 *        erases a confirmation that would still commit;
 *   [P4] a confirmation for a bank below the floor is committed.
 */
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
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── Power: a count of steps, and a cut ───────────────────────────────────── */
/* A step is one sector write or one floor raise. With g_cut_at = k >= 0,     */
/* steps 0..k-1 complete, step k is torn (a sector write, if g_tear) or not  */
/* done, and from then on the power is gone: nothing else is written.        */
static int g_steps;
static int g_cut_at = -1;
static int g_tear;
static int g_power_gone;
static uint32_t g_fail_lba = 0xFFFFFFFFUL;   /* a sector whose writes fail */

static int step_allowed(int *torn)
{
    *torn = 0;
    if (g_power_gone) return 0;
    int k = g_steps++;
    if (g_cut_at >= 0 && k >= g_cut_at) {
        g_power_gone = 1;
        *torn = g_tear;
        return 0;
    }
    return 1;
}

/* A torn sector: its first TEAR_BYTES are the new data, the rest is as it   */
/* was. 8 splits every 16-byte record and the 44-byte OTA record mid-field.  */

/* ── Sparse fake eMMC: unwritten sectors read as erased (0xFF) ────────────── */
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
        if (lba + s == g_fail_lba) return NP_ERR_EMMC_WRITE;
        int torn;
        int ok = step_allowed(&torn);
        if (!ok && !torn) return NP_ERR_EMMC_WRITE;
        int i = alloc_sector(lba + s);
        if (i < 0) return NP_ERR_EMMC_WRITE;
        memcpy(g_disk[i].d, p + s * NP_EMMC_SECTOR_SIZE, ok ? NP_EMMC_SECTOR_SIZE : TEAR_BYTES);
        if (!ok) return NP_ERR_EMMC_WRITE;
    }
    return NP_OK;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    np_status_t ret = np_emmc_write(lba, buf, count);
    if (ret != NP_OK) return ret;
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    for (uint32_t s = 0U; s < count; s++) {
        np_emmc_read(lba + s, sec, 1U);
        if (memcmp(sec, (const uint8_t *)buf + s * NP_EMMC_SECTOR_SIZE, NP_EMMC_SECTOR_SIZE) != 0) {
            return NP_ERR_EMMC_WRITE;
        }
    }
    return NP_OK;
}

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    int torn;
    if (!step_allowed(&torn)) return NP_ERR_EMMC_WRITE;
    for (uint32_t i = 0U; i < FAKE_SECTORS; i++) {
        if (g_disk[i].used && g_disk[i].lba >= lba && (g_disk[i].lba - lba) < count) g_disk[i].used = 0;
    }
    return NP_OK;
}

/* ── Fake SNVS_LPGPR0: a warm reset keeps it, a power removal resets it ──── */
static np_bank_t g_bank;
static uint8_t   g_attempts;
static int       g_ota_pending;

np_bank_t np_boot_selector_get_bank(void) { return g_bank; }
bool      np_boot_selector_running_bank(np_bank_t *b) { *b = g_bank; return true; }
void      np_boot_selector_set_bank(np_bank_t b) { if (!g_power_gone) g_bank = b; }
np_bank_t np_boot_selector_other_bank(np_bank_t b) { return (b == NP_BANK_A) ? NP_BANK_B : NP_BANK_A; }
uint8_t   np_boot_selector_get_attempts(void) { return g_attempts; }
static int g_count_dropped;   /* REQ-SW02-28 (e): the store keeps no write after it opened */
bool      np_boot_selector_inc_attempts(void) { if (g_count_dropped) return false; g_attempts++; return true; }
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
static uint32_t g_floor;
static int      g_raises;
static int      g_store_unreadable;   /* the device build today: no RPMB key */

static int      g_store_reads_left = -1;  /* >= 0: that many reads succeed, then every read fails */
static int      g_store_fail_next;        /* > 0: that many reads fail, then reads succeed again */

np_status_t np_rollback_store_read(uint32_t *floor)
{
    if (g_store_unreadable) return NP_ERR_ROLLBACK_STORE;
    if (g_store_reads_left == 0) return NP_ERR_ROLLBACK_STORE;
    if (g_store_fail_next > 0) { g_store_fail_next--; return NP_ERR_ROLLBACK_STORE; }
    if (g_store_reads_left > 0) g_store_reads_left--;
    *floor = g_floor;
    return NP_OK;
}
np_status_t np_rollback_store_raise(uint32_t floor)
{
    int torn;
    if (!step_allowed(&torn)) return NP_ERR_ROLLBACK_STORE;
    g_raises++;
    if (floor > g_floor) g_floor = floor;
    return NP_OK;
}
/* Option D's record (REQ-SW02-24 (i)): the floor and the confirmed image in
 * one RPMB write, which a cut leaves whole or not at all. */
static int      g_has_image;
static uint8_t  g_image[NP_SHA256_SIZE];

np_status_t np_rollback_store_read_image(uint32_t *floor, bool *has_image, uint8_t image[32])
{
    np_status_t ret = np_rollback_store_read(floor);
    if (ret != NP_OK) return ret;
    *has_image = g_has_image != 0;
    memcpy(image, g_image, NP_SHA256_SIZE);
    return NP_OK;
}
np_status_t np_rollback_store_commit_image(uint32_t version, const uint8_t image[32])
{
    int torn;
    if (g_store_unreadable) return NP_ERR_ROLLBACK_STORE;
    if (version < g_floor) return NP_ERR_ROLLBACK;
    if (version == g_floor && g_has_image && memcmp(g_image, image, NP_SHA256_SIZE) == 0) return NP_OK;
    if (!step_allowed(&torn)) return NP_ERR_ROLLBACK_STORE;
    g_raises++;
    g_floor = version;
    g_has_image = 1;
    memcpy(g_image, image, NP_SHA256_SIZE);
    return NP_OK;
}
void np_rollback_store_wipe(void) { }

/* ── Signed test images: each version has its own bytes ───────────────────── */
#define CUT_IMG_LEN 600U
static uint8_t g_sk[64];

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8U); p[2] = (uint8_t)(v >> 16U); p[3] = (uint8_t)(v >> 24U);
}

/* g_build: a second signed build of one version, with other bytes (REQ-SW02-24 (i)). */
static uint32_t g_build;

static void image_bytes(uint32_t version, uint8_t img[CUT_IMG_LEN])
{
    for (uint32_t i = 0U; i < CUT_IMG_LEN; i++) img[i] = (uint8_t)(i * 7U + 3U + version * 13U + g_build * 101U);
}

static void make_header(np_image_header_t *h, uint32_t version)
{
    uint8_t img[CUT_IMG_LEN], msg[40];
    image_bytes(version, img);
    memset(h, 0, sizeof(*h));
    h->magic = NP_IMAGE_MAGIC;
    h->version = version;
    h->image_size = CUT_IMG_LEN;
    h->header_crc32 = np_crc32((const uint8_t *)h, 12U);
    np_sha256(img, CUT_IMG_LEN, h->image_sha256);
    memcpy(msg, h->image_sha256, 32U);
    le32(&msg[32], version);
    le32(&msg[36], CUT_IMG_LEN);
    crypto_ed25519_sign(h->signature, g_sk, msg, sizeof(msg));
}

/* Header + image at `lba`, written around the step count (set-up, not a    */
/* step of the code under test).                                            */
static void put_image(uint32_t lba, uint32_t version)
{
    np_image_header_t h;
    uint8_t img[CUT_IMG_LEN], sec[NP_EMMC_SECTOR_SIZE];
    make_header(&h, version);
    image_bytes(version, img);
    int i = alloc_sector(lba);
    memset(g_disk[i].d, 0, NP_EMMC_SECTOR_SIZE);
    memcpy(g_disk[i].d, &h, sizeof(h));
    for (uint32_t off = 0U, s = 1U; off < CUT_IMG_LEN; off += NP_EMMC_SECTOR_SIZE, s++) {
        uint32_t n = (CUT_IMG_LEN - off < NP_EMMC_SECTOR_SIZE) ? CUT_IMG_LEN - off : NP_EMMC_SECTOR_SIZE;
        memset(sec, 0, sizeof(sec));
        memcpy(sec, img + off, n);
        i = alloc_sector(lba + s);
        memcpy(g_disk[i].d, sec, NP_EMMC_SECTOR_SIZE);
    }
}

static void put_bank(np_bank_t bank, uint32_t version) { put_image(np_emmc_bank_lba(bank), version); }

/* ── #1500's marker, read the way np_ota_boot.c reads it (np_bank_commit.h) ─ */
/* Two copies per bank; the bank's marker is the higher generation of its    */
/* valid copies.                                                              */
static int marker_copy_gen(np_bank_t bank, uint32_t copy, const np_image_header_t *h, uint32_t *gen)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_emmc_read(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), copy), sec, 1U);
    uint32_t magic, crc; uint16_t fmt, rsv;
    memcpy(&magic, sec, 4U); memcpy(&fmt, sec + 4, 2U); memcpy(&rsv, sec + 6, 2U);
    memcpy(gen, sec + 8, 4U); memcpy(&crc, sec + 44, 4U);
    if (magic != NP_BANK_COMMIT_MAGIC || fmt != NP_BANK_COMMIT_FORMAT || rsv != 0U) return 0;
    if (np_crc32(sec, NP_BANK_COMMIT_CRC_LEN) != crc) return 0;
    if (memcmp(sec + 12, h->image_sha256, NP_SHA256_SIZE) != 0) return 0;
    return 1;
}

static int marker_gen(np_bank_t bank, uint32_t *gen)
{
    uint8_t hs[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), hs, 1U);
    memcpy(&h, hs, sizeof h);
    if (h.magic != NP_IMAGE_MAGIC) return 0;
    int any = 0;
    for (uint32_t c = 0U; c < NP_BANK_COMMIT_COPIES; c++) {
        uint32_t g = 0U;
        if (marker_copy_gen(bank, c, &h, &g)) {
            if (!any || g > *gen) *gen = g;
            any = 1;
        }
    }
    return any;
}

/* The bank the markers choose, or -1 when neither bank has a valid marker. */
static int marker_bank(void)
{
    uint32_t ga = 0U, gb = 0U;
    int va = marker_gen(NP_BANK_A, &ga), vb = marker_gen(NP_BANK_B, &gb);
    if (!va && !vb) return -1;
    return (int)np_bank_commit_choose(va, ga, vb, gb, NP_BANK_A);
}

/* Damage one copy of `bank`'s marker (one damaged sector). */
static void corrupt_marker_copy(np_bank_t bank, uint32_t copy)
{
    int i = alloc_sector(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), copy));
    g_disk[i].d[9] ^= 0x01U;   /* the generation: the CRC no longer holds */
}

/* Damage every copy: the bank has no valid marker. */
static void corrupt_marker_all(np_bank_t bank)
{
    for (uint32_t c = 0U; c < NP_BANK_COMMIT_COPIES; c++) corrupt_marker_copy(bank, c);
}

/* ── boot(): np_main.c B-2 to B-6 on #1500 ────────────────────────────────── */
static int g_booted = -1;
static int g_load_fails_bank = -1;

static np_status_t verify_bank(np_bank_t bank)          /* verify_bank_header() */
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), sec, 1U);
    memcpy(&h, sec, sizeof(h));
    if (h.magic != NP_IMAGE_MAGIC) return NP_ERR_BAD_MAGIC;
    return np_signature_verify(&h, NULL);
}

static np_status_t load(np_bank_t bank)                 /* load_and_jump() */
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    if ((int)bank == g_load_fails_bank) return NP_ERR_BAD_IMAGE_HASH;
    np_emmc_read(np_emmc_bank_lba(bank), sec, 1U);
    memcpy(&h, sec, sizeof(h));
    if (np_signature_verify(&h, NULL) != NP_OK) return NP_ERR_BAD_SIGNATURE;
    (void)np_ota_boot_handover(bank, &h);
    np_boot_selector_set_bank(bank);
    g_booted = (int)bank;
    return NP_OK;
}

static void boot_flow(void)
{
    np_bank_t b;
    if (np_boot_selector_ota_pending()) {
        np_status_t ret = np_ota_handle_boot_verification(&b);
        if (ret == NP_ERR_MAX_ATTEMPTS || ret == NP_ERR_TRIAL_UNCOUNTED) { if (verify_bank(b) == NP_OK) (void)load(b); return; }
        if (ret != NP_OK) {
            np_bank_t stable = np_boot_selector_get_bank();
            if (verify_bank(stable) == NP_OK) (void)load(stable);
            return;
        }
        (void)load(b);
        return;
    }
    b = np_ota_boot_select_bank();
    if (verify_bank(b) == NP_OK && load(b) == NP_OK) return;
    np_bank_t other = np_boot_selector_other_bank(b);
    if (verify_bank(other) == NP_OK) (void)load(other);
}

/* ── The world ────────────────────────────────────────────────────────────── */
static void power_cycle(void)
{
    g_bank = NP_BANK_A; g_attempts = 0U; g_ota_pending = 0;   /* SNVS reset */
    memset(&g_handoff, 0, sizeof(g_handoff));
    g_power_gone = 0; g_cut_at = -1; g_tear = 0; g_steps = 0;
    g_count_dropped = 0;
}

static void reset_world(uint32_t floor)
{
    memset(g_disk, 0, sizeof(g_disk));
    g_floor = floor; g_raises = 0; g_store_unreadable = 0; g_store_reads_left = -1; g_store_fail_next = 0;
    g_has_image = 0; memset(g_image, 0, sizeof(g_image)); g_build = 0U;
    g_booted = -1; g_load_fails_bank = -1; g_fail_lba = 0xFFFFFFFFUL;
    power_cycle();
}

/* One boot; the bank jumped to, -1 (DFU), or -2 if the power was cut in it. */
static int boot(void)
{
    g_booted = -1;
    g_steps = 0;
    boot_flow();
    return g_power_gone ? -2 : g_booted;
}

static void seal_handoff(void) { np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, g_floor); }

/* The application stages `version` into `bank` (np_ota.c, steps 3 to 6). */
static np_status_t app_stage(np_bank_t bank, uint32_t version)
{
    seal_handoff();
    put_image(NP_SCRATCH_LBA_START, version);
    np_status_t ret = np_ota_verify_scratch();
    if (ret == NP_OK) ret = np_ota_write_bank(bank);
    if (ret == NP_OK) ret = np_ota_stage_swap(bank);
    return ret;
}

/* The full update to `version` in the bank not running, trial, confirmed. */
static void update_and_confirm(uint32_t version)
{
    np_bank_t target = np_boot_selector_other_bank(np_boot_selector_get_bank());
    CHECK(app_stage(target, version) == NP_OK, "update: the image is staged to the other bank");
    CHECK(boot() == (int)target, "update: the trial (a warm reset) boots the staged bank");
    CHECK(np_ota_confirm_boot() == NP_OK, "update: the application confirms it");
}

/* A unit whose confirmed release is `version` in bank A, committed by a     */
/* real update from a factory image of version - 1 in B.                     */
static void installed_a(uint32_t version)
{
    reset_world(version - 1U);
    put_bank(NP_BANK_B, version - 1U);
    np_boot_selector_set_bank(NP_BANK_B);
    update_and_confirm(version);          /* into A */
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && g_floor == version && marker_bank() == (int)NP_BANK_A,
          "set-up: A confirmed, committed and at the floor");
}

/* Option D's record (REQ-SW02-24 (i)): 1 if it names version `v`'s image. */
static int record_names(uint32_t v)
{
    np_image_header_t h;
    make_header(&h, v);
    return g_has_image && memcmp(g_image, h.image_sha256, NP_SHA256_SIZE) == 0;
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

/* @verifies REQ-SW02-24#a */
static void test_power_removal_after_a_confirmed_update_boots_it(void)
{
    installed_a(3U);
    update_and_confirm(4U);                 /* into B */
    power_cycle();
    CHECK(g_bank == NP_BANK_A, "the SNVS register reads bank A after a power removal (the finding)");
    CHECK(boot() == (int)NP_BANK_B, "a power removal after a confirmed update to B boots B");
    CHECK(g_floor == 4U && !np_ota_confirmation_pending(), "the floor rises and the confirmation is erased");
    for (int i = 0; i < 3; i++) {
        power_cycle();
        CHECK(boot() == (int)NP_BANK_B, "every later power-up boots B");
    }
    update_and_confirm(5U);                 /* back into A */
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && g_floor == 5U, "a second update, into A, survives a power removal too");
}

/* @verifies REQ-SW02-24#a */
/* @verifies REQ-SW02-15#c */
static void test_power_cut_at_every_step_after_the_confirmation(void)
{
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    (void)boot();
    int steps = g_steps;
    CHECK(steps >= 3, "the boot after a confirmation writes the marker, raises, and erases the record");

    for (int tear = 0; tear < 2; tear++) {
        for (int k = 0; k <= steps; k++) {
            installed_a(3U);
            update_and_confirm(4U);
            power_cycle();
            g_cut_at = k; g_tear = tear;
            boot_flow();                     /* the boot the power is cut in */
            uint32_t floor_mid = g_floor;
            int marker_mid = marker_bank();
            int pair_mid = (g_floor == 3U && record_names(3U)) || (g_floor == 4U && record_names(4U));
            power_cycle();
            int b = boot();
            char m[200];
            snprintf(m, sizeof m, "cut at step %d of %d (%s): the next power-up boots the confirmed B", k, steps,
                     tear ? "torn" : "clean");
            CHECK(b == (int)NP_BANK_B, m);
            snprintf(m, sizeof m, "cut at step %d (%s): the floor never rose past the bank a cold boot runs", k,
                     tear ? "torn" : "clean");
            CHECK(floor_mid == 3U || marker_mid == (int)NP_BANK_B, m);
            CHECK(g_floor == 4U && marker_bank() == (int)NP_BANK_B && !np_ota_confirmation_pending(),
                  "and the next boot completes the marker, the raise and the erase");
            snprintf(m, sizeof m, "cut at step %d (%s): the RPMB holds a floor with its own image, never a mix", k,
                     tear ? "torn" : "clean");
            CHECK(pair_mid, m);
            CHECK(record_names(4U), "and the record ends naming B v4, the image confirmed");
        }
    }

    /* A cut while the application writes its confirmation (two sectors). */
    for (int tear = 0; tear < 2; tear++) {
        for (int k = 0; k <= 2; k++) {
            installed_a(3U);
            CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged");
            CHECK(boot() == (int)NP_BANK_B, "the trial boots B");
            g_steps = 0; g_cut_at = k; g_tear = tear;
            (void)np_ota_confirm_boot();
            power_cycle();
            int b = boot();
            int expect = (k == 0) ? (int)NP_BANK_A : (int)NP_BANK_B;
            char m[200];
            snprintf(m, sizeof m, "cut at step %d of the confirmation (%s): boots %s", k, tear ? "torn" : "clean",
                     expect == (int)NP_BANK_A ? "A, the old choice" : "B, the new one");
            CHECK(b == expect, m);
            CHECK(g_floor == ((b == (int)NP_BANK_B) ? 4U : 3U), "the floor follows the bank booted");
        }
    }
}

/* @verifies REQ-SW02-24#b */
static void test_power_cut_at_every_step_of_a_bank_rewrite(void)
{
    /* Staging the next update erases and rewrites the bank not running.      */
    /* A cut at any step of it boots the confirmed bank.                       */
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "set-up: B confirmed and running");
    put_image(NP_SCRATCH_LBA_START, 5U);
    seal_handoff();
    CHECK(np_ota_verify_scratch() == NP_OK, "set-up: the next image verifies");
    g_steps = 0;
    (void)np_ota_write_bank(NP_BANK_A);
    (void)np_ota_stage_swap(NP_BANK_A);
    int steps = g_steps;

    for (int tear = 0; tear < 2; tear++) {
        for (int k = 0; k <= steps; k++) {
            installed_a(3U);
            update_and_confirm(4U);
            power_cycle();
            (void)boot();
            put_image(NP_SCRATCH_LBA_START, 5U);
            g_steps = 0; g_cut_at = k; g_tear = tear;
            if (np_ota_write_bank(NP_BANK_A) == NP_OK) (void)np_ota_stage_swap(NP_BANK_A);
            power_cycle();
            char m[200];
            snprintf(m, sizeof m, "rewrite of A cut at step %d of %d (%s): B, the confirmed bank, boots", k, steps,
                     tear ? "torn" : "clean");
            CHECK(boot() == (int)NP_BANK_B, m);
        }
    }
}

/* @verifies REQ-SW02-24#b */
static void test_a_lost_marker_never_selects_an_older_bank(void)
{
    /* [P1] B v4 confirmed after A v3 (which has its own marker). */
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    (void)boot();
    corrupt_marker_copy(NP_BANK_B, 0U);   /* one damaged sector (#1500 keeps two copies) */
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "[P1] B's marker corrupt, A's intact: B (v4), never the older A (v3)");

    /* [P1] Neither marker valid: the register's bank is A after a cable pull. */
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    (void)boot();
    corrupt_marker_all(NP_BANK_A);
    corrupt_marker_all(NP_BANK_B);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "[P1] both markers corrupt: the higher signed version B, not the register's A");
}

/* @verifies REQ-SW02-24#a */
/* @verifies REQ-SW02-15#c */
static void test_a_failed_marker_write(void)
{
    /* [P2] A factory unit (A v3, no marker) updates to B v4. B's marker write */
    /* then fails at every attempt; with no marker anywhere a warm reset takes  */
    /* the register's bank, B, and hands it over.                               */
    reset_world(3U);
    put_bank(NP_BANK_A, 3U);
    update_and_confirm(4U);
    g_fail_lba = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 0U);
    CHECK(boot() == (int)NP_BANK_B, "a warm reset after the confirmation hands B over (the register's bank)");
    CHECK(g_floor == 3U, "[P2] the floor is not raised while B's marker cannot be written");
    power_cycle();
    int b = boot();
    CHECK(!(b == (int)NP_BANK_A && g_floor > 3U), "[P2] a cold boot never runs a bank below the floor");
    CHECK(np_ota_confirmation_pending(), "[P2] the confirmation is kept while it cannot be committed");
    g_fail_lba = 0xFFFFFFFFUL;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && g_floor == 4U, "[P2] once the write succeeds, B boots and the floor rises");

    /* [P3] One failed write at selection after a cable pull. */
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    g_fail_lba = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 0U);
    (void)boot();
    g_fail_lba = 0xFFFFFFFFUL;
    CHECK(np_ota_confirmation_pending(), "[P3] a confirmation that would still commit is not erased");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && g_floor == 4U, "[P3] the next power-up commits it and boots B");
}

/* @verifies REQ-SW02-24#a */
static void test_a_confirmation_below_the_floor_commits_nothing(void)
{
    /* [P4] B v4 confirmed, floor 4; a confirmation then names the older A v3. */
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    (void)boot();
    np_boot_selector_set_bank(NP_BANK_A);
    CHECK(np_ota_confirm_boot() == NP_OK, "a confirmation is recorded for A (v3, below the floor 4)");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "[P4] a confirmation for a bank below the floor selects nothing: B boots");
    CHECK(marker_bank() == (int)NP_BANK_B, "[P4] and A is not marked");
}

/* @verifies REQ-SW02-24#c */
static void test_trial_and_rollback(void)
{
    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged to B");
    CHECK(boot() == (int)NP_BANK_B && g_attempts == 1U, "warm reset: the trial boots B");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && !g_ota_pending && g_floor == 3U,
          "power removed during the trial: the confirmed A boots, the floor unchanged");

    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged to B");
    for (uint32_t i = 0U; i < NP_BOOT_MAX_ATTEMPTS; i++) {
        CHECK(boot() == (int)NP_BANK_B, "a trial boot of B, never confirmed");
    }
    CHECK(boot() == (int)NP_BANK_A && !g_ota_pending, "the attempts run out: rolled back to A");
    CHECK(marker_bank() == (int)NP_BANK_A && g_floor == 3U, "the rollback marks nothing and raises nothing");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "and the next power-up boots A");
}

/* @verifies REQ-SW02-28#e */
static void test_an_attempt_the_store_does_not_count_runs_no_trial(void)
{
    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged to B");
    g_count_dropped = 1;
    for (uint32_t i = 0U; i < NP_BOOT_MAX_ATTEMPTS + 2U; i++) {
        g_count_dropped = 1;
        CHECK(boot() == (int)NP_BANK_A, "the count does not read back: B is not run, the confirmed A boots");
    }
    {
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        int clean = 1;
        for (uint32_t c = 0U; c < NP_BANK_TRIAL_FAILED_COPIES; c++) {
            np_emmc_read(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(NP_BANK_B), c), sec, 1U);
            for (uint32_t k = 0U; k < 4U; k++) if (sec[k] != 0xFFU) clean = 0;
        }
        CHECK(clean, "nothing is recorded against B, which has not failed");
    }
    CHECK(marker_bank() == (int)NP_BANK_A && g_floor == 3U, "nothing is committed or raised");
}

/* @verifies REQ-SW02-28#e */
static void test_an_uncounted_attempt_with_no_other_signed_bank_takes_the_last_resort(void)
{
    /* The exception, deliberate: A's header destroyed, so the only signed bank
     * is the staged candidate B, and the normal boot's last resort boots it. */
    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged to B");
    {
        int i = alloc_sector(np_emmc_bank_lba(NP_BANK_A));
        memset(g_disk[i].d, 0xFF, NP_EMMC_SECTOR_SIZE);   /* A holds no signed image */
    }
    g_count_dropped = 1;
    CHECK(boot() == (int)NP_BANK_B,
          "the count does not read back and A holds no signed image: B boots as the last resort, uncounted");
}

/* @verifies REQ-SW02-24#d */
static void test_a_fallback_is_for_this_power_up_only(void)
{
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    (void)boot();
    g_load_fails_bank = (int)NP_BANK_B;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && g_bank == NP_BANK_A,
          "B fails to load: A boots, and the application is told it runs from A");
    CHECK(marker_bank() == (int)NP_BANK_B, "B is still the committed bank");
    g_load_fails_bank = -1;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "B boots again once it loads");
}

/* ── Option C: the normal boot prefers a bank at or above the floor ──────── */

/* A marker for `bank`'s current image, generation `gen`, both copies: what   */
/* code that can write the eMMC can forge (the CRC is not a key).            */
static void forge_marker(np_bank_t bank, uint32_t gen)
{
    uint8_t hs[NP_EMMC_SECTOR_SIZE], m[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), hs, 1U);
    memcpy(&h, hs, sizeof h);
    memset(m, 0, sizeof m);
    uint32_t magic = NP_BANK_COMMIT_MAGIC;
    uint16_t fmt = (uint16_t)NP_BANK_COMMIT_FORMAT;
    memcpy(m, &magic, 4U); memcpy(m + 4, &fmt, 2U); memcpy(m + 8, &gen, 4U);
    memcpy(m + 12, h.image_sha256, NP_SHA256_SIZE);
    uint32_t crc = np_crc32(m, NP_BANK_COMMIT_CRC_LEN);
    memcpy(m + 44, &crc, 4U);
    for (uint32_t c = 0U; c < NP_BANK_COMMIT_COPIES; c++) {
        int i = alloc_sector(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), c));
        memcpy(g_disk[i].d, m, sizeof m);
    }
}

static np_boot_image_floor_t handed_over(void) { return np_boot_handoff_image_vs_floor(&g_handoff); }

/* A unit whose confirmed release is B v4 (floor 4), with A v3 beside it. */
static void installed_b_over_a(void)
{
    installed_a(3U);
    update_and_confirm(4U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && g_floor == 4U, "set-up: B v4 confirmed, floor 4, A v3 beside it");
}

/* @verifies REQ-SW02-24#f */
static void test_a_forged_or_lost_marker_does_not_boot_below_the_floor(void)
{
    installed_b_over_a();
    CHECK(handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR, "a normal boot of B v4 is handed over as at the floor");

    forge_marker(NP_BANK_A, 1000U);
    CHECK(marker_bank() == (int)NP_BANK_A, "a forged marker makes the older A the markers' choice");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "it is set aside: B, at the floor, boots");
    CHECK(handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR, "and is reported at or above the floor");
    CHECK(marker_bank() == (int)NP_BANK_A, "nothing is written: the choice is re-made at every boot");

    installed_b_over_a();
    corrupt_marker_all(NP_BANK_B);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "both copies of B's marker lost, A's valid: B, at the floor, boots");
}

/* @verifies REQ-SW02-24#f */
static void test_only_a_bank_below_the_floor_boots_and_is_reported(void)
{
    installed_b_over_a();
    g_load_fails_bank = (int)NP_BANK_B;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "B fails to load: the best bank that verifies, A v3, still boots");
    CHECK(handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR, "and the hand-over reports it below the floor");
    uint32_t f = 0U;
    CHECK(np_boot_handoff_floor(&g_handoff, &f) && f == 4U, "the floor is still handed over with it");
    g_load_fails_bank = -1;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,
          "once B loads again, B boots and the report clears");

    installed_b_over_a();
    {
        int i = alloc_sector(np_emmc_bank_lba(NP_BANK_B));
        g_disk[i].d[5] ^= 0x5AU;   /* B's signed version: the signature no longer holds */
    }
    forge_marker(NP_BANK_A, 1000U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "B's header fails: A boots, reported below the floor (the attack C reports, not refuses)");
}

/* @verifies REQ-SW02-24#f */
static void test_an_unreadable_floor_boots_as_before(void)
{
    installed_b_over_a();
    forge_marker(NP_BANK_A, 1000U);
    g_store_unreadable = 1;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "floor unreadable: the markers' choice boots, as before (Q2.1 (a))");
    CHECK(handed_over() == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "and the hand-over says the floor is unknown, not below");
    uint32_t f = 0U;
    CHECK(!np_boot_handoff_floor(&g_handoff, &f), "with no floor");
}

/* @verifies REQ-SW02-24#f */
static void test_a_candidate_awaiting_its_trial_is_never_preferred(void)
{
    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 5U) == NP_OK, "B v5 staged; its trial has not run");
    g_ota_pending = 0;                 /* a power removal ended the trial before it ran */
    g_floor = 5U;                      /* A v3 is below the floor (constructed) */
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "B v5 is at the floor but still a candidate: not preferred, A boots");
    CHECK(handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR, "reported below the floor");
}

/* @verifies REQ-SW02-24#f */
static void test_the_hand_over_status(void)
{
    np_boot_handoff_t h;
    uint32_t f = 0U;
    memset(&h, 0, sizeof h);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "a block never written: unknown");
    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_READ, 7U);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR, "sealed, read: at or above");
    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_READ_BELOW, 7U);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_BELOW_FLOOR, "sealed, below: below");
    CHECK(np_boot_handoff_floor(&h, &f) && f == 7U, "a below-the-floor block still carries the floor");
    h.status = NP_BOOT_HANDOFF_FLOOR_READ;   /* torn or tampered: the check word fails */
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "a block whose check fails: unknown");
    np_boot_handoff_seal(&h, NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 7U);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN && !np_boot_handoff_floor(&h, &f),
          "an unreadable floor: unknown, with no floor");
    CHECK(np_boot_handoff_image_vs_floor(NULL) == NP_BOOT_IMAGE_FLOOR_UNKNOWN, "no block: unknown");
}

/* ── Review of #1507 (the coordinating session, 2026-12-21) and the trial-failed record ── */

static bool handoff_trial_failed(void) { return np_boot_handoff_trial_failed(&g_handoff); }

/* @verifies REQ-SW02-24#f */
static void test_a_failed_read_at_the_hand_over_still_reports_below(void)
{
    installed_b_over_a();
    g_load_fails_bank = (int)NP_BANK_B;
    power_cycle();
    g_store_reads_left = 1;            /* the selection's read succeeds, the hand-over's fails */
    CHECK(boot() == (int)NP_BANK_A, "B fails to load: A v3 boots");
    CHECK(handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "the hand-over's own read failed, and the boot is still reported below the floor (the selection's read stands in)");
    g_store_reads_left = -1;
    g_load_fails_bank = -1;
    power_cycle();
    g_store_unreadable = 1;
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_FLOOR_UNKNOWN,
          "with no read at all this boot, the floor is unknown (Q2.1 (a)); the stand-in does not outlive its boot");
}

/* @verifies REQ-SW02-24#f */
/* @verifies REQ-SW02-24#g */
static void test_the_hand_over_layout_is_checked(void)
{
    np_boot_handoff_t h;
    uint32_t f = 0U;
    np_boot_handoff_seal_flags(&h, NP_BOOT_HANDOFF_FLOOR_READ_BELOW, 7U, NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_BELOW_FLOOR && np_boot_handoff_trial_failed(&h),
          "a sealed format-2 record: below, and trial-failed");
    h.layout = (1UL << 16) | 16UL;     /* the format-1 record's layout, check word recomputed */
    h.check = np_boot_handoff_check(h.magic, h.layout, h.status, h.floor, h.flags);
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN && !np_boot_handoff_floor(&h, &f) &&
          !np_boot_handoff_trial_failed(&h),
          "another layout, even with a valid check word: no floor, image unknown, no flag");
    np_boot_handoff_seal_flags(&h, NP_BOOT_HANDOFF_FLOOR_READ, 7U, 0U);
    h.flags = NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED;   /* a flag set after the seal */
    CHECK(np_boot_handoff_image_vs_floor(&h) == NP_BOOT_IMAGE_FLOOR_UNKNOWN && !np_boot_handoff_trial_failed(&h),
          "the flags word is under the check word");
    np_boot_handoff_seal_flags(&h, NP_BOOT_HANDOFF_FLOOR_READ, 7U, 0U);
    CHECK(!np_boot_handoff_layout_foreign(&h), "a block of this layout is not foreign");
    h.layout = (3UL << 16) | 32UL;
    CHECK(np_boot_handoff_layout_foreign(&h),
          "the bootloader's magic in a layout this reader cannot read is foreign (the hub counts it as below the floor)");
    memset(&h, 0, sizeof h);
    CHECK(!np_boot_handoff_layout_foreign(&h) && !np_boot_handoff_layout_foreign(NULL),
          "a block never written is not foreign (an older bootloader: sessions run)");
    CHECK(NP_BOOT_HANDOFF_LAYOUT == ((2UL << 16) | (uint32_t)sizeof(np_boot_handoff_t)) &&
          sizeof(np_boot_handoff_t) == 24U, "the layout word is format 2 and the record's size");
}

/* The motivating case (the principal, 2026-12-21): the unit runs A v3 below the
 * floor (B v4, confirmed, does not load), the update into B (v5) fails its
 * trial, and B v5 is at the floor. */
static void trial_fails_with_the_stable_bank_below_the_floor(void)
{
    installed_b_over_a();
    g_load_fails_bank = (int)NP_BANK_B;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR, "set-up: A v3 runs below the floor 4");
    g_load_fails_bank = -1;
    CHECK(app_stage(NP_BANK_B, 5U) == NP_OK, "set-up: B v5 is staged");
    for (uint32_t i = 0U; i < NP_BOOT_MAX_ATTEMPTS; i++) {
        CHECK(boot() == (int)NP_BANK_B, "set-up: a trial boot of B v5, never confirmed");
    }
}

/* @verifies REQ-SW02-24#i */
static void test_the_recorded_image_outvotes_a_forged_marker(void)
{
    /* B v4 confirmed and recorded; A holds v5, signed, above the floor, never
     * confirmed and not staged; a forged marker makes A the markers' choice. */
    installed_b_over_a();
    CHECK(record_names(4U), "set-up: the RPMB records B v4");
    put_bank(NP_BANK_A, 5U);
    forge_marker(NP_BANK_A, 1000U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,
          "the recorded image boots: B v4, not the forged marker's A v5");
    CHECK(g_floor == 4U && record_names(4U), "and nothing is raised or recorded for A");

    /* The same unit with the factory's record, which names no image: option C. */
    installed_b_over_a();
    put_bank(NP_BANK_A, 5U);
    forge_marker(NP_BANK_A, 1000U);
    g_has_image = 0;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "with no image recorded, option C follows the markers to A v5 (at the floor)");
}

/* @verifies REQ-SW02-24#i */
/* @verifies REQ-SW02-24#h */
static void test_a_failed_copy_of_the_recorded_image_is_not_preferred(void)
{
    /* B v4 confirmed and recorded.  The same image is staged into A, and its
     * trial there fails, so A holds v4 with a trial-failed record; a forged
     * marker then makes A the markers' choice. */
    installed_b_over_a();
    CHECK(app_stage(NP_BANK_A, 4U) == NP_OK, "set-up: B v4's image staged into A");
    for (uint32_t n = 0U; n < NP_BOOT_MAX_ATTEMPTS; n++) (void)boot();
    CHECK(boot() == (int)NP_BANK_B, "set-up: A's trial fails, B boots");
    forge_marker(NP_BANK_A, 1000U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && !handoff_trial_failed(),
          "the recorded image boots from B, not from A, where its trial failed");
}

/* @verifies REQ-SW02-24#i */
static void test_a_forged_confirmation_cannot_move_the_record(void)
{
    /* Below the floor: a confirmation naming A v3, with A's true hash. */
    installed_b_over_a();
    g_bank = NP_BANK_A;                              /* as if A were running */
    CHECK(np_ota_confirm_boot() == NP_OK && np_ota_confirmation_pending(), "set-up: a confirmation names A v3");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && record_names(4U) && g_floor == 4U,
          "below the floor: B, the recorded image, boots and the record is unchanged");
    CHECK(!np_ota_confirmation_pending(), "and the confirmation is discarded");

    /* At the floor's version, another build: A holds a second signed v4. */
    installed_b_over_a();
    g_build = 1U;
    put_bank(NP_BANK_A, 4U);
    g_bank = NP_BANK_A;
    CHECK(np_ota_confirm_boot() == NP_OK, "set-up: a confirmation names A, a second build of v4");
    power_cycle();
    int b = boot();
    g_build = 0U;
    CHECK(b == (int)NP_BANK_B && record_names(4U) && g_floor == 4U,
          "at the floor's version with another hash: the recorded build boots and stays recorded");
    CHECK(!np_ota_confirmation_pending(), "and the confirmation is discarded, so it cannot block staging");
}

/* @verifies REQ-SW02-24#i */
static void test_a_confirmation_at_the_floor_records_its_image(void)
{
    /* The factory's record (no image) at floor 4, the factory image B v4. */
    reset_world(4U);
    put_bank(NP_BANK_B, 4U);
    np_boot_selector_set_bank(NP_BANK_B);
    CHECK(boot() == (int)NP_BANK_B && !g_has_image, "set-up: B v4 boots, no image recorded");
    g_build = 1U;                                    /* a second build of v4, staged into A */
    CHECK(app_stage(NP_BANK_A, 4U) == NP_OK, "a build at the floor's own version is admitted and staged");
    CHECK(boot() == (int)NP_BANK_A && np_ota_confirm_boot() == NP_OK, "its trial runs and it is confirmed");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && g_floor == 4U && record_names(4U),
          "with no image recorded, it is recorded without the floor rising");
    g_build = 0U;
}

/* @verifies REQ-SW02-24#i */
static void test_a_replaced_recorded_bank_falls_back_and_is_repaired(void)
{
    installed_b_over_a();
    g_bank = NP_BANK_A;                              /* running A after a fallback */
    CHECK(app_stage(NP_BANK_B, 5U) == NP_OK, "set-up: an update to v5 overwrites B, the recorded bank");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "no bank holds the recorded image: option C decides, B v5 (staged) is set aside, A boots below");
    CHECK(record_names(4U), "(the record still names B v4)");
    g_bank = NP_BANK_A;
    update_and_confirm(5U);
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && record_names(5U) && g_floor == 5U,
          "the next confirmation repairs the record");
}

/* @verifies REQ-SW02-24#i */
static void test_an_unreadable_record_writes_nothing(void)
{
    installed_b_over_a();
    put_bank(NP_BANK_A, 5U);
    forge_marker(NP_BANK_A, 1000U);
    g_store_unreadable = 1;
    int raises = g_raises;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "the RPMB cannot be read: the markers choose, as option C with no floor");
    CHECK(g_raises == raises && record_names(4U), "and nothing is written to it");
}

/* @verifies REQ-SW02-24#i */
static void test_the_recorded_image_failing_leaves_option_c(void)
{
    installed_b_over_a();
    int i = alloc_sector(np_emmc_bank_lba(NP_BANK_B));
    g_disk[i].d[5] ^= 0x5AU;                         /* B no longer verifies */
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "the recorded B fails: A v3 boots, reported below the floor (option C)");
    CHECK(record_names(4U) && g_floor == 4U, "and the record is not rewritten for A");
}

/* @verifies REQ-SW02-24#i */
static void test_a_pending_confirmation_is_not_outvoted_by_the_record(void)
{
    /* The cut between the marker and the RPMB write: the record still names
     * A v3 while the application has confirmed B v4. */
    installed_a(3U);
    update_and_confirm(4U);
    CHECK(record_names(3U) && np_ota_confirmation_pending(), "set-up: B confirmed, the record still names A v3");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "the confirmed B boots, not the recorded A");
    CHECK(record_names(4U) && g_floor == 4U && !np_ota_confirmation_pending(),
          "and its hand-over records B v4 with the floor");
}

/* @verifies REQ-SW02-24#i */
static void test_an_unjudged_confirmation_is_pending_too(void)
{
    /* Find the cut that leaves B's marker written and the record still on A v3. */
    int found = 0;
    for (int k = 0; k < 8 && !found; k++) {
        installed_a(3U);
        update_and_confirm(4U);
        power_cycle();
        g_cut_at = k;
        boot_flow();
        found = (marker_bank() == (int)NP_BANK_B && record_names(3U) && np_ota_confirmation_pending());
    }
    CHECK(found, "set-up: a cut between B's marker and the RPMB write");
    power_cycle();
    g_store_fail_next = 1;           /* the confirmation's own read fails, the selection's succeeds */
    CHECK(boot() == (int)NP_BANK_B, "a confirmation not judged counts as pending: the record does not outvote it, B boots");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && record_names(4U) && g_floor == 4U, "and a later boot completes the record");
}

/* @verifies REQ-SW02-24#i */
static void test_an_abandoned_trial_keeps_the_record(void)
{
    installed_a(3U);
    CHECK(app_stage(NP_BANK_B, 4U) == NP_OK, "staged to B");
    for (uint32_t n = 0U; n < NP_BOOT_MAX_ATTEMPTS; n++) (void)boot();
    CHECK(boot() == (int)NP_BANK_A && record_names(3U) && g_floor == 3U,
          "the attempts run out: A boots and the record still names A v3");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "and every later power-up boots A");
}

/* @verifies REQ-SW02-24#h */
static void test_a_failed_trial_is_never_preferred(void)
{
    trial_fails_with_the_stable_bank_below_the_floor();
    CHECK(boot() == (int)NP_BANK_A && !g_ota_pending, "the attempts run out: rolled back to A");
    CHECK(handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR, "A is reported below the floor");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "a cold boot: B v5, at the floor but failed, is not preferred; A boots");
    CHECK(handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR && !handoff_trial_failed(),
          "and is reported below the floor (the hub refuses sessions), not as a failed trial");
    for (int i = 0; i < 2; i++) {
        power_cycle();
        CHECK(boot() == (int)NP_BANK_A, "every later power-up boots A, never the failed B v5");
    }

    /* A new image written into B clears the record with the bank. */
    CHECK(app_stage(NP_BANK_B, 6U) == NP_OK, "a new image, B v6, is staged into B");
    {
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        int clean = 1;
        for (uint32_t c = 0U; c < NP_BANK_TRIAL_FAILED_COPIES; c++) {
            np_emmc_read(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(NP_BANK_B), c), sec, 1U);
            for (uint32_t i = 0U; i < 4U; i++) if (sec[i] != 0xFFU) clean = 0;
        }
        CHECK(clean, "np_ota_write_bank() erased both copies of the trial-failed record with the bank");
    }
    CHECK(boot() == (int)NP_BANK_B, "B v6 gets its own trial");
    CHECK(np_ota_confirm_boot() == NP_OK, "and is confirmed");
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && g_floor == 6U && handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,
          "B v6 boots after a power removal, at the floor");
}

/* @verifies REQ-SW02-24#h */
static void test_a_failed_trial_boots_only_as_the_last_resort(void)
{
    trial_fails_with_the_stable_bank_below_the_floor();
    (void)boot();                                    /* rollback to A */
    {
        int i = alloc_sector(np_emmc_bank_lba(NP_BANK_A));
        g_disk[i].d[5] ^= 0x5AU;                    /* A no longer verifies */
    }
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B, "no other bank verifies: the failed B v5 boots as the last resort");
    CHECK(handoff_trial_failed(), "and the hand-over says it is an image whose trial failed");
    CHECK(handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR, "(it is at the floor)");
}

/* @verifies REQ-SW02-24#h */
static void test_both_copies_of_the_record_lost(void)
{
    trial_fails_with_the_stable_bank_below_the_floor();
    (void)boot();                                    /* rollback to A */
    {
        int i = alloc_sector(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(NP_BANK_B), 0U));
        g_disk[i].d[9] ^= 0x01U;
    }
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A, "one copy damaged: the other holds, A boots");
    {
        int i = alloc_sector(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(NP_BANK_B), 1U));
        g_disk[i].d[9] ^= 0x01U;
    }
    power_cycle();
    /* The residual, as for a marker lost in both copies: with both copies gone
     * the failure is forgotten, and B v5, signed at the floor, is preferred
     * over A below it. It boots with no trial and no flag. */
    CHECK(boot() == (int)NP_BANK_B && !handoff_trial_failed(),
          "both copies damaged: the record is lost, and B v5 is preferred as an untried image (the stated residual)");
}

/* @verifies REQ-SW02-24#h */
static void test_power_cut_at_every_step_of_abandoning_a_trial(void)
{
    trial_fails_with_the_stable_bank_below_the_floor();
    (void)boot();
    int steps = g_steps;
    CHECK(steps >= 3, "abandoning the trial writes both record copies and erases the staged record");

    for (int tear = 0; tear < 2; tear++) {
        for (int k = 0; k <= steps; k++) {
            trial_fails_with_the_stable_bank_below_the_floor();
            g_cut_at = k; g_tear = tear;
            g_steps = 0;
            boot_flow();                               /* the boot the attempts ran out in */
            power_cycle();
            char m[200];
            snprintf(m, sizeof m, "cut at step %d of %d (%s) while the trial is abandoned: A boots, never B v5 untried",
                     k, steps, tear ? "torn" : "clean");
            CHECK(boot() == (int)NP_BANK_A, m);
            power_cycle();
            CHECK(boot() == (int)NP_BANK_A, "and at the power-up after that");
        }
    }
}

/* @verifies REQ-SW02-24#c */
/* @verifies REQ-SW02-24#f */
static void test_the_floor_on_the_trial_paths(void)
{
    /* A candidate below the floor rolls back; the stable bank is at the floor. */
    installed_b_over_a();
    put_bank(NP_BANK_A, 2U);
    {
        np_ota_state_t st;
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        np_image_header_t h;
        memset(&st, 0, sizeof st);
        st.target_bank = (uint8_t)NP_BANK_A;
        np_emmc_read(np_emmc_bank_lba(NP_BANK_A), sec, 1U);
        memcpy(&h, sec, sizeof h);
        memcpy(st.staged_sha256, h.image_sha256, NP_SHA256_SIZE);
        (void)np_ota_write_state(&st);
    }
    np_boot_selector_stage_ota(NP_BANK_A);
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,
          "a candidate below the floor rolls back; B is reported at the floor");

    /* The floor unreadable during a trial: the trial cannot admit, and rolls back. */
    installed_b_over_a();
    CHECK(app_stage(NP_BANK_A, 5U) == NP_OK, "A v5 staged");
    g_store_unreadable = 1;
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_FLOOR_UNKNOWN,
          "floor unreadable at the trial: rolled back to B, reported unknown");

    /* Attempts exhausted with the stable bank below the floor: the stable bank boots, reported below. */
    trial_fails_with_the_stable_bank_below_the_floor();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "attempts exhausted, stable bank below the floor: it boots, reported below");
}

/* @verifies REQ-SW02-24#f */
static void test_the_floor_matrix(void)
{
    /* The floor above both banks: the selected bank boots, reported below. */
    installed_b_over_a();
    g_floor = 9U;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_B && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "floor above both: the markers' choice, B, boots and is reported below");

    /* Mirrored: the markers choose B, below the floor; A is at it. */
    installed_b_over_a();
    put_bank(NP_BANK_A, 6U);
    g_floor = 6U;
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,
          "markers choose B (v4) below the floor 6, A (v6) at it: A boots");

    /* An unsigned bank in place of a load failure. */
    installed_b_over_a();
    {
        int i = alloc_sector(np_emmc_bank_lba(NP_BANK_B));
        g_disk[i].d[5] ^= 0x5AU;
    }
    power_cycle();
    CHECK(boot() == (int)NP_BANK_A && handed_over() == NP_BOOT_IMAGE_BELOW_FLOOR,
          "B unsigned: A boots, reported below");
}

/* @verifies REQ-SW02-24#f */
/* @verifies REQ-SW02-24#h */
static void test_every_boot_follows_the_rule(void)
{
    /* Every combination of: each bank's version against the floor (below, at),
     * each bank signed or not, which bank the markers choose, which bank fails
     * to load (none, A, B), A's image trial-failed or not, the floor readable
     * or not. The rule: a bank that verifies, loads, is at or above the floor
     * and is not a failed trial is booted whenever one exists (with a readable
     * floor); nothing verifiable is left unbooted; the report says "below"
     * exactly when the floor was read and the image handed over is below it;
     * the failed-trial flag is set exactly when a failed image is handed over. */
    int combos = 0, bad = 0;
    for (int va = 0; va < 2; va++) for (int vb = 0; vb < 2; vb++)
    for (int sa = 0; sa < 2; sa++) for (int sb = 0; sb < 2; sb++)
    for (int mk = 0; mk < 2; mk++) for (int lf = 0; lf < 3; lf++)
    for (int fa = 0; fa < 2; fa++) for (int rd = 0; rd < 2; rd++) {
        reset_world(4U);
        uint32_t ver[2] = { va ? 4U : 3U, vb ? 5U : 2U };
        put_bank(NP_BANK_A, ver[0]);
        put_bank(NP_BANK_B, ver[1]);
        forge_marker(mk ? NP_BANK_B : NP_BANK_A, 1U);
        if (fa) {
            uint8_t hs[NP_EMMC_SECTOR_SIZE];
            np_image_header_t h;
            np_emmc_read(np_emmc_bank_lba(NP_BANK_A), hs, 1U);
            memcpy(&h, hs, sizeof h);
            uint8_t r[NP_EMMC_SECTOR_SIZE];
            memset(r, 0, sizeof r);
            uint32_t magic = NP_BANK_TRIAL_FAILED_MAGIC;
            uint16_t fmt = (uint16_t)NP_BANK_TRIAL_FAILED_FORMAT;
            memcpy(r, &magic, 4U); memcpy(r + 4, &fmt, 2U); memcpy(r + 8, h.image_sha256, 32U);
            uint32_t crc = np_crc32(r, NP_BANK_TRIAL_FAILED_CRC_LEN);
            memcpy(r + 40, &crc, 4U);
            int i = alloc_sector(NP_BANK_TRIAL_FAILED_LBA(np_emmc_bank_lba(NP_BANK_A), 0U));
            memcpy(g_disk[i].d, r, sizeof r);
        }
        bool sgn[2] = { sa != 0, sb != 0 };
        for (int b = 0; b < 2; b++) {
            if (!sgn[b]) { int i = alloc_sector(np_emmc_bank_lba((np_bank_t)b)); g_disk[i].d[40] ^= 0x01U; }
        }
        g_load_fails_bank = (lf == 0) ? -1 : lf - 1;
        g_store_unreadable = !rd;
        power_cycle();
        int booted = boot();
        combos++;

        bool boots[2], good[2];
        bool any_boots = false, any_good = false;
        for (int b = 0; b < 2; b++) {
            boots[b] = sgn[b] && g_load_fails_bank != b;
            good[b]  = boots[b] && ver[b] >= 4U && !(b == 0 && fa);
            any_boots |= boots[b]; any_good |= good[b];
        }
        bool ok = true;
        if (any_boots && booted < 0) ok = false;
        if (!any_boots && booted >= 0) ok = false;
        if (rd && any_good && booted >= 0 && !good[booted]) ok = false;
        if (booted >= 0) {
            np_boot_image_floor_t rep = handed_over();
            np_boot_image_floor_t want = !rd ? NP_BOOT_IMAGE_FLOOR_UNKNOWN
                                       : (ver[booted] >= 4U ? NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR : NP_BOOT_IMAGE_BELOW_FLOOR);
            if (rep != want) ok = false;
            if (handoff_trial_failed() != (booted == 0 && fa)) ok = false;
        }
        if (!ok) {
            bad++;
            printf("  rule broken: vA=%u vB=%u sA=%d sB=%d mk=%c loadfail=%d failedA=%d readable=%d -> booted %d\n",
                   ver[0], ver[1], sa, sb, mk ? 'B' : 'A', lf - 1, fa, rd, booted);
        }
    }
    char m[160];
    snprintf(m, sizeof m, "all %d boots follow the rule (preference, report, last resort)", combos);
    CHECK(bad == 0, m);
}

int main(void)
{
    setup_key();
    test_power_removal_after_a_confirmed_update_boots_it();
    test_power_cut_at_every_step_after_the_confirmation();
    test_power_cut_at_every_step_of_a_bank_rewrite();
    test_a_lost_marker_never_selects_an_older_bank();
    test_a_failed_marker_write();
    test_a_confirmation_below_the_floor_commits_nothing();
    test_trial_and_rollback();
    test_an_attempt_the_store_does_not_count_runs_no_trial();
    test_an_uncounted_attempt_with_no_other_signed_bank_takes_the_last_resort();
    test_a_fallback_is_for_this_power_up_only();
    test_a_forged_or_lost_marker_does_not_boot_below_the_floor();
    test_only_a_bank_below_the_floor_boots_and_is_reported();
    test_an_unreadable_floor_boots_as_before();
    test_a_candidate_awaiting_its_trial_is_never_preferred();
    test_the_hand_over_status();
    test_a_failed_read_at_the_hand_over_still_reports_below();
    test_the_hand_over_layout_is_checked();
    test_the_recorded_image_outvotes_a_forged_marker();
    test_a_failed_copy_of_the_recorded_image_is_not_preferred();
    test_the_recorded_image_failing_leaves_option_c();
    test_a_forged_confirmation_cannot_move_the_record();
    test_a_confirmation_at_the_floor_records_its_image();
    test_a_replaced_recorded_bank_falls_back_and_is_repaired();
    test_an_unreadable_record_writes_nothing();
    test_a_pending_confirmation_is_not_outvoted_by_the_record();
    test_an_unjudged_confirmation_is_pending_too();
    test_an_abandoned_trial_keeps_the_record();
    test_a_failed_trial_is_never_preferred();
    test_a_failed_trial_boots_only_as_the_last_resort();
    test_both_copies_of_the_record_lost();
    test_power_cut_at_every_step_of_abandoning_a_trial();
    test_the_floor_on_the_trial_paths();
    test_the_floor_matrix();
    test_every_boot_follows_the_rule();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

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
void      np_boot_selector_set_bank(np_bank_t b) { if (!g_power_gone) g_bank = b; }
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
static uint32_t g_floor;
static int      g_raises;

np_status_t np_rollback_store_read(uint32_t *floor) { *floor = g_floor; return NP_OK; }
np_status_t np_rollback_store_raise(uint32_t floor)
{
    int torn;
    if (!step_allowed(&torn)) return NP_ERR_ROLLBACK_STORE;
    g_raises++;
    if (floor > g_floor) g_floor = floor;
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

static void image_bytes(uint32_t version, uint8_t img[CUT_IMG_LEN])
{
    for (uint32_t i = 0U; i < CUT_IMG_LEN; i++) img[i] = (uint8_t)(i * 7U + 3U + version * 13U);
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
        if (ret == NP_ERR_MAX_ATTEMPTS) { if (verify_bank(b) == NP_OK) (void)load(b); return; }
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
}

static void reset_world(uint32_t floor)
{
    memset(g_disk, 0, sizeof(g_disk));
    g_floor = floor; g_raises = 0;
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
    test_a_fallback_is_for_this_power_up_only();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

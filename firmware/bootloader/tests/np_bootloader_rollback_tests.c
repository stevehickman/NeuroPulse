/*
 * NeurOne Bootloader — firmware anti-rollback, host tests (OI-PRIV-32, NP-PRIV-ANALYSIS-004 Finding M5)
 * Requirement: REQ-SW02-15 (NP-SW-001 §5.2.2)
 *
 * Built twice from this one file:
 *
 *   np_bootloader_rollback_tests   the REAL np_ota.c (application side) and
 *     np_ota_boot.c (bootloader side: the boot trial, USB DFU's floor check,
 *     the raise from a confirmation and the hand-over), np_rollback.c and the
 *     real np_signature.c Ed25519 verifier, against:
 *       - a sparse in-memory eMMC (np_emmc_* below),
 *       - an in-memory SNVS boot selector (np_boot_selector_* below),
 *       - an in-memory rollback-floor store that counts every call
 *         (np_rollback_store_* below), standing in for the RPMB store
 *         (np_bootloader_rpmb_tests runs the real one),
 *       - an in-memory hand-over block (np_boot_handoff_slot below).
 *
 *   np_bootloader_ota_app_tests (NP_OTA_APP_ONLY)   np_ota.c alone, with no
 *     floor store, no np_rollback.c, no np_ota_boot.c and no RPMB key source
 *     linked. That it LINKS is the proof that the application-side OTA code
 *     calls nothing that reads or raises the floor (REQ-SW02-15 (d)); the
 *     tests it runs are the application-side ones.
 *
 * The full build also carries the bank-selection tests of OI-NVRAM-32
 * (REQ-SW02-24): the commit markers np_ota_boot.c writes into each bank's last
 * sector and np_ota_boot_select_bank() reads after a simulated cable pull.
 *
 * Images are signed with Monocypher under the test key in
 * np_bootloader_test_key.h, the np_bootloader_app_image_tests pattern.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_types.h"
#include "np_bootloader_fake_emmc.h"
#include "np_config.h"
#include "np_emmc.h"
#include "np_boot_selector.h"
#include "np_ota.h"
#include "np_boot_handoff.h"
#ifndef NP_OTA_APP_ONLY
#include "np_rollback.h"
#include "np_rollback_store.h"
#endif
#include "np_bank_commit.h"   /* NP_OTA_RECORD_LBA, both builds (OI-NVRAM-33) */
#include "np_signature.h"
#include "monocypher-ed25519.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── Sparse fake eMMC: unwritten sectors read as erased (0xFF) ────────────── */
static struct { int used; uint32_t lba; uint8_t d[NP_EMMC_SECTOR_SIZE]; } g_disk[FAKE_SECTORS];

static int find_sector(uint32_t lba)
{
    for (uint32_t i = 0U; i < FAKE_SECTORS; i++) {
        if (g_disk[i].used && g_disk[i].lba == lba) return (int)i;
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

/* Power-cut and write-failure model (OI-NVRAM-32 review, PR #1500):
 *   g_cut_at > 0: the g_cut_at-th write or erase from now is the one the power
 *     dies in. A write is TORN (its first 8 bytes land, the rest of the sector
 *     keeps its old bytes); an erase does not happen. After it the unit is dead
 *     (g_dead): nothing more is written, to the eMMC or to the floor store,
 *     until power_cycle().
 *   g_fail_lo..g_fail_hi: writes to these LBAs fail and change nothing. */
static uint32_t g_writes;
static uint32_t g_cut_at;
static int      g_dead;
static uint32_t g_fail_lo = 1U, g_fail_hi = 0U;

/* True if this write or erase may proceed; handles the cut. `torn` says the
 * cut falls on it. */
static int write_event(int *torn)
{
    *torn = 0;
    if (g_dead) return 0;
    g_writes++;
    if (g_cut_at != 0U && g_writes == g_cut_at) { g_dead = 1; *torn = 1; }
    return 1;
}

static void power_cycle(void) { g_dead = 0; g_cut_at = 0U; g_writes = 0U; }

np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    const uint8_t *p = buf;
    int torn = 0;
    if (lba <= g_fail_hi && lba + count > g_fail_lo) return NP_ERR_EMMC_WRITE;
    if (!write_event(&torn)) return NP_ERR_EMMC_WRITE;
    for (uint32_t s = 0U; s < count; s++) {
        int i = find_sector(lba + s);
        if (i < 0) {
            for (uint32_t k = 0U; k < FAKE_SECTORS; k++) { if (!g_disk[k].used) { i = (int)k; break; } }
            if (i < 0) return NP_ERR_EMMC_WRITE;
            g_disk[i].used = 1; g_disk[i].lba = lba + s;
            memset(g_disk[i].d, 0xFF, NP_EMMC_SECTOR_SIZE);   /* an unwritten sector reads erased */
        }
        if (torn) {
            if (s == 0U) memcpy(g_disk[i].d, p, TEAR_BYTES);   /* the rest keeps its old bytes */
            break;
        }
        memcpy(g_disk[i].d, p + s * NP_EMMC_SECTOR_SIZE, NP_EMMC_SECTOR_SIZE);
    }
    return torn ? NP_ERR_EMMC_WRITE : NP_OK;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    return np_emmc_write(lba, buf, count);
}

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    int torn = 0;
    if (!write_event(&torn) || torn) return NP_ERR_EMMC_WRITE;
    for (uint32_t i = 0U; i < FAKE_SECTORS; i++) {
        if (g_disk[i].used && g_disk[i].lba >= lba && (g_disk[i].lba - lba) < count) g_disk[i].used = 0;
    }
    return NP_OK;
}

/* ── Fake SNVS boot selector ──────────────────────────────────────────────── */
static np_bank_t g_bank;
static uint8_t   g_attempts;
static int       g_ota_pending;
static int       g_rolled_back;

np_bank_t np_boot_selector_get_bank(void) { return g_bank; }
static int g_bank_unknown;   /* a tamper cleared the store (REQ-SW02-28 (c)) */
bool      np_boot_selector_running_bank(np_bank_t *b) { if (g_bank_unknown) return false; *b = g_bank; return true; }
np_bank_t np_boot_selector_other_bank(np_bank_t b) { return (b == NP_BANK_A) ? NP_BANK_B : NP_BANK_A; }
uint8_t   np_boot_selector_get_attempts(void) { return g_attempts; }
bool      np_boot_selector_inc_attempts(void) { g_attempts++; return true; }
void      np_boot_selector_clear_ota_pending(void) { g_ota_pending = 0; g_attempts = 0U; }
void      np_boot_selector_stage_ota(np_bank_t t) { g_bank = t; g_ota_pending = 1; g_attempts = 0U; }
void      np_boot_selector_confirm_boot(void) { g_ota_pending = 0; g_attempts = 0U; }
bool      np_boot_selector_ota_pending(void) { return g_ota_pending != 0; }
bool      np_boot_selector_dfu_forced(void) { return false; }
void      np_boot_selector_clear_dfu_forced(void) { }
void      np_boot_selector_rollback(np_bank_t stable) { g_bank = stable; g_ota_pending = 0; g_attempts = 0U; g_rolled_back = 1; }
void      np_boot_selector_set_bank(np_bank_t b) { g_bank = b; }

/* ── Fake hand-over block ─────────────────────────────────────────────────── */
static np_boot_handoff_t g_handoff;
np_boot_handoff_t *np_boot_handoff_slot(void) { return &g_handoff; }

#ifndef NP_OTA_APP_ONLY
/* ── Fake rollback-floor store: counts every call, in order ──────────────── */
static uint32_t g_floor;
static int      g_store_readable;
static int      g_raise_fails;
static int      g_reads, g_raises, g_wipes;
static int      g_calls;            /* every store call, any kind */
static int      g_last_wipe_call;   /* g_calls at the last wipe   */
static int      g_last_use_call;    /* g_calls at the last read/raise */

np_status_t np_rollback_store_read(uint32_t *floor)
{
    g_reads++; g_last_use_call = ++g_calls;
    if (!g_store_readable) return NP_ERR_ROLLBACK_STORE;
    *floor = g_floor;
    return NP_OK;
}

np_status_t np_rollback_store_raise(uint32_t floor)
{
    int torn = 0;
    g_last_use_call = ++g_calls;
    if (!g_store_readable || g_raise_fails) return NP_ERR_ROLLBACK_STORE;
    /* An RPMB authenticated write is all or nothing: a cut on it leaves the old floor. */
    if (!write_event(&torn) || torn) return NP_ERR_ROLLBACK_STORE;
    g_raises++;
    if (floor > g_floor) g_floor = floor;   /* the contract: never lowered */
    return NP_OK;
}

static int      g_has_image;
static uint8_t  g_image[32];

np_status_t np_rollback_store_read_image(uint32_t *floor, bool *has_image, uint8_t image[32])
{
    np_status_t ret = np_rollback_store_read(floor);
    if (ret != NP_OK) return ret;
    *has_image = g_has_image != 0;
    memcpy(image, g_image, 32U);
    return NP_OK;
}

np_status_t np_rollback_store_commit_image(uint32_t version, const uint8_t image[32])
{
    int torn = 0;
    g_last_use_call = ++g_calls;
    if (!g_store_readable || g_raise_fails) return NP_ERR_ROLLBACK_STORE;
    if (version < g_floor) return NP_ERR_ROLLBACK;
    if (version == g_floor && g_has_image && memcmp(g_image, image, 32U) == 0) return NP_OK;
    if (!write_event(&torn) || torn) return NP_ERR_ROLLBACK_STORE;
    g_raises++;
    g_floor = version;
    g_has_image = 1;
    memcpy(g_image, image, 32U);
    return NP_OK;
}

void np_rollback_store_wipe(void) { g_wipes++; g_last_wipe_call = ++g_calls; }
#endif

/* ── Signed test images ───────────────────────────────────────────────────── */
#define IMG_LEN 700U   /* spans two sectors, so the streaming hash crosses one */
static uint8_t g_sk[64];
static uint8_t g_img[IMG_LEN];

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8U); p[2] = (uint8_t)(v >> 16U); p[3] = (uint8_t)(v >> 24U);
}

static void make_header(np_image_header_t *h, uint32_t version)
{
    uint8_t msg[40];
    memset(h, 0, sizeof(*h));
    h->magic = NP_IMAGE_MAGIC;
    h->version = version;
    h->image_size = IMG_LEN;
    h->header_crc32 = np_crc32((const uint8_t *)h, 12U);
    np_sha256(g_img, IMG_LEN, h->image_sha256);
    memcpy(msg, h->image_sha256, 32U);
    le32(&msg[32], version);
    le32(&msg[36], IMG_LEN);
    crypto_ed25519_sign(h->signature, g_sk, msg, sizeof(msg));
}

/* Write header + image at `lba`, the layout of Scratch and of a bank. */
static void put_image(uint32_t lba, const np_image_header_t *h)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    memset(sec, 0, sizeof(sec));
    memcpy(sec, h, sizeof(*h));
    np_emmc_write(lba, sec, 1U);
    for (uint32_t off = 0U, s = 1U; off < IMG_LEN; off += NP_EMMC_SECTOR_SIZE, s++) {
        uint32_t n = (IMG_LEN - off < NP_EMMC_SECTOR_SIZE) ? IMG_LEN - off : NP_EMMC_SECTOR_SIZE;
        memset(sec, 0, sizeof(sec));
        memcpy(sec, g_img + off, n);
        np_emmc_write(lba + s, sec, 1U);
    }
}

static void stage_scratch(uint32_t version)
{
    np_image_header_t h;
    make_header(&h, version);
    put_image(NP_SCRATCH_LBA_START, &h);
}

/* Put a signed image of `version` in `bank` (an installed bank). */
static void put_bank(np_bank_t bank, uint32_t version)
{
    np_image_header_t h;
    make_header(&h, version);
    put_image(np_emmc_bank_lba(bank), &h);
}

static void reset_world(uint32_t floor)
{
    memset(g_disk, 0, sizeof(g_disk));
    memset(&g_handoff, 0, sizeof(g_handoff));
    g_bank = NP_BANK_A; g_attempts = 0U; g_ota_pending = 0; g_rolled_back = 0;
    power_cycle(); g_fail_lo = 1U; g_fail_hi = 0U;
#ifndef NP_OTA_APP_ONLY
    g_floor = floor; g_store_readable = 1; g_raise_fails = 0;
    g_reads = 0; g_raises = 0; g_wipes = 0; g_calls = 0; g_last_wipe_call = 0; g_last_use_call = 0;
    g_has_image = 0; memset(g_image, 0, sizeof(g_image));
#endif
    /* What the bootloader would have handed over at the boot that led here. */
    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, floor);
}

/* Read the running bank's OTA record primary as raw bytes (OI-NVRAM-33). */
static void read_ota_sector(np_ota_state_t *r)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_emmc_read(NP_OTA_RECORD_LBA(np_emmc_bank_lba(g_bank), 0U), sec, 1U);   /* the running bank's record */
    memcpy(r, sec, sizeof(*r));
}

#ifndef NP_OTA_APP_ONLY
/* What np_main.c's load_and_jump() does with a bank once it has staged it:
 * the header it hands np_ota_boot_handover() is re-authenticated (here, the
 * signature over the header; the staged-copy hash is
 * np_bootloader_app_image_tests' subject). */
static np_status_t boot_bank(np_bank_t bank)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), sec, 1U);
    memcpy(&h, sec, sizeof(h));
    if (np_signature_verify(&h, NULL) != NP_OK) return NP_ERR_BAD_SIGNATURE;
    return np_ota_boot_handover(bank, &h);
}
#endif

static void setup_key(void)
{
    uint8_t seed[32], pk[32];
    for (uint32_t i = 0U; i < 32U; i++) seed[i] = (uint8_t)(NP_FW_TEST_SEED_FIRST + i);
    crypto_ed25519_key_pair(g_sk, pk, seed);
    for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] = (uint8_t)(i * 7U + 3U);
    if (memcmp(pk, NP_FW_PUBLIC_KEY, 32U) != 0) {
        printf("FAIL: test seed does not derive the key compiled into np_signature.c\n");
        g_fail++;
    }
}

/* ── Tests: application side (both builds) ───────────────────────────────── */

/* @verifies REQ-SW02-15#e */
static void test_app_check_uses_the_handed_over_floor(void)
{
    reset_world(10U);
    stage_scratch(9U);
    CHECK(np_ota_verify_scratch() == NP_ERR_ROLLBACK,
          "app verify: a signed image below the handed-over floor is refused (advisory)");
    stage_scratch(10U);
    CHECK(np_ota_verify_scratch() == NP_OK, "app verify: a signed image at the handed-over floor passes");

    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_UNREADABLE, 0U);
    CHECK(np_ota_verify_scratch() == NP_ERR_ROLLBACK_STORE,
          "app verify: when the bootloader could not read the floor, every image is refused");

    memset(&g_handoff, 0, sizeof(g_handoff));
    CHECK(np_ota_verify_scratch() == NP_ERR_ROLLBACK_STORE,
          "app verify: a hand-over block never written is no floor, not floor 0");

    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, 3U);
    g_handoff.floor = 0U;   /* torn or tampered: the check word no longer holds */
    CHECK(np_ota_verify_scratch() == NP_ERR_ROLLBACK_STORE,
          "app verify: a hand-over block whose check word fails is no floor");
}

/* A tamper cleared the store while bank B was running. np_boot_selector_get_bank()
 * then says A, and a confirmation of A would commit an image that is not the one
 * found healthy. */
/* @verifies REQ-SW02-28#c */
static void test_nothing_is_confirmed_when_the_running_bank_is_not_known(void)
{
    reset_world(4U);
    put_bank(NP_BANK_A, 5U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_A;
    g_bank_unknown = 1;
    CHECK(np_ota_confirm_boot() != NP_OK, "confirming is refused");
    CHECK(!np_ota_confirmation_pending(), "and no bank is recorded as confirmed");
    g_bank_unknown = 0;
    CHECK(np_ota_confirm_boot() == NP_OK && np_ota_confirmation_pending(), "with the bank known it is recorded");
}

/* @verifies REQ-SW02-15#c */
static void test_confirmation_is_a_record_with_no_version(void)
{
    np_ota_state_t r;
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    CHECK(np_ota_confirm_boot() == NP_OK, "confirmation is recorded");
    read_ota_sector(&r);
    CHECK(r.magic == NP_OTA_CONFIRMED_MAGIC && r.target_bank == (uint8_t)NP_BANK_B,
          "the record is a confirmation naming the running bank");
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(NP_BANK_B), sec, 1U);
    memcpy(&h, sec, sizeof(h));
    CHECK(memcmp(r.staged_sha256, h.image_sha256, NP_SHA256_SIZE) == 0,
          "the record carries the running bank's header SHA-256");
    CHECK(r.boot_attempts == 0U && r.reserved == 0U,
          "the record carries no version or other number for the bootloader to trust");
    CHECK(np_ota_confirmation_pending(), "the confirmation is pending until the bootloader acts on it");
    CHECK(!g_ota_pending, "OTA_PENDING is cleared");
    CHECK(np_ota_confirm_boot() == NP_OK && np_ota_confirmation_pending(), "confirming again is harmless");
}

/* @verifies REQ-SW02-15#c */
static void test_staging_is_refused_while_a_confirmation_is_pending(void)
{
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    stage_scratch(8U);
    CHECK(np_ota_verify_scratch() == NP_OK && np_ota_write_bank(NP_BANK_A) == NP_OK,
          "a newer image verifies and is written to the other bank");
    CHECK(np_ota_stage_swap(NP_BANK_A) == NP_ERR_OTA_CONFIRM_PENDING && !g_ota_pending,
          "it is not staged over a confirmation the bootloader has not acted on (the raise would be lost)");
}

#ifndef NP_OTA_APP_ONLY
/* ── Tests: bootloader side (full build only) ─────────────────────────────── */

/* @verifies REQ-SW02-15#a */
static void test_rule_boundaries(void)
{
    CHECK(np_rollback_version_ok(5U, 5U), "a version equal to the floor is admitted (reinstall)");
    CHECK(np_rollback_version_ok(6U, 5U), "a version above the floor is admitted");
    CHECK(!np_rollback_version_ok(4U, 5U), "a version one below the floor is refused");
    CHECK(np_rollback_version_ok(0U, 0U), "floor 0 admits version 0");
    CHECK(!np_rollback_version_ok(0U, 0xFFFFFFFFU), "the top floor refuses version 0");
    CHECK(np_rollback_version_ok(0xFFFFFFFFU, 0xFFFFFFFFU), "the top version meets the top floor");
}

/* @verifies REQ-SW02-15#a */
static void test_dfu_path_refuses_older_signed_image(void)
{
    reset_world(0x00020000U);
    stage_scratch(0x00010005U);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK,
          "DFU verify: a correctly signed image below the floor is refused with NP_ERR_ROLLBACK");

    reset_world(0x00020000U);
    stage_scratch(0x00020000U);
    CHECK(np_ota_bl_verify_scratch() == NP_OK, "DFU verify: a signed image at the floor is admitted");

    reset_world(0x00020000U);
    stage_scratch(0x00020001U);
    CHECK(np_ota_bl_verify_scratch() == NP_OK, "DFU verify: a signed image above the floor is admitted");

    /* The bootloader's check reads the store, not the hand-over block. */
    reset_world(0x00020000U);
    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, 0U);
    stage_scratch(0x00010005U);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK,
          "DFU verify: a hand-over block lowered to 0 does not admit an older image");
}

/* @verifies REQ-SW02-15#a */
static void test_version_is_trusted_only_under_the_signature(void)
{
    /* Sign version 1, then raise the header's version past the floor and fix
     * the CRC: the version is covered by the signature, so this is refused as
     * a bad signature and never reaches the floor check as "new enough". */
    np_image_header_t h;
    reset_world(5U);
    make_header(&h, 1U);
    h.version = 99U;
    h.header_crc32 = np_crc32((const uint8_t *)&h, 12U);
    put_image(NP_SCRATCH_LBA_START, &h);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_BAD_SIGNATURE,
          "a header whose version was raised after signing fails the signature, not the floor");
    CHECK(np_ota_verify_scratch() == NP_ERR_BAD_SIGNATURE, "the application path refuses it the same way");
}

/* @verifies REQ-SW02-15#b */
static void test_unreadable_floor_refuses_every_image(void)
{
    reset_world(0U);
    g_store_readable = 0;
    stage_scratch(0xFFFFFFFFU);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK_STORE,
          "DFU verify: with the floor unreadable even the highest signed version is refused");
    CHECK(np_rollback_admit(0U) == NP_ERR_ROLLBACK_STORE, "admit fails closed on an unreadable store");
}

/* @verifies REQ-SW02-15#a */
static void test_boot_trial_rolls_back_a_staged_bank_below_the_floor(void)
{
    /* A bank written below the floor by any means (not through the scratch
     * check) is not booted: the bootloader's trial refuses it and rolls back. */
    np_bank_t boot = NP_BANK_A;
    reset_world(10U);
    put_bank(NP_BANK_B, 9U);
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(np_ota_handle_boot_verification(&boot) == NP_ERR_ROLLBACK,
          "boot trial: a signed staged bank below the floor returns NP_ERR_ROLLBACK");
    CHECK(boot == NP_BANK_A && g_rolled_back && g_bank == NP_BANK_A,
          "boot trial: the selector is rolled back to the stable bank and it is the bank booted");

    /* An application that lowered the hand-over copy changes nothing. */
    reset_world(10U);
    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, 0U);
    put_bank(NP_BANK_B, 9U);
    np_boot_selector_stage_ota(NP_BANK_B);
    boot = NP_BANK_A;
    CHECK(np_ota_handle_boot_verification(&boot) == NP_ERR_ROLLBACK && boot == NP_BANK_A,
          "boot trial: a hand-over block lowered to 0 does not get a bank below the floor booted");

    reset_world(10U);
    put_bank(NP_BANK_B, 10U);
    np_boot_selector_stage_ota(NP_BANK_B);
    boot = NP_BANK_A;
    CHECK(np_ota_handle_boot_verification(&boot) == NP_OK && boot == NP_BANK_B && !g_rolled_back,
          "boot trial: a signed staged bank at the floor is booted");
}

/* @verifies REQ-SW02-15#b */
static void test_boot_trial_with_unreadable_floor_rolls_back(void)
{
    np_bank_t boot = NP_BANK_A;
    reset_world(0U);
    g_store_readable = 0;
    put_bank(NP_BANK_B, 3U);
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(np_ota_handle_boot_verification(&boot) == NP_ERR_ROLLBACK_STORE && boot == NP_BANK_A && g_rolled_back,
          "boot trial: an unreadable floor refuses the candidate and rolls back");
}

/* @verifies REQ-SW02-15#d */
static void test_application_path_never_calls_the_store(void)
{
    reset_world(4U);
    put_bank(NP_BANK_A, 4U);
    stage_scratch(7U);
    CHECK(np_ota_verify_scratch() == NP_OK, "app: verify");
    CHECK(np_ota_write_bank(NP_BANK_B) == NP_OK, "app: write");
    CHECK(np_ota_stage_swap(NP_BANK_B) == NP_OK, "app: stage");
    g_bank = NP_BANK_B;
    CHECK(np_ota_confirm_boot() == NP_OK, "app: confirm");
    CHECK(g_calls == 0 && g_reads == 0 && g_raises == 0 && g_wipes == 0,
          "no application-side OTA call reads, raises or touches the floor store");
    CHECK(g_floor == 4U, "the floor is unchanged until the bootloader acts");
}

/* @verifies REQ-SW02-15#c */
static void test_confirm_then_reboot_raises_to_the_booted_banks_signed_version(void)
{
    np_ota_state_t r;
    reset_world(4U);
    put_bank(NP_BANK_A, 4U);
    stage_scratch(7U);
    CHECK(np_ota_verify_scratch() == NP_OK && np_ota_write_bank(NP_BANK_B) == NP_OK &&
          np_ota_stage_swap(NP_BANK_B) == NP_OK, "a newer image is verified, written and staged");
    CHECK(g_floor == 4U && g_raises == 0, "staging does not raise the floor, so a failed trial can still roll back");

    np_bank_t boot = NP_BANK_A;
    CHECK(np_ota_handle_boot_verification(&boot) == NP_OK && boot == NP_BANK_B, "the candidate passes its trial");
    CHECK(boot_bank(NP_BANK_B) == NP_OK, "the trial boot's hand-over (nothing confirmed yet)");
    CHECK(g_floor == 4U && g_raises == 0, "neither the trial nor its hand-over raises the floor");

    CHECK(np_ota_confirm_boot() == NP_OK && g_floor == 4U, "confirmation records, and raises nothing");

    /* Reset. OTA_PENDING is clear, so this is a normal boot of bank B. */
    CHECK(boot_bank(NP_BANK_B) == NP_OK, "the next boot's hand-over succeeds");
    CHECK(g_floor == 7U, "the bootloader raised the floor to the booted bank's signed version");
    read_ota_sector(&r);
    CHECK(r.magic != NP_OTA_CONFIRMED_MAGIC, "the confirmation is erased once acted on");
    uint32_t handed = 0U;
    CHECK(np_boot_handoff_floor(&g_handoff, &handed) && handed == 7U,
          "the floor handed to the application is the raised one");

    stage_scratch(4U);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK && np_ota_verify_scratch() == NP_ERR_ROLLBACK,
          "the replaced release is refused once the newer one is confirmed");
}

/* @verifies REQ-SW02-15#c */
static void test_application_supplied_numbers_are_ignored(void)
{
    np_ota_state_t r;
    /* A lying application writes a confirmation stuffed with large numbers
     * and a hand-over block claiming floor 99: the raise is to the signed
     * version of the bank booted, 7, and nothing else. */
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    read_ota_sector(&r);
    r.boot_attempts = 0xFFU; r.reserved = 0xFFFFU;
    r.crc32 = np_crc32((const uint8_t *)&r, sizeof(r) - sizeof(r.crc32));
    {
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        memset(sec, 0, sizeof sec);
        memcpy(sec, &r, sizeof r);
        np_emmc_write(NP_OTA_RECORD_LBA(np_emmc_bank_lba(g_bank), 0U), sec, 1U);
    }
    np_boot_handoff_seal(&g_handoff, NP_BOOT_HANDOFF_FLOOR_READ, 99U);
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U,
          "the floor rises to the booted bank's signed version, never to a number the application wrote");

    /* A confirmation naming a hash that is not the booted image's (say, a
     * newer signed release the application holds but is not running). */
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    read_ota_sector(&r);
    np_image_header_t newer;
    for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] ^= 0x5AU;
    make_header(&newer, 50U);
    for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] ^= 0x5AU;
    memcpy(r.staged_sha256, newer.image_sha256, NP_SHA256_SIZE);
    r.crc32 = np_crc32((const uint8_t *)&r, sizeof(r) - sizeof(r.crc32));
    {
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        memset(sec, 0, sizeof sec);
        memcpy(sec, &r, sizeof r);
        np_emmc_write(NP_OTA_RECORD_LBA(np_emmc_bank_lba(g_bank), 0U), sec, 1U);
    }
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 4U && g_raises == 0,
          "a confirmation for an image that is not the one booted raises nothing");
}

/* @verifies REQ-SW02-15#c */
static void test_power_loss_between_confirmation_and_raise(void)
{
    np_ota_state_t r;
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    /* Power lost before any boot acted on it: the record is on the eMMC. */
    CHECK(np_ota_confirmation_pending(), "the confirmation survives the power loss (it is in the bank's tail)");
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U, "the next boot of the confirmed bank raises the floor");

    /* Power lost after the raise but before the record was erased: the next
     * boot repeats the raise, which is then nothing to do. */
    read_ota_sector(&r);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();          /* the same record, back on the eMMC */
    int raises = g_raises;
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U && g_raises == raises,
          "a repeated raise writes nothing and leaves the floor as it was");
    CHECK(!np_ota_confirmation_pending(), "and the record is erased");

    /* A torn write of the confirmation (bad CRC) is not a confirmation. */
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    {
        /* Torn while being written: the primary damaged, the mirror not yet
         * written (still erased, as np_ota_write_bank() left it). */
        uint8_t sec[NP_EMMC_SECTOR_SIZE];
        uint32_t base = np_emmc_bank_lba(NP_BANK_B);
        np_emmc_read(NP_OTA_RECORD_LBA(base, 0U), sec, 1U);
        sec[20] ^= 0x01U;
        np_emmc_write(NP_OTA_RECORD_LBA(base, 0U), sec, 1U);
        memset(sec, 0, sizeof sec);
        np_emmc_write(NP_OTA_RECORD_LBA(base, 1U), sec, 1U);
    }
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 4U && g_raises == 0,
          "a torn confirmation raises nothing; the floor stays where it was");
}

/* @verifies REQ-SW02-15#c */
static void test_rollback_to_the_other_bank_before_the_raise(void)
{
    reset_world(4U);
    put_bank(NP_BANK_A, 4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    /* B is not booted next (its header failed, or a cable pull reset the
     * selector to A): the bootloader hands over to A. */
    CHECK(boot_bank(NP_BANK_A) == NP_OK, "the other bank boots");
    CHECK(g_floor == 4U && g_raises == 0, "nothing is raised for a bank that was not booted");
    /* B still holds the signed image the record names, so the record is kept
     * (OI-NVRAM-32 review, PR #1500, P3): a later boot of B acts on it. */
    CHECK(np_ota_confirmation_pending(), "the confirmation, which B could still honour, is kept");
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U && !np_ota_confirmation_pending(),
          "a later boot of B raises the floor to B's version and clears it");

    /* A confirmation whose bank no longer holds a signed image is erased. */
    reset_world(4U);
    put_bank(NP_BANK_A, 4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    np_emmc_erase(np_emmc_bank_lba(NP_BANK_B), 4U);
    CHECK(boot_bank(NP_BANK_A) == NP_OK && g_floor == 4U && !np_ota_confirmation_pending(),
          "a confirmation for a bank with no signed image left raises nothing and is erased");
}

/* @verifies REQ-SW02-15#c */
static void test_a_raise_that_fails(void)
{
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    g_raise_fails = 1;
    CHECK(boot_bank(NP_BANK_B) == NP_ERR_ROLLBACK_STORE, "the failed raise is reported");
    CHECK(g_floor == 4U, "the floor is unchanged, never lowered");
    uint32_t handed = 0U;
    CHECK(np_boot_handoff_floor(&g_handoff, &handed) && handed == 4U,
          "the application is handed the floor as it stands");
    CHECK(np_ota_confirmation_pending(), "the confirmation is kept for the next boot");
    stage_scratch(5U);
    CHECK(np_ota_verify_scratch() == NP_OK && np_ota_write_bank(NP_BANK_A) == NP_OK &&
          np_ota_stage_swap(NP_BANK_A) == NP_ERR_OTA_CONFIRM_PENDING,
          "an image older than the confirmed one cannot be staged over the kept confirmation");

    g_raise_fails = 0;
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U && !np_ota_confirmation_pending(),
          "the next boot with a working store raises the floor");

    /* An unreadable store: nothing raised, nothing admitted, no floor handed over. */
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    g_store_readable = 0;
    CHECK(boot_bank(NP_BANK_B) == NP_ERR_ROLLBACK_STORE && g_floor == 4U, "an unreadable store raises nothing");
    CHECK(!np_boot_handoff_floor(&g_handoff, &handed), "and no floor is handed over");
    stage_scratch(9U);
    CHECK(np_ota_verify_scratch() == NP_ERR_ROLLBACK_STORE && np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK_STORE,
          "so every image is refused, by the application's advisory check and by the bootloader's");
}

/* @verifies REQ-SW02-15#c */
static void test_record_left_behind_after_the_bank_changes(void)
{
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    /* Bank B is rewritten (recovery DFU, or any other writer) before a boot
     * acts on the confirmation: same bank, another image. */
    put_bank(NP_BANK_A, 4U);
    for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] ^= 0xA5U;
    put_bank(NP_BANK_B, 9U);
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 4U && g_raises == 0,
          "a confirmation whose hash is not the booted image's raises nothing, though the bank is the same");
    for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] ^= 0xA5U;
    CHECK(!np_ota_confirmation_pending(), "and is erased");
}

/* @verifies REQ-SW02-15#c */
static void test_floor_is_never_lowered(void)
{
    reset_world(20U);
    CHECK(np_rollback_commit(19U) == NP_OK && g_floor == 20U && g_raises == 0,
          "committing a version below the floor leaves it unchanged and writes nothing");
    CHECK(np_rollback_commit(20U) == NP_OK && g_floor == 20U && g_raises == 0,
          "committing the floor itself writes nothing");
    CHECK(np_rollback_commit(21U) == NP_OK && g_floor == 21U && g_raises == 1,
          "committing a higher version raises it");

    /* A confirmed, running image whose signed version is below the floor. */
    reset_world(20U);
    put_bank(NP_BANK_A, 12U);
    g_bank = NP_BANK_A;
    (void)np_ota_confirm_boot();
    CHECK(boot_bank(NP_BANK_A) == NP_OK && g_floor == 20U,
          "acting on a confirmation of an image below the floor does not lower it");
}

/* @verifies REQ-SW02-15#c */
static void test_dfu_settles_a_pending_confirmation_before_staging(void)
{
    reset_world(4U);
    put_bank(NP_BANK_A, 4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    /* Recovery DFU entered before any boot acted on the confirmation. */
    CHECK(np_ota_bl_settle_confirmation() == NP_OK && g_floor == 7U && !np_ota_confirmation_pending(),
          "DFU raises the floor from the pending confirmation, to the recorded bank's signed version");
    stage_scratch(5U);
    CHECK(np_ota_bl_verify_scratch() == NP_ERR_ROLLBACK, "an image older than the confirmed one is then refused");
    stage_scratch(8U);
    CHECK(np_ota_bl_verify_scratch() == NP_OK && np_ota_write_bank(NP_BANK_A) == NP_OK &&
          np_ota_stage_swap(NP_BANK_A) == NP_OK, "a newer one is admitted and staged");

    /* A confirmation naming a bank that no longer holds a signed image. */
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    np_emmc_erase(np_emmc_bank_lba(NP_BANK_B), 4U);
    CHECK(np_ota_bl_settle_confirmation() == NP_OK && g_floor == 4U && !np_ota_confirmation_pending(),
          "a confirmation for a bank with no signed image raises nothing and is erased");
}

/* @verifies REQ-SW02-15#f */
static void test_handover_wipes_the_key_state_last(void)
{
    reset_world(4U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    CHECK(boot_bank(NP_BANK_B) == NP_OK, "a hand-over that raises the floor");
    CHECK(g_wipes == 1 && g_last_wipe_call > g_last_use_call,
          "the hand-over wipes the store's key state once, after its last read or raise");

    reset_world(4U);
    g_store_readable = 0;
    put_bank(NP_BANK_A, 4U);
    (void)boot_bank(NP_BANK_A);
    CHECK(g_wipes == 1 && g_last_wipe_call > g_last_use_call, "and on a hand-over whose store failed");
}

/* ── Bank selection across a power removal (OI-NVRAM-32, REQ-SW02-24) ────── */

/* A power removal: SNVS_LPGPR0 reads 0 (bank A, no trial). RAM is lost too;
 * the eMMC is not. */
static void cable_pull(void) { power_cycle(); g_bank = NP_BANK_A; g_ota_pending = 0; g_attempts = 0U; }

/* One normal boot as np_main.c does it: select, (verify,) hand over, and set
 * the register to the bank booted. */
static np_bank_t normal_boot(void)
{
    np_bank_t b = np_ota_boot_select_bank();
    if (boot_bank(b) == NP_ERR_BAD_SIGNATURE) {      /* B-5: the other bank */
        b = np_boot_selector_other_bank(b);
        (void)boot_bank(b);
    }
    np_boot_selector_set_bank(b);
    return b;
}

/* The full OTA, through the application path, of `version` into the bank
 * that is not running, its trial, and its confirmation. */
static void ota_and_confirm(uint32_t version)
{
    np_bank_t running = g_bank;
    np_bank_t target  = np_boot_selector_other_bank(running);
    np_bank_t boot    = running;
    stage_scratch(version);
    (void)np_ota_verify_scratch();
    (void)np_ota_write_bank(target);
    (void)np_ota_stage_swap(target);
    (void)np_ota_handle_boot_verification(&boot);
    (void)boot_bank(boot);
    np_boot_selector_set_bank(boot);
    (void)np_ota_confirm_boot();
}

/* Images differ by content so their SHA-256s differ, as releases do. */
static void use_image(uint8_t seed) { for (uint32_t i = 0U; i < IMG_LEN; i++) g_img[i] = (uint8_t)(i * 7U + seed); }

/* @verifies REQ-SW02-24#b */
static void test_bank_choice_rule(void)
{
    CHECK(np_bank_commit_choose(true, 1U, true, 2U, NP_BANK_A) == NP_BANK_B, "the higher generation wins (B)");
    CHECK(np_bank_commit_choose(true, 3U, true, 2U, NP_BANK_B) == NP_BANK_A, "the higher generation wins (A)");
    CHECK(np_bank_commit_choose(false, 0U, true, 1U, NP_BANK_A) == NP_BANK_B, "the only valid marker wins");
    CHECK(np_bank_commit_choose(true, 1U, false, 9U, NP_BANK_B) == NP_BANK_A, "an invalid marker's generation counts for nothing");
    CHECK(np_bank_commit_choose(false, 0U, false, 0U, NP_BANK_B) == NP_BANK_B, "no valid marker: the register's bank");
    CHECK(np_bank_commit_choose(true, 0xFFFFFFFFU, true, 0U, NP_BANK_B) == NP_BANK_A, "the top generation is compared, not wrapped");
}

/* @verifies REQ-SW02-24#a,b */
static void test_confirmed_bank_survives_a_cable_pull(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);                        /* the factory image, no marker */
    CHECK(normal_boot() == NP_BANK_A, "first boot: no marker anywhere, so the register's bank A");

    use_image(11U);
    ota_and_confirm(7U);                             /* into B, trial, confirmed */
    CHECK(g_bank == NP_BANK_B && np_ota_confirmation_pending(), "B runs and is confirmed");
    CHECK(normal_boot() == NP_BANK_B && g_floor == 7U, "the next boot commits B and raises the floor");

    cable_pull();
    CHECK(normal_boot() == NP_BANK_B, "after a cable pull the confirmed bank B boots, not A");
    CHECK(g_bank == NP_BANK_B, "and the register is set to B for the application");

    use_image(19U);
    ota_and_confirm(9U);                             /* into A this time */
    CHECK(normal_boot() == NP_BANK_A, "an update confirmed in A takes over");
    cable_pull();
    CHECK(normal_boot() == NP_BANK_A, "and survives a cable pull too (A's generation is now the higher)");
    use_image(3U);
}

/* @verifies REQ-SW02-24#a */
static void test_cable_pull_between_confirmation_and_next_boot(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    cable_pull();                                    /* before any boot acted on it */
    CHECK(normal_boot() == NP_BANK_B, "the pending confirmation is committed at selection, so B boots");
    CHECK(g_floor == 7U && !np_ota_confirmation_pending(), "and the floor rises at that boot's hand-over");
    use_image(3U);
}

/* @verifies REQ-SW02-24#c */
static void test_unconfirmed_trial_cut_short_boots_the_last_confirmed_bank(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    (void)normal_boot();                             /* B committed */

    use_image(19U);
    np_bank_t boot = g_bank;
    stage_scratch(9U);
    (void)np_ota_verify_scratch();
    (void)np_ota_write_bank(NP_BANK_A);
    (void)np_ota_stage_swap(NP_BANK_A);
    CHECK(np_ota_handle_boot_verification(&boot) == NP_OK && boot == NP_BANK_A, "the candidate in A is on trial");
    cable_pull();                                    /* before the application confirmed it */
    CHECK(normal_boot() == NP_BANK_B, "a trial cut short by a power removal boots the last confirmed bank, B");
    CHECK(g_floor == 7U, "and the floor did not move for the unconfirmed candidate");
    use_image(3U);
}

/* Both copies of the running bank's marker are valid at the same generation. */
static int np_ota_set_test_marker_check(void)
{
    uint8_t s0[NP_EMMC_SECTOR_SIZE], s1[NP_EMMC_SECTOR_SIZE];
    uint32_t base = np_emmc_bank_lba(g_bank);
    np_emmc_read(NP_BANK_COMMIT_LBA(base, 0U), s0, 1U);
    np_emmc_read(NP_BANK_COMMIT_LBA(base, 1U), s1, 1U);
    return memcmp(s0, s1, sizeof s0) == 0 && s0[0] == 0x43U;   /* "NPBC" little-endian starts 'C' */
}

/* Damage one byte of copy `copy` of `bank`'s marker. */
static void damage_marker(np_bank_t bank, uint32_t copy)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    uint32_t lba = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(bank), copy);
    np_emmc_read(lba, sec, 1U);
    sec[9] ^= 0x01U;
    np_emmc_write(lba, sec, 1U);
}

/* The version in `bank`'s header. */
static uint32_t bank_version(np_bank_t bank)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    np_image_header_t h;
    np_emmc_read(np_emmc_bank_lba(bank), sec, 1U);
    memcpy(&h, sec, sizeof h);
    return h.version;
}

/* @verifies REQ-SW02-24#b */
static void test_a_marker_only_counts_for_the_image_it_names(void)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    (void)normal_boot();                             /* B: generation 1 */
    CHECK(np_ota_set_test_marker_check(), "(set-up: both copies of B's marker hold generation 1)");

    /* B's image replaced in place by an older signed image, marker left behind. */
    use_image(29U);
    put_bank(NP_BANK_B, 2U);
    cable_pull();
    CHECK(normal_boot() == NP_BANK_A,
          "a marker whose SHA-256 is not the bank's image is not valid; with none, the higher signed version (A v4 over B v2)");

    /* Writing a new image into a bank erases both copies of its old marker. */
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    (void)normal_boot();
    use_image(19U);
    stage_scratch(9U);
    (void)np_ota_write_bank(NP_BANK_B);              /* the bank being rewritten */
    int erased = 1;
    for (uint32_t c = 0U; c < NP_BANK_COMMIT_COPIES; c++) {
        np_emmc_read(NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), c), sec, 1U);
        for (uint32_t i = 0U; i < 4U; i++) if (sec[i] != 0xFFU) erased = 0;
    }
    CHECK(erased, "np_ota_write_bank() erases both copies of the bank's marker with the bank");
    use_image(3U);
}

/* Review of PR #1500, P1: A v4 (gen 1), B v5 (gen 2), A v6 (gen 3), B v7
 * (gen 4), floor 7. One damaged copy of B's marker must not hand the boot to
 * A v6, below the floor.
 * @verifies REQ-SW02-24#b */
static void test_one_damaged_marker_copy_does_not_downgrade(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    (void)np_ota_confirm_boot();                     /* the factory image confirmed: A gen 1 */
    (void)normal_boot();
    use_image(5U);  ota_and_confirm(5U); (void)normal_boot();
    use_image(6U);  ota_and_confirm(6U); (void)normal_boot();
    use_image(7U);  ota_and_confirm(7U); (void)normal_boot();
    CHECK(g_bank == NP_BANK_B && g_floor == 7U, "(set-up: B v7 runs, floor 7)");

    damage_marker(NP_BANK_B, 0U);
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B, "one damaged copy of B's marker: the other copy keeps B");
    damage_marker(NP_BANK_B, 0U);                    /* undo: copy 0 intact again */
    damage_marker(NP_BANK_B, 1U);
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B, "the other copy damaged instead: B still boots");
    /* Both copies damaged at once: A's gen-3 marker is then the only valid
     * one, and the normal boot sets A aside for B because A is below the
     * floor (option C, REQ-SW02-24 (f)); np_bootloader_bank_commit_cut_tests,
     * test_a_forged_or_lost_marker_does_not_boot_below_the_floor. */
    use_image(3U);
}

/* Review of PR #1500, P2: the raise waits for the marker.
 * @verifies REQ-SW02-24#a */
static void test_no_raise_without_the_marker(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);                             /* B v7 confirmed */
    g_fail_lo = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 1U);
    g_fail_hi = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 0U);
    (void)boot_bank(NP_BANK_B);                      /* a warm boot of B: the marker write fails */
    CHECK(g_floor == 4U, "a marker write that fails leaves the floor where it was");
    CHECK(np_ota_confirmation_pending(), "and keeps the confirmation");
    cable_pull();
    np_bank_t b = normal_boot();
    CHECK(g_floor <= bank_version(b), "after a cable pull the floor does not exceed the version of the bank that boots");

    /* The write works again: the update is not lost. */
    g_fail_lo = 1U; g_fail_hi = 0U;
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B && g_floor == 7U && !np_ota_confirmation_pending(),
          "once the marker can be written, B is committed and the floor rises");
    use_image(3U);
}

/* Review of PR #1500, P3: a transient marker failure does not lose the update.
 * @verifies REQ-SW02-24#a */
static void test_a_transient_marker_failure_keeps_the_confirmation(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    cable_pull();
    g_fail_lo = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 1U);
    g_fail_hi = NP_BANK_COMMIT_LBA(np_emmc_bank_lba(NP_BANK_B), 0U);
    np_bank_t b = normal_boot();                     /* the commit at selection fails */
    CHECK(np_ota_confirmation_pending(), "a confirmation for a bank that was not booted, but could be committed, is kept");
    CHECK(g_floor <= bank_version(b), "and nothing is raised past the bank that booted");
    g_fail_lo = 1U; g_fail_hi = 0U;
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B && g_floor == 7U, "the next boot commits B");
    use_image(3U);
}

/* Review of PR #1500, P4: a confirmation below the floor is never committed.
 * @verifies REQ-SW02-24#a */
static void test_a_confirmation_below_the_floor_is_stale(void)
{
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    ota_and_confirm(7U);
    (void)normal_boot();                             /* B v7 committed, floor 7 */
    g_bank = NP_BANK_A;                              /* a record naming A v4, however it got there */
    (void)np_ota_confirm_boot();
    g_bank = NP_BANK_B;
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B, "a confirmation for an image below the floor commits nothing");
    CHECK(!np_ota_confirmation_pending(), "and is erased as stale");
    cable_pull();
    CHECK(normal_boot() == NP_BANK_B, "B keeps booting");
    use_image(3U);
}

/* @verifies REQ-SW02-24#c */
static void test_unconfirmed_candidate_without_any_marker(void)
{
    /* A unit that has never confirmed an update (the factory image has no
     * marker): a newer candidate on trial is passed over after a cable pull. */
    np_bank_t boot = NP_BANK_A;
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    stage_scratch(7U);
    (void)np_ota_verify_scratch();
    (void)np_ota_write_bank(NP_BANK_B);
    (void)np_ota_stage_swap(NP_BANK_B);
    CHECK(np_ota_handle_boot_verification(&boot) == NP_OK && boot == NP_BANK_B, "B v7 is on trial");
    cable_pull();
    CHECK(normal_boot() == NP_BANK_A, "no marker anywhere: the pending candidate B is passed over for A");
    use_image(3U);
}

/* A unit that has never confirmed an update: a newer candidate whose trial
 * ran out of attempts must not be chosen by its version after a cable pull
 * (it would boot with no trial and nothing to roll back to).
 * @verifies REQ-SW02-24#c */
static void test_an_abandoned_candidate_is_not_chosen_by_version(void)
{
    np_bank_t boot = NP_BANK_A;
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);                         /* the factory image: no marker */
    use_image(11U);
    stage_scratch(7U);
    (void)np_ota_verify_scratch();
    (void)np_ota_write_bank(NP_BANK_B);
    (void)np_ota_stage_swap(NP_BANK_B);
    for (uint32_t i = 0U; i < NP_BOOT_MAX_ATTEMPTS; i++) {
        (void)np_ota_handle_boot_verification(&boot); /* B never confirms */
    }
    CHECK(np_ota_handle_boot_verification(&boot) == NP_ERR_MAX_ATTEMPTS && boot == NP_BANK_A,
          "the attempts run out and the trial is abandoned for A");
    cable_pull();
    CHECK(normal_boot() == NP_BANK_A, "after a cable pull A boots, not the abandoned B v7 by its higher version");
    use_image(3U);
}

/* Cut the power at every write of the boot after a confirmation, then power
 * up again: the confirmed bank boots and the floor never exceeds the running
 * bank's version. Review of PR #1500, item 5.
 * @verifies REQ-SW02-24#a,b */
static void test_power_cut_at_every_write_after_a_confirmation(void)
{
    uint32_t writes = 0U;
    int ok_bank = 1, ok_floor = 1, ok_done = 1;
    for (uint32_t k = 1U; k <= 64U; k++) {
        reset_world(4U);
        use_image(3U);
        put_bank(NP_BANK_A, 4U);
        use_image(11U);
        ota_and_confirm(7U);                         /* B v7 confirmed, nothing acted on yet */
        g_writes = 0U; g_cut_at = k;
        np_bank_t b = normal_boot();                 /* the cut falls somewhere in here, or not at all */
        int reached = g_dead;
        if (g_floor > bank_version(b)) ok_floor = 0;
        cable_pull();
        b = normal_boot();
        if (b != NP_BANK_B) ok_bank = 0;
        if (g_floor > bank_version(b)) ok_floor = 0;
        cable_pull();
        b = normal_boot();
        if (b != NP_BANK_B || g_floor != 7U || np_ota_confirmation_pending()) ok_done = 0;
        if (!reached) { writes = k - 1U; break; }    /* k passed the last write: every cut point is done */
    }
    CHECK(writes > 0U, "(the boot after a confirmation writes something to cut)");
    CHECK(ok_bank, "a cut at any write of that boot: the next power-up boots the confirmed bank B");
    CHECK(ok_floor, "and at no point does the floor exceed the running bank's version");
    CHECK(ok_done, "and one boot later B is committed, the floor is 7 and the confirmation is gone");
}

/* Cut the power at every write of an OTA into the inactive bank (erase, then
 * write): the committed bank keeps booting.
 * @verifies REQ-SW02-24#b,c */
static void test_power_cut_at_every_write_of_an_update(void)
{
    int ok = 1, any = 0;
    for (uint32_t k = 1U; k <= 64U; k++) {
        reset_world(4U);
        use_image(3U);
        put_bank(NP_BANK_A, 4U);
        use_image(11U);
        ota_and_confirm(7U);
        (void)normal_boot();                         /* B v7 committed */
        use_image(19U);
        stage_scratch(9U);
        (void)np_ota_verify_scratch();
        g_writes = 0U; g_cut_at = k;
        (void)np_ota_write_bank(NP_BANK_A);
        (void)np_ota_stage_swap(NP_BANK_A);
        int reached = g_dead;
        cable_pull();
        np_bank_t b = normal_boot();
        if (b != NP_BANK_B || g_floor != 7U) ok = 0;
        any = 1;
        if (!reached) break;
    }
    CHECK(any && ok, "a cut at any write of an update into A: B, the committed bank, boots and the floor stays 7");
    use_image(3U);
}

/* @verifies REQ-SW02-24#a */
static void test_a_confirmation_for_an_unsigned_bank_commits_nothing(void)
{
    np_image_header_t h;
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    make_header(&h, 7U);
    h.signature[0] ^= 0x01U;                         /* not NeurOne's signature */
    put_image(np_emmc_bank_lba(NP_BANK_B), &h);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();                     /* the record names B and its hash */
    cable_pull();
    CHECK(np_ota_boot_select_bank() == NP_BANK_A, "a confirmation naming an unsigned image commits nothing");
    CHECK(!np_ota_confirmation_pending(), "and is erased as stale");
    use_image(3U);
}

/* @verifies REQ-SW02-24#e */
/* @verifies REQ-SW02-24#h */
/* @verifies REQ-SW02-25#a */
static void test_no_image_can_reach_the_marker_sector(void)
{
    CHECK(1UL + (NP_FW_MAX_SIZE / NP_EMMC_SECTOR_SIZE) == NP_BANK_SIZE_LBA - NP_BANK_RESERVED_SECTORS &&
          (NP_FW_MAX_SIZE % NP_EMMC_SECTOR_SIZE) == 0U &&
          NP_OTA_RECORD_LBA(0UL, NP_OTA_RECORD_COPIES - 1U) == 1UL + (NP_FW_MAX_SIZE / NP_EMMC_SECTOR_SIZE),
          "header sector + the largest image end exactly at the lowest reserved sector (the OTA record's mirror)");
    /* The reserved sectors, from the end: two marker copies, two trial-failed
     * copies, the OTA record's primary and mirror; no gap and no overlap. */
    CHECK(NP_BANK_COMMIT_LBA(0UL, 0U) == NP_BANK_SIZE_LBA - 1UL &&
          NP_BANK_TRIAL_FAILED_LBA(0UL, 0U) + 1UL == NP_BANK_COMMIT_LBA(0UL, NP_BANK_COMMIT_COPIES - 1U) &&
          NP_OTA_RECORD_LBA(0UL, 0U) + 1UL == NP_BANK_TRIAL_FAILED_LBA(0UL, NP_BANK_TRIAL_FAILED_COPIES - 1U) &&
          NP_OTA_RECORD_LBA(0UL, 1U) + 1UL == NP_OTA_RECORD_LBA(0UL, 0U) &&
          NP_BANK_RESERVED_SECTORS == 6UL,
          "the six reserved sectors are the bank's last six: markers, trial-failed record, OTA record");

    /* A correctly signed header one byte larger is refused before anything
     * reads or writes the bank. */
    np_image_header_t h;
    uint8_t msg[40];
    memset(&h, 0, sizeof h);
    h.magic = NP_IMAGE_MAGIC;
    h.version = 5U;
    h.image_size = (uint32_t)NP_FW_MAX_SIZE + 1U;
    h.header_crc32 = np_crc32((const uint8_t *)&h, 12U);
    np_sha256(g_img, IMG_LEN, h.image_sha256);
    memcpy(msg, h.image_sha256, 32U);
    le32(&msg[32], h.version);
    le32(&msg[36], h.image_size);
    crypto_ed25519_sign(h.signature, g_sk, msg, sizeof msg);
    CHECK(np_signature_verify(&h, NULL) == NP_ERR_IMAGE_TOO_LARGE, "a signed image that would reach the marker is refused");
}


/* ── The OTA record's home (OI-NVRAM-33, REQ-SW02-25) ──────────────────────── */

/* True if the fake eMMC has ever been written at `lba`. */
static int sector_written(uint32_t lba) { return find_sector(lba) >= 0; }

/* @verifies REQ-SW02-25#a */
static void test_records_live_in_the_bank_tail_not_in_config(void)
{
    np_ota_state_t r;
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    stage_scratch(7U);
    (void)np_ota_verify_scratch();
    (void)np_ota_write_bank(NP_BANK_B);
    CHECK(np_ota_stage_swap(NP_BANK_B) == NP_OK, "staged into B");
    CHECK(np_ota_read_state(NP_BANK_B, &r) == NP_OK && r.target_bank == (uint8_t)NP_BANK_B,
          "the staged-swap record is in the target bank's tail");
    CHECK(np_ota_read_state(NP_BANK_A, &r) != NP_OK, "and not in the other bank's");
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    CHECK(!sector_written(NP_CONFIG_LBA_START) && !sector_written(NP_CONFIG_LBA_START + 1U),
          "nothing in the OTA flow writes Config's first sectors, which the Config filesystem owns");

    /* The Config filesystem writes its superblock pair over Config +0/+1: the
     * OTA records are untouched by it. */
    uint8_t sb[NP_EMMC_SECTOR_SIZE];
    memset(sb, 0x6C, sizeof sb);
    np_emmc_write(NP_CONFIG_LBA_START, sb, 1U);
    np_emmc_write(NP_CONFIG_LBA_START + 1U, sb, 1U);
    CHECK(np_ota_confirmation_pending(), "a filesystem write to Config's first block leaves the confirmation intact");
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U, "and the bootloader acts on it");
    use_image(3U);
}

/* @verifies REQ-SW02-25#b */
static void test_the_mirror_is_read_when_the_primary_is_not_a_record(void)
{
    uint8_t sec[NP_EMMC_SECTOR_SIZE];
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    uint32_t base = np_emmc_bank_lba(NP_BANK_B);
    np_emmc_read(NP_OTA_RECORD_LBA(base, 0U), sec, 1U);
    sec[5] ^= 0x40U;                                 /* the primary no longer checks */
    np_emmc_write(NP_OTA_RECORD_LBA(base, 0U), sec, 1U);
    CHECK(np_ota_confirmation_pending(), "a damaged primary: the mirror is read");
    CHECK(boot_bank(NP_BANK_B) == NP_OK && g_floor == 7U, "and the confirmation it holds is acted on");
    use_image(3U);
}

/* A cut at every write of a confirmation, and of an erase: the record read
 * afterwards is the old one or the new one, never another, and an erased
 * record never comes back.
 * @verifies REQ-SW02-25#b */
static void test_a_cut_leaves_the_old_record_or_the_new_one(void)
{
    np_ota_state_t r;
    int ok_write = 1, ok_erase = 1, cuts = 0;
    for (uint32_t k = 1U; k <= 8U; k++) {
        /* B holds a staged record (old); the application then confirms B (new). */
        reset_world(4U);
        use_image(11U);
        put_bank(NP_BANK_B, 7U);
        np_ota_state_t st; memset(&st, 0, sizeof st);
        st.target_bank = (uint8_t)NP_BANK_B;
        np_sha256(g_img, IMG_LEN, st.staged_sha256);
        (void)np_ota_write_state(&st);
        g_bank = NP_BANK_B;
        g_writes = 0U; g_cut_at = k;
        (void)np_ota_confirm_boot();
        int reached = g_dead;
        power_cycle();
        int old_rec = np_ota_read_state(NP_BANK_B, &r) == NP_OK;
        int new_rec = np_ota_read_confirmation(&r) == NP_OK && r.target_bank == (uint8_t)NP_BANK_B;
        if (old_rec == new_rec) ok_write = 0;        /* exactly one of the two */
        if (reached) cuts++;

        if (!reached) break;
    }
    /* The bootloader erases a complete record, cut at each of its writes. */
    for (uint32_t k = 1U; k <= 4U; k++) {
        reset_world(4U);
        use_image(11U);
        put_bank(NP_BANK_B, 7U);
        g_bank = NP_BANK_B;
        (void)np_ota_confirm_boot();
        g_writes = 0U; g_cut_at = k;
        (void)np_ota_erase_state(NP_BANK_B);
        int reached = g_dead;
        power_cycle();
        int still = np_ota_read_confirmation(&r) == NP_OK;
        uint8_t p0[NP_EMMC_SECTOR_SIZE];
        np_emmc_read(NP_OTA_RECORD_LBA(np_emmc_bank_lba(NP_BANK_B), 0U), p0, 1U);
        int primary_touched = (p0[0] == 0U && p0[1] == 0U && p0[2] == 0U && p0[3] == 0U);
        /* An erase that reached the primary must leave no record: a primary
         * erased with the mirror still live would bring the record back. */
        if (primary_touched && still) ok_erase = 0;
        if (!reached) break;
    }
    CHECK(cuts > 0, "(the confirmation's write was cut at every step)");
    CHECK(ok_write, "a cut while confirming leaves exactly the old staged record or the new confirmation");
    CHECK(ok_erase, "a cut while erasing never leaves an erased primary with the record still readable");
    use_image(3U);
}

/* @verifies REQ-SW02-25#c */
static void test_a_record_goes_with_its_bank(void)
{
    np_ota_state_t r;
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();                     /* B confirmed */
    g_bank = NP_BANK_A;
    (void)np_ota_confirm_boot();                     /* then A confirmed */
    CHECK(np_ota_read_confirmation(&r) == NP_OK && r.target_bank == (uint8_t)NP_BANK_A,
          "a newer confirmation clears the other bank's: one confirmation at a time");

    /* Writing an image into a bank erases the record that named its old image. */
    reset_world(4U);
    use_image(3U);
    put_bank(NP_BANK_A, 4U);
    use_image(11U);
    put_bank(NP_BANK_B, 7U);
    g_bank = NP_BANK_B;
    (void)np_ota_confirm_boot();
    use_image(19U);
    stage_scratch(9U);
    (void)np_ota_write_bank(NP_BANK_B);
    CHECK(!np_ota_confirmation_pending(), "rewriting bank B erases the confirmation of B's old image with it");
    use_image(3U);
}

#endif /* !NP_OTA_APP_ONLY */

int main(void)
{
    setup_key();
    test_app_check_uses_the_handed_over_floor();
    test_confirmation_is_a_record_with_no_version();
    test_nothing_is_confirmed_when_the_running_bank_is_not_known();
    test_staging_is_refused_while_a_confirmation_is_pending();
#ifndef NP_OTA_APP_ONLY
    test_rule_boundaries();
    test_dfu_path_refuses_older_signed_image();
    test_version_is_trusted_only_under_the_signature();
    test_unreadable_floor_refuses_every_image();
    test_boot_trial_rolls_back_a_staged_bank_below_the_floor();
    test_boot_trial_with_unreadable_floor_rolls_back();
    test_application_path_never_calls_the_store();
    test_confirm_then_reboot_raises_to_the_booted_banks_signed_version();
    test_application_supplied_numbers_are_ignored();
    test_power_loss_between_confirmation_and_raise();
    test_rollback_to_the_other_bank_before_the_raise();
    test_a_raise_that_fails();
    test_record_left_behind_after_the_bank_changes();
    test_floor_is_never_lowered();
    test_dfu_settles_a_pending_confirmation_before_staging();
    test_handover_wipes_the_key_state_last();
    test_bank_choice_rule();
    test_confirmed_bank_survives_a_cable_pull();
    test_cable_pull_between_confirmation_and_next_boot();
    test_unconfirmed_trial_cut_short_boots_the_last_confirmed_bank();
    test_a_marker_only_counts_for_the_image_it_names();
    test_one_damaged_marker_copy_does_not_downgrade();
    test_no_raise_without_the_marker();
    test_a_transient_marker_failure_keeps_the_confirmation();
    test_a_confirmation_below_the_floor_is_stale();
    test_unconfirmed_candidate_without_any_marker();
    test_an_abandoned_candidate_is_not_chosen_by_version();
    test_power_cut_at_every_write_after_a_confirmation();
    test_power_cut_at_every_write_of_an_update();
    test_a_confirmation_for_an_unsigned_bank_commits_nothing();
    test_no_image_can_reach_the_marker_sector();
    test_records_live_in_the_bank_tail_not_in_config();
    test_the_mirror_is_read_when_the_primary_is_not_a_record();
    test_a_cut_leaves_the_old_record_or_the_new_one();
    test_a_record_goes_with_its_bank();
#endif
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

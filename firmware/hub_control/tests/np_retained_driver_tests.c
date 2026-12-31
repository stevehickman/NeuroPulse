/*
 * np_retained_driver_tests — where the retained store is, its seal, and that a factory reset does not reach it
 * (REQ-FWHUB-149, REQ-FWHUB-145 (f), REQ-FWHUB-152; NP-FW-NVRAM-001 §3.6; OI-PRIV-127)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Linked for real: np_platform_retained.c, np_retained_store.c, np_transfer_secret.c, the reset's own eMMC steps
 * (np_platform_emmc.c), and AES-256-GCM (the host build of common/npps-boot).  Doubles: the card, which keeps the 1 MiB
 * of the retained store and the sector each side of it and logs every range written, erased or zeroed; the hardware key,
 * whose own tests are np_app_key_tests; the random numbers; and the hand-over's two steps.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_app_key.h"
#include "np_config.h"
#include "np_emmc.h"
#include "np_factory_reset.h"
#include "np_modref_book.h"
#include "np_retained_store.h"
#include "np_transfer_secret.h"
#include "np_trng.h"
#include "np_warranty_token.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) {
        g_failures++;
    }
}

/* ── The card ─────────────────────────────────────────────────────────────────── */
#define CARD_FIRST   (NP_RETAINED_LBA_START - 1UL)
#define CARD_SECTORS (NP_RETAINED_SIZE_LBA + 2UL)
static uint8_t     g_card[CARD_SECTORS][NP_EMMC_SECTOR_SIZE];
static bool        g_no_card;
static np_status_t g_switch_rc;
static uint8_t     g_part = 9U;
static uint32_t    g_wrote[4];
static unsigned    g_writes;

static void wipe_range(uint32_t lba, uint32_t count, uint8_t v)
{
    for (uint32_t i = 0U; i < CARD_SECTORS; i++) {
        if (CARD_FIRST + i >= lba && CARD_FIRST + i - lba < count) {
            memset(g_card[i], v, NP_EMMC_SECTOR_SIZE);
        }
    }
}

np_status_t np_emmc_init(void) { return g_no_card ? NP_ERR_EMMC_INIT : NP_OK; }
np_status_t np_emmc_switch_partition(uint8_t part) { g_part = part; return g_switch_rc; }
np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count)
{
    if (g_no_card || g_part != NP_EMMC_USER_AREA || lba < CARD_FIRST || lba - CARD_FIRST + count > CARD_SECTORS) { return NP_ERR_EMMC_READ; }
    memcpy(buf, g_card[lba - CARD_FIRST], (size_t)count * NP_EMMC_SECTOR_SIZE);
    return NP_OK;
}
np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    if (g_no_card || g_part != NP_EMMC_USER_AREA || lba < CARD_FIRST || lba - CARD_FIRST + count > CARD_SECTORS) { return NP_ERR_EMMC_WRITE; }
    g_wrote[g_writes++ % 4U] = lba;
    memcpy(g_card[lba - CARD_FIRST], buf, (size_t)count * NP_EMMC_SECTOR_SIZE);
    return NP_OK;
}
np_status_t np_emmc_erase(uint32_t lba, uint32_t count) { wipe_range(lba, count, 0xFFU); return NP_OK; }
np_status_t np_emmc_zero(uint32_t lba, uint32_t count) { wipe_range(lba, count, 0x00U); return NP_OK; }
np_status_t np_emmc_sanitize(void) { return NP_OK; }
np_status_t np_emmc_read_ext_csd(uint8_t *e)
{
    memset(e, 0, 512U);
    e[175] = 1U;
    e[224] = 1U;
    return NP_OK;
}

/* ── The key and the random numbers ───────────────────────────────────────────── */
static uint8_t     g_helmet = 0x11U;    /* another value is another processor */
static np_status_t g_key_rc;
static np_status_t g_trng_rc;
static uint8_t     g_ctr;
static unsigned    g_draws;

np_status_t np_app_key_retained(uint8_t key[32])
{
    memset(key, g_key_rc == NP_OK ? g_helmet : 0, 32U);
    return g_key_rc;
}
np_status_t np_trng_get(uint8_t *buf, size_t len)
{
    if (g_trng_rc != NP_OK) { memset(buf, 0, len); return g_trng_rc; }
    g_ctr++;
    g_draws++;
    for (size_t i = 0u; i < len; i++) { buf[i] = (uint8_t)(g_ctr * 31u + i * 7u); }
    return NP_OK;
}
np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    return np_trng_get(buf, len) == NP_OK ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}
static unsigned g_book_clears, g_token_renewals;
np_hub_status_t np_modref_book_clear(void) { g_book_clears++; return NP_HUB_OK; }
np_hub_status_t np_warranty_token_renew(void) { g_token_renewals++; return NP_HUB_OK; }

/* ── Helpers ──────────────────────────────────────────────────────────────────── */
static const uint8_t NO_DIGEST[NP_XFER_DIGEST_LEN];

static void reset_all(void)
{
    memset(g_card, 0, sizeof g_card);
    g_no_card = false;
    g_switch_rc = NP_OK;
    g_key_rc = NP_OK;
    g_trng_rc = NP_OK;
    g_helmet = 0x11U;
    g_writes = g_draws = 0U;
    g_book_clears = g_token_renewals = 0U;
    (void)np_xfer_boot();
}

static void register_helmet(uint8_t digest[NP_XFER_DIGEST_LEN])
{
    (void)np_xfer_prepare(NO_DIGEST, digest);
    (void)np_xfer_commit(digest, NULL);
}

static bool holds(const uint8_t digest[NP_XFER_DIGEST_LEN])
{
    uint8_t now[NP_XFER_DIGEST_LEN];
    return np_xfer_boot() == NP_HUB_OK && np_xfer_current_digest(now) == NP_HUB_OK && memcmp(now, digest, sizeof now) == 0;
}

static bool on_card(const uint8_t *what, size_t len)
{
    const uint8_t *card = (const uint8_t *)g_card;
    for (size_t i = 0u; i + len <= sizeof g_card; i++) {
        if (memcmp(card + i, what, len) == 0) { return true; }
    }
    return false;
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* The reset's own steps, over the ranges it uses, and the erase every boot does.
 * @verifies REQ-FWHUB-149#a REQ-FWHUB-145#f */
static void test_a_reset_leaves_it_alone(void)
{
    uint8_t d[NP_XFER_DIGEST_LEN];
    reset_all();
    register_helmet(d);
    g_card[0][7] = 0xEEU;                       /* the sectors each side are other partitions' */
    g_card[CARD_SECTORS - 1U][7] = 0xEEU;
    check(np_factory_reset_hal_erase_range(NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA) == NP_RESET_OK &&
          np_factory_reset_hal_zero_shdr() == NP_RESET_OK && np_factory_reset_hal_zero_config() == NP_RESET_OK &&
          np_factory_reset_hal_purge_unmapped() == NP_RESET_OK, "R-5 to R-7a run");
    check(g_card[CARD_SECTORS - 1U][7] == 0x00U, "and reach the sector after the store, Config's first");
    check(holds(d), "the transfer secret survives a factory reset");
    (void)np_emmc_erase(NP_SCRATCH_LBA_START, NP_SCRATCH_SIZE_LBA);
    (void)np_emmc_erase(NP_BANK_A_LBA_START, 2UL * NP_BANK_SIZE_LBA);
    (void)np_emmc_erase(NP_SAFETY_MCU_LBA_START, NP_SAFETY_MCU_SIZE_LBA);
    (void)np_emmc_erase(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA);
    check(g_card[0][7] == 0xFFU && holds(d), "and the erase of every partition around it");
}

/* @verifies REQ-FWHUB-149#a */
static void test_where_it_writes(void)
{
    uint8_t d[NP_XFER_DIGEST_LEN];
    reset_all();
    (void)np_xfer_prepare(NO_DIGEST, d);
    check(g_writes == 2U && g_part == NP_EMMC_USER_AREA, "a write is two sectors of the user area");
    check(g_wrote[0] >= NP_RETAINED_LBA_START && g_wrote[1] < NP_RETAINED_LBA_START + NP_RETAINED_SIZE_LBA &&
          g_wrote[1] - g_wrote[0] == 1024U, "inside the partition, 512 KiB apart");
}

/* @verifies REQ-FWHUB-149#b */
static void test_only_this_helmet_can_read_it(void)
{
    uint8_t d[NP_XFER_DIGEST_LEN], e[NP_XFER_SECRET_LEN], got[NP_XFER_RECORD_LEN];
    reset_all();
    register_helmet(d);
    check(np_xfer_current_secret(e) == NP_HUB_OK && !on_card(e, sizeof e) && !on_card(e, 8U), "the secret is not on the card in the clear");
    const uint32_t two[2] = { 1U, 1U + 1024U };
    check(memcmp(&g_card[two[0]][NP_RETAINED_HEADER_LEN], &g_card[two[1]][NP_RETAINED_HEADER_LEN], 12U) != 0,
          "every seal has its own nonce");
    g_helmet = 0x22U;
    check(np_retained_read(NP_RETAINED_TRANSFER_SECRET, got, sizeof got) == NP_HUB_ERR_STORE_INTEGRITY,
          "another processor cannot open it");
}

/* @verifies REQ-FWHUB-149#c */
static void test_what_is_missing_is_unknown(void)
{
    uint8_t d[NP_XFER_DIGEST_LEN], got[NP_XFER_RECORD_LEN];
    reset_all();
    register_helmet(d);
    g_no_card = true;
    check(np_xfer_boot() == NP_HUB_ERR_STORE_IO, "no card: unknown");
    g_no_card = false;
    g_switch_rc = NP_ERR_EMMC_INIT;
    check(np_xfer_boot() == NP_HUB_ERR_STORE_IO, "a card that will not select the user area: unknown");
    g_switch_rc = NP_OK;
    g_key_rc = NP_ERR_ROLLBACK_STORE;
    check(np_retained_read(NP_RETAINED_TRANSFER_SECRET, got, sizeof got) == NP_HUB_ERR_STORE_IO &&
          np_xfer_start_over() == NP_HUB_ERR_STORE_IO, "no key: unknown, not damaged, so it cannot be started over");
    g_key_rc = NP_OK;
    g_trng_rc = NP_ERR_TRNG;
    memset(got, 3, sizeof got);
    check(np_retained_write(NP_RETAINED_TRANSFER_SECRET, got, sizeof got) != NP_HUB_OK, "no random numbers: nothing is sealed");
    g_trng_rc = NP_OK;
    check(holds(d), "and after all of it the record is as it was");
}

/* A replaced main board, end to end: the owner can start over, and the helmet registers again.
 * @verifies REQ-FWHUB-152#a,b */
static void test_a_new_board_can_start_over(void)
{
    uint8_t d[NP_XFER_DIGEST_LEN];
    reset_all();
    register_helmet(d);
    g_helmet = 0x22U;
    check(np_xfer_boot() == NP_HUB_ERR_STORE_INTEGRITY && np_xfer_prepare(NO_DIGEST, d) == NP_HUB_ERR_STORE_INTEGRITY,
          "after a board change nothing can be registered");
    check(np_xfer_start_over() == NP_HUB_OK && g_book_clears == 1U && g_token_renewals == 1U, "until the owner starts over");
    register_helmet(d);
    check(holds(d) && np_xfer_start_over() == NP_HUB_ERR_TOKEN_MISMATCH && holds(d),
          "then it registers as a first time, and the new secret cannot be cleared the same way");
}

int main(void)
{
    test_a_reset_leaves_it_alone();
    test_where_it_writes();
    test_only_this_helmet_can_read_it();
    test_what_is_missing_is_unknown();
    test_a_new_board_can_start_over();
    printf("%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

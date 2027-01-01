/*
 * NeurOne Bootloader — the boot selector and the warm-reset store, host tests
 * Requirements: REQ-SW02-24 (d), REQ-SW02-28 (NP-SW-001 §5.2.2)
 *
 * Runs the REAL np_boot_selector.c and np_warm_store.c on a model of the
 * registers.  The model keeps the two rules of the part that matter (RM0486 Rev 5
 * pp. 359, 393, 3063, 3103): a word takes a write only with the bus clock on and
 * write access given, and while a tamper flag is set the words read 0 and take
 * none.  It shows that the code follows those rules, not that the part does.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_boot_selector.h"
#include "np_warm_store.h"
#include "np_config.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── The model ────────────────────────────────────────────────────────────── */
static uint32_t g_apb, g_dbp, g_tamper, g_word[3];
static bool     g_no_clock, g_no_dbp, g_stuck;   /* a step that does not take */
static bool     g_no_block;                      /* a tamper flag that blocks nothing yet */

uint32_t np_host_warm_rd(np_warm_reg_t reg)
{
    switch (reg) {
    case NP_WARM_REG_APB_ENABLE: return g_apb;
    case NP_WARM_REG_DBPCR:      return g_dbp;
    case NP_WARM_REG_TAMP_SR:    return g_apb ? g_tamper : 0U;
    case NP_WARM_REG_WORD0: case NP_WARM_REG_WORD1: case NP_WARM_REG_WORD2:
        return (g_apb && (!g_tamper || g_no_block)) ? g_word[reg - NP_WARM_REG_WORD0] : 0U;
    default: return 0U;
    }
}

void np_host_warm_wr(np_warm_reg_t reg, uint32_t v)
{
    switch (reg) {
    case NP_WARM_REG_APB_ENABLE_SET: if (!g_no_clock) g_apb |= v; break;
    case NP_WARM_REG_DBPCR:          if (!g_no_dbp) g_dbp = v; break;
    case NP_WARM_REG_WORD0: case NP_WARM_REG_WORD1: case NP_WARM_REG_WORD2:
        if (g_apb && g_dbp && (!g_tamper || g_no_block) && !g_stuck) g_word[reg - NP_WARM_REG_WORD0] = v;
        break;
    default: break;
    }
}

static void system_reset(void) { g_apb = 0U; g_dbp = 0U; }
static void power_loss(void)   { system_reset(); memset(g_word, 0, sizeof(g_word)); g_tamper = 0U; }
static void tamper(void)       { memset(g_word, 0, sizeof(g_word)); }   /* confirmed, flag since cleared */
static void fresh(void)        { g_no_clock = g_no_dbp = g_stuck = g_no_block = false; power_loss(); (void)np_boot_selector_ready(); }

/* ── Opening it ───────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-28#a */
static void test_ready_only_when_a_word_can_be_written(void)
{
    fresh(); system_reset();
    CHECK(np_boot_selector_ready(), "after a system reset the store opens");
    CHECK(np_boot_selector_ready(), "and opens again: the probe never repeats a value");

    fresh(); system_reset(); g_no_clock = true;
    CHECK(!np_boot_selector_ready(), "no bus clock: not ready");
    fresh(); system_reset(); g_no_dbp = true;
    CHECK(!np_boot_selector_ready(), "no write access: not ready");
    fresh(); system_reset(); g_stuck = true;
    CHECK(!np_boot_selector_ready(), "writes ignored: not ready");
    fresh(); system_reset(); g_tamper = 1U;
    CHECK(!np_boot_selector_ready(), "a tamper flag is set: not ready");
    g_no_block = true;
    CHECK(!np_boot_selector_ready(), "nor when the words can still be written: they may be cleared next");

    bool any = false;
    np_bank_t b;
    fresh();
    for (int i = 0; i < 4; i++) { any = any || np_boot_selector_running_bank(&b); (void)np_boot_selector_ready(); }
    CHECK(!any, "opening the store does not invent a running bank");
}

/* ── What survives ────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-28#b */
static void test_the_trial_survives_a_warm_reset(void)
{
    np_bank_t b = NP_BANK_A;
    fresh();
    np_boot_selector_stage_ota(NP_BANK_B);
    for (unsigned i = 1U; i <= NP_BOOT_MAX_ATTEMPTS; i++) {
        system_reset();
        CHECK(np_boot_selector_ready() && np_boot_selector_ota_pending(), "the trial is still pending");
        (void)np_boot_selector_inc_attempts();
        CHECK(np_boot_selector_get_attempts() == i, "each boot of the candidate is counted");
    }
    (void)np_boot_selector_inc_attempts();
    CHECK(np_boot_selector_get_attempts() == NP_BOOT_MAX_ATTEMPTS, "the count stops at the limit");
    CHECK(np_boot_selector_running_bank(&b) && b == NP_BANK_B, "the candidate's bank is kept");

    np_boot_selector_rollback(NP_BANK_A);
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == 0U &&
          np_boot_selector_running_bank(&b) && b == NP_BANK_A, "a rollback ends the trial on the stable bank");
}

/* @verifies REQ-SW02-28#b */
static void test_the_reset_flag_is_its_own_word(void)
{
    fresh();
    np_boot_selector_stage_ota(NP_BANK_B);
    np_warm_store_write(NP_WARM_WORD_RESET, NP_WARM_RESET_IN_PROGRESS);   /* as the application does at R-3 */
    system_reset();
    CHECK(np_boot_selector_ready() && np_boot_selector_reset_in_progress(), "a warm reset keeps the factory-reset flag");
    CHECK(np_boot_selector_ota_pending(), "and does not disturb the trial");
    np_boot_selector_clear_reset_in_progress();
    CHECK(!np_boot_selector_reset_in_progress() && np_boot_selector_ota_pending(), "clearing it leaves the trial");
}

/* ── What a cleared store means ───────────────────────────────────────────── */

/* @verifies REQ-SW02-28#c */
static void test_a_cleared_store_is_a_power_loss(void)
{
    for (int t = 0; t < 2; t++) {
        np_bank_t b;
        fresh();
        np_boot_selector_stage_ota(NP_BANK_B);
        (void)np_boot_selector_inc_attempts();
        np_warm_store_write(NP_WARM_WORD_RESET, NP_WARM_RESET_IN_PROGRESS);
        if (t == 0) { power_loss(); (void)np_boot_selector_ready(); } else { tamper(); }

        CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == 0U &&
              !np_boot_selector_dfu_forced(), "no trial, no count, no DFU request");
        CHECK(!np_boot_selector_reset_in_progress(), "no factory-reset flag: the durable marker decides");
        CHECK(!np_boot_selector_running_bank(&b), "the running bank is not known, not bank A");

        (void)np_boot_selector_inc_attempts();
        np_boot_selector_confirm_boot();
        np_boot_selector_clear_ota_pending();
        np_boot_selector_clear_dfu_forced();
        CHECK(!np_boot_selector_running_bank(&b), "and nothing that names no bank makes it known");

        np_boot_selector_set_bank(NP_BANK_B);
        CHECK(np_boot_selector_running_bank(&b) && b == NP_BANK_B, "the next hand-over does");
    }
}

/* @verifies REQ-SW02-28#c */
static void test_a_word_this_module_did_not_write_is_nothing(void)
{
    static const uint32_t FOREIGN[] = { 0xFFFFFFFFU, 0x00000101U, 0x4E400101U, 0xCE500101U };
    np_bank_t b;
    for (unsigned i = 0U; i < sizeof(FOREIGN) / sizeof(FOREIGN[0]); i++) {
        fresh();
        np_warm_store_write(NP_WARM_WORD_BOOT, FOREIGN[i]);
        CHECK(!np_boot_selector_ota_pending() && !np_boot_selector_dfu_forced() &&
              !np_boot_selector_running_bank(&b), "a word without the magic says nothing");
    }
}

/* ── The hand-over's writer ───────────────────────────────────────────────── */

/* @verifies REQ-SW02-28#e */
static void test_an_attempt_is_counted_only_when_it_reads_back(void)
{
    fresh();
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(np_boot_selector_inc_attempts() && np_boot_selector_get_attempts() == 1U,
          "a write the store keeps: the attempt is counted");

    g_stuck = true;                              /* opened at this boot, then refuses writes */
    CHECK(!np_boot_selector_inc_attempts() && np_boot_selector_get_attempts() == 1U,
          "a write the store drops after it opened: not counted, and reported");
    g_stuck = false;

    g_tamper = 1U;                               /* a tamper flag raised since the open */
    CHECK(!np_boot_selector_inc_attempts(), "a tamper flag raised since the open: not counted");
    g_tamper = 0U;

    fresh();
    CHECK(!np_boot_selector_inc_attempts(), "nothing known (no trial): nothing to count");
}

/* @verifies REQ-SW02-24#d */
static void test_set_bank_writes_only_the_bank(void)
{
    fresh();
    np_boot_selector_set_bank(NP_BANK_B);
    CHECK(np_boot_selector_get_bank() == NP_BANK_B, "after a cable pull, the booted bank B is what the store reports");
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == 0U, "nothing else is set");

    fresh();
    np_boot_selector_stage_ota(NP_BANK_B);
    (void)np_boot_selector_inc_attempts();
    np_warm_store_write(NP_WARM_WORD_BOOT, np_warm_store_read(NP_WARM_WORD_BOOT) | (1UL << 16U));   /* DFU forced */
    np_boot_selector_set_bank(NP_BANK_A);
    CHECK(np_boot_selector_get_bank() == NP_BANK_A && np_boot_selector_ota_pending() &&
          np_boot_selector_get_attempts() == 1U && np_boot_selector_dfu_forced(),
          "a trial's pending flag, attempt count and the DFU request survive set_bank");
    np_boot_selector_clear_dfu_forced();
    CHECK(!np_boot_selector_dfu_forced() && np_boot_selector_ota_pending(), "clearing the DFU request leaves the trial");
    np_boot_selector_confirm_boot();
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_bank() == NP_BANK_A, "a confirmation ends the trial, same bank");
}

int main(void)
{
    test_an_attempt_is_counted_only_when_it_reads_back();
    test_ready_only_when_a_word_can_be_written();
    test_the_trial_survives_a_warm_reset();
    test_the_reset_flag_is_its_own_word();
    test_a_cleared_store_is_a_power_loss();
    test_a_word_this_module_did_not_write_is_nothing();
    test_set_bank_writes_only_the_bank();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

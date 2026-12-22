/*
 * NeurOne Bootloader — the warm-reset words on the STM32N657, on a model of its backup domain
 * Requirement: REQ-SW02-27 (NP-SW-001 §5.2.2); OI-FWHUB-55
 *
 * Runs the REAL np_boot_selector.c and np_warm_word_n657.c against a model of the
 * three things they touch: RCC's RTCAPB clock enable, PWR_DBPCR and the 32 TAMP
 * backup registers.  The model keeps what the part keeps:
 *
 *   - a system reset (watchdog, software) turns the bus clock off and protects the
 *     backup domain again, and keeps the backup registers;
 *   - a power removal or a tamper clears the backup registers;
 *   - a backup register cannot be reached with the bus clock off, and ignores a
 *     write while the domain is protected;
 *   - once the boot hardware key is locked, registers 0 to 7 read 0 and ignore
 *     writes; with TAMP_CR2.BKBLOCK set, all of them do.
 *
 * It does not prove the model is the part: it is written from the same ST sources
 * as the code (np_warm_word_n657.h).  The addresses are checked against ST's header
 * where the driver is compiled (np_platform_warm_word.c).
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_boot_selector.h"
#include "np_config.h"
#include "np_warm_word.h"
#include "np_warm_word_n657.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* ── The model ───────────────────────────────────────────────────────────── */

static struct {
    uint32_t    enr1;            /* RCC_APB4ENR1                                   */
    uint32_t    dbpcr;           /* PWR_DBPCR                                      */
    uint32_t    bkp[NP_WARM_N657_BKP_COUNT];
    bool        bhk_locked;      /* TAMP_SECCFGR.BHKLOCK                           */
    bool        bkblock;         /* TAMP_CR2.BKBLOCK                               */
    bool        clock_stuck;     /* the clock enable never takes                   */
    bool        dbp_stuck;       /* DBP never takes                                */
    uint32_t    written;         /* backup registers written, one bit each         */
    const char *breach;          /* the first rule the code broke, or NULL         */
} m;

static void breach(const char *what) { if (m.breach == NULL) m.breach = what; }

static int bkp_index(uint32_t addr)
{
    if (addr < NP_N657_TAMP_BKPR(0) || addr > NP_N657_TAMP_BKPR(NP_WARM_N657_BKP_COUNT - 1U) ||
        (addr - NP_N657_TAMP_BKPR(0)) % 4U != 0U) {
        return -1;
    }
    return (int)((addr - NP_N657_TAMP_BKPR(0)) / 4U);
}

static bool bkp_reachable(int i)
{
    if ((m.enr1 & NP_N657_RCC_RTCAPB) == 0U) { breach("a backup register reached with the bus clock off"); return false; }
    if (m.bkblock) return false;
    if (m.bhk_locked && i <= (int)NP_WARM_N657_BKP_BHK_LAST) return false;
    return true;
}

static uint32_t model_read(uint32_t addr)
{
    if (addr == NP_N657_RCC_APB4ENR1) return m.enr1;
    if (addr == NP_N657_PWR_DBPCR)    return m.dbpcr;
    int i = bkp_index(addr);
    if (i < 0) { breach("read of a register outside the map"); return 0U; }
    return bkp_reachable(i) ? m.bkp[i] : 0U;
}

static void model_write(uint32_t addr, uint32_t value)
{
    if (addr == NP_N657_RCC_APB4ENSR1) {             /* write 1 to set */
        if (!m.clock_stuck) m.enr1 |= value;
        return;
    }
    if (addr == NP_N657_PWR_DBPCR) {
        if (!m.dbp_stuck) m.dbpcr = value & NP_N657_PWR_DBP;
        return;
    }
    int i = bkp_index(addr);
    if (i < 0) { breach("write to a register outside the map"); return; }
    if (!bkp_reachable(i)) return;
    if ((m.dbpcr & NP_N657_PWR_DBP) == 0U) return;    /* protected: ignored */
    m.bkp[i] = value;
    m.written |= 1UL << i;
}

static const np_warm_n657_bus_t MODEL_BUS = { model_read, model_write };
const np_warm_n657_bus_t *np_warm_n657_bus(void) { return &MODEL_BUS; }

/* ── Events ──────────────────────────────────────────────────────────────── */

static void system_reset(void) { m.enr1 = 0U; m.dbpcr = 0U; }            /* backup registers kept */
static void tamper(void)       { memset(m.bkp, 0, sizeof(m.bkp)); }
static void power_removal(void)
{
    memset(&m, 0, sizeof(m));
}

static uint32_t boot_bkp(void)  { return m.bkp[NP_WARM_N657_BKP_BOOT]; }

/* ── Tests ───────────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-27#a */
static void test_the_words_are_backup_registers_8_and_9(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    CHECK(m.written == (1UL << NP_WARM_N657_BKP_BOOT), "the boot word is TAMP_BKP8R, and nothing else is written");
    CHECK((boot_bkp() & NP_SNVS_OTA_PENDING) != 0U && (boot_bkp() & NP_SNVS_BANK_MASK) == NP_SNVS_BANK_B,
          "with the boot word's layout");

    m.written = 0U;
    CHECK(np_warm_word_write(NP_WARM_WORD_FACTORY_RESET, 1U) &&
          m.written == (1UL << NP_WARM_N657_BKP_FACTORY_RESET) && m.bkp[NP_WARM_N657_BKP_FACTORY_RESET] == 1U,
          "the factory reset's flag is TAMP_BKP9R");
    CHECK(np_boot_selector_ota_pending() && np_boot_selector_get_bank() == NP_BANK_B,
          "and writing it leaves the boot word alone");
    CHECK(m.breach == NULL, "no register outside the map was touched");
}

/* @verifies REQ-SW02-27#a */
static void test_a_trial_counts_across_warm_resets_and_runs_out(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    for (uint8_t n = 1U; n <= NP_BOOT_MAX_ATTEMPTS; n++) {
        system_reset();                                /* the watchdog: the candidate hung */
        CHECK(np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == (uint8_t)(n - 1U),
              "after a warm reset the trial and its count are still there");
        CHECK(np_boot_selector_inc_attempts(), "and the next attempt is counted");
    }
    system_reset();
    CHECK(np_boot_selector_get_attempts() >= NP_BOOT_MAX_ATTEMPTS,
          "the attempt limit is reached, so the bootloader abandons the trial");
    CHECK(m.breach == NULL, "(no register reached with its clock off)");
}

/* @verifies REQ-SW02-27#a */
static void test_the_boot_hardware_key_lock_does_not_reach_the_words(void)
{
    power_removal();
    m.bhk_locked = true;
    np_boot_selector_stage_ota(NP_BANK_B);
    system_reset();
    CHECK(np_boot_selector_inc_attempts() && np_boot_selector_get_attempts() == 1U,
          "with registers 0 to 7 locked, the trial is still counted");
    CHECK(np_warm_word_write(NP_WARM_WORD_FACTORY_RESET, 1U) &&
          np_warm_word_read(NP_WARM_WORD_FACTORY_RESET) == 1U, "and the factory reset's flag still holds");
}

/* @verifies REQ-SW02-27#a */
static void test_a_power_removal_or_a_tamper_reads_as_nothing_pending(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    (void)np_boot_selector_inc_attempts();
    (void)np_warm_word_write(NP_WARM_WORD_FACTORY_RESET, 1U);
    tamper();
    system_reset();
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_bank() == NP_BANK_A &&
          np_boot_selector_get_attempts() == 0U && !np_boot_selector_dfu_forced(),
          "a tamper: bank A, no trial, no count (the boot is the eMMC's, REQ-SW02-24)");
    CHECK(np_warm_word_read(NP_WARM_WORD_FACTORY_RESET) == 0U,
          "and no reset in progress (found instead from Config's marker, NP-FW-NVRAM-001 §3.4.1)");

    np_boot_selector_stage_ota(NP_BANK_B);
    power_removal();
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_bank() == NP_BANK_A,
          "a power removal reads the same");
}

/* @verifies REQ-SW02-27#b */
static void test_every_access_opens_the_clock_and_write_access(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    system_reset();
    CHECK(m.enr1 == 0U && m.dbpcr == 0U, "(a system reset closed both)");
    CHECK(np_boot_selector_ota_pending(), "a read after a system reset opens the clock first");
    system_reset();
    CHECK(np_boot_selector_inc_attempts() && np_boot_selector_get_attempts() == 1U,
          "a write after a system reset opens write access first, and is kept");
    CHECK((m.enr1 & NP_N657_RCC_RTCAPB) != 0U && (m.dbpcr & NP_N657_PWR_DBP) != 0U, "both are open");
    CHECK(m.breach == NULL, "no backup register was reached with its clock off");
}

/* @verifies REQ-SW02-27#b */
static void test_an_access_that_does_not_open_reads_0_and_writes_nothing(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    system_reset();
    m.clock_stuck = true;
    CHECK(np_warm_word_read(NP_WARM_WORD_BOOT) == 0U && !np_warm_word_write(NP_WARM_WORD_BOOT, 5U),
          "the clock does not enable: the word reads 0 and a write is reported dropped");
    CHECK(m.breach == NULL, "and no backup register was reached with its clock off");

    m.clock_stuck = false;
    m.dbp_stuck = true;
    uint32_t before = boot_bkp();
    CHECK(!np_warm_word_write(NP_WARM_WORD_BOOT, 5U) && boot_bkp() == before,
          "write access does not open: no write, reported dropped");
}

/* @verifies REQ-SW02-27#c */
static void test_an_attempt_the_word_does_not_keep_is_not_counted(void)
{
    power_removal();
    np_boot_selector_stage_ota(NP_BANK_B);
    system_reset();
    m.dbp_stuck = true;
    CHECK(!np_boot_selector_inc_attempts(), "write access stuck closed: the attempt is not counted");

    m.dbp_stuck = false;
    m.bkblock = true;
    CHECK(!np_boot_selector_inc_attempts(), "TAMP_CR2.BKBLOCK set: the attempt is not counted");

    m.bkblock = false;
    CHECK(np_boot_selector_inc_attempts() && np_boot_selector_get_attempts() == 1U,
          "a word that works counts it");
}

int main(void)
{
    test_the_words_are_backup_registers_8_and_9();
    test_a_trial_counts_across_warm_resets_and_runs_out();
    test_the_boot_hardware_key_lock_does_not_reach_the_words();
    test_a_power_removal_or_a_tamper_reads_as_nothing_pending();
    test_every_access_opens_the_clock_and_write_access();
    test_an_access_that_does_not_open_reads_0_and_writes_nothing();
    test_an_attempt_the_word_does_not_keep_is_not_counted();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

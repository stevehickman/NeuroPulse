/*
 * NeurOne Bootloader — the SNVS_LPGPR0 boot selector, host tests (OI-NVRAM-32)
 * Requirement: REQ-SW02-24 (d) (NP-SW-001 §5.2.2)
 *
 * Runs the REAL np_boot_selector.c against a RAM word standing in for the boot
 * word, SNVS_LPGPR0 (np_warm_word.h, defined below). What it checks is the
 * one new writer, np_boot_selector_set_bank(), which the bootloader calls just
 * before it jumps so that the bank the application reads is the bank booted.
 */
#include <stdint.h>
#include <stdio.h>
#include "np_config.h"
#include "np_boot_selector.h"
#include "np_warm_word.h"

static volatile uint32_t np_host_snvs_lpgpr0;

uint32_t np_warm_word_read(np_warm_word_t w) { return (w == NP_WARM_WORD_BOOT) ? np_host_snvs_lpgpr0 : 0U; }
bool     np_warm_word_write(np_warm_word_t w, uint32_t v)
{
    if (w != NP_WARM_WORD_BOOT) return false;
    np_host_snvs_lpgpr0 = v;
    return true;
}

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s (%s:%d)\n", m, __FILE__, __LINE__); g_fail++; } } while (0)

/* @verifies REQ-SW02-24#d */
static void test_set_bank_writes_only_the_bank(void)
{
    /* A power removal leaves the register at 0: bank A, nothing pending. */
    np_host_snvs_lpgpr0 = 0U;
    np_boot_selector_set_bank(NP_BANK_B);
    CHECK(np_boot_selector_get_bank() == NP_BANK_B, "after a cable pull, the booted bank B is what the register reports");
    CHECK(!np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == 0U,
          "nothing else is set");

    /* During a trial: OTA_PENDING, the attempt count and DFU_FORCED are kept. */
    np_host_snvs_lpgpr0 = 0U;
    np_boot_selector_stage_ota(NP_BANK_B);
    np_boot_selector_inc_attempts();
    np_host_snvs_lpgpr0 |= NP_SNVS_DFU_FORCED;
    np_boot_selector_set_bank(NP_BANK_B);
    CHECK(np_boot_selector_ota_pending() && np_boot_selector_get_attempts() == 1U &&
          np_boot_selector_dfu_forced() && np_boot_selector_get_bank() == NP_BANK_B,
          "a trial's pending flag, attempt count and DFU_FORCED survive set_bank");

    /* A fallback to A: the register follows. */
    np_boot_selector_set_bank(NP_BANK_A);
    CHECK(np_boot_selector_get_bank() == NP_BANK_A && np_boot_selector_ota_pending() &&
          np_boot_selector_get_attempts() == 1U, "set_bank(A) changes the bank only");
    CHECK((np_host_snvs_lpgpr0 & ~(NP_SNVS_BANK_MASK | NP_SNVS_ATTEMPTS_MASK | NP_SNVS_OTA_PENDING |
                                   NP_SNVS_DFU_FORCED)) == 0U, "no reserved bit is touched");
}

int main(void)
{
    test_set_bank_writes_only_the_bank();
    if (g_fail != 0) { printf("FAILED (%d)\n", g_fail); return 1; }
    printf("OK\n");
    return 0;
}

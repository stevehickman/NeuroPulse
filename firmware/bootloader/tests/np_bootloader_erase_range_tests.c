/*
 * NeurOne Bootloader — eMMC erase range check, host tests (OI-PRIV-27 (g), NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-EMMC-002 §B.3 (R-5), NP-SW-001 REQ-SW02-17
 *
 * np_emmc_erase() drives USDHC2 and cannot run on a host.  The decision it makes
 * before CMD35 is in np_emmc_erase_range.h and is checked here: where the
 * erase group comes from (JESD84-B51 §7.4.44, §7.4.72), and which ranges are
 * refused because the device would round them out to whole groups (§6.6.9).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "np_emmc_erase_range.h"

static int g_fail;
#define CHECK(c, m) do { if (c) { printf("PASS: %s\n", m); } else { printf("FAIL: %s\n", m); g_fail++; } } while (0)

#define EXT_CSD_SIZE 512U
#define G512K  (1UL * NP_EMMC_HC_ERASE_UNIT_SECTORS)   /* HC_ERASE_GRP_SIZE 1 */
#define G1M    (2UL * NP_EMMC_HC_ERASE_UNIT_SECTORS)   /* HC_ERASE_GRP_SIZE 2 */
#define G2M    (4UL * NP_EMMC_HC_ERASE_UNIT_SECTORS)   /* HC_ERASE_GRP_SIZE 4 */

static void ext_csd_with(uint8_t buf[EXT_CSD_SIZE], uint8_t group_def, uint8_t hc_size)
{
    memset(buf, 0, EXT_CSD_SIZE);
    buf[NP_EMMC_EXTCSD_ERASE_GROUP_DEF]   = group_def;
    buf[NP_EMMC_EXTCSD_HC_ERASE_GRP_SIZE] = hc_size;
}

/* @verifies REQ-SW02-17#a */
static void test_group_size_is_hc_unit_times_size_when_enabled(void)
{
    uint8_t e[EXT_CSD_SIZE];
    ext_csd_with(e, 0x01U, 1U);
    CHECK(np_emmc_erase_group_sectors(e) == 1024U, "HC_ERASE_GRP_SIZE 1 is 512 KiB, 1024 sectors");
    ext_csd_with(e, 0x01U, 2U);
    CHECK(np_emmc_erase_group_sectors(e) == 2048U, "HC_ERASE_GRP_SIZE 2 is 1 MiB, 2048 sectors");
    ext_csd_with(e, 0x01U, 0xFFU);
    CHECK(np_emmc_erase_group_sectors(e) == 255U * 1024U, "HC_ERASE_GRP_SIZE 0xFF is 255 x 512 KiB");
}

/* @verifies REQ-SW02-17#a */
static void test_group_size_unknown_when_disabled_or_unsupported(void)
{
    uint8_t e[EXT_CSD_SIZE];
    ext_csd_with(e, 0x00U, 2U);
    CHECK(np_emmc_erase_group_sectors(e) == 0U, "ERASE_GROUP_DEF clear: the CSD group applies, unknown here");
    ext_csd_with(e, 0xFEU, 2U);
    CHECK(np_emmc_erase_group_sectors(e) == 0U, "only bit 0 of ERASE_GROUP_DEF enables");
    ext_csd_with(e, 0x01U, 0U);
    CHECK(np_emmc_erase_group_sectors(e) == 0U, "HC_ERASE_GRP_SIZE 0: no high-capacity unit");
}

/* @verifies REQ-SW02-17#b */
static void test_unknown_group_refuses_every_erase(void)
{
    CHECK(np_emmc_erase_range_check(NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA, 0U) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "no known group: the UHDR erase is refused");
    CHECK(np_emmc_erase_range_check(0U, G512K, 0U) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "no known group: even a 512 KiB range at 0 is refused");
}

/* @verifies REQ-SW02-17#b */
static void test_range_off_a_group_boundary_is_refused(void)
{
    CHECK(np_emmc_erase_range_check(G512K + 1U, G512K, G512K) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "start one sector past a boundary: refused, the device would round it down");
    CHECK(np_emmc_erase_range_check(G512K, G512K + 1U, G512K) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "end one sector into the next group: refused, that group would be erased whole");
    CHECK(np_emmc_erase_range_check(G512K, G512K - 1U, G512K) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "a partial group: refused");
    CHECK(np_emmc_erase_range_check(G1M, 2U * G1M, G1M) == NP_OK,
          "whole groups on a boundary: accepted");
}

/* @verifies REQ-SW02-17#b */
static void test_empty_or_wrapping_range_is_refused(void)
{
    CHECK(np_emmc_erase_range_check(0U, 0U, G512K) == NP_ERR_INVALID_ARG,
          "an empty range is refused (CMD36 would name lba - 1)");
    CHECK(np_emmc_erase_range_check(UINT32_MAX - G512K + 2U, G512K, 1U) == NP_ERR_INVALID_ARG,
          "a range whose last sector wraps past 2^32 - 1 is refused");
    CHECK(np_emmc_erase_range_check(UINT32_MAX - G512K + 1U, G512K, 1U) == NP_OK,
          "a range ending exactly on sector 2^32 - 1 is not mistaken for a wrap");
}

typedef struct { const char *name; uint32_t lba; uint32_t count; } part_t;

static const part_t ERASED_PARTS[] = {
    { "Bank A",  NP_BANK_A_LBA_START,  NP_BANK_SIZE_LBA },
    { "Bank B",  NP_BANK_B_LBA_START,  NP_BANK_SIZE_LBA },
    { "Config",  NP_CONFIG_LBA_START,  NP_CONFIG_SIZE_LBA },
    { "SHDR",    NP_SHDR_LBA_START,    NP_SHDR_SIZE_LBA },
    { "UHDR",    NP_UHDR_LBA_START,    NP_UHDR_SIZE_LBA },
    { "Scratch", NP_SCRATCH_LBA_START, NP_SCRATCH_SIZE_LBA },
};

/* @verifies REQ-SW02-17#c */
static void test_every_erased_partition_is_whole_groups_up_to_1_mib(void)
{
    int ok512 = 1, ok1m = 1;
    for (size_t i = 0; i < sizeof(ERASED_PARTS) / sizeof(ERASED_PARTS[0]); i++) {
        if (np_emmc_erase_range_check(ERASED_PARTS[i].lba, ERASED_PARTS[i].count, G512K) != NP_OK) ok512 = 0;
        if (np_emmc_erase_range_check(ERASED_PARTS[i].lba, ERASED_PARTS[i].count, G1M)   != NP_OK) ok1m = 0;
    }
    CHECK(ok512, "every erased partition is whole 512 KiB groups");
    CHECK(ok1m,  "every erased partition is whole 1 MiB groups");
}

/* @verifies REQ-SW02-17#b,c */
static void test_larger_group_refuses_config_rather_than_over_erasing(void)
{
    /* Config starts at 261 MiB: with a 2 MiB group the device would round
     * the start down to 260 MiB, inside Safety MCU staging. */
    CHECK((NP_CONFIG_LBA_START / NP_LBA_PER_MIB) == 261UL, "Config starts at 261 MiB");
    CHECK(np_emmc_erase_range_check(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA, G2M) == NP_ERR_EMMC_ERASE_UNALIGNED,
          "2 MiB group: the Config erase is refused, not rounded into Safety MCU staging");
}

int main(void)
{
    test_group_size_is_hc_unit_times_size_when_enabled();
    test_group_size_unknown_when_disabled_or_unsupported();
    test_unknown_group_refuses_every_erase();
    test_range_off_a_group_boundary_is_refused();
    test_empty_or_wrapping_range_is_refused();
    test_every_erased_partition_is_whole_groups_up_to_1_mib();
    test_larger_group_refuses_config_rather_than_over_erasing();
    printf("%s: %d failure(s)\n", g_fail ? "FAILED" : "PASSED", g_fail);
    return g_fail ? 1 : 0;
}

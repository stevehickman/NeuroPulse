/*
 * NeurOne Bootloader — eMMC erase range check (OI-PRIV-27 (g), NP-PRIV-ANALYSIS-004)
 * Document: NP-FW-EMMC-002 §B.3 (R-5), NP-SW-001 REQ-SW02-17
 *
 * ── Why an erase is checked before it is sent ───────────────────────────────
 *
 * An eMMC ERASE does not act on the range it is given.  It acts on whole erase
 * groups.  JEDEC JESD84-B51 §6.6.9: "The Device will ignore all LSB's below the
 * Erase Group size, effectively rounding the address down to the Erase Group
 * boundary."  So an erase whose start is not on a group boundary also erases
 * the end of the partition before it, and the group holding its last sector is
 * erased whole.  The partition map (np_config.h) is aligned to 1 MiB.  Config
 * starts at 261 MiB, so on a part whose erase group is larger than 1 MiB, the
 * factory reset's erase of Config would also erase the end of the Safety MCU
 * staging partition.
 *
 * So np_emmc_erase() reads EXT_CSD and refuses, before CMD35, any range that
 * does not start and end on the device's erase-group boundaries.  It never
 * lets the device round.
 *
 * ── Where the group size comes from ─────────────────────────────────────────
 *
 * JESD84-B51 §7.4.72: with ERASE_GROUP_DEF [175] bit 0 set, the device uses
 * the high-capacity erase unit; with it clear (the power-on default), it uses
 * the CSD's.  §7.4.44: the high-capacity unit is 512 KiB x HC_ERASE_GRP_SIZE
 * [224], and 0 means "No support for high-capacity erase-unit size".  This
 * bootloader never reads the CSD, so the high-capacity unit is the only group
 * size it can know.  np_emmc_init() sets ERASE_GROUP_DEF, as §6.2.5 already
 * requires on a partitioned device.  If ERASE_GROUP_DEF reads back clear, or
 * HC_ERASE_GRP_SIZE is 0, the group size is unknown and every erase is
 * refused (fail closed).
 *
 * The partition map works with a group of 512 KiB or 1 MiB (HC_ERASE_GRP_SIZE
 * 1 or 2).  A part with a larger group cannot erase Config, so it cannot
 * complete a factory reset, and that shows at part qualification
 * (OI-EMMC2-03).  The map is never silently over-erased.
 */
#ifndef NP_EMMC_ERASE_RANGE_H
#define NP_EMMC_ERASE_RANGE_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"

#define NP_EMMC_EXTCSD_ERASE_GROUP_DEF      175U    /* R/W/E_P, bit 0 ENABLE */
#define NP_EMMC_EXTCSD_HC_ERASE_GRP_SIZE    224U    /* RO, 512 KiB units     */
#define NP_EMMC_ERASE_GROUP_DEF_ENABLE      0x01U
/* 512 KiB / 512-byte sectors: §7.4.44's unit in the units this API counts. */
#define NP_EMMC_HC_ERASE_UNIT_SECTORS       ((512UL * 1024UL) / NP_EMMC_SECTOR_SIZE)

/* Every partition the bootloader erases starts and ends on a 1 MiB boundary,
 * so any erase group that divides 1 MiB divides every range.  If the map
 * moves off that grid, this fails the build. */
_Static_assert((NP_LBA_PER_MIB % NP_EMMC_HC_ERASE_UNIT_SECTORS) == 0UL,
               "1 MiB is whole 512 KiB erase units");
_Static_assert((NP_BANK_A_LBA_START   % NP_LBA_PER_MIB) == 0UL &&
               (NP_BANK_B_LBA_START   % NP_LBA_PER_MIB) == 0UL &&
               (NP_BANK_SIZE_LBA      % NP_LBA_PER_MIB) == 0UL &&
               (NP_CONFIG_LBA_START   % NP_LBA_PER_MIB) == 0UL &&
               (NP_CONFIG_SIZE_LBA    % NP_LBA_PER_MIB) == 0UL &&
               (NP_SHDR_LBA_START     % NP_LBA_PER_MIB) == 0UL &&
               (NP_SHDR_SIZE_LBA      % NP_LBA_PER_MIB) == 0UL &&
               (NP_UHDR_LBA_START     % NP_LBA_PER_MIB) == 0UL &&
               (NP_UHDR_SIZE_LBA      % NP_LBA_PER_MIB) == 0UL &&
               (NP_SCRATCH_LBA_START  % NP_LBA_PER_MIB) == 0UL &&
               (NP_SCRATCH_SIZE_LBA   % NP_LBA_PER_MIB) == 0UL,
               "every erased partition is on the 1 MiB grid");

/* The erase group in 512-byte sectors, or 0 when it is unknown. */
static inline uint32_t np_emmc_erase_group_sectors(const uint8_t *ext_csd)
{
    if ((ext_csd[NP_EMMC_EXTCSD_ERASE_GROUP_DEF] & NP_EMMC_ERASE_GROUP_DEF_ENABLE) == 0U) {
        return 0U;
    }
    return (uint32_t)ext_csd[NP_EMMC_EXTCSD_HC_ERASE_GRP_SIZE] *
           (uint32_t)NP_EMMC_HC_ERASE_UNIT_SECTORS;
}

/* NP_OK only when [lba, lba + count) is non-empty, does not wrap, and starts and
 * ends on a boundary of a known erase group.  Anything else is refused, and
 * nothing is sent. */
static inline np_status_t np_emmc_erase_range_check(uint32_t lba, uint32_t count,
                                                    uint32_t group_sectors)
{
    if (count == 0U || lba > UINT32_MAX - (count - 1U)) {   /* last sector fits */
        return NP_ERR_INVALID_ARG;
    }
    if (group_sectors == 0U) {
        return NP_ERR_EMMC_ERASE_UNALIGNED;
    }
    if ((lba % group_sectors) != 0U || (count % group_sectors) != 0U) {
        return NP_ERR_EMMC_ERASE_UNALIGNED;
    }
    return NP_OK;
}

#endif /* NP_EMMC_ERASE_RANGE_H */

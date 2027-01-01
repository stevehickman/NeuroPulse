/*
 * NeurOne SW-02 Platform Layer — the factory reset's eMMC seams (OI-RESET-01)
 * Document: NP-FW-EMMC-002 §B.3 (R-5, R-6, R-7, R-7a), NP-SW-001 REQ-SW02-13, -17, -18, -19, -21
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * EVERY CALL HERE FAILS until the board declares how the eMMC is connected
 * (np_board_emmc.h, OI-FWHUB-62): np_emmc_init() refuses.
 *
 * The first SW-02 platform seams that are drivers rather than traps.  They run
 * on np_emmc_sdmmc.c, which the bootloader links too (NP-SW-CI-001 §4.20).
 *
 * ── What these seams decide ─────────────────────────────────────────────────
 *
 * Nothing.  R-5's decision, whether the UHDR range is whole erase groups, is in
 * np_factory_reset.c, and np_emmc_erase() makes it again before CMD35.  R-7a's
 * decisions, whether the part offers SANITIZE and whether its removal type is
 * an approved one, are in np_emmc_sanitize_run().  Each seam brings the card
 * up (np_emmc_init(), which does nothing once it has succeeded), calls the
 * driver, and maps any failure to NP_RESET_ERR_SANITIZE, the status the
 * contract in np_factory_reset.h gives every eMMC failure.  A failure keeps the
 * reset in progress; nothing here reports a step done that did not complete.
 *
 * ── Known limits (OI-RESET-01) ──────────────────────────────────────────────
 *
 *   - One caller at a time.  The driver keeps its state in file-scope statics
 *     and takes no lock.  The factory reset is its only caller once tasks run;
 *     np_storage_health_hal_read() and the retained store (np_platform_retained.c)
 *     call it in bring-up, before any exists.
 *     The session-log backing (np_log_hal_part_*) and the UHDR file seams that
 *     will also use the eMMC still trap.  Before either is built, the driver
 *     needs a lock or a single owning task, or two callers will interleave
 *     commands on one bus.
 *   - The card is identified again.  np_emmc_init() sends CMD0, so the
 *     application starts from the idle state rather than trusting the state
 *     the bootloader left, which is correct and costs one identification.
 *   - The waits are cycle-counted spins, sized for a 600 MHz core.  On a slower
 *     clock every bound is longer than stated, never shorter.
 */

#include <stdint.h>

#include "np_config.h"
#include "np_emmc.h"
#include "np_emmc_erase_range.h"
#include "np_emmc_sanitize.h"
#include "np_factory_reset.h"
#include "np_storage_health.h"

/* R-5: the device's erase group, from EXT_CSD as read now. */
np_reset_status_t np_factory_reset_hal_erase_group_sectors(uint32_t *group_sectors)
{
    static uint8_t s_ext_csd[NP_EMMC_EXT_CSD_SIZE];

    if (group_sectors == 0) {
        return NP_RESET_ERR_SANITIZE;
    }
    *group_sectors = 0U;
    if (np_emmc_init() != NP_OK || np_emmc_read_ext_csd(s_ext_csd) != NP_OK) {
        return NP_RESET_ERR_SANITIZE;
    }
    *group_sectors = np_emmc_erase_group_sectors(s_ext_csd);
    return NP_RESET_OK;
}

/* R-5: ERASE exactly [lba, lba + count) of the user area, where the data
 * partitions are.  np_emmc_erase() re-checks the range against the group and
 * refuses it unaligned. */
np_reset_status_t np_factory_reset_hal_erase_range(uint32_t lba, uint32_t count)
{
    if (np_emmc_init() != NP_OK ||
        np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK ||
        np_emmc_erase(lba, count) != NP_OK) {
        return NP_RESET_ERR_SANITIZE;
    }
    return NP_RESET_OK;
}

/* R-6 and R-7: zeros written over the whole partition, every chunk confirmed
 * (np_emmc_zero(), REQ-SW02-21; OI-RESET-02, OI-RESET-03).  Writing, not
 * erasing, is NP-FW-EMMC-002 §B.3's method; the old contents left in
 * wear-levelled blocks are purged by R-7a's SANITIZE.  R-7 also removes the
 * R-3 marker, which lives in Config: np_factory_reset.c runs R-7 after R-3's
 * verify and R-6, and §B.4 covers a loss of power between them. */
static np_reset_status_t zero_partition(uint32_t lba, uint32_t count)
{
    if (np_emmc_init() != NP_OK ||
        np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK ||
        np_emmc_zero(lba, count) != NP_OK) {
        return NP_RESET_ERR_SANITIZE;
    }
    return NP_RESET_OK;
}

np_reset_status_t np_factory_reset_hal_zero_shdr(void)
{
    return zero_partition(NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA);
}

np_reset_status_t np_factory_reset_hal_zero_config(void)
{
    return zero_partition(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA);
}

/* R-7a: SANITIZE, never a fallback to a plain erase (REQ-SW02-13). */
np_reset_status_t np_factory_reset_hal_purge_unmapped(void)
{
    if (np_emmc_init() != NP_OK || np_emmc_sanitize() != NP_OK) {
        return NP_RESET_ERR_SANITIZE;
    }
    return NP_RESET_OK;
}

/* REQ-FWHUB-153: PRE_EOL_INFO and DEVICE_LIFE_TIME_EST_TYP_A (np_storage_health.h gives the byte numbers' source).
 * Called once, in bring-up, before any task exists. */
#define EXTCSD_PRE_EOL_INFO              267U
#define EXTCSD_DEVICE_LIFE_TIME_EST_TYP_A 268U

np_hub_status_t np_storage_health_hal_read(uint8_t *pre_eol_info, uint8_t *life_time_est_a)
{
    static uint8_t s_ext_csd[NP_EMMC_EXT_CSD_SIZE];

    if (np_emmc_init() != NP_OK || np_emmc_read_ext_csd(s_ext_csd) != NP_OK) {
        return NP_HUB_ERR_STORE_IO;
    }
    *pre_eol_info    = s_ext_csd[EXTCSD_PRE_EOL_INFO];
    *life_time_est_a = s_ext_csd[EXTCSD_DEVICE_LIFE_TIME_EST_TYP_A];
    return NP_HUB_OK;
}

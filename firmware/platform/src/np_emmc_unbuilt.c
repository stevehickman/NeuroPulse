/*
 * NeurOne SW-02 Platform Layer — the eMMC driver, STM32N657, NOT BUILT
 * Document: NP-SW-CI-001 §4.16; NP-SW-001 REQ-SW02-13, -17, -18, -19, -21
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Stands in for firmware/bootloader/src/np_emmc.c, which drives the i.MX
 * RT1062's USDHC2 and must not run on this part: its register addresses belong
 * to other peripherals here.  The STM32N657 driver (SDMMC) replaces this file,
 * behind the same np_emmc.h, and np_platform_emmc.c above it does not change.
 *
 * Every call fails with NP_ERR_EMMC_INIT, the status the real driver gives
 * before np_emmc_init() has succeeded, and np_emmc_init() never succeeds.  So a
 * factory reset fails, and stays marked in progress, instead of reporting an
 * erase that did not happen.  A read clears its buffer, so nothing can use what
 * was in it before.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "np_config.h"
#include "np_emmc.h"

np_status_t np_emmc_init(void)
{
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_switch_partition(uint8_t part)
{
    (void)part;
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_erase(uint32_t lba, uint32_t count)
{
    (void)lba;
    (void)count;
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_zero(uint32_t lba, uint32_t count)
{
    (void)lba;
    (void)count;
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_sanitize(void)
{
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_read_ext_csd(uint8_t *ext_csd)
{
    if (ext_csd != NULL) {
        memset(ext_csd, 0, 512U);   /* EXT_CSD is one 512-byte block (np_emmc.h) */
    }
    return NP_ERR_EMMC_INIT;
}

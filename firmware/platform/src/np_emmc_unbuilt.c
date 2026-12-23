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
 * was in it before.  np_bootloader links this file too: with no bank readable it
 * boots nothing, and with no RPMB the rollback floor is unreadable.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "np_config.h"
#include "np_emmc.h"
#include "np_emmc_rpmb.h"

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

np_status_t np_emmc_read_cid(uint8_t cid[16])
{
    if (cid != NULL) {
        memset(cid, 0, 16U);
    }
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count)
{
    (void)lba;
    /* Whole sectors, as the driver would have written.  A count whose byte size
     * does not fit 32 bits is no real buffer, so it is left alone. */
    if (buf != NULL && count <= UINT32_MAX / NP_EMMC_SECTOR_SIZE) {
        memset(buf, 0, count * NP_EMMC_SECTOR_SIZE);
    }
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count)
{
    (void)lba;
    (void)buf;
    (void)count;
    return NP_ERR_EMMC_INIT;
}

np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count)
{
    return np_emmc_write(lba, buf, count);
}

static np_status_t rpmb_write_frame(void *ctx, const uint8_t frame[NP_RPMB_FRAME_SIZE],
                                    bool reliable)
{
    (void)ctx;
    (void)frame;
    (void)reliable;
    return NP_ERR_EMMC_INIT;
}

static np_status_t rpmb_read_frame(void *ctx, uint8_t frame[NP_RPMB_FRAME_SIZE])
{
    (void)ctx;
    memset(frame, 0, NP_RPMB_FRAME_SIZE);
    return NP_ERR_EMMC_INIT;
}

const np_rpmb_ops_t *np_emmc_rpmb_ops(void)
{
    static const np_rpmb_ops_t OPS = { rpmb_write_frame, rpmb_read_frame, NULL };
    return &OPS;
}

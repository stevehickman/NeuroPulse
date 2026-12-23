/*
 * NeurOne Bootloader — eMMC Interface
 * Document: NP-FW-EMMC-001 Rev 1 §3, §8
 */

#ifndef NP_EMMC_H
#define NP_EMMC_H

#include "np_types.h"

/* ── Public API ───────────────────────────────────────────────────────────── */

/* Start the controller and identify the eMMC.  Fails until the board declares */
/* its connection (np_board_emmc.h).  A second call does nothing.             */
/* Must be called once at boot before any read/write operations.              */
np_status_t np_emmc_init(void);

/* Switch the eMMC access window.                                              */
/*   part = NP_EMMC_BOOT_PART_1 | NP_EMMC_BOOT_PART_2 | NP_EMMC_USER_AREA   */
np_status_t np_emmc_switch_partition(uint8_t part);

/* Read `count` 512-byte sectors from `lba` into `buf`.  On any error the      */
/* whole buffer is cleared.                                                   */
np_status_t np_emmc_read(uint32_t lba, void *buf, uint32_t count);

/* Write `count` 512-byte sectors from `buf` to `lba`.                       */
np_status_t np_emmc_write(uint32_t lba, const void *buf, uint32_t count);

/* Read-back verify: write then immediately read and compare.                 */
/* Returns NP_OK only if every byte matches.                                  */
np_status_t np_emmc_write_verify(uint32_t lba, const void *buf, uint32_t count);

/* Erase `count` sectors starting at `lba` (CMD35/36/38, argument 0).        */
/* A plain ERASE: it unmaps the range and is NOT a purge (OI-PRIV-27).       */
np_status_t np_emmc_erase(uint32_t lba, uint32_t count);

/* eMMC SANITIZE: CMD6 SWITCH writing 1 to EXT_CSD[165] SANITIZE_START, then */
/* CMD13 polling to TRAN.  Purges every unmapped block of the user area, so  */
/* it runs AFTER the erases it is meant to purge.  Fails if the part does    */
/* not advertise SANITIZE (EXT_CSD[231] bit 6), reports an error, or does    */
/* not finish within its bound.  Sequence: np_emmc_sanitize.h.               */
np_status_t np_emmc_sanitize(void);

/* Write zeros over `count` sectors from `lba` of the selected partition,     */
/* each chunk confirmed by CMD13 (np_emmc_zero_run(), REQ-SW02-21).  Fails    */
/* with NP_ERR_EMMC_INIT before np_emmc_init() has succeeded.                */
np_status_t np_emmc_zero(uint32_t lba, uint32_t count);

/* Read the 512-byte EXT_CSD register (CMD8) into ext_csd.  Fails with      */
/* NP_ERR_EMMC_INIT before np_emmc_init() has succeeded.                     */
np_status_t np_emmc_read_ext_csd(uint8_t *ext_csd);

/* The card's 16-byte CID as identification read it (CMD2); no command is     */
/* sent.  Most significant byte first: cid[0] is the manufacturer ID,         */
/* CID[127:120], and cid[15] the CRC byte, CID[7:0].  The RPMB key is derived */
/* from it, so a blank CID (all zeros or all ones), or one whose own CRC does */
/* not match, is refused (NP_ERR_EMMC_READ).  NP_ERR_EMMC_INIT before          */
/* np_emmc_init() has succeeded.                                              */
/* On any error the buffer is cleared.                                        */
np_status_t np_emmc_read_cid(uint8_t cid[16]);

/* Return LBA start of the requested bank in the user area.                   */
static inline uint32_t np_emmc_bank_lba(np_bank_t bank) {
    return (bank == NP_BANK_A) ? NP_BANK_A_LBA_START : NP_BANK_B_LBA_START;
}

#endif /* NP_EMMC_H */

/*
 * NeurOne Hub Control Program — the eMMC's own wear verdicts (REQ-FWHUB-153; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12; NP-FW-EMMC-001 §14 (EMMC-WE-01, EMMC-WE-02); ci/shdr/shdr_fleet_schema.sql storage_health
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  Two registers the storage chip keeps about itself, read once at bring-up and carried in the fleet record:
 *   PRE_EOL_INFO                EXT_CSD byte 267: 1 normal, 2 warning, 3 urgent (0: not defined)
 *   DEVICE_LIFE_TIME_EST_TYP_A  EXT_CSD byte 268: life used, in the chip's own steps
 * (the byte numbers: Linux v6.12 include/linux/mmc/mmc.h, EXT_CSD_PRE_EOL_INFO and EXT_CSD_DEVICE_LIFE_TIME_EST_TYP_A).
 * Neither says how much was recorded or when.
 *
 * eol_block says that the chip has reached PRE_EOL_INFO 3, at which session start is to be blocked (EMMC-WE-02).  This
 * module blocks nothing; it reports.
 *
 * UNKNOWN IS NOT HEALTHY.  A read that fails, or a PRE_EOL_INFO outside 1 to 3, leaves the verdicts unknown, and the
 * fleet record then carries no storage_health section.  Today every read fails on a device, because the board does not
 * yet declare how the eMMC is wired (OI-FWHUB-62).
 *
 * CONCURRENCY.  np_storage_health_boot() runs in bring-up, before any task exists: the eMMC driver takes no lock
 * (np_platform_emmc.c, "One caller").  The verdicts never change after it.
 */

#ifndef NP_STORAGE_HEALTH_H
#define NP_STORAGE_HEALTH_H

#include <stdbool.h>
#include <stdint.h>

#include "np_hub_types.h"

typedef struct {
    uint8_t pre_eol_info;   /* 1 to 3 */
    uint8_t wear_slc;
    bool    eol_block;      /* pre_eol_info is 3 */
} np_storage_health_t;

/* Bring-up: read the two registers.  NP_HUB_OK, or the reason they are unknown. */
np_hub_status_t np_storage_health_boot(void);

/* NP_HUB_OK with *out, or NP_HUB_ERR_NOT_PRESENT when they are unknown (*out zeroed). */
np_hub_status_t np_storage_health_get(np_storage_health_t *out);

/* The platform's read of the two registers (np_platform_emmc.c).  Anything but NP_HUB_OK: neither was read. */
extern np_hub_status_t np_storage_health_hal_read(uint8_t *pre_eol_info, uint8_t *life_time_est_a);

#endif /* NP_STORAGE_HEALTH_H */

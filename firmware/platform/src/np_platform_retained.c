/*
 * NeurOne SW-02 Platform Layer — the retained store's medium and seal (REQ-FWHUB-149; OI-PRIV-127)
 * Document: NP-FW-NVRAM-001 §3.6; NP-FW-EMMC-002 §D.8 (ECR-EMMC-004)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Decides nothing about a record: which slot, when, and what an answer means are np_retained_store.c's.  This file says
 * where a slot is and turns the drivers' answers into the store's.
 *
 * EVERY CALL FAILS until the board declares how the eMMC is connected (np_board_emmc.h, OI-FWHUB-62): np_emmc_init()
 * refuses, and the store reports every record as unknown.
 *
 * ONE CALLER AT A TIME.  The eMMC driver, the TRNG and SAES take no lock.  Today the store is used only in the bring-up,
 * before the scheduler starts, so nothing can overlap it.  The transfer secret's commands, when they are built, will use
 * it from task_protocol_rx.  That is the task the factory reset, the eMMC driver's other caller, runs in, so the eMMC
 * stays safe; but a random draw in the Bluetooth task could then meet a SAES reset, so a lock or one owner for the TRNG
 * and SAES comes first (OI-FWHUB-65).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_app_key.h"
#include "np_config.h"
#include "np_emmc.h"
#include "np_retained_store.h"
#include "np_trng.h"

/* ── Outside every range a reset or a boot erases or zeroes ───────────────────── */
#define APART(start, size) \
    (NP_RETAINED_LBA_START + NP_RETAINED_SIZE_LBA <= (start) || (start) + (size) <= NP_RETAINED_LBA_START)
_Static_assert(APART(NP_BANK_A_LBA_START, NP_BANK_SIZE_LBA) && APART(NP_BANK_B_LBA_START, NP_BANK_SIZE_LBA) &&
               APART(NP_SAFETY_MCU_LBA_START, NP_SAFETY_MCU_SIZE_LBA) && APART(NP_CONFIG_LBA_START, NP_CONFIG_SIZE_LBA) &&
               APART(NP_SHDR_LBA_START, NP_SHDR_SIZE_LBA) && APART(NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA) &&
               APART(NP_SCRATCH_LBA_START, NP_SCRATCH_SIZE_LBA), "the retained store is in no other partition");

/* The two copies are half the partition apart, 512 KiB: more than any page or block the card programs as one. */
#define COPY_STRIDE_LBA  (NP_RETAINED_SIZE_LBA / NP_RETAINED_SLOTS)
_Static_assert(NP_RETAINED_SLOT_LEN == NP_EMMC_SECTOR_SIZE, "a slot is one sector");
_Static_assert((unsigned)NP_RETAINED_COUNT <= COPY_STRIDE_LBA, "every record has its sector in each half");

/* common/npps-boot (src/retained.rs). */
extern int32_t np_retained_seal(const uint8_t *key, const uint8_t *nonce, const uint8_t *aad, size_t aad_len,
                                const uint8_t *pt, size_t len, uint8_t *out);
extern int32_t np_retained_open(const uint8_t *key, const uint8_t *aad, size_t aad_len, const uint8_t *sealed, size_t len,
                                uint8_t *pt);

#define RETAINED_KEY_LEN    32u
#define RETAINED_NONCE_LEN  12u

static void wipe(void *p, size_t n)
{
    volatile uint8_t *v = (volatile uint8_t *)p;
    while (n-- > 0u) {
        *v++ = 0u;
    }
}

static bool slot_ready(np_retained_id_t id, unsigned slot, uint32_t *lba)
{
    if ((unsigned)id >= (unsigned)NP_RETAINED_COUNT || slot >= NP_RETAINED_SLOTS || np_emmc_init() != NP_OK ||
        np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK) {
        return false;
    }
    *lba = (uint32_t)(NP_RETAINED_LBA_START + slot * COPY_STRIDE_LBA + (unsigned)id);
    return true;
}

np_hub_status_t np_retained_hal_slot_read(np_retained_id_t id, unsigned slot, uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    uint32_t lba;
    return slot_ready(id, slot, &lba) && np_emmc_read(lba, buf, 1U) == NP_OK ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_retained_hal_slot_write(np_retained_id_t id, unsigned slot, const uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    uint32_t lba;
    return slot_ready(id, slot, &lba) && np_emmc_write(lba, buf, 1U) == NP_OK ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_retained_hal_seal(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *pt, size_t len,
                                     uint8_t *sealed)
{
    uint8_t key[RETAINED_KEY_LEN];
    uint8_t nonce[RETAINED_NONCE_LEN];
    int32_t rc = NP_HUB_ERR_GENERIC;
    if (np_app_key_retained(key) == NP_OK && np_trng_get(nonce, sizeof nonce) == NP_OK) {
        rc = np_retained_seal(key, nonce, header, NP_RETAINED_HEADER_LEN, pt, len, sealed);
    }
    wipe(key, sizeof key);
    return rc == 0 ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}

np_hub_status_t np_retained_hal_open(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *sealed, size_t len,
                                     uint8_t *pt)
{
    uint8_t key[RETAINED_KEY_LEN];
    int32_t rc = NP_HUB_ERR_GENERIC;
    if (np_app_key_retained(key) == NP_OK) {
        rc = np_retained_open(key, header, NP_RETAINED_HEADER_LEN, sealed, len, pt);
    }
    wipe(key, sizeof key);
    if (rc == 0) {
        return NP_HUB_OK;
    }
    return rc == (int32_t)NP_HUB_ERR_STORE_INTEGRITY ? NP_HUB_ERR_STORE_INTEGRITY : NP_HUB_ERR_GENERIC;
}

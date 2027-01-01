/*
 * NeurOne Hub Control Program — the eMMC's own wear verdicts (REQ-FWHUB-153; OI-PRIV-123 (6))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_storage_health.h.
 */

#include "np_storage_health.h"

#include <stddef.h>
#include <string.h>

#define PRE_EOL_NORMAL 1u
#define PRE_EOL_URGENT 3u

static np_storage_health_t s_health;
static bool                s_known;

np_hub_status_t np_storage_health_boot(void)
{
    uint8_t pre_eol = 0u;
    uint8_t life_a = 0u;

    s_known = false;
    memset(&s_health, 0, sizeof s_health);
    np_hub_status_t st = np_storage_health_hal_read(&pre_eol, &life_a);
    if (st != NP_HUB_OK) {
        return st;
    }
    if (pre_eol < PRE_EOL_NORMAL || pre_eol > PRE_EOL_URGENT) {
        return NP_HUB_ERR_NOT_PRESENT;   /* the chip does not report it */
    }
    s_health.pre_eol_info = pre_eol;
    s_health.wear_slc = life_a;
    s_health.eol_block = pre_eol == PRE_EOL_URGENT;
    s_known = true;
    return NP_HUB_OK;
}

np_hub_status_t np_storage_health_get(np_storage_health_t *out)
{
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    *out = s_health;
    return s_known ? NP_HUB_OK : NP_HUB_ERR_NOT_PRESENT;
}

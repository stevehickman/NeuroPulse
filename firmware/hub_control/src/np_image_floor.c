/*
 * NeurOne Hub Control Program — sessions on an image below the rollback floor
 * REQ-SW02-24 (g); what and why: np_image_floor.h.
 */
#include "np_image_floor.h"
#include "np_hub_types.h"
#include "np_session_log.h"

static bool s_below_floor;   /* false until bring-up says otherwise */

void np_image_floor_set(bool below_floor)
{
    s_below_floor = below_floor;
    if (s_below_floor) {
        /* One record per boot: no slot, no module; the code is the refusal's
         * reason, as the session runner's own fault records use (np_session_
         * runner.c, dispatch_command). session_ms is not written to SHDR. */
        np_log_shdr_fault(NP_HUB_SLOT_NONE, NP_MOD_NONE,
                          (uint8_t)(-NP_HUB_ERR_IMAGE_BELOW_FLOOR), 0U);
    }
}

bool np_image_floor_admits_sessions(void)
{
    return !s_below_floor;
}

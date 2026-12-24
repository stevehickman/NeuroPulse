/*
 * NeurOne Hub Control Program — sessions on an image below the rollback floor,
 * or on a candidate whose trial failed
 * REQ-SW02-24 (g), (h); what and why: np_image_floor.h.
 */
#include "np_image_floor.h"
#include "np_session_log.h"

static bool s_below_floor;    /* false until bring-up says otherwise */
static bool s_trial_failed;

/* One record per boot and condition: no slot, no module; the code is the
 * refusal's reason, as the session runner's own fault records use (np_session_
 * runner.c, dispatch_command). session_ms is not written to SHDR. */
static void fault(np_hub_status_t reason)
{
    np_log_shdr_fault(NP_HUB_SLOT_NONE, NP_MOD_NONE, (uint8_t)(-reason), 0U);
}

void np_image_floor_set(bool below_floor, bool trial_failed)
{
    s_below_floor  = below_floor;
    s_trial_failed = trial_failed;
    if (s_below_floor)  fault(NP_HUB_ERR_IMAGE_BELOW_FLOOR);
    if (s_trial_failed) fault(NP_HUB_ERR_IMAGE_TRIAL_FAILED);
}

np_hub_status_t np_image_floor_admit(void)
{
    if (s_below_floor)  return NP_HUB_ERR_IMAGE_BELOW_FLOOR;
    if (s_trial_failed) return NP_HUB_ERR_IMAGE_TRIAL_FAILED;
    return NP_HUB_OK;
}

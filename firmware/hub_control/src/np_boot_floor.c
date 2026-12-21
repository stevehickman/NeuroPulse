/*
 * NeurOne Hub Control Program — the running image against the rollback floor (REQ-FWHUB-140)
 * What it holds and why: np_boot_floor.h.
 */
#include "np_boot_floor.h"
#include "np_boot_handoff.h"

/* Until a capture, and in a build that never captures: unknown, which admits sessions (the
 * principal's ruling for a floor nobody read). Static storage, so it is set before any task runs. */
static uint32_t s_image = NP_BOOT_IMAGE_FLOOR_UNKNOWN;

void np_boot_floor_capture(const void *block)
{
    s_image = np_boot_handoff_image((const np_boot_handoff_t *)block);
}

uint32_t np_boot_floor_image(void)
{
    return s_image;
}

bool np_boot_floor_admits_sessions(void)
{
    return s_image != NP_BOOT_IMAGE_BELOW_FLOOR;
}

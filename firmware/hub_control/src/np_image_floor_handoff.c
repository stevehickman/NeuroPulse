/*
 * NeurOne Hub Control Program — the bootloader's hand-over block, read at
 * bring-up (device only; REQ-SW02-24 (g), np_image_floor.h).
 *
 * The bootloader writes the block at NP_BOOT_HANDOFF_ADDR on every path that
 * reaches the application (np_ota_boot_handover(); NP-SW-CI-001 §4.18).
 *
 * Not built into host tests or the simulator.
 */
#include "np_image_floor.h"
#include "../../bootloader/include/np_boot_handoff.h"

static const np_boot_handoff_t *block(void)
{
    return (const np_boot_handoff_t *)(uintptr_t)NP_BOOT_HANDOFF_ADDR;
}

bool np_image_floor_read_handoff(void)
{
    const np_boot_handoff_t *h = block();
    return np_boot_handoff_layout_foreign(h) ||
           np_boot_handoff_image_vs_floor(h) == NP_BOOT_IMAGE_BELOW_FLOOR;
}

bool np_image_trial_failed_read_handoff(void)
{
    return np_boot_handoff_trial_failed(block());
}

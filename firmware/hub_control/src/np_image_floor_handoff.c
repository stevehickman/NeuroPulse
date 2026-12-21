/*
 * NeurOne Hub Control Program — the bootloader's hand-over block, read at
 * bring-up (device only; REQ-SW02-24 (g), np_image_floor.h).
 *
 * The block is at NP_BOOT_HANDOFF_ADDR, the last 64 bytes of the bootloader's
 * OCRAM2 window, which the application never links over
 * (np_boot_handoff.h, bootloader_imxrt1062.ld). Not built into host tests or
 * the simulator: they have no such address.
 */
#include "np_image_floor.h"
#include "np_boot_handoff.h"

bool np_image_floor_read_handoff(void)
{
    return np_boot_handoff_image_vs_floor((const np_boot_handoff_t *)NP_BOOT_HANDOFF_ADDR)
           == NP_BOOT_IMAGE_BELOW_FLOOR;
}

bool np_image_trial_failed_read_handoff(void)
{
    return np_boot_handoff_trial_failed((const np_boot_handoff_t *)NP_BOOT_HANDOFF_ADDR);
}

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

/* Below the floor when the bootloader said so, and also when it wrote a block
 * in a layout this hub cannot read (a bootloader and an application updated
 * apart): its report might have been "below", and a block the hub cannot read
 * must never hide one (REQ-SW02-24 (g); fail closed). A block never written
 * (no magic) and an unreadable floor run sessions (Q2.1 (a)). */
bool np_image_floor_read_handoff(void)
{
    const np_boot_handoff_t *h = (const np_boot_handoff_t *)NP_BOOT_HANDOFF_ADDR;
    return np_boot_handoff_layout_foreign(h) ||
           np_boot_handoff_image_vs_floor(h) == NP_BOOT_IMAGE_BELOW_FLOOR;
}

bool np_image_trial_failed_read_handoff(void)
{
    return np_boot_handoff_trial_failed((const np_boot_handoff_t *)NP_BOOT_HANDOFF_ADDR);
}

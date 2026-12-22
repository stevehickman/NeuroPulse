/*
 * NeurOne Hub Control Program — the bootloader's hand-over block, read at
 * bring-up (device only; REQ-SW02-24 (g), np_image_floor.h).
 *
 * NOT PORTED TO THE STM32N657 (NP-SW-CI-001 §4.16).  The block is written by the
 * bootloader, which is still an i.MX RT1062 image, at an address that is not RAM
 * the main processor has here (NP_BOOT_HANDOFF_ADDR).  So nothing is read, and
 * the answer is the one REQ-SW02-24 (g) gives for a block the hub cannot read: it
 * might have said "below the floor", so the hub refuses stimulation sessions.
 *
 * The bootloader's port chooses the address and restores the read:
 * np_boot_handoff_layout_foreign(h) || np_boot_handoff_image_vs_floor(h) ==
 * NP_BOOT_IMAGE_BELOW_FLOOR, and np_boot_handoff_trial_failed(h).
 *
 * Not built into host tests or the simulator.
 */
#include "np_image_floor.h"

bool np_image_floor_read_handoff(void)
{
    return true;
}

/* A block that cannot be read reports no failed trial, as np_boot_handoff.h
 * already does for a foreign layout.  Sessions are refused above either way. */
bool np_image_trial_failed_read_handoff(void)
{
    return false;
}

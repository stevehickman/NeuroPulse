/*
 * NeurOne Bootloader — the hand-over block's storage (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 * What it holds and why its value is advisory: np_boot_handoff.h.
 *
 * The linker script places .np_boot_handoff at NP_BOOT_HANDOFF_ADDR and
 * asserts it, so the address the application reads is the one written here.
 */
#include "np_boot_handoff.h"

__attribute__((section(".np_boot_handoff"), used, aligned(16)))
static np_boot_handoff_t s_handoff;

np_boot_handoff_t *np_boot_handoff_slot(void)
{
    return &s_handoff;
}

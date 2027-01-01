/*
 * NeurOne Bootloader — USB DFU recovery, STM32N657, NOT BUILT
 * Document: NP-SW-CI-001 §4.18
 *
 * Stands in for np_dfu.c, which drives the i.MX RT1062's USB controller by
 * address.  It accepts nothing and returns an error, and np_boot_main() then
 * halts.  So a unit whose two banks both fail cannot be recovered over USB until
 * the STM32N657 driver is written.
 */

#include "np_dfu.h"

np_status_t np_dfu_enter(void)
{
    return NP_ERR_DFU_USB;
}

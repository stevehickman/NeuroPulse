/*
 * NeurOne Bootloader — the STM32N657's core supply
 * Document: NP-SW-CI-001 §4.16.2, §4.18; OI-FWHUB-58
 *
 * PWR_CR1.SDEN selects the part's own converter or an external supply.  It must
 * be written before any clock or voltage change, and only the first write after a
 * power-on counts (RM0486 Rev 5 pp. 358, 387).  After a warm reset it already
 * holds this board's value and the write changes nothing, so the check is on what
 * it reads, not on whether this write was the one that counted.
 */

#include "np_boot_supply.h"
#include "np_board_supply.h"
#include "np_platform_device.h"

bool np_boot_supply_set(void)
{
    const np_core_supply_t board = NP_BOARD_CORE_SUPPLY;

    if (board == NP_CORE_SUPPLY_SMPS) {
        PWR->CR1 |= PWR_CR1_SDEN;
    } else if (board == NP_CORE_SUPPLY_EXTERNAL) {
        PWR->CR1 &= ~PWR_CR1_SDEN;
    } else {
        return false;   /* not chosen: a wrong value could run the converter
                         * against an external supply, so none is written */
    }
    __DSB();
    return np_core_supply_ok(board, PWR->CR1);
}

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

/* How many times the ready flag is read before giving up.  NO DERIVATION (UC-434):
 * the manual gives no settling time.  Too few halts a good board; too many only
 * delays a halt. */
#define NP_BOOT_SUPPLY_MAX_POLLS  1000000UL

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

    /* The core voltage is ready.  With the converter off the hardware sets the
     * flag at once, so one wait serves both supplies (RM0486 p. 391).  The manual
     * does not ask for this wait (p. 387); it is a precaution. */
    uint32_t polls = 0U;
    while ((PWR->VOSCR & PWR_VOSCR_ACTVOSRDY) == 0U) {
        if (++polls >= NP_BOOT_SUPPLY_MAX_POLLS) {
            return false;
        }
    }
    return np_core_supply_ok(board, PWR->CR1);
}

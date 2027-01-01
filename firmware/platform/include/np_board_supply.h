/*
 * NeurOne SW-02 Platform Layer — how the board feeds the STM32N657's core
 * Document: NP-SW-CI-001 §4.17; NP-SW-001 REQ-SW02-26 (e)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The core runs from the part's own converter (SMPS) or from an external supply.
 * PWR_CR1.SDEN says which.  Software must write it before it changes the clock,
 * and it can be written only once after a power-on (RM0486 Rev 5, pp. 358, 387).
 * The boot loader writes it.  The application NEVER does: it starts too late, and
 * after a watchdog reset the bit has already been written.  It only checks.
 *
 * NOT CHOSEN (OI-FWHUB-58).  Until Electrical decides, the application halts here.
 * It cannot tell a boot loader that wrote 1 from one that wrote nothing, because 1
 * is also the value after power-on.
 */

#ifndef NP_BOARD_SUPPLY_H
#define NP_BOARD_SUPPLY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NP_CORE_SUPPLY_NOT_CHOSEN = 0,
    NP_CORE_SUPPLY_SMPS,          /* the part's converter, SDEN reads 1 */
    NP_CORE_SUPPLY_EXTERNAL,      /* an external regulator, SDEN reads 0 */
} np_core_supply_t;

#define NP_BOARD_CORE_SUPPLY  NP_CORE_SUPPLY_NOT_CHOSEN

#define NP_PWR_CR1_SDEN       (1UL << 2)

/* True only when the board's supply is declared and the part is set to it. */
static inline bool np_core_supply_ok(np_core_supply_t board, uint32_t pwr_cr1)
{
    bool converter_on = (pwr_cr1 & NP_PWR_CR1_SDEN) != 0U;

    switch (board) {
    case NP_CORE_SUPPLY_SMPS:     return converter_on;
    case NP_CORE_SUPPLY_EXTERNAL: return !converter_on;
    default:                      return false;
    }
}

#endif /* NP_BOARD_SUPPLY_H */

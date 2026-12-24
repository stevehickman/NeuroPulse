/*
 * NeurOne Bootloader — the STM32N657's core supply
 * Document: NP-SW-CI-001 §4.16.2, §4.18; OI-FWHUB-58
 */
#ifndef NP_BOOT_SUPPLY_H
#define NP_BOOT_SUPPLY_H

#include <stdbool.h>

/* Set the part to the core supply the board declares (np_board_supply.h) and read
 * it back.  False when none is declared, as today, or the part does not match:
 * the bootloader then halts. */
bool np_boot_supply_set(void);

#endif /* NP_BOOT_SUPPLY_H */

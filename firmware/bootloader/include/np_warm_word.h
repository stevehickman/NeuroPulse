/*
 * NeurOne Bootloader — the words that survive a warm reset and nothing more
 * Document: NP-SW-001 REQ-SW02-27; OI-FWHUB-55
 *
 * Two words must keep their value across a watchdog or software reset, and the
 * main processor's ordinary RAM cannot hold them (the STM32N657 erases AXISRAM1,
 * AXISRAM2 and AHBSRAM2 on every system reset, RM0486 Rev 5 p. 291):
 *
 *   NP_WARM_WORD_BOOT           the OTA trial: BOOT_BANK, the attempt counter,
 *                               OTA_PENDING and DFU_FORCED (layout: np_config.h,
 *                               NP_SNVS_*).  If it did not survive, every trial
 *                               would look like its first attempt, the attempt
 *                               limit would never trip, and a bad image would
 *                               be retried for ever.
 *   NP_WARM_WORD_FACTORY_RESET  factory reset in progress (bit 0), set at R-3
 *                               and cleared at R-11 (np_factory_reset_config.h).
 *
 * Neither survives a power removal, and neither needs to: the bank to boot when
 * no trial is pending comes from the eMMC (REQ-SW02-24), and an interrupted
 * factory reset is found from the durable marker in Config (NP-FW-NVRAM-001
 * §3.4.1).  A cleared word reads 0: bank A, nothing pending, no reset running.
 *
 * Where the words are depends on the part.  On the i.MX RT1062 they are
 * SNVS_LPGPR0 and SNVS_LPGPR1 (np_warm_word_snvs.c, the bootloader's device
 * build today).  On the STM32N657 they are TAMP backup registers 8 and 9
 * (np_warm_word_n657.h, np_warm_word_n657.c).
 */

#ifndef NP_WARM_WORD_H
#define NP_WARM_WORD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NP_WARM_WORD_BOOT          = 0,
    NP_WARM_WORD_FACTORY_RESET = 1,
} np_warm_word_t;

/* The word's value.  A word that cannot be reached reads 0.                  */
uint32_t np_warm_word_read(np_warm_word_t w);

/* Write `value`, then read the word back.  True only if the read-back is      */
/* `value`: a write the hardware dropped is reported, never assumed            */
/* (REQ-SW02-27 (c)).                                                          */
bool     np_warm_word_write(np_warm_word_t w, uint32_t value);

#endif /* NP_WARM_WORD_H */

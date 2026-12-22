/*
 * NeurOne Bootloader — the warm-reset words on the i.MX RT1062: SNVS_LPGPR0 and _LPGPR1
 * Document: NP-FW-EMMC-001 Rev 1 §8.2; NP-SW-001 REQ-SW02-27
 *
 * The bootloader's device build is still an RT1062 image (NP-SW-CI-001 §4.16), so it
 * links this file.  The STM32N657's words are np_warm_word_n657.c, which the
 * bootloader links in its place when it is ported (OI-FWHUB-55).
 */

#include "np_config.h"
#include "np_warm_word.h"

/* NP_WARM_WORD_BOOT is LPGPR0 and NP_WARM_WORD_FACTORY_RESET is LPGPR1, the next
 * register. */
_Static_assert(NP_SNVS_LPGPR1_OFF - NP_SNVS_LPGPR0_OFF == 4U, "LPGPR1 is the register after LPGPR0");
#define WORD(w)  (&NP_SNVS_LPGPR0 + ((w) == NP_WARM_WORD_FACTORY_RESET))

uint32_t np_warm_word_read(np_warm_word_t w)
{
    return *WORD(w);
}

bool np_warm_word_write(np_warm_word_t w, uint32_t value)
{
    volatile uint32_t *reg = WORD(w);
    *reg = value;
    /* The read-back also makes the peripheral write complete before the caller
     * goes on, as the selector's own read-back did. */
    return *reg == value;
}

/*
 * NeurOne SW-02 Platform Layer — the random number driver, STM32N657, NOT BUILT
 * Document: NP-SW-CI-001 §4.16; NP-SW-001 REQ-SW02-20
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Stands in for firmware/bootloader/src/np_trng.c, which drives the i.MX
 * RT1062's TRNG and must not run on this part.  The STM32N657 driver replaces
 * this file, behind the same np_trng.h, and np_platform_trng.c does not change.
 *
 * It always fails and clears the caller's buffer, as np_trng.h requires of any
 * failure, so no key, salt or token can be made.  It is deliberately not
 * replaced by a fixed, counter or build-time value in any build, test mode or
 * bench mode: every device would then draw the same "random" secrets.
 */

#include <stddef.h>
#include <stdint.h>

#include "np_trng.h"

np_status_t np_trng_get(uint8_t *buf, size_t len)
{
    if (buf != NULL) {
        for (size_t i = 0U; i < len; i++) {
            ((volatile uint8_t *)buf)[i] = 0U;
        }
    }
    return NP_ERR_TRNG;
}

/* Nothing starts, so nothing that needs the generator running, SAES included, may
 * go on (np_rpmb_key_saes.c). */
np_status_t np_trng_start(void)
{
    return NP_ERR_TRNG;
}

/*
 * NeurOne SW-02 Application — the L1 cache state
 * Document: NP-SW-CI-001 §4.14 (closes OI-SWCI-45), §4.16
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * What the state is, and why the D-cache half is checked and never repaired:
 * include/np_app_cache.h.
 */

#include <stdint.h>

#include "np_app_cache.h"
#include "np_platform_device.h" /* SCB, SCB_CCR_IC_Msk, SCB_EnableICache() */
#include "np_platform_trap.h"

void np_app_cache_init(void)
{
    const unsigned dc = ((SCB->CCR & SCB_CCR_DC_Msk) != 0U) ? 1U : 0U;

    if (dc != (unsigned)NP_SW02_DCACHE_ENABLED) {
        np_platform_unimplemented("main:dcache-state-mismatch");
    }

    /* Invalidates the I-cache first, unless it is already on.  If a boot loader
     * left it on, invalidating it after writing this image was that boot
     * loader's job: these instructions were already fetched through it. */
    SCB_EnableICache();

    const unsigned ic = ((SCB->CCR & SCB_CCR_IC_Msk) != 0U) ? 1U : 0U;

    if (ic != (unsigned)NP_SW02_ICACHE_ENABLED) {
        np_platform_unimplemented("main:icache-state-mismatch");
    }
}

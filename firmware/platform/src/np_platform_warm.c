/*
 * NeurOne SW-02 Platform Layer — the factory reset's warm-reset flag
 * Document: NP-SW-CI-001 §4.19; NP-SW-001 REQ-SW02-28
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * On the driver the bootloader uses (firmware/bootloader/src/np_warm_store.c).
 */

#include "np_factory_reset_config.h"
#include "np_platform_trap.h"
#include "np_warm_store.h"

volatile uint32_t *np_fr_hal_warm_reset_flags(void)
{
    /* The bootloader opened the store before it started this image, so a failure
     * here means a tamper flag has been set since.  Halt: that stops the
     * heartbeat, and the durable marker in Config still finds an interrupted
     * reset at the next boot. */
    if (!np_warm_store_open()) {
        np_platform_unimplemented("factory-reset:warm-store");
    }
    return np_warm_store_reset_word();
}

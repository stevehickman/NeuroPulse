/*
 * NeurOne SW-02 Platform Layer — the three TRNG seams (OI-RESET-04)
 * Document: NP-FW-EMMC-002 §A.3, §B.3 (R-8, R-9); NP-SW-001 REQ-SW02-20
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * ON THE STM32N657 EVERY CALL HERE FAILS: the driver under np_trng.h is
 * np_trng_unbuilt.c until one is written (NP-SW-CI-001 §4.16).  What follows
 * describes the seams over a working driver.
 *
 * Every random byte the application draws comes from one driver, the
 * bootloader's np_trng.c, which np_platform compiles from its one source: the
 * peripheral's statistical checks with NXP's limits and the NIST SP 800-90B
 * §4.4 tests on every bit, a failure of either sticky until reset.  Each seam
 * maps a failure to its module's TRNG error, and its buffer is wiped by the
 * driver, so no seam can hand out partly drawn bytes.
 *
 * Known limit: the driver takes no lock (np_trng.c).  Today's callers do not
 * overlap: the factory reset, warranty provisioning and the UHDR key scheme
 * each run from one task.  A caller that could run concurrently with another
 * needs a lock or a single owning task first.  (A fourth seam, the research
 * anonymisation Scratch key, was removed with firmware/anon/: NP-FW-ANON-001
 * OI-ANON-07.)
 */

#include <stddef.h>
#include <stdint.h>

#include "np_trng.h"
#include "np_factory_reset.h"
#include "np_uhdr_key.h"
#include "np_warranty_token.h"

np_reset_status_t np_factory_reset_hal_trng_generate(uint8_t *buf, size_t len)
{
    return (np_trng_get(buf, len) == NP_OK) ? NP_RESET_OK : NP_RESET_ERR_TRNG;
}

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    return (np_trng_get(buf, len) == NP_OK) ? NP_HUB_OK : NP_HUB_ERR_GENERIC;
}

np_uhdr_status_t np_uhdr_hal_trng_generate(uint8_t *buf, size_t len)
{
    return (np_trng_get(buf, len) == NP_OK) ? NP_UHDR_OK : NP_UHDR_ERR_TRNG;
}

/*
 * NeurOne SW-02 Platform Layer — the four TRNG seams (OI-RESET-04)
 * Document: NP-FW-EMMC-002 §A.3, §B.3 (R-8, R-9); NP-SW-001 REQ-SW02-20
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * Every random byte the application draws comes from one driver, the
 * bootloader's np_trng.c, which np_platform compiles from its one source: the
 * peripheral's statistical checks with NXP's limits and the NIST SP 800-90B
 * §4.4 tests on every bit, a failure of either sticky until reset.  Each seam
 * maps a failure to its module's TRNG error, and its buffer is wiped by the
 * driver, so no seam can hand out partly drawn bytes.
 *
 * Known limit: the driver takes no lock (np_trng.c).  Today's callers do not
 * overlap: the factory reset, warranty provisioning, the UHDR key scheme and
 * the anonymisation scratch key each run from one task.  A caller that could
 * run concurrently with another needs a lock or a single owning task first.
 */

#include <stddef.h>
#include <stdint.h>

#include "np_trng.h"
#include "np_anon_scratch.h"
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

np_anon_status_t np_anon_hal_trng_generate(uint8_t *buf, size_t len)
{
    return (np_trng_get(buf, len) == NP_OK) ? NP_ANON_OK : NP_ANON_ERR_TRNG;
}

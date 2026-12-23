/*
 * NeurOne SW-02 Platform Layer — the three TRNG seams (OI-RESET-04)
 * Document: NP-FW-EMMC-002 §A.3, §B.3 (R-8, R-9); NP-SW-001 REQ-SW02-20
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Every random byte the application draws comes from one driver,
 * np_trng_n657.c, which the bootloader links too.  The noise is tested by the
 * peripheral, and any failure is sticky until reset (np_rng_n657.h).  Each seam
 * maps a failure to its module's TRNG error, and its buffer is wiped by the
 * driver, so no seam can hand out partly drawn bytes.
 *
 * Known limit: the driver takes no lock (np_trng.h).  Today's callers do not
 * overlap: the factory reset, warranty provisioning and the UHDR key scheme
 * each run from one task.  A caller that could run concurrently with another,
 * or with a reset of the SAES engine, which draws from the same generator
 * (OI-FWHUB-65), needs a lock or a single owning task first.  (A fourth seam, the research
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

/*
 * NeurOne — every random byte the main processor draws (OI-RESET-04, OI-SW02-03)
 * Document: NP-FW-EMMC-002 §A.3; NP-SW-001 REQ-SW02-20
 *
 * One driver for the bootloader's RPMB nonce (np_entropy_trng.c) and the
 * application's seams (np_platform_trng.c): firmware/platform/src/np_trng_n657.c.
 * What it does, and why, is in np_rng_n657.h.
 *
 * It takes no lock.  One caller at a time, and no SAES reset while a call runs:
 * SAES draws from the same generator (OI-FWHUB-65).
 */
#ifndef NP_TRNG_H
#define NP_TRNG_H

#include <stddef.h>
#include <stdint.h>
#include "np_types.h"

/* len bytes from the hardware generator into buf.  Any return but NP_OK leaves
 * buf wiped.  After one NP_ERR_TRNG every later call fails, until a reset. */
np_status_t np_trng_get(uint8_t *buf, size_t len);

/* Start the generator without drawing from it.  np_trng_get() does this itself.
 * It is for code that uses SAES, which draws random numbers in hardware after
 * every SAES reset: call this first, then reset SAES.  Nothing else may
 * configure, reset or stop the generator. */
np_status_t np_trng_start(void);

#endif /* NP_TRNG_H */

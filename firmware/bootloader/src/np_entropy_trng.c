/*
 * NeurOne Bootloader — hardware entropy, device build (OI-PRIV-32; OI-SW02-03, OI-RESET-04, NP-SW-001)
 *
 * The RPMB request nonce, from the STM32N657's generator (np_trng_n657.c), whose
 * health tests are the peripheral's (REQ-SW02-20).  A failure returns no bytes, so the floor is unreadable
 * and np_rollback_admit() refuses every image (fail closed), as it did while
 * this file was np_entropy_unbuilt.c (until 2026-12-03).
 */
#include "np_entropy.h"
#include "np_trng.h"

np_status_t np_entropy_get(uint8_t *buf, size_t len)
{
    return (np_trng_get(buf, len) == NP_OK) ? NP_OK : NP_ERR_ROLLBACK_STORE;
}

/*
 * NeurOne Bootloader — the jump to the application, STM32N657
 * Document: NP-SW-CI-001 §4.16.2, §4.18
 *
 * What the application may rely on when its Reset_Handler runs:
 *   - Secure state, SAU disabled with ALLNS 0, MPU off;
 *   - D-cache off with nothing left in it, I-cache holding nothing stale;
 *   - all 128 KiB of DTCM written, in whole words;
 *   - no interrupt enabled or pending, SysTick off, no mask set, as after reset;
 *   - SCB->VTOR at its own table, MSP from it, no stack limit;
 *   - nothing of the bootloader's in the core or vector registers.
 */
#ifndef NP_HANDOVER_H
#define NP_HANDOVER_H

#include <stdint.h>
#include "np_types.h"

/* Jump through the vector table at `image`.  Returns only to refuse, with
 * NP_ERR_GENERIC, before anything of the application has run.  The caller has
 * already verified the image where it lies and checked its first two vectors
 * (np_app_image_vectors_check). */
np_status_t np_handover_jump(const uint8_t *image);

#endif /* NP_HANDOVER_H */

/*
 * NeurOne Bootloader — Application Staging Area Limits
 * Document: NP-SW-CI-001 Rev 4 §4.3 (Defect C), phase 2
 *
 * See include/np_app_image.h for why the limit lives in the linker script.
 */

#include "np_app_image.h"
#include "np_signature.h"

#ifndef NP_APP_IMAGE_HOST_TEST

/*
 * Provided by linker/bootloader_stm32n657.ld.  These are linker symbols, so
 * their ADDRESS is the value — there is no object to load from, and taking &
 * is the whole read.  np_main.c already uses this idiom for _stack_top.
 *
 * Both are absolute symbols.
 */
extern uint32_t _app_staging_start;
extern uint32_t _app_staging_size;

uint8_t *np_app_staging_base(void)
{
    return (uint8_t *)(uintptr_t)&_app_staging_start;
}

uint32_t np_app_max_image_size(void)
{
    return (uint32_t)(uintptr_t)&_app_staging_size;
}

#endif /* NP_APP_IMAGE_HOST_TEST */

np_status_t np_app_image_size_check(uint32_t image_size, uint32_t staging_size)
{
    /* An empty image has no vector table and no entry point to jump to. */
    if (image_size == 0U) {
        return NP_ERR_IMAGE_TOO_LARGE;
    }

    /* Equality is accepted: an image of exactly staging_size bytes occupies
     * the area to its last byte and touches nothing beyond it.  Refusing it would
     * refuse an image the application's own linker script allows. */
    if (image_size > staging_size) {
        return NP_ERR_IMAGE_TOO_LARGE;
    }

    return NP_OK;
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U) |
           ((uint32_t)p[2] << 16U) | ((uint32_t)p[3] << 24U);
}

np_status_t np_app_image_vectors_check(const uint8_t *staged, uint32_t image_size,
                                       uint32_t load_addr)
{
    if (staged == NULL || image_size < 8U) {
        return NP_ERR_GENERIC;
    }

    uint32_t sp    = le32(&staged[0]);
    uint32_t entry = le32(&staged[4]);

    /* The top of DTCM is a valid initial value: the stack grows down from it. */
    if (sp <= NP_APP_DTCM_BASE || sp > NP_APP_DTCM_BASE + NP_APP_DTCM_SIZE ||
        (sp % 8U) != 0U) {
        return NP_ERR_GENERIC;
    }
    /* Bit 0 clear would fault: the core has no ARM state. */
    if ((entry & 1U) == 0U) {
        return NP_ERR_GENERIC;
    }
    entry &= ~1UL;
    if (entry < load_addr + 8U || entry - load_addr >= image_size) {
        return NP_ERR_GENERIC;
    }
    return NP_OK;
}

np_status_t np_app_image_verify_staged(const np_image_header_t *hdr,
                                       const uint8_t *staged,
                                       uint32_t staging_size)
{
    if (hdr == NULL || staged == NULL) {
        return NP_ERR_GENERIC;
    }

    /* The hash below reads hdr->image_size bytes from `staged`; bound that by
     * what the staging area holds before reading a byte of it. */
    np_status_t ret = np_app_image_size_check(hdr->image_size, staging_size);
    if (ret != NP_OK) {
        return ret;
    }

    /* Non-NULL image data: header CRC, magic, size, SHA-256 of the staged
     * bytes against the header, then Ed25519 over that header. */
    return np_signature_verify(hdr, staged);
}

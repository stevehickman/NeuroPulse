/*
 * NeurOne Bootloader — is this part locked, and did the boot ROM authenticate us?
 * Document: NP-SW-CI-001 §4.20; NP-SW-001 REQ-SW02-31
 *
 * The rule and its sources: np_boot_lifecycle.h.  This file gives it the part's
 * registers and the ROM's boot context.
 */

#include <stddef.h>

#include "np_boot_lifecycle.h"
#include "np_platform_device.h"

_Static_assert(NP_BSEC_FVR18 == offsetof(BSEC_TypeDef, FVRw) + 18U * 4U, "not ST's FVRw[18]");
_Static_assert(NP_BSEC_OTPCR == offsetof(BSEC_TypeDef, OTPCR), "not ST's OTPCR");
_Static_assert(NP_BSEC_SR == offsetof(BSEC_TypeDef, SR), "not ST's SR");
_Static_assert(NP_BSEC_OTPSR == offsetof(BSEC_TypeDef, OTPSR), "not ST's OTPSR");
_Static_assert(NP_BSEC_LOCK_WORD <= BSEC_OTPCR_ADDR, "does not fit OTPCR.ADDR");
_Static_assert(NP_BSEC_OTPSR_BUSY == BSEC_OTPSR_BUSY && NP_BSEC_OTPSR_INIT_DONE == BSEC_OTPSR_INIT_DONE &&
               NP_BSEC_OTPSR_ERRORS == (BSEC_OTPSR_DISTURBF | BSEC_OTPSR_DEDF | BSEC_OTPSR_AMEF),
               "not ST's OTPSR bits");
_Static_assert(NP_BSEC_SR_NVSTATE_SHIFT == BSEC_SR_NVSTATE_Pos, "not ST's NVSTATE");

/* UM3234 Rev 6: Table 20 (p. 22) puts the boot context here, and Table 23
 * (pp. 24-25) puts authStatus 52 bytes into it.  BENCH CHECK, both. */
#define ROM_CONTEXT_ADDR        0x34100000UL
#define ROM_CONTEXT_AUTH_OFFSET 52UL

static uint32_t rd(uint32_t offset)
{
    return *(volatile uint32_t *)(BSEC_BASE_S + offset);
}

static void wr(uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(BSEC_BASE_S + offset) = value;
    __DSB();
}

bool np_boot_authorised(uint32_t rom_context)
{
    static const np_bsec_io_t BSEC_IO = { rd, wr };

    /* On after reset (RM0486 pp. 595-596).  Were it off, every register would
     * read 0, which np_boot_part_is_locked() takes as locked. */
    RCC->APB4ENSR2 = RCC_APB4ENSR2_BSECENS;
    (void)RCC->APB4ENR2;
    __DSB();

    /* The ROM is documented to pass the address only after a secure boot that
     * succeeded (UM3234 p. 35).  Any other value is no report, not a pointer. */
    uint32_t auth_status = 0U;
    if (rom_context == ROM_CONTEXT_ADDR) {
        auth_status = *(volatile const uint32_t *)(ROM_CONTEXT_ADDR + ROM_CONTEXT_AUTH_OFFSET);
    }
    return np_boot_rom_auth_ok(&BSEC_IO, auth_status);
}

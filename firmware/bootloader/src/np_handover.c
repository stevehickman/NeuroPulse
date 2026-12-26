/*
 * NeurOne Bootloader — the jump to the application, STM32N657
 * Document: NP-SW-CI-001 §4.16.2, §4.18
 *
 * What the application may rely on: np_handover.h.
 */

#include "np_config.h"
#include "np_handover.h"
#include "np_platform_device.h"

/* DTCM has ECC and the hardware does not erase it on reset (RM0486 Tables 33 and
 * 34, p. 291).  A store narrower than a word reads the old word first, so the
 * application must never meet a word nobody has written.  volatile keeps these
 * whole words. */
static void fill_dtcm(void)
{
    volatile uint32_t *p   = (volatile uint32_t *)NP_APP_DTCM_BASE;
    volatile uint32_t *end = (volatile uint32_t *)(NP_APP_DTCM_BASE + NP_APP_DTCM_SIZE);
    while (p < end) {
        *p++ = 0U;
    }
}

/* The last instructions of the bootloader.  Naked: it changes the stack.  The
 * registers are cleared because the RPMB MAC ran in them.  The stack limit goes
 * before the stack pointer, which would fault below it.  Interrupts are unmasked
 * last, as after reset; none is enabled.  noipa: its arguments are read only in
 * the assembly, where the compiler does not see them. */
__attribute__((naked, noreturn, noipa))
static void jump(uint32_t sp __attribute__((unused)), uint32_t entry __attribute__((unused)))
{
    __asm volatile(
        "vmov.i32 q0, #0              \n"
        "vmov.i32 q1, #0              \n"
        "vmov.i32 q2, #0              \n"
        "vmov.i32 q3, #0              \n"
        "vmov.i32 q4, #0              \n"
        "vmov.i32 q5, #0              \n"
        "vmov.i32 q6, #0              \n"
        "vmov.i32 q7, #0              \n"
        "movs   r2, #0                \n"
        "msr    MSPLIM, r2            \n"
        "msr    PSPLIM, r2            \n"
        "msr    CONTROL, r2           \n"
        "msr    BASEPRI, r2           \n"
        "msr    FAULTMASK, r2         \n"
        "msr    MSP, r0               \n"
        "msr    PSP, r2               \n"
        "clrm   {r2-r12, lr, apsr}    \n"
        "dsb                          \n"
        "isb                          \n"
        "cpsie  i                     \n"
        "bx     r1                    \n"
    );
}

np_status_t np_handover_jump(const uint8_t *image)
{
    const uint32_t *vectors = (const uint32_t *)(const void *)image;

    fill_dtcm();

    /* Off since np_boot_start().  If something turned it on, part of the image
     * may be only in the cache, so what was verified is not certainly what is in
     * RAM: refuse. */
    if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U) {
        return NP_ERR_GENERIC;
    }

    /* Off since np_boot_start() too.  On a locked part the ROM's settings forbid
     * execution outside the bootloader, so the jump would fault. */
    if ((MPU->CTRL & MPU_CTRL_ENABLE_Msk) != 0U) {
        return NP_ERR_GENERIC;
    }

    /* ST's SystemInit() leaves SAU->CTRL as it finds it.  0: SAU off, and with
     * ALLNS 0 all memory is Secure. */
    SAU->CTRL = 0U;
    __DSB();
    __ISB();
    if ((SAU->CTRL & (SAU_CTRL_ENABLE_Msk | SAU_CTRL_ALLNS_Msk)) != 0U) {
        return NP_ERR_GENERIC;
    }

    SysTick->CTRL = 0U;
    for (uint32_t i = 0U; i < sizeof(NVIC->ICER) / sizeof(NVIC->ICER[0]); i++) {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

    /* The I-cache is on and may hold what this RAM held before the copy. */
    SCB_InvalidateICache();

    SCB->VTOR = (uint32_t)image;
    __DSB();
    __ISB();

    jump(vectors[0], vectors[1]);
}

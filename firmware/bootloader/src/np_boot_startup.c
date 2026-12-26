/*
 * NeurOne Bootloader — vector table and start-up, STM32N657
 * Document: NP-SW-CI-001 §4.18
 *
 * The boot ROM jumps here in the Secure state with the SAU disabled, the I-cache
 * on and the D-cache cleaned (ST UM3234 Rev 6 Table 4, pp. 6-7).  Everything
 * else is set here and not assumed: masks, stack, FPU access, .bss, vector table,
 * MPU, D-cache.
 */

#include <stdint.h>

#include "np_boot_startup.h"
#include "np_platform_device.h"

extern uint32_t _stack_top;   /* linker script */

/* ── A fault in the bootloader ────────────────────────────────────────────── */
/* A system reset, not a jump back to Bootloader_Reset: that would run the whole
 * boot, and then the application, at the fault's priority, where no interrupt is
 * ever taken.  The reset is a warm one, so the OTA attempt counter and the
 * factory-reset flag keep their meaning once they have a store. */
__attribute__((noreturn))
static void np_boot_fault(void)
{
    NVIC_SystemReset();
}

/* Only the core exceptions: the bootloader enables no interrupt.  Any it takes is
 * a fault. */
#define NP_VEC_FAULT ((uint32_t)np_boot_fault)
__attribute__((section(".np_vectors"), used))
static const uint32_t VECTORS[16] = {
    (uint32_t)&_stack_top,
    (uint32_t)Bootloader_Reset,
    /* NMI, Hard, Mem, Bus, Usage, Secure */
    NP_VEC_FAULT, NP_VEC_FAULT, NP_VEC_FAULT, NP_VEC_FAULT, NP_VEC_FAULT, NP_VEC_FAULT,
    0U, 0U, 0U,
    /* SVCall, DebugMonitor, reserved, PendSV, SysTick */
    NP_VEC_FAULT, NP_VEC_FAULT, 0U, NP_VEC_FAULT, NP_VEC_FAULT,
};

/* ── Entry ────────────────────────────────────────────────────────────────── */
/* Naked, because it sets the stack.  FPU and MVE access comes before any C: the
 * compiler may use vector registers anywhere.  .bss is cleared because nothing
 * else does it: the ROM fills only the image, and static state such as "the eMMC
 * is initialised" must start at zero. */
__attribute__((naked, noreturn))
void Bootloader_Reset(void)
{
    __asm volatile(
        "cpsid  i                     \n"
        "movs   r1, #0                \n"
        "msr    CONTROL, r1           \n"   /* privileged, main stack            */
        "isb                          \n"
        "msr    MSPLIM, r1            \n"
        "ldr    r1, =_stack_top       \n"
        "msr    MSP, r1               \n"
        "ldr    r1, =_stack_base      \n"
        "msr    MSPLIM, r1            \n"
        "ldr    r1, =0xE000ED88       \n"   /* SCB->CPACR: CP10, CP11            */
        "ldr    r2, [r1]              \n"
        "orr    r2, r2, #0xF00000     \n"
        "str    r2, [r1]              \n"
        "dsb                          \n"
        "isb                          \n"
        "ldr    r1, =_bss_start       \n"
        "ldr    r2, =_bss_end         \n"
        "movs   r3, #0                \n"
        "1: cmp r1, r2                \n"
        "bhs    2f                    \n"
        "str    r3, [r1], #4          \n"
        "b      1b                    \n"
        "2: bl  np_boot_start         \n"
        "b      .                     \n"
        ".ltorg                       \n"
    );
}

/* Called by Bootloader_Reset alone, with r0 as the ROM left it: the address of
 * its boot context (UM3234 p. 35). */
__attribute__((noreturn, used))
void np_boot_start(uint32_t rom_context)
{
    SCB->VTOR = (uint32_t)VECTORS;

    /* On a locked part the ROM leaves the MPU allowing execution only in the
     * region that holds this image (UM3234 Table 4 and p. 7), so the application
     * could not run; on an unlocked development part it does not, so a board
     * would not show it.  With the MPU off the default memory map applies, and
     * internal RAM is writable and executable. */
    MPU->CTRL = 0U;
    __DSB();
    __ISB();

    /* Off for the bootloader's whole life, and so at the hand-over: the image is
     * copied to RAM and then executed or read by DMA, with no cache in between.
     * This cleans it first. */
    SCB_DisableDCache();

    np_boot_main(rom_context);
}

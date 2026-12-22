/*
 * NeurOne SW-02 Application — image entry point
 * Document: NP-SW-CI-001 §4.8 (phase 8, closes OI-SWCI-21), §4.16; NP-FW-HUB-001
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * ── What np_application is, and is not ──────────────────────────────────────
 *
 * The SW-02 executable.  Linking it proves that every SW-02 module compiles for
 * the STM32N657 and that nothing is unresolved.
 *
 * IT IS NOT RUNNABLE FIRMWARE, and the image says so about itself (NP_BUILD_NOTE
 * below), for two reasons:
 *
 *   1. Its platform layer is traps, not drivers (firmware/platform/).  The first
 *      platform call, np_platform_clock_init() in main(), halts the processor at
 *      its first step.
 *      A halted main processor stops the 200 ms SPI heartbeat, and the safety
 *      MCU's 1.5 s watchdog then cuts every stimulation enable line
 *      (CLAUDE.md §4.2).  That is the designed failure, not a tolerated one.
 *   2. No boot loader in this tree can load it.  firmware/bootloader is still
 *      built for the i.MX RT1062: the two images are for different chips and
 *      cannot boot as a pair.
 *
 * ── The boot sequence this file sits inside ─────────────────────────────────
 *
 *   boot ROM → boot loader (NOT YET PORTED): copies this image to 0x34064000,
 *              then SP = word[0], branch to word[1].  It must hand over in the
 *              Secure state, with the SAU disabled and the D-cache cleaned and
 *              off (firmware/vendor/stm32n6/README-NEURONE.md; np_app_cache.h).
 *   Reset_Handler (ST, startup_stm32n657xx.s)
 *        → MSPLIM and SP, then SystemInit(): VTOR, FPU and MVE access
 *        → copy .data to DTCM, clear .bss, __libc_init_array() (empty here)
 *   main()
 *        → np_app_cache_init()        D-cache must be off; I-cache on
 *        → np_app_dtcm_bss_clear()    the region ST's startup does not clear
 *        → np_platform_clock_init()   600 MHz; TRAPS TODAY at its first step, the
 *                                     core supply, which is not chosen
 *        → the core-clock check below
 *        → np_hub_control_app_main()  creates the tasks, never returns
 *
 * ── The core clock, and why this file checks it (OI-SWCI-41) ────────────────
 *
 * The SysTick reload is configCPU_CLOCK_HZ / configTICK_RATE_HZ, so every
 * FreeRTOS interval in the image is measured in configCPU_CLOCK_HZ, the safety
 * heartbeat included.  A core clock that differs does not fail.  It silently
 * rescales every timeout by the ratio between the two.
 *
 * configCPU_CLOCK_HZ is 600 MHz, set by np_platform_clock_init().  After a
 * cold boot the boot ROM hands over at 400 MHz, or at 64 MHz if a fuse turns its
 * PLL off (ST UM3234 Rev 6, pp. 26-27); after a warm reset its guide does not
 * say.  So the check runs after the clock step, never before it, and reads the
 * registers.
 */

#include <stdint.h>

#include "FreeRTOSConfig.h"     /* configCPU_CLOCK_HZ — the assumed core clock */

#include "np_app_cache.h"       /* np_app_cache_init() */
#include "np_app_dtcm.h"        /* np_app_dtcm_bss_clear() */
#include "np_hub_types.h"       /* np_hub_control_app_main() */
#include "np_platform_device.h" /* SystemCoreClock, SystemCoreClockUpdate()    */
#include "np_platform_trap.h"
#include "np_sw02_platform_hal.h" /* np_platform_clock_init() — declared once  */

/*
 * A statement about what this binary is, carried inside the binary, because a
 * .bin found later has no build log attached:
 *
 *     strings np_application.bin | grep NEURONE-BUILD-NOTE
 *
 * KEEP()d by the linker script so --gc-sections cannot discard it.
 */
__attribute__((used, section(".np_build_note")))
static const char NP_BUILD_NOTE[] =
    "NEURONE-BUILD-NOTE: np_application (SW-02, STM32N657) is a BRING-UP IMAGE. "
    "Its platform layer is firmware/platform/, which traps instead of driving "
    "hardware (NP-SW-CI-001 section 4.8), and the np_bootloader built beside it "
    "is for the i.MX RT1062, a different chip, so the two cannot boot as a pair. "
    "This image links; it does not run. Do not flash to a device.";

int main(void)
{
    /* First, because it is about the memory system, and the next call is this
     * image's first bulk write (§4.14). */
    np_app_cache_init();

    /* Then the region ST's startup does not clear (§4.12), before anything can
     * read a static in it. */
    np_app_dtcm_bss_clear();

    /* Bring the core clock to configCPU_CLOCK_HZ, then prove it got there. */
    uint32_t established_hz = np_platform_clock_init();

    /*
     * Ask the silicon, not the driver: SystemCoreClockUpdate() computes the
     * frequency from the RCC registers as they stand.  Until it is called,
     * SystemCoreClock is a constant from ST's file and says nothing about the
     * part.
     *
     * Both figures are checked.  established_hz catches a driver that reports
     * the wrong frequency; SystemCoreClock catches one that did not reach it.
     */
    SystemCoreClockUpdate();

    if (established_hz != configCPU_CLOCK_HZ || SystemCoreClock != configCPU_CLOCK_HZ) {
        /* Halting stops the heartbeat and the safety MCU cuts every enable line
         * inside 1.5 s.  Continuing would run with every interval wrong and no
         * symptom that points at the clock. */
        np_platform_unimplemented("main:core-clock-mismatch");
    }

    np_hub_control_app_main();

    /* Unreachable: the scheduler returns only on a heap failure at startup,
     * which configUSE_MALLOC_FAILED_HOOK already routes to a halt. */
    np_platform_unimplemented("main:scheduler-returned");
}

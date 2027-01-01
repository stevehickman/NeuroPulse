/*
 * NeurOne SW-02 Application — DTCM-resident data, and its clearing
 * Document: NP-SW-CI-001 §4.12 (closes OI-SWCI-42), §4.16
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * ── Why ucHeap is in DTCM ───────────────────────────────────────────────────
 *
 * Every FreeRTOS task stack and every dynamic allocation is cut from ucHeap by
 * heap_4, so its memory class is the memory class of nearly every local
 * variable and call frame on the device.  That follows from the calling
 * convention, not from an assumption about the workload, so it can be decided
 * without a profiler.  The rest of .bss cannot, and stays in AXISRAM1.
 *
 * It fits without any register write: 128 KiB of DTCM is the size after reset
 * (RM0486 p. 812), and ucHeap is 64 KiB of it.
 *
 * ── Why the clearing is here ────────────────────────────────────────────────
 *
 * ST's startup file clears one span, _sbss to _ebss, and the vendored copy is
 * byte-exact.  A second zero-initialised region is therefore this image's job.
 * Without it, a static in .dtcm_bss would hold whatever the RAM held before.
 */

#include <stdint.h>
#include <stddef.h>          /* size_t — configTOTAL_HEAP_SIZE casts to it */

#include "FreeRTOSConfig.h"     /* configTOTAL_HEAP_SIZE */
#include "np_app_dtcm.h"

/* The FreeRTOS heap.  heap_4.c declares it under
 * configAPPLICATION_ALLOCATED_HEAP == 1; only the section is ours.  Aligned to 8
 * so heap_4 (portBYTE_ALIGNMENT 8) uses the whole array. */
uint8_t ucHeap[configTOTAL_HEAP_SIZE]
    __attribute__((section(".dtcm_bss"), aligned(8)));

/* Region bounds from app_stm32n657.ld, which asserts both are aligned to 8. */
extern uint32_t __dtcm_bss_start__[];
extern uint32_t __dtcm_bss_end__[];

void np_app_dtcm_bss_clear(void)
{
    /* Whole words, and volatile so the compiler keeps them whole words.  The
     * TCMs have ECC (stm32n657xx.h, TCM_ECC_IRQn), and a store narrower than a
     * word makes the memory read the old word first, which is not valid ECC
     * data in a RAM nothing has written yet. */
    volatile uint32_t *p = __dtcm_bss_start__;
    while (p < (volatile uint32_t *)__dtcm_bss_end__) {
        *p++ = 0U;
    }
}

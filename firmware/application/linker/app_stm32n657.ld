/*
 * NeurOne SW-02 Application Linker Script — np_application
 * Target: ST STM32N657 (Cortex-M55), Secure state
 * Document: NP-SW-CI-001 §4.8, §4.16; NP-FW-HUB-001
 *
 * ── Where the image goes ────────────────────────────────────────────────────
 *
 * The part has no internal flash.  A boot loader copies this image from eMMC
 * into RAM and jumps through the vector table at its base, so the image is
 * linked to run where it is loaded.  ST's linker scripts are not used: they
 * describe ST's boot flows (firmware/vendor/stm32n6/VERSION).
 *
 *   AXISRAM1  0x34064000, 624 KiB   vector table, code, constants, .data's load
 *                                   copy, then .bss
 *   DTCM      0x30000000, 128 KiB   .data, .dtcm_bss (the FreeRTOS heap) and,
 *                                   at the top, the MSP stack
 *
 * Both are Secure aliases (stm32n657xx.h *_BASE_S).  Neither needs a register
 * write to exist: AXISRAM1 is enabled after reset (RM0486 §10.4, p. 295) and
 * 128 KiB is the reset size of DTCM (SYSCFG_CM55TCMCR, RM0486 p. 812).
 * AXISRAM3 to 6 are in shutdown after reset, and writes to them are ignored, so
 * nothing here uses them.
 *
 * The first 400 KiB of the AXISRAM1 window (0x34000000 to 0x34064000) is
 * FLEXRAM, which can be given to the TCMs.  The image starts above it, so a
 * later change of TCM size cannot take memory from under the image (RM0486
 * p. 293).
 *
 * ── The boot loader's side of this is NOT written yet ───────────────────────
 *
 * firmware/bootloader is still an i.MX RT1062 image.  It cannot run on this
 * part, let alone load this image, so no reservation exists for this script to
 * agree with.  When the bootloader is ported, its staging address and size must
 * equal NP_APP_IMAGE_ORIGIN and NP_APP_IMAGE_LENGTH, and
 * np_app_link_agreement_tests must compare the two again:
 * test_bootloader_is_still_the_rt1062_one fails when the port appears.
 *
 * The four numbers below restate values owned by stm32n657xx.h, which a linker
 * script cannot include; np_app_link_agreement_tests compares them with it.
 */

NP_APP_IMAGE_ORIGIN = 0x34064000;   /* SRAM1_AXI_BASE_S + FLEXRAM_SIZE */
NP_APP_IMAGE_LENGTH = 624K;         /* SRAM1_AXI_SIZE - FLEXRAM_SIZE   */
NP_DTCM_ORIGIN      = 0x30000000;   /* DTCM_BASE_S                     */
NP_DTCM_SIZE        = 128K;         /* the reset size, RM0486 p. 812   */

/* The MSP stack: main() and every interrupt handler.  FreeRTOS tasks have their
 * own stacks, cut from ucHeap.  Unchanged from the RT1062 image. */
NP_APP_STACK_SIZE   = 8K;

MEMORY
{
    DTCM     (rwx) : ORIGIN = NP_DTCM_ORIGIN,      LENGTH = NP_DTCM_SIZE
    AXISRAM1 (rwx) : ORIGIN = NP_APP_IMAGE_ORIGIN, LENGTH = NP_APP_IMAGE_LENGTH
}

ENTRY(Reset_Handler)

SECTIONS
{
    /* ── Vector table: the first bytes of the image (SCB->VTOR) ───────────── */
    /* VTOR needs the table's size rounded up to a power of two: 211 words is  */
    /* 844 bytes, so 1024.  ST's SystemInit() writes VTOR = &g_pfnVectors.     */
    .isr_vector : ALIGN(1024) {
        __isr_vector_start = .;
        KEEP(*(.isr_vector))
        __isr_vector_end = .;
    } > AXISRAM1

    .text : ALIGN(4) {
        *(.text)
        *(.text.*)
        *(.rodata)
        *(.rodata.*)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)
        KEEP(*(.init))
        KEEP(*(.fini))
    } > AXISRAM1

    .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > AXISRAM1

    /* Entry veneers for Non-secure callers.  ST's system_stm32n6xx_s.c exports  */
    /* one (SECURE_SystemCoreClockUpdate), so ld needs the section to exist.    */
    /* They work only from memory marked Non-secure callable, and this image    */
    /* marks none, so nothing can enter through them.                           */
    /* The symbol keeps the section, which ld would otherwise drop as empty     */
    /* before it sizes the veneers, and then fail to place them.                */
    .gnu.sgstubs : ALIGN(32) { __sgstubs_start__ = .; *(.gnu.sgstubs*) } > AXISRAM1

    /* A string in the image saying what this image is (np_app_main.c). */
    .np_build_note : ALIGN(4) { KEEP(*(.np_build_note)) } > AXISRAM1

    /* Constructor tables.  KEEP()t so an entry is seen, and asserted empty     */
    /* below: np_app_startup.c's __libc_init_array() runs none.                 */
    .preinit_array : { KEEP(*(.preinit_array*)) } > AXISRAM1
    .init_array    : { KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array*)) } > AXISRAM1
    .fini_array    : { KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array*)) } > AXISRAM1

    /* ── Initialised data: runs in DTCM, ships inside the image ───────────── */
    /* ST's Reset_Handler copies whole words from _sidata to [_sdata, _edata). */
    .data : ALIGN(8) {
        _sdata = .;
        *(.data)
        *(.data.*)
        . = ALIGN(8);
        _edata = .;
    } > DTCM AT> AXISRAM1
    _sidata = LOADADDR(.data);

    /* ── DTCM-resident zero-initialised data: ucHeap (§4.12) ──────────────── */
    /* ST's startup clears only [_sbss, _ebss), so np_app_dtcm_bss_clear()      */
    /* clears this one, in whole words: hence both ends aligned to 8.           */
    .dtcm_bss (NOLOAD) : ALIGN(8) {
        __dtcm_bss_start__ = .;
        *(.dtcm_bss)
        *(.dtcm_bss.*)
        . = ALIGN(8);
        __dtcm_bss_end__ = .;
    } > DTCM

    /* ── .lpsdr4: a tripwire for a memory this device does not have (§4.13) ─ */
    /* No external RAM is selected.  KEEP() makes the ASSERT below fire when a  */
    /* buffer is added, not only once it is used.                               */
    .lpsdr4 (NOLOAD) : {
        KEEP(*(.lpsdr4))
        KEEP(*(.lpsdr4.*))
    } > DTCM

    /* ── Everything else zero-initialised, after the loaded image ─────────── */
    /* ST's Reset_Handler clears whole words in [_sbss, _ebss).                 */
    .bss (NOLOAD) : ALIGN(32) {
        _sbss = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(8);
        _ebss = .;
    } > AXISRAM1

    /* ── The MSP stack, at the top of DTCM ────────────────────────────────── */
    /* Pinned there so an overflow meets unallocated DTCM first.  ST's          */
    /* Reset_Handler also loads MSPLIM with _sstack, so an overflow now faults  */
    /* at the limit instead of running on (the Cortex-M7 had no such register). */
    .stack (ORIGIN(DTCM) + LENGTH(DTCM) - NP_APP_STACK_SIZE) (NOLOAD) : {
        _sstack = .;
        . += NP_APP_STACK_SIZE;
        _estack = .;
    } > DTCM

    /DISCARD/ : {
        *(.ARM.extab*)
        *(.eh_frame*)
        *(.comment)
    }

    /* ── Checks the link enforces ─────────────────────────────────────────── */

    ASSERT(__isr_vector_start == NP_APP_IMAGE_ORIGIN,
           "ERROR: .isr_vector is not at the base of the image — a boot loader would jump through the wrong table")
    ASSERT(SIZEOF(.isr_vector) > 0,
           "ERROR: .isr_vector is empty — ST's startup file is not in the link")

    /* What a boot loader copies: everything up to the end of .data's load copy. */
    __image_end = LOADADDR(.data) + SIZEOF(.data);

    ASSERT((__image_end - NP_APP_IMAGE_ORIGIN) <= NP_APP_IMAGE_LENGTH,
           "ERROR: the loadable image exceeds its region")
    ASSERT(_sbss >= __image_end,
           "ERROR: .bss overlaps the loadable image — clearing .bss would erase part of it")

    /* The stack is placed by address, so ld reports no overlap with what grows */
    /* up towards it.                                                           */
    ASSERT(_estack == ORIGIN(DTCM) + LENGTH(DTCM),
           "ERROR: the MSP stack is not at the top of DTCM")
    ASSERT(_edata <= _sstack,
           "ERROR: .data has grown into the MSP stack")
    ASSERT(__dtcm_bss_end__ <= _sstack,
           "ERROR: .dtcm_bss has grown into the MSP stack")
    ASSERT(__dtcm_bss_start__ <= __dtcm_bss_end__,
           "ERROR: .dtcm_bss bounds are inverted — np_app_dtcm_bss_clear() would not clear the region")
    ASSERT((__dtcm_bss_start__ % 8) == 0 && (__dtcm_bss_end__ % 8) == 0,
           "ERROR: .dtcm_bss is not aligned to 8 — np_app_dtcm_bss_clear() stores whole words")

    ASSERT(SIZEOF(.preinit_array) + SIZEOF(.init_array) == 0,
           "ERROR: the image has a constructor, and __libc_init_array() in np_app_startup.c runs none — it would silently never run")

    ASSERT(SIZEOF(.lpsdr4) == 0,
           "ERROR: something was placed in .lpsdr4, but this device has no external RAM. Give the data a home in .bss, or in .dtcm_bss with a measurement that earns it (NP-SW-CI-001 section 4.13)")
}

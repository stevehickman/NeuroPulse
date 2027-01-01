/*
 * NeurOne Bootloader Linker Script
 * Target: ST STM32N657 (Cortex-M55), Secure state
 * Document: NP-SW-CI-001 §4.18; NP-FW-EMMC-001 §8.1
 *
 * ── Where the image goes ────────────────────────────────────────────────────
 *
 * The boot ROM copies the first-stage image from eMMC boot partition 1 into
 * AXISRAM2 and jumps into it.  The first-stage space is 512 KiB from
 * NP_FSBL_LOAD_ADDR (ST UM3234 Rev 6, Figure 8, p. 23):
 *
 *   0x34180000    1 KiB   the ROM's image header.  Not in this image: ST's
 *                         signing tool writes it in front of np_bootloader.bin
 *   0x34180400            vector table, code, constants, .data (loaded in place)
 *                         .bss
 *                 8 KiB   stack, growing down from the hand-over block
 *   0x341FFFC0   64 B     the hand-over block the application reads
 *
 * BENCH CHECK: the same guide also prints other addresses (Table 20, p. 22;
 * Figure 4, p. 8).  NP_FSBL_LOAD_ADDR is the one constant to change.
 *
 * AXISRAM2 below the first-stage space is not used: the ROM uses its start and
 * the guide marks the rest reserved.  The hardware erases AXISRAM2 on a system
 * reset (RM0486 Rev 5 Table 34, p. 291), so nothing here outlives a reset.
 *
 * ── The size limit ──────────────────────────────────────────────────────────
 *
 * There is no figure for it: the image, .bss, the stack and the hand-over block
 * share the first-stage space, and an ASSERT fails the link when they do not
 * fit.  The i.MX RT1062's 48 KiB was that part's ROM load limit.
 *
 * ── The application ─────────────────────────────────────────────────────────
 *
 * It is copied to _app_staging_start and runs there.  The two numbers restate
 * NP_APP_IMAGE_ORIGIN and NP_APP_IMAGE_LENGTH in app_stm32n657.ld, which a
 * linker script cannot include: np_app_link_agreement_tests holds them equal.
 * np_app_image.c reads them from here, so C holds no copy (Defect C, §4.3).
 */

NP_FSBL_LOAD_ADDR   = 0x34180000;   /* SRAM2_AXI_BASE_S + 512 KiB */
NP_FSBL_SPACE_SIZE  = 512K;
NP_FSBL_HEADER_SIZE = 1K;

_app_staging_start = 0x34064000;
_app_staging_size  = 624K;
_app_staging_end   = _app_staging_start + _app_staging_size;

_stack_size   = 8K;
_handoff_size = 64;                 /* NP_BOOT_HANDOFF_SLOT_SIZE */

MEMORY
{
    FSBL (rwx) : ORIGIN = NP_FSBL_LOAD_ADDR + NP_FSBL_HEADER_SIZE,
                 LENGTH = NP_FSBL_SPACE_SIZE - NP_FSBL_HEADER_SIZE
}

_np_boot_handoff_addr = ORIGIN(FSBL) + LENGTH(FSBL) - _handoff_size;
_stack_top  = _np_boot_handoff_addr;
_stack_base = _stack_top - _stack_size;

ENTRY(Bootloader_Reset)

SECTIONS
{
    /* The first bytes of the image (SCB->VTOR). */
    .np_vectors : {
        _vectors_start = .;
        KEEP(*(.np_vectors))
    } > FSBL

    .text : ALIGN(4) {
        *(.text)
        *(.text.*)
        *(.rodata)
        *(.rodata.*)
    } > FSBL

    /* Loaded where it runs, so nothing copies it. */
    .data : ALIGN(4) {
        *(.data)
        *(.data.*)
    } > FSBL

    /* The ROM needs the image to end on 32 bytes (UM3234 p. 7).  A section of  */
    /* its own, so the padding is in the .bin.                                  */
    .np_image_pad : {
        BYTE(0)
        . = ALIGN(32);
        _bl_image_end = .;
    } > FSBL

    /* Cleared in whole words by Bootloader_Reset. */
    .bss (NOLOAD) : ALIGN(32) {
        _bss_start = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(8);
        _bss_end = .;
    } > FSBL

    .stack _stack_base (NOLOAD) : {
        . += _stack_size;
    } > FSBL

    .np_boot_handoff _np_boot_handoff_addr (NOLOAD) : {
        KEEP(*(.np_boot_handoff))
    } > FSBL

    /DISCARD/ : {
        *(.ARM.exidx*)
        *(.ARM.extab*)
        *(.eh_frame*)
        *(.comment)
    }

    /* ── Checks the link enforces ─────────────────────────────────────────── */

    ASSERT(_vectors_start == NP_FSBL_LOAD_ADDR + NP_FSBL_HEADER_SIZE && SIZEOF(.np_vectors) > 0,
           "ERROR: the vector table is not directly after the ROM's image header")
    ASSERT((_vectors_start % 1024) == 0,
           "ERROR: the vector table is not aligned for SCB->VTOR")
    ASSERT((_bl_image_end % 32) == 0,
           "ERROR: the image does not end on 32 bytes, which the boot ROM needs")
    ASSERT(_bss_start >= _bl_image_end,
           "ERROR: .bss overlaps the loaded image, and clearing it would erase part of it")
    /* The stack is placed by address, so ld reports no overlap with what grows */
    /* up towards it.                                                           */
    ASSERT(_bss_end <= _stack_base,
           "ERROR: the bootloader does not fit in the first-stage image space")
    ASSERT(ADDR(.np_boot_handoff) == 0x341FFFC0,
           "ERROR: .np_boot_handoff is not at NP_BOOT_HANDOFF_ADDR (np_shared_constants.h)")
    ASSERT(SIZEOF(.np_boot_handoff) <= _handoff_size,
           "ERROR: .np_boot_handoff outgrew its slot")
    ASSERT(_app_staging_end <= NP_FSBL_LOAD_ADDR,
           "ERROR: copying the application would overwrite the running bootloader")
}

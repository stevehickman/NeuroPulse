/*
 * NeurOne Safety MCU — Linker Script
 * Target: STM32G071KB (128 KB Flash, 36 KB SRAM)
 * Document: NP-SW-001 Rev A — SW-01 Class C
 *
 * Memory map:
 *   Flash  0x08000000  120 KB  — code + read-only data (124 KB until OI-FWHUB-49)
 *   PKEY   0x0801E000    4 KB  — the safety MCU's protocol-key list, flash pages
 *                              60–61 (NP_PKEY_FIRST_PAGE, np_safety_config.h;
 *                              np_proto_keys.c).  Not part of the image, for the
 *                              same reason as NVST: a firmware update that erased
 *                              these pages would drop every enrolled key.
 *   NVST   0x0801F000    4 KB  — non-volatile safety state, flash pages 62–63
 *                              (NP_NV_FIRST_PAGE, np_safety_config.h).  Not part
 *                              of the image: nothing links here, and a safety-MCU
 *                              firmware update must never erase these pages, or
 *                              it erases a persisted cardiac cutoff
 *                              (NP-SW-FAULTMSG-001 P1, OI-FAULTMSG-01).
 *   SRAM   0x20000000   36 KB  — stack + data + BSS + fault latch region
 *
 * The fault latch (SW01-M08) occupies the top 64 bytes of SRAM.
 * This region survives a warm reset (power-on reset clears it).
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 120K
    PKEY  (r)   : ORIGIN = 0x0801E000, LENGTH = 4K
    NVST  (r)   : ORIGIN = 0x0801F000, LENGTH = 4K
    SRAM  (rwx) : ORIGIN = 0x20000000, LENGTH = 36K
}

/* Top of stack = top of SRAM (minus fault latch region) */
_estack = ORIGIN(SRAM) + LENGTH(SRAM) - 64;

/* Fault latch occupies the top 64 bytes; warm-reset-persistent */
_fault_latch_start = ORIGIN(SRAM) + LENGTH(SRAM) - 64;
_fault_latch_end   = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS
{
    /* ── Interrupt vector table ─────────────────────────────────────────── */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } >FLASH

    /* ── Code ───────────────────────────────────────────────────────────── */
    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)
        KEEP(*(.init))
        KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } >FLASH

    /* ── Read-only data ─────────────────────────────────────────────────── */
    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } >FLASH

    /* ARM exception tables */
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
    .ARM        : {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } >FLASH

    /* ── Initialised data (LMA in Flash, VMA in SRAM) ───────────────────── */
    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } >SRAM AT> FLASH

    /* ── Zero-initialised data ──────────────────────────────────────────── */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } >SRAM

    /* ── Fault latch (top 64 bytes, warm-reset-persistent) ──────────────── */
    /* Pinned to _fault_latch_start so it is not placed after .bss by default.
     * Without the explicit address the linker would place it immediately after
     * .bss (mid-SRAM), not at the protected top-64-byte region.  The NOLOAD
     * attribute means startup code does NOT zero this section on warm reset —
     * fault data survives until power-on reset.
     *
     * ── PHASE 7: THE ADDRESS MOVED TO THE OUTPUT-SECTION LINE ─────────────
     * This section previously pinned itself with `. = _fault_latch_start;`
     * INSIDE the braces.  That form does not link.  Assigning the location
     * counter an absolute address inside an output section that also has a
     * `>SRAM` region makes ld compute the section's SIZE from the location
     * counter delta, so a 64-byte region read as ~0x20000008 bytes:
     *
     *   ld: section `.fault_latch' will not fit in region `SRAM'
     *   ld: region `SRAM' overflowed by 536870984 bytes
     *
     * This was never observed because nothing had ever linked: Defect E
     * (NP-SW-CI-001 §4.4) stopped the image at 24 undefined np_hal_* symbols,
     * upstream of the linker script.  Supplying the platform layer exposed a
     * SECOND, independent link blocker sitting behind the first — the image
     * would not have linked even with all 25 symbols defined.
     *
     * The fix is the idiomatic form: the address goes on the output-section
     * line, where it sets the section's VMA without touching the size
     * calculation.  PLACEMENT AND SEMANTICS ARE UNCHANGED — same address, same
     * NOLOAD, same KEEP, same region.  Verified by `nm` on the linked image:
     * s_latch lands at 0x20008FC0 = ORIGIN(SRAM) + LENGTH(SRAM) - 64.        */
    .fault_latch _fault_latch_start (NOLOAD) :
    {
        . = ALIGN(4);
        KEEP(*(.fault_latch))
    } >SRAM

    /* ── Fault-latch placement assertion ────────────────────────────────── */
    /* The bug fixed above was LATENT for as long as it existed because nothing
     * asserted where this section lands — it took supplying the platform layer,
     * a year later, for anything to reach the linker script at all.  Fixing the
     * placement without asserting it just resets that clock: the next edit to
     * this file can move the latch off the warm-reset-persistent window and
     * nothing will say so.  SW01-M08 reads this region across a warm reset to
     * detect prior fault state, so a silently relocated latch means prior
     * faults stop surviving reset — a Class C behaviour change that no host
     * test can see, because the property lives in the image layout and not in
     * any function's return value.
     *
     * ADDR() is the placed address of the output section, so this compares the
     * outcome against the intent rather than restating the intent. */
    ASSERT(ADDR(.fault_latch) == _fault_latch_start,
           ".fault_latch is not at the top-64-byte warm-reset-persistent window")

    /* ── Stack headroom assertion ───────────────────────────────────────── */
    /* The MEMORY block catches a section that overflows SRAM outright, but it
     * cannot catch .data + .bss growing INTO the descending stack — both fit
     * the region right up until the moment the stack corrupts .bss at runtime.
     * On a Class C part with 36 KB and a Monocypher SHA-512 context on the
     * stack, that margin is worth asserting at link time rather than
     * discovering as a hard fault.  Fails the link, which fails the CI job. */
    _stack_min_size = 4K;
    ASSERT(_ebss <= (_estack - _stack_min_size),
           "SRAM exhausted: .data + .bss leave less than 4K for the stack")

    /* ── Discard ────────────────────────────────────────────────────────── */
    /DISCARD/ :
    {
        libc.a(*)
        libm.a(*)
        libgcc.a(*)
    }

    .ARM.attributes 0 : { *(.ARM.attributes) }
}

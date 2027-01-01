/*
 * NeurOne SW-02 Application — what ST's startup file calls before main()
 * Document: NP-SW-CI-001 §4.16
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * startup_stm32n657xx.s always calls __libc_init_array() before main().
 * newlib's version needs _init from crti.o, which -nostartfiles leaves out, and
 * would run constructors before main() has checked the cache state and cleared
 * .dtcm_bss.  This image has no constructors, so this one runs none, and the
 * linker script fails the link if one is ever added.
 */

void __libc_init_array(void);

void __libc_init_array(void)
{
}

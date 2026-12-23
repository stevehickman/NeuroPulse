/*
 * NeurOne Bootloader — start-up, STM32N657
 * Document: NP-SW-CI-001 §4.18
 */
#ifndef NP_BOOT_STARTUP_H
#define NP_BOOT_STARTUP_H

/* The image's entry point, jumped to by the boot ROM. */
__attribute__((noreturn)) void Bootloader_Reset(void);

/* C start-up, called by Bootloader_Reset. */
__attribute__((noreturn)) void np_boot_start(void);

/* The boot sequence (np_main.c). */
__attribute__((noreturn)) void np_boot_main(void);

#endif /* NP_BOOT_STARTUP_H */

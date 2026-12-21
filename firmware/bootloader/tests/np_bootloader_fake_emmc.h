/*
 * NeurOne Bootloader — sizes shared by the host tests' sparse fake eMMC
 * (np_bootloader_rollback_tests.c, np_bootloader_bank_commit_cut_tests.c,
 * np_bootloader_boot_floor_tests.c; OI-PRIV-32, OI-NVRAM-32). Each suite keeps its own fake; these are the two
 * figures they share, defined once (scripts/check-firmware-constants.ts).
 */
#ifndef NP_BOOTLOADER_FAKE_EMMC_H
#define NP_BOOTLOADER_FAKE_EMMC_H

/* Sectors the sparse fake holds: banks' headers, images and markers, Scratch
 * and the two Config record sectors, with room to spare. */
#define FAKE_SECTORS 64U

/* A power cut during a sector write lands this many leading bytes of the new
 * sector and keeps the rest as it was: a torn write. */
#define TEAR_BYTES 8U

#endif /* NP_BOOTLOADER_FAKE_EMMC_H */

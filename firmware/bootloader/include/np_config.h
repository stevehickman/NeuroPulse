/*
 * NeurOne Bootloader — Hardware Configuration
 * Target: ST STM32N657.  NP_USB1_BASE still describes the i.MX RT1062:
 * its only user, np_dfu.c, is in no image and stays until USB recovery is ported (OI-FWHUB-55; NP-SW-CI-001 §4.18).
 * Document: NP-FW-EMMC-001 Rev 1 §8.1
 *
 * All eMMC partition offsets are LBA-addressed (512-byte sectors).
 * Partition layout matches the GPT defined in the spec, as ECR-EMMC-004 amends it.
 */

#ifndef NP_CONFIG_H
#define NP_CONFIG_H

#include <stdint.h>
#include "../../common/include/np_shared_constants.h"

/* ── The application's stack and data RAM (STM32N657) ─────────────────────── */
/* DTCM at its Secure alias and its size after reset (RM0486 Rev 5 p. 812).    */
/* The hand-over writes all of it, and an image whose stack is elsewhere is    */
/* refused.  Restates app_stm32n657.ld; np_app_link_agreement_tests holds the  */
/* two equal.                                                                  */
#define NP_APP_DTCM_BASE        0x30000000UL
#define NP_APP_DTCM_SIZE        (128UL * 1024UL)

/* ── eMMC user-area partition map (512-byte LBA sectors) ─────────────────── */
/* All offsets are from LBA 0 of the eMMC user area.                          */
/* GPT header at LBA 1, entries LBA 2–33, first usable LBA 34.               */
/* Partitions are 1 MiB aligned (2048 sector granularity).                    */

#define NP_LBA_PER_MIB          2048UL          /* 512B sectors per MiB       */

/* Partition 1 — Firmware Bank A (128 MiB) */
#define NP_BANK_A_LBA_START     (1UL * NP_LBA_PER_MIB)     /* LBA  2048       */
#define NP_BANK_SIZE_LBA        (128UL * NP_LBA_PER_MIB)   /* 262144 sectors  */
#define NP_BANK_SIZE_BYTES      (128UL * 1024UL * 1024UL)

/* Partition 2 — Firmware Bank B (128 MiB) */
#define NP_BANK_B_LBA_START     (NP_BANK_A_LBA_START + NP_BANK_SIZE_LBA)

/* Partition 3 — Safety MCU FW staging (3 MiB; 4 until ECR-EMMC-004) */
#define NP_SAFETY_MCU_LBA_START (NP_BANK_B_LBA_START + NP_BANK_SIZE_LBA)
#define NP_SAFETY_MCU_SIZE_LBA  (3UL * NP_LBA_PER_MIB)

/* Partition 8 — Retained store (1 MiB, raw): what a factory reset leaves     */
/* alone (NP-FW-NVRAM-001 §3.6; ECR-EMMC-004, NP-FW-EMMC-002 §D.8).  Cut from */
/* the end of partition 3, whose image is at most the safety MCU's 128 KiB of */
/* flash, so no other partition moves.  No reset step may name it.            */
#define NP_RETAINED_LBA_START   (NP_SAFETY_MCU_LBA_START + NP_SAFETY_MCU_SIZE_LBA)
#define NP_RETAINED_SIZE_LBA    (1UL * NP_LBA_PER_MIB)

/* Partition 4 — Config/Calibration (16 MiB, LittleFS) */
#define NP_CONFIG_LBA_START     (NP_RETAINED_LBA_START + NP_RETAINED_SIZE_LBA)
#define NP_CONFIG_SIZE_LBA      (16UL * NP_LBA_PER_MIB)

/* Partition 5 — SHDR (512 MiB) */
#define NP_SHDR_LBA_START       (NP_CONFIG_LBA_START + NP_CONFIG_SIZE_LBA)
#define NP_SHDR_SIZE_LBA        (512UL * NP_LBA_PER_MIB)

/* Partition 6 — UHDR (6903 MiB, AES-256-XTS) */
#define NP_UHDR_LBA_START       (NP_SHDR_LBA_START + NP_SHDR_SIZE_LBA)
#define NP_UHDR_SIZE_LBA        (6903UL * NP_LBA_PER_MIB)

/* Partition 7 — Scratch (500 MiB, zeroed on boot, OTA staging workspace) */
#define NP_SCRATCH_LBA_START    (NP_UHDR_LBA_START + NP_UHDR_SIZE_LBA)
#define NP_SCRATCH_SIZE_LBA     (500UL * NP_LBA_PER_MIB)

/* ── Firmware image header layout ────────────────────────────────────────── */
/* Each bank starts with NP_IMAGE_HEADER at offset 0.                         */
/* Firmware vector table + code follows at offset NP_IMAGE_HEADER_SIZE.       */
#define NP_IMAGE_MAGIC          0x4E504657UL    /* "NPFW"                      */
#define NP_IMAGE_HEADER_SIZE    256U            /* Aligned to 256 bytes        */
/* The image follows the header sector (sector 0) and may not reach the     */
/* bank's last six sectors: the two copies of the bank's commit marker, the  */
/* two copies of its trial-failed record and the two copies of its OTA       */
/* record (np_bank_commit.h, NP_BANK_RESERVED_SECTORS; OI-NVRAM-32,          */
/* REQ-SW02-24 (e), (h); OI-NVRAM-33, REQ-SW02-25 (a)). So at most           */
/* NP_BANK_SIZE_LBA - 7 sectors.                                             */
/* (It was NP_BANK_SIZE_BYTES - NP_IMAGE_HEADER_SIZE, which overran the bank  */
/* by 256 bytes because the image starts at sector 1, not at byte 256.)       */
#define NP_FW_MAX_SIZE          ((NP_BANK_SIZE_LBA - 7UL) * 512UL)

/* ── Ed25519 public key (manufacturing root — provisioned at test) ────────── */
/* 32-byte curve25519 public key embedded in bootloader at build time.        */
/* Replace with production key before tooling sign-off.                       */
/* Key/signature/digest sizes: NP_ED25519_PUBKEY_SIZE, NP_ED25519_SIG_SIZE,    */
/* NP_SHA256_SIZE, NP_SHA512_SIZE in np_shared_constants.h.                   */
/* ── eMMC ───────────────────────────────────────────────────────────────── */
#define NP_EMMC_SECTOR_SIZE     512U
#define NP_EMMC_BOOT_PART_1     1U              /* EXTCSD[179] value for BP1  */
#define NP_EMMC_BOOT_PART_2     2U              /* EXTCSD[179] value for BP2  */
#define NP_EMMC_USER_AREA       0U              /* EXTCSD[179] value for UDA  */

/* ── USB (USB-C DFU recovery) ──────────────────────────────────────── */
#define NP_USB1_BASE            0x402E0000UL    /* i.MX RT1062, in no image    */
#define NP_DFU_VENDOR_ID        0x3A9BU         /* NeurOne USB VID          */
#define NP_DFU_PRODUCT_ID       0x0001U         /* Bootloader DFU PID          */
#define NP_DFU_TRANSFER_SIZE    4096U           /* wTransferSize bytes         */
#define NP_DFU_TIMEOUT_MS       300000U         /* 5-minute DFU session window */

/* ── Watchdog / boot confirmation ────────────────────────────────────────── */
/* Application must call np_ota_confirm_boot() within this window after boot. */
/* If the app does not confirm, the next reset treats this as a boot failure. */
/* This constant is stored in Config partition, not the warm-reset store.     */
#define NP_OTA_CONFIRM_TIMEOUT_S 30U

#endif /* NP_CONFIG_H */

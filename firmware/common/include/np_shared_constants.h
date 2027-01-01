/*
 * NeurOne Firmware — Shared Constants
 *
 * One definition for every constant that more than one firmware module needs.
 * A constant is defined here, once, and named identically everywhere it is
 * used; a module that needs one includes this file and never redefines it or
 * invents a second spelling.  (np_spi_wire_types.h includes this file, so the
 * hub and the safety MCU already have it.)
 *
 * Only preprocessor constants may live here (no includes): this header is
 * included by the bootloader, the safety MCU (IEC 62304 Class C) and the hub.
 */

#ifndef NP_SHARED_CONSTANTS_H
#define NP_SHARED_CONSTANTS_H

/* ── Cryptographic primitive sizes (bytes) ──────────────────────────────── */
#define NP_SHA256_SIZE              32U
#define NP_SHA512_SIZE              64U
#define NP_ED25519_PUBKEY_SIZE      32U
#define NP_ED25519_SIG_SIZE         64U

/* ── Protocol-signing keys (OI-FWHUB-49; NP-FW-HUB-001 §7.3) ──────────────────
 * The safety MCU's list holds one protocol key per paired app, so its capacity is the hub's
 * pairing-table capacity, NP_PAIRING_CAPACITY (8; UC-232, not derived), which np_pairing_table.h
 * asserts equal.  It moves when that does. */
#define NP_PROTO_KEY_CAPACITY       8U

/* ── CRC-32 (IEEE 802.3, reflected) ─────────────────────────────────────── */
#define NP_CRC32_POLY               0xEDB88320UL

/* ── Bootloader ↔ application OTA contract ──────────────────────────────── */
#define NP_OTA_STATE_MAGIC          0x4E504F54UL  /* "NPOT" */
/* The application's step-9 confirmation, in the running bank's OTA record  */
/* sectors (NP_OTA_RECORD_LBA, OI-NVRAM-33); the bootloader raises the      */
/* rollback floor from it at the next boot (OI-PRIV-32, REQ-SW02-15 (c)).   */
#define NP_OTA_CONFIRMED_MAGIC      0x4E504F43UL  /* "NPOC" */
/* The block the bootloader hands the application at the jump: the floor it */
/* read, advisory only (OI-PRIV-32, REQ-SW02-15 (e); np_boot_handoff.h).     */
/* The address is the last 64 bytes of the STM32N657's first-stage image     */
/* space, in AXISRAM2, which the application never writes.                   */
/* bootloader_stm32n657.ld asserts it (NP-SW-CI-001 §4.18).                  */
#define NP_BOOT_HANDOFF_ADDR        0x341FFFC0UL
#define NP_BOOT_HANDOFF_MAGIC       0x4E50484FUL  /* "NPHO" */
#define NP_BOOT_MAX_ATTEMPTS        3U

/* ── Factory reset in progress ───────────────────────────────────────────── */
/* Bit 0 of the warm-reset store's RESET word: set by the application at R-3, */
/* cleared at R-11, and read by the bootloader (np_warm_store.h).            */
#define NP_WARM_RESET_IN_PROGRESS   (1UL << 0U)

/* ── Main processor ↔ safety MCU SPI heartbeat timing ───────────────────── */
#define NP_SAFETY_HEARTBEAT_MS      200U   /* main processor heartbeat period */
#define NP_SAFETY_WATCHDOG_MS       1500U  /* safety MCU watchdog; cutoff on expiry */

/* ── tDCS ramp ──────────────────────────────────────────────────────────── */
/* The minimum tDCS ramp (CLAUDE.md §3: 30 s; NP-DT-001 DI-SAFE-07), the foundation of every bound derived from a ramp: the
 * hub refuses a shorter authored ramp (np_cmd_limits.h), an HD-tDCS ramp may not be shorter (np_hd_config.h), and a session
 * must hold two ramps (np_hd_min_session_s).  It is FIXED because the figure is the specified limit, not a tunable (it has
 * no derivation, UC-057); the safety MCU does not enforce it (its slope check, OI-SIMFW-27 Q6 B, is not built).
 * common/npps/constants.json TDCS_RAMP_SECONDS holds the same figure for the apps; check-hub-wire-format.ts holds them equal. */
#define NP_TDCS_MIN_RAMP_S          30U

/* ── EEG front end (ADS1299) ────────────────────────────────────────────── */
#define NP_EEG_CHANNELS             8U     /* T1: Fp1/2 F3/4 C3/4 P3/4 semi-dry */
#define NP_EEG_SAMPLE_RATE_HZ       500U

/* ── Cardiac interlock re-enable lockout ────────────────────────────────── */
/* The safety MCU holds cVNS off this long after a cardiac cutoff; the hub
 * observes the cutoff up to one heartbeat later and waits the same period, so
 * its window always contains the MCU's.  One definition keeps them equal. */
#define NP_CARDIAC_LOCKOUT_MS       30000U

/* ── Auricular VNS (incl. taVNS) current ceiling ──────────────────────────
 * 40 mA = 40 uC/cm2 per phase x 0.5 cm2 (PROVISIONAL pad, UC-006) / 500 us (the longest authored
 * pulse width): the strictest current the safety MCU's charge limit already permits at any allowed
 * pulse width (80 mA at the 250 us default, 400 mA at 50 us). Frequency does not enter that limit.
 * It is NOT a sensory, heating or cardiac limit and it scales with the pad area. Stop-gap that replaces
 * the removed 2 mA ceiling (Rev 67); whether any ceiling is needed and whether it should depend on
 * pulse width and frequency is open: GitHub #554, #559 (OI-VNSCLIP-09, UC-079).
 * Single source of truth is VNS_MAX_MILLIAMPS in common/npps/constants.json. */
#define NP_VNS_MAX_CURRENT_UA       40000U /* 40 mA */

/* ── Physiological R-R interval validity (HRV and cVNS R-peak) ──────────── */
#define NP_RR_MIN_MS                300U   /* ≈200 BPM upper HR limit */
#define NP_RR_MAX_MS                2000U  /* ≈30 BPM lower HR limit */

/* ── ZONE_ID ADC front end on the hub PCB (PBM + zone announce) ─────────── */
#define NP_ZONE_ID_ADC_BITS         12U
#define NP_ZONE_ID_ADC_VREF_MV      3300U
#define NP_ZONE_ID_ADC_PULLUP_OHMS  10000U  /* 10 kΩ pull-up on hub PCB */

#endif /* NP_SHARED_CONSTANTS_H */

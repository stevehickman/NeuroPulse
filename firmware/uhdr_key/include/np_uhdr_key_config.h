/*
 * NeurOne Two-Layer UHDR Key Scheme — Configuration Constants
 * Target: NXP i.MX RT1062 (Cortex-M7, 600 MHz)
 * Document: NP-FW-EMMC-002 Rev 1 §C
 *
 * Two-layer architecture (§C.2), hardened per the 2026-07-08 privacy review:
 *   Layer 1 UKMD — 64-byte TRNG master key, the UHDR XTS-AES-256 key
 *                  K1 || K2 (NP-FW-EMMC-001 EMMC-UHDR-04).  Stored in Config
 *                  only as GCM ciphertext.
 *   Layer 2 WKMD — 32-byte wrapper key derived from BOTH the credential
 *                  (Argon2id) AND a device-fused, non-extractable hardware key
 *                  (CAAM/OTPMK HUK, HAL OI-UHDRK-09).  Encrypts the UKMD.
 *                  Lives in SRAM only for the duration of a wrap/unwrap and is
 *                  zeroed immediately after.
 *
 * A credential (biometric/PIN) change re-derives WKMD and re-wraps the 64-byte
 * UKMD; the ≤6.9 GiB UHDR partition ciphertext is never re-encrypted.
 *
 * Hardware binding (privacy review Finding 1): mixing the device-fused key into
 * WKMD means an attacker who images the eMMC CANNOT brute-force the credential
 * offline — the Argon2id work is worthless without the specific device's fused
 * key.  This is what defeats the PIN-fallback (§C.6) offline-attack vector.
 */

#ifndef NP_UHDR_KEY_CONFIG_H
#define NP_UHDR_KEY_CONFIG_H

#include <stdint.h>

/* ── Key / crypto material lengths (§C.2, §C.3) ──────────────────────────── */

/*
 * Layer 1 master key length: 64 bytes, the XTS-AES-256 key K1 || K2.
 *
 * XTS-AES-256 takes two independent 256-bit keys, K1 for the data and K2 for
 * the tweak (IEEE Std 1619; NIST SP 800-38E), and NP-FW-EMMC-001 §6.2
 * EMMC-UHDR-04 (MANDATORY) fixes the UHDR key material at 512 bits.  This was
 * 32 bytes until 2026-11-23 (OI-PRIV-35, NP-PRIV-ANALYSIS-004 Finding M9): the
 * two-layer delta (NP-FW-EMMC-002 §C.2) had reduced it with no recorded
 * decision.  K1 = ukmd[0..31], K2 = ukmd[32..63], and the two halves are never
 * equal (REQ-EMMC2-06).  All 64 bytes come from the TRNG.
 */
#define NP_UHDR_UKMD_LEN            64U

/* One XTS half (K1 or K2).                                                     */
#define NP_UHDR_XTS_HALF_LEN        (NP_UHDR_UKMD_LEN / 2U)

/* Layer 2 wrapper key derived from the credential via Argon2id.                */
#define NP_UHDR_WKMD_LEN            32U

/* AES-256-GCM nonce and tag lengths for the UKMD wrap.                         */
#define NP_UHDR_GCM_NONCE_LEN       12U
#define NP_UHDR_GCM_TAG_LEN         16U

/* Argon2id salt length — device-unique, TRNG-generated at provisioning.        */
#define NP_UHDR_SALT_LEN            32U

/* Device-fused hardware key length (CAAM/OTPMK HUK), mixed into WKMD.           */
#define NP_UHDR_HWKEY_LEN           32U

/*
 * Additional Authenticated Data length for the UKMD wrap (privacy review
 * Finding 2): the record's salt + the four Argon2id parameter words are bound
 * into the GCM tag as AAD so a tampered record fails authentication rather than
 * silently pinning weaker KDF settings.  32 (salt) + 4×4 (version/m/t/p) = 48.
 */
#define NP_UHDR_AAD_LEN            (NP_UHDR_SALT_LEN + 16U)

/* Largest AAD any wrap in this module authenticates: the profile record's
 * wrap 1 binds profile id (16) + salt (32) + the four KDF words (16) = 64
 * (NP-FW-EMMC-002 §C.8).  The §C.3 UKMD wrap uses NP_UHDR_AAD_LEN (48). */
#define NP_UHDR_AAD_MAX_LEN        64U

/* ── Argon2id parameters, hub stage (§C.3, §C.4; OI-PRIV-35 Finding M10) ────
 *
 * The UHDR credential is stretched twice (NP-FW-EMMC-002 §C.4, settled
 * 2026-11-24 in the OI-PRIV-35 working session):
 *
 *   1. On the phone: Argon2id, 64 MiB, t = 4, p = 1, the figure NP-FW-EMMC-001
 *      Rev 1 §6 set, run where that memory exists (§C.8 already puts the
 *      credential's derivation on the phone).  Not built.
 *   2. On the hub, below: a small Argon2id over the phone's output, then the
 *      fused-key bind (np_uhdr_hal_hw_bind).  These are the figures the record
 *      stores and the floors below enforce.
 *
 * Why the hub figure is not 64 MiB: the STM32N657's on-chip RAM is far smaller
 * than that and the hub has no external RAM (NP-SW-CI-001 §4.13, §4.16).
 *
 * Why 256 KiB: the KDF's work area is m × 1 KiB, and 256 KiB was the largest
 * power of two that fitted the free DTCM of the i.MX RT1062 image (2026-11-24).
 * That part is replaced (CLAUDE.md §4.1), so the reason is history; the value
 * stands and may not go down (CLAUDE.md §5.1).  On the STM32N657 the work area
 * does not fit in DTCM, which the image uses at its reset size of 128 KiB
 * (NP-SW-CI-001 §4.16.1).  Where it goes, and whether m rises, is OI-FWHUB-61.
 * Until that is settled no buffer is allocated and the target
 * np_uhdr_hal_argon2id seam traps.
 *
 * PROVISIONAL (UC-206): m = 256 was sized from the RT1062's memory map, not
 * from a measured time per attempt; t = 4 is kept from the written figure.  The
 * time per attempt on the target is measured and written beside them before any
 * device is provisioned; t may then rise, never fall (the floors below bind
 * from the first provisioned record, CLAUDE.md §5.1).
 */
#define NP_UHDR_ARGON2ID_VERSION       0x13U    /* Argon2 v1.3                   */
#define NP_UHDR_ARGON2ID_M_COST        256U     /* 256 KiB, in KiB (hub stage)   */
#define NP_UHDR_ARGON2ID_T_COST        4U       /* iterations                    */
#define NP_UHDR_ARGON2ID_PARALLELISM   1U       /* p = 1                         */

/*
 * Minimum acceptable KDF parameters (privacy review Finding 2).  unlock and
 * change_credential REJECT a stored record whose parameters fall below these
 * floors, so a rolled-back or corrupted record cannot weaken the KDF.  The
 * floors equal the provisioning constants above (the only version we mint).
 */
#define NP_UHDR_ARGON2ID_M_COST_MIN    NP_UHDR_ARGON2ID_M_COST
#define NP_UHDR_ARGON2ID_T_COST_MIN    NP_UHDR_ARGON2ID_T_COST

/* ── Unlock attempt limit (§C.7, REQ-EMMC2-01; OI-PRIV-35 Finding M10) ────────
 *
 * Every unlock attempt that reaches the KDF is charged to a failed-attempt
 * count persisted in Config ("auth lockout state", NP-FW-NVRAM-001 §3) BEFORE
 * the credential is tested, so cutting power mid-attempt cannot skip the
 * charge.  A successful authentication resets the count to zero.  Once the
 * count reaches NP_UHDR_UNLOCK_FREE_ATTEMPTS, the next attempt is refused
 * (NP_UHDR_ERR_LOCKOUT, no KDF run, nothing charged) until
 *     wait(n) = min(BASE << (n - FREE), MAX)   milliseconds
 * of monotonic uptime have passed since the later of boot and the last
 * attempt.  The device has no RTC backup (CLAUDE.md §4.5), so the wait is
 * counted in uptime: a power cycle restarts the wait rather than ending it.
 *
 * PROVISIONAL (UC-203): the three figures below are choices, not derivations.
 * Nothing derives 5, 30 s or 24 h; NIST SP 800-63B-3 §5.2.2 bounds consecutive
 * failures (at most 100) but does not state these values.  They make an online
 * guess of a short PIN slow; they do not set its security level.  The
 * cryptography reviewer (OI-EMMC2-02) is asked to confirm or replace them.
 * Fail-safe direction: lowering FREE or raising BASE / MAX only strengthens.
 */
#define NP_UHDR_UNLOCK_FREE_ATTEMPTS     5U          /* attempts with no wait     */
#define NP_UHDR_UNLOCK_BACKOFF_BASE_MS   30000U      /* first wait: 30 s          */
#define NP_UHDR_UNLOCK_BACKOFF_MAX_MS    86400000U   /* longest wait: 24 h        */

/* ── Config partition placement (§C.3) ───────────────────────────────────── */

/* UKMD record lives at Config partition byte offset 0x1000.                    */
#define NP_UHDR_UKMD_RECORD_OFFSET  0x1000U

/* Byte-exact record size (see np_ukmd_record_t): asserted at compile time.     */
#define NP_UHDR_UKMD_RECORD_SIZE    192U

#endif /* NP_UHDR_KEY_CONFIG_H */

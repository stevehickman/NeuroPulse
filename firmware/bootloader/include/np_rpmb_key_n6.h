/*
 * NeurOne Bootloader — RPMB key source on the STM32N657: SAES under the DHUK (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-09 to -12)
 * Document: NP-REG-UPG-001 §7.10; docs/human-input/oi-priv-32-rpmb-key-source.md §10 (the manual), §11 (this)
 *
 * The principal moved the main processor from the i.MX RT1062 to the
 * STM32N657 on 2026-12-22. Option A's fused SW_GP2 secret and the DCP key mux
 * went with the RT1062 (np_dcp.c, retired; docs/superseded/README.md). The
 * key is now derived inside the N657's secure AES engine (SAES) under its
 * derived hardware unique key (DHUK), which no software can read (RM0486
 * Rev 5 §48.4.17 p. 2339).
 *
 * ── The construction (REQ-RPMBK-07, unchanged) ─────────────────────────────
 *   K = KBKDF-CTR-CMAC-AES-128(DHUK; "NeurOne.RPMB.1" || 0x00 || masked CID || [256]_32)
 * The software half is np_rpmb_key_derive() (no_std Rust, common/npps-boot,
 * CLAUDE.md §22). It calls back here for each AES-128 block, and each block is
 * one SAES ECB encryption with KEYSEL = DHUK. So the RPMB key is the DHUK's
 * encryption of a fixed, documented input, which is the derivation mode of
 * RM0486 §48.4.17, not the wrapped-key mode of §48.4.14:
 *   - the RPMB MAC is HMAC-SHA256 in software (np_rpmb_hmac_sha256, Rust), so
 *     the key has to reach RAM; a key unwrapped into SAES's key registers
 *     cannot be used for it;
 *   - derivation stores nothing: no wrapped blob to keep (Config is erased by
 *     a factory reset), and no secret to generate and burn at the factory;
 *   - it keeps REQ-RPMBK-07's construction and its vectors as they are.
 * The DHUK depends on the SAES usage context (§48.4.17), so that context is
 * fixed and written down once, below: changing it changes every unit's key.
 *
 * ── Who can derive it: the HDPL seal ───────────────────────────────────────
 * "The generated DHUK with a particular HDPL value cannot be re-generated
 * during later temporal stages" (RM0486 §3.4 p. 184). The bootloader derives
 * the key only at NP_RPMB_KEY_HDPL, and np_rpmb_key_n6_seal() raises the HDPL
 * (BSEC_HDPLCR <- 0x60B166E7, §4.5.21 p. 226) before the application runs, so
 * the application gets a different DHUK and cannot derive the RPMB key. This
 * replaces the RT1062's DCP key-mux lock. The HDPL returns to 0 on bsec_hrst,
 * asserted while the Cortex-M is under reset (§4.5.20 p. 226, §4.3.3 p. 203),
 * so the key can be derived again after a watchdog, software or lockup reset
 * (§14.5.2 pp. 417-418). Exit from Standby is not settled (OI-SEC-06): if the
 * HDPL does not return, the key source refuses, and the seal is still met.
 *
 * The seal does not also set BSEC_LOCKR HKLOCK. No level is named in what we
 * have of its description, so it is taken to shut the hardware key off at every
 * level, and the application may need a key of its own under its
 * own level's DHUK (OI-PRIV-107), and the HDPL already keeps this one from it.
 *
 * ── The level the bootloader expects (BENCH CHECK, OI-SEC-06, UC-430) ──────
 * RM0486 §3.4 calls HDPL 1 the "updatable root of trust"; §4.3.10 p. 210
 * calls level 2 "the OEM signed code ... second stage of the secure boot".
 * Which one this bootloader runs at, as the boot ROM hands over, is not
 * settled by the manual's text. It is the one constant NP_RPMB_KEY_HDPL, and
 * the key source refuses to derive at any other level. Confirm on a closed
 * part (read BSEC_HDPLSR at the bootloader's entry) before release.
 *
 * ── Fail closed (REQ-RPMBK-10, OI-SEC-03) ──────────────────────────────────
 * "When the key is invalid the SAES peripheral uses a default fixed value"
 * (§4.3.15 p. 213). A key derived from that value is known to anyone. So the
 * DHUK is loaded only when BSEC reports the part closed, HVALID = 1 and
 * HKLOCK = 0, and every block is refused when SAES reports a key error (KEIF).
 * Table 12 (§4.3.7 p. 208): the DHUK is unusable in BSEC-open state.
 *
 * ── Development parts (REQ-RPMBK-11, OI-SEC-04) ────────────────────────────
 * An open (development) part has no usable DHUK. Such a part takes its PRF key
 * from a per-unit 128-bit secret the unit drew from its own RNG and wrote once
 * into a BSEC OTP word (the word is not chosen: UC-431). It is never a
 * constant, default or build-time key (REQ-RPMBK-01 (b)). That path:
 *   - exists only in a build with NP_RPMB_DEV_KEY_PATH = 1; the production
 *     build compiles it to a refusal;
 *   - is refused, in every build, on a part BSEC reports closed: the secret
 *     is never even read there;
 *   - gives a different key from the DHUK path, so an eMMC keyed on a
 *     development part is refused by a closed unit (MAC mismatch), and is
 *     never re-keyed (REQ-RPMBK-06): it is scrapped, as §7.10 already says
 *     for a part holding another key.
 *
 * ── When the derived key no longer matches the eMMC (REQ-RPMBK-12) ─────────
 * A confirmed tamper physically clears the RHUK (§4.3.17 p. 213), and an
 * Epoch fuse bump invalidates every earlier DHUK (§4.3.8 p. 210). Either way
 * the derived key differs from the one programmed into the eMMC, whose RPMB
 * key may be write-once (OI-SEC-05, OI-SW02-05). The bootloader then gets a
 * MAC mismatch on every RPMB read, the floor is unreadable, and every image is refused
 * (np_rollback_store_rpmb.c). It never reprograms the part (REQ-RPMBK-06);
 * recovery is the service path of §7.10 (a return to a station, the
 * principal's Q2 (b)), which replaces the eMMC. If a cleared RHUK
 * reads as HVALID = 0 (bench check), it is refused here before any block runs.
 *
 * ── Bench checks the binding's change owes ─────────────────────────────────
 *   - the HDPL at the bootloader's entry on a closed part (above);
 *   - that the DHUK works with KEYSIZE = 128 bits: §48.4.17 lists KEYSIZE in
 *     its context, while ST's HAL comment calls the DHUK "256-bit";
 *   - that the same key comes back after power-on, watchdog and software
 *     resets, and a different one after the seal;
 *   - what the HDPL reads after exit from Standby;
 *   - what HVALID reads after a confirmed tamper.
 *
 * ── Interface (fixed; OI-NVRAM-32 option D builds on it) ───────────────────
 * The device's register binding is not written: it waits on the vendored
 * stm32n657xx.h and stm32n6xx_hal_cryp.h (the platform foundation change), so
 * np_rpmb_key_n6_device_ops() returns NULL and np_rpmb_key_get() fails, as
 * the stub it replaces did (REQ-RPMBK-01 (a)). The binding implements
 * np_rpmb_key_n6_ops_t below with ST's names (CRYP_KEYSEL_HW for the DHUK;
 * the HVALID, HKLOCK, HDPL, KEIF and IPRST fields) and
 * nothing else: every decision is in np_rpmb_key_n6.c, host-tested against a
 * fake (np_bootloader_rpmb_key_tests).
 */
#ifndef NP_RPMB_KEY_N6_H
#define NP_RPMB_KEY_N6_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"

/* The HDPL at which the bootloader derives the RPMB key, taken
 * from RM0486 §3.4 (level 1, "updatable root of trust"). PROVISIONAL (UC-430),
 * BENCH CHECK: §4.3.10 reads differently (header). */
#define NP_RPMB_KEY_HDPL            1U
#define NP_BSEC_HDPL_MAX            3U

/* What BSEC_HDPLCR takes to raise the HDPL by one (RM0486 §4.5.21 p. 226). */
#define NP_BSEC_HDPLCR_INCR         0x60B166E7UL

/* The SAES usage context the DHUK is computed for (RM0486 §48.4.17). Fixed:
 * changing any one changes every unit's RPMB key. The binding sets exactly this,
 * with ST's field names; the field encodings are the vendored header's and are
 * not restated here.
 *     KEYSEL     derived hardware unique key (0x1)
 *     KEYSIZE    128 bits (np_rpmb_key_derive()'s PRF is CMAC-AES-128)
 *     CHMOD      ECB
 *     KMOD       normal key mode (not wrapped, not shared), KSHAREID unused
 *     operation  encryption
 *     access     secure and privileged, from the Cortex-M55 */

/* Development key path (header): 0 in the production build. A build for
 * development parts defines it 1; it is refused on a closed part either way. */
#ifndef NP_RPMB_DEV_KEY_PATH
#define NP_RPMB_DEV_KEY_PATH        0
#endif

/* BSEC's life-cycle state, as the binding decodes BSEC_SR (RM0486 §4). */
typedef enum {
    NP_BSEC_STATE_INVALID = 0,  /* any encoding not recognised: refused */
    NP_BSEC_STATE_OPEN,         /* development: the DHUK is unusable (Table 12) */
    NP_BSEC_STATE_CLOSED        /* production */
} np_bsec_state_t;

/* One read of BSEC's status, decoded by the binding. `hdpl` is the level
 * 0 to 3; the binding returns an error for an encoding it does not know. */
typedef struct {
    np_bsec_state_t state;
    bool hvalid;    /* BSEC_SR HVALID: the hardware key is valid */
    bool hklock;    /* BSEC_LOCKR HKLOCK: the hardware key is locked out */
    uint32_t hdpl;  /* BSEC_HDPLSR, decoded */
} np_bsec_status_t;

/* The register binding. Every function is required (a NULL one is refused).
 * NP_OK means the operation completed and its hardware status says so. */
typedef struct {
    /* BSEC_SR, BSEC_LOCKR, BSEC_HDPLSR. */
    np_status_t (*bsec_read)(void *ctx, np_bsec_status_t *out);
    /* BSEC_HDPLCR <- NP_BSEC_HDPLCR_INCR. */
    void        (*hdpl_increment)(void *ctx);
    /* Reset SAES (IPRST) and wait for it: no key or data left in it. */
    void        (*saes_reset)(void *ctx);
    /* Configure SAES for the DHUK in the usage context above,
     * enable it and wait for KEYVALID. NP_OK only with KEYVALID set. */
    np_status_t (*saes_load_dhuk)(void *ctx);
    /* Development path only: the same context with KEYSEL = software and the
     * 16 bytes written to KEYR. NP_OK only with KEYVALID set. */
    np_status_t (*saes_load_soft_key)(void *ctx, const uint8_t key[16]);
    /* One ECB block, DINR in, DOUTR out, CCF waited for. Not NP_OK on a
     * timeout or a read/write error flag; `out` is then not to be used. */
    np_status_t (*saes_block)(void *ctx, const uint8_t in[16], uint8_t out[16]);
    /* SAES_ISR KEIF: a key error since the key was loaded. */
    bool        (*saes_key_error)(void *ctx);
    /* The eMMC's 16-byte CID, most significant byte first (CID[127:120]
     * first), as the identification read it (REQ-RPMBK-07 (b)). */
    np_status_t (*emmc_cid)(void *ctx, uint8_t cid[16]);
    /* Development path only: the per-unit 16-byte secret from its OTP word. */
    np_status_t (*dev_secret_read)(void *ctx, uint8_t secret[16]);
    void *ctx;
} np_rpmb_key_n6_ops_t;

/* The device's binding: NULL until the platform's vendored ST headers land
 * (np_rpmb_key_n6_unbound.c). */
const np_rpmb_key_n6_ops_t *np_rpmb_key_n6_device_ops(void);

/* The RPMB key, derived under the DHUK (closed part) or, when `allow_dev`
 * and the part is open, under the development secret. NP_OK only with all 32
 * bytes in `key`; anything else is NP_ERR_ROLLBACK_STORE with `key` wiped.
 * SAES is reset on every path out that loaded a key. Refused: NULL ops or any
 * NULL function, a BSEC read error, an HDPL other than NP_RPMB_KEY_HDPL, an
 * invalid BSEC state, HVALID = 0 or HKLOCK = 1 on a closed part, an open part
 * when !allow_dev, a blank development secret, a key that does not load, a
 * key error (KEIF) or block failure at any block, a BSEC status that changed
 * during the derivation, and every refusal of np_rpmb_key_derive(). */
np_status_t np_rpmb_key_n6_derive(const np_rpmb_key_n6_ops_t *ops, bool allow_dev,
                                  uint8_t key[32]);

/* Close the key's level before the hand-over: reset SAES, and raise the HDPL
 * from NP_RPMB_KEY_HDPL to the next level, read back. NP_OK if the HDPL now
 * reads above NP_RPMB_KEY_HDPL (already raised is NP_OK: idempotent); any
 * other outcome is NP_ERR_GENERIC, and the caller does not hand over. */
np_status_t np_rpmb_key_n6_seal(const np_rpmb_key_n6_ops_t *ops);

#endif /* NP_RPMB_KEY_N6_H */

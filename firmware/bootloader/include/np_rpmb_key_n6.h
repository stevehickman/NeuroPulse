/*
 * NeurOne Bootloader — RPMB key source on the STM32N657: SAES under the DHUK (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-09 to -11)
 * Document: NP-REG-UPG-001 §7.10; docs/human-input/oi-priv-32-rpmb-key-source.md §10 (the manual), §11 (this)
 *
 * NOT IN ANY IMAGE YET. np_bootloader is the STM32N657's build and still keeps
 * np_rpmb_key_unbuilt.c, the stub that always fails (REQ-RPMBK-01 (a)). This
 * module is host-tested and compiled for the Cortex-M55; the next part of the
 * bootloader's port links it (OI-FWHUB-55, OI-PRIV-117) and owes the things
 * under "What the port adds" below.
 *
 * The principal moved the main processor from the i.MX RT1062 to the
 * STM32N657 on 2026-12-22. Option A's fused SW_GP2 secret and the DCP key mux
 * (np_dcp.h) belong to the RT1062. On the STM32N657 the key is derived inside
 * the secure AES engine (SAES) under its derived hardware unique key (DHUK),
 * which no software can read (RM0486 Rev 5 §48.4.17 p. 2339).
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
 * (§14.5.2 pp. 417-418). A wake from the chip's Standby skips the boot ROM and
 * may leave the HDPL raised (§9.2 p. 289); firmware must not enter Standby
 * (OI-SEC-06). If it ever did, the level check here refuses: a different key is
 * never derived silently.
 *
 * The seal does not also set BSEC_LOCKR HKLOCK. No level is named in what we
 * have of its description, so it is taken to shut the hardware key off at every
 * level, and the application may need a key of its own under its
 * own level's DHUK (OI-PRIV-107), and the HDPL already keeps this one from it.
 *
 * ── The level the bootloader expects (BENCH CHECK, OI-SEC-06, UC-431) ──────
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
 * An open part is refused in every build: the DHUK is "Unusable" there
 * (Table 12, §4.3.7 p. 208). There is no development key path. Parts are
 * delivered closed (§3.2 p. 183), so a board normally has its DHUK; one without
 * it (reopened, or started in development boot) installs no image, and the host
 * tests cover the logic. Whether one is ever added is OI-SEC-04's.
 *
 * ── What "closed" does NOT mean: the key is secret only on a LOCKED part ────
 * BSEC-closed is not locked. A part in the CLOSED_UNLOCKED life cycle passes
 * the closed check here, and its boot ROM runs a first-stage image even when
 * authentication fails (ST UM3234 Rev 6 Table 3 p. 4, §5.1 p. 35). Anyone who
 * can load an image into such a part can run their own code at this
 * bootloader's level and derive this key; the seal does not help, because their
 * code runs instead of ours. Only CLOSED_LOCKED_PROVD (Table 7 p. 9) stops it,
 * so no unit ships before that lock is blown and read back (OI-SEC-02).
 * An unlocked part is not refused here: bench work needs it, and no check in
 * this code can stop an image that replaces it.
 *
 * ── When the derived key no longer matches the eMMC (REQ-RPMBK-11) ─────────
 * A confirmed tamper physically clears the RHUK (§4.3.17 p. 213), and an
 * Epoch fuse bump invalidates every earlier DHUK (§4.3.8 p. 210). Either way
 * the derived key differs from the one programmed into the eMMC, whose RPMB
 * key may be write-once (OI-SEC-05, OI-SW02-05). The bootloader then gets a
 * MAC mismatch on every RPMB read, the floor is unreadable, and every image is refused
 * (np_rollback_store_rpmb.c). It never reprograms the part (REQ-RPMBK-06);
 * recovery is the service path of §7.10 (a return to a station, the
 * principal's Q2 (b)), which replaces the eMMC. If a cleared RHUK
 * reads as HVALID = 0 (bench check), it is refused here before any block runs.
 * While a confirmed tamper is active the boot ROM does not start the bootloader
 * at all (UM3234 p. 9).
 *
 * ── What the port adds ─────────────────────────────────────────────────────
 *   1. The register binding, np_rpmb_key_n6_ops_t below, on ST's vendored
 *      stm32n657xx.h. Register access only: every decision is in
 *      np_rpmb_key_n6.c.
 *   2. np_rpmb_key_get() (np_rpmb_key.h), one call to np_rpmb_key_n6_derive(),
 *      in place of np_rpmb_key_unbuilt.c.
 *   3. At the hand-over, after the last use of the key: wipe every copy of it
 *      (np_rollback_store_wipe(), then the dead stack), then
 *      np_rpmb_key_n6_seal(), and hand over only on NP_OK (REQ-RPMBK-09 (e)).
 *   4. Room: this and the Rust derivation must fit the bootloader's region in
 *      the STM32N657 linker script. They did not fit the RT1062 image's 48 KiB
 *      (CI, 2026-12-22), which that script replaced.
 *
 * ── Bench checks the port owes, on a closed part ───────────────────────────
 *   - the HDPL at the bootloader's entry (above);
 *   - that the DHUK works with KEYSIZE = 128 bits: §48.4.17 lists KEYSIZE in
 *     its context, while ST's HAL comment calls the DHUK "256-bit";
 *   - that the same key comes back after power-on, watchdog and software
 *     resets, and a different one after the seal;
 *   - what HVALID and HKLOCK read after a tamper and in development boot;
 *   - on a sacrificial part, that the DHUK is the same before and after the
 *     CLOSED_LOCKED_PROVD fuses are blown. The manuals do not say. If it
 *     changes, a unit keyed before the lock refuses every image for life, so
 *     no station procedure is released until this is measured.
 */
#ifndef NP_RPMB_KEY_N6_H
#define NP_RPMB_KEY_N6_H

#include <stdbool.h>
#include <stdint.h>
#include "np_types.h"

/* The HDPL at which the bootloader derives the RPMB key, taken
 * from RM0486 §3.4 (level 1, "updatable root of trust"). PROVISIONAL (UC-431),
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
 *     access     secure and privileged, from the Cortex-M55
 * Two BSEC settings feed the DHUK as well, and the key source refuses unless
 * they read as follows:
 *     epoch      BSEC_EPOCHSELCR selects epoch NP_RPMB_KEY_EPOCH_SEL (§4.3.8 p. 210)
 *     next level BSEC_NEXTHDPLCR INCR is 0 (§4.3.10 p. 211): with any other
 *                value SAES derives for a level above the one the HDPL reads */

/* The epoch the DHUK is derived with: epoch 0, the one the boot ROM always
 * sets. It sets the other only when a fuse asks for it (OTP18[26]
 * ns_epoch_enable, RM0486 Table 18 p. 240), so a key bound to that one would
 * depend on a fuse nothing here needs. */
#define NP_RPMB_KEY_EPOCH_SEL       0U

/* One read of BSEC's status, decoded by the binding. */
typedef struct {
    bool closed;    /* BSEC_SR NVSTATE reads closed; any other value is false.
                     * True on a part that is NOT locked too (header) */
    bool hvalid;    /* BSEC_SR HVALID: the hardware key is valid */
    bool hklock;    /* BSEC_LOCKR HKLOCK: the hardware key is locked out */
    uint32_t hdpl;  /* BSEC_HDPLSR, decoded to 0 to 3; an unknown encoding is a
                     * read error, not a level */
    uint32_t next_hdpl_incr;    /* BSEC_NEXTHDPLCR INCR (NEXTLR in ST's header) */
    uint32_t epoch_sel;         /* BSEC_EPOCHSELCR (EPOCHSELR in ST's header):
                                 * which epoch SAES is given */
} np_bsec_status_t;

/* The register binding. Every function is required (a NULL one is refused).
 * NP_OK means the operation completed and its hardware status says so. */
typedef struct {
    /* BSEC_SR, BSEC_LOCKR, BSEC_HDPLSR, BSEC_NEXTHDPLCR, BSEC_EPOCHSELCR. */
    np_status_t (*bsec_read)(void *ctx, np_bsec_status_t *out);
    /* BSEC_HDPLCR <- NP_BSEC_HDPLCR_INCR. */
    void        (*hdpl_increment)(void *ctx);
    /* Reset SAES (IPRST) and wait for it: no key or data left in it. */
    void        (*saes_reset)(void *ctx);
    /* Configure SAES for the DHUK in the usage context above,
     * enable it and wait for KEYVALID. NP_OK only with KEYVALID set. */
    np_status_t (*saes_load_dhuk)(void *ctx);
    /* One ECB block, DINR in, DOUTR out, CCF waited for. Not NP_OK on a
     * timeout or a read/write error flag; `out` is then not to be used. */
    np_status_t (*saes_block)(void *ctx, const uint8_t in[16], uint8_t out[16]);
    /* SAES_ISR KEIF: a key error since the key was loaded. */
    bool        (*saes_key_error)(void *ctx);
    /* The eMMC's 16-byte CID, most significant byte first (CID[127:120]
     * first), as the identification read it (REQ-RPMBK-07 (b)). */
    np_status_t (*emmc_cid)(void *ctx, uint8_t cid[16]);
    void *ctx;
} np_rpmb_key_n6_ops_t;

/* The RPMB key, derived under the DHUK. NP_OK only with all 32 bytes in `key`;
 * anything else is NP_ERR_ROLLBACK_STORE with `key` wiped, which is
 * np_rpmb_key_get()'s contract. SAES is reset before the key is loaded (the boot
 * ROM may have used it) and on every path out that touched it.
 * Refused: NULL ops or any NULL function, a BSEC read error, an HDPL other than
 * NP_RPMB_KEY_HDPL, a next-level increment other than 0, an epoch selection
 * other than NP_RPMB_KEY_EPOCH_SEL, a part not closed, HVALID = 0, HKLOCK = 1, an
 * unreadable or blank CID, a key that does not load, a key error (KEIF) or failure at any
 * block, and a BSEC status that changed during the derivation. The caller wipes
 * its copy. */
np_status_t np_rpmb_key_n6_derive(const np_rpmb_key_n6_ops_t *ops, uint8_t key[32]);

/* Close the key's level before the hand-over: reset SAES, and raise the HDPL
 * from NP_RPMB_KEY_HDPL to the next level, read back. NP_OK if the HDPL now
 * reads above NP_RPMB_KEY_HDPL (already raised is NP_OK: idempotent); any
 * other outcome is NP_ERR_GENERIC, and the caller does not hand over. */
np_status_t np_rpmb_key_n6_seal(const np_rpmb_key_n6_ops_t *ops);

#endif /* NP_RPMB_KEY_N6_H */

/*
 * NeurOne Bootloader — RPMB key derivation, the software construction (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-07)
 *
 * The principal chose the RPMB key source on 2026-12-20
 * (docs/human-input/oi-priv-32-rpmb-key-source.md §8, Q1 A): a 128-bit TRNG
 * secret fused into the RT1062's SW_GP2, used only inside the DCP, and
 *   K = KDF(SW_GP2; "NeurOne.RPMB.1" || CID with PRV and CRC masked).
 * Q3 puts the derivation's software in no_std Rust beside the RPMB MAC
 * (OI-SW02-01): np_rpmb_key_derive() is common/npps-boot (src/kdf.rs), linked
 * from the same static library as np_rpmb_hmac_sha256(). The DCP call that
 * encrypts one block under the hidden key is register access and stays in C:
 * the caller passes it as `aes128`.
 *
 * The construction (REQ-RPMBK-07): NIST SP 800-108r1 §4.1, the KDF in counter
 * mode, a 32-bit counter first, with CMAC-AES-128 (NIST SP 800-38B, RFC 4493)
 * as the PRF, over the fixed input
 *   "NeurOne.RPMB.1" || 0x00 || masked CID || [256]_32
 * where the masked CID is the 16-byte CID, most significant byte first, with
 * byte 9 (PRV, CID[55:48]) and byte 15 (CRC, CID[7:1] and bit 0) zeroed.
 *
 * NOT CALLED BY THE DEVICE YET. np_rpmb_key_get() (np_rpmb_key.h) stays
 * np_rpmb_key_unbuilt.c, which fails, until three reference-manual points are
 * confirmed (the brief §8: the DCP key-mux lock holds until reset;
 * SW_GP2_RLOCK blocks every software read but leaves the DCP path; SW_GP2 is
 * not wanted by BEE) and the DCP driver exists. --gc-sections drops this
 * function from the image until then.
 */
#ifndef NP_RPMB_KDF_H
#define NP_RPMB_KDF_H

#include <stddef.h>
#include <stdint.h>
#include "np_types.h"
#include "np_rpmb_mac.h"   /* the _Static_asserts on the status values Rust returns */

/* One AES-128 encryption of the 16 bytes at `input` into the 16 bytes at
 * `output` (distinct buffers) under the caller's hidden key; 0 on success,
 * anything else on failure. On the device: the DCP with the OTP key selected. */
typedef int32_t (*np_aes128_block_fn)(void *ctx, const uint8_t *input,
                                      uint8_t *output);

/* The 32-byte RPMB key from the 16-byte CID at `cid`. NP_OK only with the key
 * in `key`. Anything else is NP_ERR_ROLLBACK_STORE: a null callback, CID or
 * key buffer, a CID of all zero or all one bits (what a failed register read
 * returns), or a failed block operation; the 32 bytes at `key` (when non-null)
 * are then wiped (REQ-RPMBK-01 (a)). */
np_status_t np_rpmb_key_derive(np_aes128_block_fn aes128, void *ctx,
                               const uint8_t cid[16], uint8_t key[32]);

/* SHA-256 of `len` bytes at `msg` into the 32 bytes at `digest`, from the same
 * crate. Only the host test calls it, to pin np_sha256() to it (REQ-SW02-23,
 * OI-SW02-04); --gc-sections drops it from the image. */
np_status_t np_npps_sha256(const uint8_t *msg, size_t len, uint8_t digest[32]);

#endif /* NP_RPMB_KDF_H */

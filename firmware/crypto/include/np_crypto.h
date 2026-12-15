/*
 * NeurOne — Shared Cryptographic Primitives
 * Document: NP-SW-001 §9.4
 *
 * Shared static library consumed by:
 *   • firmware/safety_mcu/     (SW-01 Class C — STM32G071 Cortex-M0+)
 *
 * NOTE: firmware/bootloader/ intentionally uses its own self-contained
 * np_signature.c because it links with -nostdlib (Monocypher requires
 * libc symbols unavailable in that context).
 *
 * Resolves OI-SW01-M07-02 (BLOCKING ARM link error):
 *   np_session_sig.c declared np_ed25519_verify extern but no object file
 *   in SAFETY_SOURCES provided the definition.  This library is the definition.
 *
 * IEC 62304 Class C — MISRA C:2012 mandatory for safety MCU consumers.
 * No CPU-specific flags; inherits them from the consuming project's CMakeLists.
 *
 * Algorithms:
 *   SHA-256   FIPS 180-4
 *   SHA-512   FIPS 180-4
 *   CRC-32    IEEE 802.3 (poly 0xEDB88320, reflected)
 *   Ed25519   RFC 8032 §5.1.7 verify-only (no key generation, no signing)
 *
 * SECURITY NOTE:
 *   The Ed25519 implementation contains no secret-dependent branches and
 *   uses a constant-time final comparison (ct_memcmp).  It is suitable for
 *   public-key verification but has NOT been audited against side-channel
 *   attacks.  No signing path is provided; the safety MCU never holds
 *   the manufacturing root private key.
 */

#ifndef NP_CRYPTO_H
#define NP_CRYPTO_H

#include <stdbool.h>
#include <stdint.h>
#include "../../common/include/np_shared_constants.h"

/* ── Size constants ───────────────────────────────────────────────────────── */
/* NP_SHA256_SIZE, NP_SHA512_SIZE, NP_ED25519_PUBKEY_SIZE, NP_ED25519_SIG_SIZE
 * are in np_shared_constants.h, shared with the bootloader and the safety MCU. */

/*
 * Maximum message length accepted by np_ed25519_verify.
 * Session hash (safety MCU): 32 bytes.  Firmware header msg (bootloader): 40 bytes.
 * 256 provides margin without excessive stack allocation in the verifier.
 */
#define NP_CRYPTO_ED25519_MSG_MAX_LEN   256U

/* ── SHA-256 ──────────────────────────────────────────────────────────────── */

/*
 * Compute SHA-256 over `len` bytes of `data`.
 * Result written to `out[NP_SHA256_SIZE]`.
 * When len == 0, data is not dereferenced.
 */
void np_sha256(const uint8_t *data, uint32_t len,
               uint8_t out[NP_SHA256_SIZE]);

/*
 * Incremental SHA-256, for a message too large to hold in RAM at once (the
 * per-person UHDR export, NP-FW-EMMC-002 §C.8.8, whose digest the factory-reset
 * command compares, NP-FW-HUB-001 §4.7.4 step 10).  Same FIPS 180-4 function as
 * np_sha256(); np_sha256() itself is unchanged and does not call these.
 *   np_sha256_init(&c); np_sha256_update(&c, p, n) ...; np_sha256_final(&c, out);
 * A 64-bit byte count, so messages over 4 GiB hash correctly.  `final` zeroes
 * the context.
 */
typedef struct {
    uint32_t h[8];
    uint8_t  buf[64];
    uint32_t fill;          /* bytes in buf, 0..63 */
    uint64_t total;         /* bytes hashed so far */
} np_sha256_ctx_t;

void np_sha256_init(np_sha256_ctx_t *ctx);
void np_sha256_update(np_sha256_ctx_t *ctx, const uint8_t *data, uint32_t len);
void np_sha256_final(np_sha256_ctx_t *ctx, uint8_t out[NP_SHA256_SIZE]);

/* ── SHA-512 ──────────────────────────────────────────────────────────────── */

/*
 * Compute SHA-512 over `len` bytes of `data`.
 * Result written to `out[NP_SHA512_SIZE]`.
 * When len == 0, data is not dereferenced.
 */
void np_sha512(const uint8_t *data, uint32_t len,
               uint8_t out[NP_SHA512_SIZE]);

/* ── CRC-32 (IEEE 802.3) ──────────────────────────────────────────────────── */

/*
 * CRC-32 over `len` bytes of `data`.
 * Poly: 0xEDB88320 (reflected), init: 0xFFFFFFFF, final XOR: 0xFFFFFFFF.
 * CRC-32("") == 0x00000000.  CRC-32("123456789") == 0xCBF43926.
 */
uint32_t np_crc32(const uint8_t *data, uint32_t len);

/* ── Ed25519 verify (RFC 8032 §5.1.7) ────────────────────────────────────── */

/*
 * Verify an Ed25519 signature.
 *
 * Parameters (note order matches np_session_sig.c existing extern):
 *   pubkey   — 32-byte Ed25519 public key (curve point A encoded)
 *   msg      — message bytes; may be NULL when msg_len == 0
 *   msg_len  — message length in bytes; must be <= NP_CRYPTO_ED25519_MSG_MAX_LEN
 *   sig      — 64-byte signature (R || S, little-endian)
 *
 * Returns:
 *   0    — signature valid
 *  -1    — signature invalid, inputs out of range, or a public key of small
 *          order (np_ed25519_pubkey_is_small_order), whatever the signature
 *
 * Constant-time: the final comparison uses ct_memcmp; no branch on secret.
 * Public-key operations are variable-time (standard for Ed25519 verify).
 */
int np_ed25519_verify(const uint8_t *pubkey,
                       const uint8_t *msg, uint32_t msg_len,
                       const uint8_t *sig);

/*
 * True when `pubkey` encodes an Ed25519 point of small order: one of the eight
 * points of order dividing 8, in any of the fourteen encodings Monocypher's
 * decoder accepts.  The all-zero key is one.
 *
 * Why they are refused: crypto_ed25519_check() verifies the cofactored
 * equation [8](S*B - h*A - R) = 0 (Monocypher 4.0.2,
 * crypto_eddsa_check_equation).  When A has order dividing 8, [8]*h*A is the
 * identity whatever h is, so R = S*B is a valid signature of every message
 * under A: anyone can sign anything, with no secret.  No key made from a
 * secret scalar (RFC 8032 §5.1.5) is of small order.  np_ed25519_verify()
 * refuses them, and so do the hub's protocol verifier and pairing table
 * (NP-FW-HUB-001 REQ-FWHUB-76 (b), REQ-FWHUB-94 (f)).
 *
 * Which encodings: the eight points have five y values (1, the identity;
 * p - 1, order 2; 0, the two points of order 4; and the two of order 8).
 * The decoder reads y from the low 255 bits without requiring y < p, and
 * reads bit 255 as the sign of x without refusing a sign on x = 0, so it
 * also accepts 0 and 1 as p and p + 1, each with either sign bit: seven
 * 255-bit values, fourteen encodings, and no other 32 bytes decode to one of
 * the eight points.  The seven are libsodium's has_small_order() list and the
 * bootloader's (np_signature_key_is_small_order; the bootloader keeps its own
 * copy because it does not link this library).
 *
 * Not refused: a key of mixed order (forging under one still needs the
 * discrete logarithm of its order-L part), and 32 bytes that decode to no
 * point (every signature fails under them).  Every entry is compared in full;
 * the key is public, so its timing is not a secret either way.
 */
bool np_ed25519_pubkey_is_small_order(const uint8_t pubkey[NP_ED25519_PUBKEY_SIZE]);

#endif /* NP_CRYPTO_H */

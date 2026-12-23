/*
 * NeurOne Bootloader — RPMB frame MAC, HAL seam (OI-PRIV-32; OI-SW02-01, NP-SW-001 REQ-SW02-16 (e))
 *
 * The RPMB MAC is HMAC-SHA256 (RFC 2104 over FIPS 180-4 SHA-256) under the
 * 32-byte RPMB key, over the 284 bytes of a frame from its data field to its
 * end (np_emmc_rpmb.h). Message authentication is cryptographic under
 * CLAUDE.md §22, so it is written in Rust, once, in the shared core: the
 * device build links np_rpmb_hmac_sha256() from the no_std crate
 * common/npps-boot (feature c-abi, built for thumbv8m.main-none-eabihf by this
 * directory's CMakeLists.txt). The principal chose that on 2026-12-10
 * (OI-SW02-01, option B of
 * docs/human-input/oi-sw02-01-rpmb-mac-in-the-bootloader.md). The factory
 * model of the key-programming step (common/npps-core/src/rpmb_provision.rs)
 * calls the same Rust function, so the factory and the helmet use one MAC.
 *
 * Contract for every implementation:
 *   - NP_OK only with the 32-byte HMAC-SHA256 of `msg` under `key` in `mac`.
 *   - Any other return is an error; the RPMB module then refuses the frame,
 *     and the floor store reports an unreadable floor (every image refused).
 *     The Rust implementation returns NP_ERR_ROLLBACK_STORE for a null
 *     pointer or an impossible length and leaves `mac` untouched.
 *
 * Host tests link an HMAC built on np_signature.c's SHA-256 and checked
 * against RFC 4231's vectors (tests/np_bootloader_rpmb_tests.c); the Rust
 * function is checked against RFC 4231 by the crate's own tests.
 */
#ifndef NP_RPMB_MAC_H
#define NP_RPMB_MAC_H

#include <stddef.h>
#include <stdint.h>
#include "np_types.h"

/* The Rust side writes these two values as integers (common/npps-boot/src/lib.rs,
 * mod status). A renumbering here fails this build instead of silently turning
 * the MAC's error into some other status. */
_Static_assert(NP_OK == 0, "common/npps-boot returns 0 for NP_OK");
_Static_assert(NP_ERR_ROLLBACK_STORE == -18,
               "common/npps-boot returns -18 for NP_ERR_ROLLBACK_STORE");

np_status_t np_rpmb_hmac_sha256(const uint8_t key[32], const uint8_t *msg,
                                size_t len, uint8_t mac[32]);

#endif /* NP_RPMB_MAC_H */

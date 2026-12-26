/*
 * NeurOne Hub Control Program — the fleet's module reference and its per-helmet key (REQ-FWHUB-141; OI-PRIV-123 (7))
 * Document: NP-MOD-ID-001 §4.1, §4.3 (MODID-1); NP-FW-HUB-001 §6.12; OI-PRIV-82 Q5 A
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The fleet names a module by module_ref, never its raw 8-byte UID (ci/shdr/shdr_fleet_schema.sql,
 * MODREF-01): module_ref = HMAC-SHA256(key, module_uid) truncated to 16 bytes (NP-MOD-ID-001 §4.1), under a 32-byte
 * key one helmet holds (OI-PRIV-82 Q5 A: per helmet, not per owner's group, so NP-MOD-ID-001 §4.3's enrolment of a
 * second helmet does not apply).  The keyed hash is Rust, in common/npps-boot (src/module_ref.rs; CLAUDE.md §22),
 * reached through np_module_ref_derive(); this file is the key's store and the one C entry that uses both.
 *
 * THE KEY (NP-MOD-ID-001 §4.3).  32 bytes from the main processor's TRNG (np_warranty_hal_trng_generate(), the seam
 * the warranty token draws from), generated the first time a reference is asked for, and kept in Config as
 * NP_CFG_FILE_MODULE_REF_KEY, REPLICATED.  A factory reset's R-7 zeroes Config, so the next reference asked for draws a
 * new key and every reference after the reset is unrelated to every one before it, with no step of its own.  As for the
 * warranty token, a key is drawn ONLY when the store reports it absent: a read error or a refused record returns that
 * status and writes nothing, since a new key over one that could not be read would give every module on the helmet a
 * second reference and split its history in the fleet.  A draw that fails, or whose 32 bytes are all one value, is
 * refused and nothing is written.  The key never leaves the helmet and is wiped from the stack after each use.
 *
 * NOT CALLED YET.  The hub writes no module table (NP-FW-HUB-001 §6.12), and no hub image links the Rust library: the
 * host tests link its host build, as the bootloader's do.  No caller holds a lock across a first draw; a second task
 * that asks for a reference needs one (np_warranty_token.h, "Concurrency", is the pattern).
 */

#ifndef NP_MODULE_REF_H
#define NP_MODULE_REF_H

#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

#define NP_MODULE_REF_KEY_LEN   32u
#define NP_MODULE_REF_UID_LEN    8u   /* NP_HEXMAP_UID_LEN */
#define NP_MODULE_REF_LEN       16u   /* module_ref BYTEA, octet_length 16 */

/*
 * The module reference of `uid` under the helmet's key, into `out`.
 *   NP_HUB_OK                   out holds the reference
 *   NP_HUB_ERR_INVALID_ARG      a NULL argument
 *   NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY   the stored key could not be read, or was refused: nothing written
 *   NP_HUB_ERR_GENERIC          no key was stored and none could be made: the draw failed or was degenerate, or the
 *                               write failed; the next call tries again
 * On any refusal out is zeroed.
 */
np_hub_status_t np_module_ref_of(const uint8_t uid[NP_MODULE_REF_UID_LEN], uint8_t out[NP_MODULE_REF_LEN]);

/* common/npps-boot (feature c-abi): HMAC-SHA256(key, uid) truncated to 16 bytes into out.  NP_HUB_OK (0), or
 * NP_HUB_ERR_INVALID_ARG (-2) for a NULL pointer, with out untouched. */
extern int32_t np_module_ref_derive(const uint8_t *key, const uint8_t *uid, uint8_t *out);

/* The TRNG seam the warranty token draws from (np_warranty_token.h). */
extern np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len);

#endif /* NP_MODULE_REF_H */

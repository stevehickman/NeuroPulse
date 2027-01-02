/*
 * NeurOne Hub Control Program — the SHDR fleet record's upload order, persisted (REQ-FWHUB-140; OI-PRIV-123 (1))
 * Document: NP-FW-HUB-001 §6.12; docs/reference/data-architecture-detail.md §5.1 (REQ-SHDR-14 (d))
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  np_shdr_record_build() advances the caller's np_shdr_seq_state_t, and the fleet orders a helmet's
 * uploads by the record_seq it gives (REQ-SHDR-14 (d)).  This module is that caller's store: the state lives in Config
 * as NP_CFG_FILE_SHDR_SEQ, REPLICATED, so a torn write leaves the old state or the new one and one lost copy is repaired
 * on first read.  It lives in Config, so R-7 of a factory reset zeroes it (NP-FW-EMMC-002 §B.3), and the new warranty
 * token's first record is record_seq 1, as a new helmet's is.
 *
 * PERSIST BEFORE THE RECORD LEAVES (REQ-FWHUB-140 (b)).  np_shdr_seq_build_persisted() builds the record on a copy of
 * the stored state, commits the copy, and only then hands the record over.  The other order loses data: a record
 * staged with record_seq N+1 whose state was never committed lets the next build send N+1 again for content that has
 * changed since, and the fleet, which keeps one copy per record_seq, drops it as a resend.  A failed commit hands
 * over nothing.
 *
 * AN UNREADABLE STATE IS NOT A NEW HELMET (REQ-FWHUB-140 (c)).  Only NP_HUB_ERR_NOT_PRESENT (no copy ever written)
 * starts from record_seq 1.  A copy that cannot be read, or that every check refuses, builds nothing: starting again
 * at 1 would put every later upload behind the one the fleet already holds, and the fleet ignores an upload older
 * than its newest (REQ-SHDR-14 (d)), so the helmet would stop being updated.  Known gap: both entries lost at once
 * read as NOT_PRESENT and do restart at 1 (np_cfg_store.h says why the store cannot tell the two apart).
 *
 * THE STORED FORM.  NP_SHDR_SEQ_STORE_BYTES, fixed: record_seq (4 bytes, little-endian), then the SHA-256 of the
 * content (until 2026-12-31 the content itself, which outgrew the store's 256-byte record).  A load refuses
 * (NP_HUB_ERR_STORE_INTEGRITY) a record_seq above INTEGER's maximum, and a record_seq of 0 with a digest or above 0
 * without one.  It is device-condition data (a count of the record's changes and a digest of the last),
 * SHDR under CLAUDE.md §5.1, and it bounds no emission, so REQ-LFS-01 does not reach it.
 *
 * NOT CALLED YET: the hub keeps no identity, and the transfer to the app is not built (np_shdr_record.h).
 */

#ifndef NP_SHDR_SEQ_STORE_H
#define NP_SHDR_SEQ_STORE_H

#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"
#include "np_shdr_record.h"

#define NP_SHDR_SEQ_STORE_BYTES (4u + NP_SHA256_SIZE)

/*
 * Read the stored state into *out.
 *   NP_HUB_OK               *out is the last committed state
 *   NP_HUB_ERR_NOT_PRESENT  never committed (a new helmet, or one just reset): *out is zeroed, which is a valid start
 *   anything else           the state is unknown: *out is zeroed and must not be built from
 */
np_hub_status_t np_shdr_seq_load(np_shdr_seq_state_t *out);

/* Persist *s.  NP_HUB_ERR_INVALID_ARG for NULL or a state the load would refuse; otherwise the store's status. */
np_hub_status_t np_shdr_seq_commit(const np_shdr_seq_state_t *s);

/*
 * Load the state, np_shdr_record_build() on a copy, commit the copy, then return the record.
 *   NP_HUB_OK  out[0 .. *len_out) is the record and its state is committed
 *   any other  nothing is handed over: out[0 .. cap) zeroed, *len_out 0, the stored state as it was.  A load that is
 *              neither OK nor NOT_PRESENT, a build refusal, and a failed commit each return their own status.
 */
np_hub_status_t np_shdr_seq_build_persisted(const np_shdr_identity_t *id, const np_shdr_inventory_t *inv, uint8_t *out,
                                            size_t cap, size_t *len_out);

#endif /* NP_SHDR_SEQ_STORE_H */

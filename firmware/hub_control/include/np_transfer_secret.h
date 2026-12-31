/*
 * NeurOne Hub Control Program — the helmet's transfer secret (REQ-FWHUB-145, REQ-FWHUB-146; OI-PRIV-119 (c))
 * Document: NP-FW-HUB-001 §6.13 (c), (d); NP-FW-EMMC-002 §A.7 (2), (9)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The warranty registry keeps SHA-256(e) of a secret e the helmet keeps for its current registration.  A
 * later registration made with the helmet presents e, and the registry marks the earlier registration transferred and
 * removes its owner (REQ-WARR-07).  This module keeps e and at most one pending e', and changes them only in two phases,
 * so the helmet never holds a secret the registry has not taken nor drops one it has:
 *   prepare  names the digest of the current e (zero bytes when there is none) and draws e', or keeps the e' already
 *            pending, so a registration whose answer was lost is retried with the same value;
 *   commit   names the digest of the pending e' and makes it current, once the registry has answered `registered`;
 *   discard  names the digest of the pending e' and drops it, for a registration the owner abandons.
 * Every name is a digest (np_transfer_digest(), common/npps-boot), so the app never needs e' itself.  Who may ask
 * (the admin pairing, by a signed blob on the protocol upload path) is the caller's check, not this module's: the blob
 * and its verifier are not built (NP-FW-HUB-001 §6.13 (c)), so nothing calls these yet.
 *
 * THE HAND-OVER (REQ-FWHUB-146).  A commit that replaces an earlier e is the hub's only sign that its registration
 * changed hands.  The record written by that commit carries a HAND-OVER OWED flag; np_xfer_settle() then empties the
 * module book (np_modref_book_clear(), REQ-FWHUB-143 (d)) and draws a new warranty token (np_warranty_token_renew(),
 * the fleet's era key: the user's ruling of 2026-12-29 on OI-PRIV-119 Q3, T1), and clears the flag only when both
 * have succeeded.  The flag lands with the commit in one write, so a power cut between the commit and either step
 * leaves the step owed, and the next settle (at bring-up, after Config is mounted) does it.
 *
 * WHERE (the user's ruling of 2026-12-29 on OI-PRIV-119 Q1, K).  A factory reset keeps e, so the record lives outside
 * Config, in the retained store (np_retained_store.c, NP-FW-NVRAM-001 §3.6), which defines np_xfer_hal_store_read() and
 * _write().
 *
 * STARTING OVER (REQ-FWHUB-152; the user's ruling of 2026-12-31 on OI-PRIV-127 Q4, S2).  A record both of whose copies
 * were read and refused can never be transferred.  np_xfer_start_over() clears it, so that the next registration is a
 * first one.  The hub cannot know whether that registration will be the same owner's, so it does the hand-over's two
 * steps first, as if it were not.  An earlier registration, if there was one, stays until its own date or until its
 * owner ends it.  Only a command the admin pairing signed may call it; that command is not built (§6.13 (c)).
 *
 * FAILING CLOSED.  One record, written whole: magic "NPXS", version 1, flags, two zero bytes, e (32), e' (32).  A record
 * the store cannot read, or that fails a content check (magic, version, a flag bit not defined, a reserved byte, a
 * secret present whose bytes are all one value, bytes where no secret is, e' equal to e), leaves the state UNKNOWN:
 * every operation refuses with that status and nothing is written, because a new e over one that could not be read
 * would leave the current registration impossible to transfer.  A draw that fails, or is degenerate, or equals e,
 * writes nothing.  A write that fails writes the old record back once and drops the RAM copy, so the next operation
 * reads the store.
 *
 * PRIVACY.  e is a secret about a registration, not about a person: it says nothing of who wears the helmet (SHDR
 * class, CLAUDE.md §5.1).  It is served only to the admin pairing (REQ-FWHUB-145 (e)); e' is never served.
 *
 * CONCURRENCY.  One task (task_protocol_rx, where the blobs arrive) once it is wired; no lock.
 */

#ifndef NP_TRANSFER_SECRET_H
#define NP_TRANSFER_SECRET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

#define NP_XFER_SECRET_LEN      32u
#define NP_XFER_DIGEST_LEN      32u
#define NP_XFER_RECORD_LEN      72u   /* magic 4, version 1, flags 1, reserved 2, e 32, e' 32 */
#define NP_XFER_RECORD_VERSION  1u
#define NP_XFER_FLAG_CURRENT    0x01u /* e is held */
#define NP_XFER_FLAG_PENDING    0x02u /* e' is held */
#define NP_XFER_FLAG_HANDOVER   0x04u /* a commit replaced an earlier e, and its hand-over is owed */

/* Bring-up: read the record.  NP_HUB_OK, or NP_HUB_ERR_NOT_PRESENT for none stored (no registration yet); any other
 * status leaves the state unknown. */
np_hub_status_t np_xfer_boot(void);

/* The digest of the current e, or of the pending e'.  NP_HUB_OK with *out; NP_HUB_ERR_NOT_PRESENT when that secret is
 * not held (out zeroed); the stored status when unknown. */
np_hub_status_t np_xfer_current_digest(uint8_t out[NP_XFER_DIGEST_LEN]);
np_hub_status_t np_xfer_pending_digest(uint8_t out[NP_XFER_DIGEST_LEN]);

/* The current e itself, for the admin pairing's registration (REQ-FWHUB-145 (e)): the caller has checked who asks.
 * Statuses as np_xfer_current_digest().  There is no reader of e'. */
np_hub_status_t np_xfer_current_secret(uint8_t out[NP_XFER_SECRET_LEN]);

/* Prepare (REQ-FWHUB-145 (b)).  `named_current` must be the digest of the current e, or 32 zero bytes when none is
 * held; otherwise NP_HUB_ERR_TOKEN_MISMATCH and nothing is written.  With e' already pending, nothing is drawn or
 * written; otherwise e' is drawn and the record written before this returns.  NP_HUB_OK with the pending e''s digest
 * in *pending_digest_out.  NP_HUB_ERR_GENERIC for a failed or degenerate draw; the store's status for a failed write. */
np_hub_status_t np_xfer_prepare(const uint8_t named_current[NP_XFER_DIGEST_LEN],
                                uint8_t pending_digest_out[NP_XFER_DIGEST_LEN]);

/* Commit (REQ-FWHUB-145 (c)).  `named_pending` must be the pending e''s digest; otherwise (or with none pending)
 * NP_HUB_ERR_TOKEN_MISMATCH and nothing is written.  e' becomes current with nothing pending, in one write that also
 * sets HAND-OVER OWED when an earlier e was replaced.  *replaced_out (if not NULL) says whether one was.  The caller
 * then calls np_xfer_settle(). */
np_hub_status_t np_xfer_commit(const uint8_t named_pending[NP_XFER_DIGEST_LEN], bool *replaced_out);

/* Discard (REQ-FWHUB-145 (d)).  `named_pending` must be the pending e''s digest; otherwise NP_HUB_ERR_TOKEN_MISMATCH. */
np_hub_status_t np_xfer_discard(const uint8_t named_pending[NP_XFER_DIGEST_LEN]);

/* The hand-over owed by a commit that replaced an earlier e (REQ-FWHUB-146): with HAND-OVER OWED set, empty the module
 * book and renew the warranty token, then clear the flag.  NP_HUB_OK when nothing is owed or both steps succeeded and
 * the flag was cleared; otherwise the first failing step's status, and the flag stays set for the next settle.  Call
 * after np_xfer_commit() and at bring-up once Config is mounted. */
np_hub_status_t np_xfer_settle(void);

/* Start over (REQ-FWHUB-152): empty the module book, renew the warranty token, then clear the record.  Only for a record
 * the store reports as NP_HUB_ERR_STORE_INTEGRITY; otherwise nothing is done, and the return is
 * NP_HUB_ERR_TOKEN_MISMATCH (there is a readable record, or none) or the store's status (unknown for now).  A failed step
 * returns its status with the record still unreadable, so the command can be sent again.  A record that opened but failed
 * a content check is not cleared: a later firmware may have written it. */
np_hub_status_t np_xfer_start_over(void);

/* ── Seams ───────────────────────────────────────────────────────────────────── */

/* The retained store (np_retained_store.c).  Read: NP_HUB_OK with exactly `len`
 * bytes, NP_HUB_ERR_NOT_PRESENT when never written, NP_HUB_ERR_STORE_IO or NP_HUB_ERR_STORE_INTEGRITY.  Write: the whole
 * record, NP_HUB_OK only once it is durable. */
extern np_hub_status_t np_xfer_hal_store_read(uint8_t *buf, size_t len);
extern np_hub_status_t np_xfer_hal_store_write(const uint8_t *buf, size_t len);
/* Clear a record that neither copy of can be opened, and no other (np_retained_discard()). */
extern np_hub_status_t np_xfer_hal_store_discard(void);

/* common/npps-boot (feature c-abi): SHA-256 of the 32 bytes at secret into out.  0, or -2 for a NULL pointer. */
extern int32_t np_transfer_digest(const uint8_t *secret, uint8_t *out);

/* The TRNG seam the warranty token draws from (np_warranty_token.h). */
extern np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len);

#endif /* NP_TRANSFER_SECRET_H */

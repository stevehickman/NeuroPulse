/*
 * NeurOne Hub Control Program — the retained store: what a factory reset leaves alone (REQ-FWHUB-148; OI-PRIV-127)
 * Document: NP-FW-NVRAM-001 §3.6
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  R-7 wipes Config, and the factory region of OI-RESET-07 is written once.  A value that must outlive a
 * reset and still change in the field is kept here and nowhere else.
 *
 * ONLY NAMED RECORDS.  np_retained_id_t is the whole list: one row each in np_retained_store.c, with one length and one
 * owning file.  There is no write by address and no spare record, because a reset that left anything else behind would
 * be no reset.  Nothing about a person may be kept here (CLAUDE.md §5.1).  scripts/check-retained-store.ts fails when a
 * record, a writer or an owner's include is added without being admitted there by name.
 *
 * TWO COPIES.  Each record has two slots.  A slot is NP_RETAINED_SLOT_LEN bytes: a clear header (magic "NPRT", format,
 * record id, payload length, generation; little-endian), the sealed payload, then zeros.  The header is authenticated by
 * the seal.  Both copies of one write carry the same generation, one above the last.
 *   Write: the slot that does not hold the current record goes first, each slot is read back and opened before the next
 *          is touched, and NP_HUB_OK means both hold the new record.  So a power cut at any point leaves at least one
 *          whole copy, the old record or the new one.
 *   Read:  the valid copy with the higher generation; the other is then rewritten from it if it differs.  A repair that
 *          fails does not fail the read and is tried again at the next one.
 *
 * WHEN NEITHER COPY IS VALID, the status says why:
 *   NP_HUB_ERR_NOT_PRESENT      a slot was never written and none was unreadable.  The other slot, if damaged, is a
 *                               first write that a power cut tore: a finished write leaves no slot blank;
 *   NP_HUB_ERR_STORE_IO         a slot could not be read, so what it holds is unknown;
 *   NP_HUB_ERR_STORE_INTEGRITY  both slots were read and both refused.
 * Only the first is an absence.  A write is refused with the same status in the other two, so an unreadable record is
 * never written over except by STARTING OVER, below.  A write is also refused, with
 * NP_HUB_ERR_STORE_IO, while one copy is valid and the other cannot be read: the next read repairs it or shows it dead.
 *
 * WHERE AND UNDER WHAT KEY (the user's rulings of 2026-12-31 on OI-PRIV-127, Q1 A and Q2 K1).  The seams are
 * firmware/platform/src/np_platform_retained.c: a partition of its own that no reset step names (np_config.h), and
 * AES-256-GCM under a key only this helmet can make (np_app_key.h).
 *
 * STARTING OVER (Q4 S2).  np_retained_discard() clears a record both of whose copies were read and refused, and nothing
 * else.  Only the owner's signed command may lead to it (np_xfer_start_over()).
 *
 * CONCURRENCY.  One task (task_protocol_rx, with the transfer secret); no lock.
 */

#ifndef NP_RETAINED_STORE_H
#define NP_RETAINED_STORE_H

#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

/* The records.  Adding one is a decision: NP-FW-NVRAM-001 §3.6, then scripts/check-retained-store.ts. */
typedef enum {
    NP_RETAINED_TRANSFER_SECRET = 0,   /* np_transfer_secret.c (REQ-FWHUB-145 (f)) */
    NP_RETAINED_COUNT
} np_retained_id_t;

#define NP_RETAINED_SLOTS          2u
#define NP_RETAINED_SLOT_LEN       512u   /* one eMMC sector, the least the medium writes */
#define NP_RETAINED_HEADER_LEN     12u    /* magic 4, format 1, id 1, length 2, generation 4 */
#define NP_RETAINED_FORMAT         1u
#define NP_RETAINED_SEAL_OVERHEAD  28u    /* AES-256-GCM's 12-byte nonce and 16-byte tag, as elsewhere on the hub */
#define NP_RETAINED_PAYLOAD_MAX    (NP_RETAINED_SLOT_LEN - NP_RETAINED_HEADER_LEN - NP_RETAINED_SEAL_OVERHEAD)

/* Read record `id` into buf.  `len` must be the record's own length.  NP_HUB_OK, NP_HUB_ERR_INVALID_ARG, or a status
 * above, with buf zeroed on every failure. */
np_hub_status_t np_retained_read(np_retained_id_t id, uint8_t *buf, size_t len);

/* Replace record `id`.  NP_HUB_OK only once both copies hold it and were read back.  On any failure the record is the
 * old one or the new one, and the caller must read it to know which. */
np_hub_status_t np_retained_write(np_retained_id_t id, const uint8_t *buf, size_t len);

/* Clear a record that is NP_HUB_ERR_STORE_INTEGRITY, so that it reads as never written.  NP_HUB_OK once it does; a power
 * cut leaves it unreadable still, or cleared.  Any other record is left alone: NP_HUB_ERR_INVALID_ARG for one that reads
 * or was never written, NP_HUB_ERR_STORE_IO while a copy cannot be read. */
np_hub_status_t np_retained_discard(np_retained_id_t id);

/* ── Seams ───────────────────────────────────────────────────────────────────── */

/* The medium.  Read: NP_HUB_OK with the whole slot, or NP_HUB_ERR_STORE_IO; a slot never written reads as all
 * zeros or all ones.  Write: the whole slot, NP_HUB_OK only once it is durable.  The two slots of one record must not
 * share a unit that one interrupted write can damage. */
extern np_hub_status_t np_retained_hal_slot_read(np_retained_id_t id, unsigned slot, uint8_t buf[NP_RETAINED_SLOT_LEN]);
extern np_hub_status_t np_retained_hal_slot_write(np_retained_id_t id, unsigned slot,
                                                  const uint8_t buf[NP_RETAINED_SLOT_LEN]);

/* The seal: authenticated encryption of `len` bytes, with the header as associated data.  `sealed` is
 * len + NP_RETAINED_SEAL_OVERHEAD bytes.  Open: NP_HUB_OK with pt only when it authenticates,
 * NP_HUB_ERR_STORE_INTEGRITY when it does not, and any other status when the key is not available, which says nothing
 * about the record. */
extern np_hub_status_t np_retained_hal_seal(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *pt, size_t len,
                                            uint8_t *sealed);
extern np_hub_status_t np_retained_hal_open(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *sealed,
                                            size_t len, uint8_t *pt);

#endif /* NP_RETAINED_STORE_H */

/*
 * NeurOne Hub Control Program — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; OI-FLEET-02)
 * Document: NP-FW-HUB-001 §6.12; docs/reference/data-architecture-detail.md §5.1 (REQ-SHDR-14 (d), REQ-SHDR-21)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The bytes the hub stages for the fleet.  The phone uploads them unread (REQ-SHDR-03 (c)) and the
 * fleet ingest (infra/fleet/ingest/src/record.rs) turns them into rows of the SHDR fleet schema, revision K
 * (ci/shdr/shdr_fleet_schema.sql).  The record names the schema's tables and columns by number, in the schema's
 * types, and carries no token, no time and no row id.
 *
 * THE LAYOUT (§6.12).  Big-endian throughout, no padding, no alignment.
 *   header   'N' 'P' 'S' 'R', the format (1), the schema revision ('K'), the section count, a zero byte
 *   section  the table's number (1 byte), its row count (2 bytes), its rows.  Ascending table number, each table at
 *            most once; the first is devices (1), with exactly one row
 *   row      its field count (1 byte), then its fields in ascending column number, each a column number (1 byte)
 *            and the value
 *   values   INTEGER: 4 bytes, two's complement.  VARCHAR(n): a length byte (0 to n), then that many bytes, each
 *            printable ASCII (0x20 to 0x7E).  DATE: the year (2 bytes, 1 to 9999), then the month (1 to 12); the
 *            day is the first, because every date column is month-granular
 *   Nothing follows the last section.
 *
 * WHAT IT WRITES (REQ-FWHUB-126, REQ-FWHUB-127, REQ-FWHUB-142): only what the hub keeps.
 *   devices (1), one row          1 device_model, 2 hw_revision, 3 manufacture_date, 4 factory_id: the helmet's
 *                                 identity, from the caller.  5 record_seq: the upload order, advanced by the
 *                                 builder only when the record's content changes (np_shdr_seq_state_t)
 *   accessory_port_auth (10),     1 accessory_slot, 2 auth_failed: one row for EVERY slot, 0 to 18, so a row says
 *   19 rows                       nothing about which accessories are used; the verdicts are np_port_auth's, and
 *                                 the section is left out while they are unknown.  The builder does not write it yet
 *                                 (NP_SHDR_REC_PORTS_WIRED); the encoder does
 * Nothing else.  The consumable counts are counts of use: since schema revision J they stay on the helmet, coarsened
 * into rated-life buckets once those are chosen, and exact only from helmets in the characterisation window
 * (OI-PRIV-82 Q4 A, Q4a A; OI-PRIV-123), so the record has no consumable_counts section.  Since revision J it
 * carries no count of use at all: the session count and the USB-C insertion count that ordered a helmet's uploads
 * until revision I are replaced by record_seq (OI-PRIV-123 (1), the user, 2026-12-25), which counts changes of the
 * record's content, never sessions or dockings.  devices 6 and 7 have no source in the hub.  The per-module totals (§6.11) have
 * no column in revision K's general tables for most of what they hold, so none is written, and none of the fields written here is
 * one the general-SHDR content gate decides (np_shdr_content.h, §6.11.1); a field taken from those totals is
 * admitted through np_sc_admit() first.
 *
 * WHAT IT CANNOT WRITE.  id, warranty_token and the month anchors (last_seen_month, ingest_month) have no column
 * number (§6.12), and the encoder takes no table or column number from its caller: every number it writes is one
 * of the constants below.  The token is the upload's header, so a record cannot file itself under another helmet
 * (REQ-SHDR-14 (g)); the batch writes its own month, and the hub has no clock.
 *
 * ALL OR NOTHING.  A count above 2,147,483,647 (INTEGER is signed) is never wrapped, and a string longer than its
 * column or with a byte outside printable ASCII is never cut short: the whole record is refused.  So is an empty
 * or missing identity string (the four identity columns are required), a month outside 1 to 12, a year outside
 * 1 to 9999, and a buffer the record does not fit.  A refused call leaves the buffer zeroed and the length 0.
 *
 * NOT CALLED YET.  The hub keeps no identity (model, hardware revision, manufacture month, factory), and every record
 * needs it (the identity columns are required).  So the builder takes it, and the sequence state, from its caller and
 * answers NP_HUB_ERR_NOT_PRESENT without them; np_shdr_seq_store.h keeps the state in Config (REQ-FWHUB-140) and is the
 * caller to use.  The transfer to the app is not built (NP-FW-HUB-001 §2.5).
 *
 * RAM.  No state of its own.  The encoder is a pure function of its arguments; the builder reads and advances the
 * caller's sequence state and then encodes. *
 * Pure C, host-testable (np_shdr_record_tests).
 */

#ifndef NP_SHDR_RECORD_H
#define NP_SHDR_RECORD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

/* ── The record (§6.12) ───────────────────────────────────────────────────── */

#define NP_SHDR_REC_FORMAT                 1u    /* this layout; a change to it is a new number */
#define NP_SHDR_REC_SCHEMA                 'K'   /* the schema revision whose column numbers the record uses */

/* ── Tables, by their number in schema revision K ─────────────────────────── */

#define NP_SHDR_TABLE_DEVICES              1u

/* devices: column numbers.  6 factory_reset_count and 7 device_transferred have no source in the hub and are never
 * written. */
#define NP_SHDR_DEVICES_DEVICE_MODEL            1u   /* VARCHAR(32), required */
#define NP_SHDR_DEVICES_HW_REVISION             2u   /* VARCHAR(16), required */
#define NP_SHDR_DEVICES_MANUFACTURE_DATE        3u   /* DATE, required */
#define NP_SHDR_DEVICES_FACTORY_ID              4u   /* VARCHAR(16), required */
#define NP_SHDR_DEVICES_RECORD_SEQ              5u   /* INTEGER, 1 to NP_SHDR_INTEGER_MAX, required */

#define NP_SHDR_TABLE_ACCESSORY_PORT_AUTH  10u   /* one row per accessory slot, every slot (REQ-FWHUB-142) */
#define NP_SHDR_PORT_AUTH_ACCESSORY_SLOT        1u   /* SMALLINT, required: the hub's slot number */
#define NP_SHDR_PORT_AUTH_AUTH_FAILED           2u   /* BOOLEAN: the slot's most recent authentication failed */
#define NP_SHDR_PORT_SLOTS                 19u   /* NP_HUB_SLOT_MAX: a row for each of slots 0 to 18 */

/* Whether the builder writes accessory_port_auth (REQ-FWHUB-142 (d)).  0: NOT YET.  The section's 19 rows stage at the
 * fleet ingest as 2,783 bytes of JSON, three of its 1 KiB padding buckets (UC-097, REQ-SHDR-14 (e)), so a record with
 * the section and one without would be told apart by their staged length.  Until the staging is settled (OI-PRIV-123
 * (6), put to the user 2026-12-26) the encoder can write the section and the builder does not ask for it. */
#define NP_SHDR_REC_PORTS_WIRED            0

/* ── Value limits: the schema's, not the hub's ─────────────────────────────── */

#define NP_SHDR_DEVICE_MODEL_MAX_LEN   32u           /* VARCHAR(32) */
#define NP_SHDR_HW_REVISION_MAX_LEN    16u           /* VARCHAR(16) */
#define NP_SHDR_FACTORY_ID_MAX_LEN     16u           /* VARCHAR(16) */
#define NP_SHDR_YEAR_MIN               1u            /* DATE: §6.12 */
#define NP_SHDR_YEAR_MAX               9999u
#define NP_SHDR_MONTH_MIN              1u
#define NP_SHDR_MONTH_MAX              12u
#define NP_SHDR_INTEGER_MAX            2147483647u   /* INTEGER is signed 32-bit */

/* The longest record: every identity string at its column's length, and the slots' verdicts known.  A buffer this
 * long always fits (np_shdr_record_tests checks that the longest record is exactly this long). */
#define NP_SHDR_REC_MAX_LEN                                                         \
    (8u                                       /* header */                          \
     + 3u + 1u                                /* devices: section; the row */       \
     + 2u + NP_SHDR_DEVICE_MODEL_MAX_LEN      /* column, length, text */            \
     + 2u + NP_SHDR_HW_REVISION_MAX_LEN                                             \
     + 1u + 3u                                /* column, year, month */             \
     + 2u + NP_SHDR_FACTORY_ID_MAX_LEN                                              \
     + 1u + 4u                                /* record_seq */                      \
     + 3u                                     /* accessory_port_auth: section */    \
     + NP_SHDR_PORT_SLOTS * (1u + 3u + 2u))   /* each row: count; slot; failed */

/* ── What the record is written from ───────────────────────────────────────── */

typedef struct {
    const char *device_model;       /* 1 to 32 printable ASCII, NUL-terminated */
    const char *hw_revision;        /* 1 to 16 */
    uint16_t    manufacture_year;   /* 1 to 9999 */
    uint8_t     manufacture_month;  /* 1 to 12 */
    const char *factory_id;         /* 1 to 16 */
} np_shdr_identity_t;

typedef struct {
    np_shdr_identity_t identity;
    uint32_t record_seq;            /* 1 to NP_SHDR_INTEGER_MAX */
    bool     ports_known;           /* false: no accessory_port_auth section (REQ-FWHUB-142 (c)) */
    uint32_t port_failed_mask;      /* bit s: slot s's last authentication failed; no bit at or above 19 */
} np_shdr_snapshot_t;

/*
 * The upload order's state (REQ-FWHUB-126 (e); OI-PRIV-123 (1)): the record_seq of the last record built, and that
 * record's content with record_seq left out.  The caller keeps it, and the builder advances it: by one exactly when
 * the content differs from the last record's, never otherwise.  A zeroed state is a helmet that has built no record,
 * and its first record_seq is 1.  The caller persists it with the helmet's Config and zeroes it at factory reset,
 * when the warranty token changes too: np_shdr_seq_store.h (REQ-FWHUB-140).
 */
typedef struct {
    uint32_t record_seq;                     /* 0: no record built yet */
    uint16_t content_len;
    uint8_t  content[NP_SHDR_REC_MAX_LEN];   /* the last record, with its record_seq field written as 0 */
} np_shdr_seq_state_t;

/*
 * Encode a snapshot as one record.  Pure: no state, no store read.
 *   NP_HUB_OK                   out[0 .. *len_out) is the record
 *   NP_HUB_ERR_INVALID_ARG      a NULL argument, or a value the record cannot carry exactly: a NULL or empty
 *                               identity string, one longer than its column or with a byte outside 0x20 to 0x7E,
 *                               a year outside 1 to 9999, a month outside 1 to 12, or a record_seq of 0 or
 *                               above NP_SHDR_INTEGER_MAX
 *   NP_HUB_ERR_PARAMS_TOO_LONG  cap is shorter than the record (the status np_transport gives a buffer smaller
 *                               than the blob it would receive)
 * On any refusal *len_out is 0 (when len_out is not NULL) and out[0 .. cap) is zeroed (when out is not NULL).
 * Nothing is ever truncated or wrapped.  The strings must not lie inside out.
 */
np_hub_status_t np_shdr_record_encode(const np_shdr_snapshot_t *s, uint8_t *out, size_t cap, size_t *len_out);

/*
 * Build the record from the caller's identity and sequence state, then np_shdr_record_encode() it.
 *   - record_seq (REQ-FWHUB-126 (e)): the record's content is encoded with record_seq written as 0 and compared with
 *     seq->content.  If it differs, or seq holds no record yet, record_seq is seq->record_seq + 1; if it is the same,
 *     record_seq is seq->record_seq unchanged, so an unchanged helmet sends the same number and the fleet keeps one
 *     copy (REQ-SHDR-14 (d)).  seq is updated only when the record is built; any refusal leaves it as it was.  A
 *     sequence that would pass NP_SHDR_INTEGER_MAX is refused (NP_HUB_ERR_INVALID_ARG), never wrapped.
 *   - no session count, no USB-C insertion count and no consumable count: counts of use stay on the helmet
 *     (OI-PRIV-82 Q4 A, Q4a A; REQ-FWHUB-127).
 *   - the identity from the caller, because the hub keeps none.  id or seq NULL: NP_HUB_ERR_NOT_PRESENT and nothing
 *     is built.
 *   - the slots' verdicts from np_port_auth_get() (REQ-FWHUB-142): known, a row for every slot; unknown, no section.
 *     Only once NP_SHDR_REC_PORTS_WIRED is 1; until then no section.
 * Every refusal leaves *len_out 0 and out[0 .. cap) zeroed, as np_shdr_record_encode() does.
 */
np_hub_status_t np_shdr_record_build(const np_shdr_identity_t *id, np_shdr_seq_state_t *seq,
                                     uint8_t *out, size_t cap, size_t *len_out);

#endif /* NP_SHDR_RECORD_H */

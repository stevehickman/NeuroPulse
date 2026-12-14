/*
 * NeurOne Hub Control Program — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; OI-FLEET-02)
 * Document: NP-FW-HUB-001 §6.12; docs/reference/data-architecture-detail.md §5.1 (REQ-SHDR-14 (d), REQ-SHDR-21)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * WHAT IT IS.  The bytes the hub stages for the fleet.  The phone uploads them unread (REQ-SHDR-03 (c)) and the
 * fleet ingest (infra/fleet/ingest/src/record.rs) turns them into rows of the SHDR fleet schema, revision G
 * (ci/shdr/shdr_fleet_schema.sql).  The record names the schema's tables and columns by number, in the schema's
 * types, and carries no token, no time and no row id.
 *
 * THE LAYOUT (§6.12).  Big-endian throughout, no padding, no alignment.
 *   header   'N' 'P' 'S' 'R', the format (1), the schema revision ('G'), the section count, a zero byte
 *   section  the table's number (1 byte), its row count (2 bytes), its rows.  Ascending table number, each table at
 *            most once; the first is devices (1), with exactly one row
 *   row      its field count (1 byte), then its fields in ascending column number, each a column number (1 byte)
 *            and the value
 *   values   INTEGER: 4 bytes, two's complement.  VARCHAR(n): a length byte (0 to n), then that many bytes, each
 *            printable ASCII (0x20 to 0x7E).  DATE: the year (2 bytes, 1 to 9999), then the month (1 to 12); the
 *            day is the first, because every date column is month-granular
 *   Nothing follows the last section.
 *
 * WHAT IT WRITES (REQ-FWHUB-126, REQ-FWHUB-127): only what the hub keeps.
 *   devices (1), one row          1 device_model, 2 hw_revision, 3 manufacture_date, 4 factory_id: the helmet's
 *                                 identity, from the caller.  5 session_count: np_log_session_count().
 *                                 6 usb_c_insertion_count: from the caller
 *   consumable_counts (15), one   1 electrode_tip_sessions ← kind 1 (electrode hydrogel)
 *   row, from np_cons_read()      2 vns_pad_sessions       ← kind 2 (VNS clip pads)
 *                                 3 intranasal_sleeve_uses ← kind 0 (intranasal sleeves)
 *                                 4 audio_cup_sessions     ← kind 3 (audio cup foam)
 * Nothing else.  The hub does not count audio_cup_mesh_sessions (consumable_counts 5), so it is never written and
 * the schema's default makes it 0.  devices 7 to 9 have no source in the hub.  The per-module totals (§6.11) have
 * no column in revision G for most of what they hold, so none is written, and none of the fields written here is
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
 * 1 to 9999, and a buffer the record does not fit.  A refused call leaves the buffer zeroed and the length 0.  A
 * consumables record the hub cannot read leaves the whole consumable_counts table out, never sent as zeros: the
 * fleet would read zeros as parts just replaced, and a missing table leaves its last row standing (§6.12, the
 * snapshot kind).
 *
 * NOT CALLED YET.  The hub keeps no identity (model, hardware revision, manufacture month, factory) and no USB-C
 * insertion count, and every record must carry both (the identity columns are required; the insertion count orders
 * a helmet's uploads, REQ-SHDR-14 (d)).  So the builder takes them from its caller and answers
 * NP_HUB_ERR_NOT_PRESENT without them, and the transfer to the app is not built (NP-FW-HUB-001 §2.5).
 *
 * RAM.  No state.  The encoder is a pure function of its arguments; the builder reads two stores through their
 * own modules and then encodes.
 *
 * Pure C, host-testable (np_shdr_record_tests).
 */

#ifndef NP_SHDR_RECORD_H
#define NP_SHDR_RECORD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_consumables.h"   /* NP_CONS_KIND_COUNT: the hub's consumable kinds */
#include "np_hub_types.h"

/* ── The record (§6.12) ───────────────────────────────────────────────────── */

#define NP_SHDR_REC_FORMAT                 1u    /* this layout; a change to it is a new number */
#define NP_SHDR_REC_SCHEMA                 'G'   /* the schema revision whose column numbers the record uses */

/* ── Tables, by their number in schema revision G ─────────────────────────── */

#define NP_SHDR_TABLE_DEVICES              1u
#define NP_SHDR_TABLE_CONSUMABLE_COUNTS    15u

/* devices: column numbers.  7 supercap_cycle_count, 8 factory_reset_count and 9 device_transferred have no source
 * in the hub and are never written. */
#define NP_SHDR_DEVICES_DEVICE_MODEL            1u   /* VARCHAR(32), required */
#define NP_SHDR_DEVICES_HW_REVISION             2u   /* VARCHAR(16), required */
#define NP_SHDR_DEVICES_MANUFACTURE_DATE        3u   /* DATE, required */
#define NP_SHDR_DEVICES_FACTORY_ID              4u   /* VARCHAR(16), required */
#define NP_SHDR_DEVICES_SESSION_COUNT           5u   /* INTEGER */
#define NP_SHDR_DEVICES_USB_C_INSERTION_COUNT   6u   /* INTEGER */

/* consumable_counts: column numbers, each INTEGER. */
#define NP_SHDR_CONSUMABLES_ELECTRODE_TIP_SESSIONS   1u   /* ← kind 1, electrode hydrogel */
#define NP_SHDR_CONSUMABLES_VNS_PAD_SESSIONS         2u   /* ← kind 2, VNS clip pads */
#define NP_SHDR_CONSUMABLES_INTRANASAL_SLEEVE_USES   3u   /* ← kind 0, intranasal sleeves */
#define NP_SHDR_CONSUMABLES_AUDIO_CUP_SESSIONS       4u   /* ← kind 3, audio cup foam */
#define NP_SHDR_CONSUMABLES_AUDIO_CUP_MESH_SESSIONS  5u   /* not counted by the hub: never written */

/* ── Value limits: the schema's, not the hub's ─────────────────────────────── */

#define NP_SHDR_DEVICE_MODEL_MAX_LEN   32u           /* VARCHAR(32) */
#define NP_SHDR_HW_REVISION_MAX_LEN    16u           /* VARCHAR(16) */
#define NP_SHDR_FACTORY_ID_MAX_LEN     16u           /* VARCHAR(16) */
#define NP_SHDR_YEAR_MIN               1u            /* DATE: §6.12 */
#define NP_SHDR_YEAR_MAX               9999u
#define NP_SHDR_MONTH_MIN              1u
#define NP_SHDR_MONTH_MAX              12u
#define NP_SHDR_INTEGER_MAX            2147483647u   /* INTEGER is signed 32-bit */

/* The longest record: every identity string at its column's length, and the consumables known.  A buffer this
 * long always fits (np_shdr_record_tests checks that the longest record is exactly this long). */
#define NP_SHDR_REC_MAX_LEN                                                         \
    (8u                                       /* header */                          \
     + 3u + 1u                                /* devices: section; the row */       \
     + 2u + NP_SHDR_DEVICE_MODEL_MAX_LEN      /* column, length, text */            \
     + 2u + NP_SHDR_HW_REVISION_MAX_LEN                                             \
     + 1u + 3u                                /* column, year, month */             \
     + 2u + NP_SHDR_FACTORY_ID_MAX_LEN                                              \
     + 2u * (1u + 4u)                         /* session_count, insertions */       \
     + 3u + 1u + 4u * (1u + 4u))              /* consumable_counts: four counts */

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
    uint32_t session_count;
    uint32_t usb_c_insertion_count;
    bool     consumables_known;                 /* false: the consumable_counts section is left out entirely */
    uint32_t consumables[NP_CONS_KIND_COUNT];   /* the hub's kind order (np_consumables.h): 0 sleeves,
                                                   1 hydrogel, 2 VNS pads, 3 audio foam */
} np_shdr_snapshot_t;

/*
 * Encode a snapshot as one record.  Pure: no state, no store read.
 *   NP_HUB_OK                   out[0 .. *len_out) is the record
 *   NP_HUB_ERR_INVALID_ARG      a NULL argument, or a value the record cannot carry exactly: a NULL or empty
 *                               identity string, one longer than its column or with a byte outside 0x20 to 0x7E,
 *                               a year outside 1 to 9999, a month outside 1 to 12, or a count it writes above
 *                               NP_SHDR_INTEGER_MAX (the consumable counts only when consumables_known)
 *   NP_HUB_ERR_PARAMS_TOO_LONG  cap is shorter than the record (the status np_transport gives a buffer smaller
 *                               than the blob it would receive)
 * On any refusal *len_out is 0 (when len_out is not NULL) and out[0 .. cap) is zeroed (when out is not NULL).
 * Nothing is ever truncated or wrapped.  The strings must not lie inside out.
 */
np_hub_status_t np_shdr_record_encode(const np_shdr_snapshot_t *s, uint8_t *out, size_t cap, size_t *len_out);

/*
 * Build the record from what the hub keeps, then np_shdr_record_encode() it.
 *   - session_count from np_log_session_count(), the count in force (REQ-FWHUB-123 (b)): the larger of the
 *     Config record and the copy beside the SHDR log, as np_log_init() seeded it at bring-up, so the builder
 *     runs after bring-up.  Never the Config record alone (np_session_count_load()), which lags after a failed
 *     save, because a wrong count would misorder the helmet's uploads (REQ-SHDR-14 (d)).  A new helmet's is 0.
 *   - the consumable counts from np_cons_read() (4 × u32 little-endian, kind order).  A read that fails, or is
 *     short, leaves the consumable_counts table out.
 *   - the identity and the USB-C insertion count from the caller, because the hub keeps neither.  id or
 *     usb_c_insertions NULL: NP_HUB_ERR_NOT_PRESENT and nothing is built.
 * Every refusal leaves *len_out 0 and out[0 .. cap) zeroed, as np_shdr_record_encode() does.
 */
np_hub_status_t np_shdr_record_build(const np_shdr_identity_t *id, const uint32_t *usb_c_insertions,
                                     uint8_t *out, size_t cap, size_t *len_out);

#endif /* NP_SHDR_RECORD_H */

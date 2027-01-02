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
 *   header   'N' 'P' 'S' 'R', the format (2), the schema revision ('K'), the section count, a zero byte
 *   section  the table's number (1 byte), its row count (2 bytes), its rows.  Ascending table number, each table at
 *            most once; the first is devices (1), with exactly one row
 *   row      its field count (1 byte), then its fields in ascending column number, each a column number (1 byte)
 *            and the value
 *   values   INTEGER: 4 bytes, two's complement.  VARCHAR(n): a length byte (0 to n), then that many bytes, each
 *            printable ASCII (0x20 to 0x7E).  DATE: the year (2 bytes, 1 to 9999), then the month (1 to 12); the
 *            day is the first, because every date column is month-granular
 *   fill     zero bytes to NP_SHDR_REC_LEN.  EVERY RECORD IS ONE LENGTH (REQ-FWHUB-152; OI-PRIV-123 (6), the user,
 *            2026-12-31): the relay sees an upload's length beside the phone's address, and the fleet's staging keeps
 *            it, so a length that followed the content would say how many modules a helmet has and when that or its
 *            faults change
 *
 * WHAT IT WRITES (REQ-FWHUB-126, -127, -142, -151, -152): only what the hub keeps.
 *   devices (1), one row          1 device_model, 2 hw_revision, 3 manufacture_date, 4 factory_id: the helmet's
 *                                 identity, from the caller.  5 record_seq: the upload order, advanced by the
 *                                 builder only when the record's content changes (np_shdr_seq_state_t)
 *   accessory_port_auth (10),     1 accessory_slot, 2 auth_failed: one row for EVERY slot, 0 to 18, so a row says
 *   19 rows                       nothing about which accessories are used; the verdicts are np_port_auth's, and
 *                                 the section is left out while they are unknown
 *   module_inventory (4)          one row per socket of the helmet, empty ones included: 1 socket_number (from 1),
 *                                 2 module_ref, 3 module_part_type; from the caller (np_shdr_inventory.h), and left
 *                                 out while the lattice has not been polled
 *   irlt_telemetry (15), one row  1 regulatory_cleared: the build flag NP_IRLT_REGULATORY_CLEARED
 *   fault_log (16)                one row per entry of np_fault_state.h: 1 fault_seq, 2 fault_type (the module type's
 *                                 name, '_', the code in two hex digits), 3 fault_source 'MAIN_PROC', 4 fault_cleared;
 *                                 left out while the faults are unknown or there are none
 *   storage_health (17), one row  1 pre_eol_info, 2 wear_indicator_slc, 3 eol_block_flag, from np_storage_health.h;
 *                                 left out when the eMMC could not be read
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

#include "np_fault_state.h"
#include "np_hub_types.h"
#include "np_module_ref.h"      /* NP_MODULE_REF_LEN */
#include "np_storage_health.h"

/* ── The record (§6.12) ───────────────────────────────────────────────────── */

#define NP_SHDR_REC_FORMAT                 2u    /* this layout; a change to it is a new number.  1 had no fill */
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

/* Whether the builder writes accessory_port_auth (REQ-FWHUB-142 (d)): 1 since the user chose on 2026-12-26 that the
 * fleet ingest stage the record itself, not its rows as JSON (OI-PRIV-123 (6), staging A), so the section's 19 rows
 * no longer change an upload's staged length. Until then it was 0. */
#define NP_SHDR_REC_PORTS_WIRED            1

#define NP_SHDR_TABLE_MODULE_INVENTORY      4u   /* one row per socket of the helmet (np_shdr_inventory.h) */
#define NP_SHDR_INVENTORY_SOCKET_NUMBER         1u   /* SMALLINT, required: 1 up (NUMBER-1) */
#define NP_SHDR_INVENTORY_MODULE_REF            2u   /* BYTEA, 16 bytes; left out for an empty socket */
#define NP_SHDR_INVENTORY_PART_TYPE             3u   /* VARCHAR(24); left out for a kind the hub cannot name */

#define NP_SHDR_TABLE_IRLT_TELEMETRY       15u
#define NP_SHDR_IRLT_REGULATORY_CLEARED         1u   /* BOOLEAN */

#define NP_SHDR_TABLE_FAULT_LOG            16u   /* one row per kind of fault (np_fault_state.h) */
#define NP_SHDR_FAULT_SEQ                       1u   /* INTEGER, required */
#define NP_SHDR_FAULT_TYPE                      2u   /* VARCHAR(64), required */
#define NP_SHDR_FAULT_SOURCE                    3u   /* VARCHAR(16), required */
#define NP_SHDR_FAULT_CLEARED                   4u   /* BOOLEAN */

#define NP_SHDR_TABLE_STORAGE_HEALTH       17u
#define NP_SHDR_STORAGE_PRE_EOL_INFO            1u   /* SMALLINT, required: 1 to 3 */
#define NP_SHDR_STORAGE_WEAR_SLC                2u   /* SMALLINT, required: 0 to 255 */
#define NP_SHDR_STORAGE_EOL_BLOCK               3u   /* BOOLEAN */

/* ── Value limits: the schema's, not the hub's ─────────────────────────────── */

#define NP_SHDR_DEVICE_MODEL_MAX_LEN   32u           /* VARCHAR(32) */
#define NP_SHDR_HW_REVISION_MAX_LEN    16u           /* VARCHAR(16) */
#define NP_SHDR_FACTORY_ID_MAX_LEN     16u           /* VARCHAR(16) */
#define NP_SHDR_YEAR_MIN               1u            /* DATE: §6.12 */
#define NP_SHDR_YEAR_MAX               9999u
#define NP_SHDR_MONTH_MIN              1u
#define NP_SHDR_MONTH_MAX              12u
#define NP_SHDR_INTEGER_MAX            2147483647u   /* INTEGER is signed 32-bit */
#define NP_SHDR_SMALLINT_MAX           32767u        /* SMALLINT is signed 16-bit */

/* Row limits, and the longest text each of the hub's own names can be (np_shdr_record_tests holds each to its source). */
#define NP_SHDR_MODULE_ROWS_MAX        80u   /* the sockets of the largest layout this build knows (np_socket_layouts.h) */
#define NP_SHDR_PART_TYPE_MAX_LEN      14u   /* "T1-B-DUAL-ELEC" */
#define NP_SHDR_FAULT_TYPE_MAX_LEN     15u   /* "VIBROTACTILE_E2" */
#define NP_SHDR_FAULT_SOURCE_LEN        9u   /* "MAIN_PROC" */

/* The longest content: every table known and full, every string at its longest.  np_shdr_record_tests checks that such a
 * record's content is exactly this long. */
#define NP_SHDR_REC_MAX_LEN                                                         \
    (8u                                       /* header */                          \
     + 3u + 1u                                /* devices: section; the row */       \
     + 2u + NP_SHDR_DEVICE_MODEL_MAX_LEN      /* column, length, text */            \
     + 2u + NP_SHDR_HW_REVISION_MAX_LEN                                             \
     + 1u + 3u                                /* column, year, month */             \
     + 2u + NP_SHDR_FACTORY_ID_MAX_LEN                                              \
     + 1u + 4u                                /* record_seq */                      \
     + 3u                                     /* accessory_port_auth: section */    \
     + NP_SHDR_PORT_SLOTS * (1u + 3u + 2u)    /* each row: count; slot; failed */    \
     + 3u + NP_SHDR_MODULE_ROWS_MAX *         /* module_inventory */                 \
           (1u + 3u + 2u + NP_MODULE_REF_LEN + 2u + NP_SHDR_PART_TYPE_MAX_LEN)       \
     + 3u + (1u + 2u)                         /* irlt_telemetry */                   \
     + 3u + NP_FAULT_STATE_ENTRIES *          /* fault_log */                        \
           (1u + 5u + 2u + NP_SHDR_FAULT_TYPE_MAX_LEN + 2u + NP_SHDR_FAULT_SOURCE_LEN + 2u) \
     + 3u + (1u + 3u + 3u + 2u))              /* storage_health */

/* The length of every record: the longest content, rounded up to 1 KiB, the step the upload is padded to on its way
 * (UC-097).  Computed, so a table added here lengthens every helmet's record alike. */
#define NP_SHDR_REC_LEN_STEP   1024u
#define NP_SHDR_REC_LEN        (((NP_SHDR_REC_MAX_LEN + NP_SHDR_REC_LEN_STEP - 1u) / NP_SHDR_REC_LEN_STEP) * NP_SHDR_REC_LEN_STEP)

/* ── What the record is written from ───────────────────────────────────────── */

typedef struct {
    const char *device_model;       /* 1 to 32 printable ASCII, NUL-terminated */
    const char *hw_revision;        /* 1 to 16 */
    uint16_t    manufacture_year;   /* 1 to 9999 */
    uint8_t     manufacture_month;  /* 1 to 12 */
    const char *factory_id;         /* 1 to 16 */
} np_shdr_identity_t;

/* One socket of the helmet (module_inventory). */
typedef struct {
    uint16_t    socket_number;                 /* 1 up, ascending */
    bool        fitted;                        /* false: an empty socket, whose row is its number alone */
    uint8_t     module_ref[NP_MODULE_REF_LEN];
    const char *part_type;                     /* 1 to NP_SHDR_PART_TYPE_MAX_LEN printable ASCII, or NULL: not named */
} np_shdr_module_row_t;

typedef struct {
    const np_shdr_module_row_t *rows;
    size_t                      n;             /* 1 to NP_SHDR_MODULE_ROWS_MAX */
} np_shdr_inventory_t;

typedef struct {
    np_shdr_identity_t identity;
    uint32_t record_seq;            /* 1 to NP_SHDR_INTEGER_MAX */
    bool     ports_known;           /* false: no accessory_port_auth section (REQ-FWHUB-142 (c)) */
    uint32_t port_failed_mask;      /* bit s: slot s's last authentication failed; no bit at or above 19 */
    const np_shdr_inventory_t *inventory;       /* NULL: no module_inventory section */
    bool     irlt_known;            /* false: no irlt_telemetry section (the builder always knows it) */
    bool     irlt_cleared;
    const np_fault_state_entry_t *faults;       /* ascending fault_seq */
    size_t   n_faults;              /* 0: no fault_log section */
    bool     storage_known;         /* false: no storage_health section */
    np_storage_health_t storage;
} np_shdr_snapshot_t;

/*
 * The upload order's state (REQ-FWHUB-126 (e); OI-PRIV-123 (1)): the record_seq of the last record built, and the
 * SHA-256 of that record's content with record_seq left out (the content itself until 2026-12-31, when it outgrew the
 * store's record).  The caller keeps it, and the builder advances it: by one exactly when
 * the content differs from the last record's, never otherwise.  A zeroed state is a helmet that has built no record,
 * and its first record_seq is 1.  The caller persists it with the helmet's Config and zeroes it at factory reset,
 * when the warranty token changes too: np_shdr_seq_store.h (REQ-FWHUB-140).
 */
typedef struct {
    uint32_t record_seq;                          /* 0: no record built yet */
    uint8_t  content_sha256[NP_SHA256_SIZE];      /* of the last record's content, its record_seq field written as 0,
                                                     without the fill; zeros: no record built yet */
} np_shdr_seq_state_t;

/*
 * Encode a snapshot as one record.  Pure: no state, no store read.
 *   NP_HUB_OK                   out[0 .. *len_out) is the record; *len_out is always NP_SHDR_REC_LEN
 *   NP_HUB_ERR_INVALID_ARG      a NULL argument, or a value the record cannot carry exactly: a NULL or empty
 *                               identity string, one longer than its column or with a byte outside 0x20 to 0x7E,
 *                               a year outside 1 to 9999, a month outside 1 to 12, or a record_seq of 0 or
 *                               above NP_SHDR_INTEGER_MAX; more sockets or faults than the row limits above, a
 *                               socket number that is 0 or does not ascend, a fault_seq that does not, or a
 *                               pre_eol_info outside 1 to 3
 *   NP_HUB_ERR_PARAMS_TOO_LONG  cap is shorter than NP_SHDR_REC_LEN (the status np_transport gives a buffer smaller
 *                               than the blob it would receive)
 * On any refusal *len_out is 0 (when len_out is not NULL) and out[0 .. cap) is zeroed (when out is not NULL).
 * Nothing is ever truncated or wrapped.  The strings must not lie inside out.
 */
np_hub_status_t np_shdr_record_encode(const np_shdr_snapshot_t *s, uint8_t *out, size_t cap, size_t *len_out);

/*
 * Build the record from the caller's identity and sequence state, then np_shdr_record_encode() it.
 *   - record_seq (REQ-FWHUB-126 (e)): the record's content is encoded with record_seq written as 0 and its SHA-256
 *     compared with seq->content_sha256.  If it differs, or seq holds no record yet, record_seq is seq->record_seq + 1; if it is the same,
 *     record_seq is seq->record_seq unchanged, so an unchanged helmet sends the same number and the fleet keeps one
 *     copy (REQ-SHDR-14 (d)).  seq is updated only when the record is built; any refusal leaves it as it was.  A
 *     sequence that would pass NP_SHDR_INTEGER_MAX is refused (NP_HUB_ERR_INVALID_ARG), never wrapped.
 *   - no session count, no USB-C insertion count and no consumable count: counts of use stay on the helmet
 *     (OI-PRIV-82 Q4 A, Q4a A; REQ-FWHUB-127).
 *   - the identity from the caller, because the hub keeps none.  id or seq NULL: NP_HUB_ERR_NOT_PRESENT and nothing
 *     is built.
 *   - inv is what is fitted where (np_shdr_inventory_read()); NULL while unknown: no module_inventory section.
 *   - the faults from np_fault_state_get(), under the logger lock; the eMMC's wear from np_storage_health_get().
 *   - the slots' verdicts from np_port_auth_get() (REQ-FWHUB-142): known, a row for every slot; unknown, no section.
 * Every refusal leaves *len_out 0 and out[0 .. cap) zeroed, as np_shdr_record_encode() does.
 */
np_hub_status_t np_shdr_record_build(const np_shdr_identity_t *id, const np_shdr_inventory_t *inv,
                                     np_shdr_seq_state_t *seq, uint8_t *out, size_t cap, size_t *len_out);

/* The name fault_log.fault_type gives a module type; "OTHER" for one this build does not know. */
const char *np_shdr_mod_type_name(uint8_t mod_type);

#endif /* NP_SHDR_RECORD_H */

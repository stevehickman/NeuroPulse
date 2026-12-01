/*
 * NeurOne Per-Person UHDR Keys — profile export, import and listing
 * Document: NP-FW-EMMC-002 §C.8.4, §C.8.8 (OI-PRIV-34, NP-PRIV-ANALYSIS-004)
 * IEC 62304 Class: SW-02 Class B (main processor)
 *
 * The third part of §C.8 to be built (§C.8.8): one profile's EXPORT OBJECT,
 * streamed out and streamed back in, so a clinic can back up every person on a helmet and restore them on a
 * replacement without being able to read any of it, and a person can move to
 * their own helmet (the principal, 2026-11-23, Q2 and the warranty-owner
 * requirement).  Also the profile LIST the factory reset shows first, and the
 * export RECEIPTS the reset command checks (NP-FW-HUB-001 §4.7.4 steps 9, 10).
 *
 * The export object of one profile (all integers little-endian):
 *
 *   header   24 bytes, np_uhdr_export_header_t: magic "NPPX", format, the
 *            object's total length (its size bucket), the file count, zero.
 *   record   216 bytes: the profile's record as np_uhdr_profile_export()
 *            gives it: DORMANT, every wrap-1 byte zero, a zero attempt count.
 *            Wrap 2 opens only with the person's recovery code.
 *   files    per sealed file: its stored length (u32), then its stored bytes
 *            exactly (the 32-byte clear header and the chunks, §C.8.7).
 *   padding  zero bytes up to the total length.
 *
 * The total length is a SIZE BUCKET: the smallest power of two that holds the
 * content and is not below NP_UHDR_EXPORT_BUCKET_FLOOR (Q3c: the clinic may
 * see roughly how much each person has recorded, not exactly).  The bucket
 * scheme is PROVISIONAL (UC-230): nothing derives the floor or the factor of 2.
 *
 * KNOWN LIMIT (reported to the principal, §C.8.8): the header's file count and
 * each file's length are in the clear, so whoever holds an export learns how
 * many sealed files a person has and how large each is, which is finer than
 * the bucket.  Hiding them needs a key that the helmet holds with no one
 * present and that only the person's helmet can later use, which no built
 * construction provides; it is the same family of construction as the open
 * Autonomous question (§C.8.3) and belongs to OI-EMMC2-02.  Likewise the set of
 * files is not authenticated under the person's key: a holder can drop a whole
 * file undetected (each file still authenticates itself, §C.8.7).
 *
 * The exporter streams: it never holds more than one caller buffer, so a
 * multi-gigabyte profile needs no RAM beyond the context (OI-PRIV-35's SRAM
 * budget).  It hashes the exact bytes it produces with SHA-256 as it produces
 * them, and on a complete export records {profile id, digest} in the receipt
 * table: the hub's evidence for §4.7.4 step 10 that it sent exactly the export
 * whose digest the warranty owner's signed reset names.
 *
 * Nothing here needs a credential, and nothing here can read a person's data:
 * the module never sees a profile key.
 */

#ifndef NP_UHDR_EXPORT_H
#define NP_UHDR_EXPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_crypto.h"
#include "np_uhdr_key_types.h"
#include "np_uhdr_profile.h"
#include "np_uhdr_seal.h"

/* ── Format (§C.8.8) ─────────────────────────────────────────────────────── */

#define NP_UHDR_EXPORT_MAGIC        0x5850504EU   /* "NPPX", little-endian */
#define NP_UHDR_EXPORT_FORMAT       1U

typedef struct __attribute__((packed)) {
    uint32_t magic;                  /* NP_UHDR_EXPORT_MAGIC              */
    uint32_t format;                 /* NP_UHDR_EXPORT_FORMAT             */
    uint64_t total_bytes;            /* the size bucket: the whole object */
    uint32_t file_count;             /* sealed files that follow          */
    uint32_t reserved;               /* zero                              */
} np_uhdr_export_header_t;

#define NP_UHDR_EXPORT_HEADER_SIZE  24U
/* Header and record: the part of the object before the first file. */
#define NP_UHDR_EXPORT_HEAD_SIZE    (NP_UHDR_EXPORT_HEADER_SIZE + NP_UHDR_PROFILE_RECORD_SIZE)
/* Each file is preceded by its stored length. */
#define NP_UHDR_EXPORT_FILE_LEN_SIZE 4U

/*
 * Size buckets: PROVISIONAL (UC-230).  A profile's export is padded up to the
 * smallest power of two that holds it and is at least the floor.  The floor,
 * 1 MiB, is about 85 s of the EEG stream at its ≈12 kB/s (np_log_backend.h),
 * so an empty profile and one holding only short records look alike.  The
 * factor of two bounds the padding at under half the object and tells the
 * holder the size to within a factor of two, which is the "roughly" of Q3c.
 * Neither figure is derived from a disclosure analysis.  Cost of change: none
 * on the helmet (padding is generated, never stored); a smaller factor shows
 * the size more finely, a larger one costs transfer time.
 */
#define NP_UHDR_EXPORT_BUCKET_FLOOR_LOG2  20U
#define NP_UHDR_EXPORT_BUCKET_FLOOR       (1ULL << NP_UHDR_EXPORT_BUCKET_FLOOR_LOG2)

/* The bucket that holds `content_bytes` (the header, record and files). */
uint64_t np_uhdr_export_bucket(uint64_t content_bytes);

/* ── Listing (§C.8.8; the reset's list step, NP-FW-HUB-001 §4.7.5 stage 1) ── */

typedef struct {
    uint8_t  slot;                                /* local index, for export */
    uint8_t  profile_id[NP_UHDR_PROFILE_ID_LEN];  /* opaque; never a name    */
    uint64_t bucket_bytes;                        /* its export's size bucket */
} np_uhdr_profile_listing_t;

/*
 * Every profile on the helmet, LIVE or DORMANT, in slot order: its opaque id
 * and the size bucket its export would have.  No data, no state, no label.
 * Needs no credential.  Fails closed (NP_UHDR_ERR_CONFIG) if any slot's record
 * or file list cannot be read or is malformed: the reset's list must name
 * every profile, so a partial list is never returned.
 */
np_uhdr_status_t np_uhdr_export_list(np_uhdr_profile_listing_t out[NP_UHDR_PROFILE_MAX],
                                     uint8_t *count_out);

/* ── Export ──────────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t         head[NP_UHDR_EXPORT_HEAD_SIZE];  /* header ‖ record     */
    np_sha256_ctx_t digest;                          /* of the bytes produced */
    np_sha256_ctx_t files_fp;                        /* file set, re-checked */
    uint8_t         files_fp_begin[NP_SHA256_SIZE];
    uint8_t         cur_id[NP_UHDR_FILE_ID_LEN];
    uint8_t         len_le[NP_UHDR_EXPORT_FILE_LEN_SIZE];
    uint64_t        total;
    uint64_t        pos;
    uint64_t        cur_size;
    uint64_t        cur_off;
    uint32_t        file_count;
    uint32_t        file_index;
    uint8_t         phase;
    uint8_t         slot;
    bool            open;
} np_uhdr_export_t;

/* The receipt of one complete export: what §4.7.4 step 10 compares. */
typedef struct {
    uint8_t profile_id[NP_UHDR_PROFILE_ID_LEN];
    uint8_t sha256[NP_SHA256_SIZE];
} np_uhdr_export_receipt_t;                 /* 48 bytes, NP-FW-HUB-001 §4.7.4 */

/*
 * Start exporting slot `slot`: reads its record (any state), lists its files
 * and fixes the object's size bucket.  NP_UHDR_ERR_EMPTY for an empty slot.
 * `total_out` (may be NULL) receives the object's length, so the transport can
 * announce it.
 */
np_uhdr_status_t np_uhdr_export_begin(np_uhdr_export_t *x, uint8_t slot, uint64_t *total_out);

/*
 * Produce the next bytes into `buf` (up to `cap`); `*n_out` is how many, 0
 * once the whole object has been produced.  Any failure (a read error, or the
 * profile's files changing during the export) closes the exporter, and no
 * receipt is ever made for it.
 */
np_uhdr_status_t np_uhdr_export_read(np_uhdr_export_t *x, uint8_t *buf, size_t cap,
                                     size_t *n_out);

/*
 * End a complete export: checks that every byte was produced and that the
 * record and the files are still the ones exported, then returns the receipt
 * (the SHA-256 of exactly the bytes produced) and records it in the receipt
 * table, replacing an earlier receipt for the same profile.  Call it only once
 * the transport has sent every byte.  NP_UHDR_ERR_STATE if the export is not
 * complete or the table is full; then nothing is recorded.  Always closes.
 */
np_uhdr_status_t np_uhdr_export_finish(np_uhdr_export_t *x, np_uhdr_export_receipt_t *receipt_out);

/* Abandon an export: nothing is recorded.  Safe on a closed or NULL context. */
void np_uhdr_export_abort(np_uhdr_export_t *x);

/* ── Export receipts (NP-FW-HUB-001 §4.7.4 "What the hub keeps") ──────────────
 * RAM only, never written to storage: at most NP_UHDR_EXPORT_RECEIPTS_MAX
 * entries, cleared at reboot (static storage) and by
 * np_uhdr_export_receipts_clear(), which the link layer calls at disconnect so
 * an export on an earlier link never counts.  The digest is of a sealed object
 * and reveals nothing about the person.
 */
#define NP_UHDR_EXPORT_RECEIPTS_MAX  NP_UHDR_PROFILE_MAX

/* True only if a complete export of `profile_id` on this link produced exactly
 * the bytes whose SHA-256 is `sha256` (constant-time digest compare). */
bool np_uhdr_export_receipt_matches(const uint8_t profile_id[NP_UHDR_PROFILE_ID_LEN],
                                    const uint8_t sha256[NP_SHA256_SIZE]);

/* Forget every receipt: at link disconnect. */
void np_uhdr_export_receipts_clear(void);

/* How many receipts are held. */
uint8_t np_uhdr_export_receipt_count(void);

/* INTERNAL: np_uhdr_export_finish() records a complete export's receipt here, replacing an earlier receipt for the
 * same profile.  NP_UHDR_ERR_STATE when the table is full (nothing recorded: fail closed); NP_UHDR_ERR_INVALID for
 * NULL.  The table and these five functions are np_uhdr_export_receipts.c, which depends on nothing else in this
 * module, so the link layer that clears it (np_gatt_on_disconnect) links that file alone. */
np_uhdr_status_t np_uhdr_export_receipt_record(const np_uhdr_export_receipt_t *r);

/* ── Import ──────────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t  head[NP_UHDR_EXPORT_HEAD_SIZE];
    uint8_t  fhdr[NP_UHDR_SEAL_HEADER_SIZE];
    uint8_t  len_le[NP_UHDR_EXPORT_FILE_LEN_SIZE];
    uint8_t  cur_id[NP_UHDR_FILE_ID_LEN];
    uint64_t total;
    uint64_t pos;
    uint64_t cur_len;
    uint64_t cur_off;
    uint32_t fill;           /* bytes gathered in the current fixed field */
    uint32_t file_count;
    uint32_t file_index;
    uint8_t  phase;
    uint8_t  slot;
    bool     open;
} np_uhdr_import_t;

/*
 * Start importing an export object into slot `slot`, which must hold no record
 * and no file (NP_UHDR_ERR_EXISTS otherwise).
 */
np_uhdr_status_t np_uhdr_import_begin(np_uhdr_import_t *im, uint8_t slot);

/*
 * Feed the next `len` bytes of the object.  Sealed files are written as they
 * arrive; the profile's record is written only by np_uhdr_import_finish().
 * A malformed object, a profile id already on the helmet, a duplicated file,
 * non-zero padding or a write error rolls back (removes every file written)
 * and closes the importer.
 */
np_uhdr_status_t np_uhdr_import_write(np_uhdr_import_t *im, const uint8_t *buf, size_t len);

/*
 * End the import: the object must have been fed whole.  Writes the record as a
 * DORMANT profile (np_uhdr_profile_import), which opens only after its person
 * presents their recovery code (np_uhdr_profile_rebind).  On any failure every
 * file written is removed and no record is left.  Always closes.
 */
np_uhdr_status_t np_uhdr_import_finish(np_uhdr_import_t *im);

/* Abandon an import: removes every file written.  Safe on NULL or closed. */
void np_uhdr_import_abort(np_uhdr_import_t *im);

/* ── Deleting a profile and its files (§C.8.4 "Deleting a profile") ───────── */

/*
 * Destroy slot `slot`: its record first (np_uhdr_profile_delete, so its files
 * are unreadable by anyone from that moment), then every one of its files.
 * Zeroes `ctx` if it is open on that slot (may be NULL).  Re-running it on an
 * empty slot removes any files a failed run left.  An erase, which CLAUDE.md
 * §5.1 does not count as a weakening.
 */
np_uhdr_status_t np_uhdr_profile_destroy(uint8_t slot, np_uhdr_profile_ctx_t *ctx);

/* ── Platform seams (NP-FW-EMMC-002 §C.8.8; OI-UHDRK-15..18) ────────────────
 * A profile's sealed files on the UHDR partition.  Declared once, here;
 * trap-defined in firmware/platform/src/np_platform_stub.c until the UHDR
 * file glue exists.  The glue keeps each slot's files in their own directory,
 * /uhdr/p/<slot as 2 digits>/, under the name np_uhdr_seal_file_name() gives
 * (the hex of the file's random id): no profile id, session count or time is
 * in a path (§C.8.3).
 */

/* OI-UHDRK-15: the `index`-th file of slot `profile` (0-based, in a stable
 * order while no file of that slot is created or removed): its id and stored
 * size.  NP_UHDR_ERR_EMPTY when index is past the last file. */
extern np_uhdr_status_t np_uhdr_hal_pfile_list(uint8_t profile, uint32_t index,
                                               uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                               uint64_t *size_out);

/* OI-UHDRK-16: read exactly `len` bytes at `offset` of a file of `profile`. */
extern np_uhdr_status_t np_uhdr_hal_pfile_read(uint8_t profile,
                                               const uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                               uint64_t offset, uint8_t *buf, size_t len);

/* OI-UHDRK-17: write `len` bytes at `offset` of a file of `profile`.  Offset 0
 * creates the file EXCLUSIVELY (NP_UHDR_ERR_EXISTS if it exists); any other
 * offset must equal the file's current size (an append). */
extern np_uhdr_status_t np_uhdr_hal_pfile_write(uint8_t profile,
                                                const uint8_t file_id[NP_UHDR_FILE_ID_LEN],
                                                uint64_t offset, const uint8_t *buf, size_t len);

/* OI-UHDRK-18: remove a file of `profile`.  Removing an absent file succeeds. */
extern np_uhdr_status_t np_uhdr_hal_pfile_remove(uint8_t profile,
                                                 const uint8_t file_id[NP_UHDR_FILE_ID_LEN]);

#endif /* NP_UHDR_EXPORT_H */

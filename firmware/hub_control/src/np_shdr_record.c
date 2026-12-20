/*
 * NeurOne Hub Control Program — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; OI-FLEET-02)
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_shdr_record.h.  One emitter, run twice: the first pass only counts, so the length checked against the
 * caller's buffer is the length the second pass writes, and a record that does not fit leaves nothing but zeros.
 * The section count and each row's field count are written from what was emitted, so neither can disagree with
 * the bytes that follow it.
 */

#include "np_shdr_record.h"

#include <string.h>

#include "np_consumables.h"
#include "np_session_log.h"

/* 'N' 'P' 'S' 'R' (§6.12). */
static const uint8_t REC_MAGIC[4] = { 0x4Eu, 0x50u, 0x53u, 0x52u };

/* Where the header holds the section count (§6.12: magic, format, schema, sections, reserved). */
enum { HDR_SECTIONS_AT = 6 };

/* The hub's consumable kinds, in np_consumables.h's order (its kind table and the CONSUMABLE_STATUS wire order). */
enum {
    KIND_SLEEVES    = 0,   /* intranasal sleeves */
    KIND_HYDROGEL   = 1,   /* electrode hydrogel */
    KIND_VNS_PADS   = 2,   /* VNS clip pads */
    KIND_AUDIO_FOAM = 3,   /* audio cup foam */
};

typedef struct {
    uint8_t column;   /* consumable_counts column number */
    uint8_t kind;     /* the hub's kind it is read from */
} cons_column_t;

/* consumable_counts, in ascending column number (§6.12).  Column 5, audio_cup_mesh_sessions, has no kind: the hub
 * does not count it, so it is never written. */
static const cons_column_t CONS_COLUMNS[] = {
    { (uint8_t)NP_SHDR_CONSUMABLES_ELECTRODE_TIP_SESSIONS, (uint8_t)KIND_HYDROGEL },
    { (uint8_t)NP_SHDR_CONSUMABLES_VNS_PAD_SESSIONS,       (uint8_t)KIND_VNS_PADS },
    { (uint8_t)NP_SHDR_CONSUMABLES_INTRANASAL_SLEEVE_USES, (uint8_t)KIND_SLEEVES },
    { (uint8_t)NP_SHDR_CONSUMABLES_AUDIO_CUP_SESSIONS,     (uint8_t)KIND_AUDIO_FOAM },
};

/* A kind added to np_consumables.h stops the build here until it is given its column. */
typedef char cons_columns_cover_every_kind[
    ((sizeof CONS_COLUMNS / sizeof CONS_COLUMNS[0]) == NP_CONS_KIND_COUNT) ? 1 : -1];

/* The identity strings' lengths, once checked. */
typedef struct {
    size_t model;
    size_t hw;
    size_t factory;
} text_lens_t;

/* The emitter's state.  buf NULL: count only (the first pass). */
typedef struct {
    uint8_t *buf;
    size_t   at;         /* bytes emitted */
    uint8_t  sections;   /* sections emitted */
    size_t   row_at;     /* where the open row's field count goes */
    uint8_t  fields;     /* fields emitted into the open row */
} emitter_t;

/* ── Checks ──────────────────────────────────────────────────────────────── */

/* The length of a VARCHAR(max) value: 1 to max bytes, each printable ASCII.  0 for anything the column cannot carry
 * exactly (NULL, empty, longer than max, a byte outside 0x20 to 0x7E): such a string is refused, never cut short.
 * Reads no further than the first NUL or byte max. */
static size_t text_len(const char *s, size_t max)
{
    size_t n = 0u;

    if (s == NULL) {
        return 0u;
    }
    while (s[n] != '\0') {
        const unsigned char c = (unsigned char)s[n];
        if (n == max || c < 0x20u || c > 0x7Eu) {
            return 0u;
        }
        n++;
    }
    return n;
}

/* Every value the record will carry, checked before a byte is written. */
static bool snapshot_ok(const np_shdr_snapshot_t *s, text_lens_t *n)
{
    const np_shdr_identity_t *id = &s->identity;

    n->model   = text_len(id->device_model, NP_SHDR_DEVICE_MODEL_MAX_LEN);
    n->hw      = text_len(id->hw_revision, NP_SHDR_HW_REVISION_MAX_LEN);
    n->factory = text_len(id->factory_id, NP_SHDR_FACTORY_ID_MAX_LEN);
    if (n->model == 0u || n->hw == 0u || n->factory == 0u) {
        return false;
    }
    if (id->manufacture_year < NP_SHDR_YEAR_MIN || id->manufacture_year > NP_SHDR_YEAR_MAX ||
        id->manufacture_month < NP_SHDR_MONTH_MIN || id->manufacture_month > NP_SHDR_MONTH_MAX) {
        return false;
    }
    /* INTEGER is signed: a count above its maximum is refused, never wrapped. */
    if (s->session_count > NP_SHDR_INTEGER_MAX || s->usb_c_insertion_count > NP_SHDR_INTEGER_MAX) {
        return false;
    }
    if (s->consumables_known) {   /* counts left out of the record are not values it carries */
        for (size_t k = 0u; k < NP_CONS_KIND_COUNT; k++) {
            if (s->consumables[k] > NP_SHDR_INTEGER_MAX) {
                return false;
            }
        }
    }
    return true;
}

static np_hub_status_t refuse(np_hub_status_t st, uint8_t *out, size_t cap, size_t *len_out)
{
    if (out != NULL) {
        memset(out, 0, cap);
    }
    if (len_out != NULL) {
        *len_out = 0u;
    }
    return st;
}

/* ── The emitter ─────────────────────────────────────────────────────────── */

static void put_u8(emitter_t *e, uint8_t v)
{
    if (e->buf != NULL) {
        e->buf[e->at] = v;
    }
    e->at++;
}

static void put_be16(emitter_t *e, uint16_t v)
{
    put_u8(e, (uint8_t)(v >> 8));
    put_u8(e, (uint8_t)(v & 0xFFu));
}

static void put_be32(emitter_t *e, uint32_t v)
{
    put_u8(e, (uint8_t)(v >> 24));
    put_u8(e, (uint8_t)((v >> 16) & 0xFFu));
    put_u8(e, (uint8_t)((v >> 8) & 0xFFu));
    put_u8(e, (uint8_t)(v & 0xFFu));
}

/* A section of one row: every table the hub writes has one.  The row's field count is set by row_end(). */
static void section_one_row(emitter_t *e, uint8_t table)
{
    put_u8(e, table);
    put_be16(e, 1u);
    e->sections++;
    e->row_at = e->at;
    e->fields = 0u;
    put_u8(e, 0u);
}

static void row_end(emitter_t *e)
{
    if (e->buf != NULL) {
        e->buf[e->row_at] = e->fields;
    }
}

static void field(emitter_t *e, uint8_t column)
{
    put_u8(e, column);
    e->fields++;
}

/* VARCHAR: the length byte, then the text.  n is text_len()'s, so 1 to the column's length. */
static void put_text(emitter_t *e, uint8_t column, const char *s, size_t n)
{
    field(e, column);
    put_u8(e, (uint8_t)n);
    for (size_t i = 0u; i < n; i++) {
        put_u8(e, (uint8_t)s[i]);
    }
}

/* INTEGER.  v is at most NP_SHDR_INTEGER_MAX, so its unsigned bytes are its two's complement bytes. */
static void put_integer(emitter_t *e, uint8_t column, uint32_t v)
{
    field(e, column);
    put_be32(e, v);
}

/* DATE: the year, then the month; the day is the first. */
static void put_date(emitter_t *e, uint8_t column, uint16_t year, uint8_t month)
{
    field(e, column);
    put_be16(e, year);
    put_u8(e, month);
}

static void emit(emitter_t *e, const np_shdr_snapshot_t *s, const text_lens_t *n)
{
    const np_shdr_identity_t *id = &s->identity;

    /* Header.  The section count is written once the sections are out. */
    for (size_t i = 0u; i < sizeof REC_MAGIC; i++) {
        put_u8(e, REC_MAGIC[i]);
    }
    put_u8(e, (uint8_t)NP_SHDR_REC_FORMAT);
    put_u8(e, (uint8_t)NP_SHDR_REC_SCHEMA);
    put_u8(e, 0u);   /* sections */
    put_u8(e, 0u);   /* reserved */

    /* devices (1): the helmet's identity, its session count and its USB-C insertion count, in column order. */
    section_one_row(e, (uint8_t)NP_SHDR_TABLE_DEVICES);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_DEVICE_MODEL, id->device_model, n->model);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_HW_REVISION, id->hw_revision, n->hw);
    put_date(e, (uint8_t)NP_SHDR_DEVICES_MANUFACTURE_DATE, id->manufacture_year, id->manufacture_month);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_FACTORY_ID, id->factory_id, n->factory);
    put_integer(e, (uint8_t)NP_SHDR_DEVICES_SESSION_COUNT, s->session_count);
    put_integer(e, (uint8_t)NP_SHDR_DEVICES_USB_C_INSERTION_COUNT, s->usb_c_insertion_count);
    row_end(e);

    /* consumable_counts (15): every kept count, or no section at all, never zeros for counts not read. */
    if (s->consumables_known) {
        section_one_row(e, (uint8_t)NP_SHDR_TABLE_CONSUMABLE_COUNTS);
        for (size_t i = 0u; i < (sizeof CONS_COLUMNS / sizeof CONS_COLUMNS[0]); i++) {
            put_integer(e, CONS_COLUMNS[i].column, s->consumables[CONS_COLUMNS[i].kind]);
        }
        row_end(e);
    }

    if (e->buf != NULL) {
        e->buf[HDR_SECTIONS_AT] = e->sections;
    }
}

/* ── API ─────────────────────────────────────────────────────────────────── */

np_hub_status_t np_shdr_record_encode(const np_shdr_snapshot_t *s, uint8_t *out, size_t cap, size_t *len_out)
{
    text_lens_t n = { 0u, 0u, 0u };
    emitter_t e;
    size_t len;

    if (s == NULL || out == NULL || len_out == NULL || !snapshot_ok(s, &n)) {
        return refuse(NP_HUB_ERR_INVALID_ARG, out, cap, len_out);
    }

    memset(&e, 0, sizeof e);          /* first pass: count */
    emit(&e, s, &n);
    len = e.at;
    if (len > cap) {
        return refuse(NP_HUB_ERR_PARAMS_TOO_LONG, out, cap, len_out);
    }

    memset(&e, 0, sizeof e);          /* second pass: write */
    e.buf = out;
    emit(&e, s, &n);
    *len_out = len;
    return NP_HUB_OK;
}

np_hub_status_t np_shdr_record_build(const np_shdr_identity_t *id, const uint32_t *usb_c_insertions,
                                     uint8_t *out, size_t cap, size_t *len_out)
{
    np_shdr_snapshot_t snap;
    uint8_t cons[NP_CONS_WIRE_LEN];
    size_t cons_len = 0u;

    if (id == NULL || usb_c_insertions == NULL) {
        return refuse(NP_HUB_ERR_NOT_PRESENT, out, cap, len_out);   /* the hub keeps neither */
    }
    if (out == NULL || len_out == NULL) {
        return refuse(NP_HUB_ERR_INVALID_ARG, out, cap, len_out);
    }

    memset(&snap, 0, sizeof snap);
    snap.identity = *id;
    snap.usb_c_insertion_count = *usb_c_insertions;

    /* The count in force (REQ-FWHUB-123 (b)): the larger of the Config record and the copy beside the SHDR log, as
     * np_log_init() seeded it at bring-up.  Never the Config record alone, which lags after a failed save, because a
     * wrong count would misorder the helmet's uploads (REQ-SHDR-14 (d)).  A new helmet's is 0. */
    snap.session_count = np_log_session_count();

    /* A failed or short read leaves the table out (consumables_known stays false), never sent as zeros. */
    memset(cons, 0, sizeof cons);
    if (np_cons_read(cons, sizeof cons, &cons_len) == NP_HUB_OK && cons_len == NP_CONS_WIRE_LEN) {
        for (size_t k = 0u; k < NP_CONS_KIND_COUNT; k++) {
            const uint8_t *p = &cons[4u * k];   /* u32 little-endian, kind order (np_consumables.h) */
            snap.consumables[k] = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                                  ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        }
        snap.consumables_known = true;
    }

    return np_shdr_record_encode(&snap, out, cap, len_out);
}

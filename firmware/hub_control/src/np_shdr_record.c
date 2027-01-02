/*
 * NeurOne Hub Control Program — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; OI-FLEET-02)
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_shdr_record.h.  One emitter, run twice: the first pass only counts, so the length checked against the
 * caller's buffer is the length the second pass writes, and a record that does not fit leaves nothing but zeros.
 * The section count and each row's field count are written from what was emitted, so neither can disagree with
 * the bytes that follow it.
 */

#include "np_shdr_record.h"

#include "np_hub_config.h"
#include "np_crypto.h"          /* np_sha256: whether the content changed */
#include "np_port_auth.h"
#include "np_session_log.h"     /* np_log_lock: the fault table is read under it */

#include <string.h>


/* 'N' 'P' 'S' 'R' (§6.12). */
static const uint8_t REC_MAGIC[4] = { 0x4Eu, 0x50u, 0x53u, 0x52u };

/* Where the header holds the section count (§6.12: magic, format, schema, sections, reserved). */
enum { HDR_SECTIONS_AT = 6 };

_Static_assert(NP_SHDR_PORT_SLOTS == NP_HUB_SLOT_MAX, "a row for every slot the hub has");
_Static_assert(NP_FAULT_STATE_SEQ_MAX <= NP_SHDR_INTEGER_MAX, "every fault_seq fits its INTEGER column");

static const char FAULT_SOURCE[] = "MAIN_PROC";
_Static_assert(sizeof FAULT_SOURCE - 1u == NP_SHDR_FAULT_SOURCE_LEN, "the length the record's is computed from");

/* fault_type's first part, by np_hub_mod_type_t.  A name is what the fleet stores: never reuse one for another type. */
static const char *const MOD_TYPE_NAME[NP_MOD_TYPE_COUNT] = {
    [NP_MOD_NONE] = "HUB",               [NP_MOD_PBM_BASE] = "PBM_BASE",   [NP_MOD_PBM_SMART] = "PBM_SMART",
    [NP_MOD_INTRANASAL] = "INTRANASAL",  [NP_MOD_EEG] = "EEG",             [NP_MOD_BES_TACS] = "BES_TACS",
    [NP_MOD_TDCS] = "TDCS",              [NP_MOD_VNS_HRV] = "VNS_HRV",     [NP_MOD_AUDIO] = "AUDIO",
    [NP_MOD_VISUAL] = "VISUAL",          [NP_MOD_CVNS] = "CVNS",           [NP_MOD_QEEG_21CH] = "QEEG_21CH",
    [NP_MOD_TMS] = "TMS",                [NP_MOD_PBM_1170NM] = "PBM_1170NM", [NP_MOD_CLIN_TACS] = "CLIN_TACS",
    [NP_MOD_HD_TDCS] = "HD_TDCS",        [NP_MOD_VIBROTACTILE] = "VIBROTACTILE",
};

const char *np_shdr_mod_type_name(uint8_t mod_type)
{
    return (mod_type < NP_MOD_TYPE_COUNT && MOD_TYPE_NAME[mod_type] != NULL) ? MOD_TYPE_NAME[mod_type] : "OTHER";
}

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
    if (s->record_seq > NP_SHDR_INTEGER_MAX) {
        return false;
    }
    /* A verdict for a slot the hub does not have is not one the record can name. */
    if (s->ports_known && (s->port_failed_mask >> NP_SHDR_PORT_SLOTS) != 0u) {
        return false;
    }
    if (s->inventory != NULL) {
        uint16_t last = 0u;
        if (s->inventory->rows == NULL || s->inventory->n == 0u || s->inventory->n > NP_SHDR_MODULE_ROWS_MAX) {
            return false;
        }
        for (size_t i = 0u; i < s->inventory->n; i++) {
            const np_shdr_module_row_t *m = &s->inventory->rows[i];
            if (m->socket_number <= last || m->socket_number > NP_SHDR_SMALLINT_MAX ||
                (m->fitted && m->part_type != NULL && text_len(m->part_type, NP_SHDR_PART_TYPE_MAX_LEN) == 0u)) {
                return false;
            }
            last = m->socket_number;
        }
    }
    if (s->n_faults > NP_FAULT_STATE_ENTRIES || (s->n_faults != 0u && s->faults == NULL)) {
        return false;
    }
    for (size_t i = 0u; i < s->n_faults; i++) {
        if (s->faults[i].fault_seq > NP_SHDR_INTEGER_MAX ||
            (i > 0u && s->faults[i].fault_seq <= s->faults[i - 1u].fault_seq)) {
            return false;
        }
    }
    if (s->storage_known && (s->storage.pre_eol_info < 1u || s->storage.pre_eol_info > 3u)) {
        return false;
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

/* A section's header: the table and its row count. */
static void section(emitter_t *e, uint8_t table, uint16_t rows)
{
    put_u8(e, table);
    put_be16(e, rows);
    e->sections++;
}

/* A row's field count, set by row_end(). */
static void row_begin(emitter_t *e)
{
    e->row_at = e->at;
    e->fields = 0u;
    put_u8(e, 0u);
}

/* A section of one row (devices).  The row's field count is set by row_end(). */
static void section_one_row(emitter_t *e, uint8_t table)
{
    section(e, table, 1u);
    row_begin(e);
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

/* SMALLINT: two bytes, two's complement.  v is a slot number, 0 to 18. */
static void put_smallint(emitter_t *e, uint8_t column, uint16_t v)
{
    field(e, column);
    put_be16(e, v);
}

/* BOOLEAN: 0 or 1. */
static void put_boolean(emitter_t *e, uint8_t column, bool v)
{
    field(e, column);
    put_u8(e, v ? 1u : 0u);
}

/* DATE: the year, then the month; the day is the first. */
static void put_date(emitter_t *e, uint8_t column, uint16_t year, uint8_t month)
{
    field(e, column);
    put_be16(e, year);
    put_u8(e, month);
}

/* BYTEA: the length byte, then the bytes. */
static void put_bytes(emitter_t *e, uint8_t column, const uint8_t *p, uint8_t n)
{
    field(e, column);
    put_u8(e, n);
    for (size_t i = 0u; i < n; i++) {
        put_u8(e, p[i]);
    }
}

/* A row for every socket, so the section's row count is the helmet's, not what is fitted. */
static void emit_inventory(emitter_t *e, const np_shdr_inventory_t *inv)
{
    section(e, (uint8_t)NP_SHDR_TABLE_MODULE_INVENTORY, (uint16_t)inv->n);
    for (size_t i = 0u; i < inv->n; i++) {
        const np_shdr_module_row_t *m = &inv->rows[i];
        row_begin(e);
        put_smallint(e, (uint8_t)NP_SHDR_INVENTORY_SOCKET_NUMBER, m->socket_number);
        if (m->fitted) {
            put_bytes(e, (uint8_t)NP_SHDR_INVENTORY_MODULE_REF, m->module_ref, (uint8_t)NP_MODULE_REF_LEN);
            if (m->part_type != NULL) {
                put_text(e, (uint8_t)NP_SHDR_INVENTORY_PART_TYPE, m->part_type,
                         text_len(m->part_type, NP_SHDR_PART_TYPE_MAX_LEN));
            }
        }
        row_end(e);
    }
}

static void emit_faults(emitter_t *e, const np_fault_state_entry_t *f, size_t n)
{
    static const char HEX[] = "0123456789ABCDEF";

    section(e, (uint8_t)NP_SHDR_TABLE_FAULT_LOG, (uint16_t)n);
    for (size_t i = 0u; i < n; i++) {
        char type[NP_SHDR_FAULT_TYPE_MAX_LEN + 1u];
        const char *name = np_shdr_mod_type_name(f[i].mod_type);
        size_t len = 0u;
        while (name[len] != '\0' && len < NP_SHDR_FAULT_TYPE_MAX_LEN - 3u) {   /* the tests hold every name to this */
            type[len] = name[len];
            len++;
        }
        type[len++] = '_';
        type[len++] = HEX[f[i].code >> 4];
        type[len++] = HEX[f[i].code & 0x0Fu];
        row_begin(e);
        put_integer(e, (uint8_t)NP_SHDR_FAULT_SEQ, f[i].fault_seq);
        put_text(e, (uint8_t)NP_SHDR_FAULT_TYPE, type, len);
        put_text(e, (uint8_t)NP_SHDR_FAULT_SOURCE, FAULT_SOURCE, NP_SHDR_FAULT_SOURCE_LEN);
        put_boolean(e, (uint8_t)NP_SHDR_FAULT_CLEARED, f[i].cleared);
        row_end(e);
    }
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

    /* devices (1): the helmet's identity and its record_seq, in column order. */
    section_one_row(e, (uint8_t)NP_SHDR_TABLE_DEVICES);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_DEVICE_MODEL, id->device_model, n->model);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_HW_REVISION, id->hw_revision, n->hw);
    put_date(e, (uint8_t)NP_SHDR_DEVICES_MANUFACTURE_DATE, id->manufacture_year, id->manufacture_month);
    put_text(e, (uint8_t)NP_SHDR_DEVICES_FACTORY_ID, id->factory_id, n->factory);
    put_integer(e, (uint8_t)NP_SHDR_DEVICES_RECORD_SEQ, s->record_seq);
    row_end(e);

    if (s->inventory != NULL) {
        emit_inventory(e, s->inventory);
    }

    /* accessory_port_auth (10), REQ-FWHUB-142: a row for every slot, so a row's presence says nothing about which
     * accessories are used (CLAUDE.md §5.1 rule 2); none while the verdicts are unknown. */
    if (s->ports_known) {
        section(e, (uint8_t)NP_SHDR_TABLE_ACCESSORY_PORT_AUTH, (uint16_t)NP_SHDR_PORT_SLOTS);
        for (uint16_t slot = 0u; slot < NP_SHDR_PORT_SLOTS; slot++) {
            row_begin(e);
            put_smallint(e, (uint8_t)NP_SHDR_PORT_AUTH_ACCESSORY_SLOT, slot);
            put_boolean(e, (uint8_t)NP_SHDR_PORT_AUTH_AUTH_FAILED, ((s->port_failed_mask >> slot) & 1u) != 0u);
            row_end(e);
        }
    }

    if (s->irlt_known) {
        section_one_row(e, (uint8_t)NP_SHDR_TABLE_IRLT_TELEMETRY);
        put_boolean(e, (uint8_t)NP_SHDR_IRLT_REGULATORY_CLEARED, s->irlt_cleared);
        row_end(e);
    }
    if (s->n_faults != 0u) {
        emit_faults(e, s->faults, s->n_faults);
    }
    if (s->storage_known) {
        section_one_row(e, (uint8_t)NP_SHDR_TABLE_STORAGE_HEALTH);
        put_smallint(e, (uint8_t)NP_SHDR_STORAGE_PRE_EOL_INFO, s->storage.pre_eol_info);
        put_smallint(e, (uint8_t)NP_SHDR_STORAGE_WEAR_SLC, s->storage.wear_slc);
        put_boolean(e, (uint8_t)NP_SHDR_STORAGE_EOL_BLOCK, s->storage.eol_block);
        row_end(e);
    }

    /* Nothing else (REQ-FWHUB-127): the consumable counts are counts of use and stay on the helmet (OI-PRIV-82
     * Q4 A, Q4a A; schema revision I has no consumable_counts table). */

    if (e->buf != NULL) {
        e->buf[HDR_SECTIONS_AT] = e->sections;
    }
}

/* ── API ─────────────────────────────────────────────────────────────────── */

/* The encoder.  allow_zero_seq: the builder's content encoding, record_seq written as 0; never a record sent.
 * *content_len: the bytes before the fill. */
static np_hub_status_t encode(const np_shdr_snapshot_t *s, bool allow_zero_seq, uint8_t *out, size_t cap,
                              size_t *len_out, size_t *content_len)
{
    text_lens_t n = { 0u, 0u, 0u };
    emitter_t e;

    if (s == NULL || out == NULL || len_out == NULL || !snapshot_ok(s, &n) ||
        (s->record_seq == 0u && !allow_zero_seq)) {
        return refuse(NP_HUB_ERR_INVALID_ARG, out, cap, len_out);
    }

    memset(&e, 0, sizeof e);          /* first pass: count */
    emit(&e, s, &n);
    if (cap < NP_SHDR_REC_LEN || e.at > NP_SHDR_REC_LEN) {   /* the second is impossible: NP_SHDR_REC_MAX_LEN bounds it */
        return refuse(NP_HUB_ERR_PARAMS_TOO_LONG, out, cap, len_out);
    }
    *content_len = e.at;

    memset(out, 0, NP_SHDR_REC_LEN);  /* the fill: every record is one length (REQ-FWHUB-152) */
    memset(&e, 0, sizeof e);          /* second pass: write */
    e.buf = out;
    emit(&e, s, &n);
    *len_out = NP_SHDR_REC_LEN;
    return NP_HUB_OK;
}

np_hub_status_t np_shdr_record_encode(const np_shdr_snapshot_t *s, uint8_t *out, size_t cap, size_t *len_out)
{
    size_t content_len;
    return encode(s, false, out, cap, len_out, &content_len);
}

np_hub_status_t np_shdr_record_build(const np_shdr_identity_t *id, const np_shdr_inventory_t *inv,
                                     np_shdr_seq_state_t *seq, uint8_t *out, size_t cap, size_t *len_out)
{
    np_shdr_snapshot_t snap;
    np_fault_state_entry_t faults[NP_FAULT_STATE_ENTRIES];
    uint8_t digest[NP_SHA256_SIZE];
    size_t content_len = 0u;
    np_hub_status_t st;

    if (id == NULL || seq == NULL) {
        return refuse(NP_HUB_ERR_NOT_PRESENT, out, cap, len_out);   /* the hub keeps neither yet */
    }

    memset(&snap, 0, sizeof snap);
    snap.identity = *id;
    snap.inventory = inv;
#if NP_SHDR_REC_PORTS_WIRED
    snap.ports_known = np_port_auth_get(&snap.port_failed_mask) == NP_HUB_OK;   /* REQ-FWHUB-142 (c) */
#endif
    snap.irlt_known = true;
    snap.irlt_cleared = NP_IRLT_REGULATORY_CLEARED != 0;
    np_log_lock();
    if (np_fault_state_get(faults, NP_FAULT_STATE_ENTRIES, &snap.n_faults) == NP_HUB_OK) {   /* unknown: n_faults 0 */
        snap.faults = faults;
    }
    np_log_unlock();
    snap.storage_known = np_storage_health_get(&snap.storage) == NP_HUB_OK;

    /* The content: the record with record_seq written as 0.  A content the record cannot carry is refused here. */
    st = encode(&snap, true, out, cap, len_out, &content_len);
    if (st != NP_HUB_OK) {
        return st;
    }
    np_sha256(out, (uint32_t)content_len, digest);

    /* record_seq advances exactly when the content changed (REQ-FWHUB-126 (e); OI-PRIV-123 (1)). */
    const bool same = seq->record_seq != 0u && memcmp(seq->content_sha256, digest, sizeof digest) == 0;
    if (!same && seq->record_seq >= NP_SHDR_INTEGER_MAX) {
        return refuse(NP_HUB_ERR_INVALID_ARG, out, cap, len_out);   /* never wrapped */
    }
    snap.record_seq = same ? seq->record_seq : seq->record_seq + 1u;

    st = np_shdr_record_encode(&snap, out, cap, len_out);
    if (st == NP_HUB_OK) {
        seq->record_seq = snap.record_seq;
        memcpy(seq->content_sha256, digest, sizeof digest);
    }
    return st;
}

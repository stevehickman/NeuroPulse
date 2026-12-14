/*
 * np_shdr_record_tests — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; NP-FW-HUB-001 §6.12; OI-FLEET-02)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * Linked for real: np_shdr_record.c.  Doubles: np_log_session_count() (the count in force, REQ-FWHUB-123) and
 * np_cons_read(), so each test sets what they answer (np_session_log's and np_consumables' own tests test them).
 * np_cons_read()'s double leaves its counts in the caller's buffer whatever it answers, so a builder that took the
 * counts from a read that failed would be seen.  np_session_count_load() is doubled too, answering a count behind
 * the one in force and counting its calls, so a builder that read the Config record alone would be seen.
 *
 * The record is read back by walk(), a reader of §6.12 for the two tables the hub writes, written from the section
 * and not from the encoder: it refuses what §6.12 refuses, a table or column the hub does not write, and a negative
 * INTEGER (a wrapped count).  test_walk_refuses_what_6_12_refuses shows it is not vacuous.
 *
 * The golden records (REQ-FWHUB-125 (e), REQ-SHDR-21 (c)): common/testdata/shdr-record-golden.json is what
 * golden_json() makes from np_shdr_record_encode()'s output for the four snapshots in GOLDEN.  With
 * NP_SHDR_REGEN_GOLDEN=1 the test rewrites the file; otherwise it fails unless the committed file is byte for byte
 * what it would write.  The fleet ingest's tests read the file (infra/fleet/ingest/src/record.rs), so its structure
 * is a contract: each record's rows are the values it was written from, by the schema's column names.
 */

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "np_consumables.h"
#include "np_session_count.h"
#include "np_session_log.h"
#include "np_shdr_record.h"

#ifndef NP_SHDR_GOLDEN_JSON
#error "NP_SHDR_GOLDEN_JSON must name common/testdata/shdr-record-golden.json"
#endif

#define COUNT_OF(a) (sizeof (a) / sizeof (a)[0])

static int g_failures = 0;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) {
        g_failures++;
    }
}

static void checkf(int cond, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void checkf(int cond, const char *fmt, ...)
{
    char name[256];
    va_list ap;

    va_start(ap, fmt);
    (void)vsnprintf(name, sizeof name, fmt, ap);
    va_end(ap);
    check(cond, name);
}

static bool all_zero(const uint8_t *p, size_t n)
{
    for (size_t i = 0u; i < n; i++) {
        if (p[i] != 0u) {
            return false;
        }
    }
    return true;
}

static bool all_byte(const uint8_t *p, size_t n, uint8_t v)
{
    for (size_t i = 0u; i < n; i++) {
        if (p[i] != v) {
            return false;
        }
    }
    return true;
}

/* ── Doubles ────────────────────────────────────────────────────────────── */

static uint32_t        g_log_count;        /* the count in force, np_log_session_count() */
static np_hub_status_t g_config_status;    /* the Config record, np_session_count_load(): never the record's source */
static uint32_t        g_config_count;
static unsigned        g_config_loads;

uint32_t np_log_session_count(void)
{
    return g_log_count;
}

np_hub_status_t np_session_count_load(uint32_t *out)
{
    g_config_loads++;
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    *out = g_config_count;   /* behind the count in force, as after a failed save */
    return g_config_status;
}

static np_hub_status_t g_cons_status;
static uint32_t        g_cons_counts[NP_CONS_KIND_COUNT];
static size_t          g_cons_len;

np_hub_status_t np_cons_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    if (buf == NULL || len_out == NULL || cap < NP_CONS_WIRE_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    for (size_t k = 0u; k < NP_CONS_KIND_COUNT; k++) {   /* 4 × u32 little-endian, kind order */
        buf[4u * k]      = (uint8_t)(g_cons_counts[k] & 0xFFu);
        buf[4u * k + 1u] = (uint8_t)((g_cons_counts[k] >> 8) & 0xFFu);
        buf[4u * k + 2u] = (uint8_t)((g_cons_counts[k] >> 16) & 0xFFu);
        buf[4u * k + 3u] = (uint8_t)(g_cons_counts[k] >> 24);
    }
    if (g_cons_status != NP_HUB_OK) {
        return g_cons_status;   /* the counts are left in buf */
    }
    *len_out = g_cons_len;
    return NP_HUB_OK;
}

/* Both stores readable, holding GOLDEN[0]'s values. */
static void stores_reset(void)
{
    g_log_count = 1234u;
    g_config_status = NP_HUB_OK;
    g_config_count = 1200u;   /* a Config record behind the count in force (REQ-FWHUB-123 (b)) */
    g_config_loads = 0u;
    g_cons_status = NP_HUB_OK;
    g_cons_counts[0] = 1u;   /* intranasal sleeves */
    g_cons_counts[1] = 3u;   /* electrode hydrogel */
    g_cons_counts[2] = 4u;   /* VNS clip pads */
    g_cons_counts[3] = 7u;   /* audio cup foam */
    g_cons_len = NP_CONS_WIRE_LEN;
}

/* ── Fixtures ───────────────────────────────────────────────────────────── */

/* The longest strings each identity column takes: printable ASCII from the space to the tilde, with no '"' or '\',
 * so the golden file needs no escaping. */
static const char MODEL_32[] = "NP-T1-HOME-PREMIUM ~!#$%&'()*+,.";
static const char HW_REVISION_16[] = "REV-Z9 <=>?@[]^_";
static const char FACTORY_ID_16[] = "`{|}~ FACTORY-99";
typedef char model_32_is_32[(sizeof MODEL_32 == 33u) ? 1 : -1];
typedef char hw_revision_16_is_16[(sizeof HW_REVISION_16 == 17u) ? 1 : -1];
typedef char factory_id_16_is_16[(sizeof FACTORY_ID_16 == 17u) ? 1 : -1];

typedef struct {
    const char        *name;
    np_shdr_snapshot_t s;
} golden_t;

/* The golden records, in the file's order.  The fleet ingest's tests depend on the first one's byte lengths. */
static const golden_t GOLDEN[] = {
    { "identity_and_consumables",
      { .identity = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                      .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" },
        .session_count = 1234u, .usb_c_insertion_count = 56u,
        .consumables_known = true, .consumables = { 1u, 3u, 4u, 7u } } },
    { "consumables_unreadable",
      { .identity = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                      .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" },
        .session_count = 9u, .usb_c_insertion_count = 12u,
        .consumables_known = false, .consumables = { 0u, 0u, 0u, 0u } } },
    { "new_device",
      { .identity = { .device_model = "NP-T1-CORE", .hw_revision = "A",
                      .manufacture_year = 2026u, .manufacture_month = 1u, .factory_id = "X" },
        .session_count = 0u, .usb_c_insertion_count = 1u,
        .consumables_known = true, .consumables = { 0u, 0u, 0u, 0u } } },
    { "largest_values",
      { .identity = { .device_model = MODEL_32, .hw_revision = HW_REVISION_16,
                      .manufacture_year = 9999u, .manufacture_month = 12u, .factory_id = FACTORY_ID_16 },
        .session_count = 2147483647u, .usb_c_insertion_count = 2147483647u,
        .consumables_known = true,
        .consumables = { 2147483647u, 2147483647u, 2147483647u, 2147483647u } } },
};

/* GOLDEN[0], by hand from §6.12. */
static const uint8_t EXPECTED_IDENTITY_AND_CONSUMABLES[] = {
    0x4E, 0x50, 0x53, 0x52, 0x01, 0x47, 0x02, 0x00,        /* NPSR, format 1, 'G', 2 sections, reserved   */
    0x01, 0x00, 0x01,                                        /* devices, one row                             */
    0x06,                                                    /* six fields                                   */
    0x01, 0x0E, 'N', 'P', '-', 'T', '1', '-', 'H', 'O', 'M', 'E', '-', 'S', 'T', 'D',   /* 1 device_model    */
    0x02, 0x01, 'B',                                         /* 2 hw_revision                                */
    0x03, 0x07, 0xEA, 0x0B,                                  /* 3 manufacture_date: 2026, 11                 */
    0x04, 0x03, 'F', '0', '1',                               /* 4 factory_id                                 */
    0x05, 0x00, 0x00, 0x04, 0xD2,                            /* 5 session_count 1234                         */
    0x06, 0x00, 0x00, 0x00, 0x38,                            /* 6 usb_c_insertion_count 56                   */
    0x0F, 0x00, 0x01,                                        /* consumable_counts, one row                   */
    0x04,                                                    /* four fields                                  */
    0x01, 0x00, 0x00, 0x00, 0x03,                            /* 1 electrode_tip_sessions ← kind 1            */
    0x02, 0x00, 0x00, 0x00, 0x04,                            /* 2 vns_pad_sessions ← kind 2                  */
    0x03, 0x00, 0x00, 0x00, 0x01,                            /* 3 intranasal_sleeve_uses ← kind 0            */
    0x04, 0x00, 0x00, 0x00, 0x07,                            /* 4 audio_cup_sessions ← kind 3                */
};

/* GOLDEN[1], by hand from §6.12: no consumables, so one section, and nothing after the devices row. */
static const uint8_t EXPECTED_CONSUMABLES_UNREADABLE[] = {
    0x4E, 0x50, 0x53, 0x52, 0x01, 0x47, 0x01, 0x00,        /* NPSR, format 1, 'G', 1 section, reserved     */
    0x01, 0x00, 0x01,
    0x06,
    0x01, 0x0E, 'N', 'P', '-', 'T', '1', '-', 'H', 'O', 'M', 'E', '-', 'S', 'T', 'D',
    0x02, 0x01, 'B',
    0x03, 0x07, 0xEA, 0x0B,
    0x04, 0x03, 'F', '0', '1',
    0x05, 0x00, 0x00, 0x00, 0x09,                            /* 5 session_count 9                            */
    0x06, 0x00, 0x00, 0x00, 0x0C,                            /* 6 usb_c_insertion_count 12                   */
};

/* ── walk(): a reader of §6.12 for the two tables the hub writes ───────── */

enum { T_BOOLEAN, T_SMALLINT, T_INTEGER, T_DATE, T_VARCHAR };

typedef struct {
    int     type;
    uint8_t max;   /* VARCHAR(max) */
} col_t;

/* Schema revision G as §6.12's table states it.  From the document, not from np_shdr_record.h. */
static const col_t DEVICES_COLUMNS[] = {
    { T_VARCHAR, 32u },   /* 1 device_model          */
    { T_VARCHAR, 16u },   /* 2 hw_revision           */
    { T_DATE, 0u },       /* 3 manufacture_date      */
    { T_VARCHAR, 16u },   /* 4 factory_id            */
    { T_INTEGER, 0u },    /* 5 session_count         */
    { T_INTEGER, 0u },    /* 6 usb_c_insertion_count */
    { T_INTEGER, 0u },    /* 7 supercap_cycle_count  */
    { T_SMALLINT, 0u },   /* 8 factory_reset_count   */
    { T_BOOLEAN, 0u },    /* 9 device_transferred    */
};
static const col_t CONSUMABLE_COUNTS_COLUMNS[] = {
    { T_INTEGER, 0u },    /* 1 electrode_tip_sessions  */
    { T_INTEGER, 0u },    /* 2 vns_pad_sessions        */
    { T_INTEGER, 0u },    /* 3 intranasal_sleeve_uses  */
    { T_INTEGER, 0u },    /* 4 audio_cup_sessions      */
    { T_INTEGER, 0u },    /* 5 audio_cup_mesh_sessions */
};

typedef struct {
    uint8_t table;
    uint8_t column;
    size_t  at;   /* the value's first byte: a VARCHAR's length byte */
} wfield_t;

typedef struct {
    bool        ok;
    const char *why;            /* the first thing that broke §6.12 */
    uint8_t     sections;
    uint8_t     table[2];       /* in record order */
    uint16_t    rows[2];
    size_t      nfields;
    wfield_t    f[16];
    size_t      devices_end;    /* just past the devices section */
} walk_t;

static void walk(const uint8_t *r, size_t len, walk_t *w)
{
    size_t at = 8u;
    uint8_t last_table = 0u;

    memset(w, 0, sizeof *w);
    w->why = "";
    if (len < 8u) { w->why = "shorter than the header"; return; }
    if (memcmp(r, "NPSR", 4u) != 0) { w->why = "magic"; return; }
    if (r[4] != 1u) { w->why = "format"; return; }
    if (r[5] != (uint8_t)'G') { w->why = "schema revision"; return; }
    if (r[7] != 0u) { w->why = "reserved byte"; return; }
    w->sections = r[6];
    if (w->sections < 1u || w->sections > 23u) { w->why = "section count"; return; }

    for (unsigned s = 0u; s < w->sections; s++) {
        const col_t *cols;
        size_t ncols;
        if (len - at < 3u) { w->why = "a section header past the end"; return; }
        const uint8_t table = r[at];
        const uint16_t rows = (uint16_t)(((unsigned)r[at + 1u] << 8) | r[at + 2u]);
        at += 3u;
        if (table <= last_table) { w->why = "tables not ascending"; return; }
        if (last_table == 0u && table != 1u) { w->why = "the first section is not devices"; return; }
        if (table == 1u) {
            cols = DEVICES_COLUMNS;
            ncols = COUNT_OF(DEVICES_COLUMNS);
        } else if (table == 15u) {
            cols = CONSUMABLE_COUNTS_COLUMNS;
            ncols = COUNT_OF(CONSUMABLE_COUNTS_COLUMNS);
        } else {
            w->why = "a table the hub does not write";
            return;
        }
        if (rows == 0u || (table == 1u && rows != 1u)) { w->why = "row count"; return; }
        if (s < COUNT_OF(w->table)) {
            w->table[s] = table;
            w->rows[s] = rows;
        }
        last_table = table;

        for (unsigned row = 0u; row < rows; row++) {
            uint8_t last_col = 0u;
            if (at >= len) { w->why = "a row past the end"; return; }
            const uint8_t nf = r[at++];
            if (nf == 0u || nf > ncols) { w->why = "field count"; return; }
            for (unsigned k = 0u; k < nf; k++) {
                size_t vlen;
                if (at >= len) { w->why = "a field past the end"; return; }
                const uint8_t col = r[at++];
                if (col <= last_col || col > ncols) { w->why = "columns not ascending, or no such column"; return; }
                last_col = col;
                const col_t *c = &cols[col - 1u];
                switch (c->type) {
                case T_BOOLEAN:  vlen = 1u; break;
                case T_SMALLINT: vlen = 2u; break;
                case T_INTEGER:  vlen = 4u; break;
                case T_DATE:     vlen = 3u; break;
                default:
                    if (at >= len) { w->why = "a VARCHAR past the end"; return; }
                    if (r[at] > c->max) { w->why = "a VARCHAR longer than its column"; return; }
                    vlen = 1u + (size_t)r[at];
                    break;
                }
                if (len - at < vlen) { w->why = "a value past the end"; return; }
                if (c->type == T_BOOLEAN && r[at] > 1u) { w->why = "a BOOLEAN not 0 or 1"; return; }
                if (c->type == T_INTEGER && (r[at] & 0x80u) != 0u) {
                    w->why = "a negative INTEGER: every one the hub writes is a count";
                    return;
                }
                if (c->type == T_DATE) {
                    const unsigned year = ((unsigned)r[at] << 8) | r[at + 1u];
                    if (year < 1u || year > 9999u || r[at + 2u] < 1u || r[at + 2u] > 12u) {
                        w->why = "a DATE out of range";
                        return;
                    }
                }
                if (c->type == T_VARCHAR) {
                    for (size_t i = 1u; i < vlen; i++) {
                        if (r[at + i] < 0x20u || r[at + i] > 0x7Eu) { w->why = "a VARCHAR byte not printable"; return; }
                    }
                }
                if (w->nfields == COUNT_OF(w->f)) { w->why = "more fields than this reader holds"; return; }
                w->f[w->nfields].table = table;
                w->f[w->nfields].column = col;
                w->f[w->nfields].at = at;
                w->nfields++;
                at += vlen;
            }
        }
        if (table == 1u) {
            w->devices_end = at;
        }
    }
    if (at != len) { w->why = "bytes after the last section"; return; }
    w->ok = true;
}

static const wfield_t *find(const walk_t *w, uint8_t table, uint8_t column)
{
    for (size_t i = 0u; i < w->nfields; i++) {
        if (w->f[i].table == table && w->f[i].column == column) {
            return &w->f[i];
        }
    }
    return NULL;
}

/* The INTEGER at (table, column) is v, big-endian. */
static bool int_is(const uint8_t *r, const walk_t *w, uint8_t table, uint8_t column, uint32_t v)
{
    const wfield_t *f = find(w, table, column);
    return f != NULL &&
           r[f->at] == (uint8_t)(v >> 24) && r[f->at + 1u] == (uint8_t)((v >> 16) & 0xFFu) &&
           r[f->at + 2u] == (uint8_t)((v >> 8) & 0xFFu) && r[f->at + 3u] == (uint8_t)(v & 0xFFu);
}

/* The VARCHAR at (table, column) is its length byte, then s. */
static bool text_is(const uint8_t *r, const walk_t *w, uint8_t table, uint8_t column, const char *s)
{
    const wfield_t *f = find(w, table, column);
    const size_t n = strlen(s);
    return f != NULL && (size_t)r[f->at] == n && memcmp(&r[f->at + 1u], s, n) == 0;
}

/* manufacture_date is the year, then the month. */
static bool date_is(const uint8_t *r, const walk_t *w, uint16_t year, uint8_t month)
{
    const wfield_t *f = find(w, 1u, 3u);
    return f != NULL && r[f->at] == (uint8_t)(year >> 8) && r[f->at + 1u] == (uint8_t)(year & 0xFFu) &&
           r[f->at + 2u] == month;
}

static size_t fields_in(const walk_t *w, uint8_t table)
{
    size_t n = 0u;
    for (size_t i = 0u; i < w->nfields; i++) {
        if (w->f[i].table == table) {
            n++;
        }
    }
    return n;
}

/* Encode s into rec (NP_SHDR_REC_MAX_LEN) and walk it. */
static bool encode_and_walk(const np_shdr_snapshot_t *s, uint8_t *rec, size_t *len, walk_t *w)
{
    *len = 0u;
    if (np_shdr_record_encode(s, rec, NP_SHDR_REC_MAX_LEN, len) != NP_HUB_OK) {
        memset(w, 0, sizeof *w);
        w->why = "refused by the encoder";
        return false;
    }
    walk(rec, *len, w);
    return w->ok;
}

/* ── The golden file ────────────────────────────────────────────────────── */

static const char GOLDEN_COMMENT[] =
    "SHDR fleet records written by np_shdr_record_encode() (NP-FW-HUB-001 6.12; REQ-FWHUB-125 (e), "
    "REQ-SHDR-21 (c)). Made by firmware/hub_control/tests/np_shdr_record_tests.c (NP_SHDR_REGEN_GOLDEN=1); "
    "read by infra/fleet/ingest/src/record.rs. Each record's rows are the values it was written from, by the "
    "schema's column names.";

static char   g_json[16384];
static size_t g_json_len;
static bool   g_json_broken;   /* the buffer overflowed, or a golden snapshot was refused */

static void jprintf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void jprintf(const char *fmt, ...)
{
    const size_t room = sizeof g_json - g_json_len;
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(&g_json[g_json_len], room, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= room) {
        g_json_broken = true;
        return;
    }
    g_json_len += (size_t)n;
}

/* A JSON string.  The golden values need no escaping; '"' and '\' are escaped all the same. */
static void jstring(const char *s)
{
    jprintf("\"");
    for (; *s != '\0'; s++) {
        if (*s == '"' || *s == '\\') {
            jprintf("\\%c", *s);
        } else {
            jprintf("%c", *s);
        }
    }
    jprintf("\"");
}

/* One record: its name, its bytes, and the rows it was written from, by the schema's column names.  The kind to
 * column mapping is §6.12's table, stated here apart from the encoder's. */
static void json_record(const golden_t *g, const uint8_t *rec, size_t len, bool last)
{
    const np_shdr_snapshot_t *s = &g->s;
    const np_shdr_identity_t *id = &s->identity;

    jprintf("    {\n");
    jprintf("      \"name\": ");
    jstring(g->name);
    jprintf(",\n");
    jprintf("      \"hex\": \"");
    for (size_t i = 0u; i < len; i++) {
        jprintf("%02x", (unsigned)rec[i]);
    }
    jprintf("\",\n");
    jprintf("      \"rows\": {\n");
    jprintf("        \"devices\": [\n");
    jprintf("          {\n");
    jprintf("            \"device_model\": ");
    jstring(id->device_model);
    jprintf(",\n");
    jprintf("            \"hw_revision\": ");
    jstring(id->hw_revision);
    jprintf(",\n");
    jprintf("            \"manufacture_date\": \"%04u-%02u-01\",\n",
            (unsigned)id->manufacture_year, (unsigned)id->manufacture_month);
    jprintf("            \"factory_id\": ");
    jstring(id->factory_id);
    jprintf(",\n");
    jprintf("            \"session_count\": %lu,\n", (unsigned long)s->session_count);
    jprintf("            \"usb_c_insertion_count\": %lu\n", (unsigned long)s->usb_c_insertion_count);
    jprintf("          }\n");
    jprintf("        ]%s\n", s->consumables_known ? "," : "");
    if (s->consumables_known) {
        jprintf("        \"consumable_counts\": [\n");
        jprintf("          {\n");
        jprintf("            \"electrode_tip_sessions\": %lu,\n", (unsigned long)s->consumables[1]);   /* hydrogel */
        jprintf("            \"vns_pad_sessions\": %lu,\n", (unsigned long)s->consumables[2]);         /* VNS pads */
        jprintf("            \"intranasal_sleeve_uses\": %lu,\n", (unsigned long)s->consumables[0]);   /* sleeves  */
        jprintf("            \"audio_cup_sessions\": %lu\n", (unsigned long)s->consumables[3]);        /* foam     */
        jprintf("          }\n");
        jprintf("        ]\n");
    }
    jprintf("      }\n");
    jprintf("    }%s\n", last ? "" : ",");
}

static void golden_json(void)
{
    g_json_len = 0u;
    g_json_broken = false;
    jprintf("{\n");
    jprintf("  \"_comment\": ");
    jstring(GOLDEN_COMMENT);
    jprintf(",\n");
    jprintf("  \"format\": %u,\n", (unsigned)NP_SHDR_REC_FORMAT);
    jprintf("  \"schema\": \"%c\",\n", (char)NP_SHDR_REC_SCHEMA);
    jprintf("  \"records\": [\n");
    for (size_t i = 0u; i < COUNT_OF(GOLDEN); i++) {
        uint8_t rec[NP_SHDR_REC_MAX_LEN];
        size_t len = 0u;
        if (np_shdr_record_encode(&GOLDEN[i].s, rec, sizeof rec, &len) != NP_HUB_OK) {
            g_json_broken = true;
        }
        json_record(&GOLDEN[i], rec, len, i + 1u == COUNT_OF(GOLDEN));
    }
    jprintf("  ]\n");
    jprintf("}\n");
}

/* ── The reader ─────────────────────────────────────────────────────────── */

/* @verifies-none harness self-check: walk() refuses what §6.12 refuses, so a record it reads is one the ingest reads */
static void test_walk_refuses_what_6_12_refuses(void)
{
    static const struct {
        size_t      at;
        uint8_t     v;
        const char *what;
    } MUTATIONS[] = {
        { 0u, 'X', "a wrong magic" },
        { 4u, 2u, "another format" },
        { 5u, 'H', "another schema revision" },
        { 7u, 1u, "a reserved byte not 0" },
        { 6u, 0u, "no sections" },
        { 6u, 3u, "more sections than follow" },
        { 8u, 15u, "a first section that is not devices" },
        { 10u, 2u, "two devices rows" },
        { 11u, 0u, "a row of no fields" },
        { 28u, 1u, "columns not ascending" },
        { 13u, 33u, "a VARCHAR(32) of 33 bytes" },
        { 14u, 0x1Fu, "a VARCHAR byte below the space" },
        { 34u, 13u, "month 13" },
        { 41u, 0x80u, "a negative INTEGER" },
        { 50u, 1u, "a table repeated" },
        { 50u, 2u, "a table the hub does not write" },
        { 53u, 5u, "a field count above the fields that follow" },
    };
    uint8_t r[sizeof EXPECTED_IDENTITY_AND_CONSUMABLES + 1u];
    walk_t w;

    walk(EXPECTED_IDENTITY_AND_CONSUMABLES, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES, &w);
    check(w.ok && w.nfields == 10u, "walk() reads the hand-written record (control)");
    for (size_t i = 0u; i < COUNT_OF(MUTATIONS); i++) {
        memcpy(r, EXPECTED_IDENTITY_AND_CONSUMABLES, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES);
        r[MUTATIONS[i].at] = MUTATIONS[i].v;
        walk(r, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES, &w);
        checkf(!w.ok, "walk() refuses %s (%s)", MUTATIONS[i].what, w.why);
    }
    walk(EXPECTED_IDENTITY_AND_CONSUMABLES, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES - 1u, &w);
    checkf(!w.ok, "walk() refuses a record cut short (%s)", w.why);
    memcpy(r, EXPECTED_IDENTITY_AND_CONSUMABLES, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES);
    r[sizeof EXPECTED_IDENTITY_AND_CONSUMABLES] = 0u;
    walk(r, sizeof r, &w);
    checkf(!w.ok, "walk() refuses a byte after the last section (%s)", w.why);
}

/* ── REQ-FWHUB-125: the wire format ─────────────────────────────────────── */

/* @verifies REQ-FWHUB-125#a */
static void test_header_sections_rows_and_fields_are_laid_out_as_stated(void)
{
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;

    check(np_shdr_record_encode(&GOLDEN[0].s, rec, sizeof rec, &len) == NP_HUB_OK &&
          len == sizeof EXPECTED_IDENTITY_AND_CONSUMABLES &&
          memcmp(rec, EXPECTED_IDENTITY_AND_CONSUMABLES, len) == 0,
          "header (NPSR, format 1, 'G', 2 sections, 0), devices (table, row count 1, six fields of column + value), "
          "consumable_counts (the same, four fields), byte for byte");
    walk(rec, len, &w);
    check(w.ok, "and a reader of 6.12 reads it to the last byte");

    check(np_shdr_record_encode(&GOLDEN[1].s, rec, sizeof rec, &len) == NP_HUB_OK &&
          len == sizeof EXPECTED_CONSUMABLES_UNREADABLE &&
          memcmp(rec, EXPECTED_CONSUMABLES_UNREADABLE, len) == 0,
          "consumables unknown: the section count is 1 and the record ends with the devices row, byte for byte");
    walk(rec, len, &w);
    check(w.ok, "and a reader of 6.12 reads it to the last byte");
}

/* @verifies REQ-FWHUB-125#b */
static void test_values_are_encoded_by_their_column_type(void)
{
    np_shdr_snapshot_t s = GOLDEN[0].s;
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;
    const wfield_t *f;

    s.session_count = 0x01020304u;
    s.usb_c_insertion_count = 0x7F00A0B0u;
    s.consumables[0] = 0x0A0B0C0Du;
    s.consumables[1] = 0x11223344u;
    s.consumables[2] = 0x55667700u;
    s.consumables[3] = 0x00000001u;
    check(encode_and_walk(&s, rec, &len, &w), "a snapshot of distinct bytes encodes and reads back");
    f = find(&w, 1u, 5u);
    check(f != NULL && rec[f->at] == 0x01u && rec[f->at + 1u] == 0x02u && rec[f->at + 2u] == 0x03u &&
          rec[f->at + 3u] == 0x04u, "INTEGER: four bytes, most significant first (0x01020304 is 01 02 03 04)");
    check(int_is(rec, &w, 1u, 6u, 0x7F00A0B0u) && int_is(rec, &w, 15u, 1u, 0x11223344u) &&
          int_is(rec, &w, 15u, 2u, 0x55667700u) && int_is(rec, &w, 15u, 3u, 0x0A0B0C0Du) &&
          int_is(rec, &w, 15u, 4u, 0x00000001u), "every INTEGER the record carries is big-endian");
    f = find(&w, 1u, 1u);
    check(f != NULL && rec[f->at] == 14u && memcmp(&rec[f->at + 1u], "NP-T1-HOME-STD", 14u) == 0,
          "VARCHAR: a length byte (14), then the text, no terminator");
    check(text_is(rec, &w, 1u, 2u, "B") && text_is(rec, &w, 1u, 4u, "F01"), "VARCHAR: one byte and three");
    f = find(&w, 1u, 3u);
    check(f != NULL && rec[f->at] == 0x07u && rec[f->at + 1u] == 0xEAu && rec[f->at + 2u] == 0x0Bu,
          "DATE: the year in two bytes (2026 is 07 EA), then the month (11)");

    s.identity.manufacture_year = 1u;
    s.identity.manufacture_month = 1u;
    s.session_count = 0u;
    check(encode_and_walk(&s, rec, &len, &w) && date_is(rec, &w, 1u, 1u) && int_is(rec, &w, 1u, 5u, 0u),
          "DATE 0001-01 is 00 01 01; INTEGER 0 is four zero bytes");

    check(encode_and_walk(&GOLDEN[3].s, rec, &len, &w) && text_is(rec, &w, 1u, 1u, MODEL_32) &&
          text_is(rec, &w, 1u, 2u, HW_REVISION_16) && text_is(rec, &w, 1u, 4u, FACTORY_ID_16) &&
          date_is(rec, &w, 9999u, 12u) && int_is(rec, &w, 1u, 5u, 0x7FFFFFFFu) &&
          int_is(rec, &w, 15u, 1u, 0x7FFFFFFFu),
          "the largest values: VARCHAR lengths 32 and 16, DATE 9999-12 (27 0F 0C), INTEGER 2147483647 (7F FF FF FF)");
}

/* @verifies REQ-FWHUB-125#c */
static void test_sections_ascend_from_devices_with_one_row(void)
{
    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        const np_shdr_snapshot_t *s = &GOLDEN[g].s;
        uint8_t rec[NP_SHDR_REC_MAX_LEN];
        size_t len = 0u;
        walk_t w;
        bool ascending = true;

        const bool read = encode_and_walk(s, rec, &len, &w);
        for (size_t i = 1u; i < w.nfields; i++) {
            const unsigned prev = ((unsigned)w.f[i - 1u].table << 8) | w.f[i - 1u].column;
            const unsigned next = ((unsigned)w.f[i].table << 8) | w.f[i].column;
            ascending = ascending && prev < next;
        }
        checkf(read && w.table[0] == 1u && w.rows[0] == 1u &&
               (s->consumables_known ? (w.sections == 2u && w.table[1] == 15u && w.rows[1] == 1u)
                                     : w.sections == 1u) &&
               ascending,
               "%s: devices first with one row%s, tables and columns ascending", GOLDEN[g].name,
               s->consumables_known ? ", then consumable_counts (15)" : ", and no other section");
    }
}

/* @verifies REQ-FWHUB-125#d */
static void test_the_record_carries_no_token_id_or_month(void)
{
    /* Every (table, column) the hub writes, in order.  id, warranty_token, last_seen_month and ingest_month have no
     * column number, and the encoder takes none from its caller. */
    static const uint8_t WRITTEN[][2] = {
        { 1u, 1u }, { 1u, 2u }, { 1u, 3u }, { 1u, 4u }, { 1u, 5u }, { 1u, 6u },
        { 15u, 1u }, { 15u, 2u }, { 15u, 3u }, { 15u, 4u },
    };

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        uint8_t rec[NP_SHDR_REC_MAX_LEN];
        size_t len = 0u;
        walk_t w;
        bool exact;

        const size_t want = GOLDEN[g].s.consumables_known ? COUNT_OF(WRITTEN) : 6u;
        exact = encode_and_walk(&GOLDEN[g].s, rec, &len, &w) && w.nfields == want;
        for (size_t i = 0u; exact && i < want; i++) {
            exact = w.f[i].table == WRITTEN[i][0] && w.f[i].column == WRITTEN[i][1];
        }
        checkf(exact, "%s: only devices 1-6%s and nothing after them: no token, no row id, no month", GOLDEN[g].name,
               GOLDEN[g].s.consumables_known ? " and consumable_counts 1-4" : "");
    }
}

/* @verifies REQ-FWHUB-125#e */
static void test_the_golden_records_are_what_the_encoder_writes(void)
{
    static char file[sizeof g_json + 1u];
    const char *regen = getenv("NP_SHDR_REGEN_GOLDEN");
    size_t flen = 0u;
    bool same;
    FILE *f;

    golden_json();
    check(!g_json_broken, "the four golden snapshots encode, and their JSON fits");
    if (regen != NULL && strcmp(regen, "1") == 0) {
        bool wrote = false;
        f = fopen(NP_SHDR_GOLDEN_JSON, "wb");
        if (f != NULL) {
            wrote = fwrite(g_json, 1u, g_json_len, f) == g_json_len;
            wrote = (fclose(f) == 0) && wrote;
        }
        check(wrote, "NP_SHDR_REGEN_GOLDEN=1: wrote " NP_SHDR_GOLDEN_JSON);
        return;
    }
    f = fopen(NP_SHDR_GOLDEN_JSON, "rb");
    if (f != NULL) {
        flen = fread(file, 1u, sizeof file, f);
        (void)fclose(f);
    }
    same = f != NULL && flen == g_json_len && memcmp(file, g_json, g_json_len) == 0;
    check(same, "common/testdata/shdr-record-golden.json is byte for byte what np_shdr_record_encode() writes for "
                "its four snapshots, with the values they were written from");
    if (!same) {
        size_t i = 0u;
        while (i < flen && i < g_json_len && file[i] == g_json[i]) {
            i++;
        }
        printf("  %s: %zu bytes, expected %zu; first difference at byte %zu.  If the change is meant, run the test "
               "with NP_SHDR_REGEN_GOLDEN=1 and review the diff: the fleet ingest's tests read this file.\n",
               NP_SHDR_GOLDEN_JSON, flen, g_json_len, i);
    }
}

/* ── REQ-FWHUB-126: the devices row, and all or nothing ─────────────────── */

/* @verifies REQ-FWHUB-126#a */
static void test_the_devices_row_carries_identity_session_count_and_insertions(void)
{
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;
    uint32_t ins = 56u;

    stores_reset();
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK &&
          len == sizeof EXPECTED_IDENTITY_AND_CONSUMABLES &&
          memcmp(rec, EXPECTED_IDENTITY_AND_CONSUMABLES, len) == 0,
          "the builder, given GOLDEN[0]'s identity and insertions with its counts in the stores, writes its record");

    stores_reset();
    g_log_count = 0x00ABCDEFu;
    ins = 0x00123456u;
    check(np_shdr_record_build(&GOLDEN[3].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && text_is(rec, &w, 1u, 1u, MODEL_32) && text_is(rec, &w, 1u, 2u, HW_REVISION_16) &&
          date_is(rec, &w, 9999u, 12u) && text_is(rec, &w, 1u, 4u, FACTORY_ID_16),
          "device_model, hw_revision, manufacture_date and factory_id are the caller's identity");
    check(int_is(rec, &w, 1u, 5u, 0x00ABCDEFu), "session_count is np_log_session_count()'s, the count in force");
    check(int_is(rec, &w, 1u, 6u, 0x00123456u), "usb_c_insertion_count is the caller's");
}

/* @verifies REQ-FWHUB-126#b */
static void test_no_identity_or_insertion_count_builds_nothing(void)
{
    uint8_t buf[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    const uint32_t ins = 56u;
    const np_shdr_identity_t *id = &GOLDEN[0].s.identity;

    stores_reset();
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(NULL, &ins, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf), "no identity: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed");
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(id, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf), "no insertion count: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed");
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(NULL, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf), "neither: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed");
    check(np_shdr_record_build(id, &ins, buf, sizeof buf, &len) == NP_HUB_OK && len > 0u,
          "control: with both, the same stores build a record");
}

/* An encode that must be refused: INVALID_ARG, length 0, out[0 .. cap) zeroed and nothing past cap touched. */
static void expect_refused(const np_shdr_snapshot_t *s, const char *what)
{
    uint8_t buf[NP_SHDR_REC_MAX_LEN + 8u];
    size_t len = 77u;

    memset(buf, 0xA5, sizeof buf);
    const np_hub_status_t st = np_shdr_record_encode(s, buf, NP_SHDR_REC_MAX_LEN, &len);
    checkf(st == NP_HUB_ERR_INVALID_ARG && len == 0u && all_zero(buf, NP_SHDR_REC_MAX_LEN) &&
           all_byte(&buf[NP_SHDR_REC_MAX_LEN], 8u, 0xA5u),
           "refused, length 0, the buffer zeroed: %s", what);
}

static void expect_accepted(const np_shdr_snapshot_t *s, const char *what)
{
    uint8_t buf[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;

    checkf(np_shdr_record_encode(s, buf, sizeof buf, &len) == NP_HUB_OK && len > 0u, "control, accepted: %s", what);
}

/* @verifies REQ-FWHUB-126#c */
static void test_a_value_the_record_cannot_carry_refuses_it_whole(void)
{
    static const uint8_t NOT_PRINTABLE[] = { 0x1Fu, 0x7Fu, 0x80u };
    np_shdr_snapshot_t s;
    char text[40];
    uint8_t buf[NP_SHDR_REC_MAX_LEN];
    size_t len = 77u;
    uint32_t ins;

    /* Counts above INTEGER's maximum: never wrapped. */
    s = GOLDEN[0].s; s.session_count = 2147483647u;          expect_accepted(&s, "session_count 2147483647");
    s = GOLDEN[0].s; s.session_count = 2147483648u;          expect_refused(&s, "session_count 2147483648");
    s = GOLDEN[0].s; s.session_count = 0xFFFFFFFFu;          expect_refused(&s, "session_count 4294967295");
    s = GOLDEN[0].s; s.usb_c_insertion_count = 2147483648u;  expect_refused(&s, "usb_c_insertion_count 2147483648");
    for (size_t k = 0u; k < NP_CONS_KIND_COUNT; k++) {
        s = GOLDEN[0].s;
        s.consumables[k] = 2147483648u;
        (void)snprintf(text, sizeof text, "consumable kind %zu at 2147483648", k);
        expect_refused(&s, text);
    }
    s = GOLDEN[0].s;
    s.consumables_known = false;
    s.consumables[0] = 0xFFFFFFFFu;
    expect_accepted(&s, "a count the record leaves out (consumables unknown) is not a value it carries");

    /* Identity strings: missing, empty, too long or not printable ASCII: never cut short. */
    s = GOLDEN[0].s; s.identity.device_model = NULL;  expect_refused(&s, "no device_model");
    s = GOLDEN[0].s; s.identity.hw_revision = NULL;   expect_refused(&s, "no hw_revision");
    s = GOLDEN[0].s; s.identity.factory_id = NULL;    expect_refused(&s, "no factory_id");
    s = GOLDEN[0].s; s.identity.device_model = "";    expect_refused(&s, "an empty device_model");
    s = GOLDEN[0].s; s.identity.hw_revision = "";     expect_refused(&s, "an empty hw_revision");
    s = GOLDEN[0].s; s.identity.factory_id = "";      expect_refused(&s, "an empty factory_id");
    memset(text, 'M', 33u);
    text[33] = '\0';
    s = GOLDEN[0].s; s.identity.device_model = text;  expect_refused(&s, "a 33-byte device_model (VARCHAR(32))");
    text[32] = '\0';
    s = GOLDEN[0].s; s.identity.device_model = text;  expect_accepted(&s, "a 32-byte device_model");
    text[17] = '\0';
    s = GOLDEN[0].s; s.identity.hw_revision = text;   expect_refused(&s, "a 17-byte hw_revision (VARCHAR(16))");
    s = GOLDEN[0].s; s.identity.factory_id = text;    expect_refused(&s, "a 17-byte factory_id (VARCHAR(16))");
    text[16] = '\0';
    s = GOLDEN[0].s; s.identity.hw_revision = text; s.identity.factory_id = text;
    expect_accepted(&s, "a 16-byte hw_revision and factory_id");
    for (size_t b = 0u; b < COUNT_OF(NOT_PRINTABLE); b++) {
        char bad[8];
        char what[80];
        memcpy(bad, "AB?D", 5u);
        bad[2] = (char)NOT_PRINTABLE[b];
        s = GOLDEN[0].s; s.identity.device_model = bad;
        (void)snprintf(what, sizeof what, "device_model holding 0x%02X", (unsigned)NOT_PRINTABLE[b]);
        expect_refused(&s, what);
        s = GOLDEN[0].s; s.identity.hw_revision = bad;
        (void)snprintf(what, sizeof what, "hw_revision holding 0x%02X", (unsigned)NOT_PRINTABLE[b]);
        expect_refused(&s, what);
        s = GOLDEN[0].s; s.identity.factory_id = bad;
        (void)snprintf(what, sizeof what, "factory_id holding 0x%02X", (unsigned)NOT_PRINTABLE[b]);
        expect_refused(&s, what);
    }
    s = GOLDEN[0].s; s.identity.device_model = " ~"; s.identity.hw_revision = " "; s.identity.factory_id = "~";
    expect_accepted(&s, "the space and the tilde, the ends of printable ASCII");

    /* The date: month 1 to 12, year 1 to 9999. */
    s = GOLDEN[0].s; s.identity.manufacture_month = 0u;     expect_refused(&s, "month 0");
    s = GOLDEN[0].s; s.identity.manufacture_month = 13u;    expect_refused(&s, "month 13");
    s = GOLDEN[0].s; s.identity.manufacture_month = 1u;     expect_accepted(&s, "month 1");
    s = GOLDEN[0].s; s.identity.manufacture_month = 12u;    expect_accepted(&s, "month 12");
    s = GOLDEN[0].s; s.identity.manufacture_year = 0u;      expect_refused(&s, "year 0");
    s = GOLDEN[0].s; s.identity.manufacture_year = 10000u;  expect_refused(&s, "year 10000");
    s = GOLDEN[0].s; s.identity.manufacture_year = 1u;      expect_accepted(&s, "year 1");
    s = GOLDEN[0].s; s.identity.manufacture_year = 9999u;   expect_accepted(&s, "year 9999");

    /* Missing arguments. */
    expect_refused(NULL, "no snapshot");
    len = 77u;
    check(np_shdr_record_encode(&GOLDEN[0].s, NULL, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG && len == 0u,
          "refused, length 0: no buffer");
    memset(buf, 0xA5, sizeof buf);
    check(np_shdr_record_encode(&GOLDEN[0].s, buf, sizeof buf, NULL) == NP_HUB_ERR_INVALID_ARG &&
          all_zero(buf, sizeof buf), "refused, the buffer zeroed: nowhere to put the length");

    /* The same through the builder: a stored count above the maximum refuses the whole record. */
    stores_reset();
    ins = 56u;
    g_log_count = 2147483648u;
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG &&
          len == 0u && all_zero(buf, sizeof buf), "builder: a session count of 2147483648 refuses the record");
    stores_reset();
    ins = 2147483648u;
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG &&
          len == 0u && all_zero(buf, sizeof buf), "builder: an insertion count of 2147483648 refuses the record");
    stores_reset();
    ins = 56u;
    g_cons_counts[3] = 2147483648u;
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG &&
          len == 0u && all_zero(buf, sizeof buf),
          "builder: a consumable count of 2147483648 refuses the whole record, not only its table");
}

/* @verifies REQ-FWHUB-126#d */
static void test_a_buffer_the_record_does_not_fit_is_left_zeroed(void)
{
    uint8_t buf[NP_SHDR_REC_MAX_LEN + 8u];
    uint8_t full[NP_SHDR_REC_MAX_LEN];
    size_t len;
    size_t need;
    uint32_t ins = 56u;

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        need = 0u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, full, sizeof full, &need) == NP_HUB_OK, "%s encodes", GOLDEN[g].name);

        memset(buf, 0xA5, sizeof buf);
        len = 77u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, buf, need - 1u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
               all_zero(buf, need - 1u) && all_byte(&buf[need - 1u], sizeof buf - (need - 1u), 0xA5u),
               "%s: one byte short (%zu of %zu) is refused, zeroed, and nothing past it written", GOLDEN[g].name,
               need - 1u, need);

        memset(buf, 0xA5, sizeof buf);
        len = 0u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, buf, need, &len) == NP_HUB_OK && len == need &&
               memcmp(buf, full, need) == 0 && all_byte(&buf[need], sizeof buf - need, 0xA5u),
               "%s: exactly %zu bytes fits, and nothing past it is written", GOLDEN[g].name, need);
    }

    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_encode(&GOLDEN[0].s, buf, 0u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
          all_byte(buf, sizeof buf, 0xA5u), "a buffer of no bytes: refused, length 0, nothing written");

    need = 0u;
    check(np_shdr_record_encode(&GOLDEN[3].s, full, sizeof full, &need) == NP_HUB_OK && need == NP_SHDR_REC_MAX_LEN,
          "the longest record is exactly NP_SHDR_REC_MAX_LEN (120) bytes, so that buffer always fits");

    stores_reset();
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES - 1u, &len) ==
              NP_HUB_ERR_PARAMS_TOO_LONG &&
          len == 0u && all_zero(buf, sizeof EXPECTED_IDENTITY_AND_CONSUMABLES - 1u),
          "builder: one byte short is refused and zeroed");
}

/* @verifies REQ-FWHUB-126#e */
static void test_the_session_count_is_the_one_in_force(void)
{
    static const np_hub_status_t CONFIG_UNREADABLE[] = {
        NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY, NP_HUB_ERR_STORE_BUSY, NP_HUB_ERR_NOT_PRESENT,
    };
    uint8_t buf[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;
    const uint32_t ins = 56u;

    /* A Config commit that failed before a restart leaves the copy beside the SHDR log ahead: the record carries the
     * count in force, never the Config record's lower one, and the builder does not read the Config record at all. */
    stores_reset();
    g_config_count = 5u;
    g_log_count = 9u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len) == NP_HUB_OK, "builds");
    walk(buf, len, &w);
    check(w.ok && int_is(buf, &w, 1u, 5u, 9u), "the Config record behind the count in force: session_count 9, not 5");
    check(g_config_loads == 0u, "the builder reads the count in force, not the Config record");

    /* The Config record's state decides nothing: the count in force already took it into account at bring-up. */
    for (size_t i = 0u; i < COUNT_OF(CONFIG_UNREADABLE); i++) {
        stores_reset();
        g_config_status = CONFIG_UNREADABLE[i];
        g_log_count = 12u;
        len = 0u;
        const np_hub_status_t st = np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len);
        walk(buf, len, &w);
        checkf(st == NP_HUB_OK && w.ok && int_is(buf, &w, 1u, 5u, 12u),
               "a Config record answering %d: the record carries the count in force, 12", (int)CONFIG_UNREADABLE[i]);
    }

    stores_reset();
    g_log_count = 0u;
    len = 0u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, buf, sizeof buf, &len) == NP_HUB_OK, "builds");
    walk(buf, len, &w);
    check(w.ok && int_is(buf, &w, 1u, 5u, 0u), "a new helmet, no session yet: session_count 0");
}

/* ── REQ-FWHUB-127: the consumable counts ──────────────────────────────── */

/* @verifies REQ-FWHUB-127#a */
static void test_the_kept_counts_are_written_by_kind(void)
{
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;
    const uint32_t ins = 56u;

    stores_reset();
    g_cons_counts[0] = 0x01020304u;   /* intranasal sleeves */
    g_cons_counts[1] = 0x05060708u;   /* electrode hydrogel */
    g_cons_counts[2] = 0x090A0B0Cu;   /* VNS clip pads */
    g_cons_counts[3] = 0x0D0E0F10u;   /* audio cup foam */
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && fields_in(&w, 15u) == 4u, "consumable_counts carries the four counts the hub keeps");
    check(int_is(rec, &w, 15u, 1u, 0x05060708u), "electrode_tip_sessions is kind 1, electrode hydrogel");
    check(int_is(rec, &w, 15u, 2u, 0x090A0B0Cu), "vns_pad_sessions is kind 2, VNS clip pads");
    check(int_is(rec, &w, 15u, 3u, 0x01020304u), "intranasal_sleeve_uses is kind 0, intranasal sleeves");
    check(int_is(rec, &w, 15u, 4u, 0x0D0E0F10u), "audio_cup_sessions is kind 3, audio cup foam");

    check(encode_and_walk(&GOLDEN[0].s, rec, &len, &w) && int_is(rec, &w, 15u, 1u, 3u) &&
          int_is(rec, &w, 15u, 2u, 4u) && int_is(rec, &w, 15u, 3u, 1u) && int_is(rec, &w, 15u, 4u, 7u),
          "the encoder maps a snapshot's kinds the same way");
}

/* @verifies REQ-FWHUB-127#b */
static void test_an_unreadable_consumables_record_leaves_the_table_out(void)
{
    static const np_hub_status_t FAILED[] = { NP_HUB_ERR_NOT_PRESENT, NP_HUB_ERR_INVALID_ARG, NP_HUB_ERR_STORE_IO };
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len;
    walk_t w;
    const uint32_t ins = 56u;

    for (size_t i = 0u; i < COUNT_OF(FAILED); i++) {
        stores_reset();
        g_cons_status = FAILED[i];   /* the double leaves the counts in the buffer all the same */
        len = 0u;
        const np_hub_status_t st = np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len);
        walk(rec, len, &w);
        checkf(st == NP_HUB_OK && rec[6] == 1u && w.ok && w.sections == 1u && w.nfields == 6u &&
               w.devices_end == len && fields_in(&w, 15u) == 0u,
               "consumables read answers %d: section count 1, the record ends after the devices row, no zeros sent",
               (int)FAILED[i]);
    }

    stores_reset();
    g_cons_len = NP_CONS_WIRE_LEN - 1u;
    len = 0u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && w.sections == 1u && w.devices_end == len, "a short consumables read leaves the table out too");

    stores_reset();
    len = 0u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && w.sections == 2u && fields_in(&w, 15u) == 4u, "control: a full read writes the table");
}

/* @verifies REQ-FWHUB-127#c */
static void test_audio_cup_mesh_sessions_is_never_written(void)
{
    uint8_t rec[NP_SHDR_REC_MAX_LEN];
    size_t len = 0u;
    walk_t w;
    const uint32_t ins = 56u;

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        const bool read = encode_and_walk(&GOLDEN[g].s, rec, &len, &w);
        checkf(read && find(&w, 15u, 5u) == NULL &&
               fields_in(&w, 15u) == (GOLDEN[g].s.consumables_known ? 4u : 0u),
               "%s: no consumable_counts column 5 (audio_cup_mesh_sessions)", GOLDEN[g].name);
    }
    stores_reset();
    check(np_shdr_record_build(&GOLDEN[0].s.identity, &ins, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && find(&w, 15u, 5u) == NULL, "the builder's record has no column 5 either");
}

int main(void)
{
    printf("── np_shdr_record_tests (REQ-FWHUB-125..127, NP-FW-HUB-001 6.12) ──\n");

    test_walk_refuses_what_6_12_refuses();

    test_header_sections_rows_and_fields_are_laid_out_as_stated();
    test_values_are_encoded_by_their_column_type();
    test_sections_ascend_from_devices_with_one_row();
    test_the_record_carries_no_token_id_or_month();
    test_the_golden_records_are_what_the_encoder_writes();

    test_the_devices_row_carries_identity_session_count_and_insertions();
    test_no_identity_or_insertion_count_builds_nothing();
    test_a_value_the_record_cannot_carry_refuses_it_whole();
    test_a_buffer_the_record_does_not_fit_is_left_zeroed();
    test_the_session_count_is_the_one_in_force();

    test_the_kept_counts_are_written_by_kind();
    test_an_unreadable_consumables_record_leaves_the_table_out();
    test_audio_cup_mesh_sessions_is_never_written();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

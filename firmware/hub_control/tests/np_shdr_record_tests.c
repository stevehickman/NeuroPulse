/*
 * np_shdr_record_tests — the SHDR fleet record (REQ-FWHUB-125 to REQ-FWHUB-127; NP-FW-HUB-001 §6.12; OI-FLEET-02)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * Linked for real: np_shdr_record.c.  Doubles, each counting its calls so a builder that read it would be seen:
 * np_log_session_count() and np_session_count_load() (since schema revision J the record carries no session count,
 * REQ-FWHUB-126) and np_cons_read() (no consumable count, REQ-FWHUB-127).  The sequence state the builder advances
 * (record_seq, REQ-FWHUB-126 (e)) is the test's own, except in the REQ-FWHUB-140 tests, which link np_shdr_seq_store.c
 * for real over a double of the Config store's replicated record (two calls, a payload and a status each way), and the
 * REQ-FWHUB-141 tests, which link np_module_ref.c and the host build of common/npps-boot (the module_ref hash) over the
 * same double and a double of the TRNG seam.
 *
 * The record is read back by walk(), a reader of §6.12 for the one table the hub writes, written from the section
 * and not from the encoder: it refuses what §6.12 refuses, a table or column the hub does not write, and a negative
 * INTEGER (a wrapped count).  test_walk_refuses_what_6_12_refuses shows it is not vacuous.
 *
 * The golden records (REQ-FWHUB-125 (e), REQ-SHDR-21 (c)): common/testdata/shdr-record-golden.json is what
 * golden_json() makes from np_shdr_record_encode()'s output for the five snapshots in GOLDEN.  With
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
#include "np_shdr_seq_store.h"
#include "np_cfg_store.h"
#include "np_module_ref.h"
#include "np_port_auth.h"
#include "np_modref_book.h"
#include "np_fault_state.h"
#include "np_session_log.h"
#include "np_shdr_inventory.h"
#include "np_socket_layouts.h"
#include "np_storage_health.h"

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

static unsigned        g_log_reads;        /* the builder must never read the session count (REQ-FWHUB-126) */

uint32_t np_log_session_count(void)
{
    g_log_reads++;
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
static unsigned        g_cons_reads;   /* the builder must never read the consumable counts (REQ-FWHUB-127) */

np_hub_status_t np_cons_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    g_cons_reads++;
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

/* The Config store's replicated record, for np_shdr_seq_store.c (REQ-FWHUB-140).  One copy: the store's two-copy
 * behaviour is np_cfg_store_tests'.  g_seq_trace records the order of reads and writes against the hand-over. */
static uint8_t         g_seq_rec[NP_SHDR_SEQ_STORE_BYTES];
static bool            g_seq_present;
static np_hub_status_t g_seq_read_rc;
static np_hub_status_t g_seq_write_rc;
static unsigned        g_seq_writes;
static np_cfg_file_t   g_seq_file_seen;

/* The module_ref key's record (REQ-FWHUB-141), kept apart from the sequence state's. */
static uint8_t         g_key_rec[NP_MODULE_REF_KEY_LEN];
static bool            g_key_present;
static np_hub_status_t g_key_read_rc;
static np_hub_status_t g_key_write_rc;
static unsigned        g_key_writes;

static np_hub_status_t key_read(uint8_t *payload, size_t len)
{
    if (g_key_read_rc != NP_HUB_OK) {
        return g_key_read_rc;
    }
    if (!g_key_present) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    if (len != sizeof g_key_rec) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    memcpy(payload, g_key_rec, len);
    return NP_HUB_OK;
}

static np_hub_status_t key_write(const uint8_t *payload, size_t len)
{
    g_key_writes++;
    if (g_key_write_rc != NP_HUB_OK) {
        return g_key_write_rc;
    }
    if (len != sizeof g_key_rec) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memcpy(g_key_rec, payload, len);
    g_key_present = true;
    return NP_HUB_OK;
}

/* The slots' verdicts (REQ-FWHUB-142). */
static uint8_t         g_port_rec[4];
static bool            g_port_present;
static np_hub_status_t g_port_read_rc;
static np_hub_status_t g_port_write_rc;
static unsigned        g_port_writes;

/* The module_ref table (REQ-FWHUB-143). */
static uint8_t         g_book_rec[NP_MODREF_BOOK_BYTES];
static bool            g_book_present;
static np_hub_status_t g_book_read_rc;
static np_hub_status_t g_book_write_rc;
static unsigned        g_book_writes;

/* The logger lock: the fault table is read and written under it (np_fault_state.h). */
static int  g_log_depth;
static bool g_fault_io_unlocked;   /* the table was written with the lock not held */

void np_log_lock(void)   { g_log_depth++; }
void np_log_unlock(void) { g_log_depth--; }

/* The eMMC's registers (REQ-FWHUB-153). */
static uint8_t         g_emmc_pre_eol;
static uint8_t         g_emmc_life;
static np_hub_status_t g_emmc_rc = NP_HUB_ERR_STORE_IO;   /* a board that does not declare its eMMC */

np_hub_status_t np_storage_health_hal_read(uint8_t *pre_eol_info, uint8_t *life_time_est_a)
{
    *pre_eol_info = g_emmc_pre_eol;
    *life_time_est_a = g_emmc_life;
    return g_emmc_rc;
}

/* The module map's store: these tests poll the map and never restore it. */
np_hub_status_t np_hexmap_nvram_read(uint8_t *buf, size_t max_len, size_t *read_len)
{
    (void)buf; (void)max_len; (void)read_len;
    return NP_HUB_ERR_NOT_PRESENT;
}

np_hub_status_t np_hexmap_nvram_write(const uint8_t *buf, size_t len)
{
    (void)buf; (void)len;
    return NP_HUB_OK;
}

/* The fault table (REQ-FWHUB-151). */
static uint8_t         g_fault_rec[NP_FAULT_STATE_BYTES];
static bool            g_fault_present;
static np_hub_status_t g_fault_read_rc;
static np_hub_status_t g_fault_write_rc;
static unsigned        g_fault_writes;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    if (file == NP_CFG_FILE_FAULT_STATE) {
        if (g_fault_read_rc != NP_HUB_OK) {
            return g_fault_read_rc;
        }
        if (!g_fault_present) {
            return NP_HUB_ERR_NOT_PRESENT;
        }
        if (len != sizeof g_fault_rec) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
        memcpy(payload, g_fault_rec, len);
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_MODULE_REF_KEY) {
        return key_read(payload, len);
    }
    if (file == NP_CFG_FILE_MODREF_BOOK) {
        if (g_book_read_rc != NP_HUB_OK) {
            return g_book_read_rc;
        }
        if (!g_book_present) {
            return NP_HUB_ERR_NOT_PRESENT;
        }
        if (len != sizeof g_book_rec) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
        memcpy(payload, g_book_rec, len);
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_PORT_AUTH) {
        if (g_port_read_rc != NP_HUB_OK) {
            return g_port_read_rc;
        }
        if (!g_port_present) {
            return NP_HUB_ERR_NOT_PRESENT;
        }
        if (len != sizeof g_port_rec) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
        memcpy(payload, g_port_rec, len);
        return NP_HUB_OK;
    }
    g_seq_file_seen = file;
    if (g_seq_read_rc != NP_HUB_OK) {
        return g_seq_read_rc;
    }
    if (!g_seq_present) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    if (len != sizeof g_seq_rec) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    memcpy(payload, g_seq_rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (file == NP_CFG_FILE_FAULT_STATE) {
        g_fault_writes++;
        g_fault_io_unlocked = g_fault_io_unlocked || g_log_depth == 0;
        if (g_fault_write_rc != NP_HUB_OK) {
            return g_fault_write_rc;
        }
        if (len != sizeof g_fault_rec) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        memcpy(g_fault_rec, payload, len);
        g_fault_present = true;
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_MODULE_REF_KEY) {
        return key_write(payload, len);
    }
    if (file == NP_CFG_FILE_MODREF_BOOK) {
        g_book_writes++;
        if (g_book_write_rc != NP_HUB_OK) {
            return g_book_write_rc;
        }
        if (len != sizeof g_book_rec) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        memcpy(g_book_rec, payload, len);
        g_book_present = true;
        return NP_HUB_OK;
    }
    if (file == NP_CFG_FILE_PORT_AUTH) {
        g_port_writes++;
        if (g_port_write_rc != NP_HUB_OK) {
            return g_port_write_rc;
        }
        if (len != sizeof g_port_rec) {
            return NP_HUB_ERR_INVALID_ARG;
        }
        memcpy(g_port_rec, payload, len);
        g_port_present = true;
        return NP_HUB_OK;
    }
    g_seq_file_seen = file;
    g_seq_writes++;
    if (g_seq_write_rc != NP_HUB_OK) {
        return g_seq_write_rc;
    }
    if (len != sizeof g_seq_rec) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memcpy(g_seq_rec, payload, len);
    g_seq_present = true;
    return NP_HUB_OK;
}

/* The TRNG seam (REQ-FWHUB-141's key draw): the next draw's bytes and status. */
static uint8_t         g_trng_bytes[NP_MODULE_REF_KEY_LEN];
static np_hub_status_t g_trng_rc;
static unsigned        g_trng_draws;

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    g_trng_draws++;
    if (g_trng_rc != NP_HUB_OK || len != sizeof g_trng_bytes) {
        return g_trng_rc != NP_HUB_OK ? g_trng_rc : NP_HUB_ERR_GENERIC;
    }
    memcpy(buf, g_trng_bytes, len);
    return NP_HUB_OK;
}

static void key_store_reset(void)
{
    memset(g_key_rec, 0, sizeof g_key_rec);
    g_key_present = false;
    g_key_read_rc = NP_HUB_OK;
    g_key_write_rc = NP_HUB_OK;
    g_key_writes = 0u;
    for (size_t i = 0u; i < sizeof g_trng_bytes; i++) {
        g_trng_bytes[i] = (uint8_t)i;   /* NP-MOD-ID-001 §4.1 vector key: 00 01 .. 1f */
    }
    g_trng_rc = NP_HUB_OK;
    g_trng_draws = 0u;
}

static void seq_store_reset(void)
{
    memset(g_seq_rec, 0, sizeof g_seq_rec);
    g_seq_present = false;
    g_seq_read_rc = NP_HUB_OK;
    g_seq_write_rc = NP_HUB_OK;
    g_seq_writes = 0u;
    g_seq_file_seen = NP_CFG_FILE_COUNT;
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
    g_cons_reads = 0u;
    g_log_reads = 0u;
    np_fault_state_test_forget();        /* the faults and the storage chip unknown, so neither has a section */
    g_emmc_rc = NP_HUB_ERR_STORE_IO;
    (void)np_storage_health_boot();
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

/* What every_table is written from: three sockets (one empty, one whose kind the hub cannot name) and two faults. */
static const np_shdr_module_row_t GOLDEN_ROWS[] = {
    { .socket_number = 1u, .fitted = true, .part_type = "T1-A-PBM-BASE",
      .module_ref = { 0x5b, 0xb1, 0xef, 0x93, 0x88, 0x82, 0x27, 0xe2, 0xe8, 0x36, 0x91, 0xde, 0x25, 0x04, 0xdb, 0x34 } },
    { .socket_number = 2u },
    { .socket_number = 3u, .fitted = true,
      .module_ref = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
};
static const np_shdr_inventory_t GOLDEN_INVENTORY = { .rows = GOLDEN_ROWS, .n = 3u };
static const np_fault_state_entry_t GOLDEN_FAULTS[] = {
    { .fault_seq = 0u, .mod_type = NP_MOD_PBM_BASE, .code = 0xE1u, .cleared = true },
    { .fault_seq = 4u, .mod_type = NP_MOD_NONE, .code = 0x3Au, .cleared = false },
};

/* The golden records, in the file's order.  The fleet ingest's tests depend on the first one's byte lengths. */
static const golden_t GOLDEN[] = {
    { "identity",
      { .identity = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                      .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" },
        .record_seq = 1234u } },
    { "ninth_content",
      { .identity = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                      .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" },
        .record_seq = 9u } },
    { "new_device",
      { .identity = { .device_model = "NP-T1-CORE", .hw_revision = "A",
                      .manufacture_year = 2026u, .manufacture_month = 1u, .factory_id = "X" },
        .record_seq = 1u } },
    { "largest_values",
      { .identity = { .device_model = MODEL_32, .hw_revision = HW_REVISION_16,
                      .manufacture_year = 9999u, .manufacture_month = 12u, .factory_id = FACTORY_ID_16 },
        .record_seq = 2147483647u } },
    { "port_verdicts",
      { .identity = { .device_model = MODEL_32, .hw_revision = HW_REVISION_16,
                      .manufacture_year = 9999u, .manufacture_month = 12u, .factory_id = FACTORY_ID_16 },
        .record_seq = 2147483647u, .ports_known = true, .port_failed_mask = 1u << 9 } },   /* the intranasal slot failed */
    { "every_table",
      { .identity = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                      .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" },
        .record_seq = 7u, .ports_known = true, .port_failed_mask = 0u,
        .inventory = &GOLDEN_INVENTORY, .irlt_known = true, .irlt_cleared = false,
        .faults = GOLDEN_FAULTS, .n_faults = COUNT_OF(GOLDEN_FAULTS),
        .storage_known = true, .storage = { .pre_eol_info = 2u, .wear_slc = 9u, .eol_block = false } } },
};

/* The longest record: every table full and every string at its column's or its name's longest.  Built by
 * longest_record(), apart from the golden file, whose records are readable ones. */
static np_shdr_module_row_t   g_long_rows[NP_SHDR_MODULE_ROWS_MAX];
static np_shdr_inventory_t    g_long_inventory;
static np_fault_state_entry_t g_long_faults[NP_FAULT_STATE_ENTRIES];

static np_shdr_snapshot_t longest_record(void)
{
    np_shdr_snapshot_t s = GOLDEN[4].s;
    for (size_t i = 0u; i < NP_SHDR_MODULE_ROWS_MAX; i++) {
        g_long_rows[i] = (np_shdr_module_row_t){ .socket_number = (uint16_t)(i + 1u), .fitted = true, .part_type = "T1-B-DUAL-ELEC" };
        memset(g_long_rows[i].module_ref, (int)(i + 1u), NP_MODULE_REF_LEN);
    }
    g_long_inventory = (np_shdr_inventory_t){ .rows = g_long_rows, .n = NP_SHDR_MODULE_ROWS_MAX };
    for (size_t i = 0u; i < NP_FAULT_STATE_ENTRIES; i++) {
        g_long_faults[i] = (np_fault_state_entry_t){ .fault_seq = 2147483647u - (uint32_t)(NP_FAULT_STATE_ENTRIES - 1u - i),
                                                     .mod_type = NP_MOD_VIBROTACTILE, .code = (uint8_t)i, .cleared = true };
    }
    s.inventory = &g_long_inventory;
    s.irlt_known = true;
    s.faults = g_long_faults;
    s.n_faults = NP_FAULT_STATE_ENTRIES;
    s.storage_known = true;
    s.storage = (np_storage_health_t){ .pre_eol_info = 3u, .wear_slc = 255u, .eol_block = true };
    return s;
}

/* The devices row at its longest, with the slots' verdicts. */
#define LONGEST_WITH_PORTS (GOLDEN[4].s)

/* GOLDEN[0], by hand from §6.12. */
static const uint8_t EXPECTED_IDENTITY[] = {
    0x4E, 0x50, 0x53, 0x52, 0x02, 0x4B, 0x01, 0x00,        /* NPSR, format 2, 'K', 1 section, reserved     */
    0x01, 0x00, 0x01,                                        /* devices, one row                             */
    0x05,                                                    /* five fields                                  */
    0x01, 0x0E, 'N', 'P', '-', 'T', '1', '-', 'H', 'O', 'M', 'E', '-', 'S', 'T', 'D',   /* 1 device_model    */
    0x02, 0x01, 'B',                                         /* 2 hw_revision                                */
    0x03, 0x07, 0xEA, 0x0B,                                  /* 3 manufacture_date: 2026, 11                 */
    0x04, 0x03, 'F', '0', '1',                               /* 4 factory_id                                 */
    0x05, 0x00, 0x00, 0x04, 0xD2,                            /* 5 record_seq 1234                            */
};

/* GOLDEN[1], by hand from §6.12: another record_seq, the same one section. */
static const uint8_t EXPECTED_AFTER_NINE[] = {
    0x4E, 0x50, 0x53, 0x52, 0x02, 0x4B, 0x01, 0x00,        /* NPSR, format 2, 'K', 1 section, reserved     */
    0x01, 0x00, 0x01,
    0x05,
    0x01, 0x0E, 'N', 'P', '-', 'T', '1', '-', 'H', 'O', 'M', 'E', '-', 'S', 'T', 'D',
    0x02, 0x01, 'B',
    0x03, 0x07, 0xEA, 0x0B,
    0x04, 0x03, 'F', '0', '1',
    0x05, 0x00, 0x00, 0x00, 0x09,                            /* 5 record_seq 9                               */
};

/* ── walk(): a reader of §6.12 for the tables the hub writes ───────── */

enum { T_BOOLEAN, T_SMALLINT, T_INTEGER, T_DATE, T_VARCHAR, T_BYTEA };

typedef struct {
    int     type;
    uint8_t max;   /* VARCHAR(max) */
} col_t;

/* Schema revision K's devices table as §6.12's table states it (unchanged since J).  From the document, not from np_shdr_record.h. */
static const col_t DEVICES_COLUMNS[] = {
    { T_VARCHAR, 32u },   /* 1 device_model          */
    { T_VARCHAR, 16u },   /* 2 hw_revision           */
    { T_DATE, 0u },       /* 3 manufacture_date      */
    { T_VARCHAR, 16u },   /* 4 factory_id            */
    { T_INTEGER, 0u },    /* 5 record_seq            */
    { T_SMALLINT, 0u },   /* 6 factory_reset_count   */
    { T_BOOLEAN, 0u },    /* 7 device_transferred    */
};

/* accessory_port_auth (10), §6.12's table. */
static const col_t PORT_AUTH_COLUMNS[] = {
    { T_SMALLINT, 0u },   /* 1 accessory_slot        */
    { T_BOOLEAN, 0u },    /* 2 auth_failed           */
};

/* module_inventory (4), irlt_telemetry (15), fault_log (16), storage_health (17), §6.12's table. */
static const col_t INVENTORY_COLUMNS[] = { { T_SMALLINT, 0u }, { T_BYTEA, 0u }, { T_VARCHAR, 24u }, { T_VARCHAR, 32u } };
static const col_t IRLT_COLUMNS[] = { { T_BOOLEAN, 0u } };
static const col_t FAULT_COLUMNS[] = { { T_INTEGER, 0u }, { T_VARCHAR, 64u }, { T_VARCHAR, 16u }, { T_BOOLEAN, 0u } };
static const col_t STORAGE_COLUMNS[] = { { T_SMALLINT, 0u }, { T_SMALLINT, 0u }, { T_BOOLEAN, 0u } };

static const struct { uint8_t table; const col_t *cols; size_t n; } WALK_TABLES[] = {
    { 1u, DEVICES_COLUMNS, COUNT_OF(DEVICES_COLUMNS) },      { 4u, INVENTORY_COLUMNS, COUNT_OF(INVENTORY_COLUMNS) },
    { 10u, PORT_AUTH_COLUMNS, COUNT_OF(PORT_AUTH_COLUMNS) }, { 15u, IRLT_COLUMNS, COUNT_OF(IRLT_COLUMNS) },
    { 16u, FAULT_COLUMNS, COUNT_OF(FAULT_COLUMNS) },         { 17u, STORAGE_COLUMNS, COUNT_OF(STORAGE_COLUMNS) },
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
    uint8_t     table[6];       /* in record order */
    uint16_t    rows[6];
    size_t      nfields;
    wfield_t    f[512];         /* the longest record: 5 + 80 x 3 + 38 + 1 + 35 x 4 + 3 fields */
    size_t      devices_end;    /* just past the devices section */
    size_t      content_end;    /* where the fill starts */
} walk_t;

static void walk(const uint8_t *r, size_t len, walk_t *w)
{
    size_t at = 8u;
    uint8_t last_table = 0u;

    memset(w, 0, sizeof *w);
    w->why = "";
    if (len < 8u) { w->why = "shorter than the header"; return; }
    if (memcmp(r, "NPSR", 4u) != 0) { w->why = "magic"; return; }
    if (r[4] != 2u) { w->why = "format"; return; }
    if (r[5] != (uint8_t)'K') { w->why = "schema revision"; return; }
    if (r[7] != 0u) { w->why = "reserved byte"; return; }
    w->sections = r[6];
    if (w->sections < 1u || w->sections > 17u) { w->why = "section count"; return; }

    for (unsigned s = 0u; s < w->sections; s++) {
        const col_t *cols;
        size_t ncols;
        if (len - at < 3u) { w->why = "a section header past the end"; return; }
        const uint8_t table = r[at];
        const uint16_t rows = (uint16_t)(((unsigned)r[at + 1u] << 8) | r[at + 2u]);
        at += 3u;
        if (table <= last_table) { w->why = "tables not ascending"; return; }
        if (last_table == 0u && table != 1u) { w->why = "the first section is not devices"; return; }
        cols = NULL;
        ncols = 0u;
        for (size_t t = 0u; t < COUNT_OF(WALK_TABLES); t++) {
            if (WALK_TABLES[t].table == table) {
                cols = WALK_TABLES[t].cols;
                ncols = WALK_TABLES[t].n;
            }
        }
        if (cols == NULL) { w->why = "a table the hub does not write"; return; }
        if (rows == 0u || (table == 1u && rows != 1u) || (table == 10u && rows != 19u)) { w->why = "row count"; return; }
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
                case T_BYTEA:
                    if (at >= len) { w->why = "a BYTEA past the end"; return; }
                    if (r[at] != 16u) { w->why = "a module_ref not of 16 bytes"; return; }
                    vlen = 17u;
                    break;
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
    w->content_end = at;
    if (len % 1024u != 0u) { w->why = "a length not a multiple of 1 KiB"; return; }
    for (; at < len; at++) {
        if (r[at] != 0u) { w->why = "a byte other than 0 after the last section"; return; }
    }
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

/* Encode s into rec (NP_SHDR_REC_LEN) and walk it. */
static bool encode_and_walk(const np_shdr_snapshot_t *s, uint8_t *rec, size_t *len, walk_t *w)
{
    *len = 0u;
    if (np_shdr_record_encode(s, rec, NP_SHDR_REC_LEN, len) != NP_HUB_OK) {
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

static char   g_json[98304];   /* six records of NP_SHDR_REC_LEN bytes in hex, and their rows */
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
    jprintf("            \"record_seq\": %lu\n", (unsigned long)s->record_seq);
    jprintf("          }\n");
    jprintf("        ]");
    if (s->inventory != NULL) {
        jprintf(",\n        \"module_inventory\": [\n");
        for (size_t i = 0u; i < s->inventory->n; i++) {
            const np_shdr_module_row_t *m = &s->inventory->rows[i];
            jprintf("          { \"socket_number\": %u", (unsigned)m->socket_number);
            if (m->fitted) {
                jprintf(", \"module_ref\": \"\\\\x");
                for (size_t b = 0u; b < sizeof m->module_ref; b++) {
                    jprintf("%02x", (unsigned)m->module_ref[b]);
                }
                jprintf("\"");
                if (m->part_type != NULL) {
                    jprintf(", \"module_part_type\": ");
                    jstring(m->part_type);
                }
            }
            jprintf(" }%s\n", i + 1u == s->inventory->n ? "" : ",");
        }
        jprintf("        ]");
    }
    if (s->ports_known) {
        jprintf(",\n        \"accessory_port_auth\": [\n");
        for (unsigned slot = 0u; slot < 19u; slot++) {
            jprintf("          { \"accessory_slot\": %u, \"auth_failed\": %s }%s\n", slot,
                    ((s->port_failed_mask >> slot) & 1u) != 0u ? "true" : "false", slot + 1u == 19u ? "" : ",");
        }
        jprintf("        ]");
    }
    if (s->irlt_known) {
        jprintf(",\n        \"irlt_telemetry\": [{ \"regulatory_cleared\": %s }]", s->irlt_cleared ? "true" : "false");
    }
    if (s->n_faults != 0u) {
        jprintf(",\n        \"fault_log\": [\n");
        for (size_t i = 0u; i < s->n_faults; i++) {
            const np_fault_state_entry_t *f = &s->faults[i];
            jprintf("          { \"fault_seq\": %lu, \"fault_type\": \"%s_%02X\", \"fault_source\": \"MAIN_PROC\", \"fault_cleared\": %s }%s\n",
                    (unsigned long)f->fault_seq, np_shdr_mod_type_name(f->mod_type), (unsigned)f->code,
                    f->cleared ? "true" : "false", i + 1u == s->n_faults ? "" : ",");
        }
        jprintf("        ]");
    }
    if (s->storage_known) {
        jprintf(",\n        \"storage_health\": [{ \"pre_eol_info\": %u, \"wear_indicator_slc\": %u, \"eol_block_flag\": %s }]",
                (unsigned)s->storage.pre_eol_info, (unsigned)s->storage.wear_slc, s->storage.eol_block ? "true" : "false");
    }
    jprintf("\n");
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
        uint8_t rec[NP_SHDR_REC_LEN];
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
        { 4u, 1u, "another format" },
        { 5u, 'J', "another schema revision (J, the one before)" },
        { 7u, 1u, "a reserved byte not 0" },
        { 6u, 0u, "no sections" },
        { 6u, 3u, "more sections than follow" },
        { 8u, 13u, "a first section that is not devices" },
        { 10u, 2u, "two devices rows" },
        { 11u, 0u, "a row of no fields" },
        { 28u, 1u, "columns not ascending" },
        { 13u, 33u, "a VARCHAR(32) of 33 bytes" },
        { 14u, 0x1Fu, "a VARCHAR byte below the space" },
        { 34u, 13u, "month 13" },
        { 41u, 0x80u, "a negative INTEGER" },
    };
    /* A second section after the devices row: another table, devices again, and a field count above its fields. */
    static const struct {
        uint8_t     tail[6];
        const char *what;
    } APPENDED[] = {
        { { 0x02u, 0x00u, 0x01u, 0x01u, 0x01u, 0x00u }, "a table the hub does not write (firmware_history)" },
        { { 0x01u, 0x00u, 0x01u, 0x01u, 0x07u, 0x00u }, "a table repeated (devices twice)" },
        { { 0x01u, 0x00u, 0x01u, 0x05u, 0x07u, 0x00u }, "a field count above the fields that follow" },
    };
    static uint8_t r[1024];   /* EXPECTED_IDENTITY, then the fill */
    static walk_t w;

    memcpy(r, EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY);
    walk(r, sizeof r, &w);
    check(w.ok && w.nfields == 5u, "walk() reads the hand-written record (control)");
    for (size_t i = 0u; i < COUNT_OF(APPENDED); i++) {
        memset(r, 0, sizeof r);
        memcpy(r, EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY);
        memcpy(&r[sizeof EXPECTED_IDENTITY], APPENDED[i].tail, sizeof APPENDED[i].tail);
        r[6] = 2u;
        walk(r, sizeof r, &w);
        checkf(!w.ok, "walk() refuses %s (%s)", APPENDED[i].what, w.why);
    }
    for (size_t i = 0u; i < COUNT_OF(MUTATIONS); i++) {
        memset(r, 0, sizeof r);
        memcpy(r, EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY);
        r[MUTATIONS[i].at] = MUTATIONS[i].v;
        walk(r, sizeof r, &w);
        checkf(!w.ok, "walk() refuses %s (%s)", MUTATIONS[i].what, w.why);
    }
    walk(EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY - 1u, &w);
    checkf(!w.ok, "walk() refuses a record cut short (%s)", w.why);
    walk(EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY, &w);
    checkf(!w.ok, "walk() refuses a record with no fill (%s)", w.why);
    memset(r, 0, sizeof r);
    memcpy(r, EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY);
    r[sizeof r - 1u] = 1u;
    walk(r, sizeof r, &w);
    checkf(!w.ok, "walk() refuses a byte other than 0 in the fill (%s)", w.why);
}

/* ── REQ-FWHUB-125: the wire format ─────────────────────────────────────── */

/* rec is exactly these bytes, then the fill. */
static bool record_is(const uint8_t *rec, size_t len, const uint8_t *want, size_t n)
{
    return len == NP_SHDR_REC_LEN && memcmp(rec, want, n) == 0 && all_zero(&rec[n], len - n);
}

/* @verifies REQ-FWHUB-125#a */
static void test_header_sections_rows_and_fields_are_laid_out_as_stated(void)
{
    uint8_t rec[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;

    check(np_shdr_record_encode(&GOLDEN[0].s, rec, sizeof rec, &len) == NP_HUB_OK &&
          record_is(rec, len, EXPECTED_IDENTITY, sizeof EXPECTED_IDENTITY),
          "header (NPSR, format 2, 'K', 1 section, 0), devices (table, row count 1, five fields of column + value), "
          "and nothing after it but the fill, byte for byte");
    walk(rec, len, &w);
    check(w.ok, "and a reader of 6.12 reads it to the last byte");

    check(np_shdr_record_encode(&GOLDEN[1].s, rec, sizeof rec, &len) == NP_HUB_OK &&
          record_is(rec, len, EXPECTED_AFTER_NINE, sizeof EXPECTED_AFTER_NINE),
          "another record_seq: the same one section, ending with the devices row, byte for byte");
    walk(rec, len, &w);
    check(w.ok, "and a reader of 6.12 reads it to the last byte");
}

/* @verifies REQ-FWHUB-125#b */
static void test_values_are_encoded_by_their_column_type(void)
{
    np_shdr_snapshot_t s = GOLDEN[0].s;
    uint8_t rec[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;
    const wfield_t *f;

    s.record_seq = 0x01020304u;
    check(encode_and_walk(&s, rec, &len, &w), "a snapshot of distinct bytes encodes and reads back");
    f = find(&w, 1u, 5u);
    check(f != NULL && rec[f->at] == 0x01u && rec[f->at + 1u] == 0x02u && rec[f->at + 2u] == 0x03u &&
          rec[f->at + 3u] == 0x04u, "INTEGER: four bytes, most significant first (0x01020304 is 01 02 03 04)");
    f = find(&w, 1u, 1u);
    check(f != NULL && rec[f->at] == 14u && memcmp(&rec[f->at + 1u], "NP-T1-HOME-STD", 14u) == 0,
          "VARCHAR: a length byte (14), then the text, no terminator");
    check(text_is(rec, &w, 1u, 2u, "B") && text_is(rec, &w, 1u, 4u, "F01"), "VARCHAR: one byte and three");
    f = find(&w, 1u, 3u);
    check(f != NULL && rec[f->at] == 0x07u && rec[f->at + 1u] == 0xEAu && rec[f->at + 2u] == 0x0Bu,
          "DATE: the year in two bytes (2026 is 07 EA), then the month (11)");

    s.identity.manufacture_year = 1u;
    s.identity.manufacture_month = 1u;
    s.record_seq = 1u;
    check(encode_and_walk(&s, rec, &len, &w) && date_is(rec, &w, 1u, 1u) && int_is(rec, &w, 1u, 5u, 1u),
          "DATE 0001-01 is 00 01 01; INTEGER 1 is 00 00 00 01");

    check(encode_and_walk(&GOLDEN[3].s, rec, &len, &w) && text_is(rec, &w, 1u, 1u, MODEL_32) &&
          text_is(rec, &w, 1u, 2u, HW_REVISION_16) && text_is(rec, &w, 1u, 4u, FACTORY_ID_16) &&
          date_is(rec, &w, 9999u, 12u) && int_is(rec, &w, 1u, 5u, 0x7FFFFFFFu),
          "the largest values: VARCHAR lengths 32 and 16, DATE 9999-12 (27 0F 0C), INTEGER 2147483647 (7F FF FF FF)");
}

/* @verifies REQ-FWHUB-125#c */
static void test_sections_ascend_from_devices_with_one_row(void)
{
    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        const np_shdr_snapshot_t *s = &GOLDEN[g].s;
        uint8_t rec[NP_SHDR_REC_LEN];
        size_t len = 0u;
        walk_t w;
        bool ascending = true;

        const bool read = encode_and_walk(s, rec, &len, &w);
        /* Within a row the columns ascend (walk() refuses otherwise); across the record, (table, column) never
         * steps back to an earlier table. */
        for (size_t i = 1u; i < w.nfields; i++) {
            ascending = ascending && (w.f[i].table > w.f[i - 1u].table ||
                                      (w.f[i].table == w.f[i - 1u].table &&
                                       (w.f[i].column > w.f[i - 1u].column || w.f[i].column == 1u)));
        }
        const unsigned want = 1u + (s->inventory != NULL) + s->ports_known + s->irlt_known + (s->n_faults != 0u) + s->storage_known;
        for (unsigned t = 1u; t < w.sections; t++) {
            ascending = ascending && w.table[t] > w.table[t - 1u];
        }
        checkf(read && w.table[0] == 1u && w.rows[0] == 1u && w.sections == want && ascending,
               "%s: devices first with one row, then each table that is known, in ascending number, columns ascending",
               GOLDEN[g].name);
    }
}

/* @verifies REQ-FWHUB-125#d */
static void test_the_record_carries_no_token_id_or_month(void)
{
    /* Every (table, column) the hub writes, in order.  id, warranty_token, last_seen_month and ingest_month have no
     * column number, and the encoder takes none from its caller. */
    static const uint8_t WRITTEN[][2] = {
        { 1u, 1u }, { 1u, 2u }, { 1u, 3u }, { 1u, 4u }, { 1u, 5u },
        { 4u, 1u }, { 4u, 2u }, { 4u, 3u }, { 10u, 1u }, { 10u, 2u }, { 15u, 1u },
        { 16u, 1u }, { 16u, 2u }, { 16u, 3u }, { 16u, 4u }, { 17u, 1u }, { 17u, 2u }, { 17u, 3u },
    };

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        uint8_t rec[NP_SHDR_REC_LEN];
        size_t len = 0u;
        walk_t w;
        bool exact;

        exact = encode_and_walk(&GOLDEN[g].s, rec, &len, &w);
        for (size_t i = 0u; i < w.nfields; i++) {
            bool known = false;
            for (size_t k = 0u; k < COUNT_OF(WRITTEN); k++) {
                known = known || (w.f[i].table == WRITTEN[k][0] && w.f[i].column == WRITTEN[k][1]);
            }
            exact = exact && known;
        }
        for (size_t i = 0u; exact && i < 5u; i++) {
            exact = w.f[i].table == 1u && w.f[i].column == WRITTEN[i][1];
        }
        checkf(exact, "%s: devices 1 to 5 whole, and no field outside the list: no token, no row id, no month, no count of "
               "use", GOLDEN[g].name);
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
    check(!g_json_broken, "the golden snapshots encode, and their JSON fits");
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
                "its snapshots, with the values they were written from");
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
static void test_the_devices_row_carries_identity_and_record_seq(void)
{
    uint8_t rec[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;
    np_shdr_seq_state_t st;

    stores_reset();
    memset(&st, 0, sizeof st);
    check(np_shdr_record_build(&GOLDEN[3].s.identity, NULL, &st, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && text_is(rec, &w, 1u, 1u, MODEL_32) && text_is(rec, &w, 1u, 2u, HW_REVISION_16) &&
          date_is(rec, &w, 9999u, 12u) && text_is(rec, &w, 1u, 4u, FACTORY_ID_16),
          "device_model, hw_revision, manufacture_date and factory_id are the caller's identity");
    check(int_is(rec, &w, 1u, 5u, 1u) && w.f[5].table != 1u, "record_seq is 1 for a helmet's first record, and the row "
          "holds nothing else");
    check(g_log_reads == 0u && g_config_loads == 0u, "no session count is read: the record carries none");

    stores_reset();
    memset(&st, 0, sizeof st);
    st.record_seq = 1233u;   /* the content differs from the empty state's, so the sequence advances to 1234 */
    check(np_shdr_record_build(&GOLDEN[0].s.identity, NULL, &st, rec, sizeof rec, &len) == NP_HUB_OK &&
          memcmp(&rec[8], &EXPECTED_IDENTITY[8], sizeof EXPECTED_IDENTITY - 8u) == 0,
          "the builder, given GOLDEN[0]'s identity and a sequence at 1233, writes GOLDEN[0]'s devices row (record_seq 1234)");
}

/* @verifies REQ-FWHUB-126#b */
static void test_no_identity_or_sequence_state_builds_nothing(void)
{
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 0u;
    np_shdr_seq_state_t st;
    const np_shdr_identity_t *id = &GOLDEN[0].s.identity;

    stores_reset();
    memset(&st, 0, sizeof st);
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(NULL, NULL, &st, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf) && st.record_seq == 0u,
          "no identity: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed, the state untouched");
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(id, NULL, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf), "no sequence state: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed");
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(NULL, NULL, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_NOT_PRESENT && len == 0u &&
          all_zero(buf, sizeof buf), "neither: NP_HUB_ERR_NOT_PRESENT, length 0, the buffer zeroed");
    check(np_shdr_record_build(id, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && len > 0u,
          "control: with both, a record is built");
}

/* An encode that must be refused: INVALID_ARG, length 0, out[0 .. cap) zeroed and nothing past cap touched. */
static void expect_refused(const np_shdr_snapshot_t *s, const char *what)
{
    uint8_t buf[NP_SHDR_REC_LEN + 8u];
    size_t len = 77u;

    memset(buf, 0xA5, sizeof buf);
    const np_hub_status_t st = np_shdr_record_encode(s, buf, NP_SHDR_REC_LEN, &len);
    checkf(st == NP_HUB_ERR_INVALID_ARG && len == 0u && all_zero(buf, NP_SHDR_REC_LEN) &&
           all_byte(&buf[NP_SHDR_REC_LEN], 8u, 0xA5u),
           "refused, length 0, the buffer zeroed: %s", what);
}

static void expect_accepted(const np_shdr_snapshot_t *s, const char *what)
{
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 0u;

    checkf(np_shdr_record_encode(s, buf, sizeof buf, &len) == NP_HUB_OK && len > 0u, "control, accepted: %s", what);
}

/* @verifies REQ-FWHUB-126#c */
static void test_a_value_the_record_cannot_carry_refuses_it_whole(void)
{
    static const uint8_t NOT_PRINTABLE[] = { 0x1Fu, 0x7Fu, 0x80u };
    np_shdr_snapshot_t s;
    char text[40];
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 77u;
    np_shdr_seq_state_t st;

    /* record_seq: 1 to INTEGER's maximum, never 0 and never wrapped. */
    s = GOLDEN[0].s; s.record_seq = 2147483647u;  expect_accepted(&s, "record_seq 2147483647");
    s = GOLDEN[0].s; s.record_seq = 2147483648u;  expect_refused(&s, "record_seq 2147483648");
    s = GOLDEN[0].s; s.record_seq = 0xFFFFFFFFu;  expect_refused(&s, "record_seq 4294967295");
    s = GOLDEN[0].s; s.record_seq = 1u;           expect_accepted(&s, "record_seq 1");
    s = GOLDEN[0].s; s.record_seq = 0u;           expect_refused(&s, "record_seq 0: a record is never sent without its place");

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

    /* The same through the builder: a sequence that would pass the maximum refuses the record and keeps the state. */
    stores_reset();
    memset(&st, 0, sizeof st);
    st.record_seq = 2147483647u;
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, NULL, &st, buf, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG &&
          len == 0u && all_zero(buf, sizeof buf) && st.record_seq == 2147483647u && all_zero(st.content_sha256, sizeof st.content_sha256),
          "builder: a new content at record_seq 2147483647 refuses the record, never wrapping, and keeps the state");
    stores_reset();
    memset(&st, 0, sizeof st);
    g_cons_counts[3] = 2147483648u;
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && len > 0u,
          "builder: a stored consumable count above the maximum changes nothing, since the record does not carry it");
}

/* @verifies REQ-FWHUB-126#d */
static void test_a_buffer_the_record_does_not_fit_is_left_zeroed(void)
{
    uint8_t buf[NP_SHDR_REC_LEN + 8u];
    uint8_t full[NP_SHDR_REC_LEN];
    size_t len;
    size_t need;
    np_shdr_seq_state_t st;

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        need = 0u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, full, sizeof full, &need) == NP_HUB_OK, "%s encodes", GOLDEN[g].name);

        memset(buf, 0xA5, sizeof buf);
        len = 77u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, buf, NP_SHDR_REC_LEN - 1u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
               all_zero(buf, NP_SHDR_REC_LEN - 1u) && all_byte(&buf[NP_SHDR_REC_LEN - 1u], sizeof buf - (NP_SHDR_REC_LEN - 1u), 0xA5u),
               "%s: one byte short of the fixed length is refused, zeroed, and nothing past it written", GOLDEN[g].name);

        memset(buf, 0xA5, sizeof buf);
        len = 0u;
        checkf(np_shdr_record_encode(&GOLDEN[g].s, buf, NP_SHDR_REC_LEN, &len) == NP_HUB_OK && len == need &&
               memcmp(buf, full, need) == 0 && all_byte(&buf[need], sizeof buf - need, 0xA5u),
               "%s: exactly the fixed length fits, and nothing past it is written", GOLDEN[g].name);
    }

    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_encode(&GOLDEN[0].s, buf, 0u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
          all_byte(buf, sizeof buf, 0xA5u), "a buffer of no bytes: refused, length 0, nothing written");

    stores_reset();
    memset(&st, 0, sizeof st);
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_record_build(&GOLDEN[0].s.identity, NULL, &st, buf, NP_SHDR_REC_LEN - 1u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG &&
          len == 0u && all_zero(buf, NP_SHDR_REC_LEN - 1u) && st.record_seq == 0u &&
          all_zero(st.content_sha256, sizeof st.content_sha256),
          "builder: one byte short is refused and zeroed, and the sequence does not advance");
}

/* ── REQ-FWHUB-152: every record is one length ─────────────────────────── */

/* @verifies REQ-FWHUB-152#a */
static void test_every_record_is_one_length_whatever_it_carries(void)
{
    static uint8_t rec[NP_SHDR_REC_LEN];
    static walk_t w;
    size_t len = 0u;
    bool one = true;

    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        one = one && encode_and_walk(&GOLDEN[g].s, rec, &len, &w) && len == NP_SHDR_REC_LEN;
    }
    check(one, "a bare helmet's record and one with every table are the same length, and the rest is zeros");
    const np_shdr_snapshot_t longest = longest_record();
    check(encode_and_walk(&longest, rec, &len, &w) && len == NP_SHDR_REC_LEN && w.sections == 6u,
          "so is the longest record: every socket fitted, every fault entry used, every string at its longest");
}

/* @verifies REQ-FWHUB-152#b */
static void test_the_length_is_computed_from_the_longest_record(void)
{
    static uint8_t rec[NP_SHDR_REC_LEN];
    static walk_t w;
    size_t len = 0u;
    const np_shdr_snapshot_t longest = longest_record();

    checkf(encode_and_walk(&longest, rec, &len, &w) && w.content_end == NP_SHDR_REC_MAX_LEN,
           "the longest record's content is exactly NP_SHDR_REC_MAX_LEN (%u; it is %zu)", (unsigned)NP_SHDR_REC_MAX_LEN, w.content_end);
    check(NP_SHDR_REC_LEN % 1024u == 0u && NP_SHDR_REC_LEN >= NP_SHDR_REC_MAX_LEN && NP_SHDR_REC_LEN - NP_SHDR_REC_MAX_LEN < 1024u,
          "the fixed length is that, rounded up to 1 KiB");
    bool fits = NP_SOCKET_LAYOUT_COUNT > 0u;
    for (uint8_t i = 0u; i < NP_SOCKET_LAYOUT_COUNT; i++) {
        fits = fits && NP_SOCKET_LAYOUTS[i].socket_count <= NP_SHDR_MODULE_ROWS_MAX;
    }
    check(fits, "every layout this build knows has at most NP_SHDR_MODULE_ROWS_MAX sockets");
    bool named = strcmp(np_shdr_mod_type_name(NP_MOD_TYPE_COUNT), "OTHER") == 0 && strcmp(np_shdr_mod_type_name(0xFFu), "OTHER") == 0;
    size_t longest_name = 0u;
    for (uint8_t t = 0u; t < NP_MOD_TYPE_COUNT; t++) {
        const char *n = np_shdr_mod_type_name(t);
        longest_name = strlen(n) > longest_name ? strlen(n) : longest_name;
        named = named && strcmp(n, "OTHER") != 0;
        for (uint8_t u = 0u; u < t; u++) {
            named = named && strcmp(n, np_shdr_mod_type_name(u)) != 0;
        }
    }
    check(named && longest_name + 3u == NP_SHDR_FAULT_TYPE_MAX_LEN, "every module type has its own name, the longest as long as the length assumes");
}

/* @verifies REQ-FWHUB-152#c */
static void test_a_table_the_record_cannot_carry_refuses_it_whole(void)
{
    np_shdr_snapshot_t s;
    np_shdr_module_row_t rows[2] = { GOLDEN_ROWS[0], GOLDEN_ROWS[1] };
    np_shdr_inventory_t inv = { .rows = rows, .n = 2u };
    np_fault_state_entry_t f[2] = { GOLDEN_FAULTS[0], GOLDEN_FAULTS[1] };

    s = GOLDEN[5].s; s.inventory = &inv;   expect_accepted(&s, "two sockets");
    rows[1].socket_number = 1u;            expect_refused(&s, "a socket number twice");
    rows[1].socket_number = 32768u;        expect_refused(&s, "a socket number above SMALLINT's maximum");
    rows[1].socket_number = 2u;
    rows[0].socket_number = 0u;            expect_refused(&s, "socket 0, which does not exist");
    rows[0].socket_number = 1u;
    rows[0].part_type = "";                expect_refused(&s, "an empty part type");
    rows[0].part_type = "A PART TYPE LONGER"; expect_refused(&s, "a part type longer than the length assumes");
    rows[0].part_type = "T1-A-PBM-BASE";
    inv.n = 0u;                            expect_refused(&s, "an inventory of no sockets");
    inv.n = NP_SHDR_MODULE_ROWS_MAX + 1u;  expect_refused(&s, "more sockets than the largest layout has");
    inv.n = 2u; inv.rows = NULL;           expect_refused(&s, "an inventory with no rows");

    s = GOLDEN[5].s; s.faults = f;         expect_accepted(&s, "two faults");
    f[1].fault_seq = 0u;                   expect_refused(&s, "a fault_seq that does not ascend");
    f[1].fault_seq = 2147483648u;          expect_refused(&s, "a fault_seq above INTEGER's maximum");
    s.n_faults = NP_FAULT_STATE_ENTRIES + 1u; expect_refused(&s, "more faults than the table holds");
    s.n_faults = 1u; s.faults = NULL;      expect_refused(&s, "faults with no entries");

    s = GOLDEN[5].s;
    s.storage.pre_eol_info = 0u;           expect_refused(&s, "a pre_eol_info of 0");
    s.storage.pre_eol_info = 4u;           expect_refused(&s, "a pre_eol_info of 4");
}

/* @verifies REQ-FWHUB-126#e */
static void test_record_seq_advances_only_when_the_content_changes(void)
{
    static const np_shdr_identity_t A = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                                          .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" };
    static const np_shdr_identity_t B = { .device_model = "NP-T1-HOME-STD", .hw_revision = "C",
                                          .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" };
    static const struct {
        const np_shdr_identity_t *id;
        uint32_t                  want;
        const char               *what;
    } STEPS[] = {
        { &A, 1u, "the first record: 1" },
        { &A, 1u, "the same content again: still 1, so the fleet keeps one copy" },
        { &A, 1u, "and again: the number counts changes, not builds (or sessions, or dockings)" },
        { &B, 2u, "a changed content: 2" },
        { &B, 2u, "unchanged: 2" },
        { &A, 3u, "changed back: 3, never an earlier number" },
    };
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len;
    walk_t w;
    np_shdr_seq_state_t st;

    stores_reset();
    memset(&st, 0, sizeof st);
    for (size_t i = 0u; i < COUNT_OF(STEPS); i++) {
        len = 0u;
        const np_hub_status_t r = np_shdr_record_build(STEPS[i].id, NULL, &st, buf, sizeof buf, &len);
        walk(buf, len, &w);
        checkf(r == NP_HUB_OK && w.ok && int_is(buf, &w, 1u, 5u, STEPS[i].want) && st.record_seq == STEPS[i].want,
               "record_seq: %s", STEPS[i].what);
    }

    /* A build refused after the content changed (a buffer too short) leaves the state where it was. */
    len = 77u;
    check(np_shdr_record_build(&B, NULL, &st, buf, 10u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
          st.record_seq == 3u, "a refused build of a changed content does not advance record_seq");
    len = 0u;
    check(np_shdr_record_build(&B, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && st.record_seq == 4u,
          "the same content built next takes the next number, 4");
    check(g_log_reads == 0u && g_config_loads == 0u && g_cons_reads == 0u,
          "no session count and no consumable count was read at any step");
}

/* ── REQ-FWHUB-140: the sequence state persisted ──────────────────────── */

static const np_shdr_identity_t SEQ_A = { .device_model = "NP-T1-HOME-STD", .hw_revision = "B",
                                          .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" };
static const np_shdr_identity_t SEQ_B = { .device_model = "NP-T1-HOME-STD", .hw_revision = "C",
                                          .manufacture_year = 2026u, .manufacture_month = 11u, .factory_id = "F01" };

static uint32_t seq_of(const uint8_t *buf, size_t len)
{
    walk_t w;
    walk(buf, len, &w);
    if (!w.ok) {
        return 0u;
    }
    for (uint32_t v = 1u; v < 100u; v++) {
        if (int_is(buf, &w, 1u, 5u, v)) {
            return v;
        }
    }
    return 0u;
}

/* @verifies REQ-FWHUB-140#a */
static void test_the_sequence_survives_a_reboot_and_a_factory_reset_starts_it_again(void)
{
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 0u;

    stores_reset();
    seq_store_reset();
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 1u &&
          g_seq_file_seen == NP_CFG_FILE_SHDR_SEQ,
          "seq store: a helmet with no stored state builds record_seq 1, and the state is NP_CFG_FILE_SHDR_SEQ");
    /* A reboot: nothing in RAM survives; the next build reads the store. */
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 1u,
          "seq store: after a reboot the same content keeps record_seq 1");
    check(np_shdr_seq_build_persisted(&SEQ_B, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 2u,
          "seq store: a changed content after a reboot takes 2, from the stored state");
    check(np_shdr_seq_build_persisted(&SEQ_B, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 2u,
          "seq store: and stays 2 while unchanged");

    np_shdr_seq_state_t st;
    check(np_shdr_seq_load(&st) == NP_HUB_OK && st.record_seq == 2u &&
          !all_zero(st.content_sha256, sizeof st.content_sha256), "seq store: the load gives back the committed state");

    /* A factory reset's R-7 zeroes Config: the store holds nothing, and the next record is 1 again. */
    seq_store_reset();
    check(np_shdr_seq_build_persisted(&SEQ_B, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 1u,
          "seq store: after Config is zeroed (factory reset) the first record is 1");
}

/* @verifies REQ-FWHUB-140#b */
static void test_a_record_whose_state_was_not_committed_is_never_handed_over(void)
{
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 0u;

    stores_reset();
    seq_store_reset();
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 1u,
          "seq store: record 1 committed");
    const unsigned writes = g_seq_writes;
    uint8_t before[NP_SHDR_SEQ_STORE_BYTES];
    memcpy(before, g_seq_rec, sizeof before);

    g_seq_write_rc = NP_HUB_ERR_STORE_IO;
    memset(buf, 0xA5, sizeof buf);
    len = 77u;
    check(np_shdr_seq_build_persisted(&SEQ_B, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_STORE_IO && len == 0u &&
          all_zero(buf, sizeof buf) && g_seq_writes == writes + 1u && memcmp(before, g_seq_rec, sizeof before) == 0,
          "seq store: a failed commit hands over nothing (zeroed, length 0) and the stored state is unchanged");

    g_seq_write_rc = NP_HUB_OK;
    check(np_shdr_seq_build_persisted(&SEQ_B, NULL, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 2u,
          "seq store: the retry gives the changed content 2, the number never handed over before");

    /* A refused build commits nothing. */
    const unsigned w2 = g_seq_writes;
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, 10u, &len) == NP_HUB_ERR_PARAMS_TOO_LONG && len == 0u &&
          g_seq_writes == w2, "seq store: a build the buffer cannot hold writes no state");
    check(np_shdr_seq_build_persisted(NULL, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG && len == 0u &&
          g_seq_writes == w2, "seq store: no identity, no build and no write");
}

/* @verifies REQ-FWHUB-140#c */
static void test_an_unreadable_state_builds_nothing(void)
{
    static const np_hub_status_t UNKNOWN[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len;

    for (size_t i = 0u; i < COUNT_OF(UNKNOWN); i++) {
        stores_reset();
        seq_store_reset();
        g_seq_read_rc = UNKNOWN[i];
        memset(buf, 0xA5, sizeof buf);
        len = 77u;
        checkf(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == UNKNOWN[i] && len == 0u &&
               all_zero(buf, sizeof buf) && g_seq_writes == 0u,
               "seq store: a store answering %d builds nothing and writes nothing (unknown is not new)",
               (int)UNKNOWN[i]);
    }

    /* A stored state the load refuses by its form. */
    static const struct { uint8_t seq[4]; uint8_t digest; const char *what; } BAD[] = {
        { { 0u, 0u, 0u, 0u }, 1u, "record_seq 0 with a digest" },
        { { 3u, 0u, 0u, 0u }, 0u, "record_seq above 0 with no digest" },
        { { 0u, 0u, 0u, 0x80u }, 1u, "a record_seq above INTEGER's maximum" },
    };
    for (size_t i = 0u; i < COUNT_OF(BAD); i++) {
        stores_reset();
        seq_store_reset();
        g_seq_present = true;
        memcpy(g_seq_rec, BAD[i].seq, 4u);
        g_seq_rec[sizeof g_seq_rec - 1u] = BAD[i].digest;
        np_shdr_seq_state_t st;
        len = 77u;
        checkf(np_shdr_seq_load(&st) == NP_HUB_ERR_STORE_INTEGRITY && st.record_seq == 0u &&
               np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_ERR_STORE_INTEGRITY &&
               len == 0u && g_seq_writes == 0u,
               "seq store: %s is refused and builds nothing", BAD[i].what);
    }

    np_shdr_seq_state_t bad = { .record_seq = 0u, .content_sha256 = { 4u } };
    check(np_shdr_seq_commit(&bad) == NP_HUB_ERR_INVALID_ARG && np_shdr_seq_commit(NULL) == NP_HUB_ERR_INVALID_ARG,
          "seq store: a state the load would refuse is never committed");
}

/* ── REQ-FWHUB-141: module_ref and its per-helmet key ─────────────────── */

static const uint8_t MR_UID[NP_MODULE_REF_UID_LEN] = { 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef };
/* HMAC-SHA256(00 01 .. 1f, 0123456789abcdef)[0..16], computed with Python's hmac and hashlib when this was written;
 * common/npps-boot/tests/module_ref.rs pins the same value from Rust. */
static const uint8_t MR_WANT[NP_MODULE_REF_LEN] = { 0x5b, 0xb1, 0xef, 0x93, 0x88, 0x82, 0x27, 0xe2,
                                                    0xe8, 0x36, 0x91, 0xde, 0x25, 0x04, 0xdb, 0x34 };

/* @verifies REQ-FWHUB-141#a */
static void test_module_ref_is_the_keyed_hash_of_the_uid_and_never_the_uid(void)
{
    uint8_t out[NP_MODULE_REF_LEN];

    key_store_reset();
    check(np_module_ref_of(MR_UID, out) == NP_HUB_OK && memcmp(out, MR_WANT, sizeof out) == 0,
          "module_ref: HMAC-SHA256(key, uid) truncated to 16 bytes, through the Rust entry");
    bool uid_inside = false;
    for (size_t i = 0u; i + NP_MODULE_REF_UID_LEN <= sizeof out; i++) {
        uid_inside = uid_inside || memcmp(&out[i], MR_UID, NP_MODULE_REF_UID_LEN) == 0;
    }
    check(!uid_inside, "module_ref: the UID's bytes are not in the reference");
    uint8_t again[NP_MODULE_REF_LEN];
    check(np_module_ref_of(MR_UID, again) == NP_HUB_OK && memcmp(again, out, sizeof out) == 0 && g_trng_draws == 1u,
          "module_ref: one helmet gives one module one reference, from the one key drawn");
    uint8_t other_uid[NP_MODULE_REF_UID_LEN];
    memcpy(other_uid, MR_UID, sizeof other_uid);
    other_uid[7] ^= 1u;
    check(np_module_ref_of(other_uid, again) == NP_HUB_OK && memcmp(again, out, sizeof out) != 0,
          "module_ref: another module, another reference");
    check(np_module_ref_of(NULL, out) == NP_HUB_ERR_INVALID_ARG && all_zero(out, sizeof out) &&
          np_module_ref_of(MR_UID, NULL) == NP_HUB_ERR_INVALID_ARG,
          "module_ref: a NULL argument is refused, the output zeroed");
}

/* @verifies REQ-FWHUB-141#b */
static void test_the_key_is_drawn_once_kept_and_replaced_only_by_a_reset(void)
{
    uint8_t first[NP_MODULE_REF_LEN], out[NP_MODULE_REF_LEN];

    key_store_reset();
    check(np_module_ref_of(MR_UID, first) == NP_HUB_OK && g_trng_draws == 1u && g_key_writes == 1u && g_key_present,
          "module_ref key: the first reference draws a key and keeps it in Config");
    memset(g_trng_bytes, 0x5c, sizeof g_trng_bytes);
    g_trng_bytes[0] = 0x11u;
    check(np_module_ref_of(MR_UID, out) == NP_HUB_OK && memcmp(out, first, sizeof out) == 0 && g_trng_draws == 1u,
          "module_ref key: after a reboot the stored key is used, and nothing is drawn");

    /* A factory reset's R-7 zeroes Config: the next reference draws a new key, unrelated to the old one. */
    g_key_present = false;
    memset(g_key_rec, 0, sizeof g_key_rec);
    check(np_module_ref_of(MR_UID, out) == NP_HUB_OK && memcmp(out, first, sizeof out) != 0 && g_trng_draws == 2u,
          "module_ref key: after Config is zeroed (factory reset) the same module has a new, unrelated reference");
}

/* @verifies REQ-FWHUB-141#c */
static void test_a_key_that_cannot_be_read_is_never_replaced(void)
{
    static const np_hub_status_t UNKNOWN[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };
    uint8_t out[NP_MODULE_REF_LEN];

    for (size_t i = 0u; i < COUNT_OF(UNKNOWN); i++) {
        key_store_reset();
        g_key_present = true;
        g_key_read_rc = UNKNOWN[i];
        memset(out, 0xA5, sizeof out);
        checkf(np_module_ref_of(MR_UID, out) == UNKNOWN[i] && all_zero(out, sizeof out) && g_trng_draws == 0u &&
               g_key_writes == 0u,
               "module_ref key: a store answering %d draws nothing, writes nothing and gives no reference",
               (int)UNKNOWN[i]);
    }

    key_store_reset();
    g_key_present = true;
    memset(g_key_rec, 0x77, sizeof g_key_rec);
    check(np_module_ref_of(MR_UID, out) == NP_HUB_ERR_STORE_INTEGRITY && g_trng_draws == 0u && g_key_writes == 0u,
          "module_ref key: a stored key of one repeated byte is refused, and not replaced");
}

/* @verifies REQ-FWHUB-141#d */
static void test_a_failed_or_degenerate_draw_keeps_nothing(void)
{
    uint8_t out[NP_MODULE_REF_LEN];

    key_store_reset();
    g_trng_rc = NP_HUB_ERR_GENERIC;
    memset(out, 0xA5, sizeof out);
    check(np_module_ref_of(MR_UID, out) == NP_HUB_ERR_GENERIC && all_zero(out, sizeof out) && g_key_writes == 0u,
          "module_ref key: a failed draw keeps nothing and gives no reference");

    key_store_reset();
    memset(g_trng_bytes, 0x00, sizeof g_trng_bytes);
    check(np_module_ref_of(MR_UID, out) == NP_HUB_ERR_GENERIC && g_key_writes == 0u,
          "module_ref key: a draw of one repeated byte (a stuck source) keeps nothing");

    key_store_reset();
    g_key_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_module_ref_of(MR_UID, out) == NP_HUB_ERR_GENERIC && all_zero(out, sizeof out) && !g_key_present,
          "module_ref key: a key that could not be kept gives no reference");
    g_key_write_rc = NP_HUB_OK;
    check(np_module_ref_of(MR_UID, out) == NP_HUB_OK && memcmp(out, MR_WANT, sizeof out) == 0,
          "module_ref key: the next call tries again");
}

/* ── REQ-FWHUB-142: each accessory slot's latest verdict ──────────────── */

static void port_store_reset(void)
{
    memset(g_port_rec, 0, sizeof g_port_rec);
    g_port_present = false;
    g_port_read_rc = NP_HUB_OK;
    g_port_write_rc = NP_HUB_OK;
    g_port_writes = 0u;
    np_port_auth_test_forget();
}

/* The auth_failed value of slot's row in a walked record, or -1 if the row is not there. */
static int port_failed_of(const uint8_t *r, const walk_t *w, unsigned slot)
{
    for (size_t i = 0u; i + 1u < w->nfields; i++) {
        const wfield_t *a = &w->f[i];
        const wfield_t *b = &w->f[i + 1u];
        if (a->table == 10u && a->column == 1u && b->table == 10u && b->column == 2u &&
            ((unsigned)r[a->at] << 8 | r[a->at + 1u]) == slot) {
            return r[b->at];
        }
    }
    return -1;
}

/* @verifies REQ-FWHUB-142#a */
static void test_a_slots_verdict_is_its_last_authentication_and_survives_a_reboot(void)
{
    uint32_t m = 99u;

    port_store_reset();
    check(np_port_auth_get(&m) == NP_HUB_ERR_NOT_PRESENT && m == 0u, "port auth: before bring-up the verdicts are unknown");
    check(np_port_auth_boot() == NP_HUB_ERR_NOT_PRESENT && np_port_auth_get(&m) == NP_HUB_OK && m == 0u,
          "port auth: nothing stored (a new or reset helmet): every slot passes, and the verdicts are known");
    np_port_auth_note(9u, false);
    check(np_port_auth_get(&m) == NP_HUB_OK && m == (1u << 9), "port auth: a failed authentication sets the slot's bit");
    np_port_auth_note(9u, false);
    np_port_auth_note(10u, true);
    check(np_port_auth_get(&m) == NP_HUB_OK && m == (1u << 9), "port auth: a second failure, or another slot's pass, changes nothing");
    check(np_port_auth_sync() == NP_HUB_OK && g_port_writes == 1u && g_port_rec[1] == 0x02u,
          "port auth: the change is written once, as the 4-byte mask");
    check(np_port_auth_sync() == NP_HUB_OK && g_port_writes == 1u, "port auth: nothing changed, nothing written");

    np_port_auth_test_forget();   /* a reboot */
    check(np_port_auth_boot() == NP_HUB_OK && np_port_auth_get(&m) == NP_HUB_OK && m == (1u << 9),
          "port auth: after a reboot the stored verdict is read back");
    np_port_auth_note(9u, true);
    check(np_port_auth_get(&m) == NP_HUB_OK && m == 0u && np_port_auth_sync() == NP_HUB_OK && g_port_rec[1] == 0u,
          "port auth: a later pass clears the slot, and is written");
    np_port_auth_note(19u, false);
    np_port_auth_note(0xFFu, false);
    check(np_port_auth_get(&m) == NP_HUB_OK && m == 0u, "port auth: a slot the hub does not have is ignored");
    check(np_port_auth_get(NULL) == NP_HUB_ERR_INVALID_ARG, "port auth: NULL refused");
}

/* @verifies REQ-FWHUB-142#b */
static void test_the_verdicts_are_kept_before_a_record_leaves(void)
{
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;

    stores_reset();
    seq_store_reset();
    port_store_reset();
    (void)np_port_auth_boot();
    np_port_auth_note(10u, false);
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && g_port_writes == 1u &&
          g_port_rec[1] == 0x04u, "port auth: the persisted build writes the changed verdicts first");
    walk(buf, len, &w);
    check(w.ok && w.sections == (NP_SHDR_REC_PORTS_WIRED ? 3u : 2u) && w.table[1] == (NP_SHDR_REC_PORTS_WIRED ? 10u : 15u),
          "port auth: the record carries the section only once the builder is wired (NP_SHDR_REC_PORTS_WIRED)");

    /* A verdict that could not be written does not stop the record. */
    np_port_auth_note(9u, false);
    g_port_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK, "port auth: a failed write still builds");
    g_port_write_rc = NP_HUB_OK;
    const unsigned before = g_port_writes;
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && g_port_writes == before + 1u &&
          g_port_rec[1] == 0x06u, "port auth: and the next build writes it");
}

/* @verifies REQ-FWHUB-142#c */
static void test_unknown_verdicts_send_no_rows(void)
{
    static const np_hub_status_t UNKNOWN[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };
    uint8_t buf[NP_SHDR_REC_LEN];
    size_t len;
    walk_t w;
    uint32_t m;

    for (size_t i = 0u; i < COUNT_OF(UNKNOWN); i++) {
        stores_reset();
        seq_store_reset();
        port_store_reset();
        g_port_present = true;
        g_port_rec[1] = 0x02u;
        g_port_read_rc = UNKNOWN[i];
        checkf(np_port_auth_boot() == UNKNOWN[i] && np_port_auth_get(&m) == NP_HUB_ERR_NOT_PRESENT,
               "port auth: a store answering %d leaves the verdicts unknown", (int)UNKNOWN[i]);
        np_port_auth_note(9u, true);
        len = 0u;
        check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK && g_port_writes == 0u,
              "port auth: unknown verdicts are never written over, even after a note");
        walk(buf, len, &w);
        check(w.ok && w.sections == 2u && w.table[1] == 15u, "port auth: and the record carries no accessory_port_auth section");
        (void)m;
    }

    port_store_reset();
    g_port_present = true;
    g_port_rec[2] = 0x08u;   /* bit 19: a slot the hub does not have */
    check(np_port_auth_boot() == NP_HUB_ERR_STORE_INTEGRITY && np_port_auth_get(&m) == NP_HUB_ERR_NOT_PRESENT,
          "port auth: a stored bit at or above slot 19 is refused, the verdicts unknown");
    check(np_port_auth_reset() == NP_HUB_OK && np_port_auth_get(&m) == NP_HUB_OK && m == 0u && g_port_rec[2] == 0u,
          "port auth: the service reset writes the empty mask and makes the verdicts known");
}

/* @verifies REQ-FWHUB-142#d,e */
static void test_the_record_has_a_row_for_every_slot(void)
{
    uint8_t rec[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;

    const bool read = encode_and_walk(&LONGEST_WITH_PORTS, rec, &len, &w);
    check(read && w.sections == 2u && w.table[1] == 10u && w.rows[1] == 19u,
          "port auth record: accessory_port_auth (10) follows devices, with 19 rows");
    bool every = true;
    for (unsigned slot = 0u; slot < 19u; slot++) {
        every = every && port_failed_of(rec, &w, slot) == (slot == 9u ? 1 : 0);
    }
    check(every, "port auth record: a row for each slot 0 to 18, failed only where its bit is set");

    np_shdr_snapshot_t bad = LONGEST_WITH_PORTS;
    bad.port_failed_mask = 1u << 19;
    check(np_shdr_record_encode(&bad, rec, sizeof rec, &len) == NP_HUB_ERR_INVALID_ARG && len == 0u,
          "port auth record: a verdict for slot 19, which the hub does not have, refuses the record");

#if NP_SHDR_REC_PORTS_WIRED
    /* A changed verdict is a changed content: record_seq advances, and an unchanged one keeps it. */
    np_shdr_seq_state_t st;
    uint8_t buf[NP_SHDR_REC_LEN];
    memset(&st, 0, sizeof st);
    stores_reset();
    port_store_reset();
    (void)np_port_auth_boot();
    check(np_shdr_record_build(&SEQ_A, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && st.record_seq == 1u, "builds 1");
    check(np_shdr_record_build(&SEQ_A, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && st.record_seq == 1u,
          "port auth record: unchanged verdicts keep record_seq");
    np_port_auth_note(9u, false);
    check(np_shdr_record_build(&SEQ_A, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && st.record_seq == 2u,
          "port auth record: a changed verdict advances it");
    np_port_auth_note(9u, false);
    check(np_shdr_record_build(&SEQ_A, NULL, &st, buf, sizeof buf, &len) == NP_HUB_OK && st.record_seq == 2u,
          "port auth record: a second failure of the same slot does not: record_seq counts changes, not insertions");
#endif
    port_store_reset();
}

/* ── REQ-FWHUB-143: the helmet's table from module_ref to UID ──────────── */

static void book_store_reset(void)
{
    memset(g_book_rec, 0, sizeof g_book_rec);
    g_book_present = false;
    g_book_read_rc = NP_HUB_OK;
    g_book_write_rc = NP_HUB_OK;
    g_book_writes = 0u;
    np_modref_book_test_forget();
}

static void uid_n(uint32_t n, uint8_t uid[NP_MODULE_REF_UID_LEN])
{
    memset(uid, 0, NP_MODULE_REF_UID_LEN);
    uid[0] = 0xA0u;
    uid[4] = (uint8_t)(n >> 24); uid[5] = (uint8_t)(n >> 16); uid[6] = (uint8_t)(n >> 8); uid[7] = (uint8_t)n;
}

/* @verifies REQ-FWHUB-143#a */
static void test_a_module_no_longer_fitted_is_found_by_its_reference(void)
{
    uint8_t ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN], again[NP_MODULE_REF_LEN];

    key_store_reset();
    book_store_reset();
    check(np_modref_book_boot() == NP_HUB_ERR_NOT_PRESENT, "modref book: nothing stored is an empty table");
    check(np_modref_book_note(MR_UID, ref) == NP_HUB_OK && memcmp(ref, MR_WANT, sizeof ref) == 0 && g_book_writes == 1u,
          "modref book: a fitted module's reference is the module_ref, and the pair is written");
    check(np_modref_book_note(MR_UID, again) == NP_HUB_OK && memcmp(again, ref, sizeof ref) == 0 && g_book_writes == 1u,
          "modref book: the same module fitted again changes nothing and writes nothing");
    check(np_modref_book_lookup(ref, uid) == NP_HUB_OK && memcmp(uid, MR_UID, sizeof uid) == 0,
          "modref book: a reference gives back the UID it was made from, which module_ref alone cannot");
    uint8_t other[NP_MODULE_REF_LEN];
    memcpy(other, ref, sizeof other);
    other[0] ^= 1u;
    check(np_modref_book_lookup(other, uid) == NP_HUB_ERR_NOT_PRESENT && all_zero(uid, sizeof uid),
          "modref book: a reference this helmet never gave resolves to nothing");
    uint8_t scratch[NP_MODULE_REF_LEN];
    check(np_modref_book_lookup(NULL, uid) == NP_HUB_ERR_INVALID_ARG &&
              np_modref_book_note(NULL, scratch) == NP_HUB_ERR_INVALID_ARG && all_zero(scratch, sizeof scratch),
          "modref book: NULL refused, the output zeroed");

    np_modref_book_test_forget();   /* a reboot */
    check(np_modref_book_boot() == NP_HUB_OK && np_modref_book_lookup(ref, uid) == NP_HUB_OK &&
          memcmp(uid, MR_UID, sizeof uid) == 0, "modref book: after a reboot the stored table resolves it");
}

/* @verifies REQ-FWHUB-143#b */
static void test_a_full_table_replaces_the_entry_first_noted_longest_ago(void)
{
    uint8_t uid[NP_MODULE_REF_UID_LEN], ref0[NP_MODULE_REF_LEN], ref1[NP_MODULE_REF_LEN], r[NP_MODULE_REF_LEN];
    uint8_t got[NP_MODULE_REF_UID_LEN];

    key_store_reset();
    book_store_reset();
    (void)np_modref_book_boot();
    bool all = true;
    for (uint32_t n = 0u; n < NP_MODREF_BOOK_ENTRIES; n++) {
        uid_n(n, uid);
        all = all && np_modref_book_note(uid, n == 0u ? ref0 : (n == 1u ? ref1 : r)) == NP_HUB_OK;
    }
    check(all && g_book_writes == NP_MODREF_BOOK_ENTRIES, "modref book: 128 modules fill the table, each written once");
    uid_n(0u, uid);
    check(np_modref_book_note(uid, r) == NP_HUB_OK && g_book_writes == NP_MODREF_BOOK_ENTRIES,
          "modref book: module 0 fitted again is not new, and does not change its place");
    uid_n(NP_MODREF_BOOK_ENTRIES, uid);
    check(np_modref_book_note(uid, r) == NP_HUB_OK && np_modref_book_lookup(ref0, got) == NP_HUB_ERR_NOT_PRESENT &&
          np_modref_book_lookup(ref1, got) == NP_HUB_OK && np_modref_book_lookup(r, got) == NP_HUB_OK,
          "modref book: the 129th module replaces the entry first noted longest ago, and no other");
    np_modref_book_test_forget();
    check(np_modref_book_boot() == NP_HUB_OK && np_modref_book_lookup(r, got) == NP_HUB_OK &&
          np_modref_book_lookup(ref0, got) == NP_HUB_ERR_NOT_PRESENT, "modref book: and so after a reboot");
    uid_n(NP_MODREF_BOOK_ENTRIES + 1u, uid);
    check(np_modref_book_note(uid, r) == NP_HUB_OK && np_modref_book_lookup(ref1, got) == NP_HUB_ERR_NOT_PRESENT,
          "modref book: the order survives the reboot: the next replaced is the next oldest");
}

/* @verifies REQ-FWHUB-143#c */
static void test_an_unreadable_table_resolves_and_adds_nothing(void)
{
    static const np_hub_status_t UNKNOWN[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };
    uint8_t ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN];

    for (size_t i = 0u; i < COUNT_OF(UNKNOWN); i++) {
        key_store_reset();
        book_store_reset();
        g_book_present = true;
        g_book_read_rc = UNKNOWN[i];
        checkf(np_modref_book_boot() == UNKNOWN[i] && np_modref_book_note(MR_UID, ref) == NP_HUB_ERR_NOT_PRESENT &&
               memcmp(ref, MR_WANT, sizeof ref) == 0 && g_book_writes == 0u &&
               np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT,
               "modref book: a store answering %d: the reference is still given, but nothing is added or found",
               (int)UNKNOWN[i]);
    }
    /* A stored form the boot refuses. */
    static const struct { size_t at; uint8_t v; const char *what; } BAD[] = {
        { 0u, 'X', "a wrong magic" }, { 3u, 2u, "another version" }, { 6u, 1u, "a reserved byte" },
        { 5u, 0x01u, "a count above 128" }, { 8u + 24u * 2u + 100u, 1u, "a byte past the used entries" },
    };
    for (size_t i = 0u; i < COUNT_OF(BAD); i++) {
        key_store_reset();
        book_store_reset();
        (void)np_modref_book_boot();
        (void)np_modref_book_note(MR_UID, ref);
        np_modref_book_test_forget();
        g_book_rec[BAD[i].at] = BAD[i].v;
        checkf(np_modref_book_boot() == NP_HUB_ERR_STORE_INTEGRITY && np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT,
               "modref book: %s is refused, and the table is unknown", BAD[i].what);
    }
    key_store_reset();
    book_store_reset();
    (void)np_modref_book_boot();
    (void)np_modref_book_note(MR_UID, ref);
    uint8_t uid2[NP_MODULE_REF_UID_LEN];
    uid_n(7u, uid2);
    (void)np_modref_book_note(uid2, ref);
    np_modref_book_test_forget();
    memcpy(&g_book_rec[8u + NP_MODREF_BOOK_ENTRY_LEN], &g_book_rec[8u], NP_MODULE_REF_LEN);   /* entry 1 takes 0's ref */
    check(np_modref_book_boot() == NP_HUB_ERR_STORE_INTEGRITY, "modref book: two entries for one reference are refused");
}

/* @verifies REQ-FWHUB-143#d */
static void test_a_reset_or_a_clear_leaves_no_old_reference_resolvable(void)
{
    uint8_t ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN];

    key_store_reset();
    book_store_reset();
    (void)np_modref_book_boot();
    (void)np_modref_book_note(MR_UID, ref);
    /* Factory reset: R-7 zeroes Config, the key and the table with it. */
    memset(g_key_rec, 0, sizeof g_key_rec);
    g_key_present = false;
    memset(g_trng_bytes, 0x3C, sizeof g_trng_bytes);
    g_trng_bytes[0] = 1u;
    memset(g_book_rec, 0, sizeof g_book_rec);
    g_book_present = false;
    np_modref_book_test_forget();
    check(np_modref_book_boot() == NP_HUB_ERR_NOT_PRESENT && np_modref_book_lookup(ref, uid) == NP_HUB_ERR_NOT_PRESENT,
          "modref book: after a factory reset a reference made before it resolves to nothing");
    uint8_t fresh[NP_MODULE_REF_LEN];
    check(np_modref_book_note(MR_UID, fresh) == NP_HUB_OK && memcmp(fresh, ref, sizeof ref) != 0,
          "modref book: and the same module, fitted again, has a new reference under the new key");

    check(np_modref_book_clear() == NP_HUB_OK && np_modref_book_lookup(fresh, uid) == NP_HUB_ERR_NOT_PRESENT,
          "modref book: a clear (a change of owner without a reset) empties the table");
    np_modref_book_test_forget();
    check(np_modref_book_boot() == NP_HUB_OK && np_modref_book_lookup(fresh, uid) == NP_HUB_ERR_NOT_PRESENT,
          "modref book: and the empty table is what is stored");
    (void)np_modref_book_note(MR_UID, fresh);
    g_book_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_modref_book_clear() == NP_HUB_ERR_STORE_IO && np_modref_book_lookup(fresh, uid) == NP_HUB_ERR_NOT_PRESENT &&
          np_modref_book_note(MR_UID, fresh) == NP_HUB_ERR_NOT_PRESENT,
          "modref book: a clear that could not be written leaves the table unknown, not empty");
    g_book_write_rc = NP_HUB_OK;
}

/* ── REQ-FWHUB-127: no consumable count leaves the helmet ──────────────── */

/* @verifies REQ-FWHUB-127#a */
static void test_the_builder_never_reads_the_consumable_counts(void)
{
    uint8_t rec[NP_SHDR_REC_LEN];
    size_t len = 0u;
    walk_t w;
    np_shdr_seq_state_t st;

    stores_reset();   /* the consumables store holds counts, and answers OK */
    memset(&st, 0, sizeof st);
    check(np_shdr_record_build(&GOLDEN[0].s.identity, NULL, &st, rec, sizeof rec, &len) == NP_HUB_OK, "builds");
    walk(rec, len, &w);
    check(w.ok && w.sections == 2u && w.table[1] == 15u,
          "with the consumable counts readable, the record is still the devices row and the IRLT build flag");
    check(g_cons_reads == 0u, "the builder does not read the consumable counts (OI-PRIV-82 Q4a)");
}

/* @verifies REQ-FWHUB-127#b */
static void test_every_record_holds_only_the_tables_the_hub_keeps(void)
{
    static const uint8_t KEPT[] = { 1u, 4u, 10u, 15u, 16u, 17u };
    for (size_t g = 0u; g < COUNT_OF(GOLDEN); g++) {
        uint8_t rec[NP_SHDR_REC_LEN];
        size_t len = 0u;
        walk_t w;
        bool only = encode_and_walk(&GOLDEN[g].s, rec, &len, &w);
        for (unsigned t = 0u; t < w.sections; t++) {
            only = only && memchr(KEPT, w.table[t], sizeof KEPT) != NULL;
        }
        checkf(only, "%s: no table but the six the hub keeps: no consumable count and no window count", GOLDEN[g].name);
    }
}

/* ── REQ-FWHUB-151: the faults as latest state ─────────────────────────── */

static void fault_store_reset(void)
{
    memset(g_fault_rec, 0, sizeof g_fault_rec);
    g_fault_present = false;
    g_fault_read_rc = NP_HUB_OK;
    g_fault_write_rc = NP_HUB_OK;
    g_fault_writes = 0u;
    np_fault_state_test_forget();
}

static np_fault_state_entry_t g_faults_seen[NP_FAULT_STATE_ENTRIES];

static size_t faults(void)
{
    size_t n = 999u;
    return np_fault_state_get(g_faults_seen, NP_FAULT_STATE_ENTRIES, &n) == NP_HUB_OK ? n : 999u;
}

static bool fault_is(size_t i, uint32_t seq, uint8_t type, uint8_t code, bool cleared)
{
    const np_fault_state_entry_t *e = &g_faults_seen[i];
    return e->fault_seq == seq && e->mod_type == type && e->code == code && e->cleared == cleared;
}

/* @verifies REQ-FWHUB-151#a */
static void test_a_kind_of_fault_is_one_entry_however_often_it_happens(void)
{
    fault_store_reset();
    (void)np_fault_state_boot();
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE2u);
    np_fault_state_note(NP_MOD_CVNS, 0xD1u);
    for (int i = 0; i < 500; i++) {
        np_fault_state_note(NP_MOD_PBM_BASE, 0xE2u);
    }
    np_fault_state_note(NP_MOD_PBM_SMART, 0xE2u);
    check(faults() == 3u && fault_is(0u, 0u, NP_MOD_PBM_BASE, 0xE2u, false) && fault_is(1u, 1u, NP_MOD_CVNS, 0xD1u, false) &&
          fault_is(2u, 2u, NP_MOD_PBM_SMART, 0xE2u, false),
          "faults: one entry per kind, numbered as each kind first happened; 500 repeats add and renumber nothing");
    size_t n = 0u;
    check(np_fault_state_get(g_faults_seen, 1u, &n) == NP_HUB_OK && n == 3u, "faults: a short buffer still learns how many there are");
    check(np_fault_state_get(NULL, 1u, &n) == NP_HUB_ERR_INVALID_ARG && np_fault_state_get(g_faults_seen, 1u, NULL) == NP_HUB_ERR_INVALID_ARG,
          "faults: NULL refused");
}

/* @verifies REQ-FWHUB-151#c */
static void test_faults_survive_a_reboot_and_are_written_only_when_they_change(void)
{
    fault_store_reset();
    check(faults() == 999u, "faults: before bring-up they are unknown");
    check(np_fault_state_boot() == NP_HUB_ERR_NOT_PRESENT && faults() == 0u, "faults: nothing stored (a new or reset helmet) is no fault");
    check(np_fault_state_sync() == NP_HUB_OK && g_fault_writes == 0u, "faults: nothing noted, nothing written");
    np_fault_state_note(NP_MOD_TDCS, 0xD1u);
    g_fault_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_fault_state_sync() == NP_HUB_ERR_STORE_IO, "faults: a failed write is reported");
    g_fault_write_rc = NP_HUB_OK;
    check(np_fault_state_sync() == NP_HUB_OK && g_fault_writes == 2u, "faults: and is tried again at the next");
    np_fault_state_note(NP_MOD_TDCS, 0xD1u);
    check(np_fault_state_sync() == NP_HUB_OK && g_fault_writes == 2u, "faults: a repeat writes nothing");

    np_fault_state_test_forget();   /* a reboot */
    check(np_fault_state_boot() == NP_HUB_OK && faults() == 1u && fault_is(0u, 0u, NP_MOD_TDCS, 0xD1u, false),
          "faults: read back after a reboot");
    np_fault_state_note(NP_MOD_AUDIO, 0x01u);
    check(faults() == 2u && fault_is(1u, 1u, NP_MOD_AUDIO, 0x01u, false), "faults: the sequence goes on after a reboot");
}

/* @verifies REQ-FWHUB-151#c */
static void test_an_unreadable_fault_table_is_unknown_and_never_written_over(void)
{
    static const np_hub_status_t UNREAD[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };
    for (size_t i = 0u; i < COUNT_OF(UNREAD); i++) {
        fault_store_reset();
        g_fault_read_rc = UNREAD[i];
        check(np_fault_state_boot() == UNREAD[i] && faults() == 999u, "faults: a store that cannot be read leaves them unknown");
        np_fault_state_note(NP_MOD_TDCS, 0xD1u);
        check(faults() == 999u && np_fault_state_clear(NP_MOD_TDCS, 0xD1u) == NP_HUB_ERR_NOT_PRESENT &&
              np_fault_state_sync() == NP_HUB_OK && g_fault_writes == 0u, "faults: while unknown nothing is noted, cleared or written");
    }

    /* A stored table this build did not write: one byte wrong at a time. */
    static const struct { size_t at; uint8_t v; } BAD[] = {
        { 0u, 2u }, { 1u, NP_FAULT_STATE_ENTRIES + 1u }, { 2u, 1u }, { 3u, 1u }, { 4u, 1u },  /* format, count, zeros, next */
        { 7u, 0xFFu }, { 8u + 6u, 2u }, { 15u, 0u },              /* next past the last number; cleared 2; seq not ascending */
    };
    for (size_t i = 0u; i < COUNT_OF(BAD); i++) {
        fault_store_reset();
        (void)np_fault_state_boot();
        np_fault_state_note(NP_MOD_TDCS, 0xD1u);
        np_fault_state_note(NP_MOD_AUDIO, 0x01u);
        (void)np_fault_state_sync();
        g_fault_rec[BAD[i].at] = BAD[i].v;
        np_fault_state_test_forget();
        checkf(np_fault_state_boot() == NP_HUB_ERR_STORE_INTEGRITY && faults() == 999u, "faults: malformed table %zu refused", i);
    }
}

/* @verifies REQ-FWHUB-151#d */
static void test_a_fault_stands_until_service_clears_it(void)
{
    fault_store_reset();
    (void)np_fault_state_boot();
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE1u);
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE2u);
    check(np_fault_state_clear(NP_MOD_PBM_BASE, 0x33u) == NP_HUB_ERR_NOT_PRESENT, "faults: a fault that does not stand is not cleared");
    check(np_fault_state_clear(NP_MOD_PBM_BASE, 0xE1u) == NP_HUB_OK && g_fault_writes == 1u && faults() == 2u &&
          fault_is(0u, 0u, NP_MOD_PBM_BASE, 0xE1u, true) && fault_is(1u, 1u, NP_MOD_PBM_BASE, 0xE2u, false),
          "faults: service clears one kind, and it is written at once");
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE1u);
    check(faults() == 3u && fault_is(0u, 0u, NP_MOD_PBM_BASE, 0xE1u, true) && fault_is(2u, 2u, NP_MOD_PBM_BASE, 0xE1u, false),
          "faults: a cleared fault that happens again is a new entry, so a repair that did not hold shows");
    (void)np_fault_state_sync();
    np_fault_state_test_forget();
    check(np_fault_state_boot() == NP_HUB_OK && faults() == 3u && g_faults_seen[0].cleared && !g_faults_seen[2].cleared,
          "faults: which are cleared survives a reboot");
}

/* @verifies REQ-FWHUB-151#e */
static void test_a_full_fault_table_gives_up_a_cleared_entry_first_and_never_wraps(void)
{
    fault_store_reset();
    (void)np_fault_state_boot();
    for (size_t i = 0u; i < NP_FAULT_STATE_ENTRIES; i++) {
        np_fault_state_note(NP_MOD_EEG, (uint8_t)i);
    }
    (void)np_fault_state_clear(NP_MOD_EEG, 7u);
    np_fault_state_note(NP_MOD_AUDIO, 1u);
    check(faults() == NP_FAULT_STATE_ENTRIES && g_faults_seen[6].code == 6u && g_faults_seen[7].code == 8u &&
          fault_is(NP_FAULT_STATE_ENTRIES - 1u, NP_FAULT_STATE_ENTRIES, NP_MOD_AUDIO, 1u, false),
          "faults: full, the cleared entry gives up its place");
    np_fault_state_note(NP_MOD_AUDIO, 2u);
    check(faults() == NP_FAULT_STATE_ENTRIES && g_faults_seen[0].code == 1u, "faults: with none cleared, the lowest fault_seq does");

    /* fault_seq is a signed INTEGER in the fleet: its last number is given out once and never wrapped. */
    fault_store_reset();
    g_fault_rec[0] = NP_FAULT_STATE_FORMAT;
    memset(&g_fault_rec[4], 0xFF, 3u);
    g_fault_rec[7] = 0x7Fu;
    g_fault_present = true;
    check(np_fault_state_boot() == NP_HUB_OK, "faults: a table whose next number is the last one reads");
    np_fault_state_note(NP_MOD_AUDIO, 1u);
    np_fault_state_note(NP_MOD_AUDIO, 2u);
    check(faults() == 1u && fault_is(0u, NP_FAULT_STATE_SEQ_MAX, NP_MOD_AUDIO, 1u, false), "faults: the last number is given once, then none");
    (void)np_fault_state_sync();
    np_fault_state_test_forget();
    check(np_fault_state_boot() == NP_HUB_OK && faults() == 1u, "faults: and that table still reads after a reboot");
}

/* ── REQ-FWHUB-153, -154: the other tables' sources, and all of them in one build ── */

/* @verifies REQ-FWHUB-153#a,b */
static void test_the_storage_chips_wear_is_reported_only_when_it_was_read(void)
{
    np_storage_health_t h = { 9u, 9u, true };
    static const struct { uint8_t pre; bool known; bool block; } READS[] = {
        { 0u, false, false }, { 1u, true, false }, { 2u, true, false }, { 3u, true, true }, { 4u, false, false }, { 0xFFu, false, false },
    };

    g_emmc_rc = NP_HUB_ERR_STORE_IO;
    g_emmc_pre_eol = 1u;
    check(np_storage_health_boot() == NP_HUB_ERR_STORE_IO && np_storage_health_get(&h) == NP_HUB_ERR_NOT_PRESENT &&
          h.pre_eol_info == 0u && !h.eol_block, "storage: a chip that could not be read is unknown, not healthy");
    g_emmc_rc = NP_HUB_OK;
    g_emmc_life = 0x0Bu;
    for (size_t i = 0u; i < COUNT_OF(READS); i++) {
        g_emmc_pre_eol = READS[i].pre;
        const bool known = np_storage_health_boot() == NP_HUB_OK;
        checkf(known == READS[i].known && (np_storage_health_get(&h) == NP_HUB_OK) == known &&
               (!known || (h.pre_eol_info == READS[i].pre && h.wear_slc == 0x0Bu && h.eol_block == READS[i].block)),
               "storage: PRE_EOL_INFO %u", (unsigned)READS[i].pre);
    }
    check(np_storage_health_get(NULL) == NP_HUB_ERR_INVALID_ARG, "storage: NULL refused");
}

static uint8_t g_elem_type;   /* what the next polled module reports */
static np_hub_status_t one_element(uint16_t socket_id, void *ctx, uint8_t *types, uint8_t max, uint8_t *count)
{
    (void)socket_id; (void)ctx; (void)max;
    types[0] = NP_ELEM_NTC;
    types[1] = g_elem_type;
    *count = 2u;
    return NP_HUB_OK;
}

static void fit(uint16_t id, uint8_t elem, uint32_t uid)
{
    np_module_uid_t u;
    bool changed;
    uid_n(uid, u.b);
    g_elem_type = elem;
    (void)np_module_map_apply_poll(id, &u, 0u, one_element, NULL, &changed);
}

static const np_socket_geom_t FIVE[] = { { true, 0, 0 }, { true, 1, 0 }, { false, 2, 0 }, { true, 3, 0 }, { true, 4, 0 } };

static void lattice_reset(void)
{
    key_store_reset();
    book_store_reset();
    (void)np_modref_book_boot();
    (void)np_module_map_init(FIVE, COUNT_OF(FIVE));
    fit(0u, NP_ELEM_LED_808, 1u);
    fit(3u, NP_ELEM_DUAL_ELECTRODE, 2u);
    fit(4u, NP_ELEM_EEG_ELECTRODE, 3u);
}

/* @verifies REQ-FWHUB-154#a */
static void test_the_inventory_has_a_row_for_every_socket_and_names_modules_by_reference(void)
{
    static np_shdr_module_row_t rows[NP_SHDR_MODULE_ROWS_MAX];
    np_shdr_inventory_t inv;
    uint8_t ref[NP_MODULE_REF_LEN], uid[NP_MODULE_REF_UID_LEN], back[NP_MODULE_REF_UID_LEN];

    lattice_reset();
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_OK && inv.n == 4u && inv.rows == rows, "inventory: a row for each wired socket, and none for one that is not");
    check(rows[0].socket_number == 1u && rows[1].socket_number == 2u && rows[2].socket_number == 4u && rows[3].socket_number == 5u,
          "inventory: by socket number, which starts at 1");
    check(rows[0].fitted && !rows[1].fitted && rows[2].fitted && rows[3].fitted, "inventory: an empty socket has a row that says so");
    check(strcmp(rows[0].part_type, "T1-A-PBM-BASE") == 0 && strcmp(rows[2].part_type, "T1-B-DUAL-ELEC") == 0 && rows[3].part_type == NULL,
          "inventory: the part type comes from the module's elements, and a kind the schema does not name has none");
    uid_n(1u, uid);
    check(np_module_ref_of(uid, ref) == NP_HUB_OK && memcmp(rows[0].module_ref, ref, sizeof ref) == 0 &&
          np_modref_book_lookup(ref, back) == NP_HUB_OK && memcmp(back, uid, sizeof uid) == 0,
          "inventory: the module is its module_ref, and the helmet can resolve it later");
    fit(0u, NP_ELEM_LED_1064, 4u);
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_OK && strcmp(rows[0].part_type, "ZM-1064-SMART") == 0, "inventory: a tile with a 1064 nm emitter is the smart module");
}

/* @verifies REQ-FWHUB-154#b */
static void test_an_inventory_that_is_not_whole_is_not_sent(void)
{
    static np_shdr_module_row_t rows[NP_SHDR_MODULE_ROWS_MAX];
    np_shdr_inventory_t inv;

    lattice_reset();
    check(np_shdr_inventory_read(false, rows, &inv) == NP_HUB_ERR_NOT_PRESENT && inv.rows == NULL && inv.n == 0u,
          "inventory: a lattice not yet polled is unknown, not empty");
    g_book_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_ERR_STORE_IO && inv.rows == NULL,
          "inventory: a module whose reference could not be kept leaves the whole inventory unread, never the socket empty");
    g_book_write_rc = NP_HUB_OK;
    static np_socket_geom_t many[NP_SHDR_MODULE_ROWS_MAX + 1u];
    for (size_t i = 0u; i < COUNT_OF(many); i++) { many[i] = (np_socket_geom_t){ true, (int16_t)i, 0 }; }
    (void)np_module_map_init(many, (uint16_t)COUNT_OF(many));
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_ERR_CMD_TOO_MANY && inv.rows == NULL, "inventory: more sockets than a record can carry is refused, never cut short");
    np_module_map_unbind();
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_ERR_NOT_PRESENT, "inventory: no layout, no inventory");
    check(np_shdr_inventory_read(true, NULL, &inv) == NP_HUB_ERR_INVALID_ARG && np_shdr_inventory_read(true, rows, NULL) == NP_HUB_ERR_INVALID_ARG,
          "inventory: NULL refused");
}

/* @verifies REQ-FWHUB-152#d */
static void test_the_build_carries_every_table_the_hub_knows_and_leaves_out_the_rest(void)
{
    static np_shdr_module_row_t rows[NP_SHDR_MODULE_ROWS_MAX];
    static uint8_t buf[NP_SHDR_REC_LEN];
    static walk_t w;
    np_shdr_inventory_t inv;
    size_t len = 0u;

    stores_reset();
    seq_store_reset();
    port_store_reset();
    (void)np_port_auth_boot();
    fault_store_reset();
    g_fault_read_rc = NP_HUB_ERR_STORE_IO;
    (void)np_fault_state_boot();
    g_emmc_rc = NP_HUB_ERR_STORE_IO;
    (void)np_storage_health_boot();
    check(np_shdr_seq_build_persisted(&SEQ_A, NULL, buf, sizeof buf, &len) == NP_HUB_OK, "builds with nothing else known");
    walk(buf, len, &w);
    check(w.ok && w.sections == 3u && w.table[1] == 10u && w.table[2] == 15u && seq_of(buf, len) == 1u,
          "build: an unknown inventory, fault table or storage chip has no section, never one that says all is well");

    lattice_reset();
    check(np_shdr_inventory_read(true, rows, &inv) == NP_HUB_OK, "the lattice reads");
    fault_store_reset();
    (void)np_fault_state_boot();
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE1u);
    g_emmc_rc = NP_HUB_OK;
    g_emmc_pre_eol = 2u;
    g_emmc_life = 5u;
    (void)np_storage_health_boot();
    g_fault_io_unlocked = false;
    check(np_shdr_seq_build_persisted(&SEQ_A, &inv, buf, sizeof buf, &len) == NP_HUB_OK && g_fault_writes == 1u && !g_fault_io_unlocked && g_log_depth == 0,
          "build: the faults the record is about to carry are kept first, under the logger lock");
    walk(buf, len, &w);
    static const uint8_t ALL[] = { 1u, 4u, 10u, 15u, 16u, 17u };
    check(w.ok && w.sections == 6u && memcmp(w.table, ALL, sizeof ALL) == 0 && w.rows[1] == 4u && seq_of(buf, len) == 2u,
          "build: with every source known, every table, in order, and the changed content takes the next number");
    check(text_is(buf, &w, 16u, 2u, "PBM_BASE_E1") && text_is(buf, &w, 16u, 3u, "MAIN_PROC") && int_is(buf, &w, 16u, 1u, 0u),
          "build: a fault is its module type and code, by name");
    np_fault_state_note(NP_MOD_PBM_BASE, 0xE1u);
    check(np_shdr_seq_build_persisted(&SEQ_A, &inv, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 2u,
          "build: the same fault again changes nothing, so the fleet learns nothing");
    np_fault_state_note(NP_MOD_TDCS, 0xD1u);
    check(np_shdr_seq_build_persisted(&SEQ_A, &inv, buf, sizeof buf, &len) == NP_HUB_OK && seq_of(buf, len) == 3u,
          "build: a new kind of fault advances record_seq");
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

    test_the_devices_row_carries_identity_and_record_seq();
    test_no_identity_or_sequence_state_builds_nothing();
    test_a_value_the_record_cannot_carry_refuses_it_whole();
    test_a_buffer_the_record_does_not_fit_is_left_zeroed();
    test_record_seq_advances_only_when_the_content_changes();

    test_the_sequence_survives_a_reboot_and_a_factory_reset_starts_it_again();
    test_a_record_whose_state_was_not_committed_is_never_handed_over();
    test_an_unreadable_state_builds_nothing();

    test_module_ref_is_the_keyed_hash_of_the_uid_and_never_the_uid();
    test_the_key_is_drawn_once_kept_and_replaced_only_by_a_reset();
    test_a_key_that_cannot_be_read_is_never_replaced();
    test_a_failed_or_degenerate_draw_keeps_nothing();

    test_a_slots_verdict_is_its_last_authentication_and_survives_a_reboot();
    test_a_kind_of_fault_is_one_entry_however_often_it_happens();
    test_faults_survive_a_reboot_and_are_written_only_when_they_change();
    test_an_unreadable_fault_table_is_unknown_and_never_written_over();
    test_a_fault_stands_until_service_clears_it();
    test_a_full_fault_table_gives_up_a_cleared_entry_first_and_never_wraps();
    test_every_record_is_one_length_whatever_it_carries();
    test_the_length_is_computed_from_the_longest_record();
    test_a_table_the_record_cannot_carry_refuses_it_whole();
    test_the_storage_chips_wear_is_reported_only_when_it_was_read();
    test_the_inventory_has_a_row_for_every_socket_and_names_modules_by_reference();
    test_an_inventory_that_is_not_whole_is_not_sent();
    test_the_build_carries_every_table_the_hub_knows_and_leaves_out_the_rest();
    test_the_verdicts_are_kept_before_a_record_leaves();
    test_unknown_verdicts_send_no_rows();
    test_the_record_has_a_row_for_every_slot();

    test_a_module_no_longer_fitted_is_found_by_its_reference();
    test_a_full_table_replaces_the_entry_first_noted_longest_ago();
    test_an_unreadable_table_resolves_and_adds_nothing();
    test_a_reset_or_a_clear_leaves_no_old_reference_resolvable();

    test_the_builder_never_reads_the_consumable_counts();
    test_every_record_holds_only_the_tables_the_hub_keeps();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "OK" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}

/*
 * Host tests — np_gatt_server + np_warranty_token (OI-WA-03, GitHub #381)
 *
 * Links the real server, the real warranty-token module and the real cervical
 * fault summary.  Models the platform seams (BLE stack registration and
 * notify, TRNG, the UHDR blob store), the Config store's replicated-record API
 * (whose own behaviour np_cfg_store_tests covers against real littlefs), the
 * session count, and the two hub entry points the cervical writes call.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../include/np_gatt_server.h"
#include "../include/np_warranty_token.h"
#include "../include/np_hub_config.h"
#include "../include/np_cvns_fault_summary.h"
#include "../include/np_cfg_store.h"
#include "../include/np_session_log.h"
#include "../include/np_session_progress.h"
#include "../include/np_safety_spi.h"
#include "../include/np_session_stop.h"
#include "../include/np_upload_check.h"
#include "../include/np_transport.h"
#include "../include/np_char_window.h"
#include "np_uhdr_export.h"
#include "../include/np_profile_open.h"
#include "../include/np_prediction_store.h"
#include "np_crypto.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* ── Seam models ──────────────────────────────────────────────────────────── */

/* BLE stack */
static const np_gatt_char_t *g_reg_table;
static size_t   g_reg_count;
static int      g_registers;
static uint16_t g_ntf_id;
static uint8_t  g_ntf[NP_GATT_VALUE_MAX];
static size_t   g_ntf_len;
static int      g_notifies;

np_hub_status_t np_gatt_hal_register(const np_gatt_char_t *table, size_t count)
{
    g_reg_table = table;
    g_reg_count = count;
    g_registers++;
    return NP_HUB_OK;
}

void np_gatt_hal_notify(uint16_t id, const uint8_t *data, size_t len)
{
    g_ntf_id = id;
    memcpy(g_ntf, data, len);
    g_ntf_len = len;
    g_notifies++;
}

/* Device serial (OI-AND-WIRE-02): the same seam np_protocol.c compares against. */
static uint8_t         g_serial[NP_GATT_DEVICE_SERIAL_LEN];
static np_hub_status_t g_serial_rc;

np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len)
{
    if (g_serial_rc != NP_HUB_OK) {
        return g_serial_rc;
    }
    memcpy(buf, g_serial, len < sizeof g_serial ? len : sizeof g_serial);
    return NP_HUB_OK;
}

/* The predicted faults' file on the SHDR partition (REQ-FWHUB-150): never written, or a store that cannot be read. */
static np_hub_status_t g_pred_rc = NP_HUB_ERR_NOT_PRESENT;
np_hub_status_t np_pred_hal_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    (void)buf; (void)cap;
    *len_out = 0U;
    return g_pred_rc;
}
np_hub_status_t np_pred_hal_write(const uint8_t *buf, size_t len) { (void)buf; (void)len; return NP_HUB_OK; }

/* TRNG */
static uint8_t         g_trng_fill;     /* first byte of the next draw */
static bool            g_trng_stuck;    /* every byte the same          */
static np_hub_status_t g_trng_rc;
static int             g_trng_draws;

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    g_trng_draws++;
    for (size_t i = 0U; i < len; i++) {
        buf[i] = g_trng_stuck ? 0x00U : (uint8_t)(g_trng_fill + (i * 37U));
    }
    return g_trng_rc;
}

/* Config store: one replicated record, the warranty token.  `g_cfg_read_rc`
 * forces a read outcome; otherwise the record is OK if written, else absent. */
static uint8_t         g_cfg_rec[NP_WARRANTY_RECORD_LEN];
static bool            g_cfg_written;
static np_hub_status_t g_cfg_read_rc;
static np_hub_status_t g_cfg_write_rc;
static int             g_cfg_writes;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file,
                                             uint8_t *payload, size_t len)
{
    if (file != NP_CFG_FILE_WARRANTY_TOKEN || len != NP_WARRANTY_RECORD_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (g_cfg_read_rc != NP_HUB_OK) {
        return g_cfg_read_rc;
    }
    if (!g_cfg_written) {
        return NP_HUB_ERR_NOT_PRESENT;
    }
    memcpy(payload, g_cfg_rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file,
                                              const uint8_t *payload, size_t len)
{
    g_cfg_writes++;
    if (file != NP_CFG_FILE_WARRANTY_TOKEN || len != NP_WARRANTY_RECORD_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (g_cfg_write_rc != NP_HUB_OK) {
        return g_cfg_write_rc;
    }
    memcpy(g_cfg_rec, payload, len);
    g_cfg_written = true;
    return NP_HUB_OK;
}

static uint8_t g_hw_version = 1U;
uint8_t np_safety_spi_get_hardware_version(void) { return g_hw_version; }
static uint8_t g_tier = 0U;   /* what the safety MCU reports: NP_TIER_UNKNOWN until a valid report */
uint8_t np_safety_spi_get_tier(void) { return g_tier; }

/* The §H enrolment record on the Config partition (CHAR_WINDOW, REQ-FWHUB-99): `g_enr_readable` false is a read that
 * fails, which must report not ended. */
static np_accel_char_enrolment_t g_enr;
static bool                      g_enr_readable;
np_accel_status_t np_config_read_char_enrolment(np_accel_char_enrolment_t *enr)
{
    if (!g_enr_readable) {
        return NP_ACCEL_ERR_WRITE;
    }
    *enr = g_enr;
    return NP_ACCEL_OK;
}

static uint32_t g_session_count;
uint32_t np_log_session_count(void) { return g_session_count; }

/* Cervical fault summary: UHDR blob store (empty) and the hub entry points. */
np_hub_status_t np_cvfs_hal_load(uint8_t *buf, size_t cap, size_t *len_out)
{
    (void)buf;
    (void)cap;
    *len_out = 0U;
    return NP_HUB_OK;
}

np_hub_status_t np_cvfs_hal_save(const uint8_t *buf, size_t len)
{
    (void)buf;
    (void)len;
    return NP_HUB_OK;
}

static uint32_t        g_posted_user;
static int             g_posted_users;
static np_hub_status_t g_confirm_rc;
static int             g_confirms;

np_hub_status_t np_hub_set_active_user(uint32_t user_tag)
{
    g_posted_user = user_tag;
    g_posted_users++;
    return NP_HUB_OK;
}

np_hub_status_t np_hub_cvns_reenable_confirm(void)
{
    g_confirms++;
    return g_confirm_rc;
}

/* One central, linked and encrypted, as the stack reports it: every link the server still counts goes down first. */
static void link_one_encrypted(void)
{
    while (np_gatt_link_count() > 0U) {
        np_gatt_on_disconnect();
    }
    (void)np_gatt_on_connect();
    np_gatt_set_link_encrypted(true);
}

static void reset_world(void)
{
    g_reg_table = NULL;
    g_reg_count = 0U;
    g_registers = 0;
    g_ntf_id = 0U;
    g_ntf_len = 0U;
    g_notifies = 0;
    g_trng_fill = 0x11U;
    g_trng_stuck = false;
    g_trng_rc = NP_HUB_OK;
    g_trng_draws = 0;
    g_serial_rc = NP_HUB_OK;
    memset(g_cfg_rec, 0, sizeof(g_cfg_rec));
    g_cfg_written = false;
    g_cfg_read_rc = NP_HUB_OK;
    g_cfg_write_rc = NP_HUB_OK;
    g_cfg_writes = 0;
    g_session_count = 0U;
    g_posted_user = 0U;
    g_posted_users = 0;
    g_confirm_rc = NP_HUB_OK;
    g_confirms = 0;
    memset(&g_enr, 0, sizeof g_enr);
    g_enr_readable = false;
    link_one_encrypted();   /* the stack has reported one encrypted link (REQ-FWHUB-81); each test below that needs another says so */
    np_warranty_token_reset_cache();
    np_cvfs_init();
    np_upload_check_init();
    np_session_stop_init(NULL, NULL);
    np_session_pause_init(NULL, NULL);
    np_session_panic_init(NULL);
    np_progress_set_source(NULL);
}

/* ── Helpers ──────────────────────────────────────────────────────────────── */

/* The canonical string form of a 16-byte LSB-first UUID. */
static void uuid_string(const uint8_t u[16], char out[37])
{
    static const char HEX_DIGITS[] = "0123456789ABCDEF";
    size_t o = 0U;
    for (int i = 15; i >= 0; i--) {
        out[o++] = HEX_DIGITS[u[i] >> 4];
        out[o++] = HEX_DIGITS[u[i] & 0x0FU];
        if (i == 12 || i == 10 || i == 8 || i == 6) {
            out[o++] = '-';
        }
    }
    out[o] = '\0';
}

static bool all_zero(const uint8_t *p, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        if (p[i] != 0U) {
            return false;
        }
    }
    return true;
}

/* ── UUIDs and the table ──────────────────────────────────────────────────── */

/* @verifies REQ-UPG-01 */
static void test_device_tier_is_the_safety_mcus_verdict_and_cannot_be_written(void)
{
    uint8_t buf[8];
    size_t  len = 0U;
    reset_world();

    const struct { uint8_t mcu; uint8_t wire; const char *what; } k[] = {
        { NP_TIER_UNKNOWN, NP_GATT_DEVICE_TIER_UNKNOWN, "no valid report yet reads unknown" },
        { NP_TIER_T1,      NP_GATT_DEVICE_TIER_T1,      "T1 reads 1" },
        { NP_TIER_T2,      NP_GATT_DEVICE_TIER_T2,      "T2 reads 2" },
        { 0x7FU,           NP_GATT_DEVICE_TIER_UNKNOWN, "a value the wire does not define reads unknown, never a guessed tier" },
    };
    for (size_t i = 0U; i < sizeof k / sizeof k[0]; i++) {
        g_tier = k[i].mcu;
        len = 0U;
        check(np_gatt_on_read(NP_GATT_DEVICE_TIER_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK &&
              len == NP_GATT_DEVICE_TIER_LEN && buf[0] == k[i].wire,
              k[i].what);
    }
    g_tier = NP_TIER_UNKNOWN;

    check(np_gatt_on_write(NP_GATT_DEVICE_TIER_ID, buf, 1U) == NP_ATT_WRITE_NOT_PERMITTED,
          "device tier: nothing in the field writes it");

    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool read_only = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_DEVICE_TIER_ID) {
            read_only = (t[i].props & NP_GATT_PROP_READ) != 0U &&
                        (t[i].props & (NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY)) == 0U;
        }
    }
    check(read_only, "device tier: read-only in the table");
}

/* ── CHAR_WINDOW (REQ-FWHUB-99, OI-NVRAM-26) ──────────────────────────────── */

static np_accel_char_enrolment_t granted_enrolment(uint32_t records_emitted)
{
    np_accel_char_enrolment_t e = {0};
    e.enrolled        = true;
    e.programme_id    = NP_ACCEL_CHAR_PROGRAMME_ID;
    e.consent_epoch   = 1U;
    e.records_emitted = records_emitted;
    e.crc32           = np_accel_char_enrolment_crc(&e);
    return e;
}

/* Reads CHAR_WINDOW through the table; returns the state byte, or 0xEE when the read or its shape is wrong. */
static uint8_t read_char_window(void)
{
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    memset(buf, 0xAA, sizeof buf);
    if (np_gatt_on_read(NP_GATT_CHAR_WINDOW_ID, 0U, buf, sizeof buf, &len) != NP_ATT_OK || len != NP_GATT_CHAR_WINDOW_LEN) {
        return 0xEEU;
    }
    const uint16_t programme = (uint16_t)(buf[0] | ((uint16_t)buf[1] << 8));
    if (programme != NP_ACCEL_CHAR_PROGRAMME_ID) {
        return 0xEEU;   /* the programme is the hub's own */
    }
    return buf[2];
}

/* @verifies REQ-FWHUB-99#a */
static void test_char_window_reports_ended_only_for_a_granted_window_that_ran_out(void)
{
    reset_world();
    NP_ACCEL_CHAR_BUILD_GATE = true;

    /* The positive controls first, so every "not ended" below is the decision and not a dead path. */
    g_enr_readable = true;
    g_enr = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    check(read_char_window() == NP_GATT_CHAR_WINDOW_ENDED, "char window: a granted record whose budget is spent reads ended");
    g_enr = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET - 1U);
    NP_ACCEL_CHAR_BUILD_GATE = false;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_ENDED, "char window: a granted record reads ended once the programme is built out");
    NP_ACCEL_CHAR_BUILD_GATE = true;

    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: one record short of the budget is not ended");
    g_enr = granted_enrolment(0U);
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: a fresh enrolment is not ended");

    np_accel_char_enrolment_t e = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    e.crc32 ^= 1U;
    g_enr = e;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: a corrupt record is not ended");

    e = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    e.enrolled = false;
    e.crc32 = np_accel_char_enrolment_crc(&e);
    g_enr = e;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: a withdrawn record is not ended, however much it spent");

    e = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    e.programme_id = (uint16_t)(NP_ACCEL_CHAR_PROGRAMME_ID + 1U);
    e.crc32 = np_accel_char_enrolment_crc(&e);
    g_enr = e;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: another programme's spent record is not this programme's end");

    e = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    e.consent_epoch = 0U;
    e.crc32 = np_accel_char_enrolment_crc(&e);
    g_enr = e;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: epoch zero (never granted) is not ended");

    memset(&g_enr, 0, sizeof g_enr);
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: an all-zero record (never enrolled) is not ended");
    NP_ACCEL_CHAR_BUILD_GATE = false;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: never enrolled is not ended when the programme is built out either");
    NP_ACCEL_CHAR_BUILD_GATE = true;

    g_enr = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    g_enr_readable = false;
    check(read_char_window() == NP_GATT_CHAR_WINDOW_NOT_ENDED, "char window: a record that cannot be read is not ended");
}

/* @verifies REQ-FWHUB-99#b */
static void test_char_window_carries_the_programme_and_one_byte_and_nothing_is_written(void)
{
    reset_world();
    NP_ACCEL_CHAR_BUILD_GATE = true;
    g_enr_readable = true;
    g_enr = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);

    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    check(np_gatt_on_read(NP_GATT_CHAR_WINDOW_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK && len == 3U &&
          buf[0] == (uint8_t)(NP_ACCEL_CHAR_PROGRAMME_ID & 0xFFU) && buf[1] == (uint8_t)(NP_ACCEL_CHAR_PROGRAMME_ID >> 8) &&
          buf[2] == NP_GATT_CHAR_WINDOW_ENDED,
          "char window: three bytes, the programme id little-endian and the state");

    /* The epoch and the record count differ between these two records; the wire does not. */
    uint8_t other[NP_GATT_VALUE_MAX];
    size_t  olen = 0U;
    np_accel_char_enrolment_t e = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET + 7U);
    e.consent_epoch = 9U;
    e.crc32 = np_accel_char_enrolment_crc(&e);
    g_enr = e;
    check(np_gatt_on_read(NP_GATT_CHAR_WINDOW_ID, 0U, other, sizeof other, &olen) == NP_ATT_OK && olen == len &&
          memcmp(buf, other, len) == 0,
          "char window: no epoch, record count or anything else of the record reaches the wire");

    check(np_char_window_encode(NULL, buf, 2U, &len) == NP_HUB_ERR_INVALID_ARG &&
          np_char_window_encode(NULL, NULL, sizeof buf, &len) == NP_HUB_ERR_INVALID_ARG &&
          np_char_window_encode(NULL, buf, sizeof buf, NULL) == NP_HUB_ERR_INVALID_ARG,
          "char window: a short or missing buffer is refused");

    check(np_gatt_on_write(NP_GATT_CHAR_WINDOW_ID, buf, 3U) == NP_ATT_WRITE_NOT_PERMITTED,
          "char window: nothing in the field writes it");
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool read_only = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_CHAR_WINDOW_ID) {
            read_only = (t[i].props & NP_GATT_PROP_READ) != 0U &&
                        (t[i].props & (NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY)) == 0U;
        }
    }
    check(read_only, "char window: read-only in the table");
}

/* @verifies REQ-FWHUB-99#c */
static void test_char_window_needs_an_encrypted_link(void)
{
    reset_world();
    NP_ACCEL_CHAR_BUILD_GATE = true;
    g_enr_readable = true;
    g_enr = granted_enrolment(NP_ACCEL_CHAR_RECORD_BUDGET);
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    np_gatt_set_link_encrypted(false);
    check(np_gatt_on_read(NP_GATT_CHAR_WINDOW_ID, 0U, buf, sizeof buf, &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "char window: refused on an unencrypted link (ATT 0x0F)");
    np_gatt_set_link_encrypted(true);
    check(read_char_window() == NP_GATT_CHAR_WINDOW_ENDED, "char window: control, read on the encrypted link");
}

/* @verifies REQ-FWHUB-56 */
static void test_uuids_match_the_contract(void)
{
    /* The expected strings, written out independently of the generator (common/npps/constants.json), which the apps'
     * UUID strings are built from too: a drift in the base or an id fails here. */
    static const struct { uint16_t id; const char *s; } k[] = {
        { NP_GATT_SERVICE_ID,               "4E455550-0001-1000-8000-00805F9B34FB" },
        { NP_GATT_CONSUMABLE_STATUS_ID,     "4E455550-0007-1000-8000-00805F9B34FB" },
        { NP_GATT_WARRANTY_TOKEN_ID,        "4E455550-0010-1000-8000-00805F9B34FB" },
        { NP_GATT_CVNS_FAULT_STATUS_ID,     "4E455550-0014-1000-8000-00805F9B34FB" },
        { NP_GATT_CVNS_REENABLE_CONFIRM_ID, "4E455550-0015-1000-8000-00805F9B34FB" },
        { NP_GATT_ACTIVE_USER_ID,           "4E455550-0016-1000-8000-00805F9B34FB" },
        { NP_GATT_DEVICE_SERIAL_ID,         "4E455550-0017-1000-8000-00805F9B34FB" },
        { NP_GATT_HARDWARE_VERSION_ID,      "4E455550-001C-1000-8000-00805F9B34FB" },
        { NP_GATT_DEVICE_TIER_ID,           "4E455550-001D-1000-8000-00805F9B34FB" },
        { NP_GATT_PPX_CONFIG_ID,            "4E455550-001E-1000-8000-00805F9B34FB" },
        { NP_GATT_SESSION_HOLD_ID,          "4E455550-001F-1000-8000-00805F9B34FB" },
        { NP_GATT_PPX_SENSITIVITY_ID,       "4E455550-0020-1000-8000-00805F9B34FB" },
        { NP_GATT_CARDIAC_SENSITIVITY_ID,   "4E455550-0021-1000-8000-00805F9B34FB" },
        { NP_GATT_CHAR_WINDOW_ID,           "4E455550-0023-1000-8000-00805F9B34FB" },
        { NP_GATT_PREDICTED_FAULTS_ID,      "4E455550-0025-1000-8000-00805F9B34FB" },
        { NP_GATT_UPLOAD_CHALLENGE_ID,      "4E455550-0024-1000-8000-00805F9B34FB" },
    };
    bool ok = true;
    for (size_t i = 0U; i < sizeof(k) / sizeof(k[0]); i++) {
        uint8_t u[16];
        char    s[37];
        np_gatt_uuid128(k[i].id, u);
        uuid_string(u, s);
        if (strcmp(s, k[i].s) != 0) {
            printf("  0x%04X built %s, the apps use %s\n", k[i].id, s, k[i].s);
            ok = false;
        }
    }
    check(ok, "uuid: every published UUID is the string both apps carry");
}

/* @verifies REQ-FWHUB-56 */
static void test_table_is_what_the_hub_produces(void)
{
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    check(n == 22U, "table: twenty-two characteristics, each with a producer (PREDICTED_FAULTS, REQ-FWHUB-150, is the twenty-second)");

    bool coherent = true;
    bool pending_absent = true;
    for (size_t i = 0U; i < n; i++) {
        bool r = (t[i].props & NP_GATT_PROP_READ) != 0U;
        bool w = (t[i].props & NP_GATT_PROP_WRITE) != 0U;
        bool nt = (t[i].props & NP_GATT_PROP_NOTIFY) != 0U;
        if (r != (t[i].read != NULL) || w != (t[i].write != NULL) ||
            (r || nt) != (t[i].max_len != 0U) ||
            (w != (t[i].write_len != 0U) && !(w && (t[i].props & NP_GATT_PROP_STREAM) != 0U && t[i].write_len == 0U)) ||
            t[i].max_len > NP_GATT_VALUE_MAX || t[i].write_len > NP_GATT_VALUE_MAX) {
            coherent = false;
        }
        /* OI-ACC-07: no producer yet, so not published. */
        if (t[i].id == 0x0013U) {
            pending_absent = false;
        }
    }
    check(coherent, "table: a handler exists iff its property does; lengths in range");
    check(pending_absent, "table: 0x0013 is not published without a producer");

    reset_world();
    check(np_gatt_init() == NP_HUB_OK && g_registers == 1 &&
          g_reg_table == t && g_reg_count == n,
          "init: registers exactly the table with the stack");
}

/* ── Access control and lengths ───────────────────────────────────────────── */

/* @verifies REQ-FWHUB-56 */
static void test_access_rules(void)
{
    uint8_t buf[64];
    size_t  len = 0U;
    const uint8_t one = 0x01U;
    reset_world();

    check(np_gatt_on_read(0x0013U, 0U, buf, sizeof buf, &len) == NP_ATT_ATTRIBUTE_NOT_FOUND,
          "access: an unpublished id is not found on read");
    check(np_gatt_on_write(0x0013U, &one, 1U) == NP_ATT_ATTRIBUTE_NOT_FOUND,
          "access: an unpublished id is not found on write");
    check(np_gatt_on_write(NP_GATT_WARRANTY_TOKEN_ID, buf, 32U) == NP_ATT_WRITE_NOT_PERMITTED,
          "access: the warranty token cannot be written");
    check(np_gatt_on_write(NP_GATT_CVNS_FAULT_STATUS_ID, buf, 4U) == NP_ATT_WRITE_NOT_PERMITTED,
          "access: the fault summary cannot be written");
    check(np_gatt_on_read(NP_GATT_ACTIVE_USER_ID, 0U, buf, sizeof buf, &len) == NP_ATT_READ_NOT_PERMITTED,
          "access: the active user cannot be read back");
    check(np_gatt_on_read(NP_GATT_CVNS_REENABLE_CONFIRM_ID, 0U, buf, sizeof buf, &len) == NP_ATT_READ_NOT_PERMITTED,
          "access: the re-enable confirm cannot be read");
    check(np_gatt_notify(NP_GATT_WARRANTY_TOKEN_ID, buf, 32U) == NP_HUB_ERR_INVALID_ARG &&
          g_notifies == 0,
          "notify: refused on a characteristic without NOTIFY");
    check(np_gatt_notify(NP_GATT_CVNS_FAULT_STATUS_ID, buf, NP_CVFS_FRAME_MAX + 1U) == NP_HUB_ERR_INVALID_ARG &&
          g_notifies == 0,
          "notify: an over-length value is refused, never sent truncated");
}

/* ── Warranty token ───────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-56 */
static void test_warranty_first_read_provisions_once(void)
{
    uint8_t a[64];
    uint8_t b[64];
    size_t  la = 0U;
    size_t  lb = 0U;
    reset_world();
    g_session_count = 0x01020304U;

    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, a, sizeof a, &la) == NP_ATT_OK &&
          la == NP_WARRANTY_TOKEN_LEN,
          "warranty: the first read returns 32 bytes");
    check(g_trng_draws == 1 && g_cfg_writes == 1 && g_cfg_written,
          "warranty: the first read draws the TRNG once and persists the record");
    check(memcmp(a, g_cfg_rec, NP_WARRANTY_TOKEN_LEN) == 0,
          "warranty: what is served is what was persisted");
    check(g_cfg_rec[32] == 0x04U && g_cfg_rec[33] == 0x03U &&
          g_cfg_rec[34] == 0x02U && g_cfg_rec[35] == 0x01U &&
          all_zero(&g_cfg_rec[NP_WARRANTY_OFF_RESERVED],
                   NP_WARRANTY_RECORD_LEN - NP_WARRANTY_OFF_RESERVED),
          "warranty: record = token, session count LE, zeroed reserved (§A.2)");

    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, b, sizeof b, &lb) == NP_ATT_OK &&
          lb == la && memcmp(a, b, la) == 0 && g_trng_draws == 1 && g_cfg_writes == 1,
          "warranty: a second read serves the same token, no new draw or write");

    /* A reboot: RAM forgotten, the store kept.  A new TRNG value on offer
     * proves the token comes from the store, not a fresh draw. */
    np_warranty_token_reset_cache();
    g_trng_fill = 0x77U;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, b, sizeof b, &lb) == NP_ATT_OK &&
          memcmp(a, b, NP_WARRANTY_TOKEN_LEN) == 0 && g_trng_draws == 1,
          "warranty: after a reboot the stored token is served, not regenerated");
}

/* @verifies REQ-FWHUB-56 */
static void test_warranty_long_read(void)
{
    uint8_t whole[64];
    uint8_t part[64];
    size_t  lw = 0U;
    size_t  lp = 0U;
    reset_world();
    (void)np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, whole, sizeof whole, &lw);

    /* Default ATT MTU 23: a READ carries 22 bytes, the READ BLOB the rest. */
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, part, 22U, &lp) == NP_ATT_OK &&
          lp == 22U && memcmp(part, whole, 22U) == 0,
          "long read: the first 22 bytes at MTU 23");
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 22U, part, 22U, &lp) == NP_ATT_OK &&
          lp == 10U && memcmp(part, whole + 22, 10U) == 0,
          "long read: the blob read returns the remaining 10");
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 32U, part, 22U, &lp) == NP_ATT_OK && lp == 0U,
          "long read: offset == length is an empty tail, not an error");
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 33U, part, 22U, &lp) == NP_ATT_INVALID_OFFSET,
          "long read: offset past the value is refused");
}

/* @verifies REQ-FWHUB-56 */
static void test_warranty_never_regenerates_over_an_unreadable_token(void)
{
    uint8_t buf[64];
    size_t  len = 0U;
    const np_hub_status_t unknown[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY };

    for (size_t i = 0U; i < sizeof(unknown) / sizeof(unknown[0]); i++) {
        reset_world();
        g_cfg_read_rc = unknown[i];
        check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
                  == NP_ATT_APP_UNAVAILABLE &&
              g_trng_draws == 0 && g_cfg_writes == 0,
              i == 0U ? "warranty: a store I/O error serves nothing and writes nothing"
                      : "warranty: a refused record serves nothing and writes nothing");
    }

    /* Present and CRC-valid, but not a token this module wrote. */
    reset_world();
    memset(g_cfg_rec, 0x5AU, NP_WARRANTY_TOKEN_LEN);
    g_cfg_rec[1] = 0x5BU;
    g_cfg_rec[NP_WARRANTY_RECORD_LEN - 1U] = 0x01U;   /* reserved byte set */
    g_cfg_written = true;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
              == NP_ATT_APP_UNAVAILABLE && g_trng_draws == 0 && g_cfg_writes == 0,
          "warranty: a record with reserved bytes set is refused, not replaced");

    reset_world();
    memset(g_cfg_rec, 0x00U, sizeof g_cfg_rec);
    g_cfg_written = true;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
              == NP_ATT_APP_UNAVAILABLE && g_trng_draws == 0 && g_cfg_writes == 0,
          "warranty: a stored all-zero token is refused, not replaced");
}

/* @verifies REQ-FWHUB-56 */
static void test_warranty_provisioning_failures_leave_nothing(void)
{
    uint8_t buf[64];
    size_t  len = 0U;

    reset_world();
    g_trng_rc = NP_HUB_ERR_GENERIC;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
              == NP_ATT_APP_UNAVAILABLE && g_cfg_writes == 0,
          "warranty: a failed TRNG draw writes nothing");

    reset_world();
    g_trng_stuck = true;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
              == NP_ATT_APP_UNAVAILABLE && g_cfg_writes == 0,
          "warranty: a stuck TRNG (every byte equal) writes nothing");

    reset_world();
    g_cfg_write_rc = NP_HUB_ERR_STORE_IO;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len)
              == NP_ATT_APP_UNAVAILABLE,
          "warranty: a token that did not persist is not served");
    g_cfg_write_rc = NP_HUB_OK;
    g_trng_fill = 0x22U;
    check(np_gatt_on_read(NP_GATT_WARRANTY_TOKEN_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK &&
          g_trng_draws == 2 && memcmp(buf, g_cfg_rec, NP_WARRANTY_TOKEN_LEN) == 0,
          "warranty: the next read provisions afresh and serves the persisted token");
}

/* ── Cervical fault summary characteristics ───────────────────────────────── */

/* ── Device serial (OI-AND-WIRE-02) ───────────────────────────────────────── */

/* @verifies REQ-FWHUB-56 */
static void test_device_serial(void)
{
    uint8_t buf[64];
    size_t  len = 0U;
    reset_world();
    for (size_t i = 0U; i < sizeof g_serial; i++) {
        g_serial[i] = (uint8_t)(0x40U + i);
    }

    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK &&
          len == NP_GATT_DEVICE_SERIAL_LEN && memcmp(buf, g_serial, len) == 0,
          "serial: the read serves the bytes the protocol check compares with");

    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool enc = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_DEVICE_SERIAL_ID) {
            enc = (t[i].props & NP_GATT_PROP_ENC) != 0U &&
                  (t[i].props & (NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY)) == 0U;
        }
    }
    check(enc, "serial: read-only, and the stack must require an encrypted link");

    check(np_gatt_on_write(NP_GATT_DEVICE_SERIAL_ID, buf, 32U) == NP_ATT_WRITE_NOT_PERMITTED,
          "serial: cannot be written");

    g_serial_rc = NP_HUB_ERR_INVALID_ARG;
    memset(buf, 0xAA, sizeof buf);
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof buf, &len) == NP_ATT_APP_UNAVAILABLE,
          "serial: an unreadable serial is unavailable, never a zero serial");
    g_serial_rc = NP_HUB_OK;
}

/* @verifies SWR-HV-06#a,e */
static void test_hardware_version_is_read_from_the_safety_mcu_and_cannot_be_written(void)
{
    uint8_t buf[8];
    size_t  len = 0U;
    reset_world();

    for (uint8_t v = 1U; v <= 15U; v++) {
        g_hw_version = v;
        check(np_gatt_on_read(NP_GATT_HARDWARE_VERSION_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK &&
              len == NP_GATT_HARDWARE_VERSION_LEN && buf[0] == v,
              "hardware version: the read serves the safety MCU's value, one byte");
    }
    g_hw_version = 1U;

    check(np_gatt_on_write(NP_GATT_HARDWARE_VERSION_ID, buf, 1U) == NP_ATT_WRITE_NOT_PERMITTED,
          "hardware version: nothing in the field writes it");

    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool read_only = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_HARDWARE_VERSION_ID) {
            read_only = (t[i].props & NP_GATT_PROP_READ) != 0U &&
                        (t[i].props & (NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY)) == 0U;
        }
    }
    check(read_only, "hardware version: read-only in the table");
}

/* @verifies REQ-FWHUB-56 */
static void test_active_user_write(void)
{
    const uint8_t tag[4] = { 0x04U, 0x03U, 0x02U, 0x01U };
    const uint8_t zero[4] = { 0U, 0U, 0U, 0U };
    reset_world();

    check(np_gatt_on_write(NP_GATT_ACTIVE_USER_ID, tag, 4U) == NP_ATT_OK &&
          g_posted_users == 1 && g_posted_user == 0x01020304U,
          "active user: a 4-byte LE tag is posted to the hub");
    check(np_gatt_on_write(NP_GATT_ACTIVE_USER_ID, tag, 3U) == NP_ATT_INVALID_VALUE_LENGTH &&
          np_gatt_on_write(NP_GATT_ACTIVE_USER_ID, tag, 5U) == NP_ATT_INVALID_VALUE_LENGTH &&
          g_posted_users == 1,
          "active user: any other length is refused before the handler");
    check(np_gatt_on_write(NP_GATT_ACTIVE_USER_ID, zero, 4U) == NP_ATT_APP_REFUSED &&
          g_posted_users == 1,
          "active user: the reserved tag 0 is refused as an application error");
}

/* @verifies REQ-CVNS-09#f */
static void test_reenable_confirm_write(void)
{
    const uint8_t yes = 0x01U;
    const uint8_t two = 0x02U;
    reset_world();

    check(np_gatt_on_write(NP_GATT_CVNS_REENABLE_CONFIRM_ID, &yes, 1U) == NP_ATT_OK &&
          g_confirms == 1,
          "reenable: 0x01 is forwarded to the re-enable manager");
    g_confirm_rc = NP_HUB_ERR_NO_SESSION;
    check(np_gatt_on_write(NP_GATT_CVNS_REENABLE_CONFIRM_ID, &yes, 1U) == NP_ATT_APP_REFUSED &&
          g_confirms == 2,
          "reenable: a confirm the hub is not awaiting fails the app's write");
    check(np_gatt_on_write(NP_GATT_CVNS_REENABLE_CONFIRM_ID, &two, 1U) == NP_ATT_APP_REFUSED &&
          g_confirms == 2,
          "reenable: any value but 0x01 never reaches the manager");
}

/* A session's UHDR ID as the logger draws it (REQ-FWHUB-121): n in the first byte, never one repeated byte. */
static void fault_session_id(uint8_t n, uint8_t id[NP_CVFS_SESSION_ID_LEN])
{
    for (size_t i = 0U; i < NP_CVFS_SESSION_ID_LEN; i++) { id[i] = (uint8_t)(n + (uint8_t)(i * 11U)); }
}

/* @verifies REQ-FWHUB-56 REQ-FWHUB-122#e */
static void test_fault_status_read_and_notify_agree(void)
{
    uint8_t rd[NP_GATT_VALUE_MAX];
    uint8_t id[NP_CVFS_SESSION_ID_LEN];
    size_t  len = 0U;
    reset_world();

    np_cvfs_set_user(0x01020304U);
    fault_session_id(43U, id);
    (void)np_cvfs_record_fault(id, NP_CVNS_FAULT_IMPEDANCE, NP_CVFS_SIDE_RIGHT);
    np_cvfs_poll(2U, true, 0x01U);

    check(g_notifies == 1 && g_ntf_id == NP_GATT_CVNS_FAULT_STATUS_ID &&
          g_ntf_len == NP_CVFS_HEADER_LEN + NP_CVFS_RECORD_LEN,
          "fault status: a change is notified on 0x0014, whole");
    check(np_gatt_on_read(NP_GATT_CVNS_FAULT_STATUS_ID, 0U, rd, sizeof rd, &len) == NP_ATT_OK &&
          len == g_ntf_len && memcmp(rd, g_ntf, len) == 0,
          "fault status: a READ returns the frame last notified");
    check(rd[0] == NP_CVFS_WIRE_VERSION && rd[1] == 2U && rd[2] == 1U && rd[3] == (0x01U | NP_CVFS_FLAG_REPORT_VALID) &&
          memcmp(&rd[4], id, NP_CVFS_SESSION_ID_LEN) == 0 &&
          rd[4U + NP_CVFS_SESSION_ID_LEN] == (uint8_t)NP_CVNS_FAULT_IMPEDANCE &&
          rd[5U + NP_CVFS_SESSION_ID_LEN] == NP_CVFS_SIDE_RIGHT,
          "fault status: the frame is the one the apps parse");

    /* Four records, the most the frame carries: 84 bytes, which the server holds and sends whole (REQ-FWHUB-122 (e)). */
    for (uint8_t n = 44U; n < 47U; n++) {
        fault_session_id(n, id);
        (void)np_cvfs_record_fault(id, NP_CVNS_FAULT_HR_CHANGE, 0U);
    }
    np_cvfs_poll(2U, true, 0x01U);
    check(NP_GATT_VALUE_MAX >= NP_CVFS_FRAME_MAX && g_notifies == 2 && g_ntf_len == NP_CVFS_FRAME_MAX &&
          g_ntf_len == 84U,
          "fault status: a frame of four records, 84 bytes, is notified whole");
    check(np_gatt_on_read(NP_GATT_CVNS_FAULT_STATUS_ID, 0U, rd, sizeof rd, &len) == NP_ATT_OK &&
          len == NP_CVFS_FRAME_MAX && memcmp(rd, g_ntf, len) == 0 && rd[2] == 4U,
          "fault status: and a READ returns all 84 bytes");

    np_cvfs_poll(2U, true, 0x01U);
    check(g_notifies == 2, "fault status: an unchanged frame is not re-notified");
}


/* ── Upload check (SWR-UP-01) ─────────────────────────────────────────────── */

static void upload_frame(uint8_t out[NP_UPLOAD_CHECK_LEN])
{
    size_t len = 0U;
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHECK_ID, 0U, out, NP_UPLOAD_CHECK_LEN, &len) == NP_ATT_OK &&
          len == NP_UPLOAD_CHECK_LEN, "upload check: the read returns the 34-byte frame");
}

/* @verifies SWR-UP-01 */
static void test_upload_check_hash_and_verdict(void)
{
    static const uint8_t ABC[3] = { 'a', 'b', 'c' };
    /* SHA-256("abc"), FIPS 180-4. */
    static const uint8_t ABC_SHA[32] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
        0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad };
    uint8_t f[NP_UPLOAD_CHECK_LEN];
    reset_world();

    upload_frame(f);
    check(f[0] == NP_UPLOAD_NONE && f[1] == 0U && all_zero(&f[2], 32U),
          "upload check: before any upload the status is NONE and the hash is zero");

    np_upload_check_received(ABC, sizeof ABC);
    upload_frame(f);
    check(f[0] == NP_UPLOAD_PENDING && f[1] == 0U && memcmp(&f[2], ABC_SHA, 32U) == 0,
          "upload check: received bytes are hashed at once (SHA-256) and the verdict is PENDING");
    check(g_notifies == 0, "upload check: nothing is notified before there is a verdict");

    np_upload_check_result(NP_HUB_OK);
    upload_frame(f);
    check(f[0] == NP_UPLOAD_ACCEPTED && f[1] == 0U && memcmp(&f[2], ABC_SHA, 32U) == 0,
          "upload check: an accepted load reports ACCEPTED with the hash of what was received");
    check(g_notifies == 1 && g_ntf_id == NP_GATT_UPLOAD_CHECK_ID && g_ntf_len == NP_UPLOAD_CHECK_LEN &&
          memcmp(g_ntf, f, NP_UPLOAD_CHECK_LEN) == 0,
          "upload check: the verdict is notified, and is the frame a read returns");
}

/* @verifies SWR-UP-01 */
static void test_upload_check_refusal_and_corruption(void)
{
    static const uint8_t GOOD[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    static const uint8_t ALTERED[8] = { 1, 2, 3, 4, 5, 6, 7, 9 };
    uint8_t good_hash[NP_SHA256_SIZE];
    uint8_t f[NP_UPLOAD_CHECK_LEN];
    reset_world();

    np_sha256(GOOD, sizeof GOOD, good_hash);

    np_upload_check_received(ALTERED, sizeof ALTERED);
    np_upload_check_result(NP_HUB_ERR_BAD_SIGNATURE);
    upload_frame(f);
    check(f[0] == NP_UPLOAD_REFUSED && f[1] == 6U,
          "upload check: a refusal reports REFUSED and the code of the refusal (bad signature = 6)");
    check(memcmp(&f[2], good_hash, 32U) != 0,
          "upload check: an altered upload hashes differently from the bytes the app sent");

    np_upload_check_received(GOOD, 5U);   /* truncated */
    np_upload_check_result(NP_HUB_ERR_BAD_MAGIC);
    upload_frame(f);
    check(f[0] == NP_UPLOAD_REFUSED && memcmp(&f[2], good_hash, 32U) != 0,
          "upload check: a truncated upload hashes differently from the bytes the app sent");

    /* The hash is of the bytes as they arrived, whatever happens to them next. */
    np_upload_check_received(GOOD, sizeof GOOD);
    np_upload_check_result(NP_HUB_ERR_SESSION_ACTIVE);
    upload_frame(f);
    check(f[0] == NP_UPLOAD_REFUSED && f[1] == 13U && memcmp(&f[2], good_hash, 32U) == 0,
          "upload check: a refusal after a clean upload still carries the hash of what arrived");
}

/* @verifies SWR-UP-01 */
static void test_upload_check_without_a_hash_changes_nothing(void)
{
    static const uint8_t BYTES[4] = { 9, 9, 9, 9 };
    uint8_t before[NP_UPLOAD_CHECK_LEN];
    uint8_t after[NP_UPLOAD_CHECK_LEN];
    reset_world();

    np_upload_check_result(NP_HUB_OK);   /* a verdict with no hash to attach it to */
    upload_frame(after);
    check(after[0] == NP_UPLOAD_NONE && g_notifies == 0,
          "upload check: a verdict with no received bytes is ignored, not reported as an accept");

    np_upload_check_received(BYTES, sizeof BYTES);
    np_upload_check_result(NP_HUB_OK);
    upload_frame(before);
    np_upload_check_received(NULL, 4U);
    np_upload_check_received(BYTES, 0U);
    upload_frame(after);
    check(memcmp(before, after, NP_UPLOAD_CHECK_LEN) == 0,
          "upload check: an empty or missing buffer leaves the last report as it was");

    check(np_gatt_on_write(NP_GATT_UPLOAD_CHECK_ID, BYTES, 1U) == NP_ATT_WRITE_NOT_PERMITTED,
          "upload check: the report cannot be written by the app");
}

/* ── Session stop (SWR-SS-06) ─────────────────────────────────────────────── */

static np_session_state_t g_stop_state;
static int                g_aborts;
static np_abort_reason_t  g_abort_reason;

static np_session_state_t stop_state_fn(void) { return g_stop_state; }
static void stop_abort_fn(np_abort_reason_t reason) { g_aborts++; g_abort_reason = reason; }

/* @verifies SWR-SS-06 */
static void test_stop_write_ends_a_running_or_paused_session(void)
{
    const uint8_t stop = NP_SESSION_STOP_VALUE;
    reset_world();
    np_session_stop_init(stop_state_fn, stop_abort_fn);
    g_aborts = 0;

    g_stop_state = NP_SESSION_RUNNING;
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) == NP_ATT_OK &&
          g_aborts == 1 && g_abort_reason == NP_ABORT_USER,
          "stop: a stop request over the link aborts a running session with reason USER");

    g_stop_state = NP_SESSION_PAUSED;
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) == NP_ATT_OK && g_aborts == 2,
          "stop: a paused session can be stopped too");
}

/* @verifies SWR-SS-06 */
static void test_stop_write_is_refused_when_it_would_not_take_effect(void)
{
    const uint8_t stop = NP_SESSION_STOP_VALUE;
    const uint8_t not_stop = 0x00U;
    const uint8_t two[2] = { 0x01U, 0x01U };
    static const np_session_state_t NOT_RUNNING[] = {
        NP_SESSION_IDLE, NP_SESSION_LOADING, NP_SESSION_VERIFYING, NP_SESSION_STOPPING,
        NP_SESSION_COMPLETE, NP_SESSION_FAULT };
    reset_world();
    np_session_stop_init(stop_state_fn, stop_abort_fn);
    g_aborts = 0;

    bool all_refused = true;
    for (size_t i = 0U; i < sizeof(NOT_RUNNING) / sizeof(NOT_RUNNING[0]); i++) {
        g_stop_state = NOT_RUNNING[i];
        if (np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) != NP_ATT_APP_REFUSED) {
            all_refused = false;
        }
    }
    check(all_refused && g_aborts == 0,
          "stop: outside a running or paused session the write is refused, so the app is not told it worked");

    g_stop_state = NP_SESSION_RUNNING;
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &not_stop, 1U) == NP_ATT_APP_REFUSED && g_aborts == 0,
          "stop: only 0x01 is a stop");
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, two, 2U) == NP_ATT_INVALID_VALUE_LENGTH && g_aborts == 0,
          "stop: the write is exactly one byte");
    check(np_gatt_on_read(NP_GATT_SESSION_STOP_ID, 0U, (uint8_t[4]){0}, 4U, &(size_t){0}) == NP_ATT_READ_NOT_PERMITTED,
          "stop: the characteristic cannot be read");

    np_session_stop_init(NULL, NULL);
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) == NP_ATT_APP_REFUSED,
          "stop: with no session runner bound the write is refused, never ignored");
}

/* ── Session progress (SWR-SS-07) ─────────────────────────────────────────── */

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static np_session_cmd_t make_cmd(np_hub_mod_type_t t, uint32_t start, uint32_t dur)
{
    np_session_cmd_t c;
    memset(&c, 0, sizeof c);
    c.mod_type = t;
    c.start_ms = start;
    c.duration_ms = dur;
    return c;
}

/* @verifies SWR-SS-07 */
static void test_progress_frame_elapsed_remaining_and_active_part(void)
{
    np_session_cmd_t cmds[3];
    uint8_t f[NP_PROGRESS_LEN];
    np_progress_in_t in;
    memset(&in, 0, sizeof in);

    cmds[0] = make_cmd(NP_MOD_PBM_BASE, 0U, 300000U);
    cmds[1] = make_cmd(NP_MOD_AUDIO, 60000U, 60000U);
    cmds[2] = make_cmd(NP_MOD_EEG, 400000U, 100000U);
    in.state = NP_SESSION_RUNNING;
    in.elapsed_ms = 90000U;
    in.total_ms = 600000U;
    in.cmds = cmds;
    in.cmd_count = 3U;

    np_progress_build(&in, f);
    check(f[0] == NP_SESSION_RUNNING && rd32(&f[4]) == 90000U && rd32(&f[8]) == 510000U &&
          rd32(&f[12]) == 600000U,
          "progress: elapsed, remaining and total are the helmet's figures");
    check(f[1] == 1U && (f[2] | (f[3] << 8)) == ((1 << NP_MOD_PBM_BASE) | (1 << NP_MOD_AUDIO)),
          "progress: the active part is the highest running command, and the mask has each running modality");

    in.elapsed_ms = 130000U;   /* the audio command has ended; the PBM command is still running */
    np_progress_build(&in, f);
    check(f[1] == 0U && (f[2] | (f[3] << 8)) == (1 << NP_MOD_PBM_BASE),
          "progress: when a command ends the active part and mask follow it");

    in.elapsed_ms = 350000U;   /* between commands */
    np_progress_build(&in, f);
    check(f[1] == NP_PROGRESS_NO_PART && f[2] == 0U && f[3] == 0U,
          "progress: with nothing running there is no active part");

    in.elapsed_ms = 700000U;   /* past the end */
    np_progress_build(&in, f);
    check(rd32(&f[4]) == 600000U && rd32(&f[8]) == 0U,
          "progress: elapsed never exceeds the total and remaining stops at zero");
}

/* @verifies SWR-SS-07 */
static void test_progress_states_and_unbounded_commands(void)
{
    np_session_cmd_t cmds[1];
    uint8_t f[NP_PROGRESS_LEN];
    np_progress_in_t in;
    memset(&in, 0, sizeof in);

    cmds[0] = make_cmd(NP_MOD_EEG, 0U, 0U);   /* duration 0: until the session ends */
    in.state = NP_SESSION_PAUSED;
    in.elapsed_ms = 1000U;
    in.total_ms = 5000U;
    in.cmds = cmds;
    in.cmd_count = 1U;
    np_progress_build(&in, f);
    check(f[0] == NP_SESSION_PAUSED && rd32(&f[4]) == 1000U && f[1] == 0U,
          "progress: a paused session reports the elapsed time it was given, unchanged, and its part");

    in.state = NP_SESSION_COMPLETE;
    np_progress_build(&in, f);
    check(f[0] == NP_SESSION_COMPLETE && f[1] == NP_PROGRESS_NO_PART && f[2] == 0U,
          "progress: a finished session has no active part");

    in.state = NP_SESSION_IDLE;
    in.total_ms = 0U;
    in.elapsed_ms = 0U;
    in.cmds = NULL;
    in.cmd_count = 0U;
    np_progress_build(&in, f);
    check(f[0] == NP_SESSION_IDLE && rd32(&f[4]) == 0U && rd32(&f[8]) == 0U && rd32(&f[12]) == 0U &&
          f[1] == NP_PROGRESS_NO_PART, "progress: an idle hub reports zeros and no part");
}


/* @verifies SWR-SS-07 */
static void test_progress_frame_reports_the_ramp(void)
{
    uint8_t f[NP_PROGRESS_LEN];
    np_progress_in_t in;
    memset(&in, 0, sizeof in);
    in.state = NP_SESSION_PAUSED;
    in.total_ms = 5000U;
    np_progress_build(&in, f);
    check(f[16] == NP_RAMP_HELD, "progress: paused with nothing ramping is HELD");

    in.ramp.phase = NP_RAMP_DOWN; in.ramp.pct = 33U; in.ramp.remaining_ms = 20000U;
    np_progress_build(&in, f);
    check(f[16] == NP_RAMP_DOWN && f[17] == 33U && rd32(&f[18]) == 20000U, "progress: a ramp-down reports its phase, percent and time left");

    in.state = NP_SESSION_RUNNING;
    in.ramp.phase = NP_RAMP_PRECHECK; in.ramp.pct = 0U; in.ramp.remaining_ms = NP_RAMP_UNKNOWN_MS;
    np_progress_build(&in, f);
    check(f[16] == NP_RAMP_PRECHECK && rd32(&f[18]) == NP_RAMP_UNKNOWN_MS, "progress: the cervical VNS checks report an unknown time");

    in.ramp.phase = NP_RAMP_NONE;
    np_progress_build(&in, f);
    check(f[16] == NP_RAMP_NONE && f[17] == 0U, "progress: a running session with no ramp reports none");
}

static void fake_progress_source(uint8_t out[NP_PROGRESS_LEN])
{
    memset(out, 0, NP_PROGRESS_LEN);
    out[0] = NP_SESSION_RUNNING;
    out[1] = 2U;
    out[4] = 0x10U;
}

/* @verifies SWR-SS-07 */
static void test_progress_is_read_and_notified_through_the_table(void)
{
    uint8_t buf[NP_PROGRESS_LEN];
    size_t  len = 0U;
    reset_world();

    check(np_gatt_on_read(NP_GATT_SESSION_PROGRESS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_APP_UNAVAILABLE,
          "progress: with no runner bound the read is unavailable, not a made-up zero");

    np_progress_set_source(fake_progress_source);
    check(np_gatt_on_read(NP_GATT_SESSION_PROGRESS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK &&
          len == NP_PROGRESS_LEN && buf[0] == NP_SESSION_RUNNING && buf[1] == 2U && buf[4] == 0x10U,
          "progress: the read returns the runner's frame");
    np_progress_notify();
    check(g_notifies == 1 && g_ntf_id == NP_GATT_SESSION_PROGRESS_ID && g_ntf_len == NP_PROGRESS_LEN &&
          memcmp(g_ntf, buf, NP_PROGRESS_LEN) == 0,
          "progress: the notification is the same frame");
    uint8_t w = 1U;
    check(np_gatt_on_write(NP_GATT_SESSION_PROGRESS_ID, &w, 1U) == NP_ATT_WRITE_NOT_PERMITTED,
          "progress: the app cannot write it");
}

/* ── Session pause and resume (SWR-SS-05) ─────────────────────────────────── */

static int              g_pause_calls;
static int              g_resume_calls;
static np_hub_status_t  g_pause_rc;
static np_hub_status_t  g_resume_rc;
static int              g_panic_calls;
static np_hub_status_t  g_panic_rc;

static np_hub_status_t pause_fn(void)  { g_pause_calls++;  return g_pause_rc; }
static np_hub_status_t resume_fn(void) { g_resume_calls++; return g_resume_rc; }
static np_hub_status_t panic_fn(void)  { g_panic_calls++;  return g_panic_rc; }

/* @verifies SWR-SS-05 */
static void test_pause_write_forwards_pause_and_resume_to_the_runner(void)
{
    const uint8_t pause = NP_SESSION_PAUSE_VALUE;
    const uint8_t resume = NP_SESSION_RESUME_VALUE;
    reset_world();
    g_pause_calls = g_resume_calls = 0;
    g_pause_rc = g_resume_rc = NP_HUB_OK;
    np_session_pause_init(pause_fn, resume_fn);

    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_OK &&
          g_pause_calls == 1 && g_resume_calls == 0,
          "pause: 0x01 asks the runner to pause");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_OK &&
          g_pause_calls == 1 && g_resume_calls == 1,
          "pause: 0x02 asks the runner to resume");
}

/* @verifies SWR-SS-05 */
static void test_pause_write_is_refused_when_the_runner_refuses_or_the_value_is_wrong(void)
{
    const uint8_t pause = NP_SESSION_PAUSE_VALUE;
    const uint8_t resume = NP_SESSION_RESUME_VALUE;
    const uint8_t other = 0x04U;
    reset_world();
    g_pause_calls = g_resume_calls = 0;
    g_pause_rc = g_resume_rc = NP_HUB_ERR_NO_SESSION;   /* the runner is not in the state the request needs */
    np_session_pause_init(pause_fn, resume_fn);

    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_APP_REFUSED,
          "pause: a pause the runner refuses is refused to the app, so it is not told it worked");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_APP_REFUSED,
          "pause: so is a resume");
    g_pause_calls = g_resume_calls = 0;
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &other, 1U) == NP_ATT_APP_REFUSED &&
          g_pause_calls == 0 && g_resume_calls == 0,
          "pause: any value but 0x01, 0x02 and 0x03 is refused without reaching the runner");

    np_session_pause_init(NULL, NULL);
    np_session_panic_init(NULL);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_APP_REFUSED,
          "pause: with no runner bound the write is refused, never ignored");
    check(np_gatt_on_read(NP_GATT_SESSION_PAUSE_ID, 0U, (uint8_t[4]){0}, 4U, &(size_t){0}) == NP_ATT_READ_NOT_PERMITTED,
          "pause: the characteristic cannot be read");
}

/* @verifies SWR-SS-05 */
static void test_pause_refused_while_ramping_says_so(void)
{
    const uint8_t pause = NP_SESSION_PAUSE_VALUE;
    const uint8_t resume = NP_SESSION_RESUME_VALUE;
    reset_world();
    g_pause_calls = g_resume_calls = 0;
    g_pause_rc = g_resume_rc = NP_HUB_ERR_RAMPING;
    np_session_pause_init(pause_fn, resume_fn);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_APP_RAMPING,
          "pause: refused because the protocol is ramping up is a distinct error (0x82), so the app can say why");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_APP_RAMPING,
          "pause: so is a resume while one is already ramping up");
}

/* @verifies SWR-SS-09 */
static void test_panic_write_reaches_the_runner_and_is_never_a_pause(void)
{
    const uint8_t panic = NP_SESSION_PANIC_VALUE;
    reset_world();
    g_pause_calls = g_resume_calls = g_panic_calls = 0;
    g_pause_rc = g_resume_rc = NP_HUB_ERR_RAMPING;      /* a pause or a resume is refused in this state: the panic is not */
    g_panic_rc = NP_HUB_OK;
    np_session_pause_init(pause_fn, resume_fn);
    np_session_panic_init(panic_fn);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) == NP_ATT_OK &&
          g_panic_calls == 1 && g_pause_calls == 0 && g_resume_calls == 0,
          "panic: 0x03 reaches the runner's panic and neither of the other two");
    g_panic_rc = NP_HUB_ERR_NO_SESSION;
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) == NP_ATT_APP_REFUSED,
          "panic: with no session the app is told it did not take effect");
    np_session_panic_init(NULL);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) == NP_ATT_APP_REFUSED,
          "panic: with no runner bound the write is refused, never ignored");
}

/* ── The detector's clinician switches (REQ-FWHUB-71) ──────────────────────── */

/* @verifies REQ-FWHUB-71 */
static void test_ppx_config_is_an_encrypted_two_byte_read_and_one_byte_write(void)
{
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool found = false, shape = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_PPX_CONFIG_ID) {
            found = true;
            shape = (t[i].props & NP_GATT_PROP_ENC) != 0U && (t[i].props & NP_GATT_PROP_READ) != 0U &&
                    (t[i].props & NP_GATT_PROP_WRITE) != 0U && (t[i].props & NP_GATT_PROP_NOTIFY) == 0U &&
                    t[i].max_len == 2U && t[i].write_len == 1U;
        }
    }
    check(found && shape, "ppx config: published, encrypted-link only, read two bytes, write one");
}

/* ── The protocol upload (0x0008): the transport's byte stream, written by the apps (OI-SIMFW-49, REQ-FWHUB-80) ── */

static uint8_t g_blob[NP_HUB_PROTO_BLOB_MAX];
static uint8_t g_stream[NP_TRANSPORT_LEN_PREFIX + NP_HUB_PROTO_BLOB_MAX];
static uint8_t g_got[NP_HUB_PROTO_BLOB_MAX];

static void make_blob(size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        g_blob[i] = (uint8_t)((i * 7U + 3U) & 0xFFU);
    }
}

/* The stream the apps write: a 4-byte little-endian length, then the blob.  Returns its length. */
static size_t make_stream(size_t blob_len)
{
    g_stream[0] = (uint8_t)(blob_len & 0xFFU);
    g_stream[1] = (uint8_t)((blob_len >> 8) & 0xFFU);
    g_stream[2] = (uint8_t)((blob_len >> 16) & 0xFFU);
    g_stream[3] = (uint8_t)((blob_len >> 24) & 0xFFU);
    memcpy(g_stream + NP_TRANSPORT_LEN_PREFIX, g_blob, blob_len);
    return NP_TRANSPORT_LEN_PREFIX + blob_len;
}

/* Write `n` bytes of g_stream from `from` in writes of `chunk` bytes; the first status that is not OK, else OK. */
static np_att_status_t write_stream(size_t from, size_t n, size_t chunk)
{
    for (size_t off = 0U; off < n; off += chunk) {
        size_t take = (n - off < chunk) ? (n - off) : chunk;
        np_att_status_t st = np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, g_stream + from + off, take);
        if (st != NP_ATT_OK) {
            return st;
        }
    }
    return NP_ATT_OK;
}

/* @verifies REQ-FWHUB-80#a */
static void test_protocol_upload_is_an_encrypted_write_only_stream(void)
{
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    bool shape = false;
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_PROTOCOL_UPLOAD_ID) {
            shape = t[i].props == (NP_GATT_PROP_WRITE | NP_GATT_PROP_STREAM | NP_GATT_PROP_ENC) &&
                    t[i].write_len == 0U && t[i].max_len == 0U && t[i].read == NULL && t[i].write != NULL;
        }
    }
    check(shape, "upload: 0x0008 is published as an encrypted, write-only stream with a handler");
    uint8_t buf[4];
    size_t len = 0U;
    check(np_gatt_on_read(NP_GATT_PROTOCOL_UPLOAD_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_READ_NOT_PERMITTED,
          "upload: it cannot be read");
}

/* @verifies REQ-FWHUB-80#a */
static void test_upload_reassembles_at_every_write_size(void)
{
    static const size_t SIZES[] = { 1U, 100U, 508U, 509U, NP_HUB_PROTO_BLOB_MAX };
    static const size_t CHUNKS[] = { 1U, 20U, 182U, 185U, 244U, 512U };   /* 20: the default ATT_MTU of 23; 182, 185, 244: MTUs of 185, 188, 247 less 3; 512: the ceiling */
    bool all_ok = true;
    bool all_equal = true;
    np_transport_init();
    for (size_t si = 0U; si < sizeof(SIZES) / sizeof(SIZES[0]); si++) {
        make_blob(SIZES[si]);
        const size_t total = make_stream(SIZES[si]);
        for (size_t ci = 0U; ci < sizeof(CHUNKS) / sizeof(CHUNKS[0]); ci++) {
            if (write_stream(0U, total, CHUNKS[ci]) != NP_ATT_OK) {
                all_ok = false;
            }
            size_t got = 0U;
            np_hub_status_t rc = np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL);
            if (rc != NP_HUB_OK || got != SIZES[si] || memcmp(g_got, g_blob, SIZES[si]) != 0) {
                all_equal = false;
            }
        }
    }
    check(all_ok, "upload: every write of a length-prefixed blob is accepted, at every write size");
    check(all_equal, "upload: the transport hands the consumer exactly the blob, whatever the write size");
}

/* @verifies REQ-FWHUB-80#a */
static void test_upload_write_lengths(void)
{
    uint8_t one = 0x01U;
    np_transport_init();
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, &one, 0U) == NP_ATT_INVALID_VALUE_LENGTH, "upload: an empty write is refused");
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, g_stream, NP_GATT_STREAM_WRITE_MAX + 1U) == NP_ATT_INVALID_VALUE_LENGTH,
          "upload: a write over 512 bytes is refused before the transport sees it");
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, NULL, 1U) == NP_ATT_INVALID_VALUE_LENGTH, "upload: no data is refused");
    /* 508 bytes of blob make a stream of exactly 512 bytes: one write of the largest size. */
    make_blob(508U);
    const size_t total = make_stream(508U);
    check(total == NP_GATT_STREAM_WRITE_MAX && np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, g_stream, total) == NP_ATT_OK,
          "upload: a write of exactly 512 bytes is accepted");
    size_t got = 0U;
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 508U, "upload: and it was the whole blob");
}

/* @verifies REQ-FWHUB-80#b */
static void test_upload_refusals_say_which(void)
{
    np_transport_init();
    /* A length of 0 and a length above the blob maximum are malformed: refused, and reassembly restarts. */
    const uint8_t zero[4] = { 0U, 0U, 0U, 0U };
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, zero, sizeof(zero)) == NP_ATT_APP_REFUSED,
          "upload: a length of 0 is refused");
    const uint8_t huge[4] = { 0xFFU, 0xFFU, 0xFFU, 0xFFU };
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, huge, sizeof(huge)) == NP_ATT_APP_REFUSED,
          "upload: a length above NP_HUB_PROTO_BLOB_MAX is refused");
    make_blob(300U);
    size_t total = make_stream(300U);
    check(write_stream(0U, total, 512U) == NP_ATT_OK, "upload: a good blob right after a malformed prefix is taken: reassembly restarted");
    size_t got = 0U;
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 300U &&
          memcmp(g_got, g_blob, 300U) == 0, "upload: and it is the good blob, not a mix");

    /* A second blob while the first has not been taken: BUSY, the bytes dropped; after the first is taken the stream is accepted. */
    check(write_stream(0U, total, 512U) == NP_ATT_OK, "upload: the first blob completes into the mailbox");
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, g_stream, 10U) == NP_ATT_APP_BUSY,
          "upload: a write while the last blob waits to be taken says BUSY, not refused");
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 300U, "upload: the waiting blob is taken");
    check(write_stream(0U, total, 512U) == NP_ATT_OK, "upload: and the stream is accepted again from its start");
    (void)np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL);
}

/* @verifies REQ-FWHUB-80#c */
static void test_disconnect_drops_a_partial_blob_and_keeps_a_complete_one(void)
{
    np_transport_init();
    make_blob(1000U);
    (void)make_stream(1000U);
    /* A link that dropped half way through: the first 512 bytes arrived. */
    check(write_stream(0U, 512U, 512U) == NP_ATT_OK, "disconnect: the first write of a blob is accepted");
    np_gatt_on_disconnect();
    link_one_encrypted();   /* a disconnect clears the link state; the next link is encrypted again */
    /* The next link writes a whole blob; had the half remained, its first bytes would have been read as the rest of it. */
    make_blob(200U);
    const size_t total2 = make_stream(200U);
    check(write_stream(0U, total2, 512U) == NP_ATT_OK, "disconnect: the next link's blob is accepted from its start");
    size_t got = 0U;
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 200U &&
          memcmp(g_got, g_blob, 200U) == 0, "disconnect: the consumer gets the next blob, whole, and nothing of the half");

    /* A blob that completed and was not yet taken survives the link going down. */
    check(write_stream(0U, total2, 512U) == NP_ATT_OK, "disconnect: a blob completes");
    np_gatt_on_disconnect();
    link_one_encrypted();   /* a disconnect clears the link state; the next link is encrypted again */
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 200U,
          "disconnect: a completed blob that was not yet taken is kept");
}

/* ── The link: every characteristic that carries data requires an encrypted link (CLAUDE.md §23, REQ-FWHUB-81) ── */

/* @verifies REQ-FWHUB-81#b */
static void test_the_link_starts_unencrypted_and_a_disconnect_returns_it_there(void)
{
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t len = 0U;
    /* No test has run reset_world yet, so nothing has told the server the link is encrypted. */
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: before the stack reports an encrypted link, an encrypted characteristic refuses a read");
    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_read(NP_GATT_DEVICE_TIER_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: an encrypted report with no link up is not honoured (REQ-FWHUB-81 (d))");
    check(np_gatt_on_connect(), "link: the first link is accepted");
    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_read(NP_GATT_DEVICE_TIER_ID, 0U, buf, sizeof(buf), &len) != NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: once the stack reports it, the read is not refused for encryption");
    np_gatt_on_disconnect();
    check(np_gatt_on_read(NP_GATT_DEVICE_TIER_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: a disconnect clears it, so the next link is unencrypted until the stack says otherwise");
    np_gatt_set_link_encrypted(false);
    np_gatt_set_link_encrypted(true);
}

/* @verifies REQ-FWHUB-81#d */
static void test_a_second_link_never_inherits_the_first_ones_encryption(void)
{
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t len = 0U;
    static const uint8_t ONE_BYTE[1] = { 0x00U };

    reset_world();   /* one link, encrypted */
    check(np_gatt_link_count() == 1U, "two links: reset_world leaves one link up");
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_OK,
          "two links: the one encrypted link reads an encrypted characteristic");

    /* A second central connects while the first is up: refused, and the flag no longer says whose link it describes. */
    check(!np_gatt_on_connect(), "two links: a second link is refused");
    check(np_gatt_link_count() == 2U, "two links: both are counted until the stack reports one down");
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "two links: no encrypted read is served to either");
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, ONE_BYTE, sizeof(ONE_BYTE)) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "two links: no encrypted write is taken from either");
    g_notifies = 0;
    (void)np_gatt_notify(NP_GATT_CVNS_FAULT_STATUS_ID, buf, 4U);
    check(g_notifies == 0, "two links: no encrypted notification is sent");

    /* The stack reporting encryption now (for either link) is not honoured while two are up. */
    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "two links: an encryption report is not honoured while two links are up");

    /* One goes down.  Which one is not known, so the remaining link stays unencrypted until the stack says otherwise. */
    np_gatt_on_disconnect();
    check(np_gatt_link_count() == 1U, "two links: one down leaves one");
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "two links: the remaining link is not encrypted by inheritance");
    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_read(NP_GATT_DEVICE_SERIAL_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_OK,
          "two links: once the stack reports the one remaining link encrypted, it reads again");

    /* The stop and panic writes are never refused for encryption, whatever the link count (REQ-FWHUB-81 (c)). */
    (void)np_gatt_on_connect();
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, ONE_BYTE, sizeof(ONE_BYTE)) != NP_ATT_INSUFFICIENT_ENCRYPTION,
          "two links: a stop is not refused for encryption");
    np_gatt_on_disconnect();
    np_gatt_on_disconnect();
    np_gatt_on_disconnect();   /* a down with none up does not wrap the count */
    check(np_gatt_link_count() == 0U, "two links: the count never goes below zero");
}

/* @verifies REQ-FWHUB-81#a */
static void test_every_characteristic_that_carries_data_refuses_an_unencrypted_link(void)
{
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    static uint8_t data[NP_GATT_STREAM_WRITE_MAX];
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t len = 0U;

    /* The two rows that are not encrypted are named, so a row added later has to be decided: it is encrypted unless it is added here. */
    bool exactly_the_exceptions = true;
    bool read_refused = true;
    bool write_refused = true;
    bool read_not_refused_for_encryption = true;
    bool write_not_refused_for_encryption = true;
    bool notify_dropped = true;
    int rows_checked = 0;

    reset_world();
    for (size_t i = 0U; i < n; i++) {
        const bool exempt = t[i].id == NP_GATT_SESSION_STOP_ID || t[i].id == NP_GATT_SESSION_PAUSE_ID;
        if (((t[i].props & NP_GATT_PROP_ENC) != 0U) == exempt) {
            exactly_the_exceptions = false;
        }
        if (exempt) {
            continue;
        }
        rows_checked++;
        const size_t wlen = ((t[i].props & NP_GATT_PROP_STREAM) != 0U) ? 1U : t[i].write_len;

        np_gatt_set_link_encrypted(false);
        const int confirms = g_confirms;
        const int users = g_posted_users;
        if ((t[i].props & NP_GATT_PROP_READ) != 0U &&
            np_gatt_on_read(t[i].id, 0U, buf, sizeof(buf), &len) != NP_ATT_INSUFFICIENT_ENCRYPTION) {
            read_refused = false;
        }
        if ((t[i].props & NP_GATT_PROP_WRITE) != 0U &&
            np_gatt_on_write(t[i].id, data, wlen) != NP_ATT_INSUFFICIENT_ENCRYPTION) {
            write_refused = false;
        }
        if ((t[i].props & NP_GATT_PROP_NOTIFY) != 0U) {
            const int before = g_notifies;
            if (np_gatt_notify(t[i].id, data, 1U) != NP_HUB_OK || g_notifies != before) {
                notify_dropped = false;
            }
        }
        /* An unencrypted write reached no handler. */
        if (g_confirms != confirms || g_posted_users != users) {
            write_refused = false;
        }

        np_gatt_set_link_encrypted(true);
        if ((t[i].props & NP_GATT_PROP_READ) != 0U &&
            np_gatt_on_read(t[i].id, 0U, buf, sizeof(buf), &len) == NP_ATT_INSUFFICIENT_ENCRYPTION) {
            read_not_refused_for_encryption = false;
        }
        if ((t[i].props & NP_GATT_PROP_WRITE) != 0U &&
            np_gatt_on_write(t[i].id, data, wlen) == NP_ATT_INSUFFICIENT_ENCRYPTION) {
            write_not_refused_for_encryption = false;
        }
        if ((t[i].props & NP_GATT_PROP_NOTIFY) != 0U) {
            const int before = g_notifies;
            if (np_gatt_notify(t[i].id, data, 1U) != NP_HUB_OK || g_notifies != before + 1) {
                notify_dropped = false;
            }
        }
    }
    np_transport_init();   /* the stream write above left a byte in the reassembly */
    check(rows_checked == (int)n - 2, "link: every row but the two named is checked");
    check(exactly_the_exceptions, "link: every row requires an encrypted link except the stop and the pause/panic writes, and those two only");
    check(read_refused, "link: an unencrypted read of every encrypted row is refused (ATT 0x0F)");
    check(write_refused, "link: an unencrypted write to every encrypted row is refused (ATT 0x0F) and reaches no handler");
    check(notify_dropped, "link: a notification of an encrypted row is not sent on an unencrypted link and is sent on an encrypted one");
    check(read_not_refused_for_encryption && write_not_refused_for_encryption,
          "link: on an encrypted link no row is refused for encryption");
    (void)len;
}

/* @verifies REQ-FWHUB-81#a */
static void test_encrypted_reads_work_and_the_protocol_upload_takes_a_stream(void)
{
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t len = 0U;
    reset_world();
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHECK_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_OK && len == NP_UPLOAD_CHECK_LEN,
          "link: an encrypted link reads the upload check");
    check(np_gatt_on_read(NP_GATT_DEVICE_TIER_ID, 0U, buf, sizeof(buf), &len) == NP_ATT_OK && len == NP_GATT_DEVICE_TIER_LEN,
          "link: and the device tier");
    np_transport_init();
    make_blob(100U);
    const size_t total = make_stream(100U);
    np_gatt_set_link_encrypted(false);
    check(write_stream(0U, total, 512U) == NP_ATT_INSUFFICIENT_ENCRYPTION, "link: an unencrypted upload is refused");
    size_t got = 0U;
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_ERR_TIMEOUT, "link: and nothing reached the transport");
    np_gatt_set_link_encrypted(true);
    check(write_stream(0U, total, 512U) == NP_ATT_OK, "link: the same upload on an encrypted link is accepted");
    check(np_hal_proto_queue_receive(g_got, sizeof(g_got), &got, 0U, NULL, NULL) == NP_HUB_OK && got == 100U &&
          memcmp(g_got, g_blob, 100U) == 0, "link: and it arrives whole");
}

/* @verifies REQ-FWHUB-81#c */
static void test_the_stop_and_panic_writes_do_not_wait_on_a_key(void)
{
    const uint8_t stop = 0x01U;
    reset_world();
    np_gatt_set_link_encrypted(false);
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) != NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: a stop is not refused for want of encryption");
    const uint8_t panic = 0x03U;
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) != NP_ATT_INSUFFICIENT_ENCRYPTION,
          "link: a panic is not refused for want of encryption");
    np_gatt_set_link_encrypted(true);
}

/* @verifies REQ-FWHUB-81#e */
static void test_a_pause_or_resume_needs_an_encrypted_link_whatever_holds_the_session(void)
{
    const uint8_t pause  = NP_SESSION_PAUSE_VALUE;
    const uint8_t resume = NP_SESSION_RESUME_VALUE;
    const uint8_t panic  = NP_SESSION_PANIC_VALUE;
    reset_world();
    g_pause_calls = g_resume_calls = g_panic_calls = 0;
    g_pause_rc = g_resume_rc = g_panic_rc = NP_HUB_OK;
    np_session_pause_init(pause_fn, resume_fn);
    np_session_panic_init(panic_fn);

    /* The hold cause is not an input to the refusal: the GATT layer is never told it, so the answer to a stranger is the same
     * after a person's pause, a panic or a detector halt (CLAUDE.md §5.1 rule 2).  The runner's own state is stubbed here. */
    np_gatt_set_link_encrypted(false);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_INSUFFICIENT_ENCRYPTION && g_resume_calls == 0,
          "resume: on a link that is not encrypted a resume is refused (ATT 0x0F) and reaches no handler");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_INSUFFICIENT_ENCRYPTION && g_pause_calls == 0,
          "resume: so is a pause, its pair (ATT 0x0F, no handler reached; the principal, 2026-11-23)");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) == NP_ATT_OK && g_panic_calls == 1,
          "resume: a panic on the same link is still taken (REQ-FWHUB-81 (c))");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_INSUFFICIENT_ENCRYPTION && g_resume_calls == 0,
          "resume: a resume after that panic is still refused on the unencrypted link");

    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_OK && g_resume_calls == 1 &&
          np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_OK && g_pause_calls == 1,
          "resume: on an encrypted link the same resume and pause reach the runner");
    np_gatt_on_disconnect();
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_INSUFFICIENT_ENCRYPTION && g_resume_calls == 1,
          "resume: after a disconnect the next link must be encrypted again before a resume is taken");
    np_gatt_set_link_encrypted(true);
}

/* @verifies REQ-FWHUB-81#f */
static void test_an_unencrypted_stop_pause_or_panic_says_nothing_of_the_session(void)
{
    const uint8_t stop = NP_SESSION_STOP_VALUE, pause = NP_SESSION_PAUSE_VALUE, panic = NP_SESSION_PANIC_VALUE;
    const uint8_t resume = NP_SESSION_RESUME_VALUE, junk = 0x04U, two[2] = { 0x01U, 0x01U };
    reset_world();
    np_session_stop_init(stop_state_fn, stop_abort_fn);
    np_session_pause_init(pause_fn, resume_fn);
    np_session_panic_init(panic_fn);
    g_aborts = g_pause_calls = g_resume_calls = g_panic_calls = 0;
    np_gatt_set_link_encrypted(false);

    /* Stop: a session running and none running get the same answer; only the running one is stopped. */
    g_stop_state = NP_SESSION_IDLE;
    const np_att_status_t idle = np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U);
    g_stop_state = NP_SESSION_RUNNING;
    const np_att_status_t running = np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U);
    check(idle == NP_ATT_OK && running == NP_ATT_OK && g_aborts == 1,
          "uniform: unencrypted, a stop answers OK with or without a session, and still stops the running one");

    /* Panic: whatever the runner says (no session, ramping, done), the answer is OK and the runner was asked.  A pause is
     * refused for want of encryption (REQ-FWHUB-81 (e)), the same whatever the runner would have said. */
    static const np_hub_status_t RC[] = { NP_HUB_OK, NP_HUB_ERR_NO_SESSION, NP_HUB_ERR_RAMPING };
    bool all_ok = true, pause_same = true;
    for (size_t i = 0U; i < sizeof(RC) / sizeof(RC[0]); i++) {
        g_pause_rc = g_panic_rc = RC[i];
        if (np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) != NP_ATT_OK) { all_ok = false; }
        if (np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) != NP_ATT_INSUFFICIENT_ENCRYPTION) { pause_same = false; }
    }
    check(all_ok && g_panic_calls == 3,
          "uniform: unencrypted, a panic answers OK whether the runner took it, had no session or was ramping");
    check(pause_same && g_pause_calls == 0,
          "uniform: unencrypted, a pause is refused (0x0F) the same whatever the runner would have said, and reaches it never");

    np_session_stop_init(NULL, NULL);
    np_session_pause_init(NULL, NULL);
    np_session_panic_init(NULL);
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) == NP_ATT_OK &&
          np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &panic, 1U) == NP_ATT_OK,
          "uniform: so does a hub with no runner bound");
    np_session_stop_init(stop_state_fn, stop_abort_fn);
    np_session_pause_init(pause_fn, resume_fn);
    np_session_panic_init(panic_fn);

    /* A malformed write is refused, the same in every state, and reaches nothing. */
    bool malformed_same = true;
    const int calls = g_pause_calls + g_panic_calls + g_resume_calls, aborts = g_aborts;
    static const np_session_state_t ST[] = { NP_SESSION_IDLE, NP_SESSION_RUNNING };
    for (size_t i = 0U; i < 2U; i++) {
        g_stop_state = ST[i];
        if (np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &junk, 1U) != NP_ATT_APP_REFUSED ||
            np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &junk, 1U) != NP_ATT_APP_REFUSED ||
            np_gatt_on_write(NP_GATT_SESSION_STOP_ID, two, 2U) != NP_ATT_INVALID_VALUE_LENGTH) {
            malformed_same = false;
        }
    }
    check(malformed_same && g_pause_calls + g_panic_calls + g_resume_calls == calls && g_aborts == aborts,
          "uniform: a malformed stop or pause is refused the same way in every state and reaches no handler");
    check(np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &resume, 1U) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "uniform: a resume is still refused for want of encryption (REQ-FWHUB-81 (e))");

    /* Encrypted, the app gets the exact answer. */
    np_gatt_set_link_encrypted(true);
    g_stop_state = NP_SESSION_IDLE;
    g_pause_rc = NP_HUB_ERR_RAMPING;
    check(np_gatt_on_write(NP_GATT_SESSION_STOP_ID, &stop, 1U) == NP_ATT_APP_REFUSED &&
          np_gatt_on_write(NP_GATT_SESSION_PAUSE_ID, &pause, 1U) == NP_ATT_APP_RAMPING,
          "uniform: on an encrypted link a stop with no session is refused (0x80) and a pause while ramping says so (0x82)");
}

/* ── The one-time upload challenge (REQ-FWHUB-97, OI-PRIV-31) ─────────────────────────────────────────────── */

static bool challenge_row_is_an_encrypted_16_byte_read(void)
{
    size_t n = 0U;
    const np_gatt_char_t *t = np_gatt_table(&n);
    for (size_t i = 0U; i < n; i++) {
        if (t[i].id == NP_GATT_UPLOAD_CHALLENGE_ID) {
            return (t[i].props & NP_GATT_PROP_ENC) != 0U && (t[i].props & NP_GATT_PROP_READ) != 0U &&
                   (t[i].props & (NP_GATT_PROP_WRITE | NP_GATT_PROP_NOTIFY)) == 0U &&
                   t[i].max_len == NP_GATT_UPLOAD_CHALLENGE_LEN;
        }
    }
    return false;
}

/* Puts one whole blob of `n` bytes in the mailbox, through the upload characteristic. */
static void upload_blob(size_t n)
{
    make_blob(n);
    (void)write_stream(0U, make_stream(n), 512U);
}

/* @verifies REQ-FWHUB-97#a,b */
static void test_each_challenge_read_issues_a_fresh_one_and_a_failed_draw_leaves_none(void)
{
    uint8_t a[NP_GATT_VALUE_MAX], b[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    reset_world();
    np_transport_init();
    np_upload_challenge_init();
    check(challenge_row_is_an_encrypted_16_byte_read(), "challenge: a read-only row, encrypted link only, 16 bytes");
    check(!np_upload_challenge_test_outstanding(), "challenge: none is outstanding at boot");

    check(np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, a, sizeof a, &len) == NP_ATT_OK && len == 16U &&
          g_trng_draws == 1 && np_upload_challenge_test_outstanding(),
          "challenge: a read draws 16 bytes from the TRNG and leaves that challenge outstanding");
    g_trng_fill = 0x77U;
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, b, sizeof b, &len) == NP_ATT_OK && len == 16U &&
          g_trng_draws == 2 && memcmp(a, b, 16U) != 0,
          "challenge: every read draws afresh, so a second read is a different challenge");
    /* The second replaced the first: a blob taken now carries the second, and the first is gone. */
    upload_blob(200U);
    np_upload_challenge_t taken;
    size_t got = 0U;
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_OK && taken.held &&
          memcmp(taken.value, b, 16U) == 0 && memcmp(taken.value, a, 16U) != 0,
          "challenge: a read replaces the earlier challenge; the take finds only the latest");

    /* A failed draw: nothing is issued, and the challenge read before it is discarded too (fail closed). */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, a, sizeof a, &len);
    g_trng_rc = NP_HUB_ERR_GENERIC;
    memset(b, 0xEE, sizeof b);
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, b, sizeof b, &len) == NP_ATT_APP_UNAVAILABLE &&
          !np_upload_challenge_test_outstanding(),
          "challenge: a TRNG failure answers UNAVAILABLE and leaves none outstanding, the earlier one included");
    g_trng_rc = NP_HUB_OK;
    g_trng_stuck = true;
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, b, sizeof b, &len) == NP_ATT_APP_UNAVAILABLE &&
          !np_upload_challenge_test_outstanding(),
          "challenge: a draw whose bytes are all the same (a stuck source, all zero here) is refused the same way");
    g_trng_stuck = false;
    upload_blob(100U);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_OK && !taken.held,
          "challenge: after a failed draw a blob is taken with no challenge, so the verifier refuses it");

    check(np_gatt_on_write(NP_GATT_UPLOAD_CHALLENGE_ID, a, 16U) == NP_ATT_WRITE_NOT_PERMITTED,
          "challenge: nothing writes it");
    np_gatt_set_link_encrypted(false);
    check(np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, a, sizeof a, &len) == NP_ATT_INSUFFICIENT_ENCRYPTION &&
          !np_upload_challenge_test_outstanding(),
          "challenge: an unencrypted read is refused (ATT 0x0F) and issues nothing");
    link_one_encrypted();
}

/* @verifies REQ-FWHUB-97#c,e */
static void test_taking_any_blob_uses_the_challenge_up_and_a_disconnect_discards_it(void)
{
    uint8_t c[NP_GATT_VALUE_MAX];
    size_t  len = 0U, got = 0U;
    np_upload_challenge_t taken;
    reset_world();
    np_transport_init();
    np_upload_challenge_init();

    /* Used once: the first blob takes it, the second (a resend of the same bytes) finds none. */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, c, sizeof c, &len);
    upload_blob(300U);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_OK && taken.held &&
          memcmp(taken.value, c, 16U) == 0 && !np_upload_challenge_test_outstanding(),
          "take: the blob takes the outstanding challenge and none is left");
    upload_blob(300U);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_OK && !taken.held,
          "take: a second blob with no read between finds none: a refused or resent upload cannot reuse it");

    /* Whatever the blob: one dropped as too long for the consumer's buffer uses it up as well. */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, c, sizeof c, &len);
    upload_blob(300U);
    uint8_t small[16];
    check(np_hal_proto_queue_receive(small, sizeof small, &got, 0U, &taken, NULL) == NP_HUB_ERR_PARAMS_TOO_LONG && taken.held &&
          !np_upload_challenge_test_outstanding(),
          "take: a blob dropped at the take still consumes the challenge");
    /* A caller that does not want the value consumes it all the same. */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, c, sizeof c, &len);
    upload_blob(50U);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, NULL, NULL) == NP_HUB_OK && !np_upload_challenge_test_outstanding(),
          "take: a take that passes no place for the challenge consumes it too");
    /* No blob, nothing taken: a wake with an empty mailbox leaves the challenge for the upload that is coming. */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, c, sizeof c, &len);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_ERR_TIMEOUT &&
          np_upload_challenge_test_outstanding(),
          "take: an empty mailbox consumes nothing");

    /* A disconnect discards it, and a blob completed on that link and taken after it finds none. */
    upload_blob(120U);
    np_gatt_on_disconnect();
    link_one_encrypted();
    check(!np_upload_challenge_test_outstanding(), "disconnect: the outstanding challenge is discarded");
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, &taken, NULL) == NP_HUB_OK && got == 120U && !taken.held,
          "disconnect: the blob kept across the disconnect is taken with no challenge, so it is refused");
    /* At boot there is none. */
    (void)np_gatt_on_read(NP_GATT_UPLOAD_CHALLENGE_ID, 0U, c, sizeof c, &len);
    np_upload_challenge_init();
    check(!np_upload_challenge_test_outstanding(), "boot: none is outstanding after bring-up");
}

/* @verifies REQ-FWHUB-102#c */
static void test_an_upload_written_over_the_encrypted_link_is_recorded_as_such(void)
{
    size_t got = 0U;
    np_transport_src_t src = NP_TRANSPORT_SRC_NONE;
    reset_world();
    np_transport_init();
    upload_blob(200U);
    check(np_hal_proto_queue_receive(g_got, sizeof g_got, &got, 0U, NULL, &src) == NP_HUB_OK && got == 200U &&
          src == NP_TRANSPORT_SRC_BLE_ENCRYPTED,
          "source: a blob written to PROTOCOL_UPLOAD on the one encrypted link is taken as BLE_ENCRYPTED");
    np_gatt_set_link_encrypted(false);
    make_blob(64U);
    check(np_gatt_on_write(NP_GATT_PROTOCOL_UPLOAD_ID, g_stream, make_stream(64U)) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "source: on a link that is not encrypted nothing reaches the transport");
    link_one_encrypted();
}

/* @verifies REQ-FWHUB-102#k */
static void test_a_disconnect_ends_the_export_receipts(void)
{
    reset_world();
    np_uhdr_export_receipt_t r;
    memset(&r, 0x3C, sizeof r);
    check(np_uhdr_export_receipt_record(&r) == NP_UHDR_OK && np_uhdr_export_receipt_matches(r.profile_id, r.sha256),
          "receipts: an export completed on this link counts");
    np_gatt_on_disconnect();
    link_one_encrypted();
    check(np_uhdr_export_receipt_count() == 0U && !np_uhdr_export_receipt_matches(r.profile_id, r.sha256),
          "receipts: the link went down, and with it every receipt (an export on an earlier link never counts)");
}

/* @verifies REQ-FWHUB-139#e */
static void test_a_disconnect_closes_the_open_profile(void)
{
    reset_world();
    /* Open a profile the way the command commits one: for a blob the mailbox lent on this link. */
    const uint8_t frame[5] = { 1U, 0U, 0U, 0U, 0x55U };
    const uint8_t *lent = NULL;
    size_t lent_len = 0U;
    np_uhdr_profile_ctx_t opened;
    memset(&opened, 0, sizeof opened);
    memset(opened.pk, 0x6B, sizeof opened.pk);
    memset(opened.profile_id, 0x2D, sizeof opened.profile_id);
    opened.open = true;
    check(np_transport_feed(NP_TRANSPORT_SRC_BLE_ENCRYPTED, frame, sizeof frame) == NP_HUB_OK &&
          np_transport_take(0U, &lent, &lent_len, NULL, NULL) == NP_HUB_OK &&
          np_profile_open_commit(&opened) && np_profile_open_id(NULL),
          "open profile: committed for the link that is up");
    np_transport_release();
    np_gatt_on_disconnect();
    link_one_encrypted();
    check(!np_profile_open_id(NULL), "open profile: the link went down, and with it the open profile");
}

/* @verifies REQ-FWHUB-150#b,d */
static void test_predicted_faults_are_read_in_pages_over_an_encrypted_link_and_no_write_changes_them(void)
{
    static const uint8_t LIST[] = { 'N','P','P','F', 1U, 3U,
        2U, 0U, 1U, 6U, 'S','O','C','K','E','T', 12U, 'c','o','n','t','a','c','t','_','w','e','a','r', 4U, 'p','1','-','0',
        2U, 0U, 2U, 6U, 'S','O','C','K','E','T', 12U, 'c','o','n','t','a','c','t','_','w','e','a','r', 4U, 'p','1','-','0',
        2U, 0U, 3U, 6U, 'S','O','C','K','E','T', 12U, 'c','o','n','t','a','c','t','_','w','e','a','r', 4U, 'p','1','-','0' };
    uint8_t buf[NP_GATT_VALUE_MAX];
    size_t  len = 0U;
    const uint8_t page0[2] = { 0U, 0U }, page1[2] = { 1U, 0U }, page9[2] = { 9U, 0U };

    reset_world();
    g_pred_rc = NP_HUB_ERR_NOT_PRESENT;
    (void)np_pred_boot(true);
    check(np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK && len == 14U &&
          memcmp(&buf[8], "NPHF\x01\x00", 6U) == 0, "predicted faults: a helmet that never received a list says so");
    check(np_pred_replace(NP_TRANSPORT_SRC_BLE_ENCRYPTED, NP_PAIRING_ROLE_ADMIN, LIST, sizeof LIST) == NP_HUB_OK, "a list is held");
    check(np_gatt_on_write(NP_GATT_PREDICTED_FAULTS_ID, page0, 2U) == NP_ATT_OK &&
          np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK && len == NP_GATT_VALUE_MAX &&
          buf[4] == 7U + sizeof LIST, "predicted faults: page 0 is a whole value and says how long the set is");
    check(np_gatt_on_write(NP_GATT_PREDICTED_FAULTS_ID, page1, 2U) == NP_ATT_OK &&
          np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK && buf[6] == 1U &&
          len == 8U + 7U + sizeof LIST - NP_GATT_PREDICTED_FAULTS_PAGE_BYTES, "predicted faults: page 1 is the rest");
    check(np_gatt_on_write(NP_GATT_PREDICTED_FAULTS_ID, page9, 2U) == NP_ATT_APP_REFUSED, "predicted faults: no page past the end");
    check(np_gatt_on_write(NP_GATT_PREDICTED_FAULTS_ID, LIST, sizeof LIST) == NP_ATT_INVALID_VALUE_LENGTH,
          "predicted faults: a list cannot be written over GATT");
    np_gatt_on_disconnect();
    (void)np_gatt_on_connect();
    check(np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_INSUFFICIENT_ENCRYPTION &&
          np_gatt_on_write(NP_GATT_PREDICTED_FAULTS_ID, page0, 2U) == NP_ATT_INSUFFICIENT_ENCRYPTION,
          "predicted faults: refused on a link that is not encrypted");
    np_gatt_set_link_encrypted(true);
    check(np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_OK && buf[6] == 0U,
          "predicted faults: the next link starts at page 0");
    g_pred_rc = NP_HUB_ERR_STORE_IO;
    (void)np_pred_boot(true);
    check(np_gatt_on_read(NP_GATT_PREDICTED_FAULTS_ID, 0U, buf, sizeof buf, &len) == NP_ATT_APP_UNAVAILABLE,
          "predicted faults: a set the hub cannot read is unavailable, not empty");
}

int main(void)
{
    test_the_link_starts_unencrypted_and_a_disconnect_returns_it_there();   /* first: nothing has reported a link yet */
    test_a_second_link_never_inherits_the_first_ones_encryption();
    test_uuids_match_the_contract();
    test_table_is_what_the_hub_produces();
    test_access_rules();
    test_warranty_first_read_provisions_once();
    test_warranty_long_read();
    test_warranty_never_regenerates_over_an_unreadable_token();
    test_warranty_provisioning_failures_leave_nothing();
    test_device_serial();
    test_hardware_version_is_read_from_the_safety_mcu_and_cannot_be_written();
    test_device_tier_is_the_safety_mcus_verdict_and_cannot_be_written();
    test_char_window_reports_ended_only_for_a_granted_window_that_ran_out();
    test_char_window_carries_the_programme_and_one_byte_and_nothing_is_written();
    test_char_window_needs_an_encrypted_link();
    test_predicted_faults_are_read_in_pages_over_an_encrypted_link_and_no_write_changes_them();
    test_active_user_write();
    test_reenable_confirm_write();
    test_fault_status_read_and_notify_agree();
    test_upload_check_hash_and_verdict();
    test_upload_check_refusal_and_corruption();
    test_upload_check_without_a_hash_changes_nothing();
    test_stop_write_ends_a_running_or_paused_session();
    test_stop_write_is_refused_when_it_would_not_take_effect();
    test_progress_frame_elapsed_remaining_and_active_part();
    test_progress_states_and_unbounded_commands();
    test_progress_frame_reports_the_ramp();
    test_progress_is_read_and_notified_through_the_table();
    test_pause_write_forwards_pause_and_resume_to_the_runner();
    test_pause_write_is_refused_when_the_runner_refuses_or_the_value_is_wrong();
    test_pause_refused_while_ramping_says_so();
    test_panic_write_reaches_the_runner_and_is_never_a_pause();
    test_ppx_config_is_an_encrypted_two_byte_read_and_one_byte_write();
    test_protocol_upload_is_an_encrypted_write_only_stream();
    test_upload_reassembles_at_every_write_size();
    test_upload_write_lengths();
    test_upload_refusals_say_which();
    test_disconnect_drops_a_partial_blob_and_keeps_a_complete_one();
    test_every_characteristic_that_carries_data_refuses_an_unencrypted_link();
    test_encrypted_reads_work_and_the_protocol_upload_takes_a_stream();
    test_the_stop_and_panic_writes_do_not_wait_on_a_key();
    test_an_unencrypted_stop_pause_or_panic_says_nothing_of_the_session();
    test_a_pause_or_resume_needs_an_encrypted_link_whatever_holds_the_session();
    test_each_challenge_read_issues_a_fresh_one_and_a_failed_draw_leaves_none();
    test_taking_any_blob_uses_the_challenge_up_and_a_disconnect_discards_it();
    test_an_upload_written_over_the_encrypted_link_is_recorded_as_such();
    test_a_disconnect_ends_the_export_receipts();
    test_a_disconnect_closes_the_open_profile();

    if (g_failures != 0) {
        printf("\n%d FAILURE(S)\n", g_failures);
        return 1;
    }
    printf("\nAll np_gatt_server tests passed.\n");
    return 0;
}

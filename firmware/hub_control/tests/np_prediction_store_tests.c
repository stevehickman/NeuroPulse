/*
 * Host tests — np_prediction_store + np_prediction_resolve (REQ-FWHUB-150; OI-PRIV-126)
 *
 * The lists are the ones common/npps-core writes and refuses (common/testdata/predictions-golden.json), so the hub's rules
 * are held to the core's.  Real: the store, the resolver, the module book, module_ref over common/npps-boot, and the
 * module map.  Doubles: the file on the SHDR partition, the Config store's replicated records, the TRNG, and the module
 * map's file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "np_cfg_store.h"
#include "np_modref_book.h"
#include "np_module_map.h"
#include "np_prediction_resolve.h"
#include "np_prediction_store.h"
#include "../../common/include/np_app_wire_constants.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) { g_failures++; }
}

/* ── Doubles ─────────────────────────────────────────────────────────────────────────────────────────────────────── */

static uint8_t         g_file[NP_PRED_STORE_MAX + 16u];
static size_t          g_file_len;
static bool            g_file_present;
static np_hub_status_t g_read_rc, g_write_rc;
static unsigned        g_reads, g_writes;

np_hub_status_t np_pred_hal_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    g_reads++;
    *len_out = 0u;
    if (g_read_rc != NP_HUB_OK) { return g_read_rc; }
    if (!g_file_present) { return NP_HUB_ERR_NOT_PRESENT; }
    if (g_file_len > cap) { return NP_HUB_ERR_STORE_IO; }
    memcpy(buf, g_file, g_file_len);
    *len_out = g_file_len;
    return NP_HUB_OK;
}

np_hub_status_t np_pred_hal_write(const uint8_t *buf, size_t len)
{
    g_writes++;
    if (g_write_rc != NP_HUB_OK) { return g_write_rc; }   /* a failed write leaves the previous file, as littlefs does */
    memcpy(g_file, buf, len);
    g_file_len = len;
    g_file_present = true;
    return NP_HUB_OK;
}

static uint8_t g_key[NP_MODULE_REF_KEY_LEN + 64u];
static size_t  g_key_len;
static uint8_t g_book[NP_MODREF_BOOK_BYTES];
static bool    g_book_present;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    if (file == NP_CFG_FILE_MODREF_BOOK) {
        if (!g_book_present) { return NP_HUB_ERR_NOT_PRESENT; }
        memcpy(payload, g_book, len);
        return NP_HUB_OK;
    }
    if (g_key_len == 0u) { return NP_HUB_ERR_NOT_PRESENT; }
    memcpy(payload, g_key, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (file == NP_CFG_FILE_MODREF_BOOK) {
        memcpy(g_book, payload, len);
        g_book_present = true;
        return NP_HUB_OK;
    }
    memcpy(g_key, payload, len);
    g_key_len = len;
    return NP_HUB_OK;
}

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    for (size_t i = 0u; i < len; i++) { buf[i] = (uint8_t)(i * 37u + 5u); }
    return NP_HUB_OK;
}

np_hub_status_t np_hexmap_nvram_read(uint8_t *buf, size_t len, size_t *read_len)
{
    (void)buf; (void)len; *read_len = 0u;
    return NP_HUB_ERR_NOT_PRESENT;
}

np_hub_status_t np_hexmap_nvram_write(const uint8_t *buf, size_t len)
{
    (void)buf; (void)len;
    return NP_HUB_OK;
}

/* ── The golden lists ────────────────────────────────────────────────────────────────────────────────────────────── */

static char *g_json;

static bool load_golden(void)
{
    FILE *f = fopen(NP_PREDICTIONS_GOLDEN_JSON, "rb");
    if (f == NULL) { return false; }
    (void)fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    g_json = calloc(1u, (size_t)n + 1u);
    const bool ok = g_json != NULL && fread(g_json, 1u, (size_t)n, f) == (size_t)n;
    (void)fclose(f);
    return ok;
}

static unsigned nib(char c) { return (c <= '9') ? (unsigned)(c - '0') : (unsigned)(c - 'a' + 10); }

/* The hex of the vector at `at` (the text of its object), into out; its length. */
static size_t hex_of(const char *at, uint8_t *out, size_t cap)
{
    const char *h = strstr(at, "\"hex\": \"");
    size_t n = 0u;
    for (h += 8; h[0] != '"' && n < cap; h += 2) { out[n++] = (uint8_t)((nib(h[0]) << 4) | nib(h[1])); }
    return n;
}

static size_t golden(const char *name, uint8_t *out, size_t cap)
{
    char want[64];
    (void)snprintf(want, sizeof want, "\"name\": \"%s\"", name);
    const char *at = strstr(g_json, want);
    if (at == NULL) { return 0u; }
    /* the object's keys are sorted: "hex" precedes "name" */
    while (at > g_json && *at != '{') { at--; }
    return hex_of(at, out, cap);
}

/* ── Helpers ─────────────────────────────────────────────────────────────────────────────────────────────────────── */

static uint8_t g_list[NP_PRED_LIST_MAX + 64u];
static uint8_t g_set[0x10000];

static np_hub_status_t replace(const uint8_t *l, size_t n)
{
    return np_pred_replace(NP_TRANSPORT_SRC_BLE_ENCRYPTED, NP_PAIRING_ROLE_ADMIN, l, n);
}

static np_hub_status_t select_page(uint16_t p)
{
    const uint8_t b[2] = { (uint8_t)p, (uint8_t)(p >> 8) };
    return np_pred_select_page(b, sizeof b);
}

static uint32_t crc32_of(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0u; i < n; i++) {
        c ^= p[i];
        for (int b = 0; b < 8; b++) { c = (c & 1u) ? (c >> 1) ^ 0xEDB88320u : c >> 1; }
    }
    return ~c;
}

/* The served set, read page by page as the app does; 0 when any page is refused or does not fit the others. */
static size_t read_set(void)
{
    uint8_t v[NP_GATT_PREDICTED_FAULTS_LEN];
    size_t got = 0u, total = 1u, len = 0u;
    uint32_t crc = 0u;
    for (uint16_t p = 0u; got < total; p++) {
        if (select_page(p) != NP_HUB_OK || np_pred_read_page(v, sizeof v, &len) != NP_HUB_OK || len < 9u) { return 0u; }
        const uint32_t c = (uint32_t)v[0] | ((uint32_t)v[1] << 8) | ((uint32_t)v[2] << 16) | ((uint32_t)v[3] << 24);
        if (p == 0u) { crc = c; total = (size_t)v[4] | ((size_t)v[5] << 8); }
        if (c != crc || ((size_t)v[4] | ((size_t)v[5] << 8)) != total || ((size_t)v[6] | ((size_t)v[7] << 8)) != p) { return 0u; }
        memcpy(&g_set[got], &v[8], len - 8u);
        got += len - 8u;
    }
    return (got == total && crc32_of(g_set, got) == crc) ? got : 0u;
}

static void fresh(void)
{
    g_file_present = false;
    g_read_rc = g_write_rc = NP_HUB_OK;
    g_reads = g_writes = 0u;
    np_pred_set_resolver(NULL);
    (void)np_pred_boot(true);
}

static bool never_received(void)
{
    static const uint8_t NONE[6] = { 'N', 'P', 'H', 'F', 1u, 0u };
    return read_set() == sizeof NONE && memcmp(g_set, NONE, sizeof NONE) == 0;
}

/* Is the served set this list, with `modules` entries resolved? */
static bool serves(const uint8_t *l, size_t n, size_t modules)
{
    const size_t head = 7u + modules * NP_PRED_RESOLUTION_LEN;
    return read_set() == head + n && memcmp(g_set, "NPHF\x01\x01", 6u) == 0 && g_set[6] == modules &&
           memcmp(&g_set[head], l, n) == 0;
}

/* ── The tests ───────────────────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-150#a */
static void test_the_hub_takes_and_refuses_the_lists_the_core_does(void)
{
    fresh();
    const char *names[] = { "empty", "every_kind", "longest" };
    for (size_t i = 0u; i < 3u; i++) {
        const size_t n = golden(names[i], g_list, sizeof g_list);
        check(n >= NP_PRED_HEADER_LEN && np_pred_list_check(g_list, n) == NP_HUB_OK, names[i]);
    }
    check(golden("longest", g_list, sizeof g_list) == NP_PRED_LIST_MAX, "the longest list is the longest the hub has room for");

    const char *at = strstr(g_json, "\"refused\"");
    unsigned seen = 0u, wrong = 0u;
    for (at = strstr(at, "\"hex\""); at != NULL; at = strstr(at + 5, "\"hex\"")) {
        const size_t n = hex_of(at, g_list, sizeof g_list);
        seen++;
        if (np_pred_list_check(g_list, n) == NP_HUB_OK || replace(g_list, n) == NP_HUB_OK) { wrong++; }
    }
    check(seen >= 17u && wrong == 0u, "every list the core refuses is refused whole");
    check(g_writes == 0u && never_received(), "and none of them was written or served");
    check(np_pred_list_check(NULL, 6u) == NP_HUB_ERR_INVALID_ARG, "no list");
}

/* @verifies REQ-FWHUB-150#b */
static void test_only_the_admin_pairing_over_the_encrypted_link_replaces_the_set(void)
{
    fresh();
    const size_t n = golden("every_kind", g_list, sizeof g_list);
    const np_transport_src_t src[] = { NP_TRANSPORT_SRC_NONE, NP_TRANSPORT_SRC_CDC, NP_TRANSPORT_SRC_MIXED };
    bool refused = true;
    for (size_t i = 0u; i < 3u; i++) {
        refused = refused && np_pred_replace(src[i], NP_PAIRING_ROLE_ADMIN, g_list, n) == NP_HUB_ERR_TRANSPORT_REFUSED;
    }
    check(refused, "a list that did not come over the encrypted link is refused");
    check(np_pred_replace(NP_TRANSPORT_SRC_BLE_ENCRYPTED, NP_PAIRING_ROLE_USER, g_list, n) == NP_HUB_ERR_TRANSPORT_REFUSED &&
              np_pred_replace(NP_TRANSPORT_SRC_BLE_ENCRYPTED, NP_PAIRING_ROLE_NONE, g_list, n) == NP_HUB_ERR_TRANSPORT_REFUSED,
          "and one from a user's pairing or from none");
    check(g_writes == 0u && never_received(), "nothing was written");
    check(replace(g_list, n) == NP_HUB_OK && serves(g_list, n, 3u), "control: the admin pairing's list is taken");
}

/* @verifies REQ-FWHUB-150#a,c */
static void test_the_set_is_replaced_whole_and_a_failed_write_keeps_the_old_one(void)
{
    static uint8_t old_list[512];
    fresh();
    const size_t old_n = golden("every_kind", old_list, sizeof old_list);
    check(replace(old_list, old_n) == NP_HUB_OK && serves(old_list, old_n, 3u), "a list is held");
    check(replace(old_list, old_n) == NP_HUB_OK && g_writes == 1u, "the same list again writes nothing");

    const size_t n = golden("empty", g_list, sizeof g_list);
    g_write_rc = NP_HUB_ERR_STORE_IO;
    check(replace(g_list, n) == NP_HUB_ERR_STORE_IO && serves(old_list, old_n, 3u), "a list that was not written is not served");
    check(np_pred_boot(true) == NP_HUB_OK && serves(old_list, old_n, 3u), "nor after a reboot");
    g_write_rc = NP_HUB_OK;
    check(replace(g_list, n) == NP_HUB_OK && serves(g_list, n, 0u), "an empty list replaces it: nothing of the old set is left");
    check(np_pred_boot(true) == NP_HUB_OK && serves(g_list, n, 0u), "and is still a received, empty set after a reboot");

    static uint8_t big[NP_PRED_LIST_MAX];
    const size_t big_n = golden("longest", big, sizeof big);
    check(replace(big, big_n) == NP_HUB_OK && serves(big, big_n, 255u), "the longest list is held and served whole");
    check(np_pred_boot(true) == NP_HUB_OK && serves(big, big_n, 255u), "across a reboot");
}

/* @verifies REQ-FWHUB-150#c SWR-PF-02#c */
static void test_a_reset_a_refused_boot_and_a_damaged_file(void)
{
    uint8_t v[NP_GATT_PREDICTED_FAULTS_LEN];
    size_t len = 0u;
    fresh();
    check(never_received(), "a new helmet says it never received a list");
    const size_t n = golden("every_kind", g_list, sizeof g_list);
    (void)replace(g_list, n);
    g_file_present = false;   /* R-6 zeroes the SHDR partition, and the reset reboots */
    check(np_pred_boot(true) == NP_HUB_ERR_NOT_PRESENT && never_received(), "a factory reset clears the set");

    (void)replace(g_list, n);
    g_reads = 0u; g_writes = 0u;
    check(np_pred_boot(false) != NP_HUB_OK && g_reads == 0u, "a boot refused SHDR reads nothing");
    check(replace(g_list, 0u) != NP_HUB_OK && replace(g_list, n) == NP_HUB_ERR_STORE_IO && g_writes == 0u, "and writes nothing");
    check(select_page(0u) == NP_HUB_ERR_STORE_IO && np_pred_read_page(v, sizeof v, &len) == NP_HUB_ERR_STORE_IO,
          "and serves nothing, not \"never received\"");

    g_file[g_file_len - 1u] ^= 1u;
    check(np_pred_boot(true) == NP_HUB_ERR_STORE_INTEGRITY && np_pred_read_page(v, sizeof v, &len) == NP_HUB_ERR_STORE_IO,
          "a damaged file is unknown, not a set and not \"never received\"");
    g_file_len = 3u;
    check(np_pred_boot(true) == NP_HUB_ERR_STORE_INTEGRITY, "as is one shorter than its check");
    g_read_rc = NP_HUB_ERR_STORE_IO;
    check(np_pred_boot(true) == NP_HUB_ERR_STORE_IO && select_page(0u) == NP_HUB_ERR_STORE_IO, "and one that cannot be read");
    check(replace(g_list, n) == NP_HUB_OK && serves(g_list, n, 3u), "the next list replaces it");
}

/* @verifies REQ-FWHUB-150#d */
static void test_the_pages(void)
{
    uint8_t v[NP_GATT_PREDICTED_FAULTS_LEN], first[4];
    size_t len = 0u;
    fresh();
    const size_t n = golden("every_kind", g_list, sizeof g_list);
    (void)replace(g_list, n);
    check(np_pred_read_page(v, sizeof v, &len) == NP_HUB_OK && v[6] == 0u && v[7] == 0u, "a read with no page chosen is page 0");
    memcpy(first, v, sizeof first);
    check(select_page(1u) == NP_HUB_OK && np_pred_read_page(v, sizeof v, &len) == NP_HUB_OK && v[6] == 1u, "page 1");
    check(select_page(500u) == NP_HUB_ERR_INVALID_ARG && np_pred_read_page(v, sizeof v, &len) == NP_HUB_OK && v[6] == 1u,
          "a page past the end is refused and the chosen one stays");
    check(np_pred_select_page(v, 1u) == NP_HUB_ERR_INVALID_ARG && np_pred_select_page(NULL, 2u) == NP_HUB_ERR_INVALID_ARG &&
              np_pred_read_page(v, sizeof v - 1u, &len) == NP_HUB_ERR_INVALID_ARG, "a short page number or buffer is refused");

    /* The set changes while an app is part way through it. */
    static uint8_t big[NP_PRED_LIST_MAX];
    (void)replace(big, golden("longest", big, sizeof big));
    check(select_page(1u) == NP_HUB_OK && np_pred_read_page(v, sizeof v, &len) == NP_HUB_OK && memcmp(v, first, 4u) != 0,
          "a page of another set carries another CRC");
    np_pred_link_ended();
    check(np_pred_read_page(v, sizeof v, &len) == NP_HUB_OK && v[6] == 0u, "the next link starts at page 0");
}

static np_hub_status_t inventory(uint16_t socket_id, void *ctx, uint8_t *types, uint8_t max, uint8_t *count);

/* A list of `n` MODULE entries, in the order of their references. */
static size_t module_list(uint8_t refs[][NP_PRED_REF_LEN], uint8_t n)
{
    for (uint8_t i = 1u; i < n; i++) {
        for (uint8_t j = i; j > 0u && memcmp(refs[j], refs[j - 1u], NP_PRED_REF_LEN) < 0; j--) {
            uint8_t t[NP_PRED_REF_LEN];
            memcpy(t, refs[j], sizeof t); memcpy(refs[j], refs[j - 1u], sizeof t); memcpy(refs[j - 1u], t, sizeof t);
        }
    }
    memcpy(g_list, "NPPF\x01", 5u);
    g_list[5] = n;
    size_t at = 6u;
    for (uint8_t i = 0u; i < n; i++) {
        g_list[at++] = 4u;
        memcpy(&g_list[at], refs[i], NP_PRED_REF_LEN);
        at += NP_PRED_REF_LEN;
        memcpy(&g_list[at], "\x01P\x01""f\x01m", 6u);
        at += 6u;
    }
    return at;
}

/* The served resolution of the entry that names `ref`. */
static const uint8_t *resolved(uint8_t refs[][NP_PRED_REF_LEN], uint8_t n, const uint8_t *ref)
{
    if (read_set() == 0u) { return NULL; }
    for (uint8_t i = 0u; i < n; i++) {
        if (memcmp(refs[i], ref, NP_PRED_REF_LEN) == 0) { return &g_set[7u + (size_t)i * NP_PRED_RESOLUTION_LEN]; }
    }
    return NULL;
}

static bool is(const uint8_t *r, uint8_t state, const uint8_t value[NP_PRED_UID_LEN])
{
    return r != NULL && r[0] == state && memcmp(&r[1], value, NP_PRED_UID_LEN) == 0;
}

static np_hub_status_t fit(uint16_t socket_id, const np_module_uid_t *uid)
{
    bool changed;
    return np_module_map_apply_poll(socket_id, uid, 0u, inventory, NULL, &changed);
}

/* @verifies REQ-FWHUB-150#e REQ-FWHUB-143#a */
static void test_each_module_is_named_by_where_it_is_now(void)
{
    static np_socket_geom_t geom[8];
    static const uint8_t ZERO[NP_PRED_UID_LEN] = { 0 };
    const np_module_uid_t a = { { 0x28, 1, 1, 1, 1, 1, 1, 1 } }, b = { { 0x28, 2, 2, 2, 2, 2, 2, 2 } }, none = { { 0 } };
    uint8_t refs[3][NP_PRED_REF_LEN], ra[NP_PRED_REF_LEN], rb[NP_PRED_REF_LEN], stranger[NP_PRED_REF_LEN];

    fresh();
    for (size_t i = 0u; i < 8u; i++) { geom[i].present_in_helmet = true; }
    np_modref_book_test_forget();
    (void)np_modref_book_boot();
    check(np_module_map_init(geom, 8u) == NP_HUB_OK && fit(4u, &a) == NP_HUB_OK, "module a is fitted in socket 5");
    (void)np_modref_book_note(a.b, ra);
    (void)np_modref_book_note(b.b, rb);
    memset(stranger, 0x5A, sizeof stranger);
    memcpy(refs[0], ra, sizeof ra); memcpy(refs[1], rb, sizeof rb); memcpy(refs[2], stranger, sizeof stranger);
    const size_t n = module_list(refs, 3u);
    check(replace(g_list, n) == NP_HUB_OK, "a list naming a, b and a module this helmet never had");

    check(is(resolved(refs, 3u, ra), 0u, ZERO) && is(resolved(refs, 3u, rb), 0u, ZERO), "with no resolver every module is unknown");
    np_pred_resolve_install();
    const uint8_t in5[NP_PRED_UID_LEN] = { 0, 5 }, in1[NP_PRED_UID_LEN] = { 0, 1 };
    check(is(resolved(refs, 3u, ra), 1u, in5), "a fitted module is named by its socket, counted from 1");
    check(is(resolved(refs, 3u, rb), 2u, b.b), "one not fitted by its UID");
    check(is(resolved(refs, 3u, stranger), 0u, ZERO), "one the helmet does not know is unknown, with no value");

    check(fit(4u, &none) == NP_HUB_OK && fit(0u, &a) == NP_HUB_OK && is(resolved(refs, 3u, ra), 1u, in1),
          "a module moved to socket 1 is named there at the next page 0");
    check(fit(0u, &b) == NP_HUB_OK && is(resolved(refs, 3u, ra), 2u, a.b) && is(resolved(refs, 3u, rb), 1u, in1),
          "and one taken out by its UID");

    /* The book forgets b (a full book, or a hand-over): b is still found where it is fitted, a is not found at all. */
    (void)np_modref_book_clear();
    check(is(resolved(refs, 3u, rb), 1u, in1) && is(resolved(refs, 3u, ra), 0u, ZERO),
          "with the book emptied, a fitted module is found by its own reference and another is unknown");
    check(is(resolved(refs, 3u, rb), 1u, in1), "and again, from the reference already derived");
}

static np_hub_status_t inventory(uint16_t socket_id, void *ctx, uint8_t *types, uint8_t max, uint8_t *count)
{
    (void)socket_id; (void)ctx; (void)max;
    types[0] = 1u;
    *count = 1u;
    return NP_HUB_OK;
}

int main(void)
{
    if (!load_golden()) {
        printf("FAIL: %s could not be read\n", NP_PREDICTIONS_GOLDEN_JSON);
        return 1;
    }
    test_the_hub_takes_and_refuses_the_lists_the_core_does();
    test_only_the_admin_pairing_over_the_encrypted_link_replaces_the_set();
    test_the_set_is_replaced_whole_and_a_failed_write_keeps_the_old_one();
    test_a_reset_a_refused_boot_and_a_damaged_file();
    test_the_pages();
    test_each_module_is_named_by_where_it_is_now();
    free(g_json);
    printf("%d failure(s)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}

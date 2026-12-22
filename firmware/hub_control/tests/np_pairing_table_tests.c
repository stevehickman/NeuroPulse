/*
 * np_pairing_table_tests.c — the OI-SIMFW-71 pairing table (REQ-FWHUB-94, -95, -96)
 * Document: NP-FW-HUB-001 §2.6, §4.7.3
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The Config store is replaced by one in-memory replicated record that can be made absent,
 * unreadable, refused or refusing to be written, so the load and commit rules are tested
 * without littlefs.  np_cfg_store_tests runs the table through the real store, and through
 * a zeroed and reformatted partition for the factory reset (REQ-FWHUB-96 (c)).
 *
 * Falsified (2026-11-29, each mutant built against this suite): np_pairing_add() without the
 * second-admin check fails 4 assertions; find() never matching (every pairing a new entry), 28;
 * np_pairing_load() taking NP_HUB_ERR_STORE_IO as an absent record, 3; commit() keeping the
 * table trusted after a refused write, 4; np_pairing_remove() without its user branch, 5;
 * commit() without the read-before-write check, 5; the key comparison stopping after its first
 * byte, 1.
 */

#include <stdio.h>
#include <string.h>

#include "np_pairing_table.h"
#include "np_cfg_store.h"
#include "np_ed25519_small_order_vectors.h"   /* firmware/crypto/tests: the fourteen small-order encodings */

/* ── Harness ─────────────────────────────────────────────────────────────────── */

static int g_failures;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) { g_failures++; }
}

/* ── The store stand-in: the one record ──────────────────────────────────────── */

static struct {
    uint8_t         rec[NP_PAIRING_RECORD_LEN];
    bool            exists;
    np_hub_status_t read_rc;    /* forced read result; NP_HUB_OK = use rec */
    np_hub_status_t write_rc;   /* forced write result; NP_HUB_OK = store it */
    unsigned        writes;
} g_st;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    if (file != NP_CFG_FILE_PAIRING) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_st.read_rc != NP_HUB_OK) { return g_st.read_rc; }
    if (!g_st.exists) { return NP_HUB_ERR_NOT_PRESENT; }
    if (len != sizeof g_st.rec) { return NP_HUB_ERR_STORE_INTEGRITY; }
    memcpy(payload, g_st.rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    if (file != NP_CFG_FILE_PAIRING || len != sizeof g_st.rec) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_st.write_rc != NP_HUB_OK) { return g_st.write_rc; }
    memcpy(g_st.rec, payload, len);
    g_st.exists = true;
    g_st.writes++;
    return NP_HUB_OK;
}

/* A device that has never paired: no record, a trusted empty table. */
static void fresh(void)
{
    memset(&g_st, 0, sizeof g_st);
    np_pairing_init();
    (void)np_pairing_load();
}

/* Reboot: RAM forgotten, the record kept. */
static np_pairing_status_t reboot(void)
{
    np_pairing_init();
    return np_pairing_load();
}

/* A distinct, non-zero key per tag. */
static const uint8_t *key(uint8_t tag)
{
    static uint8_t k[64][NP_PAIRING_KEY_LEN];
    uint8_t *p = k[tag % 64U];
    for (size_t i = 0U; i < NP_PAIRING_KEY_LEN; i++) { p[i] = (uint8_t)(tag ^ (uint8_t)(i * 7U + 1U)); }
    return p;
}

#define APP(n)  key((uint8_t)(n))          /* an app's X25519 key   */
#define SIG(n)  key((uint8_t)(0x10U + (n))) /* an admin's Ed25519 key */
#define PK(n)   key((uint8_t)(0x20U + (n))) /* an app's protocol-signing key (OI-FWHUB-49) */

static const uint8_t ZERO[NP_PAIRING_KEY_LEN];

static size_t count(void)
{
    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 99U;
    return (np_pairing_list(e, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_OK) ? n : 0U;
}

static bool listed(const uint8_t *x, np_pairing_role_t role)
{
    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 0U;
    if (np_pairing_list(e, NP_PAIRING_CAPACITY, &n) != NP_PAIRING_OK) { return false; }
    for (size_t i = 0U; i < n; i++) {
        if (memcmp(e[i].x25519_pub, x, NP_PAIRING_KEY_LEN) == 0 && e[i].role == role) { return true; }
    }
    return false;
}

/* A record with an admin (app 1) and a user (app 2), then reloaded: the table it reads is trusted. */
static void two_paired(void)
{
    fresh();
    (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1));
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(2));
}

/* ── REQ-FWHUB-94 ────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-94#a */
static void test_an_entry_holds_a_role_and_its_keys(void)
{
    fresh();
    check(np_pairing_trusted() && count() == 0U, "94a: a helmet that never paired holds an empty, trusted table");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1)) == NP_PAIRING_OK, "94a: the admin pairs with its signing key");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(2)) == NP_PAIRING_OK, "94a: a user pairs with none");

    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 0U;
    check(np_pairing_list(e, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_OK && n == 2U, "94a: both are listed");
    check(e[0].role == NP_PAIRING_ROLE_ADMIN && memcmp(e[0].x25519_pub, APP(1), 32) == 0
          && memcmp(e[0].ed25519_pub, SIG(1), 32) == 0, "94a: the admin entry holds its X25519 and Ed25519 keys");
    check(e[1].role == NP_PAIRING_ROLE_USER && memcmp(e[1].x25519_pub, APP(2), 32) == 0
          && memcmp(e[1].ed25519_pub, ZERO, 32) == 0, "94a: a user entry holds its X25519 key and no signing key");

    const unsigned w = g_st.writes;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, ZERO, NULL, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: an all-zero X25519 key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, NULL, NULL, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: no X25519 key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), SIG(3), PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: a user with a signing key is refused");
    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK, "(the admin leaves, so the next adds test the key and not the one-admin rule)");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(3), NULL, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: an admin without a signing key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(3), ZERO, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: an admin with an all-zero signing key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_NONE, APP(3), NULL, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: a role that is neither is refused");
    check(np_pairing_add((np_pairing_role_t)7, APP(3), NULL, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, "94a: an unknown role is refused");
    check(g_st.writes == w + 1U && count() == 1U, "94a: no refused add wrote or changed anything");
}

/* @verifies REQ-FWHUB-94#b */
static void test_at_most_one_admin(void)
{
    fresh();
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1)) == NP_PAIRING_OK, "94b: the first admin pairs");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(2), SIG(2), PK(2)) == NP_PAIRING_ERR_ADMIN_EXISTS, "94b: a second admin is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(2)) == NP_PAIRING_OK, "94b: the same app may pair as a user");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(2), SIG(2), PK(2)) == NP_PAIRING_ERR_ADMIN_EXISTS,
          "94b: a user re-pairing as admin is refused while another app is admin");
    check(listed(APP(2), NP_PAIRING_ROLE_USER) && listed(APP(1), NP_PAIRING_ROLE_ADMIN), "94b: and the table is unchanged");

    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK, "94b: the admin removes itself");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(2), SIG(2), PK(2)) == NP_PAIRING_OK, "94b: then another app may become admin");
    np_pairing_entry_t a;
    check(np_pairing_get_admin(&a) == NP_PAIRING_OK && memcmp(a.x25519_pub, APP(2), 32) == 0 && count() == 1U,
          "94b: the re-paired user is now the one admin, in its own slot");
}

/* @verifies REQ-FWHUB-94#c */
static void test_a_full_table_refuses_a_new_app_and_re_pairing_replaces(void)
{
    fresh();
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(0), SIG(0), PK(0)) == NP_PAIRING_OK, "94c: the admin");
    for (unsigned i = 1U; i < NP_PAIRING_CAPACITY; i++) {
        (void)np_pairing_add(NP_PAIRING_ROLE_USER, APP(i), NULL, PK(i));
    }
    check(count() == NP_PAIRING_CAPACITY, "94c: the table holds its capacity");
    const unsigned w = g_st.writes;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(20), NULL, PK(20)) == NP_PAIRING_ERR_FULL, "94c: a full table refuses a new app");
    check(g_st.writes == w && !listed(APP(20), NP_PAIRING_ROLE_USER), "94c: and writes nothing");

    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(3)) == NP_PAIRING_OK, "94c: a paired app re-pairs in a full table");
    check(count() == NP_PAIRING_CAPACITY, "94c: and takes no new slot");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(0), SIG(9), PK(0)) == NP_PAIRING_OK, "94c: the admin re-pairs with a new signing key");
    np_pairing_entry_t a;
    check(np_pairing_get_admin(&a) == NP_PAIRING_OK && memcmp(a.ed25519_pub, SIG(9), 32) == 0,
          "94c: its entry holds the new signing key");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(0), NULL, PK(0)) == NP_PAIRING_OK, "94c: the admin re-pairs as a user");
    check(np_pairing_get_admin(&a) == NP_PAIRING_ERR_NOT_FOUND && listed(APP(0), NP_PAIRING_ROLE_USER),
          "94c: its role is replaced, and its signing key with it");
    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 0U;
    (void)np_pairing_list(e, NP_PAIRING_CAPACITY, &n);
    check(n > 0U && memcmp(e[0].ed25519_pub, ZERO, 32) == 0, "94c: a user's entry keeps no signing key");
}

/* @verifies REQ-FWHUB-94#d */
static void test_the_table_is_persisted_and_an_absent_record_is_empty(void)
{
    two_paired();
    check(reboot() == NP_PAIRING_OK && count() == 2U, "94d: the table survives a reboot");
    check(listed(APP(1), NP_PAIRING_ROLE_ADMIN) && listed(APP(2), NP_PAIRING_ROLE_USER), "94d: with its roles");
    check(np_pairing_is_admin_signing_key(SIG(1)), "94d: and the admin's signing key");

    g_st.exists = false;
    check(reboot() == NP_PAIRING_OK && np_pairing_trusted() && count() == 0U, "94d: an absent record is an empty, trusted table");
}

/* Load `rec` as the stored record and report whether the table is trusted afterwards. */
static bool loads(const uint8_t *rec)
{
    memcpy(g_st.rec, rec, NP_PAIRING_RECORD_LEN);
    g_st.exists = true;
    return reboot() == NP_PAIRING_OK;
}

/* @verifies REQ-FWHUB-94#d */
static void test_a_record_that_cannot_be_read_trusts_nothing(void)
{
    two_paired();
    uint8_t good[NP_PAIRING_RECORD_LEN];
    memcpy(good, g_st.rec, sizeof good);
    check(loads(good), "94d: (the record as written is accepted)");

    const np_hub_status_t faults[] = { NP_HUB_ERR_STORE_IO, NP_HUB_ERR_STORE_INTEGRITY, NP_HUB_ERR_STORE_BUSY };
    for (size_t f = 0U; f < sizeof faults / sizeof faults[0]; f++) {
        g_st.read_rc = faults[f];
        const unsigned w = g_st.writes;
        np_pairing_entry_t a;
        size_t n = 99U;
        np_pairing_entry_t e[NP_PAIRING_CAPACITY];
        check(reboot() == NP_PAIRING_ERR_UNTRUSTED && !np_pairing_trusted(), "94d: a store fault leaves the table untrusted");
        check(!np_pairing_is_admin_signing_key(SIG(1)), "94d: no key matches");
        check(np_pairing_get_admin(&a) == NP_PAIRING_ERR_UNTRUSTED, "94d: get-admin refuses");
        check(np_pairing_list(e, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_ERR_UNTRUSTED && n == 0U, "94d: list refuses and lists none");
        check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(5), NULL, PK(5)) == NP_PAIRING_ERR_UNTRUSTED, "94d: no add is made");
        check(np_pairing_remove(APP(1), APP(2)) == NP_PAIRING_ERR_UNTRUSTED, "94d: no remove is made");
        check(g_st.writes == w && memcmp(g_st.rec, good, sizeof good) == 0, "94d: the record is not overwritten");
        g_st.read_rc = NP_HUB_OK;
        check(np_pairing_load() == NP_PAIRING_OK && count() == 2U, "94d: a later read that succeeds trusts it again");
    }

    /* Every content check refuses.  Each case is the good record with one thing wrong. */
    uint8_t r[NP_PAIRING_RECORD_LEN];
    uint8_t *s0 = &r[NP_PAIRING_HDR_LEN];
    uint8_t *s1 = &r[NP_PAIRING_HDR_LEN + NP_PAIRING_SLOT_LEN];
    uint8_t *s2 = &r[NP_PAIRING_HDR_LEN + 2U * NP_PAIRING_SLOT_LEN];

    memcpy(r, good, sizeof r); r[0] = 3U;
    check(!loads(r), "94d: another version is refused");
    memcpy(r, good, sizeof r); r[1] = (uint8_t)(NP_PAIRING_CAPACITY + 1U);
    check(!loads(r), "94d: a count past the capacity is refused");
    memcpy(r, good, sizeof r); r[3] = 1U;
    check(!loads(r), "94d: a reserved byte set is refused");
    memcpy(r, good, sizeof r); s1[0] = 3U;
    check(!loads(r), "94d: a role that is neither user nor admin is refused");
    memcpy(r, good, sizeof r); s1[0] = 0U;
    check(!loads(r), "94d: a used slot with no role is refused");
    memcpy(r, good, sizeof r); memset(&s1[1], 0, 32);
    check(!loads(r), "94d: an all-zero X25519 key is refused");
    memcpy(r, good, sizeof r); memset(&s0[33], 0, 32);
    check(!loads(r), "94d: an admin with no signing key is refused");
    memcpy(r, good, sizeof r); s1[33] = 1U;
    check(!loads(r), "94d: a user with a signing key is refused");
    memcpy(r, good, sizeof r); memcpy(&s1[1], &s0[1], 32);
    check(!loads(r), "94d: one app in two entries is refused");
    memcpy(r, good, sizeof r); s1[0] = (uint8_t)NP_PAIRING_ROLE_ADMIN; memcpy(&s1[33], SIG(2), 32);
    check(!loads(r), "94d: two admins are refused");
    memcpy(r, good, sizeof r); s2[40] = 1U;
    check(!loads(r), "94d: an unused slot that holds a byte is refused");
    memcpy(r, good, sizeof r); s2[80] = 1U;
    check(!loads(r), "94d: an unused slot that holds a byte in its protocol key is refused");
    check(!np_pairing_is_admin_signing_key(SIG(1)) && count() == 0U, "94d: and a refused record trusts nothing");
    check(loads(good), "94d: the good record still loads (each case failed for its own reason)");
}

/* @verifies REQ-FWHUB-94#g */
static void test_every_entry_holds_its_own_protocol_key(void)
{
    fresh();
    const unsigned w0 = g_st.writes;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, NULL) == NP_PAIRING_ERR_INVALID_ARG,
          "94g: a user with no protocol key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, ZERO) == NP_PAIRING_ERR_INVALID_ARG,
          "94g: an all-zero protocol key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), NULL) == NP_PAIRING_ERR_INVALID_ARG,
          "94g: an admin with no protocol key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), SIG(1)) == NP_PAIRING_ERR_INVALID_ARG,
          "94g: an admin whose protocol key is its reset key is refused (a protocol key never signs a reset)");
    check(g_st.writes == w0 && count() == 0U, "94g: and none of them wrote anything");

    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1)) == NP_PAIRING_OK, "94g: the admin pairs with its own protocol key");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(2)) == NP_PAIRING_OK, "94g: a user pairs with its own");
    const unsigned w1 = g_st.writes;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(2)) == NP_PAIRING_ERR_KEY_IN_USE,
          "94g: a protocol key another app holds is refused (one key, one app)");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(1)) == NP_PAIRING_ERR_KEY_IN_USE,
          "94g: so is re-pairing an app with another entry's protocol key");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, SIG(1)) == NP_PAIRING_ERR_KEY_IN_USE,
          "94g: a user whose protocol key is the admin's reset key is refused");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), PK(2), PK(1)) == NP_PAIRING_ERR_KEY_IN_USE,
          "94g: an admin re-pairing with a reset key that is a user's protocol key is refused");
    check(g_st.writes == w1 && count() == 2U, "94g: and the table is unchanged");

    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t n = 0U;
    check(np_pairing_list(e, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_OK && n == 2U
          && memcmp(e[0].proto_pub, PK(1), 32) == 0 && memcmp(e[1].proto_pub, PK(2), 32) == 0,
          "94g: each entry holds its protocol key");
    check(np_pairing_is_proto_key(PK(1)) && np_pairing_is_proto_key(PK(2)), "94g: both are paired apps' protocol keys");
    check(!np_pairing_is_proto_key(PK(3)) && !np_pairing_is_proto_key(SIG(1)) && !np_pairing_is_proto_key(APP(1)),
          "94g: an unpaired key, the admin's reset key and an X25519 key are not");
    check(!np_pairing_is_proto_key(ZERO) && !np_pairing_is_proto_key(NULL), "94g: nor an all-zero key or NULL");
    uint8_t near[NP_PAIRING_KEY_LEN];
    memcpy(near, PK(2), sizeof near); near[31] ^= 0x01U;
    check(!np_pairing_is_proto_key(near), "94g: nor a key that differs in its last byte");

    uint8_t keys[NP_PAIRING_CAPACITY][NP_PAIRING_KEY_LEN];
    n = 99U;
    check(np_pairing_proto_keys(keys, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_OK && n == 2U
          && memcmp(keys[0], PK(1), 32) == 0 && memcmp(keys[1], PK(2), 32) == 0,
          "94g: the verifier's list holds the protocol keys, in table order");
    check(np_pairing_proto_keys(keys, 1U, &n) == NP_PAIRING_ERR_INVALID_ARG && n == 0U,
          "94g: a list too short is refused, not truncated");

    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(5)) == NP_PAIRING_OK, "94g: an app re-pairs with a new protocol key");
    check(!np_pairing_is_proto_key(PK(2)) && np_pairing_is_proto_key(PK(5)), "94g: the old key no longer matches, the new one does");
    check(reboot() == NP_PAIRING_OK && np_pairing_is_proto_key(PK(5)) && !np_pairing_is_proto_key(PK(2)),
          "94g: and after a reboot");
    check(np_pairing_remove(APP(1), APP(2)) == NP_PAIRING_OK && !np_pairing_is_proto_key(PK(5)),
          "94g: a removed app's protocol key matches nothing");

    two_paired();
    uint8_t good[NP_PAIRING_RECORD_LEN];
    memcpy(good, g_st.rec, sizeof good);
    uint8_t r[NP_PAIRING_RECORD_LEN];
    uint8_t *s0 = &r[NP_PAIRING_HDR_LEN];
    uint8_t *s1 = &r[NP_PAIRING_HDR_LEN + NP_PAIRING_SLOT_LEN];
    memcpy(r, good, sizeof r); memset(&s1[65], 0, 32);
    check(!loads(r), "94g: a stored entry with an all-zero protocol key is refused");
    memcpy(r, good, sizeof r); memcpy(&s1[65], &s0[65], 32);
    check(!loads(r), "94g: two stored entries with one protocol key are refused");
    memcpy(r, good, sizeof r); memcpy(&s0[65], &s0[33], 32);
    check(!loads(r), "94g: a stored admin whose protocol key is its reset key is refused");
    memcpy(r, good, sizeof r); memcpy(&s1[65], &s0[33], 32);
    check(!loads(r), "94g: a stored user whose protocol key is the admin's reset key is refused");
    check(!np_pairing_is_proto_key(PK(1)) && !np_pairing_trusted(), "94g: and a refused record trusts no protocol key");
    check(loads(good) && np_pairing_is_proto_key(PK(1)) && np_pairing_is_proto_key(PK(2)),
          "94g: the good record still loads");
    g_st.read_rc = NP_HUB_ERR_STORE_IO;
    (void)reboot();
    check(!np_pairing_is_proto_key(PK(1)), "94g: an untrusted table matches no protocol key");
    n = 99U;
    check(np_pairing_proto_keys(keys, NP_PAIRING_CAPACITY, &n) == NP_PAIRING_ERR_UNTRUSTED && n == 0U,
          "94g: and lists none");
}

/* @verifies REQ-FWHUB-94#h */
static void test_the_record_is_version_2_and_version_1_is_refused(void)
{
    two_paired();
    check(g_st.rec[0] == 2U && NP_PAIRING_RECORD_LEN == 780U && NP_PAIRING_SLOT_LEN == 97U,
          "94h: the record written is version 2, 780 bytes, 97-byte slots");

    /* A version-1 record as the firmware before OI-FWHUB-49 wrote it: 65-byte slots, no protocol
     * key, the rest of the 780 bytes zero.  It is refused like any unknown version. */
    uint8_t v1[NP_PAIRING_RECORD_LEN];
    memset(v1, 0, sizeof v1);
    v1[0] = 1U;
    v1[1] = 1U;
    v1[NP_PAIRING_HDR_LEN] = (uint8_t)NP_PAIRING_ROLE_ADMIN;
    memcpy(&v1[NP_PAIRING_HDR_LEN + 1U], APP(1), 32);
    memcpy(&v1[NP_PAIRING_HDR_LEN + 33U], SIG(1), 32);
    check(!loads(v1) && !np_pairing_trusted(), "94h: a version-1 record is refused, and the table is untrusted");
    check(!np_pairing_is_admin_signing_key(SIG(1)) && count() == 0U, "94h: it trusts no entry, the admin's included");
    check(np_pairing_clear_all() == NP_PAIRING_OK && g_st.rec[0] == 2U && count() == 0U,
          "94h: the physical reset writes an empty version-2 record over it");
}

/* @verifies REQ-FWHUB-94#e */
static void test_a_change_the_store_refuses_trusts_nothing(void)
{
    two_paired();
    g_st.write_rc = NP_HUB_ERR_STORE_IO;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(3)) == NP_PAIRING_ERR_STORE, "94e: a refused write is reported");
    check(!np_pairing_trusted() && !np_pairing_is_admin_signing_key(SIG(1)) && count() == 0U,
          "94e: and leaves no entry trusted, the admin's included");
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(3)) == NP_PAIRING_ERR_UNTRUSTED, "94e: nothing more is changed");
    g_st.write_rc = NP_HUB_OK;
    check(np_pairing_load() == NP_PAIRING_OK && count() == 2U && !listed(APP(3), NP_PAIRING_ROLE_USER),
          "94e: until the record is read again, which holds what the store kept");

    g_st.write_rc = NP_HUB_ERR_STORE_IO;
    check(np_pairing_remove(APP(1), APP(2)) == NP_PAIRING_ERR_STORE && !np_pairing_trusted(),
          "94e: a removal the store refuses leaves the table untrusted too");
    g_st.write_rc = NP_HUB_OK;
    check(np_pairing_load() == NP_PAIRING_OK && listed(APP(2), NP_PAIRING_ROLE_USER),
          "94e: and the reread table still holds the entry, so the requester was told it failed");

    /* The table loaded empty (the store reports an unmounted Config as an absent record), and the
     * medium turns out to hold an admin: no change is written over it. */
    two_paired();
    uint8_t held[NP_PAIRING_RECORD_LEN];
    memcpy(held, g_st.rec, sizeof held);
    g_st.exists = false;
    check(reboot() == NP_PAIRING_OK && count() == 0U, "94e: (the table loads empty while the record reads as absent)");
    g_st.exists = true;
    const unsigned w = g_st.writes;
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(7), SIG(7), PK(7)) == NP_PAIRING_ERR_UNTRUSTED,
          "94e: a change over a record that is not the table's is refused");
    check(g_st.writes == w && memcmp(g_st.rec, held, sizeof held) == 0, "94e: the stored admin is not overwritten");
    check(!np_pairing_trusted(), "94e: and the table is untrusted until it is read again");
    check(np_pairing_load() == NP_PAIRING_OK && np_pairing_is_admin_signing_key(SIG(1)), "94e: the reread finds the admin");
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(7), SIG(7), PK(7)) == NP_PAIRING_ERR_ADMIN_EXISTS,
          "94e: so the second admin is refused on the rule, as it should have been");
}

/*
 * Every encoding of every point of order dividing 8 (np_ed25519_small_order_vectors.h; np_crypto_tests checks each one
 * against Monocypher) is refused as the admin's signing key, by an add and in a stored record.
 */
/* @verifies REQ-FWHUB-94#f */
static void test_a_small_order_signing_key_is_refused(void)
{
    char msg[160];
    uint8_t k[NP_PAIRING_KEY_LEN];

    two_paired();
    uint8_t good[NP_PAIRING_RECORD_LEN];
    memcpy(good, g_st.rec, sizeof good);
    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK,
          "(the admin leaves, so the adds below test the key and not the one-admin rule)");
    const unsigned w = g_st.writes;
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        (void)snprintf(msg, sizeof msg, "94f: a new admin whose signing key is %s is refused", np_small_order_name(n));
        check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(3), k, PK(3)) == NP_PAIRING_ERR_INVALID_ARG, msg);
        (void)snprintf(msg, sizeof msg, "94f: a user re-pairing as admin with %s is refused", np_small_order_name(n));
        check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(2), k, PK(2)) == NP_PAIRING_ERR_INVALID_ARG, msg);
    }
    np_pairing_entry_t a;
    check(g_st.writes == w && np_pairing_get_admin(&a) == NP_PAIRING_ERR_NOT_FOUND && count() == 1U
          && listed(APP(2), NP_PAIRING_ROLE_USER), "94f: no refused add wrote or changed anything");

    /* The refusal is the list, not a looser rule: a key one bit from the identity is an ordinary key. */
    np_small_order_key(2U, k);
    k[15] ^= 0x10U;
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(3), k, PK(3)) == NP_PAIRING_OK && np_pairing_is_admin_signing_key(k),
          "94f: a key one bit from the identity pairs as the admin's");

    /* A stored record holding one is refused too: this firmware never writes one. */
    uint8_t r[NP_PAIRING_RECORD_LEN];
    uint8_t *s0 = &r[NP_PAIRING_HDR_LEN];
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        memcpy(r, good, sizeof r);
        np_small_order_key(n, &s0[1U + NP_PAIRING_KEY_LEN]);
        (void)snprintf(msg, sizeof msg, "94f: a record whose admin signing key is %s is refused, and trusts nothing",
                       np_small_order_name(n));
        check(!loads(r) && !np_pairing_trusted() && !np_pairing_is_admin_signing_key(&s0[1U + NP_PAIRING_KEY_LEN]), msg);
    }
    check(loads(good) && np_pairing_is_admin_signing_key(SIG(1)),
          "94f: the good record still loads (each case failed for its own reason)");
}

/* ── REQ-FWHUB-95 ────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-95#a */
static void test_an_app_not_in_the_table_removes_nothing(void)
{
    two_paired();
    const unsigned w = g_st.writes;
    check(np_pairing_remove(APP(9), APP(2)) == NP_PAIRING_ERR_NOT_PAIRED, "95a: an unpaired requester is refused");
    check(np_pairing_remove(APP(9), APP(9)) == NP_PAIRING_ERR_NOT_PAIRED, "95a: even for itself");
    check(np_pairing_remove(NULL, APP(2)) == NP_PAIRING_ERR_INVALID_ARG, "95a: no requester is refused");
    check(np_pairing_remove(ZERO, APP(2)) == NP_PAIRING_ERR_INVALID_ARG, "95a: an all-zero requester is refused");
    check(g_st.writes == w && count() == 2U, "95a: nothing was written or removed");
}

/* @verifies REQ-FWHUB-95#b */
static void test_the_admin_removes_any_entry(void)
{
    two_paired();
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(3));
    check(np_pairing_remove(APP(1), APP(2)) == NP_PAIRING_OK, "95b: the admin removes a user");
    check(count() == 2U && !listed(APP(2), NP_PAIRING_ROLE_USER) && listed(APP(3), NP_PAIRING_ROLE_USER),
          "95b: only that user is gone");
    check(np_pairing_remove(APP(1), APP(9)) == NP_PAIRING_ERR_NOT_FOUND, "95b: an entry that is not there is reported");
    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK, "95b: the admin removes itself");
    np_pairing_entry_t a;
    check(np_pairing_get_admin(&a) == NP_PAIRING_ERR_NOT_FOUND && count() == 1U, "95b: and the helmet has no admin");
    check(reboot() == NP_PAIRING_OK && count() == 1U && listed(APP(3), NP_PAIRING_ROLE_USER), "95b: the removals were persisted");
}

/* @verifies REQ-FWHUB-95#c */
static void test_a_user_removes_only_itself(void)
{
    two_paired();
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, PK(3));
    const unsigned w = g_st.writes;
    check(np_pairing_remove(APP(2), APP(3)) == NP_PAIRING_ERR_NOT_PERMITTED, "95c: a user may not remove another user");
    check(np_pairing_remove(APP(2), APP(1)) == NP_PAIRING_ERR_NOT_PERMITTED, "95c: or the admin");
    check(np_pairing_remove(APP(2), APP(9)) == NP_PAIRING_ERR_NOT_PERMITTED, "95c: or an app that is not there");
    check(g_st.writes == w && count() == 3U, "95c: nothing was removed");
    check(np_pairing_remove(APP(2), APP(2)) == NP_PAIRING_OK, "95c: a user removes itself");
    check(count() == 2U && !listed(APP(2), NP_PAIRING_ROLE_USER) && np_pairing_is_admin_signing_key(SIG(1)),
          "95c: only it is gone");
}

/* @verifies REQ-FWHUB-95#d */
static void test_a_physical_reset_clears_every_entry(void)
{
    two_paired();
    check(np_pairing_clear_all() == NP_PAIRING_OK && count() == 0U && np_pairing_trusted(), "95d: clear-all leaves an empty, trusted table");
    check(reboot() == NP_PAIRING_OK && count() == 0U, "95d: and it is persisted");

    two_paired();
    memset(&g_st.rec[1], 0xEE, 1);     /* damage the record: the table is untrusted */
    check(reboot() == NP_PAIRING_ERR_UNTRUSTED, "95d: (a damaged record)");
    check(np_pairing_clear_all() == NP_PAIRING_OK && np_pairing_trusted() && count() == 0U,
          "95d: clear-all is the one change made over an untrusted record");
    check(reboot() == NP_PAIRING_OK && count() == 0U, "95d: and the record now reads as empty");

    two_paired();
    g_st.write_rc = NP_HUB_ERR_STORE_IO;
    check(np_pairing_clear_all() == NP_PAIRING_ERR_STORE && !np_pairing_trusted()
          && !np_pairing_is_admin_signing_key(SIG(1)), "95d: a clear the store refuses leaves nothing trusted");
}

/* ── REQ-FWHUB-96 ────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-96#a */
static void test_only_the_admin_signing_key_matches(void)
{
    fresh();
    check(!np_pairing_is_admin_signing_key(SIG(1)), "96a: no admin, no match");
    (void)np_pairing_add(NP_PAIRING_ROLE_USER, APP(2), NULL, PK(2));
    check(!np_pairing_is_admin_signing_key(ZERO), "96a: an all-zero key never matches (a user's empty signing key is zero)");
    (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1));
    check(np_pairing_is_admin_signing_key(SIG(1)), "96a: the admin's signing key matches");
    check(!np_pairing_is_admin_signing_key(APP(1)), "96a: the admin's X25519 key does not");
    check(!np_pairing_is_admin_signing_key(APP(2)), "96a: a user's key does not");
    check(!np_pairing_is_admin_signing_key(SIG(2)), "96a: another signing key does not");
    check(!np_pairing_is_admin_signing_key(ZERO), "96a: an all-zero key does not");
    check(!np_pairing_is_admin_signing_key(NULL), "96a: NULL does not");
    uint8_t near[NP_PAIRING_KEY_LEN];
    memcpy(near, SIG(1), sizeof near); near[31] ^= 0x01U;
    check(!np_pairing_is_admin_signing_key(near), "96a: a key that differs in its last byte does not");
    memcpy(near, SIG(1), sizeof near); near[0] ^= 0x80U;
    check(!np_pairing_is_admin_signing_key(near), "96a: nor one that differs in its first");
    g_st.read_rc = NP_HUB_ERR_STORE_IO;
    (void)reboot();
    check(!np_pairing_is_admin_signing_key(SIG(1)), "96a: an untrusted table matches nothing");
}

/* @verifies REQ-FWHUB-96#b */
static void test_a_replaced_admin_key_no_longer_matches(void)
{
    fresh();
    (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1));
    check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(2), PK(1)) == NP_PAIRING_OK, "96b: the admin re-pairs with a new key");
    check(!np_pairing_is_admin_signing_key(SIG(1)) && np_pairing_is_admin_signing_key(SIG(2)),
          "96b: the old key no longer matches, the new one does");
    check(reboot() == NP_PAIRING_OK && !np_pairing_is_admin_signing_key(SIG(1)) && np_pairing_is_admin_signing_key(SIG(2)),
          "96b: and after a reboot");
    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK && !np_pairing_is_admin_signing_key(SIG(2)),
          "96b: a removed admin's key matches nothing");
}

/*
 * No key of small order is ever the owner's, so none passes the reset verifier's step 4.  The lookup refuses one
 * itself as well; since the table never holds one (REQ-FWHUB-94 (f)), no test through this API can tell that second
 * line from the first.
 */
/* @verifies REQ-FWHUB-96#d */
static void test_no_small_order_key_matches(void)
{
    char msg[160];
    uint8_t k[NP_PAIRING_KEY_LEN];
    np_pairing_entry_t a;

    fresh();
    (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), PK(1));
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        (void)snprintf(msg, sizeof msg, "96d: %s does not match a paired owner's key", np_small_order_name(n));
        check(!np_pairing_is_admin_signing_key(k), msg);
    }
    check(np_pairing_remove(APP(1), APP(1)) == NP_PAIRING_OK, "(the owner leaves: the admin slot is open)");
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        (void)np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), k, PK(1));
        (void)snprintf(msg, sizeof msg, "96d: after an attempt to pair it as the owner's, %s matches nothing",
                       np_small_order_name(n));
        check(!np_pairing_is_admin_signing_key(k) && np_pairing_get_admin(&a) == NP_PAIRING_ERR_NOT_FOUND, msg);
    }
    check(reboot() == NP_PAIRING_OK && count() == 0U, "96d: and none was persisted");
}

/*
 * The same list is refused as an app's protocol key, for either role, by an add and in a stored record: under such a
 * key anyone could sign a protocol (REQ-FWHUB-76 (b)).
 */
/* @verifies REQ-FWHUB-94#g */
static void test_a_small_order_protocol_key_is_refused(void)
{
    char msg[160];
    uint8_t k[NP_PAIRING_KEY_LEN];
    uint8_t good[NP_PAIRING_RECORD_LEN];
    uint8_t r[NP_PAIRING_RECORD_LEN];

    two_paired();
    memcpy(good, g_st.rec, sizeof good);
    const unsigned w = g_st.writes;
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        np_small_order_key(n, k);
        (void)snprintf(msg, sizeof msg, "94g: a new user whose protocol key is %s is refused", np_small_order_name(n));
        check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, k) == NP_PAIRING_ERR_INVALID_ARG, msg);
        (void)snprintf(msg, sizeof msg, "94g: the admin re-pairing with protocol key %s is refused", np_small_order_name(n));
        check(np_pairing_add(NP_PAIRING_ROLE_ADMIN, APP(1), SIG(1), k) == NP_PAIRING_ERR_INVALID_ARG, msg);
    }
    check(g_st.writes == w && count() == 2U && np_pairing_is_proto_key(PK(1)) && np_pairing_is_proto_key(PK(2)),
          "94g: no refused add wrote or changed anything");
    np_small_order_key(2U, k);
    k[15] ^= 0x10U;
    check(np_pairing_add(NP_PAIRING_ROLE_USER, APP(3), NULL, k) == NP_PAIRING_OK && np_pairing_is_proto_key(k),
          "94g: a key one bit from the identity is an ordinary protocol key");

    uint8_t *pk1 = &r[NP_PAIRING_HDR_LEN + NP_PAIRING_SLOT_LEN + 1U + 2U * NP_PAIRING_KEY_LEN];   /* the second entry's */
    for (unsigned n = 0U; n < NP_SMALL_ORDER_KEY_COUNT; n++) {
        memcpy(r, good, sizeof r);
        np_small_order_key(n, pk1);
        (void)snprintf(msg, sizeof msg, "94g: a record holding protocol key %s is refused, and trusts nothing", np_small_order_name(n));
        check(!loads(r) && !np_pairing_trusted(), msg);
    }
    check(loads(good), "94g: the good record still loads (each case failed for its own reason)");
}

int main(void)
{
    printf("np_pairing_table_tests — NP-FW-HUB-001 §2.6 (REQ-FWHUB-94, -95, -96)\n");
    test_an_entry_holds_a_role_and_its_keys();
    test_at_most_one_admin();
    test_a_full_table_refuses_a_new_app_and_re_pairing_replaces();
    test_the_table_is_persisted_and_an_absent_record_is_empty();
    test_a_record_that_cannot_be_read_trusts_nothing();
    test_a_change_the_store_refuses_trusts_nothing();
    test_every_entry_holds_its_own_protocol_key();
    test_the_record_is_version_2_and_version_1_is_refused();
    test_a_small_order_signing_key_is_refused();
    test_a_small_order_protocol_key_is_refused();
    test_an_app_not_in_the_table_removes_nothing();
    test_the_admin_removes_any_entry();
    test_a_user_removes_only_itself();
    test_a_physical_reset_clears_every_entry();
    test_only_the_admin_signing_key_matches();
    test_a_replaced_admin_key_no_longer_matches();
    test_no_small_order_key_matches();
    if (g_failures == 0) {
        printf("PASS\n");
    } else {
        printf("%d FAILURE(S)\n", g_failures);
    }
    return g_failures;
}

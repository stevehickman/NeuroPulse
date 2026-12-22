/*
 * NeurOne Hub Control Program — the pairing table of the OI-SIMFW-71 secure channel
 * Document: NP-FW-HUB-001 §2.6 (REQ-FWHUB-94, REQ-FWHUB-95, REQ-FWHUB-96)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_pairing_table.h.
 */

#include "np_pairing_table.h"

#include <string.h>

#include "np_cfg_store.h"
#include "np_crypto.h"          /* np_ed25519_pubkey_is_small_order: the admin signing key and the protocol keys (REQ-FWHUB-94 (f), (g)) */

_Static_assert(NP_PAIRING_RECORD_LEN == 780U, "the record layout in np_pairing_table.h");
_Static_assert(NP_PAIRING_CAPACITY == NP_PROTO_KEY_CAPACITY,
               "the safety MCU holds one protocol key per paired app (np_shared_constants.h)");
_Static_assert(NP_PAIRING_RECORD_LEN <= NP_CFG_REPLICA_TABLE_MAX_PAYLOAD,
               "the store admits NP_CFG_FILE_PAIRING up to its table limit");

typedef struct {
    np_pairing_entry_t e[NP_PAIRING_CAPACITY];
    size_t             n;
} table_t;

static table_t s_t;
static bool    s_trusted;   /* false until a load succeeds, and again after a failed write */

/* ── Helpers ─────────────────────────────────────────────────────────────────── */

static bool key_zero(const uint8_t *k)
{
    uint8_t acc = 0U;
    for (size_t i = 0U; i < NP_PAIRING_KEY_LEN; i++) {
        acc |= k[i];
    }
    return acc == 0U;
}

/* Equal, with no early exit: the time does not depend on where the keys differ. */
static bool key_eq_ct(const uint8_t *a, const uint8_t *b)
{
    uint8_t diff = 0U;
    for (size_t i = 0U; i < NP_PAIRING_KEY_LEN; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0U;
}

static void untrust(void)
{
    memset(&s_t, 0, sizeof s_t);
    s_trusted = false;
}

/* Index of the entry other than `skip` whose protocol key is `k`, or -1. */
static int find_proto(const table_t *t, const uint8_t *k, int skip)
{
    for (size_t i = 0U; i < t->n; i++) {
        if ((int)i != skip && key_eq_ct(t->e[i].proto_pub, k)) {
            return (int)i;
        }
    }
    return -1;
}

/* Index of the entry for `x`, or -1. */
static int find(const table_t *t, const uint8_t *x)
{
    for (size_t i = 0U; i < t->n; i++) {
        if (key_eq_ct(t->e[i].x25519_pub, x)) {
            return (int)i;
        }
    }
    return -1;
}

static int find_admin(const table_t *t)
{
    for (size_t i = 0U; i < t->n; i++) {
        if (t->e[i].role == NP_PAIRING_ROLE_ADMIN) {
            return (int)i;
        }
    }
    return -1;
}

/* ── The record ──────────────────────────────────────────────────────────────── */

static void encode(const table_t *t, uint8_t *rec)
{
    memset(rec, 0, NP_PAIRING_RECORD_LEN);
    rec[0] = (uint8_t)NP_PAIRING_RECORD_VERSION;
    rec[1] = (uint8_t)t->n;
    for (size_t i = 0U; i < t->n; i++) {
        uint8_t *s = &rec[NP_PAIRING_HDR_LEN + i * NP_PAIRING_SLOT_LEN];
        s[0] = (uint8_t)t->e[i].role;
        memcpy(&s[1], t->e[i].x25519_pub, NP_PAIRING_KEY_LEN);
        memcpy(&s[1U + NP_PAIRING_KEY_LEN], t->e[i].ed25519_pub, NP_PAIRING_KEY_LEN);
        memcpy(&s[1U + 2U * NP_PAIRING_KEY_LEN], t->e[i].proto_pub, NP_PAIRING_KEY_LEN);
    }
}

/* Every content check (REQ-FWHUB-94 (d), (f), (g), (h)).  Anything this firmware would not have written is
 * refused, a version-1 record included. */
static bool decode(const uint8_t *rec, table_t *t)
{
    memset(t, 0, sizeof *t);
    if (rec[0] != (uint8_t)NP_PAIRING_RECORD_VERSION || rec[1] > NP_PAIRING_CAPACITY
        || rec[2] != 0U || rec[3] != 0U) {
        return false;
    }
    const size_t n = rec[1];
    size_t admins = 0U;
    for (size_t i = 0U; i < NP_PAIRING_CAPACITY; i++) {
        const uint8_t *s = &rec[NP_PAIRING_HDR_LEN + i * NP_PAIRING_SLOT_LEN];
        const uint8_t *x = &s[1];
        const uint8_t *ed = &s[1U + NP_PAIRING_KEY_LEN];
        const uint8_t *pk = &s[1U + 2U * NP_PAIRING_KEY_LEN];
        if (i >= n) {
            if (s[0] != 0U || !key_zero(x) || !key_zero(ed) || !key_zero(pk)) {
                return false;   /* an unused slot holds nothing */
            }
            continue;
        }
        if (key_zero(x) || np_ed25519_pubkey_is_small_order(pk)) {
            return false;       /* every entry holds an app key and a protocol key; the all-zero key is of small order */
        }
        if (s[0] == (uint8_t)NP_PAIRING_ROLE_ADMIN) {
            if (np_ed25519_pubkey_is_small_order(ed) || key_eq_ct(ed, pk)) {
                return false;   /* the all-zero key is one of small order; the protocol key is never the reset key */
            }
            admins++;
        } else if (s[0] == (uint8_t)NP_PAIRING_ROLE_USER) {
            if (!key_zero(ed)) {
                return false;
            }
        } else {
            return false;
        }
        if (find(t, x) >= 0 || find_proto(t, pk, -1) >= 0) {
            return false;       /* one entry per app, one protocol key per entry */
        }
        t->e[i].role = (np_pairing_role_t)s[0];
        memcpy(t->e[i].x25519_pub, x, NP_PAIRING_KEY_LEN);
        memcpy(t->e[i].ed25519_pub, ed, NP_PAIRING_KEY_LEN);
        memcpy(t->e[i].proto_pub, pk, NP_PAIRING_KEY_LEN);
        t->n = i + 1U;
    }
    if (admins > 1U) {
        return false;
    }
    const int a = find_admin(t);
    return a < 0 || find_proto(t, t->e[a].ed25519_pub, -1) < 0;   /* no protocol key is the reset key */
}

/* True when the stored record holds the table in RAM: read just before a change, so a change is
 * never built on a table the medium does not hold.  The store reports an unmounted partition as
 * an absent record (np_cfg_store.c, ensure_usable()), so a table loaded empty before Config could
 * be mounted would otherwise be written over the entries a later mount shows. */
static bool stored_matches(void)
{
    uint8_t now[NP_PAIRING_RECORD_LEN];
    uint8_t mine[NP_PAIRING_RECORD_LEN];
    const np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_PAIRING, now, sizeof now);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        return s_t.n == 0U;
    }
    if (st != NP_HUB_OK) {
        return false;
    }
    encode(&s_t, mine);
    return memcmp(now, mine, sizeof now) == 0;
}

/* Persist `next`, then make it the table (REQ-FWHUB-94 (e)).  A change to an entry is made only
 * over the record the table was read from; `over_any` (clear-all) skips that check, because it
 * keeps nothing.  A refused write leaves the table untrusted: one copy of the replicated record
 * may have landed. */
static np_pairing_status_t commit(const table_t *next, bool over_any)
{
    uint8_t rec[NP_PAIRING_RECORD_LEN];
    if (!over_any && !stored_matches()) {
        untrust();
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    encode(next, rec);
    if (np_cfg_store_replicated_write(NP_CFG_FILE_PAIRING, rec, sizeof rec) != NP_HUB_OK) {
        untrust();
        return NP_PAIRING_ERR_STORE;
    }
    s_t = *next;
    s_trusted = true;
    return NP_PAIRING_OK;
}

/* ── API ─────────────────────────────────────────────────────────────────────── */

void np_pairing_init(void)
{
    untrust();
}

np_pairing_status_t np_pairing_load(void)
{
    uint8_t rec[NP_PAIRING_RECORD_LEN];
    table_t t;
    const np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_PAIRING, rec, sizeof rec);

    if (st == NP_HUB_ERR_NOT_PRESENT) {
        memset(&s_t, 0, sizeof s_t);   /* never written, or erased by a factory reset: empty */
        s_trusted = true;
        return NP_PAIRING_OK;
    }
    if (st != NP_HUB_OK || !decode(rec, &t)) {
        untrust();                     /* unreadable or refused: no entry is trusted */
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    s_t = t;
    s_trusted = true;
    return NP_PAIRING_OK;
}

bool np_pairing_trusted(void)
{
    return s_trusted;
}

bool np_pairing_is_admin_signing_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    if (key == NULL || !s_trusted || np_ed25519_pubkey_is_small_order(key)) {
        return false;
    }
    const int a = find_admin(&s_t);
    if (a < 0) {
        return false;
    }
    return key_eq_ct(s_t.e[a].ed25519_pub, key);
}

bool np_pairing_is_proto_key(const uint8_t key[NP_PAIRING_KEY_LEN])
{
    if (key == NULL || !s_trusted || key_zero(key)) {
        return false;
    }
    bool hit = false;
    for (size_t i = 0U; i < s_t.n; i++) {
        hit = key_eq_ct(s_t.e[i].proto_pub, key) || hit;   /* every entry, no early exit */
    }
    return hit;
}

np_pairing_status_t np_pairing_proto_keys(uint8_t out[][NP_PAIRING_KEY_LEN], size_t cap,
                                          size_t *count)
{
    if (count == NULL) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    *count = 0U;
    if (!s_trusted) {
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    if (s_t.n > 0U && (out == NULL || cap < s_t.n)) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    for (size_t i = 0U; i < s_t.n; i++) {
        memcpy(out[i], s_t.e[i].proto_pub, NP_PAIRING_KEY_LEN);
    }
    *count = s_t.n;
    return NP_PAIRING_OK;
}

np_pairing_status_t np_pairing_get_admin(np_pairing_entry_t *out)
{
    if (out == NULL) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    if (!s_trusted) {
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    const int a = find_admin(&s_t);
    if (a < 0) {
        return NP_PAIRING_ERR_NOT_FOUND;
    }
    *out = s_t.e[a];
    return NP_PAIRING_OK;
}

np_pairing_status_t np_pairing_list(np_pairing_entry_t *out, size_t cap, size_t *count)
{
    if (count == NULL) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    *count = 0U;
    if (!s_trusted) {
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    if (s_t.n > 0U && (out == NULL || cap < s_t.n)) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    for (size_t i = 0U; i < s_t.n; i++) {
        out[i] = s_t.e[i];
    }
    *count = s_t.n;
    return NP_PAIRING_OK;
}

np_pairing_status_t np_pairing_add(np_pairing_role_t role,
                                   const uint8_t x25519_pub[NP_PAIRING_KEY_LEN],
                                   const uint8_t ed25519_pub[NP_PAIRING_KEY_LEN],
                                   const uint8_t proto_pub[NP_PAIRING_KEY_LEN])
{
    if (x25519_pub == NULL || key_zero(x25519_pub) || proto_pub == NULL
        || np_ed25519_pubkey_is_small_order(proto_pub)) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    if (role == NP_PAIRING_ROLE_ADMIN) {
        if (ed25519_pub == NULL || np_ed25519_pubkey_is_small_order(ed25519_pub) || key_eq_ct(ed25519_pub, proto_pub)) {
            return NP_PAIRING_ERR_INVALID_ARG;   /* a protocol key never signs a reset */
        }
    } else if (role == NP_PAIRING_ROLE_USER) {
        if (ed25519_pub != NULL) {
            return NP_PAIRING_ERR_INVALID_ARG;   /* a user signs nothing */
        }
    } else {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    if (!s_trusted) {
        return NP_PAIRING_ERR_UNTRUSTED;
    }

    table_t next = s_t;
    const int at = find(&next, x25519_pub);
    const int admin = find_admin(&next);
    if (role == NP_PAIRING_ROLE_ADMIN && admin >= 0 && admin != at) {
        return NP_PAIRING_ERR_ADMIN_EXISTS;
    }
    if (find_proto(&next, proto_pub, at) >= 0) {
        return NP_PAIRING_ERR_KEY_IN_USE;        /* one protocol key, one app */
    }
    /* A key that signs protocols never signs a reset, whoever holds it: no protocol key may be the admin's reset key,
     * and an admin's reset key may be no other entry's protocol key. */
    if (admin >= 0 && admin != at && key_eq_ct(next.e[admin].ed25519_pub, proto_pub)) {
        return NP_PAIRING_ERR_KEY_IN_USE;
    }
    if (role == NP_PAIRING_ROLE_ADMIN && find_proto(&next, ed25519_pub, at) >= 0) {
        return NP_PAIRING_ERR_KEY_IN_USE;
    }
    size_t i;
    if (at >= 0) {
        i = (size_t)at;                          /* re-pairing: replace in place */
    } else {
        if (next.n >= NP_PAIRING_CAPACITY) {
            return NP_PAIRING_ERR_FULL;
        }
        i = next.n++;
    }
    next.e[i].role = role;
    memcpy(next.e[i].x25519_pub, x25519_pub, NP_PAIRING_KEY_LEN);
    if (role == NP_PAIRING_ROLE_ADMIN) {
        memcpy(next.e[i].ed25519_pub, ed25519_pub, NP_PAIRING_KEY_LEN);
    } else {
        memset(next.e[i].ed25519_pub, 0, NP_PAIRING_KEY_LEN);
    }
    memcpy(next.e[i].proto_pub, proto_pub, NP_PAIRING_KEY_LEN);
    return commit(&next, false);
}

np_pairing_status_t np_pairing_remove(const uint8_t requester[NP_PAIRING_KEY_LEN],
                                      const uint8_t target[NP_PAIRING_KEY_LEN])
{
    if (requester == NULL || target == NULL || key_zero(requester) || key_zero(target)) {
        return NP_PAIRING_ERR_INVALID_ARG;
    }
    if (!s_trusted) {
        return NP_PAIRING_ERR_UNTRUSTED;
    }
    const int r = find(&s_t, requester);
    if (r < 0) {
        return NP_PAIRING_ERR_NOT_PAIRED;
    }
    const int t = find(&s_t, target);
    if (s_t.e[r].role != NP_PAIRING_ROLE_ADMIN && t != r) {
        return NP_PAIRING_ERR_NOT_PERMITTED;     /* a user removes only itself */
    }
    if (t < 0) {
        return NP_PAIRING_ERR_NOT_FOUND;
    }

    table_t next = s_t;
    for (size_t i = (size_t)t; i + 1U < next.n; i++) {
        next.e[i] = next.e[i + 1U];
    }
    next.n--;
    memset(&next.e[next.n], 0, sizeof next.e[next.n]);
    return commit(&next, false);
}

np_pairing_status_t np_pairing_clear_all(void)
{
    table_t empty;
    memset(&empty, 0, sizeof empty);
    return commit(&empty, true);
}

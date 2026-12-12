/*
 * NeurOne Hub Control Program — the pairing table of the OI-SIMFW-71 secure channel
 * Document: NP-FW-HUB-001 §2.6 (REQ-FWHUB-94, REQ-FWHUB-95, REQ-FWHUB-96), §4.7.3;
 *           NP-SIM-FW-001 OI-SIMFW-71; docs/human-input/oi-simfw-71-secure-channel-design.md
 *           §4.2, §7, §14 (Q8 and the addendum of 2026-11-26)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * The hub's list of the apps paired with it, each with a role.  It is the TABLE ONLY: the
 * pairing that fills it (SPAKE2 on the printed code, stage 2 of the design), the session
 * handshake that would look an app up in it (Noise IK, stage 3) and the record layer are not
 * built, and nothing on any wire adds an entry.  On a device the table therefore stays empty,
 * and nothing trusts an entry.
 *
 * ── What an entry is ─────────────────────────────────────────────────────────
 *   role         admin or user (§14 Q8).  The admin is the warranty owner's pairing (§14
 *                addendum; NP-FW-HUB-001 §4.7.3).
 *   x25519_pub   the app's X25519 static public key, 32 bytes (§4.2).  It is the only
 *                identity the hub has for an app, so it is what "the same app" means here:
 *                re-pairing an app that presents the same key replaces its entry.
 *   ed25519_pub  the admin's Ed25519 signing public key, 32 bytes, sent inside the SPAKE2
 *                channel at pairing (§4.7.3).  It verifies the owner's factory-reset blob.
 *                Never one of small order (np_crypto.h, np_ed25519_pubkey_is_small_order):
 *                anyone can sign anything under such a key (REQ-FWHUB-94 (f)).
 *                All zero for a user, which signs nothing.
 *
 * ── The rules (§14 Q8) ───────────────────────────────────────────────────────
 *   - At most NP_PAIRING_CAPACITY entries; a full table refuses a new app.
 *   - At most one admin.  A second admin is refused while one is paired: replacing the
 *     admin with a different app takes the admin removing itself or a physical reset.
 *   - Re-pairing an app replaces its entry, its role and, for the admin, its signing key,
 *     so an admin key that was replaced no longer matches (§4.7.3).
 *   - The admin may remove any entry; a user may remove only itself.
 *   - A physical reset clears all (np_pairing_clear_all(); which action calls it is not
 *     built, see NP-FW-HUB-001 §2.6).  A factory reset leaves no entry without a step of its
 *     own: the record lives in Config, which R-7 zeroes (NP-FW-EMMC-002 §B.3).
 *
 * ── Fail closed ──────────────────────────────────────────────────────────────
 * The table is trusted only after its record was read and passed every content check, or
 * was found absent (an absent record is an empty table).  A record that could not be read,
 * or that was refused, leaves the table UNTRUSTED: no key matches, list and get-admin
 * refuse, and no add or remove is made (the record is not overwritten) until a later
 * np_pairing_load() succeeds.  A write the store refuses also leaves the table untrusted:
 * a replicated write that failed may still have landed one copy, so only a read says what
 * the record now holds.  Before any add or remove the record is read again and must hold the
 * table in RAM, or the change is refused and the table becomes untrusted: the store reports an
 * unmounted Config partition as an absent record, so a table that loaded empty before Config
 * could be mounted (no block device is bound yet, #340) is never written over entries a later
 * mount shows.  np_pairing_clear_all() is the one change made over an untrusted table, or any
 * record, because it keeps nothing.
 *
 * ── Persistence ──────────────────────────────────────────────────────────────
 * One REPLICATED Config record, NP_CFG_FILE_PAIRING (np_cfg_store.h), replaced whole on
 * every change, so a power loss leaves the old table or the new one.  Layout, 524 bytes:
 *   [0]      version, 1
 *   [1]      count, 0..NP_PAIRING_CAPACITY
 *   [2..3]   reserved, zero
 *   [4..]    NP_PAIRING_CAPACITY slots of 65 bytes: role (1), x25519_pub (32),
 *            ed25519_pub (32).  Slots at and after `count` are all zero.
 * The record holds public keys and roles: nothing about a person (CLAUDE.md §5.1), and no
 * secret, so it needs neither the UHDR partition nor zeroisation.
 *
 * ── What is not cryptography here ────────────────────────────────────────────
 * The table stores and compares public keys.  It hashes, signs, verifies and derives
 * nothing (CLAUDE.md §22 lists what cryptographic work is); the constant-time comparison
 * keeps the time of np_pairing_is_admin_signing_key() independent of where a key differs.
 * Whether a signing key is of small order it asks np_crypto (np_ed25519_pubkey_is_small_order(),
 * the list the safety MCU's and the protocol verifier use), and holds no list of its own.
 *
 * ── Concurrency ──────────────────────────────────────────────────────────────
 * Not reentrant.  Every call is made from one task: the one that runs the reset verifier
 * (task_protocol_rx: np_reset_cmd.c calls np_pairing_is_admin_signing_key(), REQ-FWHUB-102 (d))
 * and will run the secure channel, which is not built.  Bring-up calls np_pairing_load()
 * before the scheduler starts.  When the channel is built in another task, the two need a
 * lock.  Pure C, host-testable (np_pairing_table_tests).
 */

#ifndef NP_PAIRING_TABLE_H
#define NP_PAIRING_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NP_PAIRING_KEY_LEN    32U   /* X25519 (RFC 7748) and Ed25519 (RFC 8032) public keys */

/* NOT DERIVED: 8 entries is the design's [choice], range 4 to 16 (HomeKit's minimum is 16,
 * Matter's default 16; the hub serves a person or a clinic, not a home), adopted when built
 * (UC-232; oi-simfw-71-secure-channel-design.md §4.2, §13, §14). */
#define NP_PAIRING_CAPACITY   8U

/* The persisted record (see the header comment). */
#define NP_PAIRING_RECORD_VERSION  1U
#define NP_PAIRING_HDR_LEN         4U
#define NP_PAIRING_SLOT_LEN        (1U + 2U * NP_PAIRING_KEY_LEN)
#define NP_PAIRING_RECORD_LEN      (NP_PAIRING_HDR_LEN + NP_PAIRING_CAPACITY * NP_PAIRING_SLOT_LEN)

typedef enum {
    NP_PAIRING_ROLE_NONE  = 0,   /* an unused slot; never a paired app's role */
    NP_PAIRING_ROLE_USER  = 1,
    NP_PAIRING_ROLE_ADMIN = 2,
} np_pairing_role_t;

typedef struct {
    np_pairing_role_t role;
    uint8_t           x25519_pub[NP_PAIRING_KEY_LEN];
    uint8_t           ed25519_pub[NP_PAIRING_KEY_LEN];   /* all zero for a user */
} np_pairing_entry_t;

typedef enum {
    NP_PAIRING_OK = 0,
    NP_PAIRING_ERR_INVALID_ARG,     /* NULL, an all-zero X25519 key, an admin signing key of
                                       small order (the all-zero key is one), a role that is
                                       not user or admin, a signing key for a user or none for
                                       the admin */
    NP_PAIRING_ERR_UNTRUSTED,       /* the record could not be read, was refused, or a write
                                       failed: no entry is trusted until a load succeeds */
    NP_PAIRING_ERR_FULL,            /* a new app, and the table holds NP_PAIRING_CAPACITY */
    NP_PAIRING_ERR_ADMIN_EXISTS,    /* a second admin, while one is paired */
    NP_PAIRING_ERR_NOT_PAIRED,      /* the requester of a removal is not in the table */
    NP_PAIRING_ERR_NOT_PERMITTED,   /* a user asked to remove another app */
    NP_PAIRING_ERR_NOT_FOUND,       /* no such entry (a removal's target; no admin) */
    NP_PAIRING_ERR_STORE,           /* the store refused the write: the table is now untrusted */
} np_pairing_status_t;

/* ── Load ────────────────────────────────────────────────────────────────────── */

/* Forget the RAM table, as a reboot does: untrusted until np_pairing_load(). */
void np_pairing_init(void);

/*
 * Read the record.  After the Config store is bound.
 *   NP_PAIRING_OK         the table is trusted (an absent record is an empty table)
 *   NP_PAIRING_ERR_UNTRUSTED  the record could not be read or was refused
 */
np_pairing_status_t np_pairing_load(void);

/* True when the table was read (or found absent) and no write has failed since. */
bool np_pairing_trusted(void);

/* ── Lookups ─────────────────────────────────────────────────────────────────── */

/*
 * The factory-reset verifier's check (NP-FW-HUB-001 §4.7.4 step 4): is `key` the Ed25519
 * signing key in the admin entry?  False when the table is untrusted, no admin is paired,
 * `key` is NULL, or `key` is of small order (the all-zero key among them; the table never
 * holds one, REQ-FWHUB-96 (d)).  The comparison has no early exit.
 */
bool np_pairing_is_admin_signing_key(const uint8_t key[NP_PAIRING_KEY_LEN]);

/* The admin entry.  NP_PAIRING_ERR_NOT_FOUND when none is paired. */
np_pairing_status_t np_pairing_get_admin(np_pairing_entry_t *out);

/*
 * Copy every entry, in table order, into out[0..cap).  *count is the number of entries
 * (0 when the table is untrusted).  A `cap` smaller than the table is refused
 * (NP_PAIRING_ERR_INVALID_ARG) rather than truncated: a list that silently drops entries
 * hides a paired app.
 */
np_pairing_status_t np_pairing_list(np_pairing_entry_t *out, size_t cap, size_t *count);

/* ── Changes ─────────────────────────────────────────────────────────────────── */

/*
 * Remove `target` (an app's X25519 key) at the request of `requester` (the X25519 key of
 * the app on the authenticated session, once one exists).  The admin may remove any entry,
 * itself included; a user only itself; an app not in the table nothing.  NP_PAIRING_ERR_UNTRUSTED
 * also when the record read just before the change does not hold the table in RAM.
 */
np_pairing_status_t np_pairing_remove(const uint8_t requester[NP_PAIRING_KEY_LEN],
                                      const uint8_t target[NP_PAIRING_KEY_LEN]);

/*
 * The physical reset: remove every entry and write an empty record, over an untrusted one
 * too.  NP_PAIRING_OK leaves a trusted, empty table.  No caller yet (NP-FW-HUB-001 §2.6).
 */
np_pairing_status_t np_pairing_clear_all(void);

/*
 * INTERNAL: for pairing stage 2 only (oi-simfw-71-secure-channel-design.md §4.2), which is
 * not built.  No wire path calls it; only the host tests do.
 *
 * Add the app `x25519_pub` with `role`.  NP_PAIRING_ERR_UNTRUSTED also when the record read
 * just before the change does not hold the table in RAM.  `ed25519_pub` is the admin's signing key and must
 * be NULL for a user; one of small order is refused (NP_PAIRING_ERR_INVALID_ARG,
 * REQ-FWHUB-94 (f)).  An app already in the table (the same X25519 key) is replaced in
 * place: its role and signing key are the new ones, and it takes no new slot.
 */
np_pairing_status_t np_pairing_add(np_pairing_role_t role,
                                   const uint8_t x25519_pub[NP_PAIRING_KEY_LEN],
                                   const uint8_t ed25519_pub[NP_PAIRING_KEY_LEN]);

#endif /* NP_PAIRING_TABLE_H */

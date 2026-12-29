/*
 * NeurOne Hub Control Program — Warranty Token (OI-WA-03)
 * Document: NP-FW-EMMC-002 §A.2, §A.3, §A.6; NP-APP-ROADMAP-001 §5
 *           (warrantyToken 4E455550-0010-…, READ 32 B)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * The 256-bit TRNG value that is the only link between a device's SHDR uploads
 * and its warranty registration (§A.1: a foreign key into the registration
 * system would make SHDR person-linked).  The app reads it over GATT and sends
 * it, not the serial number or an email, to the registration API (§A.4).
 *
 * ── Lifecycle ───────────────────────────────────────────────────────────────
 *   - Generated at first activation (§A.3), which here means the first time
 *     the app asks for it: np_warranty_token_get() provisions on first use.
 *   - Persisted in the Config partition as NP_CFG_FILE_WARRANTY_TOKEN, a
 *     REPLICATED np_cfg_store record: two enveloped copies in two metadata
 *     pairs, so one lost entry does not lose it.
 *   - Replaced by a factory reset (§A.6 / §B.3 R-9, R-10 —
 *     np_factory_reset_hal_write_config_defaults()), and otherwise only by the
 *     admin-signed new-token command (§A.4a (3); NP-FW-HUB-001 4.8,
 *     np_token_cmd.c, REQ-FWHUB-110): np_warranty_token_replace(), which
 *     replaces a READABLE token that the command names, and nothing else;
 *     and at a change of hands (NP-FW-HUB-001 6.13 (d), REQ-FWHUB-146):
 *     np_warranty_token_renew(), which replaces the READABLE token held.
 *
 * ── The one rule that matters: never regenerate over a token you could not read
 * A token is created ONLY when the store reports it absent — neither copy
 * exists (NP_HUB_ERR_NOT_PRESENT).  A read error or an integrity failure is
 * returned to the caller and nothing is written: generating a fresh token then
 * would silently orphan the device's warranty registration and split its SHDR
 * history across two pseudonyms, and a transient eMMC error would be enough to
 * do it.  A device whose token is present but unreadable reads as "no token"
 * over GATT (the app keeps its interim token, OI-BLE-01) until it is serviced.
 *
 * ── Privacy ─────────────────────────────────────────────────────────────────
 * SHDR-class device identity (NP-FW-EMMC-002 §A.3: "Not stored in UHDR.  Not
 * derived from any user-identifying input").  No timestamp: the record stores
 * the device session count at generation, per §A.2.
 *
 * ── Concurrency ─────────────────────────────────────────────────────────────
 * Two callers on two tasks: the BLE host task, through np_gatt_server's READ
 * handler (np_warranty_token_get), and task_protocol_rx, through the new-token
 * command (np_warranty_token_replace, REQ-FWHUB-110 (g)).  Each holds the lock
 * np_warranty_token_set_lock() installs across its whole read, draw and write,
 * so a read never sees a token half replaced, and a replacement never acts on a
 * token a concurrent first read is provisioning.  The lock is its own mutex, not
 * the Config store's: the store takes its own inside every call.  Before it is
 * installed (and on host, unless a test installs one) there is no lock.
 * Provisioning blocks on a TRNG draw and one Config write, once per device
 * life.  Pure C, host-testable (np_gatt_server_tests, np_token_cmd_tests).
 */

#ifndef NP_WARRANTY_TOKEN_H
#define NP_WARRANTY_TOKEN_H

#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

#define NP_WARRANTY_TOKEN_LEN        32u   /* 256-bit, §A.2 */

/* The persisted record, §A.2's np_warranty_token_t serialised little-endian:
 *   [0..31]  token
 *   [32..35] generated_at_session (u32 LE) — device session count, no timestamp
 *   [36..63] reserved, zero                                                    */
#define NP_WARRANTY_RECORD_LEN       64u
#define NP_WARRANTY_OFF_SESSION      32u
#define NP_WARRANTY_OFF_RESERVED     36u

/*
 * np_warranty_token_get — copy the device's warranty token into `out`,
 * provisioning it first if the device has never had one.
 *   NP_HUB_OK                   `out` holds the token
 *   NP_HUB_ERR_INVALID_ARG      out == NULL
 *   NP_HUB_ERR_STORE_IO         the stored token could not be read — nothing written
 *   NP_HUB_ERR_STORE_INTEGRITY  the stored record is present but refused
 *                               (damaged, reserved bytes set, or a degenerate
 *                               token) — nothing written
 *   NP_HUB_ERR_GENERIC          provisioning failed: the TRNG failed or drew a
 *                               degenerate value, or the write failed.  Nothing
 *                               is cached; the next call tries again.
 */
np_hub_status_t np_warranty_token_get(uint8_t out[NP_WARRANTY_TOKEN_LEN]);

/*
 * np_warranty_token_replace — the new-token command's replacement (NP-FW-HUB-001 4.8.4 steps 8 to 10, 4.8.5;
 * NP-FW-EMMC-002 §A.4a (3); REQ-FWHUB-110 (e) to (h)).  Called only by np_token_cmd.c, after the blob's signature,
 * serial and challenge have been verified.  Under the lock, in this order:
 *   1. read the stored record.  Absent: NP_HUB_ERR_TOKEN_MISMATCH (no token to replace; nothing is provisioned).  Not
 *      readable, or refused: that status (STORE_IO / STORE_INTEGRITY), and nothing is written (§A.3: a token that
 *      cannot be read is never overwritten, not even by this command).
 *   2. the stored token equals `old_token`, by a comparison with no early exit; otherwise NP_HUB_ERR_TOKEN_MISMATCH.
 *   3. draw a new token from the TRNG.  A failed draw, one whose bytes are all the same, or one equal to the old token:
 *      NP_HUB_ERR_GENERIC, and nothing is written.
 *   4. write the new record (the token, the session count, zero reserved bytes) as NP_CFG_FILE_WARRANTY_TOKEN, the
 *      only record written.  On NP_HUB_OK the new token is what every later read returns, and `new_out` (if not NULL)
 *      holds it.
 *   5. a write that fails returns its status after writing the old record
 *      back once, and drops the RAM copy, so the next read answers from the store.  The store's replicated write is not
 *      a transaction across its two copies (np_cfg_store.h): a write that failed after copy A landed leaves the new token
 *      readable, and the write back is what returns the old one.  If the write back fails too, the store keeps
 *      whichever copy is newer, and a read reports it; the RAM copy never holds a token the store does not.
 * `old_token` NULL: NP_HUB_ERR_INVALID_ARG.
 */
np_hub_status_t np_warranty_token_replace(const uint8_t old_token[NP_WARRANTY_TOKEN_LEN],
                                          uint8_t new_out[NP_WARRANTY_TOKEN_LEN]);

/*
 * np_warranty_token_renew — a new token at a change of hands (NP-FW-HUB-001 6.13 (d); REQ-FWHUB-146; the user's ruling
 * of 2026-12-29 on OI-PRIV-119 Q3, T1: the token is the fleet's era key, and a registration that replaced an
 * earlier transfer secret starts a new era).  Called only by np_transfer_secret.c's hand-over.  Under the lock: no token
 * stored is NP_HUB_OK and nothing is written (none was handed out, so the first read starts the era); a token that
 * cannot be read, or is refused, is that status and nothing is written (§A.3); otherwise the stored token is replaced
 * exactly as np_warranty_token_replace() replaces a named one (its steps 3 to 5).
 */
np_hub_status_t np_warranty_token_renew(void);

/* The lock both entry points hold (above, "Concurrency").  Install once at bring-up, before any task runs; NULL, NULL
 * removes it (host tests). */
typedef void (*np_warranty_lock_fn)(void);
void np_warranty_token_set_lock(np_warranty_lock_fn lock, np_warranty_lock_fn unlock);

/* Forget the RAM copy, as a reboot does.  Host tests only need it; the target
 * reboots after a factory reset (§B.3 R-12). */
void np_warranty_token_reset_cache(void);

/* ── Platform seam ───────────────────────────────────────────────────────────
 * Fill `buf` with `len` bytes from the main processor's TRNG, whose hardware
 * runs the NIST SP 800-90B health tests §A.3 requires.  NP_HUB_OK only if every byte came
 * from a healthy source.  Driven by firmware/platform/src/np_platform_trng.c
 * on np_trng.h (REQ-SW02-20). */
extern np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len);

#endif /* NP_WARRANTY_TOKEN_H */

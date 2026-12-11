//! An app's pairing with the hub: stages 1 and 2 of the `OI-SIMFW-71` secure channel (`CLAUDE.md` §23; NP-SIM-FW-001 §38,
//! `REQ-SIMFW-40` to `REQ-SIMFW-42`; `docs/human-input/oi-simfw-71-secure-channel-design.md` §4.1, §4.2 and the rulings of §14).
//!
//! **Stage 1, the pairing (§4.1, §14 Q5: final).** SPAKE2 over Ed25519, with the `spake2` crate the phone link already uses
//! (`link.rs`), and the code printed with the hub as the password. The crate is the SPAKE2 scheme of RFC 9382, but it follows
//! draft-irtf-cfrg-spake2-10 and python-spake2 (its README), not the RFC's key schedule, so it does not interoperate with an
//! RFC 9382 implementation; both ends here use it. The code is never sent or hashed in the open: a wrong guess gives an
//! attacker one guess per attempt and nothing to test offline. Each side proves it holds the shared key with a MAC over the
//! transcript, and **the app checks the hub's proof first**, so a wrong code is found on the phone the person is holding.
//! **The code's tries are kept on the hub** (the principal, 2026-11-11): an attempt counts as a failure from the moment the hub
//! answers it until the app's proof checks, in a count the hub keeps across power cycles ([`HubGuard`]), and at
//! [`FAILURE_LIMIT`] the hub refuses pairing until the physical action reopens it. The hub answers only while its pairing
//! window is open; the window and the action that opens it are the hub's (§14 Q3, conditional on what the rear toggle does)
//! and are not built here: the caller says whether the window is open. Neither side takes a trivial code (every digit the
//! same, `12345678` or `87654321`): HomeKit's ADK refuses the same codes (design §2.1 row 3, §4.1), and no hub is given one.
//!
//! **Stage 2, the key exchange (§4.2, the addendum of 2026-11-26).** Inside the channel SPAKE2 authenticated, the hub sends its
//! X25519 static public key, and the app sends its role, its X25519 static public key and, for the admin (the warranty owner's
//! pairing), its Ed25519 signing public key. The hub turns a message whose proof and seal check into a [`TableEntry`], exactly
//! as the app sent it, for its pairing table (`np_pairing_table.h`, `REQ-FWHUB-94` to `REQ-FWHUB-96`), and answers with the
//! status the table gave it, sealed. **Every rule of an entry is the table's** (the roles, the signing key only for the admin,
//! no all-zero key, at most one admin, at most eight entries): `np_pairing_add` applies them, and this module decides none of
//! them, so they have one home.
//!
//! **Not here, and not built:** the session handshake of stage 3 (Noise IK; the crate question, §14 Q6, is recorded in
//! NP-SIM-FW-001 §38.4) and the record layer; the hub's own build of this module (`no_std` Rust on the main processor, the
//! change design §8 describes) with its call into the C table, its persisted guard and its window; the app's flow and its
//! keystore; the factory's code; the twin's byte relay. Nothing on any wire runs this yet, so no payload is encrypted by it.
//!
//! **Prototype grade (§14 Q4).** `spake2` 0.4 and the other RustCrypto crates this uses have no independent review (only
//! `aes-gcm` has a stated audit); the principal ruled unreviewed crates acceptable for a prototype only, with an independent
//! review before the first shipped release. Nothing here may ship before that review. **Secret erasure:** this module's keys
//! are `Zeroizing`, but the `spake2` crate keeps the code and its secret scalar in a struct it does not wipe; in the apps the
//! binding crates' allocator clears every released block (`wipe_alloc.rs`), and the hub's build will need the same.
//!
//! # Wire, version 1
//! Each message starts with its kind and the version. Lengths are fixed; a message of any other length is refused.
//!
//! | message | sent by | after the kind and version |
//! |---------|---------|----------------------------|
//! | `START` (1) | app | the app's SPAKE2 message (33 bytes) |
//! | `REPLY` (2) | hub | the hub's SPAKE2 message (33), the hub's proof (32), the hub's X25519 key sealed (32 + 16) |
//! | `KEYS` (3) | app | the app's proof (32), its role (1), X25519 key (32) and Ed25519 key (32, zero for a user) sealed (65 + 16) |
//! | `RESULT` (4) | hub | the table's status sealed (1 + 16): `np_pairing_status_t`, 0 when the app was paired |
//!
//! # Keys
//! SPAKE2 gives both sides a shared key `K`. The transcript `T` is SHA-256 of the label `np-hub-pair-v1` and the two SPAKE2
//! messages. HKDF-SHA256 over `K`, salted with `T`, makes three keys: the proof key, the app-to-hub key and the hub-to-app
//! key. A proof is HMAC-SHA256 under the proof key over its side's label and `T`. A seal is AES-256-GCM under its direction's
//! key, with the count of that direction's sealed messages as the nonce and the version, the message's kind and `T` as
//! associated data, so a seal cannot be moved to another message or another pairing. Every key is wiped when it is dropped.
//!
//! The module takes no JSON and no operating-system randomness (the caller supplies the random source), the shape design §8
//! asks of the hub's side. It compiles for the hub's target (`thumbv7em-none-eabihf`, `no_std` with `alloc`; NP-SIM-FW-001
//! §38.3), but it lives in `npps-core`, which is `std`: moving it into a `no_std` crate is the design change of §8, not made here.

use aes_gcm::aead::{Aead, KeyInit, Payload};
use aes_gcm::{Aes256Gcm, Nonce};
use hkdf::Hkdf;
use hmac::{Hmac, Mac};
use rand_core::{CryptoRng, RngCore};
use sha2::{Digest, Sha256};
use spake2::{Ed25519Group, Identity, Password, Spake2};
use zeroize::Zeroizing;

/// The code's length: 8 decimal digits (26.6 bits), as HomeKit's setup code (`HAPAccessorySetup.c`) and Matter's passcode
/// (`SetupPayload.h`), checked against their sources in design §2.1 rows 3 and 10; the phone link uses the same. The guess
/// limit, not the entropy, is the defence (§4.1).
pub const CODE_DIGITS: usize = 8;

/// NOT DERIVED: failed attempts before the hub refuses pairing until the physical action reopens it; the design's [choice]
/// is 3 to 100 (§4.1: HomeKit allows 100, the phone link 3; at 10 an online attacker's chance against a random 8-digit code
/// is about 1 in 10,000,000). Adopted when built, as the rulings require (§14). `UC-349`.
pub const FAILURE_LIMIT: u32 = 10;

/// The length of an X25519 or Ed25519 public key (RFC 7748, RFC 8032), and of the table's key fields.
pub const KEY_LEN: usize = 32;

/// The wire's version, and each message's kind.
pub const VERSION: u8 = 1;
pub const KIND_START: u8 = 1;
pub const KIND_REPLY: u8 = 2;
pub const KIND_KEYS: u8 = 3;
pub const KIND_RESULT: u8 = 4;

/// The length of a SPAKE2 message over Ed25519 in the `spake2` crate: a side byte and a compressed point.
pub const SPAKE_MSG_LEN: usize = 33;
const PROOF_LEN: usize = 32;
const TAG_LEN: usize = 16;
const ENTRY_LEN: usize = 1 + 2 * KEY_LEN;

/// Each message's whole length.
pub const START_LEN: usize = 2 + SPAKE_MSG_LEN;
pub const REPLY_LEN: usize = 2 + SPAKE_MSG_LEN + PROOF_LEN + KEY_LEN + TAG_LEN;
pub const KEYS_LEN: usize = 2 + PROOF_LEN + ENTRY_LEN + TAG_LEN;
pub const RESULT_LEN: usize = 2 + 1 + TAG_LEN;

const APP_ID: &[u8] = b"np-hub-pair-app";
const HUB_ID: &[u8] = b"np-hub-pair-hub";
const TRANSCRIPT_LABEL: &[u8] = b"np-hub-pair-v1";

/// An app's role in the hub's table: `np_pairing_role_t`'s values (§14 Q8; the admin is the warranty owner's pairing).
pub const ROLE_USER: u8 = 1;
pub const ROLE_ADMIN: u8 = 2;

/// Why a step refused. A refusal ends the attempt: the side that refused sends nothing more, and its keys are wiped.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Refusal {
    /// The hub's pairing window is not open: no physical action has opened it.
    WindowClosed,
    /// The hub's failed attempts have reached [`FAILURE_LIMIT`]: pairing is refused until the physical action reopens it.
    LimitReached,
    /// A message of the wrong kind, version or length, or a SPAKE2 message from the wrong side or not on the curve.
    Malformed,
    /// The other side's proof did not check: the two codes differ, or the proof was altered.
    WrongCode,
    /// A seal did not open although the proof checked: the message was altered after it was sealed.
    Tampered,
    /// A code that is not [`CODE_DIGITS`] decimal digits, or is trivial.
    BadCode,
    /// The hub was given an all-zero X25519 key to offer: an unset buffer, never a key (no clamped X25519 private key has an
    /// all-zero public key), and every exchange with it gives zero.
    ZeroKey,
}

/// What the hub keeps across power cycles for the code's guess limit. The hub persists the guard each step returns **before**
/// it sends that step's message, so a power cycle between the two never loses a counted attempt.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct HubGuard {
    pub failures: u32,
}

impl HubGuard {
    /// What the physical action that reopens pairing leaves: no failures counted.
    pub fn reopened() -> HubGuard {
        HubGuard { failures: 0 }
    }

    /// Whether the hub will answer an attempt.
    pub fn allows_attempt(&self) -> bool {
        self.failures < FAILURE_LIMIT
    }
}

/// An entry for the hub's pairing table (`np_pairing_entry_t`): what the app sends in stage 2, and what the hub hands its
/// table exactly as sent. The table decides whether it can hold it.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TableEntry {
    /// [`ROLE_USER`] or [`ROLE_ADMIN`]; the table refuses any other.
    pub role: u8,
    pub x25519_pub: [u8; KEY_LEN],
    /// All zero for a user, which signs nothing.
    pub ed25519_pub: [u8; KEY_LEN],
}

impl TableEntry {
    /// The signing key as `np_pairing_add` takes it: `None` (its `NULL`) when the key is all zero, which is how the wire
    /// marks a user. The table refuses a user with a key and an admin without one, so passing this keeps every one of its
    /// rules: a user's all-zero key becomes `NULL` and is taken, an admin's becomes `NULL` and is refused.
    pub fn signing_key(&self) -> Option<&[u8; KEY_LEN]> {
        if self.ed25519_pub.iter().all(|b| *b == 0) {
            None
        } else {
            Some(&self.ed25519_pub)
        }
    }
}

// ─── the code ──────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The code's digits from what was typed or provisioned, in any grouping of spaces and hyphens: exactly [`CODE_DIGITS`] of
/// them, and not a trivial code ([`trivial`]).
pub fn parse_code(text: &str) -> Result<Zeroizing<Vec<u8>>, Refusal> {
    let digits: Zeroizing<Vec<u8>> =
        Zeroizing::new(text.bytes().filter(|b| !b.is_ascii_whitespace() && *b != b'-').collect());
    if digits.len() == CODE_DIGITS && digits.iter().all(u8::is_ascii_digit) && !trivial(&digits) {
        Ok(digits)
    } else {
        Err(Refusal::BadCode)
    }
}

/// The codes HomeKit's ADK refuses as trivial (design §2.1 row 3): every digit the same, and the ascending and descending
/// runs `12345678` and `87654321`.
pub fn trivial(digits: &[u8]) -> bool {
    digits.iter().all(|d| *d == digits[0]) || digits == b"12345678" || digits == b"87654321"
}

// ─── keys, proofs and seals ────────────────────────────────────────────────────────────────────────────────────────────

struct Keys {
    proof: Zeroizing<[u8; 32]>,
    a2h: Zeroizing<[u8; 32]>,
    h2a: Zeroizing<[u8; 32]>,
    transcript: [u8; 32],
}

fn transcript(app_msg: &[u8], hub_msg: &[u8]) -> [u8; 32] {
    let mut h = Sha256::new();
    for part in [TRANSCRIPT_LABEL, app_msg, hub_msg] {
        h.update((part.len() as u32).to_be_bytes());
        h.update(part);
    }
    h.finalize().into()
}

fn derive(shared: &[u8], app_msg: &[u8], hub_msg: &[u8]) -> Keys {
    let t = transcript(app_msg, hub_msg);
    let h = Hkdf::<Sha256>::new(Some(&t), shared);
    let (mut proof, mut a2h, mut h2a) = (Zeroizing::new([0u8; 32]), Zeroizing::new([0u8; 32]), Zeroizing::new([0u8; 32]));
    h.expand(b"np-hub-pair-proof", &mut *proof).expect("32 bytes is a valid HKDF length");
    h.expand(b"np-hub-pair-a2h", &mut *a2h).expect("32 bytes is a valid HKDF length");
    h.expand(b"np-hub-pair-h2a", &mut *h2a).expect("32 bytes is a valid HKDF length");
    Keys { proof, a2h, h2a, transcript: t }
}

fn proof_mac(key: &[u8; 32], side: &[u8], t: &[u8; 32]) -> Hmac<Sha256> {
    let mut m = <Hmac<Sha256> as Mac>::new_from_slice(key).expect("HMAC takes a key of any length");
    m.update(side);
    m.update(t);
    m
}

fn proof(key: &[u8; 32], side: &[u8], t: &[u8; 32]) -> [u8; PROOF_LEN] {
    proof_mac(key, side, t).finalize().into_bytes().into()
}

/// Constant time, by the MAC's own verification.
fn proof_ok(key: &[u8; 32], side: &[u8], t: &[u8; 32], given: &[u8]) -> bool {
    proof_mac(key, side, t).verify_slice(given).is_ok()
}

fn nonce(count: u64) -> [u8; 12] {
    let mut n = [0u8; 12];
    n[4..].copy_from_slice(&count.to_be_bytes());
    n
}

fn aad(kind: u8, t: &[u8; 32]) -> [u8; 34] {
    let mut a = [0u8; 34];
    a[0] = VERSION;
    a[1] = kind;
    a[2..].copy_from_slice(t);
    a
}

fn seal(key: &[u8; 32], count: u64, kind: u8, t: &[u8; 32], plain: &[u8]) -> Vec<u8> {
    Aes256Gcm::new_from_slice(key)
        .expect("a 32-byte key")
        .encrypt(Nonce::from_slice(&nonce(count)), Payload { msg: plain, aad: &aad(kind, t) })
        .expect("sealing a short message does not fail")
}

fn open(key: &[u8; 32], count: u64, kind: u8, t: &[u8; 32], sealed: &[u8]) -> Result<Zeroizing<Vec<u8>>, Refusal> {
    Aes256Gcm::new_from_slice(key)
        .expect("a 32-byte key")
        .decrypt(Nonce::from_slice(&nonce(count)), Payload { msg: sealed, aad: &aad(kind, t) })
        .map(Zeroizing::new)
        .map_err(|_| Refusal::Tampered)
}

fn header(kind: u8, len: usize) -> Vec<u8> {
    let mut m = Vec::with_capacity(len);
    m.push(kind);
    m.push(VERSION);
    m
}

fn body(msg: &[u8], kind: u8, len: usize) -> Result<&[u8], Refusal> {
    if msg.len() == len && msg[0] == kind && msg[1] == VERSION {
        Ok(&msg[2..])
    } else {
        Err(Refusal::Malformed)
    }
}

fn key_at(bytes: &[u8], at: usize) -> [u8; KEY_LEN] {
    let mut k = [0u8; KEY_LEN];
    k.copy_from_slice(&bytes[at..at + KEY_LEN]);
    k
}

// ─── the hub ───────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The hub between its reply and the app's keys: the keys, and nothing of the code.
pub struct HubAwaitingKeys {
    keys: Keys,
}

/// The hub after it took the app's entry, until it answers with the status its table gave it.
pub struct HubAnswer {
    h2a: Zeroizing<[u8; 32]>,
    transcript: [u8; 32],
}

/// Stage 1 on the hub: answer an app's `START`. `code` is the hub's own code; `window_open` says whether the physical action
/// has opened the pairing window. Returns the guard to persist before `REPLY` is sent (it counts this attempt), the state
/// that waits for the app's keys, and `REPLY`, which carries the hub's proof and its X25519 key sealed. A refusal returns no
/// guard: the count the hub holds stands.
pub fn hub_reply<R: RngCore + CryptoRng>(
    code: &str,
    guard: HubGuard,
    window_open: bool,
    start: &[u8],
    hub_x25519_pub: &[u8; KEY_LEN],
    rng: &mut R,
) -> Result<(HubGuard, HubAwaitingKeys, Vec<u8>), Refusal> {
    if !window_open {
        return Err(Refusal::WindowClosed);
    }
    if !guard.allows_attempt() {
        return Err(Refusal::LimitReached);
    }
    let code = parse_code(code)?;
    if hub_x25519_pub.iter().all(|b| *b == 0) {
        return Err(Refusal::ZeroKey);
    }
    let app_msg = body(start, KIND_START, START_LEN)?;
    let (spake, hub_msg) = Spake2::<Ed25519Group>::start_b_with_rng(
        &Password::new(&code[..]),
        &Identity::new(APP_ID),
        &Identity::new(HUB_ID),
        &mut *rng,
    );
    let shared = Zeroizing::new(spake.finish(app_msg).map_err(|_| Refusal::Malformed)?);
    let keys = derive(&shared, app_msg, &hub_msg);
    let mut reply = header(KIND_REPLY, REPLY_LEN);
    reply.extend_from_slice(&hub_msg);
    reply.extend_from_slice(&proof(&keys.proof, b"hub", &keys.transcript));
    reply.extend_from_slice(&seal(&keys.h2a, 0, KIND_REPLY, &keys.transcript, hub_x25519_pub));
    debug_assert_eq!(reply.len(), REPLY_LEN);
    // The attempt counts from here: the reply lets its sender test one guess.
    let counted = HubGuard { failures: guard.failures.saturating_add(1) };
    Ok((counted, HubAwaitingKeys { keys }, reply))
}

/// Stage 2 on the hub: take the app's `KEYS`. `guard` is the guard the hub holds now, which counts this attempt since
/// [`hub_reply`]. Returns the guard to persist (one failure fewer once the app's proof checks: the attempt proved the code)
/// and, when the proof and the seal check, the entry the app sent, for the table, and the state that answers. A proof that
/// does not check, or a message too malformed to test, leaves the attempt counted. The hub runs one attempt at a time.
pub fn hub_take_keys(
    awaiting: HubAwaitingKeys,
    guard: HubGuard,
    keys_msg: &[u8],
) -> (HubGuard, Result<(TableEntry, HubAnswer), Refusal>) {
    let k = awaiting.keys;
    let rest = match body(keys_msg, KIND_KEYS, KEYS_LEN) {
        Ok(r) => r,
        Err(e) => return (guard, Err(e)),
    };
    let (given_proof, sealed) = rest.split_at(PROOF_LEN);
    if !proof_ok(&k.proof, b"app", &k.transcript, given_proof) {
        return (guard, Err(Refusal::WrongCode));
    }
    let proved = HubGuard { failures: guard.failures.saturating_sub(1) };
    let plain = match open(&k.a2h, 0, KIND_KEYS, &k.transcript, sealed) {
        Ok(p) => p,
        Err(e) => return (proved, Err(e)),
    };
    let entry = TableEntry { role: plain[0], x25519_pub: key_at(&plain, 1), ed25519_pub: key_at(&plain, 1 + KEY_LEN) };
    (proved, Ok((entry, HubAnswer { h2a: k.h2a, transcript: k.transcript })))
}

/// The hub's answer: `RESULT`, carrying the status its table gave the entry (`np_pairing_status_t`; 0 when it was taken).
pub fn hub_result(answer: HubAnswer, status: u8) -> Vec<u8> {
    let mut m = header(KIND_RESULT, RESULT_LEN);
    m.extend_from_slice(&seal(&answer.h2a, 1, KIND_RESULT, &answer.transcript, &[status]));
    debug_assert_eq!(m.len(), RESULT_LEN);
    m
}

// ─── the app ───────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The app between its `START` and the hub's `REPLY`.
pub struct AppStart {
    spake: Spake2<Ed25519Group>,
    msg: Vec<u8>,
}

/// The app after its `KEYS`, until the hub's `RESULT`.
pub struct AppAwaitingResult {
    h2a: Zeroizing<[u8; 32]>,
    transcript: [u8; 32],
}

/// Stage 1 on the app: start with the code the person typed. Returns the state and `START`.
pub fn app_start<R: RngCore + CryptoRng>(code: &str, rng: &mut R) -> Result<(AppStart, Vec<u8>), Refusal> {
    let code = parse_code(code)?;
    let (spake, msg) = Spake2::<Ed25519Group>::start_a_with_rng(
        &Password::new(&code[..]),
        &Identity::new(APP_ID),
        &Identity::new(HUB_ID),
        &mut *rng,
    );
    let mut start = header(KIND_START, START_LEN);
    start.extend_from_slice(&msg);
    debug_assert_eq!(start.len(), START_LEN);
    Ok((AppStart { spake, msg }, start))
}

/// Stages 1 and 2 on the app: read the hub's `REPLY`, check the hub's proof first, and send the app's entry. Returns the
/// hub's X25519 public key, the state that waits for the hub's answer, and `KEYS`.
pub fn app_reply(start: AppStart, reply: &[u8], mine: &TableEntry) -> Result<([u8; KEY_LEN], AppAwaitingResult, Vec<u8>), Refusal> {
    let rest = body(reply, KIND_REPLY, REPLY_LEN)?;
    let (hub_msg, rest) = rest.split_at(SPAKE_MSG_LEN);
    let (hub_proof, sealed) = rest.split_at(PROOF_LEN);
    let shared = Zeroizing::new(start.spake.finish(hub_msg).map_err(|_| Refusal::Malformed)?);
    let k = derive(&shared, &start.msg, hub_msg);
    if !proof_ok(&k.proof, b"hub", &k.transcript, hub_proof) {
        return Err(Refusal::WrongCode);
    }
    let hub_key = key_at(&open(&k.h2a, 0, KIND_REPLY, &k.transcript, sealed)?, 0);
    let mut entry = Zeroizing::new([0u8; ENTRY_LEN]);
    entry[0] = mine.role;
    entry[1..1 + KEY_LEN].copy_from_slice(&mine.x25519_pub);
    entry[1 + KEY_LEN..].copy_from_slice(&mine.ed25519_pub);
    let mut keys_msg = header(KIND_KEYS, KEYS_LEN);
    keys_msg.extend_from_slice(&proof(&k.proof, b"app", &k.transcript));
    keys_msg.extend_from_slice(&seal(&k.a2h, 0, KIND_KEYS, &k.transcript, &entry[..]));
    debug_assert_eq!(keys_msg.len(), KEYS_LEN);
    Ok((hub_key, AppAwaitingResult { h2a: k.h2a, transcript: k.transcript }, keys_msg))
}

/// The end on the app: the status the hub's table gave its entry (`np_pairing_status_t`; 0 when it was paired).
pub fn app_result(awaiting: AppAwaitingResult, result: &[u8]) -> Result<u8, Refusal> {
    let sealed = body(result, KIND_RESULT, RESULT_LEN)?;
    let plain = open(&awaiting.h2a, 1, KIND_RESULT, &awaiting.transcript, sealed)?;
    Ok(plain[0])
}

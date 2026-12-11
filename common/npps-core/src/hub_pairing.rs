//! An app's pairing with the hub: stages 1 and 2 of the `OI-SIMFW-71` secure channel (`CLAUDE.md` §23; NP-SIM-FW-001 §38,
//! `REQ-SIMFW-40` to `REQ-SIMFW-42`; `docs/human-input/oi-simfw-71-secure-channel-design.md` §4.1, §4.2 and the rulings of §14).
//!
//! **Stage 1, the pairing (§4.1, §14 Q5: final).** SPAKE2 over Ed25519, with the `spake2` crate the phone link already uses
//! (`link.rs`), and the code printed with the hub as the password. The crate is the SPAKE2 scheme of RFC 9382, but it follows
//! draft-irtf-cfrg-spake2-10 and python-spake2 (its README), not the RFC's key schedule, so it does not interoperate with an
//! RFC 9382 implementation; both ends here use it. The code is never sent or hashed in the open: a wrong guess gives an
//! attacker one guess per attempt and nothing to test offline. Each side proves it holds the shared key with a MAC over the
//! transcript, and **the app checks the hub's proof first**, so a wrong code is found on the phone the person is holding.
//! Neither side takes a trivial code (every digit the same, `12345678` or `87654321`): HomeKit's ADK refuses the same codes
//! (design §2.1 row 3, §4.1), and no hub is given one.
//!
//! **The guess limit is kept on the hub** (the principal, 2026-11-11), in an [`AttemptStore`] the hub provides and keeps
//! across power cycles. An attempt counts as a failure from the hub's reply, and at [`FAILURE_LIMIT`] the hub refuses every
//! attempt. An attempt that proves the code resets the count, as design §7 proposes ("a successful pairing resets the
//! counter"): the count guards the code, so it resets when the code is proved, whatever the table then answers. **The module
//! changes the count only from the value stored at the time, within one call, and the reply exists only once its count is
//! stored**: no count read in one call is written back in another, so attempts that overlap (one held open over USB-C while
//! others run over BLE) cannot wind it back, and a power loss between the reply and the store cannot lose a counted attempt.
//! A count that cannot be read or stored refuses the attempt. What resets the count after a lockout is not chosen
//! (NP-SIM-FW-001 §38.2), so the module offers no such reset: until it is chosen, [`FAILURE_LIMIT`] attempts in a row that
//! never prove the code lock pairing for good. The hub answers, and takes an app's keys, only while its pairing window is
//! open; the window and the action that opens it are the hub's (§14 Q3, conditional on what the rear toggle does): the
//! caller says whether the window is open.
//!
//! **Stage 2, the key exchange (§4.2, the addendum of 2026-11-26).** Inside the channel SPAKE2 authenticated, the hub sends its
//! X25519 static public key, and the app sends its role, its X25519 static public key and, for the admin (the warranty owner's
//! pairing), its Ed25519 signing public key. **Each side proves it holds the private key of the X25519 key it sends**: both
//! compute their static-static X25519 secret, and each sends a MAC under a key made from it, over the transcript and the
//! entry. Without that, anyone holding the code could send another app's public key (it is not secret) and take over its
//! entry: replace the admin's signing key with their own, or demote the admin. HomeKit's pairing has the controller sign its
//! long-term key for the same reason. Neither side takes a key whose exchange gives all zero (a low-order point; RFC 7748
//! §6.1), or uses as its own a secret that clamps to the scalar an all-zero buffer gives (RFC 7748 §5). The hub then hands
//! its table the entry exactly as sent (a [`TableEntry`]; `np_pairing_table.h`, `REQ-FWHUB-94` to `REQ-FWHUB-96`), and the
//! status the table gives it goes back sealed with the hub's own proof; the app keeps the hub's key only when the table took
//! the entry. **Every rule of an entry is the table's** (the roles, the signing key only for the admin, at most one admin, at
//! most eight entries): `np_pairing_add` applies them, and this module decides none of them, so it passes an admin's Ed25519
//! key on as sent. The table refuses only an all-zero one, not the other small-order keys (NP-SIM-FW-001 §38.2).
//!
//! **Not here, and not built:** the session handshake of stage 3 (Noise IK; the crate question, §14 Q6, is recorded in
//! NP-SIM-FW-001 §38.4) and the record layer; the hub's own build of this module (`no_std` Rust on the main processor, the
//! change design §8 describes) with its store, its call into the C table, its window and its key pair; the app's flow and
//! its keystore; the factory's code; the twin's byte relay. Nothing on any wire runs this yet, so no payload is encrypted by
//! it.
//!
//! **Prototype grade (§14 Q4).** `spake2` 0.4 and the other crates this uses have no independent review (only `aes-gcm` has
//! a stated audit); the principal ruled unreviewed crates acceptable for a prototype only, with an independent review before
//! the first shipped release. Nothing here may ship before that review. **Secret erasure:** the keys and secrets this module
//! holds are `Zeroizing`. What it cannot wipe: `spake2`'s copy of the code and its secret scalar (the crate wipes neither),
//! and what lives on the stack: the HKDF and HMAC states, and the copies of an X25519 secret the bare function takes by value. In the apps the binding crates' allocator clears every heap block
//! it releases (`wipe_alloc.rs`), which reaches `spake2`'s copies but not the stack; the hub's build will need the same.
//!
//! # Wire, version 1
//! Each message starts with its kind and the version. Lengths are fixed; a message of any other length is refused.
//!
//! | message | sent by | after the kind and version |
//! |---------|---------|----------------------------|
//! | `START` (1) | app | the app's SPAKE2 message (33 bytes) |
//! | `REPLY` (2) | hub | the hub's SPAKE2 message (33), the hub's proof (32), the hub's X25519 key sealed (32 + 16) |
//! | `KEYS` (3) | app | the app's proof (32); sealed (97 + 16): its role (1), X25519 key (32), Ed25519 key (32, zero for a user), its hold proof (32) |
//! | `RESULT` (4) | hub | sealed (33 + 16): the table's status (`np_pairing_status_t`, 0 when the app was paired) and the hub's hold proof (32) |
//!
//! # Keys
//! SPAKE2 gives both sides a shared key `K`. The transcript `T` is SHA-256 of the label `np-hub-pair-v1` and the two SPAKE2
//! messages. HKDF-SHA256 over `K`, salted with `T`, makes three keys: the proof key, the app-to-hub key and the hub-to-app
//! key. A proof is HMAC-SHA256 under the proof key over its side's label and `T`. A seal is AES-256-GCM under its direction's
//! key, with the count of that direction's sealed messages as the nonce and the version, the message's kind and `T` as
//! associated data, so a seal cannot be moved to another message or another pairing. The hold key is HKDF-SHA256 over the
//! static-static X25519 secret, salted with `T`; a hold proof is HMAC-SHA256 under it over its side's label, `T` and the
//! entry (role, the app's X25519 key, the Ed25519 key).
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
use x25519_dalek::{x25519, X25519_BASEPOINT_BYTES};
use zeroize::Zeroizing;

/// The code's length: 8 decimal digits (26.6 bits), as HomeKit's setup code (`HAPAccessorySetup.c`) and Matter's passcode
/// (`SetupPayload.h`), checked against their sources in design §2.1 rows 3 and 10; the phone link uses the same. The guess
/// limit, not the entropy, is the defence (§4.1).
pub const CODE_DIGITS: usize = 8;

/// NOT DERIVED: failed attempts before the hub refuses pairing; the design's [choice] is 3 to 100 (§4.1: HomeKit allows 100,
/// the phone link 3; at 10 an online attacker's chance against a random 8-digit code is about 1 in 10,000,000). Adopted when
/// built, as the rulings require (§14). `UC-349`.
pub const FAILURE_LIMIT: u32 = 10;

/// The length of an X25519 or Ed25519 key (RFC 7748, RFC 8032), and of the table's key fields.
pub const KEY_LEN: usize = 32;

/// The wire's version, and each message's kind.
pub const VERSION: u8 = 1;
pub const KIND_START: u8 = 1;
pub const KIND_REPLY: u8 = 2;
pub const KIND_KEYS: u8 = 3;
pub const KIND_RESULT: u8 = 4;

/// The length of a SPAKE2 message over Ed25519 in the `spake2` crate: a side byte and a compressed point.
pub const SPAKE_MSG_LEN: usize = 33;
/// A proof's length, and a hold proof's: one HMAC-SHA256.
const PROOF_LEN: usize = 32;
const TAG_LEN: usize = 16;
const ENTRY_LEN: usize = 1 + 2 * KEY_LEN;

/// Each message's whole length.
pub const START_LEN: usize = 2 + SPAKE_MSG_LEN;
pub const REPLY_LEN: usize = 2 + SPAKE_MSG_LEN + PROOF_LEN + KEY_LEN + TAG_LEN;
pub const KEYS_LEN: usize = 2 + PROOF_LEN + ENTRY_LEN + PROOF_LEN + TAG_LEN;
pub const RESULT_LEN: usize = 2 + 1 + PROOF_LEN + TAG_LEN;

const APP_ID: &[u8] = b"np-hub-pair-app";
const HUB_ID: &[u8] = b"np-hub-pair-hub";
const TRANSCRIPT_LABEL: &[u8] = b"np-hub-pair-v1";

/// An app's role in the hub's table: `np_pairing_role_t`'s values (§14 Q8; the admin is the warranty owner's pairing).
pub const ROLE_USER: u8 = 1;
pub const ROLE_ADMIN: u8 = 2;

/// Why a step refused. A refusal ends the attempt: the side that refused sends nothing more, and its keys are wiped.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Refusal {
    /// The hub's pairing window is not open, or has closed since its reply: no physical action has opened it.
    WindowClosed,
    /// The hub's failed attempts have reached [`FAILURE_LIMIT`].
    LimitReached,
    /// The hub could not read or store the count, so it sends no reply.
    StoreFailed,
    /// A message of the wrong kind, version or length, or a SPAKE2 message from the wrong side or not on the curve.
    Malformed,
    /// The other side's proof of the code did not check: the two codes differ, or the proof was altered.
    WrongCode,
    /// A seal did not open although the proof checked: the message was altered after it was sealed.
    Tampered,
    /// The other side's hold proof did not check: it does not hold the private key of the X25519 key it sent.
    NotHolder,
    /// A code that is not [`CODE_DIGITS`] decimal digits, or is trivial.
    BadCode,
    /// A secret of one's own that clamps to the scalar an all-zero buffer gives (a buffer never filled in, never a key;
    /// RFC 7748 §5), or a peer key whose exchange gives all zero (a low-order point, RFC 7748 §6.1).
    ZeroKey,
    /// The hub's table did not take the entry: the status it gave (`np_pairing_status_t`, never [`STATUS_PAIRED`]), under
    /// the hub's proof. The app is not paired, and keeps nothing of the hub.
    TableRefused(u8),
}

/// `np_pairing_status_t`'s `NP_PAIRING_OK`: the status with which the table took an entry.
pub const STATUS_PAIRED: u8 = 0;

/// The hub's store failed to read or keep a count.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StoreError;

/// Where the hub keeps its count of failed attempts: on the hub, across power cycles (`REQ-SIMFW-41` (e); the hub's Config
/// store, not built). The module reads it and writes it within one call, never across calls, so the hub must not run two
/// calls of this module at once: it runs them in one task, or locks around each, as `np_pairing_table.h` asks of the table.
/// A store that cannot read its count says so, and the module refuses the attempt: it never guesses a count.
pub trait AttemptStore {
    /// The failed attempts, as stored now (0 when none has been stored yet). `Err` when they cannot be read.
    fn failures(&self) -> Result<u32, StoreError>;
    /// Store `failures`, durably, before returning. `Err` when it could not be stored.
    fn set_failures(&mut self, failures: u32) -> Result<(), StoreError>;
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

    fn bytes(&self) -> [u8; ENTRY_LEN] {
        let mut b = [0u8; ENTRY_LEN];
        b[0] = self.role;
        b[1..1 + KEY_LEN].copy_from_slice(&self.x25519_pub);
        b[1 + KEY_LEN..].copy_from_slice(&self.ed25519_pub);
        b
    }

    fn from_bytes(b: &[u8]) -> TableEntry {
        TableEntry { role: b[0], x25519_pub: key_at(b, 1), ed25519_pub: key_at(b, 1 + KEY_LEN) }
    }
}

/// What the app holds once the hub's table took its entry: the hub's X25519 public key, whose secret half the hub has
/// proved it holds.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Paired {
    pub hub_x25519_pub: [u8; KEY_LEN],
}

/// The X25519 public key of a static secret (RFC 7748 §6.1): what each side sends.
pub fn x25519_public(secret: &[u8; KEY_LEN]) -> [u8; KEY_LEN] {
    x25519(*secret, X25519_BASEPOINT_BYTES)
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

fn mac(key: &[u8; 32], parts: &[&[u8]]) -> Hmac<Sha256> {
    let mut m = <Hmac<Sha256> as Mac>::new_from_slice(key).expect("HMAC takes a key of any length");
    for part in parts {
        m.update(part);
    }
    m
}

fn proof(key: &[u8; 32], side: &[u8], t: &[u8; 32]) -> [u8; PROOF_LEN] {
    mac(key, &[side, t]).finalize().into_bytes().into()
}

/// Constant time, by the MAC's own verification.
fn proof_ok(key: &[u8; 32], side: &[u8], t: &[u8; 32], given: &[u8]) -> bool {
    mac(key, &[side, t]).verify_slice(given).is_ok()
}

/// The static-static X25519 secret, refused when it is all zero (RFC 7748 §6.1: a low-order peer key). The check reads
/// every byte, so its time does not depend on where a byte is set.
fn static_shared(secret: &[u8; KEY_LEN], peer: &[u8; KEY_LEN]) -> Result<Zeroizing<[u8; KEY_LEN]>, Refusal> {
    let shared = Zeroizing::new(x25519(*secret, *peer));
    if shared.iter().fold(0u8, |acc, b| acc | b) == 0 {
        Err(Refusal::ZeroKey)
    } else {
        Ok(shared)
    }
}

fn hold_key(shared: &[u8; KEY_LEN], t: &[u8; 32]) -> Zeroizing<[u8; 32]> {
    let mut k = Zeroizing::new([0u8; 32]);
    Hkdf::<Sha256>::new(Some(t), shared).expand(b"np-hub-pair-hold", &mut *k).expect("32 bytes is a valid HKDF length");
    k
}

fn hold_proof(key: &[u8; 32], side: &[u8], t: &[u8; 32], entry: &[u8; ENTRY_LEN]) -> [u8; PROOF_LEN] {
    mac(key, &[side, t, entry]).finalize().into_bytes().into()
}

fn hold_ok(key: &[u8; 32], side: &[u8], t: &[u8; 32], entry: &[u8; ENTRY_LEN], given: &[u8]) -> bool {
    mac(key, &[side, t, entry]).verify_slice(given).is_ok()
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

fn all_zero(key: &[u8; KEY_LEN]) -> bool {
    key.iter().fold(0u8, |acc, b| acc | b) == 0
}

/// Whether a secret clamps (RFC 7748 §5) to the scalar an all-zero buffer gives. Clamping clears bits 0 to 2 and 255 and
/// sets bit 254, so the 32 buffers that differ from zero only in those bits make the same key, from a secret never filled in.
fn unset_secret(secret: &[u8; KEY_LEN]) -> bool {
    let mut k = Zeroizing::new(*secret);
    k[0] &= 0b1111_1000;
    k[31] &= 0b0011_1111;
    all_zero(&k)
}

// ─── the hub ───────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The hub between its reply and the app's keys: the keys and the hub's secret, and nothing of the code. If the window
/// closes first, [`hub_take_keys`] refuses the keys; the attempt stays counted, as it does when the app never answers.
pub struct HubAwaitingKeys {
    keys: Keys,
    hub_secret: Zeroizing<[u8; KEY_LEN]>,
}

/// The hub after it took the app's entry, until it answers with the status its table gave it.
pub struct HubAnswer {
    h2a: Zeroizing<[u8; 32]>,
    transcript: [u8; 32],
    hub_hold: [u8; PROOF_LEN],
}

/// Stage 1 on the hub: answer an app's `START`. `code` is the hub's own code, `window_open` says whether the physical action
/// has opened the pairing window, and `hub_secret` is the hub's X25519 static private key. The attempt is counted in
/// `store` before this returns, and a count that cannot be read or stored refuses it, so `REPLY` exists only once its count
/// is stored. A refusal changes nothing in the store.
pub fn hub_reply<S: AttemptStore + ?Sized, R: RngCore + CryptoRng>(
    code: &str,
    store: &mut S,
    window_open: bool,
    start: &[u8],
    hub_secret: &[u8; KEY_LEN],
    rng: &mut R,
) -> Result<(HubAwaitingKeys, Vec<u8>), Refusal> {
    if !window_open {
        return Err(Refusal::WindowClosed);
    }
    // Refused at the limit before any work; the count is read again, and stored, once the reply is made.
    if store.failures().map_err(|_| Refusal::StoreFailed)? >= FAILURE_LIMIT {
        return Err(Refusal::LimitReached);
    }
    let code = parse_code(code)?;
    if unset_secret(hub_secret) {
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
    reply.extend_from_slice(&seal(&keys.h2a, 0, KIND_REPLY, &keys.transcript, &x25519_public(hub_secret)));
    debug_assert_eq!(reply.len(), REPLY_LEN);
    // The attempt counts from here, because the reply lets its sender test one guess. The count is read and stored with
    // nothing between them, before the reply leaves.
    let failures = store.failures().map_err(|_| Refusal::StoreFailed)?;
    if failures >= FAILURE_LIMIT {
        return Err(Refusal::LimitReached);
    }
    store.set_failures(failures + 1).map_err(|_| Refusal::StoreFailed)?;
    Ok((HubAwaitingKeys { keys, hub_secret: Zeroizing::new(*hub_secret) }, reply))
}

/// Stage 2 on the hub: take the app's `KEYS`, while the window is still open. Once the app's proof of the code checks, the
/// count is reset (design §7: a successful pairing resets the counter; a reset that cannot be stored leaves the count
/// higher, which only refuses sooner). Then the seal must open and the app's hold proof must check, and the hub returns the
/// entry the app sent, for its table, and the state that answers. A closed window, a proof that does not check, or a
/// message too malformed to test leaves the attempt counted, and writes nothing.
pub fn hub_take_keys<S: AttemptStore + ?Sized>(
    awaiting: HubAwaitingKeys,
    store: &mut S,
    window_open: bool,
    keys_msg: &[u8],
) -> Result<(TableEntry, HubAnswer), Refusal> {
    let HubAwaitingKeys { keys: k, hub_secret } = awaiting;
    if !window_open {
        return Err(Refusal::WindowClosed);
    }
    let rest = body(keys_msg, KIND_KEYS, KEYS_LEN)?;
    let (given_proof, sealed) = rest.split_at(PROOF_LEN);
    if !proof_ok(&k.proof, b"app", &k.transcript, given_proof) {
        return Err(Refusal::WrongCode);
    }
    let _ = store.set_failures(0);
    let plain = open(&k.a2h, 0, KIND_KEYS, &k.transcript, sealed)?;
    let entry = TableEntry::from_bytes(&plain[..ENTRY_LEN]);
    let bytes = entry.bytes();
    let hold = hold_key(&*static_shared(&hub_secret, &entry.x25519_pub)?, &k.transcript);
    if !hold_ok(&hold, b"app", &k.transcript, &bytes, &plain[ENTRY_LEN..]) {
        return Err(Refusal::NotHolder);
    }
    let hub_hold = hold_proof(&hold, b"hub", &k.transcript, &bytes);
    Ok((entry, HubAnswer { h2a: k.h2a, transcript: k.transcript, hub_hold }))
}

/// The hub's answer: `RESULT`, carrying the status its table gave the entry (`np_pairing_status_t`; 0 when it was taken) and
/// the hub's hold proof.
pub fn hub_result(answer: HubAnswer, status: u8) -> Vec<u8> {
    let mut plain = [0u8; 1 + PROOF_LEN];
    plain[0] = status;
    plain[1..].copy_from_slice(&answer.hub_hold);
    let mut m = header(KIND_RESULT, RESULT_LEN);
    m.extend_from_slice(&seal(&answer.h2a, 1, KIND_RESULT, &answer.transcript, &plain));
    debug_assert_eq!(m.len(), RESULT_LEN);
    m
}

// ─── the app ───────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The app between its `START` and the hub's `REPLY`: its SPAKE2 state and the entry it will send.
pub struct AppStart {
    spake: Spake2<Ed25519Group>,
    msg: Vec<u8>,
    secret: Zeroizing<[u8; KEY_LEN]>,
    entry: TableEntry,
}

/// The app after its `KEYS`, until the hub's `RESULT`.
pub struct AppAwaitingResult {
    h2a: Zeroizing<[u8; 32]>,
    transcript: [u8; 32],
    hold: Zeroizing<[u8; 32]>,
    entry: [u8; ENTRY_LEN],
    hub_pub: [u8; KEY_LEN],
}

/// Stage 1 on the app: start with the code the person typed and the app's identity: its role, its X25519 static private key
/// (its public key is made from it) and, for the admin, its Ed25519 signing public key (all zero for a user). Returns the
/// state and `START`.
pub fn app_start<R: RngCore + CryptoRng>(
    code: &str,
    role: u8,
    x25519_secret: &[u8; KEY_LEN],
    ed25519_pub: &[u8; KEY_LEN],
    rng: &mut R,
) -> Result<(AppStart, Vec<u8>), Refusal> {
    let code = parse_code(code)?;
    if unset_secret(x25519_secret) {
        return Err(Refusal::ZeroKey);
    }
    let (spake, msg) = Spake2::<Ed25519Group>::start_a_with_rng(
        &Password::new(&code[..]),
        &Identity::new(APP_ID),
        &Identity::new(HUB_ID),
        &mut *rng,
    );
    let mut start = header(KIND_START, START_LEN);
    start.extend_from_slice(&msg);
    debug_assert_eq!(start.len(), START_LEN);
    let entry = TableEntry { role, x25519_pub: x25519_public(x25519_secret), ed25519_pub: *ed25519_pub };
    Ok((AppStart { spake, msg, secret: Zeroizing::new(*x25519_secret), entry }, start))
}

/// Stages 1 and 2 on the app: read the hub's `REPLY`, check the hub's proof of the code first, and send the app's entry
/// with its hold proof. Returns the state that waits for the hub's answer, and `KEYS`.
pub fn app_reply(start: AppStart, reply: &[u8]) -> Result<(AppAwaitingResult, Vec<u8>), Refusal> {
    let AppStart { spake, msg, secret, entry } = start;
    let rest = body(reply, KIND_REPLY, REPLY_LEN)?;
    let (hub_msg, rest) = rest.split_at(SPAKE_MSG_LEN);
    let (hub_proof, sealed) = rest.split_at(PROOF_LEN);
    let shared = Zeroizing::new(spake.finish(hub_msg).map_err(|_| Refusal::Malformed)?);
    let k = derive(&shared, &msg, hub_msg);
    if !proof_ok(&k.proof, b"hub", &k.transcript, hub_proof) {
        return Err(Refusal::WrongCode);
    }
    let hub_pub = key_at(&open(&k.h2a, 0, KIND_REPLY, &k.transcript, sealed)?, 0);
    let hold = hold_key(&*static_shared(&secret, &hub_pub)?, &k.transcript);
    let bytes = entry.bytes();
    let mut plain = Zeroizing::new([0u8; ENTRY_LEN + PROOF_LEN]);
    plain[..ENTRY_LEN].copy_from_slice(&bytes);
    plain[ENTRY_LEN..].copy_from_slice(&hold_proof(&hold, b"app", &k.transcript, &bytes));
    let mut keys_msg = header(KIND_KEYS, KEYS_LEN);
    keys_msg.extend_from_slice(&proof(&k.proof, b"app", &k.transcript));
    keys_msg.extend_from_slice(&seal(&k.a2h, 0, KIND_KEYS, &k.transcript, &plain[..]));
    debug_assert_eq!(keys_msg.len(), KEYS_LEN);
    Ok((AppAwaitingResult { h2a: k.h2a, transcript: k.transcript, hold, entry: bytes, hub_pub }, keys_msg))
}

/// The end on the app: the hub's answer opens, and its hold proof checks, before the app learns the status. Only when the
/// table took the entry ([`STATUS_PAIRED`]) does the app keep the hub's key; any other status is [`Refusal::TableRefused`].
pub fn app_result(awaiting: AppAwaitingResult, result: &[u8]) -> Result<Paired, Refusal> {
    let sealed = body(result, KIND_RESULT, RESULT_LEN)?;
    let plain = open(&awaiting.h2a, 1, KIND_RESULT, &awaiting.transcript, sealed)?;
    if !hold_ok(&awaiting.hold, b"hub", &awaiting.transcript, &awaiting.entry, &plain[1..]) {
        return Err(Refusal::NotHolder);
    }
    match plain[0] {
        STATUS_PAIRED => Ok(Paired { hub_x25519_pub: awaiting.hub_pub }),
        status => Err(Refusal::TableRefused(status)),
    }
}

// ─── tests that need the module's own parts: a peer that does not follow it ──────────────────────────────────────────────

#[cfg(test)]
#[path = "tests/hub_pairing.rs"]
mod tests;

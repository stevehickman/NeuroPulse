//! A session between a paired app and the hub, and its sealed messages: stage 3 of the `OI-SIMFW-71` secure channel
//! (`CLAUDE.md` §23; NP-SIM-FW-001 §39, `REQ-SIMFW-43`, `REQ-SIMFW-44`; design §4.3 of
//! `docs/human-input/oi-simfw-71-secure-channel-design.md`).
//!
//! **PROTOTYPE GRADE. Not independently reviewed; nothing here may ship before it is** (`OI-SIMFW-84`). The handshake
//! crate, `clatter`, says of itself that it has had no formal audit.
//!
//! # The session start
//! The published pattern `Noise_IK_25519_AESGCM_SHA256` of the Noise Protocol Framework (revision 34), run by `clatter`
//! 2.3.0. **Why IK:** pairing has already given the app the hub's static key and the hub the app's, so one round trip
//! proves both and makes new keys; the design chose it (§4.3) and the principal ruled for a crate and not a hand-written
//! handshake (§14 Q6). **Why this suite:** X25519, AES-256-GCM and SHA-256 are what the pairing already uses.
//!
//! | message | sent by | after the kind and version |
//! |---------|---------|----------------------------|
//! | `START` (5) | app | Noise message 1 (`e, es, s, ss`), empty payload: 96 bytes |
//! | `ANSWER` (6) | hub | Noise message 2 (`e, ee, se`), empty payload: 48 bytes |
//! | `CONFIRM` (7) | app | the app's sealed message number 0, empty |
//!
//! **Why `CONFIRM`.** An attacker can record a `START` and send it again: the hub cannot tell, and would answer. So the hub
//! holds only a [`HubStarting`], which can send nothing, until a message sealed under the new keys arrives. That is the
//! Noise specification's own advice (§7.7: the responder's first message is only weakly authenticated, and what it sends
//! has its full protection only after the initiator's next message). A caller with a session already running
//! keeps it until the new one is confirmed, so a replayed `START` ends nothing. The handshake payloads are empty because the
//! first has only weak forward secrecy and no replay protection (design §4.3).
//!
//! # Sealed messages
//! Kind (1 byte), version (1), number (8, big-endian), then the ciphertext and its 16-byte tag. The two keys and the seal
//! are the Noise handshake's own (`Split`, `EncryptWithAd`); the number is the Noise nonce, one count per direction from 0.
//! **Two things are chosen here, and are for the outside reviewer** (`OI-SIMFW-87`):
//! - **The number is sent openly, and a missing one is a gap** (the specification's §11.4, out-of-order transport messages,
//!   allows an explicit nonce). A radio notification can be lost, and one lost message must not end a recording. Numbers only go
//!   up: a repeated, old or reordered message is refused, with no window that would take one late.
//! - **The kind, version and number are the seal's associated data.** Noise's own transport messages have none. Without it
//!   the kind could be changed in flight.
//!
//! A message that does not open is refused and changes nothing: the session goes on, and the next good message opens. The
//! receiver moves its count only after a seal has opened, so a forged number cannot make it skip real messages.
//!
//! # The end
//! [`Session::end`] seals an `END` and wipes this side's keys; opening one wipes the other side's. `END` has a number, so
//! messages lost just before it are counted too. **A link that drops without `END` is an interruption, not an end:** the
//! caller must say so, and drops the [`Session`], which wipes its keys.
//!
//! # Secret erasure
//! The long-term secret's copy, the ephemeral secret, the handshake state and the session keys are wiped when dropped
//! (`Zeroize`). **What the libraries do not wipe** (`OI-SIMFW-86`): copies left on the stack when a value moves, the hash
//! and HMAC states inside `clatter`, and the copies of a secret its functions take by value.

use clatter::bytearray::SensitiveByteArray;
use clatter::cipherstate::CipherState;
use clatter::crypto::cipher::AesGcm;
use clatter::crypto::dh::X25519;
use clatter::crypto::hash::Sha256;
use clatter::handshakepattern::noise_ik;
use clatter::traits::{Dh, Handshaker};
use clatter::{KeyPair, NqHandshakeCore};
use rand_core::{CryptoRng, RngCore};
use zeroize::Zeroizing;

use crate::hub_pairing::{unset_secret, KEY_LEN};

/// The wire's version. It is in the handshake's prologue, so two ends of different versions do not agree on keys.
pub const VERSION: u8 = 1;
/// Each message's kind. They follow the pairing's (1 to 4), so one stream can carry both.
pub const KIND_START: u8 = 5;
pub const KIND_ANSWER: u8 = 6;
pub const KIND_CONFIRM: u8 = 7;
pub const KIND_COMMAND: u8 = 8;
pub const KIND_EEG: u8 = 9;
pub const KIND_END: u8 = 10;
pub const KIND_DESCRIPTION: u8 = 11;

/// AES-GCM's tag.
pub const TAG_LEN: usize = 16;
/// The open part of a sealed message: kind, version, number.
pub const HEAD_LEN: usize = 2 + 8;
/// What sealing adds to a message.
pub const SEAL_OVERHEAD: usize = HEAD_LEN + TAG_LEN;
/// The longest sealed message: the longest attribute value Bluetooth allows (Core Specification, Vol 3, Part F, §3.2.9),
/// and the hub's longest GATT write (`NP_GATT_STREAM_WRITE_MAX`).
pub const MAX_SEALED_LEN: usize = 512;

/// Each handshake message's whole length.
pub const START_LEN: usize = 2 + KEY_LEN + (KEY_LEN + TAG_LEN) + TAG_LEN;
pub const ANSWER_LEN: usize = 2 + KEY_LEN + TAG_LEN;
pub const CONFIRM_LEN: usize = SEAL_OVERHEAD;
pub const END_LEN: usize = SEAL_OVERHEAD;

/// How many messages one direction's key seals, `END` included. RFC 8446 §5.5 lets one AES-GCM key seal 2^24.5 records of 16 KiB;
/// ours are 512 bytes at most, so 2^24 is inside it. At 100 messages a second it is 46 hours. Then a new session starts.
pub const MESSAGE_LIMIT: u64 = 1 << 24;

const PROLOGUE: &[u8] = &[b'n', b'p', b'-', b'h', b'u', b'b', b'-', b's', b'e', b's', b's', b'i', b'o', b'n', VERSION];

/// Why a step refused.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Refusal {
    /// A message of the wrong kind, version or length.
    Malformed,
    /// The handshake did not check: the other end does not hold the key it is paired under, or the message was altered.
    NotPeer,
    /// The app proved its key, but it is not one the hub is paired with.
    NotPaired,
    /// A seal did not open: altered, truncated, or sealed in another session, for the other direction, or for another place.
    Tampered,
    /// A number already taken or passed: a repeated, old or reordered message.
    Old,
    /// The caller's random source failed, or gave a buffer that was never filled in.
    NoRandom,
    /// A long-term secret that was never filled in (`REQ-SIMFW-42` (d)).
    ZeroKey,
    /// The caller's buffer is too small, or the message is longer than [`MAX_SEALED_LEN`] allows.
    TooLong,
    /// This direction has sealed [`MESSAGE_LIMIT`] messages but one: only `END` is left. Start a new session.
    Exhausted,
    /// The session has ended, and its keys are gone.
    Ended,
}

/// The random source `clatter` asks its handshake type to have. It has none to give: this module always hands `clatter`
/// the ephemeral key it made from the caller's bytes, so nothing draws on this, and if anything did it would stop.
#[derive(Clone, Default)]
struct NoRandomSource;

impl RngCore for NoRandomSource {
    fn next_u32(&mut self) -> u32 {
        unreachable!("the handshake is always given its ephemeral key")
    }
    fn next_u64(&mut self) -> u64 {
        unreachable!("the handshake is always given its ephemeral key")
    }
    fn fill_bytes(&mut self, _: &mut [u8]) {
        unreachable!("the handshake is always given its ephemeral key")
    }
    fn try_fill_bytes(&mut self, _: &mut [u8]) -> Result<(), rand_core::Error> {
        unreachable!("the handshake is always given its ephemeral key")
    }
}

impl CryptoRng for NoRandomSource {}

type Noise = NqHandshakeCore<X25519, AesGcm, Sha256, NoRandomSource>;

fn key_pair(secret: &[u8; KEY_LEN]) -> KeyPair<[u8; KEY_LEN], SensitiveByteArray<[u8; KEY_LEN]>> {
    let secret = SensitiveByteArray::new(*secret);
    KeyPair::new(X25519::pubkey(&secret), secret)
}

/// An ephemeral secret from the caller's random source, refused when the source fails or leaves the buffer unfilled.
fn ephemeral<R: RngCore + CryptoRng>(rng: &mut R) -> Result<Zeroizing<[u8; KEY_LEN]>, Refusal> {
    let mut e = Zeroizing::new([0u8; KEY_LEN]);
    rng.try_fill_bytes(&mut *e).map_err(|_| Refusal::NoRandom)?;
    if unset_secret(&e) {
        return Err(Refusal::NoRandom);
    }
    Ok(e)
}

/// The handshake's state for one side: the app when `hub_pub` is given.
fn noise(prologue: &[u8], secret: &[u8; KEY_LEN], ephemeral: &[u8; KEY_LEN], hub_pub: Option<&[u8; KEY_LEN]>) -> Noise {
    Noise::new(
        noise_ik(),
        prologue,
        hub_pub.is_some(),
        Some(key_pair(secret)),
        Some(key_pair(ephemeral)),
        hub_pub.copied(),
        None,
    )
    .expect("IK is given every key it names")
}

fn body(msg: &[u8], kind: u8, len: usize) -> Result<&[u8], Refusal> {
    if msg.len() == len && msg[0] == kind && msg[1] == VERSION {
        Ok(&msg[2..])
    } else {
        Err(Refusal::Malformed)
    }
}

// ─── the session start ─────────────────────────────────────────────────────────────────────────────────────────────────

/// The app between its `START` and the hub's `ANSWER`.
pub struct AppStarting(Noise);

/// The hub between its `ANSWER` and the app's `CONFIRM`. It can send nothing: until then the `START` it answered may be an
/// old one sent again.
pub struct HubStarting {
    session: Session,
    app: [u8; KEY_LEN],
}

/// The app starts a session with the hub it is paired with: `secret` is its X25519 static private key, `hub_pub` the key
/// pairing gave it. A new session uses a new call, so it never reuses an ephemeral key.
pub fn app_start<R: RngCore + CryptoRng>(
    secret: &[u8; KEY_LEN],
    hub_pub: &[u8; KEY_LEN],
    rng: &mut R,
) -> Result<(AppStarting, [u8; START_LEN]), Refusal> {
    if unset_secret(secret) {
        return Err(Refusal::ZeroKey);
    }
    let mut hs = noise(PROLOGUE, secret, &*ephemeral(rng)?, Some(hub_pub));
    let mut msg = [0u8; START_LEN];
    msg[..2].copy_from_slice(&[KIND_START, VERSION]);
    hs.write_message(&[], &mut msg[2..]).map_err(|_| Refusal::NotPeer)?;
    Ok((AppStarting(hs), msg))
}

/// The hub answers a `START`. `is_paired` says whether the hub's table holds the app key the message proved; an app it does
/// not hold is refused, and gets no answer.
pub fn hub_answer<R: RngCore + CryptoRng>(
    start: &[u8],
    secret: &[u8; KEY_LEN],
    is_paired: impl FnOnce(&[u8; KEY_LEN]) -> bool,
    rng: &mut R,
) -> Result<(HubStarting, [u8; ANSWER_LEN]), Refusal> {
    let start = body(start, KIND_START, START_LEN)?;
    if unset_secret(secret) {
        return Err(Refusal::ZeroKey);
    }
    let mut hs = noise(PROLOGUE, secret, &*ephemeral(rng)?, None);
    hs.read_message(start, &mut []).map_err(|_| Refusal::NotPeer)?;
    let app = hs.get_remote_static().ok_or(Refusal::NotPeer)?;
    if !is_paired(&app) {
        return Err(Refusal::NotPaired);
    }
    let mut msg = [0u8; ANSWER_LEN];
    msg[..2].copy_from_slice(&[KIND_ANSWER, VERSION]);
    hs.write_message(&[], &mut msg[2..]).map_err(|_| Refusal::NotPeer)?;
    Ok((HubStarting { session: Session::new(hs)?, app }, msg))
}

/// The app reads the hub's `ANSWER`, which proves the hub holds its key, and has a session. It sends the `CONFIRM` returned
/// here before anything else.
pub fn app_finish(starting: AppStarting, answer: &[u8]) -> Result<(Session, [u8; CONFIRM_LEN]), Refusal> {
    let AppStarting(mut hs) = starting;
    hs.read_message(body(answer, KIND_ANSWER, ANSWER_LEN)?, &mut []).map_err(|_| Refusal::NotPeer)?;
    let mut session = Session::new(hs)?;
    let mut confirm = [0u8; CONFIRM_LEN];
    session.seal_kind(KIND_CONFIRM, &[], &mut confirm)?;
    Ok((session, confirm))
}

impl HubStarting {
    /// The key of the app that asked, as the hub's table holds it.
    pub fn app(&self) -> &[u8; KEY_LEN] {
        &self.app
    }

    /// The app's `CONFIRM` opened, so the app is here now and the session begins. Any other message ends the attempt.
    pub fn confirmed(mut self, confirm: &[u8]) -> Result<Session, Refusal> {
        body(confirm, KIND_CONFIRM, CONFIRM_LEN)?;
        if self.session.open_kind(confirm, &mut [])? != 0 {
            return Err(Refusal::Malformed);
        }
        Ok(self.session)
    }
}

// ─── sealed messages ───────────────────────────────────────────────────────────────────────────────────────────────────

/// What a sealed message holds.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Content {
    /// A command to the hub, or its reply. Its layout is not defined here.
    Command,
    /// One EEG message (`eeg_message.rs`).
    Eeg,
    /// What this session's EEG readings mean: scale, rate and electrodes (`eeg_message::Description`).
    Description,
}

/// A message that opened.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Opened {
    pub what: What,
    /// How many messages before this one never came. They will be refused if they come now.
    pub missing: u64,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum What {
    /// The content, and how many bytes of the caller's buffer it fills.
    Message(Content, usize),
    /// The other side ended the session on purpose. This side's keys are wiped too.
    End,
}

struct Keys {
    send: CipherState<AesGcm>,
    receive: CipherState<AesGcm>,
}

/// One side of a running session. It cannot be copied, and dropping it wipes its keys.
pub struct Session {
    /// `None` once the session has ended.
    keys: Option<Keys>,
    /// The lowest number still taken from the other side.
    expected: u64,
}

impl Session {
    fn new(hs: Noise) -> Result<Session, Refusal> {
        let app = hs.is_initiator();
        let k = hs.finalize().map_err(|_| Refusal::NotPeer)?.take();
        let (send, receive) = if app {
            (k.initiator_to_responder, k.responder_to_initiator)
        } else {
            (k.responder_to_initiator, k.initiator_to_responder)
        };
        Ok(Session { keys: Some(Keys { send, receive }), expected: 0 })
    }

    /// Seal `plain` into `out`, and return the sealed length. Refused when it would be longer than [`MAX_SEALED_LEN`] or
    /// than `out`, and then no number is spent.
    pub fn seal(&mut self, content: Content, plain: &[u8], out: &mut [u8]) -> Result<usize, Refusal> {
        let keys = self.keys.as_ref().ok_or(Refusal::Ended)?;
        if keys.send.get_nonce() >= MESSAGE_LIMIT - 1 {
            return Err(Refusal::Exhausted);
        }
        let kind = match content {
            Content::Command => KIND_COMMAND,
            Content::Eeg => KIND_EEG,
            Content::Description => KIND_DESCRIPTION,
        };
        self.seal_kind(kind, plain, out)
    }

    /// End the session: the `END` to send, and this side's keys are wiped. The other side learns from its number how many of
    /// the last messages it missed.
    pub fn end(&mut self) -> Result<[u8; END_LEN], Refusal> {
        let mut msg = [0u8; END_LEN];
        let sealed = self.seal_kind(KIND_END, &[], &mut msg);
        self.keys = None;
        sealed.map(|_| msg)
    }

    /// Open a message into `out`. A refusal changes nothing, writes nothing that did not check, and leaves the session
    /// running.
    pub fn open(&mut self, msg: &[u8], out: &mut [u8]) -> Result<Opened, Refusal> {
        let what = match msg.first() {
            Some(&KIND_COMMAND) => What::Message(Content::Command, msg.len().saturating_sub(SEAL_OVERHEAD)),
            Some(&KIND_EEG) => What::Message(Content::Eeg, msg.len().saturating_sub(SEAL_OVERHEAD)),
            Some(&KIND_DESCRIPTION) => What::Message(Content::Description, msg.len().saturating_sub(SEAL_OVERHEAD)),
            Some(&KIND_END) if msg.len() == END_LEN => What::End,
            _ => return Err(Refusal::Malformed),
        };
        let missing = self.open_kind(msg, out)?;
        if what == What::End {
            self.keys = None;
        }
        Ok(Opened { what, missing })
    }

    /// Whether the session has ended on purpose, by either side.
    pub fn has_ended(&self) -> bool {
        self.keys.is_none()
    }

    fn seal_kind(&mut self, kind: u8, plain: &[u8], out: &mut [u8]) -> Result<usize, Refusal> {
        let send = &mut self.keys.as_mut().ok_or(Refusal::Ended)?.send;
        let len = plain.len() + SEAL_OVERHEAD;
        if len > MAX_SEALED_LEN || out.len() < len {
            return Err(Refusal::TooLong);
        }
        let (head, sealed) = out[..len].split_at_mut(HEAD_LEN);
        head[..2].copy_from_slice(&[kind, VERSION]);
        head[2..].copy_from_slice(&send.get_nonce().to_be_bytes());
        send.encrypt_with_ad(head, plain, sealed).map_err(|_| Refusal::Exhausted)?;
        Ok(len)
    }

    /// Open `msg` whatever its kind, and return how many before it are missing.
    fn open_kind(&mut self, msg: &[u8], out: &mut [u8]) -> Result<u64, Refusal> {
        let receive = &mut self.keys.as_mut().ok_or(Refusal::Ended)?.receive;
        if msg.len() < SEAL_OVERHEAD || msg.len() > MAX_SEALED_LEN || msg[1] != VERSION {
            return Err(Refusal::Malformed);
        }
        let (head, sealed) = msg.split_at(HEAD_LEN);
        let mut number = [0u8; 8];
        number.copy_from_slice(&head[2..]);
        let number = u64::from_be_bytes(number);
        if number < self.expected {
            return Err(Refusal::Old);
        }
        // No sender uses a number past the limit (`seal`, `end`), so this only stops a forged one.
        if number >= MESSAGE_LIMIT {
            return Err(Refusal::Malformed);
        }
        let plain = out.get_mut(..sealed.len() - TAG_LEN).ok_or(Refusal::TooLong)?;
        receive.set_nonce(number);
        if receive.decrypt_with_ad(head, sealed, plain).is_err() {
            plain.fill(0);
            return Err(Refusal::Tampered);
        }
        let missing = number - self.expected;
        self.expected = number + 1;
        Ok(missing)
    }
}

#[cfg(test)]
#[path = "tests/hub_session.rs"]
mod tests;

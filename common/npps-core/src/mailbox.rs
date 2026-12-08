//! The T2 sealed mailbox, the half that runs on a device (`NP-API-001` §3.0; `docs/reference/consent-engine.md` `REQ-CONSENT-30`
//! to `REQ-CONSENT-32`; the principal, 2026-12-08, `OI-PRIV-96` and `OI-PRIV-100`).
//!
//! A clinician grant gets its own keys, made from one 32-byte seed on the device where the grant is made and kept with the grant in
//! the person's sealed consent store. The clinician's tool makes its own the same way. Every message between the two is sealed to the
//! recipient and signed inside by the sender, so the server that stores it can neither read it nor alter it undetected, and NeurOne
//! holds no key. This file is the only place the forms, the sealing and the signatures are decided; every platform, and the
//! clinician's tool when it is built, reaches it through `migration_json` (`CLAUDE.md` §22).
//!
//! **The in-room exchange.** The clinician's tool shows a code ([`OFFER_FORM`]) holding its two public keys and a one-time nonce of
//! [`NONCE_BYTES`] random bytes. The person's phone scans it and answers with a reply sealed to the clinician's key. The reply carries
//! the nonce, the person's public keys, the grant's two queue identifiers, a hash of each of the person's queue capabilities and the
//! grant's expiry day. It is signed by the person's key. It goes to the server under a handshake id derived from the nonce
//! ([`handshake_id`]), where the clinician's tool fetches it. Only someone who saw the code in the room knows the nonce, so a server
//! cannot put its own keys in a reply or make one up. No check code is compared, and the clinician's tool needs no camera.
//!
//! **Messages.** Every sealed message is [`MESSAGE_BYTES`] long, whatever it holds and whatever the grant reaches, so neither its size
//! nor a queue's sizes say how much was sent or at which tier. A message carries one chunk of the sender's backlog: as much as fits,
//! and the rest waits for the next day's message (`NP-API-001` §3.0, constant rate). The chunk is numbered, and the number and the
//! queue are signed with it, so a message cannot be replayed on another queue or put out of order unnoticed.
//!
//! Suite: DHKEM(X25519, HKDF-SHA256), HKDF-SHA256, AES-128-GCM, base mode (RFC 9180), the suite `held.rs` and `ohttp.rs` use, each
//! use with its own `info`; Ed25519 (RFC 8032) with the strict check. No new crate. The core takes its randomness from the host.
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `mailboxLayout` | none | `{messageBytes, maxChunkBytes, nonceBytes, queueBytes, capabilityBytes}` |
//! | `mailboxKeys` | `seed` (a secret, 32 bytes) | `{sealPublicKey, signPublicKey}` |
//! | `mailboxOfferMake` | `seed`, `nonce` (hex) | `{offer, handshakeId}`: the clinician's side |
//! | `mailboxOfferRead` | `offer` (the scanned text) | `{ok: true, sealPublicKey, signPublicKey, nonce, handshakeId}`, or `{ok: false}` |
//! | `mailboxReplySeal` | `seed`, `offer`, `toClinicianQueue`, `toPersonQueue`, `toClinicianCapability`, `toPersonCapability` (hex), `expiresAtDay`, `entropy` (a secret, 32 bytes) | `{handshakeId, sealed}` |
//! | `mailboxReplyOpen` | `seed`, `nonce`, `sealed` | `{ok: true, signPublicKey, sealPublicKey, toClinicianQueue, toPersonQueue, toClinicianCapabilityHash, toPersonCapabilityHash, expiresAtDay}`, or `{ok: false}`: the clinician's side |
//! | `mailboxSeal` | `seed`, `recipientSealPublicKey`, `queue`, `sequence`, `backlog` (hex), `entropy` | `{sealed, taken}`: `taken` bytes of the backlog went in |
//! | `mailboxOpen` | `seed`, `senderSignPublicKey`, `queue`, `sealed` | `{ok: true, sequence, chunk}`, or `{ok: false}` |
//! | `mailboxCapabilityHash` | `capability` (hex) | `{hash}`: what the server keeps in place of a capability |
//!
//! Anything wrong with what arrives from elsewhere (a scanned code, a reply, a message) answers `ok: false`, never an error, so a
//! host cannot tell a reader which check failed.

use crate::migration::{hex, unhex};
use crate::ohttp::HostEntropy;
use ed25519_dalek::{Signature, Signer, SigningKey, VerifyingKey};
use hpke::aead::AesGcm128;
use hpke::kdf::HkdfSha256;
use hpke::kem::X25519HkdfSha256;
use hpke::{Deserializable, Kem as KemTrait, OpModeR, OpModeS, Serializable};
use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use zeroize::Zeroizing;

type R<T> = Result<T, String>;
type Kem = X25519HkdfSha256;

/// The size of every sealed message, in bytes, in both directions and for every grant. **PROVISIONAL** (`UC-265`): a capacity
/// chosen on 2026-12-08 (`OI-PRIV-100` (3)), with no derivation behind it. A day's data larger than one message waits for the
/// following days, so a larger figure shortens the wait and costs every person the same upload every day, whatever they send.
pub const MESSAGE_BYTES: usize = 65_536;
/// The one-time nonce in the clinician's code: 128 bits, the security level of the suite (RFC 9180 §7.1, X25519 at 128 bits).
pub const NONCE_BYTES: usize = 16;
/// A queue identifier: 128 random bits, so two grants never pick the same one by chance.
pub const QUEUE_BYTES: usize = 16;
/// A capability: 256 random bits, a bearer secret the server keeps only as a SHA-256 hash.
pub const CAPABILITY_BYTES: usize = 32;
/// The clinician's code begins with this.
pub const OFFER_FORM: &str = "NPMBX1";
/// The reply's form name, inside the signed body.
pub const REPLY_FORM: &str = "NP-MBX-REPLY-V1";

const ENC_BYTES: usize = 32;
const TAG_BYTES: usize = 16;
const SIG_BYTES: usize = 64;
const SEQ_BYTES: usize = 8;
const LEN_BYTES: usize = 4;
/// The padded plaintext of a message: [`MESSAGE_BYTES`] less the encapsulated key and the tag.
const PLAIN_BYTES: usize = MESSAGE_BYTES - ENC_BYTES - TAG_BYTES;
/// The most backlog one message carries. Derived from [`MESSAGE_BYTES`]; it moves when that does.
pub const MAX_CHUNK_BYTES: usize = PLAIN_BYTES - SIG_BYTES - SEQ_BYTES - LEN_BYTES;

const SEAL_KEY_LABEL: &[u8] = b"np.mailbox.seal-key.v1";
const SIGN_KEY_LABEL: &[u8] = b"np.mailbox.sign-key.v1";
const HANDSHAKE_LABEL: &[u8] = b"np.mailbox.handshake.v1";
const REPLY_INFO: &[u8] = b"np.mailbox.reply.v1";
const MESSAGE_INFO: &[u8] = b"np.mailbox.message.v1";
const REPLY_SIGNED: &[u8] = b"np.mailbox.reply-signature.v1\n";
const MESSAGE_SIGNED: &[u8] = b"np.mailbox.message-signature.v1\n";

/// The grant's two keys, both derived from its seed under their own labels, so neither can stand in for the other.
struct Keys {
    seal_private: <Kem as KemTrait>::PrivateKey,
    seal_public: <Kem as KemTrait>::PublicKey,
    sign: SigningKey,
}

fn labelled(label: &[u8], seed: &[u8]) -> Zeroizing<[u8; 32]> {
    let mut h = Sha256::new();
    h.update(label);
    h.update(seed);
    Zeroizing::new(h.finalize().into())
}

fn keys(req: &Value) -> R<Keys> {
    let seed = crate::secret_io::secret(req, "seed", &[])?;
    if seed.len() != 32 {
        return Err("a mailbox seed is 32 bytes".into());
    }
    let (seal_private, seal_public) = Kem::derive_keypair(labelled(SEAL_KEY_LABEL, &seed).as_slice());
    let sign = SigningKey::from_bytes(&labelled(SIGN_KEY_LABEL, &seed));
    Ok(Keys { seal_private, seal_public, sign })
}

/// The handshake id a reply is posted under: the first [`QUEUE_BYTES`] of SHA-256 of the nonce under its label. It names nothing,
/// and only someone who saw the code can work it out.
pub fn handshake_id(nonce: &[u8]) -> String {
    let mut h = Sha256::new();
    h.update(HANDSHAKE_LABEL);
    h.update(nonce);
    hex(&h.finalize()[..QUEUE_BYTES])
}

fn capability_hash(capability: &[u8]) -> String {
    hex(&Sha256::digest(capability))
}

fn sized(req: &Value, name: &str, len: usize) -> R<Vec<u8>> {
    let v = unhex(req[name].as_str().ok_or_else(|| format!("{name} is required"))?, name)?;
    if v.len() != len {
        return Err(format!("{name} is {len} bytes"));
    }
    Ok(v)
}

fn entropy(req: &Value) -> R<HostEntropy> {
    let e = crate::secret_io::secret(req, "entropy", &[])?;
    if e.len() != 32 {
        return Err("a seal needs 32 bytes of entropy".into());
    }
    Ok(HostEntropy::new(e))
}

fn is_iso_day(s: &str) -> bool {
    let b = s.as_bytes();
    b.len() == 10
        && b[4] == b'-'
        && b[7] == b'-'
        && b.iter().enumerate().all(|(i, c)| i == 4 || i == 7 || c.is_ascii_digit())
}

fn is_hex_of(s: &str, len: usize) -> bool {
    s.len() == 2 * len && s.bytes().all(|b| matches!(b, b'0'..=b'9' | b'a'..=b'f'))
}

/// A scanned code read back: the clinician's two public keys and the nonce. `None` for anything that is not exactly an offer.
struct Offer {
    seal_public: Vec<u8>,
    sign_public: Vec<u8>,
    nonce: Vec<u8>,
}

fn read_offer(text: &str) -> Option<Offer> {
    let mut parts = text.split(':');
    if parts.next()? != OFFER_FORM {
        return None;
    }
    let (seal, sign, nonce) = (parts.next()?, parts.next()?, parts.next()?);
    if parts.next().is_some() || !is_hex_of(seal, 32) || !is_hex_of(sign, 32) || !is_hex_of(nonce, NONCE_BYTES) {
        return None;
    }
    let offer = Offer {
        seal_public: unhex(seal, "seal").ok()?,
        sign_public: unhex(sign, "sign").ok()?,
        nonce: unhex(nonce, "nonce").ok()?,
    };
    // Both keys must be keys: a code whose halves do not parse is not an offer.
    <Kem as KemTrait>::PublicKey::from_bytes(&offer.seal_public).ok()?;
    VerifyingKey::from_bytes(&<[u8; 32]>::try_from(offer.sign_public.as_slice()).ok()?).ok()?;
    Some(offer)
}

fn offer_make(req: &Value) -> R<Value> {
    let k = keys(req)?;
    let nonce = sized(req, "nonce", NONCE_BYTES)?;
    let offer = format!(
        "{OFFER_FORM}:{}:{}:{}",
        hex(&k.seal_public.to_bytes()),
        hex(k.sign.verifying_key().as_bytes()),
        hex(&nonce)
    );
    Ok(json!({ "offer": offer, "handshakeId": handshake_id(&nonce) }))
}

fn offer_read(req: &Value) -> Value {
    match req["offer"].as_str().and_then(read_offer) {
        Some(o) => json!({
            "ok": true,
            "sealPublicKey": hex(&o.seal_public),
            "signPublicKey": hex(&o.sign_public),
            "nonce": hex(&o.nonce),
            "handshakeId": handshake_id(&o.nonce),
        }),
        None => json!({ "ok": false }),
    }
}

fn reply_seal(req: &Value) -> R<Value> {
    let k = keys(req)?;
    let offer = req["offer"].as_str().and_then(read_offer).ok_or("offer is not a clinician's code")?;
    let to_clinician = sized(req, "toClinicianQueue", QUEUE_BYTES)?;
    let to_person = sized(req, "toPersonQueue", QUEUE_BYTES)?;
    if to_clinician == to_person {
        return Err("the two queues are different".into());
    }
    let cap_c = sized(req, "toClinicianCapability", CAPABILITY_BYTES)?;
    let cap_p = sized(req, "toPersonCapability", CAPABILITY_BYTES)?;
    let expires = req["expiresAtDay"].as_str().filter(|d| is_iso_day(d)).ok_or("expiresAtDay is a day, yyyy-MM-dd")?;
    // serde_json keeps an object's keys sorted, so the body is one byte sequence for one reply.
    let body = json!({
        "form": REPLY_FORM,
        "nonce": hex(&offer.nonce),
        "sealPublicKey": hex(&k.seal_public.to_bytes()),
        "signPublicKey": hex(k.sign.verifying_key().as_bytes()),
        "toClinicianQueue": hex(&to_clinician),
        "toPersonQueue": hex(&to_person),
        "toClinicianCapabilityHash": capability_hash(&cap_c),
        "toPersonCapabilityHash": capability_hash(&cap_p),
        "expiresAtDay": expires,
    })
    .to_string();
    let signature = k.sign.sign(&[REPLY_SIGNED, body.as_bytes()].concat()).to_bytes();
    let plain = [signature.as_slice(), body.as_bytes()].concat();
    let pk = <Kem as KemTrait>::PublicKey::from_bytes(&offer.seal_public).map_err(|_| "not a public key".to_string())?;
    let id = handshake_id(&offer.nonce);
    let mut rng = entropy(req)?;
    let (enc, mut ctx) = hpke::setup_sender::<AesGcm128, HkdfSha256, Kem, _>(&OpModeS::Base, &pk, REPLY_INFO, &mut rng)
        .map_err(|_| "could not seal the reply".to_string())?;
    let ct = ctx.seal(&plain, id.as_bytes()).map_err(|_| "could not seal the reply".to_string())?;
    Ok(json!({ "handshakeId": id, "sealed": hex(&[enc.to_bytes().to_vec(), ct].concat()) }))
}

fn reply_open(req: &Value) -> R<Value> {
    let k = keys(req)?;
    let nonce = sized(req, "nonce", NONCE_BYTES)?;
    let no = || Ok(json!({ "ok": false }));
    let Some(sealed) = req["sealed"].as_str().and_then(|s| unhex(s, "sealed").ok()) else { return no() };
    if sealed.len() <= ENC_BYTES {
        return no();
    }
    let id = handshake_id(&nonce);
    let Ok(enc) = <Kem as KemTrait>::EncappedKey::from_bytes(&sealed[..ENC_BYTES]) else { return no() };
    let Ok(mut ctx) = hpke::setup_receiver::<AesGcm128, HkdfSha256, Kem>(&OpModeR::Base, &k.seal_private, &enc, REPLY_INFO) else {
        return no();
    };
    let Ok(plain) = ctx.open(&sealed[ENC_BYTES..], id.as_bytes()) else { return no() };
    if plain.len() <= SIG_BYTES {
        return no();
    }
    let (sig, body) = plain.split_at(SIG_BYTES);
    let Ok(text) = std::str::from_utf8(body) else { return no() };
    let Ok(b) = serde_json::from_str::<Value>(text) else { return no() };
    // The body must be exactly what a reply seals: re-serialised, it is the same bytes, so nothing unsigned rides along.
    if b.to_string() != text || b["form"] != REPLY_FORM || b["nonce"].as_str() != Some(hex(&nonce).as_str()) {
        return no();
    }
    let field = |n: &str, len: usize| b[n].as_str().filter(|s| is_hex_of(s, len)).map(str::to_string);
    let (Some(sign_pk), Some(seal_pk), Some(q_c), Some(q_p), Some(h_c), Some(h_p)) = (
        field("signPublicKey", 32),
        field("sealPublicKey", 32),
        field("toClinicianQueue", QUEUE_BYTES),
        field("toPersonQueue", QUEUE_BYTES),
        field("toClinicianCapabilityHash", 32),
        field("toPersonCapabilityHash", 32),
    ) else {
        return no();
    };
    let Some(expires) = b["expiresAtDay"].as_str().filter(|d| is_iso_day(d)) else { return no() };
    let Ok(vk) = VerifyingKey::from_bytes(&<[u8; 32]>::try_from(unhex(&sign_pk, "sign").unwrap_or_default().as_slice()).unwrap_or([0; 32]))
    else {
        return no();
    };
    let Ok(sig) = <[u8; 64]>::try_from(sig) else { return no() };
    if vk.verify_strict(&[REPLY_SIGNED, body].concat(), &Signature::from_bytes(&sig)).is_err() || q_c == q_p {
        return no();
    }
    Ok(json!({
        "ok": true,
        "signPublicKey": sign_pk,
        "sealPublicKey": seal_pk,
        "toClinicianQueue": q_c,
        "toPersonQueue": q_p,
        "toClinicianCapabilityHash": h_c,
        "toPersonCapabilityHash": h_p,
        "expiresAtDay": expires,
    }))
}

fn message_signed(queue: &[u8], sequence: u64, chunk: &[u8]) -> Vec<u8> {
    [MESSAGE_SIGNED, queue, &sequence.to_be_bytes(), &(chunk.len() as u32).to_be_bytes(), chunk].concat()
}

fn seal(req: &Value) -> R<Value> {
    let k = keys(req)?;
    let pk = <Kem as KemTrait>::PublicKey::from_bytes(&sized(req, "recipientSealPublicKey", 32)?)
        .map_err(|_| "not a public key".to_string())?;
    let queue = sized(req, "queue", QUEUE_BYTES)?;
    let sequence = req["sequence"].as_u64().ok_or("sequence is required and is a whole number")?;
    let backlog = Zeroizing::new(unhex(req["backlog"].as_str().ok_or("backlog is required")?, "backlog")?);
    let taken = backlog.len().min(MAX_CHUNK_BYTES);
    let chunk = &backlog[..taken];
    let signature = k.sign.sign(&message_signed(&queue, sequence, chunk)).to_bytes();
    let mut plain = Zeroizing::new(vec![0u8; PLAIN_BYTES]);
    plain[..SIG_BYTES].copy_from_slice(&signature);
    plain[SIG_BYTES..SIG_BYTES + SEQ_BYTES].copy_from_slice(&sequence.to_be_bytes());
    let at = SIG_BYTES + SEQ_BYTES;
    plain[at..at + LEN_BYTES].copy_from_slice(&(taken as u32).to_be_bytes());
    plain[at + LEN_BYTES..at + LEN_BYTES + taken].copy_from_slice(chunk);
    let mut rng = entropy(req)?;
    let (enc, mut ctx) = hpke::setup_sender::<AesGcm128, HkdfSha256, Kem, _>(&OpModeS::Base, &pk, MESSAGE_INFO, &mut rng)
        .map_err(|_| "could not seal the message".to_string())?;
    let ct = ctx.seal(&plain, &queue).map_err(|_| "could not seal the message".to_string())?;
    let sealed = [enc.to_bytes().to_vec(), ct].concat();
    debug_assert_eq!(sealed.len(), MESSAGE_BYTES);
    Ok(json!({ "sealed": hex(&sealed), "taken": taken }))
}

fn open(req: &Value) -> R<Value> {
    let k = keys(req)?;
    let queue = sized(req, "queue", QUEUE_BYTES)?;
    let no = || Ok(json!({ "ok": false }));
    let Ok(sender) = sized(req, "senderSignPublicKey", 32) else { return no() };
    let Ok(vk) = VerifyingKey::from_bytes(&<[u8; 32]>::try_from(sender.as_slice()).unwrap_or([0; 32])) else { return no() };
    let Some(sealed) = req["sealed"].as_str().and_then(|s| unhex(s, "sealed").ok()) else { return no() };
    if sealed.len() != MESSAGE_BYTES {
        return no();
    }
    let Ok(enc) = <Kem as KemTrait>::EncappedKey::from_bytes(&sealed[..ENC_BYTES]) else { return no() };
    let Ok(mut ctx) = hpke::setup_receiver::<AesGcm128, HkdfSha256, Kem>(&OpModeR::Base, &k.seal_private, &enc, MESSAGE_INFO) else {
        return no();
    };
    let Ok(plain) = ctx.open(&sealed[ENC_BYTES..], &queue) else { return no() };
    let plain = Zeroizing::new(plain);
    let sig = <[u8; 64]>::try_from(&plain[..SIG_BYTES]).expect("fixed layout");
    let sequence = u64::from_be_bytes(plain[SIG_BYTES..SIG_BYTES + SEQ_BYTES].try_into().expect("fixed layout"));
    let at = SIG_BYTES + SEQ_BYTES;
    let len = u32::from_be_bytes(plain[at..at + LEN_BYTES].try_into().expect("fixed layout")) as usize;
    if len > MAX_CHUNK_BYTES {
        return no();
    }
    let chunk = &plain[at + LEN_BYTES..at + LEN_BYTES + len];
    if vk.verify_strict(&message_signed(&queue, sequence, chunk), &Signature::from_bytes(&sig)).is_err() {
        return no();
    }
    Ok(json!({ "ok": true, "sequence": sequence, "chunk": hex(chunk) }))
}

/// The operations of `migration_json` that belong to the mailbox.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "mailboxLayout" => Ok(json!({
            "messageBytes": MESSAGE_BYTES,
            "maxChunkBytes": MAX_CHUNK_BYTES,
            "nonceBytes": NONCE_BYTES,
            "queueBytes": QUEUE_BYTES,
            "capabilityBytes": CAPABILITY_BYTES,
        })),
        "mailboxKeys" => keys(req).map(|k| {
            json!({ "sealPublicKey": hex(&k.seal_public.to_bytes()), "signPublicKey": hex(k.sign.verifying_key().as_bytes()) })
        }),
        "mailboxOfferMake" => offer_make(req),
        "mailboxOfferRead" => Ok(offer_read(req)),
        "mailboxReplySeal" => reply_seal(req),
        "mailboxReplyOpen" => reply_open(req),
        "mailboxSeal" => seal(req),
        "mailboxOpen" => open(req),
        "mailboxCapabilityHash" => sized(req, "capability", CAPABILITY_BYTES).map(|c| json!({ "hash": capability_hash(&c) })),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Asked as a test does: a secret as hex is moved beside the request as bytes (`secret_io::test_support`, `SWR-MG-32` (h)).
    fn ask(name: &str, mut v: Value) -> Value {
        v["op"] = json!(name);
        serde_json::from_str(&crate::secret_io::test_support::migration_json(&v.to_string()).unwrap()).unwrap()
    }
    fn try_ask(name: &str, mut v: Value) -> Result<Value, String> {
        v["op"] = json!(name);
        crate::secret_io::test_support::migration_json(&v.to_string()).map(|s| serde_json::from_str(&s).unwrap())
    }
    fn seed(b: u8) -> String {
        hex(&[b; 32])
    }
    fn pub_keys(b: u8) -> (String, String) {
        let r = ask("mailboxKeys", json!({ "seed": seed(b) }));
        (r["sealPublicKey"].as_str().unwrap().into(), r["signPublicKey"].as_str().unwrap().into())
    }
    const CLINICIAN: u8 = 1;
    const PERSON: u8 = 2;
    const NONCE: [u8; 16] = [9; 16];

    fn offer() -> String {
        ask("mailboxOfferMake", json!({ "seed": seed(CLINICIAN), "nonce": hex(&NONCE) }))["offer"].as_str().unwrap().into()
    }
    fn reply_for(offer: &str) -> Value {
        ask(
            "mailboxReplySeal",
            json!({
                "seed": seed(PERSON),
                "offer": offer,
                "toClinicianQueue": hex(&[0xc1; 16]),
                "toPersonQueue": hex(&[0xd2; 16]),
                "toClinicianCapability": hex(&[0x11; 32]),
                "toPersonCapability": hex(&[0x22; 32]),
                "expiresAtDay": "2027-01-31",
                "entropy": hex(&[7; 32]),
            }),
        )
    }
    fn seal_of(backlog: &[u8], sequence: u64, fill: u8) -> Value {
        let (person_seal, _) = pub_keys(PERSON);
        ask(
            "mailboxSeal",
            json!({ "seed": seed(CLINICIAN), "recipientSealPublicKey": person_seal, "queue": hex(&[0xd2; 16]),
                    "sequence": sequence, "backlog": hex(backlog), "entropy": hex(&[fill; 32]) }),
        )
    }
    fn open_as_person(sealed: &Value, queue: [u8; 16]) -> Value {
        let (_, clinician_sign) = pub_keys(CLINICIAN);
        ask("mailboxOpen", json!({ "seed": seed(PERSON), "senderSignPublicKey": clinician_sign, "queue": hex(&queue), "sealed": sealed }))
    }

    // @verifies REQ-CONSENT-30#a
    #[test]
    fn a_grants_keys_come_from_its_seed_alone_and_only_public_halves_are_answered() {
        let a = ask("mailboxKeys", json!({ "seed": seed(PERSON) }));
        assert_eq!(a, ask("mailboxKeys", json!({ "seed": seed(PERSON) })), "the same seed gives the same keys");
        assert_ne!(a, ask("mailboxKeys", json!({ "seed": seed(3) })), "another grant's seed gives other keys");
        assert_eq!(a.as_object().unwrap().len(), 2, "the answer holds the two public keys and nothing else");
        assert_ne!(a["sealPublicKey"], a["signPublicKey"], "each key has its own label");
    }

    // @verifies REQ-CONSENT-30#a
    #[test]
    fn a_seed_given_as_text_is_refused() {
        let err = op("mailboxKeys", &json!({ "seed": seed(PERSON) })).unwrap().unwrap_err();
        assert!(err.contains("hex_key_refused") || err.contains("text"), "{err}");
    }

    // @verifies REQ-CONSENT-31#a
    #[test]
    fn the_clinician_opens_a_reply_to_their_own_code_and_learns_the_persons_keys_queues_and_expiry() {
        let code = offer();
        let read = ask("mailboxOfferRead", json!({ "offer": code }));
        assert_eq!(read["ok"], true);
        assert_eq!(read["nonce"], hex(&NONCE));
        let r = reply_for(&code);
        assert_eq!(r["handshakeId"], read["handshakeId"], "the reply is posted where the clinician's tool looks");
        let opened = ask("mailboxReplyOpen", json!({ "seed": seed(CLINICIAN), "nonce": hex(&NONCE), "sealed": r["sealed"] }));
        let (person_seal, person_sign) = pub_keys(PERSON);
        assert_eq!(opened["ok"], true);
        assert_eq!(opened["sealPublicKey"], person_seal);
        assert_eq!(opened["signPublicKey"], person_sign);
        assert_eq!(opened["toPersonQueue"], hex(&[0xd2; 16]));
        assert_eq!(opened["toPersonCapabilityHash"], ask("mailboxCapabilityHash", json!({ "capability": hex(&[0x22; 32]) }))["hash"]);
        assert_eq!(opened["expiresAtDay"], "2027-01-31");
        assert!(!opened.to_string().contains(&hex(&[0x22; 32])), "the capability itself never leaves the person's device");
    }

    // @verifies REQ-CONSENT-31#a
    #[test]
    fn a_reply_without_the_codes_nonce_or_to_another_clinician_does_not_open() {
        let r = reply_for(&offer());
        let wrong_nonce = ask("mailboxReplyOpen", json!({ "seed": seed(CLINICIAN), "nonce": hex(&[8; 16]), "sealed": r["sealed"] }));
        assert_eq!(wrong_nonce, json!({ "ok": false }), "someone who did not see the code cannot place a reply");
        let other = ask("mailboxReplyOpen", json!({ "seed": seed(5), "nonce": hex(&NONCE), "sealed": r["sealed"] }));
        assert_eq!(other, json!({ "ok": false }), "a server holding its own key cannot read the reply");
        let mut tampered = unhex(r["sealed"].as_str().unwrap(), "s").unwrap();
        let last = tampered.len() - 1;
        tampered[last] ^= 1;
        let t = ask("mailboxReplyOpen", json!({ "seed": seed(CLINICIAN), "nonce": hex(&NONCE), "sealed": hex(&tampered) }));
        assert_eq!(t, json!({ "ok": false }));
    }

    // @verifies REQ-CONSENT-31#b
    #[test]
    fn anything_scanned_that_is_not_exactly_a_clinicians_code_reads_as_nothing() {
        let good = offer();
        for bad in [
            String::new(),
            "hello".into(),
            good.replacen(OFFER_FORM, "NPMBX2", 1),
            format!("{good}:00"),
            good[..good.len() - 2].to_string(),
            good.to_uppercase(),
        ] {
            assert_eq!(ask("mailboxOfferRead", json!({ "offer": bad })), json!({ "ok": false }), "{bad}");
        }
    }

    // @verifies REQ-CONSENT-32#a
    #[test]
    fn every_sealed_message_is_the_same_size_whatever_it_holds() {
        for backlog in [vec![], vec![1u8; 10], vec![2u8; MAX_CHUNK_BYTES], vec![3u8; MAX_CHUNK_BYTES * 3]] {
            let s = seal_of(&backlog, 0, 4);
            assert_eq!(unhex(s["sealed"].as_str().unwrap(), "s").unwrap().len(), MESSAGE_BYTES);
        }
        assert_eq!(
            ask("mailboxLayout", json!({})),
            json!({ "messageBytes": 65536, "maxChunkBytes": MAX_CHUNK_BYTES, "nonceBytes": 16, "queueBytes": 16, "capabilityBytes": 32 })
        );
    }

    // @verifies REQ-CONSENT-32#c
    #[test]
    fn a_backlog_larger_than_one_message_goes_in_part_and_the_rest_waits() {
        let backlog: Vec<u8> = (0..(MAX_CHUNK_BYTES + 100)).map(|i| (i % 251) as u8).collect();
        let first = seal_of(&backlog, 0, 4);
        assert_eq!(first["taken"], MAX_CHUNK_BYTES);
        let second = seal_of(&backlog[MAX_CHUNK_BYTES..], 1, 5);
        assert_eq!(second["taken"], 100);
        let a = open_as_person(&first["sealed"], [0xd2; 16]);
        let b = open_as_person(&second["sealed"], [0xd2; 16]);
        assert_eq!((a["sequence"].as_u64(), b["sequence"].as_u64()), (Some(0), Some(1)));
        let joined = [unhex(a["chunk"].as_str().unwrap(), "a").unwrap(), unhex(b["chunk"].as_str().unwrap(), "b").unwrap()].concat();
        assert_eq!(joined, backlog, "the recipient rebuilds the backlog in order");
    }

    // @verifies REQ-CONSENT-32#b
    #[test]
    fn a_message_opens_only_for_its_recipient_on_its_own_queue_signed_by_the_exchanged_key() {
        let s = seal_of(b"day 1", 3, 4);
        let ok = open_as_person(&s["sealed"], [0xd2; 16]);
        assert_eq!((ok["ok"].as_bool(), ok["chunk"].as_str()), (Some(true), Some(hex(b"day 1").as_str())));
        assert_eq!(open_as_person(&s["sealed"], [0xc1; 16]), json!({ "ok": false }), "moved to the other queue");
        let (_, impostor) = pub_keys(6);
        let wrong_sender = ask(
            "mailboxOpen",
            json!({ "seed": seed(PERSON), "senderSignPublicKey": impostor, "queue": hex(&[0xd2; 16]), "sealed": s["sealed"] }),
        );
        assert_eq!(wrong_sender, json!({ "ok": false }), "a key that was not exchanged in the room is not the sender");
        let (_, clinician_sign) = pub_keys(CLINICIAN);
        let other_reader =
            ask("mailboxOpen", json!({ "seed": seed(7), "senderSignPublicKey": clinician_sign, "queue": hex(&[0xd2; 16]), "sealed": s["sealed"] }));
        assert_eq!(other_reader, json!({ "ok": false }), "only the recipient opens it");
        assert_ne!(seal_of(b"same", 0, 1)["sealed"], seal_of(b"same", 0, 2)["sealed"], "a repeat does not show");
    }

    // @verifies REQ-CONSENT-31#a
    #[test]
    fn a_reply_refuses_the_same_queue_twice_and_a_malformed_expiry() {
        let mut req = json!({
            "seed": seed(PERSON), "offer": offer(), "toClinicianQueue": hex(&[1; 16]), "toPersonQueue": hex(&[1; 16]),
            "toClinicianCapability": hex(&[0x11; 32]), "toPersonCapability": hex(&[0x22; 32]), "expiresAtDay": "2027-01-31",
            "entropy": hex(&[7; 32]),
        });
        assert!(try_ask("mailboxReplySeal", req.clone()).is_err());
        req["toPersonQueue"] = json!(hex(&[2; 16]));
        req["expiresAtDay"] = json!("31/01/2027");
        assert!(try_ask("mailboxReplySeal", req).is_err());
    }
}

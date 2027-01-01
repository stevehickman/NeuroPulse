//! The held-change record of the presence gate (`NP-APP-PRESENCE-001` `REQ-PRES-12` (a), (b); `OI-PRIV-62` (5)).
//!
//! While the person's health data is locked the app cannot read the gated key, so a change it holds (a withdrawal, a session that
//! finished) cannot be sealed the way the rest of the data is. It is sealed instead to a **public** key whose private half is kept
//! wrapped under the gated key: the app can write while locked and cannot read what it wrote until the person is present.
//!
//! **Every slot is the same size** ([`SLOT_BYTES`]) and the record always holds [`SLOTS`] of them, filled or not (the host fills an
//! empty slot with random bytes), so neither the record's presence nor its size says that anything changed while locked
//! (`CLAUDE.md` §5.1 rule 2; the principal, 2026-11-29). An entry is padded to the slot before it is sealed, and is bound to its
//! slot's number, so a slot copied into another place does not open there.
//!
//! Suite: DHKEM(X25519, HKDF-SHA256), HKDF-SHA256, AES-128-GCM, base mode (RFC 9180), the suite `ohttp.rs` already uses, with its
//! own `info` label so a slot can never be taken for an OHTTP request or the reverse. The core takes its randomness from the host
//! (32 bytes per seal, as for OHTTP); it has no source of its own.
//!
//! Operations: `heldLayout` (the figures, so no host keeps a copy), `heldGenerateKey` (a key pair from a 32-byte seed; the private
//! half is a secret of the answer), `heldSeal` (an entry into one slot) and `heldOpen` (one slot back, or `ok: false`).

use crate::migration::{hex, unhex};
use crate::ohttp::HostEntropy;
use hpke::aead::AesGcm128;
use hpke::kdf::HkdfSha256;
use hpke::kem::X25519HkdfSha256;
use hpke::{Deserializable, Kem as KemTrait, OpModeR, OpModeS, Serializable};
use serde_json::{json, Value};
use zeroize::Zeroizing;

type R<T> = Result<T, String>;
type Kem = X25519HkdfSha256;

/// How many slots the record holds: how many changes can wait for one unlock before the next is held in memory only. The
/// principal's choice on 2026-12-04 (`OI-PRIV-62` (5)), with no derivation behind it (`UC-255`).
pub const SLOTS: usize = 32;
/// The size of one slot, sealed, in bytes: room for one change (a withdrawal, a finished session's summary) with margin. The
/// principal's choice on 2026-12-04, with no derivation behind it (`UC-255`).
pub const SLOT_BYTES: usize = 2048;
/// The encapsulated key at the head of a slot (an X25519 public key).
const ENC_BYTES: usize = 32;
/// The AES-GCM tag at its tail.
const TAG_BYTES: usize = 16;
/// The padded plaintext of a slot: what is left of [`SLOT_BYTES`] once the encapsulated key and the tag are taken out.
const PAYLOAD_BYTES: usize = SLOT_BYTES - ENC_BYTES - TAG_BYTES;
/// The two-byte length that heads the payload.
const LEN_BYTES: usize = 2;
/// The longest entry a slot holds, in bytes of UTF-8. Derived from [`SLOT_BYTES`]; it moves when that does.
pub const MAX_ENTRY_BYTES: usize = PAYLOAD_BYTES - LEN_BYTES;
/// The HPKE `info`: names this use, so a slot opens as nothing else.
const INFO: &[u8] = b"np.presence.held-change.v1";

/// The associated data of slot `index`: a slot sealed for one place in the record opens in no other.
fn aad(index: u64) -> [u8; 8] {
    index.to_be_bytes()
}

fn index_of(req: &Value) -> R<u64> {
    let i = req["slot"].as_u64().ok_or("slot is required")?;
    if i as usize >= SLOTS {
        return Err(format!("slot is 0 to {}", SLOTS - 1));
    }
    Ok(i)
}

fn layout() -> Value {
    json!({ "slots": SLOTS, "slotBytes": SLOT_BYTES, "maxEntryBytes": MAX_ENTRY_BYTES })
}

fn generate_key(req: &Value) -> R<Value> {
    let seed = crate::secret_io::secret(req, "seed", &[])?;
    if seed.len() != 32 {
        return Err("a key seed is 32 bytes".into());
    }
    let (sk, pk) = Kem::derive_keypair(&seed);
    Ok(json!({
        "publicKey": hex(&pk.to_bytes()),
        "privateKey": crate::secret_io::answer_secret(&Zeroizing::new(sk.to_bytes().to_vec()))?,
    }))
}

fn seal(req: &Value) -> R<Value> {
    let index = index_of(req)?;
    let pk = <Kem as KemTrait>::PublicKey::from_bytes(&unhex(req["publicKey"].as_str().ok_or("publicKey is required")?, "publicKey")?)
        .map_err(|_| "not a public key".to_string())?;
    let entry = req["entry"].as_str().ok_or("entry is required")?.as_bytes();
    if entry.len() > MAX_ENTRY_BYTES {
        return Ok(json!({ "ok": false, "reason": "too_large", "maxEntryBytes": MAX_ENTRY_BYTES }));
    }
    let entropy = crate::secret_io::secret(req, "entropy", &[])?;
    if entropy.len() != 32 {
        return Err("a seal needs 32 bytes of entropy".into());
    }
    let mut padded = Zeroizing::new(vec![0u8; PAYLOAD_BYTES]);
    padded[..LEN_BYTES].copy_from_slice(&(entry.len() as u16).to_be_bytes());
    padded[LEN_BYTES..LEN_BYTES + entry.len()].copy_from_slice(entry);
    let mut rng = HostEntropy::new(entropy);
    let (enc, mut ctx) = hpke::setup_sender::<AesGcm128, HkdfSha256, Kem, _>(&OpModeS::Base, &pk, INFO, &mut rng)
        .map_err(|_| "could not seal the entry".to_string())?;
    let ct = ctx.seal(&padded, &aad(index)).map_err(|_| "could not seal the entry".to_string())?;
    let slot = [enc.to_bytes().to_vec(), ct].concat();
    debug_assert_eq!(slot.len(), SLOT_BYTES);
    Ok(json!({ "ok": true, "slot": hex(&slot) }))
}

fn open(req: &Value) -> R<Value> {
    let index = index_of(req)?;
    let sk_bytes = crate::secret_io::secret(req, "privateKey", &[])?;
    let sk = <Kem as KemTrait>::PrivateKey::from_bytes(&sk_bytes).map_err(|_| "not a private key".to_string())?;
    // A slot that is not a sealed entry (an empty slot is random bytes) answers `ok: false`, never an error: the record does not
    // say which slots are filled, and nothing reading it may either.
    let empty = || Ok(json!({ "ok": false }));
    let Some(slot) = req["slot"].as_u64().and(req["sealed"].as_str()).and_then(|s| unhex(s, "sealed").ok()) else {
        return empty();
    };
    if slot.len() != SLOT_BYTES {
        return empty();
    }
    let Ok(enc) = <Kem as KemTrait>::EncappedKey::from_bytes(&slot[..ENC_BYTES]) else { return empty() };
    let Ok(mut ctx) = hpke::setup_receiver::<AesGcm128, HkdfSha256, Kem>(&OpModeR::Base, &sk, &enc, INFO) else { return empty() };
    let Ok(plain) = ctx.open(&slot[ENC_BYTES..], &aad(index)) else { return empty() };
    let plain = Zeroizing::new(plain);
    let len = usize::from(u16::from_be_bytes([plain[0], plain[1]]));
    if len > MAX_ENTRY_BYTES {
        return empty();
    }
    match std::str::from_utf8(&plain[LEN_BYTES..LEN_BYTES + len]) {
        Ok(entry) => Ok(json!({ "ok": true, "entry": entry })),
        Err(_) => empty(),
    }
}

pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "heldLayout" => Ok(layout()),
        "heldGenerateKey" => generate_key(req),
        "heldSeal" => seal(req),
        "heldOpen" => open(req),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Asked as a test does, a key as hex moved beside the request as bytes (`secret_io::test_support`, `SWR-MG-32` (h)).
    fn ask(name: &str, mut v: Value) -> Value {
        v["op"] = json!(name);
        serde_json::from_str(&crate::secret_io::test_support::migration_json(&v.to_string()).unwrap()).unwrap()
    }
    fn key(seed: u8) -> (String, String) {
        let r = ask("heldGenerateKey", json!({ "seed": hex(&[seed; 32]) }));
        (r["publicKey"].as_str().unwrap().to_string(), r["privateKey"].as_str().unwrap().to_string())
    }
    fn seal_at(pk: &str, slot: u64, entry: &str, fill: u8) -> Value {
        ask("heldSeal", json!({ "publicKey": pk, "slot": slot, "entry": entry, "entropy": hex(&[fill; 32]) }))
    }

    // @verifies REQ-PRES-12#b
    #[test]
    fn every_sealed_slot_is_the_same_size_whatever_it_holds() {
        let (pk, _) = key(1);
        for entry in ["", "{\"s\":\"consent\"}", &"x".repeat(MAX_ENTRY_BYTES)] {
            let r = seal_at(&pk, 3, entry, 7);
            assert_eq!(r["ok"], true);
            assert_eq!(unhex(r["slot"].as_str().unwrap(), "slot").unwrap().len(), SLOT_BYTES, "a slot never shows how much it holds");
        }
        assert_eq!(ask("heldLayout", json!({})), json!({ "slots": 32, "slotBytes": 2048, "maxEntryBytes": 1998 }));
    }

    // @verifies REQ-PRES-12#a
    #[test]
    fn a_sealed_entry_opens_with_the_private_key_in_its_own_slot_only() {
        let (pk, sk) = key(1);
        let sealed = seal_at(&pk, 5, "{\"s\":\"consent\",\"o\":\"withdrawFromStudy\"}", 9)["slot"].as_str().unwrap().to_string();
        let opened = ask("heldOpen", json!({ "privateKey": sk, "slot": 5, "sealed": sealed }));
        assert_eq!(opened, json!({ "ok": true, "entry": "{\"s\":\"consent\",\"o\":\"withdrawFromStudy\"}" }));
        assert_eq!(ask("heldOpen", json!({ "privateKey": sk, "slot": 6, "sealed": sealed }))["ok"], false, "moved to another slot");
        let (_, other) = key(2);
        assert_eq!(ask("heldOpen", json!({ "privateKey": other, "slot": 5, "sealed": sealed }))["ok"], false, "another key");
    }

    // @verifies REQ-PRES-12#b
    #[test]
    fn an_empty_slot_of_random_bytes_reads_as_nothing_not_as_an_error() {
        let (_, sk) = key(1);
        let random = hex(&[0x5au8; SLOT_BYTES]);
        assert_eq!(ask("heldOpen", json!({ "privateKey": sk, "slot": 0, "sealed": random })), json!({ "ok": false }));
        assert_eq!(ask("heldOpen", json!({ "privateKey": sk, "slot": 0, "sealed": "00" })), json!({ "ok": false }));
    }

    // @verifies REQ-PRES-12#a
    #[test]
    fn an_entry_too_large_for_a_slot_is_refused_and_a_slot_out_of_range_is_an_error() {
        let (pk, _) = key(1);
        let r = seal_at(&pk, 0, &"x".repeat(MAX_ENTRY_BYTES + 1), 1);
        assert_eq!(r["ok"], false);
        assert_eq!(r["reason"], "too_large");
        assert!(op("heldSeal", &json!({ "publicKey": pk, "slot": SLOTS, "entry": "", "entropy": hex(&[1; 32]) })).unwrap().is_err());
    }

    // @verifies REQ-PRES-12#b
    #[test]
    fn two_seals_of_the_same_entry_differ() {
        let (pk, _) = key(1);
        assert_ne!(seal_at(&pk, 0, "same", 1)["slot"], seal_at(&pk, 0, "same", 2)["slot"], "the record does not show a repeat");
    }
}

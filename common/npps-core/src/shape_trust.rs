//! A pulse shape's creator signature and the receiver's trust in it (`OI-AUDIOHW-19` (f), (p) to (r), `REQ-NPPS-37`).
//!
//! A shape is signed by its creator, who need not be the sender: a forwarded shape keeps its creator's signature, so any holder
//! can check who made it and that it is unchanged. The signature covers the shape's content hash (`pulse_shape::content_hash`),
//! so the name, the author and the source, which are the sender's words, are not signed. It proves authorship and integrity.
//! It never proves that the shape's figures have a source, and a shape's use is never blocked by who signed it: the ceilings
//! are checked when a protocol is signed, whatever the shape's origin.
//!
//! The receiver's trust is the receiver's own: a list of public keys the person added on purpose (a QR code or a fingerprint
//! read-out). A shape signed by a listed key shows that colleague's name; any other shows "unverified creator" with the key's
//! fingerprint; a shape that claims a listed colleague's name under another key is flagged. An unsigned shape, and one whose
//! signature does not check, is refused on import. The shipped library is unsigned and is not imported.
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `shapePublicKey` | `seed` (a secret, 32 bytes) | `{publicKey, fingerprint}` |
//! | `shapeSign` | `seed` (a secret), `shape` | `{shape}` with `creatorKey` and `signature` set |
//! | `shapeImportCheck` | `shape`, `trustedKeys` (`[{publicKey, name}]`) | `{accepted, reason?, hash?, creatorKey?, fingerprint?, trust?, trustedName?, keyChanged?}` |
//! | `shapeFingerprint` | `publicKey` (hex) | `{fingerprint}` |

use crate::migration::hex;
use ed25519_dalek::{Signature, Signer, VerifyingKey};
use serde_json::{json, Value};
use sha2::{Digest, Sha256};

type R<T> = Result<T, String>;

const DOMAIN: &str = "neurone.pulse_shape.signature.v1\n";

/// The message a creator signs: the domain, then the shape's content hash as its 64 hex digits.
fn message(hash: &str) -> Vec<u8> {
    let mut m = DOMAIN.as_bytes().to_vec();
    m.extend_from_slice(hash.as_bytes());
    m
}

/// A key's fingerprint: the first 16 bytes of its SHA-256, in eight groups of four hex digits, to read out or compare.
pub fn fingerprint(public_key_hex: &str) -> R<String> {
    let key = crate::migration::unhex(public_key_hex, "publicKey")?;
    if key.len() != 32 {
        return Err("a public key is 32 bytes".to_string());
    }
    let h = hex(&Sha256::digest(&key));
    Ok(h[..32].as_bytes().chunks(4).map(|c| std::str::from_utf8(c).unwrap_or("")).collect::<Vec<_>>().join(" "))
}

/// Sign a shape: it gains `creatorKey` (the signer's public key) and `signature`. A shape that cannot be rendered has no hash and
/// is not signed. Signing again replaces an earlier signature.
pub fn sign(seed: &[u8; 32], shape: &Value) -> R<Value> {
    let hash = crate::pulse_shape::content_hash(shape)?;
    let key = ed25519_dalek::SigningKey::from_bytes(seed);
    let mut out = shape.clone();
    out["creatorKey"] = json!(hex(key.verifying_key().as_bytes()));
    out["signature"] = json!(hex(&key.sign(&message(&hash)).to_bytes()));
    Ok(out)
}

/// Whether a shape's signature checks against its creator key and its own figures. False for an unsigned shape.
pub fn verifies(shape: &Value) -> bool {
    let (Some(key), Some(sig)) = (shape["creatorKey"].as_str(), shape["signature"].as_str()) else { return false };
    let (Ok(key), Ok(sig), Ok(hash)) = (crate::migration::unhex(key, "creatorKey"), crate::migration::unhex(sig, "signature"), crate::pulse_shape::content_hash(shape)) else {
        return false;
    };
    let (Ok(key), Ok(sig)) = (<[u8; 32]>::try_from(key.as_slice()), <[u8; 64]>::try_from(sig.as_slice())) else { return false };
    let Ok(key) = VerifyingKey::from_bytes(&key) else { return false };
    key.verify_strict(&message(&hash), &Signature::from_bytes(&sig)).is_ok()
}

/// What a person importing a shape is told. `trusted_keys` is `[{publicKey, name}]`, the receiver's own list.
pub fn import_check(shape: &Value, trusted_keys: &Value) -> Value {
    let refuse = |reason: &str| json!({ "accepted": false, "reason": reason });
    let problems = crate::pulse_shape::problems(shape);
    if !problems.is_empty() {
        return json!({ "accepted": false, "reason": "unrenderable", "detail": problems.join("; ") });
    }
    if shape["creatorKey"].is_null() && shape["signature"].is_null() {
        return refuse("unsigned");
    }
    if !verifies(shape) {
        return refuse("bad_signature");
    }
    let key = shape["creatorKey"].as_str().unwrap_or("").to_ascii_lowercase();
    let list = trusted_keys.as_array().cloned().unwrap_or_default();
    let listed = list.iter().find(|t| t["publicKey"].as_str().map(str::to_ascii_lowercase).as_deref() == Some(key.as_str()));
    let author = shape["author"].as_str().unwrap_or("");
    // A shape that claims a listed colleague's name under another key is flagged: the key changed, or the name is borrowed.
    let key_changed = listed.is_none() && !author.is_empty() && list.iter().any(|t| t["name"].as_str() == Some(author));
    json!({
        "accepted": true,
        "hash": crate::pulse_shape::content_hash(shape).unwrap_or_default(),
        "creatorKey": key,
        "fingerprint": fingerprint(&key).unwrap_or_default(),
        "trust": if listed.is_some() { "trusted" } else { "unverified" },
        "trustedName": listed.and_then(|t| t["name"].as_str()),
        "keyChanged": key_changed,
    })
}

/// The operations of `migration_json` that are shape signing and trust.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "shapePublicKey" => (|| {
            let key = crate::primitives::seed_key(req)?;
            let pk = hex(key.verifying_key().as_bytes());
            Ok(json!({ "fingerprint": fingerprint(&pk)?, "publicKey": pk }))
        })(),
        "shapeSign" => (|| {
            let key = crate::primitives::seed_key(req)?;
            Ok(json!({ "shape": sign(&key.to_bytes(), &req["shape"])? }))
        })(),
        "shapeImportCheck" => Ok(import_check(&req["shape"], &req["trustedKeys"])),
        "shapeFingerprint" => req["publicKey"].as_str().ok_or_else(|| "publicKey is required".to_string()).and_then(fingerprint).map(|f| json!({ "fingerprint": f })),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn shape() -> Value {
        json!({ "name": "S", "dutyPercent": 50, "rampMs": 2, "curve": "raised_cosine", "author": "Dr A" })
    }
    const SEED_A: [u8; 32] = [7u8; 32];
    const SEED_B: [u8; 32] = [9u8; 32];

    // @verifies REQ-NPPS-37#a
    #[test]
    fn a_signed_shape_verifies_and_any_change_to_its_figures_breaks_it() {
        let s = sign(&SEED_A, &shape()).unwrap();
        assert!(verifies(&s));
        let mut renamed = s.clone();
        renamed["name"] = json!("another");
        renamed["author"] = json!("someone else");
        assert!(verifies(&renamed), "the sender's words are not signed, so forwarding under another name keeps the signature");
        let mut edited = s.clone();
        edited["rampMs"] = json!(2.5);
        assert!(!verifies(&edited), "an edited shape is a different shape and its signature no longer checks");
        assert!(!verifies(&shape()), "an unsigned shape does not verify");
        assert!(sign(&SEED_A, &json!({ "name": "x" })).is_err(), "a shape that cannot be rendered is not signed");
    }

    // @verifies REQ-NPPS-37#b
    #[test]
    fn an_unsigned_or_badly_signed_shape_is_refused_on_import() {
        let none = json!([]);
        assert_eq!(import_check(&shape(), &none)["reason"], "unsigned");
        let mut forged = sign(&SEED_A, &shape()).unwrap();
        forged["signature"] = json!("00".repeat(64));
        assert_eq!(import_check(&forged, &none)["reason"], "bad_signature");
        let mut half = sign(&SEED_A, &shape()).unwrap();
        half.as_object_mut().unwrap().remove("signature");
        assert_eq!(import_check(&half, &none)["reason"], "bad_signature", "a key with no signature is not an unsigned shape; it is a broken one");
        assert_eq!(import_check(&json!({ "name": "x" }), &none)["reason"], "unrenderable");
    }

    // @verifies REQ-NPPS-37#c
    #[test]
    fn a_signed_shape_is_trusted_only_if_its_key_is_on_the_receivers_list() {
        let s = sign(&SEED_A, &shape()).unwrap();
        let key_a = s["creatorKey"].as_str().unwrap().to_string();
        let unverified = import_check(&s, &json!([]));
        assert_eq!((unverified["accepted"].clone(), unverified["trust"].clone()), (json!(true), json!("unverified")), "unverified is still accepted");
        assert_eq!(unverified["fingerprint"].as_str().unwrap().split(' ').count(), 8);
        let trusted = import_check(&s, &json!([{ "publicKey": key_a, "name": "Dr A" }]));
        assert_eq!((trusted["trust"].clone(), trusted["trustedName"].clone(), trusted["keyChanged"].clone()), (json!("trusted"), json!("Dr A"), json!(false)));
        // The same name under another key is flagged: the key changed, or the name is borrowed.
        let imposter = sign(&SEED_B, &shape()).unwrap();
        let flagged = import_check(&imposter, &json!([{ "publicKey": key_a, "name": "Dr A" }]));
        assert_eq!((flagged["trust"].clone(), flagged["keyChanged"].clone()), (json!("unverified"), json!(true)));
        // A forwarded shape keeps its creator: the key is the creator's whoever sent it.
        assert_eq!(flagged["creatorKey"], imposter["creatorKey"]);
    }

    // @verifies REQ-NPPS-37#c
    #[test]
    fn the_fingerprint_is_eight_groups_of_four_hex_digits_and_follows_the_key() {
        let a = fingerprint(&hex(ed25519_dalek::SigningKey::from_bytes(&SEED_A).verifying_key().as_bytes())).unwrap();
        let b = fingerprint(&hex(ed25519_dalek::SigningKey::from_bytes(&SEED_B).verifying_key().as_bytes())).unwrap();
        assert_ne!(a, b);
        assert!(a.split(' ').all(|g| g.len() == 4 && g.chars().all(|c| c.is_ascii_hexdigit())));
        assert!(fingerprint("00").is_err());
    }
}

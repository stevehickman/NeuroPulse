//! The gateway's signed key list: how the phone learns a new gateway key without trusting the relay that carries it
//! (`NP-INFRA-001` §3.3c; `REQ-SHDR-20`; `OI-FLEET-01` (d); `CLAUDE.md` §22).
//!
//! The fleet upload is sealed to the gateway's key (`ohttp.rs`). Fetched from the gateway, the key shows the gateway the
//! phone's address; fetched through the relay, it lets the relay hand over a key of its own and read every record; baked into
//! the app, it makes every rotation and every key compromise an app release. So NeurOne signs the list of the gateway's key
//! configurations with an offline Ed25519 **key-list signing key**, the relay carries the list, and the phone takes a list only
//! if it verifies under the public half the app was built with. The key the app was built with stays the fallback.
//!
//! The list's bytes:
//!
//! ```text
//! np-ohttp-keys-v1\n     the context (17 bytes): the form, so a signature made for anything else is never a key list
//! issued                 8 bytes, big-endian: Unix seconds when the list was signed
//! notAfter               8 bytes, big-endian: Unix seconds after which the phone does not use it; later than issued
//! keys                   application/ohttp-keys (RFC 9458 §3.2): one or more key configurations, each behind a 16-bit
//!                        big-endian length, newest first
//! signature              64 bytes: Ed25519 over everything before it, by the key-list signing key
//! ```
//!
//! The phone uses the first configuration that offers this build's suite (`ohttp.rs`), so the newest key a phone can use
//! comes first. A list is refused when its signature does not verify under the strict check, when its key section is not
//! whole length-prefixed configurations, when it offers no configuration for this build's suite, when `notAfter` is not after
//! `issued`, and, as the phone accepts a fetched list, when `notAfter` has passed or `issued` is older than the newest list it
//! has accepted (a relay replaying an old list). A list is no longer than the largest message the gateway takes (`UC-097`).
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `ohttpKeyListOpen` | `list`, `publicKey` (hex); `now` and `newestIssued` (Unix seconds, each optional) | `{issued, notAfter, keyConfig}`: the first usable configuration, hex; an error for a list that is refused |
//!
//! `now` and `newestIssued` are given when the phone accepts a list it fetched, and left out when it reads back the list it
//! kept, whose expiry it checks at each use (`FleetKeyList`). Signing is [`encode_key_list`], for the signing tool
//! (`infra/fleet/gateway`, `neurone-fleet-keylist`); the apps never sign.

use crate::migration::{hex, unhex};
use ed25519_dalek::{Signature, Signer, SigningKey, VerifyingKey};
use serde_json::{json, Value};

type R<T> = Result<T, String>;

/// The list's context and form name, the first bytes of every list.
pub const KEY_LIST_FORM: &str = "np-ohttp-keys-v1";
const HEAD: usize = KEY_LIST_FORM.len() + 1;
const SIG_LEN: usize = 64;

/// A list that verified: its two times, and its key configurations in the order signed (newest first).
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct KeyList {
    pub issued: u64,
    pub not_after: u64,
    pub configs: Vec<Vec<u8>>,
}

impl KeyList {
    /// The first configuration that offers this build's suite, the one the phone seals to; `None` when the list offers none.
    pub fn usable(&self) -> Option<&[u8]> {
        self.configs.iter().map(Vec::as_slice).find(|c| crate::ohttp::parse_key_config(c).is_ok())
    }
}

/// The bytes the signing key signs: the context, the two times and the configurations as `application/ohttp-keys`. Refused
/// for an empty list, an empty or over-long configuration (its length must fit 16 bits), or a `notAfter` not after `issued`.
pub fn key_list_body(issued: u64, not_after: u64, configs: &[Vec<u8>]) -> R<Vec<u8>> {
    if configs.is_empty() {
        return Err("a key list names at least one key configuration".into());
    }
    if not_after <= issued {
        return Err("a key list's notAfter is after its issued".into());
    }
    let mut out = Vec::with_capacity(HEAD + 16 + configs.iter().map(|c| c.len() + 2).sum::<usize>());
    out.extend_from_slice(KEY_LIST_FORM.as_bytes());
    out.push(b'\n');
    out.extend_from_slice(&issued.to_be_bytes());
    out.extend_from_slice(&not_after.to_be_bytes());
    for c in configs {
        let len = u16::try_from(c.len()).map_err(|_| "a key configuration is longer than its 16-bit length can say".to_string())?;
        if len == 0 {
            return Err("a key configuration is empty".into());
        }
        out.extend_from_slice(&len.to_be_bytes());
        out.extend_from_slice(c);
    }
    if out.len() + SIG_LEN > crate::ohttp::MAX_MESSAGE {
        return Err("the key list is longer than the gateway takes".into());
    }
    Ok(out)
}

/// The signed list, from the signing key's seed: [`key_list_body`] and its signature.
pub fn encode_key_list(seed: &[u8; 32], issued: u64, not_after: u64, configs: &[Vec<u8>]) -> R<Vec<u8>> {
    let body = key_list_body(issued, not_after, configs)?;
    let signature = SigningKey::from_bytes(seed).sign(&body).to_bytes();
    assemble_key_list(&body, &signature)
}

/// The signed list from a body and a signature made elsewhere (an offline key), in the list's layout. It does not verify;
/// the caller checks the result with [`decode_key_list`] before publishing it.
pub fn assemble_key_list(body: &[u8], signature: &[u8]) -> R<Vec<u8>> {
    if signature.len() != SIG_LEN {
        return Err("an Ed25519 signature is 64 bytes".into());
    }
    Ok([body, signature].concat())
}

/// The public half of a signing key's seed: what the apps carry as `KEY_LIST_PUBLIC_KEY_HEX`.
pub fn key_list_public_key(seed: &[u8; 32]) -> [u8; 32] {
    *SigningKey::from_bytes(seed).verifying_key().as_bytes()
}

/// Opens a list under the signing key's public half: the signature (strict), the layout and the two times' order, and that
/// it offers a configuration for this build's suite. It checks no clock; [`accept`] does, for a list being taken in.
pub fn decode_key_list(public_key: &[u8], bytes: &[u8]) -> R<KeyList> {
    let not_a_list = || "not a key list".to_string();
    if bytes.len() > crate::ohttp::MAX_MESSAGE || bytes.len() < HEAD + 16 + 2 + SIG_LEN {
        return Err(not_a_list());
    }
    if &bytes[..KEY_LIST_FORM.len()] != KEY_LIST_FORM.as_bytes() || bytes[KEY_LIST_FORM.len()] != b'\n' {
        return Err(not_a_list());
    }
    let public_key = <[u8; 32]>::try_from(public_key).map_err(|_| "the key-list public key is 32 bytes".to_string())?;
    let key = VerifyingKey::from_bytes(&public_key).map_err(|_| "the key-list public key is not a point".to_string())?;
    let body_end = bytes.len() - SIG_LEN;
    let signature = Signature::from_bytes(bytes[body_end..].try_into().map_err(|_| not_a_list())?);
    key.verify_strict(&bytes[..body_end], &signature).map_err(|_| "the key list's signature does not verify".to_string())?;
    let issued = u64::from_be_bytes(bytes[HEAD..HEAD + 8].try_into().map_err(|_| not_a_list())?);
    let not_after = u64::from_be_bytes(bytes[HEAD + 8..HEAD + 16].try_into().map_err(|_| not_a_list())?);
    if not_after <= issued {
        return Err("the key list's notAfter is not after its issued".into());
    }
    let mut rest = &bytes[HEAD + 16..body_end];
    let mut configs = Vec::new();
    while !rest.is_empty() {
        if rest.len() < 2 {
            return Err("the key list's configurations are not whole".into());
        }
        let len = u16::from_be_bytes([rest[0], rest[1]]) as usize;
        if len == 0 || rest.len() - 2 < len {
            return Err("the key list's configurations are not whole".into());
        }
        configs.push(rest[2..2 + len].to_vec());
        rest = &rest[2 + len..];
    }
    let list = KeyList { issued, not_after, configs };
    if list.usable().is_none() {
        return Err("the key list offers no configuration for this build's suite".into());
    }
    Ok(list)
}

/// [`decode_key_list`], and the two checks made when the phone takes a list in: refused when `notAfter` has passed at `now`,
/// or when `issued` is older than the newest list already accepted. The same list fetched again is not older.
pub fn accept(public_key: &[u8], bytes: &[u8], now: Option<u64>, newest_issued: Option<u64>) -> R<KeyList> {
    let list = decode_key_list(public_key, bytes)?;
    if now.is_some_and(|now| now > list.not_after) {
        return Err("the key list has expired".into());
    }
    if newest_issued.is_some_and(|newest| list.issued < newest) {
        return Err("the key list is older than one already accepted".into());
    }
    Ok(list)
}

fn hex_field(req: &Value, name: &str) -> R<Vec<u8>> {
    unhex(req[name].as_str().ok_or_else(|| format!("{name} is required"))?, name)
}

fn seconds(req: &Value, name: &str) -> R<Option<u64>> {
    match &req[name] {
        Value::Null => Ok(None),
        v => v.as_u64().map(Some).ok_or_else(|| format!("{name} is Unix seconds")),
    }
}

/// The operations of `migration_json` that belong to the key list.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "ohttpKeyListOpen" => (|| {
            let list = accept(&hex_field(req, "publicKey")?, &hex_field(req, "list")?, seconds(req, "now")?, seconds(req, "newestIssued")?)?;
            let config = list.usable().ok_or("the key list offers no configuration for this build's suite")?;
            Ok(json!({ "issued": list.issued, "notAfter": list.not_after, "keyConfig": hex(config) }))
        })(),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    const SEED: [u8; 32] = [11; 32];
    const ISSUED: u64 = 1_800_000_000;
    const NOT_AFTER: u64 = ISSUED + 7 * 86_400;

    fn config(seed: u8, key_id: u8) -> Vec<u8> {
        let k = crate::secret_io::test_support::migration_json(
            &json!({ "op": "ohttpGenerateKey", "seed": hex(&[seed; 32]), "keyId": key_id }).to_string(),
        )
        .unwrap();
        let v: Value = serde_json::from_str(&k).unwrap();
        unhex(v["keyConfig"].as_str().unwrap(), "c").unwrap()
    }

    fn ask(v: Value) -> R<Value> {
        crate::secret_io::test_support::migration_json(&v.to_string()).map(|s| serde_json::from_str(&s).unwrap())
    }

    fn signed(configs: &[Vec<u8>]) -> Vec<u8> {
        encode_key_list(&SEED, ISSUED, NOT_AFTER, configs).unwrap()
    }

    // @verifies REQ-SHDR-20#a
    #[test]
    fn a_list_opens_under_the_signing_key_and_names_its_newest_usable_key_first() {
        let (new, old) = (config(1, 2), config(2, 1));
        let bytes = signed(&[new.clone(), old.clone()]);
        assert_eq!(&bytes[..17], b"np-ohttp-keys-v1\n");
        assert_eq!(&bytes[17..25], &ISSUED.to_be_bytes());
        assert_eq!(&bytes[25..33], &NOT_AFTER.to_be_bytes());
        assert_eq!(&bytes[33..35], &(new.len() as u16).to_be_bytes(), "each configuration behind a 16-bit length");
        let list = decode_key_list(&key_list_public_key(&SEED), &bytes).unwrap();
        assert_eq!((list.issued, list.not_after), (ISSUED, NOT_AFTER));
        assert_eq!(list.configs, vec![new.clone(), old]);
        assert_eq!(list.usable(), Some(new.as_slice()));
    }

    // @verifies REQ-SHDR-20#a
    #[test]
    fn a_list_another_key_signed_or_anyone_altered_is_refused() {
        let bytes = signed(&[config(1, 1)]);
        assert!(decode_key_list(&key_list_public_key(&[12; 32]), &bytes).is_err(), "another signing key");
        for i in [0, 20, 30, 40, bytes.len() - 1] {
            let mut bent = bytes.clone();
            bent[i] ^= 1;
            assert!(decode_key_list(&key_list_public_key(&SEED), &bent).is_err(), "byte {i} altered");
        }
        let mut longer = bytes.clone();
        longer.push(0);
        assert!(decode_key_list(&key_list_public_key(&SEED), &longer).is_err(), "a byte after the signature");
        // The same key signing another form's bytes makes no list.
        let body = key_list_body(ISSUED, NOT_AFTER, &[config(1, 1)]).unwrap();
        let other = [b"NP-LIVE-TOKENS-V1\n".as_slice(), &body[17..]].concat();
        let forged = assemble_key_list(&other, &SigningKey::from_bytes(&SEED).sign(&other).to_bytes()).unwrap();
        assert!(decode_key_list(&key_list_public_key(&SEED), &forged).is_err(), "another form");
        assert!(decode_key_list(&key_list_public_key(&SEED)[..31], &bytes).is_err(), "a short public key");
    }

    // @verifies REQ-SHDR-20#a
    #[test]
    fn a_list_whose_key_section_is_not_whole_or_offers_no_usable_suite_is_refused() {
        let pk = key_list_public_key(&SEED);
        // Configurations that are not whole: a length running past the end, cut short and re-signed.
        let mut body = key_list_body(ISSUED, NOT_AFTER, &[config(1, 1)]).unwrap();
        body.truncate(body.len() - 3);
        let cut = assemble_key_list(&body, &SigningKey::from_bytes(&SEED).sign(&body).to_bytes()).unwrap();
        assert!(decode_key_list(&pk, &cut).unwrap_err().contains("not whole"));
        // A configuration naming another KEM only.
        let mut other = config(1, 1);
        other[2] = 0x10;
        assert!(decode_key_list(&pk, &signed(&[other.clone()])).unwrap_err().contains("suite"));
        // With a usable one behind it, the usable one is taken.
        let good = config(2, 2);
        assert_eq!(decode_key_list(&pk, &signed(&[other, good.clone()])).unwrap().usable(), Some(good.as_slice()));
        assert!(key_list_body(ISSUED, NOT_AFTER, &[]).is_err(), "an empty list is not signed");
        assert!(key_list_body(ISSUED, ISSUED, &[config(1, 1)]).is_err(), "notAfter must be after issued");
        assert!(key_list_body(ISSUED, NOT_AFTER, &[vec![0u8; 65536]]).is_err(), "a configuration its length cannot say");
    }

    // @verifies REQ-SHDR-20#b
    #[test]
    fn a_fetched_list_that_has_expired_or_is_older_than_one_accepted_is_refused() {
        let pk = key_list_public_key(&SEED);
        let bytes = signed(&[config(1, 1)]);
        assert!(accept(&pk, &bytes, Some(NOT_AFTER), Some(ISSUED)).is_ok(), "the same list again, on its last second");
        assert!(accept(&pk, &bytes, Some(NOT_AFTER + 1), None).unwrap_err().contains("expired"));
        assert!(accept(&pk, &bytes, None, Some(ISSUED + 1)).unwrap_err().contains("older"));
        assert!(accept(&pk, &bytes, None, None).is_ok(), "read back without a clock, its expiry checked at use");
    }

    // @verifies REQ-SHDR-20#a,b
    #[test]
    fn the_operation_answers_the_first_usable_configuration_and_refuses_what_accept_refuses() {
        let (new, old) = (config(1, 2), config(2, 1));
        let bytes = signed(&[new.clone(), old]);
        let pk = hex(&key_list_public_key(&SEED));
        let a = ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&bytes), "publicKey": pk, "now": ISSUED, "newestIssued": ISSUED - 1 })).unwrap();
        assert_eq!(a["keyConfig"], hex(&new));
        assert_eq!((a["issued"].as_u64(), a["notAfter"].as_u64()), (Some(ISSUED), Some(NOT_AFTER)));
        assert!(ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&bytes), "publicKey": pk, "now": NOT_AFTER + 1 })).is_err());
        assert!(ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&bytes), "publicKey": pk, "newestIssued": ISSUED + 1 })).is_err());
        assert!(ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&bytes), "publicKey": pk, "now": "soon" })).is_err());
        assert!(ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&bytes) })).is_err(), "no public key");
    }
}

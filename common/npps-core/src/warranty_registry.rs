//! The warranty registry's two signed forms (`NP-FW-EMMC-002` §A.4a (2), (5); `REQ-WARR-13`, `REQ-WARR-16`;
//! `OI-PRIV-109`).
//!
//! **The owner's end.** At registration the owner's app makes an Ed25519 owner key; its public half goes to the registry
//! with the registration and its private half stays in the warranty owner's store. Ending a registration is a request
//! signed by that key, and the registry ends nothing it cannot verify. The signed bytes name the form and the token, so a
//! signature made for anything else (a superseded notice, a study descriptor) is never an end:
//!
//! ```text
//! NP-WARRANTY-END-V1\n
//! 64:<warranty token, 64 lowercase hex digits>\n
//! ```
//!
//! Ed25519 signatures are deterministic, so the same key signing the same token gives the same signature every time: an
//! app that resends a queued end after a lost answer sends the bytes the registry already accepted, which is what lets
//! the registry recognise it after the key has gone with the identity (`REQ-WARR-13` (e)).
//!
//! **Since `OI-PRIV-118` (2026-12-25) the 32 bytes an end signs are the registration's helmet commitment, not a
//! warranty token**: the registry keeps no token (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A). The bytes
//! signed, and so this code, are unchanged; the field is still named `token` here and in the ops below. Whether the
//! form should be renamed or versioned for its new content, and the commitment and transfer-secret constructions
//! themselves, are the cryptography reviewer's (`OI-EMMC2-02`; `OI-PRIV-118` (2)), and no code for them is written.
//!
//! **The live-token list.** The registry published the tokens whose registration is live, one way, to the fleet ingest,
//! which refuses an upload under any other token (`NP-INFRA-001` §3.3e (2); `REQ-WARR-16`, `REQ-SHDR-16`). **Since
//! `OI-PRIV-118` nothing writes it**: the registry holds no token. The ingest still reads the form, and with no list
//! answers every upload `503` until the blind-signed credential that replaces it is built (`OI-PRIV-122`). Its bytes:
//!
//! ```text
//! NP-LIVE-TOKENS-V1\n          the form
//! issued                       8 bytes, big-endian: Unix seconds when the list was made (the list's time, no registration's)
//! count                        4 bytes, big-endian
//! tokens                       count × 32 bytes, strictly ascending
//! signature                    64 bytes: Ed25519 over everything before it, by the registry's export key
//! ```
//!
//! Ascending order is the only order allowed, so the list's order says nothing about when a token was registered. The
//! ingest holds only the export key's public half, and refuses a list that does not verify, is not strictly ascending,
//! or carries anything after the signature.
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `warrantyOwnerKey` | `seed` (a secret, 32 bytes) | `{publicKey}` |
//! | `warrantyEndSign` | `seed` (a secret), `token` (32 bytes, hex) | `{signature}` (64 bytes, hex) |
//! | `warrantyEndVerify` | `publicKey`, `token`, `signature` (hex) | `{ok}`; anything wrong is `ok: false`, never an error |

use crate::migration::{hex, unhex};
use ed25519_dalek::{Signature, Signer, SigningKey, VerifyingKey};
use serde_json::{json, Value};
use sha2::{Digest, Sha256};

type R<T> = Result<T, String>;

/// The end's domain separator and form name.
pub const END_FORM: &str = "NP-WARRANTY-END-V1";
/// The live-token list's domain separator and form name.
pub const LIST_FORM: &str = "NP-LIVE-TOKENS-V1";
/// A warranty token (`NP-FW-EMMC-002` §A.2): 256 bits.
pub const TOKEN_LEN: usize = 32;
const SIG_LEN: usize = 64;

/// The bytes an owner signs to end the registration under `token`.
pub fn end_message(token: &[u8; TOKEN_LEN]) -> Vec<u8> {
    let t = hex(token);
    format!("{END_FORM}\n{}:{t}\n", t.len()).into_bytes()
}

/// The owner's signature on an end, from the owner key's seed.
pub fn sign_end(seed: &[u8; 32], token: &[u8; TOKEN_LEN]) -> [u8; SIG_LEN] {
    SigningKey::from_bytes(seed).sign(&end_message(token)).to_bytes()
}

/// Whether `signature` is the owner's end of the registration under `token`, under the strict check. Any length that is
/// wrong, or a key that is not a point, is `false`.
pub fn verify_end(public_key: &[u8], token: &[u8], signature: &[u8]) -> bool {
    let (Ok(public_key), Ok(token), Ok(signature)) =
        (<[u8; 32]>::try_from(public_key), <[u8; TOKEN_LEN]>::try_from(token), <[u8; SIG_LEN]>::try_from(signature))
    else {
        return false;
    };
    let Ok(key) = VerifyingKey::from_bytes(&public_key) else { return false };
    key.verify_strict(&end_message(&token), &Signature::from_bytes(&signature)).is_ok()
}

/// Whether `bytes` can be an owner key: 32 bytes that decode as a point. The registry refuses a registration whose key
/// is not, because no end could ever verify under it.
pub fn is_owner_key(bytes: &[u8]) -> bool {
    <[u8; 32]>::try_from(bytes).ok().is_some_and(|k| VerifyingKey::from_bytes(&k).is_ok())
}

/// The receipt the registry keeps for an end it accepted: the SHA-256 of the signature (`REQ-WARR-13` (e)).
pub fn end_receipt(signature: &[u8]) -> [u8; 32] {
    Sha256::digest(signature).into()
}

/// What the registry keeps of a one-time end link: its SHA-256, so a reader of the table cannot follow one
/// (`REQ-WARR-14` (c)).
pub fn link_digest(link: &[u8]) -> [u8; 32] {
    Sha256::digest(link).into()
}

/// The public half of a seed: the owner key's, or the export key's for the ingest's configuration.
pub fn public_key(seed: &[u8; 32]) -> [u8; 32] {
    *SigningKey::from_bytes(seed).verifying_key().as_bytes()
}

/// The live-token list, signed by the export key's seed. The tokens are sorted and duplicates dropped here, so the caller
/// cannot hand the list an order that says anything.
pub fn encode_live_tokens(export_seed: &[u8; 32], issued: u64, tokens: &[[u8; TOKEN_LEN]]) -> Vec<u8> {
    let mut sorted = tokens.to_vec();
    sorted.sort_unstable();
    sorted.dedup();
    let mut out = Vec::with_capacity(LIST_FORM.len() + 1 + 12 + sorted.len() * TOKEN_LEN + SIG_LEN);
    out.extend_from_slice(LIST_FORM.as_bytes());
    out.push(b'\n');
    out.extend_from_slice(&issued.to_be_bytes());
    out.extend_from_slice(&(sorted.len() as u32).to_be_bytes());
    sorted.iter().for_each(|t| out.extend_from_slice(t));
    let sig = SigningKey::from_bytes(export_seed).sign(&out).to_bytes();
    out.extend_from_slice(&sig);
    out
}

/// A list that verified: when it was issued, and its tokens in ascending order.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LiveTokens {
    pub issued: u64,
    pub tokens: Vec<[u8; TOKEN_LEN]>,
}

impl LiveTokens {
    /// Whether `token` is live in this list.
    pub fn contains(&self, token: &[u8; TOKEN_LEN]) -> bool {
        self.tokens.binary_search(token).is_ok()
    }
}

/// Opens a live-token list under the export key's public half. Refuses a list with the wrong form, a length that does
/// not match its count, tokens not strictly ascending, or a signature that does not verify.
pub fn decode_live_tokens(export_public_key: &[u8; 32], bytes: &[u8]) -> R<LiveTokens> {
    let head = LIST_FORM.len() + 1;
    if bytes.len() < head + 12 + SIG_LEN || &bytes[..LIST_FORM.len()] != LIST_FORM.as_bytes() || bytes[LIST_FORM.len()] != b'\n' {
        return Err("not a live-token list".into());
    }
    let issued = u64::from_be_bytes(bytes[head..head + 8].try_into().unwrap());
    let count = u32::from_be_bytes(bytes[head + 8..head + 12].try_into().unwrap()) as usize;
    let body_end = count.checked_mul(TOKEN_LEN).and_then(|n| n.checked_add(head + 12)).ok_or("the count overflows")?;
    if bytes.len() != body_end + SIG_LEN {
        return Err("the list's length does not match its count".into());
    }
    let key = VerifyingKey::from_bytes(export_public_key).map_err(|_| "the export key is not a point".to_string())?;
    let sig = Signature::from_bytes(bytes[body_end..].try_into().unwrap());
    key.verify_strict(&bytes[..body_end], &sig).map_err(|_| "the list's signature does not verify".to_string())?;
    let tokens: Vec<[u8; TOKEN_LEN]> = bytes[head + 12..body_end].chunks_exact(TOKEN_LEN).map(|c| c.try_into().unwrap()).collect();
    if tokens.windows(2).any(|w| w[0] >= w[1]) {
        return Err("the list's tokens are not strictly ascending".into());
    }
    Ok(LiveTokens { issued, tokens })
}

fn hex_field(req: &Value, name: &str) -> R<Vec<u8>> {
    unhex(req[name].as_str().ok_or_else(|| format!("{name} is required"))?, name)
}

fn token_of(req: &Value) -> R<[u8; TOKEN_LEN]> {
    hex_field(req, "token")?.as_slice().try_into().map_err(|_| "a warranty token is 32 bytes".to_string())
}

/// The operations of `migration_json` that belong to the warranty registry's forms.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "warrantyOwnerKey" => crate::primitives::seed_key(req).map(|k| json!({ "publicKey": hex(k.verifying_key().as_bytes()) })),
        "warrantyEndSign" => (|| {
            let key = crate::primitives::seed_key(req)?;
            Ok(json!({ "signature": hex(&key.sign(&end_message(&token_of(req)?)).to_bytes()) }))
        })(),
        "warrantyEndVerify" => (|| {
            let ok = match (hex_field(req, "publicKey"), hex_field(req, "token"), hex_field(req, "signature")) {
                (Ok(k), Ok(t), Ok(s)) => verify_end(&k, &t, &s),
                _ => false,
            };
            Ok(json!({ "ok": ok }))
        })(),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    const SEED: [u8; 32] = [7; 32];
    const TOKEN: [u8; 32] = [0xab; 32];

    fn public(seed: &[u8; 32]) -> [u8; 32] {
        *SigningKey::from_bytes(seed).verifying_key().as_bytes()
    }

    // @verifies REQ-WARR-13#c
    #[test]
    fn an_end_verifies_only_under_its_key_for_its_token() {
        let sig = sign_end(&SEED, &TOKEN);
        assert!(verify_end(&public(&SEED), &TOKEN, &sig));
        assert!(!verify_end(&public(&[8; 32]), &TOKEN, &sig), "another owner's key");
        assert!(!verify_end(&public(&SEED), &[0xac; 32], &sig), "another token");
        let mut bent = sig;
        bent[0] ^= 1;
        assert!(!verify_end(&public(&SEED), &TOKEN, &bent), "an altered signature");
        assert!(!verify_end(&public(&SEED)[..31], &TOKEN, &sig), "a short key");
        assert!(!verify_end(&public(&SEED), &TOKEN[..31], &sig), "a short token");
        assert!(!verify_end(&public(&SEED), &TOKEN, &sig[..63]), "a short signature");
    }

    // @verifies REQ-WARR-13#c
    #[test]
    fn a_signature_over_other_bytes_is_not_an_end() {
        // The same key signing the bare token, or another form's bytes, makes no end.
        let k = SigningKey::from_bytes(&SEED);
        assert!(!verify_end(&public(&SEED), &TOKEN, &k.sign(&TOKEN).to_bytes()));
        let other = format!("NP-SUPERSEDED-V1\n64:{}\n", hex(&TOKEN));
        assert!(!verify_end(&public(&SEED), &TOKEN, &k.sign(other.as_bytes()).to_bytes()));
        assert_eq!(end_message(&TOKEN), format!("NP-WARRANTY-END-V1\n64:{}\n", hex(&TOKEN)).into_bytes());
    }

    // @verifies REQ-WARR-13#e
    #[test]
    fn the_same_end_signed_twice_is_the_same_bytes_and_the_same_receipt() {
        assert_eq!(sign_end(&SEED, &TOKEN), sign_end(&SEED, &TOKEN));
        assert_eq!(end_receipt(&sign_end(&SEED, &TOKEN)), end_receipt(&sign_end(&SEED, &TOKEN)));
        assert_ne!(end_receipt(&sign_end(&SEED, &TOKEN)), end_receipt(&sign_end(&SEED, &[0xac; 32])));
        // SHA-256 of "abc", so the digest is the standard one and not a home-made hash.
        assert_eq!(hex(&link_digest(b"abc")), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    }

    // @verifies REQ-WARR-13#a
    #[test]
    fn an_owner_key_is_32_bytes_that_decode_as_a_point() {
        assert!(is_owner_key(&public(&SEED)));
        assert!(!is_owner_key(&public(&SEED)[..31]));
        // y = 2 is not on the curve (no x satisfies the equation), so it is no key.
        let mut not_a_point = [0u8; 32];
        not_a_point[0] = 2;
        assert!(!is_owner_key(&not_a_point));
    }

    // @verifies REQ-SHDR-16#a
    #[test]
    fn a_list_carries_its_tokens_sorted_and_opens_under_the_export_key() {
        let tokens = [[3u8; 32], [1u8; 32], [2u8; 32], [1u8; 32]];
        let bytes = encode_live_tokens(&SEED, 1_765_000_000, &tokens);
        let list = decode_live_tokens(&public(&SEED), &bytes).unwrap();
        assert_eq!(list.issued, 1_765_000_000);
        assert_eq!(list.tokens, vec![[1u8; 32], [2u8; 32], [3u8; 32]], "sorted, duplicates dropped");
        assert!(list.contains(&[2u8; 32]) && !list.contains(&[4u8; 32]));
        // Nothing but the form, the time, the count, the tokens and the signature.
        assert_eq!(bytes.len(), LIST_FORM.len() + 1 + 8 + 4 + 3 * 32 + 64);
        let empty = encode_live_tokens(&SEED, 5, &[]);
        assert_eq!(decode_live_tokens(&public(&SEED), &empty).unwrap().tokens, Vec::<[u8; 32]>::new());
    }

    // @verifies REQ-SHDR-16#a
    #[test]
    fn a_list_that_is_not_the_registrys_is_refused() {
        let bytes = encode_live_tokens(&SEED, 9, &[[1u8; 32], [2u8; 32]]);
        assert!(decode_live_tokens(&public(&[8; 32]), &bytes).is_err(), "another key");
        let mut bent = bytes.clone();
        bent[LIST_FORM.len() + 1 + 12] ^= 1;
        assert!(decode_live_tokens(&public(&SEED), &bent).is_err(), "a token changed");
        let mut longer = bytes.clone();
        longer.push(0);
        assert!(decode_live_tokens(&public(&SEED), &longer).is_err(), "bytes after the signature");
        assert!(decode_live_tokens(&public(&SEED), &bytes[..bytes.len() - 1]).is_err(), "truncated");
        let mut form = bytes.clone();
        form[0] = b'X';
        assert!(decode_live_tokens(&public(&SEED), &form).is_err(), "another form");
        // A list signed with its tokens out of order (made by hand, as encode never would) is refused though it verifies.
        let k = SigningKey::from_bytes(&SEED);
        let mut body = format!("{LIST_FORM}\n").into_bytes();
        body.extend_from_slice(&9u64.to_be_bytes());
        body.extend_from_slice(&2u32.to_be_bytes());
        body.extend_from_slice(&[2u8; 32]);
        body.extend_from_slice(&[1u8; 32]);
        let sig = k.sign(&body).to_bytes();
        body.extend_from_slice(&sig);
        assert!(decode_live_tokens(&public(&SEED), &body).unwrap_err().contains("ascending"));
    }

    // @verifies REQ-WARR-13#c
    #[test]
    fn the_ops_sign_and_verify_through_migration_json() {
        use crate::secret_io::test_support::migration_json;
        let ask = |v: Value| -> Value { serde_json::from_str(&migration_json(&v.to_string()).unwrap()).unwrap() };
        let seed = hex(&SEED);
        let key = ask(json!({ "op": "warrantyOwnerKey", "seed": seed }));
        assert_eq!(key["publicKey"], hex(&public(&SEED)));
        let sig = ask(json!({ "op": "warrantyEndSign", "seed": seed, "token": hex(&TOKEN) }));
        assert_eq!(sig["signature"], hex(&sign_end(&SEED, &TOKEN)));
        let v = |token: &[u8], sig: &Value| ask(json!({ "op": "warrantyEndVerify", "publicKey": key["publicKey"], "token": hex(token), "signature": sig }))["ok"].clone();
        assert_eq!(v(&TOKEN, &sig["signature"]), true);
        assert_eq!(v(&[0xac; 32], &sig["signature"]), false);
        assert_eq!(v(&TOKEN, &json!("00")), false, "a wrong length is a refusal, not an error");
        assert!(migration_json(&json!({ "op": "warrantyEndSign", "seed": seed, "token": "00" }).to_string()).is_err());
    }
}

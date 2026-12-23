//! A secret given as text is refused, in every build (`SWR-MG-32` (h); `OI-PRIV-12` stage 2, the principal, 2026-11-19).
//!
//! The refusal is not a Cargo feature and has no switch: it was one until every host used the byte entry point, and was
//! removed when it was turned on, so no build can be told to read hex again (`CLAUDE.md` §5.1, §23). These run in every
//! `cargo test`, with no flag, and they show both halves: the text form is refused by name, and the byte form works.

use neurone_npps_core::api::{migration_json, migration_secret_json};
use serde_json::{json, Value};

const NONCE: &str = "a0a1a2a3a4a5a6a7a8a9aaab";

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn ask(v: Value) -> Result<Value, String> {
    migration_json(&v.to_string()).map(|s| serde_json::from_str(&s).unwrap())
}

fn beside(v: Value, secret: &[u8]) -> Result<Value, String> {
    let mut framed = (secret.len() as u32).to_be_bytes().to_vec();
    framed.extend_from_slice(secret);
    migration_secret_json(&v.to_string(), &framed).map(|(s, _)| serde_json::from_str(&s).unwrap())
}

/// Refused by name, which is how a host finds out what it did wrong: not "malformed", not "too short".
fn refused(r: &Result<Value, String>) -> bool {
    match r {
        Err(e) => e.starts_with("hex_key_refused"),
        Ok(v) => v["reason"].as_str().is_some_and(|s| s.starts_with("hex_key_refused")),
    }
}

// @verifies SWR-MG-32#h
#[test]
fn a_key_as_hex_text_is_refused_and_the_same_key_as_bytes_works() {
    let key = [7u8; 32];
    let as_text = ask(json!({ "op": "sealValue", "key": hex(&key), "nonce": NONCE, "name": "np.n", "value": "x" }));
    assert!(refused(&as_text), "{as_text:?}");
    let as_bytes = beside(json!({ "op": "sealValue", "key": { "$secret": 0 }, "nonce": NONCE, "name": "np.n", "value": "x" }), &key);
    assert!(as_bytes.unwrap()["sealed"].is_string());
}

// @verifies SWR-MG-32#h
#[test]
fn a_passphrase_as_text_is_refused_by_name_and_as_bytes_works() {
    let pass = ask(json!({ "op": "passphraseSecret", "passphrase": "correct horse battery staple" })).unwrap();
    // A refusal is named; it is not reported as "too short" or "malformed", which would send a host looking elsewhere.
    assert_eq!(pass["ok"], false);
    assert!(pass["reason"].as_str().unwrap().starts_with("hex_key_refused"), "{pass}");
    let bytes = beside(json!({ "op": "passphraseSecret", "passphrase": { "$secret": 0 } }), b"correct horse battery staple").unwrap();
    assert_eq!(bytes["ok"], true);
}

// @verifies SWR-MG-32#h
#[test]
fn every_field_that_is_a_secret_is_refused_as_text() {
    let k = hex(&[9u8; 32]);
    let kdf = ask(json!({ "op": "bundleKdf", "method": "recoveryCode", "salt": "5a".repeat(32) })).unwrap()["kdf"].clone();
    let header = ask(json!({ "op": "archiveStart", "salt": "01".repeat(16) })).unwrap()["header"].clone();
    let config = beside(json!({ "op": "ohttpGenerateKey", "seed": { "$secret": 0 }, "keyId": 1 }), &[5u8; 32]).unwrap()["keyConfig"].clone();
    let aws = |field: &str| {
        let mut r = json!({ "op": "awsSigV4", "method": "GET", "host": "h.s3.amazonaws.com", "path": "/", "query": [], "headers": {}, "payloadHash": "UNSIGNED-PAYLOAD",
            "region": "us-east-1", "service": "s3", "accessKeyId": "AKIAIOSFODNN7EXAMPLE", "secretAccessKey": { "$secret": 0 }, "amzDate": "20130524T000000Z" });
        r[field] = json!("text");
        r
    };
    let cases = [
        json!({ "op": "openValue", "key": k, "name": "np.n", "sealed": "00" }),
        json!({ "op": "ed25519Sign", "seed": k, "message": "00ff" }),
        json!({ "op": "deriveBundleKey", "secret": k, "kdf": kdf }),
        json!({ "op": "deriveBundleKey", "passphrase": "correct horse battery staple", "kdf": kdf }),
        json!({ "op": "deriveBundleKey", "recoveryCode": "ABCD-EFGH", "kdf": kdf }),
        json!({ "op": "deriveUhdrKey", "seed": k, "salt": "09".repeat(32) }),
        json!({ "op": "wrapKey", "key": k, "data": k, "nonce": NONCE, "name": "np.n" }),
        json!({ "op": "keyImport", "purpose": "data", "key": k }),
        json!({ "op": "encodeRecoveryCode", "bytes": k }),
        json!({ "op": "parseRecoveryCode", "code": "ABCD-EFGH" }),
        json!({ "op": "ohttpGenerateKey", "seed": k, "keyId": 1 }),
        json!({ "op": "ohttpGatewayOpen", "keyConfig": config, "privateKey": k, "request": "00" }),
        json!({ "op": "archiveSealChunk", "objectId": "recording:r", "key": k, "header": header, "counter": 0, "last": true, "data": "00" }),
        json!({ "op": "sealBundle", "epoch": 1, "kind": "uhdr", "key": k, "nonce": NONCE, "items": {}, "kdf": kdf }),
        aws("secretAccessKey"),
        // The session token is text too, and is refused beside a secret that is bytes.
        aws("sessionToken"),
    ];
    for case in cases {
        let r = ask(case.clone());
        let r = if case["op"] == "awsSigV4" { beside(case.clone(), b"wJalrXUtnFEMI/K7MDENG/bPxRfiCYEXAMPLEKEY") } else { r };
        // `keyImport` has its own, stricter refusal: it takes the key beside the request or not at all.
        let named = refused(&r) || (case["op"] == "keyImport" && r.as_ref().is_err_and(|e| e.contains("beside the request")));
        assert!(named, "{} was not refused as text: {r:?}", case["op"]);
    }
}

// @verifies SWR-MG-32#h
#[test]
fn the_values_that_are_not_secrets_stay_hex() {
    // A nonce is hex: only secrets are refused.
    let key = [9u8; 32];
    let sealed = beside(json!({ "op": "sealValue", "key": { "$secret": 0 }, "nonce": NONCE, "name": "np.n", "value": "x" }), &key).unwrap();
    assert!(sealed["sealed"].is_string());
    // A digest's input is not a secret, and the gateway's response nonce is not either.
    assert!(ask(json!({ "op": "sha256", "bytes": "00ff" })).unwrap()["digest"].is_string());
}

// @verifies SWR-MG-32#h
#[test]
fn an_answer_that_holds_a_secret_is_not_made_text_on_the_plain_entry_point() {
    // A kept key is the one secret the plain entry point can be given. An operation that answers a key from it has nowhere to
    // put the bytes beside the answer, and does not answer them as hex: it is refused by name.
    let wrapping = beside(json!({ "op": "keyImport", "purpose": "data", "key": { "$secret": 0 } }), &[0x5au8; 32]).unwrap()["key"].clone();
    let mut framed = 32u32.to_be_bytes().to_vec();
    framed.extend_from_slice(&[7u8; 32]);
    let (wrapped, _) = migration_secret_json(&json!({ "op": "wrapKey", "key": wrapping, "nonce": NONCE, "name": "np.w", "data": { "$secret": 0 } }).to_string(), &framed).unwrap();
    let sealed = serde_json::from_str::<Value>(&wrapped).unwrap()["sealed"].clone();
    let plain = ask(json!({ "op": "unwrapKey", "key": wrapping, "name": "np.w", "sealed": sealed }));
    assert!(refused(&plain), "{plain:?}");
    // Through the byte entry point the same request answers, with the key beside the answer.
    let (answer, secrets) = migration_secret_json(&json!({ "op": "unwrapKey", "key": wrapping, "name": "np.w", "sealed": sealed }).to_string(), &[]).unwrap();
    assert_eq!(serde_json::from_str::<Value>(&answer).unwrap()["key"], json!({ "$secret": 0 }));
    assert!(!secrets.is_empty());
    ask(json!({ "op": "keyReleaseAll" })).unwrap();
}

// @verifies SWR-MG-32#h
#[test]
fn there_is_no_way_back_to_reading_hex() {
    // No Cargo feature, no `cfg(feature)` in the secret boundary and no run-time flag: the refusal is a fact of the code. A
    // build that offered one would be a way for a later change to read hex again without anyone deciding to.
    let root = env!("CARGO_MANIFEST_DIR");
    let read = |p: &str| std::fs::read_to_string(format!("{root}/{p}")).unwrap();
    assert!(!read("Cargo.toml").contains("refuse-hex-keys"), "the core grew a switch for the refusal");
    assert!(!read("src/secret_io.rs").contains("cfg(feature"), "the secret boundary is conditional on a feature");
    for crate_dir in ["../npps-ffi", "../npps-jni", "../../infra/fleet/gateway"] {
        assert!(!read(&format!("{crate_dir}/Cargo.toml")).contains("refuse-hex-keys"), "{crate_dir} passes a switch through");
    }
    assert!(!read("../../scripts/build-npps-wasm.sh").contains("refuse-hex-keys"), "the wasm build chooses the refusal");
}

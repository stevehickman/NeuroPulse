//! The profile blob's golden vectors and builder (`REQ-EMMC2-11` (c); `NP-FW-HUB-001` §4.9; `NP-FW-EMMC-002` §C.8.9).
//!
//! `common/testdata/profile-blob-golden.json` is made here and read by the hub's C tests (`np_profile_cmd_tests`), so the
//! shared core's builder and the hub's verifier are checked against the same bytes. This test rebuilds every vector and
//! fails if the file differs; `NPPS_REGEN_PROFILE_GOLDEN=1 cargo test --test profile_blob` writes it again.
//!
//! The serial and challenge are the C fixture's (`0x30 + i`, `0xC0 + i`). The profile id and credential are TEST values.

use neurone_npps_core::api::migration_secret_json;
use neurone_npps_core::profile_credential::{close_blob, open_blob};
use serde_json::{json, Value};
use std::path::PathBuf;

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn serial() -> [u8; 32] {
    core::array::from_fn(|i| 0x30 + i as u8)
}
fn challenge() -> [u8; 16] {
    core::array::from_fn(|i| 0xC0 + i as u8)
}
fn profile_id() -> [u8; 16] {
    core::array::from_fn(|i| 0xD0 + i as u8)
}
fn credential() -> [u8; 32] {
    core::array::from_fn(|i| 0xA0 + i as u8)
}

fn golden() -> Value {
    json!({
        "_comment": "Profile blob vectors (NP-FW-HUB-001 4.9.1; NP-FW-EMMC-002 C.8.9; REQ-EMMC2-11 (c)). Made by common/npps-core/tests/profile_blob.rs (NPPS_REGEN_PROFILE_GOLDEN=1); read by firmware/hub_control/tests/np_profile_cmd_tests.c. TEST values only. `open` must equal the hub test's own well-formed open of `profile_id` with `credential`; `close` is ACCEPTED with or without a profile open.",
        "serial": hex(&serial()),
        "challenge": hex(&challenge()),
        "profile_id": hex(&profile_id()),
        "credential": hex(&credential()),
        "vectors": {
            "open": { "hex": hex(&open_blob(&serial(), &challenge(), &profile_id(), &credential())), "status": "BYTES" },
            "close": { "hex": hex(&close_blob(&serial(), &challenge())), "status": "ACCEPTED" }
        }
    })
}

// @verifies REQ-EMMC2-11#c
#[test]
fn the_golden_file_is_what_the_builder_makes() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../testdata/profile-blob-golden.json");
    let text = serde_json::to_string_pretty(&golden()).unwrap() + "\n";
    if std::env::var("NPPS_REGEN_PROFILE_GOLDEN").is_ok() {
        std::fs::write(&path, &text).unwrap();
    }
    let on_disk = std::fs::read_to_string(&path).expect("profile-blob-golden.json is missing: regenerate it");
    assert_eq!(on_disk, text, "profile-blob-golden.json is stale: NPPS_REGEN_PROFILE_GOLDEN=1 cargo test --test profile_blob");
}

fn ask(req: Value, secret: &[u8]) -> (Value, Vec<u8>) {
    let mut framed = (secret.len() as u32).to_be_bytes().to_vec();
    framed.extend_from_slice(secret);
    let (answer, beside) = migration_secret_json(&req.to_string(), &framed).unwrap();
    (serde_json::from_str(&answer).unwrap(), beside.to_vec())
}

/// The secret beside an answer: a 4-byte big-endian length and the bytes, at the `$secret` index the answer names.
fn first_secret(beside: &[u8]) -> Vec<u8> {
    let n = u32::from_be_bytes(beside[0..4].try_into().unwrap()) as usize;
    beside[4..4 + n].to_vec()
}

// @verifies REQ-EMMC2-11#d
#[test]
fn the_credential_and_the_open_blob_cross_the_boundary_only_as_bytes() {
    let salt: String = (0..32u8).map(|i| format!("{:02x}", i.wrapping_mul(7).wrapping_add(1))).collect();
    let (a, beside) = ask(json!({ "op": "profilePhoneStage", "secret": { "$secret": 0 }, "salt": salt }), b"a person's credential");
    assert_eq!(a["ok"], true, "{a}");
    assert!(a["credential"]["$secret"].is_number(), "the credential is never text: {a}");
    let cred = first_secret(&beside);
    assert_eq!(cred.len(), 32);

    let (b, beside) = ask(
        json!({ "op": "profileOpenBlob", "serial": hex(&serial()), "challenge": hex(&challenge()), "profileId": hex(&profile_id()),
                "credential": { "$secret": 0 } }),
        &cred,
    );
    assert!(b["blob"]["$secret"].is_number(), "the open blob carries the credential, so it is never text: {b}");
    let blob = first_secret(&beside);
    assert_eq!(&blob[72..], cred.as_slice());

    // As hex text, the credential is refused by name (`SWR-MG-32` (h)).
    let refused = neurone_npps_core::api::migration_json(
        &json!({ "op": "profileOpenBlob", "serial": hex(&serial()), "challenge": hex(&challenge()), "profileId": hex(&profile_id()),
                 "credential": hex(&cred) })
        .to_string(),
    );
    assert!(refused.is_err_and(|e| e.starts_with("hex_key_refused")));
}

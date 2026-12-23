//! How a test asks the core for an operation that takes a secret (`SWR-MG-32` (h)).
//!
//! A test writes its request the readable way, a key as hex and a passphrase as text. This moves each secret beside the
//! request as bytes before the call, and reads a secret in the answer back as hex, so a test can compare it or hand it to
//! the next request. **It is a test helper and nothing in it makes the core read text:** the same request sent straight to
//! `migration_json` is refused (`tests/refuse_hex_keys.rs`). It is included by the crate's unit tests (`secret_io.rs`) and by
//! the integration tests that need it, from this one file.
#![allow(dead_code)]

use neurone_npps_core::api::migration_secret_json;
use serde_json::{json, Value};

/// The fields that are a secret as hex, wherever they sit in a request (a flow's `params` nest them).
const HEX_FIELDS: [&str; 7] = ["key", "seed", "secret", "privateKey", "entropy", "profileSecret", "data"];
/// The fields that are a secret as text.
const TEXT_FIELDS: [&str; 4] = ["passphrase", "recoveryCode", "secretAccessKey", "sessionToken"];

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// `Some` if `s` is whole bytes of hex. A run of digits that is not stays as the text it was, so the core's refusal of a bad
/// key still has something to refuse.
fn unhex(s: &str) -> Option<Vec<u8>> {
    if s.len() % 2 != 0 || !s.is_ascii() {
        return None;
    }
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).ok()).collect()
}

fn framed(secrets: &[Vec<u8>]) -> Vec<u8> {
    let mut out = vec![];
    for s in secrets {
        out.extend_from_slice(&(s.len() as u32).to_be_bytes());
        out.extend_from_slice(s);
    }
    out
}

fn unframed(mut bytes: &[u8]) -> Vec<Vec<u8>> {
    let mut out = vec![];
    while !bytes.is_empty() {
        let len = u32::from_be_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]) as usize;
        out.push(bytes[4..4 + len].to_vec());
        bytes = &bytes[4 + len..];
    }
    out
}

fn move_beside(op: &str, v: &mut Value, given: &mut Vec<Vec<u8>>) {
    match v {
        Value::Object(map) => {
            for (name, field) in map.iter_mut() {
                // A flow's state is the core's own and carries what it put there (the SPAKE2 seed is text in it, `OI-PRIV-12`), so it
                // goes back as it came.
                if name == "state" {
                    continue;
                }
                let hex_field = (HEX_FIELDS.contains(&name.as_str())
                    && (name != "data" || op == "wrapKey")
                    && (name != "entropy" || op == "ohttpSeal" || op == "heldSeal" || op == "mailboxReplySeal" || op == "mailboxSeal"))
                    || (name == "bytes" && op == "encodeRecoveryCode");
                let text_field = TEXT_FIELDS.contains(&name.as_str()) || (name == "code" && op == "parseRecoveryCode");
                if let Value::String(s) = field {
                    let bytes = if hex_field {
                        Some(unhex(s).unwrap_or_else(|| s.as_bytes().to_vec()))
                    } else if text_field {
                        Some(s.as_bytes().to_vec())
                    } else {
                        None
                    };
                    if let Some(b) = bytes {
                        given.push(b);
                        *field = json!({ "$secret": given.len() - 1 });
                    }
                } else {
                    move_beside(op, field, given);
                }
            }
        }
        Value::Array(items) => items.iter_mut().for_each(|i| move_beside(op, i, given)),
        _ => {}
    }
}

fn back_to_hex(v: &mut Value, answered: &[Vec<u8>]) {
    match v {
        Value::Object(map) if map.len() == 1 && map.get("$secret").and_then(Value::as_u64).is_some() => {
            *v = json!(hex(&answered[map["$secret"].as_u64().unwrap() as usize]));
        }
        Value::Object(map) => map.values_mut().for_each(|f| back_to_hex(f, answered)),
        Value::Array(items) => items.iter_mut().for_each(|i| back_to_hex(i, answered)),
        _ => {}
    }
}

/// `migration_json` for a test: secrets in the request go beside it as bytes, and a secret in the answer is read back as hex.
pub fn migration_json(request: &str) -> Result<String, String> {
    let mut v: Value = serde_json::from_str(request).map_err(|e| e.to_string())?;
    let op = v["op"].as_str().unwrap_or("").to_string();
    let mut given = vec![];
    move_beside(&op, &mut v, &mut given);
    let (answer, answered) = migration_secret_json(&v.to_string(), &framed(&given))?;
    let mut a: Value = serde_json::from_str(&answer).map_err(|e| e.to_string())?;
    back_to_hex(&mut a, &unframed(&answered));
    Ok(a.to_string())
}

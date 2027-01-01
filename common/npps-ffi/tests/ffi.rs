//! The C ABI through its own functions, against the web reference: the shipped library, the
//! corpus and the 22 golden descriptors, as bytes in and bytes out. What this adds over the
//! core's tests is the marshalling: buffer ownership, UTF-8 (messages contain `—` and `²`),
//! return codes and the failure paths.

use neurone_npps_core::constants::status;
use neurone_npps_ffi::{
    npps_alloc, npps_compile_json, npps_compile_report_json, npps_free, npps_library_json, npps_migration_json, npps_migration_secret_json, npps_namespace_json, npps_parse_json, npps_serialize_json, npps_validate_json,
};
use serde_json::Value;
use std::fs;
use std::path::PathBuf;
use std::ptr;

fn root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..")
}

fn data(name: &str) -> Value {
    serde_json::from_str(&fs::read_to_string(root().join("app/NeurOneShared/TestData").join(name)).unwrap()).unwrap()
}

type Call = unsafe extern "C" fn(*const u8, usize, *mut *mut u8, *mut usize) -> i32;

fn run(f: Call, input: &[u8]) -> (i32, Vec<u8>) {
    let (mut out, mut len) = (ptr::null_mut(), 0usize);
    let code = unsafe { f(input.as_ptr(), input.len(), &mut out, &mut len) };
    let bytes = if out.is_null() { vec![] } else { unsafe { std::slice::from_raw_parts(out, len).to_vec() } };
    unsafe { npps_free(out, len) };
    (code, bytes)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

// @verifies REQ-NPPS-12
#[test]
fn parse_agrees_with_the_web_parser_over_the_library_and_the_corpus() {
    let g = data("npps-parse-golden.json");
    let mut bad = Vec::new();
    let mut check = |name: &str, src: &str, want: &Value| {
        let (code, out) = run(npps_parse_json, src.as_bytes());
        let text = String::from_utf8(out).expect("UTF-8 out");
        match want.get("error").and_then(Value::as_str) {
            Some(msg) => {
                if code != status::REFUSED || text != msg {
                    bad.push(format!("{name}: code {code}, {text:?} vs {msg:?}"));
                }
            }
            None => {
                let got: Value = serde_json::from_str(&text).unwrap_or(Value::Null);
                // The web parser keeps only the first `limits` block; the core reports every one.
                let first_limits = got["limits"].as_array().and_then(|l| l.first().cloned()).unwrap_or(Value::Null);
                let same = ["entries", "zones", "conditions", "wavelengthRules"].iter().all(|k| got[k] == want[k])
                    && first_limits == want["limits"];
                if code != status::OK || !same {
                    bad.push(format!("{name}: code {code}, the parse result differs"));
                }
            }
        }
    };
    for (rel, want) in g["files"].as_object().unwrap() {
        check(rel, &fs::read_to_string(root().join(rel)).unwrap(), want);
    }
    for (name, case) in g["cases"].as_object().unwrap() {
        check(name, case["source"].as_str().unwrap(), case);
    }
    assert!(bad.is_empty(), "{} divergence(s):\n{}", bad.len(), bad.join("\n"));
}

fn request(def: &Value, c: &Value, with_clinician: bool) -> Vec<u8> {
    let uuid = format!("{:02x}", c["sessionUuidByte"].as_u64().unwrap()).repeat(16);
    serde_json::json!({
        "def": def, "zones": c["zones"],
        "clinicianSockets": if with_clinician { c["clinicianSockets"].clone() } else { Value::Null },
        "deviceSerialHex": null, "nowUnix": c["compiledAt"], "sessionUuidHex": uuid, "wavelengthRules": null,
    })
    .to_string()
    .into_bytes()
}

// @verifies REQ-NPPS-12
#[test]
fn compile_agrees_with_the_web_compiler_in_bytes_and_messages() {
    let c = data("hub-descriptor-cases.json");
    for (name, case) in c["cases"].as_object().unwrap() {
        let (code, out) = run(npps_compile_json, &request(&case["def"], &c, true));
        assert_eq!(code, status::OK, "{name}: {}", String::from_utf8_lossy(&out));
        assert_eq!(hex(&out), case["hex"].as_str().unwrap(), "{name}");
    }
    let mut refused = 0;
    for (name, case) in c["errors"].as_object().unwrap() {
        let Some(want) = case["message"].as_str() else { continue };
        let with = !case["noClinicianSockets"].as_bool().unwrap();
        let (code, out) = run(npps_compile_json, &request(&case["def"], &c, with));
        assert_eq!(code, status::REFUSED, "{name}");
        assert_eq!(String::from_utf8(out).unwrap(), want, "{name}");
        refused += 1;
    }
    assert!(refused >= 15);
}

// @verifies REQ-NPPS-71#e
#[test]
fn the_compile_report_carries_the_same_descriptor_and_refusals_and_the_compilers_warnings() {
    let c = data("hub-descriptor-cases.json");
    let report = |input: &[u8]| -> Value {
        let (code, out) = run(npps_compile_report_json, input);
        assert_eq!(code, status::OK, "{}", String::from_utf8_lossy(&out));
        serde_json::from_slice(&out).unwrap()
    };
    for (name, case) in c["cases"].as_object().unwrap() {
        let want = serde_json::json!({ "descriptorHex": case["hex"], "warnings": [] });
        assert_eq!(report(&request(&case["def"], &c, true)), want, "{name}");
    }
    let mut refused = 0;
    for (name, case) in c["errors"].as_object().unwrap() {
        let Some(want) = case["message"].as_str() else { continue };
        let with = !case["noClinicianSockets"].as_bool().unwrap();
        let (code, out) = run(npps_compile_report_json, &request(&case["def"], &c, with));
        assert_eq!((code, String::from_utf8(out).unwrap().as_str()), (status::REFUSED, want), "{name}");
        refused += 1;
    }
    assert!(refused >= 15);
    // A composite whose layer is shorter than its protocol, under a name that is not ASCII: the warning crosses as it is.
    let name = "Calme — 20 min";
    let audio = serde_json::json!({ "name": name, "timingMode": { "type": "duration", "seconds": 1200 }, "modalities": [{
        "type": "audio_entrainment", "enabled": true,
        "params": { "carrierHz": 440, "volumeDb": 60, "binauralBeatsHz": 10, "eegAdaptive": false, "boneConductionPacer": false },
        "interval": { "startOffsetSeconds": 0, "intervalOnSeconds": 0, "intervalOffSeconds": 0 } }] });
    let input = serde_json::json!({
        "composite": { "name": "C", "conflictResolution": "merge",
                       "layers": [{ "protocolName": name, "startOffsetSeconds": 0, "durationSeconds": 900, "intensityScale": 1 }] },
        "members": { name: audio }, "zones": {}, "clinicianSockets": null, "nowUnix": 1,
        "sessionUuidHex": "11".repeat(16), "hardwareVersion": 1,
    })
    .to_string();
    let (code, blob) = run(npps_compile_json, input.as_bytes());
    assert_eq!(code, status::OK);
    let warning = serde_json::json!({ "key": "VALIDATE_MSG_LAYER_SHORTER", "args": ["1", name, "15m", "20m"] });
    assert_eq!(report(input.as_bytes()), serde_json::json!({ "descriptorHex": hex(&blob), "warnings": [warning] }));
}

// @verifies REQ-NPPS-15
#[test]
fn bad_arguments_are_refused_not_crashed() {
    let (mut out, mut len) = (ptr::null_mut(), 0usize);
    unsafe {
        assert_eq!(npps_parse_json(ptr::null(), 0, &mut out, &mut len), status::BAD_ARGUMENT);
        assert_eq!(npps_parse_json(b"x".as_ptr(), 1, ptr::null_mut(), &mut len), status::BAD_ARGUMENT);
        // Not UTF-8.
        assert_eq!(npps_parse_json([0xFFu8, 0xFE].as_ptr(), 2, &mut out, &mut len), status::BAD_ARGUMENT);
        // A request that is not JSON is a refusal with a message, not a crash.
        assert_eq!(npps_compile_json(b"{".as_ptr(), 1, &mut out, &mut len), status::REFUSED);
        let msg = std::slice::from_raw_parts(out, len).to_vec();
        npps_free(out, len);
        assert!(String::from_utf8(msg).unwrap().contains("not JSON"));
        // Freeing nothing is fine.
        npps_free(ptr::null_mut(), 0);
    }
}

// @verifies REQ-NPPS-15
#[test]
fn alloc_hands_out_writable_zeroed_bytes_that_free_takes_back() {
    unsafe {
        let p = npps_alloc(8);
        assert!(!p.is_null());
        assert_eq!(std::slice::from_raw_parts(p, 8), &[0u8; 8]);
        *p = 0xAB;
        npps_free(p, 8);
        // A zero length is valid and still freeable.
        let z = npps_alloc(0);
        assert!(!z.is_null());
        npps_free(z, 0);
    }
}

// @verifies REQ-NPPS-12
#[test]
fn namespace_folds_files_through_the_abi_and_reports_a_duplicate() {
    let file = |src: &str| -> Value {
        let (code, out) = run(npps_parse_json, src.as_bytes());
        assert_eq!(code, status::OK);
        serde_json::from_slice(&out).unwrap()
    };
    let files = vec![
        file("zone \"A\" {\n  sockets: [1]\n}\n"),
        file("zone \"A\" {\n  sockets: [2]\n}\nzone \"B\" {\n  sockets: [3]\n}\n"),
    ];
    let (code, out) = run(npps_namespace_json, serde_json::json!({ "files": files }).to_string().as_bytes());
    assert_eq!(code, status::OK);
    let ns: Value = serde_json::from_slice(&out).unwrap();
    assert_eq!(ns["zones"].as_array().unwrap().len(), 1, "A collides and is left undefined; B stays");
    assert!(ns["errors"][0].as_str().unwrap().starts_with("Duplicate zone name 'A'"));
    // A request that is not JSON is a refusal with a message, not a crash.
    let (code, out) = run(npps_namespace_json, b"not json");
    assert_eq!(code, status::REFUSED);
    assert!(String::from_utf8(out).unwrap().contains("not JSON"));
}

// @verifies REQ-NPPS-12
#[test]
fn serialize_writes_the_library_as_the_web_serializer_did() {
    let g = data("npps-serialize-golden.json");
    let mut n = 0;
    for (rel, items) in g["files"].as_object().unwrap() {
        for item in items.as_array().unwrap() {
            n += 1;
            let req = serde_json::json!({ "items": [item["item"]] });
            let (code, out) = run(npps_serialize_json, req.to_string().as_bytes());
            assert_eq!(code, status::OK, "{rel}");
            // The frozen web output stated `hardware_version: N` on every protocol and composite; only a zone does now. It also stated
            // `electrode_area_cm2: N` in every tdcs block; the pad area is the hardware profile's now and is never written.
            let want: String = item["text"].as_str().unwrap().split_inclusive('\n')
                .filter(|l| !l.starts_with("    hardware_version: ") && !l.starts_with("        electrode_area_cm2: "))
                .collect();
            assert_eq!(String::from_utf8(out).unwrap(), want, "{rel}");
        }
    }
    assert!(n > 100);
}

// @verifies REQ-NPPS-15
#[test]
fn serialize_refuses_with_the_message_in_the_buffer() {
    let req = br#"{"items":[{"kind":"zone","zone":{"name":"Z","sockets":[0,999]}}]}"#;
    let (code, out) = run(npps_serialize_json, req);
    assert_eq!(code, status::REFUSED);
    assert_eq!(
        String::from_utf8(out).unwrap(),
        "cannot serialize zone \"Z\": 0, 999 are not sockets on this helmet — ids are whole numbers 1–80"
    );
}

// @verifies REQ-NPPS-15
#[test]
fn validate_returns_keys_not_text() {
    let req = br#"{"entry":{"kind":"single","protocol":{"name":"P","timingMode":{"type":"duration","seconds":1200},
        "modalities":[{"type":"bes_tacs","enabled":true,"params":{"intensityMilliamps":2,"frequencyHz":10,"waveform":"sinusoidal"}}]}},
        "limits":{},"allProtocols":null}"#;
    let (code, out) = run(npps_validate_json, req);
    assert_eq!(code, status::OK);
    let v: Value = serde_json::from_slice(&out).unwrap();
    assert_eq!(v["isValid"], false);
    assert_eq!(v["issues"][0]["message"]["key"], "VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS");
    assert_eq!(v["issues"][0]["message"]["args"], serde_json::json!(["2", "1"]));
}

// @verifies SWR-PL-02
#[test]
fn the_library_rules_cross_the_c_abi_and_a_refusal_is_a_refusal() {
    let req = br#"{"op":"saveCheck","entries":[{"id":"a","familyId":"F","used":true}],"id":"a"}"#;
    let (code, out) = run(npps_library_json, req);
    assert_eq!(code, status::OK);
    let v: Value = serde_json::from_slice(&out).unwrap();
    assert_eq!(v["allowed"], false);
    assert_eq!(v["offer"], "clone_family");

    let (code, out) = run(npps_library_json, br#"{"op":"nope"}"#);
    assert_eq!(code, status::REFUSED);
    assert!(String::from_utf8(out).unwrap().contains("unknown library operation"));
}

// @verifies SWR-MG-05
#[test]
fn the_migration_rules_cross_the_c_abi_and_a_newer_bundle_is_refused_whole() {
    let (code, out) = run(npps_migration_json, br#"{"op":"readHeader","header":{"kind":"migrate","formatVersion":99}}"#);
    assert_eq!(code, status::OK);
    let v: Value = serde_json::from_slice(&out).unwrap();
    assert_eq!(v["ok"], false);
    assert_eq!(v["reason"], "newer_version");

    let (code, out) = run(npps_migration_json, br#"{"op":"nope"}"#);
    assert_eq!(code, status::REFUSED);
    assert!(String::from_utf8(out).unwrap().contains("unknown migration operation"));
}

// @verifies SWR-MG-32#a
#[test]
fn a_key_crosses_the_c_abi_beside_the_request_and_comes_back_beside_the_answer() {
    let key = [0x42u8; 32];
    let mut secrets = 32u32.to_be_bytes().to_vec();
    secrets.extend_from_slice(&key);
    let call = |request: &str, secrets: &[u8]| {
        let (mut out, mut len, mut beside, mut beside_len) = (ptr::null_mut(), 0usize, ptr::null_mut(), 0usize);
        let code = unsafe { npps_migration_secret_json(request.as_ptr(), request.len(), secrets.as_ptr(), secrets.len(), &mut out, &mut len, &mut beside, &mut beside_len) };
        let answer = unsafe { std::slice::from_raw_parts(out, len).to_vec() };
        let secret = if beside.is_null() { vec![] } else { unsafe { std::slice::from_raw_parts(beside, beside_len).to_vec() } };
        unsafe { npps_free(out, len) };
        unsafe { npps_free(beside, beside_len) };
        (code, String::from_utf8(answer).unwrap(), secret)
    };
    let seal = r#"{"op":"sealValue","key":{"$secret":0},"nonce":"a0a1a2a3a4a5a6a7a8a9aaab","name":"np.n","value":"v"}"#;
    let (code, answer, beside) = call(seal, &secrets);
    assert_eq!(code, status::OK);
    assert!(beside.is_empty());
    // The key as hex text is refused by name, through the plain entry point of the C ABI, in every build (`SWR-MG-32` (h)).
    let (code, by_hex) = run(npps_migration_json, format!(r#"{{"op":"sealValue","key":"{}","nonce":"a0a1a2a3a4a5a6a7a8a9aaab","name":"np.n","value":"v"}}"#, hex(&key)).as_bytes());
    assert_eq!(code, status::REFUSED);
    assert!(String::from_utf8(by_hex).unwrap().starts_with("hex_key_refused"));
    let (_, again, _) = call(seal, &secrets);
    assert_eq!(answer, again, "the same key seals the same bytes");

    // A derived key: named in the answer, its bytes beside it, and not in the answer's text.
    let derive = format!(r#"{{"op":"deriveUhdrKey","seed":{{"$secret":0}},"salt":"{}"}}"#, "09".repeat(32));
    let (code, answer, beside) = call(&derive, &secrets);
    assert_eq!(code, status::OK);
    assert_eq!(answer, r#"{"key":{"$secret":0},"ok":true}"#);
    assert_eq!(&beside[..4], &64u32.to_be_bytes());
    assert_eq!(beside.len(), 4 + 64);
    assert!(!answer.contains(&hex(&beside[4..12])));

    // Refused: a secret that was not given, a buffer that is not framed, and null out cells.
    let (code, message, beside) = call(seal, &[]);
    assert_eq!(code, status::REFUSED);
    assert!(message.contains("was not given") && beside.is_empty());
    assert_eq!(call(seal, &[0, 0, 0, 9, 1]).0, status::REFUSED);
    let (mut out, mut len) = (ptr::null_mut(), 0usize);
    let code = unsafe { npps_migration_secret_json(seal.as_ptr(), seal.len(), ptr::null(), 0, &mut out, &mut len, ptr::null_mut(), ptr::null_mut()) };
    assert_eq!(code, status::BAD_ARGUMENT);
    let code = unsafe { npps_migration_secret_json(seal.as_ptr(), seal.len(), ptr::null(), 5, &mut out, &mut len, ptr::null_mut(), &mut len) };
    assert_eq!(code, status::BAD_ARGUMENT);
}

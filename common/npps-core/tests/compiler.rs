//! The core's compiler against the web compiler. `hub-descriptor-golden.json` holds the bytes
//! the web compiler writes for 22 definitions; `hub-descriptor-cases.json` holds those
//! definitions, the zone namespace they compile against, and the message the web compiler
//! gives for each refusal (`bun scripts/gen-hub-descriptor-golden.ts`). Every byte and every
//! message must match.

use neurone_npps_core::compiler::{compile_protocol, CompileOptions};
use serde_json::Value;
use std::collections::HashMap;
use std::fs;
use std::path::PathBuf;

fn golden_data(name: &str) -> Value {
    // common/testdata: the golden is read by the simulator test too, so it is not under app/ (CLAUDE.md section 20).
    let p = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../testdata").join(name);
    serde_json::from_str(&std::fs::read_to_string(&p).unwrap_or_else(|e| panic!("{}: {e}", p.display()))).unwrap()
}

fn data(name: &str) -> Value {
    let p = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../app/NeurOneShared/TestData").join(name);
    serde_json::from_str(&fs::read_to_string(p).expect(name)).expect(name)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

struct Ctx {
    zones: HashMap<String, Vec<u32>>,
    clinician: Vec<u32>,
    now: u32,
    uuid: [u8; 16],
}

fn ctx(cases: &Value) -> Ctx {
    let zones = cases["zones"]
        .as_object()
        .unwrap()
        .iter()
        .map(|(k, v)| (k.clone(), v.as_array().unwrap().iter().map(|n| n.as_u64().unwrap() as u32).collect()))
        .collect();
    let clinician = cases["clinicianSockets"].as_array().unwrap().iter().map(|n| n.as_u64().unwrap() as u32).collect();
    Ctx {
        zones,
        clinician,
        now: cases["compiledAt"].as_u64().unwrap() as u32,
        uuid: [cases["sessionUuidByte"].as_u64().unwrap() as u8; 16],
    }
}

fn opts<'a>(c: &'a Ctx, with_clinician: bool) -> CompileOptions<'a> {
    CompileOptions {
        device_serial: None,
        zones: Some(&c.zones),
        clinician_sockets: if with_clinician { Some(&c.clinician) } else { None },
        wavelength_rules: None,
        autonomous: false,
        now_unix: c.now,
        session_uuid: c.uuid,
        hardware_version: 1,
        acknowledged_cautions: &[],
        upload_challenge: None,
        pulse_shapes: None,
    }
}

// @verifies REQ-FWHUB-08
// @verifies REQ-NPPS-12
#[test]
fn every_definition_compiles_to_the_web_compilers_bytes() {
    let cases = data("hub-descriptor-cases.json");
    let c = ctx(&cases);
    let mut failures = Vec::new();
    assert!(cases["cases"].as_object().unwrap().len() >= 22, "the golden definitions are present");
    for (name, case) in cases["cases"].as_object().unwrap() {
        match compile_protocol(&case["def"], &opts(&c, true)) {
            Ok(out) => {
                let got = hex(&out.blob);
                if got != case["hex"].as_str().unwrap() {
                    failures.push(format!("{name}: bytes differ\n  core: {got}\n  web:  {}", case["hex"]));
                }
            }
            Err(e) => failures.push(format!("{name}: refused: {e}")),
        }
    }
    assert!(failures.is_empty(), "{} divergence(s):\n{}", failures.len(), failures.join("\n"));
}

// @verifies REQ-FWHUB-97#f
#[test]
fn the_upload_challenge_is_written_whole_into_the_signed_header_and_a_challenge_of_another_length_is_refused() {
    let req = |challenge: Option<&str>| {
        let mut r = serde_json::json!({
            "def": { "timingMode": { "type": "duration", "seconds": 600 },
                     "modalities": [{ "type": "eeg_neurofeedback", "enabled": true, "interval": { "intervalOnSeconds": 0 },
                                     "params": { "channels": "all", "band": "alpha", "closedLoopEnabled": false } }] },
            "nowUnix": 1, "sessionUuidHex": "00112233445566778899aabbccddeeff",
        });
        if let Some(c) = challenge {
            r["uploadChallengeHex"] = serde_json::Value::String(c.into());
        }
        neurone_npps_core::api::compile_json(&r.to_string())
    };
    let challenge = "c3c4c5c6c7c8c9cacbcccdcecfd0d1d2";
    let blob = req(Some(challenge)).expect("compiles");
    // The header's last 16 bytes (107..123), before the commands and inside the region the signature covers.
    assert_eq!(hex(&blob[107..123]), challenge, "the challenge read from the hub is in the header, whole");
    assert_eq!(u16::from_le_bytes([blob[4], blob[5]]), 4, "the descriptor is version 4");
    assert!(blob.len() > 123 + 64, "the commands and the signature slot follow it");
    // Without one, zeros: a descriptor no hub accepts (the hub holds no all-zero challenge, REQ-FWHUB-97 (a)).
    assert_eq!(&req(None).expect("compiles")[107..123], &[0u8; 16]);
    // A challenge of another length is refused, never cut or padded to fit.
    for bad in ["c3c4c5c6c7c8c9cacbcccdcecfd0d1", "c3c4c5c6c7c8c9cacbcccdcecfd0d1d2d3", ""] {
        let e = req(Some(bad)).expect_err("a challenge that is not 16 bytes is refused");
        assert!(e.contains("16 bytes") || e.contains("hex"), "{e}");
    }
}

// @verifies REQ-NPPS-12
#[test]
fn the_golden_file_the_other_runtimes_read_agrees_with_the_cases_file() {
    let golden = golden_data("hub-descriptor-golden.json");
    let cases = data("hub-descriptor-cases.json");
    for (name, case) in cases["cases"].as_object().unwrap() {
        assert_eq!(golden[name], case["hex"], "{name}");
    }
}

// @verifies REQ-NPPS-04
#[test]
fn every_refusal_reads_as_the_web_compilers_does() {
    let cases = data("hub-descriptor-cases.json");
    let c = ctx(&cases);
    let mut failures = Vec::new();
    let refused = cases["errors"].as_object().unwrap().values().filter(|c| !c["message"].is_null()).count();
    assert!(refused >= 15, "the refusal corpus is present");
    for (name, case) in cases["errors"].as_object().unwrap() {
        let with = !case["noClinicianSockets"].as_bool().unwrap();
        let got = compile_protocol(&case["def"], &opts(&c, with)).err();
        let want = case["message"].as_str();
        if got.as_deref() != want {
            failures.push(format!("{name}:\n  core: {got:?}\n  web:  {want:?}"));
        }
    }
    assert!(failures.is_empty(), "{} divergence(s):\n{}", failures.len(), failures.join("\n"));
}

// @verifies REQ-FWHUB-08
#[test]
fn autonomous_sets_only_the_autonomous_flag() {
    let cases = data("hub-descriptor-cases.json");
    let c = ctx(&cases);
    let case = &cases["cases"]["bes"];
    let plain = compile_protocol(&case["def"], &opts(&c, true)).unwrap().blob;
    let mut o = opts(&c, true);
    o.autonomous = true;
    let auto = compile_protocol(&case["def"], &o).unwrap().blob;
    assert_eq!(plain[6], 0);
    assert_eq!(auto[6], 0b10);
    // Nothing else differs.
    assert_eq!(&plain[..6], &auto[..6]);
    assert_eq!(&plain[7..], &auto[7..]);
}

// @verifies SWR-HV-08
#[test]
fn the_descriptor_states_the_hardware_version_it_was_compiled_for() {
    let cases = data("hub-descriptor-cases.json");
    let c = ctx(&cases);
    let case = &cases["cases"].as_object().unwrap().values().next().unwrap()["def"];
    // The default is 1 (SWR-HV-07); the stamp is the first header byte after the session length, and its three
    // reserved bytes stay zero.
    let b = compile_protocol(case, &opts(&c, true)).unwrap().blob;
    assert_eq!(&b[64..68], &[1, 0, 0, 0]);
    // The stamp names the hardware profile the descriptor was built from, so a version with no profile is not stamped
    // onto figures of another layout: it is refused. Every version that has a profile compiles and is stamped as given.
    for v in 2u8..=15 {
        let mut o = opts(&c, true);
        o.hardware_version = v;
        match neurone_npps_core::constants::hardware_profile::for_version(v) {
            Some(_) => assert_eq!(&compile_protocol(case, &o).unwrap().blob[64..68], &[v, 0, 0, 0]),
            None => {
                let e = compile_protocol(case, &o).err().unwrap_or_else(|| panic!("version {v} has no profile and compiled"));
                assert!(e.contains(&format!("no hardware profile for hardware version {v}")), "{v}: {e}");
            }
        }
    }
}

// @verifies SWR-HV-08
#[test]
fn a_hardware_version_a_helmet_cannot_have_is_refused_not_clamped() {
    let cases = data("hub-descriptor-cases.json");
    let c = ctx(&cases);
    let case = &cases["cases"].as_object().unwrap().values().next().unwrap()["def"];
    for bad in [0u8, 16, 255] {
        let mut o = opts(&c, true);
        o.hardware_version = bad;
        let e = compile_protocol(case, &o).err().unwrap_or_else(|| panic!("{bad} compiled"));
        assert!(e.contains("hardware version"), "{bad}: {e}");
    }
}

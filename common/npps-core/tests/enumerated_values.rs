//! The compiler writes each enumerated value as the hub reads it (NP-NPPS-REF-001 REQ-NPPS-47, NP-CONV-001 §6.1).
//!
//! The HRV protocol byte is handed by the hub to the HRV library unchanged, so it must be the library's
//! np_hrv_protocol_t. Until 2026-12-09 the compiler wrote combined_pbm 1, tavns_sync 2 and eeg_biofeedback 3, which the
//! library runs as taVNS sync, EEG dual and PBM, and an unknown value as standalone (OI-CONV-10). These tests read the
//! library's own enum out of its header, so they fail if either side is renumbered alone.

use neurone_npps_core::api::compile_json;
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";
const HEADER: usize = 68 + 39 + 16; // through the hardware version, the 39-byte rules stamp, then the 16-byte upload challenge (v4)
const CMD_HDR: usize = 14;
/// np_mod_vns_hrv_params_t.hrv_proto: after side (1), freq_mhz (4), amplitude_ua (4), pulse_width_us (2), ppg and eeg_ref.
const HRV_PROTO_AT: usize = 13;

fn compile(params: Value) -> Result<Vec<u8>, String> {
    let req = json!({
        "def": { "timingMode": { "type": "duration", "seconds": 600 },
                 "modalities": [{ "type": "vns_hrv", "params": params, "interval": { "intervalOnSeconds": 0 } }] },
        "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": UUID,
    });
    compile_json(&req.to_string())
}

/// The parameter block of the first command: after the header, the command header and the target block.
fn params(blob: &[u8]) -> Vec<u8> {
    let len = u16::from_le_bytes([blob[HEADER + 10], blob[HEADER + 11]]) as usize;
    let target = blob[HEADER + 13] as usize;
    blob[HEADER + CMD_HDR + target..HEADER + CMD_HDR + target + len].to_vec()
}

fn vns(protocol: Option<&str>) -> Value {
    let mut p = json!({ "frequencyHz": 25, "intensityMilliamps": 1.5 });
    if let Some(name) = protocol {
        p["hrvProtocol"] = json!(name);
    }
    p
}

/// The value of `name` in the HRV library's `typedef enum { ... } np_hrv_protocol_t;`.
fn library_protocol(name: &str) -> u8 {
    let path = format!("{}/../../firmware/hrv_biofeedback/include/np_hrv_types.h", env!("CARGO_MANIFEST_DIR"));
    let text = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{path}: {e}"));
    let body = text.split("np_hrv_protocol_t;").next().and_then(|s| s.rsplit("typedef enum {").next()).expect("np_hrv_protocol_t");
    for line in body.lines() {
        let line = line.split("/*").next().unwrap().trim().trim_end_matches(',');
        if let Some((n, v)) = line.split_once('=') {
            if n.trim() == name {
                return v.trim().parse().unwrap_or_else(|_| panic!("{name} = {v}"));
            }
        }
    }
    panic!("{name} is not in np_hrv_protocol_t ({path})");
}

// @verifies REQ-NPPS-47#a
#[test]
fn each_hrv_protocol_is_written_as_the_library_numbers_it() {
    for (authored, library) in [
        ("standalone", "NP_HRV_PROTO_STANDALONE"),
        ("tavns_sync", "NP_HRV_PROTO_TAVNS_SYNC"),
        ("eeg_biofeedback", "NP_HRV_PROTO_EEG_DUAL"),
        ("combined_pbm", "NP_HRV_PROTO_PBM"),
    ] {
        let blob = compile(vns(Some(authored))).unwrap_or_else(|e| panic!("{authored} must compile: {e}"));
        assert_eq!(params(&blob)[HRV_PROTO_AT], library_protocol(library), "{authored} must reach the library as {library}");
    }
    // Absent is the field's default, standalone (common/npps/fields.json).
    let blob = compile(vns(None)).expect("a block with no hrv_protocol compiles");
    assert_eq!(params(&blob)[HRV_PROTO_AT], library_protocol("NP_HRV_PROTO_STANDALONE"), "absent is standalone");
}

// @verifies REQ-NPPS-47#b
#[test]
fn an_unknown_hrv_protocol_is_refused_not_sent_as_standalone() {
    for name in ["pbm_combined", "rsa_sync", ""] {
        let e = compile(vns(Some(name))).expect_err("an unknown HRV protocol must be refused");
        assert!(e.contains(&format!("hrv_protocol '{name}'")) && e.contains("not given a protocol"), "{e:?}");
    }
}

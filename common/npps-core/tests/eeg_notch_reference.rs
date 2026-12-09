//! The EEG mains notch is the helmet's to measure, and the reference is the author's (NP-NPPS-REF-001 REQ-NPPS-48;
//! the principal, 2026-12-09, OI-NPPS-EEG-01).
//!
//! Until 2026-12-09 the compiler wrote a 60 Hz notch for every EEG and qEEG block, wrong where the mains are 50 Hz, and
//! the 8-channel reference was always linked ear because no field set it. These tests read the hub's own constants out of
//! np_hub_config.h, so they fail if either side is renumbered alone.

use neurone_npps_core::api::compile_json;
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";
const HEADER: usize = 68 + 39 + 16; // through the hardware version, the 39-byte rules stamp, then the 16-byte upload challenge (v4)
const CMD_HDR: usize = 14;
/// np_mod_eeg_params_t: channel_mask, gain, notch, ref_mode, adaptive_out.
const EEG_NOTCH_AT: usize = 2;
const EEG_REF_AT: usize = 3;
/// np_mod_qeeg_21ch_params_t: channel_mask (4), gain, notch, ref_mode, sloreta_enabled.
const QEEG_NOTCH_AT: usize = 5;
const QEEG_REF_AT: usize = 6;

fn compile(kind: &str, params: Value) -> Result<Vec<u8>, String> {
    let req = json!({
        "def": { "timingMode": { "type": "duration", "seconds": 600 },
                 "modalities": [{ "type": kind, "params": params, "interval": { "intervalOnSeconds": 0 } }] },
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

fn eeg(reference: Option<&str>) -> Value {
    let mut p = json!({ "band": "alpha", "channels": "all", "closedLoopEnabled": true });
    if let Some(r) = reference {
        p["reference"] = json!(r);
    }
    p
}

fn qeeg(reference: Option<&str>) -> Value {
    let mut p = json!({ "montage": "standard_1020", "sloretaEnabled": true });
    if let Some(r) = reference {
        p["reference"] = json!(r);
    }
    p
}

/// The value of `#define <name> <n>U` in the hub's np_hub_config.h.
fn hub(name: &str) -> u8 {
    let path = format!("{}/../../firmware/hub_control/include/np_hub_config.h", env!("CARGO_MANIFEST_DIR"));
    let text = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{path}: {e}"));
    for line in text.lines() {
        let mut words = line.split_whitespace();
        if words.next() == Some("#define") && words.next() == Some(name) {
            let v = words.next().unwrap_or_else(|| panic!("{name} has no value"));
            return v.trim_end_matches('U').parse().unwrap_or_else(|_| panic!("{name} = {v}"));
        }
    }
    panic!("{name} is not defined in {path}");
}

// @verifies REQ-NPPS-48#a
#[test]
fn every_eeg_and_qeeg_block_asks_the_helmet_for_the_mains_notch() {
    for r in [None, Some("linked_ear"), Some("csd")] {
        let blob = compile("eeg_neurofeedback", eeg(r)).unwrap_or_else(|e| panic!("{r:?} must compile: {e}"));
        assert_eq!(params(&blob)[EEG_NOTCH_AT], hub("NP_EEG_NOTCH_MAINS"), "8-channel block, reference {r:?}");
    }
    for r in [None, Some("linked_ear"), Some("cz"), Some("average")] {
        let blob = compile("qeeg_21ch", qeeg(r)).unwrap_or_else(|e| panic!("{r:?} must compile: {e}"));
        assert_eq!(params(&blob)[QEEG_NOTCH_AT], hub("NP_EEG_NOTCH_MAINS"), "21-channel block, reference {r:?}");
    }
}

// @verifies REQ-NPPS-48#b
#[test]
fn each_reference_is_written_as_the_hub_numbers_it() {
    for (authored, constant) in [(None, "NP_EEG_REF_LINKED_EAR"), (Some("linked_ear"), "NP_EEG_REF_LINKED_EAR"), (Some("csd"), "NP_EEG_REF_CSD")] {
        let blob = compile("eeg_neurofeedback", eeg(authored)).expect("compiles");
        assert_eq!(params(&blob)[EEG_REF_AT], hub(constant), "8-channel {authored:?} must reach the hub as {constant}");
    }
    for (authored, constant) in [
        (None, "NP_QEEG_REF_LINKED_EAR"),
        (Some("linked_ear"), "NP_QEEG_REF_LINKED_EAR"),
        (Some("cz"), "NP_QEEG_REF_CZ"),
        (Some("average"), "NP_QEEG_REF_AVERAGE"),
    ] {
        let blob = compile("qeeg_21ch", qeeg(authored)).expect("compiles");
        assert_eq!(params(&blob)[QEEG_REF_AT], hub(constant), "21-channel {authored:?} must reach the hub as {constant}");
    }
}

// @verifies REQ-NPPS-48#c
#[test]
fn an_unknown_reference_is_refused_not_sent_as_linked_ear() {
    // cz and average are the cap's, not the headset's; csd is the headset's, not the cap's.
    for name in ["cz", "average", "laplacian", ""] {
        let e = compile("eeg_neurofeedback", eeg(Some(name))).expect_err("an unknown 8-channel reference must be refused");
        assert!(e.contains(&format!("reference '{name}'")) && e.contains("not given a reference"), "{e:?}");
    }
    for name in ["csd", "laplacian", ""] {
        let e = compile("qeeg_21ch", qeeg(Some(name))).expect_err("an unknown 21-channel reference must be refused");
        assert!(e.contains(&format!("reference '{name}'")) && e.contains("not given a reference"), "{e:?}");
    }
}

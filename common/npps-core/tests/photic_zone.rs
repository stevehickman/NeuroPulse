//! The validator gives the photoparoxysmal zone as the helmet enforces it (`REQ-NPPS-14` (g); `OI-NPPS-PHOTIC-01`, the
//! principal, 2026-11-30). The hub refuses a protocol that drives the goggles photically at a whole-hertz frequency from
//! 1 to 65 Hz (`REQ-FWHUB-65`, `-66`; the edges are `OI-FWHUB-37`, `OI-FWHUB-38` and `OI-FWHUB-40`) until its Oz detector is built and
//! validated, so the validator calls that a hardware error. It used to call it a warning, which an app let an author
//! save and offer as runnable. The edges are read from the shared constants, not restated.

use neurone_npps_core::api::validate_json;
use neurone_npps_core::constants::hardware_limits;
use serde_json::{json, Value};

/// The zone's edges, from the constants the hub's own copy is generated from (`common/npps/constants.json`).
const LO: f64 = hardware_limits::VISUAL_HIGH_RISK_MIN_HZ;
const HI: f64 = hardware_limits::VISUAL_HIGH_RISK_MAX_HZ;

fn num(x: f64) -> String {
    neurone_npps_core::js::num_string(x)
}

fn issues(params: Value, limits: Value) -> Vec<Value> {
    let def = json!({
        "name": "P",
        "timingMode": { "type": "duration", "seconds": 600 },
        "modalities": [{ "type": "visual_stimulation", "enabled": true, "params": params,
                         "interval": { "intervalOnSeconds": 0, "intervalOffSeconds": 0 } }],
    });
    let req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": limits });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).unwrap()).unwrap();
    out["issues"].as_array().unwrap().clone()
}

fn visual(mode: &str, hz: f64) -> Value {
    json!({ "frequencyHz": hz, "mode": mode, "emdrCadenceHz": 1, "enableIrlt": false })
}

/// The zone issues: either message key, whatever its severity.
fn zone(i: &[Value]) -> Vec<Value> {
    i.iter()
        .filter(|x| {
            let k = x["message"]["key"].as_str().unwrap_or("");
            k == "VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3" || k == "VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_2"
        })
        .cloned()
        .collect()
}

// @verifies REQ-NPPS-14#g
#[test]
fn photic_driving_inside_the_zone_is_a_hardware_error_naming_the_zone() {
    for mode in ["binocular", "irlt"] {
        let z = zone(&issues(visual(mode, 40.0), json!({})));
        assert_eq!(z.len(), 1, "{mode}: one zone issue");
        assert_eq!(z[0]["severity"], "error", "{mode}: an error, not a warning");
        assert_eq!(z[0]["limitSource"], "hardware");
        assert_eq!(z[0]["message"]["key"], "VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3");
        assert_eq!(z[0]["message"]["args"], json!(["40", num(LO), num(HI)]), "the authored frequency, then the zone's edges");
    }
}

// @verifies REQ-NPPS-14#g
#[test]
fn the_zone_is_whole_hertz_inclusive_rounded_as_the_compiler_encodes_it() {
    // Inside: both edges, and values the compiler rounds onto them (js_round: half up).
    for hz in [LO, LO - 0.5, 20.0, HI, HI + 0.4] {
        assert_eq!(zone(&issues(visual("binocular", hz), json!({}))).len(), 1, "{hz} Hz is refused by the hub");
    }
    // Outside: below the lower edge, above the upper, and values that round off the edges.
    for hz in [0.0, LO - 0.6, HI + 0.5, HI + 1.0, 100.0] {
        assert!(zone(&issues(visual("binocular", hz), json!({}))).is_empty(), "{hz} Hz is not in the zone");
    }
}

// @verifies REQ-NPPS-14#g
#[test]
fn emdr_and_retinal_pbm_are_not_checked_against_the_zone_as_the_hub_does_not_drive_them_at_that_frequency() {
    for mode in ["emdr", "retinal_pbm"] {
        assert!(zone(&issues(visual(mode, 40.0), json!({}))).is_empty(), "{mode} at 40 Hz: no zone issue");
    }
}

// @verifies REQ-NPPS-14#g
#[test]
fn the_clinician_flag_adds_no_second_issue_while_the_hardware_refuses_the_zone() {
    let limits = json!({ "visualStimulation": { "blockHighRiskRange": true } });
    let z = zone(&issues(visual("binocular", 40.0), limits));
    assert_eq!(z.len(), 1, "the hardware error alone");
    assert_eq!(z[0]["limitSource"], "hardware");
}

/// The IRLT issues: the one message key.
fn irlt(i: &[Value]) -> Vec<Value> {
    i.iter().filter(|x| x["message"]["key"] == "VALIDATE_MSG_VISUAL_STIMULATION_IRLT").cloned().collect()
}

// The compiler refuses Invisible Retinal Light Therapy until RISK-03 Q-13 clears it, so the validator says so first, as a hardware
// error: the protocol menu then shows the protocol red rather than green until the upload fails (NP-SW-001 SWR-TC-05 (a)).
// @verifies REQ-NPPS-35#c
#[test]
fn irlt_is_a_hardware_error_and_no_other_mode_is() {
    for params in [visual("irlt", 0.0), json!({ "frequencyHz": 0, "mode": "binocular", "emdrCadenceHz": 1, "enableIrlt": true })] {
        let found = irlt(&issues(params.clone(), json!({})));
        assert_eq!(found.len(), 1, "{params}");
        assert_eq!(found[0]["severity"], "error");
        assert_eq!(found[0]["limitSource"], "hardware");
    }
    for mode in ["binocular", "emdr", "retinal_pbm"] {
        assert!(irlt(&issues(visual(mode, 0.0), json!({}))).is_empty(), "{mode} without the flag is not IRLT");
    }
}

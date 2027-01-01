//! The validator gives the photoparoxysmal zone as the helmet enforces it (`REQ-NPPS-14` (g); `OI-NPPS-PHOTIC-01`, the
//! principal, 2026-11-30). The hub refuses a protocol that drives the goggles photically at a whole-hertz frequency from
//! 1 to 65 Hz (`REQ-FWHUB-65`, `-66`; the edges are `OI-FWHUB-37`, `OI-FWHUB-38` and `OI-FWHUB-40`) until its Oz detector is built and
//! validated, so the validator calls that a hardware error. It used to call it a warning, which an app let an author
//! save and offer as runnable. EMDR's alternation is refused the same way, counted across the field (`REQ-NPPS-14` (h);
//! `REQ-FWHUB-65` (b), `OI-FWHUB-41`, the principal, 2026-12-07). The edges are read from the shared constants, not restated.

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
fn emdr_and_retinal_pbm_are_not_checked_against_the_zone_at_their_frequency_as_the_hub_does_not_drive_them_at_it() {
    for mode in ["emdr", "retinal_pbm"] {
        assert!(zone(&issues(visual(mode, 40.0), json!({}))).is_empty(), "{mode} at 40 Hz: no photic zone issue");
    }
}

/// The EMDR zone issues: the one message key.
fn emdr_zone(i: &[Value]) -> Vec<Value> {
    i.iter().filter(|x| x["message"]["key"] == "VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE").cloned().collect()
}

fn emdr(cadence: f64) -> Value {
    json!({ "frequencyHz": 0, "mode": "emdr", "emdrCadenceHz": cadence, "enableIrlt": false })
}

// The helmet counts EMDR's left-right alternation across the field, two flashes a cycle (NP-FW-HUB-001 REQ-FWHUB-65 (b);
// the principal, 2026-12-07, OI-FWHUB-41), so the validator gives the same rule as a hardware error.
// @verifies REQ-NPPS-14#h
#[test]
fn emdr_alternation_in_the_zone_across_the_field_is_a_hardware_error() {
    // 1 Hz is the shipped PTSD protocol's cadence: two flashes a second across the field.
    let z = emdr_zone(&issues(emdr(1.0), json!({})));
    assert_eq!(z.len(), 1, "one EMDR zone issue");
    assert_eq!(z[0]["severity"], "error");
    assert_eq!(z[0]["limitSource"], "hardware");
    assert_eq!(z[0]["parameterKey"], "emdrCadenceHz");
    assert_eq!(z[0]["message"]["args"], json!(["1", "2", num(LO), num(HI), num(LO / 2.0)]),
        "the authored cadence, the flash rate across the field, the zone's edges, then the cadence to stay under");
    assert_eq!(z[0]["limitValueDescription"]["key"], "VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE_ARG1");
    assert!(zone(&issues(emdr(1.0), json!({}))).is_empty(), "and not the photic issue: it is the alternation that is refused");
}

// @verifies REQ-NPPS-14#h
#[test]
fn the_emdr_zone_starts_at_half_the_lower_edge_rounded_as_the_compiler_encodes_the_cadence() {
    // Inside: 0.5 Hz (one flash a second across the field), values the compiler rounds onto it, and the byte's maximum.
    for c in [LO / 2.0, LO / 2.0 - 0.05, 1.0, 12.5, 25.5] {
        assert_eq!(emdr_zone(&issues(emdr(c), json!({}))).len(), 1, "a cadence of {c} Hz is refused by the hub");
    }
    // Outside: no alternation, the smallest step, and values below the edge.
    for c in [0.0, 0.1, 0.4, LO / 2.0 - 0.06] {
        assert!(emdr_zone(&issues(emdr(c), json!({}))).is_empty(), "a cadence of {c} Hz is not in the zone");
    }
}

// @verifies REQ-NPPS-14#h
#[test]
fn only_emdr_alternates_so_a_cadence_on_another_mode_is_not_checked() {
    for mode in ["binocular", "retinal_pbm"] {
        let p = json!({ "frequencyHz": 0, "mode": mode, "emdrCadenceHz": 1, "enableIrlt": false });
        assert!(emdr_zone(&issues(p, json!({}))).is_empty(), "{mode} with a stray 1 Hz cadence: no EMDR zone issue");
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

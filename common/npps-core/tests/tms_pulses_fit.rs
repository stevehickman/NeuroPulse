//! An rTMS block's pulses fit the time it runs, or the protocol is refused (NP-NPPS-REF-001 `REQ-NPPS-70`): the validator
//! reports it, and the compiler refuses it too, because it is the last place before the descriptor is signed.
//!
//! At f Hz one pulse takes one period, so N pulses take N/f seconds, and no grouping into trains shortens that. Nothing
//! compared them: `clinical-15-tms-stroke-motor` states 1,200 pulses at 1 Hz, 1,200 s of pulses, in a 900 s session.

use neurone_npps_core::api::{compile_json, parse_json, validate_json};
use serde_json::{json, Value};
use std::path::PathBuf;

const KEY: &str = "VALIDATE_MSG_TMS_PULSES_TIME";

fn tms(protocol: &str, hz: f64, pulses: f64) -> Value {
    json!({ "tmsProtocol": protocol, "frequencyHz": hz, "intensityPercentMT": 100, "target": "M1_R", "pulseCount": pulses })
}

fn block(params: Value, interval: Value) -> Value {
    json!({ "type": "tms", "enabled": true, "params": params, "interval": interval })
}

fn continuous() -> Value {
    json!({ "intervalOnSeconds": 0, "intervalOffSeconds": 0 })
}

fn duration(seconds: f64, modalities: Vec<Value>) -> Value {
    json!({ "name": "P", "timingMode": { "type": "duration", "seconds": seconds }, "modalities": modalities })
}

fn issues(def: &Value) -> Vec<Value> {
    let req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": {} });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap();
    out["issues"].as_array().unwrap().clone()
}

/// The compiler's answer for a protocol: `Ok` when it signs one, or its refusal.
fn compiled(def: &Value) -> Result<(), String> {
    let req = json!({ "def": def, "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": "00112233445566778899aabbccddeeff" });
    compile_json(&req.to_string()).map(|_| ())
}

/// The pulses-against-time refusals among a protocol's issues.
fn refusals(def: &Value) -> Vec<Value> {
    issues(def).into_iter().filter(|i| i["message"]["key"] == KEY).collect()
}

// @verifies REQ-NPPS-70
#[test]
fn clinical_15_shape_is_refused_naming_the_pulses_the_time_and_what_fits() {
    let r = refusals(&duration(900.0, vec![block(tms("rTMS", 1.0, 1200.0), continuous())]));
    assert_eq!(r.len(), 1, "{r:?}");
    let i = &r[0];
    assert_eq!(i["severity"], "error");
    assert_eq!(i["modality"], "tms");
    assert_eq!(i["parameterKey"], "pulseCount");
    assert_eq!(i["limitSource"], "hardware");
    assert_eq!(i["actualValueDescription"], "1200");
    assert_eq!(i["limitValueDescription"], "900", "the most pulses that fit: 1 Hz for 900 s");
    assert_eq!(i["message"]["args"], json!(["1200", "1", "20m", "15m", "900"]));
}

// @verifies REQ-NPPS-70
#[test]
fn exactly_at_the_bound_fits_and_one_pulse_more_does_not() {
    assert!(refusals(&duration(1200.0, vec![block(tms("rTMS", 1.0, 1200.0), continuous())])).is_empty());
    assert_eq!(refusals(&duration(1200.0, vec![block(tms("rTMS", 1.0, 1201.0), continuous())])).len(), 1);
    // 10 Hz: 6,000 pulses in 600 s fit; 6,001 do not.
    assert!(refusals(&duration(600.0, vec![block(tms("rTMS", 10.0, 6000.0), continuous())])).is_empty());
    assert_eq!(refusals(&duration(600.0, vec![block(tms("rTMS", 10.0, 6001.0), continuous())])).len(), 1);
}

// @verifies REQ-NPPS-70
#[test]
fn a_block_runs_from_its_start_to_the_session_end() {
    // 1,200 pulses at 1 Hz fit 20 minutes, but not 15 of them: the block starts five minutes in.
    let late = json!({ "intervalOnSeconds": 0, "intervalOffSeconds": 0, "startOffsetSeconds": 300 });
    let r = refusals(&duration(1200.0, vec![block(tms("rTMS", 1.0, 1200.0), late)]));
    assert_eq!(r.len(), 1, "{r:?}");
    assert_eq!(r[0]["limitValueDescription"], "900");
}

// @verifies REQ-NPPS-70
#[test]
fn an_interval_block_runs_for_its_on_periods_cut_at_the_session_end() {
    // 10 s on, 20 s off for 10 minutes is 20 on-periods, 200 s: 2,000 pulses at 10 Hz fit, 2,001 do not.
    let cycle = json!({ "intervalOnSeconds": 10, "intervalOffSeconds": 20 });
    assert!(refusals(&duration(600.0, vec![block(tms("rTMS", 10.0, 2000.0), cycle.clone())])).is_empty());
    let r = refusals(&duration(600.0, vec![block(tms("rTMS", 10.0, 2001.0), cycle)]));
    assert_eq!(r.len(), 1, "{r:?}");
    assert_eq!(r[0]["limitValueDescription"], "2000");
    // The last on-period is cut at the session's end: 25 s on, 10 s off in 100 s is on at 0, 35 and 70, the last for 25 s
    // of its 25, so 75 s; in 90 s it is cut to 20 s, so 70 s.
    let cut = json!({ "intervalOnSeconds": 25, "intervalOffSeconds": 10 });
    assert!(refusals(&duration(90.0, vec![block(tms("rTMS", 1.0, 70.0), cut.clone())])).is_empty());
    assert_eq!(refusals(&duration(90.0, vec![block(tms("rTMS", 1.0, 71.0), cut)])).len(), 1);
}

// @verifies REQ-NPPS-70
#[test]
fn an_interval_count_session_runs_each_cycle_count_times() {
    let def = |pulses: f64| {
        json!({ "name": "P", "timingMode": { "type": "interval_count", "count": 3 },
                "modalities": [block(tms("rTMS", 1.0, pulses), json!({ "intervalOnSeconds": 100, "intervalOffSeconds": 50 }))] })
    };
    assert!(refusals(&def(300.0)).is_empty(), "three on-periods of 100 s hold 300 pulses at 1 Hz");
    assert_eq!(refusals(&def(301.0)).len(), 1);
}

// @verifies REQ-NPPS-70
#[test]
fn an_absent_protocol_is_rtms_and_theta_burst_is_not_checked() {
    let mut p = tms("rTMS", 1.0, 1200.0);
    p.as_object_mut().unwrap().remove("tmsProtocol");
    assert_eq!(refusals(&duration(900.0, vec![block(p, continuous())])).len(), 1, "rTMS is the field's default");
    for pattern in ["TBS", "iTBS"] {
        assert!(refusals(&duration(10.0, vec![block(tms(pattern, 50.0, 1800.0), continuous())])).is_empty(), "{pattern}");
    }
}

// @verifies REQ-NPPS-70
#[test]
fn of_the_nine_shipped_tms_protocols_only_clinical_15_is_refused() {
    let dir = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../protocols/predefined");
    let mut files: Vec<String> = std::fs::read_dir(&dir)
        .unwrap()
        .filter_map(|e| e.ok()?.file_name().into_string().ok())
        .filter(|n| n.contains("-tms-") && n.ends_with(".npps"))
        .collect();
    files.sort();
    assert_eq!(files.len(), 9, "{files:?}");
    let (mut refused, mut not_compiled) = (Vec::new(), Vec::new());
    for f in &files {
        let parsed: Value = serde_json::from_str(&parse_json(&std::fs::read_to_string(dir.join(f)).unwrap()).expect(f)).unwrap();
        let def = &parsed["entries"][0]["protocol"];
        if !refusals(def).is_empty() {
            refused.push(f.clone());
        }
        if let Err(e) = compiled(def) {
            not_compiled.push(f.clone());
            assert!(e.starts_with("Block 1 (tms): 1200 pulses at 1 Hz take 1200 s, but the block runs for 900 s: at most 900 fit."), "{f}: {e}");
        }
    }
    assert_eq!(refused, ["clinical-15-tms-stroke-motor.npps"], "OI-NPPS-TMS-01");
    assert_eq!(not_compiled, refused, "the compiler refuses the same one, and signs the other eight");
}

// @verifies REQ-NPPS-70
#[test]
fn the_compiler_refuses_clinical_15_shape_naming_the_pulses_the_time_and_what_fits() {
    let e = compiled(&duration(900.0, vec![block(tms("rTMS", 1.0, 1200.0), continuous())])).expect_err("1,200 pulses at 1 Hz do not fit 900 s");
    assert_eq!(
        e,
        "Block 1 (tms): 1200 pulses at 1 Hz take 1200 s, but the block runs for 900 s: at most 900 fit. The protocol is refused, not cut short; lengthen the session or lower the pulse count."
    );
}

// @verifies REQ-NPPS-70
#[test]
fn the_compiler_refuses_exactly_the_blocks_the_validator_refuses() {
    let late = json!({ "intervalOnSeconds": 0, "intervalOffSeconds": 0, "startOffsetSeconds": 300 });
    let cycle = json!({ "intervalOnSeconds": 10, "intervalOffSeconds": 20 });
    let cut = json!({ "intervalOnSeconds": 25, "intervalOffSeconds": 10 });
    let count = |pulses: f64| {
        json!({ "name": "P", "timingMode": { "type": "interval_count", "count": 3 },
                "modalities": [block(tms("rTMS", 1.0, pulses), json!({ "intervalOnSeconds": 100, "intervalOffSeconds": 50 }))] })
    };
    let mut absent = tms("rTMS", 1.0, 1200.0);
    absent.as_object_mut().unwrap().remove("tmsProtocol");
    // The cases above, each on both sides of its bound.
    let cases = [
        duration(1200.0, vec![block(tms("rTMS", 1.0, 1200.0), continuous())]),
        duration(1200.0, vec![block(tms("rTMS", 1.0, 1201.0), continuous())]),
        duration(600.0, vec![block(tms("rTMS", 10.0, 6000.0), continuous())]),
        duration(600.0, vec![block(tms("rTMS", 10.0, 6001.0), continuous())]),
        duration(1200.0, vec![block(tms("rTMS", 1.0, 1200.0), late)]),
        duration(600.0, vec![block(tms("rTMS", 10.0, 2000.0), cycle.clone())]),
        duration(600.0, vec![block(tms("rTMS", 10.0, 2001.0), cycle)]),
        duration(90.0, vec![block(tms("rTMS", 1.0, 70.0), cut.clone())]),
        duration(90.0, vec![block(tms("rTMS", 1.0, 71.0), cut)]),
        count(300.0),
        count(301.0),
        duration(900.0, vec![block(absent, continuous())]),
        duration(10.0, vec![block(tms("TBS", 50.0, 1800.0), continuous())]),
        duration(10.0, vec![block(tms("iTBS", 50.0, 1800.0), continuous())]),
    ];
    let mut refused = 0;
    for def in &cases {
        let by_validator = !refusals(def).is_empty();
        match compiled(def) {
            Ok(()) => assert!(!by_validator, "the validator refuses what the compiler signs: {def}"),
            Err(e) => {
                assert!(by_validator, "the compiler refuses what the validator passes: {e}\n{def}");
                assert!(e.contains(" pulses at ") && e.contains(" fit. The protocol is refused, not cut short"), "{e}");
                refused += 1;
            }
        }
    }
    assert_eq!(refused, 7, "the seven cases past their bound; theta burst is not checked");
}

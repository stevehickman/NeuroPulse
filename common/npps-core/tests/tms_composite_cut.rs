//! A `tms` block in a composite (NP-NPPS-REF-001 `REQ-NPPS-71`, `REQ-NPPS-70`). The outer length holds over a `tms` block as
//! over any other, with a warning (the principal, 2026-12-14, `OI-NPPS-COMP-02`, which reverses the refusal ruled for
//! `tms` on 2026-12-13, `OI-NPPS-TMS-02`; `tests/composite_length.rs` holds every modality). An `rTMS` block's pulses must
//! still fit the time it runs, which in a composite is the time the plan gives it: a block its layer cuts short may no
//! longer hold them, and is refused for that, by the compiler and the validator alike.
//!
//! Until 2026-12-13, `composite::plan` cut a `tms` block like any other without a word: a 20-minute block in a 15-minute
//! layer was signed as 15 minutes of it, whatever its pulses needed.

use neurone_npps_core::api::{compile_json, validate_json};
use serde_json::{json, Map, Value};

const SHORTER: &str = "VALIDATE_MSG_LAYER_SHORTER";
const LONGER: &str = "VALIDATE_MSG_LAYER_LONGER";
const TAKES: &str = "VALIDATE_MSG_LAYER_TAKES_OVER";
const BEFORE_START: &str = "VALIDATE_MSG_LAYER_TAKES_OVER_BEFORE_START";

fn tms(protocol: &str, hz: f64, pulses: f64) -> Value {
    json!({ "tmsProtocol": protocol, "frequencyHz": hz, "intensityPercentMT": 100, "target": "M1_R", "pulseCount": pulses })
}

fn audio() -> Value {
    json!({ "carrierHz": 440, "volumeDb": 60, "binauralBeatsHz": 10, "eegAdaptive": false, "boneConductionPacer": false })
}

/// From the block's start to its session's end.
fn to_the_end(start: f64) -> Value {
    json!({ "startOffsetSeconds": start, "intervalOnSeconds": 0, "intervalOffSeconds": 0 })
}

/// One window of `on` seconds from `start`.
fn window(start: f64, on: f64) -> Value {
    json!({ "startOffsetSeconds": start, "intervalOnSeconds": on, "intervalOffSeconds": 0, "repeatCount": 1 })
}

fn block(ty: &str, params: Value, interval: Value) -> Value {
    json!({ "type": ty, "enabled": true, "params": params, "interval": interval })
}

fn protocol(name: &str, seconds: f64, blocks: Vec<Value>) -> Value {
    json!({ "name": name, "timingMode": { "type": "duration", "seconds": seconds }, "modalities": blocks })
}

/// The protocols the composites below name.
fn library() -> Vec<Value> {
    vec![
        // 600 pulses at 1 Hz, from the start to the end of a 20-minute session: they need 600 s of the block's 1,200 s.
        protocol("TMS 20 min", 1200.0, vec![block("tms", tms("rTMS", 1.0, 600.0), to_the_end(0.0))]),
        // The same pulses in a 10-minute session: they fill it.
        protocol("TMS 10 min", 600.0, vec![block("tms", tms("rTMS", 1.0, 600.0), to_the_end(0.0))]),
        // A 5-minute window holding 300 pulses at 1 Hz, in a 20-minute session.
        protocol("TMS first 5 min", 1200.0, vec![block("tms", tms("rTMS", 1.0, 300.0), window(0.0, 300.0))]),
        // Theta burst: how many pulses a burst holds is in no field (OI-HLIM-18), so its pulses are not measured.
        protocol("iTBS 20 min", 1200.0, vec![block("tms", tms("iTBS", 50.0, 600.0), to_the_end(0.0))]),
        // Audio for the first 5 minutes, and a TMS block of 300 pulses at 1 Hz that starts 10 minutes in.
        protocol("Audio then TMS", 1200.0, vec![block("audio_entrainment", audio(), window(0.0, 300.0)), block("tms", tms("rTMS", 1.0, 300.0), to_the_end(600.0))]),
        // Two 300 s windows, 300 s apart, by interval_count: the protocol ends at 900 s, and 600 pulses fill both windows.
        json!({ "name": "TMS twice", "timingMode": { "type": "interval_count", "count": 2 },
                "modalities": [block("tms", tms("rTMS", 1.0, 600.0), json!({ "intervalOnSeconds": 300, "intervalOffSeconds": 300 }))] }),
        protocol("Audio 20 min", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(0.0))]),
        // 1,200 pulses at 1 Hz in 900 s (clinical-15's shape): over-full in its own protocol (REQ-NPPS-70).
        protocol("TMS over-full", 900.0, vec![block("tms", tms("rTMS", 1.0, 1200.0), to_the_end(0.0))]),
    ]
}

fn layer(name: &str, start: f64, duration: Option<f64>) -> Value {
    let mut l = json!({ "protocolName": name, "startOffsetSeconds": start, "intensityScale": 1.0 });
    if let Some(d) = duration {
        l["durationSeconds"] = json!(d);
    }
    l
}

fn composite(mode: &str, layers: Vec<Value>) -> Value {
    json!({ "name": "C", "conflictResolution": mode, "layers": layers })
}

/// The compiler's answer: `Ok` when it signs the composite, or its refusal.
fn compiled(c: &Value) -> Result<(), String> {
    let members: Map<String, Value> = library().into_iter().map(|p| (p["name"].as_str().unwrap().to_string(), p)).collect();
    let req = json!({ "composite": c, "members": members, "zones": {}, "clinicianSockets": null, "nowUnix": 1,
                      "sessionUuidHex": "00112233445566778899aabbccddeeff", "hardwareVersion": 1 });
    compile_json(&req.to_string()).map(|_| ())
}

/// The validator's issues for a composite, with the library offered.
fn issues(c: &Value) -> Vec<Value> {
    let all: Vec<Value> = library().into_iter().map(|p| json!({ "kind": "single", "protocol": p })).collect();
    let req = json!({ "entry": { "kind": "composite", "composite": c }, "limits": {}, "allProtocols": all });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap();
    out["issues"].as_array().unwrap().clone()
}

/// The message keys of the validator's length warnings.
fn warned(c: &Value) -> Vec<String> {
    issues(c)
        .iter()
        .filter_map(|i| i["message"]["key"].as_str().filter(|k| [SHORTER, LONGER, TAKES, BEFORE_START].contains(k)).map(str::to_string))
        .collect()
}

/// The validator's pulse errors: each a `VALIDATE_MSG_TMS_PULSES_TIME` behind its layer's name.
fn pulse_errors(c: &Value) -> Vec<Value> {
    issues(c).into_iter().filter(|i| i["message"]["args"][1]["key"] == "VALIDATE_MSG_TMS_PULSES_TIME").collect()
}

// @verifies REQ-NPPS-71#a
// @verifies REQ-NPPS-71#d
#[test]
fn a_layer_that_cuts_a_tms_block_short_holds_with_a_warning_and_the_pulses_are_measured_in_what_is_left() {
    // Refused until the ruling as an early end. The block now runs 900 s, and its 600 pulses need 600.
    let c = composite("merge", vec![layer("TMS 20 min", 0.0, Some(900.0))]);
    assert_eq!(compiled(&c), Ok(()));
    assert_eq!(warned(&c), vec![SHORTER]);
    assert!(pulse_errors(&c).is_empty());
    // In 300 s they do not fit, so the composite is refused for its pulses, naming the time the block runs in it.
    let short = composite("merge", vec![layer("TMS 20 min", 0.0, Some(300.0))]);
    assert_eq!(
        compiled(&short).unwrap_err(),
        "Layer 1 (\"TMS 20 min\"): Block 1 (tms): 600 pulses at 1 Hz take 600 s, but the block runs for 300 s: at most 300 fit. The protocol is refused, not cut short; lengthen the session or lower the pulse count."
    );
    let e = pulse_errors(&short);
    assert_eq!(e.len(), 1, "{e:?}");
    assert_eq!(e[0]["severity"], "error");
    assert_eq!(e[0]["modality"], "tms");
    assert_eq!(e[0]["parameterKey"], "pulseCount");
    assert_eq!(e[0]["limitValueDescription"], "300", "the most pulses that fit");
    assert_eq!(e[0]["message"], json!({ "key": "VALIDATE_LAYER_PREFIX", "args": ["TMS 20 min",
        { "key": "VALIDATE_MSG_TMS_PULSES_TIME", "args": ["600", "1", "10m", "5m", "300"] }] }));
    assert_eq!(warned(&short), vec![SHORTER], "the length still holds, with its warning");
    // The block starts 10 minutes in, so a 500 s layer leaves it no time to start: there are no pulses to fit.
    let gone = composite("merge", vec![layer("Audio then TMS", 0.0, Some(500.0))]);
    assert_eq!(compiled(&gone), Ok(()));
    assert_eq!(warned(&gone), vec![SHORTER]);
}

// @verifies REQ-NPPS-71#b
// @verifies REQ-NPPS-71#d
#[test]
fn a_later_layer_that_takes_tms_over_holds_with_a_warning_and_the_pulses_are_measured_to_the_takeover() {
    // The earlier block stops at 600 s, and its 600 pulses at 1 Hz just fit.
    let c = composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]);
    assert_eq!(compiled(&c), Ok(()));
    assert_eq!(warned(&c), vec![TAKES]);
    // Taken over at 300 s, they do not.
    let early = composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 300.0, None)]);
    assert!(compiled(&early).unwrap_err().starts_with("Layer 1 (\"TMS 20 min\"): Block 1 (tms): 600 pulses at 1 Hz take 600 s, but the block runs for 300 s"));
    assert_eq!(pulse_errors(&early).len(), 1);
    assert_eq!(warned(&early), vec![TAKES]);
    // A tie at one start goes to the layer written later, and the earlier block does not run.
    let tie = composite("override", vec![layer("TMS 10 min", 0.0, None), layer("TMS 20 min", 0.0, None)]);
    assert_eq!(compiled(&tie), Ok(()));
    assert_eq!(warned(&tie), vec![BEFORE_START]);
}

// @verifies REQ-NPPS-71#a
// @verifies REQ-NPPS-71#d
#[test]
fn every_tms_timing_is_held_by_the_layer_and_only_rtms_pulses_are_measured() {
    // Theta burst: the layer holds and warns, and the pulses are not measured.
    let tbs = composite("merge", vec![layer("iTBS 20 min", 0.0, Some(300.0))]);
    assert_eq!(compiled(&tbs), Ok(()));
    assert_eq!(warned(&tbs), vec![SHORTER]);
    // interval_count: the protocol ends at 900 s. A 600 s layer runs only the first window, which holds 300 of the 600 pulses.
    let twice = composite("merge", vec![layer("TMS twice", 0.0, Some(600.0))]);
    assert!(compiled(&twice).unwrap_err().contains("600 pulses at 1 Hz take 600 s, but the block runs for 300 s: at most 300 fit."));
    assert_eq!(warned(&twice), vec![SHORTER]);
    let whole = composite("merge", vec![layer("TMS twice", 0.0, Some(900.0))]);
    assert_eq!(compiled(&whole), Ok(()));
    assert!(warned(&whole).is_empty(), "900 s is the protocol's own length");
    // A window that stops at 300 s holds its 300 pulses in a shorter or a longer layer alike.
    for d in [300.0, 600.0, 1800.0] {
        assert_eq!(compiled(&composite("merge", vec![layer("TMS first 5 min", 0.0, Some(d))])), Ok(()), "{d}");
    }
    assert_eq!(warned(&composite("merge", vec![layer("TMS first 5 min", 0.0, Some(1800.0))])), vec![LONGER]);
}

// @verifies REQ-NPPS-70
#[test]
fn a_composites_tms_block_is_measured_in_the_time_the_plan_gives_it() {
    // In its own 900 s, 1,200 pulses at 1 Hz do not fit, and the composite that runs it so is refused as the protocol is.
    let own = composite("merge", vec![layer("TMS over-full", 0.0, None)]);
    assert_eq!(
        compiled(&own).unwrap_err(),
        "Layer 1 (\"TMS over-full\"): Block 1 (tms): 1200 pulses at 1 Hz take 1200 s, but the block runs for 900 s: at most 900 fit. The protocol is refused, not cut short; lengthen the session or lower the pulse count."
    );
    assert_eq!(pulse_errors(&own).len(), 1, "reported once, for the time the plan gives it");
    // A layer of 1,200 s runs the block on to its end, and the pulses fit there: the outer length holds.
    let longer = composite("merge", vec![layer("TMS over-full", 0.0, Some(1200.0))]);
    assert_eq!(compiled(&longer), Ok(()));
    assert!(pulse_errors(&longer).is_empty());
    assert_eq!(warned(&longer), vec![LONGER]);
}

// @verifies REQ-NPPS-70
// @verifies REQ-NPPS-71#d
#[test]
fn the_validator_reports_a_pulse_error_exactly_where_the_compiler_refuses_one() {
    let cases = [
        composite("merge", vec![layer("TMS 20 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("TMS 20 min", 0.0, Some(600.0))]),
        composite("merge", vec![layer("TMS 20 min", 0.0, Some(599.0))]),
        composite("merge", vec![layer("TMS 10 min", 0.0, Some(300.0))]),
        composite("merge", vec![layer("TMS first 5 min", 0.0, Some(299.0))]),
        composite("merge", vec![layer("iTBS 20 min", 0.0, Some(60.0))]),
        composite("merge", vec![layer("Audio then TMS", 0.0, Some(800.0))]),
        composite("merge", vec![layer("Audio then TMS", 0.0, Some(1000.0))]),
        composite("merge", vec![layer("TMS twice", 0.0, Some(600.0))]),
        composite("merge", vec![layer("TMS over-full", 0.0, None)]),
        composite("merge", vec![layer("TMS over-full", 0.0, Some(1200.0))]),
        composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]),
        composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 500.0, None)]),
        composite("sequential", vec![layer("TMS 10 min", 0.0, Some(300.0)), layer("Audio 20 min", 0.0, None)]),
    ];
    let mut refused = 0;
    for c in &cases {
        let by_compiler = compiled(c).is_err_and(|e| e.contains(" pulses at "));
        assert_eq!(!pulse_errors(c).is_empty(), by_compiler, "{c}");
        refused += usize::from(by_compiler);
    }
    assert_eq!(refused, 8, "the cases hold both answers");
}

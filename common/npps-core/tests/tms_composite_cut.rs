//! A composite may not end a TMS block before its own end (NP-NPPS-REF-001 `REQ-NPPS-71`; the principal, 2026-12-13, ruling
//! `OI-NPPS-TMS-02`): not by a layer's `duration`, and not by a later layer that takes `tms` over under `override`. Which of
//! the two values is meant cannot be known, so the composite is refused with both named, by the compiler and by the
//! validator alike. A block of any other modality is still cut.
//!
//! Until this, `composite::plan` cut a TMS block like any other, and the layer's value won without a word: a 20-minute
//! block in a 15-minute layer was signed as 15 minutes of it.

use neurone_npps_core::api::{compile_json, validate_json};
use serde_json::{json, Map, Value};

const ENDS: &str = "VALIDATE_MSG_TMS_LAYER_ENDS_BLOCK";
const TAKES: &str = "VALIDATE_MSG_TMS_LAYER_TAKES_OVER";
const REFUSED: &str = "A composite may not end a TMS block early, and which of the two is meant cannot be known, so the composite is refused rather than either one chosen; make the two agree.";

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
        // 600 pulses at 1 Hz, from the start to the end of a 20-minute session: the block's own end is 1,200 s.
        protocol("TMS 20 min", 1200.0, vec![block("tms", tms("rTMS", 1.0, 600.0), to_the_end(0.0))]),
        // The same, in a 10-minute session.
        protocol("TMS 10 min", 600.0, vec![block("tms", tms("rTMS", 1.0, 600.0), to_the_end(0.0))]),
        // A 5-minute window in a 20-minute session: the block's own end is 300 s.
        protocol("TMS first 5 min", 1200.0, vec![block("tms", tms("rTMS", 1.0, 300.0), window(0.0, 300.0))]),
        // Theta burst: the rule is every TMS block's, not only rTMS's.
        protocol("iTBS 20 min", 1200.0, vec![block("tms", tms("iTBS", 50.0, 600.0), to_the_end(0.0))]),
        // Audio throughout, and a TMS block that starts 10 minutes in.
        protocol("Audio then TMS", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(0.0)), block("tms", tms("rTMS", 1.0, 300.0), to_the_end(600.0))]),
        // Two 300 s windows, 300 s apart, by interval_count: the block's own end is 900 s.
        json!({ "name": "TMS twice", "timingMode": { "type": "interval_count", "count": 2 },
                "modalities": [block("tms", tms("rTMS", 1.0, 600.0), json!({ "intervalOnSeconds": 300, "intervalOffSeconds": 300 }))] }),
        // No TMS: the ruling does not reach it.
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

/// The validator's TMS-cut issues for a composite, with the library offered.
fn cuts(c: &Value) -> Vec<Value> {
    let all: Vec<Value> = library().into_iter().map(|p| json!({ "kind": "single", "protocol": p })).collect();
    let req = json!({ "entry": { "kind": "composite", "composite": c }, "limits": {}, "allProtocols": all });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap();
    out["issues"].as_array().unwrap().iter().filter(|i| i["message"]["key"] == ENDS || i["message"]["key"] == TAKES).cloned().collect()
}

// @verifies REQ-NPPS-71
#[test]
fn a_layer_whose_duration_ends_a_tms_block_early_is_refused_naming_both_lengths() {
    let c = composite("merge", vec![layer("TMS 20 min", 0.0, Some(900.0))]);
    assert_eq!(
        compiled(&c).unwrap_err(),
        format!("Layer 1 (\"TMS 20 min\") runs for 900 s, but block 1 (tms) of its protocol runs to 1200 s. {REFUSED}")
    );
    let r = cuts(&c);
    assert_eq!(r.len(), 1, "{r:?}");
    let i = &r[0];
    assert_eq!(i["severity"], "error");
    assert_eq!(i["modality"], "tms");
    assert_eq!(i["parameterKey"], "layer_duration");
    assert_eq!(i["limitSource"], "hardware");
    assert_eq!(i["actualValueDescription"], "15m", "the layer's length");
    assert_eq!(i["limitValueDescription"], "20m", "the block's own end");
    assert_eq!(i["message"]["key"], ENDS);
    assert_eq!(i["message"]["args"], json!(["1", "TMS 20 min", "15m", "1", "20m"]));
}

// @verifies REQ-NPPS-71
#[test]
fn a_later_layer_that_takes_tms_over_before_the_block_ends_is_refused_naming_both_times() {
    let c = composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]);
    assert_eq!(
        compiled(&c).unwrap_err(),
        format!("Layer 2 (\"TMS 10 min\") takes over tms at 600 s, but block 1 (tms) of layer 1 (\"TMS 20 min\") runs to 1200 s. {REFUSED}")
    );
    let r = cuts(&c);
    assert_eq!(r.len(), 1, "{r:?}");
    assert_eq!(r[0]["parameterKey"], "layer_override");
    assert_eq!(r[0]["actualValueDescription"], "10m", "the later layer's start");
    assert_eq!(r[0]["limitValueDescription"], "20m", "the block's own end, on the composite's clock");
    assert_eq!(r[0]["message"]["key"], TAKES);
    assert_eq!(r[0]["message"]["args"], json!(["2", "TMS 10 min", "10m", "1", "1", "TMS 20 min", "20m"]));
    // A tie at one start goes to the layer written later, which would remove the earlier block outright.
    let tie = composite("override", vec![layer("TMS 10 min", 0.0, None), layer("TMS 20 min", 0.0, None)]);
    assert!(compiled(&tie).unwrap_err().starts_with("Layer 2 (\"TMS 20 min\") takes over tms at 0 s, but block 1 (tms) of layer 1 (\"TMS 10 min\") runs to 600 s."));
    assert_eq!(cuts(&tie).len(), 1);
}

// @verifies REQ-NPPS-71
#[test]
fn a_block_that_ends_by_the_cut_is_not_affected() {
    // The layer runs the protocol's full length, stated or not.
    assert_eq!(compiled(&composite("merge", vec![layer("TMS 20 min", 0.0, None)])), Ok(()));
    assert_eq!(compiled(&composite("merge", vec![layer("TMS 20 min", 0.0, Some(1200.0))])), Ok(()));
    // The block's window ends at 300 s, so a 10-minute layer, or a takeover at 600 s, ends nothing early. Exactly at the end
    // is not early.
    assert_eq!(compiled(&composite("merge", vec![layer("TMS first 5 min", 0.0, Some(600.0))])), Ok(()));
    assert_eq!(compiled(&composite("merge", vec![layer("TMS first 5 min", 0.0, Some(300.0))])), Ok(()));
    assert_eq!(compiled(&composite("override", vec![layer("TMS first 5 min", 0.0, None), layer("TMS 10 min", 600.0, None)])), Ok(()));
    // A later layer that starts as the block ends.
    assert_eq!(compiled(&composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 1200.0, None)])), Ok(()));
    // Two layers end to end.
    assert_eq!(compiled(&composite("sequential", vec![layer("TMS 10 min", 0.0, None), layer("TMS 20 min", 0.0, None)])), Ok(()));
    for c in [
        composite("merge", vec![layer("TMS first 5 min", 0.0, Some(300.0))]),
        composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 1200.0, None)]),
    ] {
        assert!(cuts(&c).is_empty(), "{c}");
    }
}

// @verifies REQ-NPPS-71
#[test]
fn every_tms_protocol_is_held_and_a_block_the_cut_would_remove_is_refused_too() {
    // Theta burst.
    assert!(compiled(&composite("merge", vec![layer("iTBS 20 min", 0.0, Some(900.0))])).unwrap_err().starts_with(
        "Layer 1 (\"iTBS 20 min\") runs for 900 s, but block 1 (tms) of its protocol runs to 1200 s."
    ));
    // One second short.
    assert!(compiled(&composite("merge", vec![layer("TMS first 5 min", 0.0, Some(299.0))])).unwrap_err().starts_with(
        "Layer 1 (\"TMS first 5 min\") runs for 299 s, but block 1 (tms) of its protocol runs to 300 s."
    ));
    // The TMS block starts 10 minutes in, and a 500 s layer would leave it out entirely while the audio runs.
    assert!(compiled(&composite("merge", vec![layer("Audio then TMS", 0.0, Some(500.0))])).unwrap_err().starts_with(
        "Layer 1 (\"Audio then TMS\") runs for 500 s, but block 2 (tms) of its protocol runs to 1200 s."
    ));
    // Sequential: a layer's own duration.
    assert!(compiled(&composite("sequential", vec![layer("TMS 10 min", 0.0, Some(300.0)), layer("Audio 20 min", 0.0, None)])).unwrap_err().starts_with(
        "Layer 1 (\"TMS 10 min\") runs for 300 s, but block 1 (tms) of its protocol runs to 600 s."
    ));
    // interval_count: the block's own end is its last window's, 900 s, and its layer must state a duration.
    assert!(compiled(&composite("merge", vec![layer("TMS twice", 0.0, Some(600.0))])).unwrap_err().starts_with(
        "Layer 1 (\"TMS twice\") runs for 600 s, but block 1 (tms) of its protocol runs to 900 s."
    ));
    assert_eq!(compiled(&composite("merge", vec![layer("TMS twice", 0.0, Some(900.0))])), Ok(()));
}

// @verifies REQ-NPPS-71
#[test]
fn a_block_of_another_modality_is_still_cut() {
    assert_eq!(compiled(&composite("merge", vec![layer("Audio 20 min", 0.0, Some(300.0))])), Ok(()));
    assert_eq!(compiled(&composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio then TMS", 600.0, None)])), Ok(()));
    assert!(cuts(&composite("merge", vec![layer("Audio 20 min", 0.0, Some(300.0))])).is_empty());
}

// @verifies REQ-NPPS-71
#[test]
fn the_validator_reports_exactly_the_composites_the_compiler_refuses_for_a_cut() {
    let cases = [
        composite("merge", vec![layer("TMS 20 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("TMS 20 min", 0.0, Some(1200.0))]),
        composite("merge", vec![layer("TMS first 5 min", 0.0, Some(299.0))]),
        composite("merge", vec![layer("TMS first 5 min", 0.0, Some(300.0))]),
        composite("merge", vec![layer("iTBS 20 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("Audio then TMS", 0.0, Some(500.0))]),
        composite("merge", vec![layer("Audio then TMS", 0.0, None)]),
        composite("merge", vec![layer("TMS twice", 0.0, Some(600.0))]),
        composite("merge", vec![layer("TMS twice", 0.0, Some(900.0))]),
        composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]),
        composite("override", vec![layer("TMS 20 min", 0.0, None), layer("TMS 10 min", 1200.0, None)]),
        composite("override", vec![layer("TMS first 5 min", 0.0, None), layer("TMS 10 min", 600.0, None)]),
        composite("sequential", vec![layer("TMS 10 min", 0.0, Some(300.0)), layer("Audio 20 min", 0.0, None)]),
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(300.0))]),
    ];
    let mut refused = 0;
    for c in &cases {
        let by_compiler = compiled(c).is_err_and(|e| e.ends_with(REFUSED));
        assert_eq!(!cuts(c).is_empty(), by_compiler, "{c}");
        refused += usize::from(by_compiler);
    }
    assert_eq!(refused, 7, "the cases hold both answers");
}

// @verifies REQ-NPPS-70
#[test]
fn the_compiler_measures_a_composites_tms_block_in_its_own_protocol() {
    // Not cut, so the block runs its own protocol's 900 s, and 1,200 pulses at 1 Hz do not fit there.
    assert_eq!(
        compiled(&composite("merge", vec![layer("TMS over-full", 0.0, None)])).unwrap_err(),
        "Layer 1 (\"TMS over-full\"): Block 1 (tms): 1200 pulses at 1 Hz take 1200 s, but the block runs for 900 s: at most 900 fit. The protocol is refused, not cut short; lengthen the session or lower the pulse count."
    );
}

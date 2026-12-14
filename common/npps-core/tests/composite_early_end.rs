//! A composite may not end a block of any modality before its own end, or remove it (NP-NPPS-REF-001 `REQ-NPPS-71`): not by
//! a layer's `duration`, and not by a later layer that takes the block's type over under `override`. The principal ruled it
//! for TMS on 2026-12-13 (`OI-NPPS-TMS-02`; `tests/tms_composite_cut.rs`) and for every modality on 2026-12-14
//! (`OI-NPPS-COMP-02`, option A). Which of the two values is meant cannot be known, so the composite is refused with both
//! named, by the compiler and by the validator alike, from one function (`composite::layer_blocks`).
//!
//! Until this, `composite::plan` ended a block of any modality but TMS at its layer's end without a word, and all four
//! shipped composites relied on it.

use neurone_npps_core::api::{compile_json, validate_json};
use neurone_npps_core::{parse_file, Entry};
use serde_json::{json, Map, Value};

const ENDS: &str = "VALIDATE_MSG_LAYER_ENDS_BLOCK";
const TAKES: &str = "VALIDATE_MSG_LAYER_TAKES_OVER";
const REFUSED: &str = "A composite may not end a block early, and which of the two is meant cannot be known, so the composite is refused rather than either one chosen; make the two agree.";

fn read(rel: &str) -> Value {
    serde_json::from_str(&std::fs::read_to_string(format!("{}/../../{rel}", env!("CARGO_MANIFEST_DIR"))).unwrap()).unwrap()
}

/// Every modality type the language has (`common/npps/fields.json`), so a type added later is held too.
fn every_modality() -> Vec<String> {
    read("common/npps/fields.json")["modalities"].as_object().unwrap().keys().cloned().collect()
}

fn audio() -> Value {
    json!({ "carrierHz": 440, "volumeDb": 60, "binauralBeatsHz": 10, "eegAdaptive": false, "boneConductionPacer": false })
}

fn tms(pulses: f64) -> Value {
    json!({ "tmsProtocol": "rTMS", "frequencyHz": 1, "intensityPercentMT": 100, "target": "M1_R", "pulseCount": pulses })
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
        // Audio from the start to the end of a 20-minute session: the block's own end is 1,200 s.
        protocol("Audio 20 min", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(0.0))]),
        protocol("Audio 10 min", 600.0, vec![block("audio_entrainment", audio(), to_the_end(0.0))]),
        // A 5-minute window in a 20-minute session: the block's own end is 300 s.
        protocol("Audio first 5 min", 1200.0, vec![block("audio_entrainment", audio(), window(0.0, 300.0))]),
        // Audio for the first 5 minutes, and again from 10 minutes in to the end.
        protocol("Audio twice", 1200.0, vec![block("audio_entrainment", audio(), window(0.0, 300.0)), block("audio_entrainment", audio(), to_the_end(600.0))]),
        // Audio that starts 10 minutes in.
        protocol("Audio late", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(600.0))]),
        // 600 pulses at 1 Hz in 600 s: a block of another type.
        protocol("TMS 10 min", 600.0, vec![block("tms", tms(600.0), to_the_end(0.0))]),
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
fn compiled(lib: &[Value], c: &Value) -> Result<(), String> {
    let members: Map<String, Value> = lib.iter().map(|p| (p["name"].as_str().unwrap().to_string(), p.clone())).collect();
    let req = json!({ "composite": c, "members": members, "zones": {}, "clinicianSockets": null, "nowUnix": 1,
                      "sessionUuidHex": "00112233445566778899aabbccddeeff", "hardwareVersion": 1 });
    compile_json(&req.to_string()).map(|_| ())
}

/// The validator's cut issues for a composite, with the library offered.
fn cuts(lib: &[Value], c: &Value) -> Vec<Value> {
    let all: Vec<Value> = lib.iter().map(|p| json!({ "kind": "single", "protocol": p })).collect();
    let req = json!({ "entry": { "kind": "composite", "composite": c }, "limits": {}, "allProtocols": all });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap();
    out["issues"].as_array().unwrap().iter().filter(|i| i["message"]["key"] == ENDS || i["message"]["key"] == TAKES).cloned().collect()
}

// @verifies REQ-NPPS-71
#[test]
fn a_layer_that_ends_a_block_of_any_modality_early_is_refused_naming_both_lengths() {
    let en = read("locales/en.json");
    let types = every_modality();
    assert_eq!(types.len(), 15, "{types:?}");
    for ty in &types {
        // The check comes before any block is built, so the block needs no parameters to be measured.
        let lib = vec![protocol("P", 1200.0, vec![block(ty, json!({}), to_the_end(0.0))])];
        let c = composite("merge", vec![layer("P", 0.0, Some(900.0))]);
        assert_eq!(
            compiled(&lib, &c).unwrap_err(),
            format!("Layer 1 (\"P\") runs for 900 s, but block 1 ({ty}) of its protocol runs to 1200 s. {REFUSED}")
        );
        let r = cuts(&lib, &c);
        assert_eq!(r.len(), 1, "{ty}: {r:?}");
        let i = &r[0];
        assert_eq!(i["severity"], "error");
        assert_eq!(i["modality"], ty.as_str());
        assert_eq!(i["parameterKey"], "layer_duration");
        assert_eq!(i["limitSource"], "hardware");
        assert_eq!(i["actualValueDescription"], "15m", "the layer's length");
        assert_eq!(i["limitValueDescription"], "20m", "the block's own end");
        assert_eq!(i["message"]["key"], ENDS);
        let name = format!("MODALITY_{}_NAME", ty.to_ascii_uppercase());
        assert_eq!(i["message"]["args"], json!(["1", "P", "15m", "1", { "key": name }, "20m"]));
        assert!(en[&name].is_string(), "the message names {ty} by {name}, which English must have");
    }
}

// @verifies REQ-NPPS-71
#[test]
fn a_later_layer_that_takes_a_type_over_before_the_block_ends_is_refused_naming_both_times() {
    let lib = library();
    let c = composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 600.0, None)]);
    assert_eq!(
        compiled(&lib, &c).unwrap_err(),
        format!("Layer 2 (\"Audio 10 min\") takes over audio_entrainment at 600 s, but block 1 (audio_entrainment) of layer 1 (\"Audio 20 min\") runs to 1200 s. {REFUSED}")
    );
    let r = cuts(&lib, &c);
    assert_eq!(r.len(), 1, "{r:?}");
    assert_eq!(r[0]["modality"], "audio_entrainment");
    assert_eq!(r[0]["parameterKey"], "layer_override");
    assert_eq!(r[0]["actualValueDescription"], "10m", "the later layer's start");
    assert_eq!(r[0]["limitValueDescription"], "20m", "the block's own end, on the composite's clock");
    assert_eq!(r[0]["message"]["key"], TAKES);
    assert_eq!(r[0]["message"]["args"], json!(["2", "Audio 10 min", { "key": "MODALITY_AUDIO_ENTRAINMENT_NAME" }, "10m", "1", "1", "Audio 20 min", "20m"]));
    // A later layer with none of the block's types takes nothing over.
    let other = composite("override", vec![layer("Audio 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]);
    assert_eq!(compiled(&lib, &other), Ok(()));
    assert!(cuts(&lib, &other).is_empty());
}

// @verifies REQ-NPPS-71
#[test]
fn a_block_the_composite_would_remove_is_refused_too() {
    let lib = library();
    // The second block starts 10 minutes in, so a 500 s layer would leave it out after the first has run.
    let c = composite("merge", vec![layer("Audio twice", 0.0, Some(500.0))]);
    assert_eq!(
        compiled(&lib, &c).unwrap_err(),
        format!("Layer 1 (\"Audio twice\") runs for 500 s, but block 2 (audio_entrainment) of its protocol runs to 1200 s. {REFUSED}")
    );
    assert_eq!(cuts(&lib, &c).len(), 1);
    // A layer whose only block would be removed is refused naming the two values, not as a composite that delivers nothing.
    let alone = composite("merge", vec![layer("Audio late", 0.0, Some(500.0))]);
    assert_eq!(
        compiled(&lib, &alone).unwrap_err(),
        format!("Layer 1 (\"Audio late\") runs for 500 s, but block 1 (audio_entrainment) of its protocol runs to 1200 s. {REFUSED}")
    );
    // So is a later layer that takes the block's type over before the block starts.
    let taken = composite("override", vec![layer("Audio late", 0.0, None), layer("Audio 10 min", 300.0, None)]);
    assert!(compiled(&lib, &taken).unwrap_err().starts_with(
        "Layer 2 (\"Audio 10 min\") takes over audio_entrainment at 300 s, but block 1 (audio_entrainment) of layer 1 (\"Audio late\") runs to 1200 s."
    ));
    assert_eq!(cuts(&lib, &taken).len(), 1);
}

// @verifies REQ-NPPS-71
#[test]
fn a_block_that_ends_by_its_layers_end_is_not_refused() {
    let lib = library();
    for c in [
        // The layer runs its protocol's full length, stated or not.
        composite("merge", vec![layer("Audio 20 min", 0.0, None)]),
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(1200.0))]),
        // The block's window ends at 300 s, so a 10-minute layer ends nothing early, though it is shorter than its protocol.
        // Exactly at the end is not early.
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(600.0))]),
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(300.0))]),
        composite("merge", vec![layer("Audio twice", 0.0, None)]),
        // Two layers end to end.
        composite("sequential", vec![layer("Audio 10 min", 0.0, None), layer("Audio 20 min", 0.0, None)]),
        // A later layer that takes audio over as the earlier block ends, or after it has ended.
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 1200.0, None)]),
        composite("override", vec![layer("Audio first 5 min", 0.0, None), layer("Audio 10 min", 600.0, None)]),
    ] {
        assert_eq!(compiled(&lib, &c), Ok(()), "{c}");
        assert!(cuts(&lib, &c).is_empty(), "{c}");
    }
    // Under merge the last arrangement overlaps: the earlier layer's span runs to its end, though its block has stopped
    // driving. Override ends that span where the later layer takes over, which is what it is still for.
    let merged = composite("merge", vec![layer("Audio first 5 min", 0.0, None), layer("Audio 10 min", 600.0, None)]);
    assert!(compiled(&lib, &merged).unwrap_err().contains("refused rather than summed or reduced"));
}

// @verifies REQ-NPPS-71
#[test]
fn the_validator_reports_exactly_the_composites_the_compiler_refuses_for_a_cut() {
    let lib = library();
    let cases = [
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(1200.0))]),
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(299.0))]),
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(300.0))]),
        composite("merge", vec![layer("Audio twice", 0.0, Some(500.0))]),
        composite("merge", vec![layer("Audio twice", 0.0, Some(1199.0))]),
        composite("merge", vec![layer("Audio late", 0.0, Some(500.0))]),
        composite("sequential", vec![layer("Audio 20 min", 0.0, Some(600.0)), layer("Audio 10 min", 0.0, None)]),
        composite("sequential", vec![layer("Audio 10 min", 0.0, None), layer("Audio 20 min", 0.0, None)]),
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 600.0, None)]),
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 1200.0, None)]),
        composite("override", vec![layer("Audio first 5 min", 0.0, None), layer("Audio 10 min", 600.0, None)]),
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]),
    ];
    let mut refused = 0;
    for c in &cases {
        let by_compiler = compiled(&lib, c).is_err_and(|e| e.ends_with(REFUSED));
        assert_eq!(!cuts(&lib, c).is_empty(), by_compiler, "{c}");
        refused += usize::from(by_compiler);
    }
    assert_eq!(refused, 7, "the cases hold both answers");
}

/// The shipped library: its protocols by name, its composites, and its zones.
fn shipped() -> (Vec<Value>, Vec<Value>, Value) {
    let dir = concat!(env!("CARGO_MANIFEST_DIR"), "/../../protocols/predefined");
    let (mut protocols, mut composites, mut zones) = (Vec::new(), Vec::new(), json!({}));
    for e in std::fs::read_dir(dir).unwrap() {
        let path = e.unwrap().path();
        if path.extension().and_then(|x| x.to_str()) != Some("npps") {
            continue;
        }
        let f = parse_file(&std::fs::read_to_string(&path).unwrap()).unwrap();
        for z in &f.zones {
            zones[z["name"].as_str().unwrap()] = z["socketsByVersion"]["1"].clone();
        }
        for entry in f.entries {
            match entry {
                Entry::Single(p) => protocols.push(p),
                Entry::Composite(c) => composites.push(c),
            }
        }
    }
    (protocols, composites, zones)
}

fn compiled_shipped(protocols: &[Value], zones: &Value, c: &Value) -> Result<(), String> {
    let members: Map<String, Value> = protocols.iter().map(|p| (p["name"].as_str().unwrap().to_string(), p.clone())).collect();
    let req = json!({ "composite": c, "members": members, "zones": zones, "clinicianSockets": null, "nowUnix": 1,
                      "sessionUuidHex": "00112233445566778899aabbccddeeff", "hardwareVersion": 1 });
    compile_json(&req.to_string()).map(|_| ())
}

// @verifies REQ-NPPS-71
#[test]
fn the_four_shipped_composites_as_they_stood_before_the_ruling_are_refused() {
    let (protocols, _, zones) = shipped();
    let at = |name: &str, start: f64, duration: Option<f64>| layer(name, start, duration);
    // Each as it was authored until OI-NPPS-COMP-02 was ruled, with its first cut and how many blocks it cut: five layers ran a
    // continuous protocol for less than its length.
    let cases = [
        ("Full Multi-Modal RCT", composite("merge", vec![at("Vascular Baseline", 0.0, Some(300.0)), at("Gamma Focus", 300.0, Some(1200.0)),
            at("HRV Coherence Training", 300.0, Some(1200.0)), at("Alpha Calm", 1500.0, Some(600.0))]),
            "Layer 1 (\"Vascular Baseline\") runs for 300 s, but block 1 (pbm_transcranial) of its protocol runs to 1800 s.", 9),
        ("Sleep Optimisation Stack", composite("sequential", vec![at("Alpha Calm", 0.0, Some(1200.0)), at("HRV Coherence Training", 600.0, Some(600.0)),
            at("Deep Sleep", 1200.0, None)]),
            "Layer 2 (\"HRV Coherence Training\") runs for 600 s, but block 1 (vns_hrv) of its protocol runs to 1200 s.", 2),
        ("Calm to Focus", composite("merge", vec![at("Alpha Calm", 0.0, Some(600.0)), at("Focus Prime", 480.0, Some(1200.0))]),
            "Layer 1 (\"Alpha Calm\") runs for 600 s, but block 1 (pbm_transcranial) of its protocol runs to 1200 s.", 5),
        ("Sleep Wind-Down", composite("sequential", vec![at("Alpha Calm", 0.0, Some(600.0)), at("Deep Sleep", 600.0, None)]),
            "Layer 1 (\"Alpha Calm\") runs for 600 s, but block 1 (pbm_transcranial) of its protocol runs to 1200 s.", 5),
    ];
    for (name, c, first, blocks) in cases {
        let e = compiled_shipped(&protocols, &zones, &c).unwrap_err();
        assert!(e.starts_with(first) && e.ends_with(REFUSED), "{name}: {e}");
        assert_eq!(cuts(&protocols, &c).len(), blocks, "{name}");
    }
}

// @verifies REQ-NPPS-71
#[test]
fn no_shipped_composite_ends_a_block_early() {
    let (protocols, composites, zones) = shipped();
    assert_eq!(composites.len(), 4);
    for c in &composites {
        assert!(cuts(&protocols, c).is_empty(), "{}: {:?}", c["name"], cuts(&protocols, c));
        if let Err(e) = compiled_shipped(&protocols, &zones, c) {
            assert!(!e.ends_with(REFUSED), "{}: {e}", c["name"]);
        }
    }
}

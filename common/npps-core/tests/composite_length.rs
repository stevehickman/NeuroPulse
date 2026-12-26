//! Precedence for length runs from the outside in, and a difference is a warning, never a refusal (NP-NPPS-REF-001
//! `REQ-NPPS-71`; the principal, 2026-12-14, `OI-NPPS-COMP-02`). A layer's length holds over its protocol's, longer or
//! shorter, and under `override` a later layer's start holds over an earlier layer's block of a type it has. The compiler
//! returns a warning for each difference with the descriptor and the validator reports the same one, both from
//! `composite::length_mismatches`. `tests/tms_composite_cut.rs` holds a `tms` block's own cases.
//!
//! Until this, the outer length was refused when it ended a block early (on `tms` from 2026-12-13, `OI-NPPS-TMS-02`), a
//! layer longer than its protocol was refused outright, and a block of any other modality was cut without a word.

use neurone_npps_core::api::{compile_json, compile_report_json, validate_json};
use neurone_npps_core::compiler::{block_run_ms, compile_composite};
use neurone_npps_core::composite::{length_mismatches, plan, Mismatch};
use neurone_npps_core::{parse_file, CompileOptions, Entry};
use serde_json::{json, Map, Value};
use std::collections::HashMap;

const SHORTER: &str = "VALIDATE_MSG_LAYER_SHORTER";
const LONGER: &str = "VALIDATE_MSG_LAYER_LONGER";
const TAKES: &str = "VALIDATE_MSG_LAYER_TAKES_OVER";
const BEFORE_START: &str = "VALIDATE_MSG_LAYER_TAKES_OVER_BEFORE_START";

fn read(rel: &str) -> Value {
    serde_json::from_str(&std::fs::read_to_string(format!("{}/../../{rel}", env!("CARGO_MANIFEST_DIR"))).unwrap()).unwrap()
}

/// Every modality type the language has (`common/npps/fields.json`), so a type added later is held too.
fn every_modality() -> Vec<String> {
    read("common/npps/fields.json")["modalities"].as_object().unwrap().keys().cloned().collect()
}

/// A message as the author reads it in English: its text from `locales/en.json`, each argument put in its place.
fn english(en: &Value, m: &Value) -> String {
    let mut t = en[m["key"].as_str().unwrap()].as_str().unwrap().to_string();
    for (i, a) in m["args"].as_array().into_iter().flatten().enumerate() {
        let v = a.as_str().map_or_else(|| english(en, a), str::to_string);
        t = t.replace(&format!("{{{i}}}"), &v);
    }
    t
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
        // Audio from the start to the end of a 20-minute session.
        protocol("Audio 20 min", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(0.0))]),
        protocol("Audio 10 min", 600.0, vec![block("audio_entrainment", audio(), to_the_end(0.0))]),
        // A 5-minute window in a 20-minute session.
        protocol("Audio first 5 min", 1200.0, vec![block("audio_entrainment", audio(), window(0.0, 300.0))]),
        // Audio for the first 5 minutes, and again from 10 minutes in to the end.
        protocol("Audio twice", 1200.0, vec![block("audio_entrainment", audio(), window(0.0, 300.0)), block("audio_entrainment", audio(), to_the_end(600.0))]),
        // Audio that starts 10 minutes in.
        protocol("Audio late", 1200.0, vec![block("audio_entrainment", audio(), to_the_end(600.0))]),
        // A minute on and a minute off, with no repeat count: it repeats until its session ends, so 300 s of audio in 600 s.
        protocol("Audio cycles", 600.0, vec![block("audio_entrainment", audio(), json!({ "startOffsetSeconds": 0, "intervalOnSeconds": 60, "intervalOffSeconds": 60 }))]),
        // 600 pulses at 1 Hz in 600 s: a block of another type, whose pulses just fit.
        protocol("TMS 10 min", 600.0, vec![block("tms", tms(600.0), to_the_end(0.0))]),
    ]
}

fn members(lib: &[Value]) -> Map<String, Value> {
    lib.iter().map(|p| (p["name"].as_str().unwrap().to_string(), p.clone())).collect()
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

/// A compile request for a composite, as the bindings send one.
fn request(lib: &[Value], zones: &HashMap<String, Vec<u32>>, c: &Value) -> String {
    let zones_json: Map<String, Value> = zones.iter().map(|(k, v)| (k.clone(), json!(v))).collect();
    json!({ "composite": c, "members": members(lib), "zones": zones_json, "clinicianSockets": null, "nowUnix": 1,
            "sessionUuidHex": "11111111111111111111111111111111", "hardwareVersion": 1 }).to_string()
}

/// The compiler's answer, with these zones: the warnings it returns with the descriptor when it signs the composite, or
/// its refusal. Both JSON entries give the same answer: `compile_report_json`, which the apps call, the descriptor and
/// its warnings, and `compile_json` the descriptor alone.
fn compiled_in(lib: &[Value], zones: &HashMap<String, Vec<u32>>, c: &Value) -> Result<Vec<Value>, String> {
    let opts = CompileOptions {
        device_serial: None,
        zones: Some(zones),
        clinician_sockets: None,
        wavelength_rules: None,
        autonomous: false,
        now_unix: 1,
        session_uuid: [0x11; 16],
        hardware_version: 1,
        acknowledged_cautions: &[],
        upload_challenge: None,
        pulse_shapes: None,
    };
    let got = compile_composite(c, &members(lib), &opts);
    let req = request(lib, zones, c);
    assert_eq!(compile_json(&req), got.as_ref().map(|k| k.blob.clone()).map_err(Clone::clone), "compile_json gives the descriptor");
    let report = compile_report_json(&req).map(|r| serde_json::from_str::<Value>(&r).unwrap());
    let want = got.as_ref().map(|k| json!({ "descriptorHex": hex(&k.blob), "warnings": k.warnings })).map_err(Clone::clone);
    assert_eq!(report, want, "compile_report_json gives the descriptor and its warnings");
    got.map(|compiled| compiled.warnings)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn compiled(lib: &[Value], c: &Value) -> Result<Vec<Value>, String> {
    compiled_in(lib, &HashMap::new(), c)
}

/// The validator's issues for a composite, with the library offered.
fn issues(lib: &[Value], c: &Value) -> Vec<Value> {
    issues_with(lib, c, &json!({}))
}

/// The validator's issues for a composite under a limits set, with the library offered.
fn issues_with(lib: &[Value], c: &Value, limits: &Value) -> Vec<Value> {
    let all: Vec<Value> = lib.iter().map(|p| json!({ "kind": "single", "protocol": p })).collect();
    let req = json!({ "entry": { "kind": "composite", "composite": c }, "limits": limits, "allProtocols": all });
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap();
    out["issues"].as_array().unwrap().clone()
}

/// The validator's length warnings for a composite.
fn warnings(lib: &[Value], c: &Value) -> Vec<Value> {
    issues(lib, c).into_iter().filter(|i| [SHORTER, LONGER, TAKES, BEFORE_START].iter().any(|k| i["message"]["key"] == *k)).collect()
}

/// How long each block of the plan drives, in s, in the order of the plan.
fn driven_s(lib: &[Value], c: &Value) -> Vec<f64> {
    let def = plan(c, &members(lib)).unwrap();
    def["modalities"].as_array().unwrap().iter().map(|m| block_run_ms(&def, &m["interval"]).unwrap() / 1000.0).collect()
}

// @verifies REQ-NPPS-71#a
// @verifies REQ-NPPS-71#c
#[test]
fn a_layer_shorter_than_its_protocol_holds_on_every_modality_with_a_warning_naming_both_lengths() {
    let en = read("locales/en.json");
    let types = every_modality();
    assert_eq!(types.len(), 15, "{types:?}");
    for ty in &types {
        // Measured on the plan, before any block is built, so the block needs no parameters to be measured.
        let lib = vec![protocol("P", 1200.0, vec![block(ty, json!({}), to_the_end(0.0))])];
        let c = composite("merge", vec![layer("P", 0.0, Some(900.0))]);
        let m = length_mismatches(&c, &members(&lib)).unwrap();
        assert!(matches!(m.as_slice(), [Mismatch::Layer { layer: 1, layer_s, protocol_s, .. }] if *layer_s == 900.0 && *protocol_s == 1200.0), "{ty}");
        assert_eq!(plan(&c, &members(&lib)).unwrap()["modalities"][0]["interval"]["endOffsetSeconds"], json!(900.0), "{ty}: the layer's length holds");
        let w = warnings(&lib, &c);
        assert_eq!(w.len(), 1, "{ty}: {w:?}");
        assert_eq!(w[0]["severity"], "warning");
        assert_eq!(w[0]["parameterKey"], "layer_duration");
        assert_eq!(w[0]["limitSource"], "hardware");
        assert_eq!(w[0]["actualValueDescription"], "15m", "the layer's length");
        assert_eq!(w[0]["limitValueDescription"], "20m", "its protocol's");
        assert_eq!(w[0]["message"], json!({ "key": SHORTER, "args": ["1", "P", "15m", "20m"] }));
    }
    // The compiler signs it and returns the same warning, which says which length holds.
    let lib = library();
    let c = composite("merge", vec![layer("Audio 20 min", 0.0, Some(900.0))]);
    let got = compiled(&lib, &c).unwrap();
    assert_eq!(got, vec![json!({ "key": SHORTER, "args": ["1", "Audio 20 min", "15m", "20m"] })]);
    assert_eq!(
        english(&en, &got[0]),
        "Layer 1 ('Audio 20 min') runs for 15m, and its protocol for 20m. The layer's length takes precedence over its protocol's, so the protocol runs as if it lasted 15m: a block still running at the layer's end stops there, and a block that would start after it does not run."
    );
    assert_eq!(driven_s(&lib, &c), vec![900.0]);
}

// @verifies REQ-NPPS-71#a
// @verifies REQ-NPPS-71#c
#[test]
fn a_layer_longer_than_its_protocol_holds_and_a_block_that_runs_until_its_session_ends_runs_on() {
    let en = read("locales/en.json");
    let lib = library();
    // Refused until the ruling as "longer than its protocol's 600 s. A layer is never repeated or stretched."
    let c = composite("merge", vec![layer("Audio 10 min", 0.0, Some(900.0))]);
    let got = compiled(&lib, &c).unwrap();
    assert_eq!(got, vec![json!({ "key": LONGER, "args": ["1", "Audio 10 min", "15m", "10m"] })]);
    assert_eq!(
        english(&en, &got[0]),
        "Layer 1 ('Audio 10 min') runs for 15m, and its protocol for 10m. The layer's length takes precedence over its protocol's, so the protocol runs as if it lasted 15m: a block that runs until its session ends runs on to the layer's end. The protocol is not repeated."
    );
    assert_eq!(warnings(&lib, &c).iter().map(|i| i["message"].clone()).collect::<Vec<_>>(), got);
    assert_eq!(driven_s(&lib, &c), vec![900.0], "a block with no interval runs on to the layer's end");
    // A cycle with no repeat count keeps cycling to the layer's end: 300 s of audio in its own 600 s, 480 s in a 900 s layer.
    assert_eq!(driven_s(&lib, &composite("merge", vec![layer("Audio cycles", 0.0, None)])), vec![300.0]);
    let cycles = composite("merge", vec![layer("Audio cycles", 0.0, Some(900.0))]);
    assert_eq!(driven_s(&lib, &cycles), vec![480.0]);
    assert_eq!(compiled(&lib, &cycles).unwrap().len(), 1);
    // A window with a repeat count stops where its protocol says, however long the layer: nothing is repeated.
    let once = composite("merge", vec![layer("Audio first 5 min", 0.0, Some(1800.0))]);
    assert_eq!(driven_s(&lib, &once), vec![300.0]);
    assert_eq!(compiled(&lib, &once).unwrap(), vec![json!({ "key": LONGER, "args": ["1", "Audio first 5 min", "30m", "20m"] })]);
    // In sequence, the next layer starts where the longer one ends.
    let seq = composite("sequential", vec![layer("Audio 10 min", 0.0, Some(900.0)), layer("TMS 10 min", 0.0, None)]);
    assert_eq!(plan(&seq, &members(&lib)).unwrap()["modalities"][1]["interval"]["startOffsetSeconds"], json!(900.0));
    assert_eq!(compiled(&lib, &seq).unwrap().len(), 1);
}

// @verifies REQ-NPPS-71#b
// @verifies REQ-NPPS-71#c
#[test]
fn a_later_layer_that_takes_a_type_over_holds_under_override_with_a_warning_naming_both_times() {
    let en = read("locales/en.json");
    let lib = library();
    let c = composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 600.0, None)]);
    let kind = json!({ "key": "MODALITY_AUDIO_ENTRAINMENT_NAME" });
    let got = compiled(&lib, &c).unwrap();
    assert_eq!(got, vec![json!({ "key": TAKES, "args": ["2", "Audio 10 min", kind, "10m", "1", "1", "Audio 20 min", "20m"] })]);
    assert_eq!(
        english(&en, &got[0]),
        "Layer 2 ('Audio 10 min') takes Audio Entrainment over at 10m, while block 1 of layer 1 ('Audio 20 min') runs to 20m. Under override the later layer takes precedence, so the block stops at 10m."
            .replace("Audio Entrainment", en["MODALITY_AUDIO_ENTRAINMENT_NAME"].as_str().unwrap())
    );
    let w = warnings(&lib, &c);
    assert_eq!(w.len(), 1, "{w:?}");
    assert_eq!(w[0]["severity"], "warning");
    assert_eq!(w[0]["modality"], "audio_entrainment");
    assert_eq!(w[0]["parameterKey"], "layer_override");
    assert_eq!(w[0]["actualValueDescription"], "10m", "the later layer's start");
    assert_eq!(w[0]["limitValueDescription"], "20m", "where the block would stop, on the composite's clock");
    assert_eq!(driven_s(&lib, &c), vec![600.0, 600.0], "the earlier block stops where the later layer starts");
    // A later layer that takes the type over before the block starts: the block does not run.
    let taken = composite("override", vec![layer("Audio late", 0.0, None), layer("Audio 10 min", 300.0, None)]);
    let got = compiled(&lib, &taken).unwrap();
    assert_eq!(got, vec![json!({ "key": BEFORE_START, "args": ["2", "Audio 10 min", kind, "5m", "1", "1", "Audio late", "10m"] })]);
    assert!(english(&en, &got[0]).ends_with("Under override the later layer takes precedence, so the block does not run."));
    assert_eq!(driven_s(&lib, &taken), vec![600.0], "only the later layer's block is in the plan");
    // A tie at one start goes to the layer written later.
    let tie = composite("override", vec![layer("Audio 10 min", 0.0, None), layer("Audio 20 min", 0.0, None)]);
    assert_eq!(compiled(&lib, &tie).unwrap()[0]["key"], BEFORE_START);
    // A later layer with none of the block's types takes nothing over.
    assert_eq!(compiled(&lib, &composite("override", vec![layer("Audio 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)])), Ok(vec![]));
}

// @verifies REQ-NPPS-71#a
#[test]
fn a_block_the_layers_length_leaves_no_time_to_start_does_not_run() {
    let lib = library();
    // The second block starts 10 minutes in, so a 500 s layer runs the first and not the second.
    let c = composite("merge", vec![layer("Audio twice", 0.0, Some(500.0))]);
    assert_eq!(compiled(&lib, &c).unwrap(), vec![json!({ "key": SHORTER, "args": ["1", "Audio twice", "8m 20s", "20m"] })]);
    assert_eq!(driven_s(&lib, &c), vec![300.0]);
    // A composite whose every block its layers leave no time to start delivers nothing, and is refused for that; the
    // validator still says which length held.
    let alone = composite("merge", vec![layer("Audio late", 0.0, Some(500.0))]);
    assert_eq!(compiled(&lib, &alone), Err("The composite delivers nothing: every block is cut before it starts.".to_string()));
    assert_eq!(warnings(&lib, &alone).len(), 1);
}

// @verifies REQ-NPPS-71#d
#[test]
fn a_protocol_a_longer_layer_runs_longer_is_checked_at_the_layers_length() {
    let mut lib = library();
    let tdcs = json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 });
    lib.push(protocol("tDCS 10 min", 600.0, vec![block("tdcs", tdcs, to_the_end(0.0))]));
    let limits = json!({ "level": "helmet", "tdcs": { "maxSessionDurationSeconds": 720 } });
    let over = |d: Option<f64>| -> Vec<Value> {
        issues_with(&lib, &composite("merge", vec![layer("tDCS 10 min", 0.0, d)]), &limits)
            .into_iter()
            .filter(|i| i["message"]["args"][1]["key"] == "VALIDATE_MSG_GENERAL_SESSIONDURATION_6")
            .collect()
    };
    assert!(over(None).is_empty(), "its own 10 minutes are inside the 12-minute limit");
    assert!(over(Some(300.0)).is_empty(), "a shorter layer is checked as authored, which can only over-state it");
    // A 15-minute layer runs the protocol for 15 minutes, past the limit, though the protocol alone is inside it.
    let e = over(Some(900.0));
    assert_eq!(e.len(), 1, "{e:?}");
    assert_eq!(e[0]["severity"], "error");
    assert_eq!(e[0]["message"]["args"][0], "tDCS 10 min");
    assert_eq!(e[0]["message"]["args"][1]["args"], json!(["15m", "12m"]));
}

// @verifies REQ-NPPS-71#e
#[test]
fn the_entry_the_apps_call_returns_the_warnings_with_the_descriptor_and_changes_neither() {
    let lib = library();
    let none = HashMap::new();
    let report = |req: &str| -> Value { serde_json::from_str(&compile_report_json(req).unwrap()).unwrap() };
    // A layer shorter than its protocol: the descriptor is the one `compile_json` gives, with the warning beside it.
    let shorter = request(&lib, &none, &composite("merge", vec![layer("Audio 20 min", 0.0, Some(900.0))]));
    assert_eq!(report(&shorter), json!({
        "descriptorHex": hex(&compile_json(&shorter).unwrap()),
        "warnings": [{ "key": SHORTER, "args": ["1", "Audio 20 min", "15m", "20m"] }],
    }));
    // Nothing to warn of, in a composite or in a protocol: an empty list, never a missing one.
    let equal = request(&lib, &none, &composite("merge", vec![layer("Audio 20 min", 0.0, None)]));
    let alone = json!({ "def": lib[0], "zones": null, "clinicianSockets": null, "nowUnix": 1,
                        "sessionUuidHex": "11111111111111111111111111111111", "hardwareVersion": 1 }).to_string();
    for req in [&equal, &alone] {
        assert_eq!(report(req), json!({ "descriptorHex": hex(&compile_json(req).unwrap()), "warnings": [] }));
    }
    // A refusal is the same message from both, and gives no report: a warning never stands in for one.
    let refused = request(&lib, &none, &composite("merge", vec![layer("Audio 20 min", 0.0, Some(900.0)), layer("Audio 10 min", 0.0, None)]));
    let why = compile_json(&refused).unwrap_err();
    assert!(!why.is_empty());
    assert_eq!(compile_report_json(&refused), Err(why));
}

// @verifies REQ-NPPS-71#c
#[test]
fn equal_lengths_raise_no_warning() {
    let lib = library();
    for c in [
        // The layer runs its protocol's full length, stated or not.
        composite("merge", vec![layer("Audio 20 min", 0.0, None)]),
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(1200.0))]),
        composite("merge", vec![layer("Audio twice", 0.0, None)]),
        // Two layers end to end.
        composite("sequential", vec![layer("Audio 10 min", 0.0, None), layer("Audio 20 min", 0.0, None)]),
        // A later layer that takes audio over as the earlier block ends, or after it has stopped.
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 1200.0, None)]),
        composite("override", vec![layer("Audio first 5 min", 0.0, None), layer("Audio 10 min", 600.0, None)]),
    ] {
        assert_eq!(compiled(&lib, &c), Ok(vec![]), "{c}");
        assert!(warnings(&lib, &c).is_empty(), "{c}");
    }
}

// @verifies REQ-NPPS-71#c
#[test]
fn the_compiler_returns_exactly_the_warnings_the_validator_reports() {
    let lib = library();
    let cases = [
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("Audio 20 min", 0.0, Some(1200.0))]),
        composite("merge", vec![layer("Audio 10 min", 0.0, Some(900.0))]),
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(299.0))]),
        composite("merge", vec![layer("Audio first 5 min", 0.0, Some(300.0))]),
        composite("merge", vec![layer("Audio twice", 0.0, Some(500.0))]),
        composite("merge", vec![layer("Audio cycles", 0.0, Some(900.0))]),
        composite("sequential", vec![layer("Audio 20 min", 0.0, Some(600.0)), layer("Audio 10 min", 0.0, Some(300.0))]),
        composite("sequential", vec![layer("Audio 10 min", 0.0, None), layer("Audio 20 min", 0.0, None)]),
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("Audio 10 min", 600.0, None)]),
        composite("override", vec![layer("Audio late", 0.0, None), layer("Audio 10 min", 300.0, None)]),
        composite("override", vec![layer("Audio 20 min", 0.0, Some(900.0)), layer("Audio 10 min", 600.0, Some(300.0))]),
        composite("override", vec![layer("Audio 20 min", 0.0, None), layer("TMS 10 min", 600.0, None)]),
    ];
    let mut keys: Vec<String> = Vec::new();
    for c in &cases {
        let from_compiler = compiled(&lib, c).unwrap_or_else(|e| panic!("{c}: {e}"));
        let from_validator: Vec<Value> = warnings(&lib, c).iter().map(|i| i["message"].clone()).collect();
        assert_eq!(from_compiler, from_validator, "{c}");
        keys.extend(from_compiler.iter().map(|m| m["key"].as_str().unwrap().to_string()));
    }
    for k in [SHORTER, LONGER, TAKES, BEFORE_START] {
        assert!(keys.iter().any(|x| x == k), "the cases hold {k}");
    }
    assert_eq!(keys.len(), 13, "{keys:?}");
}

/// The shipped library: its protocols, its composites, and its zones.
fn shipped() -> (Vec<Value>, Vec<Value>, HashMap<String, Vec<u32>>) {
    let dir = concat!(env!("CARGO_MANIFEST_DIR"), "/../../protocols/predefined");
    let (mut protocols, mut composites, mut zones) = (Vec::new(), Vec::new(), HashMap::new());
    for e in std::fs::read_dir(dir).unwrap() {
        let path = e.unwrap().path();
        if path.extension().and_then(|x| x.to_str()) != Some("npps") {
            continue;
        }
        let f = parse_file(&std::fs::read_to_string(&path).unwrap()).unwrap();
        for z in &f.zones {
            let sockets = z["socketsByVersion"]["1"].as_array().unwrap().iter().map(|s| s.as_u64().unwrap() as u32).collect();
            zones.insert(z["name"].as_str().unwrap().to_string(), sockets);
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

// @verifies REQ-NPPS-71#c
#[test]
fn the_four_shipped_composites_are_unchanged_and_warned_where_a_layer_is_shorter_than_its_protocol() {
    let (protocols, composites, zones) = shipped();
    assert_eq!(composites.len(), 4);
    let by_name = |name: &str| composites.iter().find(|c| c["name"] == name).unwrap().clone();
    // Five layers run a protocol for less than its length, and nothing else differs.
    let expected = [
        ("Full Multi-Modal RCT", vec![json!(["1", "Vascular Baseline", "5m", "30m"]), json!(["4", "Alpha Calm", "10m", "20m"])]),
        ("Sleep Optimisation Stack", vec![json!(["2", "HRV Coherence Training", "10m", "20m"])]),
        ("Calm to Focus", vec![json!(["1", "Alpha Calm", "10m", "20m"])]),
        ("Sleep Wind-Down", vec![json!(["1", "Alpha Calm", "10m", "20m"])]),
    ];
    for (name, args) in expected {
        let c = by_name(name);
        let want: Vec<Value> = args.into_iter().map(|a| json!({ "key": SHORTER, "args": a })).collect();
        assert_eq!(warnings(&protocols, &c).iter().map(|i| i["message"].clone()).collect::<Vec<_>>(), want, "{name}");
        match name {
            // Signed, with the warnings the validator reports.
            "Sleep Optimisation Stack" | "Sleep Wind-Down" => assert_eq!(compiled_in(&protocols, &zones, &c), Ok(want), "{name}"),
            // Refused for its overlap, as before the ruling (tests/composite.rs).
            "Calm to Focus" => assert!(compiled_in(&protocols, &zones, &c).unwrap_err().contains("refused rather than summed or reduced"), "{name}"),
            // Refused for its continuous-wave PBM, as before the ruling (OI-NPPS-COMP-01 (a)).
            _ => assert!(compiled_in(&protocols, &zones, &c).unwrap_err().contains("exceeds firmware maximum of 25%"), "{name}"),
        }
    }
}

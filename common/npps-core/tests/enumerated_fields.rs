//! Every enumerated field holds one of the values the field table lists, or the protocol is refused (NP-NPPS-REF-001
//! REQ-NPPS-49; the principal, 2026-12-09).
//!
//! Before, a value nothing listed was given a default without a word, by the core (EEG channels became all eight, a TMS
//! target DLPFC_L, a TMS protocol rTMS, a clinical tACS waveform a triangle, an HD-tDCS montage the 4x1 ring, a BES
//! `triangular` a sine) and by the Kotlin parser before the core saw it. These tests read the lists out of
//! common/npps/fields.json, so a field that gains a list is covered without a new test.

use neurone_npps_core::api::{compile_json, parse_json};
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";

fn table() -> Value {
    let path = format!("{}/../npps/fields.json", env!("CARGO_MANIFEST_DIR"));
    serde_json::from_str(&std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{path}: {e}"))).unwrap()
}

/// Every (modality, field) with a `values` list.
fn enumerated(t: &Value) -> Vec<(String, Value)> {
    let mut out = Vec::new();
    for (m, spec) in t["modalities"].as_object().unwrap() {
        for f in spec["fields"].as_array().unwrap() {
            if f.get("values").is_some() {
                out.push((m.clone(), f.clone()));
            }
        }
    }
    out
}

/// A block with its required fields only, as common/lib/nppsFieldTable.test.ts builds it, plus `extra`.
fn block(t: &Value, ty: &str, extra: &str) -> String {
    let mut lines = Vec::new();
    for f in t["modalities"][ty]["fields"].as_array().unwrap() {
        match f["kind"].as_str().unwrap() {
            "wavelength" => lines.push("wavelength: \"808nm\"".to_string()),
            "quantity" => lines.push(format!("{}: 30{}", f["short"].as_str().unwrap(), f["unit"].as_str().unwrap())),
            "number" if f["required"] == true => lines.push(format!("{}: {}", f["key"].as_str().unwrap(), f["default"])),
            _ => {}
        }
    }
    lines.push(extra.to_string());
    format!("protocol \"T\" {{\n    duration: 10m\n    {ty} {{\n        {}\n    }}\n}}\n", lines.join("\n        "))
}

fn params_of(parsed: &str) -> Value {
    let v: Value = serde_json::from_str(parsed).unwrap();
    v["entries"][0]["protocol"]["modalities"][0]["params"].clone()
}

fn compile(ty: &str, params: Value) -> Result<Vec<u8>, String> {
    let req = json!({
        "def": { "timingMode": { "type": "duration", "seconds": 600 },
                 "modalities": [{ "type": ty, "params": params, "interval": { "intervalOnSeconds": 0 } }] },
        "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": UUID,
    });
    compile_json(&req.to_string())
}

// @verifies REQ-NPPS-49#a
#[test]
fn every_listed_value_parses_and_any_other_is_refused_by_the_parser() {
    let t = table();
    let fields = enumerated(&t);
    assert!(fields.len() >= 16, "the table lists the enumerated fields ({} found)", fields.len());
    for (ty, f) in &fields {
        let key = f["key"].as_str().unwrap();
        let json_name = f["json"].as_str().unwrap();
        for v in f["values"].as_array().unwrap() {
            let v = v.as_str().unwrap();
            let text = block(&t, ty, &format!("{key}: \"{v}\""));
            let parsed = parse_json(&text).unwrap_or_else(|e| panic!("{ty} {key}: \"{v}\" must parse: {e}\n{text}"));
            let got = &params_of(&parsed)[json_name];
            // `noise: none` is no noise, which the model carries as an absent noise type.
            let want = if (ty.as_str(), v) == ("audio_entrainment", "none") { Value::Null } else { json!(v) };
            assert_eq!(got, &want, "{ty} {key}: \"{v}\" reaches the model as written");
        }
        for bad in ["\"zzz\"", "3", "true"] {
            let text = block(&t, ty, &format!("{key}: {bad}"));
            let e = parse_json(&text).expect_err(&format!("{ty} {key}: {bad} must be refused"));
            assert!(e.contains(&format!("{ty}: {key} ")) && e.contains("refused, not given a default"), "{ty} {key}: {bad}: {e}");
        }
        // Absent, the field takes its default (an optional field stays absent).
        let parsed = parse_json(&block(&t, ty, "")).unwrap_or_else(|e| panic!("{ty} with no {key} must parse: {e}"));
        let got = &params_of(&parsed)[json_name];
        match f.get("default") {
            Some(d) => assert_eq!(got, d, "{ty}: an absent {key} is its default"),
            None => assert!(got.is_null(), "{ty}: an absent optional {key} stays absent"),
        }
    }
}

// @verifies REQ-NPPS-49#b
#[test]
fn a_value_the_list_lacks_is_refused_by_the_compiler_when_it_arrives_as_json() {
    let t = table();
    for (ty, f) in enumerated(&t) {
        let key = f["key"].as_str().unwrap();
        let mut p = params_of(&parse_json(&block(&t, &ty, "")).unwrap());
        p[f["json"].as_str().unwrap()] = json!("zzz");
        let e = compile(&ty, p).expect_err(&format!("{ty} {key} 'zzz' must be refused"));
        assert!(e.contains(&format!("{ty}: {key} 'zzz' is not ")), "{ty} {key}: {e}");
    }
}

/// The parameter block of the first command.
fn first_params(blob: &[u8]) -> Vec<u8> {
    const HEADER: usize = 68 + 39 + 16;
    let len = u16::from_le_bytes([blob[HEADER + 10], blob[HEADER + 11]]) as usize;
    let target = blob[HEADER + 13] as usize;
    blob[HEADER + 14 + target..HEADER + 14 + target + len].to_vec()
}

fn hub(name: &str) -> u8 {
    let path = format!("{}/../../firmware/hub_control/include/np_hub_config.h", env!("CARGO_MANIFEST_DIR"));
    let text = std::fs::read_to_string(&path).unwrap();
    text.lines()
        .find_map(|l| {
            let mut w = l.split_whitespace();
            (w.next() == Some("#define") && w.next() == Some(name)).then(|| w.next().unwrap().trim_end_matches('U').parse().unwrap())
        })
        .unwrap_or_else(|| panic!("{name} is not in {path}"))
}

// @verifies REQ-NPPS-49#c
#[test]
fn a_listed_value_is_written_as_itself_or_refused_never_written_as_another() {
    // BES/tACS: the driver has no triangle; it used to run as a sine.
    let e = compile("bes_tacs", json!({ "frequencyHz": 10, "intensityMilliamps": 0.5, "waveform": "triangular" })).expect_err("refused");
    assert!(e.contains("waveform 'triangular' cannot be delivered") && e.contains("not run as a sine"), "{e}");
    // Clinical tACS: triangular is the triangle by name, and an absent waveform is the field's default, a sine, where both
    // fell through to the triangle.
    let clin = |w: Option<&str>| {
        let mut p = json!({ "frequencyHz": 10, "intensityMilliamps": 1.0, "channelCount": 4 });
        if let Some(w) = w {
            p["waveform"] = json!(w);
        }
        first_params(&compile("clinical_tacs", p).unwrap_or_else(|e| panic!("{w:?}: {e}")))[9]
    };
    assert_eq!(clin(Some("triangular")), hub("NP_CLIN_TACS_WAVE_TRIANGLE"));
    assert_eq!(clin(Some("square")), hub("NP_CLIN_TACS_WAVE_BIPHASIC_SQUARE"));
    assert_eq!(clin(None), hub("NP_CLIN_TACS_WAVE_SINE"), "absent is the table's default, sinusoidal");
    // EEG: `rear` named no electrode group and compiled to all eight; it is not a value, and a custom electrode the
    // headset lacks is refused where it was dropped from the mask.
    let e = parse_json(&block(&table(), "eeg_neurofeedback", "channels: rear")).expect_err("rear is refused");
    assert!(e.contains("channels 'rear' is not all, front, central or custom"), "{e}");
    let e = compile(
        "eeg_neurofeedback",
        json!({ "band": "alpha", "channels": "custom", "customChannels": ["Cz", "P3"], "closedLoopEnabled": true }),
    )
    .expect_err("Cz is not a headset electrode");
    assert!(e.contains("custom channel \"Cz\" is not one of the headset's electrodes"), "{e}");
    // `custom` naming no electrodes compiled to all eight; it is refused, and naming some reads exactly those.
    for list in [None, Some(json!([]))] {
        let mut p = json!({ "band": "alpha", "channels": "custom", "closedLoopEnabled": true });
        if let Some(l) = &list {
            p["customChannels"] = l.clone();
        }
        let e = compile("eeg_neurofeedback", p).expect_err("custom with no electrodes");
        assert!(e.contains("channels 'custom' names no electrodes"), "{list:?}: {e}");
    }
    let ok = compile(
        "eeg_neurofeedback",
        json!({ "band": "alpha", "channels": "custom", "customChannels": ["Fp1", "P4"], "closedLoopEnabled": true }),
    )
    .expect("Fp1 and P4 are headset electrodes");
    assert_eq!(first_params(&ok)[0], 0b1000_0001, "Fp1 is bit 0 and P4 bit 7");
}

// @verifies REQ-NPPS-49#c
#[test]
fn a_tms_block_that_states_no_protocol_is_written_as_rtms_in_every_byte() {
    // The protocol byte took the field's default, rTMS, but the timing read the field itself, so a block that stated none
    // was written with the rTMS byte and theta-burst timing: a 200 ms interval and a 50 Hz burst.
    let tms = |protocol: Option<&str>| {
        let mut p = json!({ "frequencyHz": 1, "intensityPercentMT": 100, "target": "M1_R", "pulseCount": 600 });
        if let Some(x) = protocol {
            p["tmsProtocol"] = json!(x);
        }
        first_params(&compile("tms", p).unwrap_or_else(|e| panic!("{protocol:?}: {e}")))
    };
    let interval = |b: &[u8]| u16::from_le_bytes([b[11], b[12]]);
    let absent = tms(None);
    assert_eq!(absent, tms(Some("rTMS")), "absent is the table's default, rTMS, in every byte");
    assert_eq!((absent[0], interval(&absent), absent[13]), (hub("NP_TMS_PROTO_RTMS"), 1000, 0), "one period at 1 Hz, no burst");
    let tbs = tms(Some("TBS"));
    assert_eq!((tbs[0], interval(&tbs), tbs[13]), (hub("NP_TMS_PROTO_TBS"), 200, 50));
}

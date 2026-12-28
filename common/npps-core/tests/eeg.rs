//! The apps' surface over the EEG signal code (`api::EegLive`, `api::eeg_json`; NP-SIM-FW-001 §39.5 to §39.8). The arithmetic is
//! tested in `common/npps-channel/tests/`; here, that an app gets it. The signals are made by a formula; none is a person's.

use neurone_npps_core::api::{eeg_json, EegLive};
use neurone_npps_core::eeg_message::{self, Description, Loose, Site, Source, CHANNELS, DESCRIPTION_LEN};
use serde_json::{json, Value};
use std::f64::consts::PI;

fn description(gain: u8) -> [u8; DESCRIPTION_LEN] {
    let sites = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(|n| Site::new(n).unwrap());
    Description::new(4_500_000, gain, 500, Site::new("FCz").unwrap(), sites).unwrap().write()
}

fn message(first: u32, source: Source, contact: Option<Loose>, count: usize) -> Vec<u8> {
    let mut out = [0; 512];
    let n = eeg_message::write(first, source, contact, &vec![[1000; CHANNELS]; count], &mut out).unwrap();
    out[..n].to_vec()
}

fn live(gain: u8) -> EegLive {
    let mut live = EegLive::new(r#"{"mainsHz":60}"#).unwrap();
    live.description(&description(gain)).unwrap();
    live
}

fn read(live: &mut EegLive, plain: &[u8]) -> Value {
    serde_json::from_str(&live.message(plain).unwrap()).unwrap()
}

// @verifies REQ-SIMFW-46#a,c REQ-SIMFW-48#b
#[test]
fn a_screen_gets_the_scale_the_names_and_the_filters_and_no_trace_before_them() {
    let mut live = EegLive::new(r#"{"mainsHz":60}"#).unwrap();
    assert!(live.message(&message(0, Source::Electrodes, None, 5)).unwrap_err().contains("no scale"));
    let d: Value = serde_json::from_str(&live.description(&description(24)).unwrap()).unwrap();
    assert_eq!(
        d,
        json!({ "referenceMicrovolts": 4_500_000, "gain": 24, "rateHz": 500, "reference": "FCz",
                "channels": ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"],
                "filters": { "driftHz": 0.5, "topHz": null, "mainsHz": 60.0, "notchWidthHz": 4.0, "settlingSamples": 917 } })
    );
    assert!(live.message(&message(0, Source::Electrodes, None, 5)).is_ok());
    assert!(EegLive::new(r#"{"mainsHz":55}"#).is_err());
    assert!(EegLive::new(r#"{"mainsHz":60,"showing":1}"#).is_err());
}

// @verifies REQ-SIMFW-46#d
#[test]
fn a_description_that_changes_during_a_session_is_refused() {
    let mut live = live(24);
    let first = read(&mut live, &message(0, Source::Electrodes, None, 5));
    assert!(live.description(&description(12)).unwrap_err().contains("changed"));
    assert!(live.description(&description(24)).is_ok());
    // The one it had is still in force, and so is its place in the signal.
    assert_eq!(read(&mut live, &message(5, Source::Electrodes, None, 5))["gap"], Value::Null);
    assert_eq!(first["microvolts"].as_array().unwrap().len(), 5);
}

// @verifies REQ-SIMFW-47#a,d REQ-SIMFW-48#c
#[test]
fn a_message_gives_its_trace_its_gap_its_source_and_its_loose_electrodes() {
    let mut live = live(24);
    let m = read(&mut live, &message(0, Source::Electrodes, Some(Loose(0b10_0000_0100)), 17));
    assert_eq!((&m["source"], &m["loose"], &m["gap"], &m["settling"]), (&json!("electrodes"), &json!([2, 9]), &Value::Null, &json!(17)));
    assert_eq!(m["checks"], json!([null, null, null, null, null, null, null, null, null]));
    let m = read(&mut live, &message(30, Source::Electrodes, None, 3));
    assert_eq!((&m["first"], &m["gap"], &m["loose"]), (&json!(30), &json!({ "first": 17, "missing": 13 }), &Value::Null));
    assert_eq!(m["microvolts"].as_array().unwrap().len(), 3);
    assert!(live.message(&message(30, Source::Electrodes, None, 3)).is_err());
    // Long enough to settle and be judged: a steady level is a flat channel. Then another source: everything starts again.
    for i in 0..100 {
        live.message(&message(33 + 17 * i, Source::Electrodes, None, 17)).unwrap();
    }
    let m = read(&mut live, &message(1733, Source::Electrodes, None, 17));
    assert_eq!((&m["settling"], &m["checks"][8]), (&json!(0), &json!("flat")));
    let m = read(&mut live, &message(1750, Source::TestSignal, None, 17));
    assert_eq!((&m["source"], &m["settling"], &m["checks"][8]), (&json!("testSignal"), &json!(17), &Value::Null));
}

// @verifies REQ-SIMFW-50#a,b,c
#[test]
fn an_app_gets_the_contact_word_or_none() {
    // The sine part of 6 nA switched at 16 samples a cycle, through `kohm`, as the converter's filter leaves it.
    let wave = |kohm: f64| -> Vec<f64> {
        let x = PI / 16.0;
        (0..512).map(|n| 4.0 / PI * (x.sin() / x).powi(3) * 6.0 * kohm * (2.0 * PI * n as f64 / 16.0).sin()).collect()
    };
    let ask = |kohm: f64, current: Value| {
        let req = json!({ "op": "contact", "microvolts": wave(kohm), "samplesPerCycle": 16, "overloadMicrovolts": 150_000, "beforeKohm": 99.8, "current": current });
        serde_json::from_str::<Value>(&eeg_json(&req.to_string()).unwrap()).unwrap()["contact"].clone()
    };
    let measured = json!({ "microvolts": wave(99.8), "kohm": 99.8, "tolerance": 0.01 });
    assert_eq!([104.8, 119.8, 1000.0].map(|k| ask(k, measured.clone())), [json!("goodEnough"), json!("goodEnough"), json!("poor")]);
    assert_eq!(ask(99.8, json!({ "nanoamps": 6, "tolerance": 0.2 })), json!("goodEnough"));
    assert_eq!(ask(0.0, json!({ "nanoamps": 6, "tolerance": 0.2 })), Value::Null);
    assert_eq!(ask(104.8, json!({ "microvolts": wave(0.0), "kohm": 99.8, "tolerance": 0.01 })), Value::Null);
}

// @verifies REQ-SIMFW-51#a
#[test]
fn an_app_gets_the_eyes_closed_figures() {
    let sine: Vec<f64> = (0..1000).map(|n| 20.0 * (2.0 * PI * 10.0 * n as f64 / 500.0).sin()).collect();
    let v: Value = serde_json::from_str(&eeg_json(&json!({ "op": "eyesClosedCheck", "microvolts": sine, "rateHz": 500 }).to_string()).unwrap()).unwrap();
    assert!((v["band"].as_f64().unwrap() - 40.0).abs() < 1e-6 && v["seconds"] == 2);
    assert_eq!(eeg_json(r#"{"op":"eyesClosedCheck","microvolts":[],"rateHz":500}"#).unwrap(), "null");
}

/// A refusal reaches a log, and what was sent is the wearer's.
// @verifies REQ-SIMFW-48#e
#[test]
fn a_bad_request_is_refused_and_the_refusal_repeats_nothing_of_it() {
    for bad in [
        "31.4159",
        r#"31.4159 not json"#,
        r#"{"op":"31.4159"}"#,
        r#"{"op":"eyesClosedCheck","microvolts":[31.4159],"rateHz":3}"#,
        r#"{"op":"eyesClosedCheck","microvolts":[1e300,31.4159],"rateHz":500}"#,
        r#"{"op":"eyesClosedCheck","microvolts":["31.4159"],"rateHz":500}"#,
        r#"{"op":"contact","microvolts":[31.4159],"samplesPerCycle":16,"overloadMicrovolts":1,"beforeKohm":1,"current":{"nanoamps":6,"tolerance":0.2}}"#,
        r#"{"op":"contact","microvolts":[31.4159],"samplesPerCycle":2,"overloadMicrovolts":1,"beforeKohm":1,"current":{"nanoamps":6,"tolerance":0.2}}"#,
    ] {
        assert!(!eeg_json(bad).unwrap_err().contains("31.4159"), "{bad}");
    }
}

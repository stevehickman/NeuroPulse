//! The checks the core adds to the web validator's (OI-NPPS-CORE-01): what the iOS and Android validators
//! checked and the web one did not. A shared validator that only had the web's checks would have weakened
//! the apps that had more, so it has all of them. Each test names the iOS behaviour it holds.

use neurone_npps_core::api::validate_json;
use serde_json::{json, Value};

fn run(def: Value, limits: Value, extra: Value) -> Vec<Value> {
    let mut req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": limits });
    for (k, v) in extra.as_object().cloned().unwrap_or_default() {
        req[k] = v;
    }
    let out: Value = serde_json::from_str(&validate_json(&req.to_string()).unwrap()).unwrap();
    out["issues"].as_array().unwrap().clone()
}

fn block(kind: &str, params: Value, interval: Value) -> Value {
    json!({ "type": kind, "enabled": true, "params": params, "interval": interval })
}

fn proto(seconds: f64, modalities: Vec<Value>) -> Value {
    json!({ "name": "P", "timingMode": { "type": "duration", "seconds": seconds }, "modalities": modalities })
}

fn keys(issues: &[Value]) -> Vec<String> {
    issues.iter().map(|i| i["message"]["key"].as_str().unwrap_or("").to_string()).collect()
}

fn find<'a>(issues: &'a [Value], key: &str) -> &'a Value {
    issues.iter().find(|i| i["message"]["key"] == key).unwrap_or_else(|| panic!("no {key} in {:?}", keys(issues)))
}

const CONT: fn() -> Value = || json!({ "intervalOnSeconds": 0, "intervalOffSeconds": 0 });

// @verifies REQ-NPPS-22
#[test]
fn a_zero_or_negative_duration_is_an_error_not_a_short_session_warning() {
    for d in [0.0, -5.0] {
        let i = run(proto(d, vec![block("qeeg_21ch", json!({}), CONT())]), json!({}), json!({}));
        assert_eq!(find(&i, "VALIDATE_MSG_GENERAL_DURATION_3")["severity"], "error");
        assert!(!keys(&i).contains(&"VALIDATE_MSG_GENERAL_DURATION".to_string()), "no short-session warning as well");
    }
    let short = run(proto(30.0, vec![block("qeeg_21ch", json!({}), CONT())]), json!({}), json!({}));
    assert_eq!(find(&short, "VALIDATE_MSG_GENERAL_DURATION")["severity"], "warning");
}

// @verifies REQ-NPPS-23#b
#[test]
fn a_cervical_vns_intensity_over_the_hardware_maximum_is_an_error_that_names_the_maximum() {
    let i = run(
        proto(600.0, vec![block("cervical_vns", json!({ "intensityMilliamps": 3, "frequencyHz": 10 }), CONT())]),
        json!({}),
        json!({}),
    );
    let e = find(&i, "VALIDATE_MSG_CERVICAL_VNS_INTENSITYMILLIAMPS");
    assert_eq!(e["severity"], "error");
    assert_eq!(e["message"]["args"], json!(["3", "2"]), "the entered value, then the 2 mA maximum");
    assert_eq!(e["limitValueDescription"], "2 mA");
}

/// The messages `key` gives for `params` on a `kind` block, as (key, args) pairs, other checks set aside.
fn range_issue(kind: &str, params: Value, key: &str) -> Option<Value> {
    let i = run(proto(600.0, vec![block(kind, params, CONT())]), json!({}), json!({}));
    i.into_iter().find(|x| x["message"]["key"] == key)
}

// @verifies REQ-NPPS-23#a
#[test]
fn a_frequency_range_with_no_documented_reason_is_a_default_and_refuses_nothing() {
    // UC-082 (the principal, 2026-11-20): the PBM, binaural beat, isochronic tone, TMS and clinical tACS ranges had no
    // source, so a value outside the old range is not an error. The compiler still refuses what the descriptor cannot
    // carry; that is a different, mechanical reason.
    let none = |kind: &str, p: Value, key: &str| range_issue(kind, p, key).is_none();
    for kind in ["pbm_transcranial", "pbm_intranasal", "pbm_deep_1170nm"] {
        for freq in [0.2, 150.0, 0.0, 40.0] {
            assert!(none(kind, json!({ "frequencyHz": freq }), "VALIDATE_MSG_PBM_FREQUENCYHZ"), "{kind} {freq} Hz");
        }
    }
    for freq in [0.5, 51.0, 400.0] {
        assert!(none("tms", json!({ "frequencyHz": freq }), "VALIDATE_MSG_TMS_FREQUENCYHZ"), "tms {freq} Hz");
    }
    for freq in [0.4, 101.0, 500.0] {
        assert!(none("clinical_tacs", json!({ "frequencyHz": freq, "channelCount": 4 }), "VALIDATE_MSG_CLINICAL_TACS_FREQUENCYHZ"), "clinical tACS {freq} Hz");
    }
    for (field, key) in [
        ("binauralBeatsHz", "VALIDATE_MSG_AUDIO_ENTRAINMENT_BINAURALBEATSHZ_RANGE"),
        ("isochronicTonesHz", "VALIDATE_MSG_AUDIO_ENTRAINMENT_ISOCHRONICTONESHZ_RANGE"),
    ] {
        for freq in [0.1, 120.0] {
            assert!(none("audio_entrainment", json!({ field: freq, "volumeDb": 60 }), key), "{field} {freq}");
        }
    }
}

// @verifies REQ-NPPS-23#a,b
#[test]
fn a_breathing_rate_outside_four_and_a_half_to_seven_is_an_error_that_names_the_range() {
    // Steffen et al. 2017: resonance-frequency breathing lies typically between 4.5 and 7.0 breaths/min.
    let key = "VALIDATE_MSG_VNS_HRV_BREATHINGRATE";
    let p = |r: f64| json!({ "frequencyHz": 10, "intensityMilliamps": 1, "resonanceBreathingRate": r, "hrvProtocol": "standalone" });
    for bad in [4.0, 8.0] {
        let e = range_issue("vns_hrv", p(bad), key).expect("refused");
        assert_eq!(e["message"]["args"], json!([format!("{}", bad), "4.5", "7"]));
    }
    for ok in [4.5, 6.0, 7.0] {
        assert!(range_issue("vns_hrv", p(ok), key).is_none());
    }
}

// @verifies REQ-NPPS-23#a,b
#[test]
fn a_negative_bes_intensity_is_an_error_that_names_the_range() {
    let key = "VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS_NEGATIVE";
    let e = range_issue("bes_tacs", json!({ "intensityMilliamps": -0.5, "frequencyHz": 10 }), key).expect("refused");
    assert_eq!(e["message"]["args"], json!(["-0.5", "1"]));
    assert!(range_issue("bes_tacs", json!({ "intensityMilliamps": 0, "frequencyHz": 10 }), key).is_none(), "0 is the bottom of 0–1 mA");
}

// @verifies REQ-NPPS-02
#[test]
fn a_cw_block_with_a_duty_other_than_100_contradicts_itself() {
    let i = run(
        proto(600.0, vec![block("pbm_intranasal", json!({ "wavelength": "660nm", "irradianceMWcm2": 25, "frequencyHz": 0, "dutyCyclePercent": 50 }), CONT())]),
        json!({}),
        json!({}),
    );
    let cw = find(&i, "VALIDATE_MSG_PBM_CW_DUTY");
    assert_eq!(cw["severity"], "error");
    assert_eq!(cw["message"]["args"], json!(["50"]));
    assert_eq!(cw["limitValueDescription"], "100%");
}

// @verifies REQ-NPPS-14
#[test]
fn a_pbm_session_dose_over_the_configured_ceiling_is_an_error() {
    // 100 mW/cm² at 25 % duty for 1000 s = 25 J/cm²; the ceiling is 20.
    let i = run(
        proto(1000.0, vec![block("pbm_transcranial", json!({ "wavelength": "808nm", "irradianceMWcm2": 100, "frequencyHz": 40, "dutyCyclePercent": 25, "zones": "clinician_selected" }), CONT())]),
        json!({ "level": "global", "pbmTranscranial": { "maxSessionDoseJCm2": 20 } }),
        json!({}),
    );
    let d = find(&i, "VALIDATE_MSG_PBM_SESSION_DOSE");
    assert_eq!(d["message"]["args"], json!(["25.0", "20.0"]));
    // CW counts the whole irradiance: 100 mW/cm² for 250 s = 25 J/cm².
    let cw = run(
        proto(250.0, vec![block("pbm_transcranial", json!({ "wavelength": "808nm", "irradianceMWcm2": 100, "frequencyHz": 0, "dutyCyclePercent": 100, "zones": "clinician_selected" }), CONT())]),
        json!({ "level": "global", "pbmTranscranial": { "maxSessionDoseJCm2": 20 } }),
        json!({}),
    );
    assert_eq!(find(&cw, "VALIDATE_MSG_PBM_SESSION_DOSE")["message"]["args"], json!(["25.0", "20.0"]));
}

// @verifies REQ-NPPS-62
#[test]
fn a_session_duration_limit_is_checked_against_the_whole_session_of_each_modality() {
    // OI-HLIM-16 (1): it was compared with one on-interval, so a continuous block was never checked and short bursts passed
    // in a session of any length. It is the run time of the whole session the compiler would sign.
    let cases = [
        ("pbm_intranasal", json!({ "wavelength": "660nm", "irradianceMWcm2": 5, "frequencyHz": 10, "dutyCyclePercent": 10 }), "pbmIntranasal", "VALIDATE_MSG_GENERAL_SESSIONDURATION_8"),
        ("bes_tacs", json!({ "frequencyHz": 10, "intensityMilliamps": 0.5, "waveform": "square" }), "besTacs", "VALIDATE_MSG_GENERAL_SESSIONDURATION_7"),
        ("tdcs", json!({ "intensityMilliamps": 1, "electrodePairs": [["a", "b"]], "rampSeconds": 30 }), "tdcs", "VALIDATE_MSG_GENERAL_SESSIONDURATION_6"),
        ("vns_hrv", json!({ "frequencyHz": 10, "intensityMilliamps": 1, "hrvProtocol": "standalone", "resonanceBreathingRate": 6 }), "vnsHrv", "VALIDATE_MSG_GENERAL_SESSIONDURATION_5"),
        ("pbm_deep_1170nm", json!({ "intensityMWcm2": 100, "frequencyHz": 40, "dutyCyclePercent": 25 }), "pbmDeep1170nm", "VALIDATE_MSG_GENERAL_SESSIONDURATION_4"),
        ("clinical_tacs", json!({ "frequencyHz": 10, "intensityMilliamps": 1, "channelCount": 4, "waveform": "square" }), "clinicalTacs", "VALIDATE_MSG_GENERAL_SESSIONDURATION_3"),
        ("hd_tdcs", json!({ "target": "dlpfc", "montage": "ring4", "intensityMilliamps": 1 }), "hdTdcs", "VALIDATE_MSG_GENERAL_SESSIONDURATION_2"),
        ("cervical_vns", json!({ "frequencyHz": 10, "intensityMilliamps": 1 }), "cervicalVns", "VALIDATE_MSG_GENERAL_SESSIONDURATION"),
    ];
    let bursts = json!({ "intervalOnSeconds": 120, "intervalOffSeconds": 60 });
    for (kind, params, prop, key) in cases {
        let limits = json!({ "level": "helmet", prop: { "maxSessionDurationSeconds": 300 } });
        // A continuous block in a 20-minute session: the session is what is limited.
        let cont = run(proto(1200.0, vec![block(kind, params.clone(), CONT())]), limits.clone(), json!({}));
        let d = find(&cont, key);
        assert_eq!(d["message"]["args"], json!(["20m", "5m"]), "{kind}: continuous");
        assert_eq!(d["limitSource"], "helmet", "{kind}: attributed to the level the limits resolved at");
        assert_eq!(d["severity"], "error", "{kind}");
        // Bursts shorter than the limit, in a session longer than it, are over it too.
        let short = run(proto(1200.0, vec![block(kind, params.clone(), bursts.clone())]), limits.clone(), json!({}));
        assert_eq!(find(&short, key)["message"]["args"], json!(["20m", "5m"]), "{kind}: bursts");
        // Exactly at the limit is inside it.
        let at = run(proto(300.0, vec![block(kind, params.clone(), CONT())]), limits.clone(), json!({}));
        assert!(!keys(&at).contains(&key.to_string()), "{kind}: at the limit");
        // An interval_count session is measured to the end of its last on-interval: 3 cycles of 120 s on and 60 s off end
        // at 480 s; one cycle ends at 120 s.
        let counted = |count: f64| {
            let def = json!({ "name": "P", "timingMode": { "type": "interval_count", "count": count },
                              "modalities": [block(kind, params.clone(), bursts.clone())] });
            run(def, limits.clone(), json!({}))
        };
        assert_eq!(find(&counted(3.0), key)["message"]["args"], json!(["8m", "5m"]), "{kind}: interval_count");
        assert!(!keys(&counted(1.0)).contains(&key.to_string()), "{kind}: one cycle is inside");
        // No limit set, nothing checked.
        let none = run(proto(1200.0, vec![block(kind, params, CONT())]), json!({}), json!({}));
        assert!(!keys(&none).contains(&key.to_string()), "{kind}: no limit");
    }
}

// @verifies REQ-NPPS-04
#[test]
fn tms_above_120_percent_mt_warns() {
    let i = run(
        proto(600.0, vec![block("tms", json!({ "tmsProtocol": "rtms_10hz", "frequencyHz": 10, "intensityPercentMT": 130, "target": "dlpfc", "pulseCount": 100 }), CONT())]),
        json!({}),
        json!({}),
    );
    let w = find(&i, "VALIDATE_MSG_GENERAL_INTENSITYPERCENTMT");
    assert_eq!((w["severity"].as_str(), w["message"]["args"].clone()), (Some("warning"), json!(["130"])));
}

// @verifies REQ-NPPS-04
#[test]
fn cervical_vns_checks_its_frequency_range_and_always_states_the_interlock() {
    let cv = |f: f64| run(proto(600.0, vec![block("cervical_vns", json!({ "frequencyHz": f, "intensityMilliamps": 1 }), CONT())]), json!({}), json!({}));
    let bad = cv(40.0);
    assert_eq!(find(&bad, "VALIDATE_MSG_GENERAL_FREQUENCYHZ_2")["message"]["args"], json!(["40 Hz", "1", "25"]));
    let fine = cv(10.0);
    assert!(!keys(&fine).contains(&"VALIDATE_MSG_GENERAL_FREQUENCYHZ_2".to_string()));
    for i in [&bad, &fine] {
        let w = find(i, "VALIDATE_MSG_GENERAL_CARDIACINTERLOCK");
        assert_eq!((w["severity"].as_str(), w["parameterKey"].as_str()), (Some("warning"), Some("cardiacInterlock")));
    }
}

// @verifies REQ-NPPS-04
#[test]
fn a_vibrotactile_model_off_40_hz_warns_and_a_file_that_cannot_say_so_does_not() {
    let vib = |extra: Value| {
        let mut p = json!({ "intensityG": 0.9, "syncToAudio": false, "syncToVisual": false });
        for (k, v) in extra.as_object().cloned().unwrap_or_default() {
            p[k] = v;
        }
        run(proto(600.0, vec![block("vibrotactile_40hz", p, CONT())]), json!({}), json!({}))
    };
    assert_eq!(find(&vib(json!({ "frequencyHz": 45 })), "VALIDATE_MSG_GENERAL_FREQUENCYHZ")["message"]["args"], json!(["45 Hz"]));
    assert!(!keys(&vib(json!({ "frequencyHz": 40.3 }))).contains(&"VALIDATE_MSG_GENERAL_FREQUENCYHZ".to_string()), "inside ±0.5");
    assert!(!keys(&vib(json!({}))).contains(&"VALIDATE_MSG_GENERAL_FREQUENCYHZ".to_string()), "no frequency stated");
}

// @verifies REQ-NPPS-14
#[test]
fn deep_pbm_above_its_own_ceiling_is_a_hardware_error() {
    let i = run(
        proto(600.0, vec![block("pbm_deep_1170nm", json!({ "intensityMWcm2": 1500.7, "frequencyHz": 0, "dutyCyclePercent": 100 }), CONT())]),
        json!({}),
        json!({}),
    );
    let e = find(&i, "VALIDATE_MSG_GENERAL_INTENSITYMWCM2_2");
    assert_eq!((e["limitSource"].as_str(), e["message"]["args"].clone()), (Some("hardware"), json!(["1500", "1000"])));
}

// @verifies REQ-NPPS-04
#[test]
fn a_named_zone_is_checked_against_the_namespace_when_one_is_given() {
    let pbm = |refs: Value| proto(600.0, vec![block("pbm_transcranial", json!({ "wavelength": "808nm", "irradianceMWcm2": 100, "frequencyHz": 40, "dutyCyclePercent": 25, "zones": "named", "zoneRefs": refs }), CONT())]);
    let zones = json!({ "zones": { "Frontal": [1, 2], "Empty": [] } });
    let unknown = run(pbm(json!(["Nowhere"])), json!({}), zones.clone());
    assert_eq!(find(&unknown, "SOCKET_ERR_UNKNOWN_ZONE")["message"]["args"], json!(["Nowhere"]));
    let empty = run(pbm(json!(["Empty"])), json!({}), zones.clone());
    assert_eq!(find(&empty, "VALIDATE_MSG_GENERAL_TARGET_2")["message"]["args"], json!(["Empty"]));
    let fine = run(pbm(json!(["Frontal"])), json!({}), zones.clone());
    assert!(!keys(&fine).iter().any(|k| k == "SOCKET_ERR_UNKNOWN_ZONE" || k == "VALIDATE_MSG_GENERAL_TARGET_2"));
    // No namespace, no check: the web has none to give.
    let none = run(pbm(json!(["Nowhere"])), json!({}), json!({}));
    assert!(!keys(&none).contains(&"SOCKET_ERR_UNKNOWN_ZONE".to_string()));
    // clinician_selected is unresolvable by design.
    let sel = run(proto(600.0, vec![block("pbm_transcranial", json!({ "wavelength": "808nm", "irradianceMWcm2": 100, "frequencyHz": 40, "dutyCyclePercent": 25, "zones": "clinician_selected" }), CONT())]), json!({}), zones);
    assert!(!keys(&sel).contains(&"VALIDATE_MSG_GENERAL_TARGET_2".to_string()));
}

// @verifies REQ-NPPS-04
#[test]
fn each_limit_is_attributed_to_its_own_tier_when_a_source_map_says_so() {
    let p = proto(600.0, vec![block("bes_tacs", json!({ "frequencyHz": 30, "intensityMilliamps": 0.9, "waveform": "square" }), CONT())]);
    let limits = json!({ "level": "individual", "besTacs": { "maxFrequencyHz": 20, "maxIntensityMilliamps": 0.5 } });
    let map = json!({ "limitSources": { "besTacs": { "maxFrequencyHz": "global" } } });
    let i = run(p, limits, map);
    assert_eq!(find(&i, "VALIDATE_MSG_BES_TACS_FREQUENCYHZ_2")["limitSource"], "global", "from the map");
    assert_eq!(find(&i, "VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS_2")["limitSource"], "individual", "from the level");
}

// @verifies REQ-AUDIO-25
#[test]
fn a_planar_tone_above_1000_hz_is_a_validation_error_before_the_compiler_refuses_it() {
    let audio = |carrier: f64, extra: (&str, f64)| {
        let mut p = json!({ "carrierHz": carrier, "volumeDb": 60, "eegAdaptive": false, "boneConductionPacer": false });
        p[extra.0] = json!(extra.1);
        run(proto(600.0, vec![block("audio_entrainment", p, CONT())]), json!({}), json!({}))
    };
    let tone = |i: &[Value]| i.iter().find(|x| x["message"]["key"] == "VALIDATE_MSG_AUDIO_ENTRAINMENT_TONEHZ").cloned();
    // The carrier alone, and the carrier plus the beat or the pulse rate.
    for (carrier, field, rate) in [(1001.0, "binauralBeatsHz", 10.0), (990.0, "binauralBeatsHz", 10.001), (990.0, "isochronicTonesHz", 20.0), (10000.0, "isochronicTonesHz", 40.0)] {
        let issue = tone(&audio(carrier, (field, rate))).unwrap_or_else(|| panic!("{carrier} Hz + {rate} Hz must be an error"));
        assert_eq!(issue["severity"], "error");
        assert_eq!(issue["parameterKey"], "carrierHz");
    }
    // At the bound, in both modes, there is none. A noise block has no tone, so its carrier is not checked.
    assert!(tone(&audio(990.0, ("binauralBeatsHz", 10.0))).is_none());
    assert!(tone(&audio(960.0, ("isochronicTonesHz", 40.0))).is_none());
    assert!(tone(&audio(5000.0, ("noiseType", 0.0))).is_none());
}

// @verifies REQ-NPPS-33#a
#[test]
fn an_isochronic_rate_of_zero_is_a_validation_error_and_a_binaural_beat_of_zero_is_not() {
    // The principal, 2026-11-24 (OI-NPPS-AUDIO-01).
    let audio = |field: &str, rate: f64| {
        let mut p = json!({ "carrierHz": 440, "volumeDb": 60, "eegAdaptive": false, "boneConductionPacer": false });
        p[field] = json!(rate);
        run(proto(600.0, vec![block("audio_entrainment", p, CONT())]), json!({}), json!({}))
    };
    let zero = |i: &[Value]| i.iter().find(|x| x["message"]["key"] == "VALIDATE_MSG_AUDIO_ENTRAINMENT_ISOCHRONICTONESHZ_2").cloned();
    let issue = zero(&audio("isochronicTonesHz", 0.0)).expect("an isochronic rate of 0 Hz must be an error");
    assert_eq!(issue["severity"], "error");
    assert_eq!(issue["parameterKey"], "isochronicTonesHz");
    assert!(zero(&audio("isochronicTonesHz", 0.001)).is_none());
    assert!(zero(&audio("binauralBeatsHz", 0.0)).is_none());
}

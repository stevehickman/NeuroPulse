//! Hardware profiles (`hardware/profiles/hw-v<N>.json`): the hardware design constants of each helmet hardware version,
//! which no protocol states. The tDCS pad area is the first figure moved out of the grammar into a profile
//! (`NP-NPPS-REF-001` §4.5, `REQ-NPPS-05`): the compiler takes it from the profile of the version it compiles for, and a
//! protocol that states one is refused by the parser, the validator and the compiler alike.

use neurone_npps_core::api::{compile_json, parse_json, validate_json};
use neurone_npps_core::constants::hardware_profile::{for_version, PROFILES};
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";

fn tdcs(params: Value) -> Value {
    json!({ "timingMode": { "type": "duration", "seconds": 600 },
            "modalities": [{ "type": "tdcs", "params": params, "interval": { "intervalOnSeconds": 0 } }] })
}

fn compile(def: &Value, version: Option<u64>) -> Result<Vec<u8>, String> {
    let mut req = json!({ "def": def, "nowUnix": 1, "sessionUuidHex": UUID });
    if let Some(v) = version {
        req["hardwareVersion"] = json!(v);
    }
    compile_json(&req.to_string())
}

fn validate(def: &Value, version: Option<u64>) -> Result<Value, String> {
    let mut req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": {} });
    if let Some(v) = version {
        req["hardwareVersion"] = json!(v);
    }
    validate_json(&req.to_string()).map(|s| serde_json::from_str(&s).unwrap())
}

/// The tDCS params of a descriptor: anode site, cathode site, current µA (u16), ramp s (u16), pad area milli-cm² (u16).
/// Found by the current and ramp the case authors (1 mA, 30 s), which no header field of these cases repeats.
fn tdcs_area_mcm2(blob: &[u8]) -> u16 {
    let at = blob.windows(4).position(|w| w == [0xE8, 0x03, 0x1E, 0x00]).expect("the tDCS params are in the descriptor");
    u16::from_le_bytes([blob[at + 4], blob[at + 5]])
}

// @verifies REQ-NPPS-05
#[test]
fn the_descriptor_carries_the_pad_area_of_the_profile_it_was_compiled_for() {
    let def = tdcs(json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 }));
    let v1 = for_version(1).expect("hardware version 1 has a profile");
    // No version named: version 1, as the hub and the apps default (SWR-HV-07), and its profile's area.
    let blob = compile(&def, None).unwrap();
    assert_eq!(blob[64], 1, "stamped for version 1");
    assert_eq!(tdcs_area_mcm2(&blob) as f64, (v1.TES_PAD_AREA_CM2 * 1000.0).floor());
    // Every version with a profile compiles to its own profile's area, and is stamped with that version.
    for p in PROFILES {
        let blob = compile(&def, Some(p.hardware_version as u64)).unwrap();
        assert_eq!(blob[64], p.hardware_version);
        assert_eq!(tdcs_area_mcm2(&blob) as f64, (p.TES_PAD_AREA_CM2 * 1000.0).floor(), "version {}", p.hardware_version);
    }
}

// @verifies REQ-NPPS-05
#[test]
fn a_protocol_that_states_a_pad_area_is_refused_everywhere() {
    let text = "protocol \"x\" {\n    duration: 10m\n    tdcs {\n        intensity: 1mA\n        electrode_area_cm2: 35\n    }\n}\n";
    let e = parse_json(text).expect_err("the parser refuses it");
    assert!(e.contains("'electrode_area_cm2' is not a protocol field") && e.contains("TES_PAD_AREA_CM2"), "{e}");

    let def = tdcs(json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30, "electrodeAreaCm2": 35 }));
    let e = compile(&def, None).expect_err("the compiler refuses it");
    assert!(e.contains("electrodeAreaCm2 is not a protocol field"), "{e}");

    let got = validate(&def, None).unwrap();
    assert_eq!(got["isValid"], false);
    assert!(
        got["issues"].as_array().unwrap().iter().any(|i| i["parameterKey"] == "electrodeAreaCm2" && i["severity"] == "error"),
        "{got}"
    );
}

// @verifies REQ-NPPS-05
#[test]
fn a_version_with_no_profile_is_refused_not_given_another_versions_figures() {
    let def = tdcs(json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 }));
    let missing = (1u8..=15).find(|v| for_version(*v).is_none());
    let Some(v) = missing else { return }; // every version has a profile: nothing to refuse
    let e = compile(&def, Some(v as u64)).expect_err("no profile, no descriptor");
    assert!(e.contains(&format!("no hardware profile for hardware version {v}")), "{e}");
    // The validator answers, so a menu can say why: one error naming the version, nothing checked, and the protocol in the
    // danger zone, never the figures of another version.
    let got = validate(&def, Some(v as u64)).expect("a helmet with no profile is an answer, not a malformed request");
    assert_eq!(got["isValid"], false, "{got}");
    assert_eq!(got["zone"], "danger", "{got}");
    assert_eq!(got["zones"], json!([]), "{got}");
    let issues = got["issues"].as_array().unwrap();
    assert_eq!(issues.len(), 1, "{got}");
    assert_eq!(issues[0]["parameterKey"], "hardwareVersion");
    assert_eq!(issues[0]["message"]["key"], "VALIDATE_MSG_NO_HARDWARE_PROFILE");
    assert_eq!(issues[0]["message"]["args"], json!([v.to_string()]), "args are numbers as text, as every message has them");
}

// @verifies REQ-NPPS-05
#[test]
fn a_validate_request_names_a_version_from_1_to_15_or_none() {
    let def = tdcs(json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 }));
    for bad in [json!(0), json!(16), json!(1.5), json!("1")] {
        let req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": {}, "hardwareVersion": bad });
        let e = validate_json(&req.to_string()).expect_err("a malformed version is refused");
        assert!(e.contains("not a whole number from 1 to 15"), "{bad}: {e}");
    }
}

// @verifies REQ-NPPS-05
#[test]
fn validation_reads_the_profile_of_the_version_it_is_given() {
    // The tDCS session axis is the protocol's session charge over the pad area of the version named: the charge is the
    // protocol's, the area the profile's, so value × area is the same for every version with a profile; with none named,
    // version 1's.
    let def = tdcs(json!({ "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 }));
    let session = |got: &Value| -> f64 {
        got["zones"].as_array().unwrap().iter().flat_map(|b| b["axes"].as_array().cloned().unwrap_or_default())
            .find(|a| a["id"] == "sessionChargeDensity")
            .and_then(|a| a["value"].as_f64())
            .unwrap_or_else(|| panic!("the tDCS session axis is reported: {got}"))
    };
    let v1 = for_version(1).unwrap();
    let default = session(&validate(&def, None).unwrap());
    assert_eq!(default, session(&validate(&def, Some(1)).unwrap()), "no version named is version 1");
    let charge = default * v1.TES_PAD_AREA_CM2;
    for p in PROFILES {
        let got = validate(&def, Some(p.hardware_version as u64)).unwrap();
        assert!((session(&got) * p.TES_PAD_AREA_CM2 - charge).abs() < 1e-6, "version {}: {got}", p.hardware_version);
    }
}

// @verifies REQ-NPPS-05
#[test]
fn the_session_charge_check_divides_by_the_profile_pad_area() {
    // 1 mA for t seconds is t mC; on the profile's pad it is t / A mC/cm². Just under and at the 150 mC/cm² ceiling.
    let a = for_version(1).unwrap().TES_PAD_AREA_CM2;
    let at_ceiling = (150.0 * a).ceil() as u64;
    let errors = |seconds: u64| -> bool {
        let def = json!({ "timingMode": { "type": "duration", "seconds": seconds },
            "modalities": [{ "type": "tdcs", "params": { "intensityMilliamps": 1, "electrodePairs": [["F3", "F4"]], "rampSeconds": 30 },
                             "interval": { "intervalOnSeconds": 0 } }] });
        validate(&def, None).unwrap()["issues"].as_array().unwrap().iter().any(|i| i["parameterKey"] == "chargeDensityMCcm2")
    };
    assert!(errors(at_ceiling), "{at_ceiling} s on {a} cm² reaches 150 mC/cm²");
    assert!(!errors(at_ceiling - 2), "{} s on {a} cm² is under it", at_ceiling - 2);
}

// @verifies REQ-NPPS-05
#[test]
fn every_profile_pad_area_fits_the_descriptor_field() {
    // np_mod_tdcs_params_t.electrode_area_mcm2 is a u16 of milli-cm²; 0 means "not declared", which the hub refuses.
    for p in PROFILES {
        let mcm2 = (p.TES_PAD_AREA_CM2 * 1000.0).floor();
        assert!((1.0..=65535.0).contains(&mcm2), "version {}: {} cm² does not fit", p.hardware_version, p.TES_PAD_AREA_CM2);
    }
}

fn clinical_tacs(channels: f64) -> Value {
    json!({ "timingMode": { "type": "duration", "seconds": 600 },
            "modalities": [{ "type": "clinical_tacs",
                             "params": { "frequencyHz": 10, "intensityMilliamps": 1, "channelCount": channels, "waveform": "sinusoidal" },
                             "interval": { "intervalOnSeconds": 0 } }] })
}

fn channel_count_refused(got: &Value) -> bool {
    got["issues"].as_array().unwrap().iter().any(|i| i["parameterKey"] == "channelCount" && i["severity"] == "error")
}

// @verifies REQ-NPPS-45
#[test]
fn the_clinical_tacs_channel_count_is_the_profile_of_the_version_compiled_for() {
    // Every channel the version's driver has compiles and validates; one more is refused by both, per version.
    for p in PROFILES {
        let v = Some(p.hardware_version as u64);
        let max = p.CLINICAL_TACS_MAX_CHANNELS;
        compile(&clinical_tacs(max), v).unwrap_or_else(|e| panic!("version {}: {max} channels: {e}", p.hardware_version));
        assert!(!channel_count_refused(&validate(&clinical_tacs(max), v).unwrap()), "version {}: {max} channels", p.hardware_version);
        let e = compile(&clinical_tacs(max + 1.0), v).expect_err("one channel more than the driver has is refused");
        assert!(e.contains("channelCount") && e.contains(&format!("1–{}", max as u64)), "version {}: {e}", p.hardware_version);
        assert!(channel_count_refused(&validate(&clinical_tacs(max + 1.0), v).unwrap()), "version {}: {} channels", p.hardware_version, max + 1.0);
    }
}

// @verifies REQ-NPPS-45
#[test]
fn every_profile_channel_count_fits_the_hub_wire_mask() {
    // np_mod_clin_tacs_params_t carries the channel mask in three bytes (OI-TACS-01), so no driver may have more than 24.
    for p in PROFILES {
        let n = p.CLINICAL_TACS_MAX_CHANNELS;
        assert!(n.fract() == 0.0 && (2.0..=24.0).contains(&n), "version {}: {n} driver channels", p.hardware_version);
    }
}

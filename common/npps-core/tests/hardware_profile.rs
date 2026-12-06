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

/// The tDCS params of a descriptor: pair, current µA (u16), 0, ramp s (u16), pad area milli-cm² (u16). Found by the
/// current and ramp the case authors (1 mA, 30 s), which no header field of these cases repeats.
fn tdcs_area_mcm2(blob: &[u8]) -> u16 {
    let at = blob.windows(5).position(|w| w == [0xE8, 0x03, 0x00, 0x1E, 0x00]).expect("the tDCS params are in the descriptor");
    u16::from_le_bytes([blob[at + 5], blob[at + 6]])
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
    let e = validate(&def, Some(v as u64)).expect_err("no profile, no validation");
    assert!(e.contains(&format!("no hardware profile for hardware version {v}")), "{e}");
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

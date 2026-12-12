//! A tdcs block's electrode pairs are the author's montage. Every label is a tES site of the target helmet's hardware
//! profile (`TES_SITES`, `hardware/profiles/hw-v<N>.json`), the first label of a pair is the anode, and the compiler writes
//! the pair as authored, never mapping a label to another site (NP-NPPS-REF-001 `REQ-NPPS-65` to `REQ-NPPS-69`;
//! `OI-NPPS-CLAMP-01` (d)). Until this change the descriptor could carry only F3-F4, P3-P4 or Fz-Pz, anode first, and
//! every other pair was written as F3-F4.

use neurone_npps_core::api::{compile_json, parse_json, validate_json};
use neurone_npps_core::constants::hardware_profile::{for_version, HardwareProfile};
use neurone_npps_core::tes_sites::{check_pairs, site_code, site_name, PairProblem, SitePair};
use serde_json::{json, Value};
use std::path::PathBuf;

const UUID: &str = "00112233445566778899aabbccddeeff";
/// The params of a descriptor's first command follow the 123-byte header and the 14-byte command header; a slot target
/// carries no target bytes (NP-FW-HUB-001 §4).
const FIRST_PARAMS: usize = 123 + 14;

fn v1() -> &'static HardwareProfile {
    for_version(1).expect("hardware version 1 has a profile")
}

fn code(label: &str) -> u8 {
    site_code(v1(), label).unwrap_or_else(|| panic!("{label} is a site of version 1"))
}

fn one_block(kind: &str, params: Value) -> Value {
    json!({ "timingMode": { "type": "duration", "seconds": 600 },
            "modalities": [{ "type": kind, "params": params, "interval": { "intervalOnSeconds": 0 } }] })
}

fn compile(def: &Value) -> Result<Vec<u8>, String> {
    compile_json(&json!({ "def": def, "nowUnix": 1, "sessionUuidHex": UUID }).to_string())
}

fn validate(def: &Value) -> Value {
    let req = json!({ "entry": { "kind": "single", "protocol": def }, "limits": {} });
    serde_json::from_str(&validate_json(&req.to_string()).expect("the validator answers")).unwrap()
}

fn tdcs(pairs: Value) -> Value {
    one_block("tdcs", json!({ "intensityMilliamps": 1, "electrodePairs": pairs, "rampSeconds": 30 }))
}

/// The anode and cathode site codes of a one-block tDCS descriptor.
fn sites(blob: &[u8]) -> (u8, u8) {
    (blob[FIRST_PARAMS], blob[FIRST_PARAMS + 1])
}

fn repo() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..")
}

/// The tdcs block of a shipped protocol, as the parser reads it.
fn shipped_tdcs_params(file: &str) -> Value {
    let path = repo().join("protocols/predefined").join(format!("{file}.npps"));
    let source = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{}: {e}", path.display()));
    let parsed: Value = serde_json::from_str(&parse_json(&source).expect("the shipped protocol parses")).unwrap();
    let blocks: Vec<Value> = parsed["entries"]
        .as_array()
        .unwrap()
        .iter()
        .flat_map(|e| e["protocol"]["modalities"].as_array().cloned().unwrap_or_default())
        .filter(|m| m["type"] == "tdcs")
        .collect();
    assert_eq!(blocks.len(), 1, "{file} has one tdcs block");
    blocks[0]["params"].clone()
}

/// A shipped protocol's tdcs block compiles to the montage it states: the first label's site as the anode, the second's
/// as the cathode.
fn compiles_to(file: &str, anode: &str, cathode: &str) {
    let params = shipped_tdcs_params(file);
    assert_eq!(params["electrodePairs"], json!([[anode, cathode]]), "{file} states the montage this test expects");
    let blob = compile(&one_block("tdcs", params)).unwrap_or_else(|e| panic!("{file}: {e}"));
    assert_eq!(sites(&blob), (code(anode), code(cathode)), "{file}: anode {anode}, cathode {cathode}, in that order");
}

// ── Every shipped tDCS protocol ────────────────────────────────────────────────────────────────────────────────────

const SHIPPED: &[&str] = &[
    "08-adhd-focus",
    "15-full-t1-immersive",
    "clinical-29-tdcs-cognition",
    "clinical-30-tdcs-depression",
    "clinical-31-tdcs-pain",
    "clinical-32-tdcs-stroke-rehab",
    "clinical-33-tdcs-aphasia",
    "clinical-34-tdcs-schizophrenia",
    "clinical-35-tdcs-addiction",
    "clinical-36-tdcs-epilepsy",
    "clinical-37-tdcs-adhd",
    "clinical-38-tdcs-ms-fatigue",
    "clinical-39-tdcs-alzheimers",
    "clinical-40-tdcs-parkinsons",
];

// @verifies-none Harness self-check: the per-protocol tests below cover exactly the shipped protocols with a tdcs block.
#[test]
fn the_tests_below_cover_every_shipped_tdcs_protocol() {
    let mut found: Vec<String> = std::fs::read_dir(repo().join("protocols/predefined"))
        .unwrap()
        .filter_map(|e| {
            let p = e.unwrap().path();
            let text = std::fs::read_to_string(&p).ok()?;
            (p.extension().map_or(false, |x| x == "npps") && text.lines().any(|l| l.trim_start().starts_with("tdcs {")))
                .then(|| p.file_stem().unwrap().to_string_lossy().into_owned())
        })
        .collect();
    found.sort();
    assert_eq!(found, SHIPPED, "a shipped tDCS protocol was added or removed: give it a test below");
}

// @verifies REQ-NPPS-67
#[test]
fn adhd_focus_08_compiles_anode_f3_cathode_fp2() {
    compiles_to("08-adhd-focus", "F3", "Fp2");
}

// @verifies REQ-NPPS-67
#[test]
fn full_t1_immersive_15_compiles_anode_fp1_cathode_p3() {
    compiles_to("15-full-t1-immersive", "Fp1", "P3");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_29_compiles_anode_f3_cathode_fp2() {
    compiles_to("clinical-29-tdcs-cognition", "F3", "Fp2");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_30_compiles_anode_f3_cathode_f4() {
    compiles_to("clinical-30-tdcs-depression", "F3", "F4");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_31_compiles_anode_c3_cathode_fp2() {
    compiles_to("clinical-31-tdcs-pain", "C3", "Fp2");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_32_compiles_anode_c3_cathode_c4() {
    compiles_to("clinical-32-tdcs-stroke-rehab", "C3", "C4");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_33_compiles_anode_f7_cathode_fp2() {
    compiles_to("clinical-33-tdcs-aphasia", "F7", "Fp2");
}

/// TP3 is a 10-10 position, not one of the profile's sites. It is refused by name, and nothing is compiled in its place.
/// The protocol's montage is Clinical's to settle (OI-NPPS-TES-02); this change alters no protocol.
// @verifies REQ-NPPS-65
#[test]
fn clinical_34_is_refused_naming_tp3() {
    let params = shipped_tdcs_params("clinical-34-tdcs-schizophrenia");
    assert_eq!(params["electrodePairs"], json!([["F3", "TP3"]]));
    let err = compile(&one_block("tdcs", params.clone())).expect_err("TP3 is not a site of version 1");
    assert!(err.contains("'TP3' is not a tES site of hardware version 1") && err.contains("not placed at another site"), "{err}");
    let got = validate(&one_block("tdcs", params));
    let issues = got["issues"].as_array().unwrap();
    assert!(
        issues.iter().any(|i| i["message"]["key"] == "VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SITE" && i["actualValueDescription"] == "TP3"),
        "{got}"
    );
    assert_eq!(got["isValid"], false);
}

/// The author's anode is F4. The three-pair code wrote this pair as F3-F4 with the anode at F3: the opposite current.
// @verifies REQ-NPPS-67
#[test]
fn clinical_35_compiles_anode_f4_cathode_f3() {
    compiles_to("clinical-35-tdcs-addiction", "F4", "F3");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_36_compiles_anode_fp2_cathode_c3() {
    compiles_to("clinical-36-tdcs-epilepsy", "Fp2", "C3");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_37_compiles_anode_f3_cathode_fp2() {
    compiles_to("clinical-37-tdcs-adhd", "F3", "Fp2");
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_38_compiles_anode_c3_cathode_fp2() {
    compiles_to("clinical-38-tdcs-ms-fatigue", "C3", "Fp2");
}

/// T3 and T4 are the older names of T7 and T8: the same positions (AEEGS 1991; ACNS Guideline 2, 2016).
// @verifies REQ-NPPS-65 REQ-NPPS-67
#[test]
fn clinical_39_compiles_its_older_temporal_names_to_t7_and_t8() {
    compiles_to("clinical-39-tdcs-alzheimers", "T3", "T4");
    assert_eq!((code("T3"), code("T4")), (code("T7"), code("T8")));
}

// @verifies REQ-NPPS-67
#[test]
fn clinical_40_compiles_anode_cz_cathode_fp2() {
    compiles_to("clinical-40-tdcs-parkinsons", "Cz", "Fp2");
}

// ── The rules, one at a time ───────────────────────────────────────────────────────────────────────────────────────

// @verifies REQ-NPPS-65
#[test]
fn a_label_names_a_site_whatever_its_case_and_by_any_of_its_names() {
    let p = v1();
    assert_eq!(site_code(p, "f3"), site_code(p, "F3"));
    assert_eq!(site_code(p, "T5"), site_code(p, "P7"));
    assert_eq!(site_code(p, "T6"), site_code(p, "P8"));
    assert_eq!(site_name(p, code("t3")), Some("T7"), "the record names a site by its first name");
    for label in ["TP3", "FC3", "Oz", "A1", "A2", "", "  "] {
        assert_eq!(site_code(p, label), None, "{label:?} is not a site of version 1");
    }
    let blob = compile(&tdcs(json!([["fp2", "c3"]]))).unwrap();
    assert_eq!(sites(&blob), (code("Fp2"), code("C3")));
}

// @verifies REQ-NPPS-65
#[test]
fn a_label_that_is_not_a_site_is_refused_and_never_mapped() {
    for label in ["TP3", "Oz", "A1", "XX"] {
        let err = compile(&tdcs(json!([["F3", label]]))).expect_err(label);
        assert!(err.contains(&format!("'{label}' is not a tES site")), "{err}");
    }
    // An anode that is not a site is refused the same way, and so is a label the old code would have read as F3-F4.
    assert!(compile(&tdcs(json!([["Oz", "F4"]]))).unwrap_err().contains("'Oz'"));
}

// @verifies REQ-NPPS-66
#[test]
fn a_pair_at_one_site_is_refused() {
    for pair in [json!([["C3", "C3"]]), json!([["T3", "T7"]]), json!([["p8", "T6"]])] {
        let err = compile(&tdcs(pair.clone())).expect_err("one site twice");
        assert!(err.contains("at one site, which is no current path"), "{pair}: {err}");
        assert!(
            validate(&tdcs(pair.clone()))["issues"].as_array().unwrap().iter().any(|i| i["message"]["key"] == "VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SAME_SITE"),
            "{pair}"
        );
    }
}

/// The hardware documents do not say how a second pair would be delivered (OI-NPPS-TES-01), so a block naming more pairs
/// than the profile drives is refused, not run with its first pair.
// @verifies REQ-NPPS-68
#[test]
fn more_pairs_than_the_helmet_drives_or_none_is_refused() {
    assert_eq!(v1().TDCS_DRIVEN_PAIRS, 1.0);
    let err = compile(&tdcs(json!([["F3", "Fp2"], ["C3", "C4"]]))).expect_err("two pairs");
    assert!(err.contains("names 2 pairs and hardware version 1 drives 1"), "{err}");
    let got = validate(&tdcs(json!([["F3", "Fp2"], ["C3", "C4"]])));
    assert!(got["issues"].as_array().unwrap().iter().any(|i| i["message"]["key"] == "VALIDATE_MSG_TDCS_ELECTRODEPAIRS_DRIVEN"), "{got}");
    // Four pairs is over the language's three as well: that error is given, and the helmet's lower count is not repeated.
    let four = validate(&tdcs(json!([["F3", "Fp2"], ["C3", "C4"], ["P3", "P4"], ["O1", "O2"]])));
    let keys: Vec<&Value> = four["issues"].as_array().unwrap().iter().map(|i| &i["message"]["key"]).collect();
    assert!(keys.contains(&&json!("VALIDATE_MSG_TDCS_ELECTRODEPAIRS")) && !keys.contains(&&json!("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_DRIVEN")), "{four}");
    let err = compile(&tdcs(json!([]))).expect_err("no pair");
    assert!(err.contains("names no pair"), "{err}");
    assert!(validate(&tdcs(json!([])))["issues"].as_array().unwrap().iter().any(|i| i["message"]["key"] == "VALIDATE_MSG_TDCS_ELECTRODEPAIRS_NONE"));
}

// @verifies REQ-NPPS-65 REQ-NPPS-66 REQ-NPPS-68
#[test]
fn every_problem_is_found_and_nothing_is_substituted() {
    let p = v1();
    assert_eq!(check_pairs(p, &json!([["F3", "TP3"]])), (vec![], vec![PairProblem::UnknownSite { index: 0, label: "TP3".into() }]));
    assert_eq!(check_pairs(p, &json!([["T3", "t7"]])).1, vec![PairProblem::SameSite { index: 0, anode: "T3".into(), cathode: "t7".into() }]);
    assert_eq!(check_pairs(p, &json!([])).1, vec![PairProblem::NoPair]);
    assert_eq!(check_pairs(p, &Value::Null).1, vec![PairProblem::NotAList]);
    assert_eq!(check_pairs(p, &json!([["F3"]])).1, vec![PairProblem::Shape { index: 0 }]);
    assert_eq!(check_pairs(p, &json!([["F3", "F4", "Cz"]])).1, vec![PairProblem::Shape { index: 0 }]);
    assert_eq!(check_pairs(p, &json!([["F4", "F3"]])), (vec![SitePair { anode: code("F4"), cathode: code("F3") }], vec![]));
}

/// The parser keeps a pair as written, so the compiler refuses it by name: a malformed pair used to become Fp1-Fp2, and a
/// third label was dropped.
// @verifies REQ-NPPS-65 REQ-NPPS-67
#[test]
fn the_parser_keeps_a_pair_as_written() {
    let src = |pairs: &str| format!("protocol \"p\" {{\n    duration: 10m\n    tdcs {{\n        intensity: 1mA\n        electrode_pairs: {pairs}\n        ramp: 30s\n    }}\n}}\n");
    let pairs_of = |pairs: &str| -> Value {
        let parsed: Value = serde_json::from_str(&parse_json(&src(pairs)).expect("parses")).unwrap();
        parsed["entries"][0]["protocol"]["modalities"][0]["params"]["electrodePairs"].clone()
    };
    assert_eq!(pairs_of(r#"[["F3", "F4", "Cz"]]"#), json!([["F3", "F4", "Cz"]]));
    assert_eq!(pairs_of(r#"[["F3"]]"#), json!([["F3"]]));
    assert_eq!(pairs_of(r#"[["F4", "F3"]]"#), json!([["F4", "F3"]]));
}

/// BES has no site field, so every BES block has had one montage: F3 and F4, the three-pair code's 0. The wire now names
/// the sites, and the compiler writes those two (OI-NPPS-TES-03 raises a way to choose them).
// @verifies REQ-NPPS-69
#[test]
fn bes_is_delivered_between_f3_and_f4() {
    let blob = compile(&one_block("bes_tacs", json!({ "frequencyHz": 10, "intensityMilliamps": 0.8, "waveform": "sinusoidal" }))).unwrap();
    assert_eq!(&blob[FIRST_PARAMS..FIRST_PARAMS + 2], &[code("F3"), code("F4")]);
    assert_eq!(u16::from_le_bytes([blob[FIRST_PARAMS + 2], blob[FIRST_PARAMS + 3]]), 10_000, "frequency follows the sites");
    assert_eq!(u16::from_le_bytes([blob[FIRST_PARAMS + 4], blob[FIRST_PARAMS + 5]]), 800, "then the amplitude");
}

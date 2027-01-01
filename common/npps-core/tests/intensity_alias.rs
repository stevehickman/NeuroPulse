//! The context-dependent `intensity` key (NP-NPPS-REF-001 §4, Field aliases) lands in a field the block has, or is refused.
//!
//! The alias table (`common/npps/fields.json` `intensity_alias`) listed `tms` under `intensity_milliamps`, a field `tms` does
//! not have. The parser put the value there, the field table dropped it, and the block ran at the default
//! `intensity_percent_mt` of 110 % MT: `intensity: 120` and `intensity: 0.3` both became 110. A TMS block's intensity is
//! `intensity_percent_mt` (§4.10), so `intensity` there is refused by name, as any key the block does not have is.
//!
//! It listed `vibrotactile_40hz` under `intensity_g`, where the reference has `intensity_g` written directly and `intensity`
//! refused (§4, §4.15, §12), so `intensity:` parsed there. It is refused by name too.

use neurone_npps_core::api::parse_json;
use serde_json::Value;

fn table() -> Value {
    let path = format!("{}/../npps/fields.json", env!("CARGO_MANIFEST_DIR"));
    serde_json::from_str(&std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{path}: {e}"))).unwrap()
}

/// A protocol of one `ty` block whose body is `body`; the body is on line 4.
fn block(ty: &str, body: &str) -> String {
    format!("protocol \"T\" {{\n  duration: 5m\n  {ty} {{\n    {body}\n  }}\n}}\n")
}

fn params_of(parsed: &str) -> Value {
    let v: Value = serde_json::from_str(parsed).unwrap();
    v["entries"][0]["protocol"]["modalities"][0]["params"].clone()
}

// @verifies REQ-NPPS-24
#[test]
fn tms_intensity_is_refused_at_its_line_and_names_intensity_percent_mt() {
    for value in ["120", "0.3"] {
        let e = parse_json(&block("tms", &format!("intensity: {value}"))).expect_err("a tms block has no `intensity` field");
        assert!(e.starts_with("Line 4: tms: 'intensity' is not a field of this modality."), "{e}");
        assert!(e.contains("intensity_percent_mt"), "the message lists the fields, the one meant among them: {e}");
    }
    // The field the block does have still parses as written.
    let p = params_of(&parse_json(&block("tms", "intensity_percent_mt: 120")).unwrap());
    assert_eq!(p["intensityPercentMT"], 120.0);
}

// @verifies REQ-NPPS-24
#[test]
fn intensity_on_a_modality_with_no_intensity_field_is_refused_at_its_line_with_the_fields() {
    let e = parse_json(&block("eeg_neurofeedback", "intensity: 1mA")).unwrap_err();
    assert!(e.starts_with("Line 4: eeg_neurofeedback: 'intensity' is not a field of this modality. Its fields are "), "{e}");
    let e = parse_json(&block("pbm_deep_1170nm", "intensity: 500")).unwrap_err();
    assert!(e.starts_with("Line 4: pbm_deep_1170nm: 'intensity' is not a field of this modality."), "{e}");
    assert!(e.contains("intensity_mw_cm2"), "{e}");
}

// @verifies REQ-NPPS-24
#[test]
fn vibrotactile_intensity_is_refused_at_its_line_and_names_intensity_g() {
    // The reference has the pad's drive written as intensity_g and refuses `intensity` there (§4, §4.15, §12); the alias
    // table read `intensity: 0.8` into intensity_g all the same.
    let e = parse_json(&block("vibrotactile_40hz", "intensity: 0.8")).expect_err("a vibrotactile_40hz block has no `intensity` field");
    assert!(e.starts_with("Line 4: vibrotactile_40hz: 'intensity' is not a field of this modality."), "{e}");
    assert!(e.contains("intensity_g"), "the message lists the fields, the one meant among them: {e}");
    // The field the block does have still parses as written.
    let p = params_of(&parse_json(&block("vibrotactile_40hz", "intensity_g: 0.8")).unwrap());
    assert_eq!(p["intensityG"], 0.8);
}

// @verifies REQ-NPPS-16
#[test]
fn every_modality_the_alias_names_has_the_field_and_intensity_parses_into_it() {
    let t = table();
    let aliases = t["intensity_alias"].as_object().unwrap();
    let mut checked = 0;
    for (target, modalities) in aliases.iter().filter(|(k, _)| !k.starts_with('$')) {
        for m in modalities.as_array().unwrap() {
            let m = m.as_str().unwrap();
            let field = t["modalities"][m]["fields"]
                .as_array()
                .unwrap()
                .iter()
                .find(|f| f["key"] == target.as_str())
                .unwrap_or_else(|| panic!("{m} is listed under intensity_alias.{target}, a field {m} does not have"));
            let json = field["json"].as_str().unwrap();
            let p = params_of(&parse_json(&block(m, "intensity: 0.75")).unwrap_or_else(|e| panic!("{m}: {e}")));
            assert_eq!(p[json], 0.75, "{m}: `intensity: 0.75` must land in {target} ({json}), as written: {p}");
            checked += 1;
        }
    }
    assert!(checked >= 6, "the alias table names {checked} modalities; it names the six electrical ones");
    let listed = |m: &str| aliases.values().filter_map(Value::as_array).flatten().any(|x| x == m);
    assert!(!listed("tms"), "tms has no intensity field of its own kind: its intensity is intensity_percent_mt");
    assert!(!listed("vibrotactile_40hz"), "the reference has vibrotactile_40hz's intensity_g written directly (§4.15)");
}

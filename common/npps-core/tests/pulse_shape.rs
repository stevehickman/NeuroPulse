//! Pulse shapes in the `.npps` grammar (`REQ-NPPS-35`; `OI-AUDIOHW-19`): the block, its refusals, its identity, the namespace
//! check that a protocol names a defined shape by the hash it has, and the round trip through the serializer.

use neurone_npps_core::api::{namespace_json, parse_json, serialize_json};
use serde_json::{json, Value};

const SHAPE: &str = "pulse_shape \"A\" {\n  duty: 50%\n  ramp: 2ms\n  curve: raised_cosine\n  author: \"someone\"\n}\n";

fn parse(src: &str) -> Result<Value, String> {
    parse_json(src).map(|s| serde_json::from_str(&s).unwrap())
}

fn protocol(shape_lines: &str) -> String {
    format!("protocol \"P\" {{\n  duration: 10m\n  audio_entrainment {{\n    isochronic_hz: 40Hz\n    carrier_hz: 440\n    volume: 60dB\n{shape_lines}  }}\n}}\n")
}

// @verifies REQ-NPPS-35#a
#[test]
fn a_pulse_shape_block_parses_with_its_three_figures() {
    let p = parse(SHAPE).unwrap();
    let s = &p["pulseShapes"][0];
    assert_eq!(s["name"], "A");
    assert_eq!(s["dutyPercent"], 50);
    assert_eq!(s["rampMs"], 2);
    assert_eq!(s["curve"], "raised_cosine");
    assert_eq!(s["author"], "someone");
    assert!(parse("pulse_shape \"H\" {\n  duty: 100%\n  ramp: 0ms\n  curve: raised_cosine\n}\n").is_ok(), "0 ms is a hard edge and 100 % is always on");
}

// @verifies REQ-NPPS-35#a
#[test]
fn a_pulse_shape_with_a_missing_or_wrong_figure_is_refused_and_names_it() {
    let refused = |src: &str, needle: &str| {
        let e = parse(src).expect_err(src);
        assert!(e.contains(needle), "{e:?} should name {needle:?}");
    };
    refused("pulse_shape \"A\" {\n  ramp: 2ms\n  curve: raised_cosine\n}\n", "duty is required");
    refused("pulse_shape \"A\" {\n  duty: 50%\n  curve: raised_cosine\n}\n", "ramp is required");
    refused("pulse_shape \"A\" {\n  duty: 50%\n  ramp: 2ms\n}\n", "curve is required");
    refused("pulse_shape \"A\" {\n  duty: 0%\n  ramp: 2ms\n  curve: raised_cosine\n}\n", "duty must be above 0%");
    refused("pulse_shape \"A\" {\n  duty: 101%\n  ramp: 2ms\n  curve: raised_cosine\n}\n", "at most 100%");
    refused("pulse_shape \"A\" {\n  duty: 50\n  ramp: 2ms\n  curve: raised_cosine\n}\n", "duty is a percentage");
    refused("pulse_shape \"A\" {\n  duty: 50%\n  ramp: 2\n  curve: raised_cosine\n}\n", "ramp is a time in milliseconds");
    refused("pulse_shape \"A\" {\n  duty: 50%\n  ramp: 2ms\n  curve: square\n}\n", "curve 'square' is not one of");
    refused("pulse_shape \"A\" {\n  dutty: 50%\n  ramp: 2ms\n  curve: raised_cosine\n}\n", "unknown field 'dutty'");
}

// @verifies REQ-NPPS-35#b
#[test]
fn a_shape_is_identified_by_its_figures_and_not_by_the_senders_words() {
    use neurone_npps_core::pulse_shape::content_hash;
    let a = &parse(SHAPE).unwrap()["pulseShapes"][0].clone();
    let renamed = &parse(&SHAPE.replace("\"A\"", "\"Another name\"").replace("someone", "someone else")).unwrap()["pulseShapes"][0].clone();
    assert_eq!(content_hash(a).unwrap(), content_hash(renamed).unwrap());
    let edited = &parse(&SHAPE.replace("2ms", "2.5ms")).unwrap()["pulseShapes"][0].clone();
    assert_ne!(content_hash(a).unwrap(), content_hash(edited).unwrap(), "an edited shape is a different shape");
}

fn namespace(files: Vec<Value>) -> Value {
    serde_json::from_str(&namespace_json(&json!({ "files": files }).to_string()).unwrap()).unwrap()
}

// @verifies REQ-NPPS-35#c
#[test]
fn a_protocol_names_a_defined_shape_by_the_hash_it_has() {
    use neurone_npps_core::pulse_shape::content_hash;
    let shape_file = parse(SHAPE).unwrap();
    let hash = content_hash(&shape_file["pulseShapes"][0]).unwrap();

    let good = parse(&protocol(&format!("    shape: \"A\"\n    shape_hash: \"{hash}\"\n"))).unwrap();
    let ns = namespace(vec![shape_file.clone(), good]);
    assert_eq!(ns["referenceErrors"], json!([]), "a defined shape with its own hash is accepted");
    assert_eq!(ns["pulseShapes"][0]["name"], "A");

    let undefined = parse(&protocol("    shape: \"Nope\"\n")).unwrap();
    let ns = namespace(vec![shape_file.clone(), undefined]);
    assert!(ns["referenceErrors"][0].as_str().unwrap().contains("undefined pulse shape 'Nope'"));

    let stale = parse(&protocol(&format!("    shape: \"A\"\n    shape_hash: \"{}\"\n", "0".repeat(64)))).unwrap();
    let ns = namespace(vec![shape_file.clone(), stale]);
    assert!(ns["referenceErrors"][0].as_str().unwrap().contains("the shape was edited"));

    // Two files that define one shape name leave it undefined, as for a zone.
    let ns = namespace(vec![shape_file.clone(), shape_file]);
    assert!(ns["errors"][0].as_str().unwrap().contains("Duplicate pulse shape name 'A'"));
    assert_eq!(ns["pulseShapes"], json!([]));
}

// @verifies REQ-NPPS-35#d
#[test]
fn a_shape_and_a_protocol_that_names_one_round_trip_through_the_serializer() {
    let parsed = parse(&format!("{SHAPE}\n{}", protocol("    shape: \"A\"\n    shape_hash: \"abc\"\n"))).unwrap();
    let shape_item = json!({ "kind": "pulseShape", "pulseShape": parsed["pulseShapes"][0] });
    let text = serialize_json(&json!({ "items": [shape_item] }).to_string()).unwrap();
    assert!(text.contains("duty: 50%") && text.contains("ramp: 2ms") && text.contains("curve: raised_cosine"), "{text}");
    let again = parse(&text).unwrap();
    assert_eq!(again["pulseShapes"][0], parsed["pulseShapes"][0]);
    assert_eq!(parsed["entries"][0]["protocol"]["modalities"][0]["params"]["shape"], "A");
    assert_eq!(parsed["entries"][0]["protocol"]["modalities"][0]["params"]["shapeHash"], "abc");

    let unrenderable = json!({ "kind": "pulseShape", "pulseShape": { "name": "B", "dutyPercent": 0, "rampMs": 1, "curve": "raised_cosine" } });
    assert!(serialize_json(&json!({ "items": [unrenderable] }).to_string()).is_err(), "a shape that cannot be rendered is not written");
}

fn issues(shape_text: &str, protocol_text: &str) -> Vec<Value> {
    use neurone_npps_core::api::validate_json;
    let shapes = parse(shape_text).unwrap()["pulseShapes"].clone();
    let entry = parse(protocol_text).unwrap()["entries"][0].clone();
    let r = validate_json(&json!({ "entry": entry, "limits": {}, "pulseShapes": shapes }).to_string()).unwrap();
    serde_json::from_str::<Value>(&r).unwrap()["issues"].as_array().unwrap().clone()
}

fn has(issues: &[Value], key: &str) -> bool {
    issues.iter().any(|i| i["message"]["key"] == key)
}

// @verifies REQ-NPPS-35#e
#[test]
fn the_validator_refuses_a_shape_that_is_missing_edited_or_does_not_fit_the_rate() {
    use neurone_npps_core::pulse_shape::content_hash;
    let hash = content_hash(&parse(SHAPE).unwrap()["pulseShapes"][0]).unwrap();

    let ok = issues(SHAPE, &protocol(&format!("    shape: \"A\"\n    shape_hash: \"{hash}\"\n")));
    assert!(!has(&ok, "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_UNDEFINED") && !has(&ok, "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_EDITED") && !has(&ok, "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_RAMP"));

    assert!(has(&issues(SHAPE, &protocol("    shape: \"Nope\"\n")), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_UNDEFINED"));
    assert!(has(&issues(SHAPE, &protocol(&format!("    shape: \"A\"\n    shape_hash: \"{}\"\n", "0".repeat(64)))), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_EDITED"));

    // 40 Hz at 50 % is a 12.5 ms on-time, so a ramp over 6.25 ms does not fit; it is refused, not shortened.
    let long = SHAPE.replace("2ms", "7ms");
    assert!(has(&issues(&long, &protocol("    shape: \"A\"\n")), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_RAMP"));
    assert!(!has(&issues(SHAPE, &protocol("    shape: \"A\"\n")), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_RAMP"));
}

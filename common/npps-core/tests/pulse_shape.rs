//! Pulse shapes in the `.npps` grammar (`REQ-NPPS-36`; `OI-AUDIOHW-19`): the block, its refusals, its identity, the namespace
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

// @verifies REQ-NPPS-36#a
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

// @verifies REQ-NPPS-36#a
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

// @verifies REQ-NPPS-36#b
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

// @verifies REQ-NPPS-36#c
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

// @verifies REQ-NPPS-36#d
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

// @verifies REQ-NPPS-36#e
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

// @verifies REQ-NPPS-36#f
#[test]
fn an_isochronic_tone_that_names_no_shape_is_refused_by_the_validator_and_the_compiler() {
    use neurone_npps_core::api::compile_json;
    let shapeless = protocol("");
    assert!(has(&issues(SHAPE, &shapeless), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_REQUIRED"), "the validator names the missing shape");
    assert!(!has(&issues(SHAPE, &protocol("    shape: \"A\"\n")), "VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_REQUIRED"));

    let def = |params: Value| {
        json!({
            "def": { "timingMode": { "type": "duration", "seconds": 600.0 },
                     "modalities": [{ "type": "audio_entrainment", "params": params, "interval": { "intervalOnSeconds": 0 } }] },
            "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": "00112233445566778899aabbccddeeff",
        })
        .to_string()
    };
    let base = json!({ "carrierHz": 440, "volumeDb": 60, "eegAdaptive": false, "boneConductionPacer": false, "isochronicTonesHz": 10 });
    let e = compile_json(&def(base.clone())).expect_err("no shape is refused");
    assert!(e.contains("names a pulse shape") && e.contains("not given a default shape"), "{e}");
    let mut named = base.clone();
    named["shape"] = json!("Sine wave");
    assert!(compile_json(&def(named)).is_ok(), "naming a shipped shape is enough for the compiler");
    let mut unknown = base.clone();
    unknown["shape"] = json!("Nope");
    let e = compile_json(&def(unknown)).expect_err("a shape defined nowhere is refused");
    assert!(e.contains("is not defined"), "{e}");
    // A binaural tone and a noise block play no isochronic tone, so they name no shape.
    let mut binaural = base.clone();
    binaural["isochronicTonesHz"] = Value::Null;
    binaural["binauralBeatsHz"] = json!(10);
    assert!(compile_json(&def(binaural)).is_ok());
}

// @verifies REQ-NPPS-36#g
#[test]
fn the_shipped_library_starts_with_a_sine_a_square_and_a_triangle_wave_and_the_shipped_protocols_name_them_by_their_hash() {
    use neurone_npps_core::pulse_shape::content_hash;
    let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../../protocols/predefined");
    let shapes = parse(&std::fs::read_to_string(root.join("00-pulse-shapes.npps")).unwrap()).unwrap();
    let names: Vec<&str> = shapes["pulseShapes"].as_array().unwrap().iter().map(|s| s["name"].as_str().unwrap()).collect();
    assert_eq!(names, ["Sine wave", "Square wave", "Triangle wave"]);
    let manifest: Value = serde_json::from_str(&std::fs::read_to_string(root.join("manifest.json")).unwrap()).unwrap();
    assert_eq!(manifest["pulse_shapes"], json!(["00-pulse-shapes.npps"]));

    let mut files = vec![shapes.clone()];
    let mut isochronic = Vec::new();
    for name in manifest["protocols"].as_array().unwrap() {
        let name = name.as_str().unwrap();
        let text = std::fs::read_to_string(root.join(name)).unwrap();
        if text.contains("isochronic_hz") {
            isochronic.push(name.to_string());
        }
        files.push(parse(&text).unwrap());
    }
    let ns = namespace(files);
    // Zones and conditions are other files; only the shape references are this test's.
    let shape_errors: Vec<&Value> = ns["referenceErrors"].as_array().unwrap().iter().filter(|e| e.as_str().unwrap().contains("pulse shape")).collect();
    assert!(shape_errors.is_empty(), "every shape a shipped protocol names is defined, with the hash it has: {shape_errors:?}");
    assert_eq!(ns["errors"], json!([]));
    assert_eq!(isochronic.len(), 5, "the five shipped isochronic protocols: {isochronic:?}");
    // They all name the sine wave, the library's first shape (an unjustified choice, UC-249).
    let sine = content_hash(&shapes["pulseShapes"][0]).unwrap();
    for n in &isochronic {
        let text = std::fs::read_to_string(root.join(n)).unwrap();
        assert!(text.contains("shape: \"Sine wave\"") && text.contains(&format!("shape_hash: \"{sine}\"")), "{n}");
    }
}

// @verifies REQ-NPPS-36#h
#[test]
fn the_compiler_writes_the_named_shape_into_the_audio_command_and_refuses_one_it_cannot_carry_as_named() {
    use neurone_npps_core::api::compile_json;
    use neurone_npps_core::pulse_shape::content_hash;
    const HEADER: usize = 68 + 39 + 16;
    const CMD_HDR: usize = 14;
    let compile = |params: Value, shapes: Option<Value>| {
        let mut req = json!({
            "def": { "timingMode": { "type": "duration", "seconds": 600.0 },
                     "modalities": [{ "type": "audio_entrainment", "params": params, "interval": { "intervalOnSeconds": 0 } }] },
            "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": "00112233445566778899aabbccddeeff",
        });
        if let Some(s) = shapes {
            req["pulseShapes"] = s;
        }
        compile_json(&req.to_string())
    };
    // The parameter block of the first command: after the header, the command header and the target block.
    let block = |blob: &[u8]| -> Vec<u8> {
        let len = u16::from_le_bytes([blob[HEADER + 10], blob[HEADER + 11]]) as usize;
        let target = blob[HEADER + 13] as usize;
        blob[HEADER + CMD_HDR + target..HEADER + CMD_HDR + target + len].to_vec()
    };
    let shape_of = |b: &[u8]| (u32::from_le_bytes([b[10], b[11], b[12], b[13]]), b[14], b[15], u32::from_le_bytes([b[16], b[17], b[18], b[19]]));
    let iso = |shape: &str, hz: f64| json!({ "carrierHz": 440, "volumeDb": 60, "eegAdaptive": false, "boneConductionPacer": false, "isochronicTonesHz": hz, "shape": shape });

    // The three shipped shapes, by name: 20 bytes, the shape after the original ten.
    let sine = block(&compile(iso("Sine wave", 40.0), None).unwrap());
    assert_eq!(sine.len(), 20);
    assert_eq!(sine[0], 1, "mode: isochronic");
    assert_eq!(shape_of(&sine), (1_000_000, 1, 1, 500_000), "duty 100 %, raised cosine, ramp 50 % of the period");
    assert_eq!(shape_of(&block(&compile(iso("Square wave", 40.0), None).unwrap())), (500_000, 1, 0, 0), "duty 50 %, a hard edge");
    assert_eq!(shape_of(&block(&compile(iso("Triangle wave", 40.0), None).unwrap())), (1_000_000, 2, 1, 500_000), "linear");

    // A shape the caller defines, by milliseconds: 40 Hz at 25 % duty is a 6.25 ms on-time, so a 3.125 ms ramp is the most it takes.
    let mine = parse("pulse_shape \"Mine\" {\n  duty: 25%\n  ramp: 3ms\n  curve: linear\n}\n").unwrap()["pulseShapes"].clone();
    let b = block(&compile(iso("Mine", 40.0), Some(mine.clone())).unwrap());
    assert_eq!(shape_of(&b), (250_000, 2, 0, 3_000));
    let too_long = parse("pulse_shape \"Mine\" {\n  duty: 25%\n  ramp: 4ms\n  curve: linear\n}\n").unwrap()["pulseShapes"].clone();
    let e = compile(iso("Mine", 40.0), Some(too_long)).expect_err("a ramp over half the on-time is refused");
    assert!(e.contains("longer than half its on-time") && e.contains("not shortened"), "{e}");
    assert!(compile(iso("Mine", 10.0), Some(mine.clone())).is_ok(), "the same shape fits at a slower rate");

    // The hash the protocol pinned must be the shape's own.
    let hash = content_hash(&mine[0]).unwrap();
    let mut pinned = iso("Mine", 10.0);
    pinned["shapeHash"] = json!(hash);
    assert!(compile(pinned.clone(), Some(mine.clone())).is_ok());
    pinned["shapeHash"] = json!("0".repeat(64));
    let e = compile(pinned, Some(mine)).expect_err("a stale hash is refused");
    assert!(e.contains("was edited since the protocol named it"), "{e}");

    // A binaural command and a noise command carry no shape.
    let binaural = json!({ "carrierHz": 440, "volumeDb": 60, "eegAdaptive": false, "boneConductionPacer": false, "binauralBeatsHz": 10 });
    let b = block(&compile(binaural, None).unwrap());
    assert_eq!((b.len(), shape_of(&b)), (20, (0, 0, 0, 0)));
}

// @verifies REQ-NPPS-37#d
#[test]
fn a_signed_shape_round_trips_through_the_file_form_and_still_verifies() {
    use neurone_npps_core::shape_trust::{sign, verifies};
    let shape = parse(SHAPE).unwrap()["pulseShapes"][0].clone();
    let signed = sign(&[3u8; 32], &shape).unwrap();
    let text = serialize_json(&json!({ "items": [{ "kind": "pulseShape", "pulseShape": signed }] }).to_string()).unwrap();
    assert!(text.contains("creator_key: \"") && text.contains("signature: \""), "{text}");
    let back = parse(&text).unwrap()["pulseShapes"][0].clone();
    assert_eq!(back["creatorKey"], signed["creatorKey"]);
    assert!(verifies(&back), "a shape that was written and read back still verifies");
    // A key or a signature of the wrong length is refused where the file is read.
    let bad = text.replace(signed["creatorKey"].as_str().unwrap(), "abcd");
    assert!(parse(&bad).unwrap_err().contains("creator_key is 64 hexadecimal digits"));
}

// @verifies REQ-NPPS-37#e
#[test]
fn the_shape_signing_operations_are_reached_through_the_one_entry_every_platform_uses() {
    #[path = "support/hex_to_bytes.rs"]
    mod hex_to_bytes;
    use hex_to_bytes::migration_json;
    let call = |req: Value| -> Result<Value, String> { migration_json(&req.to_string()).map(|s| serde_json::from_str(&s).unwrap()) };
    let seed = "11".repeat(32);
    let pk = call(json!({ "op": "shapePublicKey", "seed": seed })).unwrap();
    assert_eq!(pk["publicKey"].as_str().unwrap().len(), 64);
    let shape = parse(SHAPE).unwrap()["pulseShapes"][0].clone();
    let signed = call(json!({ "op": "shapeSign", "seed": seed, "shape": shape })).unwrap()["shape"].clone();
    assert_eq!(signed["creatorKey"], pk["publicKey"]);
    let checked = call(json!({ "op": "shapeImportCheck", "shape": signed, "trustedKeys": [{ "publicKey": pk["publicKey"], "name": "me" }] })).unwrap();
    assert_eq!((checked["accepted"].clone(), checked["trust"].clone(), checked["trustedName"].clone()), (json!(true), json!("trusted"), json!("me")));
    assert_eq!(call(json!({ "op": "shapeFingerprint", "publicKey": pk["publicKey"] })).unwrap()["fingerprint"], pk["fingerprint"]);
}

// @verifies REQ-NPPS-38#e
#[test]
fn the_shape_library_rules_and_the_preview_are_reached_through_the_one_library_entry() {
    use neurone_npps_core::api::library_json;
    let call = |req: Value| -> Result<Value, String> { library_json(&req.to_string()).map(|s| serde_json::from_str(&s).unwrap()) };
    let shape = parse(SHAPE).unwrap()["pulseShapes"][0].clone();
    let p = call(json!({ "op": "shapePreview", "shape": shape, "rateHz": 40, "points": 8 })).unwrap();
    assert_eq!(p["samples"].as_array().unwrap().len(), 8);
    assert_eq!(p["periodMs"], 25.0);
    let h = call(json!({ "op": "shapeHash", "shape": shape })).unwrap();
    assert_eq!(h["hash"].as_str().unwrap().len(), 64);
    let d = call(json!({ "op": "shapeDeleteCheck", "name": "A", "shapes": [{ "name": "A", "hash": "h", "active": true }],
                         "protocols": [{ "id": "p", "used": true, "shape": "A", "shapeHash": "h" }] })).unwrap();
    assert_eq!(d["allowed"], false);
    assert!(call(json!({ "op": "shapeNoSuchThing" })).unwrap_err().contains("unknown library operation"));
}

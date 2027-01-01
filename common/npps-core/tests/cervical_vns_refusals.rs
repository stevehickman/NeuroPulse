//! The compiler refuses, before signing, a cervical VNS block the helmet refuses after it (`NP-NPPS-REF-001` `REQ-NPPS-60`,
//! `REQ-NPPS-61`; `OI-NPPS-CLAMP-01` (e) and (h)): a frequency below the 1 Hz floor, a block no longer than the cervical
//! library's two ramps, and a block longer than the library's 16-bit seconds field. Each is tested at the bound, one step
//! past it, and for the message naming what was refused. The block length is measured as the hub measures it at upload
//! (`np_cmd_authored_ms`, `np_cvns_block_s` in `firmware/hub_control/include/np_cmd_limits.h`): a command's own duration, or
//! the rest of the session when it has none, in whole seconds rounded up.

use neurone_npps_core::api::compile_json;
use neurone_npps_core::compiler::cervical_vns_ramps_s;
use neurone_npps_core::constants::hardware_limits as hw;
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";

fn request(params: Value, interval: Value, seconds: f64, acks: &[String]) -> Value {
    json!({
        "def": { "timingMode": { "type": "duration", "seconds": seconds },
                 "modalities": [{ "type": "cervical_vns", "params": params, "interval": interval }] },
        "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": UUID, "acknowledgedCautions": acks,
    })
}

/// Compile one cervical block. A long session is a caution the author acknowledges (`SWR-SS-02`); the acknowledgement is
/// not what these tests are about, so every caution the compiler names is acknowledged and the compile tried once more.
fn compile(params: Value, interval: Value, seconds: f64) -> Result<Vec<u8>, String> {
    match compile_json(&request(params.clone(), interval.clone(), seconds, &[]).to_string()) {
        Err(e) if e.contains("acknowledge as \"") => {
            let acks: Vec<String> = e.split("acknowledge as \"").skip(1).filter_map(|t| t.split('"').next()).map(str::to_string).collect();
            compile_json(&request(params, interval, seconds, &acks).to_string())
        }
        other => other,
    }
}

fn cvns(hz: Value) -> Value {
    json!({ "frequencyHz": hz, "intensityMilliamps": 1 })
}

fn continuous() -> Value {
    json!({ "intervalOnSeconds": 0 })
}

/// Refused, and the message carries every needle.
fn refused(r: Result<Vec<u8>, String>, needles: &[&str]) {
    let e = r.expect_err("must be refused");
    for n in needles {
        assert!(e.contains(n), "{e:?} does not mention {n:?}");
    }
}

fn ok(r: Result<Vec<u8>, String>) -> Vec<u8> {
    r.unwrap_or_else(|e| panic!("must compile: {e}"))
}

/// `#define NAME value` from a firmware header, as the number the firmware compiles with.
fn firmware_const(header: &str, name: &str) -> f64 {
    let path = format!("{}/../../firmware/{header}", env!("CARGO_MANIFEST_DIR"));
    let text = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{path}: {e}"));
    for line in text.lines() {
        let mut words = line.split_whitespace();
        if words.next() == Some("#define") && words.next() == Some(name) {
            return words.next().unwrap().trim_end_matches(['U', 'u']).parse().unwrap();
        }
    }
    panic!("{name} is not defined in {path}");
}

const CVNS_CONFIG_H: &str = "cervical_vns/include/np_cvns_config.h";

// @verifies REQ-NPPS-60
#[test]
fn a_cervical_frequency_below_the_1_hz_floor_is_refused_by_name_and_the_floor_compiles() {
    let msg = &["Cervical VNS", "frequencyHz", "1 Hz minimum", "CERVICAL_VNS_MIN_HZ", "not raised to fit"];
    refused(compile(cvns(json!(0.999)), continuous(), 600.0), msg);
    refused(compile(cvns(json!(0.5)), continuous(), 600.0), &["frequencyHz 0.5 Hz"]);
    refused(compile(cvns(json!(0)), continuous(), 600.0), &["frequencyHz 0 Hz"]);
    refused(compile(cvns(json!(-1)), continuous(), 600.0), &["frequencyHz -1 Hz"]);
    // The floor and the ceiling themselves compile, and the ceiling still refuses one step above it.
    ok(compile(cvns(json!(hw::CERVICAL_VNS_MIN_HZ)), continuous(), 600.0));
    ok(compile(cvns(json!(hw::CERVICAL_VNS_MAX_HZ)), continuous(), 600.0));
    refused(compile(cvns(json!(25.001)), continuous(), 600.0), &["Cervical VNS", "frequencyHz 25.001 Hz"]);
    // A missing frequency is refused as missing, not as a frequency below the floor.
    refused(compile(json!({ "intensityMilliamps": 1 }), continuous(), 600.0), &["frequencyHz is required"]);
}

// @verifies REQ-NPPS-60
#[test]
fn the_cores_cervical_frequency_floor_is_the_hubs() {
    assert_eq!(hw::CERVICAL_VNS_MIN_HZ, firmware_const(CVNS_CONFIG_H, "NP_CVNS_FREQ_HZ_MIN"));
    assert_eq!(hw::CERVICAL_VNS_MAX_HZ, firmware_const(CVNS_CONFIG_H, "NP_CVNS_FREQ_HZ_MAX"));
}

// @verifies REQ-NPPS-61#a
#[test]
fn a_cervical_block_no_longer_than_the_two_ramps_is_refused_not_lengthened() {
    let ramps = cervical_vns_ramps_s(hw::CERVICAL_VNS_RAMP_UP_SECONDS, hw::CERVICAL_VNS_RAMP_DOWN_SECONDS);
    assert_eq!(ramps, 15.0, "10 s up and 5 s down today");
    let msg = &["Block 1 (cervical_vns)", "runs 15 s", "ramps up for 10 s and down for 5 s", "longer than 15 s", "not lengthened", "cervical_block_too_short"];
    // A block with no interval runs to the session's end, so the session is its length.
    refused(compile(cvns(json!(25)), continuous(), ramps), msg);
    refused(compile(cvns(json!(25)), continuous(), 1.0), &["runs 1 s"]);
    ok(compile(cvns(json!(25)), continuous(), ramps + 1.0));
    // Whole seconds rounded up, as the hub measures them: 15.001 s is 16 s, and is long enough.
    ok(compile(cvns(json!(25)), continuous(), ramps + 0.001));
    // An on-interval is a block of its own at the hub, so each burst must be longer than the ramps.
    refused(compile(cvns(json!(25)), json!({ "intervalOnSeconds": ramps, "intervalOffSeconds": 30 }), 600.0), msg);
    ok(compile(cvns(json!(25)), json!({ "intervalOnSeconds": ramps + 1.0, "intervalOffSeconds": 30 }), 600.0));
    // A block that starts late runs only the rest of the session.
    refused(compile(cvns(json!(25)), json!({ "intervalOnSeconds": 0, "startOffsetSeconds": 600.0 - ramps }), 600.0), msg);
    ok(compile(cvns(json!(25)), json!({ "intervalOnSeconds": 0, "startOffsetSeconds": 600.0 - ramps - 1.0 }), 600.0));
}

// @verifies REQ-NPPS-61#b
#[test]
fn a_cervical_block_longer_than_the_librarys_16_bit_length_is_refused_not_cut() {
    let msg = &["Block 1 (cervical_vns)", "runs 65536 s", "65535 s", "16-bit length field", "not cut to fit", "cervical_block_too_long"];
    ok(compile(cvns(json!(25)), continuous(), 65535.0));
    refused(compile(cvns(json!(25)), continuous(), 65536.0), msg);
    // Rounded up: 65,535.001 s is 65,536 whole seconds.
    refused(compile(cvns(json!(25)), continuous(), 65535.001), msg);
    // One on-interval past the field, in a session long enough to hold it.
    refused(compile(cvns(json!(25)), json!({ "intervalOnSeconds": 65536, "intervalOffSeconds": 10, "repeatCount": 1 }), 70000.0), msg);
}

// @verifies REQ-NPPS-61#c
#[test]
fn the_cervical_ramps_are_the_librarys_and_the_shortest_block_follows_them() {
    assert_eq!(hw::CERVICAL_VNS_RAMP_UP_SECONDS, firmware_const(CVNS_CONFIG_H, "NP_CVNS_RAMP_UP_S"));
    assert_eq!(hw::CERVICAL_VNS_RAMP_DOWN_SECONDS, firmware_const(CVNS_CONFIG_H, "NP_CVNS_RAMP_DOWN_S"));
    // A function of the two ramps, never a figure beside them (CLAUDE.md §18): it moves when either moves.
    assert_eq!(cervical_vns_ramps_s(20.0, 5.0), 25.0);
    assert_eq!(cervical_vns_ramps_s(10.0, 0.0), 10.0);
    assert_eq!(cervical_vns_ramps_s(0.0, 0.0), 0.0);
}

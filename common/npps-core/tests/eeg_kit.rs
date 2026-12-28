//! The app's end of the EEG kit's channel as the bindings reach it (`eeg_kit.rs`), against the kit's end of the same crate.

use neurone_npps_core::api::migration_json;
use neurone_npps_core::eeg_message::{self, Sample, Source, CHANNELS};
use neurone_npps_core::hub_pairing::{self, AttemptStore, StoreError};
use neurone_npps_core::hub_session::{self, Content, Session, MAX_SEALED_LEN};
use neurone_npps_core::kit_message::{self, Ask, KitMessage, Place, Ratio, Reading, Status, Step, Stop};
use serde_json::{json, Value};

const CODE: &str = "31415926";

#[path = "support/eeg_session.rs"]
mod eeg_session;
use eeg_session::*;

struct Count(u32);
impl AttemptStore for Count {
    fn failures(&self) -> Result<u32, StoreError> {
        Ok(self.0)
    }
    fn set_failures(&mut self, n: u32) -> Result<(), StoreError> {
        self.0 = n;
        Ok(())
    }
}

fn open(kit: &Value, message: &[u8]) -> Value {
    ask(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", message)]).unwrap()
}

fn eeg(first: u32, source: Source, samples: &[Sample]) -> Vec<u8> {
    let mut out = [0; MAX_SEALED_LEN];
    let n = eeg_message::write(first, source, None, samples, &mut out).unwrap();
    out[..n].to_vec()
}

// @verifies REQ-SIMFW-40
// @verifies REQ-SIMFW-52#a
#[test]
fn the_printed_code_pairs_and_a_wrong_one_does_not() {
    let _turn = turn();
    let pair = |typed: &str| {
        let mut count = Count(0);
        let start = ask(json!({ "op": "eegKitPairStart" }), &[("code", typed.as_bytes()), ("secret", &APP), ("random", &random(96))]).unwrap();
        let (awaiting, reply) = hub_pairing::hub_reply(CODE, &mut count, true, &unhex(&start["message"]), &HUB, &mut Bytes(1)).unwrap();
        let keys = ask(json!({ "op": "eegKitPairReply", "kit": start["kit"] }), &[("message", &reply)]).unwrap();
        if keys["ok"] == false {
            // A refused pairing is over: nothing is left to go on with.
            assert_eq!(ask(json!({ "op": "eegKitRelease", "kit": start["kit"] }), &[]).unwrap()["released"], false);
            return keys;
        }
        let (entry, answer) = hub_pairing::hub_take_keys(awaiting, &mut count, true, &unhex(&keys["message"])).unwrap();
        assert_eq!(entry.x25519_pub, hub_pairing::x25519_public(&APP));
        assert_eq!(entry.role, hub_pairing::ROLE_USER);
        ask(json!({ "op": "eegKitPairResult", "kit": start["kit"] }), &[("message", &hub_pairing::hub_result(answer, 0))]).unwrap()
    };
    assert_eq!(unhex(&pair("3141-5926")["hub"]), hub_pairing::x25519_public(&HUB));
    assert_eq!(pair("3141 5927"), json!({ "ok": false, "refusal": "WrongCode" }));
    // A code that is no code is refused before anything is sent.
    let bad = ask(json!({ "op": "eegKitPairStart" }), &[("code", b"1234"), ("secret", &APP), ("random", &random(96))]).unwrap();
    assert_eq!(bad, json!({ "ok": false, "refusal": "BadCode" }));
}

// @verifies REQ-SIMFW-52#a
#[test]
fn the_code_the_key_and_a_message_are_never_taken_as_text() {
    let _turn = turn();
    for (op, field) in [("eegKitPairStart", "code"), ("eegKitStart", "secret"), ("eegKitOpen", "message")] {
        let mut req = json!({ "op": op, "kit": 1 });
        req[field] = json!("31415926");
        assert!(migration_json(&req.to_string()).unwrap_err().starts_with("hex_key_refused"), "{op}");
    }
}

// @verifies REQ-SIMFW-52#b
#[test]
fn only_a_sealed_message_of_the_session_gives_a_picture() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    let plain = eeg(0, Source::Electrodes, &[[100; CHANNELS]; 7]);
    // The same readings unsealed, whole or behind a sealed message's head, open nothing.
    assert_eq!(open(&kit, &plain)["ok"], false);
    let mut dressed = vec![hub_session::KIND_EEG, hub_session::VERSION, 0, 0, 0, 0, 0, 0, 0, 0];
    dressed.extend_from_slice(&plain);
    dressed.extend_from_slice(&[0; 16]);
    assert_eq!(open(&kit, &dressed), json!({ "ok": false, "refusal": "Tampered" }));
    // Before the description there is no scale, so no picture.
    let early = sealed(&mut hub, Content::Eeg, &plain);
    assert_eq!(open(&kit, &early), json!({ "ok": false, "refusal": "NoDescription" }));
    let d = open(&kit, &sealed(&mut hub, Content::Description, &description().write()));
    assert_eq!((&d["what"], &d["description"]["channels"][8], &d["description"]["rateHz"]), (&json!("description"), &json!("Oz"), &json!(500)));
    let lost = sealed(&mut hub, Content::Eeg, &eeg(0, Source::Electrodes, &[[100; CHANNELS]; 7]));
    let shown = open(&kit, &sealed(&mut hub, Content::Eeg, &eeg(7, Source::Electrodes, &[[100; CHANNELS]; 7])));
    assert_eq!((&shown["what"], &shown["missing"]), (&json!("eeg"), &json!(1)));
    assert_eq!(shown["eeg"]["gap"], json!({ "first": 0, "missing": 7 }));
    assert_eq!(shown["eeg"]["microvolts"].as_array().unwrap().len(), 7);
    assert_eq!(shown["eeg"]["overloaded"], json!([]));
    let mut off = [[100; CHANNELS]; 2];
    off[1][4] = -(1 << 23);
    let shown = open(&kit, &sealed(&mut hub, Content::Eeg, &eeg(14, Source::Electrodes, &off)));
    assert_eq!(shown["eeg"]["overloaded"], json!([4]), "one sample past the range is enough");
    // The late one is refused, and the session goes on.
    assert_eq!(open(&kit, &lost), json!({ "ok": false, "refusal": "Old" }));
    let end = open(&kit, &hub.end().unwrap());
    assert_eq!((&end["what"], &end["missing"]), (&json!("end"), &json!(0)));
    assert!(ask(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", &plain)]).is_err());
}

fn say(kit: &Value, hub: &mut Session, m: KitMessage) -> Value {
    let mut plain = [0; kit_message::MAX_LEN];
    let len = m.write(&mut plain);
    open(kit, &sealed(hub, Content::Command, &plain[..len]))
}

/// The kit's figures for an electrode of `kohm`, with a current of `nanoamps` and what was built in before it.
fn reading(place: Place, kohm: f64, nanoamps: f64) -> Reading {
    let nanovolts = |k: f64| (nanoamps * k * 1000.0) as i32;
    Reading { place, overloaded: false, in_phase: nanovolts(601.0 + kohm), quadrature: 0, doubt: 0, sense_nanovolts: nanovolts(201.0) as u32, sense_doubt: 0, sense_ohm: 201_000, zero: Some(Ratio { real: 2_990_050, imaginary: 0 }) }
}

// @verifies REQ-SIMFW-52#c
#[test]
fn each_electrode_is_judged_alone_from_the_kits_own_figures() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    let step = |c: u8| KitMessage::Step(Step { driven: Place::Channel(c), first: 0, picoamperes: 6000, samples_per_cycle: 64, before_ohm: 601_000 });
    assert_eq!(say(&kit, &mut hub, step(3)), json!({ "ok": true, "missing": 0, "what": "step", "place": 3 }));
    // Plain resistors, whatever the current is within its 20 %: each is judged as the resistor it is, with the reading's own error on top.
    for nanoamps in [4.8, 6.0, 7.2] {
        for (kohm, word) in [(0.0, "goodEnough"), (25.0, "goodEnough"), (30.0, "goodEnough"), (35.0, "usable"), (70.0, "usable"), (150.0, "poor")] {
            let found = say(&kit, &mut hub, KitMessage::Reading(reading(Place::Channel(3), kohm, nanoamps)));
            assert_eq!((&found["what"], &found["place"], &found["found"]["word"], &found["why"]), (&json!("contact"), &json!(3), &json!(word), &Value::Null), "{kohm}");
            assert!(found["found"]["kohm"].as_f64().unwrap() >= kohm + 7.8);
        }
    }
    // The same size as a capacitor is no better.
    let mut lagging = |kohm: f64| {
        let r = Reading { quadrature: (-6.0 * kohm * 1000.0) as i32, ..reading(Place::Channel(3), 0.0, 6.0) };
        say(&kit, &mut hub, KitMessage::Reading(r))["found"].clone()
    };
    assert_eq!([lagging(30.0), lagging(60.0)], [json!({ "word": "goodEnough", "kohm": 38 }), json!({ "word": "usable", "kohm": 68 })]);
    let r = reading(Place::Bias, 10.0, 6.0);
    let mut why = |r: Reading| {
        let found = say(&kit, &mut hub, KitMessage::Reading(r));
        assert_eq!(found["place"], 10);
        (found["found"]["word"].clone(), found["why"].clone())
    };
    assert_eq!(why(Reading { overloaded: true, ..r }), (json!("off"), Value::Null));
    assert_eq!(why(Reading { sense_nanovolts: 40, sense_doubt: 50, ..r }), (Value::Null, json!("noCurrent")));
    assert_eq!(why(Reading { zero: None, ..r }), (Value::Null, json!("noZero")), "without the net's zero there is nothing to compare with");
    assert_eq!(why(reading(Place::Bias, -5.0, 6.0)).0, json!("goodEnough"), "inside the zero's own error");
    assert_eq!(why(reading(Place::Bias, -20.0, 6.0)), (Value::Null, json!("belowZero")));
    release(&kit);
    // Where the words change is the app's to set.
    let (kit, mut hub) = session(json!({ "goodEnoughKohm": 10.0, "usableKohm": 20.0 }));
    assert_eq!(say(&kit, &mut hub, KitMessage::Reading(reading(Place::Channel(0), 30.0, 6.0)))["found"]["word"], "poor");
    release(&kit);
}

// @verifies REQ-SIMFW-52#d
#[test]
fn the_kits_state_and_why_it_stopped_reach_the_app_and_nothing_unknown_does() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    let status = Status { next: 1, micros: 2, battery_millivolts: 5300, supply_millivolts: 5000, battery_low: true, lost: 0, dropped: 0 };
    assert_eq!(say(&kit, &mut hub, KitMessage::Status(status)), json!({ "ok": true, "missing": 0, "what": "status", "batteryLow": true }));
    for why in Stop::ALL {
        assert_eq!(say(&kit, &mut hub, KitMessage::Stopped(why)), json!({ "ok": true, "missing": 0, "what": "stopped", "why": format!("{why:?}") }));
    }
    for bad in [&[9u8, 1][..], &[4, 99], &[]] {
        assert_eq!(open(&kit, &sealed(&mut hub, Content::Command, bad)), json!({ "ok": false, "refusal": "Command" }));
    }
    assert_eq!(say(&kit, &mut hub, KitMessage::Ask(Ask::Stop))["refusal"], "Command", "a kit asks for nothing");
    release(&kit);
}

// @verifies REQ-SIMFW-52#d
#[test]
fn a_request_leaves_the_app_sealed_and_the_kit_reads_it() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    let request = |name: &str| ask(json!({ "op": "eegKitAsk", "kit": kit, "ask": name }), &[]);
    for (name, what) in [("checkContact", Ask::CheckContact), ("electrodes", Ask::Electrodes), ("testSignal", Ask::TestSignal), ("storeZeros", Ask::StoreZeros), ("recheck", Ask::Recheck), ("stop", Ask::Stop)] {
        let message = unhex(&request(name).unwrap()["message"]);
        let mut plain = [0; MAX_SEALED_LEN];
        let hub_session::What::Message(Content::Command, len) = hub.open(&message, &mut plain).unwrap().what else { panic!("a command") };
        assert_eq!(KitMessage::read(&plain[..len]), Ok(KitMessage::Ask(what)));
    }
    assert!(request("driveBias").is_err());
    release(&kit);
    assert!(request("stop").is_err(), "and none without a session");
}

// @verifies REQ-SIMFW-52#b
#[test]
fn a_kit_the_app_is_not_paired_with_cannot_answer() {
    let _turn = turn();
    let hub: String = hub_pairing::x25519_public(&HUB).iter().map(|b| format!("{b:02x}")).collect();
    let start = || ask(json!({ "op": "eegKitStart", "hub": hub, "mainsHz": null, "contact": null }), &[("secret", &APP), ("random", &random(32))]).unwrap();
    let other = start();
    let answer = |message: &[u8]| ask(json!({ "op": "eegKitAnswer", "kit": other["kit"] }), &[("message", message)]);
    // A reading of the session before, still on its way, is not an answer and does not end the start.
    assert_eq!(answer(&[hub_session::KIND_EEG; 200]).unwrap(), json!({ "ok": false, "refusal": "NotThisStep" }));
    let mut forged = [6u8; hub_session::ANSWER_LEN];
    forged[0] = hub_session::KIND_ANSWER;
    assert_eq!(answer(&forged).unwrap()["ok"], false);
    assert!(answer(&forged).is_err(), "a refused start is over");
    // The table is small and says so, so a forgotten kit is found and not piled up.
    let kits: Vec<Value> = (0..4).map(|_| start()["kit"].clone()).collect();
    assert_eq!(ask(json!({ "op": "eegKitStart", "hub": hub, "mainsHz": null, "contact": null }), &[("secret", &APP), ("random", &random(32))]).unwrap_err(), "too_many_kits");
    kits.iter().for_each(release);
}

//! The app's end of the EEG kit's channel as the bindings reach it (`eeg_kit.rs`), against the kit's end of the same crate.

use std::sync::{Mutex, MutexGuard};

use neurone_npps_core::api::{migration_json, migration_secret_json};
use neurone_npps_core::eeg_message::{self, Description, Sample, Site, Source, CHANNELS};
use neurone_npps_core::hub_pairing::{self, AttemptStore, StoreError};
use neurone_npps_core::hub_session::{self, Content, Session, MAX_SEALED_LEN};
use rand_core::{CryptoRng, RngCore};
use serde_json::{json, Value};

const CODE: &str = "31415926";
const APP: [u8; 32] = [7; 32];
const HUB: [u8; 32] = [9; 32];

/// The core holds a few kits for the whole process, so the tests take turns.
fn turn() -> MutexGuard<'static, ()> {
    static TURN: Mutex<()> = Mutex::new(());
    TURN.lock().unwrap_or_else(|p| p.into_inner())
}

struct Bytes(u8);
impl RngCore for Bytes {
    fn next_u32(&mut self) -> u32 {
        rand_core::impls::next_u32_via_fill(self)
    }
    fn next_u64(&mut self) -> u64 {
        rand_core::impls::next_u64_via_fill(self)
    }
    fn fill_bytes(&mut self, out: &mut [u8]) {
        for b in out {
            self.0 = self.0.wrapping_mul(29).wrapping_add(41);
            *b = self.0;
        }
    }
    fn try_fill_bytes(&mut self, out: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(out);
        Ok(())
    }
}
impl CryptoRng for Bytes {}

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

fn ask(mut req: Value, secrets: &[(&str, &[u8])]) -> Result<Value, String> {
    let mut framed = vec![];
    for (i, (field, bytes)) in secrets.iter().enumerate() {
        req[*field] = json!({ "$secret": i });
        framed.extend_from_slice(&(bytes.len() as u32).to_be_bytes());
        framed.extend_from_slice(bytes);
    }
    migration_secret_json(&req.to_string(), &framed).map(|(a, _)| serde_json::from_str(&a).unwrap())
}

fn unhex(v: &Value) -> Vec<u8> {
    let s = v.as_str().unwrap();
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

fn random(n: usize) -> Vec<u8> {
    let mut out = vec![0; n];
    Bytes(3).fill_bytes(&mut out);
    out
}

fn description() -> Description {
    let site = |n: &str| Site::new(n).unwrap();
    Description::new(4_500_000, 24, 500, site("FCz"), ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(site)).unwrap()
}

/// A session between the app's end, by its handle, and the kit's.
fn session(contact: Value) -> (Value, Session) {
    let hub = hub_pairing::x25519_public(&HUB);
    let hub: String = hub.iter().map(|b| format!("{b:02x}")).collect();
    let started = ask(json!({ "op": "eegKitStart", "hub": hub, "mainsHz": 60, "contact": contact }), &[("secret", &APP), ("random", &random(32))]).unwrap();
    let app = hub_pairing::x25519_public(&APP);
    let (starting, answer) = hub_session::hub_answer(&unhex(&started["message"]), &HUB, |k| *k == app, &mut Bytes(5)).unwrap();
    let kit = started["kit"].clone();
    let confirmed = ask(json!({ "op": "eegKitAnswer", "kit": kit }), &[("message", &answer)]).unwrap();
    (kit, starting.confirmed(&unhex(&confirmed["message"])).unwrap())
}

fn open(kit: &Value, message: &[u8]) -> Value {
    ask(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", message)]).unwrap()
}

fn sealed(s: &mut Session, content: Content, plain: &[u8]) -> Vec<u8> {
    let mut out = [0; MAX_SEALED_LEN];
    let n = s.seal(content, plain, &mut out).unwrap();
    out[..n].to_vec()
}

fn eeg(first: u32, source: Source, samples: &[Sample]) -> Vec<u8> {
    let mut out = [0; MAX_SEALED_LEN];
    let n = eeg_message::write(first, source, None, samples, &mut out).unwrap();
    out[..n].to_vec()
}

fn release(kit: &Value) {
    assert_eq!(ask(json!({ "op": "eegKitRelease", "kit": kit }), &[]).unwrap()["released"], true);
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

// @verifies REQ-SIMFW-52#c
#[test]
fn the_app_judges_contact_from_the_raw_samples_of_the_check() {
    let _turn = turn();
    let settings = json!({ "samplesPerCycle": 16, "beforeKohm": 100.0, "nanoamps": 6.0, "tolerance": 0.01 });
    let kohm = [2.0, 1.0, 20.0, 60.0, 1000.0, 2.0, 2.0, 2.0, 2.0];
    let sample = |n: u32| -> Sample {
        let sign = if n % 16 < 8 { 1.0 } else { -1.0 };
        std::array::from_fn(|c| (sign * 6.0 * (100.0 + kohm[c]) / description().microvolts(1)) as i32)
    };
    let words = |settings: Value, source: Source, lose: Option<u32>| {
        let (kit, mut hub) = session(settings);
        open(&kit, &sealed(&mut hub, Content::Description, &description().write()));
        let mut words = vec![];
        for m in 0..130u32 {
            let samples: Vec<Sample> = (m * 4..m * 4 + 4).map(sample).collect();
            let message = sealed(&mut hub, Content::Eeg, &eeg(m * 4, source, &samples));
            if lose != Some(m) {
                let contact = open(&kit, &message)["eeg"]["contact"].clone();
                if !contact.is_null() {
                    words.push(contact);
                }
            }
        }
        release(&kit);
        words
    };
    assert_eq!(words(settings.clone(), Source::ContactCheck, None), [json!(["good", "good", "poor", "poor", "off", "good", "good", "good", "good"])]);
    // A lost message breaks the cycles, so the check starts again and 520 samples are too few.
    assert!(words(settings.clone(), Source::ContactCheck, Some(60)).is_empty());
    // Never from the wearer's signal, and never without the kit's figures.
    assert!(words(settings, Source::Electrodes, None).is_empty());
    assert!(words(Value::Null, Source::ContactCheck, None).is_empty());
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

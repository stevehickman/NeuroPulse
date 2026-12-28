//! **The EEG kit's real firmware against the apps' real end of the channel**, so the two cannot drift apart: the kit program
//! (`firmware/eeg_kit/`) on its own pretend converters and head, and the app through the operations every binding uses (`common/npps-core/src/eeg_kit.rs`).
//!
//! No chip, no radio, no amplifier and no person is behind it, and what it shows is not evidence about a kit (`REQ-SIMFW-06`).

#[path = "../../npps-core/tests/support/eeg_session.rs"]
#[allow(dead_code)]
mod app;
#[path = "../../../firmware/eeg_kit/tests/support/mod.rs"]
#[allow(dead_code)]
mod support;

use app::{ask, random, turn, unhex, APP};
use serde_json::{json, Value};
use support::Test;

/// A session of the app with the kit: its handle, and every message the app opened, in order.
struct Seen {
    kit: Value,
    all: Vec<Value>,
}

impl Seen {
    fn run(&mut self, t: &mut Test, seconds: f64) {
        for _ in 0..(seconds * 20.0) as usize {
            t.run(0.05, None);
            while let Some(m) = t.take() {
                if self.all.last().is_some_and(|m| m["what"] == "end") {
                    panic!("a message after the end");
                }
                let opened = ask(json!({ "op": "eegKitOpen", "kit": self.kit }), &[("message", &m)]).unwrap();
                assert_eq!(opened["ok"], true, "{opened}");
                self.all.push(opened);
            }
        }
    }

    fn ask(&self, t: &mut Test, what: &str) {
        t.tell(&unhex(&ask(json!({ "op": "eegKitAsk", "kit": self.kit, "ask": what }), &[]).unwrap()["message"]));
    }

    fn of(&self, what: &str) -> Vec<&Value> {
        self.all.iter().filter(|m| m["what"] == what).collect()
    }

    fn sources(&self) -> Vec<String> {
        let mut out: Vec<String> = self.of("eeg").iter().map(|m| m["eeg"]["source"].as_str().unwrap().to_string()).collect();
        out.dedup();
        out
    }
}

fn paired() -> (Test, String) {
    let mut t = Test::new();
    t.connect();
    t.press();
    let start = ask(json!({ "op": "eegKitPairStart" }), &[("code", b"3141 5926"), ("secret", &APP), ("random", &random(96))]).unwrap();
    t.tell(&unhex(&start["message"]));
    let keys = ask(json!({ "op": "eegKitPairReply", "kit": start["kit"] }), &[("message", &t.take().unwrap())]).unwrap();
    t.tell(&unhex(&keys["message"]));
    let done = ask(json!({ "op": "eegKitPairResult", "kit": start["kit"] }), &[("message", &t.take().unwrap())]).unwrap();
    (t, done["hub"].as_str().unwrap().to_string())
}

fn session(t: &mut Test, hub: &str) -> Seen {
    let started = ask(json!({ "op": "eegKitStart", "hub": hub, "mainsHz": 60, "contact": null }), &[("secret", &APP), ("random", &random(32))]).unwrap();
    t.tell(&unhex(&started["message"]));
    let confirm = ask(json!({ "op": "eegKitAnswer", "kit": started["kit"] }), &[("message", &t.take().unwrap())]).unwrap();
    t.tell(&unhex(&confirm["message"]));
    Seen { kit: started["kit"].clone(), all: vec![] }
}

fn bench(t: &mut Test, hub: &str, what: &str) -> Value {
    let mut s = session(t, hub);
    s.ask(t, what);
    s.run(t, 46.0);
    assert!(!s.sources().contains(&"electrodes".to_string()), "no EEG from a bench check");
    assert_eq!(s.all.last().unwrap()["what"], "end");
    s.of("stopped")[0]["why"].clone()
}

fn words(s: &Seen) -> Vec<(Value, Value)> {
    let mut words = vec![(Value::Null, Value::Null); 11];
    s.of("contact").iter().for_each(|c| words[c["place"].as_u64().unwrap() as usize] = (c["found"]["word"].clone(), c["found"]["kohm"].clone()));
    words
}

/// What a kit does until its zeros are saved, and after a possible short, in the words the app gets.
// @verifies REQ-SIMFW-52#c
// @verifies REQ-FWEEG-09#a,b,c
#[test]
fn the_firmware_and_the_app_agree_on_what_is_refused_and_what_clears_it() {
    let _turn = turn();
    let (mut t, hub) = paired();
    let refused = |t: &mut Test, why: &str| {
        let mut s = session(t, &hub);
        s.ask(t, "electrodes");
        s.run(t, 3.0);
        assert_eq!((&s.of("stopped")[0]["why"], s.sources().len()), (&json!(why), 0));
    };
    refused(&mut t, "NoZeros");
    assert_eq!(bench(&mut t, &hub, "recheck"), "NoZeros");
    assert_eq!(bench(&mut t, &hub, "storeZeros"), "ZerosKept");
    t.bench.world().head.guard[4] = 501e3;
    let mut s = session(&mut t, &hub);
    s.run(&mut t, 46.0);
    assert_eq!((&s.of("stopped")[0]["why"], s.sources()), (&json!("ResistorShort"), vec!["contactCheck".to_string()]));
    t.bench.world().head.guard[4] = 601e3;
    let mut t = t.power_cycle();
    t.connect();
    refused(&mut t, "ResistorShort");
    t.bench.world().head.site[6] = 50e3;
    assert_eq!(bench(&mut t, &hub, "recheck"), "NetNotPassed");
    refused(&mut t, "ResistorShort");
    t.bench.world().head.site[6] = 0.0;
    assert_eq!(bench(&mut t, &hub, "recheck"), "NetPassed");
    let mut s = session(&mut t, &hub);
    s.run(&mut t, 46.0);
    assert_eq!(s.sources(), ["contactCheck", "electrodes"]);
    assert!(words(&s).iter().all(|w| w.0 == "goodEnough"), "the app judges what passed the same");
}

/// The bench's part: zeros with 0 ohm at every electrode, then a head on, then the wearer's session.
// @verifies REQ-SIMFW-52#c
// @verifies REQ-SIMFW-52#d
#[test]
fn the_firmware_and_the_app_agree_from_the_zeros_to_the_words() {
    let _turn = turn();
    let (mut t, hub) = paired();
    assert_eq!(bench(&mut t, &hub, "storeZeros"), "ZerosKept");

    {
        let mut w = t.bench.world();
        w.head.site = [5e3, 10e3, 30e3, 70e3, 150e3, 150e3, 5e3, 5e3, 20e3];
        // 62 kohm in all at the current's frequency, of which 25 are a resistance.
        w.head.site_farad[5] = 300e-9;
        (w.head.reference, w.head.bias) = (12e3, 60e3);
    }
    let mut s = session(&mut t, &hub);
    s.run(&mut t, 46.0);
    let steps: Vec<u64> = s.of("step").iter().map(|m| m["place"].as_u64().unwrap()).collect();
    assert_eq!(steps, (0..10).collect::<Vec<_>>(), "one electrode at a time, each named");
    let found = words(&s);
    let (good, usable, poor) = ("goodEnough", "usable", "poor");
    assert_eq!(found.iter().map(|w| w.0.clone()).collect::<Vec<_>>(), [good, good, good, usable, poor, usable, good, good, good, good, usable]);
    // The bench's test resistors, each with the reading's 7.8 kohm on top, and the capacitor by its whole size.
    assert_eq!([2, 3, 4, 5].map(|i: usize| found[i].1.as_i64().unwrap()), [38, 78, 158, 70]);

    s.ask(&mut t, "testSignal");
    s.run(&mut t, 3.0);
    s.ask(&mut t, "electrodes");
    s.run(&mut t, 3.0);
    assert_eq!(s.sources(), ["contactCheck", "electrodes", "testSignal", "electrodes"]);

    assert!(s.of("status").iter().all(|m| m["batteryLow"] == false) && !s.of("status").is_empty());
    t.bench.world().battery = 5300;
    s.run(&mut t, 2.5);
    assert_eq!(s.of("status").last().unwrap()["batteryLow"], true);
    t.bench.world().net = false;
    s.run(&mut t, 2.5);
    assert_eq!((&s.of("stopped")[0]["why"], &s.all.last().unwrap()["what"]), (&json!("NetOut"), &json!("end")));
}

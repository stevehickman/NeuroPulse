//! A recording of the EEG kit's signal: its parts, and the EDF+ copy (`eeg_recording.rs`), through the entry point the apps use.
//! The EDF+ file is read back by a reader written here from the format's own description, which shares nothing with the writer.

use neurone_npps_core::api::migration_secret_json;
use neurone_npps_core::eeg_message::{self, Sample, Source, CHANNELS};
use neurone_npps_core::hub_session::MAX_SEALED_LEN;
use serde_json::{json, Value};
use std::f64::consts::PI;

#[path = "support/eeg_session.rs"]
mod eeg_session;
use eeg_session::*;

const NAMES: [&str; CHANNELS] = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"];
/// 2026-12-28.
const DAY: i32 = 20_815;

/// A steady electrode level of up to 60 mV, a slow drift and a 10 Hz wave, in the amplifier's own steps.
fn reading(n: u32) -> Sample {
    let t = n as f64 / 500.0;
    std::array::from_fn(|c| {
        let uv = 15_000.0 * (c as f64 - 4.0) + 30.0 * t + (10.0 + 10.0 * c as f64) * (2.0 * PI * 10.0 * t).sin();
        (uv / description().microvolts(1)).round() as i32
    })
}

fn eeg(first: u32, source: Source, samples: &[Sample]) -> Vec<u8> {
    let mut out = [0; MAX_SEALED_LEN];
    let n = eeg_message::write(first, source, None, samples, &mut out).unwrap();
    out[..n].to_vec()
}

/// Record the samples `from..to` in messages of seven, but for the messages that begin inside `lost`.
fn record(simulated: bool, source: Source, from: u32, to: u32, lost: &[std::ops::Range<u32>]) -> (Vec<Vec<u8>>, Vec<Vec<u8>>, Value) {
    let (kit, mut hub) = session(Value::Null);
    let refused = ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": simulated, "day": DAY }), &[]).unwrap().0;
    assert_eq!(refused, json!({ "ok": false, "refusal": "NoDescription" }), "no scale, no recording");
    sealed_message(&kit, &mut hub, None);
    // Shown and not recorded: nothing is kept before the start.
    assert!(from == 0 || sealed_message(&kit, &mut hub, Some(&eeg(0, source, &[reading(0)])))["eeg"]["recording"].is_null());
    let started = ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": simulated, "day": DAY }), &[]).unwrap().0;
    assert_eq!(started, json!({ "ok": true }));
    let (mut parts, mut sent, mut state) = (vec![], vec![], Value::Null);
    let part = |last: bool| {
        let (answer, mut bytes) = ask_full(json!({ "op": "eegKitRecordPart", "kit": kit, "last": last }), &[]).unwrap();
        (!answer["part"].is_null()).then(|| bytes.remove(0))
    };
    let mut at = from;
    while at < to {
        let n = 7.min(to - at);
        if !lost.iter().any(|l| l.contains(&at)) {
            let plain = eeg(at, source, &(at..at + n).map(reading).collect::<Vec<_>>());
            state = sealed_message(&kit, &mut hub, Some(&plain))["eeg"]["recording"].clone();
            sent.push(plain);
            if state["full"] == true {
                parts.extend(part(false));
            }
        }
        at += n;
    }
    parts.extend(part(true));
    release(&kit);
    (parts, sent, state)
}

fn edf(parts: &[Vec<u8>]) -> Result<Vec<u8>, String> {
    let refs: Vec<Value> = (0..parts.len()).map(|i| json!({ "$secret": i })).collect();
    let mut framed = vec![];
    for p in parts {
        framed.extend_from_slice(&(p.len() as u32).to_be_bytes());
        framed.extend_from_slice(p);
    }
    let (_, out) = migration_secret_json(&json!({ "op": "eegRecordingEdf", "parts": refs }).to_string(), &framed)?;
    Ok(out[4..].to_vec())
}

// ─── the independent reader ────────────────────────────────────────────────────────────────────────────────────────────

struct Signal {
    label: String,
    transducer: String,
    unit: String,
    prefilter: String,
    /// Every sample with its second, by the file's own record times.
    samples: Vec<(f64, i16, f64)>,
}

struct Edf {
    patient: String,
    recording: String,
    date: String,
    time: String,
    kind: String,
    signals: Vec<Signal>,
    /// Onset, length and text.
    notes: Vec<(f64, f64, String)>,
}

fn read_edf(file: &[u8]) -> Edf {
    assert!(file[..256 * 11].iter().all(|b| (32..127).contains(b)), "the header is printable ASCII");
    let at = std::cell::Cell::new(0);
    let field = |width: usize| {
        let s = std::str::from_utf8(&file[at.get()..at.get() + width]).unwrap().trim_end().to_string();
        at.set(at.get() + width);
        s
    };
    let number = |s: String| s.parse::<f64>().unwrap_or_else(|_| panic!("a number: {s}"));
    assert_eq!(field(8), "0");
    let (patient, recording, date, time) = (field(80), field(80), field(8), field(8));
    let head = number(field(8)) as usize;
    let kind = field(44);
    let (records, seconds, n) = (number(field(8)) as usize, number(field(8)), number(field(4)) as usize);
    assert_eq!(head, 256 * (n + 1));
    let column = |width: usize| (0..n).map(|_| field(width)).collect::<Vec<_>>();
    let (labels, transducers, units) = (column(16), column(80), column(8));
    let [low, high, first, last] = [0; 4].map(|_| column(8).into_iter().map(number).collect::<Vec<_>>());
    let (prefilters, counts) = (column(80), column(8).into_iter().map(|s| number(s) as usize).collect::<Vec<_>>());
    column(32);
    assert_eq!(at.get(), head);
    let mut signals: Vec<Signal> = (0..n)
        .map(|i| Signal { label: labels[i].clone(), transducer: transducers[i].clone(), unit: units[i].clone(), prefilter: prefilters[i].clone(), samples: vec![] })
        .collect();
    let mut notes = vec![];
    let record = counts.iter().sum::<usize>() * 2;
    assert_eq!(file.len(), head + records * record, "the file is as long as it says");
    let mut before = -1.0;
    for r in 0..records {
        let mut rest = &file[head + r * record..head + (r + 1) * record];
        let mut starts = None;
        let mut rows = vec![];
        for (i, count) in counts.iter().enumerate() {
            let (own, after) = rest.split_at(count * 2);
            rest = after;
            if labels[i] != "EDF Annotations" {
                rows.push((i, own));
                continue;
            }
            for tal in own.split(|b| *b == 0).filter(|t| !t.is_empty()) {
                let fields: Vec<&str> = std::str::from_utf8(tal).unwrap().split('\u{14}').collect();
                let (onset, length) = fields[0].split_once('\u{15}').unwrap_or((fields[0], "0"));
                assert!(onset.starts_with('+') && fields.last() == Some(&""), "{tal:?}");
                let onset: f64 = onset.parse().unwrap();
                // The first of a record has an empty text and is the record's own time.
                starts.get_or_insert_with(|| {
                    assert_eq!(fields[1], "");
                    onset
                });
                for text in fields[1..].iter().filter(|t| !t.is_empty()) {
                    notes.push((onset, length.parse().unwrap(), text.to_string()));
                }
            }
        }
        let starts = starts.expect("every record has its time");
        assert!(starts > before && (kind == "EDF+D" || starts == r as f64 * seconds));
        before = starts;
        for (i, own) in rows {
            for (k, b) in own.chunks(2).enumerate() {
                let digital = i16::from_le_bytes([b[0], b[1]]);
                let physical = low[i] + (digital as f64 - first[i]) * (high[i] - low[i]) / (last[i] - first[i]);
                signals[i].samples.push((starts + k as f64 * seconds / counts[i] as f64, digital, physical));
            }
        }
    }
    signals.retain(|s| s.label != "EDF Annotations");
    Edf { patient, recording, date, time, kind, signals, notes }
}

/// What the high-pass at 0.1 Hz leaves, worked out here on its own from the readings: the filter of the analogue RC, by its steps.
fn without_drift(c: usize, numbers: &[u32]) -> Vec<f64> {
    let k = (PI * 0.1 / 500.0).tan();
    let (mut y, mut x0) = (0.0, None);
    let mut before = None;
    numbers
        .iter()
        .map(|n| {
            let x = description().microvolts(reading(*n)[c]);
            if before.is_some_and(|b| b + 1 != *n) {
                (y, x0) = (0.0, None);
            }
            y = ((1.0 - k) * y + (x - x0.unwrap_or(x))) / (1.0 + k);
            (x0, before) = (Some(x), Some(*n));
            y
        })
        .collect()
}

// ─── the tests ─────────────────────────────────────────────────────────────────────────────────────────────────────────

// @verifies REQ-SIMFW-53#a
#[test]
fn every_part_holds_the_kits_own_bytes_and_a_gap_stays_a_gap() {
    let _turn = turn();
    let (parts, sent, state) = record(false, Source::Electrodes, 1_000, 34_000, &[5_000..5_300]);
    assert_eq!(parts.len(), 3, "30 seconds in each");
    assert_eq!((&state["seconds"], &state["closed"]), (&json!(66), &Value::Null));
    let head = 4 + 1 + 4 + 1 + 1 + 4 + 8 + 1 + 8 + 8 + 27 + 48;
    let mut kept = vec![];
    for (i, p) in parts.iter().enumerate() {
        assert_eq!((&p[..5], p[8] as usize, p[9]), (&b"NEKR\x02"[..], i, (i == 2) as u8), "its number, and the last says so");
        let mut rest = &p[head..];
        while !rest.is_empty() {
            let len = u16::from_be_bytes([rest[0], rest[1]]) as usize;
            kept.push(rest[2..2 + len].to_vec());
            rest = &rest[2 + len..];
        }
    }
    assert!(kept == sent, "the bytes the kit sealed, in order, and nothing for what was lost");
    let info = |a: &[u8], b: &[u8]| ask_full(json!({ "op": "eegRecordingInfo" }), &[("first", a), ("final", b)]).map(|x| x.0);
    assert_eq!(info(&parts[0], &parts[2]).unwrap(), json!({ "day": DAY, "source": "electrodes", "simulated": false, "seconds": 65, "complete": true }));
    assert_eq!(info(&parts[0], &parts[1]).unwrap()["complete"], false, "a recording that stopped early says so");
    assert!(info(&parts[1], &parts[2]).is_err());
}

// @verifies REQ-SIMFW-53#b
#[test]
fn the_source_is_in_every_part_and_nothing_makes_a_recording_look_live() {
    let _turn = turn();
    for (simulated, source, word, said) in [
        (true, Source::Electrodes, "electrodes", "Simulated signal, no person"),
        (false, Source::TestSignal, "testSignal", "Test signal from the kit, no person"),
        (false, Source::ContactCheck, "contactCheck", "Contact check, not EEG"),
    ] {
        let (parts, ..) = record(simulated, source, 7, 20_000, &[]);
        let mut kit = Value::Null;
        for p in &parts {
            let mut req = json!({ "op": "eegPlay" });
            if !kit.is_null() {
                req["kit"] = kit;
            }
            let shown = ask_full(req, &[("part", p)]).unwrap().0;
            assert_eq!((&shown["source"], &shown["simulated"]), (&json!(word), &json!(simulated)));
            assert!(shown["microvolts"].is_null() && shown["what"].is_null(), "not the shape of a live message");
            kit = shown["kit"].clone();
        }
        // A recording being shown is no session: a message is not opened by it, and it is not a kit's.
        assert!(ask_full(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", &parts[0])]).is_err());
        release(&kit);
        let file = read_edf(&edf(&parts).unwrap());
        assert!(file.signals.iter().all(|s| s.transducer == said));
        assert!(file.recording.ends_with(&said.replace(',', "").replace(' ', "_")), "{}", file.recording);
        assert_eq!(file.notes[0], (0.0, 0.0, said.to_string()));
        // A source nobody knows, or two in one recording, is refused and never guessed.
        for (at, to) in [(10, 0), (10, 9), (9, 4), (4, 1), (4, 3)] {
            let mut bad = parts.clone();
            bad[0][at] = to;
            assert!(edf(&bad).is_err());
        }
        let mut other = parts.clone();
        other[0][9] ^= 2;
        assert!(edf(&other).is_err(), "one part says a person, another does not");
    }
}

// @verifies REQ-SIMFW-53#b
#[test]
fn a_message_from_another_source_closes_the_recording() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    sealed_message(&kit, &mut hub, None);
    ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": false, "day": DAY }), &[]).unwrap();
    assert!(ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": true, "day": DAY }), &[]).is_err(), "one at a time, so its mark cannot be changed");
    let mut say = |first: u32, source: Source| sealed_message(&kit, &mut hub, Some(&eeg(first, source, &[reading(first)])))["eeg"]["recording"].clone();
    assert_eq!(say(0, Source::Electrodes)["closed"], Value::Null);
    assert_eq!(say(1, Source::ContactCheck)["closed"], "source");
    assert_eq!(say(2, Source::Electrodes)["closed"], "source", "and it stays closed");
    let (_, bytes) = ask_full(json!({ "op": "eegKitRecordPart", "kit": kit, "last": true }), &[]).unwrap();
    assert_eq!(read_edf(&edf(&bytes).unwrap()).notes.last().unwrap().0, 0.002, "one sample");
    assert!(ask_full(json!({ "op": "eegKitRecordPart", "kit": kit, "last": true }), &[]).is_err());
    release(&kit);
}

// @verifies REQ-SIMFW-53#a
#[test]
fn a_kit_that_ends_its_session_gives_the_last_part() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    sealed_message(&kit, &mut hub, None);
    ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": false, "day": DAY }), &[]).unwrap();
    sealed_message(&kit, &mut hub, Some(&eeg(0, Source::Electrodes, &[reading(0); 7])));
    let (answer, bytes) = ask_full(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", &hub.end().unwrap())]).unwrap();
    assert_eq!((&answer["what"], bytes[0][9]), (&json!("end"), 1), "the last, and it says so");
}

// @verifies REQ-SIMFW-53#c
#[test]
fn a_recording_ends_itself_at_thirty_minutes() {
    let _turn = turn();
    let (parts, sent, state) = record(false, Source::Electrodes, 0, 500 * 60 * 30 + 700, &[2_000..899_000]);
    assert_eq!((&state["closed"], &state["seconds"]), (&json!("limit"), &json!(1800)));
    let bytes: usize = parts.iter().map(Vec::len).sum();
    assert!(bytes < sent.iter().map(|s| s.len() + 2).sum::<usize>(), "what came after is not kept");
}

// @verifies REQ-SIMFW-54#a
// @verifies REQ-SIMFW-54#b
// @verifies REQ-SIMFW-54#c
#[test]
fn an_independent_reader_gets_the_signal_the_gaps_and_an_anonymous_header() {
    let _turn = turn();
    // A message lost, and four whole seconds and a bit.
    let lost = [5_600..5_607, 9_800..12_200];
    let (parts, ..) = record(false, Source::Electrodes, 700, 20_003, &lost);
    let bytes = edf(&parts).unwrap();
    let file = read_edf(&bytes);
    assert_eq!((&file.patient[..], &file.date[..], &file.time[..], &file.kind[..]), ("X X X NeurOne_User", "28.12.26", "00.00.00", "EDF+D"));
    assert_eq!(file.recording, "Startdate 28-DEC-2026 X X NeurOne_EEG_kit Recorded_from_electrodes");
    let came: Vec<u32> = (700..20_003).step_by(7).filter(|m| !lost.iter().any(|l| l.contains(m))).flat_map(|m| m..(m + 7).min(20_003)).collect();
    for (c, s) in file.signals.iter().enumerate() {
        assert_eq!((s.label.clone(), &s.unit[..]), (format!("EEG {}-FCz", NAMES[c]), "uV"));
        assert!(s.prefilter.starts_with("HP:0.1Hz") && s.prefilter.contains("drift removed"));
        let held: Vec<(u32, f64)> = s.samples.iter().filter(|x| x.1 != i16::MIN).map(|x| ((x.0 * 500.0).round() as u32 + 700, x.2)).collect();
        assert_eq!(held.iter().map(|x| x.0).collect::<Vec<_>>(), came, "every sample at its own time, and none made up");
        for ((_, got), want) in held.iter().zip(without_drift(c, &came)) {
            assert!((got - want).abs() <= 0.0501, "{c}: {got} for {want}");
        }
    }
    let signal_lost: Vec<_> = file.notes.iter().filter(|n| n.2 == "Signal lost").map(|n| ((n.0 * 500.0).round() as u32 + 700, (n.1 * 500.0).round() as u32)).collect();
    // Whole messages are lost: the first that begins in the range to the first that does not.
    assert_eq!(signal_lost, [(5_600, 7), (9_800, 2_401)]);
    assert_eq!(file.notes.last().unwrap(), &((20_003.0 - 700.0) / 500.0, 0.0, "Recording ends".to_string()));

    let (whole, ..) = record(false, Source::Electrodes, 0, 3_000, &[]);
    let whole = edf(&whole).unwrap();
    if let Ok(to) = std::env::var("EDF_OUT") {
        std::fs::write(to, &whole).unwrap();
    }
    let whole = read_edf(&whole);
    assert_eq!(whole.kind, "EDF+C");
    assert!(whole.signals.iter().all(|s| s.samples.iter().all(|x| x.1 != i16::MIN)));
}

// @verifies REQ-SIMFW-54#a
#[test]
fn a_large_swing_is_never_cut_and_missing_parts_are_refused() {
    let _turn = turn();
    let (kit, mut hub) = session(Value::Null);
    sealed_message(&kit, &mut hub, None);
    ask_full(json!({ "op": "eegKitRecordStart", "kit": kit, "simulated": false, "day": DAY }), &[]).unwrap();
    for m in 0..100u32 {
        let v = if m % 2 == 0 { 8_388_607 } else { -8_388_608 };
        sealed_message(&kit, &mut hub, Some(&eeg(m * 5, Source::Electrodes, &[[v, 1, 1, 1, 1, 1, 1, 1, 1]; 5])));
    }
    let (_, bytes) = ask_full(json!({ "op": "eegKitRecordPart", "kit": kit, "last": true }), &[]).unwrap();
    release(&kit);
    let file = read_edf(&edf(&bytes).unwrap());
    let most = file.signals[0].samples.iter().map(|s| s.2.abs()).fold(0.0, f64::max);
    assert!((most - 375_000.0).abs() < 1_500.0, "the whole swing: {most}");
    assert!(file.signals[0].samples.iter().all(|s| s.1 != i16::MIN && s.1 != i16::MAX));

    let (parts, ..) = record(false, Source::Electrodes, 0, 40_000, &[]);
    assert_eq!(parts.len(), 3);
    assert!(edf(&parts[..2]).is_ok(), "a recording that stopped early is written as far as it goes");
    for wrong in [vec![], vec![0, 2], vec![1, 2], vec![0, 0], vec![0, 2, 1]] {
        let wrong: Vec<_> = wrong.into_iter().map(|i: usize| parts[i].clone()).collect();
        assert!(edf(&wrong).is_err());
    }
    assert!(edf(&[parts[0][..parts[0].len() - 1].to_vec()]).is_err());
    // A refusal says nothing of what it was given.
    assert_eq!(edf(&[vec![65; 300]]).unwrap_err(), "this is not a part of an EEG recording");
}

// @verifies REQ-SIMFW-53#d
#[test]
fn a_recording_is_shown_again_as_the_picture_showed_it() {
    let _turn = turn();
    let (parts, ..) = record(false, Source::Electrodes, 0, 16_000, &[2_100..2_107]);
    let mut kit = Value::Null;
    let mut shown = vec![];
    for p in &parts {
        let answer = ask_full(json!({ "op": "eegPlay", "kit": kit }), &[("part", p)]).unwrap().0;
        assert_eq!(answer["filters"], json!({ "driftHz": 0.5, "topHz": null, "mainsHz": 60.0 }), "the filters of the day it was made");
        assert_eq!(answer["description"]["channels"], json!(NAMES));
        kit = answer["kit"].clone();
        shown.extend(answer["samples"].as_array().unwrap().clone());
    }
    assert!(ask_full(json!({ "op": "eegPlay", "kit": kit }), &[("part", &parts[0])]).is_err(), "not the part that follows");
    let numbers: Vec<u64> = shown.iter().map(|s| s[0].as_u64().unwrap()).collect();
    assert!(!numbers.contains(&2_103) && numbers.contains(&2_107) && numbers.len() == 15_993);
    // Across the join of two parts the 10 Hz wave goes on, 90 µV high at the last site, on the 9.5 that the filter leaves of the drift.
    let around = |from: usize| shown[from..from + 50].iter().map(|s| s[2][8].as_f64().unwrap()).fold(0.0, f64::max);
    assert!((around(14_960) - 99.5).abs() < 2.0 && (around(14_980) - 99.5).abs() < 2.0, "{} {}", around(14_960), around(14_980));
}

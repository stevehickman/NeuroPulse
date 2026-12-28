//! The contact check's arithmetic (`REQ-SIMFW-50`; NP-SIM-FW-001 §39.7) against made-up electrodes of known size and phase. No person is behind them.

use neurone_npps_channel::eeg_contact::*;
use neurone_npps_channel::kit_message::{Place, Ratio, Reading};
use std::f64::consts::PI;

const OVERLOAD_UV: f64 = 187_500.0;
const L: ContactLimits = ContactLimits::DEMONSTRATOR;
/// The kit as built, in kilohms: before an electrode, and the known resistor.
const BEFORE: f64 = 601.0;
const KNOWN: f64 = 201.0;
/// A switched current's samples in a cycle.
const CYCLE: usize = 64;

/// The voltage the check reads for `real` + j·`imaginary` kohm and a square current of `nanoamps`, as a third-order sinc converter
/// would give it, on top of `other`. `turn`: how far into the current's cycle the reading begins.
fn read(real: f64, imaginary: f64, nanoamps: f64, turn: f64, other: impl Fn(f64) -> f64) -> Voltage {
    let mut tone = ContactTone::new(CYCLE as u16, CYCLES, OVERLOAD_UV).unwrap();
    let all = CYCLE * CYCLES as usize;
    for n in 0..all {
        assert_eq!(tone.voltage(), None);
        // The square wave's sine parts, each turned by the electrode and weakened by the converter.
        let v: f64 = (0..CYCLE / 4)
            .map(|h| (2 * h + 1) as f64)
            .map(|h| {
                let (w, x) = (h * (2.0 * PI * n as f64 / CYCLE as f64 + turn), PI * h / CYCLE as f64);
                4.0 / PI / h * (x.sin() / x).powi(3) * nanoamps * (real * w.sin() + imaginary / h * w.cos())
            })
            .sum();
        assert_eq!(tone.push(v + 60_000.0 + other(n as f64 / 500.0)), n + 1 == all);
    }
    tone.voltage().unwrap()
}

fn quiet(_: f64) -> f64 {
    0.0
}

/// EEG-like activity and hum beside the current's frequency.
fn busy(t: f64) -> f64 {
    let s = |hz: f64, uv: f64| uv * (2.0 * PI * hz * t + hz).sin();
    s(10.0, 40.0) + s(6.6, 5.0) + s(8.7, 2.0) + s(8.9, 2.0) + s(60.0, 100.0)
}

/// What the known resistor's own input sees: no electrode is on it, so hum and no EEG.
fn hum(t: f64) -> f64 {
    100.0 * (2.0 * PI * 60.0 * t).sin()
}

/// What the kit sends for them.
fn reading(at: Voltage, sense: Voltage, zero: Option<Ratio>) -> Reading {
    let nano = |v: f64| (v * 1000.0) as u32;
    let (in_phase, quadrature) = at.against(&sense);
    Reading {
        place: Place::Channel(0),
        overloaded: at.overloaded || sense.overloaded,
        in_phase: (in_phase * 1000.0) as i32,
        quadrature: (quadrature * 1000.0) as i32,
        doubt: nano(at.doubt),
        sense_nanovolts: nano(sense.microvolts()),
        sense_doubt: nano(sense.doubt),
        sense_ohm: (KNOWN * 1000.0) as u32,
        zero,
    }
}

// @verifies REQ-SIMFW-50#a
#[test]
fn the_voltage_of_a_known_resistance_is_right_and_so_is_its_place_in_the_cycle() {
    // 6 nA switched in and out has a sine part of 7.64 nA: 50 kohm gives 382 uV.
    let v = read(50.0, 0.0, 6.0, 0.3, quiet);
    assert!((v.microvolts() - 381.97).abs() < 0.05 && v.doubt < 0.01, "{v:?}");
    let v = read(50.0, 0.0, 6.0, 0.3, busy);
    assert!((v.microvolts() - 381.97).abs() <= v.doubt && v.doubt < 11.0, "{v:?}");
    // Whatever moment the reading begins at, a resistor is in step with a resistor and a capacitor a quarter of a cycle behind.
    for turn in [0.0, 0.3, 1.9, 4.0] {
        let sense = read(KNOWN, 0.0, 6.0, turn, quiet);
        for (re, im) in [(50.0, 0.0), (50.0, -50.0), (0.0, -50.0), (20.0, 5.0)] {
            let (a, b) = read(re, im, 6.0, turn, quiet).against(&sense);
            let want = [re, im].map(|k| k * 6.0 * 4.0 / PI);
            assert!((a - want[0]).abs() < 0.5 && (b - want[1]).abs() < 0.5, "{turn} {re} {im}: {a} {b}");
        }
    }
    assert_eq!(read(50.0, 0.0, 6.0, 0.0, quiet).against(&Voltage { real: 0.0, imaginary: 0.0, doubt: 0.0, overloaded: false }), (0.0, 0.0));
}

/// The rule, over every current the data sheet allows and electrodes that are anything from a resistor to a capacitor, past a board whose own
/// filter turns the reading too, with and without noise: the number is never less than the electrode's true size, and the word is that number's.
// @verifies REQ-SIMFW-50#a
// @verifies REQ-SIMFW-50#b
// @verifies REQ-SIMFW-50#d
#[test]
fn a_doubtful_value_never_reads_better_than_it_is() {
    // What the board's filter adds, in kilohms a quarter of a cycle behind.
    const BOARD: f64 = -30.0;
    let zero = reading(read(BEFORE, BOARD, 6.6, 0.0, quiet), read(KNOWN, 0.0, 6.6, 0.0, quiet), None).ratio();
    let word = |kohm: f64| if kohm <= 40.0 { Contact::GoodEnough } else if kohm <= 100.0 { Contact::Usable } else { Contact::Poor };
    for nanoamps in [4.8, 6.0, 7.2] {
        for (other, spread) in [(quiet as fn(f64) -> f64, 0.1), (busy, 9.0)] {
            let sense = read(KNOWN, 0.0, nanoamps, 0.7, other);
            for kohm in [0.0, 3.0, 10.0, 25.0, 30.0, 39.0, 41.0, 70.0, 99.0, 101.0, 150.0, 400.0] {
                for phase in [0.0, 20.0, 45.0, 60.0, 90.0f64] {
                    let (im, re) = phase.to_radians().sin_cos();
                    let at = read(BEFORE + kohm * re, BOARD - kohm * im, nanoamps, 0.7, other);
                    let j = judge_reading(&reading(at, sense, zero), L).unwrap().unwrap();
                    let shown = j.kohm.unwrap();
                    assert!(shown >= kohm + READING_ERROR_KOHM - 0.05 && shown < kohm * 1.03 + READING_ERROR_KOHM + spread, "{kohm} at {phase}: {shown}");
                    assert_eq!(j.contact, word(shown));
                }
            }
        }
    }
}

/// The bench's test resistors (`hardware/design/demonstrator/test-plan.md` §2): resistors, so judged as that.
// @verifies REQ-SIMFW-50#a
#[test]
fn the_test_resistors_read_their_own_words() {
    let sense = read(KNOWN, 0.0, 6.0, 0.0, hum);
    let zero = reading(read(BEFORE, 0.0, 6.0, 0.0, quiet), read(KNOWN, 0.0, 6.0, 0.0, quiet), None).ratio();
    let found = |kohm: f64| judge_reading(&reading(read(BEFORE + kohm, 0.0, 6.0, 0.0, busy), sense, zero), L).unwrap().unwrap();
    assert_eq!([30.0, 70.0, 150.0].map(|k| found(k).contact), [Contact::GoodEnough, Contact::Usable, Contact::Poor]);
    let thirty = found(30.0).kohm.unwrap();
    assert!((37.8..40.0).contains(&thirty), "at most: {thirty}");
}

// @verifies REQ-SIMFW-50#b
// @verifies REQ-SIMFW-50#c
#[test]
fn what_cannot_be_known_is_not_judged_and_an_overload_is_off() {
    let word = |r: Reading| judge_reading(&r, L).unwrap().map(|j| j.contact);
    let sense = read(KNOWN, 0.0, 6.0, 0.0, quiet);
    let zero = Some(Ratio { real: 2_990_050, imaginary: 0 });
    let good = reading(read(BEFORE, 0.0, 6.0, 0.0, quiet), sense, zero);
    assert_eq!(word(good), Some(Contact::GoodEnough));
    assert_eq!(word(Reading { zero: None, ..good }), None);
    // A dead current gives no voltage anywhere, which is also what a perfect electrode with nothing before it gives.
    for other in [quiet as fn(f64) -> f64, busy] {
        let dead = read(0.0, 0.0, 0.0, 0.0, other);
        assert_eq!(word(reading(dead, dead, zero)), None);
    }
    let open = reading(read(BEFORE, 0.0, 6.0, 0.0, |t| if t > 0.5 { 200_000.0 } else { 0.0 }), sense, zero);
    assert_eq!(judge_reading(&open, L), Ok(Some(Judged { contact: Contact::Off, kohm: None })));
    // A voltage lost in the noise beside it, though the current is known to flow: no steady reading.
    assert_eq!(word(Reading { in_phase: good.in_phase / 2, doubt: good.in_phase as u32, ..good }), Some(Contact::Off));
    // Under the zero: inside its error it is an electrode of nothing, and further down it is a fault and not an electrode, whatever its phase.
    let under = |kohm: f64, im: f64| word(reading(read(BEFORE - kohm, im, 6.0, 0.0, quiet), sense, zero));
    assert_eq!((under(6.0, 0.0), under(15.0, 0.0), under(100.0, -100.0)), (Some(Contact::GoodEnough), None, None));
    // A reading that is not a number, which no amplifier gives, is the worst word and not the best.
    let mut tone = ContactTone::new(CYCLE as u16, CYCLES, OVERLOAD_UV).unwrap();
    while !tone.push(f64::NAN) {}
    assert_eq!(word(reading(tone.voltage().unwrap(), sense, zero)), Some(Contact::Off));
}

// @verifies REQ-SIMFW-50#b
#[test]
fn a_setting_that_cannot_work_is_refused() {
    assert!(ContactTone::new(7, CYCLES, 1.0).is_err() && ContactTone::new(16, 7, 1.0).is_err() && ContactTone::new(16, 1025, 1.0).is_err());
    let r = reading(read(BEFORE, 0.0, 6.0, 0.0, quiet), read(KNOWN, 0.0, 6.0, 0.0, quiet), Some(Ratio { real: 2_990_050, imaginary: 0 }));
    for bad in [f64::NAN, f64::INFINITY, -1.0] {
        assert!(ContactTone::new(16, CYCLES, bad).is_err());
        for l in [ContactLimits { good_enough_kohm: bad, ..L }, ContactLimits { usable_kohm: bad, ..L }] {
            assert!(judge_reading(&r, l).is_err());
        }
    }
    assert!(judge_reading(&r, ContactLimits { good_enough_kohm: 100.0, ..L }).is_err());
    assert!(judge_reading(&Reading { sense_ohm: 0, ..r }, L).is_err());
    let own = ContactLimits { good_enough_kohm: 2.0, usable_kohm: 5.0 };
    assert_eq!(judge_reading(&r, own).unwrap().unwrap().contact, Contact::Poor, "the limits are the caller's");
}

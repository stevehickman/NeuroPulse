//! The contact check's arithmetic (`REQ-SIMFW-50`; NP-SIM-FW-001 §39.7) against made-up electrodes of known resistance.

use neurone_npps_channel::eeg_contact::*;
use neurone_npps_channel::kit_message::{Place, Reading};
use std::f64::consts::PI;

const OVERLOAD_UV: f64 = 150_000.0;
const L: ContactLimits = ContactLimits::DEMONSTRATOR;
/// The demonstrator's resistor at a site.
const BEFORE: f64 = 99.8;

/// The voltage the check reads for `real` + j·`imaginary` kohm and a square current of `nanoamps`, as a third-order sinc converter
/// would give it at 16 samples a cycle, on top of `other`.
fn read(real: f64, imaginary: f64, nanoamps: f64, other: impl Fn(f64) -> f64) -> Voltage {
    let mut tone = ContactTone::new(16, CYCLES, OVERLOAD_UV).unwrap();
    for n in 0..16 * CYCLES {
        assert_eq!(tone.voltage(), None);
        // The square wave's sine parts, each held back by the electrode and weakened by the converter.
        let v: f64 = (0..8)
            .map(|h| (2 * h + 1) as f64)
            .map(|h| {
                let (w, x) = (2.0 * PI * h * n as f64 / 16.0 + 0.3, PI * h / 16.0);
                4.0 / PI / h * (x.sin() / x).powi(3) * nanoamps * (real * w.sin() + imaginary / h * w.cos())
            })
            .sum();
        assert_eq!(tone.push(v + 60_000.0 + other(n as f64 / 500.0)), n + 1 == 16 * CYCLES);
    }
    tone.voltage().unwrap()
}

fn quiet(_: f64) -> f64 {
    0.0
}

/// EEG-like activity and hum beside the current's frequency.
fn busy(t: f64) -> f64 {
    let s = |hz: f64, uv: f64| uv * (2.0 * PI * hz * t + hz).sin();
    s(10.0, 40.0) + s(20.3, 5.0) + s(28.7, 2.0) + s(33.9, 2.0) + s(60.0, 100.0)
}

// @verifies REQ-SIMFW-50#a
#[test]
fn the_voltage_of_a_known_resistance_is_right() {
    // 6 nA switched in and out has a sine part of 7.64 nA: 50 kohm gives 382 uV.
    let v = read(50.0, 0.0, 6.0, quiet);
    assert!((v.microvolts - 381.97).abs() < 0.05 && v.doubt < 0.01, "{v:?}");
    let v = read(50.0, 0.0, 6.0, busy);
    assert!((v.microvolts - 381.97).abs() <= v.doubt && v.doubt < 10.0, "{v:?}");
}

fn word(j: Result<Option<Judged>, BadSetting>) -> Option<Contact> {
    j.unwrap().map(|j| j.contact)
}

/// The demonstrator's words (`demonstrator.md` §6): good enough up to 40 kohm, usable up to 100, poor above, whatever the real current
/// is, once it has been measured through the site's own resistor.
// @verifies REQ-SIMFW-50#a
#[test]
fn with_a_measured_current_the_words_change_at_forty_and_a_hundred() {
    for nanoamps in [4.8, 6.0, 7.2] {
        for other in [quiet as fn(f64) -> f64, busy] {
            let current = Current::measured(read(BEFORE, 0.0, nanoamps, quiet), BEFORE, 0.01).unwrap().unwrap();
            let word = |kohm: f64| word(judge(read(BEFORE + kohm, 0.0, nanoamps, other), BEFORE, current, L));
            assert_eq!([0.0, 5.0, 20.0].map(word), [Some(Contact::GoodEnough); 3]);
            assert_eq!([41.0, 70.0].map(word), [Some(Contact::Usable); 2]);
            assert_eq!([101.0, 1000.0, 20_000.0].map(word), [Contact::Poor, Contact::Poor, Contact::Off].map(Some), "the last overloads the amplifier");
        }
    }
    // The reference: read at another site, so with no resistor of its own in the path.
    let current = Current::measured(read(BEFORE, 0.0, 6.0, quiet), BEFORE, 0.01).unwrap().unwrap();
    let word = |kohm: f64| word(judge(read(kohm, 0.0, 6.0, busy), 0.0, current, L));
    assert_eq!([5.0, 60.0, 200.0].map(word), [Contact::GoodEnough, Contact::Usable, Contact::Poor].map(Some));
}

/// The kit as designed since: 601 kohm in the path and 64 samples a cycle, with the current read as it goes home through 201 kohm.
// @verifies REQ-SIMFW-50#a
// @verifies REQ-SIMFW-50#d
#[test]
fn the_number_shown_is_the_word_s_own_and_never_better_than_the_electrode() {
    let read = |kohm: f64| {
        let mut tone = ContactTone::new(64, CYCLES, OVERLOAD_UV).unwrap();
        // One cycle's sine part of 5 nA, weakened as the converter does it.
        let x = PI / 64.0;
        for n in 0..64 * CYCLES {
            tone.push(5.0 * 4.0 / PI * (x.sin() / x).powi(3) * kohm * (2.0 * PI * n as f64 / 64.0).sin());
        }
        tone.voltage().unwrap()
    };
    let current = Current::measured(read(201.0), 201.0, 0.001).unwrap().unwrap();
    for (kohm, contact) in [(0.0, Contact::GoodEnough), (25.0, Contact::GoodEnough), (60.0, Contact::Usable), (130.0, Contact::Poor)] {
        let j = judge(read(601.0 + kohm), 601.0, current, L).unwrap().unwrap();
        let shown = j.kohm.unwrap();
        assert_eq!(j.contact, contact, "{kohm}: {shown}");
        assert!(shown >= kohm && shown < kohm * 1.45 + 2.0, "{kohm}: {shown}");
    }
    let own = ContactLimits { good_enough_kohm: 5.0, usable_kohm: 20.0, ..L };
    assert_eq!(word(judge(read(626.0), 601.0, current, own)), Some(Contact::Poor), "the limits are the caller's");
}

/// The rule, over every current the data sheet allows, electrodes from 0 to 300 kohm that are partly capacitors, with and without a
/// resistor before them, with and without noise: the word is never better than the electrode's true size deserves.
// @verifies REQ-SIMFW-50#b
#[test]
fn a_doubtful_value_never_reads_better_than_it_is() {
    let truth = |kohm: f64| if kohm <= L.good_enough_kohm { 0 } else if kohm <= L.usable_kohm { 1 } else { 2 };
    let mut judged = [0; 4];
    for nanoamps in [4.8, 5.4, 6.0, 7.2] {
        for before in [0.0, 1.0, BEFORE] {
            let currents = [Some(Current::nominal(6.0, 0.2).unwrap()), Current::measured(read(BEFORE, 0.0, nanoamps, busy), BEFORE, 0.01).unwrap()];
            for kohm in [0.0, 3.0, 8.0, 9.9, 10.1, 12.0, 15.0, 30.0, 39.9, 40.1, 70.0, 99.0, 101.0, 130.0, 300.0] {
                for phase in [0.0, 20.0, 45.0f64] {
                    let (im, re) = phase.to_radians().sin_cos();
                    for other in [quiet as fn(f64) -> f64, busy] {
                        let v = read(before + kohm * re, -kohm * im, nanoamps, other);
                        for current in currents.into_iter().flatten() {
                            if let Some(Judged { contact, kohm: shown }) = judge(v, before, current, L).unwrap() {
                                judged[contact as usize] += 1;
                                assert!(contact as usize >= truth(kohm), "{kohm} kohm at {phase}, {before} before, {nanoamps} nA: {contact:?}");
                                assert!(shown.is_some_and(|s| s >= kohm * 0.999), "{kohm} kohm shown as {shown:?}");
                            }
                        }
                    }
                }
            }
        }
    }
    assert!(judged[..3].iter().all(|n| *n > 100), "{judged:?}");
    // Why the current is measured: with the data sheet's 20 % and 601 kohm before it, even a perfect electrode reads poor.
    let nominal = Current::nominal(6.0, 0.2).unwrap();
    assert_eq!(word(judge(read(601.0, 0.0, 6.0, quiet), 601.0, nominal, L)), Some(Contact::Poor));
    // With 1 kohm before it, it does not.
    assert_eq!(word(judge(read(6.0, 0.0, 6.0, quiet), 1.0, nominal, L)), Some(Contact::GoodEnough));
}

// @verifies REQ-SIMFW-50#c
#[test]
fn a_current_that_is_not_seen_is_not_judged_and_an_overload_is_off() {
    let nominal = Current::nominal(6.0, 0.2).unwrap();
    for other in [quiet as fn(f64) -> f64, busy] {
        let dead = read(0.0, 0.0, 0.0, other);
        for before in [0.0, 0.1, 1.0, BEFORE] {
            assert_eq!(judge(dead, before, nominal, L), Ok(None));
        }
        assert_eq!(Current::measured(dead, BEFORE, 0.01), Ok(None));
    }
    let open = read(BEFORE, 0.0, 6.0, |t| if t > 0.5 { 100_000.0 } else { 0.0 });
    assert!(open.overloaded);
    assert_eq!(judge(open, BEFORE, nominal, L), Ok(Some(Judged { contact: Contact::Off, kohm: None })));
    // A voltage lost in the noise beside it, though the current is known to flow: no steady reading.
    let seen = Current::measured(read(BEFORE, 0.0, 6.0, quiet), BEFORE, 0.01).unwrap().unwrap();
    let lost = Voltage { microvolts: 900.0, doubt: 900.0, overloaded: false };
    assert_eq!(word(judge(lost, BEFORE, seen, L)), Some(Contact::Off));
    assert_eq!(judge(lost, BEFORE, nominal, L), Ok(None), "and not judged where it is not known");
    assert_eq!(Current::measured(open, BEFORE, 0.01), Ok(None));
    // A reading that is not a number, which no amplifier gives, is the worst word and not the best.
    let mut tone = ContactTone::new(16, CYCLES, OVERLOAD_UV).unwrap();
    while !tone.push(f64::NAN) {}
    assert_eq!(word(judge(tone.voltage().unwrap(), BEFORE, seen, L)), Some(Contact::Off));
}

// @verifies REQ-SIMFW-50#b
#[test]
fn a_setting_that_cannot_work_is_refused() {
    assert!(ContactTone::new(7, CYCLES, 1.0).is_err() && ContactTone::new(16, 7, 1.0).is_err() && ContactTone::new(16, 1025, 1.0).is_err());
    let v = read(BEFORE, 0.0, 6.0, quiet);
    let current = Current::nominal(6.0, 0.2).unwrap();
    for bad in [f64::NAN, f64::INFINITY, -1.0] {
        assert!(ContactTone::new(16, CYCLES, bad).is_err() && Current::nominal(bad, 0.2).is_err() && Current::nominal(6.0, bad).is_err());
        assert!(Current::measured(v, bad, 0.01).is_err() && Current::measured(v, BEFORE, bad).is_err());
        assert!(judge(v, bad, current, L).is_err());
        for l in [ContactLimits { good_enough_kohm: bad, ..L }, ContactLimits { usable_kohm: bad, ..L }, ContactLimits { phase_deg: bad, ..L }] {
            assert!(judge(v, BEFORE, current, l).is_err());
        }
    }
    assert!(Current::nominal(6.0, 1.0).is_err());
    assert!(judge(v, BEFORE, current, ContactLimits { good_enough_kohm: 100.0, ..L }).is_err());
}

/// The kit's own figures: what stands before the electrode is taken out by the zero, and what the current is by measuring it.
// @verifies REQ-SIMFW-50#a
// @verifies REQ-SIMFW-50#b
// @verifies REQ-SIMFW-50#c
#[test]
fn the_kits_figures_are_judged_against_its_zero_and_no_better_than_its_error() {
    const K: ContactLimits = L;
    let r = |ohm: f64, phase: f64, nanoamps: f64| {
        let (im, re) = (ohm * phase.to_radians().sin(), ohm * phase.to_radians().cos());
        let nanovolts = |ohm: f64| (nanoamps * ohm) as u32;
        // Ohms and nanoamperes: nanovolts.
        Reading { place: Place::Channel(0), overloaded: false, nanovolts: nanovolts((601_000.0 + re).hypot(im)), doubt: 500, sense_nanovolts: nanovolts(201_000.0), sense_doubt: 300, sense_ohm: 201_000, zero: Some(2_990_049) }
    };
    for nanoamps in [4.8, 6.0, 7.2] {
        for kohm in [0.0, 3.0, 20.0, 39.0, 41.0, 70.0, 99.0, 101.0, 400.0] {
            for phase in [0.0, 15.0, 30.0, 45.0] {
                let j = judge_reading(&r(kohm * 1000.0, phase, nanoamps), K).unwrap().unwrap();
                assert!(j.kohm.unwrap() >= kohm.max(READING_ERROR_KOHM) * 0.999, "{kohm} kohm at {phase} shown as {:?}", j.kohm);
                assert!(!(kohm > 40.0 && j.contact == Contact::GoodEnough) && !(kohm > 100.0 && j.contact == Contact::Usable));
            }
        }
        // Plain resistors. The kit sends no phase, so 30 kohm is taken for the electrode at 45 degrees it could be, and is not "good enough".
        assert_eq!([25e3, 30e3, 65e3, 150e3].map(|ohm| word(judge_reading(&r(ohm, 0.0, nanoamps), K))), [Contact::GoodEnough, Contact::Usable, Contact::Usable, Contact::Poor].map(Some));
    }
    let good = r(10e3, 0.0, 6.0);
    assert_eq!(word(judge_reading(&Reading { zero: None, ..good }, K)), None);
    assert_eq!(word(judge_reading(&Reading { sense_nanovolts: 200, ..good }, K)), None, "no current, no word");
    assert_eq!(word(judge_reading(&Reading { sense_ohm: 0, ..good }, K).or(Ok(None))), None);
    assert_eq!(word(judge_reading(&Reading { overloaded: true, zero: None, ..good }, K)), Some(Contact::Off));
    assert_eq!(judge_reading(&r(-6e3, 0.0, 6.0), K).unwrap(), Some(Judged { contact: Contact::GoodEnough, kohm: Some(READING_ERROR_KOHM) }));
    assert_eq!(word(judge_reading(&r(-15e3, 0.0, 6.0), K)), None, "too far under the zero to be its error");
}

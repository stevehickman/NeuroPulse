//! The contact check's arithmetic (`REQ-SIMFW-50`; NP-SIM-FW-001 §39.7) against made-up electrodes of known resistance.

use neurone_npps_channel::eeg_contact::*;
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

/// The demonstrator's pass row: 5 kohm good, 20 kohm poor, open off, whatever the real current is, once it has been measured
/// through the site's own resistor.
// @verifies REQ-SIMFW-50#a
#[test]
fn with_a_measured_current_five_is_good_twenty_is_poor_and_open_is_off() {
    for nanoamps in [4.8, 6.0, 7.2] {
        for other in [quiet as fn(f64) -> f64, busy] {
            let current = Current::measured(read(BEFORE, 0.0, nanoamps, quiet), BEFORE, 0.01).unwrap().unwrap();
            let word = |kohm: f64| judge(read(BEFORE + kohm, 0.0, nanoamps, other), BEFORE, current, L).unwrap();
            assert_eq!([0.0, 5.0, 20.0, 50.0].map(word), [Contact::Good, Contact::Good, Contact::Poor, Contact::Poor].map(Some));
            assert_eq!([100.0, 1000.0, 20_000.0].map(word), [Some(Contact::Off); 3]);
        }
    }
    // The reference: read at another site, so with no resistor of its own in the path.
    let current = Current::measured(read(BEFORE, 0.0, 6.0, quiet), BEFORE, 0.01).unwrap().unwrap();
    let word = |kohm: f64| judge(read(kohm, 0.0, 6.0, busy), 0.0, current, L).unwrap();
    assert_eq!([5.0, 20.0, 200.0].map(word), [Contact::Good, Contact::Poor, Contact::Off].map(Some));
}

/// The rule, over every current the data sheet allows, electrodes from 0 to 300 kohm that are partly capacitors, with and without a
/// resistor before them, with and without noise: the word is never better than the electrode's true size deserves.
// @verifies REQ-SIMFW-50#b
#[test]
fn a_doubtful_value_never_reads_better_than_it_is() {
    let truth = |kohm: f64| if kohm <= L.good_kohm { 0 } else if kohm < L.off_kohm { 1 } else { 2 };
    let mut judged = [0; 3];
    for nanoamps in [4.8, 5.4, 6.0, 7.2] {
        for before in [0.0, 1.0, BEFORE] {
            let currents = [Some(Current::nominal(6.0, 0.2).unwrap()), Current::measured(read(BEFORE, 0.0, nanoamps, busy), BEFORE, 0.01).unwrap()];
            for kohm in [0.0, 3.0, 8.0, 9.9, 10.1, 12.0, 15.0, 30.0, 70.0, 99.0, 101.0, 130.0, 300.0] {
                for phase in [0.0, 20.0, 45.0f64] {
                    let (im, re) = phase.to_radians().sin_cos();
                    for other in [quiet as fn(f64) -> f64, busy] {
                        let v = read(before + kohm * re, -kohm * im, nanoamps, other);
                        for current in currents.into_iter().flatten() {
                            if let Some(word) = judge(v, before, current, L).unwrap() {
                                judged[word as usize] += 1;
                                assert!(word as usize >= truth(kohm), "{kohm} kohm at {phase}, {before} before, {nanoamps} nA: {word:?}");
                            }
                        }
                    }
                }
            }
        }
    }
    assert!(judged.iter().all(|n| *n > 100), "{judged:?}");
    // Why the current is measured: with the data sheet's 20 % and 100 kohm before it, even a perfect electrode cannot be called good.
    let nominal = Current::nominal(6.0, 0.2).unwrap();
    assert_eq!(judge(read(BEFORE, 0.0, 6.0, quiet), BEFORE, nominal, L), Ok(Some(Contact::Poor)));
    // With 1 kohm before it, it can.
    assert_eq!(judge(read(6.0, 0.0, 6.0, quiet), 1.0, nominal, L), Ok(Some(Contact::Good)));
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
    assert_eq!(judge(open, BEFORE, nominal, L), Ok(Some(Contact::Off)));
    assert_eq!(Current::measured(open, BEFORE, 0.01), Ok(None));
    // A reading that is not a number, which no amplifier gives, is the worst word and not the best.
    let mut tone = ContactTone::new(16, CYCLES, OVERLOAD_UV).unwrap();
    while !tone.push(f64::NAN) {}
    let seen = Current::measured(read(BEFORE, 0.0, 6.0, quiet), BEFORE, 0.01).unwrap().unwrap();
    assert_eq!(judge(tone.voltage().unwrap(), BEFORE, seen, L), Ok(Some(Contact::Off)));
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
        for l in [ContactLimits { good_kohm: bad, ..L }, ContactLimits { off_kohm: bad, ..L }, ContactLimits { phase_deg: bad, ..L }] {
            assert!(judge(v, BEFORE, current, l).is_err());
        }
    }
    assert!(Current::nominal(6.0, 1.0).is_err());
    assert!(judge(v, BEFORE, current, ContactLimits { good_kohm: 100.0, ..L }).is_err());
}

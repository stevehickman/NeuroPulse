//! The eyes-closed bench check (`REQ-SIMFW-51`; NP-SIM-FW-001 §39.8) on sines of known power. It says nothing about a wearer, and
//! no signal here is a person's.

use neurone_npps_channel::eyes_closed::*;
use std::f64::consts::PI;

fn powers(rate: u16, seconds: u32, signal: impl Fn(f64) -> f64) -> Powers {
    let mut c = EyesClosedCheck::new(rate).unwrap();
    for n in 0..rate as u32 * seconds {
        // On the steady level of an electrode.
        c.push(40_000.0 + signal(n as f64 / rate as f64));
    }
    c.powers().unwrap()
}

fn sine(hz: f64, uv: f64) -> impl Fn(f64) -> f64 {
    move |t| uv * (2.0 * PI * hz * t + 1.0).sin()
}

// @verifies REQ-SIMFW-51#a
#[test]
fn a_sine_in_the_band_gives_half_its_amplitude_squared() {
    // 20 uV is 200 square microvolts, over 5 Hz.
    for rate in [40, 250, 500, 1000] {
        for hz in [9.0, 10.0, 11.0] {
            let p = powers(rate, 20, sine(hz, 20.0));
            assert!((p.band - 40.0).abs() < 1e-6 && p.neighbours < 1e-6, "{rate} {hz} {p:?}");
        }
        // Between two whole frequencies the window loses under 1 %.
        let p = powers(rate, 20, sine(10.5, 20.0));
        assert!((p.band - 40.0).abs() < 0.4, "{p:?}");
    }
    assert_eq!(powers(500, 20, |_| 0.0), Powers { band: 0.0, neighbours: 0.0, seconds: 20 });
    // Twice the size, four times the power.
    let (one, two) = (powers(500, 20, sine(10.0, 10.0)), powers(500, 20, sine(10.0, 20.0)));
    assert!((two.band / one.band - 4.0).abs() < 1e-9);
}

/// What raises every frequency raises the neighbours as much, so it is not taken for the band's own rise.
// @verifies REQ-SIMFW-51#b
#[test]
fn a_rise_everywhere_shows_in_the_neighbours_too() {
    let mut x = 1u32;
    let noise: Vec<f64> = (0..500 * 60)
        .map(|_| {
            // A TEST sequence (xorshift32): flat over all frequencies.
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            x as f64 / u32::MAX as f64 * 20.0 - 10.0
        })
        .collect();
    let p = powers(500, 60, |t| noise[(t * 500.0).round() as usize]);
    // Its power is 400/12 over 250 Hz: 0.133 for each hertz, in the band and beside it.
    assert!((p.band / 0.1333 - 1.0).abs() < 0.2 && (p.neighbours / 0.1333 - 1.0).abs() < 0.2, "{p:?}");
    for beside in [5.0, 15.0] {
        let p = powers(500, 20, sine(beside, 20.0));
        assert!(p.band < 1e-6 && p.neighbours > 30.0, "{p:?}");
    }
}

// @verifies REQ-SIMFW-51#c
#[test]
fn a_second_with_a_gap_in_it_is_left_out() {
    let mut c = EyesClosedCheck::new(500).unwrap();
    let s = sine(10.0, 20.0);
    for n in 0..499 {
        c.push(s(n as f64 / 500.0));
        assert_eq!(c.powers(), None);
    }
    c.push(f64::NAN);
    for _ in 0..499 {
        c.push(0.0);
    }
    c.gap();
    // A jump in the level across the gap would be a large false power.
    for n in 0..500 {
        c.push(90_000.0 + s(n as f64 / 500.0));
    }
    let p = c.powers().unwrap();
    assert!(p.seconds == 1 && (p.band - 40.0).abs() < 1e-6, "{p:?}");
    assert_eq!(EyesClosedCheck::new(39).err(), Some(BadRate));
}

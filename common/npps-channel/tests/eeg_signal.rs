//! From readings to a trace (`REQ-SIMFW-47` to `REQ-SIMFW-49`; NP-SIM-FW-001 §39.6). Every signal here is made by a formula, so
//! the right answer is known. None is a person's.

use neurone_npps_channel::eeg_message::{Description, Site, CHANNELS};
use neurone_npps_channel::eeg_signal::*;
use std::f64::consts::{FRAC_1_SQRT_2, PI};

const MIN: i32 = -(1 << 23);
const MAX: i32 = (1 << 23) - 1;

fn described(gain: u8, rate: u16) -> Description {
    let sites = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(|n| Site::new(n).unwrap());
    Description::new(4_500_000, gain, rate, Site::new("FCz").unwrap(), sites).unwrap()
}

/// The reading an amplifier gives for a voltage.
fn reading(d: &Description, uv: f64) -> i32 {
    ((uv / d.microvolts(1)).round() as i32).clamp(MIN, MAX)
}

fn sine(hz: f64, rate: u16, n: u32) -> f64 {
    (2.0 * PI * hz * n as f64 / rate as f64).sin()
}

fn traces(d: &Description, mains: Option<Mains>) -> Traces<1> {
    with(d, DisplayFilter::demonstrator(mains))
}

fn with(d: &Description, f: DisplayFilter) -> Traces<1> {
    Traces::new(d, f, CheckLimits::demonstrator(d.rate_hz())).unwrap()
}

/// The amplitude and the phase, in degrees, that a filtered sine comes out with, once settled.
fn through(hz: f64, rate: u16, mains: Option<Mains>) -> (f64, f64) {
    through_filter(hz, rate, DisplayFilter::demonstrator(mains))
}

fn through_filter(hz: f64, rate: u16, f: DisplayFilter) -> (f64, f64) {
    let d = described(24, rate);
    let mut t = with(&d, f);
    let (skip, span) = (20 * rate as u32, 20 * rate as u32);
    let (mut re, mut im) = (0.0, 0.0);
    for n in 0..skip + span {
        let y = t.take(n, &[reading(&d, 1000.0 * sine(hz, rate, n))]).unwrap().microvolts[0];
        if n >= skip {
            let w = 2.0 * PI * hz * n as f64 / rate as f64;
            re += y * w.sin();
            im += y * w.cos();
        }
    }
    (2.0 * re.hypot(im) / span as f64 / 1000.0, im.atan2(re).to_degrees())
}

/// The band of the showing: its two ends, the rhythm between them, and what the notch alone lets past.
// @verifies REQ-SIMFW-48#b
// @verifies REQ-SIMFW-48#c
#[test]
fn the_showings_band_is_1_to_30_hz() {
    let f = DisplayFilter::showing(Some(Mains::Hz60));
    let size = |hz| through_filter(hz, 500, f).0;
    assert!((size(1.0) - FRAC_1_SQRT_2).abs() < 0.01 && (size(30.0) - FRAC_1_SQRT_2).abs() < 0.02, "{} {}", size(1.0), size(30.0));
    assert!((8..=12).all(|hz| size(hz as f64) > 0.98));
    assert!(size(120.0) < 0.05 && size(180.0) < 0.02 && through(120.0, 500, Some(Mains::Hz60)).0 > 0.95);
    let d = described(24, 500);
    let mut t = with(&d, f);
    let settle = t.settling_samples();
    // A step of 1 mV: what the start leaves behind is gone when the picture says so.
    for n in 0..settle + 500 {
        let s = t.take(n, &[reading(&d, if n == 0 { 0.0 } else { 1000.0 })]).unwrap();
        assert_eq!(s.settling, n < settle);
        assert!(s.settling || s.microvolts[0].abs() < 10.0);
    }
    let bad = |hz| Traces::<1>::new(&d, DisplayFilter { top_hz: Some(hz), ..f }, CheckLimits::demonstrator(500)).is_err();
    assert!([0.0, 0.5, 250.0, -1.0, f64::NAN, f64::INFINITY].into_iter().all(bad) && !bad(30.0));
}

/// The checks judge the signal before the low-pass, so a marked channel is marked in either band.
// @verifies REQ-SIMFW-49#a
#[test]
fn the_showings_band_does_not_change_what_is_marked() {
    let d = described(24, 500);
    for uv in [0.5, 2.0, 20.0, 400.0] {
        let last = |f| {
            let mut t = with(&d, f);
            (0..5000).map(|n| t.take(n, &[reading(&d, uv * sine(45.0, 500, n))]).unwrap()).last().unwrap().checks
        };
        assert_eq!(last(DisplayFilter::demonstrator(None)), last(DisplayFilter::showing(None)), "{uv}");
    }
}

// @verifies REQ-SIMFW-47#a
#[test]
fn a_gap_is_found_from_the_numbers_wherever_it_is() {
    let mut g = Gaps::default();
    assert_eq!(g.take(0, 7), Ok(None));
    assert_eq!(g.take(7, 7), Ok(None));
    assert_eq!(g.take(21, 7), Ok(Some(Gap { first: 14, missing: 7 })));
    assert_eq!(g.take(28, 1), Ok(None));
    // Before the first message, and one sample alone.
    assert_eq!(Gaps::default().take(3, 1), Ok(Some(Gap { first: 0, missing: 3 })));
    // The last number there is: the count does not wrap to 0.
    let mut g = Gaps::default();
    assert_eq!(g.take(u32::MAX, 1), Ok(Some(Gap { first: 0, missing: u32::MAX })));
    assert_eq!(g.take(0, 1), Err(NotNext));
}

// @verifies REQ-SIMFW-47#d
#[test]
fn a_number_already_passed_is_refused_and_changes_nothing() {
    let d = described(24, 500);
    let (mut t, mut same) = (traces(&d, None), traces(&d, None));
    for n in 0..100 {
        let r = [reading(&d, 50.0 * sine(10.0, 500, n))];
        assert_eq!(t.take(n, &r), same.take(n, &r));
        for old in [0, n / 2, n] {
            assert_eq!(t.take(old, &[MAX]), Err(NotNext));
        }
    }
    assert_eq!(t.take(100, &[7]), same.take(100, &[7]));
}

/// After a gap everything is as if the signal had started there, and the missing samples get no value: one step out for each one in.
// @verifies REQ-SIMFW-47#b,c
#[test]
fn a_gap_is_marked_never_filled_and_the_filters_start_again_after_it() {
    let d = described(24, 500);
    let (mut t, mut fresh) = (traces(&d, Some(Mains::Hz60)), traces(&d, Some(Mains::Hz60)));
    let mut out = 0;
    for n in 0..2000 {
        // A step in the steady level while nobody was looking: a filter that remembered the old level would swing.
        let shown = t.take(n, &[reading(&d, 40_000.0 + 80.0 * sine(9.0, 500, n))]).unwrap();
        assert_eq!(shown.gap, None);
        out += 1;
    }
    for n in 0..2000 {
        let r = [reading(&d, -60_000.0 + 80.0 * sine(9.0, 500, n))];
        let (mut after, alone) = (t.take(2017 + n, &r).unwrap(), fresh.take(n, &r).unwrap());
        assert_eq!(after.gap, (n == 0).then_some(Gap { first: 2000, missing: 17 }));
        assert!(after.microvolts[0].abs() < 200.0);
        after.gap = None;
        assert_eq!(after, alone);
        out += 1;
    }
    assert_eq!(out, 4000);
}

/// The known answers: a first-order filter's size and lead at a frequency, by its formula, and a notch that is 0 at its centre and
/// 71 % at its edges.
// @verifies REQ-SIMFW-48#b
#[test]
fn the_filters_take_out_drift_and_hum_and_leave_the_rest() {
    let near = |a: f64, b: f64, by: f64| assert!((a - b).abs() < by, "{a} is not {b}");
    for (hz, size, lead) in [(0.5, FRAC_1_SQRT_2, 45.0), (1.0, 0.8944, 26.57), (10.0, 0.9988, 2.86)] {
        let (a, phase) = through(hz, 500, None);
        near(a, size, 0.001);
        near(phase, lead, 0.1);
    }
    for rate in [250, 500, 1000] {
        for (mains, hz) in [(Mains::Hz50, 50.0), (Mains::Hz60, 60.0)] {
            assert!(through(hz, rate, Some(mains)).0 < 1e-4);
            // The clock 0.5 % off.
            assert!(through(hz * 1.005, rate, Some(mains)).0 < 0.16);
            near(through(hz - 2.0, rate, Some(mains)).0, FRAC_1_SQRT_2, 0.03);
            near(through(hz + 2.0, rate, Some(mains)).0, FRAC_1_SQRT_2, 0.03);
            let (a, phase) = through(10.0, rate, Some(mains));
            near(a, 1.0, 0.002);
            // The drift filter leads by 2.86 degrees, and the notch gives back 0.7 to 1.1 of it.
            assert!((1.76..2.2).contains(&phase), "{phase}");
            // Twice the mains frequency is left in, as the module says.
            assert!(through(2.0 * hz, rate, Some(mains)).0 > 0.95);
        }
    }
    // A steady level goes, whole. A steady drift of 50 uV a second leaves one time constant of it, 16 uV, and no more.
    let d = described(24, 500);
    let (mut level, mut drift) = (traces(&d, None), traces(&d, None));
    for n in 0..10_000 {
        assert_eq!(level.take(n, &[reading(&d, 150_000.0)]).unwrap().microvolts[0], 0.0);
        let y = drift.take(n, &[reading(&d, n as f64 * 0.1)]).unwrap().microvolts[0];
        assert!(n < 5000 || (y - 15.9).abs() < 0.2, "{y}");
    }
}

/// The worst start there is for the drift filter, a first sample 1 mV off all the others, and a hum that starts with the trace.
// @verifies REQ-SIMFW-48#c
#[test]
fn a_trace_says_that_it_is_settling_until_the_start_has_faded_to_one_percent() {
    let d = described(24, 500);
    for signal in [(|n| if n == 0 { 1000.0 } else { 0.0 }) as fn(u32) -> f64, |n| 1000.0 * sine(60.0, 500, n)] {
        let mut t = traces(&d, Some(Mains::Hz60));
        let settling = t.settling_samples();
        assert_eq!(settling, 917);
        for n in 0..5000 {
            let shown = t.take(n, &[reading(&d, signal(n))]).unwrap();
            assert_eq!(shown.settling, n < settling);
            assert!(shown.settling || shown.microvolts[0].abs() < 10.0, "sample {n}: {}", shown.microvolts[0]);
        }
    }
    let mut t = traces(&d, None);
    assert!(t.take(0, &[0]).unwrap().settling);
    assert_eq!(t.settling_samples(), 733);
}

/// The readings a recording keeps are the ones that came, and other channels do not reach into one another.
// @verifies REQ-SIMFW-48#a
#[test]
fn the_raw_readings_are_not_touched_and_each_channel_is_its_own() {
    let d = described(24, 500);
    let mut nine: Traces<CHANNELS> = Traces::new(&d, DisplayFilter::demonstrator(Some(Mains::Hz50)), CheckLimits::demonstrator(500)).unwrap();
    let mut alone: Vec<_> = (0..CHANNELS).map(|_| traces(&d, Some(Mains::Hz50))).collect();
    let made = |n: u32| std::array::from_fn(|i| reading(&d, 1000.0 * i as f64 + 30.0 * sine(4.0 + i as f64, 500, n)));
    for n in 0..3000 {
        let raw: [i32; CHANNELS] = made(n);
        let shown = nine.take(n, &raw).unwrap();
        assert_eq!(raw, made(n));
        for (i, t) in alone.iter_mut().enumerate() {
            let one = t.take(n, &[raw[i]]).unwrap();
            assert_eq!((one.microvolts[0], one.checks[0]), (shown.microvolts[i], shown.checks[i]));
        }
    }
}

/// The hardest signals the amplifier can give, at the largest scale and at rates from slow to fast, for a minute of samples.
// @verifies REQ-SIMFW-48#d
#[test]
fn every_result_is_a_number_and_a_setting_that_cannot_work_is_refused() {
    let sites = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(|n| Site::new(n).unwrap());
    for rate in [130, 250, 500, 16_000, u16::MAX] {
        let d = Description::new(u32::MAX, 1, rate, Site::new("FCz").unwrap(), sites).unwrap();
        let hardest: [fn(u32) -> i32; 5] = [|_| MAX, |_| MIN, |n| if n % 2 == 0 { MAX } else { MIN }, |n| if n / 4 % 2 == 0 { MAX } else { MIN }, |_| i32::MIN];
        for signal in hardest {
            let mut t = traces(&d, Some(Mains::Hz60));
            for n in 0..30_000 {
                let y = t.take(n, &[signal(n)]).unwrap().microvolts[0];
                assert!(y.is_finite() && y.abs() <= 4.0 * d.microvolts(i32::MAX).abs());
            }
        }
    }
    let new = |rate, f: DisplayFilter, l: CheckLimits| Traces::<1>::new(&described(24, rate), f, l).err();
    let (f, l) = (DisplayFilter::demonstrator(Some(Mains::Hz60)), CheckLimits::demonstrator(500));
    assert_eq!((new(500, f, l), new(125, f, l)), (None, None));
    assert_eq!(new(124, f, l), Some(BadSetting));
    for bad in [0.0, -1.0, 125.0, f64::NAN, f64::INFINITY] {
        assert_eq!(new(500, DisplayFilter { drift_hz: bad, ..f }, l), Some(BadSetting));
        assert_eq!(new(500, DisplayFilter { notch_width_hz: bad, ..f }, l), Some(BadSetting));
        assert_eq!(new(500, f, CheckLimits { flat_uv: if bad == 125.0 { 200.0 } else { bad }, ..l }), Some(BadSetting));
        assert_eq!(new(500, f, CheckLimits { overload_part: bad, ..l }), Some(BadSetting));
    }
    assert_eq!(new(500, f, CheckLimits { noisy_uv: f64::INFINITY, ..l }), Some(BadSetting));
    assert_eq!(new(500, f, CheckLimits { window: 0, ..l }), Some(BadSetting));
}

/// The last judgement of ten seconds of one signal.
fn check(d: &Description, signal: impl Fn(u32) -> f64) -> Check {
    let mut t = traces(d, Some(Mains::Hz60));
    (0..5000).map(|n| t.take(n, &[reading(d, signal(n))]).unwrap()).last().unwrap().checks[0].unwrap()
}

/// Each on a steady level of 100 mV, as a real electrode gives, and just to either side of each limit.
// @verifies REQ-SIMFW-49#a,b,c
#[test]
fn a_flat_an_overloaded_and_a_noisy_channel_are_told_from_a_plain_one() {
    let d = described(24, 500);
    let rms = |uv: f64, hz: f64| move |n| 100_000.0 + uv * 2f64.sqrt() * sine(hz, 500, n);
    assert_eq!(check(&d, |_| 100_000.0), Check::Flat);
    assert_eq!(check(&d, rms(0.98, 10.0)), Check::Flat);
    assert_eq!(check(&d, rms(1.02, 10.0)), Check::NoFaultSeen);
    assert_eq!(check(&d, rms(20.0, 10.0)), Check::NoFaultSeen);
    assert_eq!(check(&d, rms(198.0, 10.0)), Check::NoFaultSeen);
    assert_eq!(check(&d, rms(202.0, 10.0)), Check::Noisy);
    // Hum that the picture hides is still said.
    assert_eq!(check(&d, |n| 300.0 * sine(60.0, 500, n) + 10.0 * sine(10.0, 500, n)), Check::Noisy);
    // The range is 187.5 mV, and 150 of it is the limit. One sample is enough, and a reading stuck at the end is not "flat".
    assert_eq!(check(&d, |n| if n == 4600 { 150_001.0 } else { 149_000.0 }), Check::Overloaded);
    assert_eq!(check(&d, |_| 149_999.0), Check::Flat);
    for stuck in [1e9, -1e9] {
        assert_eq!(check(&d, |_| stuck), Check::Overloaded);
    }
    // At half the gain the range is twice as wide.
    assert_eq!(check(&described(12, 500), |_| 151_000.0), Check::Flat);
}

// @verifies REQ-SIMFW-49#d
#[test]
fn a_channel_is_not_judged_until_a_whole_window_has_passed_and_again_after_a_gap() {
    let d = described(24, 500);
    let mut t = traces(&d, Some(Mains::Hz60));
    let first = t.settling_samples() + 500 - 1;
    let mut number = 0;
    for gap in [0, 1, 250] {
        number += gap;
        for n in 0..first + 700 {
            let shown = t.take(number, &[MAX]).unwrap();
            assert_eq!(shown.checks[0], (n >= first).then_some(Check::Overloaded));
            number += 1;
        }
    }
}

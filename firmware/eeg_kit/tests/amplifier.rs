//! The two converters: start-up, settings, samples and faults.

mod support;

use neurone_eeg_kit::ads1299::{microvolts, settings, Mode};
use neurone_eeg_kit::board::Chip;
use neurone_npps_channel::eeg_message::Source;
use neurone_npps_channel::kit_message::{KitMessage, Place, Stop};
use support::{brain, App, Bench, Test};

/// The kit on `bench` refuses, and a session says why and carries no reading.
fn refuses(bench: Bench, why: Stop) {
    let mut t = Test::on(bench);
    assert_eq!(t.kit.fault(), Some(why));
    let mut app = App::new(7);
    t.connect();
    t.press();
    t.pair(&mut app, "31415926").expect("paired");
    t.start(&mut app).expect("the app is told");
    t.run(3.0, Some(&mut app));
    assert_eq!((app.had.stopped(), app.had.ended, app.had.samples.len()), (Some(why), true, 0));
}

/// @verifies REQ-FWEEG-02
/// @verifies REQ-FWEEG-03#b
#[test]
fn the_settings_are_the_boards() {
    let [u1, u2] = [Chip::U1, Chip::U2].map(|c| settings(c, Mode::Electrodes));
    // 500 samples a second (DR 101) on both, each read alone (bit 6); only U1 gives out its clock (bit 5).
    assert_eq!((u1[1], u2[1]), (0xF5, 0xD5));
    for r in [&u1, &u2] {
        assert_eq!(r[2], 0xC0, "no test signal");
        assert_eq!(r[3] & 0b1110, 0b0000, "the bias amplifier is off");
        assert_eq!(r[4], 0x01, "6 nA at 7.8 Hz");
        assert_eq!((r[0x0D], r[0x0E]), (0, 0), "no input feeds the bias");
        assert_eq!((r[0x0F], r[0x10]), (0, 0), "no test current while recording");
        assert_eq!(r[0x15], 0, "SRB1 off");
        assert_eq!(r[0x17], 0, "no comparator");
    }
    assert_eq!(u1[5..13], [0x60; 8]);
    assert_eq!(u2[5..13], [0x60, 0x03, 0x60, 0x60, 0, 0, 0, 0]);
}

/// @verifies REQ-FWEEG-03#a
/// @verifies REQ-FWEEG-05#a
#[test]
fn a_good_pair_of_converters_passes() {
    // The pretend U2 answers only once U1's clock has run for its start-up time, and loses its settings at a reset.
    let t = Test::new();
    assert_eq!(t.kit.fault(), None);
}

/// @verifies REQ-FWEEG-03#c
/// @verifies REQ-FWEEG-05#a
#[test]
fn a_converter_that_is_not_itself_is_refused() {
    // The two parts swapped, the six-channel part, and a dead line.
    for (chip, id) in [(0, 0x3C), (1, 0x3E), (1, 0x3D), (0, 0x00), (1, 0xFF)] {
        let bench = Bench::new();
        bench.world().converters[chip].id = Some(id);
        refuses(bench, Stop::Setup);
    }
}

/// @verifies REQ-FWEEG-03#b
#[test]
fn every_setting_is_read_back() {
    for (chip, register) in [(0, 0x05), (0, 0x03), (1, 0x06), (1, 0x0F)] {
        let bench = Bench::new();
        bench.world().converters[chip].registers[register] ^= 0x10;
        bench.world().converters[chip].deaf_register = Some(register as u8);
        let mut t = Test::on(bench);
        if register != 0x0F {
            assert_eq!(t.kit.fault(), Some(Stop::Setup), "{chip} {register:#x}");
            continue;
        }
        // The test current's switch is only written with a 1 in the contact check.
        let mut app = App::new(7);
        t.connect();
        t.press();
        t.pair(&mut app, "31415926").expect("paired");
        t.start(&mut app).expect("started");
        t.run(46.0, Some(&mut app));
        assert_eq!(app.had.stopped(), Some(Stop::Setup));
    }
}

/// @verifies REQ-FWEEG-05#a
#[test]
fn a_clock_that_is_wrong_is_refused() {
    let bench = Bench::new();
    bench.world().clock = 1.05;
    refuses(bench, Stop::Rate);
    let bench = Bench::new();
    bench.world().clock = 1.02;
    assert_eq!(Test::on(bench).kit.fault(), None, "TI allows 2.5 %");
}

/// @verifies REQ-FWEEG-04#a
/// @verifies REQ-FWEEG-04#d
#[test]
fn each_reading_is_its_own_electrodes_at_its_own_time() {
    let (mut t, mut app) = Test::streaming();
    t.run(2.0, Some(&mut app));
    assert_eq!(app.had.gaps(), []);
    let samples = app.had.of(Source::Electrodes);
    // The app's number and the converter's own run together from the first sample.
    let last = samples.last().expect("samples");
    let made = t.bench.look().converters[0].made;
    let offset = last.0 - made;
    assert!(samples.len() > 900);
    let behind = (0..20).find(|b| (microvolts(last.1[0]) - brain(0, made - b)).abs() < 0.1 && (microvolts(last.1[8]) - brain(8, made - b)).abs() < 0.1);
    let behind = behind.expect("the last sample sent is one of the last twenty made");
    for (number, s) in &samples {
        for (site, v) in s.iter().enumerate() {
            let want = brain(site, number - offset - behind);
            assert!((microvolts(*v) - want).abs() < 0.1, "{number} {site}: {} {want}", microvolts(*v));
        }
    }
}

/// @verifies REQ-FWEEG-04#a
#[test]
fn a_missing_data_ready_is_a_gap_of_the_right_length() {
    let (mut t, mut app) = Test::streaming();
    let before = app.had.samples.len();
    // The interrupt misses three; then the loop stands still for 50 ms and the interrupt does not.
    t.bench.world().miss = 3;
    t.run(1.0, Some(&mut app));
    let last = t.bench.look().converters[0].made;
    t.bench.world().advance(50_000.0);
    let slept = t.bench.look().converters[0].made - last;
    t.run(1.0, Some(&mut app));
    let gaps = app.had.gaps();
    let lengths: Vec<u32> = gaps.iter().map(|(a, b)| b - a - 1).collect();
    assert_eq!(lengths.len(), 2, "{gaps:?}");
    assert_eq!(lengths[0], 3);
    assert!(lengths[1].abs_diff(slept) <= 1, "{lengths:?} {slept}");
    assert!(app.had.samples.len() > before + 900);
    // The app is told the count too.
    let lost = app.had.messages.iter().rev().find_map(|m| if let KitMessage::Status(s) = m { Some(s.lost) } else { None });
    assert_eq!(lost, Some(lengths.iter().sum()));
}

/// @verifies REQ-FWEEG-04#b
#[test]
fn a_wrong_status_word_is_never_sent() {
    let (mut t, mut app) = Test::streaming();
    t.bench.world().converters[1].status = Some(0x40);
    t.run(0.03, Some(&mut app));
    t.bench.world().converters[1].status = None;
    t.run(0.5, Some(&mut app));
    let gaps = app.had.gaps();
    assert_eq!(gaps.len(), 1);
    assert!((13..=17).contains(&(gaps[0].1 - gaps[0].0 - 1)), "{gaps:?}");
    assert_eq!(app.had.stopped(), None);
}

/// @verifies REQ-FWEEG-05#b
/// @verifies REQ-FWEEG-08#a
#[test]
fn a_fault_that_stays_stops_the_session_and_says_why() {
    type Fault = fn(&mut support::World);
    let faults: [(Fault, Stop); 6] = [
        (|w| w.converters[0].silent = true, Stop::Silent),
        (|w| w.converters[1].silent = true, Stop::Silent),
        (|w| w.converters[0].status = Some(0xFF), Stop::Status),
        (|w| w.converters[1].status = Some(0x00), Stop::Status),
        // A converter that lost its settings: U1 samples at half the rate, and U2 no longer reads the supply.
        (|w| w.converters[0].reset(), Stop::Rate),
        (|w| w.converters[1].reset(), Stop::Setup),
    ];
    for (fault, why) in faults {
        let (mut t, mut app) = Test::streaming();
        fault(&mut t.bench.world());
        let had = app.had.samples.len();
        t.run(3.0, Some(&mut app));
        assert_eq!((app.had.stopped(), app.had.ended), (Some(why), true));
        assert!(app.had.samples.len() - had < 1100, "it does not go on");
        assert!(!t.kit.holds_signal());
    }
}

/// @verifies REQ-FWEEG-05#c
/// @verifies REQ-FWEEG-08#b
#[test]
fn a_low_supply_stops_the_session_after_a_warning() {
    let (mut t, mut app) = Test::streaming();
    let low = |app: &App| app.had.messages.iter().rev().find_map(|m| if let KitMessage::Status(s) = m { Some((s.battery_low, s.supply_millivolts)) } else { None });
    assert_eq!(low(&app), Some((false, 4999)));
    t.bench.world().battery = 5300;
    t.run(2.5, Some(&mut app));
    assert_eq!(low(&app).map(|l| l.0), Some(true));
    assert_eq!(app.had.stopped(), None);
    t.bench.world().head.supply = 4.86;
    t.run(1.0, Some(&mut app));
    assert_eq!(app.had.stopped(), None);
    t.bench.world().head.supply = 4.84;
    t.run(1.0, Some(&mut app));
    assert_eq!((app.had.stopped(), app.had.ended), (Some(Stop::SupplyLow), true));
}

/// @verifies REQ-FWEEG-05#c
#[test]
fn a_low_supply_at_the_start_is_refused() {
    let supply = Bench::new();
    supply.world().head.supply = 4.7;
    refuses(supply, Stop::SupplyLow);
    let battery = Bench::new();
    battery.world().battery = 4700;
    refuses(battery, Stop::SupplyLow);
}

/// @verifies REQ-FWEEG-06#a
#[test]
fn one_electrode_at_a_time_carries_the_current() {
    for site in 0..9 {
        let on: u32 = [Chip::U1, Chip::U2].iter().map(|c| settings(*c, Mode::Contact(Place::Channel(site)))[0x0F].count_ones()).sum();
        assert_eq!(on, 1, "{site}");
    }
    assert_eq!(settings(Chip::U2, Mode::Contact(Place::Reference))[0x0F], 2);
    assert_eq!(settings(Chip::U1, Mode::Contact(Place::Reference))[0x0F], 0);
}

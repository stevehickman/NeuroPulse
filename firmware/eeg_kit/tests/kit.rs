//! The whole kit: pairing, the session, the contact check, the queue, and what is wiped.

mod support;

use neurone_eeg_kit::board::IMAGE_LEN;
use neurone_eeg_kit::store::NoIdentity;
use neurone_npps_channel::eeg_message::Source;
use neurone_npps_channel::hub_pairing::{self, FAILURE_LIMIT};
use neurone_npps_channel::hub_session::{self, KIND_COMMAND, KIND_DESCRIPTION, KIND_EEG, KIND_END};
use neurone_npps_channel::kit_message::{Ask, KitMessage, Place, Ratio, Stop};
use support::{App, Bench, Test};

/// @verifies REQ-FWEEG-07#a
#[test]
fn only_a_press_opens_the_pairing_window_and_only_for_a_while() {
    let mut t = Test::new();
    let mut app = App::new(7);
    t.connect();
    assert!(t.pair(&mut app, "31415926").is_none(), "no press");
    t.press();
    t.run(61.0, None);
    assert!(t.pair(&mut app, "31415926").is_none(), "too late");
    t.press();
    assert!(t.pair(&mut app, "31415926").is_some());
    assert!(t.pair(&mut App::new(8), "31415926").is_none(), "one press, one pairing");
}

/// @verifies REQ-FWEEG-10#a
#[test]
fn it_can_be_found_only_when_somebody_could_use_it() {
    let mut t = Test::new();
    let seen = |t: &mut Test| {
        t.run(0.01, None);
        t.bench.look().visible
    };
    assert!(!seen(&mut t), "paired with nobody");
    t.press();
    assert!(seen(&mut t), "its window is open");
    t.run(61.0, None);
    assert!(!seen(&mut t), "its window is shut");
    let (t, _) = Test::in_session();
    assert!(seen(&mut t.power_cycle()), "paired");
    let bench = Bench::new();
    bench.world().bench_code = None;
    let mut t = Test::on(bench);
    t.press();
    assert!(!seen(&mut t), "no identity");
}

/// @verifies REQ-FWEEG-07#a
#[test]
fn a_button_that_is_stuck_opens_nothing() {
    let bench = Bench::new();
    bench.world().button = true;
    let mut t = Test::on(bench);
    t.connect();
    t.run(1.0, None);
    assert!(t.pair(&mut App::new(7), "31415926").is_none());
}

/// @verifies REQ-SIMFW-41#e
/// @verifies REQ-FWEEG-07#c
#[test]
fn wrong_codes_are_counted_across_a_power_cut() {
    let mut t = Test::new();
    t.connect();
    for _ in 0..FAILURE_LIMIT / 2 {
        t.press();
        assert!(t.pair(&mut App::new(7), "31415927").is_none());
        t.take();
    }
    t = t.power_cycle();
    t.connect();
    for _ in 0..FAILURE_LIMIT / 2 {
        t.press();
        assert!(t.pair(&mut App::new(7), "31415927").is_none());
        t.take();
    }
    t.press();
    assert!(t.pair(&mut App::new(7), "31415926").is_none(), "locked, even for the right code");
}

/// @verifies REQ-FWEEG-07#c
#[test]
fn a_paired_app_stays_paired_and_a_stranger_gets_no_answer() {
    let (t, mut app) = Test::in_session();
    let kit = app.kit;
    let mut t = t.power_cycle();
    t.connect();
    assert_eq!(app.kit, kit);
    assert!(t.start(&mut app).is_some());
    let mut stranger = App::new(9);
    stranger.kit = kit;
    assert!(t.start(&mut stranger).is_none());
}

/// @verifies REQ-FWEEG-07#c
#[test]
fn what_the_kit_keeps_opens_on_no_other_chip_and_survives_a_broken_write() {
    let (mut t, mut app) = Test::in_session();
    // Neither key nor code lies readable in flash.
    let images = t.bench.look().images.concat();
    assert!(!images.windows(8).any(|w| w == support::CODE));
    // The power goes in the middle of the next write.
    t.drop_link();
    t.connect();
    t.press();
    t.bench.world().flash_dies_after = Some(IMAGE_LEN / 2);
    assert!(t.pair(&mut App::new(8), "31415926").is_none(), "no reply before the attempt is kept");
    t.bench.world().flash_dies_after = None;
    t = t.power_cycle();
    t.connect();
    assert!(t.start(&mut app).is_some(), "the other image is whole");
    // The same flash in another chip.
    t.bench.world().device = 2;
    t = t.power_cycle();
    assert_eq!(t.kit.identity(), Err(NoIdentity::NoCode));
}

/// @verifies REQ-FWEEG-07#c
/// @verifies REQ-FWEEG-05#a
#[test]
fn without_an_identity_or_a_random_source_the_kit_answers_nobody() {
    let no_code = Bench::new();
    no_code.world().bench_code = None;
    let no_random = Bench::new();
    no_random.world().random_works = false;
    let poor_code = Bench::new();
    poor_code.world().bench_code = Some(*b"11111111");
    for bench in [no_code, no_random, poor_code] {
        let mut t = Test::on(bench);
        assert!(t.kit.identity().is_err());
        t.connect();
        t.press();
        assert!(t.pair(&mut App::new(7), "31415926").is_none());
        assert_eq!(t.bench.look().ever_sent, 0);
    }
    // It fails later: no key is made from it.
    let (mut t, mut app) = Test::in_session();
    t.drop_link();
    t.connect();
    t.bench.world().random_works = false;
    assert!(t.start(&mut app).is_none());
}

/// @verifies REQ-FWEEG-07#b
/// @verifies REQ-FWHUB-81
/// @verifies REQ-SIMFW-46#a
#[test]
fn nothing_leaves_the_kit_but_the_handshakes_and_what_is_sealed() {
    let mut t = Test::new();
    let mut app = App::new(7);
    t.connect();
    t.run(5.0, None);
    assert_eq!(t.bench.look().ever_sent, 0, "a phone that has said nothing hears nothing");
    t.press();
    t.pair(&mut app, "31415926").expect("paired");
    t.run(1.0, None);
    assert!(t.take().is_none(), "no session, no word");
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ZerosKept));
    t.start(&mut app).expect("started");
    let mut kinds = [0; 256];
    for _ in 0..400 {
        t.run(0.01, None);
        while let Some(m) = t.take() {
            kinds[m[0] as usize] += 1;
        }
    }
    let sealed = [KIND_COMMAND, KIND_EEG, KIND_DESCRIPTION];
    assert!(kinds.iter().enumerate().all(|(k, n)| *n == 0 || sealed.contains(&(k as u8))));
    assert_eq!(kinds[KIND_DESCRIPTION as usize], 1);
    // And in one that streams, every message opened (`App::open`), and no reading can be seen in one.
    let (t, app) = Test::streaming();
    assert_eq!((app.had.refused, app.had.missing), (0, 0));
    let d = app.had.description.expect("said");
    assert_eq!((d.gain(), d.rate_hz(), d.reference_microvolts(), d.reference().name()), (24, 500, 4_500_000, "FCz"));
    assert_eq!(d.channels().map(|c| c.name().to_string()).join(" "), "Fp1 Fp2 F3 F4 C3 C4 P3 P4 Oz");
    let readings: Vec<[u8; 6]> = app.had.samples.iter().map(|s| [s.2[0], s.2[1]].map(|v| v.to_be_bytes()).concat()[..].try_into().map(|b: [u8; 8]| [b[1], b[2], b[3], b[5], b[6], b[7]]).unwrap()).take(50).collect();
    assert!(!app.had.sealed.iter().any(|m| m.windows(6).any(|w| readings.iter().any(|r| r == w))));
    drop(t);
}

/// @verifies REQ-FWEEG-06#a
/// @verifies REQ-FWEEG-06#b
#[test]
fn the_contact_check_names_each_electrode_and_gives_its_figures() {
    let (mut t, mut app) = Test::paired();
    // The bench first: 0 ohm everywhere.
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ZerosKept));
    assert!(app.had.readings().iter().all(|r| r.zero.is_none() && r.above_zero_ohm().is_none()), "no word without a zero");
    t.drop_link();
    // Then a head, and a converter whose current has drifted.
    {
        let mut w = t.bench.world();
        w.head.site = [5e3, 10e3, 20e3, 30e3, 40e3, 50e3, 60e3, 80e3, 100e3];
        (w.head.reference, w.head.bias, w.head.nanoamps) = (15e3, 25e3, 5.2);
    }
    t = t.power_cycle();
    t.connect();
    t.start(&mut app).expect("started");
    t.run(46.0, Some(&mut app));
    let steps = app.had.steps();
    let order: Vec<usize> = steps.iter().map(|s| s.driven.index()).collect();
    assert_eq!(order, (0..10).collect::<Vec<_>>());
    assert!(steps.iter().all(|s| (s.picoamperes, s.samples_per_cycle, s.before_ohm) == (6000, 64, 601_000)));
    let want = [5e3, 10e3, 20e3, 30e3, 40e3, 50e3, 60e3, 80e3, 100e3, 15e3, 25e3];
    let readings = app.had.readings();
    assert_eq!(readings.len(), 11);
    for r in &readings {
        let got = r.above_zero_ohm().expect("a current and a zero") as f64;
        assert!((got - want[r.place.index()]).abs() < 500.0, "{:?} {got}", r.place);
        assert_eq!(r.sense_ohm, 201_000);
        let (ratio, zero) = (r.ratio().unwrap(), r.zero.unwrap());
        assert!(zero.imaginary < -50_000, "the board's own filter is seen: {zero:?}");
        assert!((ratio.imaginary - zero.imaginary).abs() < 2_500, "and taken out, a resistor is a resistor: {ratio:?}");
    }
    // While it runs, what is sent says so, and no message claims that an electrode is good (`App::open`).
    let check = app.had.of(Source::ContactCheck);
    let eeg = app.had.of(Source::Electrodes);
    assert!(check.len() > 20_000 && !eeg.is_empty() && check.last().unwrap().0 < eeg[0].0);
    for s in &steps {
        assert!(check.iter().any(|c| c.0 >= s.first && c.0 < s.first + 200), "{s:?}");
    }
}

/// @verifies REQ-FWEEG-06#c
#[test]
fn a_loose_site_is_reported_and_a_dead_current_stops_the_kit() {
    let (mut t, mut app) = Test::in_session();
    t.bench.world().head.site[3] = f64::INFINITY;
    t.run(46.0, Some(&mut app));
    let loose = app.had.readings().into_iter().find(|r| r.place == Place::Channel(3)).expect("a reading");
    assert!(loose.overloaded && !loose.current_seen() && loose.above_zero_ohm().is_none());
    assert_eq!(app.had.stopped(), None);
    // The bias electrode off: the current gets home from nowhere, and nothing can be judged.
    for nanoamps in [0.0, 9.5] {
        let (mut t, mut app) = Test::in_session();
        t.bench.world().head.nanoamps = nanoamps;
        t.run(46.0, Some(&mut app));
        assert_eq!((app.had.stopped(), app.had.of(Source::Electrodes).len()), (Some(Stop::TestCurrent), 0));
    }
    let (mut t, mut app) = Test::in_session();
    t.bench.world().head.bias = f64::INFINITY;
    t.run(46.0, Some(&mut app));
    assert_eq!(app.had.stopped(), Some(Stop::TestCurrent));
}

/// @verifies REQ-FWEEG-06#c
/// @verifies REQ-FWEEG-06#d
#[test]
fn a_shorted_resistor_is_refused_and_a_false_zero_is_not_kept() {
    let (mut t, mut app) = Test::in_session();
    t.bench.world().head.guard[4] = 501e3;
    // The app cannot go round it.
    let ask = app.ask(Ask::Electrodes);
    t.tell(&ask);
    t.run(46.0, Some(&mut app));
    assert_eq!((app.had.stopped(), app.had.of(Source::Electrodes).len()), (Some(Stop::ResistorShort), 0));
    // A net with 70 kohm at one electrode is not at 0 ohm.
    let (mut t, mut app) = Test::paired();
    t.bench.world().head.site[2] = 70e3;
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::Zero));
    // Nor is one with a capacitor at an electrode.
    t.bench.world().head.site[2] = 200e3;
    t.bench.world().head.site_farad[2] = 200e-9;
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::Zero));
    assert!(!t.kit.held());
    // And one with a shorted resistor is found by what the resistors should give, with no zero to compare with.
    t.bench.world().head.site[2] = 0.0;
    t.bench.world().head.guard[2] = 501e3;
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ResistorShort));
    assert!(t.kit.held());
}

fn refused(t: &mut Test, app: &mut App, why: Stop) {
    for ask in [None, Some(Ask::Electrodes), Some(Ask::CheckContact), Some(Ask::TestSignal)] {
        t.start(app).expect("a session, to say why");
        if let Some(ask) = ask {
            let ask = app.ask(ask);
            t.tell(&ask);
        }
        t.run(3.0, Some(app));
        assert_eq!((app.had.stopped(), app.had.ended, app.had.samples.len()), (Some(why), true, 0), "{ask:?}");
        assert!(app.had.steps().is_empty(), "no current either");
    }
}

/// @verifies REQ-FWEEG-09#a
/// @verifies REQ-FWEEG-09#b
#[test]
fn a_possible_short_is_remembered_until_the_bench_check_passes() {
    let (mut t, mut app) = Test::in_session();
    t.bench.world().head.guard[4] = 501e3;
    t.run(46.0, Some(&mut app));
    assert_eq!(app.had.stopped(), Some(Stop::ResistorShort));
    // The resistor reads right again, which proves nothing.
    t.bench.world().head.guard[4] = 601e3;
    refused(&mut t, &mut app, Stop::ResistorShort);
    let mut t = t.power_cycle();
    t.connect();
    refused(&mut t, &mut app, Stop::ResistorShort);
    // Another app, newly paired.
    t.press();
    let mut other = App::new(8);
    t.pair(&mut other, "31415926").expect("paired");
    refused(&mut t, &mut other, Stop::ResistorShort);
    // New zeros do not clear it.
    assert_eq!(t.bench_check(&mut other, Ask::StoreZeros), Some(Stop::ZerosKept));
    refused(&mut t, &mut other, Stop::ResistorShort);
    // Nor a check that finds an electrode not good enough, or loose, or the short; nor one cut off.
    for (site, guard, why) in [(60e3, 601e3, Stop::NetNotPassed), (f64::INFINITY, 601e3, Stop::NetNotPassed), (0.0, 501e3, Stop::ResistorShort)] {
        (t.bench.world().head.site[7], t.bench.world().head.guard[7]) = (site, guard);
        assert_eq!(t.bench_check(&mut other, Ask::Recheck), Some(why));
        assert!(t.kit.held());
    }
    t.bench.world().head.guard[7] = 601e3;
    t.start(&mut app).expect("started");
    for ask in [Ask::Recheck, Ask::Electrodes, Ask::TestSignal] {
        let ask = app.ask(ask);
        t.tell(&ask);
    }
    t.run(40.0, Some(&mut app));
    assert_eq!((app.had.stopped(), app.had.of(Source::Electrodes).len(), app.had.of(Source::TestSignal).len()), (None, 0, 0));
    t.drop_link();
    t.connect();
    refused(&mut t, &mut app, Stop::ResistorShort);
    // The whole check at 0 ohm does, for every app and after a restart.
    assert_eq!(t.bench_check(&mut app, Ask::Recheck), Some(Stop::NetPassed));
    let mut t = t.power_cycle();
    t.connect();
    assert!(!t.kit.held());
    t.start(&mut other).expect("started");
    t.run(46.0, Some(&mut other));
    assert!(!other.had.of(Source::Electrodes).is_empty());
}

/// @verifies REQ-FWEEG-09#b
#[test]
fn a_damaged_or_missing_record_counts_as_a_possible_short() {
    type Harm = fn(&mut Vec<u8>);
    let harms: [Harm; 3] = [|i| i[100] ^= 1, |i| i.fill(0xFF), |i| i[IMAGE_LEN / 2..].fill(0xFF)];
    for harm in harms {
        for slot in 0..2 {
            let (t, mut app) = Test::in_session();
            harm(&mut t.bench.world().images[slot]);
            let mut t = t.power_cycle();
            assert_eq!(t.kit.identity(), Ok(()), "the other image is whole");
            t.connect();
            assert!(t.kit.held());
            // The older image may be the one left, from before the zeros.
            let why = t.bench_check(&mut app, Ask::Recheck);
            if why == Some(Stop::NoZeros) {
                assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ZerosKept));
                assert!(t.kit.held());
                assert_eq!(t.bench_check(&mut app, Ask::Recheck), Some(Stop::NetPassed));
            } else {
                assert_eq!(why, Some(Stop::NetPassed));
            }
            assert!(!t.power_cycle().kit.held());
        }
    }
    // Both lost, and the code written again: a new identity, and not a clean one.
    let (t, _) = Test::in_session();
    t.bench.world().images.iter_mut().for_each(|i| i[0] ^= 1);
    let t = t.power_cycle();
    assert_eq!(t.kit.identity(), Err(NoIdentity::NoCode));
    t.bench.world().bench_code = Some(*support::CODE);
    assert!(t.power_cycle().kit.held());
}

/// @verifies REQ-FWEEG-09#a
#[test]
fn a_mark_the_flash_does_not_take_still_holds() {
    let (mut t, mut app) = Test::in_session();
    t.bench.world().head.guard[4] = 501e3;
    t.bench.world().flash_dies_after = Some(IMAGE_LEN / 2);
    t.run(46.0, Some(&mut app));
    assert_eq!(app.had.stopped(), Some(Stop::ResistorShort));
    t.bench.world().head.guard[4] = 601e3;
    refused(&mut t, &mut app, Stop::ResistorShort);
    // The flash fails again when the mark is to go: it stays.
    assert_eq!(t.bench_check(&mut app, Ask::Recheck), Some(Stop::NetNotPassed));
    t.bench.world().flash_dies_after = None;
    let mut t = t.power_cycle();
    t.connect();
    refused(&mut t, &mut app, Stop::ResistorShort);
}

/// @verifies REQ-FWEEG-09#c
/// @verifies REQ-FWEEG-09#d
#[test]
fn without_zeros_there_are_no_electrodes_and_with_a_net_no_test_signal_before_the_check() {
    let (mut t, mut app) = Test::paired();
    refused(&mut t, &mut app, Stop::NoZeros);
    assert_eq!(t.bench_check(&mut app, Ask::Recheck), Some(Stop::NoZeros));
    // With no net plugged in nobody can wear one: the test signal, named as that, and nothing else.
    t.bench.world().net = false;
    t.start(&mut app).expect("started");
    for ask in [Ask::TestSignal, Ask::Electrodes, Ask::CheckContact] {
        let ask = app.ask(ask);
        t.tell(&ask);
        t.run(1.5, Some(&mut app));
    }
    assert_eq!((app.had.stopped(), app.had.steps().len()), (None, 0));
    assert!(app.had.samples.len() > 1500 && app.had.samples.iter().all(|s| s.1 == Source::TestSignal));
    // A net is plugged in under it: the kit goes back to what it may do, and that is nothing.
    let had = app.had.samples.len();
    t.bench.world().net = true;
    t.run(3.0, Some(&mut app));
    assert_eq!((app.had.stopped(), app.had.ended), (Some(Stop::NoZeros), true));
    assert!(app.had.samples.len() < had + 60);
    // With zeros the check comes first, whatever is asked, and again in each session.
    assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ZerosKept));
    t.start(&mut app).expect("started");
    for _ in 0..5 {
        let ask = app.ask(Ask::TestSignal);
        t.tell(&ask);
        t.run(1.0, Some(&mut app));
    }
    assert!(app.had.samples.iter().all(|s| s.1 == Source::ContactCheck));
    t.run(42.0, Some(&mut app));
    let ask = app.ask(Ask::TestSignal);
    t.tell(&ask);
    t.run(1.0, Some(&mut app));
    let mut kinds: Vec<Source> = app.had.samples.iter().map(|s| s.1).collect();
    kinds.dedup();
    assert_eq!(kinds, [Source::ContactCheck, Source::Electrodes, Source::TestSignal]);
}

/// The size and the lag of an electrode that is partly a capacitor come out as they are.
/// @verifies REQ-FWEEG-06#b
#[test]
fn a_capacitor_is_told_from_a_resistor() {
    let (mut t, mut app) = Test::in_session();
    {
        let mut w = t.bench.world();
        w.head.site[2] = 50e3;
        w.head.site_farad[2] = 400e-9;
        w.head.site[3] = 30e3;
    }
    t.run(46.0, Some(&mut app));
    let part = |c: u8| {
        let r = app.had.readings().into_iter().find(|r| r.place == Place::Channel(c)).unwrap();
        let (Ratio { real, imaginary }, zero) = (r.ratio().unwrap(), r.zero.unwrap());
        [(real - zero.real) as f64 * 0.201, (imaginary - zero.imaginary) as f64 * 0.201]
    };
    // R over 1 + jwRC at 7.8125 Hz.
    let wrc = 2.0 * std::f64::consts::PI * 7.8125 * 50e3 * 400e-9;
    let want = [50e3 / (1.0 + wrc * wrc), -50e3 * wrc / (1.0 + wrc * wrc)];
    let got = part(2);
    assert!(got.iter().zip(want).all(|(g, w)| (g - w).abs() < 1_000.0), "{got:?} {want:?}");
    let got = part(3);
    assert!((got[0] - 30e3).abs() < 200.0 && got[1].abs() < 200.0, "{got:?}");
}

/// @verifies REQ-FWEEG-04#c
/// @verifies REQ-SIMFW-45#b
#[test]
fn a_radio_that_stops_leaves_a_gap_and_nothing_made_up() {
    let (mut t, mut app) = Test::streaming();
    t.bench.world().jammed = true;
    t.run(1.0, Some(&mut app));
    t.bench.world().jammed = false;
    t.run(1.0, Some(&mut app));
    assert_eq!((app.had.gaps(), app.had.missing), (vec![], 0), "one second fits");
    t.bench.world().jammed = true;
    t.run(4.0, Some(&mut app));
    t.bench.world().jammed = false;
    t.run(2.0, Some(&mut app));
    let gaps = app.had.gaps();
    assert_eq!(gaps.len(), 1, "{gaps:?}");
    let lost = gaps[0].1 - gaps[0].0 - 1;
    assert!((1100..1300).contains(&lost), "{lost}");
    let dropped = app.had.messages.iter().rev().find_map(|m| if let KitMessage::Status(s) = m { Some(s.dropped) } else { None });
    assert_eq!(dropped, Some(lost));
    assert_eq!((app.had.refused, app.had.missing, app.had.stopped()), (0, 0, None));
}

/// @verifies REQ-FWEEG-07#d
/// @verifies REQ-FWHUB-84
/// @verifies REQ-SIMFW-44#e
#[test]
fn the_end_of_a_session_wipes_it() {
    type End = fn(&mut Test, &mut App);
    let ends: [(End, bool); 4] = [
        (|t, _| t.drop_link(), false),
        (|t, app| { let end = app.session.as_mut().unwrap().end().unwrap(); t.tell(&end) }, false),
        (|t, app| { let stop = app.ask(Ask::Stop); t.tell(&stop) }, true),
        (|t, _| t.bench.world().net = false, true),
    ];
    for (end, says_so) in ends {
        let (mut t, mut app) = Test::streaming();
        t.bench.world().jammed = true;
        t.run(0.5, None);
        assert!(t.kit.holds_signal());
        t.bench.world().jammed = false;
        end(&mut t, &mut app);
        t.run(1.5, says_so.then_some(&mut app));
        assert!(!t.kit.holds_signal());
        assert_eq!(app.had.ended, says_so);
        t.bench.world().from_kit.clear();
        let sent = t.bench.look().ever_sent;
        t.run(2.0, None);
        assert_eq!(t.bench.look().ever_sent, sent, "silence");
    }
    // One that never hears the goodbye go out.
    let (mut t, mut app) = Test::streaming();
    let stop = app.ask(Ask::Stop);
    t.bench.world().jammed = true;
    t.tell(&stop);
    t.run(1.5, None);
    assert!(!t.kit.holds_signal());
}

/// @verifies REQ-FWEEG-07#d
/// @verifies REQ-SIMFW-43
#[test]
fn a_reset_in_the_middle_of_a_session_ends_it_for_good() {
    let (t, mut app) = Test::streaming();
    let had = app.had.samples.len();
    let old = app.ask(Ask::Electrodes);
    let mut t = t.power_cycle();
    t.connect();
    t.tell(&old);
    t.run(2.0, Some(&mut app));
    assert_eq!((app.had.samples.len(), t.bench.look().from_kit.len()), (had, 0), "the old session is worth nothing");
    assert!(!t.kit.holds_signal());
    t.start(&mut app).expect("a new one starts");
    t.run(2.0, Some(&mut app));
    assert_eq!((app.had.refused, app.had.samples[0].1), (0, Source::ContactCheck), "with the check first");
}

/// @verifies REQ-FWEEG-01
#[test]
fn a_stop_that_is_lost_is_tried_again() {
    let (mut t, mut app) = Test::streaming();
    // Both converters are out of reach when the app says stop.
    t.bench.world().bus_dead = true;
    let end = app.session.as_mut().unwrap().end().unwrap();
    t.tell(&end);
    t.run(0.1, None);
    t.bench.world().bus_dead = false;
    assert!(t.bench.look().converters.iter().all(|c| c.is_continuous()));
    t.run(0.1, None);
    assert!(t.bench.look().converters.iter().all(|c| !c.is_continuous()));
}

/// @verifies REQ-FWEEG-08#a
#[test]
fn a_link_that_is_too_small_or_a_net_that_is_out_is_said() {
    for (limit, net, why) in [(60, true, Stop::LinkTooSmall), (244, false, Stop::NetOut)] {
        let (mut t, mut app) = Test::in_session();
        t.drop_link();
        t.connect();
        t.bench.world().net = net;
        t.bench.world().limit = limit;
        // The answer and the last words fit in 60 bytes. The description does not.
        t.start(&mut app).expect("started");
        t.run(3.0, Some(&mut app));
        assert_eq!((app.had.stopped(), app.had.ended, app.had.samples.len()), (Some(why), true, 0));
    }
}

/// @verifies REQ-SIMFW-44#b
#[test]
fn rubbish_from_the_radio_changes_nothing() {
    let (mut t, mut app) = Test::streaming();
    let good = app.ask(Ask::TestSignal);
    for i in 0..good.len() {
        let mut bad = good.clone();
        bad[i] ^= 1;
        t.tell(&bad);
    }
    for kind in 0..=255 {
        t.tell(&[kind]);
        t.tell(&[kind; 147]);
    }
    t.tell(&[]);
    t.run(0.5, Some(&mut app));
    assert!(app.had.of(Source::TestSignal).is_empty());
    assert_eq!(app.had.stopped(), None);
    t.tell(&good);
    t.run(1.0, Some(&mut app));
    let test = app.had.of(Source::TestSignal);
    assert!(test.len() > 300, "the good one works");
    assert!(app.had.of(Source::Electrodes).last().unwrap().0 < test[0].0);
}

/// @verifies-none the pretend app speaks the channel's own message kinds, which this pins
#[test]
fn the_kinds_are_those_the_app_sends() {
    assert_eq!([hub_pairing::KIND_START, hub_pairing::KIND_KEYS, hub_session::KIND_START, hub_session::KIND_CONFIRM, KIND_END], [1, 3, 5, 7, 10]);
}

/// @verifies REQ-FWEEG-08#c
#[test]
fn the_light_tells_a_fault_from_a_session() {
    let on = |t: &mut Test| (0..200).filter(|_| { t.run(0.01, None); t.bench.look().light }).count();
    let mut idle = Test::new();
    assert!((5..20).contains(&on(&mut idle)));
    let no_radio = Bench::new();
    no_radio.world().radio_works = false;
    assert!((35..55).contains(&on(&mut Test::on(no_radio))));
    let (mut t, mut app) = Test::streaming();
    assert_eq!(on(&mut t), 200);
    t.bench.world().battery = 5300;
    t.run(1.5, Some(&mut app));
    assert!((120..160).contains(&on(&mut t)));
}

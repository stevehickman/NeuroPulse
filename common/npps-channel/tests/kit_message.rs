//! What the kit and the app say beside the EEG (`src/kit_message.rs`).

use neurone_npps_channel::kit_message::{Ask, KitMessage, NotKnown, Place, Ratio, Reading, Status, Step, Stop, MAX_LEN, PLACES};

fn every_kind() -> Vec<KitMessage> {
    let reading = Reading {
        place: Place::Bias,
        overloaded: true,
        in_phase: -1,
        quadrature: i32::MIN,
        doubt: 2,
        sense_nanovolts: 3,
        sense_doubt: 4,
        sense_ohm: 201_000,
        zero: Some(Ratio { real: 2_990_050, imaginary: -7 }),
    };
    let mut all = vec![
        KitMessage::Step(Step { driven: Place::Reference, first: u32::MAX, picoamperes: 6000, samples_per_cycle: 64, before_ohm: 601_000 }),
        KitMessage::Reading(reading),
        KitMessage::Reading(Reading { zero: None, overloaded: false, ..reading }),
        KitMessage::Status(Status { next: 1, micros: u64::MAX, battery_millivolts: 6000, supply_millivolts: 4999, battery_low: true, lost: 7, dropped: 9 }),
    ];
    all.extend(Stop::ALL.map(KitMessage::Stopped));
    all.extend([Ask::CheckContact, Ask::Electrodes, Ask::TestSignal, Ask::StoreZeros, Ask::Stop, Ask::Recheck].map(KitMessage::Ask));
    all.extend((0..PLACES).map(|i| KitMessage::Reading(Reading { place: Place::at(i).unwrap(), ..reading })));
    all
}

/// @verifies REQ-FWEEG-08#a
#[test]
fn every_message_comes_back_as_it_was_written() {
    let mut longest = 0;
    for m in every_kind() {
        let mut out = [0; MAX_LEN];
        let len = m.write(&mut out);
        longest = longest.max(len);
        assert_eq!(KitMessage::read(&out[..len]), Ok(m));
        assert_eq!(KitMessage::read(&out[..len - 1]), Err(NotKnown), "cut: {m:?}");
        let long = [&out[..len], &[0]].concat();
        assert_eq!(KitMessage::read(&long), Err(NotKnown), "too long: {m:?}");
    }
    assert_eq!(longest, MAX_LEN);
}

/// @verifies REQ-FWEEG-08#a
#[test]
fn what_this_version_does_not_know_is_refused() {
    let mut reading = [0; MAX_LEN];
    reading[0] = 2;
    for (at, bad) in [(1, PLACES as u8), (2, 2)] {
        let mut m = reading;
        m[at] = bad;
        assert_eq!(KitMessage::read(&m), Err(NotKnown));
    }
    for m in [&[][..], &[0], &[6, 1], &[4, 0], &[4, 17], &[5, 0], &[5, 7]] {
        assert_eq!(KitMessage::read(m), Err(NotKnown), "{m:?}");
    }
}

/// @verifies REQ-FWEEG-06#b
#[test]
fn a_contact_is_the_change_of_the_ratio_whatever_the_current() {
    let at = |ohm: f64, nanoamps: f64, zero| Reading {
        place: Place::Channel(0),
        overloaded: false,
        in_phase: ((601_000.0 + ohm) * nanoamps) as i32,
        quadrature: (-20_000.0 * nanoamps) as i32,
        doubt: 10_000,
        sense_nanovolts: (201_000.0 * nanoamps) as u32,
        sense_doubt: 10_000,
        sense_ohm: 201_000,
        zero,
    };
    let zero = at(0.0, 7.6, None).ratio();
    for nanoamps in [6.1, 7.6, 9.1] {
        for ohm in [0.0, 40_000.0, 100_000.0, -100_000.0] {
            let got = at(ohm, nanoamps, zero).above_zero_ohm().unwrap() as f64;
            assert!((got - ohm).abs() < 2.0, "{ohm} {got}");
        }
    }
    assert_eq!(at(0.0, 7.6, None).above_zero_ohm(), None, "no zero, no contact");
    let dead = Reading { sense_nanovolts: 9_000, ..at(0.0, 7.6, zero) };
    assert_eq!((dead.ratio(), dead.above_zero_ohm()), (None, None), "no current, no contact");
    let over = Reading { overloaded: true, ..at(0.0, 7.6, zero) };
    assert_eq!(over.above_zero_ohm(), None);
}

//! What one live EEG message holds (`REQ-SIMFW-45`; NP-SIM-FW-001 §39.3). The readings are made by a formula; none is a person's.

use neurone_npps_channel::eeg_message::*;
use neurone_npps_channel::hub_session::{MAX_SEALED_LEN, SEAL_OVERHEAD};

const MIN: i32 = -(1 << 23);
const MAX: i32 = (1 << 23) - 1;

/// The bytes on the wire, written out by hand, so a change to the layout is seen.
// @verifies REQ-SIMFW-45#a,b,c
#[test]
fn a_message_is_these_bytes_and_reads_back() {
    let samples = [[0, 1, -1, MAX, MIN, 0x0001_0203, -2, 256, -256], [7; CHANNELS]];
    let mut out = [0xAA; 80];
    let n = write(0x0102_0304, Source::Electrodes, Some(Loose(0b10_0000_0001)), &samples, &mut out).unwrap();
    let mut want = vec![1, 2, 3, 4, 2, 1, 0x82, 0x01];
    want.extend([0, 0, 0, 0, 0, 1, 0xFF, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0x80, 0, 0]);
    want.extend([1, 2, 3, 0xFF, 0xFF, 0xFE, 0, 1, 0, 0xFF, 0xFF, 0]);
    want.extend([0, 0, 7].repeat(CHANNELS));
    assert_eq!(&out[..n], &want[..]);

    let m = EegMessage::read(&out[..n]).unwrap();
    assert_eq!((m.first, m.source, m.contact), (0x0102_0304, Source::Electrodes, Some(Loose(0b10_0000_0001))));
    assert_eq!(m.samples().collect::<Vec<_>>(), [(0x0102_0304, samples[0]), (0x0102_0305, samples[1])]);
}

/// Contact not judged is a different thing from every electrode good.
// @verifies REQ-SIMFW-45#d
#[test]
fn contact_that_was_not_judged_does_not_read_as_good() {
    let mut out = [0u8; 80];
    for contact in [None, Some(Loose(0))] {
        let n = write(0, Source::ContactCheck, contact, &[[0; CHANNELS]], &mut out).unwrap();
        assert_eq!(EegMessage::read(&out[..n]).unwrap().contact, contact);
    }
    assert_eq!(write(0, Source::Electrodes, Some(Loose(1 << 10)), &[[0; CHANNELS]], &mut out), Err(Refusal::Contact));
    // Bits set while the message says that nothing was judged, and a bit that names no electrode.
    for bits in [0x0001u16, 0x8400, 0x4000] {
        let n = write(0, Source::Electrodes, None, &[[0; CHANNELS]], &mut out).unwrap();
        out[6..8].copy_from_slice(&bits.to_be_bytes());
        assert_eq!(EegMessage::read(&out[..n]), Err(Refusal::Contact));
    }
}

// @verifies REQ-SIMFW-45#c
#[test]
fn each_source_reads_back_and_an_unknown_one_is_refused() {
    let mut out = [0u8; 80];
    let sources = [Source::Electrodes, Source::TestSignal, Source::ContactCheck];
    for s in sources {
        let n = write(0, s, None, &[[0; CHANNELS]], &mut out).unwrap();
        assert_eq!(EegMessage::read(&out[..n]).unwrap().source, s);
    }
    for unknown in (0..=255u8).filter(|b| !sources.iter().any(|s| *s as u8 == *b)) {
        out[5] = unknown;
        assert_eq!(EegMessage::read(&out[..MIN_ROOM - SEAL_OVERHEAD]), Err(Refusal::Source));
    }
}

// @verifies REQ-SIMFW-45#a,b
#[test]
fn a_reading_or_a_number_that_does_not_fit_is_refused_and_never_cut() {
    let mut out = [0u8; MAX_SEALED_LEN];
    for bad in [MIN - 1, MAX + 1, i32::MIN, i32::MAX] {
        let mut s = [0; CHANNELS];
        s[8] = bad;
        assert_eq!(write(0, Source::Electrodes, None, &[s], &mut out), Err(Refusal::Reading));
    }
    let two = [[0; CHANNELS]; 2];
    assert_eq!(write(u32::MAX, Source::Electrodes, None, &two, &mut out), Err(Refusal::Number));
    assert_eq!(write(0, Source::Electrodes, None, &[], &mut out), Err(Refusal::Count));
    assert_eq!(write(0, Source::Electrodes, None, &[[0; CHANNELS]; 18], &mut out), Err(Refusal::Count));
    assert_eq!(write(0, Source::Electrodes, None, &two, &mut out[..61]), Err(Refusal::Buffer));
    assert!(out.iter().all(|b| *b == 0));
    let n = write(u32::MAX - 1, Source::Electrodes, None, &two, &mut out).unwrap();
    assert_eq!(EegMessage::read(&out[..n]).unwrap().samples().last(), Some((u32::MAX, [0; CHANNELS])));
    out[..4].copy_from_slice(&u32::MAX.to_be_bytes());
    assert_eq!(EegMessage::read(&out[..n]), Err(Refusal::Number));
}

// @verifies REQ-SIMFW-45#a
#[test]
fn a_length_that_is_not_the_counts_is_refused() {
    let mut out = [0u8; 200];
    let n = write(9, Source::TestSignal, None, &[[5; CHANNELS]; 5], &mut out).unwrap();
    for len in (0..=200).filter(|l| *l != n) {
        assert_eq!(EegMessage::read(&out[..len]), Err(Refusal::Length));
    }
    out[4] = 0;
    assert_eq!(EegMessage::read(&out[..FIELDS_LEN]), Err(Refusal::Count));
}

/// The plan's table (software-plan.md §4.2), and every room in between: what the function says fits does, and one more does not.
// @verifies REQ-SIMFW-45#e
#[test]
fn a_link_too_small_for_one_sample_is_refused_and_a_larger_one_is_filled() {
    for (room, samples, sealed) in [(182, 5, 169), (244, 7, 223), (512, 17, 493)] {
        assert_eq!(samples_per_message(room), Ok(samples));
        assert_eq!(FIELDS_LEN + samples * SAMPLE_LEN + SEAL_OVERHEAD, sealed);
    }
    assert_eq!(samples_per_message(20), Err(Refusal::LinkTooSmall { room: 20 }));
    let mut out = [0u8; MAX_SEALED_LEN];
    for room in 0..2000 {
        match samples_per_message(room) {
            Err(r) => assert_eq!((r, room < 61), (Refusal::LinkTooSmall { room }, true)),
            Ok(n) => {
                let len = write(0, Source::TestSignal, None, &vec![[0; CHANNELS]; n], &mut out).unwrap() + SEAL_OVERHEAD;
                assert!(len <= room.min(MAX_SEALED_LEN) && len + SAMPLE_LEN > room.min(MAX_SEALED_LEN));
            }
        }
    }
}

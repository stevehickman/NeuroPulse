//! The seal round what the kit keeps (`src/kit_record.rs`).

use neurone_npps_channel::kit_record::{open_record, seal_record, RECORD_OVERHEAD};

/// @verifies REQ-FWEEG-07#c
#[test]
fn a_record_opens_whole_on_its_own_chip_and_nowhere_else() {
    let mut image = vec![0; 40 + RECORD_OVERHEAD];
    image[12..52].fill(0x5A);
    assert!(seal_record(&[1; 32], &[2; 12], &mut image));
    assert!(!image.windows(4).any(|w| w == [0x5A; 4]));
    assert_eq!(open_record(&[1; 32], &mut image.clone()).unwrap(), [0x5A; 40]);
    assert!(open_record(&[3; 32], &mut image.clone()).is_none(), "another chip's key");
    for i in 0..image.len() {
        let mut bad = image.clone();
        bad[i] ^= 1;
        assert!(open_record(&[1; 32], &mut bad).is_none(), "{i}");
    }
    assert!(open_record(&[1; 32], &mut image[..RECORD_OVERHEAD - 1]).is_none());
    assert!(!seal_record(&[1; 32], &[2; 12], &mut [0; RECORD_OVERHEAD - 1]));
}

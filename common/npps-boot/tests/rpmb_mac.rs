//! The RPMB frame MAC (`common/npps-boot`, `OI-SW02-01`): RFC 4231's vectors, the C entry the bootloader links, and its
//! refusals (`REQ-SW02-16` (e)). The bootloader's own frame-protocol tests use an independent HMAC built on its C SHA-256
//! (`firmware/bootloader/tests/np_bootloader_rpmb_tests.c`); these check the Rust function the device build links.
use neurone_npps_boot::{hmac_sha256, np_rpmb_hmac_sha256, rpmb_mac, status};

fn hex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

// @verifies REQ-SW02-16#e
#[test]
fn the_mac_reproduces_every_full_length_rfc_4231_hmac_sha256_vector() {
    // RFC 4231 §4.2 to §4.8, the HMAC-SHA-256 outputs; test case 5 is truncated to 128 bits and is left out.
    // Each was also reproduced with `openssl dgst -sha256 -mac HMAC` when this test was written.
    let aa131 = vec![0xaa; 131];
    let cases: [(Vec<u8>, Vec<u8>, &str); 6] = [
        (vec![0x0b; 20], b"Hi There".to_vec(), "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"),
        (b"Jefe".to_vec(), b"what do ya want for nothing?".to_vec(), "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"),
        (vec![0xaa; 20], vec![0xdd; 50], "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe"),
        ((1u8..=25).collect(), vec![0xcd; 50], "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b"),
        (aa131.clone(), b"Test Using Larger Than Block-Size Key - Hash Key First".to_vec(), "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"),
        (aa131, b"This is a test using a larger than block-size key and a larger than block-size data. The key needs to be hashed before being used by the HMAC algorithm.".to_vec(), "9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2"),
    ];
    for (n, (key, msg, want)) in cases.iter().enumerate() {
        assert_eq!(hmac_sha256(key, msg).unwrap().to_vec(), hex(want), "RFC 4231 case {}", [1, 2, 3, 4, 6, 7][n]);
    }
}

// @verifies REQ-SW02-16#e
#[test]
fn the_c_entry_returns_the_same_mac_over_a_frame_span_and_np_ok() {
    let key: [u8; 32] = core::array::from_fn(|i| i as u8 ^ 0x5a);
    let span: Vec<u8> = (0..284u32).map(|i| (i * 7) as u8).collect();
    let mut mac = [0u8; 32];
    let rc = unsafe { np_rpmb_hmac_sha256(key.as_ptr(), span.as_ptr(), span.len(), mac.as_mut_ptr()) };
    assert_eq!(rc, status::OK);
    assert_eq!(mac, hmac_sha256(&key, &span).unwrap());
    assert_eq!(mac, rpmb_mac(&key, &span).unwrap());
}

// @verifies REQ-SW02-16#e
#[test]
fn the_c_entry_refuses_a_null_pointer_or_an_impossible_length_and_writes_nothing() {
    let key = [7u8; 32];
    let msg = [1u8; 4];
    let mut mac = [0xeeu8; 32];
    let refuse = status::ERR_ROLLBACK_STORE;
    unsafe {
        assert_eq!(np_rpmb_hmac_sha256(core::ptr::null(), msg.as_ptr(), 4, mac.as_mut_ptr()), refuse);
        assert_eq!(np_rpmb_hmac_sha256(key.as_ptr(), core::ptr::null(), 4, mac.as_mut_ptr()), refuse);
        assert_eq!(np_rpmb_hmac_sha256(key.as_ptr(), msg.as_ptr(), 4, core::ptr::null_mut()), refuse);
        assert_eq!(np_rpmb_hmac_sha256(key.as_ptr(), msg.as_ptr(), usize::MAX, mac.as_mut_ptr()), refuse);
    }
    assert_eq!(mac, [0xee; 32], "a refused call leaves the caller's buffer as it was");
    // A null message of length zero is the empty message, not an error.
    let rc = unsafe { np_rpmb_hmac_sha256(key.as_ptr(), core::ptr::null(), 0, mac.as_mut_ptr()) };
    assert_eq!(rc, status::OK);
    assert_eq!(mac, hmac_sha256(&key, &[]).unwrap());
}

//! `np_transfer_digest` (`NP-FW-HUB-001` §6.13 (c), `REQ-FWHUB-145`): the transfer secret's digest is SHA-256 of the
//! 32 bytes, as `NP-FW-EMMC-002` §A.7 (2) states it, and the C entry refuses a null pointer without writing.

use neurone_npps_boot::transfer_digest::{np_transfer_digest, transfer_digest};

fn hex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

// @verifies REQ-FWHUB-145#a
#[test]
fn the_digest_is_sha256_of_the_secret() {
    // SHA-256 of 32 zero bytes, and of the bytes 0x00..0x1f: published digests, not ones this crate produced.
    assert_eq!(
        transfer_digest(&[0u8; 32]).to_vec(),
        hex("66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925")
    );
    let mut seq = [0u8; 32];
    for (i, b) in seq.iter_mut().enumerate() {
        *b = i as u8;
    }
    assert_eq!(
        transfer_digest(&seq).to_vec(),
        hex("630dcd2966c4336691125448bbb25b4ff412a49c732db2c8abc1b8581bd710dd")
    );
}

// @verifies REQ-FWHUB-145#a
#[test]
fn the_c_entry_writes_the_digest_and_refuses_a_null_pointer_untouched() {
    let secret = [7u8; 32];
    let mut out = [0xa5u8; 32];
    assert_eq!(unsafe { np_transfer_digest(secret.as_ptr(), out.as_mut_ptr()) }, 0);
    assert_eq!(out, transfer_digest(&secret));
    let mut untouched = [0xa5u8; 32];
    assert_eq!(unsafe { np_transfer_digest(core::ptr::null(), untouched.as_mut_ptr()) }, -2);
    assert_eq!(unsafe { np_transfer_digest(secret.as_ptr(), core::ptr::null_mut()) }, -2);
    assert_eq!(untouched, [0xa5u8; 32]);
}

//! The retained store's seal (`REQ-FWHUB-149`; `NP-FW-NVRAM-001` §3.6): its key derivation against the construction the
//! RPMB key's NIST vectors already check, its AES-256-GCM against a published vector, and what the C entries refuse.

use aes::cipher::{BlockEncrypt, KeyInit};
use neurone_npps_boot::kdf::{kbkdf_ctr_cmac, rpmb_key_derive, Aes128Block, BlockFailed};
use neurone_npps_boot::retained::*;

struct Soft(aes::Aes128);
impl Aes128Block for Soft {
    fn encrypt_block(&self, b: &mut [u8; 16]) -> Result<(), BlockFailed> {
        self.0.encrypt_block(b.into());
        Ok(())
    }
}
struct Broken;
impl Aes128Block for Broken {
    fn encrypt_block(&self, _: &mut [u8; 16]) -> Result<(), BlockFailed> {
        Err(BlockFailed)
    }
}

fn hex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

// @verifies REQ-FWHUB-149#b
#[test]
fn the_key_is_the_documented_kdf_input_and_not_the_rpmb_key() {
    let hidden = Soft(aes::Aes128::new(&[0x42u8; 16].into()));
    let mut key = [0u8; 32];
    retained_key_derive(&hidden, &mut key).unwrap();
    // Written out in full, so a changed label, separator or length field shows here.
    let mut want = [0u8; 32];
    kbkdf_ctr_cmac(&hidden, b"NeurOne.RETAINED.1\x00\x00\x00\x01\x00", &mut want).unwrap();
    assert_eq!(key, want);
    let mut rpmb = [0u8; 32];
    rpmb_key_derive(&hidden, &[7u8; 16], &mut rpmb).unwrap();
    assert_ne!(key, rpmb);
    let mut other = [0u8; 32];
    retained_key_derive(&Soft(aes::Aes128::new(&[0x43u8; 16].into())), &mut other).unwrap();
    assert_ne!(key, other);
}

// @verifies REQ-FWHUB-149#b
#[test]
fn a_failed_block_leaves_no_key() {
    let mut key = [0xa5u8; 32];
    assert!(retained_key_derive(&Broken, &mut key).is_err());
    assert_eq!(key, [0u8; 32]);
}

/// McGrew and Viega, "The Galois/Counter Mode of Operation (GCM)", Appendix B, Test Case 16 (AES-256, 96-bit IV, AAD).
// @verifies REQ-FWHUB-149#b
#[test]
fn the_seal_is_aes_256_gcm() {
    let key: [u8; 32] = hex("feffe9928665731c6d6a8f9467308308feffe9928665731c6d6a8f9467308308").try_into().unwrap();
    let nonce: [u8; 12] = hex("cafebabefacedbaddecaf888").try_into().unwrap();
    let aad = hex("feedfacedeadbeeffeedfacedeadbeefabaddad2");
    let pt = hex("d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39");
    let ct = hex("522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662");
    let tag = hex("76fc6ece0f4e1768cddf8853bb2d551b");
    let mut out = vec![0u8; pt.len() + OVERHEAD];
    seal(&key, &nonce, &aad, &pt, &mut out).unwrap();
    assert_eq!(out, [nonce.to_vec(), ct, tag].concat());
    let mut back = vec![0u8; pt.len()];
    open(&key, &aad, &out, &mut back).unwrap();
    assert_eq!(back, pt);
}

// @verifies REQ-FWHUB-149#b
#[test]
fn any_changed_bit_does_not_open_and_leaves_nothing() {
    let (key, nonce, aad, pt) = ([1u8; 32], [2u8; 12], [3u8; 12], [4u8; 72]);
    let mut sealed = [0u8; 72 + OVERHEAD];
    seal(&key, &nonce, &aad, &pt, &mut sealed).unwrap();
    for i in 0..sealed.len() {
        let mut s = sealed;
        s[i] ^= 1;
        let mut back = [0xa5u8; 72];
        assert!(open(&key, &aad, &s, &mut back).is_none(), "byte {i}");
        assert_eq!(back, [0u8; 72], "byte {i}");
    }
    let mut back = [0u8; 72];
    assert!(open(&[9u8; 32], &aad, &sealed, &mut back).is_none());
    assert!(open(&key, &[9u8; 12], &sealed, &mut back).is_none());
}

// @verifies REQ-FWHUB-149#b
#[test]
fn the_c_entries_agree_and_refuse_what_they_cannot_use() {
    let (key, nonce, aad, pt) = ([1u8; 32], [2u8; 12], [3u8; 12], [4u8; 72]);
    let (mut a, mut b, mut back) = ([0u8; 100], [0xa5u8; 100], [0u8; 72]);
    seal(&key, &nonce, &aad, &pt, &mut a).unwrap();
    unsafe {
        let null = core::ptr::null::<u8>();
        assert_eq!(np_retained_seal(null, nonce.as_ptr(), aad.as_ptr(), 12, pt.as_ptr(), 72, b.as_mut_ptr()), -2);
        assert_eq!(np_retained_seal(key.as_ptr(), nonce.as_ptr(), aad.as_ptr(), 12, pt.as_ptr(), usize::MAX, b.as_mut_ptr()), -2);
        assert_eq!(b, [0xa5u8; 100]);
        assert_eq!(np_retained_seal(key.as_ptr(), nonce.as_ptr(), aad.as_ptr(), 12, pt.as_ptr(), 72, b.as_mut_ptr()), 0);
        assert_eq!(a, b);
        assert_eq!(np_retained_open(key.as_ptr(), aad.as_ptr(), 12, b.as_ptr(), 72, back.as_mut_ptr()), 0);
        assert_eq!(back, pt);
        b[50] ^= 1;
        assert_eq!(np_retained_open(key.as_ptr(), aad.as_ptr(), 12, b.as_ptr(), 72, back.as_mut_ptr()), -23);
        assert_eq!(back, [0u8; 72]);
        assert_eq!(np_retained_open(key.as_ptr(), aad.as_ptr(), 12, null, 72, back.as_mut_ptr()), -2);
        let mut k = [0xa5u8; 32];
        assert_eq!(np_retained_key_derive(None, core::ptr::null_mut(), k.as_mut_ptr()), -1);
        assert_eq!(k, [0u8; 32]);
        assert_eq!(np_retained_key_derive(None, core::ptr::null_mut(), core::ptr::null_mut()), -1);
    }
}

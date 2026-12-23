//! The RPMB key derivation's software construction (`REQ-RPMBK-07`, `OI-PRIV-32` (NP-PRIV-ANALYSIS-004)).
//!
//! A software AES-128 (the RustCrypto `aes` crate) stands in for SAES's hidden-key block operation. Vectors:
//! - CMAC: RFC 4493 §4, the four AES-CMAC examples (the same as NIST SP 800-38B's), read from rfc-editor.org 2026-12-20;
//! - the counter-mode KDF: all 40 of NIST CAVP's KBKDF vectors for CMAC-AES-128, counter before the fixed input, r = 32
//!   (`tests/data/kbkdf_ctr_cmac_aes128_r32.rsp`, with its provenance);
//! - the whole RPMB derivation (Label, separator, masked CID, [L]_2): one vector computed independently with
//!   pyca/cryptography 50.0.1, `KBKDFCMAC(algorithm=AES, mode=CounterMode, length=32, rlen=4, llen=4,
//!   location=BeforeFixed, label=b"NeurOne.RPMB.1", context=<masked CID>, fixed=None)`, on 2026-12-20.

use aes::cipher::{BlockEncrypt, KeyInit};
use aes::Aes128;
use neurone_npps_boot::{np_rpmb_key_derive, status};
use neurone_npps_boot::kdf::{
    cmac_aes128, kbkdf_ctr_cmac, mask_cid, rpmb_fixed_input, rpmb_key_derive, Aes128Block, BlockFailed, KdfError,
    BLOCK_LEN, CID_CRC_BYTE, CID_LEN, CID_PRV_BYTE, RPMB_KEY_LEN,
};
use std::cell::Cell;
use std::ffi::c_void;

fn hex(s: &str) -> Vec<u8> {
    let s: String = s.split_whitespace().collect();
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

/// A software AES-128 under a key the test holds, standing in for SAES; it can be told to fail on its `fail_at`-th
/// call (counting from 1).
struct SoftAes {
    aes: Aes128,
    calls: Cell<usize>,
    fail_at: Option<usize>,
}

impl SoftAes {
    fn new(key: &[u8]) -> Self {
        SoftAes { aes: Aes128::new_from_slice(key).unwrap(), calls: Cell::new(0), fail_at: None }
    }
}

impl Aes128Block for SoftAes {
    fn encrypt_block(&self, block: &mut [u8; BLOCK_LEN]) -> Result<(), BlockFailed> {
        self.calls.set(self.calls.get() + 1);
        if self.fail_at == Some(self.calls.get()) {
            return Err(BlockFailed);
        }
        self.aes.encrypt_block(block.into());
        Ok(())
    }
}

const RFC4493_KEY: &str = "2b7e1516 28aed2a6 abf71588 09cf4f3c";
const RFC4493_M64: &str = "6bc1bee2 2e409f96 e93d7e11 7393172a ae2d8a57 1e03ac9c 9eb76fac 45af8e51 \
                           30c81c46 a35ce411 e5fbc119 1a0a52ef f69f2445 df4f9b17 ad2b417b e66c3710";

// @verifies REQ-RPMBK-07#a
#[test]
fn cmac_over_the_callers_aes_matches_rfc4493() {
    let aes = SoftAes::new(&hex(RFC4493_KEY));
    let m = hex(RFC4493_M64);
    for (len, want) in [
        (0, "bb1d6929 e9593728 7fa37d12 9b756746"),
        (16, "070a16b4 6b4d4144 f79bdd9d d04a287c"),
        (40, "dfa66747 de9ae630 30ca3261 1497c827"),
        (64, "51f0bebf 7e3b9d92 fc497417 79363cfe"),
    ] {
        assert_eq!(cmac_aes128(&aes, &[&m[..len]]).unwrap().to_vec(), hex(want), "RFC 4493 example, len = {len}");
        // The PRF input arrives in two parts (counter, fixed input): a split must not change the tag.
        let cut = len / 3;
        assert_eq!(cmac_aes128(&aes, &[&m[..cut], &m[cut..len]]).unwrap().to_vec(), hex(want), "split at {cut}");
    }
}

// @verifies REQ-RPMBK-07#a
#[test]
fn counter_mode_matches_every_nist_cavp_vector() {
    let rsp = include_str!("data/kbkdf_ctr_cmac_aes128_r32.rsp");
    let (mut l, mut ki, mut fixed) = (0usize, Vec::new(), Vec::new());
    let mut seen = 0;
    for line in rsp.lines() {
        let Some((k, v)) = line.split_once(" = ") else { continue };
        match k {
            "L" => l = v.parse().unwrap(),
            "KI" => ki = hex(v),
            "FixedInputData" => fixed = hex(v),
            "KO" => {
                assert_eq!(l % 8, 0);
                let mut out = vec![0u8; l / 8];
                kbkdf_ctr_cmac(&SoftAes::new(&ki), &fixed, &mut out).unwrap();
                assert_eq!(out, hex(v), "CAVP vector {seen} (L = {l})");
                seen += 1;
            }
            _ => {}
        }
    }
    assert_eq!(seen, 40, "every vector in the section ran");
}

const KIN: &str = "000102030405060708090a0b0c0d0e0f";
const CID: &str = "150100524a3253324701234567893d01";
const PYCA_KEY: &str = "ade7d5d980d9da7cd7349e9dd031d182536aa96b03f349ddce423cb7cd72d518";

fn cid() -> [u8; CID_LEN] {
    hex(CID).try_into().unwrap()
}

// @verifies REQ-RPMBK-07#a
#[test]
fn the_rpmb_key_matches_an_independent_implementation() {
    let f = rpmb_fixed_input(&cid());
    let mut want_fixed = b"NeurOne.RPMB.1".to_vec();
    want_fixed.push(0x00);
    want_fixed.extend_from_slice(&mask_cid(&cid()));
    want_fixed.extend_from_slice(&256u32.to_be_bytes());
    assert_eq!(f.to_vec(), want_fixed, "Label ‖ 0x00 ‖ masked CID ‖ [256]_32");
    let mut key = [0u8; RPMB_KEY_LEN];
    rpmb_key_derive(&SoftAes::new(&hex(KIN)), &cid(), &mut key).unwrap();
    assert_eq!(key.to_vec(), hex(PYCA_KEY));
}

// @verifies REQ-RPMBK-07#b
#[test]
fn only_the_prv_and_crc_bytes_are_masked() {
    let aes = SoftAes::new(&hex(KIN));
    let derive = |c: &[u8; CID_LEN]| {
        let mut k = [0u8; RPMB_KEY_LEN];
        rpmb_key_derive(&aes, c, &mut k).unwrap();
        k
    };
    let base = derive(&cid());
    let m = mask_cid(&cid());
    for i in 0..CID_LEN {
        let mut c = cid();
        c[i] ^= 0x5a;
        let masked = i == 9 || i == 15;
        assert_eq!(m[i] == 0, masked || cid()[i] == 0, "byte {i} of the masked CID");
        assert_eq!(derive(&c) == base, masked, "changing CID byte {i} {} the key", if masked { "keeps" } else { "changes" });
    }
}

// @verifies REQ-RPMBK-07#c
#[test]
fn a_blank_cid_is_refused_and_leaves_no_key() {
    let aes = SoftAes::new(&hex(KIN));
    for fill in [0x00u8, 0xFF] {
        let mut key = [0xA5u8; RPMB_KEY_LEN];
        assert_eq!(rpmb_key_derive(&aes, &[fill; CID_LEN], &mut key), Err(KdfError::BlankCid));
        assert_eq!(key, [0u8; RPMB_KEY_LEN], "CID of {fill:#04x}: the buffer is wiped");
    }
    // Blank but for the bytes the key does not depend on: what a failed read leaves when the fixed last bit is set.
    for (fill, prv, crc) in [(0x00u8, 0x00, 0x01), (0x00, 0x5A, 0xFF), (0xFF, 0xFF, 0x01), (0xFF, 0x00, 0x00)] {
        let mut cid = [fill; CID_LEN];
        cid[CID_PRV_BYTE] = prv;
        cid[CID_CRC_BYTE] = crc;
        let mut key = [0xA5u8; RPMB_KEY_LEN];
        assert_eq!(rpmb_key_derive(&aes, &cid, &mut key), Err(KdfError::BlankCid));
        assert_eq!(key, [0u8; RPMB_KEY_LEN]);
    }
    assert_eq!(aes.calls.get(), 0, "the hidden key is never used for a blank CID");
    // One bit of identity in any other byte is enough not to be blank.
    for i in (0..CID_LEN).filter(|&i| i != CID_PRV_BYTE && i != CID_CRC_BYTE) {
        let mut cid = [0u8; CID_LEN];
        cid[i] = 0x01;
        assert!(rpmb_key_derive(&aes, &cid, &mut [0u8; RPMB_KEY_LEN]).is_ok());
    }
}

// @verifies REQ-RPMBK-07#d
#[test]
fn a_failing_block_operation_gives_no_key() {
    // A 32-byte key needs two CMACs of a 39-byte input: one subkey block and three message blocks each.
    let total = {
        let a = SoftAes::new(&hex(KIN));
        let mut k = [0u8; RPMB_KEY_LEN];
        rpmb_key_derive(&a, &cid(), &mut k).unwrap();
        a.calls.get()
    };
    assert!(total >= 4);
    for at in 1..=total {
        let aes = SoftAes { fail_at: Some(at), ..SoftAes::new(&hex(KIN)) };
        let mut key = [0xA5u8; RPMB_KEY_LEN];
        assert_eq!(rpmb_key_derive(&aes, &cid(), &mut key), Err(KdfError::BlockFailed), "failure at call {at}");
        assert_eq!(key, [0u8; RPMB_KEY_LEN], "failure at call {at}: the buffer is wiped");
    }
}

// The C entry: the callback is the C side's SAES call.
unsafe extern "C" fn soft_aes_cb(ctx: *mut c_void, input: *const u8, output: *mut u8) -> i32 {
    let aes = unsafe { &*(ctx as *const SoftAes) };
    let mut b = [0u8; BLOCK_LEN];
    unsafe { std::ptr::copy_nonoverlapping(input, b.as_mut_ptr(), BLOCK_LEN) };
    if aes.encrypt_block(&mut b).is_err() {
        return -1;
    }
    unsafe { std::ptr::copy_nonoverlapping(b.as_ptr(), output, BLOCK_LEN) };
    0
}

// @verifies REQ-RPMBK-07#a,d
#[test]
fn the_c_entry_derives_the_same_key_and_wipes_on_every_error() {
    let aes = SoftAes::new(&hex(KIN));
    let ctx = &aes as *const SoftAes as *mut c_void;
    let c = cid();
    let mut key = [0u8; RPMB_KEY_LEN];
    assert_eq!(unsafe { np_rpmb_key_derive(Some(soft_aes_cb), ctx, c.as_ptr(), key.as_mut_ptr()) }, status::OK);
    assert_eq!(key.to_vec(), hex(PYCA_KEY));

    let mut key = [0xA5u8; RPMB_KEY_LEN];
    assert_eq!(unsafe { np_rpmb_key_derive(None, ctx, c.as_ptr(), key.as_mut_ptr()) }, status::ERR_ROLLBACK_STORE, "no block operation");
    assert_eq!(key, [0u8; RPMB_KEY_LEN]);
    let mut key = [0xA5u8; RPMB_KEY_LEN];
    assert_eq!(unsafe { np_rpmb_key_derive(Some(soft_aes_cb), ctx, std::ptr::null(), key.as_mut_ptr()) }, status::ERR_ROLLBACK_STORE, "no CID");
    assert_eq!(key, [0u8; RPMB_KEY_LEN]);
    let failing = SoftAes { fail_at: Some(2), ..SoftAes::new(&hex(KIN)) };
    let mut key = [0xA5u8; RPMB_KEY_LEN];
    let fctx = &failing as *const SoftAes as *mut c_void;
    assert_eq!(unsafe { np_rpmb_key_derive(Some(soft_aes_cb), fctx, c.as_ptr(), key.as_mut_ptr()) }, status::ERR_ROLLBACK_STORE, "the callback failed");
    assert_eq!(key, [0u8; RPMB_KEY_LEN]);
    assert_eq!(unsafe { np_rpmb_key_derive(Some(soft_aes_cb), ctx, c.as_ptr(), std::ptr::null_mut()) }, status::ERR_ROLLBACK_STORE, "no key buffer");
}

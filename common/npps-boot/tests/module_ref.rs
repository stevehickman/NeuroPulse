//! The fleet's module reference (`common/npps-boot/src/module_ref.rs`, `NP-MOD-ID-001` §4.1, `REQ-FWHUB-141`): the
//! derivation against values computed independently (Python's `hmac` over `hashlib.sha256`, when this test was
//! written), the per-helmet property, and the C entry's refusals.
use neurone_npps_boot::module_ref::{hub_status, module_ref, np_module_ref_derive, MODULE_REF_LEN};

fn hex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

const KEY_A: [u8; 32] = {
    let mut k = [0u8; 32];
    let mut i = 0;
    while i < 32 {
        k[i] = i as u8;
        i += 1;
    }
    k
};
const KEY_B: [u8; 32] = [0xff; 32];
const UID: [u8; 8] = [0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef];

// @verifies REQ-FWHUB-141#a
#[test]
fn the_reference_is_the_first_16_bytes_of_hmac_sha256_of_the_uid_under_the_key() {
    let cases: [(&[u8; 32], [u8; 8], &str); 3] = [
        (&KEY_A, UID, "5bb1ef93888227e2e83691de2504db34"),
        (&KEY_B, UID, "c62af3ba50c1385c5f96d570268f2f98"),
        (&KEY_A, [0u8; 8], "9f0cd9b94097fe4929918d2b8942b344"),
    ];
    for (key, uid, want) in cases {
        assert_eq!(module_ref(key, &uid).unwrap().to_vec(), hex(want));
    }
    // The truncation is the first 16 bytes of the full MAC, the one the RPMB code computes.
    let full = neurone_npps_boot::hmac_sha256(&KEY_A, &UID).unwrap();
    assert_eq!(module_ref(&KEY_A, &UID).unwrap(), full[..MODULE_REF_LEN]);
}

// @verifies REQ-FWHUB-141#a
#[test]
fn one_module_has_one_reference_on_a_helmet_and_unrelated_ones_on_two() {
    assert_eq!(module_ref(&KEY_A, &UID), module_ref(&KEY_A, &UID), "stable on one helmet");
    assert_ne!(module_ref(&KEY_A, &UID), module_ref(&KEY_B, &UID), "a second helmet's key gives another reference");
    let mut other = UID;
    other[7] ^= 1;
    assert_ne!(module_ref(&KEY_A, &UID), module_ref(&KEY_A, &other), "another module, another reference");
    // The reference never carries the UID's bytes in place.
    let r = module_ref(&KEY_A, &UID).unwrap();
    assert!(r.windows(8).all(|w| w != UID));
}

// @verifies REQ-FWHUB-141#a
#[test]
fn the_c_entry_writes_the_reference_and_refuses_a_null_pointer_untouched() {
    let mut out = [0xa5u8; 16];
    let rc = unsafe { np_module_ref_derive(KEY_A.as_ptr(), UID.as_ptr(), out.as_mut_ptr()) };
    assert_eq!(rc, hub_status::OK);
    assert_eq!(out.to_vec(), hex("5bb1ef93888227e2e83691de2504db34"));

    for (k, u, o) in [
        (core::ptr::null(), UID.as_ptr(), true),
        (KEY_A.as_ptr(), core::ptr::null(), true),
        (KEY_A.as_ptr(), UID.as_ptr(), false),
    ] {
        let mut out = [0xa5u8; 16];
        let p = if o { out.as_mut_ptr() } else { core::ptr::null_mut() };
        let rc = unsafe { np_module_ref_derive(k, u, p) };
        assert_eq!(rc, hub_status::ERR_INVALID_ARG);
        assert_eq!(out, [0xa5u8; 16], "nothing written on a refusal");
    }
}

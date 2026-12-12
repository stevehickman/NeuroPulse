//! The RPMB frame MAC, written once for the hub bootloader and the factory model (`OI-SW02-01`, `REQ-SW02-16` (e),
//! `CLAUDE.md` §22).
//!
//! WHAT THIS IS. HMAC-SHA256 (RFC 2104 over FIPS 180-4 SHA-256) under the 32-byte RPMB authentication key, the MAC
//! every eMMC RPMB frame carries over its bytes 228 to 511 (JESD84-B51 §6.6.22, cited from secondary sources,
//! `OI-SW02-02`). The bootloader on the i.MX RT1062 reaches it through the C symbol `np_rpmb_hmac_sha256`
//! (`firmware/bootloader/include/np_rpmb_mac.h`, feature `c-abi`); `neurone-npps-core`'s model of the factory
//! key-programming step reaches it as [`rpmb_mac`]. So the MAC the factory proves a part with and the MAC the
//! bootloader checks the floor with are the same code.
//!
//! WHY IN RUST. Message authentication is cryptographic, and cryptographic code is written in Rust, once, in the
//! shared core (`CLAUDE.md` §22); the main processor's firmware may include `no_std` Rust (the principal,
//! 2026-11-11). The principal chose this option for the bootloader's MAC on 2026-12-10 (`OI-SW02-01`, brief
//! `docs/human-input/oi-sw02-01-rpmb-mac-in-the-bootloader.md`, option B). The rest of the core needs `std` and
//! `alloc`, so this primitive is split out into a crate of its own rather than built from the core with features.
//!
//! `no_std` ON THE DEVICE ONLY. On a bare-metal target (`target_os = "none"`) the crate is `no_std` and supplies the
//! panic handler a static library needs. On a host it links `std`, because a host build of the `staticlib` crate
//! type needs a panic handler too and `std` provides it; the code uses nothing outside `core` either way, and the
//! bootloader's cross build is what proves it builds without `std`.
//!
//! NO PANIC ON ANY INPUT. [`hmac_sha256`] has no panicking path: HMAC accepts a key of any length, so the key
//! setup's error arm is unreachable and is mapped to an error, not unwrapped. The C entry checks every pointer and
//! length before it builds a slice. The panic handler is therefore a guard, not a path: it spins, so a panic that
//! did happen would leave the bootloader stopped with no image installed (fail closed), never return a MAC. On the
//! device a panic aborts and cannot be caught, which is also why GHSA-qwgh-2vcv-g2f7 in `block-buffer` 0.10.4 (a
//! buffer reused after a caught panic, NP-SOUP-RUST-001 §6.1a) cannot arise here.
#![cfg_attr(target_os = "none", no_std)]

use hmac::{Hmac, Mac};
use sha2::Sha256;

/// Bytes in the RPMB authentication key, and in the MAC.
pub const KEY_LEN: usize = 32;

/// HMAC-SHA256 of `msg` under `key`, a key of any length (RFC 2104). `None` only if the MAC cannot be keyed, which
/// HMAC never refuses; it is an `Option` so that no caller ever unwraps.
pub fn hmac_sha256(key: &[u8], msg: &[u8]) -> Option<[u8; 32]> {
    let mut m = <Hmac<Sha256> as Mac>::new_from_slice(key).ok()?;
    m.update(msg);
    Some(m.finalize().into_bytes().into())
}

/// The RPMB MAC: HMAC-SHA256 under the 32-byte RPMB key over `span`, the frame's bytes from its data field to its
/// end (228..512 of the 512-byte frame).
pub fn rpmb_mac(key: &[u8; KEY_LEN], span: &[u8]) -> Option<[u8; KEY_LEN]> {
    hmac_sha256(key, span)
}

/// `np_status_t` values this entry returns (`firmware/bootloader/include/np_types.h`). `np_rpmb_mac.h` asserts the
/// same two values at compile time, so a renumbering on the C side fails the bootloader build instead of turning an
/// error into another code. Returned as a 32-bit integer: the AAPCS has the callee extend a narrow return value to
/// the full register, so this is correct whether the C compiler makes `np_status_t` one byte (arm-none-eabi's short
/// enums) or four.
#[cfg(any(feature = "c-abi", test))]
mod status {
    /// `NP_OK`.
    pub const OK: i32 = 0;
    /// `NP_ERR_ROLLBACK_STORE`: the RPMB module then refuses the frame and the floor is unreadable.
    pub const ERR_ROLLBACK_STORE: i32 = -18;
}

/// The bootloader's seam, `np_rpmb_hmac_sha256()` (`firmware/bootloader/include/np_rpmb_mac.h`): `NP_OK` only with
/// the 32-byte HMAC-SHA256 of `len` bytes at `msg` under the 32 bytes at `key` written to `mac`; any other return is
/// an error, and `mac` is then left untouched.
///
/// # Safety
/// `key` must point to 32 readable bytes, `msg` to `len` readable bytes and `mac` to 32 writable bytes. A null
/// pointer, or a `len` too large to be one object, is refused with an error instead of being used.
#[cfg(any(feature = "c-abi", test))]
#[no_mangle]
pub unsafe extern "C" fn np_rpmb_hmac_sha256(key: *const u8, msg: *const u8, len: usize, mac: *mut u8) -> i32 {
    if key.is_null() || mac.is_null() || (msg.is_null() && len != 0) || len > isize::MAX as usize {
        return status::ERR_ROLLBACK_STORE;
    }
    // SAFETY: non-null and sized as the contract above states; a zero-length message is never read.
    let key = unsafe { &*(key as *const [u8; KEY_LEN]) };
    let msg: &[u8] = if len == 0 { &[] } else { unsafe { core::slice::from_raw_parts(msg, len) } };
    match rpmb_mac(key, msg) {
        Some(out) => {
            // SAFETY: `mac` is non-null and points to 32 writable bytes (the contract above).
            unsafe { core::ptr::copy_nonoverlapping(out.as_ptr(), mac, KEY_LEN) };
            status::OK
        }
        None => status::ERR_ROLLBACK_STORE,
    }
}

#[cfg(target_os = "none")]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    // A guard, not a path (module header): stop here, with no MAC returned and so no image installed.
    loop {
        core::hint::spin_loop();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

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
}

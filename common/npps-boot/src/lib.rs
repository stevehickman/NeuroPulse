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
//!
//! THE RPMB KEY DERIVATION ([`kdf`], `REQ-RPMBK-07`, `OI-PRIV-32` (NP-PRIV-ANALYSIS-004)). The software construction of
//! the key source the principal chose on 2026-12-20 (`docs/human-input/oi-priv-32-rpmb-key-source.md` §8, Q1 A; Q3
//! puts it in `no_std` Rust beside the MAC): NIST SP 800-108r1 §4.1 counter mode with CMAC-AES-128 as the PRF, keyed by
//! the STM32N657's derived hardware unique key (DHUK) inside its secure AES engine (SAES). The AES block operation is the
//! caller's (a C callback), so the SAES access stays in C. The C symbol is `np_rpmb_key_derive`
//! (`firmware/bootloader/include/np_rpmb_kdf.h`), called by `np_rpmb_key_n6.c`, which is in no
//! image until the bootloader's port; the device's `np_rpmb_key_get()` is still the failing stub.
//!
//! THE MODULE REFERENCE ([`module_ref`], `REQ-FWHUB-141`, `OI-PRIV-123` (7)): `NP-MOD-ID-001` §4.1's
//! `HMAC-SHA256(key, module_uid)` truncated to 16 bytes, under a key one helmet holds (`OI-PRIV-82` Q5 A). C symbol
//! `np_module_ref_derive`.
//!
//! THE RETAINED STORE'S SEAL (`retained`, `REQ-FWHUB-149`, `OI-PRIV-127`): the key only one helmet can make, and the
//! AES-256-GCM seal of the records a factory reset leaves alone. C symbols `np_retained_key_derive`, `np_retained_seal`
//! and `np_retained_open`, with the feature `retained`; the hub application's build has it, the bootloader's does not.
#![cfg_attr(target_os = "none", no_std)]
#![forbid(unsafe_op_in_unsafe_fn)]

pub mod kdf;
pub mod module_ref;
#[cfg(feature = "retained")]
pub mod retained;
pub mod transfer_digest;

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
pub mod status {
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
///
/// The symbol is unmangled, and so exported under the C name, only with the `c-abi` feature (the bootloader's build);
/// without it this is an ordinary Rust function the tests call (`tests/rpmb_mac.rs`).
#[cfg_attr(feature = "c-abi", no_mangle)]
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

/// SHA-256 (FIPS 180-4) of `len` bytes at `msg` into the 32 bytes at `digest`: `status::OK`, or
/// `status::ERR_ROLLBACK_STORE` for a null pointer or an impossible length. Only the bootloader's host test calls it, to
/// pin its own C `np_sha256()` (image hashes) to this one while both exist (`REQ-SW02-23`, `OI-SW02-04`);
/// `--gc-sections` drops it from the device image.
///
/// # Safety
/// `msg` must point to `len` readable bytes (or `len` is 0) and `digest` to 32 writable bytes.
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_npps_sha256(msg: *const u8, len: usize, digest: *mut u8) -> i32 {
    use sha2::Digest;
    if digest.is_null() || (msg.is_null() && len != 0) || len > isize::MAX as usize {
        return status::ERR_ROLLBACK_STORE;
    }
    // SAFETY: checked above; the caller's contract.
    let msg: &[u8] = if len == 0 { &[] } else { unsafe { core::slice::from_raw_parts(msg, len) } };
    let out: [u8; 32] = Sha256::digest(msg).into();
    unsafe { core::ptr::copy_nonoverlapping(out.as_ptr(), digest, 32) };
    status::OK
}

/// The AES-128 block operation a C caller supplies to [`np_rpmb_key_derive`]: encrypt the 16 bytes at `input` into the
/// 16 bytes at `output` (distinct buffers) under the caller's hidden key; 0 on success, anything else on failure.
pub type Aes128BlockFn = unsafe extern "C" fn(ctx: *mut core::ffi::c_void, input: *const u8, output: *mut u8) -> i32;

struct CAes {
    f: Aes128BlockFn,
    ctx: *mut core::ffi::c_void,
}

impl kdf::Aes128Block for CAes {
    fn encrypt_block(&self, block: &mut [u8; kdf::BLOCK_LEN]) -> Result<(), kdf::BlockFailed> {
        let input = *block;
        // SAFETY: the callback's contract: 16 readable bytes in, 16 writable bytes out, distinct buffers.
        let rc = unsafe { (self.f)(self.ctx, input.as_ptr(), block.as_mut_ptr()) };
        if rc == 0 {
            Ok(())
        } else {
            Err(kdf::BlockFailed)
        }
    }
}

/// The 32-byte RPMB key from the 16-byte CID at `cid` (most significant byte first), with `aes128(ctx, …)` as the
/// AES-128 block operation under the hidden key (`REQ-RPMBK-07`, [`kdf::rpmb_key_derive`]): `status::OK`, or
/// `status::ERR_ROLLBACK_STORE`, and then the 32 bytes at `key` (when non-null) are wiped, so no key material is left
/// (`REQ-RPMBK-01` (a)). A null callback or CID, and a CID of all zero or all one bits, are errors.
///
/// # Safety
/// `cid` must point to 16 readable bytes and `key` to 32 writable bytes; `aes128` must honour [`Aes128BlockFn`].
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_rpmb_key_derive(
    aes128: Option<Aes128BlockFn>,
    ctx: *mut core::ffi::c_void,
    cid: *const u8,
    key: *mut u8,
) -> i32 {
    if key.is_null() {
        return status::ERR_ROLLBACK_STORE;
    }
    // SAFETY: non-null, 32 writable bytes (the contract).
    let key = unsafe { &mut *(key as *mut [u8; KEY_LEN]) };
    let (Some(f), false) = (aes128, cid.is_null()) else {
        key.fill(0);
        return status::ERR_ROLLBACK_STORE;
    };
    // SAFETY: non-null, 16 readable bytes (the contract).
    let cid = unsafe { &*(cid as *const [u8; kdf::CID_LEN]) };
    match kdf::rpmb_key_derive(&CAes { f, ctx }, cid, key) {
        Ok(()) => status::OK,
        Err(_) => status::ERR_ROLLBACK_STORE,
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

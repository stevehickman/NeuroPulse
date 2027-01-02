//! The digest of the helmet's transfer secret (`NP-FW-EMMC-002` §A.7 (2); `NP-FW-HUB-001` §6.13 (c), `REQ-FWHUB-145`).
//!
//! WHAT THIS IS. `SHA-256(e)` of the 32-byte transfer secret `e`, the value the warranty registry stores as
//! `transfer_digest` and the value by which the hub's prepare, commit and discard commands name a secret, so that the
//! app never needs the pending secret itself, only its digest. The construction is §A.7 (2)'s as written; whether it
//! keeps a plain hash or takes a domain string is the cryptography reviewer's (`OI-EMMC2-02`, `OI-PRIV-118` (2)), and
//! this function is the one place on the hub that would change.
//!
//! WHY HERE. A digest is cryptographic, so it is written once, in Rust (`CLAUDE.md` §22), in this `no_std` crate the hub
//! links, beside the module reference. The C symbol is `np_transfer_digest`, exported with the `c-abi` feature.
//!
//! NO PANIC ON ANY INPUT: the arrays are fixed-size, and the C entry checks every pointer.

use sha2::{Digest, Sha256};

/// Bytes in the transfer secret.
pub const TRANSFER_SECRET_LEN: usize = 32;
/// Bytes in its digest.
pub const TRANSFER_DIGEST_LEN: usize = 32;

/// `SHA-256(secret)`.
pub fn transfer_digest(secret: &[u8; TRANSFER_SECRET_LEN]) -> [u8; TRANSFER_DIGEST_LEN] {
    Sha256::digest(secret).into()
}

/// The hub's seam, `np_transfer_digest()` (`firmware/hub_control/include/np_transfer_secret.h`): `NP_HUB_OK` (0) with
/// the digest of the 32 bytes at `secret` written to `out`; otherwise `NP_HUB_ERR_INVALID_ARG` (-2), and `out` is left
/// untouched.
///
/// # Safety
/// `secret` must point to 32 readable bytes and `out` to 32 writable bytes. A null pointer is refused with an error
/// instead of being used.
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_transfer_digest(secret: *const u8, out: *mut u8) -> i32 {
    if secret.is_null() || out.is_null() {
        return crate::module_ref::hub_status::ERR_INVALID_ARG;
    }
    // SAFETY: non-null and sized as the contract above states.
    let secret = unsafe { &*(secret as *const [u8; TRANSFER_SECRET_LEN]) };
    let d = transfer_digest(secret);
    // SAFETY: `out` is non-null and points to 32 writable bytes (the contract above).
    unsafe { core::ptr::copy_nonoverlapping(d.as_ptr(), out, TRANSFER_DIGEST_LEN) };
    crate::module_ref::hub_status::OK
}

//! The fleet's module reference (`NP-MOD-ID-001` §4.1, MODID-1; `OI-PRIV-82` Q5 A; `NP-FW-HUB-001` `REQ-FWHUB-141`).
//!
//! WHAT THIS IS. `module_ref = HMAC-SHA256(key, module_uid)` truncated to its first 16 bytes, exactly as
//! `NP-MOD-ID-001` §4.1 states it, so the fleet never sees a module's raw 8-byte UID (`ci/shdr/shdr_fleet_schema.sql`,
//! MODREF-01). The key is 32 bytes and one helmet holds it (Q5 A: per helmet, not per owner's group), so a module's
//! reference is stable on one helmet and incomparable across helmets. The hub keeps the key in Config
//! (`np_module_ref_key.c`), which a factory reset zeroes, so references made after a reset are unrelated to those made
//! before (`NP-MOD-ID-001` §4.3).
//!
//! WHY HERE. A keyed hash is cryptographic, so it is written once, in Rust (`CLAUDE.md` §22). The hub's main processor
//! may link `no_std` Rust (the principal, 2026-11-11); `neurone-npps-core` needs `std`, so the primitive sits in this
//! crate beside the RPMB MAC, which is its HMAC-SHA256. The C symbol is `np_module_ref_derive`, exported with the
//! `c-abi` feature. NOT LINKED INTO THE HUB YET: the hub writes no module table (`NP-FW-HUB-001` §6.12), and its build
//! links no Rust, so nothing calls it (`OI-PRIV-123` (7)).
//!
//! NO PANIC ON ANY INPUT: the arrays are fixed-size, HMAC accepts any key length, and the C entry checks every pointer.

use crate::hmac_sha256;

/// Bytes in the per-helmet key.
pub const MODULE_REF_KEY_LEN: usize = 32;
/// Bytes in a module's UID (`NP_HEXMAP_UID_LEN`).
pub const MODULE_UID_LEN: usize = 8;
/// Bytes in a module reference (the schema's `module_ref BYTEA`, `octet_length = 16`).
pub const MODULE_REF_LEN: usize = 16;

/// The module reference of `uid` under the helmet's `key`. `None` only if the MAC cannot be keyed, which HMAC never
/// refuses; it is an `Option` so that no caller unwraps.
pub fn module_ref(key: &[u8; MODULE_REF_KEY_LEN], uid: &[u8; MODULE_UID_LEN]) -> Option<[u8; MODULE_REF_LEN]> {
    let mac = hmac_sha256(key, uid)?;
    let mut out = [0u8; MODULE_REF_LEN];
    out.copy_from_slice(&mac[..MODULE_REF_LEN]);
    Some(out)
}

/// `np_hub_status_t` values this entry returns (`firmware/hub_control/include/np_hub_types.h`); `np_module_ref.c`
/// asserts them.
pub mod hub_status {
    /// `NP_HUB_OK`.
    pub const OK: i32 = 0;
    /// `NP_HUB_ERR_INVALID_ARG`.
    pub const ERR_INVALID_ARG: i32 = -2;
}

/// The hub's seam, `np_module_ref_derive()` (`firmware/hub_control/include/np_module_ref.h`): `NP_HUB_OK` with the
/// 16-byte reference of the 8 bytes at `uid` under the 32 bytes at `key` written to `out`; otherwise
/// `NP_HUB_ERR_INVALID_ARG`, and `out` is left untouched.
///
/// # Safety
/// `key` must point to 32 readable bytes, `uid` to 8 readable bytes and `out` to 16 writable bytes. A null pointer is
/// refused with an error instead of being used.
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_module_ref_derive(key: *const u8, uid: *const u8, out: *mut u8) -> i32 {
    if key.is_null() || uid.is_null() || out.is_null() {
        return hub_status::ERR_INVALID_ARG;
    }
    // SAFETY: non-null and sized as the contract above states.
    let key = unsafe { &*(key as *const [u8; MODULE_REF_KEY_LEN]) };
    let uid = unsafe { &*(uid as *const [u8; MODULE_UID_LEN]) };
    match module_ref(key, uid) {
        Some(r) => {
            // SAFETY: `out` is non-null and points to 16 writable bytes (the contract above).
            unsafe { core::ptr::copy_nonoverlapping(r.as_ptr(), out, MODULE_REF_LEN) };
            hub_status::OK
        }
        None => hub_status::ERR_INVALID_ARG,
    }
}

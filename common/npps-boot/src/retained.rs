//! The seal of the hub's retained store, the records a factory reset leaves alone (`NP-FW-NVRAM-001` §3.6,
//! `REQ-FWHUB-149`; the user's ruling of 2026-12-31 on `OI-PRIV-127` Q2, K1: a key only this helmet can make).
//!
//! THE KEY. `K = KDF(DHUK; "NeurOne.RETAINED.1")`, 32 bytes: the NIST SP 800-108r1 §4.1 construction of [`crate::kdf`]
//! with an empty Context. The hidden key is the STM32N657's derived hardware unique key at the application's own hide
//! protection level, one above the bootloader's, so it is not the key the RPMB key comes from, and neither level can
//! make the other's (`firmware/bootloader/include/np_rpmb_key_n6.h`). The label differs from the RPMB key's as well. The
//! eMMC's CID is not in the Context: a record on another chip is absent, not unreadable, so binding it would buy nothing.
//! NeurOne holds no input to it and cannot make it again.
//!
//! THE SEAL. AES-256-GCM (NIST SP 800-38D) with a 96-bit nonce the caller draws from the TRNG for every seal, laid out
//! `nonce ‖ ciphertext ‖ tag`. The record's header is the associated data, so a copy moved to another record or given
//! another generation does not open. One key seals a few records a few times each in a helmet's life, far from the 2³²
//! random-nonce seals SP 800-38D §8.3 allows one key.
//!
//! The label, the empty Context and the layout are the cryptography reviewer's to confirm (`OI-EMMC2-02`).
//!
//! NO PANIC ON ANY INPUT: every length is checked before a slice is split, and the C entries check every pointer. Unlike the
//! bootloader's symbols, this leaves the panic handler in the application's image: the `aes` and `ctr` crates index
//! fixed-size arrays with checks the size-optimised build keeps, though no input reaches them. The handler spins. In the
//! bring-up, where the store is used today, that means no task and no heartbeat ever starts, so the safety MCU enables
//! nothing. In a task it would hang that task alone and leave the heartbeat running (`OI-FWHUB-83`), which has to be
//! settled before the transfer secret's commands use the store from one (`OI-FWHUB-65`).

use crate::kdf::{kbkdf_ctr_cmac, Aes128Block, KdfError};
use crate::module_ref::hub_status;
use crate::Aes128BlockFn;
use aes_gcm::{AeadInPlace, Aes256Gcm, KeyInit};
use zeroize::Zeroize;

pub const RETAINED_KEY_LEN: usize = 32;
pub const NONCE_LEN: usize = 12;
pub const TAG_LEN: usize = 16;
/// What the seal adds to a record. `NP_RETAINED_SEAL_OVERHEAD` (`np_retained_store.h`) is the same number.
pub const OVERHEAD: usize = NONCE_LEN + TAG_LEN;
/// The SP 800-108r1 Label. Like the RPMB key's, it only has to differ from every other label of the same hidden key.
pub const RETAINED_KDF_LABEL: &[u8; 18] = b"NeurOne.RETAINED.1";

/// The hub's `NP_HUB_ERR_STORE_INTEGRITY`: a sealed record that does not authenticate.
pub const ERR_STORE_INTEGRITY: i32 = -23;
/// The hub's `NP_HUB_ERR_GENERIC`: no key, or a seal that could not be made.
pub const ERR_GENERIC: i32 = -1;

/// The retained store's key (module header). On any error `key` is wiped.
pub fn retained_key_derive<B: Aes128Block>(aes: &B, key: &mut [u8; RETAINED_KEY_LEN]) -> Result<(), KdfError> {
    // Label ‖ 0x00 ‖ Context (none) ‖ [L]_2
    let mut fixed = [0u8; RETAINED_KDF_LABEL.len() + 1 + 4];
    let (label, rest) = fixed.split_at_mut(RETAINED_KDF_LABEL.len());
    label.copy_from_slice(RETAINED_KDF_LABEL);
    rest[1..].copy_from_slice(&((RETAINED_KEY_LEN as u32) * 8).to_be_bytes());
    kbkdf_ctr_cmac(aes, &fixed, key)
}

/// Seal `pt` into `out`, which is `pt.len() + OVERHEAD` bytes. `None`, with `out` wiped, if the lengths do not fit.
pub fn seal(key: &[u8; RETAINED_KEY_LEN], nonce: &[u8; NONCE_LEN], aad: &[u8], pt: &[u8], out: &mut [u8]) -> Option<()> {
    let r = seal_into(key, nonce, aad, pt, out);
    if r.is_none() {
        out.zeroize();
    }
    r
}

fn seal_into(key: &[u8; RETAINED_KEY_LEN], nonce: &[u8; NONCE_LEN], aad: &[u8], pt: &[u8], out: &mut [u8]) -> Option<()> {
    let (n, rest) = out.split_first_chunk_mut::<NONCE_LEN>()?;
    let (body, tag) = rest.split_last_chunk_mut::<TAG_LEN>()?;
    if body.len() != pt.len() {
        return None;
    }
    *n = *nonce;
    for (o, i) in body.iter_mut().zip(pt) {
        *o = *i;
    }
    *tag = Aes256Gcm::new(key.into()).encrypt_in_place_detached(nonce.into(), aad, body).ok()?.into();
    Some(())
}

/// Open `sealed` into `pt`, which is `sealed.len() - OVERHEAD` bytes. `None`, with `pt` wiped, unless it authenticates.
pub fn open(key: &[u8; RETAINED_KEY_LEN], aad: &[u8], sealed: &[u8], pt: &mut [u8]) -> Option<()> {
    let r = open_into(key, aad, sealed, pt);
    if r.is_none() {
        pt.zeroize();
    }
    r
}

fn open_into(key: &[u8; RETAINED_KEY_LEN], aad: &[u8], sealed: &[u8], pt: &mut [u8]) -> Option<()> {
    let (nonce, rest) = sealed.split_first_chunk::<NONCE_LEN>()?;
    let (body, tag) = rest.split_last_chunk::<TAG_LEN>()?;
    if body.len() != pt.len() {
        return None;
    }
    for (o, i) in pt.iter_mut().zip(body) {
        *o = *i;
    }
    // aes-gcm 0.10.3 checks the tag before it decrypts (RUSTSEC-2023-0096 is patched there); the wipe above covers both.
    Aes256Gcm::new(key.into()).decrypt_in_place_detached(nonce.into(), aad, pt, tag.into()).ok()
}

/// The key, from the caller's AES-128 block operation under the hidden key (`np_app_key.h`): 0, or
/// `NP_HUB_ERR_GENERIC` with the 32 bytes at `key` (when non-null) wiped.
///
/// # Safety
/// `key` must point to 32 writable bytes; `aes128` must honour [`Aes128BlockFn`].
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_retained_key_derive(aes128: Option<Aes128BlockFn>, ctx: *mut core::ffi::c_void, key: *mut u8) -> i32 {
    if key.is_null() {
        return ERR_GENERIC;
    }
    // SAFETY: non-null, 32 writable bytes (the contract).
    let key = unsafe { &mut *(key as *mut [u8; RETAINED_KEY_LEN]) };
    let Some(f) = aes128 else {
        key.zeroize();
        return ERR_GENERIC;
    };
    match retained_key_derive(&crate::CAes { f, ctx }, key) {
        Ok(()) => hub_status::OK,
        Err(_) => ERR_GENERIC,
    }
}

/// Seal `len` bytes at `pt` into the `len + 28` bytes at `out`: 0, `NP_HUB_ERR_INVALID_ARG` for a null pointer or an
/// impossible length (nothing written), or `NP_HUB_ERR_GENERIC` with `out` wiped.
///
/// # Safety
/// `key` 32 readable bytes, `nonce` 12, `aad` `aad_len`, `pt` `len`; `out` `len + 28` writable bytes, overlapping none.
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_retained_seal(
    key: *const u8, nonce: *const u8, aad: *const u8, aad_len: usize, pt: *const u8, len: usize, out: *mut u8,
) -> i32 {
    if key.is_null() || nonce.is_null() || aad.is_null() || pt.is_null() || out.is_null() || !sizes_ok(aad_len, len) {
        return hub_status::ERR_INVALID_ARG;
    }
    // SAFETY: non-null and sized as the contract states; the lengths fit one object (sizes_ok).
    let (key, nonce, aad, pt, out) = unsafe {
        (
            &*(key as *const [u8; RETAINED_KEY_LEN]),
            &*(nonce as *const [u8; NONCE_LEN]),
            core::slice::from_raw_parts(aad, aad_len),
            core::slice::from_raw_parts(pt, len),
            core::slice::from_raw_parts_mut(out, len + OVERHEAD),
        )
    };
    match seal(key, nonce, aad, pt, out) {
        Some(()) => hub_status::OK,
        None => ERR_GENERIC,
    }
}

/// Open the `len + 28` bytes at `sealed` into the `len` bytes at `pt`: 0, `NP_HUB_ERR_INVALID_ARG` as above, or
/// `NP_HUB_ERR_STORE_INTEGRITY` with `pt` wiped when it does not authenticate.
///
/// # Safety
/// `key` 32 readable bytes, `aad` `aad_len`, `sealed` `len + 28`; `pt` `len` writable bytes, overlapping none.
#[cfg_attr(feature = "c-abi", no_mangle)]
pub unsafe extern "C" fn np_retained_open(
    key: *const u8, aad: *const u8, aad_len: usize, sealed: *const u8, len: usize, pt: *mut u8,
) -> i32 {
    if key.is_null() || aad.is_null() || sealed.is_null() || pt.is_null() || !sizes_ok(aad_len, len) {
        return hub_status::ERR_INVALID_ARG;
    }
    // SAFETY: as above.
    let (key, aad, sealed, pt) = unsafe {
        (
            &*(key as *const [u8; RETAINED_KEY_LEN]),
            core::slice::from_raw_parts(aad, aad_len),
            core::slice::from_raw_parts(sealed, len + OVERHEAD),
            core::slice::from_raw_parts_mut(pt, len),
        )
    };
    match open(key, aad, sealed, pt) {
        Some(()) => hub_status::OK,
        None => ERR_STORE_INTEGRITY,
    }
}

fn sizes_ok(aad_len: usize, len: usize) -> bool {
    aad_len <= isize::MAX as usize && len <= isize::MAX as usize - OVERHEAD
}

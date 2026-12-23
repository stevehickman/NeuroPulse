//! The factory-reset blob: builder and signer (`NP-FW-HUB-001` §4.7; `REQ-FWHUB-101`; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004),
//! GitHub #955).
//!
//! WHAT THIS IS. The warranty owner's app produces, with this module, the exact bytes the hub's reset verifier
//! (`firmware/hub_control/src/np_reset_cmd.c`) reads: the 88-byte header, one 49-byte entry per profile on the helmet,
//! and an Ed25519 signature over everything before it, by the key the owner's admin pairing holds (§4.7.3). One
//! implementation for every app (`CLAUDE.md` §22). `common/testdata/reset-blob-golden.json` holds vectors made here,
//! which the hub's C tests read (`np_reset_cmd_tests`), so the builder and the parser are checked against one artifact.
//!
//! WHAT THIS IS NOT. It decides nothing the hub decides: it does not know the helmet's profile list or which exports
//! the hub sent, and the hub checks both again (§4.7.4 steps 9, 10). It refuses only what can never be a valid blob
//! (more than 24 entries, an unknown disposition, a digest on a destroyed profile, a profile named twice), so an app
//! cannot sign something the hub is sure to refuse. It keeps no key: the seed is borrowed for one signature.

use ed25519_dalek::{Signer, SigningKey};

/// `NP_HUB_RESET_MAGIC` (`np_hub_config.h`), little-endian at offset 0: the bytes `52 48 50 4E`.
pub const MAGIC: u32 = 0x4E50_4852;
/// `NP_RESET_VERSION`: versioned apart from the descriptor (§4.5).
pub const VERSION: u16 = 1;
/// `NP_RESET_REQUEST_FACTORY`: the one request this blob kind carries.
pub const REQUEST_FACTORY: u8 = 0x01;
/// `NP_RESET_HDR_LEN`.
pub const HEADER_LEN: usize = 88;
/// `NP_RESET_ENTRY_LEN`: profile id (16), disposition (1), digest (32).
pub const ENTRY_LEN: usize = 49;
/// `NP_RESET_ENTRY_MAX` = `NP_UHDR_PROFILE_MAX` (24, `UC-204`).
pub const ENTRY_MAX: usize = 24;
/// The device serial, as in the descriptor header (`GattSizes.DEVICE_SERIAL_LEN`).
pub const SERIAL_LEN: usize = crate::constants::gatt_sizes::DEVICE_SERIAL_LEN as usize;
/// The one-time upload challenge (`GattSizes.UPLOAD_CHALLENGE_LEN`, `REQ-FWHUB-97`).
pub const CHALLENGE_LEN: usize = crate::constants::gatt_sizes::UPLOAD_CHALLENGE_LEN as usize;
/// The opaque profile identifier (`NP_UHDR_PROFILE_ID_LEN`, `NP-FW-EMMC-002` §C.8.2).
pub const PROFILE_ID_LEN: usize = 16;
/// Ed25519 signature (RFC 8032).
pub const SIG_LEN: usize = 64;

const _: () = assert!(SERIAL_LEN == 32 && CHALLENGE_LEN == 16, "NP-FW-HUB-001 4.7.1 fixes the serial at 32 and the challenge at 16");

/// The blob's length with `n` entries: `88 + 49 × n + 64` (152 with none, 1,328 with 24).
pub const fn blob_len(n: usize) -> usize {
    HEADER_LEN + n * ENTRY_LEN + SIG_LEN
}

/// What the owner chose for one profile (§4.7.5 stage 2).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Disposition {
    /// `0x01`: exported on this link; carries the SHA-256 of the export as the app received it.
    Exported([u8; 32]),
    /// `0x02`: destroyed; the digest on the wire is all zero.
    Destroy,
}

/// One profile on the helmet, as the owner's list named it.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Entry {
    pub profile_id: [u8; PROFILE_ID_LEN],
    pub disposition: Disposition,
}

/// Why no blob was produced.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BuildError {
    /// More entries than the helmet can hold profiles.
    TooManyEntries,
    /// Two entries name the same profile.
    DuplicateProfile,
    /// A signature of the wrong length was given to [`assemble`].
    SignatureLength,
}

fn put_entry(out: &mut Vec<u8>, id: &[u8; PROFILE_ID_LEN], disposition: u8, digest: &[u8; 32]) {
    out.extend_from_slice(id);
    out.push(disposition);
    out.extend_from_slice(digest);
}

/// The signed region: header and entries, every byte the signature covers, in wire order.
pub fn signing_message(
    serial: &[u8; SERIAL_LEN],
    challenge: &[u8; CHALLENGE_LEN],
    signer_public: &[u8; 32],
    entries: &[Entry],
) -> Result<Vec<u8>, BuildError> {
    if entries.len() > ENTRY_MAX {
        return Err(BuildError::TooManyEntries);
    }
    for (i, e) in entries.iter().enumerate() {
        if entries[..i].iter().any(|o| o.profile_id == e.profile_id) {
            return Err(BuildError::DuplicateProfile);
        }
    }
    let mut out = Vec::with_capacity(blob_len(entries.len()));
    out.extend_from_slice(&MAGIC.to_le_bytes());
    out.extend_from_slice(&VERSION.to_le_bytes());
    out.push(REQUEST_FACTORY);
    out.push(entries.len() as u8);
    out.extend_from_slice(serial);
    out.extend_from_slice(challenge);
    out.extend_from_slice(signer_public);
    for e in entries {
        match &e.disposition {
            Disposition::Exported(d) => put_entry(&mut out, &e.profile_id, 0x01, d),
            Disposition::Destroy => put_entry(&mut out, &e.profile_id, 0x02, &[0u8; 32]),
        }
    }
    debug_assert_eq!(out.len(), HEADER_LEN + entries.len() * ENTRY_LEN);
    Ok(out)
}

/// The whole blob from the signed region and a signature an external signer made over it (a key the platform holds
/// and this core never sees).
pub fn assemble(message: &[u8], signature: &[u8]) -> Result<Vec<u8>, BuildError> {
    if signature.len() != SIG_LEN {
        return Err(BuildError::SignatureLength);
    }
    let mut out = message.to_vec();
    out.extend_from_slice(signature);
    Ok(out)
}

/// Build and sign: `signer_key` (`§4.7.1` offset 56) is the public key of `seed`, so the blob names the key that signed
/// it. The seed is the 32-byte Ed25519 private key the owner's app made at pairing (§4.7.3); the signing key derived
/// from it is wiped when this returns (`ed25519-dalek`'s `zeroize`).
pub fn build_signed(
    serial: &[u8; SERIAL_LEN],
    challenge: &[u8; CHALLENGE_LEN],
    seed: &[u8; 32],
    entries: &[Entry],
) -> Result<Vec<u8>, BuildError> {
    let key = SigningKey::from_bytes(seed);
    let public = key.verifying_key().to_bytes();
    let message = signing_message(serial, challenge, &public, entries)?;
    let signature = key.sign(&message).to_bytes();
    assemble(&message, &signature)
}

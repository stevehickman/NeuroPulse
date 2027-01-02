//! The seal round what the EEG kit keeps in its own memory: its key, its code and the apps it is paired with (NP-FW-HUB-001
//! §8.2a, `REQ-FWEEG-07`). AES-256-GCM under a key that only the chip can make. Here, and not in the kit's firmware, because
//! cryptographic code is written once, in `common/` (`CLAUDE.md` §22).
//!
//! **PROTOTYPE GRADE** with the rest of the channel (`OI-SIMFW-84`).
//!
//! The caller gives a fresh random nonce for every record. A kit writes one for each pairing attempt, so 96 random bits do not
//! repeat in its life.

use aes_gcm::{aead::AeadInPlace, Aes256Gcm, KeyInit};

const LABEL: &[u8] = b"np-eeg-kit-record-v1";
const NONCE_LEN: usize = 12;
const TAG_LEN: usize = 16;
/// What the seal adds to a record.
pub const RECORD_OVERHEAD: usize = NONCE_LEN + TAG_LEN;

/// Seal the record that fills `image` between the first 12 bytes and the last 16, in place. False: the image is too short.
pub fn seal_record(key: &[u8; 32], nonce: &[u8; NONCE_LEN], image: &mut [u8]) -> bool {
    let Some((head, rest)) = image.split_first_chunk_mut::<NONCE_LEN>() else { return false };
    let Some((plain, tag)) = rest.split_last_chunk_mut::<TAG_LEN>() else { return false };
    *head = *nonce;
    match Aes256Gcm::new(key.into()).encrypt_in_place_detached(nonce.into(), LABEL, plain) {
        Ok(made) => {
            tag.copy_from_slice(&made);
            true
        }
        Err(_) => {
            plain.fill(0);
            false
        }
    }
}

/// Open an image in place, and give the record in it. `None` when it was changed, or sealed by another chip.
pub fn open_record<'a>(key: &[u8; 32], image: &'a mut [u8]) -> Option<&'a mut [u8]> {
    let (nonce, rest) = image.split_first_chunk_mut::<NONCE_LEN>()?;
    let (plain, tag) = rest.split_last_chunk_mut::<TAG_LEN>()?;
    let nonce: &[u8; NONCE_LEN] = nonce;
    let tag: &[u8; TAG_LEN] = tag;
    Aes256Gcm::new(key.into()).decrypt_in_place_detached(nonce.into(), LABEL, plain, tag.into()).ok()?;
    Some(plain)
}

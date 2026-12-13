//! The new-token blob: builder and signer (`NP-FW-HUB-001` §4.8; `REQ-FWHUB-111`; `OI-PRIV-108`).
//!
//! WHAT THIS IS. When the warranty registry refuses a registration because the helmet's token is already registered or
//! its registration has ended (`REQ-WARR-08`), the warranty owner's app offers a new token, and on the owner's choice
//! produces with this module the exact bytes the hub's new-token verifier (`firmware/hub_control/src/np_token_cmd.c`)
//! reads: the 120-byte signed region naming the token the registry refused, and an Ed25519 signature over it by the key
//! the owner's admin pairing holds (§4.7.3, §4.8.1). One implementation for every app (`CLAUDE.md` §22).
//! `common/testdata/token-blob-golden.json` holds vectors made here, which the hub's C tests read (`np_token_cmd_tests`),
//! so the builder and the parser are checked against one artifact.
//!
//! WHAT THIS IS NOT. It decides nothing the hub decides: it does not know whether the token it names is still the
//! helmet's, and the hub checks that again (§4.8.4 step 8). It refuses only what can never be accepted (a token whose
//! bytes are all the same, which the hub never holds, `NP-FW-EMMC-002` §A.3), so an app cannot sign a command the hub is
//! sure to refuse. It keeps no key: the seed is borrowed for one signature. It does not decide when to offer the command:
//! that is the app's, on the owner's choice, never automatic (`NP-FW-EMMC-002` §A.4a (3)).

use ed25519_dalek::{Signer, SigningKey};

/// `NP_HUB_TOKEN_MAGIC` (`np_hub_config.h`), little-endian at offset 0: the bytes `54 48 50 4E`.
pub const MAGIC: u32 = 0x4E50_4854;
/// `NP_TOKEN_VERSION`: versioned apart from the descriptor and the reset blob.
pub const VERSION: u16 = 1;
/// `NP_TOKEN_REQUEST_NEW`: the one request this blob kind carries.
pub const REQUEST_NEW_TOKEN: u8 = 0x01;
/// The device serial, as in the descriptor header (`GattSizes.DEVICE_SERIAL_LEN`).
pub const SERIAL_LEN: usize = crate::constants::gatt_sizes::DEVICE_SERIAL_LEN as usize;
/// The one-time upload challenge (`GattSizes.UPLOAD_CHALLENGE_LEN`, `REQ-FWHUB-97`).
pub const CHALLENGE_LEN: usize = crate::constants::gatt_sizes::UPLOAD_CHALLENGE_LEN as usize;
/// The warranty token (`NP_WARRANTY_TOKEN_LEN`, `NP-FW-EMMC-002` §A.2: 256 bits).
pub const TOKEN_LEN: usize = 32;
/// Ed25519 signature (RFC 8032).
pub const SIG_LEN: usize = 64;
/// `NP_TOKEN_MSG_LEN`: the signed region (magic, version, request, reserved, serial, challenge, signer, old token).
pub const MESSAGE_LEN: usize = 8 + SERIAL_LEN + CHALLENGE_LEN + 32 + TOKEN_LEN;
/// `NP_TOKEN_BLOB_LEN`: the whole blob, always this length.
pub const BLOB_LEN: usize = MESSAGE_LEN + SIG_LEN;

const _: () = assert!(SERIAL_LEN == 32 && CHALLENGE_LEN == 16, "NP-FW-HUB-001 4.8.1 fixes the serial at 32 and the challenge at 16");
const _: () = assert!(MESSAGE_LEN == 120 && BLOB_LEN == 184, "NP-FW-HUB-001 4.8.1: 120 signed bytes, 184 in all");

/// Why no blob was produced.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BuildError {
    /// The named token's bytes are all the same: the hub never holds such a token (`NP-FW-EMMC-002` §A.3), so the command
    /// could only be refused.
    DegenerateToken,
    /// A signature of the wrong length was given to [`assemble`].
    SignatureLength,
}

/// The signed region: every byte the signature covers, in wire order.
pub fn signing_message(
    serial: &[u8; SERIAL_LEN],
    challenge: &[u8; CHALLENGE_LEN],
    signer_public: &[u8; 32],
    old_token: &[u8; TOKEN_LEN],
) -> Result<Vec<u8>, BuildError> {
    if old_token.iter().all(|b| *b == old_token[0]) {
        return Err(BuildError::DegenerateToken);
    }
    let mut out = Vec::with_capacity(BLOB_LEN);
    out.extend_from_slice(&MAGIC.to_le_bytes());
    out.extend_from_slice(&VERSION.to_le_bytes());
    out.push(REQUEST_NEW_TOKEN);
    out.push(0); // reserved
    out.extend_from_slice(serial);
    out.extend_from_slice(challenge);
    out.extend_from_slice(signer_public);
    out.extend_from_slice(old_token);
    debug_assert_eq!(out.len(), MESSAGE_LEN);
    Ok(out)
}

/// The whole blob from the signed region and a signature an external signer made over it (a key the platform holds and
/// this core never sees).
pub fn assemble(message: &[u8], signature: &[u8]) -> Result<Vec<u8>, BuildError> {
    if signature.len() != SIG_LEN {
        return Err(BuildError::SignatureLength);
    }
    let mut out = message.to_vec();
    out.extend_from_slice(signature);
    Ok(out)
}

/// Build and sign: `signer_key` (§4.8.1 offset 56) is the public key of `seed`, so the blob names the key that signed
/// it. The seed is the 32-byte Ed25519 private key the owner's app made at pairing (§4.7.3); the signing key derived
/// from it is wiped when this returns (`ed25519-dalek`'s `zeroize`).
pub fn build_signed(
    serial: &[u8; SERIAL_LEN],
    challenge: &[u8; CHALLENGE_LEN],
    seed: &[u8; 32],
    old_token: &[u8; TOKEN_LEN],
) -> Result<Vec<u8>, BuildError> {
    let key = SigningKey::from_bytes(seed);
    let public = key.verifying_key().to_bytes();
    let message = signing_message(serial, challenge, &public, old_token)?;
    let signature = key.sign(&message).to_bytes();
    assemble(&message, &signature)
}

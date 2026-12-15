//! The new-token blob's golden vectors and builder (`REQ-FWHUB-111`; `NP-FW-HUB-001` §4.8; `OI-PRIV-108`).
//!
//! `common/testdata/token-blob-golden.json` is made here and read by the hub's C tests (`np_token_cmd_tests`), so the
//! Rust builder and the C verifier are checked against the same bytes. This test rebuilds every vector and fails if the
//! file differs; `NPPS_REGEN_TOKEN_GOLDEN=1 cargo test --test token_blob` writes it again. Ed25519 is deterministic
//! (RFC 8032), so the file is stable.
//!
//! The keys are TEST keys whose seeds are below. They sign nothing outside these vectors.

use ed25519_dalek::{Signer, SigningKey};
use neurone_npps_core::{reset_blob, token_blob};
use serde_json::{json, Map, Value};
use std::path::PathBuf;

const OWNER_SEED: [u8; 32] = [0x42; 32];
const STRANGER_SEED: [u8; 32] = [0x77; 32];
/// The simulator's TEST device serial (`np_sim_proto.c`, 0x5a in every byte).
const SERIAL: [u8; 32] = [0x5A; 32];

fn challenge() -> [u8; 16] {
    core::array::from_fn(|i| 0x30 + i as u8)
}

/// The token the helmet holds in the fixture, and the one the registry refused.
fn old_token() -> [u8; 32] {
    core::array::from_fn(|i| 0x80 + i as u8)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

struct Raw {
    magic: u32,
    version: u16,
    request: u8,
    reserved: u8,
    serial: [u8; 32],
    challenge: [u8; 16],
    signer_public: [u8; 32],
    old_token: [u8; 32],
}

impl Raw {
    fn valid() -> Raw {
        Raw {
            magic: token_blob::MAGIC,
            version: token_blob::VERSION,
            request: token_blob::REQUEST_NEW_TOKEN,
            reserved: 0,
            serial: SERIAL,
            challenge: challenge(),
            signer_public: SigningKey::from_bytes(&OWNER_SEED).verifying_key().to_bytes(),
            old_token: old_token(),
        }
    }
    fn message(&self) -> Vec<u8> {
        let mut m = vec![];
        m.extend_from_slice(&self.magic.to_le_bytes());
        m.extend_from_slice(&self.version.to_le_bytes());
        m.push(self.request);
        m.push(self.reserved);
        m.extend_from_slice(&self.serial);
        m.extend_from_slice(&self.challenge);
        m.extend_from_slice(&self.signer_public);
        m.extend_from_slice(&self.old_token);
        m
    }
    fn signed_by(&self, seed: &[u8; 32]) -> Vec<u8> {
        let m = self.message();
        let sig = SigningKey::from_bytes(seed).sign(&m).to_bytes();
        token_blob::assemble(&m, &sig).unwrap()
    }
    fn signed(&self) -> Vec<u8> {
        self.signed_by(&OWNER_SEED)
    }
}

/// Every vector: its name, its bytes, and the status the hub's whole command (`np_token_cmd_handle`) must give it in the
/// fixture the file states (an encrypted BLE link, the owner's key in the admin entry, the serial and challenge below,
/// `old_token` stored as the helmet's warranty token, a working store and TRNG).
fn vectors() -> Vec<(&'static str, Vec<u8>, &'static str, &'static str)> {
    let mut v = vec![];
    let built = token_blob::build_signed(&SERIAL, &challenge(), &OWNER_SEED, &old_token()).unwrap();
    assert_eq!(built, Raw::valid().signed(), "the builder and the raw layout agree");
    v.push(("valid", built.clone(), "OK", "every check passes, and the token is replaced"));

    let mut r = Raw::valid();
    r.magic = 0x4E50_4850; // "NPHP"
    v.push(("descriptor_magic", r.signed(), "BAD_MAGIC", "step 1: the descriptor's magic; this verifier refuses it first"));
    let mut r = Raw::valid();
    r.magic = reset_blob::MAGIC; // "NPHR"
    v.push(("reset_magic", r.signed(), "BAD_MAGIC", "step 1: the reset blob's magic, though signed by the same admin key"));
    v.push(("short", built[..100].to_vec(), "INVALID_ARG", "step 2: shorter than 184 bytes"));
    let mut r = Raw::valid();
    r.version = 2;
    v.push(("bad_version", r.signed(), "BAD_VERSION", "step 2: version 2"));
    let mut r = Raw::valid();
    r.request = 0x02;
    v.push(("bad_request", r.signed(), "INVALID_ARG", "step 2: a request other than 0x01"));
    let mut r = Raw::valid();
    r.reserved = 0x01;
    v.push(("reserved_set", r.signed(), "INVALID_ARG", "step 2: the reserved byte is not zero"));
    let mut long = built.clone();
    long.push(0);
    v.push(("length_mismatch", long, "INVALID_ARG", "step 2: one byte more than 184"));
    let mut r = Raw::valid();
    r.signer_public = SigningKey::from_bytes(&STRANGER_SEED).verifying_key().to_bytes();
    v.push(("stranger_signer", r.signed_by(&STRANGER_SEED), "UNKNOWN_SIGNER", "step 4: validly signed, by a key that is not the admin's"));
    v.push(("signed_by_other_key", Raw::valid().signed_by(&STRANGER_SEED), "BAD_SIGNATURE", "step 5: names the owner's key, signed by another"));
    let mut flipped = built.clone();
    let last = flipped.len() - 1;
    flipped[last] ^= 0x01;
    v.push(("bad_signature", flipped, "BAD_SIGNATURE", "step 5: one bit of the signature changed"));
    let mut altered = built.clone();
    altered[88] ^= 0x01; // the old token, after signing
    v.push(("altered_after_signing", altered, "BAD_SIGNATURE", "step 5: the named token changed after signing"));
    let mut r = Raw::valid();
    r.serial = [0x5B; 32];
    v.push(("wrong_serial", r.signed(), "WRONG_DEVICE", "step 6: signed for another helmet"));
    let mut r = Raw::valid();
    r.challenge = [0x99; 16];
    v.push(("stale_challenge", r.signed(), "CHALLENGE", "step 7: a challenge that is not the one taken"));
    let mut r = Raw::valid();
    r.old_token = core::array::from_fn(|i| 0x10 + i as u8);
    v.push(("token_mismatch", r.signed(), "TOKEN_MISMATCH", "step 8: names a token this helmet does not hold"));
    v
}

fn golden() -> Value {
    let mut vecs = Map::new();
    for (name, bytes, status, why) in vectors() {
        vecs.insert(name.to_string(), json!({ "hex": hex(&bytes), "status": status, "why": why }));
    }
    json!({
        "_comment": "New-token blob vectors (NP-FW-HUB-001 4.8; REQ-FWHUB-111 (c)). Made by common/npps-core/tests/token_blob.rs (NPPS_REGEN_TOKEN_GOLDEN=1); read by firmware/hub_control/tests/np_token_cmd_tests.c. TEST keys only. `status` is what the hub's whole command gives in the fixture this file states: an encrypted BLE link, owner_public in the admin pairing entry, `serial` as the helmet's own, `challenge` taken with the blob, `old_token` stored as the helmet's warranty token, a working Config store and TRNG.",
        "owner_public": hex(&SigningKey::from_bytes(&OWNER_SEED).verifying_key().to_bytes()),
        "stranger_public": hex(&SigningKey::from_bytes(&STRANGER_SEED).verifying_key().to_bytes()),
        "serial": hex(&SERIAL),
        "challenge": hex(&challenge()),
        "old_token": hex(&old_token()),
        "vectors": vecs,
    })
}

// @verifies REQ-FWHUB-111#c
#[test]
fn the_golden_vectors_are_what_the_builder_makes() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../testdata/token-blob-golden.json");
    let want = serde_json::to_string_pretty(&golden()).unwrap() + "\n";
    if std::env::var("NPPS_REGEN_TOKEN_GOLDEN").as_deref() == Ok("1") {
        std::fs::write(&path, &want).unwrap();
    }
    let have = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{}: {e}", path.display()));
    assert_eq!(have, want, "common/testdata/token-blob-golden.json is stale: NPPS_REGEN_TOKEN_GOLDEN=1 cargo test --test token_blob");
}

// ── The builder (REQ-FWHUB-111 (a), (b)) ──────────────────────────────────────────────────────────────────────────────

const U_CHALLENGE: [u8; 16] = [0x11; 16];

// @verifies REQ-FWHUB-111#a
#[test]
fn the_layout_is_section_4_8_1() {
    let b = token_blob::build_signed(&SERIAL, &U_CHALLENGE, &OWNER_SEED, &old_token()).unwrap();
    assert_eq!(b.len(), token_blob::BLOB_LEN);
    assert_eq!(b.len(), 184);
    assert_eq!(&b[0..4], &[0x54, 0x48, 0x50, 0x4E], "NPHT, encoded as NP_HUB_PROTO_MAGIC is");
    assert_eq!(&b[4..6], &[1, 0]);
    assert_eq!(b[6], 0x01);
    assert_eq!(b[7], 0x00, "reserved");
    assert_eq!(&b[8..40], &SERIAL);
    assert_eq!(&b[40..56], &U_CHALLENGE);
    assert_eq!(&b[56..88], &SigningKey::from_bytes(&OWNER_SEED).verifying_key().to_bytes());
    assert_eq!(&b[88..120], &old_token());
}

// @verifies REQ-FWHUB-111#a
#[test]
fn the_signature_covers_every_byte_before_it() {
    use ed25519_dalek::{Signature, Verifier};
    let b = token_blob::build_signed(&SERIAL, &U_CHALLENGE, &OWNER_SEED, &old_token()).unwrap();
    let vk = SigningKey::from_bytes(&OWNER_SEED).verifying_key();
    let (msg, sig) = b.split_at(token_blob::MESSAGE_LEN);
    let sig = Signature::from_bytes(sig.try_into().unwrap());
    assert!(vk.verify(msg, &sig).is_ok());
    let mut relabelled = msg.to_vec();
    relabelled[0..4].copy_from_slice(&reset_blob::MAGIC.to_le_bytes());
    assert!(vk.verify(&relabelled, &sig).is_err(), "the magic is signed, so a token blob never verifies as a reset (4.8.2)");
}

// @verifies REQ-FWHUB-111#b
#[test]
fn a_token_the_hub_never_holds_is_not_named() {
    assert_eq!(
        token_blob::build_signed(&SERIAL, &U_CHALLENGE, &OWNER_SEED, &[0u8; 32]),
        Err(token_blob::BuildError::DegenerateToken)
    );
    assert_eq!(
        token_blob::build_signed(&SERIAL, &U_CHALLENGE, &OWNER_SEED, &[0xFF; 32]),
        Err(token_blob::BuildError::DegenerateToken)
    );
    assert_eq!(token_blob::assemble(&[0u8; 120], &[0u8; 63]), Err(token_blob::BuildError::SignatureLength));
}

// @verifies REQ-FWHUB-111#a
#[test]
fn an_external_signature_assembles_to_the_same_bytes() {
    let key = SigningKey::from_bytes(&OWNER_SEED);
    let msg = token_blob::signing_message(&SERIAL, &U_CHALLENGE, &key.verifying_key().to_bytes(), &old_token()).unwrap();
    let sig = key.sign(&msg).to_bytes();
    assert_eq!(
        token_blob::assemble(&msg, &sig).unwrap(),
        token_blob::build_signed(&SERIAL, &U_CHALLENGE, &OWNER_SEED, &old_token()).unwrap()
    );
}

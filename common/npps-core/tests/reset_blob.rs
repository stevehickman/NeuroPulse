//! The factory-reset blob's golden vectors (`REQ-FWHUB-101` (c); `NP-FW-HUB-001` §4.7).
//!
//! `common/testdata/reset-blob-golden.json` is made here and read by the hub's C tests (`np_reset_cmd_tests`), so the
//! Rust builder and the C verifier are checked against the same bytes. This test rebuilds every vector and fails if the
//! file differs; `NPPS_REGEN_RESET_GOLDEN=1 cargo test --test reset_blob` writes it again. Ed25519 is deterministic
//! (RFC 8032), so the file is stable.
//!
//! The keys are TEST keys whose seeds are below. They sign nothing outside these vectors.

use ed25519_dalek::{Signer, SigningKey};
use neurone_npps_core::reset_blob::{self, Disposition, Entry};
use serde_json::{json, Map, Value};
use std::path::PathBuf;

const OWNER_SEED: [u8; 32] = [0x42; 32];
const STRANGER_SEED: [u8; 32] = [0x77; 32];
/// The simulator's TEST device serial (`np_sim_proto.c`, 0x5a in every byte).
const SERIAL: [u8; 32] = [0x5A; 32];

fn challenge() -> [u8; 16] {
    core::array::from_fn(|i| 0x30 + i as u8)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn profiles() -> Vec<Entry> {
    vec![
        Entry { profile_id: [0xA1; 16], disposition: Disposition::Exported([0xD1; 32]) },
        Entry { profile_id: [0xB2; 16], disposition: Disposition::Destroy },
        Entry { profile_id: [0xC3; 16], disposition: Disposition::Exported([0xD3; 32]) },
    ]
}

/// Raw entries, any disposition byte, any digest: for the vectors the builder rightly refuses to make.
fn raw_entries(list: &[([u8; 16], u8, [u8; 32])]) -> Vec<u8> {
    let mut out = vec![];
    for (id, d, digest) in list {
        out.extend_from_slice(id);
        out.push(*d);
        out.extend_from_slice(digest);
    }
    out
}

fn entries_raw(e: &[Entry]) -> Vec<([u8; 16], u8, [u8; 32])> {
    e.iter()
        .map(|x| match x.disposition {
            Disposition::Exported(d) => (x.profile_id, 1u8, d),
            Disposition::Destroy => (x.profile_id, 2u8, [0u8; 32]),
        })
        .collect()
}

struct Raw {
    magic: u32,
    version: u16,
    request: u8,
    count: u8,
    serial: [u8; 32],
    challenge: [u8; 16],
    signer_public: [u8; 32],
    entries: Vec<u8>,
}

impl Raw {
    fn valid() -> Raw {
        let p = profiles();
        Raw {
            magic: reset_blob::MAGIC,
            version: reset_blob::VERSION,
            request: reset_blob::REQUEST_FACTORY,
            count: p.len() as u8,
            serial: SERIAL,
            challenge: challenge(),
            signer_public: SigningKey::from_bytes(&OWNER_SEED).verifying_key().to_bytes(),
            entries: raw_entries(&entries_raw(&p)),
        }
    }
    fn message(&self) -> Vec<u8> {
        let mut m = vec![];
        m.extend_from_slice(&self.magic.to_le_bytes());
        m.extend_from_slice(&self.version.to_le_bytes());
        m.push(self.request);
        m.push(self.count);
        m.extend_from_slice(&self.serial);
        m.extend_from_slice(&self.challenge);
        m.extend_from_slice(&self.signer_public);
        m.extend_from_slice(&self.entries);
        m
    }
    fn signed_by(&self, seed: &[u8; 32]) -> Vec<u8> {
        let m = self.message();
        let sig = SigningKey::from_bytes(seed).sign(&m).to_bytes();
        reset_blob::assemble(&m, &sig).unwrap()
    }
    fn signed(&self) -> Vec<u8> {
        self.signed_by(&OWNER_SEED)
    }
}

/// Every vector: its name, its bytes, and the hub status the C verifier must give it in the fixture the file states
/// (an encrypted BLE link, the owner's key in the admin entry, the serial and challenge below, the profiles below on the
/// helmet, a receipt for each exported one, no session).
fn vectors() -> Vec<(&'static str, Vec<u8>, &'static str, &'static str)> {
    let mut v = vec![];
    let built = reset_blob::build_signed(&SERIAL, &challenge(), &OWNER_SEED, &profiles()).unwrap();
    assert_eq!(built, Raw::valid().signed(), "the builder and the raw layout agree");
    v.push(("valid", built.clone(), "OK", "every check passes"));
    let empty = reset_blob::build_signed(&SERIAL, &challenge(), &OWNER_SEED, &[]).unwrap();
    v.push(("valid_no_profiles", empty, "OK", "valid for a helmet that holds no profile (the fixture's list is then empty)"));

    let mut r = Raw::valid();
    r.magic = 0x4E50_4850; // "NPHP"
    v.push(("descriptor_magic", r.signed(), "BAD_MAGIC", "step 1: the descriptor's magic; the reset verifier refuses it first"));
    v.push(("short", built[..100].to_vec(), "INVALID_ARG", "step 2: shorter than 152 bytes"));
    let mut r = Raw::valid();
    r.version = 2;
    v.push(("bad_version", r.signed(), "BAD_VERSION", "step 2: version 2"));
    let mut r = Raw::valid();
    r.request = 0x02;
    v.push(("bad_request", r.signed(), "INVALID_ARG", "step 2: a request other than 0x01"));
    let mut r = Raw::valid();
    r.count = 25;
    v.push(("too_many_entries", r.signed(), "INVALID_ARG", "step 2: entry_count 25"));
    let mut long = built.clone();
    long.push(0);
    v.push(("length_mismatch", long, "INVALID_ARG", "step 2: one byte more than 88 + 49n + 64"));
    let mut r = Raw::valid();
    r.signer_public = SigningKey::from_bytes(&STRANGER_SEED).verifying_key().to_bytes();
    v.push(("stranger_signer", r.signed_by(&STRANGER_SEED), "UNKNOWN_SIGNER", "step 4: validly signed, by a key that is not the admin's"));
    v.push(("signed_by_other_key", Raw::valid().signed_by(&STRANGER_SEED), "BAD_SIGNATURE", "step 5: names the owner's key, signed by another"));
    let mut flipped = built.clone();
    let last = flipped.len() - 1;
    flipped[last] ^= 0x01;
    v.push(("bad_signature", flipped, "BAD_SIGNATURE", "step 5: one bit of the signature changed"));
    let mut altered = built.clone();
    altered[reset_blob::HEADER_LEN + 16] = 0x02; // the first entry's disposition, after signing
    v.push(("altered_after_signing", altered, "BAD_SIGNATURE", "step 5: an entry changed after signing"));
    let mut r = Raw::valid();
    r.serial = [0x5B; 32];
    v.push(("wrong_serial", r.signed(), "WRONG_DEVICE", "step 6: signed for another helmet"));
    let mut r = Raw::valid();
    r.challenge = [0x99; 16];
    v.push(("stale_challenge", r.signed(), "CHALLENGE", "step 7: a challenge that is not the one taken"));
    let p = entries_raw(&profiles());
    let mut r = Raw::valid();
    r.count = 2;
    r.entries = raw_entries(&p[..2]);
    v.push(("missing_profile", r.signed(), "PROFILE_SET", "step 9: a profile on the helmet is not named"));
    let mut r = Raw::valid();
    let mut extra = p.clone();
    extra.push(([0xE4; 16], 2, [0; 32]));
    r.count = 4;
    r.entries = raw_entries(&extra);
    v.push(("extra_profile", r.signed(), "PROFILE_SET", "step 9: names a profile the helmet does not hold"));
    let mut r = Raw::valid();
    let dup = vec![p[0], p[1], p[0]];
    r.entries = raw_entries(&dup);
    v.push(("duplicate_profile", r.signed(), "PROFILE_SET", "step 9: one profile named twice, another not at all"));
    let mut r = Raw::valid();
    let mut bad = p.clone();
    bad[0].2 = [0xDD; 32];
    r.entries = raw_entries(&bad);
    v.push(("export_unconfirmed", r.signed(), "EXPORT_UNCONFIRMED", "step 10: an exported profile's digest is not a receipt of this link"));
    let mut r = Raw::valid();
    let mut bad = p.clone();
    bad[1].2 = [0x01; 32];
    r.entries = raw_entries(&bad);
    v.push(("destroy_with_digest", r.signed(), "INVALID_ARG", "step 10: a destroyed profile with a digest that is not all zero"));
    let mut r = Raw::valid();
    let mut bad = p.clone();
    bad[1].1 = 0x03;
    r.entries = raw_entries(&bad);
    v.push(("bad_disposition", r.signed(), "INVALID_ARG", "step 10: a disposition that is neither 0x01 nor 0x02"));
    v
}

fn golden() -> Value {
    let mut vecs = Map::new();
    for (name, bytes, status, why) in vectors() {
        vecs.insert(name.to_string(), json!({ "hex": hex(&bytes), "status": status, "why": why }));
    }
    let profiles: Vec<Value> = entries_raw(&profiles())
        .iter()
        .map(|(id, d, digest)| json!({ "id": hex(id), "disposition": d, "digest": hex(digest) }))
        .collect();
    json!({
        "_comment": "Factory-reset blob vectors (NP-FW-HUB-001 4.7; REQ-FWHUB-101 (c)). Made by common/npps-core/tests/reset_blob.rs (NPPS_REGEN_RESET_GOLDEN=1); read by firmware/hub_control/tests/np_reset_cmd_tests.c. TEST keys only. `status` is what the hub's verifier gives in the fixture this file states: an encrypted BLE link, owner_public in the admin pairing entry, `serial` as the helmet's own, `challenge` taken with the blob, `profiles` on the helmet (none for valid_no_profiles), a receipt for each exported profile, and no session.",
        "owner_public": hex(&SigningKey::from_bytes(&OWNER_SEED).verifying_key().to_bytes()),
        "stranger_public": hex(&SigningKey::from_bytes(&STRANGER_SEED).verifying_key().to_bytes()),
        "serial": hex(&SERIAL),
        "challenge": hex(&challenge()),
        "profiles": profiles,
        "vectors": vecs,
    })
}

// @verifies REQ-FWHUB-101#c
#[test]
fn the_golden_vectors_are_what_the_builder_makes() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../testdata/reset-blob-golden.json");
    let want = serde_json::to_string_pretty(&golden()).unwrap() + "\n";
    if std::env::var("NPPS_REGEN_RESET_GOLDEN").as_deref() == Ok("1") {
        std::fs::write(&path, &want).unwrap();
    }
    let have = std::fs::read_to_string(&path).unwrap_or_else(|e| panic!("{}: {e}", path.display()));
    assert_eq!(have, want, "common/testdata/reset-blob-golden.json is stale: NPPS_REGEN_RESET_GOLDEN=1 cargo test --test reset_blob");
}

// ── The builder (REQ-FWHUB-101 (a), (b)) ──────────────────────────────────────────────────────────────────────────────


const U_SERIAL: [u8; 32] = [0x5A; 32];
const U_CHALLENGE: [u8; 16] = [0x11; 16];
const U_SEED: [u8; 32] = [0x42; 32];

fn uid(b: u8) -> [u8; 16] {
    [b; 16]
}

// @verifies REQ-FWHUB-101#a
#[test]
fn the_layout_is_section_4_7_1() {
    let entries = [
        Entry { profile_id: uid(1), disposition: Disposition::Exported([0xEE; 32]) },
        Entry { profile_id: uid(2), disposition: Disposition::Destroy },
    ];
    let b = reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &entries).unwrap();
    assert_eq!(b.len(), reset_blob::blob_len(2));
    assert_eq!(&b[0..4], &[0x52, 0x48, 0x50, 0x4E], "NPHR, encoded as NP_HUB_PROTO_MAGIC is");
    assert_eq!(&b[4..6], &[1, 0]);
    assert_eq!(b[6], 0x01);
    assert_eq!(b[7], 2);
    assert_eq!(&b[8..40], &U_SERIAL);
    assert_eq!(&b[40..56], &U_CHALLENGE);
    assert_eq!(&b[56..88], &SigningKey::from_bytes(&U_SEED).verifying_key().to_bytes());
    assert_eq!(&b[88..104], &uid(1));
    assert_eq!(b[104], 0x01);
    assert_eq!(&b[105..137], &[0xEE; 32]);
    assert_eq!(&b[137..153], &uid(2));
    assert_eq!(b[153], 0x02);
    assert_eq!(&b[154..186], &[0u8; 32], "a destroyed profile's digest is all zero");
    assert_eq!(reset_blob::blob_len(0), 152);
    assert_eq!(reset_blob::blob_len(24), 1328);
}

// @verifies REQ-FWHUB-101#a
#[test]
fn the_signature_covers_every_byte_before_it() {
    use ed25519_dalek::{Signature, Verifier};
    let b = reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &[]).unwrap();
    let vk = SigningKey::from_bytes(&U_SEED).verifying_key();
    let (msg, sig) = b.split_at(b.len() - reset_blob::SIG_LEN);
    let sig = Signature::from_bytes(sig.try_into().unwrap());
    assert!(vk.verify(msg, &sig).is_ok());
    let mut changed = msg.to_vec();
    changed[0] ^= 0x01; // the magic is in the signed region (4.7.2 point 3)
    assert!(vk.verify(&changed, &sig).is_err());
}

// @verifies REQ-FWHUB-101#b
#[test]
fn what_can_never_be_valid_is_not_built() {
    let many: Vec<Entry> = (0..25u8).map(|i| Entry { profile_id: uid(i), disposition: Disposition::Destroy }).collect();
    assert_eq!(reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &many), Err(reset_blob::BuildError::TooManyEntries));
    assert!(reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &many[..24]).is_ok());
    let twice = [
        Entry { profile_id: uid(3), disposition: Disposition::Destroy },
        Entry { profile_id: uid(3), disposition: Disposition::Exported([1; 32]) },
    ];
    assert_eq!(reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &twice), Err(reset_blob::BuildError::DuplicateProfile));
    assert_eq!(reset_blob::assemble(&[0u8; 88], &[0u8; 63]), Err(reset_blob::BuildError::SignatureLength));
}

// @verifies REQ-FWHUB-101#a
#[test]
fn an_external_signature_assembles_to_the_same_bytes() {
    let key = SigningKey::from_bytes(&U_SEED);
    let msg = reset_blob::signing_message(&U_SERIAL, &U_CHALLENGE, &key.verifying_key().to_bytes(), &[]).unwrap();
    let sig = key.sign(&msg).to_bytes();
    assert_eq!(reset_blob::assemble(&msg, &sig).unwrap(), reset_blob::build_signed(&U_SERIAL, &U_CHALLENGE, &U_SEED, &[]).unwrap());
}

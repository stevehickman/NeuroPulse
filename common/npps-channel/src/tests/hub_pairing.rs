//! The hub pairing's tests that need the module's own parts (`src/hub_pairing.rs`): a peer that does not follow the
//! module, made from its key schedule, and the RFC 7748 vectors. The tests through its public API are in
//! `common/npps-core/tests/hub_pairing.rs`. The codes and keys are TEST values; the random source is a fixed sequence, so every run is the
//! same.

use super::*;

/// A TEST random source: SHA-256 of a seed and a counter.
struct TestRng([u8; 32], u64);

impl RngCore for TestRng {
    fn next_u32(&mut self) -> u32 {
        let mut b = [0u8; 4];
        self.fill_bytes(&mut b);
        u32::from_le_bytes(b)
    }
    fn next_u64(&mut self) -> u64 {
        let mut b = [0u8; 8];
        self.fill_bytes(&mut b);
        u64::from_le_bytes(b)
    }
    fn fill_bytes(&mut self, dest: &mut [u8]) {
        for chunk in dest.chunks_mut(32) {
            let block = Sha256::new().chain_update(self.0).chain_update(self.1.to_be_bytes()).finalize();
            self.1 += 1;
            chunk.copy_from_slice(&block[..chunk.len()]);
        }
    }
    fn try_fill_bytes(&mut self, dest: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(dest);
        Ok(())
    }
}

impl CryptoRng for TestRng {}

struct Count(u32);

impl AttemptStore for Count {
    fn failures(&self) -> Result<u32, StoreError> {
        Ok(self.0)
    }
    fn set_failures(&mut self, failures: u32) -> Result<(), StoreError> {
        self.0 = failures;
        Ok(())
    }
}

const CODE: &str = "2741-9036";
// TEST keys only.
const HUB_SECRET: [u8; 32] = [0x41; 32];
const ADMIN_SECRET: [u8; 32] = [0x42; 32];
const ATTACKER_SECRET: [u8; 32] = [0x43; 32];
const ADMIN_ED: [u8; 32] = [0x33; 32];
const ATTACKER_ED: [u8; 32] = [0x34; 32];

/// A peer that does not follow the module: the SPAKE2 side `a_side` (app) or not (hub), run on `code`, with the keys it
/// derives from the other side's message.
fn rogue(a_side: bool, code: &str, own_msg_and_state: Option<(Spake2<Ed25519Group>, Vec<u8>)>, peer_msg: &[u8], tag: u8) -> (Keys, Vec<u8>) {
    let (spake, msg) = own_msg_and_state.unwrap_or_else(|| {
        let pw = Password::new(code.replace('-', "").as_bytes());
        let rng = TestRng([tag; 32], 0);
        if a_side {
            Spake2::<Ed25519Group>::start_a_with_rng(&pw, &Identity::new(APP_ID), &Identity::new(HUB_ID), rng)
        } else {
            Spake2::<Ed25519Group>::start_b_with_rng(&pw, &Identity::new(APP_ID), &Identity::new(HUB_ID), rng)
        }
    });
    let shared = spake.finish(peer_msg).expect("a well-formed peer message");
    let keys = if a_side { derive(&shared, &msg, peer_msg) } else { derive(&shared, peer_msg, &msg) };
    (keys, msg)
}

/// The hub's reply to a rogue app's `START` made on `code`, and the rogue app's keys.
fn rogue_app_against_hub(code: &str, store: &mut Count, tag: u8) -> (HubAwaitingKeys, Keys) {
    let pw = Password::new(code.replace('-', "").as_bytes());
    let (spake, msg) = Spake2::<Ed25519Group>::start_a_with_rng(
        &pw,
        &Identity::new(APP_ID),
        &Identity::new(HUB_ID),
        TestRng([tag; 32], 0),
    );
    let mut start = header(KIND_START, START_LEN);
    start.extend_from_slice(&msg);
    let (waiting, reply) = hub_reply(CODE, store, true, &start, &HUB_SECRET, &mut TestRng([tag ^ 0xFF; 32], 0)).unwrap();
    let (keys, _) = rogue(true, code, Some((spake, msg)), &reply[2..2 + SPAKE_MSG_LEN], tag);
    (waiting, keys)
}

fn keys_message(k: &Keys, entry: &TableEntry, hold: &[u8; PROOF_LEN]) -> Vec<u8> {
    let mut plain = [0u8; ENTRY_LEN + PROOF_LEN];
    plain[..ENTRY_LEN].copy_from_slice(&entry.bytes());
    plain[ENTRY_LEN..].copy_from_slice(hold);
    let mut m = header(KIND_KEYS, KEYS_LEN);
    m.extend_from_slice(&proof(&k.proof, b"app", &k.transcript));
    m.extend_from_slice(&seal(&k.a2h, 0, KIND_KEYS, &k.transcript, &plain));
    m
}

// @verifies REQ-SIMFW-40#b REQ-SIMFW-41#b,d
#[test]
fn a_real_proof_made_under_a_wrong_code_is_refused_by_the_hub() {
    // An app that ignores the hub's proof and sends its keys anyway, with a proof made properly under its own guess. It is
    // held open while four more attempts are counted, so it could wind the count back only by writing a count read earlier.
    let mut store = Count(0);
    let (waiting, k) = rogue_app_against_hub("3141-5926", &mut store, 1);
    for tag in 20..24 {
        let _ = rogue_app_against_hub(CODE, &mut store, tag);
    }
    assert_eq!(store.0, 5);
    let entry = TableEntry { role: ROLE_USER, x25519_pub: x25519_public(&ATTACKER_SECRET), ed25519_pub: [0; 32] };
    let msg = keys_message(&k, &entry, &[0; PROOF_LEN]);
    assert_eq!(hub_take_keys(waiting, &mut store, true, &msg).err(), Some(Refusal::WrongCode));
    assert_eq!(store.0, 5, "the guess stays counted, and nothing is written back");
}

// @verifies REQ-SIMFW-42#b
#[test]
fn an_entry_claiming_another_apps_key_is_refused() {
    // Someone who holds the code and knows the admin's public key (it is not secret) claims it as theirs, to put their
    // own signing key in the admin's entry. They cannot make the hold proof: it needs the admin's private key or the
    // hub's.
    let admin_pub = x25519_public(&ADMIN_SECRET);
    let mut store = Count(0);
    let (waiting, k) = rogue_app_against_hub(CODE, &mut store, 2);
    let claimed = TableEntry { role: ROLE_ADMIN, x25519_pub: admin_pub, ed25519_pub: ATTACKER_ED };
    let own_hold = hold_key(&static_shared(&ATTACKER_SECRET, &x25519_public(&HUB_SECRET)).unwrap(), &k.transcript);
    let msg = keys_message(&k, &claimed, &hold_proof(&own_hold, b"app", &k.transcript, &claimed.bytes()));
    assert_eq!(hub_take_keys(waiting, &mut store, true, &msg).err(), Some(Refusal::NotHolder));
    assert_eq!(store.0, 0, "the code was proved, so the count is reset");

    // The same claim made honestly with the admin's key would pass: the proof is what refuses it.
    let (waiting, k) = rogue_app_against_hub(CODE, &mut store, 3);
    let real = TableEntry { role: ROLE_ADMIN, x25519_pub: admin_pub, ed25519_pub: ADMIN_ED };
    let admin_hold = hold_key(&static_shared(&ADMIN_SECRET, &x25519_public(&HUB_SECRET)).unwrap(), &k.transcript);
    let msg = keys_message(&k, &real, &hold_proof(&admin_hold, b"app", &k.transcript, &real.bytes()));
    assert_eq!(hub_take_keys(waiting, &mut store, true, &msg).map(|(e, _)| e).ok(), Some(real));
}

// @verifies REQ-SIMFW-42#b
#[test]
fn a_hold_proof_made_over_another_entry_is_refused() {
    // App to hub: the admin holds its key, but its proof covers another signing key than the one it sends.
    let admin_pub = x25519_public(&ADMIN_SECRET);
    let mut store = Count(0);
    let (waiting, k) = rogue_app_against_hub(CODE, &mut store, 11);
    let sent = TableEntry { role: ROLE_ADMIN, x25519_pub: admin_pub, ed25519_pub: ADMIN_ED };
    let other = TableEntry { ed25519_pub: ATTACKER_ED, ..sent };
    let hold = hold_key(&static_shared(&ADMIN_SECRET, &x25519_public(&HUB_SECRET)).unwrap(), &k.transcript);
    let msg = keys_message(&k, &sent, &hold_proof(&hold, b"app", &k.transcript, &other.bytes()));
    assert_eq!(hub_take_keys(waiting, &mut store, true, &msg).err(), Some(Refusal::NotHolder));

    // Hub to app: the hub holds its key, but its proof covers another entry than the app's.
    let hub2 = [0x51; 32];
    let (app, start) = app_start(CODE, ROLE_ADMIN, &ADMIN_SECRET, &ADMIN_ED, &mut TestRng([12; 32], 0)).unwrap();
    let (k, hub_msg) = rogue(false, CODE, None, &start[2..], 13);
    let mut reply = header(KIND_REPLY, REPLY_LEN);
    reply.extend_from_slice(&hub_msg);
    reply.extend_from_slice(&proof(&k.proof, b"hub", &k.transcript));
    reply.extend_from_slice(&seal(&k.h2a, 0, KIND_REPLY, &k.transcript, &x25519_public(&hub2)));
    let (waiting, _) = app_reply(app, &reply).unwrap();
    let hold = hold_key(&static_shared(&hub2, &admin_pub).unwrap(), &k.transcript);
    let other = TableEntry { role: ROLE_USER, x25519_pub: admin_pub, ed25519_pub: [0; 32] };
    let mut answer = [0u8; 1 + PROOF_LEN];
    answer[1..].copy_from_slice(&hold_proof(&hold, b"hub", &k.transcript, &other.bytes()));
    let mut result = header(KIND_RESULT, RESULT_LEN);
    result.extend_from_slice(&seal(&k.h2a, 1, KIND_RESULT, &k.transcript, &answer));
    assert_eq!(app_result(waiting, &result), Err(Refusal::NotHolder));
}

// @verifies REQ-SIMFW-42#b
#[test]
fn a_hub_key_its_sender_does_not_hold_is_refused_by_the_app() {
    // A hub that knows the code sends another hub's public key. It cannot make the hold proof for it.
    let other_hub_pub = x25519_public(&[0x51; 32]);
    let (app, start) = app_start(CODE, ROLE_USER, &ADMIN_SECRET, &[0; 32], &mut TestRng([4; 32], 0)).unwrap();
    let (k, hub_msg) = rogue(false, CODE, None, &start[2..], 5);
    let mut reply = header(KIND_REPLY, REPLY_LEN);
    reply.extend_from_slice(&hub_msg);
    reply.extend_from_slice(&proof(&k.proof, b"hub", &k.transcript));
    reply.extend_from_slice(&seal(&k.h2a, 0, KIND_REPLY, &k.transcript, &other_hub_pub));
    let (waiting, keys) = app_reply(app, &reply).unwrap();
    let plain = open(&k.a2h, 0, KIND_KEYS, &k.transcript, &keys[2 + PROOF_LEN..]).unwrap();
    let entry: [u8; ENTRY_LEN] = plain[..ENTRY_LEN].try_into().unwrap();
    let own_hold = hold_key(&static_shared(&[0x52; 32], &key_at(&entry, 1)).unwrap(), &k.transcript);
    let mut answer = [0u8; 1 + PROOF_LEN];
    answer[1..].copy_from_slice(&hold_proof(&own_hold, b"hub", &k.transcript, &entry));
    let mut result = header(KIND_RESULT, RESULT_LEN);
    result.extend_from_slice(&seal(&k.h2a, 1, KIND_RESULT, &k.transcript, &answer));
    assert_eq!(app_result(waiting, &result), Err(Refusal::NotHolder));
}

// @verifies REQ-SIMFW-42#d
#[test]
fn a_low_order_key_is_refused_on_both_sides() {
    // u = 0 and u = 1 are points of small order: X25519 clamps every secret to a multiple of 8, so an exchange with either
    // gives all zero.
    let mut one = [0u8; 32];
    one[0] = 1;
    for low in [[0u8; 32], one] {
        // The app is sent one as the hub's key.
        let (app, start) = app_start(CODE, ROLE_USER, &ADMIN_SECRET, &[0; 32], &mut TestRng([6; 32], 0)).unwrap();
        let (k, hub_msg) = rogue(false, CODE, None, &start[2..], 7);
        let mut reply = header(KIND_REPLY, REPLY_LEN);
        reply.extend_from_slice(&hub_msg);
        reply.extend_from_slice(&proof(&k.proof, b"hub", &k.transcript));
        reply.extend_from_slice(&seal(&k.h2a, 0, KIND_REPLY, &k.transcript, &low));
        assert_eq!(app_reply(app, &reply).err(), Some(Refusal::ZeroKey));

        // The hub is sent one as the app's key.
        let mut store = Count(0);
        let (waiting, k) = rogue_app_against_hub(CODE, &mut store, 8);
        let entry = TableEntry { role: ROLE_USER, x25519_pub: low, ed25519_pub: [0; 32] };
        let msg = keys_message(&k, &entry, &[0; PROOF_LEN]);
        assert_eq!(hub_take_keys(waiting, &mut store, true, &msg).err(), Some(Refusal::ZeroKey));
    }
}

// @verifies REQ-SIMFW-42#a
#[test]
fn a_seal_cannot_be_moved_to_another_message_or_another_place_in_the_count() {
    let mut store = Count(0);
    let (app, start) = app_start(CODE, ROLE_USER, &ADMIN_SECRET, &[0; 32], &mut TestRng([9; 32], 0)).unwrap();
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng([10; 32], 0)).unwrap();
    let (app_waiting, keys) = app_reply(app, &reply).unwrap();
    let (_, answer) = hub_take_keys(waiting, &mut store, true, &keys).unwrap();
    let (h2a, t) = (answer.h2a.clone(), answer.transcript);
    let mut plain = [0u8; 1 + PROOF_LEN];
    plain[1..].copy_from_slice(&answer.hub_hold);
    for (count, kind) in [(0, KIND_RESULT), (1, KIND_REPLY), (2, KIND_RESULT)] {
        let mut result = header(KIND_RESULT, RESULT_LEN);
        result.extend_from_slice(&seal(&h2a, count, kind, &t, &plain));
        let waiting = AppAwaitingResult {
            h2a: app_waiting.h2a.clone(),
            transcript: app_waiting.transcript,
            hold: app_waiting.hold.clone(),
            entry: app_waiting.entry,
            hub_pub: app_waiting.hub_pub,
        };
        assert_eq!(app_result(waiting, &result), Err(Refusal::Tampered), "sealed at {count} as kind {kind}");
    }
    let mut right = header(KIND_RESULT, RESULT_LEN);
    right.extend_from_slice(&seal(&h2a, 1, KIND_RESULT, &t, &plain));
    let opened = app_result(app_waiting, &right).map(|p| p.hub_x25519_pub);
    assert_eq!(opened, Ok(x25519_public(&HUB_SECRET)), "and sealed where it belongs, it opens");
}

// @verifies REQ-SIMFW-42#b
#[test]
fn x25519_matches_the_rfc_7748_vectors() {
    // RFC 7748 §6.1: Alice's and Bob's key pairs and their shared secret.
    let hex = |s: &str| -> [u8; 32] { core::array::from_fn(|i| u8::from_str_radix(&s[2 * i..2 * i + 2], 16).unwrap()) };
    let a = hex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a");
    let b = hex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb");
    assert_eq!(x25519_public(&a), hex("8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a"));
    assert_eq!(x25519_public(&b), hex("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f"));
    let k = hex("4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
    assert_eq!(*static_shared(&a, &x25519_public(&b)).unwrap(), k);
    assert_eq!(*static_shared(&b, &x25519_public(&a)).unwrap(), k);
}

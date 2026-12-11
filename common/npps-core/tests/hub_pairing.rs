//! An app's pairing with the hub, stages 1 and 2 of the `OI-SIMFW-71` secure channel (`REQ-SIMFW-40` to `REQ-SIMFW-42`;
//! NP-SIM-FW-001 §38). The codes and keys are TEST values; the random source is a fixed sequence, so every run is the same.

use neurone_npps_core::hub_pairing::*;
use rand_core::{CryptoRng, RngCore};
use sha2::{Digest, Sha256};

/// A TEST random source: SHA-256 of a seed and a counter. Fixed, so a failure repeats.
struct TestRng {
    seed: [u8; 32],
    counter: u64,
}

impl TestRng {
    fn new(tag: u8) -> TestRng {
        TestRng { seed: [tag; 32], counter: 0 }
    }
}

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
            let block = Sha256::new().chain_update(self.seed).chain_update(self.counter.to_be_bytes()).finalize();
            self.counter += 1;
            chunk.copy_from_slice(&block[..chunk.len()]);
        }
    }
    fn try_fill_bytes(&mut self, dest: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(dest);
        Ok(())
    }
}

impl CryptoRng for TestRng {}

const CODE: &str = "2741-9036";
const HUB_KEY: [u8; KEY_LEN] = [0x11; KEY_LEN];
const APP_X: [u8; KEY_LEN] = [0x22; KEY_LEN];
const ADMIN_ED: [u8; KEY_LEN] = [0x33; KEY_LEN];

/// `np_pairing_status_t` (`firmware/hub_control/include/np_pairing_table.h`): the statuses these tests have the table give.
const NP_PAIRING_OK: u8 = 0;
const NP_PAIRING_ERR_INVALID_ARG: u8 = 1;
const NP_PAIRING_ERR_ADMIN_EXISTS: u8 = 4;

fn user() -> TableEntry {
    TableEntry { role: ROLE_USER, x25519_pub: APP_X, ed25519_pub: [0; KEY_LEN] }
}

fn admin() -> TableEntry {
    TableEntry { role: ROLE_ADMIN, x25519_pub: APP_X, ed25519_pub: ADMIN_ED }
}

/// One attempt, the app typing `app_code`, as far as it goes: the hub's guard after it, the entry the hub handed its table
/// (if any), the hub's key the app learned (if any), the status the app read (if any) and the refusal that ended it (if any).
/// The table is played by `table_status`, the status it gives whatever entry it is handed.
struct Attempt {
    guard: HubGuard,
    entry: Option<TableEntry>,
    hub_key: Option<[u8; KEY_LEN]>,
    status: Option<u8>,
    refusal: Option<Refusal>,
}

fn attempt(app_code: &str, guard: HubGuard, mine: &TableEntry, table_status: u8, tag: u8) -> Attempt {
    let (mut app_rng, mut hub_rng) = (TestRng::new(tag), TestRng::new(tag.wrapping_add(100)));
    let (app, start) = app_start(app_code, &mut app_rng).expect("a well-formed code");
    let (guard, waiting, reply) = match hub_reply(CODE, guard, true, &start, &HUB_KEY, &mut hub_rng) {
        Ok(r) => r,
        Err(e) => return Attempt { guard, entry: None, hub_key: None, status: None, refusal: Some(e) },
    };
    let (hub_key, app_waiting, keys) = match app_reply(app, &reply, mine) {
        Ok(r) => r,
        Err(e) => return Attempt { guard, entry: None, hub_key: None, status: None, refusal: Some(e) },
    };
    let (guard, taken) = hub_take_keys(waiting, guard, &keys);
    let (entry, answer) = match taken {
        Ok(r) => r,
        Err(e) => return Attempt { guard, entry: None, hub_key: Some(hub_key), status: None, refusal: Some(e) },
    };
    let status = app_result(app_waiting, &hub_result(answer, table_status)).expect("the hub's answer opens");
    Attempt { guard, entry: Some(entry), hub_key: Some(hub_key), status: Some(status), refusal: None }
}

// @verifies REQ-SIMFW-40#a REQ-SIMFW-42#a
#[test]
fn a_correct_code_pairs_and_each_side_learns_the_others_key() {
    let a = attempt(CODE, HubGuard::default(), &admin(), NP_PAIRING_OK, 1);
    assert_eq!(a.refusal, None);
    assert_eq!(a.hub_key, Some(HUB_KEY), "the app holds the hub's X25519 key, from inside the channel");
    assert_eq!(a.entry, Some(admin()), "the hub holds the admin's role, X25519 key and signing key, for its table");
    assert_eq!(a.status, Some(NP_PAIRING_OK), "and the app reads the table's answer");
    assert_eq!(a.guard.failures, 0, "a proved attempt is not a failure");
    let u = attempt("27419036", HubGuard::default(), &user(), NP_PAIRING_OK, 2);
    assert_eq!(u.entry, Some(user()), "a user, typed with no grouping");

    // Each message has the kind, the version and the length the wire states.
    let (mut app_rng, mut hub_rng) = (TestRng::new(3), TestRng::new(4));
    let (app, start) = app_start(CODE, &mut app_rng).unwrap();
    assert_eq!((start.len(), &start[..2]), (START_LEN, &[KIND_START, VERSION][..]));
    let (guard, waiting, reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut hub_rng).unwrap();
    assert_eq!((reply.len(), &reply[..2]), (REPLY_LEN, &[KIND_REPLY, VERSION][..]));
    let (_, app_waiting, keys) = app_reply(app, &reply, &user()).unwrap();
    assert_eq!((keys.len(), &keys[..2]), (KEYS_LEN, &[KIND_KEYS, VERSION][..]));
    let (_, taken) = hub_take_keys(waiting, guard, &keys);
    let result = hub_result(taken.unwrap().1, NP_PAIRING_OK);
    assert_eq!((result.len(), &result[..2]), (RESULT_LEN, &[KIND_RESULT, VERSION][..]));
    assert_eq!(app_result(app_waiting, &result), Ok(NP_PAIRING_OK));
}

// @verifies REQ-SIMFW-40#a,b
#[test]
fn a_wrong_code_is_found_on_the_app_first_and_nothing_is_paired() {
    let a = attempt("2741-9037", HubGuard::default(), &user(), NP_PAIRING_OK, 5);
    assert_eq!(a.refusal, Some(Refusal::WrongCode), "the app finds the hub's proof wrong");
    assert_eq!((a.entry, a.hub_key), (None, None), "and learns no key, and the hub takes none");
    assert_eq!(a.guard.failures, 1, "the attempt stays counted on the hub");
}

// @verifies REQ-SIMFW-40#b REQ-SIMFW-41#b
#[test]
fn the_hub_refuses_keys_without_a_proof_of_the_code() {
    // An app that ignores the hub's proof and sends keys under a guessed code: the hub checks the app's proof.
    let (mut app_rng, mut hub_rng) = (TestRng::new(6), TestRng::new(7));
    let (_, start) = app_start("0000-0001", &mut app_rng).unwrap();
    let (guard, waiting, _) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut hub_rng).unwrap();
    let mut forged = vec![KIND_KEYS, VERSION];
    forged.resize(KEYS_LEN, 0x5A);
    let (after, taken) = hub_take_keys(waiting, guard, &forged);
    assert_eq!(taken.err(), Some(Refusal::WrongCode));
    assert_eq!(after.failures, 1, "the failure stays counted");
}

// @verifies REQ-SIMFW-40#c
#[test]
fn the_code_is_never_on_the_wire_in_the_open() {
    let (mut app_rng, mut hub_rng) = (TestRng::new(8), TestRng::new(9));
    let (app, start) = app_start(CODE, &mut app_rng).unwrap();
    let (_, _, reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut hub_rng).unwrap();
    let (_, _, keys) = app_reply(app, &reply, &user()).unwrap();
    let digits = b"27419036";
    let hashed = Sha256::digest(digits);
    for (name, msg) in [("START", &start), ("REPLY", &reply), ("KEYS", &keys)] {
        assert!(!msg.windows(digits.len()).any(|w| w == digits), "{name} holds the code's digits");
        assert!(!msg.windows(4).any(|w| w == &hashed[..4]), "{name} holds the start of the code's SHA-256");
    }
    let mut other_rng = TestRng::new(10);
    let (_, start2) = app_start(CODE, &mut other_rng).unwrap();
    assert_ne!(start, start2, "two attempts with one code send different messages");
}

// @verifies REQ-SIMFW-40#d
#[test]
fn neither_side_takes_a_code_that_is_short_or_trivial() {
    let mut rng = TestRng::new(55);
    for bad in ["1234-567", "1234-567x", "123456789", "0000-0000", "999 99 999", "123-45-678", "876-54-321"] {
        assert_eq!(app_start(bad, &mut rng).err(), Some(Refusal::BadCode), "the app takes {bad}");
    }
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    assert_eq!(
        hub_reply("5555-5555", HubGuard::default(), true, &start, &HUB_KEY, &mut rng).err(),
        Some(Refusal::BadCode),
        "a hub given a trivial code pairs with nobody"
    );
    assert!(!trivial(b"12345679") && !trivial(b"27419036"), "a code near a trivial one is a code");
}

// @verifies REQ-SIMFW-41#a
#[test]
fn the_hub_answers_only_while_its_window_is_open() {
    let mut rng = TestRng::new(12);
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    let refused = hub_reply(CODE, HubGuard::default(), false, &start, &HUB_KEY, &mut rng);
    assert_eq!(refused.err(), Some(Refusal::WindowClosed));
}

// @verifies REQ-SIMFW-41#b
#[test]
fn every_attempt_counts_until_the_app_proves_the_code_and_the_limit_closes_pairing() {
    let mut guard = HubGuard::default();
    for i in 0..FAILURE_LIMIT {
        let a = attempt("3141-5926", guard, &user(), NP_PAIRING_OK, 20 + i as u8);
        assert_eq!(a.refusal, Some(Refusal::WrongCode));
        guard = a.guard;
    }
    assert_eq!(guard.failures, FAILURE_LIMIT, "each wrong attempt left one failure counted");
    let closed = attempt(CODE, guard, &user(), NP_PAIRING_OK, 40);
    assert_eq!(closed.refusal, Some(Refusal::LimitReached), "at the limit even the right code is refused");
    let reopened = attempt(CODE, HubGuard::reopened(), &user(), NP_PAIRING_OK, 41);
    assert_eq!(reopened.refusal, None, "the physical action reopens pairing");

    // An attempt abandoned after the hub's reply counts; one that proves the code does not, and clears nothing earlier.
    let mut rng = TestRng::new(42);
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    let (after_reply, _, _) = hub_reply(CODE, HubGuard { failures: 3 }, true, &start, &HUB_KEY, &mut rng).unwrap();
    assert_eq!(after_reply.failures, 4, "the hub counts the attempt before it sends its reply");
    let proved = attempt(CODE, HubGuard { failures: 3 }, &user(), NP_PAIRING_OK, 43);
    assert_eq!(proved.guard.failures, 3, "a proved attempt is not a failure, and earlier failures stay");
}

// @verifies REQ-SIMFW-41#c
#[test]
fn a_message_that_tests_nothing_is_refused_without_counting() {
    let mut rng = TestRng::new(50);
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    let mut short = start.clone();
    short.pop();
    let mut wrong_kind = start.clone();
    wrong_kind[0] = KIND_KEYS;
    let mut wrong_version = start.clone();
    wrong_version[1] = VERSION + 1;
    let mut wrong_side = start.clone();
    wrong_side[2] = 0x42; // SPAKE2's side byte: 'B', the hub's own side, where the app's is 'A'
    for bad in [short, wrong_kind, wrong_version, wrong_side, vec![]] {
        // A refusal returns no guard, so the hub persists nothing: the count it holds stands.
        let r = hub_reply(CODE, HubGuard::default(), true, &bad, &HUB_KEY, &mut rng);
        assert_eq!(r.err(), Some(Refusal::Malformed));
    }

    // After the hub's reply, a malformed KEYS stays counted: the reply already let its sender test one guess.
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    let (counted, waiting, _) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut rng).unwrap();
    let (after, taken) = hub_take_keys(waiting, counted, &[KIND_KEYS, VERSION, 0]);
    assert_eq!((taken.err(), after.failures), (Some(Refusal::Malformed), 1));
}

// @verifies REQ-SIMFW-42#a
#[test]
fn an_altered_or_moved_message_is_refused() {
    // The hub's sealed key, altered in flight: the proof checks, the seal does not open.
    let (mut a_rng, mut h_rng) = (TestRng::new(60), TestRng::new(61));
    let (app, start) = app_start(CODE, &mut a_rng).unwrap();
    let (_, _, mut reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut h_rng).unwrap();
    let last = reply.len() - 1;
    reply[last] ^= 0x01;
    assert_eq!(app_reply(app, &reply, &user()).err(), Some(Refusal::Tampered));

    // The app's sealed entry, altered in flight: the hub takes nothing, and the proved attempt is not a failure.
    let (mut a_rng, mut h_rng) = (TestRng::new(62), TestRng::new(63));
    let (app, start) = app_start(CODE, &mut a_rng).unwrap();
    let (guard, waiting, reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut h_rng).unwrap();
    let (_, _, mut keys) = app_reply(app, &reply, &user()).unwrap();
    keys[2 + 32 + 5] ^= 0x80;
    let (after, taken) = hub_take_keys(waiting, guard, &keys);
    assert_eq!((taken.err(), after.failures), (Some(Refusal::Tampered), 0));

    // An entry from one pairing replayed into another: another transcript, so the proof does not check.
    let (mut a_rng, mut h_rng) = (TestRng::new(64), TestRng::new(65));
    let (app, start) = app_start(CODE, &mut a_rng).unwrap();
    let (_, _, reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut h_rng).unwrap();
    let (_, _, old_keys) = app_reply(app, &reply, &user()).unwrap();
    let (mut a_rng, mut h_rng) = (TestRng::new(66), TestRng::new(67));
    let (_, start2) = app_start(CODE, &mut a_rng).unwrap();
    let (guard2, waiting2, _) = hub_reply(CODE, HubGuard::default(), true, &start2, &HUB_KEY, &mut h_rng).unwrap();
    let (_, taken) = hub_take_keys(waiting2, guard2, &old_keys);
    assert_eq!(taken.err(), Some(Refusal::WrongCode));

    // The hub's answer, altered in flight.
    let (mut a_rng, mut h_rng) = (TestRng::new(68), TestRng::new(69));
    let (app, start) = app_start(CODE, &mut a_rng).unwrap();
    let (guard, waiting, reply) = hub_reply(CODE, HubGuard::default(), true, &start, &HUB_KEY, &mut h_rng).unwrap();
    let (_, app_waiting, keys) = app_reply(app, &reply, &user()).unwrap();
    let (_, taken) = hub_take_keys(waiting, guard, &keys);
    let mut result = hub_result(taken.unwrap().1, NP_PAIRING_OK);
    result[2] ^= 0x01;
    assert_eq!(app_result(app_waiting, &result), Err(Refusal::Tampered));
}

// @verifies REQ-SIMFW-42#b
#[test]
fn the_entry_reaches_the_table_as_sent_and_the_tables_answer_reaches_the_app() {
    // Entries the table refuses (np_pairing_table.h): the hub decides none of it, hands each over as sent and answers with
    // the table's status.
    let refused = [
        TableEntry { role: ROLE_ADMIN, x25519_pub: APP_X, ed25519_pub: [0; KEY_LEN] }, // an admin with no signing key
        TableEntry { role: ROLE_USER, x25519_pub: APP_X, ed25519_pub: ADMIN_ED },      // a user with one
        TableEntry { role: 3, x25519_pub: APP_X, ed25519_pub: ADMIN_ED },              // a role the table does not have
        TableEntry { role: ROLE_USER, x25519_pub: [0; KEY_LEN], ed25519_pub: [0; KEY_LEN] }, // no key
    ];
    for (i, sent) in refused.iter().enumerate() {
        let a = attempt(CODE, HubGuard::default(), sent, NP_PAIRING_ERR_INVALID_ARG, 70 + i as u8);
        assert_eq!(a.entry, Some(*sent), "the table is handed the entry as the app sent it");
        assert_eq!(a.status, Some(NP_PAIRING_ERR_INVALID_ARG), "and the app reads the table's refusal");
        assert_eq!(a.guard.failures, 0, "the code was proved, so the attempt is not a failure");
    }
    let second_admin = attempt(CODE, HubGuard::default(), &admin(), NP_PAIRING_ERR_ADMIN_EXISTS, 80);
    assert_eq!(second_admin.status, Some(NP_PAIRING_ERR_ADMIN_EXISTS), "a second admin is told so");

    // What the hub passes np_pairing_add as the signing key: NULL (None) for an all-zero key, which the table takes from a
    // user and refuses from an admin; the key itself otherwise, which it takes from an admin and refuses from a user.
    assert_eq!(user().signing_key(), None);
    assert_eq!(admin().signing_key(), Some(&ADMIN_ED));
    assert_eq!(refused[0].signing_key(), None, "an admin with no key reaches the table with NULL, which it refuses");
    assert_eq!(refused[1].signing_key(), Some(&ADMIN_ED), "a user with a key reaches the table with it, which it refuses");
}

// @verifies REQ-SIMFW-42#c
#[test]
fn the_hub_never_offers_an_all_zero_key() {
    let mut rng = TestRng::new(90);
    let (_, start) = app_start(CODE, &mut rng).unwrap();
    assert_eq!(hub_reply(CODE, HubGuard::default(), true, &start, &[0; KEY_LEN], &mut rng).err(), Some(Refusal::ZeroKey));
}

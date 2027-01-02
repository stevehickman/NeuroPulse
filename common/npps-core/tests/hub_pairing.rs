//! An app's pairing with the hub, stages 1 and 2 of the `OI-SIMFW-71` secure channel (`REQ-SIMFW-40` to `REQ-SIMFW-42`;
//! NP-SIM-FW-001 §38), through its public API. The tests that need a peer that does not follow the module are in
//! `common/npps-channel/src/tests/hub_pairing.rs`. The codes and keys are TEST values; the random source is a fixed sequence, so every run is the
//! same.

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

/// The hub's store of the count, in memory: every value stored, in order, and whether reading or storing fails.
#[derive(Default)]
struct Store {
    stored: Vec<u32>,
    broken: bool,
    unreadable: bool,
}

impl Store {
    fn at(failures: u32) -> Store {
        Store { stored: vec![failures], ..Store::default() }
    }

    /// The count as stored now.
    fn count(&self) -> u32 {
        self.stored.last().copied().unwrap_or(0)
    }
}

impl AttemptStore for Store {
    fn failures(&self) -> Result<u32, StoreError> {
        if self.unreadable {
            Err(StoreError)
        } else {
            Ok(self.count())
        }
    }
    fn set_failures(&mut self, failures: u32) -> Result<(), StoreError> {
        if self.broken {
            return Err(StoreError);
        }
        self.stored.push(failures);
        Ok(())
    }
}

const CODE: &str = "2741-9036";
// TEST keys only.
const HUB_SECRET: [u8; KEY_LEN] = [0x11; KEY_LEN];
const APP_SECRET: [u8; KEY_LEN] = [0x22; KEY_LEN];
const ADMIN_ED: [u8; KEY_LEN] = [0x33; KEY_LEN];
const NO_ED: [u8; KEY_LEN] = [0; KEY_LEN];

/// `np_pairing_status_t` (`firmware/hub_control/include/np_pairing_table.h`): the refusals these tests have the table give.
const NP_PAIRING_ERR_INVALID_ARG: u8 = 1;
const NP_PAIRING_ERR_ADMIN_EXISTS: u8 = 4;

/// One attempt, the app typing `app_code` with `role` and `ed25519_pub`, as far as it goes: the entry the hub handed its
/// table (if any), what the app ended with (if anything), and the refusal that ended it (if any). The table is played by
/// `table_status`, the status it gives whatever entry it is handed.
struct Attempt {
    entry: Option<TableEntry>,
    paired: Option<Paired>,
    refusal: Option<Refusal>,
}

fn attempt(app_code: &str, store: &mut Store, role: u8, ed25519_pub: &[u8; KEY_LEN], table_status: u8, tag: u8) -> Attempt {
    let (mut app_rng, mut hub_rng) = (TestRng::new(tag), TestRng::new(tag.wrapping_add(100)));
    let (app, start) = app_start(app_code, role, &APP_SECRET, ed25519_pub, &mut app_rng).expect("a well-formed code and key");
    let (waiting, reply) = match hub_reply(CODE, store, true, &start, &HUB_SECRET, &mut hub_rng) {
        Ok(r) => r,
        Err(e) => return Attempt { entry: None, paired: None, refusal: Some(e) },
    };
    let (app_waiting, keys) = match app_reply(app, &reply) {
        Ok(r) => r,
        Err(e) => return Attempt { entry: None, paired: None, refusal: Some(e) },
    };
    let (entry, answer) = match hub_take_keys(waiting, store, true, &keys) {
        Ok(r) => r,
        Err(e) => return Attempt { entry: None, paired: None, refusal: Some(e) },
    };
    match app_result(app_waiting, &hub_result(answer, table_status)) {
        Ok(p) => Attempt { entry: Some(entry), paired: Some(p), refusal: None },
        Err(e) => Attempt { entry: Some(entry), paired: None, refusal: Some(e) },
    }
}

// @verifies REQ-SIMFW-40#a REQ-SIMFW-42#a,c
#[test]
fn a_correct_code_pairs_and_each_side_learns_the_others_key() {
    let mut store = Store::default();
    let a = attempt(CODE, &mut store, ROLE_ADMIN, &ADMIN_ED, STATUS_PAIRED, 1);
    assert_eq!(a.refusal, None);
    let admin = TableEntry { role: ROLE_ADMIN, x25519_pub: x25519_public(&APP_SECRET), ed25519_pub: ADMIN_ED };
    assert_eq!(a.entry, Some(admin), "the hub's table is handed the admin's role, X25519 key and signing key");
    assert_eq!(
        a.paired,
        Some(Paired { hub_x25519_pub: x25519_public(&HUB_SECRET) }),
        "the table took the entry, so the app holds the hub's X25519 key"
    );
    assert_eq!(store.count(), 0, "a proved attempt is not a failure");
    let u = attempt("27419036", &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 2);
    assert_eq!(u.entry.map(|e| e.role), Some(ROLE_USER), "a user, typed with no grouping");

    // Each message has the kind, the version and the length the wire states.
    let (mut app_rng, mut hub_rng) = (TestRng::new(3), TestRng::new(4));
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut app_rng).unwrap();
    assert_eq!((start.len(), &start[..2]), (START_LEN, &[KIND_START, VERSION][..]));
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut hub_rng).unwrap();
    assert_eq!((reply.len(), &reply[..2]), (REPLY_LEN, &[KIND_REPLY, VERSION][..]));
    let (app_waiting, keys) = app_reply(app, &reply).unwrap();
    assert_eq!((keys.len(), &keys[..2]), (KEYS_LEN, &[KIND_KEYS, VERSION][..]));
    let (_, answer) = hub_take_keys(waiting, &mut store, true, &keys).unwrap();
    let result = hub_result(answer, STATUS_PAIRED);
    assert_eq!((result.len(), &result[..2]), (RESULT_LEN, &[KIND_RESULT, VERSION][..]));
    assert_eq!(app_result(app_waiting, &result).map(|p| p.hub_x25519_pub), Ok(x25519_public(&HUB_SECRET)));
}

// @verifies REQ-SIMFW-40#a,b
#[test]
fn a_wrong_code_is_found_on_the_app_first_and_nothing_is_paired() {
    let mut store = Store::default();
    let a = attempt("2741-9037", &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 5);
    assert_eq!(a.refusal, Some(Refusal::WrongCode), "the app finds the hub's proof wrong");
    assert_eq!((a.entry, a.paired), (None, None), "and the hub takes no entry, and the app no key");
    assert_eq!(store.count(), 1, "the attempt stays counted on the hub");
}

// @verifies REQ-SIMFW-40#b REQ-SIMFW-41#b
#[test]
fn the_hub_refuses_keys_with_a_forged_proof() {
    // Keys sent with a proof that was not made from the shared key: the hub checks the app's proof before anything else.
    let mut store = Store::default();
    let (mut app_rng, mut hub_rng) = (TestRng::new(6), TestRng::new(7));
    let (_, start) = app_start("0000-0001", ROLE_USER, &APP_SECRET, &NO_ED, &mut app_rng).unwrap();
    let (waiting, _) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut hub_rng).unwrap();
    let mut forged = vec![KIND_KEYS, VERSION];
    forged.resize(KEYS_LEN, 0x5A);
    assert_eq!(hub_take_keys(waiting, &mut store, true, &forged).err(), Some(Refusal::WrongCode));
    assert_eq!(store.count(), 1, "the failure stays counted");
}

// @verifies REQ-SIMFW-40#c
#[test]
fn the_code_is_never_on_the_wire_in_the_open() {
    let mut store = Store::default();
    let (mut app_rng, mut hub_rng) = (TestRng::new(8), TestRng::new(9));
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut app_rng).unwrap();
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut hub_rng).unwrap();
    let (_, keys) = app_reply(app, &reply).unwrap();
    let (_, answer) = hub_take_keys(waiting, &mut store, true, &keys).unwrap();
    let result = hub_result(answer, STATUS_PAIRED);
    let digits = b"27419036";
    let hashed = Sha256::digest(digits);
    for (name, msg) in [("START", &start), ("REPLY", &reply), ("KEYS", &keys), ("RESULT", &result)] {
        assert!(!msg.windows(digits.len()).any(|w| w == digits), "{name} holds the code's digits");
        assert!(!msg.windows(4).any(|w| w == &hashed[..4]), "{name} holds the start of the code's SHA-256");
    }
    let (_, start2) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(10)).unwrap();
    assert_ne!(start, start2, "two attempts with one code send different messages");
}

// @verifies REQ-SIMFW-40#d
#[test]
fn neither_side_takes_a_code_that_is_short_or_trivial() {
    let mut rng = TestRng::new(55);
    for bad in ["1234-567", "1234-567x", "123456789", "0000-0000", "999 99 999", "123-45-678", "876-54-321"] {
        let refused = app_start(bad, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).err();
        assert_eq!(refused, Some(Refusal::BadCode), "the app takes {bad}");
    }
    let mut store = Store::default();
    let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
    assert_eq!(
        hub_reply("5555-5555", &mut store, true, &start, &HUB_SECRET, &mut rng).err(),
        Some(Refusal::BadCode),
        "a hub given a trivial code pairs with nobody"
    );
    assert_eq!(store.stored, Vec::<u32>::new(), "and counts nothing");
    assert!(!trivial(b"12345679") && !trivial(b"27419036"), "a code near a trivial one is a code");
}

// @verifies REQ-SIMFW-41#a
#[test]
fn the_hub_answers_and_takes_keys_only_while_its_window_is_open() {
    let mut store = Store::default();
    let mut rng = TestRng::new(12);
    let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
    let refused = hub_reply(CODE, &mut store, false, &start, &HUB_SECRET, &mut rng);
    assert_eq!(refused.err(), Some(Refusal::WindowClosed));
    assert_eq!(store.stored, Vec::<u32>::new(), "and counts nothing");

    // A window that closes between the hub's reply and the app's keys.
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(13)).unwrap();
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(14)).unwrap();
    let (_, keys) = app_reply(app, &reply).unwrap();
    let r = hub_take_keys(waiting, &mut store, false, &keys);
    assert_eq!((r.err(), store.count()), (Some(Refusal::WindowClosed), 1), "the keys are refused, and the attempt stays counted");
}

// @verifies REQ-SIMFW-41#b
#[test]
fn every_attempt_counts_until_the_code_is_proved_and_the_limit_closes_pairing() {
    let mut store = Store::default();
    for i in 0..FAILURE_LIMIT {
        let a = attempt("3141-5926", &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 20 + i as u8);
        assert_eq!(a.refusal, Some(Refusal::WrongCode));
    }
    assert_eq!(store.count(), FAILURE_LIMIT, "each wrong attempt left one failure counted");
    let closed = attempt(CODE, &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 140);
    assert_eq!(closed.refusal, Some(Refusal::LimitReached), "at the limit even the right code is refused");

    // An attempt abandoned after the hub's reply counts; one that proves the code resets the count (design §7).
    let mut store = Store::at(1);
    let mut rng = TestRng::new(42);
    let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
    let _ = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut rng).unwrap();
    assert_eq!(store.count(), 2, "the hub counts the attempt when it replies");
    let proved = attempt(CODE, &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 43);
    assert_eq!((proved.refusal, store.count()), (None, 0), "a proved attempt resets the count, as design §7 proposes");
}

// @verifies REQ-SIMFW-41#c
#[test]
fn a_message_that_tests_nothing_is_refused_without_counting() {
    let mut store = Store::default();
    let mut rng = TestRng::new(50);
    let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
    let mut short = start.clone();
    short.pop();
    let mut wrong_kind = start.clone();
    wrong_kind[0] = KIND_KEYS;
    let mut wrong_version = start.clone();
    wrong_version[1] = VERSION + 1;
    let mut wrong_side = start.clone();
    wrong_side[2] = 0x42; // SPAKE2's side byte: 'B', the hub's own side, where the app's is 'A'
    for bad in [short, wrong_kind, wrong_version, wrong_side, vec![]] {
        let r = hub_reply(CODE, &mut store, true, &bad, &HUB_SECRET, &mut rng);
        assert_eq!(r.err(), Some(Refusal::Malformed));
    }
    assert_eq!(store.stored, Vec::<u32>::new(), "none of them was counted");
    // A SPAKE2 message from the app's side whose point is not on the curve: tried on a store of its own each, because a
    // string that is a point makes a real attempt, which counts.
    let off_curve = (1u8..=255).find(|y| {
        let mut m = start.clone();
        m[3..].fill(*y);
        let mut fresh = Store::default();
        let r = hub_reply(CODE, &mut fresh, true, &m, &HUB_SECRET, &mut TestRng::new(51));
        matches!(r, Err(Refusal::Malformed)) && fresh.stored.is_empty()
    });
    assert!(off_curve.is_some(), "a point not on the curve is refused, and not counted");

    // After the hub's reply, a malformed KEYS stays counted: the reply already let its sender test one guess.
    let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
    let (waiting, _) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut rng).unwrap();
    let r = hub_take_keys(waiting, &mut store, true, &[KIND_KEYS, VERSION, 0]);
    assert_eq!((r.err(), store.count()), (Some(Refusal::Malformed), 1));
}

// @verifies REQ-SIMFW-41#d
#[test]
fn the_count_is_stored_before_the_reply_and_cannot_be_wound_back() {
    // A store that cannot keep the count, or cannot read it: no reply exists, so nothing goes out uncounted, and no count
    // is guessed.
    let broken = Store { stored: vec![2], broken: true, ..Store::default() };
    let unreadable = Store { stored: vec![2], unreadable: true, ..Store::default() };
    for mut store in [broken, unreadable] {
        let mut rng = TestRng::new(60);
        let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
        let refused = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut rng);
        assert_eq!(refused.err(), Some(Refusal::StoreFailed));
        assert_eq!(store.stored, vec![2], "and nothing was stored");
    }

    // Attempts that overlap: two held open (on USB-C, say) while others run (over BLE). Each changes the count only from the
    // value stored when it acts, so neither can put back a count it read when it started.
    let mut store = Store::at(1);
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(61)).unwrap();
    let (held, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(62)).unwrap();
    let (_, held_keys) = app_reply(app, &reply).unwrap();
    let (_, wrong_start) = app_start("1357-2468", ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(63)).unwrap();
    let (held_wrong, _) = hub_reply(CODE, &mut store, true, &wrong_start, &HUB_SECRET, &mut TestRng::new(64)).unwrap();
    for i in 0..FAILURE_LIMIT - 3 {
        let a = attempt("3141-5926", &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 70 + i as u8);
        assert_eq!(a.refusal, Some(Refusal::WrongCode));
    }
    assert_eq!(store.count(), FAILURE_LIMIT);
    let closed = attempt(CODE, &mut store, ROLE_USER, &NO_ED, STATUS_PAIRED, 190);
    assert_eq!(closed.refusal, Some(Refusal::LimitReached));
    // The held attempt with the wrong code ends without proving it, and writes nothing.
    let r = hub_take_keys(held_wrong, &mut store, true, &[KIND_KEYS, VERSION]);
    assert_eq!((r.err(), store.count()), (Some(Refusal::Malformed), FAILURE_LIMIT), "it winds nothing back");
    // The held attempt with the right code proves it, and the count resets (design §7), from no count read earlier.
    assert!(hub_take_keys(held, &mut store, true, &held_keys).is_ok());
    let expected: Vec<u32> = (1..=FAILURE_LIMIT).chain([0]).collect();
    assert_eq!(store.stored, expected, "each step changed the count from its stored value");
}

// @verifies REQ-SIMFW-42#a
#[test]
fn an_altered_or_replayed_message_is_refused() {
    // The hub's sealed key, altered in flight: the proof checks, the seal does not open.
    let mut store = Store::default();
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(100)).unwrap();
    let (_, mut reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(101)).unwrap();
    let last = reply.len() - 1;
    reply[last] ^= 0x01;
    assert_eq!(app_reply(app, &reply).err(), Some(Refusal::Tampered));

    // The app's sealed entry, altered in flight: the hub takes nothing, and the proved attempt is not a failure.
    let mut store = Store::default();
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(102)).unwrap();
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(103)).unwrap();
    let (_, mut keys) = app_reply(app, &reply).unwrap();
    keys[2 + 32 + 5] ^= 0x80;
    let r = hub_take_keys(waiting, &mut store, true, &keys);
    assert_eq!((r.err(), store.count()), (Some(Refusal::Tampered), 0));

    // An entry from one pairing replayed into another: another transcript, so its proof does not check.
    let mut store = Store::default();
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(104)).unwrap();
    let (_, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(105)).unwrap();
    let (_, old_keys) = app_reply(app, &reply).unwrap();
    let (_, start2) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(106)).unwrap();
    let (waiting2, _) = hub_reply(CODE, &mut store, true, &start2, &HUB_SECRET, &mut TestRng::new(107)).unwrap();
    assert_eq!(hub_take_keys(waiting2, &mut store, true, &old_keys).err(), Some(Refusal::WrongCode));

    // The hub's answer, altered in flight.
    let mut store = Store::default();
    let (app, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut TestRng::new(108)).unwrap();
    let (waiting, reply) = hub_reply(CODE, &mut store, true, &start, &HUB_SECRET, &mut TestRng::new(109)).unwrap();
    let (app_waiting, keys) = app_reply(app, &reply).unwrap();
    let (_, answer) = hub_take_keys(waiting, &mut store, true, &keys).unwrap();
    let mut result = hub_result(answer, STATUS_PAIRED);
    result[2] ^= 0x01;
    assert_eq!(app_result(app_waiting, &result), Err(Refusal::Tampered));
}

// @verifies REQ-SIMFW-42#c
#[test]
fn the_entry_reaches_the_table_as_sent_and_the_tables_answer_reaches_the_app() {
    // Entries the table refuses (np_pairing_table.h): the hub decides none of it, hands each over as sent and answers with
    // the table's status. (The table's own checks are tested by the hub's np_pairing_table_tests.)
    let refused = [
        (ROLE_ADMIN, NO_ED),   // an admin with no signing key
        (ROLE_USER, ADMIN_ED), // a user with one
        (3, ADMIN_ED),         // a role the table does not have
    ];
    for (i, (role, ed)) in refused.iter().enumerate() {
        let mut store = Store::default();
        let a = attempt(CODE, &mut store, *role, ed, NP_PAIRING_ERR_INVALID_ARG, 110 + i as u8);
        let sent = TableEntry { role: *role, x25519_pub: x25519_public(&APP_SECRET), ed25519_pub: *ed };
        assert_eq!(a.entry, Some(sent), "the table is handed the entry as the app sent it");
        assert_eq!(a.refusal, Some(Refusal::TableRefused(NP_PAIRING_ERR_INVALID_ARG)), "and the app reads the table's refusal");
        assert_eq!(a.paired, None, "and keeps nothing of the hub");
        assert_eq!(store.count(), 0, "the code was proved, so the count is reset");
    }
    let mut store = Store::default();
    let second_admin = attempt(CODE, &mut store, ROLE_ADMIN, &ADMIN_ED, NP_PAIRING_ERR_ADMIN_EXISTS, 120);
    assert_eq!(second_admin.refusal, Some(Refusal::TableRefused(NP_PAIRING_ERR_ADMIN_EXISTS)), "a second admin is told so");

    // What the hub passes np_pairing_add as the signing key: NULL (None) for an all-zero key, which the table takes from a
    // user and refuses from an admin; the key itself otherwise, which it takes from an admin and refuses from a user.
    let with = |role, ed| TableEntry { role, x25519_pub: x25519_public(&APP_SECRET), ed25519_pub: ed };
    assert_eq!(with(ROLE_USER, NO_ED).signing_key(), None);
    assert_eq!(with(ROLE_ADMIN, ADMIN_ED).signing_key(), Some(&ADMIN_ED));
    assert_eq!(with(ROLE_ADMIN, NO_ED).signing_key(), None, "an admin with no key reaches the table with NULL, which it refuses");
    assert_eq!(with(ROLE_USER, ADMIN_ED).signing_key(), Some(&ADMIN_ED), "a user with a key reaches the table with it, which it refuses");
}

// @verifies REQ-SIMFW-42#d
#[test]
fn neither_side_uses_a_secret_that_clamps_to_zero() {
    // An all-zero buffer, and buffers that differ from it only in the bits X25519's clamping clears or sets (RFC 7748 §5):
    // each makes the same key, from a secret never filled in.
    let mut unset = vec![[0u8; KEY_LEN]];
    for (at, bits) in [(0usize, 0x07u8), (31, 0x80), (31, 0x40), (31, 0xC0)] {
        let mut k = [0u8; KEY_LEN];
        k[at] = bits;
        unset.push(k);
    }
    let mut both = [0u8; KEY_LEN];
    both[0] = 0x05;
    both[31] = 0xC0;
    unset.push(both);
    let mut rng = TestRng::new(130);
    for secret in &unset {
        assert_eq!(x25519_public(secret), x25519_public(&[0; KEY_LEN]), "{secret:02x?} makes the all-zero buffer's key");
        let refused = app_start(CODE, ROLE_USER, secret, &NO_ED, &mut rng).err();
        assert_eq!(refused, Some(Refusal::ZeroKey), "an app whose secret is {secret:02x?}");
        let mut store = Store::default();
        let (_, start) = app_start(CODE, ROLE_USER, &APP_SECRET, &NO_ED, &mut rng).unwrap();
        let refused = hub_reply(CODE, &mut store, true, &start, secret, &mut rng).err();
        assert_eq!(refused, Some(Refusal::ZeroKey), "a hub whose secret is {secret:02x?}");
        assert_eq!(store.stored, Vec::<u32>::new(), "and counts nothing");
    }
    let mut past = [0u8; KEY_LEN];
    past[0] = 0x08;
    assert!(app_start(CODE, ROLE_USER, &past, &NO_ED, &mut rng).is_ok(), "one bit past the clamped ones makes another key");
}

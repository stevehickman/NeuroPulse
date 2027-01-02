//! A session between a paired app and the hub, both ends in one test, through the crate's public API (`REQ-SIMFW-43`,
//! `REQ-SIMFW-44`; NP-SIM-FW-001 §39). The tests that need the module's own parts are in `src/tests/hub_session.rs`. Keys
//! and codes are TEST values; the random source is a fixed sequence, so every run is the same.

use neurone_npps_channel::eeg_message::{self, Description, EegMessage, Site, Source, CHANNELS, DESCRIPTION_LEN};
use neurone_npps_channel::hub_pairing as pairing;
use neurone_npps_channel::hub_session::*;
use rand_core::{CryptoRng, RngCore};
use sha2::{Digest, Sha256};

/// A TEST random source: SHA-256 of a tag and a counter. Fixed, so a failure repeats.
struct TestRng(u8, u64);

impl RngCore for TestRng {
    fn next_u32(&mut self) -> u32 {
        rand_core::impls::next_u32_via_fill(self)
    }
    fn next_u64(&mut self) -> u64 {
        rand_core::impls::next_u64_via_fill(self)
    }
    fn fill_bytes(&mut self, dest: &mut [u8]) {
        for chunk in dest.chunks_mut(32) {
            let block = Sha256::new().chain_update([self.0]).chain_update(self.1.to_be_bytes()).finalize();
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

/// A TEST random source that fails, or that says it filled the buffer and did not.
struct Broken {
    says_so: bool,
}

impl RngCore for Broken {
    fn next_u32(&mut self) -> u32 {
        0
    }
    fn next_u64(&mut self) -> u64 {
        0
    }
    fn fill_bytes(&mut self, _: &mut [u8]) {}
    fn try_fill_bytes(&mut self, _: &mut [u8]) -> Result<(), rand_core::Error> {
        if self.says_so {
            Err(core::num::NonZeroU32::new(rand_core::Error::CUSTOM_START).unwrap().into())
        } else {
            Ok(())
        }
    }
}

impl CryptoRng for Broken {}

// TEST keys only.
const HUB: [u8; 32] = [0x11; 32];
const APP: [u8; 32] = [0x22; 32];
const OTHER: [u8; 32] = [0x33; 32];

fn public(secret: &[u8; 32]) -> [u8; 32] {
    pairing::x25519_public(secret)
}

fn paired_app(key: &[u8; 32]) -> bool {
    *key == public(&APP)
}

/// A session, both ends: (app, hub). `tag` changes every random byte.
fn session(tag: u8) -> (Session, Session) {
    let (app, start) = app_start(&APP, &public(&HUB), &mut TestRng(tag, 0)).unwrap();
    let (hub, answer) = hub_answer(&start, &HUB, paired_app, &mut TestRng(tag ^ 0x80, 0)).unwrap();
    let (app, confirm) = app_finish(app, &answer).unwrap();
    (app, hub.confirmed(&confirm).unwrap())
}

fn sealed(from: &mut Session, content: Content, plain: &[u8]) -> Vec<u8> {
    let mut wire = [0u8; MAX_SEALED_LEN];
    let n = from.seal(content, plain, &mut wire).unwrap();
    wire[..n].to_vec()
}

fn opened(to: &mut Session, wire: &[u8]) -> Result<(Opened, Vec<u8>), Refusal> {
    let mut plain = [0u8; MAX_SEALED_LEN];
    let o = to.open(wire, &mut plain)?;
    let n = if let What::Message(_, n) = o.what { n } else { 0 };
    assert!(plain[n..].iter().all(|b| *b == 0));
    Ok((o, plain[..n].to_vec()))
}

/// The whole channel in one run: the printed code pairs the two, the keys it exchanged start a session, EEG and commands
/// cross it with losses, and it ends.
// @verifies REQ-SIMFW-43#a REQ-SIMFW-44#a,c,e
#[test]
fn from_the_printed_code_to_the_end_of_a_session() {
    struct Store(u32);
    impl pairing::AttemptStore for Store {
        fn failures(&self) -> Result<u32, pairing::StoreError> {
            Ok(self.0)
        }
        fn set_failures(&mut self, n: u32) -> Result<(), pairing::StoreError> {
            self.0 = n;
            Ok(())
        }
    }
    let (code, mut store, no_key) = ("2741-9036", Store(0), [0u8; 32]);
    let (app, start) = pairing::app_start(code, pairing::ROLE_USER, &APP, &no_key, &mut TestRng(1, 0)).unwrap();
    let (hub, reply) = pairing::hub_reply(code, &mut store, true, &start, &HUB, &mut TestRng(2, 0)).unwrap();
    let (app, keys) = pairing::app_reply(app, &reply).unwrap();
    let (entry, hub) = pairing::hub_take_keys(hub, &mut store, true, &keys).unwrap();
    let hub_pub = pairing::app_result(app, &pairing::hub_result(hub, pairing::STATUS_PAIRED)).unwrap().hub_x25519_pub;

    let (app, start) = app_start(&APP, &hub_pub, &mut TestRng(3, 0)).unwrap();
    let (hub, answer) = hub_answer(&start, &HUB, |k| *k == entry.x25519_pub, &mut TestRng(4, 0)).unwrap();
    assert_eq!(hub.app(), &entry.x25519_pub);
    let (mut app, confirm) = app_finish(app, &answer).unwrap();
    let mut hub = hub.confirmed(&confirm).unwrap();

    let (o, plain) = opened(&mut hub, &sealed(&mut app, Content::Command, b"start")).unwrap();
    assert_eq!((o, &plain[..]), (Opened { what: What::Message(Content::Command, 5), missing: 0 }, &b"start"[..]));

    // 200 EEG messages of five samples; every seventh is lost on the way.
    let (mut lost, mut missing, mut next) = (0, 0, 0u32);
    for i in 0..200u32 {
        let samples: Vec<_> = (0..5).map(|s| [(i * 5 + s) as i32 - 500; CHANNELS]).collect();
        let mut plain = [0u8; 256];
        let n = eeg_message::write(i * 5, Source::TestSignal, None, &samples, &mut plain).unwrap();
        let wire = sealed(&mut hub, Content::Eeg, &plain[..n]);
        if i % 7 == 6 {
            lost += 1;
            continue;
        }
        let (o, plain) = opened(&mut app, &wire).unwrap();
        assert_eq!(o.what, What::Message(Content::Eeg, n));
        let m = EegMessage::read(&plain).unwrap();
        // The two counts agree about the loss: five samples a message.
        assert_eq!(u64::from(m.first - next), o.missing * 5);
        for (number, sample) in m.samples() {
            assert_eq!(sample, [number as i32 - 500; CHANNELS]);
            next = number + 1;
        }
        missing += o.missing;
    }
    assert_eq!((lost, missing), (28, 28));

    // The last message before the end is lost too, and the end says so.
    let _ = sealed(&mut hub, Content::Eeg, b"never arrives");
    assert_eq!(app.open(&hub.end().unwrap(), &mut []), Ok(Opened { what: What::End, missing: 1 }));
    assert!(app.has_ended() && hub.has_ended());
}

// @verifies REQ-SIMFW-43#b
#[test]
fn an_end_without_the_right_key_gets_no_session() {
    // An app the hub is not paired with proves its own key, and gets no answer.
    let (_, start) = app_start(&OTHER, &public(&HUB), &mut TestRng(1, 0)).unwrap();
    let mut asked = None;
    let r = hub_answer(&start, &HUB, |k| { asked = Some(*k); paired_app(k) }, &mut TestRng(2, 0));
    assert_eq!(r.err(), Some(Refusal::NotPaired));
    assert_eq!(asked, Some(public(&OTHER)));

    // A hub that does not hold the key the app was given can read nothing, and is refused if it answers anyway.
    let (app, start) = app_start(&APP, &public(&HUB), &mut TestRng(3, 0)).unwrap();
    assert_eq!(hub_answer(&start, &OTHER, |_| true, &mut TestRng(4, 0)).err(), Some(Refusal::NotPeer));
    let (_, own_start) = app_start(&APP, &public(&OTHER), &mut TestRng(5, 0)).unwrap();
    let (_, answer) = hub_answer(&own_start, &OTHER, |_| true, &mut TestRng(6, 0)).unwrap();
    assert_eq!(app_finish(app, &answer).err(), Some(Refusal::NotPeer));
}

// @verifies REQ-SIMFW-43#b
#[test]
fn a_changed_or_cut_session_start_is_refused() {
    // Every bit of the head, one bit of every byte after it, and the top bit of each public key sent in the open: X25519
    // ignores that one (RFC 7748 §5), so there it is the transcript, not the exchange, that refuses.
    let bits = |len: usize| (0..16).chain((2..len).map(|b| b * 8 + b % 8)).chain([(2 + 31) * 8 + 7]);
    let hub_pub = public(&HUB);
    let begin = || app_start(&APP, &hub_pub, &mut TestRng(1, 0)).unwrap();
    let (_, start) = begin();
    for bit in bits(START_LEN) {
        let mut m = start;
        m[bit / 8] ^= 1 << (bit % 8);
        let r = hub_answer(&m, &HUB, paired_app, &mut TestRng(2, 0));
        assert!(matches!(r.err(), Some(Refusal::NotPeer | Refusal::Malformed)), "bit {bit}");
    }
    let (_, answer) = hub_answer(&start, &HUB, paired_app, &mut TestRng(2, 0)).unwrap();
    for bit in bits(ANSWER_LEN) {
        let mut m = answer;
        m[bit / 8] ^= 1 << (bit % 8);
        assert!(matches!(app_finish(begin().0, &m).err(), Some(Refusal::NotPeer | Refusal::Malformed)), "bit {bit}");
    }
    for cut in 0..START_LEN {
        assert_eq!(hub_answer(&start[..cut], &HUB, paired_app, &mut TestRng(2, 0)).err(), Some(Refusal::Malformed));
    }
    for cut in 0..ANSWER_LEN {
        assert_eq!(app_finish(begin().0, &answer[..cut]).err(), Some(Refusal::Malformed));
    }
}

/// A recorded `START` gets an answer, because the hub cannot know that it is old. It gets no session, so nothing is sent,
/// and the session already running is untouched.
// @verifies REQ-SIMFW-43#c
#[test]
fn a_replayed_start_gets_no_session() {
    let (app, start) = app_start(&APP, &public(&HUB), &mut TestRng(1, 0)).unwrap();
    let (hub, answer) = hub_answer(&start, &HUB, paired_app, &mut TestRng(2, 0)).unwrap();
    let (mut app, confirm) = app_finish(app, &answer).unwrap();
    let mut hub = hub.confirmed(&confirm).unwrap();
    let command = sealed(&mut app, Content::Command, b"start");
    opened(&mut hub, &command).unwrap();

    let replay = || hub_answer(&start, &HUB, paired_app, &mut TestRng(9, 0)).unwrap().0;
    // Everything the attacker recorded, the old CONFIRM included, is under the old keys.
    assert_eq!(replay().confirmed(&confirm).err(), Some(Refusal::Tampered));
    assert_eq!(replay().confirmed(&command).err(), Some(Refusal::Malformed));
    assert_eq!(replay().confirmed(&[]).err(), Some(Refusal::Malformed));
    opened(&mut hub, &sealed(&mut app, Content::Command, b"stop")).unwrap();
}

// @verifies REQ-SIMFW-43#d
#[test]
fn no_session_starts_without_random_bytes_or_with_an_unfilled_key() {
    let hub_pub = public(&HUB);
    let (_, start) = app_start(&APP, &hub_pub, &mut TestRng(1, 0)).unwrap();
    for says_so in [true, false] {
        assert_eq!(app_start(&APP, &hub_pub, &mut Broken { says_so }).err(), Some(Refusal::NoRandom));
        assert_eq!(hub_answer(&start, &HUB, paired_app, &mut Broken { says_so }).err(), Some(Refusal::NoRandom));
    }
    assert_eq!(app_start(&[0; 32], &hub_pub, &mut TestRng(1, 0)).err(), Some(Refusal::ZeroKey));
    assert_eq!(hub_answer(&start, &[0; 32], paired_app, &mut TestRng(1, 0)).err(), Some(Refusal::ZeroKey));
}

/// Each session's keys are its own: the same two ends, new random bytes, and nothing of one opens in the other.
// @verifies REQ-SIMFW-43#a REQ-SIMFW-44#b
#[test]
fn a_message_of_another_session_or_the_other_direction_is_refused() {
    let (mut app, mut hub) = session(1);
    let (mut app2, mut hub2) = session(2);
    let from_hub = sealed(&mut hub, Content::Eeg, b"one");
    assert_eq!(opened(&mut app2, &from_hub), Err(Refusal::Tampered));
    // Sent back to its sender: the two directions have different keys.
    let _ = sealed(&mut hub, Content::Eeg, b"two");
    let third = sealed(&mut hub, Content::Eeg, b"three");
    assert_eq!(opened(&mut hub, &third), Err(Refusal::Tampered));
    assert_eq!(opened(&mut app, &from_hub).unwrap().1, b"one");
    opened(&mut hub2, &sealed(&mut app2, Content::Command, b"ok")).unwrap();
}

// @verifies REQ-SIMFW-44#b
#[test]
fn a_changed_or_cut_message_is_refused_and_the_session_goes_on() {
    let (mut app, mut hub) = session(1);
    let wire = sealed(&mut hub, Content::Eeg, b"a sample");
    for bit in 0..wire.len() * 8 {
        let mut m = wire.clone();
        m[bit / 8] ^= 1 << (bit % 8);
        // A changed number may look old, and a changed kind may be no kind; none opens.
        assert!(opened(&mut app, &m).is_err(), "bit {bit}");
    }
    // The kind is under the seal: an EEG message cannot be passed off as a command.
    let mut m = wire.clone();
    m[0] = KIND_COMMAND;
    assert_eq!(opened(&mut app, &m), Err(Refusal::Tampered));
    for cut in 0..wire.len() {
        assert!(opened(&mut app, &wire[..cut]).is_err(), "cut {cut}");
    }
    let mut longer = wire.clone();
    longer.push(0);
    assert_eq!(opened(&mut app, &longer), Err(Refusal::Tampered));
    // After all of them, the real one opens, and nothing counts as missing.
    assert_eq!(opened(&mut app, &wire).unwrap(), (Opened { what: What::Message(Content::Eeg, 8), missing: 0 }, b"a sample".to_vec()));
}

// @verifies REQ-SIMFW-44#b,c
#[test]
fn a_repeated_old_or_reordered_message_is_refused_and_a_missing_one_is_a_gap() {
    let (mut app, mut hub) = session(1);
    let wire: Vec<_> = (0..6u8).map(|i| sealed(&mut hub, Content::Eeg, &[i])).collect();
    assert_eq!(opened(&mut app, &wire[0]).unwrap().0.missing, 0);
    assert_eq!(opened(&mut app, &wire[0]), Err(Refusal::Old));
    assert_eq!(opened(&mut app, &wire[4]).unwrap(), (Opened { what: What::Message(Content::Eeg, 1), missing: 3 }, vec![4]));
    for late in &wire[..5] {
        assert_eq!(opened(&mut app, late), Err(Refusal::Old));
    }
    assert_eq!(opened(&mut app, &wire[5]).unwrap().0.missing, 0);
}

/// A forged number does not move the count: were it taken before the seal is checked, the real messages after it would all
/// be refused as old.
// @verifies REQ-SIMFW-44#d
#[test]
fn a_forged_number_does_not_make_the_receiver_skip_real_messages() {
    let (mut app, mut hub) = session(1);
    let real = sealed(&mut hub, Content::Eeg, b"real");
    for number in [1, 500, MESSAGE_LIMIT - 1, MESSAGE_LIMIT, u64::MAX] {
        let mut forged = real.clone();
        forged[2..HEAD_LEN].copy_from_slice(&number.to_be_bytes());
        assert!(opened(&mut app, &forged).is_err());
    }
    assert_eq!(opened(&mut app, &real).unwrap().0.missing, 0);
}

// @verifies REQ-SIMFW-44#e
#[test]
fn an_ended_session_seals_and_opens_nothing_and_only_an_end_ends_it() {
    let (mut app, mut hub) = session(1);
    let late = sealed(&mut app, Content::Command, b"late");
    // A forged END ends nothing.
    let mut forged = [0u8; END_LEN];
    forged[..2].copy_from_slice(&[KIND_END, VERSION]);
    assert_eq!(app.open(&forged, &mut []), Err(Refusal::Tampered));
    assert!(!app.has_ended());

    let end = hub.end().unwrap();
    assert_eq!(app.open(&end, &mut []), Ok(Opened { what: What::End, missing: 0 }));
    let mut out = [0u8; 64];
    for s in [&mut app, &mut hub] {
        assert!(s.has_ended());
        assert_eq!(s.seal(Content::Command, b"x", &mut out), Err(Refusal::Ended));
        assert_eq!(s.open(&late, &mut out), Err(Refusal::Ended));
        assert_eq!(s.end(), Err(Refusal::Ended));
    }
    assert_eq!(out, [0u8; 64]);
}

// @verifies REQ-SIMFW-44#a
#[test]
fn nothing_readable_is_on_the_wire_and_a_message_too_long_spends_no_number() {
    let (mut app, mut hub) = session(1);
    let words = b"the wearer's own signal, and nobody else's";
    let wire = sealed(&mut hub, Content::Eeg, words);
    assert_eq!(wire.len(), words.len() + SEAL_OVERHEAD);
    assert!(!wire.windows(4).any(|w| words.windows(4).any(|p| p == w)));
    let mut out = [0u8; MAX_SEALED_LEN + 8];
    assert_eq!(hub.seal(Content::Eeg, &[0; MAX_SEALED_LEN - SEAL_OVERHEAD + 1], &mut out), Err(Refusal::TooLong));
    assert_eq!(hub.seal(Content::Eeg, b"abc", &mut out[..SEAL_OVERHEAD + 2]), Err(Refusal::TooLong));
    assert_eq!(out, [0u8; MAX_SEALED_LEN + 8]);
    // A receiver whose buffer is too small has not taken the message, and may try again.
    assert_eq!(app.open(&wire, &mut out[..words.len() - 1]), Err(Refusal::TooLong));
    assert_eq!(opened(&mut app, &wire).unwrap().1, words);
    assert_eq!(opened(&mut app, &sealed(&mut hub, Content::Eeg, b"next")).unwrap().0.missing, 0);
}

/// Many short sessions over a link that drops, repeats, delays, changes, cuts and invents messages. Whatever it does, the
/// receiver takes only what was sent, in the order sent, at most once, and its count of what is missing is exact.
// @verifies REQ-SIMFW-44#b,c,d
#[test]
fn a_hostile_link_never_makes_the_receiver_take_what_was_not_sent_in_order() {
    let mut dice = TestRng(77, 0);
    let mut roll = |n: usize| dice.next_u32() as usize % n;
    let (mut taken_in_all, mut refused_in_all) = (0u64, 0u64);
    for tag in 0..40 {
        let (mut app, mut hub) = session(tag);
        let sent: Vec<Vec<u8>> = (0..60u8).map(|i| vec![i; 1 + roll(200)]).collect();
        let wire: Vec<Vec<u8>> = sent.iter().map(|p| sealed(&mut hub, Content::Eeg, p)).collect();
        let (mut taken, mut missing) = (Vec::<usize>::new(), 0);
        for at in 0..wire.len() {
            let mut arriving = Vec::new();
            match roll(8) {
                0 => {}
                1 => arriving.extend([wire[at].clone(), wire[at].clone()]),
                2 => arriving.extend([wire[roll(at + 1)].clone(), wire[at].clone()]),
                3 => {
                    let mut m = wire[at].clone();
                    let b = roll(m.len() * 8);
                    m[b / 8] ^= 1 << (b % 8);
                    arriving.extend([m, wire[at].clone()]);
                }
                4 => arriving.extend([wire[at][..roll(wire[at].len())].to_vec(), wire[at].clone()]),
                5 => arriving.push((0..roll(MAX_SEALED_LEN + 40)).map(|_| roll(256) as u8).collect()),
                6 if at + 1 < wire.len() => arriving.extend([wire[at + 1].clone(), wire[at].clone()]),
                _ => arriving.push(wire[at].clone()),
            }
            for m in arriving {
                match opened(&mut app, &m) {
                    Ok((o, plain)) => {
                        let which = plain[0] as usize;
                        assert_eq!(plain, sent[which]);
                        assert!(taken.last().is_none_or(|l| *l < which));
                        missing += o.missing;
                        assert_eq!(missing as usize + taken.len(), which);
                        taken.push(which);
                        taken_in_all += 1;
                    }
                    Err(_) => refused_in_all += 1,
                }
            }
        }
        let o = app.open(&hub.end().unwrap(), &mut []).unwrap();
        assert_eq!((missing + o.missing) as usize + taken.len(), sent.len());
    }
    assert!(taken_in_all > 1000 && refused_in_all > 500, "{taken_in_all} taken, {refused_in_all} refused");
}

/// The session's description crosses sealed, as a kind of its own that cannot be turned into another.
// @verifies REQ-SIMFW-46#a REQ-SIMFW-44#a,b
#[test]
fn a_description_crosses_sealed_and_cannot_pass_as_an_eeg_message() {
    let (mut app, mut hub) = session(77);
    let sites = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(|n| Site::new(n).unwrap());
    let said = Description::new(4_500_000, 24, 500, Site::new("FCz").unwrap(), sites).unwrap();
    let (mut wire, mut plain) = ([0u8; MAX_SEALED_LEN], [0u8; MAX_SEALED_LEN]);
    let n = hub.seal(Content::Description, &said.write(), &mut wire).unwrap();
    assert_eq!(n, 74);
    assert!(!wire[..n].windows(3).any(|w| w == b"FCz" || w == b"Fp1"));
    for kind in [KIND_EEG, KIND_COMMAND] {
        let mut other = wire;
        other[0] = kind;
        assert_eq!(app.open(&other[..n], &mut plain), Err(Refusal::Tampered));
    }
    let opened = app.open(&wire[..n], &mut plain).unwrap();
    assert_eq!(opened, Opened { what: What::Message(Content::Description, DESCRIPTION_LEN), missing: 0 });
    assert_eq!(Description::read(&plain[..DESCRIPTION_LEN]), Ok(said));
}

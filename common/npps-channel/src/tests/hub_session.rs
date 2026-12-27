//! The session's tests that need the module's own parts (`src/hub_session.rs`): the published Noise vector, the count at its
//! limit, and the keys' erasure. The tests through its public API are in `tests/hub_session.rs`. Keys are TEST values.

use super::*;
use std::vec::Vec;

/// A TEST random source: SHA-256 of a tag and a counter.
struct TestRng(u8, u64);

impl RngCore for TestRng {
    fn next_u32(&mut self) -> u32 {
        unimplemented!("the module asks for bytes")
    }
    fn next_u64(&mut self) -> u64 {
        unimplemented!("the module asks for bytes")
    }
    fn fill_bytes(&mut self, dest: &mut [u8]) {
        use sha2::Digest;
        for chunk in dest.chunks_mut(32) {
            let block = sha2::Sha256::new().chain_update([self.0]).chain_update(self.1.to_be_bytes()).finalize();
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

fn sessions() -> (Session, Session) {
    let (app_secret, hub_secret) = ([0x22; 32], [0x11; 32]);
    let hub_pub = crate::hub_pairing::x25519_public(&hub_secret);
    let (app, start) = app_start(&app_secret, &hub_pub, &mut TestRng(1, 0)).unwrap();
    let (hub, answer) = hub_answer(&start, &hub_secret, |_| true, &mut TestRng(2, 0)).unwrap();
    let (app, confirm) = app_finish(app, &answer).unwrap();
    (app, hub.confirmed(&confirm).unwrap())
}

fn unhex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

/// The published vector for this pattern and suite, through the same handshake type and key set-up the module uses.
// @verifies REQ-SIMFW-43#a
#[test]
fn the_handshake_reproduces_the_published_noise_vector() {
    let v: serde_json::Value = serde_json::from_str(include_str!("../../tests/data/noise_ik_25519_aesgcm_sha256.json")).unwrap();
    let bytes = |name: &str| unhex(v[name].as_str().unwrap());
    let key = |name: &str| -> [u8; 32] { bytes(name).try_into().unwrap() };
    let hub_pub = key("init_remote_static");
    assert_eq!(hub_pub, crate::hub_pairing::x25519_public(&key("resp_static")));
    let mut app = noise(&bytes("init_prologue"), &key("init_static"), &key("init_ephemeral"), Some(&hub_pub));
    let mut hub = noise(&bytes("resp_prologue"), &key("resp_static"), &key("resp_ephemeral"), None);
    assert_eq!(app.get_name().as_str(), v["protocol_name"].as_str().unwrap());

    let messages: Vec<(Vec<u8>, Vec<u8>)> = v["messages"]
        .as_array()
        .unwrap()
        .iter()
        .map(|m| (unhex(m["payload"].as_str().unwrap()), unhex(m["ciphertext"].as_str().unwrap())))
        .collect();
    let (mut wire, mut plain) = ([0u8; 256], [0u8; 256]);
    for (i, (payload, ciphertext)) in messages[..2].iter().enumerate() {
        let (from, to) = if i == 0 { (&mut app, &mut hub) } else { (&mut hub, &mut app) };
        let n = from.write_message(payload, &mut wire).unwrap();
        assert_eq!(&wire[..n], &ciphertext[..]);
        let n = to.read_message(&wire[..n], &mut plain).unwrap();
        assert_eq!(&plain[..n], &payload[..]);
    }
    assert_eq!(app.get_state().get_hash().as_slice(), &bytes("handshake_hash")[..]);

    // The vector's transport messages go one way then the other, with no associated data, as the specification has them.
    let (mut app, mut hub) = (Session::new(app).unwrap().keys.unwrap(), Session::new(hub).unwrap().keys.unwrap());
    for (i, (payload, ciphertext)) in messages[2..].iter().enumerate() {
        let (from, to) = if i % 2 == 0 { (&mut app, &mut hub) } else { (&mut hub, &mut app) };
        let mut wire = std::vec![0u8; ciphertext.len()];
        from.send.encrypt_with_ad(&[], payload, &mut wire).unwrap();
        assert_eq!(&wire, ciphertext);
        let mut plain = std::vec![0u8; payload.len()];
        to.receive.decrypt_with_ad(&[], &wire, &mut plain).unwrap();
        assert_eq!(&plain, payload);
    }
}

// @verifies REQ-SIMFW-44#f
#[test]
fn a_key_seals_no_more_than_its_limit_and_the_end_still_fits() {
    let (mut app, mut hub) = sessions();
    app.keys.as_mut().unwrap().send.set_nonce(MESSAGE_LIMIT - 2);
    let (mut wire, mut plain) = ([0u8; 64], [0u8; 64]);
    let n = app.seal(Content::Command, b"last", &mut wire).unwrap();
    assert!(hub.open(&wire[..n], &mut plain).is_ok());
    assert_eq!(app.seal(Content::Command, b"one more", &mut wire), Err(Refusal::Exhausted));
    assert_eq!(hub.open(&app.end().unwrap(), &mut []), Ok(Opened { what: What::End, missing: 0 }));

    // A number past the limit, sealed under the right key by a sender that ignores it.
    let (mut app, mut hub) = sessions();
    app.keys.as_mut().unwrap().send.set_nonce(MESSAGE_LIMIT);
    let n = app.seal_kind(KIND_EEG, b"past", &mut wire).unwrap();
    assert_eq!(hub.open(&wire[..n], &mut plain), Err(Refusal::Malformed));
}

/// The bytes a session occupies, read one at a time.
fn memory(s: &Session) -> Vec<u8> {
    let at = (s as *const Session).cast::<u8>();
    // SAFETY: every read is inside `s`, which is borrowed for the whole call; volatile, so the wipe is what is seen.
    (0..core::mem::size_of::<Session>()).map(|i| unsafe { at.add(i).read_volatile() }).collect()
}

// @verifies REQ-SIMFW-44#e
#[test]
fn ending_a_session_wipes_its_keys_on_both_sides() {
    let (app, hub) = sessions();
    let (mut app, mut hub) = (std::boxed::Box::new(app), std::boxed::Box::new(hub));
    let keys = app.keys.as_ref().unwrap();
    let secrets = [keys.send.clone().take().0, keys.receive.clone().take().0];
    let holds = |s: &Session| {
        let m = memory(s);
        secrets.iter().filter(|k| m.windows(32).any(|w| w == k.as_slice())).count()
    };
    assert_eq!((holds(&app), holds(&hub)), (2, 2));
    let end = app.end().unwrap();
    assert_eq!((holds(&app), holds(&hub)), (0, 2));
    hub.open(&end, &mut []).unwrap();
    assert_eq!(holds(&hub), 0);
}

/// What the module relies on `clatter` for: these types wipe themselves when dropped, so an abandoned handshake and a
/// session dropped without an end leave no key either.
// @verifies REQ-SIMFW-44#e
#[test]
fn the_librarys_key_types_wipe_themselves_when_dropped() {
    fn wipes<T: zeroize::ZeroizeOnDrop>() {}
    wipes::<CipherState<AesGcm>>();
    wipes::<clatter::symmetricstate::SymmetricState<AesGcm, Sha256>>();
    wipes::<KeyPair<[u8; KEY_LEN], SensitiveByteArray<[u8; KEY_LEN]>>>();
}

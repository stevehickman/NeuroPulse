//! A session between the app's end of the EEG kit's channel, as the bindings reach it, and the kit's end of the same crate.

use std::sync::{Mutex, MutexGuard};

use neurone_npps_core::api::migration_secret_json;
use neurone_npps_core::eeg_message::{Description, Site};
use neurone_npps_core::hub_pairing;
use neurone_npps_core::hub_session::{self, Content, Session, MAX_SEALED_LEN};
use rand_core::{CryptoRng, RngCore};
use serde_json::{json, Value};

pub const APP: [u8; 32] = [7; 32];
pub const HUB: [u8; 32] = [9; 32];

/// The core holds a few kits for the whole process, so the tests take turns.
pub fn turn() -> MutexGuard<'static, ()> {
    static TURN: Mutex<()> = Mutex::new(());
    TURN.lock().unwrap_or_else(|p| p.into_inner())
}

pub struct Bytes(pub u8);
impl RngCore for Bytes {
    fn next_u32(&mut self) -> u32 {
        rand_core::impls::next_u32_via_fill(self)
    }
    fn next_u64(&mut self) -> u64 {
        rand_core::impls::next_u64_via_fill(self)
    }
    fn fill_bytes(&mut self, out: &mut [u8]) {
        for b in out {
            self.0 = self.0.wrapping_mul(29).wrapping_add(41);
            *b = self.0;
        }
    }
    fn try_fill_bytes(&mut self, out: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(out);
        Ok(())
    }
}
impl CryptoRng for Bytes {}

pub fn ask(req: Value, secrets: &[(&str, &[u8])]) -> Result<Value, String> {
    ask_full(req, secrets).map(|(a, _)| a)
}

/// The answer, and the bytes beside it.
pub fn ask_full(mut req: Value, secrets: &[(&str, &[u8])]) -> Result<(Value, Vec<Vec<u8>>), String> {
    let mut framed = vec![];
    for (i, (field, bytes)) in secrets.iter().enumerate() {
        req[*field] = json!({ "$secret": i });
        framed.extend_from_slice(&(bytes.len() as u32).to_be_bytes());
        framed.extend_from_slice(bytes);
    }
    let (answer, beside) = migration_secret_json(&req.to_string(), &framed)?;
    let (mut rest, mut out) = (&beside[..], vec![]);
    while let Some((len, after)) = rest.split_first_chunk::<4>() {
        let (one, after) = after.split_at(u32::from_be_bytes(*len) as usize);
        out.push(one.to_vec());
        rest = after;
    }
    Ok((serde_json::from_str(&answer).unwrap(), out))
}

pub fn unhex(v: &Value) -> Vec<u8> {
    let s = v.as_str().unwrap();
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap()).collect()
}

pub fn random(n: usize) -> Vec<u8> {
    let mut out = vec![0; n];
    Bytes(3).fill_bytes(&mut out);
    out
}

pub fn description() -> Description {
    let site = |n: &str| Site::new(n).unwrap();
    Description::new(4_500_000, 24, 500, site("FCz"), ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(site)).unwrap()
}

/// A session between the app's end, by its handle, and the kit's.
pub fn session(contact: Value) -> (Value, Session) {
    let hub = hub_pairing::x25519_public(&HUB);
    let hub: String = hub.iter().map(|b| format!("{b:02x}")).collect();
    let started = ask(json!({ "op": "eegKitStart", "hub": hub, "mainsHz": 60, "contact": contact }), &[("secret", &APP), ("random", &random(32))]).unwrap();
    let app = hub_pairing::x25519_public(&APP);
    let (starting, answer) = hub_session::hub_answer(&unhex(&started["message"]), &HUB, |k| *k == app, &mut Bytes(5)).unwrap();
    let kit = started["kit"].clone();
    let confirmed = ask(json!({ "op": "eegKitAnswer", "kit": kit }), &[("message", &answer)]).unwrap();
    (kit, starting.confirmed(&unhex(&confirmed["message"])).unwrap())
}

pub fn sealed(s: &mut Session, content: Content, plain: &[u8]) -> Vec<u8> {
    let mut out = [0; MAX_SEALED_LEN];
    let n = s.seal(content, plain, &mut out).unwrap();
    out[..n].to_vec()
}

pub fn release(kit: &Value) {
    assert_eq!(ask(json!({ "op": "eegKitRelease", "kit": kit }), &[]).unwrap()["released"], true);
}

/// Seal `eeg`, or the kit's description, and open it as the app does.
#[allow(dead_code)]
pub fn sealed_message(kit: &Value, hub: &mut Session, eeg: Option<&[u8]>) -> Value {
    let message = match eeg {
        Some(plain) => sealed(hub, Content::Eeg, plain),
        None => sealed(hub, Content::Description, &description().write()),
    };
    ask(json!({ "op": "eegKitOpen", "kit": kit }), &[("message", &message)]).unwrap()
}

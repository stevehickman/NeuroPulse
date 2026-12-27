//! The app's end of the EEG kit's secure channel, through the one entry point every binding already has (`migration_secret_json`):
//! pairing with the printed code, the session, and its sealed messages, opened and turned into what a screen draws
//! (NP-SIM-FW-001 §40; `REQ-SIMFW-40` to `REQ-SIMFW-50`). The cryptography is `common/npps-channel`'s; this marshals.
//!
//! **PROTOTYPE GRADE** with that channel (`OI-SIMFW-84`).
//!
//! **There is no other way in.** An EEG message reaches a screen only by `eegKitOpen`, which opens a seal; no operation here takes
//! readings that were not sealed, and none seals or opens without a session both ends proved.
//!
//! **What passes here is the wearer's: UHDR** (User Health Data Record, `CLAUDE.md` §5.1). No refusal repeats a value it was given.
//!
//! | operation | arguments (secrets and radio messages beside the request, `{"$secret": n}`) | answer |
//! |-----------|------------------------------------------------------------------------------|--------|
//! | `eegKitPairStart` | `code`, `secret` (the app's X25519 key), `random` (96 bytes) | `{kit, message}` |
//! | `eegKitPairReply` | `kit`, `message` | `{ok, message}` |
//! | `eegKitPairResult` | `kit`, `message` | `{ok, hub}`: the kit's public key, which the app keeps |
//! | `eegKitStart` | `secret`, `hub`, `random` (32 bytes), `mainsHz` (50, 60 or null), `contact` (below, or null) | `{kit, message}` |
//! | `eegKitAnswer` | `kit`, `message` | `{ok, message}`: the session is open once the message is sent |
//! | `eegKitOpen` | `kit`, `message` | `{ok, missing, what}`, what is `description`, `eeg`, `command` or `end`; the first two have their content under that name |
//! | `eegKitEnd` | `kit` | `{message}`: the sealed end; the keys are wiped |
//! | `eegKitRelease` | `kit` | `{released}`: wiped without an end (the link dropped) |
//!
//! A step the other end's message fails answers `{"ok": false, "refusal": name}`, the channel's own name for it. A pairing or a
//! session start that is refused is over, and its `kit` is gone, but for `NotThisStep`, a message of another kind, which changes nothing; a message `eegKitOpen` refuses changes nothing. `kit` is a count that
//! is never reused.
//!
//! **The contact check** (`OI-SIMFW-89`; the choice made for the kit, not yet the principal's): the app judges, from the raw samples of
//! messages whose source is the contact check. `contact` is `{samplesPerCycle, beforeKohm, nanoamps, tolerance}`: the kit's current and the
//! resistor it passes, as built. With `null` nothing is judged. An `eeg` answer then has `contact`, a word for each channel
//! (`good`, `poor`, `off`, or null for not judged), each time a check is complete, and null otherwise. `overloaded`
//! is the channels past the amplifier's range in this message, without waiting for the window the checks judge.

use std::collections::BTreeMap;
use std::sync::Mutex;

use serde_json::{json, Value};

use crate::eeg::{contact_name, EegLive};
use crate::eeg_contact::{self, ContactLimits, ContactTone, Current, CYCLES};
use crate::eeg_message::{EegMessage, Source, CHANNELS};
use crate::hub_pairing::{self, AppAwaitingResult, AppStart, KEY_LEN, ROLE_USER};
use crate::hub_session::{self, AppStarting, Content, Session, What, MAX_SEALED_LEN};
use crate::link::Given;
use crate::migration::{hex, unhex};
use crate::secret_io::{secret, secret_text};

type R<T> = Result<T, String>;

/// How many pairings and sessions one app holds at once: the one in use, and the one that replaces it (`UC-481`).
const MOST: usize = 4;

struct Watching {
    live: EegLive,
    contact: Option<Contact>,
}

enum Kit {
    PairStarted(AppStart),
    PairAwaiting(Box<AppAwaitingResult>),
    Starting(Box<AppStarting>, Box<Watching>),
    Open(Box<Session>, Box<Watching>),
}

struct Table {
    next: u64,
    kits: BTreeMap<u64, Kit>,
}

static TABLE: Mutex<Table> = Mutex::new(Table { next: 1, kits: BTreeMap::new() });

fn table<T>(f: impl FnOnce(&mut Table) -> T) -> T {
    f(&mut TABLE.lock().unwrap_or_else(|poisoned| {
        let mut t = poisoned.into_inner();
        t.kits.clear();
        t
    }))
}

fn keep(kit: Kit) -> R<u64> {
    table(|t| {
        if t.kits.len() >= MOST {
            return Err("too_many_kits".into());
        }
        let n = t.next;
        t.next += 1;
        t.kits.insert(n, kit);
        Ok(n)
    })
}

/// Take a kit's state out while it is used, so a panic loses it and never leaves it half-changed.
fn take(req: &Value) -> R<(u64, Kit)> {
    let n = req["kit"].as_u64().ok_or("kit is required")?;
    table(|t| t.kits.remove(&n)).map(|k| (n, k)).ok_or_else(|| "unknown_kit".into())
}

fn put_back(n: u64, kit: Kit) {
    table(|t| t.kits.insert(n, kit));
}

/// A message of another kind than the one a step waits for: a reading still in the air when a new session starts, for one. It says
/// nothing about this step, so the step goes on waiting.
fn not_this_step() -> Value {
    json!({ "ok": false, "refusal": "NotThisStep" })
}

const WRONG_STEP: &str = "the kit is not at this step";

fn refused(why: impl std::fmt::Debug) -> Value {
    let name = format!("{why:?}");
    json!({ "ok": false, "refusal": name.split('(').next() })
}

/// Why a message that opened gives nothing to show: the channel vouches for who sent it, and not for what it says.
#[derive(Debug)]
enum NotShown {
    Description,
    NoDescription,
    Eeg,
}

fn key(bytes: &[u8], field: &str) -> R<zeroize::Zeroizing<[u8; KEY_LEN]>> {
    <[u8; KEY_LEN]>::try_from(bytes).map(zeroize::Zeroizing::new).map_err(|_| format!("{field} is 32 bytes"))
}

/// The contact check of one kit: its current, its resistor, and the check in progress on each channel.
struct Contact {
    samples_per_cycle: u16,
    before_kohm: f64,
    current: Current,
    running: Option<([ContactTone; CHANNELS], u64)>,
}

const BAD_CONTACT: &str = "the contact check's settings cannot work";

impl Contact {
    fn new(v: &Value) -> R<Option<Contact>> {
        if v.is_null() {
            return Ok(None);
        }
        let number = |k: &str| v[k].as_f64().ok_or(BAD_CONTACT);
        let current = Current::nominal(number("nanoamps")?, number("tolerance")?).map_err(|_| BAD_CONTACT)?;
        let samples_per_cycle = v["samplesPerCycle"].as_u64().and_then(|n| u16::try_from(n).ok()).unwrap_or(0);
        ContactTone::new(samples_per_cycle, CYCLES, 1.0).map_err(|_| BAD_CONTACT)?;
        let before_kohm = number("beforeKohm")?;
        if !(before_kohm >= 0.0 && before_kohm.is_finite()) {
            return Err(BAD_CONTACT.into());
        }
        Ok(Some(Contact { samples_per_cycle, before_kohm, current, running: None }))
    }

    /// Take the raw samples of a contact-check message; the words, when a check completes in it.
    fn take(&mut self, m: &EegMessage, live: &EegLive) -> R<Option<Value>> {
        let description = live.described().ok_or("no EEG description yet, so these readings have no scale")?;
        let mut words = None;
        for (number, readings) in m.samples() {
            let number = number as u64;
            let (mut tones, next) = match self.running.take() {
                // A gap, or a new check: the cycles no longer line up.
                Some((tones, next)) if next == number => (tones, next),
                _ => ([ContactTone::new(self.samples_per_cycle, CYCLES, live.overload_microvolts().unwrap_or(0.0)).map_err(|_| BAD_CONTACT)?; CHANNELS], number),
            };
            let mut full = false;
            for (tone, reading) in tones.iter_mut().zip(readings) {
                full = tone.push(description.microvolts(reading));
            }
            if full {
                let mut judged = Vec::with_capacity(CHANNELS);
                for tone in &tones {
                    let v = tone.voltage().ok_or(BAD_CONTACT)?;
                    judged.push(eeg_contact::judge(v, self.before_kohm, self.current, ContactLimits::DEMONSTRATOR).map_err(|_| BAD_CONTACT)?.map(contact_name));
                }
                words = Some(json!(judged));
            } else {
                self.running = Some((tones, next + 1));
            }
        }
        Ok(words)
    }
}

fn pair_start(req: &Value) -> R<Value> {
    let code = secret_text(req, "code", &[])?;
    let random = secret(req, "random", &[])?;
    let app = key(&secret(req, "secret", &[])?, "secret")?;
    // A user of the kit, not an admin: no signing key is sent, because this kit runs no protocol.
    match hub_pairing::app_start(&code, ROLE_USER, &app, &[0; KEY_LEN], &mut Given::new(&random)) {
        Ok((start, message)) => Ok(json!({ "ok": true, "kit": keep(Kit::PairStarted(start))?, "message": hex(&message) })),
        Err(why) => Ok(refused(why)),
    }
}

fn pair_reply(req: &Value) -> R<Value> {
    let message = secret(req, "message", &[])?;
    if message.first() != Some(&hub_pairing::KIND_REPLY) {
        return Ok(not_this_step());
    }
    let (n, Kit::PairStarted(start)) = take(req)? else { return Err(WRONG_STEP.into()) };
    Ok(match hub_pairing::app_reply(start, &message) {
        Ok((awaiting, keys)) => {
            put_back(n, Kit::PairAwaiting(Box::new(awaiting)));
            json!({ "ok": true, "message": hex(&keys) })
        }
        Err(why) => refused(why),
    })
}

fn pair_result(req: &Value) -> R<Value> {
    let message = secret(req, "message", &[])?;
    if message.first() != Some(&hub_pairing::KIND_RESULT) {
        return Ok(not_this_step());
    }
    let (_, Kit::PairAwaiting(awaiting)) = take(req)? else { return Err(WRONG_STEP.into()) };
    Ok(match hub_pairing::app_result(*awaiting, &message) {
        Ok(paired) => json!({ "ok": true, "hub": hex(&paired.hub_x25519_pub) }),
        Err(why) => refused(why),
    })
}

fn start(req: &Value) -> R<Value> {
    let app = key(&secret(req, "secret", &[])?, "secret")?;
    let random = secret(req, "random", &[])?;
    let hub = key(&unhex(req["hub"].as_str().ok_or("hub is required")?, "hub")?, "hub")?;
    let watching = Watching { live: EegLive::new(&json!({ "mainsHz": req["mainsHz"] }).to_string())?, contact: Contact::new(&req["contact"])? };
    Ok(match hub_session::app_start(&app, &hub, &mut Given::new(&random)) {
        Ok((starting, message)) => json!({ "ok": true, "kit": keep(Kit::Starting(Box::new(starting), Box::new(watching)))?, "message": hex(&message) }),
        Err(why) => refused(why),
    })
}

fn answer(req: &Value) -> R<Value> {
    let message = secret(req, "message", &[])?;
    if message.first() != Some(&hub_session::KIND_ANSWER) {
        return Ok(not_this_step());
    }
    let (n, Kit::Starting(starting, watching)) = take(req)? else { return Err(WRONG_STEP.into()) };
    Ok(match hub_session::app_finish(*starting, &message) {
        Ok((session, confirm)) => {
            put_back(n, Kit::Open(Box::new(session), watching));
            json!({ "ok": true, "message": hex(&confirm) })
        }
        Err(why) => refused(why),
    })
}

fn open(req: &Value) -> R<Value> {
    let message = secret(req, "message", &[])?;
    let (n, kit) = take(req)?;
    let Kit::Open(mut session, mut watching) = kit else {
        put_back(n, kit);
        return Err(WRONG_STEP.into());
    };
    let mut plain = zeroize::Zeroizing::new([0u8; MAX_SEALED_LEN]);
    let out = match session.open(&message, &mut *plain) {
        Err(why) => refused(why),
        // The keys are wiped at both ends, so there is nothing to put back.
        Ok(o) if o.what == What::End => return Ok(json!({ "ok": true, "missing": o.missing, "what": "end" })),
        Ok(o) => match o.what {
            What::Message(Content::Command, _) => json!({ "ok": true, "missing": o.missing, "what": "command" }),
            What::Message(Content::Description, len) => match watching.live.description_value(&plain[..len]) {
                Ok(d) => json!({ "ok": true, "missing": o.missing, "what": "description", "description": d }),
                Err(_) => refused(NotShown::Description),
            },
            What::Message(Content::Eeg, len) => match eeg(&mut watching, &plain[..len]) {
                Ok(e) => json!({ "ok": true, "missing": o.missing, "what": "eeg", "eeg": e }),
                Err(_) if !watching.live.has_description() => refused(NotShown::NoDescription),
                Err(_) => refused(NotShown::Eeg),
            },
            What::End => unreachable!("answered above"),
        },
    };
    put_back(n, Kit::Open(session, watching));
    Ok(out)
}

fn eeg(watching: &mut Watching, plain: &[u8]) -> R<Value> {
    let mut shown = watching.live.message_value(plain)?;
    let m = EegMessage::read(plain).map_err(|_| "not an EEG message")?;
    // In this message, without waiting for a whole window of the checks: an electrode that comes off is not drawn meanwhile.
    let (scale, most) = (watching.live.described().ok_or("no EEG description yet")?.microvolts(1), watching.live.overload_microvolts().ok_or("no EEG description yet")?);
    shown["overloaded"] = json!((0..CHANNELS).filter(|c| m.samples().any(|(_, r)| (r[*c] as f64 * scale).abs() >= most)).collect::<Vec<_>>());
    shown["contact"] = match &mut watching.contact {
        Some(contact) if m.source == Source::ContactCheck => contact.take(&m, &watching.live)?.unwrap_or(Value::Null),
        Some(contact) => {
            contact.running = None;
            Value::Null
        }
        None => Value::Null,
    };
    Ok(shown)
}

fn end(req: &Value) -> R<Value> {
    let (_, kit) = take(req)?;
    let Kit::Open(mut session, _) = kit else { return Err(WRONG_STEP.into()) };
    let message = session.end().map_err(|e| format!("{e:?}"))?;
    Ok(json!({ "message": hex(&message) }))
}

pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "eegKitPairStart" => pair_start(req),
        "eegKitPairReply" => pair_reply(req),
        "eegKitPairResult" => pair_result(req),
        "eegKitStart" => start(req),
        "eegKitAnswer" => answer(req),
        "eegKitOpen" => open(req),
        "eegKitEnd" => end(req),
        "eegKitRelease" => Ok(json!({ "released": take(req).is_ok() })),
        _ => return None,
    })
}

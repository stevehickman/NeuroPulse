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
//! | `eegKitStart` | `secret`, `hub`, `random` (32 bytes), `mainsHz` (50, 60 or null), `showing` (true for 1 to 30 Hz alone), `contact` (`{goodEnoughKohm, usableKohm}`, or null for the kit's own) | `{kit, message}` |
//! | `eegKitAnswer` | `kit`, `message` | `{ok, message}`: the session is open once the message is sent |
//! | `eegKitOpen` | `kit`, `message` | `{ok, missing, what}`, what is `description` (with `contact`, where the words change), `eeg` (each with its content under that name), `step`, `contact`, `status`, `stopped` (below) or `end`. `end` has `part`, the last of a recording under way, or null |
//! | `eegKitAsk` | `kit`, `ask` (`checkContact`, `electrodes`, `testSignal`, `storeZeros`, `recheck` or `stop`) | `{message}`: the request, sealed |
//! | `eegKitRecordStart` | `kit`, `simulated`, `day` (days from 1970-01-01) | `{ok}`: every EEG message opened from now on is kept, as the kit sealed it (`eeg_recording.rs`) |
//! | `eegKitRecordPart` | `kit`, `last` | `{part}`: what was kept since the part before, as bytes beside the answer, or null when nothing was. `last` ends the recording |
//! | `eegPlay` | `part`, `kit` (none for the first) | `{kit, …}`: a recording's next part, for a picture that says "recorded" |
//! | `eegKitEnd` | `kit` | `{message}`: the sealed end; the keys are wiped |
//! | `eegKitRelease` | `kit` | `{released}`: wiped without an end (the link dropped) |
//!
//! A step the other end's message fails answers `{"ok": false, "refusal": name}`, the channel's own name for it. A pairing or a
//! session start that is refused is over, and its `kit` is gone, but for `NotThisStep`, a message of another kind, which changes nothing; a message `eegKitOpen` refuses changes nothing. `kit` is a count that
//! is never reused.
//!
//! **What the kit says beside the EEG** (`common/npps-channel/src/kit_message.rs`). `step`: `place`, the electrode that carries the check's current
//! from now on. `contact`: `place`, `found`, a `{word, kohm}` (`goodEnough`, `usable`, `poor`, `off`) or null for not judged, and then
//! `why` (`noCurrent`, `noZero`, `belowZero`). `status`: `batteryLow`. `stopped`: `why`, the kit's own name for it. A `place` is a channel's index, then the
//! reference, then the bias. **The kit measures and the app judges** (`OI-SIMFW-89`): one electrode at a time, from the figures the kit
//! measured in that step, never from the EEG.
//!
//! In an `eeg` answer, `overloaded`
//! is the channels past the amplifier's range in this message, without waiting for the window the checks judge. `recording` is null, or
//! `{seconds, full, closed}`: `full` asks for `eegKitRecordPart`, and `closed` (`source` or `limit`) says that no more is kept.

use std::collections::BTreeMap;
use std::sync::Mutex;

use serde_json::{json, Value};

use crate::eeg::EegLive;
use crate::eeg_contact::{self, ContactLimits};
use crate::eeg_message::{EegMessage, CHANNELS};
use crate::eeg_recording::{self, found_json, Found, Playing, Recorder};
use crate::hub_pairing::{self, AppAwaitingResult, AppStart, KEY_LEN, ROLE_USER};
use crate::hub_session::{self, AppStarting, Content, Session, What, MAX_SEALED_LEN};
use crate::kit_message::{self, Ask, KitMessage, Place};
use crate::link::Given;
use crate::migration::{hex, unhex};
use crate::secret_io::{answer_secret, secret, secret_text};

type R<T> = Result<T, String>;

/// How many pairings and sessions one app holds at once: the one in use, and the one that replaces it (`UC-481`).
const MOST: usize = 4;

struct Watching {
    live: EegLive,
    limits: ContactLimits,
    /// What the last whole contact check found.
    found: [Found; CHANNELS],
    recorder: Option<Recorder>,
}

enum Kit {
    PairStarted(AppStart),
    PairAwaiting(Box<AppAwaitingResult>),
    Starting(Box<AppStarting>, Box<Watching>),
    Open(Box<Session>, Box<Watching>),
    /// A recording being shown again. No key and no kit.
    Playing(Box<Playing>),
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
    Command,
}

fn key(bytes: &[u8], field: &str) -> R<zeroize::Zeroizing<[u8; KEY_LEN]>> {
    <[u8; KEY_LEN]>::try_from(bytes).map(zeroize::Zeroizing::new).map_err(|_| format!("{field} is 32 bytes"))
}

/// Where the contact's words change: the kit's own, or the caller's.
fn limits(v: &Value) -> R<ContactLimits> {
    let d = ContactLimits::DEMONSTRATOR;
    let or = |k: &str, default: f64| if v[k].is_null() { Ok(default) } else { v[k].as_f64().ok_or("a contact limit is a number") };
    let l = ContactLimits { good_enough_kohm: or("goodEnoughKohm", d.good_enough_kohm)?, usable_kohm: or("usableKohm", d.usable_kohm)? };
    (l.good_enough_kohm > 0.0 && l.good_enough_kohm < l.usable_kohm).then_some(l).ok_or_else(|| "the contact limits cannot work".into())
}

/// What the kit says beside the EEG (`kit_message.rs`), as a screen needs it. The figures themselves stay here.
fn beside(watching: &mut Watching, plain: &[u8]) -> Option<Value> {
    Some(match KitMessage::read(plain).ok()? {
        KitMessage::Step(s) => {
            if s.driven.index() == 0 {
                // A check begins: what the one before found is about a net that may have been wetted or moved since.
                watching.found = [None; CHANNELS];
            }
            json!({ "what": "step", "place": s.driven.index() })
        }
        KitMessage::Reading(r) => {
            // Rounded up, so the number on the screen is never the better side of the word's limit.
            let found = eeg_contact::judge_reading(&r, watching.limits).ok()?.map(|j| (j.contact, j.kohm.map(|k| k.ceil().min(u16::MAX as f64 - 1.0) as u16)));
            if let Place::Channel(c) = r.place {
                watching.found[c as usize] = found;
            }
            let why = match found {
                Some(_) => None,
                None if !r.current_seen() => Some("noCurrent"),
                None if r.zero.is_none() => Some("noZero"),
                None => Some("belowZero"),
            };
            json!({ "what": "contact", "place": r.place.index(), "found": found_json(found), "why": why })
        }
        KitMessage::Status(s) => json!({ "what": "status", "batteryLow": s.battery_low }),
        KitMessage::Stopped(why) => json!({ "what": "stopped", "why": format!("{why:?}") }),
        // The kit asks for nothing.
        KitMessage::Ask(_) => return None,
    })
}

/// One request to the kit, sealed (`Ask`).
fn ask(req: &Value) -> R<Value> {
    let what = match req["ask"].as_str() {
        Some("checkContact") => Ask::CheckContact,
        Some("electrodes") => Ask::Electrodes,
        Some("testSignal") => Ask::TestSignal,
        Some("storeZeros") => Ask::StoreZeros,
        Some("stop") => Ask::Stop,
        Some("recheck") => Ask::Recheck,
        _ => return Err("not a request the kit knows".into()),
    };
    let (mut plain, mut out) = ([0; kit_message::MAX_LEN], [0; MAX_SEALED_LEN]);
    let len = KitMessage::Ask(what).write(&mut plain);
    let (n, mut kit) = take(req)?;
    let sealed = match &mut kit {
        Kit::Open(session, _) => session.seal(Content::Command, &plain[..len], &mut out).map_err(|e| format!("{e:?}")),
        _ => Err(WRONG_STEP.into()),
    };
    put_back(n, kit);
    Ok(json!({ "message": hex(&out[..sealed?]) }))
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
    let watching = Watching { live: EegLive::new(&json!({ "mainsHz": req["mainsHz"], "showing": req["showing"] }).to_string())?, limits: limits(&req["contact"])?, found: [None; CHANNELS], recorder: None };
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
        Ok(o) if o.what == What::End => {
            // A recording under way ends here too: its last part goes with the answer.
            let part = watching.recorder.as_mut().and_then(|r| r.part(true)).map(|p| answer_secret(&p)).transpose()?;
            return Ok(json!({ "ok": true, "missing": o.missing, "what": "end", "part": part }));
        }
        Ok(o) => match o.what {
            What::Message(Content::Command, len) => match beside(&mut watching, &plain[..len]) {
                Some(mut said) => {
                    (said["ok"], said["missing"]) = (json!(true), json!(o.missing));
                    said
                }
                None => refused(NotShown::Command),
            },
            What::Message(Content::Description, len) => match watching.live.description_value(&plain[..len]) {
                Ok(d) => {
                    let l = watching.limits;
                    json!({ "ok": true, "missing": o.missing, "what": "description", "description": d, "contact": { "goodEnoughKohm": l.good_enough_kohm, "usableKohm": l.usable_kohm } })
                }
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
    shown["recording"] = watching.recorder.as_mut().map_or(Value::Null, |r| {
        r.take(plain, &m);
        r.state()
    });
    Ok(shown)
}

fn record_start(req: &Value) -> R<Value> {
    let simulated = req["simulated"].as_bool().ok_or("simulated is required")?;
    let day = req["day"].as_i64().and_then(|d| i32::try_from(d).ok()).ok_or("day is required")?;
    let (n, mut kit) = take(req)?;
    let out = match &mut kit {
        Kit::Open(_, w) if w.recorder.is_some() => Err("a recording is under way".into()),
        Kit::Open(_, w) => Ok(match w.live.described() {
            Some(d) => {
                w.recorder = Some(Recorder::new(simulated, day, w.live.filter(), w.found, *d));
                json!({ "ok": true })
            }
            None => refused(NotShown::NoDescription),
        }),
        _ => Err(WRONG_STEP.into()),
    };
    put_back(n, kit);
    out
}

fn record_part(req: &Value) -> R<Value> {
    let last = req["last"].as_bool().ok_or("last is required")?;
    let (n, mut kit) = take(req)?;
    let out = match &mut kit {
        Kit::Open(_, w) => match &mut w.recorder {
            Some(r) => match r.part(last) {
                Some(bytes) => answer_secret(&bytes).map(|part| json!({ "part": part })),
                None => Ok(json!({ "part": null })),
            },
            None => Err("no recording is under way".into()),
        },
        _ => Err(WRONG_STEP.into()),
    };
    if let (true, Kit::Open(_, w)) = (last, &mut kit) {
        w.recorder = None;
    }
    put_back(n, kit);
    out
}

fn play(req: &Value) -> R<Value> {
    let part = secret(req, "part", &[])?;
    let (n, playing) = if req["kit"].is_null() {
        (None, None)
    } else {
        match take(req)? {
            (n, Kit::Playing(p)) => (Some(n), Some(p)),
            (n, kit) => {
                put_back(n, kit);
                return Err(WRONG_STEP.into());
            }
        }
    };
    let (playing, mut answer) = eeg_recording::play(playing, &part)?;
    answer["kit"] = json!(match n {
        Some(n) => {
            put_back(n, Kit::Playing(playing));
            n
        }
        None => keep(Kit::Playing(playing))?,
    });
    Ok(answer)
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
        "eegKitAsk" => ask(req),
        "eegKitRecordStart" => record_start(req),
        "eegKitRecordPart" => record_part(req),
        "eegPlay" => play(req),
        "eegKitEnd" => end(req),
        "eegKitRelease" => Ok(json!({ "released": take(req).is_ok() })),
        other => return eeg_recording::op(other, req),
    })
}

//! What the delivery service keeps, and nothing else (`NP-SW-PORTAL-API-001` §6a): the push channels of subscribed
//! devices; the requests it was given to publish, each with a sequence number, until their signed expiry day has passed
//! (ruled 2026-12-11); and, for each key id, the superseded notice with the highest count that verified, with a sequence
//! number (ruled 2026-11-26, `OI-PRIV-68` option B). A notice is never expired (ruled 2026-11-21). No user, no consent, no
//! study (of a request it reads only the expiry day), no address, no header, and no time of any call but one: the UTC
//! day each request and each notice was kept, which is what lets a device choose by age where it starts (ruled
//! 2026-12-11). A day is the finest time the store holds.
//!
//! **Durable, and kept apart.** With a directory the store survives a restart: `channels.json` and `notices.json` are
//! rewritten whole on each change (a temporary file synced and renamed over the old, so a reader or a crash never sees
//! half of one), and `requests.jsonl` is appended to and synced before a publish is answered, and rewritten whole when
//! expired requests are dropped. Channels are written in their sorted order, never the order they arrived, and carry no
//! time, so the store keeps no history of who subscribed when. The directory is this service's alone: never the research
//! store's, the SHDR fleet database's or the warranty database's. Rewriting a whole file per change costs time in
//! proportion to what is held, which suits a reference service and not a fleet of millions; a database behind the same
//! calls is the step after.
//!
//! **A notice is kept only once it has verified** ([`VerifiedNotice`] cannot be made any other way), and a store whose
//! files do not read back whole, or hold a notice that does not verify, is refused at start rather than served.

use crate::push::{Channel, Platform};
use neurone_npps_core::api::migration_json;
use serde_json::{json, Value};
use std::collections::{BTreeMap, BTreeSet};
use std::fs::{File, OpenOptions};
use std::io::{Read, Write};
use std::ops::Bound::{Excluded, Unbounded};
use std::os::unix::fs::OpenOptionsExt;
use std::path::{Path, PathBuf};
use std::sync::Mutex;

const CHANNELS: &str = "channels.json";
const NOTICES: &str = "notices.json";
const REQUESTS: &str = "requests.jsonl";

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// Lowercase hex of exactly `len` digits (an even number), decoded; `None` otherwise.
pub(crate) fn unhex(s: &str, len: usize) -> Option<Vec<u8>> {
    if s.len() != len || len % 2 != 0 || !s.bytes().all(|b| matches!(b, b'0'..=b'9' | b'a'..=b'f')) {
        return None;
    }
    (0..len).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).ok()).collect()
}

/// The number of a `YYYY-MM-DD` day, counted from 1970-01-01 on the Gregorian calendar, in UTC: the form a study
/// descriptor's days take (`NP-SW-PORTAL-API-001` §4a, "dates are UTC days"). `None` for anything else, a day that does
/// not exist (2026-02-29) included.
pub fn day_number(s: &str) -> Option<i64> {
    let b = s.as_bytes();
    if b.len() != 10 || b[4] != b'-' || b[7] != b'-' {
        return None;
    }
    let digits = |from: usize, to: usize| b[from..to].iter().try_fold(0i64, |n, &c| c.is_ascii_digit().then(|| n * 10 + i64::from(c - b'0')));
    let (y, m, d) = (digits(0, 4)?, digits(5, 7)?, digits(8, 10)?);
    let leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    let month_days = [31, if leap { 29 } else { 28 }, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
    if !(1..=12).contains(&m) || d < 1 || d > month_days[(m - 1) as usize] {
        return None;
    }
    // Days from the civil date (H. Hinnant, "chrono-Compatible Low-Level Date Algorithms"): the year counted from March.
    let y = if m <= 2 { y - 1 } else { y };
    let era = y.div_euclid(400);
    let year_of_era = y - era * 400;
    let day_of_year = (153 * ((m + 9) % 12) + 2) / 5 + d - 1;
    let day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
    Some(era * 146_097 + day_of_era - 719_468)
}

/// The expiry day of a published request: its `expiresOnDay`, the last day a device may act on the descriptor, which
/// the descriptor's signature covers (`NP-SW-PORTAL-API-001` §4a, `REQ-CONSENT-09` i). The request is a JSON object;
/// nothing else in it is read. `None` when it is not an object or the day is not a `YYYY-MM-DD` day.
pub fn expiry_day(body: &[u8]) -> Option<i64> {
    match serde_json::from_slice::<Value>(body).ok()? {
        Value::Object(o) => o.get("expiresOnDay").and_then(Value::as_str).and_then(day_number),
        _ => None,
    }
}

/// A superseded notice that the core's `supersededNoticeVerify` accepted: its key id is the SHA-256 of the public key
/// beside it and the signature is valid under the strict check (`SWR-MG-34` (c)), the same check every device runs. The
/// only way to make one is [`VerifiedNotice::check`], so the store cannot be handed a notice nobody verified.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct VerifiedNotice {
    key_id: String,
    public_key: [u8; 32],
    count: u64,
    signature: [u8; 64],
}

impl VerifiedNotice {
    /// Asks the core. Anything malformed or wrong is `None`, never an error.
    pub fn check(public_key_hex: &str, key_id: &str, count: u64, signature_hex: &str) -> Option<VerifiedNotice> {
        let public_key: [u8; 32] = unhex(public_key_hex, 64)?.try_into().ok()?;
        let signature: [u8; 64] = unhex(signature_hex, 128)?.try_into().ok()?;
        let request = json!({ "op": "supersededNoticeVerify", "publicKey": public_key_hex, "keyId": key_id, "count": count, "signature": signature_hex });
        let answer: Value = serde_json::from_str(&migration_json(&request.to_string()).ok()?).ok()?;
        (answer["ok"] == true).then(|| VerifiedNotice { key_id: key_id.to_string(), public_key, count, signature })
    }

    pub fn key_id(&self) -> &str {
        &self.key_id
    }

    pub fn count(&self) -> u64 {
        self.count
    }
}

/// A notice as kept: the verified notice, the sequence number it was given and the UTC day it was kept.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Notice {
    pub sequence: u64,
    pub day: i64,
    pub notice: VerifiedNotice,
}

impl Notice {
    /// As a fetch sends it (§6a call 3a): the sequence and the signed fields. The public key stays here: a device checks
    /// the signature against the key it already holds, never one the server hands it. The day stays here too.
    pub fn fetched(&self) -> Value {
        json!({ "sequence": self.sequence, "keyId": self.notice.key_id, "count": self.notice.count, "signature": hex(&self.notice.signature) })
    }

    fn stored(&self) -> Value {
        json!({
            "sequence": self.sequence, "day": self.day, "keyId": self.notice.key_id, "publicKey": hex(&self.notice.public_key),
            "count": self.notice.count, "signature": hex(&self.notice.signature),
        })
    }
}

/// A request as kept: the bytes it was published with, its sequence number, the UTC day it was kept and its expiry day.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Request {
    pub sequence: u64,
    pub day: i64,
    pub expires: i64,
    pub body: Vec<u8>,
}

impl Request {
    pub fn fetched(&self) -> Value {
        json!({ "sequence": self.sequence, "descriptor": hex(&self.body) })
    }

    fn stored(&self) -> String {
        format!("{}\n", json!({ "sequence": self.sequence, "day": self.day, "body": hex(&self.body) }))
    }
}

/// What putting a verified notice did.
#[derive(Debug, PartialEq, Eq)]
pub enum Put {
    /// Kept, with its new sequence number: no notice was held for its key id, or the one held had a lower count.
    Stored(u64),
    /// A notice with the same count is already held (the same notice sent again after a lost answer): its sequence number.
    AlreadyHeld(u64),
    /// A notice with a higher count is held. Nothing changed.
    NotHigher,
    /// The store holds its total and this is a key id it holds no notice for. Nothing changed, and nothing held was dropped.
    Full,
}

/// One fetch's worth: the latest sequence numbers and what follows each cursor, at most `limit` of each, in sequence order.
#[derive(Debug)]
pub struct Page {
    pub request_sequence: u64,
    pub notice_sequence: u64,
    pub requests: Vec<Request>,
    pub notices: Vec<Notice>,
}

#[derive(Default)]
struct State {
    channels: BTreeSet<Channel>,
    /// In sequence order, and so in day order: a day is never earlier than the one before it.
    requests: Vec<Request>,
    request_sequence: u64,
    /// The day of the latest request kept, which the next one's day may not be before, even after it expired.
    request_day: Option<i64>,
    notices: BTreeMap<String, Notice>,
    by_sequence: BTreeMap<u64, String>,
    notice_sequence: u64,
    notice_day: Option<i64>,
    /// The day expired requests were last dropped on, and whether the request log still holds some.
    pruned_on: Option<i64>,
    log_behind: bool,
}

pub struct Store {
    dir: Option<PathBuf>,
    state: Mutex<State>,
}

/// Writes `bytes` to `dir/name` whole: a temporary file, synced, renamed over the old one, and the directory synced so the
/// rename itself is on the disk. Readable by the service's own user only (the channels are stable device addresses).
fn write_whole(dir: &Path, name: &str, bytes: &[u8]) -> Result<(), String> {
    let path = dir.join(name);
    let tmp = dir.join(format!("{name}.tmp"));
    let mut f = OpenOptions::new().write(true).create(true).truncate(true).mode(0o600).open(&tmp).map_err(|e| format!("{}: {e}", tmp.display()))?;
    f.write_all(bytes).and_then(|_| f.sync_all()).map_err(|e| format!("{}: {e}", tmp.display()))?;
    std::fs::rename(&tmp, &path).map_err(|e| format!("{}: {e}", path.display()))?;
    File::open(dir).and_then(|d| d.sync_all()).map_err(|e| format!("{}: {e}", dir.display()))
}

fn read_if_present(path: &Path) -> Result<Option<Vec<u8>>, String> {
    match File::open(path) {
        Ok(mut f) => {
            let mut b = Vec::new();
            f.read_to_end(&mut b).map_err(|e| format!("{}: {e}", path.display()))?;
            Ok(Some(b))
        }
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(None),
        Err(e) => Err(format!("{}: {e}", path.display())),
    }
}

/// The day to keep something on: today, or the day of the one before it if the clock has gone back, so days never fall
/// in sequence order.
fn stamp(today: i64, before: Option<i64>) -> i64 {
    before.map_or(today, |b| b.max(today))
}

/// The first day inside a window of `age` days ending today: something kept on that day or after is no older than `age`.
fn first_day(today: i64, age: u64) -> i64 {
    today.saturating_sub(i64::try_from(age).unwrap_or(i64::MAX))
}

impl State {
    fn channels_file(&self) -> Vec<u8> {
        let list: Vec<Value> = self.channels.iter().map(|c| json!([c.platform().name(), c.token()])).collect();
        json!({ "v": 1, "channels": list }).to_string().into_bytes()
    }

    fn notices_file(&self) -> Vec<u8> {
        let list: Vec<Value> = self.notices.values().map(Notice::stored).collect();
        json!({ "v": 2, "sequence": self.notice_sequence, "day": self.notice_day, "notices": list }).to_string().into_bytes()
    }

    /// The request log as it is rewritten after expired requests are dropped: a first line carrying the latest sequence
    /// number and day, which a request no longer in the log may have been the last to take, then each request kept.
    fn requests_file(&self) -> Vec<u8> {
        let mut out = format!("{}\n", json!({ "latest": self.request_sequence, "day": self.request_day }));
        self.requests.iter().for_each(|r| out.push_str(&r.stored()));
        out.into_bytes()
    }

    fn latest(&self) -> (u64, u64) {
        (self.request_sequence, self.notice_sequence)
    }
}

impl Store {
    /// A store held in memory only: for tests, where a restart is not the point.
    pub fn memory() -> Store {
        Store { dir: None, state: Mutex::new(State::default()) }
    }

    /// The store in `dir`, which must exist and be the service's alone. Files that are absent are empty; files that do not
    /// read back whole, or hold a notice that does not verify, are an error, and the service does not start.
    pub fn open(dir: &Path) -> Result<Store, String> {
        let mut s = State::default();
        if let Some(b) = read_if_present(&dir.join(CHANNELS))? {
            let v: Value = serde_json::from_slice(&b).map_err(|e| format!("{CHANNELS}: {e}"))?;
            for c in v["channels"].as_array().ok_or(format!("{CHANNELS}: no channel list"))? {
                let ch = c[0].as_str().and_then(Platform::parse).zip(c[1].as_str()).and_then(|(p, t)| Channel::new(p, t));
                s.channels.insert(ch.ok_or(format!("{CHANNELS}: a channel does not read back"))?);
            }
        }
        if let Some(b) = read_if_present(&dir.join(NOTICES))? {
            let v: Value = serde_json::from_slice(&b).map_err(|e| format!("{NOTICES}: {e}"))?;
            if v["v"] != 2 {
                return Err(format!("{NOTICES}: not a file this service writes"));
            }
            s.notice_sequence = v["sequence"].as_u64().ok_or(format!("{NOTICES}: no sequence"))?;
            s.notice_day = v["day"].as_i64();
            for n in v["notices"].as_array().ok_or(format!("{NOTICES}: no notice list"))? {
                let (Some(seq), Some(day), Some(id), Some(key), Some(count), Some(sig)) =
                    (n["sequence"].as_u64(), n["day"].as_i64(), n["keyId"].as_str(), n["publicKey"].as_str(), n["count"].as_u64(), n["signature"].as_str())
                else {
                    return Err(format!("{NOTICES}: a notice does not read back"));
                };
                // Checked again as it is read: a file changed on the disk does not put an unverified notice in front of a device.
                let notice = VerifiedNotice::check(key, id, count, sig).ok_or(format!("{NOTICES}: a notice does not verify"))?;
                if seq == 0 || seq > s.notice_sequence || s.by_sequence.insert(seq, id.to_string()).is_some() || s.notices.contains_key(id) {
                    return Err(format!("{NOTICES}: a notice's sequence or key id is repeated or out of range"));
                }
                if s.notice_day.is_none_or(|latest| day > latest) {
                    return Err(format!("{NOTICES}: a notice's day is after the latest"));
                }
                s.notices.insert(id.to_string(), Notice { sequence: seq, day, notice });
            }
            // Days never fall in sequence order, so the first notice inside an age window starts the rest of it.
            let days: Vec<i64> = s.by_sequence.values().map(|id| s.notices[id].day).collect();
            if days.windows(2).any(|w| w[1] < w[0]) {
                return Err(format!("{NOTICES}: the days fall in sequence order"));
            }
        }
        let path = dir.join(REQUESTS);
        if let Some(b) = read_if_present(&path)? {
            // A line not ended by a newline is a write that never finished, so it was never answered or announced: cut off.
            let whole = b.iter().rposition(|&c| c == b'\n').map_or(0, |i| i + 1);
            if whole < b.len() {
                let f = OpenOptions::new().write(true).open(&path).map_err(|e| format!("{REQUESTS}: {e}"))?;
                f.set_len(whole as u64).and_then(|_| f.sync_all()).map_err(|e| format!("{REQUESTS}: {e}"))?;
            }
            for (i, line) in b[..whole].split(|&c| c == b'\n').filter(|l| !l.is_empty()).enumerate() {
                let v: Value = serde_json::from_slice(line).map_err(|e| format!("{REQUESTS}: {e}"))?;
                // The first line of a rewritten log: the latest sequence number and day, kept when the request that took
                // them expired, so the next request never reuses a number a device has already passed.
                if i == 0 && v.get("latest").is_some() {
                    s.request_sequence = v["latest"].as_u64().ok_or(format!("{REQUESTS}: the latest sequence does not read back"))?;
                    s.request_day = v["day"].as_i64();
                    continue;
                }
                let (Some(seq), Some(day), Some(body)) = (v["sequence"].as_u64(), v["day"].as_i64(), v["body"].as_str()) else {
                    return Err(format!("{REQUESTS}: a request does not read back"));
                };
                let body = unhex(body, body.len()).filter(|b| !b.is_empty()).ok_or(format!("{REQUESTS}: a request's body does not read back"))?;
                let expires = expiry_day(&body).ok_or(format!("{REQUESTS}: a request's expiry day does not read back"))?;
                if s.requests.last().is_some_and(|r| seq <= r.sequence || day < r.day) || seq == 0 {
                    return Err(format!("{REQUESTS}: the sequence numbers do not rise, or the days fall"));
                }
                s.request_sequence = s.request_sequence.max(seq);
                s.request_day = Some(s.request_day.map_or(day, |d| d.max(day)));
                s.requests.push(Request { sequence: seq, day, expires, body });
            }
        }
        // The request log exists from the start, so the first publish appends to a file whose name is already on the disk.
        OpenOptions::new().create(true).append(true).mode(0o600).open(&path).map_err(|e| format!("{REQUESTS}: {e}"))?;
        File::open(dir).and_then(|d| d.sync_all()).map_err(|e| format!("{}: {e}", dir.display()))?;
        Ok(Store { dir: Some(dir.to_path_buf()), state: Mutex::new(s) })
    }

    fn lock(&self) -> std::sync::MutexGuard<'_, State> {
        self.state.lock().unwrap_or_else(|p| p.into_inner())
    }

    /// The latest request and notice sequence numbers (0 before the first of each).
    pub fn latest(&self) -> (u64, u64) {
        self.lock().latest()
    }

    /// Keeps the channel (once, however often it is sent). Answers the latest sequence numbers.
    pub fn subscribe(&self, channel: Channel) -> Result<(u64, u64), String> {
        let mut s = self.lock();
        if s.channels.insert(channel.clone()) {
            if let Some(dir) = &self.dir {
                if let Err(e) = write_whole(dir, CHANNELS, &s.channels_file()) {
                    s.channels.remove(&channel);
                    return Err(e);
                }
            }
        }
        Ok(s.latest())
    }

    /// Removes the channels given that are held; nothing for one that is not.
    pub fn unsubscribe(&self, channels: &[Channel]) -> Result<(), String> {
        let mut s = self.lock();
        let removed: Vec<Channel> = channels.iter().filter(|c| s.channels.remove(c)).cloned().collect();
        if removed.is_empty() {
            return Ok(());
        }
        if let Some(dir) = &self.dir {
            if let Err(e) = write_whole(dir, CHANNELS, &s.channels_file()) {
                s.channels.extend(removed);
                return Err(e);
            }
        }
        Ok(())
    }

    pub fn channels(&self) -> Vec<Channel> {
        self.lock().channels.iter().cloned().collect()
    }

    /// Keeps a request's bytes with the next request sequence number, the day it is kept and its expiry day, on the disk
    /// before this returns.
    pub fn add_request(&self, body: &[u8], expires: i64, today: i64) -> Result<u64, String> {
        let mut s = self.lock();
        let seq = s.request_sequence.checked_add(1).ok_or("the request sequence cannot be raised")?;
        let request = Request { sequence: seq, day: stamp(today, s.request_day), expires, body: body.to_vec() };
        if let Some(dir) = &self.dir {
            let path = dir.join(REQUESTS);
            let mut f = OpenOptions::new().append(true).open(&path).map_err(|e| format!("{REQUESTS}: {e}"))?;
            f.write_all(request.stored().as_bytes()).and_then(|_| f.sync_all()).map_err(|e| format!("{REQUESTS}: {e}"))?;
        }
        s.request_sequence = seq;
        s.request_day = Some(request.day);
        s.requests.push(request);
        Ok(seq)
    }

    /// Drops every request whose expiry day is before `today`, from memory at once and from the request log, which is
    /// rewritten whole. Done once a day: a later call on the same day only retries a log that could not be rewritten.
    /// Answers how many were dropped. The sequence numbers go on from the latest, whatever was dropped.
    pub fn prune(&self, today: i64) -> Result<usize, String> {
        let mut s = self.lock();
        if s.pruned_on.is_some_and(|d| d >= today) && !s.log_behind {
            return Ok(0);
        }
        let before = s.requests.len();
        s.requests.retain(|r| r.expires >= today);
        let dropped = before - s.requests.len();
        s.log_behind |= dropped > 0;
        if s.log_behind {
            if let Some(dir) = &self.dir {
                write_whole(dir, REQUESTS, &s.requests_file())?;
            }
            s.log_behind = false;
        }
        s.pruned_on = Some(s.pruned_on.map_or(today, |d| d.max(today)));
        Ok(dropped)
    }

    /// Keeps a verified notice if it is the highest count for its key id, giving it the next notice sequence number and
    /// the day. A key id the store holds no notice for is refused once `max_notices` are held; one it holds is never
    /// dropped, and a higher count for a key id already held replaces its notice whatever the total.
    pub fn put_notice(&self, notice: VerifiedNotice, max_notices: usize, today: i64) -> Result<Put, String> {
        let mut s = self.lock();
        let previous = s.notices.get(&notice.key_id).cloned();
        match &previous {
            Some(held) if held.notice.count == notice.count => return Ok(Put::AlreadyHeld(held.sequence)),
            Some(held) if held.notice.count > notice.count => return Ok(Put::NotHigher),
            None if s.notices.len() >= max_notices => return Ok(Put::Full),
            _ => {}
        }
        let seq = s.notice_sequence.checked_add(1).ok_or("the notice sequence cannot be raised")?;
        let day = stamp(today, s.notice_day);
        let id = notice.key_id.clone();
        if let Some(held) = &previous {
            s.by_sequence.remove(&held.sequence);
        }
        s.by_sequence.insert(seq, id.clone());
        s.notices.insert(id.clone(), Notice { sequence: seq, day, notice });
        let before = (s.notice_sequence, s.notice_day);
        (s.notice_sequence, s.notice_day) = (seq, Some(day));
        if let Some(dir) = &self.dir {
            if let Err(e) = write_whole(dir, NOTICES, &s.notices_file()) {
                (s.notice_sequence, s.notice_day) = before;
                s.by_sequence.remove(&seq);
                match previous {
                    Some(held) => {
                        s.by_sequence.insert(held.sequence, id.clone());
                        s.notices.insert(id, held);
                    }
                    None => {
                        s.notices.remove(&id);
                    }
                }
                return Err(e);
            }
        }
        Ok(Put::Stored(seq))
    }

    /// What follows each cursor, at most `limit` of each, in sequence order, with the latest sequence numbers, all read at
    /// one moment.
    pub fn page(&self, request_cursor: u64, notice_cursor: u64, limit: usize) -> Page {
        let s = self.lock();
        let start = s.requests.partition_point(|r| r.sequence <= request_cursor);
        let requests = s.requests[start..].iter().take(limit).cloned().collect();
        let notices = s.by_sequence.range((Excluded(notice_cursor), Unbounded)).take(limit).map(|(_, id)| s.notices[id].clone()).collect();
        Page { request_sequence: s.request_sequence, notice_sequence: s.notice_sequence, requests, notices }
    }

    /// Where a device starts, for each kind: with an age, the cursor just before the first request (or notice) kept no
    /// more than that many days before `today`, so a fetch from it answers everything that recent and nothing older; with
    /// none, or when nothing is that recent, the latest sequence number, so it starts from now. Answers the two cursors.
    pub fn cursors(&self, request_age: Option<u64>, notice_age: Option<u64>, today: i64) -> (u64, u64) {
        let s = self.lock();
        let requests = request_age.map_or(s.request_sequence, |age| {
            let from = first_day(today, age);
            s.requests.iter().find(|r| r.day >= from).map_or(s.request_sequence, |r| r.sequence - 1)
        });
        let notices = notice_age.map_or(s.notice_sequence, |age| {
            let from = first_day(today, age);
            s.by_sequence.iter().find(|(_, id)| s.notices[*id].day >= from).map_or(s.notice_sequence, |(seq, _)| seq - 1)
        });
        (requests, notices)
    }

    /// How many notices are held (one per key id).
    pub fn notice_count(&self) -> usize {
        self.lock().notices.len()
    }
}

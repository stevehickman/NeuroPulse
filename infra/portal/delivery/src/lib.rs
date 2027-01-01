//! Delivery of study requests by subscription: the server half of `NP-SW-PORTAL-API-001` §6a (`OI-PRIV-68`, `OI-PRIV-69`;
//! `CLAUDE.md` §5.3, §6.3; `REQ-CONSENT-40` to `REQ-CONSENT-42`).
//!
//! **§6a is DRAFT.** This builds what the principal ruled on 2026-11-20, 2026-11-21 and 2026-11-26; the endpoint paths and
//! the JSON below are this service's reading, because §7 leaves them unspecified.
//!
//! **It filters nothing** (`CLAUDE.md` §6.3): every request it is given is announced to every subscribed channel, the same
//! wake to all, and a device decides on the device, against each of its users' consents, what to do with it. It keeps the
//! push channels, the requests and the verified notices ([`store`]), and nothing about any person.
//!
//! **Every device call arrives sealed, by way of a relay** (RFC 9458; ruled 2026-11-21, `OI-PRIV-69`): this service is
//! the Oblivious HTTP gateway for its own calls. It opens the request with the shared core (`ohttp.rs`, `CLAUDE.md` §22),
//! answers it, and seals the answer, so it sees the relay's address and never the device's. No route answers a device
//! call in the clear. The relay must be run by a party other than the one that runs this service and keep no log, as for
//! the fleet (`NP-INFRA-001` §3.3b); nothing here can check that.
//!
//! **Three gateway routes, one for each limit the relay may set** (ruled 2026-12-11, the principal, questions 3 and 4 of PR
//! #1396): `supersede` is answered only inside a request posted to `POST /gateway/supersede`, `subscribe` and `unsubscribe`
//! only inside one posted to `POST /gateway/subscribe`, and `cursors` and `fetch` only inside one posted to `POST /gateway`.
//! A route answers only its own calls, so the relay's per-address limits on notices (ruled 2026-11-21) and on
//! subscriptions can each be set on one route and cannot be passed by sealing the call into another ([`Route`]).
//!
//! | Sealed request (`message/ohttp-req`) | Body (JSON) | Answer (JSON, sealed) |
//! |---------|------|--------|
//! | `POST /v1/subscribe` (in `/gateway/subscribe` only) | `platform` (`apns`, `fcm`), `token` | `{"result":"subscribed","requestSequence","noticeSequence"}` |
//! | `POST /v1/unsubscribe` (in `/gateway/subscribe` only) | `platform`, `token` | `{"result":"unsubscribed"}`, whether or not it was subscribed |
//! | `POST /v1/cursors` (in `/gateway`) | `requestMaxAgeDays`, `noticeMaxAgeDays`, each optional | `{"requestCursor","noticeCursor","requestSequence","noticeSequence"}` |
//! | `POST /v1/fetch` (in `/gateway`) | `requestCursor`, `noticeCursor` | `{"requestSequence","noticeSequence","requests":[{"sequence","descriptor"}],"notices":[{"sequence","keyId","count","signature"}]}` |
//! | `POST /v1/supersede` (in `/gateway/supersede` only) | `publicKey`, `keyId`, `count`, `signature` | `{"result":"stored","sequence"}`, `{"result":"not_higher"}`, or a refusal |
//!
//! A refusal is `{"refusal": <code>}` (with `"field"` for `malformed`): `malformed` (400), `not_verified` (403),
//! `not_found` (404), `method` (405), `too_large` (413), `content_type` (415), `route` (421, a call sealed into a gateway
//! route not its own), `expired` (422, publish only), `full` and `unavailable` (503). **Every answer is padded with spaces to
//! a multiple of the request's padding bucket** (the core's `PAD_TO`), so its length tells the relay no more than a
//! request's does. `descriptor` and `signature` are hex.
//!
//! **Where a device starts is its choice, by age** (ruled 2026-12-11, the principal): `cursors` answers, for each kind it
//! is given an age for, the cursor just before the first request or notice kept no more than that many days ago, and the
//! latest sequence number for a kind it is given none for. It carries nothing that names the device, so the choice is not
//! tied to a channel. A device that holds people's keys chooses its notice age from how old the counts it holds are, never
//! less: a notice it starts after can leave it current for a person who has moved (`SWR-MG-35`); the service cannot check
//! that, and does not try.
//!
//! | Plain route | |
//! |---|---|
//! | `GET /ohttp-keys` (public listener) | `200 application/ohttp-keys`: the key configuration, length-prefixed |
//! | `POST /v1/requests` (publish listener) | the signed descriptor as a JSON object, `application/json`, of which the service reads only `expiresOnDay`; `{"result":"published","sequence"}`, `422 {"refusal":"expired"}` when that day has passed, or `503 {"refusal":"no_push"}` with no push sender |
//! | `GET /healthz` (both) | `200` |
//!
//! **A request is kept until its signed expiry day has passed, then dropped** (ruled 2026-12-11, the principal): the
//! service reads the descriptor's `expiresOnDay`, the last day a device may act on it, which its signature covers
//! (`NP-SW-PORTAL-API-001` §4a), and drops the request from the store and from every answer on the first UTC day after it.
//! It cannot check the signature (no key exists, `OI-CONSENT-07`); a descriptor whose expiry day was changed after it was
//! signed is refused by every device, so the day the service reads decides only how long it keeps the bytes.
//!
//! **The publish listener is NeurOne's, never a device's.** It is a second address, reached from the study-review side
//! only: whoever reaches it can wake every subscribed device, although a request nobody signed is refused on every device
//! (`OI-CONSENT-07`).
//!
//! **What it logs:** nothing per request. Counts only.

pub mod push;
pub mod store;

use neurone_npps_core::api::migration_secret_json;
use neurone_npps_core::ohttp::PAD_TO;
use push::{Channel, Platform, Push, Sent, Wake};
use serde_json::{json, Map, Value};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpListener, TcpStream};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Condvar, Mutex};
use std::thread;
use std::time::Duration;
use store::{Put, Store, VerifiedNotice};

/// The largest header and body a connection may send: the fleet gateway's (`UC-340`, after `UC-097`).
const MAX_HEAD: usize = 8 * 1024;
pub const MAX_BODY: usize = 1024 * 1024;
/// How long a connection has to send its request and take its answer: the fleet gateway's (`UC-340`).
const TIMEOUT: Duration = Duration::from_secs(10);

/// The largest body a sealed device call may carry: one padding bucket of the sealed request (the core's [`PAD_TO`],
/// `UC-097`). Each of the four calls is far smaller, so a longer body is none of them.
pub const MAX_CALL_BODY: usize = PAD_TO;

/// The three gateway routes a relay posts sealed requests to, one for each per-address limit the relay may set (ruled
/// 2026-12-11): `POST /gateway/supersede` for `supersede`, `POST /gateway/subscribe` for `subscribe` and `unsubscribe`,
/// and `POST /gateway` for `cursors` and `fetch`. Each call has exactly one route, and a route answers only its own calls.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Route {
    General,
    Supersede,
    Subscribe,
}

impl Route {
    /// Every route, in the order of the table above.
    pub const ALL: [Route; 3] = [Route::General, Route::Supersede, Route::Subscribe];

    /// The route a device call is answered on, or `None` for a path that is no device call.
    pub fn of(call: &str) -> Option<Route> {
        match call {
            "/v1/supersede" => Some(Route::Supersede),
            "/v1/subscribe" | "/v1/unsubscribe" => Some(Route::Subscribe),
            "/v1/cursors" | "/v1/fetch" => Some(Route::General),
            _ => None,
        }
    }

    /// The path on the public listener that a relay posts this route's sealed requests to.
    pub fn path(self) -> &'static str {
        match self {
            Route::General => "/gateway",
            Route::Supersede => "/gateway/supersede",
            Route::Subscribe => "/gateway/subscribe",
        }
    }

    /// The route posted to at `path`, or `None` for a path that is no gateway route.
    pub fn at(path: &str) -> Option<Route> {
        Route::ALL.into_iter().find(|r| r.path() == path)
    }
}

/// Today, as a day number counted from 1970-01-01 in UTC: the finest time the service keeps. A test gives its own.
pub type Clock = Arc<dyn Fn() -> i64 + Send + Sync>;

/// The system's UTC day.
pub fn system_day() -> i64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map_or(0, |d| (d.as_secs() / 86_400) as i64)
}

/// The two operational settings the principal left to whoever runs the service (ruled 2026-11-21, `OI-PRIV-68`): each is
/// a row in `docs/status/unjustified-choices.md` when it is set, so neither has a value here.
#[derive(Clone, Copy, Debug)]
pub struct Settings {
    /// The store's total: a notice for a key id it does not hold is refused once this many are held.
    pub max_notices: usize,
    /// The most requests, and separately the most notices, one fetch answers.
    pub page_size: usize,
}

/// The gateway's key: the configuration the apps carry and its private key, as bytes. The private key reaches the core
/// beside each request as bytes, never as text (`SWR-MG-32`).
pub struct GatewayKey {
    pub key_config_hex: String,
    pub private_key: Vec<u8>,
}

#[derive(Default)]
pub struct Counters {
    pub subscribed: AtomicU64,
    pub unsubscribed: AtomicU64,
    pub published: AtomicU64,
    pub fetched: AtomicU64,
    pub stored: AtomicU64,
    pub refused: AtomicU64,
    pub unopened: AtomicU64,
    pub woken: AtomicU64,
    pub dropped: AtomicU64,
    pub push_failed: AtomicU64,
    pub failed: AtomicU64,
    /// Requests dropped once their expiry day had passed.
    pub expired: AtomicU64,
}

/// What one broadcast did.
#[derive(Debug, Default, PartialEq, Eq)]
pub struct Broadcast {
    pub woken: u64,
    pub dropped: u64,
    pub failed: u64,
}

/// An answer: a status and a JSON body.
#[derive(Debug, Clone, PartialEq)]
pub struct Answer(pub u16, pub Value);

fn refusal(status: u16, code: &str) -> Answer {
    Answer(status, json!({ "refusal": code }))
}

fn malformed(field: &str) -> Answer {
    Answer(400, json!({ "refusal": "malformed", "field": field }))
}

/// A body with no field outside `allowed`; the first unknown field is named.
fn only(o: &Map<String, Value>, allowed: &[&str]) -> Result<(), Answer> {
    match o.keys().find(|k| !allowed.contains(&k.as_str())) {
        Some(k) => Err(malformed(k)),
        None => Ok(()),
    }
}

fn whole(o: &Map<String, Value>, k: &str) -> Result<u64, Answer> {
    o.get(k).and_then(Value::as_u64).ok_or_else(|| malformed(k))
}

fn text<'a>(o: &'a Map<String, Value>, k: &str) -> Result<&'a str, Answer> {
    o.get(k).and_then(Value::as_str).ok_or_else(|| malformed(k))
}

/// `application/json`, with or without parameters.
fn is_json(content_type: Option<&str>) -> bool {
    content_type.is_some_and(|t| t.split(';').next().unwrap_or("").trim().eq_ignore_ascii_case("application/json"))
}

/// The answer's JSON, padded with spaces to a multiple of [`PAD_TO`] (JSON allows trailing space).
pub fn padded(v: &Value) -> Vec<u8> {
    let mut b = v.to_string().into_bytes();
    b.resize(b.len().div_ceil(PAD_TO) * PAD_TO, b' ');
    b
}

pub struct Portal {
    store: Store,
    push: Option<Box<dyn Push>>,
    settings: Settings,
    clock: Clock,
    pub counters: Counters,
    wake: (Mutex<bool>, Condvar),
}

impl Portal {
    /// Both settings must be set, and above zero: there is no default (see [`Settings`]). Days are the system's.
    pub fn new(store: Store, push: Option<Box<dyn Push>>, settings: Settings) -> Result<Portal, String> {
        Portal::with_clock(store, push, settings, Arc::new(system_day))
    }

    /// As [`Portal::new`], with the days taken from `clock`.
    pub fn with_clock(store: Store, push: Option<Box<dyn Push>>, settings: Settings, clock: Clock) -> Result<Portal, String> {
        if settings.max_notices == 0 || settings.page_size == 0 {
            return Err("the store's total and the page size must each be set above zero".into());
        }
        Ok(Portal { store, push, settings, clock, counters: Counters::default(), wake: (Mutex::new(false), Condvar::new()) })
    }

    fn today(&self) -> i64 {
        (self.clock)()
    }

    /// Drops the requests whose expiry day has passed, before anything is answered from the store. A log that could not
    /// be rewritten is tried again on the next call; what is answered is already without them.
    fn drop_expired(&self) {
        match self.store.prune(self.today()) {
            Ok(n) => {
                self.counters.expired.fetch_add(n as u64, Ordering::Relaxed);
            }
            Err(_) => {
                self.counters.failed.fetch_add(1, Ordering::Relaxed);
            }
        }
    }

    pub fn store(&self) -> &Store {
        &self.store
    }

    fn refused(&self, a: Answer) -> Answer {
        self.counters.refused.fetch_add(1, Ordering::Relaxed);
        a
    }

    fn unavailable(&self) -> Answer {
        self.counters.failed.fetch_add(1, Ordering::Relaxed);
        refusal(503, "unavailable")
    }

    /// A wake is due: the broadcaster sends one, carrying the latest sequence numbers, however many changes came first.
    fn wake_soon(&self) {
        let (pending, ready) = &self.wake;
        *pending.lock().unwrap_or_else(|p| p.into_inner()) = true;
        ready.notify_one();
    }

    /// Whether a wake is due and not yet sent.
    pub fn wake_pending(&self) -> bool {
        *self.wake.0.lock().unwrap_or_else(|p| p.into_inner())
    }

    fn channel(o: &Map<String, Value>) -> Result<Channel, Answer> {
        only(o, &["platform", "token"])?;
        let platform = text(o, "platform").ok().and_then(Platform::parse).ok_or_else(|| malformed("platform"))?;
        Channel::new(platform, text(o, "token")?).ok_or_else(|| malformed("token"))
    }

    /// §6a call 1. Keeps the channel, and answers the latest sequence numbers so a device starts from now: a request is
    /// never delivered to a device that became current after it was published (ruled 2026-11-20).
    pub fn subscribe(&self, o: &Map<String, Value>) -> Answer {
        let channel = match Self::channel(o) {
            Ok(c) => c,
            Err(a) => return self.refused(a),
        };
        match self.store.subscribe(channel) {
            Ok((r, n)) => {
                self.counters.subscribed.fetch_add(1, Ordering::Relaxed);
                Answer(200, json!({ "result": "subscribed", "requestSequence": r, "noticeSequence": n }))
            }
            Err(_) => self.unavailable(),
        }
    }

    /// §6a call 2. The same answer whether or not the channel was held.
    pub fn unsubscribe(&self, o: &Map<String, Value>) -> Answer {
        let channel = match Self::channel(o) {
            Ok(c) => c,
            Err(a) => return self.refused(a),
        };
        match self.store.unsubscribe(&[channel]) {
            Ok(()) => {
                self.counters.unsubscribed.fetch_add(1, Ordering::Relaxed);
                Answer(200, json!({ "result": "unsubscribed" }))
            }
            Err(_) => self.unavailable(),
        }
    }

    /// §6a call 3a. What follows each cursor, in pages: a device behind the latest notice sequence fetches again before it
    /// extracts (`SWR-MG-35`).
    pub fn fetch(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["requestCursor", "noticeCursor"]) {
            return self.refused(a);
        }
        let (rc, nc) = match (whole(o, "requestCursor"), whole(o, "noticeCursor")) {
            (Ok(r), Ok(n)) => (r, n),
            (Err(a), _) | (_, Err(a)) => return self.refused(a),
        };
        self.drop_expired();
        let page = self.store.page(rc, nc, self.settings.page_size);
        self.counters.fetched.fetch_add(1, Ordering::Relaxed);
        Answer(
            200,
            json!({
                "requestSequence": page.request_sequence,
                "noticeSequence": page.notice_sequence,
                "requests": page.requests.iter().map(store::Request::fetched).collect::<Vec<_>>(),
                "notices": page.notices.iter().map(store::Notice::fetched).collect::<Vec<_>>(),
            }),
        )
    }

    /// Where a device starts (ruled 2026-12-11): for each kind given an age in days, the cursor just before the first one
    /// kept no more than that many days ago; for a kind given none, or when nothing is that recent, the latest sequence
    /// number. Takes nothing else, so the choice is tied to no channel.
    pub fn cursors(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["requestMaxAgeDays", "noticeMaxAgeDays"]) {
            return self.refused(a);
        }
        let age = |k: &str| match o.get(k) {
            None => Ok(None),
            Some(v) => v.as_u64().map(Some).ok_or_else(|| malformed(k)),
        };
        let (request_age, notice_age) = match (age("requestMaxAgeDays"), age("noticeMaxAgeDays")) {
            (Ok(r), Ok(n)) => (r, n),
            (Err(a), _) | (_, Err(a)) => return self.refused(a),
        };
        self.drop_expired();
        let (rc, nc) = self.store.cursors(request_age, notice_age, self.today());
        let (r, n) = self.store.latest();
        Answer(200, json!({ "requestCursor": rc, "noticeCursor": nc, "requestSequence": r, "noticeSequence": n }))
    }

    /// §6a call 4. Verified by the core before anything is kept (ruled 2026-11-26, `OI-PRIV-68` option B); of those that
    /// verify, the highest count per key id is kept, given a sequence number and announced.
    pub fn supersede(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["publicKey", "keyId", "count", "signature"]) {
            return self.refused(a);
        }
        let fields = (text(o, "publicKey"), text(o, "keyId"), whole(o, "count"), text(o, "signature"));
        let (key, id, count, sig) = match fields {
            (Ok(k), Ok(i), Ok(c), Ok(s)) => (k, i, c, s),
            (Err(a), ..) | (_, Err(a), ..) | (_, _, Err(a), _) | (.., Err(a)) => return self.refused(a),
        };
        let Some(notice) = VerifiedNotice::check(key, id, count, sig) else {
            return self.refused(refusal(403, "not_verified"));
        };
        match self.store.put_notice(notice, self.settings.max_notices, self.today()) {
            Ok(Put::Stored(seq)) => {
                self.counters.stored.fetch_add(1, Ordering::Relaxed);
                self.wake_soon();
                Answer(200, json!({ "result": "stored", "sequence": seq }))
            }
            // The same notice again (its answer was lost): already kept, and already announced.
            Ok(Put::AlreadyHeld(seq)) => Answer(200, json!({ "result": "stored", "sequence": seq })),
            Ok(Put::NotHigher) => Answer(200, json!({ "result": "not_higher" })),
            Ok(Put::Full) => self.refused(refusal(503, "full")),
            Err(_) => self.unavailable(),
        }
    }

    /// §6a call 3, from NeurOne's side: keeps a request's bytes with the next request sequence number and announces it. A
    /// request is published once and never again (ruled 2026-11-20). With no push sender it is refused before it is kept,
    /// so nothing is kept that no device was woken for. Of the descriptor, a JSON object, only its signed expiry day is
    /// read (ruled 2026-12-11): one that cannot be read is malformed, and one that has passed is refused as expired.
    pub fn publish(&self, descriptor: &[u8]) -> Answer {
        if self.push.is_none() {
            return self.refused(refusal(503, "no_push"));
        }
        let Some(expires) = store::expiry_day(descriptor) else {
            return self.refused(malformed("expiresOnDay"));
        };
        let today = self.today();
        if expires < today {
            return self.refused(refusal(422, "expired"));
        }
        self.drop_expired();
        match self.store.add_request(descriptor, expires, today) {
            Ok(seq) => {
                self.counters.published.fetch_add(1, Ordering::Relaxed);
                self.wake_soon();
                Answer(200, json!({ "result": "published", "sequence": seq }))
            }
            Err(_) => self.unavailable(),
        }
    }

    /// Sends every subscribed channel the same wake, the latest sequence numbers, and drops each channel its push service
    /// reports invalid. Nothing is sent with no push sender. A wake that was due is met by this one: the flag is cleared
    /// before the numbers are read, so a change after the read is announced by the next wake.
    pub fn broadcast_once(&self) -> Broadcast {
        *self.wake.0.lock().unwrap_or_else(|p| p.into_inner()) = false;
        let mut done = Broadcast::default();
        let Some(push) = self.push.as_ref() else { return done };
        let (request_sequence, notice_sequence) = self.store.latest();
        let wake = Wake { request_sequence, notice_sequence };
        let mut invalid = Vec::new();
        for channel in self.store.channels() {
            match push.send(&channel, &wake) {
                Sent::Delivered => done.woken += 1,
                Sent::Invalid => invalid.push(channel),
                Sent::Failed => done.failed += 1,
            }
        }
        if !invalid.is_empty() && self.store.unsubscribe(&invalid).is_ok() {
            done.dropped = invalid.len() as u64;
        }
        self.counters.woken.fetch_add(done.woken, Ordering::Relaxed);
        self.counters.dropped.fetch_add(done.dropped, Ordering::Relaxed);
        self.counters.push_failed.fetch_add(done.failed, Ordering::Relaxed);
        done
    }

    /// One opened device call: the gateway route it came in by, its method, path, content type and body. A call is
    /// answered only on its own route ([`Route::of`]); sealed into another, it is refused `421 route`.
    pub fn device_call(&self, route: Route, method: &str, path: &str, content_type: Option<&str>, body: &[u8]) -> Answer {
        let Some(own) = Route::of(path) else { return self.refused(refusal(404, "not_found")) };
        if own != route {
            return self.refused(refusal(421, "route"));
        }
        if method != "POST" {
            return self.refused(refusal(405, "method"));
        }
        if !is_json(content_type) {
            return self.refused(refusal(415, "content_type"));
        }
        if body.len() > MAX_CALL_BODY {
            return self.refused(refusal(413, "too_large"));
        }
        let Ok(Value::Object(o)) = serde_json::from_slice::<Value>(body) else { return self.refused(malformed("body")) };
        match path {
            "/v1/subscribe" => self.subscribe(&o),
            "/v1/unsubscribe" => self.unsubscribe(&o),
            "/v1/cursors" => self.cursors(&o),
            "/v1/fetch" => self.fetch(&o),
            _ => self.supersede(&o),
        }
    }

    /// A `POST` to one of the three gateway routes: opens a sealed request, answers the call inside it as one that came
    /// in by `route`, and seals the answer. `Err` with a plain status when the request does not open (it was not sealed to
    /// this key, or was changed on the way).
    pub fn sealed_call(&self, key: &GatewayKey, route: Route, request: &[u8]) -> Result<Vec<u8>, u16> {
        let mut private_key = key.private_key.clone();
        let opened = ask_with_secrets(
            json!({ "op": "ohttpGatewayOpen", "keyConfig": key.key_config_hex, "privateKey": { "$secret": 0 }, "request": hex(request) }),
            &[&private_key],
        );
        private_key.fill(0);
        let Ok((o, mut response_secret)) = opened else {
            self.counters.unopened.fetch_add(1, Ordering::Relaxed);
            return Err(400);
        };
        let content_type = o["headers"].as_array().and_then(|h| {
            h.iter().find(|p| p[0].as_str().is_some_and(|n| n.eq_ignore_ascii_case("content-type"))).and_then(|p| p[1].as_str())
        });
        let body = o["body"].as_str().and_then(|b| store::unhex(b, b.len())).unwrap_or_default();
        let Answer(status, value) = self.device_call(route, o["method"].as_str().unwrap_or(""), o["path"].as_str().unwrap_or(""), content_type, &body);
        let sealed = match response_secret.first() {
            Some(secret) => ask_with_secrets(
                json!({
                    "op": "ohttpGatewaySeal", "enc": o["enc"], "secret": { "$secret": 0 }, "status": status,
                    "headers": [["content-type", "application/json"]], "body": hex(&padded(&value)), "entropy": hex(&random(16)),
                }),
                &[secret],
            )
            .map(|(v, _)| v),
            None => Err("the core gave no response secret".to_string()),
        };
        response_secret.iter_mut().for_each(|s| s.fill(0));
        sealed.ok().and_then(|s| s["response"].as_str().and_then(|r| store::unhex(r, r.len()))).ok_or(400)
    }
}

/// A request to the core with its secrets beside it as bytes, and the answer's secrets beside the answer (`SWR-MG-32` (a)),
/// framed as the fleet gateway frames them: each a 4-byte big-endian length and the bytes. The framed copy is overwritten.
pub fn ask_with_secrets(request: Value, secrets: &[&[u8]]) -> Result<(Value, Vec<Vec<u8>>), String> {
    let mut framed: Vec<u8> = vec![];
    for s in secrets {
        framed.extend_from_slice(&(s.len() as u32).to_be_bytes());
        framed.extend_from_slice(s);
    }
    let result = migration_secret_json(&request.to_string(), &framed);
    framed.fill(0);
    let (text, beside) = result?;
    let mut out = vec![];
    let mut rest: &[u8] = &beside;
    while rest.len() >= 4 {
        let n = u32::from_be_bytes([rest[0], rest[1], rest[2], rest[3]]) as usize;
        if rest.len() - 4 < n {
            return Err("the core's secrets are not framed".into());
        }
        out.push(rest[4..4 + n].to_vec());
        rest = &rest[4 + n..];
    }
    Ok((serde_json::from_str(&text).map_err(|e| e.to_string())?, out))
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// Bytes from the system's random source: a response nonce, or a key seed.
pub fn random(count: usize) -> Vec<u8> {
    let mut b = vec![0u8; count];
    std::fs::File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut b)).expect("the system random source is unreadable");
    b
}

// ── HTTP ────────────────────────────────────────────────────────────────────────────────────────────────────────────

struct Request {
    method: String,
    path: String,
    content_type: Option<String>,
    has_length: bool,
    body: Vec<u8>,
}

fn read_request(stream: &mut TcpStream) -> Result<Request, u16> {
    let mut buf = Vec::new();
    let mut chunk = [0u8; 4096];
    let end = loop {
        if let Some(i) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
            break i;
        }
        if buf.len() > MAX_HEAD {
            return Err(431);
        }
        match stream.read(&mut chunk) {
            Ok(0) | Err(_) => return Err(400),
            Ok(n) => buf.extend_from_slice(&chunk[..n]),
        }
    };
    let head = std::str::from_utf8(&buf[..end]).map_err(|_| 400u16)?;
    let mut lines = head.split("\r\n");
    let mut first = lines.next().unwrap_or("").split(' ');
    let (method, path) = (first.next().unwrap_or("").to_string(), first.next().unwrap_or("").to_string());
    let (mut content_type, mut length) = (None, None);
    for l in lines {
        let Some((k, v)) = l.split_once(':') else { return Err(400) };
        match k.trim().to_ascii_lowercase().as_str() {
            "content-type" => content_type = Some(v.trim().to_string()),
            "content-length" => length = Some(v.trim().parse::<usize>().map_err(|_| 400u16)?),
            "transfer-encoding" => return Err(411),
            _ => {}
        }
    }
    let want = length.unwrap_or(0);
    if want > MAX_BODY {
        return Err(413);
    }
    let mut body = buf[end + 4..].to_vec();
    while body.len() < want {
        match stream.read(&mut chunk) {
            Ok(0) | Err(_) => return Err(400),
            Ok(n) => body.extend_from_slice(&chunk[..n]),
        }
    }
    body.truncate(want);
    Ok(Request { method, path, content_type, has_length: length.is_some(), body })
}

fn reply(stream: &mut TcpStream, status: u16, content_type: &str, body: &[u8]) {
    let reason = match status {
        200 => "OK",
        400 => "Bad Request",
        403 => "Forbidden",
        404 => "Not Found",
        405 => "Method Not Allowed",
        411 => "Length Required",
        413 => "Payload Too Large",
        415 => "Unsupported Media Type",
        421 => "Misdirected Request",
        422 => "Unprocessable Content",
        431 => "Request Header Fields Too Large",
        503 => "Service Unavailable",
        _ => "Error",
    };
    let head = format!(
        "HTTP/1.1 {status} {reason}\r\nContent-Type: {content_type}\r\nContent-Length: {}\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
        body.len()
    );
    let _ = stream.write_all(head.as_bytes()).and_then(|_| stream.write_all(body));
}

fn open(stream: &mut TcpStream) -> Result<Request, ()> {
    let _ = stream.set_read_timeout(Some(TIMEOUT));
    let _ = stream.set_write_timeout(Some(TIMEOUT));
    read_request(stream).map_err(|code| reply(stream, code, "text/plain", b""))
}

/// The public listener: the relay posts here. Only the three gateway routes, the key configuration and a health check.
fn handle_public(mut stream: TcpStream, portal: &Portal, key: &GatewayKey) {
    let Ok(r) = open(&mut stream) else { return };
    let route = Route::at(&r.path);
    match (r.method.as_str(), r.path.as_str(), route) {
        ("GET", "/healthz", _) => reply(&mut stream, 200, "text/plain", b"ok"),
        ("GET", "/ohttp-keys", _) => {
            let config = store::unhex(&key.key_config_hex, key.key_config_hex.len()).unwrap_or_default();
            // `serve` refused a configuration longer than the 16-bit prefix can say, so this does not wrap.
            let mut out = (config.len() as u16).to_be_bytes().to_vec();
            out.extend(config);
            reply(&mut stream, 200, "application/ohttp-keys", &out)
        }
        ("POST", _, Some(route)) => {
            if r.content_type.as_deref() != Some("message/ohttp-req") {
                return reply(&mut stream, 415, "text/plain", b"");
            }
            if !r.has_length {
                return reply(&mut stream, 411, "text/plain", b"");
            }
            match portal.sealed_call(key, route, &r.body) {
                Ok(sealed) => reply(&mut stream, 200, "message/ohttp-res", &sealed),
                Err(status) => reply(&mut stream, status, "text/plain", b""),
            }
        }
        (_, "/ohttp-keys" | "/healthz", _) | (_, _, Some(_)) => reply(&mut stream, 405, "text/plain", b""),
        _ => reply(&mut stream, 404, "text/plain", b""),
    }
}

/// The publish listener: NeurOne's study-review side posts a signed descriptor here, as a JSON object.
fn handle_publish(mut stream: TcpStream, portal: &Portal) {
    let Ok(r) = open(&mut stream) else { return };
    let Answer(status, body) = match (r.method.as_str(), r.path.as_str()) {
        ("GET", "/healthz") => return reply(&mut stream, 200, "text/plain", b"ok"),
        ("POST", "/v1/requests") if is_json(r.content_type.as_deref()) => portal.publish(&r.body),
        ("POST", "/v1/requests") => refusal(415, "content_type"),
        (_, "/v1/requests" | "/healthz") => refusal(405, "method"),
        _ => refusal(404, "not_found"),
    };
    reply(&mut stream, status, "application/json", body.to_string().as_bytes())
}

/// Sends a wake each time one is due, on its own thread, so a call is answered without waiting for every channel.
pub fn start_broadcaster(portal: Arc<Portal>) {
    thread::spawn(move || loop {
        {
            let (pending, ready) = &portal.wake;
            let mut due = pending.lock().unwrap_or_else(|p| p.into_inner());
            while !*due {
                due = ready.wait(due).unwrap_or_else(|p| p.into_inner());
            }
            *due = false;
        }
        portal.broadcast_once();
    });
}

/// Binds both listeners, serves each connection on its own thread and starts the broadcaster. Returns the bound
/// addresses (for port 0): the public one, then the publish one.
pub fn serve(public: &str, publish: &str, portal: Arc<Portal>, key: GatewayKey) -> std::io::Result<(SocketAddr, SocketAddr)> {
    let hex_ok = |t: &str| !t.is_empty() && t.len() % 2 == 0 && t.bytes().all(|b| matches!(b, b'0'..=b'9' | b'a'..=b'f'));
    if !hex_ok(&key.key_config_hex) || key.private_key.is_empty() {
        return Err(std::io::Error::new(std::io::ErrorKind::InvalidInput, "the key configuration must be lowercase hex and the private key present"));
    }
    // `/ohttp-keys` sends the configuration behind a 16-bit length (RFC 9458 §3).
    if key.key_config_hex.len() / 2 > usize::from(u16::MAX) {
        return Err(std::io::Error::new(std::io::ErrorKind::InvalidInput, "the key configuration is longer than 65535 bytes"));
    }
    let public_listener = TcpListener::bind(public)?;
    let publish_listener = TcpListener::bind(publish)?;
    let addrs = (public_listener.local_addr()?, publish_listener.local_addr()?);
    let key = Arc::new(key);
    let p = portal.clone();
    thread::spawn(move || {
        for stream in public_listener.incoming().flatten() {
            let (p, key) = (p.clone(), key.clone());
            thread::spawn(move || handle_public(stream, &p, &key));
        }
    });
    let p = portal.clone();
    thread::spawn(move || {
        for stream in publish_listener.incoming().flatten() {
            let p = p.clone();
            thread::spawn(move || handle_publish(stream, &p));
        }
    });
    start_broadcaster(portal);
    Ok(addrs)
}

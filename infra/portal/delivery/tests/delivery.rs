//! The delivery service against fakes: a push sender that records what it is asked to send, a client played by the shared
//! core that seals each call as an app does, and a store in a throwaway directory for what must survive a restart
//! (`REQ-CONSENT-40` to `REQ-CONSENT-42`; `NP-SW-PORTAL-API-001` §6a).

use neurone_portal_delivery::push::{Channel, Platform, Push, Sent, Wake};
use neurone_portal_delivery::store::{day_number, Store};
use neurone_portal_delivery::{ask_with_secrets, padded, serve, Answer, Clock, GatewayKey, Portal, Route, Settings, MAX_CALL_BODY};
use serde_json::{json, Map, Value};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpStream};
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicI64, AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};

const PAD_TO: usize = neurone_npps_core::ohttp::PAD_TO;

// ── Helpers ─────────────────────────────────────────────────────────────────────────────────────────────────────────

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn unhex(s: &str) -> Vec<u8> {
    (0..s.len() / 2).map(|i| u8::from_str_radix(&s[2 * i..2 * i + 2], 16).unwrap()).collect()
}

/// A request to the core with each secret field moved beside it as bytes, and each `{"$secret": n}` in the answer put back
/// as hex for the assertions: the core is asked the way a host asks, because it refuses a key given as hex (`SWR-MG-32`).
fn ask(mut v: Value) -> Value {
    let mut secrets: Vec<Vec<u8>> = vec![];
    for field in ["seed", "entropy", "privateKey", "secret"] {
        if field == "entropy" && v["op"] != "ohttpSeal" {
            continue;
        }
        if let Some(text) = v[field].as_str().filter(|t| !t.is_empty() && t.len() % 2 == 0 && t.bytes().all(|b| b.is_ascii_hexdigit())) {
            secrets.push(unhex(text));
            v[field] = json!({ "$secret": secrets.len() - 1 });
        }
    }
    let refs: Vec<&[u8]> = secrets.iter().map(Vec::as_slice).collect();
    let (mut out, beside) = ask_with_secrets(v, &refs).unwrap();
    fn back(v: &mut Value, beside: &[Vec<u8>]) {
        match v {
            Value::Object(o) if o.len() == 1 && o.contains_key("$secret") => {
                *v = Value::String(beside[o["$secret"].as_u64().unwrap() as usize].iter().map(|b| format!("{b:02x}")).collect());
            }
            Value::Object(o) => o.values_mut().for_each(|x| back(x, beside)),
            Value::Array(a) => a.iter_mut().for_each(|x| back(x, beside)),
            _ => {}
        }
    }
    back(&mut out, &beside);
    out
}

/// The person's current-device key and a notice it signs, made by the core (`SWR-MG-34`).
struct Person {
    seed: [u8; 32],
    public_key: String,
    key_id: String,
}

fn person(fill: u8) -> Person {
    let seed = [fill; 32];
    let k = ask(json!({ "op": "currentDeviceKey", "seed": hex(&seed) }));
    Person { seed, public_key: k["publicKey"].as_str().unwrap().into(), key_id: k["keyId"].as_str().unwrap().into() }
}

impl Person {
    fn notice(&self, count: u64) -> Map<String, Value> {
        let n = ask(json!({ "op": "supersededNoticeSign", "seed": hex(&self.seed), "count": count }));
        obj(json!({ "publicKey": self.public_key, "keyId": n["keyId"], "count": count, "signature": n["signature"] }))
    }
}

fn obj(v: Value) -> Map<String, Value> {
    v.as_object().unwrap().clone()
}

/// A push sender that records each send and reports the tokens it is told to as invalid.
#[derive(Default)]
struct FakePush {
    sent: Mutex<Vec<(Channel, Wake)>>,
    invalid: Vec<String>,
}

/// The sender the portal holds: it shares the record with the test.
struct Recorder(Arc<FakePush>);

impl Push for Recorder {
    fn send(&self, channel: &Channel, wake: &Wake) -> Sent {
        self.0.sent.lock().unwrap().push((channel.clone(), *wake));
        if self.0.invalid.iter().any(|t| t == channel.token()) {
            Sent::Invalid
        } else {
            Sent::Delivered
        }
    }
}

const SETTINGS: Settings = Settings { max_notices: 100, page_size: 100 };

/// 2026-12-11 as a day number: the day the principal ruled on expiry and on the age a device starts from. Every portal
/// here runs on a clock the test sets, never the system's.
const DAY: i64 = 20_798;

/// A clock the test moves.
struct Days(Arc<AtomicI64>);

impl Days {
    fn at(day: i64) -> Days {
        Days(Arc::new(AtomicI64::new(day)))
    }

    fn clock(&self) -> Clock {
        let d = self.0.clone();
        Arc::new(move || d.load(Ordering::SeqCst))
    }

    fn set(&self, day: i64) {
        self.0.store(day, Ordering::SeqCst);
    }
}

fn recorder(push: Option<Arc<FakePush>>) -> Option<Box<dyn Push>> {
    push.map(|p| Box::new(Recorder(p)) as Box<dyn Push>)
}

fn portal(push: Option<Arc<FakePush>>, settings: Settings) -> Portal {
    Portal::with_clock(Store::memory(), recorder(push), settings, Days::at(DAY).clock()).unwrap()
}

/// A portal on the store in `dir`, with a push sender, on day [`DAY`].
fn durable(dir: &Path) -> Portal {
    Portal::with_clock(Store::open(dir).unwrap(), recorder(Some(Arc::new(FakePush::default()))), SETTINGS, Days::at(DAY).clock()).unwrap()
}

/// A study descriptor as NeurOne publishes it: a JSON object, of which the service reads only `expiresOnDay`.
fn descriptor(study: &str, expires: &str) -> Vec<u8> {
    json!({ "studyId": study, "studyTitle": "A study", "expiresOnDay": expires, "signature": "c2lnbmF0dXJl" }).to_string().into_bytes()
}

/// One that is open for a year after [`DAY`].
fn open_descriptor(study: &str) -> Vec<u8> {
    descriptor(study, "2027-12-11")
}

fn with_push() -> (Portal, Arc<FakePush>) {
    let push = Arc::new(FakePush::default());
    (portal(Some(push.clone()), SETTINGS), push)
}

fn channel(platform: &str, token: &str) -> Map<String, Value> {
    obj(json!({ "platform": platform, "token": token }))
}

fn fetch(p: &Portal, request_cursor: u64, notice_cursor: u64) -> Value {
    let Answer(status, v) = p.fetch(&obj(json!({ "requestCursor": request_cursor, "noticeCursor": notice_cursor })));
    assert_eq!(status, 200);
    v
}

static NEXT: AtomicUsize = AtomicUsize::new(0);

fn temp_dir() -> PathBuf {
    let dir = std::env::temp_dir().join(format!("np-delivery-{}-{}", std::process::id(), NEXT.fetch_add(1, Ordering::SeqCst)));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).unwrap();
    dir
}

// ── REQ-CONSENT-40: what it keeps, and the same wake to every channel ─────────────────────────────────────────────

// @verifies REQ-CONSENT-40#a
#[test]
fn a_subscription_keeps_the_channel_once_and_answers_the_latest_sequence_numbers() {
    let (p, _) = with_push();
    p.publish(&open_descriptor("one"));
    p.supersede(&person(1).notice(1));
    let Answer(status, v) = p.subscribe(&channel("apns", "aa11"));
    assert_eq!(status, 200);
    assert_eq!(v, json!({ "result": "subscribed", "requestSequence": 1, "noticeSequence": 1 }), "a device starts from now");
    p.subscribe(&channel("apns", "aa11"));
    assert_eq!(p.store().channels().len(), 1, "a channel sent twice is kept once");

    // Only the platform and the token: any other field is refused, and so is a platform that is not one of the two.
    assert_eq!(p.subscribe(&obj(json!({ "platform": "apns", "token": "t", "user": "u1" }))).1, json!({ "refusal": "malformed", "field": "user" }));
    assert_eq!(p.subscribe(&channel("webpush", "t")).1["field"], "platform");
    assert_eq!(p.subscribe(&channel("fcm", "has space")).1["field"], "token");
    assert_eq!(p.store().channels().len(), 1);
}

// @verifies REQ-CONSENT-40#a
#[test]
fn an_unsubscription_answers_the_same_whether_or_not_the_channel_was_held() {
    let (p, _) = with_push();
    p.subscribe(&channel("fcm", "f1"));
    let held = p.unsubscribe(&channel("fcm", "f1"));
    let absent = p.unsubscribe(&channel("fcm", "never"));
    assert_eq!(held, absent);
    assert_eq!(held, Answer(200, json!({ "result": "unsubscribed" })));
    assert!(p.store().channels().is_empty());
}

// @verifies REQ-CONSENT-40#a,e
#[test]
fn the_store_keeps_channels_in_sorted_order_with_no_time_and_nothing_a_call_carried_besides() {
    let dir = temp_dir();
    let p = durable(&dir);
    let key = test_key();
    // Arrival order z, a, m; the sealed calls carry a header the service must not keep.
    for token in ["zz99", "aa11", "mm55"] {
        let sealed = seal(&key, "/v1/subscribe", &[("x-device-id", "dev-77"), ("content-type", "application/json")], &json!({ "platform": "fcm", "token": token }).to_string());
        assert_eq!(p.sealed_call(&key.gateway, Route::Subscribe, &unhex(sealed["request"].as_str().unwrap())).map(|r| opened(&sealed, &r).0), Ok(200));
    }
    let text = std::fs::read_to_string(dir.join("channels.json")).unwrap();
    assert_eq!(text, r#"{"channels":[["fcm","aa11"],["fcm","mm55"],["fcm","zz99"]],"v":1}"#, "sorted, not the order they arrived, and nothing else");
    for name in ["channels.json", "notices.json", "requests.jsonl"] {
        let t = std::fs::read_to_string(dir.join(name)).unwrap_or_default();
        assert!(!t.contains("dev-77") && !t.contains("x-device-id"), "{name} keeps no header");
        assert!(!t.contains("2026") && !t.contains("T0") && !t.contains("time"), "{name} keeps no time");
    }
}

// @verifies REQ-CONSENT-40#b,c
#[test]
fn a_published_request_is_kept_as_given_and_every_channel_gets_the_same_wake_of_two_numbers() {
    let (p, push) = with_push();
    for t in ["a1", "b2", "c3"] {
        p.subscribe(&channel("apns", t));
    }
    p.subscribe(&channel("fcm", "d4"));
    // A descriptor whose fields the service never reads, the expiry day aside: it is kept byte for byte, spacing and order
    // included, not as the service would write it.
    let descriptor = br#"{ "studyTitle": "\u00e9tude", "expiresOnDay": "2027-01-31",  "requestedElements": ["eeg_alpha_power"] }"#;
    assert_eq!(p.publish(descriptor), Answer(200, json!({ "result": "published", "sequence": 1 })));
    assert!(p.wake_pending());
    assert_eq!(p.broadcast_once().woken, 4);
    let sent = push.sent.lock().unwrap();
    assert_eq!(sent.len(), 4, "every subscribed channel, none filtered");
    assert!(sent.iter().all(|(_, w)| *w == Wake { request_sequence: 1, notice_sequence: 0 }), "the same wake to all");
    assert_eq!(sent[0].1.payload(), r#"{"noticeSequence":0,"requestSequence":1}"#, "the two numbers and nothing else, no descriptor");
    let page = fetch(&p, 0, 0);
    assert_eq!(page["requests"], json!([{ "sequence": 1, "descriptor": hex(descriptor) }]), "kept as the bytes given");
}

// @verifies REQ-CONSENT-40#c
#[test]
fn with_no_push_sender_a_request_is_refused_before_it_is_kept() {
    let p = portal(None, SETTINGS);
    assert_eq!(p.publish(&open_descriptor("r")), Answer(503, json!({ "refusal": "no_push" })));
    assert_eq!(p.store().latest(), (0, 0));
    assert_eq!(p.broadcast_once(), Default::default(), "nothing is sent without a sender");
}

// @verifies REQ-CONSENT-40#d
#[test]
fn a_channel_the_push_service_reports_invalid_is_dropped() {
    let push = Arc::new(FakePush { invalid: vec!["gone".into()], ..Default::default() });
    let p = portal(Some(push.clone()), SETTINGS);
    p.subscribe(&channel("fcm", "gone"));
    p.subscribe(&channel("fcm", "here"));
    p.publish(&open_descriptor("r"));
    let done = p.broadcast_once();
    assert_eq!((done.woken, done.dropped), (1, 1));
    assert_eq!(p.store().channels(), vec![Channel::new(Platform::Fcm, "here").unwrap()]);
}

// @verifies REQ-CONSENT-40#e
#[test]
fn what_is_kept_survives_a_restart() {
    let dir = temp_dir();
    let (a, b) = (person(1), person(2));
    {
        let p = durable(&dir);
        p.subscribe(&channel("apns", "aa11"));
        p.publish(&open_descriptor("first"));
        p.publish(&open_descriptor("second"));
        p.supersede(&a.notice(1));
        p.supersede(&b.notice(4));
        p.supersede(&a.notice(2));
    }
    let p = durable(&dir);
    assert_eq!(p.store().latest(), (2, 3));
    assert_eq!(p.store().channels().len(), 1);
    let page = fetch(&p, 0, 0);
    assert_eq!(page["requests"].as_array().unwrap().len(), 2);
    let notices: Vec<(u64, u64)> = page["notices"].as_array().unwrap().iter().map(|n| (n["sequence"].as_u64().unwrap(), n["count"].as_u64().unwrap())).collect();
    assert_eq!(notices, vec![(2, 4), (3, 2)], "a's first notice was replaced by its second, which kept its sequence number");
    assert_eq!(p.publish(&open_descriptor("third")).1["sequence"], 3, "the sequence numbers go on from where they were");
}

// @verifies REQ-CONSENT-40#e
#[test]
fn a_store_that_does_not_read_back_whole_or_holds_a_notice_that_does_not_verify_is_not_served() {
    let dir = temp_dir();
    {
        let p = durable(&dir);
        p.supersede(&person(3).notice(1));
        p.publish(&open_descriptor("kept"));
    }
    // A notice changed on the disk: its count raised, so its signature no longer verifies.
    let text = std::fs::read_to_string(dir.join("notices.json")).unwrap();
    std::fs::write(dir.join("notices.json"), text.replace("\"count\":1", "\"count\":9")).unwrap();
    assert!(Store::open(&dir).err().unwrap().contains("does not verify"));
    std::fs::write(dir.join("notices.json"), text).unwrap();

    // A request whose write never finished (no newline) was never answered: it is cut off, and the rest is served.
    let mut log = std::fs::OpenOptions::new().append(true).open(dir.join("requests.jsonl")).unwrap();
    log.write_all(br#"{"sequence":2,"body":"6869"#).unwrap();
    let s = Store::open(&dir).unwrap();
    assert_eq!(s.latest(), (1, 1));
    assert!(std::fs::read_to_string(dir.join("requests.jsonl")).unwrap().ends_with("}\n"));

    // A channel file that is not JSON stops the service.
    std::fs::write(dir.join("channels.json"), "{not json").unwrap();
    assert!(Store::open(&dir).is_err());
}

// ── REQ-CONSENT-41: verified before stored, the highest count per key id ──────────────────────────────────────────

// @verifies REQ-CONSENT-41#a
#[test]
fn a_notice_that_does_not_verify_is_refused_and_kept_nowhere() {
    let (p, _) = with_push();
    let (a, b) = (person(1), person(2));
    let refused = Answer(403, json!({ "refusal": "not_verified" }));

    // The 2026-11-25 case: someone who saw a's key id broadcast sends a junk notice for it at the top count.
    let mut junk = a.notice(1);
    junk.insert("count".into(), json!(u64::MAX));
    assert_eq!(p.supersede(&junk), refused);
    // b's key and signature under a's key id: the key id is not the SHA-256 of the key sent.
    let mut swapped = b.notice(5);
    swapped.insert("keyId".into(), json!(a.key_id));
    assert_eq!(p.supersede(&swapped), refused);
    // A signature that does not match the count, and one that is not 64 bytes.
    let mut other = a.notice(3);
    other.insert("signature".into(), a.notice(4)["signature"].clone());
    assert_eq!(p.supersede(&other), refused);
    let mut short = a.notice(3);
    short.insert("signature".into(), json!("00"));
    assert_eq!(p.supersede(&short), refused);

    assert_eq!(p.store().notice_count(), 0);
    assert_eq!(p.store().latest(), (0, 0));
    assert!(!p.wake_pending(), "nothing was announced");

    // The real notice is then kept, whatever junk came first.
    assert_eq!(p.supersede(&a.notice(1)), Answer(200, json!({ "result": "stored", "sequence": 1 })));
}

// @verifies REQ-CONSENT-41#b
#[test]
fn a_higher_count_replaces_an_equal_one_is_already_stored_and_a_lower_one_changes_nothing() {
    let (p, _) = with_push();
    let a = person(1);
    assert_eq!(p.supersede(&a.notice(2)), Answer(200, json!({ "result": "stored", "sequence": 1 })));
    assert!(p.wake_pending());
    p.broadcast_once();
    // The same notice again (its answer was lost): already stored, its sequence number, and no new wake.
    assert_eq!(p.supersede(&a.notice(2)), Answer(200, json!({ "result": "stored", "sequence": 1 })));
    assert!(!p.wake_pending());
    assert_eq!(p.supersede(&a.notice(1)), Answer(200, json!({ "result": "not_higher" })));
    assert_eq!(p.supersede(&a.notice(3)), Answer(200, json!({ "result": "stored", "sequence": 2 })));
    assert_eq!(p.store().notice_count(), 1, "one notice per key id");
    let page = fetch(&p, 0, 0);
    assert_eq!(page["notices"].as_array().unwrap().len(), 1);
    assert_eq!((page["notices"][0]["sequence"].as_u64(), page["notices"][0]["count"].as_u64()), (Some(2), Some(3)));
}

// @verifies REQ-CONSENT-41#c
#[test]
fn a_full_store_refuses_a_new_key_id_drops_nothing_and_still_takes_a_higher_count() {
    let push = Arc::new(FakePush::default());
    let p = portal(Some(push), Settings { max_notices: 2, page_size: 10 });
    let (a, b, c) = (person(1), person(2), person(3));
    p.supersede(&a.notice(1));
    p.supersede(&b.notice(1));
    assert_eq!(p.supersede(&c.notice(1)), Answer(503, json!({ "refusal": "full" })));
    assert_eq!(p.store().notice_count(), 2);
    let ids: Vec<String> = fetch(&p, 0, 0)["notices"].as_array().unwrap().iter().map(|n| n["keyId"].as_str().unwrap().to_string()).collect();
    assert_eq!(ids, vec![a.key_id.clone(), b.key_id.clone()], "nothing held was dropped");
    assert_eq!(p.supersede(&a.notice(2)).1["result"], "stored", "a later move by someone held still publishes");
}

// ── REQ-CONSENT-42: sealed calls only, fixed padded shapes, pages by cursor ───────────────────────────────────────

// @verifies REQ-CONSENT-42#b
#[test]
fn a_fetch_answers_what_follows_each_cursor_in_order_in_pages_with_the_latest_numbers() {
    let push = Arc::new(FakePush::default());
    let p = portal(Some(push), Settings { max_notices: 100, page_size: 2 });
    for i in 1..=5u8 {
        p.publish(&open_descriptor(&i.to_string()));
        p.supersede(&person(i).notice(1));
    }
    let page = fetch(&p, 0, 0);
    assert_eq!((page["requestSequence"].as_u64(), page["noticeSequence"].as_u64()), (Some(5), Some(5)));
    let seqs = |v: &Value, k: &str| v[k].as_array().unwrap().iter().map(|x| x["sequence"].as_u64().unwrap()).collect::<Vec<_>>();
    assert_eq!((seqs(&page, "requests"), seqs(&page, "notices")), (vec![1, 2], vec![1, 2]), "a page of each, in order");
    let page = fetch(&p, 4, 2);
    assert_eq!((seqs(&page, "requests"), seqs(&page, "notices")), (vec![5], vec![3, 4]), "each cursor on its own");
    let page = fetch(&p, 5, 5);
    assert_eq!((seqs(&page, "requests"), seqs(&page, "notices")), (vec![], vec![]));
    // A notice is sent as its sequence, key id, count and signature: never the public key.
    let n = &fetch(&p, 0, 0)["notices"][0];
    let mut keys: Vec<&str> = n.as_object().unwrap().keys().map(String::as_str).collect();
    keys.sort();
    assert_eq!(keys, vec!["count", "keyId", "sequence", "signature"]);
    // The cursors and nothing else.
    assert_eq!(p.fetch(&obj(json!({ "requestCursor": 0, "noticeCursor": 0, "userId": 7 }))).1["field"], "userId");
    assert_eq!(p.fetch(&obj(json!({ "requestCursor": -1, "noticeCursor": 0 }))).1["field"], "requestCursor");
}

// @verifies REQ-CONSENT-42#c
#[test]
fn every_answer_is_padded_to_the_request_bucket_whatever_the_outcome() {
    let (p, _) = with_push();
    let a = person(1);
    let outcomes = [
        p.supersede(&a.notice(2)).1,
        p.supersede(&a.notice(1)).1,
        p.supersede(&obj(json!({}))).1,
        p.subscribe(&channel("apns", "t")).1,
        p.unsubscribe(&channel("apns", "t")).1,
    ];
    for v in &outcomes {
        let b = padded(v);
        assert_eq!(b.len(), PAD_TO, "one bucket: {v}");
        assert_eq!(serde_json::from_slice::<Value>(&b).unwrap(), *v, "the padding is JSON whitespace");
    }
}

/// A gateway key made by the core, and the configuration a client seals to.
struct TestKey {
    gateway: GatewayKey,
}

fn test_key() -> TestKey {
    let k = ask(json!({ "op": "ohttpGenerateKey", "seed": hex(&[6u8; 32]), "keyId": 1 }));
    TestKey { gateway: GatewayKey { key_config_hex: k["keyConfig"].as_str().unwrap().into(), private_key: unhex(k["privateKey"].as_str().unwrap()) } }
}

/// A call sealed as the app seals it.
fn seal(key: &TestKey, path: &str, headers: &[(&str, &str)], body: &str) -> Value {
    let headers: Vec<Value> = headers.iter().map(|(k, v)| json!([k, v])).collect();
    ask(json!({
        "op": "ohttpSeal", "keyConfig": key.gateway.key_config_hex, "method": "POST", "scheme": "https", "authority": "portal.example",
        "path": path, "headers": headers, "body": hex(body.as_bytes()), "entropy": hex(&[2u8; 32]),
    }))
}

fn opened(sealed: &Value, response: &[u8]) -> (u16, Value, usize) {
    let o = ask(json!({ "op": "ohttpOpen", "enc": sealed["enc"], "secret": sealed["secret"], "response": hex(response) }));
    let body = unhex(o["body"].as_str().unwrap());
    (o["status"].as_u64().unwrap() as u16, serde_json::from_slice(&body).unwrap(), body.len())
}

fn http(addr: SocketAddr, method: &str, path: &str, content_type: Option<&str>, body: &[u8]) -> (u16, Vec<u8>) {
    let mut s = TcpStream::connect(addr).unwrap();
    let mut head = format!("{method} {path} HTTP/1.1\r\nHost: d\r\nContent-Length: {}\r\n", body.len());
    if let Some(ct) = content_type {
        head.push_str(&format!("Content-Type: {ct}\r\n"));
    }
    s.write_all(format!("{head}\r\n").as_bytes()).unwrap();
    s.write_all(body).unwrap();
    let mut out = Vec::new();
    s.read_to_end(&mut out).unwrap();
    let split = out.windows(4).position(|w| w == b"\r\n\r\n").unwrap();
    let status = String::from_utf8_lossy(&out[..split]).split(' ').nth(1).unwrap().parse().unwrap();
    (status, out[split + 4..].to_vec())
}

const JSON: (&str, &str) = ("content-type", "application/json");

// @verifies REQ-CONSENT-42#a,c
#[test]
fn every_device_call_is_answered_inside_the_seal_and_never_in_the_clear() {
    let key = test_key();
    let push = Arc::new(FakePush::default());
    let p = Arc::new(portal(Some(push.clone()), SETTINGS));
    let (public, publish) = serve("127.0.0.1:0", "127.0.0.1:0", p.clone(), test_key().gateway).unwrap();

    // Through the gateway: subscribe, then a request published on the other listener, then a fetch.
    let sealed = seal(&key, "/v1/subscribe", &[JSON], &json!({ "platform": "apns", "token": "aa11" }).to_string());
    let (status, response) = http(public, "POST", "/gateway/subscribe", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(status, 200);
    let (inner, v, len) = opened(&sealed, &response);
    assert_eq!((inner, v["result"].as_str()), (200, Some("subscribed")));
    assert_eq!(len % PAD_TO, 0, "the sealed answer's body is padded");

    let signed = descriptor("study-7", "2027-01-31");
    assert_eq!(http(publish, "POST", "/v1/requests", Some("application/octet-stream"), &signed).0, 415, "a descriptor is a JSON object");
    let (status, body) = http(publish, "POST", "/v1/requests", Some("application/json"), &signed);
    assert_eq!((status, serde_json::from_slice::<Value>(&body).unwrap()["sequence"].as_u64()), (200, Some(1)));
    // The broadcaster wakes the channel on its own thread.
    let woke = (0..200).any(|_| {
        std::thread::sleep(std::time::Duration::from_millis(10));
        !push.sent.lock().unwrap().is_empty()
    });
    assert!(woke);

    let sealed = seal(&key, "/v1/fetch", &[JSON], &json!({ "requestCursor": 0, "noticeCursor": 0 }).to_string());
    let (_, response) = http(public, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    let (inner, v, _) = opened(&sealed, &response);
    assert_eq!((inner, v["requests"][0]["descriptor"].as_str()), (200, Some(hex(&signed).as_str())));

    // No device call is served in the clear, on either listener.
    for path in ["/v1/subscribe", "/v1/unsubscribe", "/v1/cursors", "/v1/fetch", "/v1/supersede"] {
        let clear = json!({ "platform": "apns", "token": "zz" }).to_string();
        assert_eq!(http(public, "POST", path, Some("application/json"), clear.as_bytes()).0, 404, "{path} in the clear, public");
        assert_eq!(http(publish, "POST", path, Some("application/json"), clear.as_bytes()).0, 404, "{path} in the clear, publish");
    }
    // Publishing is not a device call: sealed, it is refused inside the seal.
    let sealed = seal(&key, "/v1/requests", &[JSON], "{}");
    let (_, response) = http(public, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(opened(&sealed, &response).0, 404);
    assert_eq!(p.store().latest().0, 1, "nothing was published through the gateway");
    // A request not sealed to this key does not open: a plain 400, and no call is made.
    let other = ask(json!({ "op": "ohttpGenerateKey", "seed": hex(&[9u8; 32]), "keyId": 1 }));
    let foreign = ask(json!({
        "op": "ohttpSeal", "keyConfig": other["keyConfig"], "method": "POST", "scheme": "https", "authority": "portal.example",
        "path": "/v1/subscribe", "headers": [["content-type", "application/json"]], "body": hex(br#"{"platform":"fcm","token":"x"}"#), "entropy": hex(&[3u8; 32]),
    }));
    assert_eq!(http(public, "POST", "/gateway/subscribe", Some("message/ohttp-req"), &unhex(foreign["request"].as_str().unwrap())).0, 400);
    assert_eq!(p.store().channels().len(), 1);
}

// @verifies REQ-CONSENT-42#a
#[test]
fn inside_the_seal_only_the_five_calls_as_json_within_one_bucket_are_answered() {
    let (p, _) = with_push();
    let key = test_key();
    let call = |path: &str, headers: &[(&str, &str)], body: &str| {
        let sealed = seal(&key, path, headers, body);
        let route = Route::of(path).unwrap_or(Route::General);
        opened(&sealed, &p.sealed_call(&key.gateway, route, &unhex(sealed["request"].as_str().unwrap())).unwrap())
    };
    assert_eq!(call("/v1/fleet", &[JSON], "{}").1, json!({ "refusal": "not_found" }));
    assert_eq!(call("/v1/fetch", &[("content-type", "text/plain")], "{}").1, json!({ "refusal": "content_type" }));
    let long = format!(r#"{{"platform":"fcm","token":"{}"}}"#, "t".repeat(MAX_CALL_BODY));
    assert_eq!(call("/v1/subscribe", &[JSON], &long).1, json!({ "refusal": "too_large" }));
    assert_eq!(call("/v1/fetch", &[JSON], "[1,2]").1, json!({ "refusal": "malformed", "field": "body" }));
    assert!(p.store().channels().is_empty());
    assert_eq!(call("/v1/subscribe", &[JSON], r#"{"platform":"fcm","token":"ok"}"#).0, 200);
}

// ── Ruled 2026-12-11: the expiry day, the day kept, where a device starts, and supersede's own route ──────────────

// @verifies REQ-CONSENT-40#f
#[test]
fn a_descriptor_whose_expiry_day_cannot_be_read_or_has_passed_is_refused_before_it_is_kept() {
    let (p, _) = with_push();
    let malformed = Answer(400, json!({ "refusal": "malformed", "field": "expiresOnDay" }));
    assert_eq!(p.publish(b"not json"), malformed);
    assert_eq!(p.publish(br#"["2027-01-01"]"#), malformed, "a descriptor is an object");
    assert_eq!(p.publish(br#"{"studyId":"s"}"#), malformed, "no expiry day");
    for day in ["2027-1-01", "2027-13-01", "2026-02-29", "27-01-01", "2027-01-01T00:00:00Z", ""] {
        assert_eq!(p.publish(&descriptor("s", day)), malformed, "{day:?} is not a YYYY-MM-DD day");
    }
    assert_eq!(p.publish(&descriptor("s", "2026-12-10")), Answer(422, json!({ "refusal": "expired" })), "the day before today");
    assert_eq!(p.store().latest(), (0, 0), "nothing was kept");
    assert!(!p.wake_pending(), "and nothing announced");
    assert_eq!(p.publish(&descriptor("s", "2026-12-11")).1["result"], "published", "a descriptor may be acted on through its expiry day");
}

// @verifies REQ-CONSENT-40#f
#[test]
fn a_request_is_dropped_from_every_answer_once_its_expiry_day_has_passed() {
    let days = Days::at(DAY);
    let push = Arc::new(FakePush::default());
    let p = Portal::with_clock(Store::memory(), recorder(Some(push)), SETTINGS, days.clock()).unwrap();
    p.publish(&descriptor("short", "2026-12-12"));
    p.publish(&descriptor("long", "2027-01-31"));
    let studies = |v: &Value| v["requests"].as_array().unwrap().iter().map(|r| r["sequence"].as_u64().unwrap()).collect::<Vec<_>>();
    days.set(DAY + 1);
    assert_eq!(studies(&fetch(&p, 0, 0)), vec![1, 2], "the expiry day itself is still inside");
    days.set(DAY + 2);
    assert_eq!(studies(&fetch(&p, 0, 0)), vec![2], "the day after it, gone");
    assert_eq!(p.counters.expired.load(Ordering::Relaxed), 1);
    assert_eq!(p.store().latest().0, 2, "the latest sequence number is not taken back");
    assert_eq!(p.publish(&descriptor("next", "2027-01-31")).1["sequence"], 3, "and is never reused");
    days.set(day_number("2027-02-01").unwrap());
    assert_eq!(studies(&fetch(&p, 0, 0)), Vec::<u64>::new());
    assert_eq!(p.cursors(&obj(json!({ "requestMaxAgeDays": 100_000 }))).1["requestCursor"], 3, "nothing kept, so the start is the latest");
}

// @verifies REQ-CONSENT-40#f
#[test]
fn dropping_expired_requests_rewrites_the_log_and_the_sequence_numbers_survive_a_restart() {
    let dir = temp_dir();
    let days = Days::at(DAY);
    let open = |dir: &Path| Portal::with_clock(Store::open(dir).unwrap(), recorder(Some(Arc::new(FakePush::default()))), SETTINGS, days.clock()).unwrap();
    {
        let p = open(&dir);
        p.publish(&descriptor("a", "2026-12-11"));
        p.publish(&descriptor("b", "2026-12-20"));
        p.publish(&descriptor("c", "2026-12-11"));
        days.set(DAY + 1);
        fetch(&p, 0, 0);
    }
    let log = std::fs::read_to_string(dir.join("requests.jsonl")).unwrap();
    assert_eq!(log.lines().count(), 2, "the latest sequence and day, then the one request left: {log}");
    assert!(!log.contains(&hex(&descriptor("a", "2026-12-11"))), "an expired request is gone from the disk too");
    let p = open(&dir);
    assert_eq!(p.store().latest().0, 3);
    assert_eq!(fetch(&p, 0, 0)["requests"].as_array().unwrap().len(), 1);
    // Every request expired: the log keeps only the latest sequence, and the next request still goes on from it.
    days.set(DAY + 10);
    fetch(&p, 0, 0);
    drop(p);
    let p = open(&dir);
    assert_eq!(p.store().latest().0, 3);
    assert_eq!(p.publish(&descriptor("d", "2027-01-31")).1["sequence"], 4);
    drop(p);
    assert_eq!(open(&dir).store().latest().0, 4, "a request appended after the rewrite reads back after it");
}

// @verifies REQ-CONSENT-40#g
#[test]
fn each_request_and_notice_is_kept_with_its_day_never_earlier_than_the_one_before_it_and_no_finer_time() {
    let dir = temp_dir();
    let days = Days::at(DAY);
    {
        let p = Portal::with_clock(Store::open(&dir).unwrap(), recorder(Some(Arc::new(FakePush::default()))), SETTINGS, days.clock()).unwrap();
        p.publish(&descriptor("a", "2027-01-31"));
        p.supersede(&person(1).notice(1));
        days.set(DAY + 3);
        p.publish(&descriptor("b", "2027-01-31"));
        p.supersede(&person(2).notice(1));
        days.set(DAY + 1);
        p.publish(&descriptor("c", "2027-01-31"));
        p.supersede(&person(3).notice(1));
    }
    let day_of = |v: &Value| v["day"].as_i64().unwrap();
    let requests: Vec<i64> = std::fs::read_to_string(dir.join("requests.jsonl")).unwrap().lines().map(|l| day_of(&serde_json::from_str(l).unwrap())).collect();
    assert_eq!(requests, vec![DAY, DAY + 3, DAY + 3], "the clock went back a day: the third keeps the day before it");
    let notices: Value = serde_json::from_str(&std::fs::read_to_string(dir.join("notices.json")).unwrap()).unwrap();
    let mut kept: Vec<(u64, i64)> = notices["notices"].as_array().unwrap().iter().map(|n| (n["sequence"].as_u64().unwrap(), day_of(n))).collect();
    kept.sort();
    assert_eq!(kept, vec![(1, DAY), (2, DAY + 3), (3, DAY + 3)]);
    // A day number and nothing finer: no hour, no second, no instant.
    for name in ["requests.jsonl", "notices.json", "channels.json"] {
        let t = std::fs::read_to_string(dir.join(name)).unwrap_or_default();
        assert!(!t.contains("T0") && !t.contains("time") && !t.contains("2026"), "{name} keeps a day number, nothing finer");
    }
    // A fetch never sends a day.
    let p = durable(&dir);
    let page = fetch(&p, 0, 0);
    assert!(!page.to_string().contains("\"day\""), "{page}");
}

// @verifies REQ-CONSENT-42#d
#[test]
fn a_device_chooses_by_age_where_it_starts_and_without_an_age_starts_from_now() {
    let days = Days::at(DAY);
    let p = Portal::with_clock(Store::memory(), recorder(Some(Arc::new(FakePush::default()))), SETTINGS, days.clock()).unwrap();
    let (a, b) = (person(1), person(2));
    p.publish(&open_descriptor("r1"));
    p.supersede(&a.notice(1));
    days.set(DAY + 5);
    p.publish(&open_descriptor("r2"));
    p.supersede(&b.notice(1));
    days.set(DAY + 10);
    p.publish(&open_descriptor("r3"));
    p.supersede(&a.notice(2));
    let cursors = |body: Value| {
        let Answer(status, v) = p.cursors(&obj(body));
        assert_eq!(status, 200);
        assert_eq!((v["requestSequence"].as_u64(), v["noticeSequence"].as_u64()), (Some(3), Some(3)), "with the latest numbers");
        (v["requestCursor"].as_u64().unwrap(), v["noticeCursor"].as_u64().unwrap())
    };
    let sequences = |v: &Value, k: &str| v[k].as_array().unwrap().iter().map(|x| x["sequence"].as_u64().unwrap()).collect::<Vec<_>>();
    assert_eq!(cursors(json!({})), (3, 3), "no age: from now, nothing old");
    assert_eq!(cursors(json!({ "requestMaxAgeDays": 0, "noticeMaxAgeDays": 0 })), (2, 2), "today's only");
    let (rc, nc) = cursors(json!({ "requestMaxAgeDays": 5, "noticeMaxAgeDays": 7 }));
    let page = fetch(&p, rc, nc);
    assert_eq!((sequences(&page, "requests"), sequences(&page, "notices")), (vec![2, 3], vec![2, 3]), "five and seven days back");
    let (rc, nc) = cursors(json!({ "requestMaxAgeDays": 100_000, "noticeMaxAgeDays": u64::MAX }));
    let page = fetch(&p, rc, nc);
    assert_eq!((sequences(&page, "requests"), sequences(&page, "notices")), (vec![1, 2, 3], vec![2, 3]), "everything kept: a's first notice was replaced");
    assert_eq!(cursors(json!({ "noticeMaxAgeDays": 3 })), (3, 2), "each kind on its own");
    // Only the two ages: nothing that names the device or its channel, and no age below zero.
    assert_eq!(p.cursors(&obj(json!({ "token": "aa11", "requestMaxAgeDays": 1 }))).1, json!({ "refusal": "malformed", "field": "token" }));
    assert_eq!(p.cursors(&obj(json!({ "requestMaxAgeDays": -1 }))).1["field"], "requestMaxAgeDays");
    assert_eq!(p.cursors(&obj(json!({ "noticeMaxAgeDays": "7" }))).1["field"], "noticeMaxAgeDays");
}

// @verifies REQ-CONSENT-42#e
#[test]
fn supersede_is_answered_only_on_its_own_route_and_that_route_answers_nothing_else() {
    let (p, _) = with_push();
    let key = test_key();
    let call = |route: Route, path: &str, body: &Map<String, Value>| {
        let sealed = seal(&key, path, &[JSON], &Value::Object(body.clone()).to_string());
        opened(&sealed, &p.sealed_call(&key.gateway, route, &unhex(sealed["request"].as_str().unwrap())).unwrap())
    };
    let misrouted = json!({ "refusal": "route" });
    let a = person(1);
    let (status, v, _) = call(Route::General, "/v1/supersede", &a.notice(1));
    assert_eq!((status, &v), (421, &misrouted), "a supersede sealed into the general route would pass the relay's limit");
    assert_eq!(p.store().notice_count(), 0);
    for (path, body) in [
        ("/v1/subscribe", channel("fcm", "f1")),
        ("/v1/unsubscribe", channel("fcm", "f1")),
        ("/v1/cursors", obj(json!({}))),
        ("/v1/fetch", obj(json!({ "requestCursor": 0, "noticeCursor": 0 }))),
    ] {
        assert_eq!(call(Route::Supersede, path, &body).1, misrouted, "{path} on the supersede route");
    }
    assert!(p.store().channels().is_empty());
    assert_eq!(call(Route::Supersede, "/v1/supersede", &a.notice(1)).1, json!({ "result": "stored", "sequence": 1 }));
    assert_eq!(call(Route::General, "/v1/fetch", &obj(json!({ "requestCursor": 0, "noticeCursor": 0 }))).0, 200);
}

// @verifies REQ-CONSENT-42#e
#[test]
fn the_relay_reaches_supersede_at_its_own_path() {
    let key = test_key();
    let p = Arc::new(portal(Some(Arc::new(FakePush::default())), SETTINGS));
    let (public, _) = serve("127.0.0.1:0", "127.0.0.1:0", p.clone(), test_key().gateway).unwrap();
    let notice = Value::Object(person(4).notice(1)).to_string();
    for (path, expected) in [("/gateway", 421), ("/gateway/supersede", 200)] {
        let sealed = seal(&key, "/v1/supersede", &[JSON], &notice);
        let (status, response) = http(public, "POST", path, Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
        assert_eq!(status, 200, "the outer answer is the gateway's, whatever is inside");
        assert_eq!(opened(&sealed, &response).0, expected, "{path}");
    }
    assert_eq!(http(public, "GET", "/gateway/supersede", None, b"").0, 405);
    assert_eq!(p.store().notice_count(), 1);
}

// @verifies REQ-CONSENT-42#f
#[test]
fn subscribe_and_unsubscribe_are_answered_only_on_their_own_route_and_that_route_answers_nothing_else() {
    let (p, _) = with_push();
    let key = test_key();
    let call = |route: Route, path: &str, body: &Map<String, Value>| {
        let sealed = seal(&key, path, &[JSON], &Value::Object(body.clone()).to_string());
        opened(&sealed, &p.sealed_call(&key.gateway, route, &unhex(sealed["request"].as_str().unwrap())).unwrap())
    };
    let misrouted = json!({ "refusal": "route" });
    for route in [Route::General, Route::Supersede] {
        for path in ["/v1/subscribe", "/v1/unsubscribe"] {
            let (status, v, _) = call(route, path, &channel("fcm", "f1"));
            assert_eq!((status, &v), (421, &misrouted), "{path} on {route:?} would pass the relay's limit on subscriptions");
        }
    }
    assert!(p.store().channels().is_empty());
    for (path, body) in [
        ("/v1/cursors", obj(json!({}))),
        ("/v1/fetch", obj(json!({ "requestCursor": 0, "noticeCursor": 0 }))),
        ("/v1/supersede", person(2).notice(1)),
    ] {
        assert_eq!(call(Route::Subscribe, path, &body).1, misrouted, "{path} on the subscribe route");
    }
    assert_eq!(p.store().notice_count(), 0);
    assert_eq!(call(Route::Subscribe, "/v1/subscribe", &channel("fcm", "f1")).1["result"], "subscribed");
    assert_eq!(p.store().channels().len(), 1);
    assert_eq!(call(Route::Subscribe, "/v1/unsubscribe", &channel("fcm", "f1")).1, json!({ "result": "unsubscribed" }));
    assert!(p.store().channels().is_empty());
}

// @verifies REQ-CONSENT-42#f
#[test]
fn the_relay_reaches_subscribe_at_its_own_path() {
    let key = test_key();
    let p = Arc::new(portal(Some(Arc::new(FakePush::default())), SETTINGS));
    let (public, _) = serve("127.0.0.1:0", "127.0.0.1:0", p.clone(), test_key().gateway).unwrap();
    let channel = json!({ "platform": "apns", "token": "ab12" }).to_string();
    for (path, expected) in [("/gateway", 421), ("/gateway/supersede", 421), ("/gateway/subscribe", 200)] {
        let sealed = seal(&key, "/v1/subscribe", &[JSON], &channel);
        let (status, response) = http(public, "POST", path, Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
        assert_eq!(status, 200, "the outer answer is the gateway's, whatever is inside");
        assert_eq!(opened(&sealed, &response).0, expected, "{path}");
    }
    assert_eq!(http(public, "GET", "/gateway/subscribe", None, b"").0, 405);
    assert_eq!(http(public, "POST", "/gateway/other", Some("message/ohttp-req"), b"x").0, 404, "no other gateway route");
    assert_eq!(p.store().channels().len(), 1);
}

// @verifies REQ-CONSENT-40#f
#[test]
fn a_day_is_read_on_the_gregorian_calendar_in_utc() {
    assert_eq!(day_number("1970-01-01"), Some(0));
    assert_eq!(day_number("2026-12-11"), Some(DAY));
    assert_eq!(day_number("2000-02-29"), Some(11_016), "2000 is a leap year");
    assert_eq!(day_number("1900-02-29"), None, "1900 is not");
    assert_eq!(day_number("2024-02-29").zip(day_number("2024-03-01")).map(|(a, b)| b - a), Some(1));
    assert_eq!(day_number("1969-12-31"), Some(-1));
}

//! The gateway against a fake ingest reached over mutual TLS, with a client played by the shared core (`REQ-SHDR-07`).


use neurone_fleet_gateway::{serve, Config, GatewayKey, IngestTls};
use rustls::pki_types::pem::PemObject;
use rustls::pki_types::{CertificateDer, PrivateKeyDer};
use serde_json::{json, Value};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpListener, TcpStream};
use std::sync::atomic::Ordering;
use std::sync::{Arc, Mutex};
use std::thread;

/// A client's request, with every secret field moved beside the request as bytes, and every `{"$secret": n}` in the answer put
/// back as hex for the assertions. The core is then asked the way a host asks (`SWR-MG-32` (a)), because the core refuses a key given
/// as hex (`SWR-MG-32` (h)).
fn ask(mut v: Value) -> Result<Value, String> {
    let mut secrets: Vec<Vec<u8>> = vec![];
    for field in ["seed", "entropy", "privateKey", "secret"] {
        // The response nonce `ohttpGatewaySeal` takes is public; only the request's entropy is a secret.
        if field == "entropy" && v["op"] != "ohttpSeal" {
            continue;
        }
        if let Some(text) = v[field].as_str().filter(|t| !t.is_empty() && t.len() % 2 == 0 && t.bytes().all(|b| b.is_ascii_hexdigit())) {
            secrets.push(unhex(text));
            v[field] = json!({ "$secret": secrets.len() - 1 });
        }
    }
    let refs: Vec<&[u8]> = secrets.iter().map(Vec::as_slice).collect();
    let (mut out, beside) = neurone_fleet_gateway::ask_with_secrets(v, &refs)?;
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
    Ok(out)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn unhex(s: &str) -> Vec<u8> {
    (0..s.len() / 2).map(|i| u8::from_str_radix(&s[2 * i..2 * i + 2], 16).unwrap()).collect()
}

/// A private CA for the tests, and certificates it issues (REQ-SHDR-07 (j)).
struct Ca {
    pem: String,
    issuer: rcgen::Issuer<'static, rcgen::KeyPair>,
}

/// A certificate (PEM) and its private key (PEM).
struct Leaf {
    cert: String,
    key: String,
}

fn ca() -> Ca {
    let mut params = rcgen::CertificateParams::new(Vec::<String>::new()).unwrap();
    params.is_ca = rcgen::IsCa::Ca(rcgen::BasicConstraints::Unconstrained);
    params.key_usages = vec![rcgen::KeyUsagePurpose::KeyCertSign];
    let key = rcgen::KeyPair::generate().unwrap();
    let cert = params.self_signed(&key).unwrap();
    Ca { pem: cert.pem(), issuer: rcgen::Issuer::new(params, key) }
}

impl Ca {
    fn issue(&self, name: &str, purpose: rcgen::ExtendedKeyUsagePurpose) -> Leaf {
        let mut params = rcgen::CertificateParams::new(vec![name.to_string()]).unwrap();
        params.extended_key_usages = vec![purpose];
        let key = rcgen::KeyPair::generate().unwrap();
        let cert = params.signed_by(&key, &self.issuer).unwrap();
        Leaf { cert: cert.pem(), key: key.serialize_pem() }
    }
    fn server(&self, name: &str) -> Leaf {
        self.issue(name, rcgen::ExtendedKeyUsagePurpose::ServerAuth)
    }
    fn client(&self, name: &str) -> Leaf {
        self.issue(name, rcgen::ExtendedKeyUsagePurpose::ClientAuth)
    }
}

const INGEST_NAME: &str = "ingest.fleet.test";

/// The PKI of one test: the CA the gateway trusts for the ingest, the ingest's certificate, the CA the ingest trusts for
/// clients, and the gateway's client certificate. Every part can be swapped for a wrong one.
struct Pki {
    server_ca: Ca,
    server: Leaf,
    client_ca: Ca,
    client: Leaf,
}

fn pki() -> Pki {
    let server_ca = ca();
    let server = server_ca.server(INGEST_NAME);
    let client_ca = ca();
    let client = client_ca.client("gateway.fleet.test");
    Pki { server_ca, server, client_ca, client }
}

fn gateway_tls(trusted_ca: &str, client: &Leaf, name: &str) -> IngestTls {
    IngestTls::from_pem(trusted_ca.as_bytes(), client.cert.as_bytes(), client.key.as_bytes(), name).unwrap()
}

/// Read one whole HTTP request (head and the body its Content-Length names) from `c`, however it was split.
fn read_whole(c: &mut impl Read) -> Vec<u8> {
    let mut got = Vec::new();
    let mut chunk = [0u8; 4096];
    loop {
        let n = c.read(&mut chunk).unwrap_or(0);
        got.extend_from_slice(&chunk[..n]);
        let text = String::from_utf8_lossy(&got).to_string();
        let done = text.split_once("\r\n\r\n").is_some_and(|(head, body)| {
            let want = head.to_ascii_lowercase().split("content-length: ").nth(1)
                .and_then(|r| r.split("\r\n").next()).and_then(|v| v.trim().parse::<usize>().ok()).unwrap_or(0);
            body.len() >= want
        });
        if n == 0 || done {
            return got;
        }
    }
}

/// A fake ingest that speaks TLS 1.3 with `server` and requires a client certificate issued by `client_ca`, as the reference
/// ingest edge does (`infra/fleet/Caddyfile`). It records each request it decrypts whole and answers `status`; a connection
/// whose handshake fails records nothing.
fn tls_ingest(status: u16, server: &Leaf, client_ca: &Ca) -> (SocketAddr, Arc<Mutex<Vec<String>>>) {
    tls_ingest_answering(format!("HTTP/1.1 {status} X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n").into_bytes(), server, client_ca)
}

/// As [`tls_ingest`], answering each request with exactly these bytes.
fn tls_ingest_answering(answer: Vec<u8>, server: &Leaf, client_ca: &Ca) -> (SocketAddr, Arc<Mutex<Vec<String>>>) {
    let provider = Arc::new(rustls::crypto::ring::default_provider());
    let mut roots = rustls::RootCertStore::empty();
    roots.add(CertificateDer::from_pem_slice(client_ca.pem.as_bytes()).unwrap()).unwrap();
    let verifier = rustls::server::WebPkiClientVerifier::builder_with_provider(Arc::new(roots), provider.clone()).build().unwrap();
    let config = Arc::new(
        rustls::ServerConfig::builder_with_provider(provider)
            .with_protocol_versions(&[&rustls::version::TLS13])
            .unwrap()
            .with_client_cert_verifier(verifier)
            .with_single_cert(
                vec![CertificateDer::from_pem_slice(server.cert.as_bytes()).unwrap()],
                PrivateKeyDer::from_pem_slice(server.key.as_bytes()).unwrap(),
            )
            .unwrap(),
    );
    let l = TcpListener::bind("127.0.0.1:0").unwrap();
    let addr = l.local_addr().unwrap();
    let seen = Arc::new(Mutex::new(Vec::new()));
    let s2 = seen.clone();
    thread::spawn(move || {
        for c in l.incoming().flatten() {
            let _ = c.set_read_timeout(Some(std::time::Duration::from_secs(10)));
            let mut tls = rustls::StreamOwned::new(rustls::ServerConnection::new(config.clone()).unwrap(), c);
            let mut handshake_ok = true;
            while tls.conn.is_handshaking() {
                if tls.conn.complete_io(&mut tls.sock).is_err() {
                    handshake_ok = false;
                    break;
                }
            }
            if !handshake_ok {
                continue;
            }
            let got = read_whole(&mut tls);
            s2.lock().unwrap().push(String::from_utf8_lossy(&got).to_string());
            let _ = tls.write_all(&answer);
            tls.conn.send_close_notify();
            let _ = tls.conn.complete_io(&mut tls.sock);
        }
    });
    (addr, seen)
}

/// A listener that does not speak TLS: it records the raw bytes each connection sends, so a test can show the record never
/// crossed the network in the clear.
fn plain_listener() -> (SocketAddr, Arc<Mutex<Vec<u8>>>) {
    let l = TcpListener::bind("127.0.0.1:0").unwrap();
    let addr = l.local_addr().unwrap();
    let seen = Arc::new(Mutex::new(Vec::new()));
    let s2 = seen.clone();
    thread::spawn(move || {
        for mut c in l.incoming().flatten() {
            let _ = c.set_read_timeout(Some(std::time::Duration::from_millis(500)));
            let mut chunk = [0u8; 4096];
            if let Ok(n) = c.read(&mut chunk) {
                s2.lock().unwrap().extend_from_slice(&chunk[..n]);
            }
            let _ = c.write_all(b"HTTP/1.1 204 X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        }
    });
    (addr, seen)
}

struct Rig {
    gateway: SocketAddr,
    counters: Arc<neurone_fleet_gateway::Counters>,
    key_config: String,
    ingest_seen: Arc<Mutex<Vec<String>>>,
}

fn test_key() -> Value {
    key_with(6, 1)
}

/// A gateway key from `seed` with `key_id`, as `--generate` makes one.
fn key_with(seed: u8, key_id: u8) -> Value {
    ask(json!({ "op": "ohttpGenerateKey", "seed": hex(&[seed; 32]), "keyId": key_id })).unwrap()
}

fn gateway_key(key: &Value) -> GatewayKey {
    GatewayKey { key_config_hex: key["keyConfig"].as_str().unwrap().into(), private_key_hex: key["privateKey"].as_str().unwrap().into() }
}

/// A gateway with the one key [`GatewayKey`] built from these two hex strings, for the tests of what `serve` refuses.
fn one_key(key_config_hex: String, private_key_hex: &str) -> Config {
    Config { keys: vec![GatewayKey { key_config_hex, private_key_hex: private_key_hex.into() }], key_list_file: None, ingest: "x:1".into(), ingest_tls: any_tls() }
}

/// A gateway in front of `ingest`, reaching it with `tls`.
fn gateway(ingest: SocketAddr, tls: IngestTls) -> (SocketAddr, Arc<neurone_fleet_gateway::Counters>, String) {
    let key = test_key();
    let key_config = key["keyConfig"].as_str().unwrap().to_string();
    let (gw, counters) =
        serve("127.0.0.1:0", Config { keys: vec![gateway_key(&key)], key_list_file: None, ingest: ingest.to_string(), ingest_tls: tls }).unwrap();
    (gw, counters, key_config)
}

fn rig(ingest_status: u16) -> Rig {
    let p = pki();
    let (ingest, ingest_seen) = tls_ingest(ingest_status, &p.server, &p.client_ca);
    let (gateway, counters, key_config) = gateway(ingest, gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME));
    Rig { gateway, counters, key_config, ingest_seen }
}

/// Any valid client configuration, for tests that never reach the ingest.
fn any_tls() -> IngestTls {
    let p = pki();
    gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME)
}

fn http(addr: SocketAddr, method: &str, path: &str, content_type: Option<&str>, body: &[u8]) -> (u16, String, Vec<u8>) {
    let mut s = TcpStream::connect(addr).unwrap();
    let mut head = format!("{method} {path} HTTP/1.1\r\nHost: g\r\nContent-Length: {}\r\n", body.len());
    if let Some(ct) = content_type {
        head.push_str(&format!("Content-Type: {ct}\r\n"));
    }
    s.write_all(format!("{head}\r\n").as_bytes()).unwrap();
    s.write_all(body).unwrap();
    let mut out = Vec::new();
    s.read_to_end(&mut out).unwrap();
    let split = out.windows(4).position(|w| w == b"\r\n\r\n").unwrap();
    let head = String::from_utf8_lossy(&out[..split]).to_string();
    let status = head.split(' ').nth(1).unwrap().parse().unwrap();
    (status, head, out[split + 4..].to_vec())
}

fn seal(r: &Rig, method: &str, path: &str, token: &str, extra: Value) -> Value {
    let mut headers = vec![json!(["X-NP-Device-Token", token]), json!(["Content-Type", "application/octet-stream"])];
    headers.extend(extra.as_array().unwrap().iter().cloned());
    ask(json!({
        "op": "ohttpSeal", "keyConfig": r.key_config, "method": method, "scheme": "https", "authority": "fleet.example",
        "path": path, "headers": headers, "body": hex(b"the record"), "entropy": hex(&[2u8; 32]),
    }))
    .unwrap()
}

fn inner_status(sealed: &Value, response: &[u8]) -> u16 {
    ask(json!({ "op": "ohttpOpen", "enc": sealed["enc"], "secret": sealed["secret"], "response": hex(response) })).unwrap()["status"]
        .as_u64()
        .unwrap() as u16
}

// @verifies REQ-SHDR-07#a
#[test]
fn a_sealed_record_reaches_the_ingest_with_the_token_and_nothing_else_the_sender_wrote() {
    let r = rig(204);
    let sealed = seal(&r, "POST", "/v1/shdr", "tok123", json!([["X-Forwarded-For", "203.0.113.9"], ["Cookie", "a=b"]]));
    let (status, _, body) = http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(status, 200);
    assert_eq!(inner_status(&sealed, &body), 204);
    let seen = r.ingest_seen.lock().unwrap();
    let got = seen.last().unwrap().to_ascii_lowercase();
    assert!(got.starts_with("post /v1/shdr "));
    assert!(got.contains("x-np-device-token: tok123"));
    assert!(got.contains("the record"));
    assert!(!got.contains("203.0.113.9") && !got.contains("cookie") && !got.contains("x-forwarded-for"), "nothing but the allowed headers is passed on");
    assert_eq!(r.counters.forwarded.load(Ordering::Relaxed), 1);
}

// @verifies REQ-SHDR-07#c
#[test]
fn the_ingests_refusal_and_its_absence_are_sealed_answers_not_successes() {
    let r = rig(500);
    let sealed = seal(&r, "POST", "/v1/shdr", "t", json!([]));
    let (status, _, body) = http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!((status, inner_status(&sealed, &body)), (200, 500));

    // An ingest that is not there: a sealed 502, never a hang or a plain error that the relay could read.
    let dead = TcpListener::bind("127.0.0.1:0").unwrap().local_addr().unwrap();
    let (gw, _, _) = gateway(dead, any_tls());
    let (status, _, body) = http(gw, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!((status, inner_status(&sealed, &body)), (200, 502));
}

/// The opened answer to one upload when the ingest gives exactly `answer`, and the sealed answer's length.
fn upload_answered(answer: Vec<u8>) -> (Value, usize) {
    let p = pki();
    let (ingest, ingest_seen) = tls_ingest_answering(answer, &p.server, &p.client_ca);
    let (gateway, counters, key_config) = gateway(ingest, gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME));
    let r = Rig { gateway, counters, key_config, ingest_seen };
    let sealed = seal(&r, "POST", "/v1/shdr", "t", json!([]));
    let (status, _, body) = http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(status, 200);
    assert_eq!(r.ingest_seen.lock().unwrap().len(), 1);
    let opened = ask(json!({ "op": "ohttpOpen", "enc": sealed["enc"], "secret": sealed["secret"], "response": hex(&body) })).unwrap();
    (opened, body.len())
}

// @verifies REQ-SHDR-27#d,e
#[test]
fn the_ingests_list_comes_back_whole_inside_the_seal_and_the_length_does_not_count_it() {
    let list = |n: u8| -> Vec<u8> {
        let set: Vec<_> = (1..=n).map(|s| json!({ "kind": "SOCKET", "socket": s, "partType": "SOCKET", "faultType": "contact_wear", "modelVersion": "p1-0" })).collect();
        unhex(ask(json!({ "op": "predictionsEncode", "entries": set })).unwrap()["list"].as_str().unwrap())
    };
    let answer = |body: &[u8]| {
        let mut a = format!("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: {}\r\nConnection: close\r\n\r\n", body.len()).into_bytes();
        a.extend_from_slice(body);
        a
    };
    let mut lengths = vec![];
    for n in [0, 1, 20] {
        let body = list(n);
        let (opened, sealed_len) = upload_answered(answer(&body));
        assert_eq!(opened["status"], 200);
        assert_eq!(opened["body"], hex(&body));
        assert_eq!(opened["headers"], json!([["content-type", "application/octet-stream"]]));
        lengths.push(sealed_len);
    }
    let (bare, bare_len) = upload_answered(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".to_vec());
    assert_eq!((&bare["body"], &bare["headers"]), (&json!(""), &json!([])), "a 200 with no list is told from an empty list");
    assert!(lengths.iter().all(|l| *l == bare_len), "the relay can count a helmet's faults: {lengths:?}, {bare_len}");

    // The longest list the form can carry passes the gateway's cap on an answer.
    let longest = vec![0x41; neurone_npps_core::predictions::MAX_LEN];
    assert_eq!(upload_answered(answer(&longest)).0["body"], hex(&longest));
}

// @verifies REQ-SHDR-27#e
#[test]
fn an_answer_cut_short_or_of_another_type_brings_no_list() {
    let (cut, _) = upload_answered(b"HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: 10\r\n\r\nNPPF".to_vec());
    assert_eq!((&cut["status"], &cut["body"]), (&json!(502), &json!("")), "half a list must not be sealed as the list");
    let (html, _) = upload_answered(b"HTTP/1.1 503 X\r\nContent-Type: text/html\r\nContent-Length: 5\r\n\r\nsorry".to_vec());
    assert_eq!((&html["status"], &html["body"]), (&json!(503), &json!("")));
}

// @verifies REQ-SHDR-07#e
#[test]
fn the_gateway_is_not_an_open_proxy() {
    let r = rig(204);
    for (method, path) in [("GET", "/v1/shdr"), ("POST", "/admin"), ("POST", "/v1/shdr/../x")] {
        let sealed = seal(&r, method, path, "t", json!([]));
        let (status, _, body) = http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
        assert_eq!((status, inner_status(&sealed, &body)), (200, 403), "{method} {path}");
    }
    assert!(r.ingest_seen.lock().unwrap().is_empty(), "nothing was passed on");
}

// @verifies REQ-SHDR-07#e
#[test]
fn a_message_that_does_not_open_or_is_not_one_is_refused_without_reaching_the_ingest() {
    let r = rig(204);
    let sealed = seal(&r, "POST", "/v1/shdr", "t", json!([]));
    let mut bytes = unhex(sealed["request"].as_str().unwrap());
    *bytes.last_mut().unwrap() ^= 1;
    assert_eq!(http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &bytes).0, 400);
    assert_eq!(http(r.gateway, "POST", "/gateway", Some("application/json"), &bytes).0, 415);
    assert_eq!(http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), b"short").0, 400);
    assert_eq!(http(r.gateway, "GET", "/gateway", None, b"").0, 405);
    assert_eq!(http(r.gateway, "GET", "/other", None, b"").0, 404);
    assert!(r.ingest_seen.lock().unwrap().is_empty());
}

// @verifies REQ-SHDR-07#f
#[test]
fn the_key_configuration_is_published_and_the_gateway_answers_health() {
    let r = rig(204);
    let (status, head, body) = http(r.gateway, "GET", "/ohttp-keys", None, b"");
    assert_eq!(status, 200);
    assert!(head.to_ascii_lowercase().contains("content-type: application/ohttp-keys"));
    assert_eq!(&body[..2], &((r.key_config.len() / 2) as u16).to_be_bytes());
    assert_eq!(hex(&body[2..]), r.key_config);
    assert_eq!(http(r.gateway, "GET", "/healthz", None, b"").0, 200);
}

// @verifies REQ-SHDR-07#d
#[test]
fn the_gateway_refuses_to_start_on_a_key_that_is_not_hex() {
    let bad = serve("127.0.0.1:0", one_key("zz".into(), "00"));
    assert!(bad.is_err());
}

// @verifies REQ-SHDR-07#d
#[test]
fn the_gateway_refuses_to_start_on_a_key_configuration_its_16_bit_length_cannot_carry() {
    // 65536 bytes is 131072 hex digits: one byte past what the /ohttp-keys length prefix can say.
    let too_long = "00".repeat(65536);
    let bad = serve("127.0.0.1:0", one_key(too_long, "00"));
    assert!(bad.is_err());
    let largest = "00".repeat(65535);
    assert!(serve("127.0.0.1:0", one_key(largest, "00")).is_ok());
}

// ── The hop to the ingest is mutual TLS (OI-PRIV-49; REQ-SHDR-07 (j)) ─────────────────────────────────────────────────────

/// Send one sealed record through `gw` and return the status the gateway sealed in its answer.
fn upload_through(gw: SocketAddr, key_config: &str) -> u16 {
    let r = Rig { gateway: gw, counters: Arc::default(), key_config: key_config.into(), ingest_seen: Arc::default() };
    let sealed = seal(&r, "POST", "/v1/shdr", "tok123", json!([]));
    let (status, _, body) = http(gw, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(status, 200);
    inner_status(&sealed, &body)
}

// @verifies REQ-SHDR-07#j
#[test]
fn the_record_reaches_the_ingest_over_tls_with_the_ingests_name_as_host() {
    let r = rig(204);
    let sealed = seal(&r, "POST", "/v1/shdr", "tok123", json!([]));
    let (_, _, body) = http(r.gateway, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap()));
    assert_eq!(inner_status(&sealed, &body), 204);
    let got = r.ingest_seen.lock().unwrap().last().unwrap().to_ascii_lowercase();
    assert!(got.contains(&format!("host: {INGEST_NAME}\r\n")), "Host names the ingest, as its certificate does: {got}");
}

// @verifies REQ-SHDR-07#j
#[test]
fn an_ingest_that_does_not_speak_tls_never_receives_the_record_in_the_clear() {
    let (plain, raw) = plain_listener();
    let (gw, counters, key_config) = gateway(plain, any_tls());
    assert_eq!(upload_through(gw, &key_config), 502, "no plain fallback");
    thread::sleep(std::time::Duration::from_millis(200));
    let raw = raw.lock().unwrap();
    assert!(!raw.is_empty(), "the gateway did connect (a TLS ClientHello)");
    assert_eq!(raw[0], 0x16, "the first byte is a TLS handshake record, not HTTP");
    let text = String::from_utf8_lossy(&raw).to_ascii_lowercase();
    assert!(!text.contains("the record") && !text.contains("tok123") && !text.contains("post /v1/shdr"));
    assert_eq!(counters.ingest_failed.load(Ordering::Relaxed), 1);
}

// @verifies REQ-SHDR-07#j
#[test]
fn an_ingest_whose_certificate_another_ca_issued_or_that_names_another_host_is_refused() {
    let p = pki();
    // Signed by a CA the gateway does not trust: the public roots are not trusted either, only the CA it is given.
    let stranger = ca();
    let (ingest, seen) = tls_ingest(204, &stranger.server(INGEST_NAME), &p.client_ca);
    let (gw, _, key_config) = gateway(ingest, gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME));
    assert_eq!(upload_through(gw, &key_config), 502);
    assert!(seen.lock().unwrap().is_empty());

    // The right CA, the wrong name.
    let (ingest, seen) = tls_ingest(204, &p.server_ca.server("other.fleet.test"), &p.client_ca);
    let (gw, _, key_config) = gateway(ingest, gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME));
    assert_eq!(upload_through(gw, &key_config), 502);
    assert!(seen.lock().unwrap().is_empty());
}

// @verifies REQ-SHDR-07#j
#[test]
fn an_ingest_that_requires_a_gateway_certificate_refuses_one_from_another_ca() {
    let p = pki();
    let (ingest, seen) = tls_ingest(204, &p.server, &p.client_ca);
    let imposter = ca().client("gateway.fleet.test");
    let (gw, _, key_config) = gateway(ingest, gateway_tls(&p.server_ca.pem, &imposter, INGEST_NAME));
    assert_eq!(upload_through(gw, &key_config), 502);
    assert!(seen.lock().unwrap().is_empty(), "the ingest accepted nothing from a client it does not know");
}

// @verifies REQ-SHDR-07#j
#[test]
fn the_tls_configuration_needs_a_ca_a_client_certificate_and_its_key() {
    let p = pki();
    let ok = |ca: &str, cert: &str, key: &str, name: &str| IngestTls::from_pem(ca.as_bytes(), cert.as_bytes(), key.as_bytes(), name).is_ok();
    assert!(ok(&p.server_ca.pem, &p.client.cert, &p.client.key, INGEST_NAME));
    assert!(!ok("", &p.client.cert, &p.client.key, INGEST_NAME), "no CA");
    assert!(!ok(&p.server_ca.pem, "", &p.client.key, INGEST_NAME), "no client certificate");
    assert!(!ok(&p.server_ca.pem, &p.client.cert, "", INGEST_NAME), "no client key");
    assert!(!ok(&p.server_ca.pem, &p.client.cert, &ca().client("x").key, INGEST_NAME), "a key that is not the certificate's");
    assert!(!ok(&p.server_ca.pem, &p.client.cert, &p.client.key, "not a name!"), "no usable ingest name");
}

// ── Several keys and the signed key list (NP-INFRA-001 §3.3c; REQ-SHDR-20) ─────────────────────────────────────────────────

/// A directory of its own under the system's temporary directory, for files a test writes.
fn scratch(name: &str) -> std::path::PathBuf {
    let d = std::env::temp_dir().join(format!("np-gateway-{name}-{}", std::process::id()));
    let _ = std::fs::remove_dir_all(&d);
    std::fs::create_dir_all(&d).unwrap();
    d
}

// @verifies REQ-SHDR-20#e
#[test]
fn a_gateway_holding_two_keys_opens_a_request_sealed_to_either_and_refuses_a_key_it_does_not_hold() {
    let p = pki();
    let (ingest, seen) = tls_ingest(204, &p.server, &p.client_ca);
    let (new, old, stranger) = (key_with(7, 2), key_with(6, 1), key_with(8, 3));
    let (gw, counters) = serve(
        "127.0.0.1:0",
        Config { keys: vec![gateway_key(&new), gateway_key(&old)], key_list_file: None, ingest: ingest.to_string(), ingest_tls: gateway_tls(&p.server_ca.pem, &p.client, INGEST_NAME) },
    )
    .unwrap();
    // The retiring key keeps working beside its successor, so a phone on either is answered.
    assert_eq!(upload_through(gw, new["keyConfig"].as_str().unwrap()), 204);
    assert_eq!(upload_through(gw, old["keyConfig"].as_str().unwrap()), 204);
    assert_eq!(seen.lock().unwrap().len(), 2);
    // A key id the gateway does not hold opens nothing and reaches nothing.
    let r = Rig { gateway: gw, counters: Arc::default(), key_config: stranger["keyConfig"].as_str().unwrap().into(), ingest_seen: Arc::default() };
    let sealed = seal(&r, "POST", "/v1/shdr", "t", json!([]));
    assert_eq!(http(gw, "POST", "/gateway", Some("message/ohttp-req"), &unhex(sealed["request"].as_str().unwrap())).0, 400);
    assert_eq!(seen.lock().unwrap().len(), 2);
    assert_eq!(counters.refused.load(Ordering::Relaxed), 1);
    // `/ohttp-keys` lists every key held, each behind its length, in the order configured.
    let (status, _, body) = http(gw, "GET", "/ohttp-keys", None, b"");
    assert_eq!(status, 200);
    let (a, b) = (unhex(new["keyConfig"].as_str().unwrap()), unhex(old["keyConfig"].as_str().unwrap()));
    let mut want = (a.len() as u16).to_be_bytes().to_vec();
    want.extend(&a);
    want.extend((b.len() as u16).to_be_bytes());
    want.extend(&b);
    assert_eq!(body, want);
}

// @verifies REQ-SHDR-20#e
#[test]
fn the_gateway_refuses_to_start_with_no_key_or_two_keys_of_one_id() {
    let none = Config { keys: vec![], key_list_file: None, ingest: "x:1".into(), ingest_tls: any_tls() };
    assert!(serve("127.0.0.1:0", none).is_err());
    let twins = Config { keys: vec![gateway_key(&key_with(6, 1)), gateway_key(&key_with(7, 1))], key_list_file: None, ingest: "x:1".into(), ingest_tls: any_tls() };
    assert!(serve("127.0.0.1:0", twins).is_err(), "a request names its key by the id alone");
}

// @verifies REQ-SHDR-20#e
#[test]
fn the_signed_list_is_served_at_keys_as_the_file_holds_it_and_read_again_each_time() {
    let dir = scratch("keys");
    let file = dir.join("key-list.bin");
    std::fs::write(&file, b"first list").unwrap();
    let cfg = |list: Option<std::path::PathBuf>| Config { keys: vec![gateway_key(&test_key())], key_list_file: list, ingest: "x:1".into(), ingest_tls: any_tls() };
    let (gw, _) = serve("127.0.0.1:0", cfg(Some(file.clone()))).unwrap();
    let (status, head, body) = http(gw, "GET", "/keys", None, b"");
    assert_eq!((status, body.as_slice()), (200, b"first list".as_slice()));
    assert!(head.to_ascii_lowercase().contains("cache-control: no-store"));
    // A list signed again replaces the old one without a restart.
    std::fs::write(&file, b"second list").unwrap();
    assert_eq!(http(gw, "GET", "/keys", None, b"").2, b"second list");
    assert_eq!(http(gw, "POST", "/keys", None, b"").0, 405);
    // A list configured but unreadable is a 503, so a phone keeps what it has; none configured is a 404.
    std::fs::remove_file(&file).unwrap();
    assert_eq!(http(gw, "GET", "/keys", None, b"").0, 503);
    let (bare, _) = serve("127.0.0.1:0", cfg(None)).unwrap();
    assert_eq!(http(bare, "GET", "/keys", None, b"").0, 404);
}

/// Run the signing tool with `args`; its exit status and what it printed.
fn keylist(args: &[&str]) -> (bool, String) {
    let out = std::process::Command::new(env!("CARGO_BIN_EXE_neurone-fleet-keylist")).args(args).output().unwrap();
    (out.status.success(), format!("{}{}", String::from_utf8_lossy(&out.stdout), String::from_utf8_lossy(&out.stderr)))
}

// @verifies REQ-SHDR-20#f
#[test]
fn the_signing_tool_writes_only_a_list_that_verifies_and_the_core_opens_it() {
    let dir = scratch("tool");
    let path = |n: &str| dir.join(n).to_string_lossy().to_string();
    let (new, old) = (key_with(7, 2)["keyConfig"].as_str().unwrap().to_string(), key_with(6, 1)["keyConfig"].as_str().unwrap().to_string());

    // A seed file, readable by its owner only, and its public half.
    let (ok, said) = keylist(&["generate", &path("seed")]);
    assert!(ok, "{said}");
    use std::os::unix::fs::PermissionsExt;
    assert_eq!(std::fs::metadata(path("seed")).unwrap().permissions().mode() & 0o777, 0o600);
    let (ok, public_key) = keylist(&["public", &path("seed")]);
    assert!(ok);
    let public_key = public_key.trim().to_string();
    assert!(said.contains(&public_key), "generate printed the same public key");

    // Signed with the seed: the core opens it and names the newest key first.
    let (ok, said) = keylist(&["sign", &path("seed"), &path("list"), "--config", &new, "--config", &old, "--issued", "1800000000", "--valid-for", "86400"]);
    assert!(ok, "{said}");
    assert!(said.contains("issued=1800000000 notAfter=1800086400 keyIds=2,1"), "{said}");
    let list = std::fs::read(path("list")).unwrap();
    let opened = ask(json!({ "op": "ohttpKeyListOpen", "list": hex(&list), "publicKey": public_key, "now": 1_800_000_100u64 })).unwrap();
    assert_eq!(opened["keyConfig"], new);
    assert!(keylist(&["verify", &path("list"), &public_key]).0);
    assert!(!keylist(&["sign", &path("seed"), &path("list"), "--config", &new]).0, "an existing list is never overwritten");
    assert!(!keylist(&["sign", &path("seed"), &path("none"), "--issued", "1"]).0, "a list names at least one key");

    // Signed elsewhere: the body, a signature made over it (here by the core, standing in for the hardware), and the join.
    assert!(keylist(&["body", &path("body"), "--config", &new, "--issued", "1800000000"]).0);
    let body = std::fs::read(path("body")).unwrap();
    let seed_hex = std::fs::read_to_string(path("seed")).unwrap();
    let seed: [u8; 32] = unhex(seed_hex.trim()).try_into().unwrap();
    let not_after = u64::from_be_bytes(body[25..33].try_into().unwrap());
    let reference = neurone_npps_core::ohttp_key_list::encode_key_list(&seed, 1_800_000_000, not_after, &[unhex(&new)]).unwrap();
    assert_eq!(&reference[..reference.len() - 64], body.as_slice(), "the body is exactly what is signed");
    std::fs::write(path("sig"), &reference[reference.len() - 64..]).unwrap();
    let other_key = hex(&neurone_npps_core::ohttp_key_list::key_list_public_key(&[9u8; 32]));
    assert!(!keylist(&["assemble", &path("body"), &path("sig"), &other_key, &path("wrong")]).0, "refused under another public key");
    assert!(!std::path::Path::new(&path("wrong")).exists(), "and nothing written");
    let (ok, said) = keylist(&["assemble", &path("body"), &path("sig"), &public_key, &path("joined")]);
    assert!(ok, "{said}");
    assert_eq!(std::fs::read(path("joined")).unwrap(), reference);
}

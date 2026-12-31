//! The Oblivious HTTP gateway in front of the SHDR fleet ingest (RFC 9458; `NP-INFRA-001` §3.3b; `REQ-SHDR-07`; `OI-FLEET-01` (1)).
//!
//! A helmet's record arrives here sealed to this gateway's key, by way of a **relay** run by someone else. The gateway opens it,
//! forwards the one request it may (`POST /v1/shdr`) to the ingest service on the internal network, and seals the answer, with
//! the body the ingest gave it: the helmet's predicted faults (`REQ-SHDR-27`, `NP-INFRA-001` §3.3g (7)). It
//! sees the relay's address and the record, never the phone's address; the relay sees the phone's address and ciphertext, never
//! the record. **That only holds while one party does not run both**, and nothing here can check it.
//!
//! It keeps nothing: no log line is written per request, no address, token or body is stored, and the only thing it ever prints
//! is a count at shutdown. The sealing is the shared core's (`neurone_npps_core::ohttp`, `CLAUDE.md` §22); this file is HTTP
//! plumbing around it.
//!
//! **The hop to the ingest is mutual TLS** (`OI-PRIV-49`, the principal 2026-11-26; `REQ-SHDR-07` (j)). The opened record and
//! its permanent device token are the whole fleet database as it is written, so they do not cross the internal network in the
//! clear: the gateway speaks TLS 1.3 only (`rustls`, `ring` provider), trusts only the CA it is given (no public roots), checks
//! the ingest's certificate against the name it is given, and presents its own certificate so the ingest can refuse anything
//! that is not a gateway. There is no plain fallback: a handshake that fails is a sealed 502 and the record is not sent.
//!
//! **It holds one or more keys** (`NP-INFRA-001` §3.3c, `REQ-SHDR-20` (e)) and opens a request with the key whose `key_id` the
//! request names (RFC 9458 §4.3), so a retiring key keeps working while phones move to its successor. Which key a phone uses
//! comes from NeurOne's signed key list, which this serves at `GET /keys` and the relay carries; the list is signed offline
//! (`neurone-fleet-keylist`), never here.
//!
//! | route | |
//! |---|---|
//! | `POST /gateway` with `Content-Type: message/ohttp-req` | `200 message/ohttp-res` (the ingest's status and body are *inside* it), or `400` when the message names no key held here or does not open |
//! | `GET /ohttp-keys` | `200 application/ohttp-keys`: every key configuration held, each length-prefixed, in the order configured |
//! | `GET /keys` | `200`: the signed key list, the file's bytes as they are; `404` when none is configured, `503` when it cannot be read |
//! | `GET /healthz` | `200` |

use neurone_npps_core::api::migration_secret_json;
use rustls::pki_types::pem::PemObject;
use rustls::pki_types::{CertificateDer, PrivateKeyDer, ServerName};
use serde_json::{json, Value};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpListener, TcpStream, ToSocketAddrs};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::Arc;
use std::thread;
use std::time::Duration;

/// The one request the gateway will pass on. Anything else sealed to it is answered `403` inside the seal and goes nowhere, so the
/// gateway cannot be used to reach another service on the internal network.
pub const ALLOWED_METHOD: &str = "POST";
pub const ALLOWED_PATH: &str = "/v1/shdr";
/// Header fields passed to the ingest. Everything else the sender wrote is dropped.
pub const FORWARDED_HEADERS: [&str; 2] = ["x-np-device-token", "content-type"];

const MAX_HEAD: usize = 8 * 1024;
const MAX_BODY: usize = 1024 * 1024;
const TIMEOUT: Duration = Duration::from_secs(10);
/// The most of an ingest answer that is read: a head as long as one this service takes, and the longest prediction list
/// (`predictions::MAX_LEN`), which is the longest body the ingest sends. An answer past it is not one the ingest gives.
const MAX_ANSWER: usize = MAX_HEAD + neurone_npps_core::predictions::MAX_LEN;
/// The one content type of an ingest answer that is passed on, so the ingest's edge cannot put text of its own inside the seal.
const ANSWER_TYPE: &str = neurone_npps_core::predictions::CONTENT_TYPE;

/// One of the gateway's keys: its configuration and its private key, hex. The configuration's first byte is the key's
/// `key_id`, which a sealed request names (RFC 9458 §3.1, §4.3).
#[derive(Clone)]
pub struct GatewayKey {
    pub key_config_hex: String,
    pub private_key_hex: String,
}

pub struct Config {
    /// Every key the gateway opens requests with, newest first (`REQ-SHDR-20` (e)): at least one, and no two with one `key_id`.
    pub keys: Vec<GatewayKey>,
    /// The signed key list served at `GET /keys` (`NP-INFRA-001` §3.3c). Read at each request, so a list signed again replaces
    /// the old one without a restart. `None` answers 404.
    pub key_list_file: Option<std::path::PathBuf>,
    /// `host:port` of the ingest service on the internal network, reached over [`IngestTls`].
    pub ingest: String,
    pub ingest_tls: IngestTls,
}

/// A key as `serve` checked it: its `key_id`, and its configuration as bytes for `/ohttp-keys`.
struct HeldKey {
    id: u8,
    config: Vec<u8>,
    key: GatewayKey,
}

struct Gateway {
    keys: Vec<HeldKey>,
    key_list_file: Option<std::path::PathBuf>,
    ingest: String,
    ingest_tls: IngestTls,
}

/// How the gateway reaches the ingest: mutual TLS 1.3 against one private CA (`REQ-SHDR-07` (j)).
#[derive(Clone)]
pub struct IngestTls {
    config: Arc<rustls::ClientConfig>,
    server_name: ServerName<'static>,
}

impl IngestTls {
    /// From PEM text: the CA that issues the ingest's certificate (the only root trusted), the gateway's own certificate chain
    /// and private key (presented to the ingest), and the name the ingest's certificate must carry, which is also sent as
    /// `Host`. Any part missing or unreadable is an error: there is no configuration without a client certificate.
    pub fn from_pem(ca_pem: &[u8], chain_pem: &[u8], key_pem: &[u8], server_name: &str) -> Result<Self, String> {
        let mut roots = rustls::RootCertStore::empty();
        for cert in CertificateDer::pem_slice_iter(ca_pem) {
            roots.add(cert.map_err(|e| format!("the ingest CA: {e}"))?).map_err(|e| format!("the ingest CA: {e}"))?;
        }
        if roots.is_empty() {
            return Err("the ingest CA file holds no certificate".into());
        }
        let chain: Vec<CertificateDer<'static>> =
            CertificateDer::pem_slice_iter(chain_pem).collect::<Result<_, _>>().map_err(|e| format!("the gateway certificate: {e}"))?;
        if chain.is_empty() {
            return Err("the gateway certificate file holds no certificate".into());
        }
        let key = PrivateKeyDer::from_pem_slice(key_pem).map_err(|e| format!("the gateway private key: {e}"))?;
        let name = ServerName::try_from(server_name.to_string()).map_err(|e| format!("the ingest name: {e}"))?;
        let config = rustls::ClientConfig::builder_with_provider(Arc::new(rustls::crypto::ring::default_provider()))
            .with_protocol_versions(&[&rustls::version::TLS13])
            .map_err(|e| e.to_string())?
            .with_root_certificates(roots)
            .with_client_auth_cert(chain, key)
            .map_err(|e| format!("the gateway certificate and key: {e}"))?;
        Ok(IngestTls { config: Arc::new(config), server_name: name })
    }

    fn host(&self) -> String {
        match &self.server_name {
            ServerName::DnsName(d) => d.as_ref().to_string(),
            ServerName::IpAddress(ip) => std::net::IpAddr::from(*ip).to_string(),
            _ => String::new(),
        }
    }
}

#[derive(Default)]
pub struct Counters {
    pub forwarded: AtomicU64,
    pub refused: AtomicU64,
    pub ingest_failed: AtomicU64,
}

/// As [`ask`], with the request's secrets beside it as bytes and the answer's secrets beside the answer (`SWR-MG-32` (a)):
/// the gateway's private key and the response secret are never text, because the core refuses a key given as hex
/// (`SWR-MG-32` (h)). The secrets are bytes in a buffer this overwrites; no table slot is
/// used, so a gateway answering many requests at once is not bounded by the table's cap (`UC-197`).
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

fn unhex(text: &str) -> Vec<u8> {
    text.as_bytes().chunks(2).map(|c| u8::from_str_radix(std::str::from_utf8(c).unwrap_or("0"), 16).unwrap_or(0)).collect()
}

fn random(count: usize) -> Vec<u8> {
    let mut b = vec![0u8; count];
    std::fs::File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut b)).expect("the system random source is unreadable");
    b
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

// ── A small HTTP/1.1 reader ─────────────────────────────────────────────────────────────────────────────────────────

struct Head {
    method: String,
    path: String,
    content_type: Option<String>,
    content_length: Option<usize>,
}

fn read_request(stream: &mut TcpStream) -> Result<(Head, Vec<u8>), u16> {
    let mut buf = Vec::new();
    let mut chunk = [0u8; 2048];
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
    let (mut content_type, mut content_length) = (None, None);
    for l in lines {
        let Some((k, v)) = l.split_once(':') else { return Err(400) };
        match k.trim().to_ascii_lowercase().as_str() {
            "content-type" => content_type = Some(v.trim().to_string()),
            "content-length" => content_length = Some(v.trim().parse::<usize>().map_err(|_| 400u16)?),
            "transfer-encoding" => return Err(411), // a length, not chunks
            _ => {}
        }
    }
    let mut body = buf[end + 4..].to_vec();
    let want = content_length.unwrap_or(0);
    if want > MAX_BODY {
        return Err(413);
    }
    while body.len() < want {
        match stream.read(&mut chunk) {
            Ok(0) | Err(_) => return Err(400),
            Ok(n) => body.extend_from_slice(&chunk[..n]),
        }
    }
    body.truncate(want);
    Ok((Head { method, path, content_type, content_length }, body))
}

fn reply(stream: &mut TcpStream, status: u16, content_type: &str, body: &[u8]) {
    let reason = match status {
        200 => "OK",
        400 => "Bad Request",
        404 => "Not Found",
        405 => "Method Not Allowed",
        411 => "Length Required",
        413 => "Payload Too Large",
        415 => "Unsupported Media Type",
        431 => "Request Header Fields Too Large",
        _ => "Error",
    };
    let head = format!(
        "HTTP/1.1 {status} {reason}\r\nContent-Type: {content_type}\r\nContent-Length: {}\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
        body.len()
    );
    let _ = stream.write_all(head.as_bytes()).and_then(|_| stream.write_all(body));
}

// ── Forwarding to the ingest ────────────────────────────────────────────────────────────────────────────────────────

/// What the ingest answered: its status, and its body when it gave one.
struct IngestAnswer {
    status: u16,
    /// Present only with [`ANSWER_TYPE`], and then whole. An empty body with that type is `Some`.
    body: Option<Vec<u8>>,
}

impl IngestAnswer {
    /// The gateway's own answer when the ingest gave none it can pass on.
    fn none() -> Self {
        IngestAnswer { status: 502, body: None }
    }
}

/// An ingest answer read whole, or a 502: an answer cut short, or longer than [`MAX_ANSWER`], is not passed on in part. The
/// phone then keeps its record and sends it again, which the ingest takes as the resend it is.
fn read_answer(answer: &[u8]) -> IngestAnswer {
    let Some(end) = answer.windows(4).position(|w| w == b"\r\n\r\n") else { return IngestAnswer::none() };
    let Ok(head) = std::str::from_utf8(&answer[..end]) else { return IngestAnswer::none() };
    let mut lines = head.split("\r\n");
    let Some(status) = lines.next().and_then(|l| l.split(' ').nth(1)).and_then(|c| c.parse::<u16>().ok()) else {
        return IngestAnswer::none();
    };
    let (mut length, mut typed) = (0usize, false);
    for (k, v) in lines.filter_map(|l| l.split_once(':')) {
        match k.trim().to_ascii_lowercase().as_str() {
            "content-length" => match v.trim().parse() {
                Ok(n) => length = n,
                Err(_) => return IngestAnswer::none(),
            },
            "content-type" => typed = v.trim() == ANSWER_TYPE,
            "transfer-encoding" => return IngestAnswer::none(),
            _ => {}
        }
    }
    let body = &answer[end + 4..];
    if body.len() < length {
        return IngestAnswer::none();
    }
    IngestAnswer { status, body: typed.then(|| body[..length].to_vec()) }
}

/// POST the opened record to the ingest over mutual TLS and return its answer (502 when it could not be reached, or the
/// handshake failed: a wrong CA, a wrong name, a refused client certificate, a peer that does not speak TLS). No header the
/// sender chose beyond [`FORWARDED_HEADERS`] is passed on, and no address: the ingest sees this gateway. Nothing is written
/// before the handshake completes, so a failed one sends no part of the record.
fn forward(ingest: &str, tls: &IngestTls, headers: &[(String, String)], body: &[u8]) -> IngestAnswer {
    let none = IngestAnswer::none;
    let Some(addr) = ingest.to_socket_addrs().ok().and_then(|mut a| a.next()) else { return none() };
    let Ok(tcp) = TcpStream::connect_timeout(&addr, TIMEOUT) else { return none() };
    let _ = tcp.set_read_timeout(Some(TIMEOUT));
    let _ = tcp.set_write_timeout(Some(TIMEOUT));
    let Ok(conn) = rustls::ClientConnection::new(tls.config.clone(), tls.server_name.clone()) else { return none() };
    let mut s = rustls::StreamOwned::new(conn, tcp);
    // Finish the handshake first, so the record is never queued behind one that may fail.
    while s.conn.is_handshaking() {
        if s.conn.complete_io(&mut s.sock).is_err() {
            return none();
        }
    }
    let mut req = format!("POST {ALLOWED_PATH} HTTP/1.1\r\nHost: {}\r\nConnection: close\r\nContent-Length: {}\r\n", tls.host(), body.len());
    for (k, v) in headers {
        if FORWARDED_HEADERS.contains(&k.as_str()) && !v.contains(['\r', '\n']) {
            req.push_str(&format!("{k}: {v}\r\n"));
        }
    }
    req.push_str("\r\n");
    let mut message = req.into_bytes();
    message.extend_from_slice(body);
    if s.write_all(&message).and_then(|_| s.flush()).is_err() {
        return none();
    }
    // A peer that closes without close_notify ends the read with an error; whatever arrived before it is kept, and
    // `read_answer` refuses an answer that is not whole.
    let mut answer = Vec::new();
    let _ = (&mut s).take(MAX_ANSWER as u64).read_to_end(&mut answer);
    read_answer(&answer)
}

// ── The gateway ─────────────────────────────────────────────────────────────────────────────────────────────────────

fn handle(mut stream: TcpStream, cfg: &Gateway, counters: &Counters) {
    let _ = stream.set_read_timeout(Some(TIMEOUT));
    let _ = stream.set_write_timeout(Some(TIMEOUT));
    let (head, body) = match read_request(&mut stream) {
        Ok(r) => r,
        Err(code) => return reply(&mut stream, code, "text/plain", b""),
    };
    match (head.method.as_str(), head.path.as_str()) {
        ("GET", "/healthz") => reply(&mut stream, 200, "text/plain", b"ok"),
        ("GET", "/ohttp-keys") => {
            let mut out = Vec::new();
            for k in &cfg.keys {
                // The length prefix is 16 bits. `serve` refuses a longer configuration at start, so this does not fail; if it
                // ever did, it would be answered 500, never sent with a wrapped length.
                let Ok(len) = u16::try_from(k.config.len()) else {
                    return reply(&mut stream, 500, "text/plain", b"");
                };
                out.extend(len.to_be_bytes());
                out.extend(&k.config);
            }
            reply(&mut stream, 200, "application/ohttp-keys", &out)
        }
        ("GET", "/keys") => match &cfg.key_list_file {
            // The list is signed and the phone verifies it, so it is served as it is; this checks nothing in it.
            Some(path) => match std::fs::read(path) {
                Ok(list) => reply(&mut stream, 200, "application/octet-stream", &list),
                Err(_) => reply(&mut stream, 503, "text/plain", b""),
            },
            None => reply(&mut stream, 404, "text/plain", b""),
        },
        ("POST", "/gateway") => {
            if head.content_type.as_deref() != Some("message/ohttp-req") {
                counters.refused.fetch_add(1, Ordering::Relaxed);
                return reply(&mut stream, 415, "text/plain", b"");
            }
            if head.content_length.is_none() {
                return reply(&mut stream, 411, "text/plain", b"");
            }
            // The request's first byte is the key_id it was sealed to (RFC 9458 §4.3); a key not held here opens nothing.
            let Some(held) = body.first().and_then(|id| cfg.keys.iter().find(|k| k.id == *id)) else {
                counters.refused.fetch_add(1, Ordering::Relaxed);
                return reply(&mut stream, 400, "text/plain", b"");
            };
            let mut private_key = unhex(&held.key.private_key_hex);
            let opened = ask_with_secrets(
                json!({ "op": "ohttpGatewayOpen", "keyConfig": held.key.key_config_hex, "privateKey": { "$secret": 0 }, "request": hex(&body) }),
                &[&private_key],
            );
            private_key.fill(0);
            let Ok((o, mut response_secret)) = opened else {
                counters.refused.fetch_add(1, Ordering::Relaxed);
                return reply(&mut stream, 400, "text/plain", b"");
            };
            let allowed = o["method"] == ALLOWED_METHOD && o["path"] == ALLOWED_PATH;
            let answer = if !allowed {
                counters.refused.fetch_add(1, Ordering::Relaxed);
                IngestAnswer { status: 403, body: None }
            } else {
                let headers: Vec<(String, String)> = o["headers"]
                    .as_array()
                    .map(|a| a.iter().filter_map(|p| Some((p[0].as_str()?.to_string(), p[1].as_str()?.to_string()))).collect())
                    .unwrap_or_default();
                let record: Vec<u8> = o["body"].as_str().unwrap_or("").as_bytes().chunks(2)
                    .map(|c| u8::from_str_radix(std::str::from_utf8(c).unwrap_or("0"), 16).unwrap_or(0)).collect();
                let a = forward(&cfg.ingest, &cfg.ingest_tls, &headers, &record);
                if (200..300).contains(&a.status) {
                    counters.forwarded.fetch_add(1, Ordering::Relaxed);
                } else {
                    counters.ingest_failed.fetch_add(1, Ordering::Relaxed);
                }
                a
            };
            let headers = if answer.body.is_some() { json!([["content-type", ANSWER_TYPE]]) } else { json!([]) };
            let sealed = match response_secret.first() {
                Some(secret) => ask_with_secrets(
                    json!({
                        "op": "ohttpGatewaySeal", "enc": o["enc"], "secret": { "$secret": 0 }, "status": answer.status, "headers": headers,
                        "body": hex(answer.body.as_deref().unwrap_or_default()),
                        "entropy": hex(&random(16)),
                    }),
                    &[secret],
                )
                .map(|(v, _)| v),
                None => Err("the core gave no response secret".to_string()),
            };
            response_secret.iter_mut().for_each(|s| s.fill(0));
            match sealed.ok().and_then(|s| s["response"].as_str().map(str::to_string)) {
                Some(r) => {
                    let bytes: Vec<u8> = r.as_bytes().chunks(2).map(|c| u8::from_str_radix(std::str::from_utf8(c).unwrap_or("0"), 16).unwrap_or(0)).collect();
                    reply(&mut stream, 200, "message/ohttp-res", &bytes)
                }
                None => reply(&mut stream, 400, "text/plain", b""),
            }
        }
        (_, "/gateway") | (_, "/ohttp-keys") | (_, "/keys") | (_, "/healthz") => reply(&mut stream, 405, "text/plain", b""),
        _ => reply(&mut stream, 404, "text/plain", b""),
    }
}

/// Bind and serve on a background thread per connection. Returns the bound address (for port 0) and the counters.
pub fn serve(listen: &str, cfg: Config) -> std::io::Result<(SocketAddr, Arc<Counters>)> {
    let invalid = |m: &str| std::io::Error::new(std::io::ErrorKind::InvalidInput, m.to_string());
    let hex_ok = |t: &str| !t.is_empty() && t.len() % 2 == 0 && t.bytes().all(|b| b.is_ascii_hexdigit());
    if cfg.keys.is_empty() {
        return Err(invalid("the gateway needs at least one key"));
    }
    let mut keys: Vec<HeldKey> = Vec::with_capacity(cfg.keys.len());
    for key in cfg.keys {
        if !hex_ok(&key.key_config_hex) || !hex_ok(&key.private_key_hex) {
            return Err(invalid("the key configuration and private key must be hex"));
        }
        let config = unhex(&key.key_config_hex);
        // `/ohttp-keys` sends each configuration behind a 16-bit length (RFC 9458 §3), so it can be at most 65535 bytes:
        // refuse a longer one now rather than send a prefix that wrapped (OI-UINT16-01).
        if config.len() > usize::from(u16::MAX) {
            return Err(invalid("the key configuration is longer than 65535 bytes"));
        }
        // A request names its key by the first byte alone, so two keys with one id would leave the gateway guessing.
        if keys.iter().any(|k| k.id == config[0]) {
            return Err(invalid("two keys have the same key_id"));
        }
        keys.push(HeldKey { id: config[0], config, key });
    }
    let listener = TcpListener::bind(listen)?;
    let addr = listener.local_addr()?;
    let cfg = Arc::new(Gateway { keys, key_list_file: cfg.key_list_file, ingest: cfg.ingest, ingest_tls: cfg.ingest_tls });
    let counters = Arc::new(Counters::default());
    let c = counters.clone();
    thread::spawn(move || {
        for stream in listener.incoming().flatten() {
            let (cfg, counters) = (cfg.clone(), c.clone());
            thread::spawn(move || handle(stream, &cfg, &counters));
        }
    });
    Ok((addr, counters))
}

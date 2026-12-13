//! The SHDR fleet ingest (`NP-INFRA-001` §3.2–§3.4; `REQ-SHDR-14`, `REQ-SHDR-15`; `OI-PRIV-76`, `OI-FLEET-01` (e)).
//!
//! It sits behind the Oblivious HTTP gateway (`infra/fleet/gateway`), which passes it `POST /v1/shdr` with the device
//! token header and the record. It writes nothing to the SHDR tables when an upload arrives. Instead:
//!
//! 1. **Arrival.** The record is parsed into rows, every row is given the header's token, and the rows are checked by
//!    loading them into this session's temporary tables (`np_batch_load`, which carry the SHDR tables' constraints and
//!    are never written to the WAL). The record is then sealed under the month's key ([`keys`]) and stored as one row
//!    of `np_stage.sealed`, in the same transaction. `200` means it is durable; a crash after it loses nothing.
//! 2. **The month's batch.** Once a month has closed, one transaction opens every sealed row of it, shuffles the
//!    uploads, loads them, and calls `np_batch_write`, which writes the month in random order, records it as written
//!    and deletes its sealed rows. Then the month's key is destroyed. All rows of a month carry one `xmin`, and their
//!    physical order carries nothing (`infra/fleet/ingest/shdr_batch_writer.sql` has the reasoning).
//! 3. **Start.** Every connection is checked against the deployment rules ([`settings`]) and the service refuses to run
//!    on a server that breaks one. Keys that can open nothing are removed.
//!
//! **The record parser is a seam that refuses every record.** The binary format of the SHDR record the hub stages and
//! the phone uploads is not defined anywhere (`OI-FLEET-02`), and inventing it here would be firmware design done in
//! the wrong place. [`UndefinedFormat`] answers every upload `503`; the phone deletes its staged record only on a
//! `2xx`, so it keeps the record and nothing is lost while the format is written. Everything after the parser is built and tested
//! against a real PostgreSQL with a test parser (`tests/ingest.rs`).
//!
//! **Only live tokens** (`REQ-SHDR-16`; `NP-INFRA-001` §3.3e (2)). Before anything else, an upload's token is checked
//! against the warranty registry's live-token list ([`live_tokens`]): a token not on a current list is answered `410`
//! and nothing is stored, and the phone drops the record; with no current list the answer is `503` and the phone keeps
//! it. The service refuses to start without the list configured (`main.rs`).
//!
//! **What it logs:** nothing per request. Counts, and one line per month written.

pub mod keys;
pub mod live_tokens;
/// The PostgreSQL client, shared with the warranty registry (`infra/pg`).
pub use neurone_infra_pg as pg;
pub mod settings;

use keys::KeyStore;
use live_tokens::{Admission, LiveTokenGate};
use pg::{Pg, PgConfig, PgError};
use serde_json::Value;
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpListener, TcpStream};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::thread;
use std::time::Duration;

const MAX_HEAD: usize = 8 * 1024;
/// The gateway's own cap on a record (`infra/fleet/gateway`, `MAX_BODY`): nothing larger can reach the ingest.
const MAX_BODY: usize = 1024 * 1024;
const TIMEOUT: Duration = Duration::from_secs(30);

/// Why a record was not turned into rows.
#[derive(Debug, Clone, PartialEq)]
pub enum Refusal {
    /// The record is not a well-formed SHDR record: answered 400.
    Malformed,
    /// The service cannot read records yet: answered 503.
    FormatUndefined,
    // Either way the phone keeps the record: it deletes its staged record only on a 2xx (`FleetUploader.uploadStaged`)
    // and sends it again at its next connection.
}

/// Turns one SHDR record into rows: `{"devices": [{…}], "<table>": [{…}, …], …}`, the SHDR schema's column names,
/// bytea values as `\x…` hex. The parser does not set `warranty_token`: the service writes the header's token into
/// every row, so a record can never be filed under another device.
pub trait RecordParser: Send + Sync {
    fn parse(&self, record: &[u8]) -> Result<Value, Refusal>;
}

/// The only parser there is: the wire format is not defined (`OI-FLEET-02`), so every record is refused, `503`.
pub struct UndefinedFormat;

impl RecordParser for UndefinedFormat {
    fn parse(&self, _record: &[u8]) -> Result<Value, Refusal> {
        Err(Refusal::FormatUndefined)
    }
}

#[derive(Default)]
pub struct Counters {
    pub staged: AtomicU64,
    /// Uploads under a token not on the live-token list: answered 410.
    pub not_live: AtomicU64,
    pub refused: AtomicU64,
    pub failed: AtomicU64,
}

pub struct Ingest {
    pg: PgConfig,
    parser: Box<dyn RecordParser>,
    keys: KeyStore,
    conn: Mutex<Option<Pg>>,
    live: Option<LiveTokenGate>,
    pub counters: Counters,
}

/// One month's batch, as written.
#[derive(Debug, Clone)]
pub struct Written {
    pub month: String,
    pub uploads: usize,
}

fn token_ok(t: &str) -> bool {
    t.len() == 64 && t.bytes().all(|b| b.is_ascii_digit() || (b'a'..=b'f').contains(&b))
}

/// A shuffle from the system's random source. Not cryptographic: it only has to be independent of arrival order.
fn shuffle<T>(v: &mut [T]) {
    let bytes = keys::random(8 * v.len().max(1));
    for i in (1..v.len()).rev() {
        let r = u64::from_le_bytes(bytes[8 * i..8 * i + 8].try_into().unwrap());
        v.swap(i, (r % (i as u64 + 1)) as usize);
    }
}

fn err(e: PgError) -> String {
    e.to_string()
}

impl Ingest {
    /// Connects, checks the server against the deployment rules, and removes keys that can open nothing.
    pub fn start(pg: PgConfig, parser: Box<dyn RecordParser>, key_dir: &str) -> Result<Ingest, String> {
        let keys = KeyStore::new(key_dir).map_err(|e| format!("{key_dir}: {e}"))?;
        let ingest = Ingest { pg, parser, keys, conn: Mutex::new(None), live: None, counters: Counters::default() };
        let mut c = ingest.connect()?;
        let current = c.value("SELECT DATE_TRUNC('month', NOW())::date::text", &[]).map_err(err)?.unwrap_or_default();
        let written: Vec<String> = c.query("SELECT month::text FROM np_stage.batches", &[]).map_err(err)?.into_iter().filter_map(|r| r.into_iter().next().flatten()).collect();
        let with_rows: Vec<String> = c
            .query("SELECT DISTINCT month::text FROM np_stage.sealed", &[])
            .map_err(err)?
            .into_iter()
            .filter_map(|r| r.into_iter().next().flatten())
            .collect();
        ingest.keys.sweep(&written, &with_rows, &current)?;
        *ingest.conn.lock().unwrap() = Some(c);
        Ok(ingest)
    }

    /// Admits uploads only under tokens on the registry's live-token list (`REQ-SHDR-16`). The service always sets
    /// it; a test of what follows the gate may leave it out.
    pub fn with_live_tokens(mut self, gate: LiveTokenGate) -> Ingest {
        self.live = Some(gate);
        self
    }

    /// A new connection, refused unless the server meets the deployment rules.
    fn connect(&self) -> Result<Pg, String> {
        let mut c = Pg::connect(&self.pg).map_err(err)?;
        let v = settings::violations(&mut c)?;
        if !v.is_empty() {
            return Err(format!("the fleet database is not set up as NP-INFRA-001 §3.4 requires:\n  {}", v.join("\n  ")));
        }
        Ok(c)
    }

    /// Stages one upload. `month` is for tests; the service passes `None` and stages into the database's current month.
    /// Returns the HTTP status to answer.
    pub fn stage(&self, token: &str, record: &[u8], month: Option<&str>) -> u16 {
        if !token_ok(token) {
            self.counters.refused.fetch_add(1, Ordering::Relaxed);
            return 400;
        }
        // Before the record is read: a token whose registration is not live is dropped, and an unknown answer is kept.
        match self.live.as_ref().map(|g| g.admit(token)) {
            Some(Admission::NotLive) => {
                self.counters.not_live.fetch_add(1, Ordering::Relaxed);
                return 410;
            }
            Some(Admission::Unknown) => {
                self.counters.failed.fetch_add(1, Ordering::Relaxed);
                return 503;
            }
            Some(Admission::Live) | None => {}
        }
        let mut rows = match self.parser.parse(record) {
            Ok(v) => v,
            Err(Refusal::Malformed) => {
                self.counters.refused.fetch_add(1, Ordering::Relaxed);
                return 400;
            }
            Err(Refusal::FormatUndefined) => {
                self.counters.refused.fetch_add(1, Ordering::Relaxed);
                return 503;
            }
        };
        let Some(tables) = rows.as_object_mut() else {
            self.counters.refused.fetch_add(1, Ordering::Relaxed);
            return 400;
        };
        let tagged = Value::String(format!("\\x{token}"));
        for list in tables.values_mut() {
            for row in list.as_array_mut().into_iter().flatten() {
                if let Some(o) = row.as_object_mut() {
                    o.insert("warranty_token".into(), tagged.clone());
                }
            }
        }
        let text = rows.to_string();

        let mut guard = self.conn.lock().unwrap();
        if guard.as_ref().map_or(true, Pg::is_broken) {
            match self.connect() {
                Ok(c) => *guard = Some(c),
                Err(_) => {
                    self.counters.failed.fetch_add(1, Ordering::Relaxed);
                    return 503;
                }
            }
        }
        let c = guard.as_mut().unwrap();
        let outcome = (|| -> Result<u16, (u16, PgError)> {
            let db = |e: PgError| (503u16, e);
            c.exec("BEGIN", &[]).map_err(db)?;
            let wanted = match month {
                Some(m) => m.to_string(),
                None => c.value("SELECT DATE_TRUNC('month', NOW())::date::text", &[]).map_err(db)?.unwrap_or_default(),
            };
            let m = c.value("SELECT np_stage_begin($1::date)::text", &[Some(&wanted)]).map_err(db)?.unwrap_or_default();
            c.exec("SELECT np_batch_begin()", &[]).map_err(db)?;
            // A record the tables refuse is the sender's fault (400): the SQLSTATE says which.
            c.exec("SELECT np_batch_load(0, $1::jsonb)", &[Some(&text)]).map_err(|e| {
                let refused = e.code.starts_with("22") || e.code.starts_with("23") || e.code == "P0001";
                (if refused { 400 } else { 503 }, e)
            })?;
            let key = self.keys.key(&m, true).map_err(|e| (503, PgError { code: String::new(), message: e }))?;
            let sealed = keys::seal(&key, &m, &text).map_err(|e| (503, PgError { code: String::new(), message: e }))?;
            c.exec("INSERT INTO np_stage.sealed (month, sealed) VALUES ($1::date, $2::bytea)", &[Some(&m), Some(&format!("\\x{}", keys::hex(&sealed)))])
                .map_err(db)?;
            c.exec("COMMIT", &[]).map_err(db)?;
            Ok(200)
        })();
        match outcome {
            Ok(s) => {
                self.counters.staged.fetch_add(1, Ordering::Relaxed);
                s
            }
            Err((status, _)) => {
                let _ = c.exec("ROLLBACK", &[]);
                if status == 400 {
                    self.counters.refused.fetch_add(1, Ordering::Relaxed);
                } else {
                    self.counters.failed.fetch_add(1, Ordering::Relaxed);
                }
                status
            }
        }
    }

    /// Writes every closed month that has staged uploads, each as one batch, and destroys each written month's key.
    /// Stops at the first month that fails, leaving it staged and its key in place.
    pub fn flush(&self) -> Result<Vec<Written>, String> {
        let mut c = self.connect()?;
        let months: Vec<String> = c
            .query("SELECT DISTINCT month::text FROM np_stage.sealed WHERE month < DATE_TRUNC('month', NOW())::date ORDER BY 1", &[])
            .map_err(err)?
            .into_iter()
            .filter_map(|r| r.into_iter().next().flatten())
            .collect();
        let mut out = vec![];
        for m in months {
            let n = self.write_month(&mut c, &m).map_err(|e| format!("month {m}: {e}"))?;
            self.keys.destroy(&m)?;
            out.push(Written { month: m, uploads: n });
        }
        Ok(out)
    }

    fn write_month(&self, c: &mut Pg, month: &str) -> Result<usize, String> {
        let key = self.keys.key(month, false)?;
        c.exec("BEGIN", &[]).map_err(err)?;
        let result = (|| -> Result<usize, String> {
            c.exec("SELECT np_batch_begin()", &[]).map_err(err)?;
            let sealed = c.query("SELECT encode(s, 'hex') FROM np_batch_open($1::date) s", &[Some(month)]).map_err(err)?;
            // Every row must open: a row that does not (a wrong key, an edited row) stops the month rather than being
            // dropped, because the batch deletes every sealed row of the month.
            let mut records = Vec::with_capacity(sealed.len());
            for r in sealed {
                let bytes = keys::unhex(r.into_iter().next().flatten().as_deref().unwrap_or("")).ok_or("a sealed row is not hex")?;
                records.push(keys::open(&key, month, &bytes)?);
            }
            shuffle(&mut records);
            for (i, rec) in records.iter().enumerate() {
                c.exec("SELECT np_batch_load($1::int, $2::jsonb)", &[Some(&i.to_string()), Some(rec)]).map_err(err)?;
            }
            c.exec("SELECT count(*) FROM np_batch_write($1::date)", &[Some(month)]).map_err(err)?;
            c.exec("COMMIT", &[]).map_err(err)?;
            Ok(records.len())
        })();
        if result.is_err() {
            let _ = c.exec("ROLLBACK", &[]);
        }
        result
    }
}

// ── HTTP ────────────────────────────────────────────────────────────────────────────────────────────────────────────

struct Request {
    method: String,
    path: String,
    token: Option<String>,
    content_type: Option<String>,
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
    let (mut token, mut content_type, mut length) = (None, None, None);
    for l in lines {
        let Some((k, v)) = l.split_once(':') else { return Err(400) };
        match k.trim().to_ascii_lowercase().as_str() {
            "x-np-device-token" => token = Some(v.trim().to_string()),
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
    Ok(Request { method, path, token, content_type, body })
}

fn reply(stream: &mut TcpStream, status: u16) {
    let reason = match status {
        200 => "OK",
        400 => "Bad Request",
        404 => "Not Found",
        405 => "Method Not Allowed",
        410 => "Gone",
        411 => "Length Required",
        413 => "Payload Too Large",
        415 => "Unsupported Media Type",
        431 => "Request Header Fields Too Large",
        503 => "Service Unavailable",
        _ => "Error",
    };
    let head = format!("HTTP/1.1 {status} {reason}\r\nContent-Length: 0\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
    let _ = stream.write_all(head.as_bytes());
}

fn handle(mut stream: TcpStream, ingest: &Ingest) {
    let _ = stream.set_read_timeout(Some(TIMEOUT));
    let _ = stream.set_write_timeout(Some(TIMEOUT));
    let req = match read_request(&mut stream) {
        Ok(r) => r,
        Err(code) => return reply(&mut stream, code),
    };
    let status = match (req.method.as_str(), req.path.as_str()) {
        ("GET", "/healthz") => 200,
        ("POST", "/v1/shdr") => {
            if req.content_type.as_deref() != Some("application/octet-stream") {
                415
            } else {
                ingest.stage(req.token.as_deref().unwrap_or(""), &req.body, None)
            }
        }
        (_, "/v1/shdr") | (_, "/healthz") => 405,
        _ => 404,
    };
    reply(&mut stream, status)
}

/// Binds and serves on a thread per connection. Returns the bound address (for port 0).
pub fn serve(listen: &str, ingest: Arc<Ingest>) -> std::io::Result<SocketAddr> {
    let listener = TcpListener::bind(listen)?;
    let addr = listener.local_addr()?;
    thread::spawn(move || {
        for stream in listener.incoming().flatten() {
            let i = ingest.clone();
            thread::spawn(move || handle(stream, &i));
        }
    });
    Ok(addr)
}

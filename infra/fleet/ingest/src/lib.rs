//! The SHDR fleet ingest (`NP-INFRA-001` §3.2–§3.4; `REQ-SHDR-14`, `REQ-SHDR-15`; `OI-PRIV-76`, `OI-FLEET-01` (e)).
//!
//! It sits behind the Oblivious HTTP gateway (`infra/fleet/gateway`), which passes it `POST /v1/shdr` with the device
//! token header and the record. It writes nothing to the SHDR tables when an upload arrives. Instead:
//!
//! 1. **Arrival.** The record is parsed into rows, every row is given the header's token, and the rows are checked by
//!    loading them into this session's temporary tables (`np_batch_load`, which carry the SHDR tables' constraints and
//!    are never written to the WAL). The record itself, as received, with the token, is then sealed under the month's
//!    key ([`keys`], [`staged_form`]) and stored as one row of `np_stage.sealed`, in the same transaction. `200` means it is durable; a crash after it loses nothing.
//! 2. **The month's batch.** Once a month has closed, one transaction writes it: the month's devices are dealt at
//!    random into parts, and each part's sealed rows are opened a chunk at a time, parsed again, loaded in random order and written
//!    (`np_batch_write_part`); `np_batch_finish` then checks every sealed row was loaded, records the month as written
//!    and deletes its sealed rows. Then the month's key is destroyed. All rows of a month carry one `xmin`, and their
//!    physical order carries nothing (`infra/fleet/ingest/shdr_batch_writer.sql` has the reasoning). The service
//!    holds one chunk at a time, and no statement grows with the month but `np_batch_finish`'s delete of the sealed
//!    rows (`OI-FLEET-03`; its rate is in `NP-INFRA-001` §3.4 item 5).
//! 3. **Start.** Every connection is checked against the deployment rules ([`settings`]) and the service refuses to run
//!    on a server that breaks one. Keys that can open nothing are removed.
//!
//! **The record** is the hub's, in the wire format `NP-FW-HUB-001` §6.12 specifies (`OI-FLEET-02`): [`record`] reads it
//! into rows ([`record::ShdrRecord`], what the service runs). A record of a format or schema revision it does not read
//! is answered `503`, so the phone keeps it; one of format 2 and revision K that breaks the format, or that the tables
//! refuse, is answered `400` (`REQ-SHDR-21`, `REQ-SHDR-22`). The tests feed it records the hub's own writer produced
//! (`common/testdata/shdr-record-golden.json`).
//!
//! **Only live tokens** (`REQ-SHDR-16`; `NP-INFRA-001` §3.3e (2)). Before anything else, an upload's token is checked
//! against the warranty registry's live-token list ([`live_tokens`]): a token not on a current list is answered `410`
//! and nothing is stored, and the phone drops the record; with no current list the answer is `503` and the phone keeps
//! it. The service refuses to start without the list configured (`main.rs`).
//!
//! **The predicted faults** (`REQ-SHDR-27`; `NP-INFRA-001` §3.3g). The `200` to an upload, and no other answer, carries
//! the helmet's whole current set from `predictions` as an `NP-PREDICTIONS-V1` list ([`predictions`]). It is read after
//! the upload is committed, under a login role that can read that table and nothing else, so the role that writes
//! uploads can neither read nor write a prediction. When the set cannot be read the answer is still `200`, because the
//! record was taken, and it carries no list, which the app does not mistake for an empty one.
//!
//! **What it logs:** nothing per request. Counts, and one line per month written.

pub mod keys;
pub mod live_tokens;
pub mod predictions;
pub mod record;
/// The PostgreSQL client, shared with the warranty registry (`infra/pg`).
pub use neurone_infra_pg as pg;
pub mod settings;

use keys::KeyStore;
use live_tokens::{Admission, LiveTokenGate};
use pg::{Pg, PgConfig, PgError};
use predictions::PredictionReader;
use serde_json::Value;
use std::collections::HashMap;
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpListener, TcpStream};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::thread;
use std::time::{Duration, Instant};

const MAX_HEAD: usize = 8 * 1024;
/// The gateway's own cap on a record (`infra/fleet/gateway`, `MAX_BODY`): nothing larger can reach the ingest.
const MAX_BODY: usize = 1024 * 1024;
const TIMEOUT: Duration = Duration::from_secs(30);
/// Uploads per fetch of sealed rows and per `np_batch_load_many` call in a month's batch: the service holds one chunk
/// of opened records at a time (about 15 MB at the worst-case record of `NP-INFRA-001` §3.4 item 5; the service peaked
/// at 90 MB in a 30,000-upload month), and a call took about 1.7 s on the benchmark host. `UC-417`.
const CHUNK: usize = 128;
/// Uploads per part of a month's batch (`np_batch_write_part`, one statement each). A part's write took at most 59 s
/// at this size on the benchmark host (`NP-INFRA-001` §3.4 item 5), a tenth of the client's 600 s wait for a statement
/// (`infra/pg` `IO_TIMEOUT`), and stays that size however large the month is. `UC-417`.
pub const PART_UPLOADS: usize = 10_000;

/// Why a record was not turned into rows.
#[derive(Debug, Clone, PartialEq)]
pub enum Refusal {
    /// The record is not a well-formed SHDR record of a format and schema revision this reads: answered 400.
    Malformed,
    /// The record is of a format or schema revision this does not read (`NP-FW-HUB-001` §6.12): answered 503, so the
    /// phone keeps it for an ingest that reads it.
    NotRead,
    // Either way the phone keeps the record: it deletes its staged record only on a 2xx (`FleetUploader.uploadStaged`)
    // and sends it again at its next connection.
}

/// Turns one SHDR record into rows: `{"devices": [{…}], "<table>": [{…}, …], …}`, the SHDR schema's column names,
/// bytea values as `\x…` hex. The parser does not set `warranty_token`: the service writes the header's token into
/// every row, so a record can never be filed under another device.
pub trait RecordParser: Send + Sync {
    fn parse(&self, record: &[u8]) -> Result<Value, Refusal>;
}

#[derive(Default)]
pub struct Counters {
    pub staged: AtomicU64,
    /// Uploads under a token not on the live-token list: answered 410.
    pub not_live: AtomicU64,
    pub refused: AtomicU64,
    pub failed: AtomicU64,
    /// Uploads answered `200` with no list, because the helmet's predictions could not be read or written as one.
    pub no_list: AtomicU64,
}

/// What an upload is answered with.
#[derive(Debug, Clone, PartialEq)]
pub struct Answer {
    pub status: u16,
    /// The helmet's predicted faults (`NP-PREDICTIONS-V1`), only ever with a `200` (`REQ-SHDR-27` (a)).
    pub list: Option<Vec<u8>>,
}

pub struct Ingest {
    pg: PgConfig,
    parser: Box<dyn RecordParser>,
    keys: KeyStore,
    conn: Mutex<Option<Pg>>,
    live: Option<LiveTokenGate>,
    predictions: Option<PredictionReader>,
    part_uploads: usize,
    pub counters: Counters,
}

/// One month's batch, as written.
#[derive(Debug, Clone)]
pub struct Written {
    pub month: String,
    pub uploads: usize,
    /// How many parts the month was written in (`np_batch_write_part`).
    pub parts: usize,
    /// The longest single statement of the batch: what the client's wait for a statement must outlast.
    pub longest_statement: Duration,
}

/// The prefix of the staged form: version 1 is the header's token and the record as received.
pub const STAGED_V1: &str = "R1:";

/// What an upload is sealed as (`REQ-SHDR-14` (e), the user's choice of 2026-12-26 on `OI-PRIV-123` (6)): the header's
/// token and the record exactly as the hub wrote it, in hex. Its length, padded to [`keys::PAD_TO`], is what a staged row
/// shows. The hub writes every record at one length (`NP_SHDR_REC_LEN`, `REQ-FWHUB-152`), so every upload stages to one
/// length whatever tables it carries; the rows it parses into would not (a row per accessory slot alone is three buckets
/// as JSON).
/// The batch parses it again ([`Ingest::rows_of`]), after it opens it.
pub fn staged_form(token: &str, record: &[u8]) -> String {
    format!("{STAGED_V1}{token}:{}", keys::hex(record))
}

/// The text an upload is loaded as: its rows, each filed under the header's token. None when the rows are not a table
/// map. Built at arrival, to check the rows against the tables, and again by the batch from the staged form; never
/// sealed.
pub fn staged_text(rows: &mut Value, token: &str) -> Option<String> {
    let tables = rows.as_object_mut()?;
    let tagged = Value::String(format!("\\x{token}"));
    for list in tables.values_mut() {
        for row in list.as_array_mut().into_iter().flatten() {
            if let Some(o) = row.as_object_mut() {
                o.insert("warranty_token".into(), tagged.clone());
            }
        }
    }
    Some(rows.to_string())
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
        let ingest = Ingest { pg, parser, keys, conn: Mutex::new(None), live: None, predictions: None, part_uploads: PART_UPLOADS, counters: Counters::default() };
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

    /// Answers each upload it takes with the helmet's predicted faults (`REQ-SHDR-27`). The service always sets it; a
    /// test of the staging alone may leave it out, and then no answer carries a list.
    pub fn with_predictions(mut self, reader: PredictionReader) -> Ingest {
        self.predictions = Some(reader);
        self
    }

    /// Takes one upload and answers it: [`Ingest::stage`], and after a `200`, once the upload is committed, the
    /// helmet's list. `token` was checked by `stage`, so no other answer reads anything.
    pub fn answer(&self, token: &str, record: &[u8], month: Option<&str>) -> Answer {
        let status = self.stage(token, record, month);
        let list = match &self.predictions {
            Some(reader) if status == 200 => reader.list(token).map_err(|_| self.counters.no_list.fetch_add(1, Ordering::Relaxed)).ok(),
            _ => None,
        };
        Answer { status, list }
    }

    /// Sets the uploads per part of a month's batch ([`PART_UPLOADS`] by default). For tests and the benchmark: a
    /// small part makes a small month run in several parts.
    pub fn with_part_uploads(mut self, n: usize) -> Ingest {
        self.part_uploads = n.max(1);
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
            Err(Refusal::NotRead) => {
                self.counters.refused.fetch_add(1, Ordering::Relaxed);
                return 503;
            }
        };
        let Some(text) = staged_text(&mut rows, token) else {
            self.counters.refused.fetch_add(1, Ordering::Relaxed);
            return 400;
        };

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
            let staged = staged_form(token, record);
            let sealed = keys::seal(&key, &m, &staged).map_err(|e| (503, PgError { code: String::new(), message: e }))?;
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
            let w = self.write_month(&mut c, &m).map_err(|e| format!("month {m}: {e}"))?;
            self.keys.destroy(&m)?;
            out.push(w);
        }
        Ok(out)
    }

    /// The rows of an opened staged upload: the record parsed again, each row filed under the staged token. A record
    /// that no longer parses stops the month, as a row that does not open does: the batch deletes every sealed row of
    /// the month, so none may be dropped. So an ingest that reads a new schema revision is deployed only after every
    /// month staged under the old one is written (`NP-INFRA-001` §3.4).
    pub fn rows_of(&self, staged: &str) -> Result<String, String> {
        let token = device_of(staged)?;
        let hex = &staged[STAGED_V1.len() + token.len() + 1..];
        let record = keys::unhex(hex).ok_or("a staged record is not hex")?;
        let mut rows = self.parser.parse(&record).map_err(|r| format!("a staged record no longer parses: {r:?}"))?;
        staged_text(&mut rows, token).ok_or_else(|| "a staged record has no table map".into())
    }

    /// One month's batch, in one transaction. It never holds the month: it lists the sealed rows' identities, then
    /// passes over them twice a chunk at a time. Pass 1 opens each record only to learn its device, and deals the
    /// devices at random into parts of about `part_uploads` uploads, every upload of a device in one part. Pass 2 takes
    /// the parts in turn: shuffles the part's rows, loads them a chunk per call, and writes the part
    /// (`np_batch_write_part`). Then `np_batch_finish` checks every sealed row was loaded, records the month and
    /// deletes its sealed rows. Memory is one chunk, and every statement but that last delete is bounded by a chunk or
    /// a part, not by the month (`OI-FLEET-03`).
    fn write_month(&self, c: &mut Pg, month: &str) -> Result<Written, String> {
        let key = self.keys.key(month, false)?;
        let mut t = Timed::default();
        c.exec("BEGIN", &[]).map_err(err)?;
        let result = (|| -> Result<(usize, usize), String> {
            t.query(c, "SELECT np_batch_begin()", &[])?;
            let ids: Vec<String> = t
                .query(c, "SELECT np_batch_ids($1::date)", &[Some(month)])?
                .into_iter()
                .filter_map(|r| r.into_iter().next().flatten())
                .collect();
            let fetch = |t: &mut Timed, c: &mut Pg, chunk: &[String]| fetch_open(t, c, &key, month, chunk);

            // Pass 1: which device each upload is from.
            let mut by_device: HashMap<String, Vec<String>> = HashMap::new();
            for chunk in ids.chunks(CHUNK) {
                for (id, rec) in fetch(&mut t, c, chunk)? {
                    by_device.entry(device_of(&rec)?.to_string()).or_default().push(id);
                }
            }
            let mut devices: Vec<Vec<String>> = by_device.into_values().collect();
            shuffle(&mut devices);
            let mut parts: Vec<Vec<String>> = vec![];
            let mut part: Vec<String> = vec![];
            for d in devices {
                if !part.is_empty() && part.len() + d.len() > self.part_uploads {
                    parts.push(std::mem::take(&mut part));
                }
                part.extend(d);
            }
            if !part.is_empty() {
                parts.push(part);
            }

            // Pass 2: each part loaded in random order and written.
            let mut next = 0usize;
            let n_parts = parts.len();
            for mut part in parts {
                shuffle(&mut part);
                for chunk in part.chunks(CHUNK) {
                    let mut opened = fetch(&mut t, c, chunk)?;
                    let mut array = String::from("[");
                    for (i, id) in chunk.iter().enumerate() {
                        if i > 0 {
                            array.push(',');
                        }
                        let staged = opened.remove(id).ok_or("a sealed row of the month was not found")?;
                        array.push_str(&self.rows_of(&staged)?);
                    }
                    array.push(']');
                    t.query(c, "SELECT np_batch_load_many($1::int, $2::jsonb)", &[Some(&next.to_string()), Some(&array)])?;
                    next += chunk.len();
                }
                t.query(c, "SELECT count(*) FROM np_batch_write_part($1::date)", &[Some(month)])?;
            }
            t.query(c, "SELECT np_batch_finish($1::date)", &[Some(month)])?;
            c.exec("COMMIT", &[]).map_err(err)?;
            Ok((next, n_parts))
        })();
        match result {
            Ok((uploads, parts)) => Ok(Written { month: month.to_string(), uploads, parts, longest_statement: t.longest }),
            Err(e) => {
                let _ = c.exec("ROLLBACK", &[]);
                Err(e)
            }
        }
    }
}

/// Runs statements and keeps the longest one's time.
#[derive(Default)]
struct Timed {
    longest: Duration,
}

impl Timed {
    fn query(&mut self, c: &mut Pg, sql: &str, params: &[Option<&str>]) -> Result<Vec<pg::Row>, String> {
        let start = Instant::now();
        let rows = c.query(sql, params).map_err(err)?;
        self.longest = self.longest.max(start.elapsed());
        Ok(rows)
    }
}

/// Fetches a chunk of the month's sealed rows by identity and opens each, keyed by identity. Every row must open: a
/// row that does not (a wrong key, an edited row) stops the month rather than being dropped, because the batch
/// deletes every sealed row of the month.
fn fetch_open(t: &mut Timed, c: &mut Pg, key: &[u8], month: &str, chunk: &[String]) -> Result<HashMap<String, String>, String> {
    let rows = t.query(c, "SELECT id, encode(sealed, 'hex') FROM np_batch_fetch($1::date, $2::text[])", &[Some(month), Some(&tid_array(chunk))])?;
    let mut out = HashMap::with_capacity(rows.len());
    for r in rows {
        let mut r = r.into_iter();
        let id = r.next().flatten().ok_or("a sealed row has no identity")?;
        let bytes = keys::unhex(r.next().flatten().as_deref().unwrap_or("")).ok_or("a sealed row is not hex")?;
        out.insert(id, keys::open(key, month, &bytes)?);
    }
    if out.len() != chunk.len() {
        return Err("a sealed row of the month was not found".into());
    }
    Ok(out)
}

/// The device an opened upload is from: the header's token, which the staged form begins with ([`staged_form`]).
fn device_of(staged: &str) -> Result<&str, String> {
    let rest = staged.strip_prefix(STAGED_V1).ok_or("an opened upload is not a staged form this reads")?;
    let token = rest.get(..64).ok_or("an opened upload names no device")?;
    if !token_ok(token) || rest.as_bytes().get(64) != Some(&b':') {
        return Err("an opened upload names no device".into());
    }
    Ok(token)
}

/// A PostgreSQL text[] literal of ctids, each quoted (a ctid is `(block,offset)`).
fn tid_array(ids: &[String]) -> String {
    let mut s = String::from("{");
    for (i, id) in ids.iter().enumerate() {
        if i > 0 {
            s.push(',');
        }
        s.push('"');
        s.push_str(id);
        s.push('"');
    }
    s.push('}');
    s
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

fn reply(stream: &mut TcpStream, status: u16, list: Option<&[u8]>) {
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
    // The content type is what says a list is there: an empty one still has bytes, and an answer without a list has none.
    let typed = if list.is_some() { format!("Content-Type: {}\r\n", neurone_npps_core::predictions::CONTENT_TYPE) } else { String::new() };
    let body = list.unwrap_or_default();
    let head = format!("HTTP/1.1 {status} {reason}\r\n{typed}Content-Length: {}\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", body.len());
    let _ = stream.write_all(head.as_bytes()).and_then(|_| stream.write_all(body));
}

fn handle(mut stream: TcpStream, ingest: &Ingest) {
    let _ = stream.set_read_timeout(Some(TIMEOUT));
    let _ = stream.set_write_timeout(Some(TIMEOUT));
    let req = match read_request(&mut stream) {
        Ok(r) => r,
        Err(code) => return reply(&mut stream, code, None),
    };
    let status = match (req.method.as_str(), req.path.as_str()) {
        ("GET", "/healthz") => 200,
        ("POST", "/v1/shdr") => {
            if req.content_type.as_deref() != Some("application/octet-stream") {
                415
            } else {
                let a = ingest.answer(req.token.as_deref().unwrap_or(""), &req.body, None);
                return reply(&mut stream, a.status, a.list.as_deref());
            }
        }
        (_, "/v1/shdr") | (_, "/healthz") => 405,
        _ => 404,
    };
    reply(&mut stream, status, None)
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

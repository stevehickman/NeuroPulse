//! A small PostgreSQL client: the version 3 protocol's extended query flow, every value as text, on the standard
//! library alone.
//!
//! **Why not a driver crate.** A full driver brings an async runtime and its own SCRAM, MD5 and TLS code: cryptography
//! taken from a third-party library, which `CLAUDE.md` §22 does not allow, and dozens of crates for the SOUP record
//! (`NP-SOUP-RUST-001`). Its users need none of it. The fleet ingest (`infra/fleet/ingest`) and the warranty registry
//! (`infra/warranty/registry`) each run on their own database's host and connect over the local Unix socket with peer
//! authentication (`NP-INFRA-001` §3.4, §3.3e), so no password exists and nothing crosses a network; this client
//! therefore accepts only `AuthenticationOk` and refuses every request for a password, by design.
//!
//! It was the ingest's `pg` module, moved here unchanged when the registry needed the same client (`OI-PRIV-109`), so
//! the two services share one copy; the ingest re-exports it as `neurone_fleet_ingest::pg`. A dependency on this crate
//! shares code only: no host, project, role or database (`NP-FW-EMMC-002` §A.5 as reworded).
//!
//! **What it does not do:** TLS, any password method, COPY, notifications, binary values, cancellation. Every query is
//! one statement with its values bound as parameters (never spliced into the text), so the statement text the server
//! might log holds no data. Only an error's SQLSTATE and primary message are kept: the DETAIL field can quote the row
//! that failed, which holds a device token (in the fleet) or a name and an email (in the registry).

use std::io::{Read, Write};
use std::net::TcpStream;
use std::os::unix::net::UnixStream;
use std::time::Duration;

/// Where the database is. `host` beginning with `/` is the directory holding the server's Unix socket.
#[derive(Clone, Debug)]
pub struct PgConfig {
    pub host: String,
    pub port: u16,
    pub user: String,
    pub dbname: String,
}

/// An error the server sent (`code` is the SQLSTATE) or one this client found (`code` is empty).
#[derive(Debug, Clone)]
pub struct PgError {
    pub code: String,
    pub message: String,
}

impl std::fmt::Display for PgError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if self.code.is_empty() {
            write!(f, "{}", self.message)
        } else {
            write!(f, "{} ({})", self.message, self.code)
        }
    }
}

fn local(message: impl Into<String>) -> PgError {
    PgError { code: String::new(), message: message.into() }
}

enum Stream {
    Unix(UnixStream),
    Tcp(TcpStream),
}

impl Read for Stream {
    fn read(&mut self, b: &mut [u8]) -> std::io::Result<usize> {
        match self {
            Stream::Unix(s) => s.read(b),
            Stream::Tcp(s) => s.read(b),
        }
    }
}

impl Write for Stream {
    fn write(&mut self, b: &[u8]) -> std::io::Result<usize> {
        match self {
            Stream::Unix(s) => s.write(b),
            Stream::Tcp(s) => s.write(b),
        }
    }
    fn flush(&mut self) -> std::io::Result<()> {
        match self {
            Stream::Unix(s) => s.flush(),
            Stream::Tcp(s) => s.flush(),
        }
    }
}

/// A row: one text value per column, `None` for NULL.
pub type Row = Vec<Option<String>>;

pub struct Pg {
    stream: Stream,
    /// Set when the connection can no longer be trusted to be in step with the server.
    broken: bool,
}

const IO_TIMEOUT: Duration = Duration::from_secs(600);

fn cstr(out: &mut Vec<u8>, s: &str) {
    out.extend_from_slice(s.as_bytes());
    out.push(0);
}

fn message(kind: u8, body: &[u8]) -> Vec<u8> {
    let mut m = vec![kind];
    m.extend_from_slice(&((body.len() + 4) as i32).to_be_bytes());
    m.extend_from_slice(body);
    m
}

impl Pg {
    pub fn connect(cfg: &PgConfig) -> Result<Pg, PgError> {
        let stream = if cfg.host.starts_with('/') {
            let path = format!("{}/.s.PGSQL.{}", cfg.host, cfg.port);
            let s = UnixStream::connect(&path).map_err(|e| local(format!("{path}: {e}")))?;
            let _ = s.set_read_timeout(Some(IO_TIMEOUT));
            Stream::Unix(s)
        } else {
            let s = TcpStream::connect((cfg.host.as_str(), cfg.port)).map_err(|e| local(format!("{}:{}: {e}", cfg.host, cfg.port)))?;
            let _ = s.set_read_timeout(Some(IO_TIMEOUT));
            Stream::Tcp(s)
        };
        let mut pg = Pg { stream, broken: false };
        let mut body = 196_608i32.to_be_bytes().to_vec(); // protocol 3.0
        // The running program's name (neurone-fleet-ingest, neurone-warranty-registry), as the server's activity view shows it.
        let app_name = std::env::current_exe()
            .ok()
            .and_then(|p| p.file_stem().map(|s| s.to_string_lossy().into_owned()))
            .unwrap_or_else(|| "neurone-infra-pg".into());
        for (k, v) in [("user", cfg.user.as_str()), ("database", cfg.dbname.as_str()), ("application_name", app_name.as_str()), ("client_encoding", "UTF8")] {
            cstr(&mut body, k);
            cstr(&mut body, v);
        }
        body.push(0);
        let mut startup = ((body.len() + 4) as i32).to_be_bytes().to_vec();
        startup.extend(body);
        pg.send(&startup)?;
        loop {
            let (kind, payload) = pg.receive()?;
            match kind {
                b'R' => {
                    let code = i32::from_be_bytes(payload.get(..4).ok_or_else(|| local("short authentication message"))?.try_into().unwrap());
                    if code != 0 {
                        return Err(local(
                            "the server asked for a password; this service connects over the local socket with peer \
                             authentication and holds no password (NP-INFRA-001 §3.4)",
                        ));
                    }
                }
                b'E' => return Err(error_fields(&payload)),
                b'Z' => return Ok(pg),
                _ => {} // ParameterStatus, BackendKeyData, notices
            }
        }
    }

    fn send(&mut self, bytes: &[u8]) -> Result<(), PgError> {
        self.stream.write_all(bytes).map_err(|e| {
            self.broken = true;
            local(format!("write: {e}"))
        })
    }

    fn receive(&mut self) -> Result<(u8, Vec<u8>), PgError> {
        let mut head = [0u8; 5];
        if let Err(e) = self.stream.read_exact(&mut head) {
            self.broken = true;
            return Err(local(format!("read: {e}")));
        }
        let len = i32::from_be_bytes([head[1], head[2], head[3], head[4]]);
        if !(4..=1 << 30).contains(&len) {
            self.broken = true;
            return Err(local("the server sent a message of impossible length"));
        }
        let mut payload = vec![0u8; len as usize - 4];
        if let Err(e) = self.stream.read_exact(&mut payload) {
            self.broken = true;
            return Err(local(format!("read: {e}")));
        }
        Ok((head[0], payload))
    }

    pub fn is_broken(&self) -> bool {
        self.broken
    }

    /// Runs one statement with `params` bound as text (`None` is NULL) and returns its rows.
    pub fn query(&mut self, sql: &str, params: &[Option<&str>]) -> Result<Vec<Row>, PgError> {
        if self.broken {
            return Err(local("the connection is broken"));
        }
        let mut out = Vec::new();
        let mut parse = Vec::new();
        cstr(&mut parse, "");
        cstr(&mut parse, sql);
        parse.extend_from_slice(&0i16.to_be_bytes());
        out.extend(message(b'P', &parse));
        let mut bind = Vec::new();
        cstr(&mut bind, "");
        cstr(&mut bind, "");
        bind.extend_from_slice(&0i16.to_be_bytes()); // every parameter is text
        bind.extend_from_slice(&(params.len() as i16).to_be_bytes());
        for p in params {
            match p {
                None => bind.extend_from_slice(&(-1i32).to_be_bytes()),
                Some(v) => {
                    bind.extend_from_slice(&(v.len() as i32).to_be_bytes());
                    bind.extend_from_slice(v.as_bytes());
                }
            }
        }
        bind.extend_from_slice(&0i16.to_be_bytes()); // every result is text
        out.extend(message(b'B', &bind));
        let mut execute = Vec::new();
        cstr(&mut execute, "");
        execute.extend_from_slice(&0i32.to_be_bytes());
        out.extend(message(b'E', &execute));
        out.extend(message(b'S', &[]));
        self.send(&out)?;

        let mut rows = Vec::new();
        let mut failure: Option<PgError> = None;
        loop {
            let (kind, payload) = self.receive()?;
            match kind {
                b'D' => rows.push(data_row(&payload).map_err(|e| {
                    self.broken = true;
                    e
                })?),
                b'E' => failure = Some(error_fields(&payload)),
                b'Z' => break,
                _ => {} // ParseComplete, BindComplete, CommandComplete, NoData, notices
            }
        }
        match failure {
            Some(e) => Err(e),
            None => Ok(rows),
        }
    }

    /// Runs one statement and discards its rows.
    pub fn exec(&mut self, sql: &str, params: &[Option<&str>]) -> Result<(), PgError> {
        self.query(sql, params).map(|_| ())
    }

    /// The first column of the first row, or an error if there is none.
    pub fn value(&mut self, sql: &str, params: &[Option<&str>]) -> Result<Option<String>, PgError> {
        self.query(sql, params)?.into_iter().next().and_then(|r| r.into_iter().next()).ok_or_else(|| local("the query returned no row"))
    }
}

fn data_row(p: &[u8]) -> Result<Row, PgError> {
    let bad = || local("the server sent a malformed row");
    let n = i16::from_be_bytes(p.get(..2).ok_or_else(bad)?.try_into().unwrap()) as usize;
    let mut at = 2;
    let mut row = Vec::with_capacity(n);
    for _ in 0..n {
        let len = i32::from_be_bytes(p.get(at..at + 4).ok_or_else(bad)?.try_into().unwrap());
        at += 4;
        if len < 0 {
            row.push(None);
        } else {
            let v = p.get(at..at + len as usize).ok_or_else(bad)?;
            row.push(Some(String::from_utf8_lossy(v).into_owned()));
            at += len as usize;
        }
    }
    Ok(row)
}

/// Keeps the SQLSTATE and the primary message only. DETAIL, HINT, WHERE and the rest are dropped: a constraint
/// failure's DETAIL quotes the failing row, which carries the device token.
fn error_fields(p: &[u8]) -> PgError {
    let (mut code, mut msg) = (String::new(), String::new());
    let mut rest = p;
    while let Some((&field, tail)) = rest.split_first() {
        if field == 0 {
            break;
        }
        let end = tail.iter().position(|&b| b == 0).unwrap_or(tail.len());
        let value = String::from_utf8_lossy(&tail[..end]).into_owned();
        match field {
            b'C' => code = value,
            b'M' => msg = value,
            _ => {}
        }
        rest = tail.get(end + 1..).unwrap_or(&[]);
    }
    PgError { code, message: msg }
}

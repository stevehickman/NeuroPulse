//! The ingest service against a real PostgreSQL: sealed staging that survives a crash and holds no plaintext, the
//! month's batch, key destruction, the HTTP path, and the start-up settings check (`REQ-SHDR-14`, `REQ-SHDR-15`).
//!
//! Each test starts its own throwaway cluster from the PostgreSQL binaries on PATH or under
//! `/usr/lib/postgresql/<v>/bin`, listening on a Unix socket in its own directory only. `initdb` refuses to run as
//! root, so as root the server runs as the `postgres` user. The reference server settings
//! (`deploy/postgresql.conf`) are appended to every cluster's configuration unless a test says otherwise.

use neurone_fleet_ingest::pg::{Pg, PgConfig};
use neurone_fleet_ingest::{serve, Ingest, RecordParser, Refusal, UndefinedFormat};
use serde_json::{json, Value};
use std::io::{Read, Write};
use std::net::TcpStream;
use std::path::{Path, PathBuf};
use std::process::Command;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::Arc;

const ROOT: &str = concat!(env!("CARGO_MANIFEST_DIR"), "/../../..");
const MONTH: &str = "2026-10-01";
const REFERENCE_CONF: &str = include_str!("../deploy/postgresql.conf");

fn bin(name: &str) -> PathBuf {
    if let Some(p) = std::env::var_os("PATH").and_then(|path| std::env::split_paths(&path).map(|d| d.join(name)).find(|p| p.exists())) {
        return p;
    }
    let mut versions: Vec<PathBuf> = std::fs::read_dir("/usr/lib/postgresql").expect("no PostgreSQL installed").flatten().map(|e| e.path()).collect();
    versions.sort();
    versions.last().map(|v| v.join("bin").join(name)).filter(|p| p.exists()).unwrap_or_else(|| panic!("{name} not found"))
}

fn is_root() -> bool {
    Command::new("id").arg("-u").output().map(|o| String::from_utf8_lossy(&o.stdout).trim() == "0").unwrap_or(false)
}

static NEXT: AtomicUsize = AtomicUsize::new(0);

struct Cluster {
    dir: PathBuf,
    root: bool,
}

impl Cluster {
    fn run(&self, program: PathBuf, args: &[&str]) -> std::process::Output {
        let mut cmd = if self.root {
            let mut c = Command::new("runuser");
            c.args(["-u", "postgres", "--"]).arg(&program);
            c
        } else {
            Command::new(&program)
        };
        cmd.args(args).env("LC_ALL", "C").env("LANG", "C").output().expect("could not run a PostgreSQL binary")
    }

    fn start(conf: &str) -> Cluster {
        let dir = std::env::temp_dir().join(format!("np-ingest-{}-{}", std::process::id(), NEXT.fetch_add(1, Ordering::SeqCst)));
        let _ = std::fs::remove_dir_all(&dir);
        std::fs::create_dir_all(&dir).unwrap();
        let root = is_root();
        if root {
            assert!(Command::new("chown").args(["postgres", dir.to_str().unwrap()]).status().unwrap().success());
        }
        let c = Cluster { dir, root };
        let data = c.data();
        let out = c.run(bin("initdb"), &["-D", &data, "-U", "np", "--auth=trust"]);
        assert!(out.status.success(), "initdb: {}", String::from_utf8_lossy(&out.stderr));
        let mut f = std::fs::OpenOptions::new().append(true).open(format!("{data}/postgresql.conf")).unwrap();
        writeln!(f, "\n{conf}\nlisten_addresses = ''\nunix_socket_directories = '{}'", c.dir.display()).unwrap();
        c.up();
        let out = Command::new(bin("createdb")).args(["-h", c.sock(), "-U", "np", "shdr"]).output().unwrap();
        assert!(out.status.success(), "createdb: {}", String::from_utf8_lossy(&out.stderr));
        c.psql_file(&format!("{ROOT}/ci/shdr/shdr_fleet_schema.sql"));
        c.psql_file(&format!("{ROOT}/infra/fleet/ingest/shdr_batch_writer.sql"));
        c
    }

    fn data(&self) -> String {
        format!("{}/data", self.dir.display())
    }
    fn sock(&self) -> &str {
        self.dir.to_str().unwrap()
    }

    fn up(&self) {
        let out = self.run(bin("pg_ctl"), &["-D", &self.data(), "-l", &format!("{}/pg.log", self.dir.display()), "-w", "start"]);
        assert!(out.status.success(), "pg_ctl start: {}", String::from_utf8_lossy(&out.stderr));
    }

    /// A crash: the server stops without a checkpoint, as on power loss, and starts again with crash recovery.
    fn crash_and_restart(&self) {
        self.run(bin("pg_ctl"), &["-D", &self.data(), "-m", "immediate", "stop"]);
        self.up();
    }

    fn psql_file(&self, path: &str) {
        let out = Command::new(bin("psql")).args(["-h", self.sock(), "-U", "np", "-d", "shdr", "-X", "-q", "-v", "ON_ERROR_STOP=1", "-f", path]).output().unwrap();
        assert!(out.status.success(), "{path}: {}", String::from_utf8_lossy(&out.stderr));
    }

    fn config(&self, user: &str) -> PgConfig {
        PgConfig { host: self.sock().into(), port: 5432, user: user.into(), dbname: "shdr".into() }
    }

    fn sql(&self) -> Pg {
        Pg::connect(&self.config("np")).expect("connect")
    }

    fn keys(&self) -> String {
        let k = self.dir.join("keys");
        std::fs::create_dir_all(&k).unwrap();
        k.to_str().unwrap().into()
    }
}

impl Drop for Cluster {
    fn drop(&mut self) {
        self.run(bin("pg_ctl"), &["-D", &self.data(), "-m", "immediate", "stop"]);
        let _ = std::fs::remove_dir_all(&self.dir);
    }
}

/// A test parser: the record is the rows as JSON text. The real format is `OI-FLEET-02`.
struct JsonRecord;
impl RecordParser for JsonRecord {
    fn parse(&self, record: &[u8]) -> Result<Value, Refusal> {
        serde_json::from_slice(record).map_err(|_| Refusal::Malformed)
    }
}

fn token(n: u64) -> String {
    format!("{:016x}", 0x5eed_0000_0000_0000u64 | n).repeat(4)
}

/// One upload's rows, without the token (the service adds it).
fn upload(sessions: i64) -> Value {
    json!({
        "devices": [{ "device_model": "NP-T1-HOME-STD", "hw_revision": "B", "manufacture_date": "2026-01-01", "factory_id": "F1",
                      "session_count": sessions, "usb_c_insertion_count": sessions + 3, "supercap_cycle_count": 2 * sessions }],
        "hub_thermal_telemetry": [{ "session_index": sessions, "hub_ntc_celsius": 31.5 }],
        "power_telemetry": [{ "session_index": sessions, "pd_negotiated_watts": 65, "supercap_capacitance_f": 22.0 }],
    })
}

fn body(v: &Value) -> Vec<u8> {
    v.to_string().into_bytes()
}

fn one(pg: &mut Pg, sql: &str) -> String {
    pg.value(sql, &[]).unwrap().unwrap_or_default()
}

fn found_in_sealed(pg: &mut Pg, needle: &str) -> bool {
    one(pg, &format!("SELECT (position('{needle}'::bytea in pg_read_binary_file(pg_relation_filepath('np_stage.sealed'))) > 0)::text")) == "true"
}

fn found_in_wal(pg: &mut Pg, needle: &str) -> bool {
    one(pg, &format!(
        "SELECT COALESCE(bool_or(position('{needle}'::bytea in pg_read_binary_file('pg_wal/' || name)) > 0), false)::text \
         FROM pg_ls_waldir() WHERE name ~ '^[0-9A-F]{{24}}$'"
    )) == "true"
}

// @verifies REQ-SHDR-14#e REQ-SHDR-15#c
#[test]
fn staged_uploads_survive_a_crash_and_are_written_by_their_month_batch() {
    let c = Cluster::start(REFERENCE_CONF);
    let keys = c.keys();
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    for n in 0..30 {
        assert_eq!(ingest.stage(&token(n), &body(&upload(10 + n as i64)), Some(MONTH)), 200);
    }
    drop(ingest);
    c.crash_and_restart();
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "30", "staged uploads lost in the crash");
    assert!(Path::new(&format!("{keys}/2026-10.key")).exists());

    let written = ingest.flush().unwrap();
    assert_eq!(written.len(), 1);
    assert_eq!((written[0].month.as_str(), written[0].uploads), (MONTH, 30));
    assert_eq!(one(&mut pg, "SELECT count(*) FROM devices"), "30");
    assert_eq!(one(&mut pg, "SELECT count(DISTINCT xmin::text) FROM (SELECT xmin FROM devices UNION ALL SELECT xmin FROM hub_thermal_telemetry \
                              UNION ALL SELECT xmin FROM power_telemetry) x"), "1");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "0");
    assert_eq!(one(&mut pg, "SELECT string_agg(month::text, ',') FROM np_stage.batches"), MONTH);
    assert!(!Path::new(&format!("{keys}/2026-10.key")).exists(), "the month's key outlived its batch");
}

// @verifies REQ-SHDR-14#e
#[test]
fn staging_and_its_wal_hold_no_plaintext() {
    let c = Cluster::start(REFERENCE_CONF);
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap();
    let t = token(0xabc);
    assert_eq!(ingest.stage(&t, &body(&upload(77)), Some(MONTH)), 200);
    let mut pg = c.sql();
    pg.exec("CHECKPOINT", &[]).unwrap();
    let raw = format!("\\x{t}");
    let text = format!("\\x{}", t.bytes().map(|b| format!("{b:02x}")).collect::<String>()); // the token as JSON text
    assert!(!found_in_sealed(&mut pg, &raw) && !found_in_sealed(&mut pg, &text), "the token is readable in np_stage.sealed");
    assert!(!found_in_wal(&mut pg, &raw) && !found_in_wal(&mut pg, &text), "the token is readable in the WAL before its batch");
    // The positive control: once the batch writes the device, the same search finds the token in the WAL, so the
    // search above could have found it.
    ingest.flush().unwrap();
    pg.exec("CHECKPOINT", &[]).unwrap();
    assert!(found_in_wal(&mut pg, &raw), "the search cannot see a token that is in the WAL");
}

// @verifies REQ-SHDR-14#c
#[test]
fn an_open_month_stays_staged() {
    let c = Cluster::start(REFERENCE_CONF);
    let keys = c.keys();
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    assert_eq!(ingest.stage(&token(1), &body(&upload(5)), None), 200);
    assert!(ingest.flush().unwrap().is_empty());
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "1");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM devices"), "0");
    let current = one(&mut pg, "SELECT to_char(NOW(), 'YYYY-MM')");
    assert!(Path::new(&format!("{keys}/{current}.key")).exists());
}

fn post(addr: std::net::SocketAddr, token: Option<&str>, content_type: &str, body: &[u8]) -> u16 {
    let mut s = TcpStream::connect(addr).unwrap();
    let mut req = format!("POST /v1/shdr HTTP/1.1\r\nHost: ingest\r\nContent-Type: {content_type}\r\nContent-Length: {}\r\n", body.len());
    if let Some(t) = token {
        req.push_str(&format!("X-NP-Device-Token: {t}\r\n"));
    }
    req.push_str("\r\n");
    s.write_all(req.as_bytes()).unwrap();
    s.write_all(body).unwrap();
    let mut answer = String::new();
    s.read_to_string(&mut answer).unwrap();
    answer.split(' ').nth(1).unwrap().parse().unwrap()
}

// @verifies REQ-SHDR-15#c,d
#[test]
fn the_http_path_answers_only_what_it_has_kept() {
    let c = Cluster::start(REFERENCE_CONF);
    let ingest = Arc::new(Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap());
    let addr = serve("127.0.0.1:0", ingest).unwrap();
    let ok = body(&upload(9));
    assert_eq!(post(addr, Some(&token(2)), "application/octet-stream", &ok), 200);
    assert_eq!(post(addr, Some("ABC"), "application/octet-stream", &ok), 400, "a malformed token");
    assert_eq!(post(addr, None, "application/octet-stream", &ok), 400, "no token");
    assert_eq!(post(addr, Some(&token(2)), "text/plain", &ok), 415);
    assert_eq!(post(addr, Some(&token(2)), "application/octet-stream", b"not json"), 400, "a record the parser refuses");
    let mut refused = upload(9);
    refused["power_telemetry"][0]["pd_negotiated_watts"] = json!(7);
    assert_eq!(post(addr, Some(&token(3)), "application/octet-stream", &body(&refused)), 400, "a record the tables refuse");
    // A row naming another device is filed under the header's token, never the one the record names.
    let mut other = upload(11);
    other["hub_thermal_telemetry"][0]["warranty_token"] = json!(format!("\\x{}", token(99)));
    assert_eq!(post(addr, Some(&token(4)), "application/octet-stream", &body(&other)), 200);
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "2", "only the two accepted uploads are staged");

    let undefined = Arc::new(Ingest::start(c.config("np"), Box::new(UndefinedFormat), &c.keys()).unwrap());
    let addr = serve("127.0.0.1:0", undefined).unwrap();
    assert_eq!(post(addr, Some(&token(5)), "application/octet-stream", &ok), 503, "the format is not defined: the phone must keep the record");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "2");
}

// @verifies REQ-SHDR-15#d
#[test]
fn every_row_is_filed_under_the_header_token() {
    let c = Cluster::start(REFERENCE_CONF);
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap();
    let mut other = upload(11);
    other["hub_thermal_telemetry"][0]["warranty_token"] = json!(format!("\\x{}", token(99)));
    assert_eq!(ingest.stage(&token(4), &body(&other), Some(MONTH)), 200);
    ingest.flush().unwrap();
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT string_agg(DISTINCT encode(warranty_token, 'hex'), ',') FROM hub_thermal_telemetry"), token(4));
}

// @verifies REQ-SHDR-15#a,b
#[test]
fn the_service_refuses_a_misconfigured_server() {
    // PostgreSQL's defaults log a refused row in full.
    let c = Cluster::start("");
    let e = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).err().expect("started on default settings");
    assert!(e.contains("log_error_verbosity"), "{e}");

    let c = Cluster::start(REFERENCE_CONF);
    assert!(Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).is_ok());
    let mut pg = c.sql();
    pg.exec("ALTER SYSTEM SET log_statement = 'all'", &[]).unwrap();
    pg.exec("SELECT pg_reload_conf()", &[]).unwrap();
    std::thread::sleep(std::time::Duration::from_millis(500));
    let e = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).err().expect("started with statement logging");
    assert!(e.contains("log_statement"), "{e}");
    pg.exec("ALTER SYSTEM RESET log_statement", &[]).unwrap();
    pg.exec("SELECT pg_reload_conf()", &[]).unwrap();
    std::thread::sleep(std::time::Duration::from_millis(500));

    pg.exec("CREATE ROLE curious", &[]).unwrap();
    pg.exec("GRANT USAGE ON SCHEMA np_stage TO curious", &[]).unwrap();
    let e = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).err().expect("started with staging readable");
    assert!(e.contains("curious"), "{e}");
    pg.exec("REVOKE USAGE ON SCHEMA np_stage FROM curious", &[]).unwrap();
    assert!(Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).is_ok());
    // Through a built-in role that reads every schema.
    pg.exec("GRANT pg_read_all_data TO curious", &[]).unwrap();
    let e = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).err().expect("started with staging readable via pg_read_all_data");
    assert!(e.contains("curious"), "{e}");
}

// @verifies REQ-SHDR-14#e
#[test]
fn keys_that_open_nothing_are_removed_at_start() {
    let c = Cluster::start(REFERENCE_CONF);
    let keys = c.keys();
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    assert_eq!(ingest.stage(&token(1), &body(&upload(5)), Some("2026-08-01")), 200); // closed, has a row: kept
    assert_eq!(ingest.stage(&token(2), &body(&upload(6)), None), 200); // the open month: kept
    drop(ingest);
    let mut pg = c.sql();
    pg.exec("INSERT INTO np_stage.batches VALUES ('2026-07-01')", &[]).unwrap();
    for m in ["2026-07", "2026-09"] {
        std::fs::write(format!("{keys}/{m}.key"), [7u8; 32]).unwrap(); // written; closed with no row
    }
    Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    let current = one(&mut pg, "SELECT to_char(NOW(), 'YYYY-MM')");
    let mut left: Vec<String> = std::fs::read_dir(&keys).unwrap().flatten().map(|e| e.file_name().into_string().unwrap()).collect();
    left.sort();
    assert_eq!(left, vec!["2026-08.key".to_string(), format!("{current}.key")]);
}

// @verifies REQ-SHDR-14#e
#[test]
fn a_sealed_row_that_does_not_open_stops_its_month() {
    let c = Cluster::start(REFERENCE_CONF);
    let keys = c.keys();
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &keys).unwrap();
    for n in 0..3 {
        assert_eq!(ingest.stage(&token(n), &body(&upload(5 + n as i64)), Some(MONTH)), 200);
    }
    let mut pg = c.sql();
    pg.exec("UPDATE np_stage.sealed SET sealed = overlay(sealed placing '\\xff'::bytea from 20) \
             WHERE ctid = (SELECT min(ctid) FROM np_stage.sealed)", &[]).unwrap();
    assert!(ingest.flush().is_err());
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "3");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM devices"), "0");
    assert!(Path::new(&format!("{keys}/2026-10.key")).exists(), "a month that did not write lost its key");
}

// @verifies REQ-SHDR-15#b
#[test]
fn the_reference_roles_let_the_ingest_run_and_keep_readers_out_of_staging() {
    let c = Cluster::start(REFERENCE_CONF);
    c.psql_file(&format!("{ROOT}/infra/fleet/ingest/deploy/roles.sql"));
    let ingest = Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap();
    assert_eq!(ingest.stage(&token(1), &body(&upload(5)), Some(MONTH)), 200);
    assert_eq!(ingest.flush().unwrap().len(), 1);
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) FROM devices"), "1");
    assert_eq!(one(&mut pg, "SELECT has_schema_privilege('np_shdr_reader', 'np_stage', 'USAGE')::text"), "false");
    assert_eq!(one(&mut pg, "SELECT has_table_privilege('np_shdr_reader', 'public.devices', 'SELECT')::text"), "true");
}

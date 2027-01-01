//! The ingest service against a real PostgreSQL: sealed staging that survives a crash and holds no plaintext, the
//! month's batch, key destruction, the HTTP path, the start-up settings check (`REQ-SHDR-14`, `REQ-SHDR-15`), and the
//! records the hub's writer produced, read and written into their rows (`REQ-SHDR-21`, `REQ-SHDR-22`).
//!
//! Each test starts its own throwaway cluster from the PostgreSQL binaries on PATH or under
//! `/usr/lib/postgresql/<v>/bin`, listening on a Unix socket in its own directory only. `initdb` refuses to run as
//! root, so as root the server runs as the `postgres` user. The reference server settings
//! (`deploy/postgresql.conf`) are appended to every cluster's configuration unless a test says otherwise.

use neurone_fleet_ingest::pg::{Pg, PgConfig};
use neurone_fleet_ingest::live_tokens::{LiveTokenGate, MAX_AGE};
use neurone_fleet_ingest::predictions::PredictionReader;
use neurone_fleet_ingest::record::ShdrRecord;
use neurone_fleet_ingest::{serve, Answer, Ingest, RecordParser, Refusal};
use neurone_npps_core::predictions::{self, Part, Prediction};
use neurone_npps_core::warranty_registry::{encode_live_tokens, public_key};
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

/// A test parser: the record is the rows as JSON text, so a test can send any rows. The service runs [`ShdrRecord`].
struct JsonRecord;
impl RecordParser for JsonRecord {
    fn parse(&self, record: &[u8]) -> Result<Value, Refusal> {
        serde_json::from_slice(record).map_err(|_| Refusal::Malformed)
    }
}

/// The records the hub's writer produced (`firmware/hub_control/tests/np_shdr_record_tests.c`), each with the rows it
/// was written from.
fn golden() -> Vec<(String, Vec<u8>, Value)> {
    let text = std::fs::read_to_string(format!("{ROOT}/common/testdata/shdr-record-golden.json")).unwrap();
    let file: Value = serde_json::from_str(&text).unwrap();
    file["records"]
        .as_array()
        .unwrap()
        .iter()
        .map(|r| {
            let hex = r["hex"].as_str().unwrap();
            let bytes = (0..hex.len()).step_by(2).map(|i| u8::from_str_radix(&hex[i..i + 2], 16).unwrap()).collect();
            (r["name"].as_str().unwrap().to_string(), bytes, r["rows"].clone())
        })
        .collect()
}

fn token(n: u64) -> String {
    format!("{:016x}", 0x5eed_0000_0000_0000u64 | n).repeat(4)
}

/// One upload's rows, without the token (the service adds it).
fn upload(sessions: i64) -> Value {
    json!({
        "devices": [{ "device_model": "NP-T1-HOME-STD", "hw_revision": "B", "manufacture_date": "2026-01-01", "factory_id": "F1",
                      "record_seq": sessions }],
        "hub_thermal_telemetry": [{ "ntc_reference_drift_flag": false }],
        "power_telemetry": [{ "pd_lowest_watts": 65, "pd_negotiation_failures": sessions, "supercap_capacitance_f": 22.0 }],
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

// @verifies REQ-SHDR-14#h
#[test]
fn a_month_in_several_parts_is_one_transaction_and_merges_each_device_once() {
    let c = Cluster::start(REFERENCE_CONF);
    // Seven uploads to a part and three to a device: two devices a part, so twelve devices make six parts, and a
    // device's three uploads are merged in one part whatever order they were staged in.
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap().with_part_uploads(7);
    for round in [2i64, 0, 1] {
        for n in 0..12 {
            assert_eq!(ingest.stage(&token(n), &body(&upload(10 + round)), Some(MONTH)), 200);
        }
    }
    let written = ingest.flush().unwrap();
    assert_eq!(written.len(), 1);
    assert_eq!((written[0].uploads, written[0].parts), (36, 6), "every upload, in parts of whole devices");
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) || ',' || min(record_seq) || ',' || max(record_seq) FROM devices"), "12,12,12",
               "each device takes its newest upload's counters");
    assert_eq!(one(&mut pg, "SELECT count(*) || ',' || min(pd_negotiation_failures) FROM power_telemetry"), "12,12",
               "one latest-state row per device (schema revision I), from its newest upload");
    assert_eq!(one(&mut pg, "SELECT count(DISTINCT xmin::text) FROM (SELECT xmin FROM devices UNION ALL SELECT xmin FROM hub_thermal_telemetry \
                              UNION ALL SELECT xmin FROM power_telemetry UNION ALL SELECT xmin FROM np_stage.batches) x"), "1",
               "the parts are one transaction");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "0");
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
    refused["power_telemetry"][0]["pd_lowest_watts"] = json!(7);
    assert_eq!(post(addr, Some(&token(3)), "application/octet-stream", &body(&refused)), 400, "a record the tables refuse");
    // A row naming another device is filed under the header's token, never the one the record names.
    let mut other = upload(11);
    other["hub_thermal_telemetry"][0]["warranty_token"] = json!(format!("\\x{}", token(99)));
    assert_eq!(post(addr, Some(&token(4)), "application/octet-stream", &body(&other)), 200);
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "2", "only the two accepted uploads are staged");

    // The service's parser: a record of a format it does not read is kept by the phone (503), one that is not a record
    // is refused (400), and neither is staged.
    let real = Arc::new(Ingest::start(c.config("np"), Box::new(ShdrRecord), &c.keys()).unwrap());
    let addr = serve("127.0.0.1:0", real).unwrap();
    let mut later = golden()[0].1.clone();
    later[4] = 3;
    assert_eq!(post(addr, Some(&token(5)), "application/octet-stream", &later), 503, "a later format: the phone must keep the record");
    assert_eq!(post(addr, Some(&token(5)), "application/octet-stream", &ok), 400, "JSON is not a record");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "2");
}

// @verifies REQ-SHDR-21#c,d REQ-SHDR-22#a
#[test]
fn the_records_the_hub_wrote_are_staged_and_written_into_their_rows() {
    let c = Cluster::start(REFERENCE_CONF);
    let ingest = Ingest::start(c.config("np"), Box::new(ShdrRecord), &c.keys()).unwrap();
    let records = golden();
    assert!(records.len() >= 4);
    for (n, (name, bytes, _)) in records.iter().enumerate() {
        assert_eq!(ingest.stage(&token(n as u64 + 1), bytes, Some(MONTH)), 200, "{name}");
    }
    // A record the hub's writer could not have written: the tables refuse it (a required column left out), so 400.
    let mut short = records[0].1.clone();
    short[6] = 1; // one section: the devices row alone
    let devices_end = 8 + 3 + 1 + (2 + 14) + (2 + 1) + (1 + 3) + (2 + 3) + (1 + 4);
    let length = short.len();
    short[devices_end..].fill(0);
    assert_eq!(ingest.stage(&token(90), &short, Some(MONTH)), 200, "the control: the devices row alone is a record");
    let mut no_model = short.clone();
    no_model[11] = 4; // four fields: drop device_model
    no_model.drain(12..12 + 2 + 14);
    no_model.resize(length, 0);
    assert_eq!(ingest.stage(&token(91), &no_model, Some(MONTH)), 400, "a devices row without its required model");
    assert_eq!(ingest.stage(&token(92), &records[0].1[..records[0].1.len() - 1], Some(MONTH)), 400, "a record cut short");
    ingest.flush().unwrap();

    let mut pg = c.sql();
    for (n, (name, _, rows)) in records.iter().enumerate() {
        let t = token(n as u64 + 1);
        let device = one(&mut pg, &format!(
            "SELECT row_to_json(d)::text FROM (SELECT device_model, hw_revision, manufacture_date::text AS manufacture_date, factory_id, \
             record_seq FROM devices WHERE warranty_token = '\\x{t}'::bytea) d"));
        assert_eq!(serde_json::from_str::<Value>(&device).unwrap(), rows["devices"][0], "{name}: the devices row");
        // The tables the hub keeps (NP-FW-HUB-001 §6.12), each row written as the record carried it.
        let tables: Vec<&String> = rows.as_object().unwrap().keys().collect();
        const KEPT: [&str; 6] = ["devices", "module_inventory", "accessory_port_auth", "irlt_telemetry", "fault_log", "storage_health"];
        assert!(tables.iter().all(|t| KEPT.contains(&t.as_str())), "{name}: {tables:?}");
        for (table, columns, order) in [
            ("module_inventory", "socket_number, module_ref, module_part_type", "socket_number"),
            ("irlt_telemetry", "regulatory_cleared", "1"),
            ("fault_log", "fault_seq, fault_type, fault_source, fault_cleared", "fault_seq"),
            ("storage_health", "pre_eol_info, wear_indicator_slc, eol_block_flag", "1"),
        ] {
            let written = one(&mut pg, &format!(
                "SELECT COALESCE(json_agg(json_strip_nulls(row_to_json(r))), '[]')::text FROM \
                 (SELECT {columns} FROM {table} WHERE warranty_token = '\\x{t}'::bytea ORDER BY {order}) r"));
            let want = rows.get(table).cloned().unwrap_or_else(|| json!([]));
            assert_eq!(serde_json::from_str::<Value>(&written).unwrap(), want, "{name}: {table}");
        }
        if let Some(want) = rows.get("accessory_port_auth") {
            let got = one(&mut pg, &format!(
                "SELECT json_agg(json_build_object('accessory_slot', accessory_slot, 'auth_failed', auth_failed) ORDER BY accessory_slot)::text \
                 FROM accessory_port_auth WHERE warranty_token = '\\x{t}'::bytea"));
            assert_eq!(serde_json::from_str::<Value>(&got).unwrap(), *want, "{name}: the port rows");
        }
    }
    assert_eq!(one(&mut pg, &format!("SELECT count(*) FROM devices WHERE warranty_token = '\\x{}'::bytea", token(91))), "0");
}

// @verifies REQ-SHDR-14#e
#[test]
fn a_record_with_every_ports_row_stages_to_the_same_length_and_is_written_at_the_batch() {
    // Staging A (OI-PRIV-123 (6), the user 2026-12-26): the record itself is sealed, not its rows as JSON, so a record
    // carrying accessory_port_auth's 19 rows stages to the same length as the devices row alone, and the batch parses
    // it again into its rows.
    let c = Cluster::start(REFERENCE_CONF);
    let ingest = Ingest::start(c.config("np"), Box::new(ShdrRecord), &c.keys()).unwrap();
    let plain = golden()[0].1.clone();
    let mut ports = plain.clone();
    let length = ports.len();
    while ports.last() == Some(&0) {
        ports.pop(); // the fill (the devices row's last byte, of record_seq 1234, is not 0)
    }
    ports[6] = 2; // two sections
    ports.extend([10u8, 0, 19]);
    for slot in 0..19u8 {
        ports.extend([2u8, 1, 0, slot, 2, u8::from(slot == 9)]); // accessory_slot, auth_failed (slot 9 failed)
    }
    ports.resize(length, 0);
    assert_eq!(ingest.stage(&token(1), &plain, Some(MONTH)), 200);
    assert_eq!(ingest.stage(&token(2), &ports, Some(MONTH)), 200);
    let mut pg = c.sql();
    assert_eq!(one(&mut pg, "SELECT count(DISTINCT octet_length(sealed))::text FROM np_stage.sealed"), "1", "one staged length");
    ingest.flush().unwrap();
    assert_eq!(one(&mut pg, "SELECT count(*)::text FROM accessory_port_auth"), "19");
    assert_eq!(one(&mut pg, "SELECT string_agg(accessory_slot::text, ',') FROM accessory_port_auth WHERE auth_failed"), "9");
    assert_eq!(one(&mut pg, "SELECT count(*)::text FROM devices"), "2");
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

// ── The predicted faults in the answer (REQ-SHDR-27, OI-PRIV-126) ─────────────────────────────────────────────────────

/// A cluster with the reference roles.
fn with_roles() -> Cluster {
    let c = Cluster::start(REFERENCE_CONF);
    c.psql_file(&format!("{ROOT}/infra/fleet/ingest/deploy/roles.sql"));
    c
}

fn reader(c: &Cluster) -> PredictionReader {
    PredictionReader::start(c.config("np_prediction_return"), "np_ingest").unwrap()
}

/// Puts helmets 1 and 2 in the fleet and gives helmet 1 one prediction of every kind, helmet 2 one of its own.
fn predict(c: &Cluster) {
    let ingest = Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap();
    for n in 1..=2 {
        assert_eq!(ingest.stage(&token(n), &body(&upload(5)), Some(MONTH)), 200);
    }
    ingest.flush().unwrap();
    let mut pg = c.sql();
    for (n, kind, part, key, value, fault) in [
        (1, "MODULE", "T1-A-PBM-BASE", "module_ref", "'\\x11111111111111111111111111111111'", "derate"),
        (1, "PORT", "VNS_CLIP", "accessory_slot", "9", "contact_wear"),
        (1, "SOCKET", "SOCKET", "socket_number", "12", "contact_wear"),
        (1, "HELMET", "SUPERCAP", "module_ref", "NULL", "capacitance_low"),
        (2, "HELMET", "EMMC", "module_ref", "NULL", "wear"),
    ] {
        pg.exec(&format!("INSERT INTO predictions (warranty_token, part_kind, part_type, {key}, fault_type, model_version) \
                          VALUES ('\\x{}', '{kind}', '{part}', {value}, '{fault}', 'p1-0')", token(n)), &[]).unwrap();
    }
}

fn faults(list: &[u8]) -> Vec<(Part, String)> {
    predictions::decode(list).unwrap().into_iter().map(|p: Prediction| (p.part, p.fault_type)).collect()
}

// @verifies REQ-SHDR-27#a,b,c
#[test]
fn a_taken_upload_is_answered_with_the_helmets_whole_current_set_and_no_other_helmets() {
    let c = with_roles();
    predict(&c);
    let ingest = Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap().with_predictions(reader(&c));
    let a = ingest.answer(&token(1), &body(&upload(6)), None);
    assert_eq!(a.status, 200);
    assert_eq!(faults(a.list.as_deref().unwrap()), vec![
        (Part::Helmet, "capacitance_low".to_string()),
        (Part::Socket(12), "contact_wear".into()),
        (Part::Port(9), "contact_wear".into()),
        (Part::Module([0x11; 16]), "derate".into()),
    ]);
    // An unchanged helmet's upload is answered with its set again, and a helmet with none with an empty list.
    assert_eq!(ingest.answer(&token(1), &body(&upload(6)), None), a);
    assert_eq!(ingest.answer(&token(3), &body(&upload(6)), None), Answer { status: 200, list: Some(b"NPPF\x01\x00".to_vec()) });

    // The model withdraws one: the next answer does not have it.
    let mut pg = c.sql();
    pg.exec(&format!("DELETE FROM predictions WHERE warranty_token = '\\x{}' AND part_kind = 'SOCKET'", token(1)), &[]).unwrap();
    assert_eq!(faults(ingest.answer(&token(1), &body(&upload(6)), None).list.as_deref().unwrap()).len(), 3);
}

// @verifies REQ-SHDR-27#a
#[test]
fn an_answer_that_is_not_a_200_carries_no_list() {
    let c = with_roles();
    predict(&c);
    let path = c.dir.join("live-tokens.bin");
    let ingest = Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap()
        .with_live_tokens(LiveTokenGate::new(&path, public_key(&EXPORT_SEED)))
        .with_predictions(reader(&c));
    let ask = |t: &str, b: &[u8]| ingest.answer(t, b, None);
    assert_eq!(ask(&token(1), &body(&upload(6))), Answer { status: 503, list: None }, "no live-token list yet");
    write_list(&path, &EXPORT_SEED, unix_now(), &[1]);
    assert_eq!(ask(&token(2), &body(&upload(6))), Answer { status: 410, list: None }, "helmet 2's registration is not live");
    assert_eq!(ask("x", &body(&upload(6))), Answer { status: 400, list: None });
    assert_eq!(ask(&token(1), b"not a record"), Answer { status: 400, list: None });
    let refused = json!({ "devices": [{ "device_model": "NP-T1-HOME-STD", "hw_revision": "B", "manufacture_date": "2026-01-01", "factory_id": "F1", "record_seq": -1 }] });
    assert_eq!(ask(&token(1), &body(&refused)), Answer { status: 400, list: None }, "a record the tables refuse is not committed");
    assert!(ask(&token(1), &body(&upload(6))).list.is_some(), "control: the same helmet's upload, taken");
}

// @verifies REQ-SHDR-27#a,b
#[test]
fn a_set_that_cannot_be_read_or_carried_whole_leaves_a_200_with_no_list() {
    let c = with_roles();
    predict(&c);
    let ingest = Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap().with_predictions(reader(&c));
    let mut pg = c.sql();
    // 256 predictions are one more than a list holds: none is returned, not 255 of them.
    pg.exec(&format!("INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) \
                      SELECT '\\x{}', 'HELMET', 'EMMC', 'f' || g, 'p1-0' FROM generate_series(1, 256) g", token(3)), &[]).err().expect("helmet 3 is not in the fleet yet");
    pg.exec(&format!("INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) \
                      SELECT '\\x{}', 'HELMET', 'EMMC', 'f' || g, 'p1-0' FROM generate_series(1, 256) g", token(2)), &[]).unwrap();
    assert_eq!(ingest.answer(&token(2), &body(&upload(6)), None), Answer { status: 200, list: None });
    pg.exec("REVOKE SELECT ON predictions FROM np_prediction_return", &[]).unwrap();
    assert_eq!(ingest.answer(&token(1), &body(&upload(6)), None), Answer { status: 200, list: None }, "the record was still taken");
    assert_eq!(ingest.counters.no_list.load(Ordering::Relaxed), 2);
    assert_eq!(ingest.counters.staged.load(Ordering::Relaxed), 2);
}

// @verifies REQ-SHDR-27#a REQ-SHDR-26#d
#[test]
fn the_service_refuses_a_predictions_role_that_reaches_more_or_is_audited() {
    let c = with_roles();
    let start = || PredictionReader::start(c.config("np_prediction_return"), "np_ingest").err();
    assert_eq!(start(), None);
    let mut pg = c.sql();
    for (what, broken, mended) in [
        ("public.devices", "GRANT SELECT ON devices TO np_prediction_return", "REVOKE ALL ON devices FROM np_prediction_return"),
        ("np_stage.sealed", "GRANT SELECT ON np_stage.sealed TO np_prediction_return", "REVOKE ALL ON np_stage.sealed FROM np_prediction_return"),
        ("change predictions", "GRANT DELETE ON predictions TO np_prediction_return", "REVOKE DELETE ON predictions FROM np_prediction_return"),
        ("cannot read", "REVOKE SELECT ON predictions FROM np_prediction_return", "GRANT SELECT ON predictions TO np_prediction_return"),
        ("np_ingest", "GRANT SELECT ON predictions TO np_ingest", "REVOKE ALL ON predictions FROM np_ingest"),
        ("np_ingest", "GRANT UPDATE ON predictions_for_claims TO np_ingest", "REVOKE ALL ON predictions_for_claims FROM np_ingest"),
        ("pgaudit.role", "ALTER ROLE np_prediction_return SET pgaudit.role = 'np_auditor'", "ALTER ROLE np_prediction_return SET pgaudit.role = ''"),
    ] {
        pg.exec(broken, &[]).unwrap();
        let e = start().unwrap_or_else(|| panic!("started after: {broken}"));
        assert!(e.contains(what), "{broken}: {e}");
        pg.exec(mended, &[]).unwrap();
        assert_eq!(start(), None, "after: {mended}");
    }
}

// @verifies REQ-SHDR-27#a,b
#[test]
fn the_list_is_the_body_of_the_http_answer_with_its_type() {
    let c = with_roles();
    predict(&c);
    let ingest = Arc::new(Ingest::start(c.config("np_ingest"), Box::new(JsonRecord), &c.keys()).unwrap().with_predictions(reader(&c)));
    let addr = serve("127.0.0.1:0", ingest).unwrap();
    let post = |t: &str, b: &[u8]| -> (String, Vec<u8>) {
        let mut s = TcpStream::connect(addr).unwrap();
        s.write_all(format!("POST /v1/shdr HTTP/1.1\r\nHost: x\r\nContent-Type: application/octet-stream\r\nX-NP-Device-Token: {t}\r\nContent-Length: {}\r\n\r\n", b.len()).as_bytes()).unwrap();
        s.write_all(b).unwrap();
        let mut out = vec![];
        s.read_to_end(&mut out).unwrap();
        let end = out.windows(4).position(|w| w == b"\r\n\r\n").unwrap();
        (String::from_utf8(out[..end].to_vec()).unwrap(), out[end + 4..].to_vec())
    };
    let (head, list) = post(&token(1), &body(&upload(6)));
    assert!(head.starts_with("HTTP/1.1 200") && head.contains("Content-Type: application/octet-stream") && head.contains(&format!("Content-Length: {}", list.len())), "{head}");
    assert_eq!(faults(&list).len(), 4);
    let (head, list) = post(&token(1), b"not a record");
    assert!(head.starts_with("HTTP/1.1 400") && !head.contains("Content-Type") && list.is_empty(), "{head}");
}

// ── The registry's live-token list (REQ-SHDR-16, OI-PRIV-109) ────────────────────────────────────────────────────────

const EXPORT_SEED: [u8; 32] = [0x42; 32];

fn token_bytes(n: u64) -> [u8; 32] {
    let t = token(n);
    let v: Vec<u8> = (0..64).step_by(2).map(|i| u8::from_str_radix(&t[i..i + 2], 16).unwrap()).collect();
    v.try_into().unwrap()
}

fn unix_now() -> u64 {
    std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).unwrap().as_secs()
}

/// Writes a list as the registry would, and moves the file's time forward so the gate sees a change.
fn write_list(path: &Path, seed: &[u8; 32], issued: u64, live: &[u64]) {
    let tokens: Vec<[u8; 32]> = live.iter().map(|n| token_bytes(*n)).collect();
    let previous = std::fs::metadata(path).and_then(|m| m.modified()).ok();
    std::fs::write(path, encode_live_tokens(seed, issued, &tokens)).unwrap();
    if let Some(p) = previous {
        let f = std::fs::File::options().write(true).open(path).unwrap();
        f.set_modified(p + std::time::Duration::from_secs(1)).unwrap();
    }
}

// @verifies REQ-SHDR-16#a,b,c
#[test]
fn only_a_token_on_a_current_list_is_staged_and_another_is_answered_gone() {
    let c = Cluster::start(REFERENCE_CONF);
    let list = c.dir.join("live-tokens.bin");
    let gate = LiveTokenGate::new(&list, public_key(&EXPORT_SEED));
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap().with_live_tokens(gate);
    let mut pg = c.sql();
    // No list yet: whether a token is live is unknown, so the phone is told to keep the record.
    assert_eq!(ingest.stage(&token(1), &body(&upload(1)), Some(MONTH)), 503);
    write_list(&list, &EXPORT_SEED, unix_now(), &[1, 2]);
    assert_eq!(ingest.stage(&token(1), &body(&upload(1)), Some(MONTH)), 200);
    assert_eq!(ingest.stage(&token(3), &body(&upload(1)), Some(MONTH)), 410, "a token not on the list was not answered gone");
    assert_eq!(one(&mut pg, "SELECT count(*) FROM np_stage.sealed"), "1", "a refused upload was stored");
    // Token 2's registration ends: the next list leaves it out, and its next upload is gone.
    write_list(&list, &EXPORT_SEED, unix_now() + 1, &[1]);
    assert_eq!(ingest.stage(&token(2), &body(&upload(1)), Some(MONTH)), 410);
    // An older list replayed into the file does not bring it back.
    write_list(&list, &EXPORT_SEED, unix_now() - 100, &[1, 2]);
    assert_eq!(ingest.stage(&token(2), &body(&upload(1)), Some(MONTH)), 410, "an older list replaced a newer one");
    // A list that is not the registry's is not taken: the held list stands.
    write_list(&list, &[7; 32], unix_now() + 2, &[1, 2, 3]);
    assert_eq!(ingest.stage(&token(3), &body(&upload(1)), Some(MONTH)), 410, "a list signed by another key was taken");
    assert_eq!(ingest.counters.not_live.load(std::sync::atomic::Ordering::Relaxed), 4, "every gone answer is counted");
}

// @verifies REQ-SHDR-16#c
#[test]
fn a_stale_or_unreadable_list_keeps_every_record_and_drops_none() {
    let c = Cluster::start(REFERENCE_CONF);
    let list = c.dir.join("live-tokens.bin");
    let ingest = Ingest::start(c.config("np"), Box::new(JsonRecord), &c.keys()).unwrap().with_live_tokens(LiveTokenGate::new(&list, public_key(&EXPORT_SEED)));
    write_list(&list, &EXPORT_SEED, unix_now() - MAX_AGE.as_secs() - 60, &[1]);
    assert_eq!(ingest.stage(&token(1), &body(&upload(1)), Some(MONTH)), 503, "a list past its age admitted a token");
    assert_eq!(ingest.stage(&token(2), &body(&upload(1)), Some(MONTH)), 503, "a list past its age dropped a token");
    // A file that is not a list at all, with nothing held: unknown, never gone.
    let c2 = Cluster::start(REFERENCE_CONF);
    let junk = c2.dir.join("live-tokens.bin");
    std::fs::write(&junk, b"not a list").unwrap();
    let ingest2 = Ingest::start(c2.config("np"), Box::new(JsonRecord), &c2.keys()).unwrap().with_live_tokens(LiveTokenGate::new(&junk, public_key(&EXPORT_SEED)));
    assert_eq!(ingest2.stage(&token(1), &body(&upload(1)), Some(MONTH)), 503);
}

// @verifies REQ-SHDR-16#b
#[test]
fn the_gone_answer_reaches_the_gateway_over_http() {
    let c = Cluster::start(REFERENCE_CONF);
    let list = c.dir.join("live-tokens.bin");
    write_list(&list, &EXPORT_SEED, unix_now(), &[1]);
    let ingest = Arc::new(Ingest::start(c.config("np"), Box::new(ShdrRecord), &c.keys()).unwrap().with_live_tokens(LiveTokenGate::new(&list, public_key(&EXPORT_SEED))));
    let addr = serve("127.0.0.1:0", ingest).unwrap();
    let post = |t: &str| -> String {
        let mut s = TcpStream::connect(addr).unwrap();
        let head = format!("POST /v1/shdr HTTP/1.1\r\nHost: x\r\nContent-Type: application/octet-stream\r\nX-NP-Device-Token: {t}\r\nContent-Length: 1\r\n\r\nx");
        s.write_all(head.as_bytes()).unwrap();
        let mut out = String::new();
        let _ = s.read_to_string(&mut out);
        out
    };
    assert!(post(&token(2)).starts_with("HTTP/1.1 410"), "an unlisted token over HTTP");
    // Control: a listed token reaches the parser, which refuses a body that is not a record.
    assert!(post(&token(1)).starts_with("HTTP/1.1 400"));
}

// @verifies REQ-SHDR-16#d
#[test]
fn the_service_refuses_to_start_without_the_live_token_list_configured() {
    let dir = std::env::temp_dir().join(format!("np-ingest-nolist-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let run = |envs: &[(&str, &str)]| {
        let mut c = Command::new(env!("CARGO_BIN_EXE_neurone-fleet-ingest"));
        c.env_clear().env("NP_INGEST_KEY_DIR", &dir).env("NP_PG_HOST", dir.join("no-server").to_str().unwrap());
        for (k, v) in envs {
            c.env(k, v);
        }
        c.output().unwrap()
    };
    let out = run(&[]);
    assert_eq!(out.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&out.stderr).contains("NP_LIVE_TOKENS_FILE is not set"));
    let out = run(&[("NP_LIVE_TOKENS_FILE", "/nonexistent")]);
    assert!(String::from_utf8_lossy(&out.stderr).contains("NP_LIVE_TOKENS_KEY_HEX is not set"));
    let out = run(&[("NP_LIVE_TOKENS_FILE", "/nonexistent"), ("NP_LIVE_TOKENS_KEY_HEX", "abcd")]);
    assert!(String::from_utf8_lossy(&out.stderr).contains("not 32 bytes"));
    let _ = std::fs::remove_dir_all(&dir);
}

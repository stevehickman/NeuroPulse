//! Times one month's batch at a chosen fleet size (`OI-PRIV-76` (c), `UC-244`; `NP-INFRA-001` §3.4 item 5).
//!
//! Not a test and not a gate: a measurement, run by `bench/batch_month.sh`, which starts a throwaway PostgreSQL with
//! the reference settings (`deploy/postgresql.conf`) and runs this twice:
//!
//! * `stage`: builds `--devices` × `--uploads` synthetic uploads, each a full record of a helmet with `--sockets`
//!   modules (every snapshot table in full, one session's append rows), seals each under the month's key exactly as
//!   the service does (`keys::seal`) and stores it in `np_stage.sealed`. Staging is spread over a month in service;
//!   here it is only set-up, and is not what is measured.
//! * `flush`: the service's own [`Ingest::flush`]: learn each sealed row's device, deal the devices at random into parts
//!   of about `--part-uploads` uploads (the service's `PART_UPLOADS` by default), and per part load the uploads a chunk
//!   at a time in random order and write the part, then destroy the key (`OI-FLEET-03`). It reports the wall time, the
//!   parts, the longest single statement, the time PostgreSQL spent in each of the batch's functions
//!   (`track_functions = 'pl'`), the service's peak resident memory, the peak of the batch's server process, the peak
//!   size of the batch's temporary tables, and the WAL the batch wrote.
//!
//! Environment: `NP_PG_HOST` (the server's socket directory), `NP_PG_PORT` (5432), `NP_PG_USER` (`np`), `NP_PG_DB`
//! (`shdr`), `NP_BENCH_KEY_DIR`. The user must be a superuser: the sampler reads `pg_stat_activity`, the server's data
//! directory and `pg_current_wal_lsn()`, and resets the function statistics.

use neurone_fleet_ingest::keys::{self, KeyStore};
use neurone_fleet_ingest::pg::{Pg, PgConfig};
use neurone_fleet_ingest::{Ingest, RecordParser, Refusal};
use serde_json::{json, Value};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

/// `flush` never parses: it opens records the service already parsed and checked. Staging is done here directly.
struct NoParse;
impl RecordParser for NoParse {
    fn parse(&self, _record: &[u8]) -> Result<Value, Refusal> {
        Err(Refusal::Malformed)
    }
}

fn env(name: &str, default: &str) -> String {
    std::env::var(name).unwrap_or_else(|_| default.to_string())
}

fn config() -> PgConfig {
    PgConfig {
        host: env("NP_PG_HOST", "/var/run/postgresql"),
        port: env("NP_PG_PORT", "5432").parse().expect("NP_PG_PORT"),
        user: env("NP_PG_USER", "np"),
        dbname: env("NP_PG_DB", "shdr"),
    }
}

fn arg(args: &[String], name: &str, default: &str) -> String {
    args.iter().position(|a| a == name).and_then(|i| args.get(i + 1)).cloned().unwrap_or_else(|| default.to_string())
}

/// One upload of device `d`, its `u`-th of the month: a helmet with `sockets` modules, every snapshot table in full,
/// and the append rows of the one session since its last upload (a docking per session, the most uploads a helmet
/// makes). Values are within every CHECK of schema revision G.
fn record(d: usize, u: usize, sockets: usize) -> Value {
    let t = format!("\\x{:064x}", d + 1);
    let s = 10 + u as i64;
    let uid = |k: usize| format!("\\x{:016x}", ((d + 1) << 8) + k + 1);
    let socket = |k: usize| (k + 1) as i64;
    let each = |f: &dyn Fn(usize) -> Value| -> Value { Value::Array((0..sockets).map(f).collect()) };
    json!({
        "devices": [{"warranty_token": t, "device_model": "NP-T1-HOME-STD", "hw_revision": "B",
                     "manufacture_date": "2026-01-01", "factory_id": "F1", "session_count": s,
                     "usb_c_insertion_count": s + 3, "supercap_cycle_count": 2 * s}],
        "module_life": each(&|k| json!({"warranty_token": t, "module_uid": uid(k), "module_part_type": "T1-A-PBM-BASE",
            "module_manufacture_date": "2026-01-01", "module_session_count": s, "module_mate_cycles_observed": 1,
            "distinct_socket_count": 1})),
        "module_inventory": each(&|k| json!({"warranty_token": t, "socket_number": socket(k), "module_uid": uid(k),
            "module_part_type": "T1-A-PBM-BASE", "placement_index": 1})),
        "socket_life": each(&|k| json!({"warranty_token": t, "socket_number": socket(k),
            "socket_mate_cycles_observed": 1, "distinct_module_count": 1})),
        "socket_part_type_wear": each(&|k| json!({"warranty_token": t, "socket_number": socket(k),
            "module_part_type": "T1-A-PBM-BASE", "mate_cycles": 1, "distinct_module_count": 1,
            "occupancy_session_count": s})),
        "consumable_counts": [{"warranty_token": t, "electrode_tip_sessions": s, "vns_pad_sessions": s}],
        "pbm_module_telemetry": each(&|k| json!({"warranty_token": t, "socket_number": socket(k), "module_uid": uid(k),
            "module_part_type": "T1-A-PBM-BASE", "wavelength_nm": 660, "session_index": s, "module_session_index": s,
            "placement_index": 1, "pd1_pd2_ratio_final": 1.02, "cal_source": "FACTORY", "peak_ntc_celsius": 38.5})),
        "module_thermal_telemetry": each(&|k| json!({"warranty_token": t, "socket_number": socket(k),
            "module_uid": uid(k), "session_index": s, "module_session_index": s, "placement_index": 1,
            "peak_ntc_celsius": 38.5})),
        "hub_thermal_telemetry": [{"warranty_token": t, "session_index": s, "hub_ntc_celsius": 31.5}],
        "power_telemetry": [{"warranty_token": t, "session_index": s, "pd_negotiated_watts": 65,
                             "supercap_capacitance_f": 22.0}],
        "emf_shielding_telemetry": [{"warranty_token": t, "session_index": s, "passive_attenuation_db": 38.0,
                                     "active_attenuation_db": 12.0}],
        "storage_health": [{"warranty_token": t, "pre_eol_info": 1, "wear_indicator_slc": 3,
                            "littlefs_block_utilisation": 0.2, "session_index": s}],
        "eeg_impedance_trend": (1..=8).map(|e| json!({"warranty_token": t, "electrode_id": format!("E{e}"),
            "trend_slope_ohm_per_session": 0.5, "session_index": s})).collect::<Vec<_>>(),
        "accessory_auth_log": [{"warranty_token": t, "accessory_type": "VNS_CLIP", "auth_result": "PASS",
                                "session_index": s}],
    })
}

fn rows_in(v: &Value) -> usize {
    v.as_object().map_or(0, |o| o.values().map(|l| l.as_array().map_or(0, |a| a.len())).sum())
}

fn stage(args: &[String]) {
    let devices: usize = arg(args, "--devices", "100").parse().unwrap();
    let uploads: usize = arg(args, "--uploads", "30").parse().unwrap();
    let sockets: usize = arg(args, "--sockets", "80").parse().unwrap();
    let month = arg(args, "--month", "");
    let keys = KeyStore::new(env("NP_BENCH_KEY_DIR", "")).expect("NP_BENCH_KEY_DIR");
    let key = keys.key(&month, true).unwrap();
    let mut pg = Pg::connect(&config()).expect("connect");
    let (mut batch, mut n, mut plain, mut rows) = (Vec::<String>::new(), 0usize, 0usize, 0usize);
    let started = Instant::now();
    let flush = |pg: &mut Pg, batch: &mut Vec<String>| {
        if batch.is_empty() {
            return;
        }
        let values: Vec<String> = (0..batch.len()).map(|i| format!("($1::date, ${}::bytea)", i + 2)).collect();
        let mut params: Vec<Option<&str>> = vec![Some(month.as_str())];
        params.extend(batch.iter().map(|b| Some(b.as_str())));
        pg.exec(&format!("INSERT INTO np_stage.sealed (month, sealed) VALUES {}", values.join(", ")), &params).expect("insert");
        batch.clear();
    };
    for d in 0..devices {
        for u in 0..uploads {
            let r = record(d, u, sockets);
            rows += rows_in(&r);
            let text = r.to_string();
            plain += text.len();
            batch.push(format!("\\x{}", keys::hex(&keys::seal(&key, &month, &text).unwrap())));
            n += 1;
            if batch.len() == 50 {
                flush(&mut pg, &mut batch);
            }
        }
    }
    flush(&mut pg, &mut batch);
    let size = pg.value("SELECT pg_total_relation_size('np_stage.sealed')::text", &[]).unwrap().unwrap_or_default();
    println!(
        "staged: uploads={n} rows={rows} rows_per_upload={} plaintext_bytes={plain} sealed_table_bytes={size} seconds={:.1}",
        rows / n.max(1),
        started.elapsed().as_secs_f64()
    );
}

fn status_kb(pid: &str, field: &str) -> u64 {
    std::fs::read_to_string(format!("/proc/{pid}/status"))
        .ok()
        .and_then(|s| s.lines().find(|l| l.starts_with(field)).and_then(|l| l.split_whitespace().nth(1)?.parse().ok()))
        .unwrap_or(0)
}

fn dir_bytes(dir: &std::path::Path, temp_only: bool) -> u64 {
    std::fs::read_dir(dir).map_or(0, |it| {
        it.flatten()
            .filter(|e| !temp_only || e.file_name().to_string_lossy().starts_with('t'))
            .map(|e| e.metadata().map_or(0, |m| m.len()))
            .sum()
    })
}

/// Peaks seen while the batch runs: the batch's server process memory and its temporary tables' files.
#[derive(Default)]
struct Peaks {
    backend_hwm_kb: u64,
    temp_bytes: u64,
}

fn flush(args: &[String]) {
    let month = arg(args, "--month", "");
    let mut probe = Pg::connect(&config()).expect("connect");
    probe.exec("SELECT pg_stat_reset()", &[]).unwrap();
    let data = probe.value("SHOW data_directory", &[]).unwrap().unwrap_or_default();
    let db_oid = probe.value("SELECT oid::text FROM pg_database WHERE datname = current_database()", &[]).unwrap().unwrap_or_default();
    let uploads = probe.value("SELECT count(*)::text FROM np_stage.sealed WHERE month = $1::date", &[Some(&month)]).unwrap().unwrap_or_default();
    let wal0 = probe.value("SELECT pg_current_wal_lsn()::text", &[]).unwrap().unwrap_or_default();

    let peaks = Arc::new(Mutex::new(Peaks::default()));
    let done = Arc::new(AtomicBool::new(false));
    let sampler = {
        let (peaks, done) = (peaks.clone(), done.clone());
        let base = std::path::PathBuf::from(format!("{data}/base/{db_oid}"));
        let spill = std::path::PathBuf::from(format!("{data}/base/pgsql_tmp"));
        std::thread::spawn(move || {
            let mut pg = Pg::connect(&config()).expect("connect");
            let me = pg.value("SELECT pg_backend_pid()::text", &[]).unwrap().unwrap_or_default();
            while !done.load(Ordering::Relaxed) {
                let pids = pg
                    .query("SELECT pid::text FROM pg_stat_activity WHERE backend_type = 'client backend' AND datname = current_database()", &[])
                    .unwrap_or_default();
                let hwm = pids.into_iter().filter_map(|r| r.into_iter().next().flatten()).filter(|p| *p != me).map(|p| status_kb(&p, "VmHWM:")).max().unwrap_or(0);
                let temp = dir_bytes(&base, true) + dir_bytes(&spill, false);
                let mut p = peaks.lock().unwrap();
                p.backend_hwm_kb = p.backend_hwm_kb.max(hwm);
                p.temp_bytes = p.temp_bytes.max(temp);
                drop(p);
                std::thread::sleep(Duration::from_millis(250));
            }
        })
    };

    let started = Instant::now();
    let part_uploads: usize = arg(args, "--part-uploads", &neurone_fleet_ingest::PART_UPLOADS.to_string()).parse().expect("--part-uploads");
    let ingest = Ingest::start(config(), Box::new(NoParse), &env("NP_BENCH_KEY_DIR", "")).expect("start").with_part_uploads(part_uploads);
    let written = ingest.flush().expect("flush");
    let seconds = started.elapsed().as_secs_f64();
    done.store(true, Ordering::Relaxed);
    sampler.join().unwrap();

    let wal = probe.value("SELECT pg_wal_lsn_diff(pg_current_wal_lsn(), $1::pg_lsn)::bigint::text", &[Some(&wal0)]).unwrap().unwrap_or_default();
    let mut fns = String::new();
    for r in probe
        .query("SELECT funcname, calls::text, round(total_time::numeric / 1000, 1)::text FROM pg_stat_user_functions \
                WHERE funcname IN ('np_batch_ids', 'np_batch_fetch', 'np_batch_load_many', 'np_batch_write_part', 'np_batch_finish') \
                ORDER BY funcname", &[])
        .unwrap()
    {
        let c: Vec<String> = r.into_iter().map(|x| x.unwrap_or_default()).collect();
        fns.push_str(&format!(" {}_s={} ({} calls)", c[0], c[2], c[1]));
    }
    let tables = probe
        .value("SELECT sum(pg_total_relation_size(c.oid))::bigint::text FROM pg_class c JOIN pg_namespace n ON n.oid = c.relnamespace \
                WHERE n.nspname = 'public' AND c.relkind = 'r'", &[])
        .unwrap()
        .unwrap_or_default();
    let p = peaks.lock().unwrap();
    println!(
        "flushed: months={:?} uploads={uploads} seconds={seconds:.1} parts={} longest_statement_s={:.1}{fns} service_peak_rss_kb={} backend_peak_rss_kb={} \
         temp_tables_peak_bytes={} wal_bytes={wal} shdr_tables_bytes={tables}",
        written.iter().map(|w| (&w.month, w.uploads)).collect::<Vec<_>>(),
        written.iter().map(|w| w.parts).sum::<usize>(),
        written.iter().map(|w| w.longest_statement.as_secs_f64()).fold(0.0, f64::max),
        status_kb("self", "VmHWM:"),
        p.backend_hwm_kb,
        p.temp_bytes
    );
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    match args.get(1).map(String::as_str) {
        Some("stage") => stage(&args),
        Some("flush") => flush(&args),
        _ => {
            eprintln!("usage: batch_month stage --month YYYY-MM-01 [--devices N] [--uploads U] [--sockets S] | flush --month YYYY-MM-01 [--part-uploads N]");
            std::process::exit(2)
        }
    }
}

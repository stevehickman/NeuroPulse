//! `neurone-fleet-ingest`: see the library. Configuration is the environment.
//!
//! * `NP_PG_HOST` (default `/var/run/postgresql`, the socket directory), `NP_PG_PORT` (5432), `NP_PG_USER`
//!   (`np_ingest`), `NP_PG_DB` (`shdr`). The connection is the local socket with peer authentication (`NP-INFRA-001`
//!   §3.4); the service refuses anything else.
//! * `NP_INGEST_KEY_DIR`: the month keys. Readable by this service only, excluded from every backup.
//! * `NP_INGEST_LISTEN`: default `127.0.0.1:8081`, where the gateway's `INGEST_ADDR` points.
//!
//! It checks for closed months to write when it starts and then once an hour. The hour has no privacy weight: it is
//! only how late after a month ends its batch is written, and the batch is the same whenever it runs.

use neurone_fleet_ingest::pg::PgConfig;
use neurone_fleet_ingest::{serve, Ingest, UndefinedFormat};
use std::sync::atomic::Ordering;
use std::sync::Arc;

fn die(msg: &str) -> ! {
    eprintln!("{msg}");
    std::process::exit(2)
}

fn env(name: &str, default: &str) -> String {
    std::env::var(name).unwrap_or_else(|_| default.to_string())
}

fn main() {
    let pg = PgConfig {
        host: env("NP_PG_HOST", "/var/run/postgresql"),
        port: env("NP_PG_PORT", "5432").parse().unwrap_or_else(|_| die("NP_PG_PORT is not a port")),
        user: env("NP_PG_USER", "np_ingest"),
        dbname: env("NP_PG_DB", "shdr"),
    };
    let key_dir = std::env::var("NP_INGEST_KEY_DIR").unwrap_or_else(|_| die("NP_INGEST_KEY_DIR is not set"));
    let ingest = Arc::new(Ingest::start(pg, Box::new(UndefinedFormat), &key_dir).unwrap_or_else(|e| die(&e)));
    let listen = env("NP_INGEST_LISTEN", "127.0.0.1:8081");
    let addr = serve(&listen, ingest.clone()).unwrap_or_else(|e| die(&format!("{listen}: {e}")));
    eprintln!("ingest listening on {addr}; the record format is not defined (OI-FLEET-02), so every upload is answered 503");
    loop {
        match ingest.flush() {
            Ok(written) => written.iter().for_each(|w| eprintln!("month {} written: {} uploads; its key is destroyed", w.month, w.uploads)),
            Err(e) => eprintln!("batch not written: {e}"),
        }
        let c = &ingest.counters;
        eprintln!(
            "staged={} refused={} failed={}",
            c.staged.load(Ordering::Relaxed),
            c.refused.load(Ordering::Relaxed),
            c.failed.load(Ordering::Relaxed)
        );
        std::thread::sleep(std::time::Duration::from_secs(3600));
    }
}

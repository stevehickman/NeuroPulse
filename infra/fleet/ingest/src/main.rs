//! `neurone-fleet-ingest`: see the library. Configuration is the environment.
//!
//! * `NP_PG_HOST` (default `/var/run/postgresql`, the socket directory), `NP_PG_PORT` (5432), `NP_PG_USER`
//!   (`np_ingest`), `NP_PG_DB` (`shdr`). The connection is the local socket with peer authentication (`NP-INFRA-001`
//!   §3.4); the service refuses anything else.
//! * `NP_PG_PREDICTIONS_USER` (`np_prediction_return`): the role the answer's predicted faults are read under, on a
//!   connection of its own to the same server (`REQ-SHDR-27`, `NP-INFRA-001` §3.3g). It reads that one table.
//! * `NP_INGEST_KEY_DIR`: the month keys. Readable by this service only, excluded from every backup.
//! * `NP_LIVE_TOKENS_FILE` and `NP_LIVE_TOKENS_KEY_HEX`: where the warranty registry's live-token list arrives and the
//!   registry export key's public half (`NP-INFRA-001` §3.3e (2), `REQ-SHDR-16`). Both are required: without them an
//!   ended registration's helmet would go on reporting from every install but its owner's.
//! * `NP_INGEST_LISTEN`: default `127.0.0.1:8081`, where the gateway's `INGEST_ADDR` points.
//!
//! It checks for closed months to write when it starts and then once an hour. The hour has no privacy weight: it is
//! only how late after a month ends its batch is written, and the batch is the same whenever it runs.

use neurone_fleet_ingest::pg::PgConfig;
use neurone_fleet_ingest::live_tokens::LiveTokenGate;
use neurone_fleet_ingest::predictions::PredictionReader;
use neurone_fleet_ingest::record::{self, ShdrRecord};
use neurone_fleet_ingest::{serve, Ingest};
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
    let list = std::env::var("NP_LIVE_TOKENS_FILE").unwrap_or_else(|_| die("NP_LIVE_TOKENS_FILE is not set"));
    let key_hex = std::env::var("NP_LIVE_TOKENS_KEY_HEX").unwrap_or_else(|_| die("NP_LIVE_TOKENS_KEY_HEX is not set"));
    let key: [u8; 32] = neurone_fleet_ingest::keys::unhex(&key_hex)
        .and_then(|k| k.try_into().ok())
        .unwrap_or_else(|| die("NP_LIVE_TOKENS_KEY_HEX is not 32 bytes of hex"));
    let returned = PgConfig { user: env("NP_PG_PREDICTIONS_USER", "np_prediction_return"), ..pg.clone() };
    let predictions = PredictionReader::start(returned, &pg.user).unwrap_or_else(|e| die(&e));
    let ingest = Ingest::start(pg, Box::new(ShdrRecord), &key_dir).unwrap_or_else(|e| die(&e));
    let ingest = Arc::new(ingest.with_live_tokens(LiveTokenGate::new(list, key)).with_predictions(predictions));
    let listen = env("NP_INGEST_LISTEN", "127.0.0.1:8081");
    let addr = serve(&listen, ingest.clone()).unwrap_or_else(|e| die(&format!("{listen}: {e}")));
    eprintln!(
        "ingest listening on {addr}; it reads SHDR records of format {}, schema revision {} (NP-FW-HUB-001 §6.12), and answers any other 503",
        record::FORMAT, record::SCHEMA as char
    );
    loop {
        match ingest.flush() {
            Ok(written) => written.iter().for_each(|w| eprintln!("month {} written: {} uploads in {} parts, longest statement {:.1} s; its key is destroyed", w.month, w.uploads, w.parts, w.longest_statement.as_secs_f64())),
            Err(e) => eprintln!("batch not written: {e}"),
        }
        let c = &ingest.counters;
        eprintln!(
            "staged={} not_live={} refused={} failed={} no_list={}",
            c.staged.load(Ordering::Relaxed),
            c.not_live.load(Ordering::Relaxed),
            c.refused.load(Ordering::Relaxed),
            c.failed.load(Ordering::Relaxed),
            c.no_list.load(Ordering::Relaxed)
        );
        std::thread::sleep(std::time::Duration::from_secs(3600));
    }
}

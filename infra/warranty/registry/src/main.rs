//! `neurone-warranty-registry`: see the library. Configuration is the environment.
//!
//! * `NP_PG_HOST` (default `/var/run/postgresql`, the socket directory), `NP_PG_PORT` (5432), `NP_PG_USER`
//!   (`np_warranty_registry`), `NP_PG_DB` (`warranty`). The local socket with peer authentication; nothing else.
//! * `NP_REGISTRY_LISTEN`: default `127.0.0.1:8090`, where the edge's `REGISTRY_UPSTREAM` points.
//!
//! No sale record is designed and no mail sender is built, so until each exists this service answers every
//! registration `503`, before anything is written, and email recovery `503` too. Once a sale record exists, no warranty
//! term is set for any configuration (`OI-PRIV-110`), so every registration is then refused `no_warranty_term`; and no
//! transfer-secret construction is reviewed (`OI-EMMC2-02`), so a registration that presents a previous secret is
//! answered `503`.
//!
//! The service wrote the fleet ingest's live-token list until 2026-12-25 (`NP_EXPORT_KEY_FILE`, `NP_LIVE_TOKENS_OUT`,
//! `--generate-export-key`). The registry holds no token since `OI-PRIV-118`, so it writes no list (`REQ-WARR-16`,
//! withdrawn; a blind-signed credential replaces it, `OI-PRIV-122`).

use neurone_infra_pg::PgConfig;
use neurone_warranty_registry::{serve, Registry, UndefinedTerms, UnreviewedTransferSecrets};
use std::sync::atomic::Ordering;
use std::sync::Arc;
use std::time::Duration;

/// How often the counters are written to the log.
const REPORT_INTERVAL: Duration = Duration::from_secs(3600);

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
        user: env("NP_PG_USER", "np_warranty_registry"),
        dbname: env("NP_PG_DB", "warranty"),
    };
    let registry = Arc::new(
        Registry::start(pg, Box::new(UndefinedTerms), None, None, Box::new(UnreviewedTransferSecrets)).unwrap_or_else(|e| die(&e)),
    );
    let listen = env("NP_REGISTRY_LISTEN", "127.0.0.1:8090");
    let addr = serve(&listen, registry.clone()).unwrap_or_else(|e| die(&format!("{listen}: {e}")));
    eprintln!("registry listening on {addr}; no warranty term is set (OI-PRIV-110) and no mail sender is built");
    loop {
        let c = &registry.counters;
        eprintln!(
            "registered={} ended={} refused={} links_sent={} silent={} failed={}",
            c.registered.load(Ordering::Relaxed),
            c.ended.load(Ordering::Relaxed),
            c.refused.load(Ordering::Relaxed),
            c.links_sent.load(Ordering::Relaxed),
            c.silent.load(Ordering::Relaxed),
            c.failed.load(Ordering::Relaxed),
        );
        std::thread::sleep(REPORT_INTERVAL);
    }
}

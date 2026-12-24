//! `neurone-warranty-registry`: see the library. Configuration is the environment.
//!
//! * `NP_PG_HOST` (default `/var/run/postgresql`, the socket directory), `NP_PG_PORT` (5432), `NP_PG_USER`
//!   (`np_warranty_registry`), `NP_PG_DB` (`warranty`). The local socket with peer authentication; nothing else.
//! * `NP_REGISTRY_LISTEN`: default `127.0.0.1:8090`, where the edge's `REGISTRY_UPSTREAM` points.
//! * `NP_EXPORT_KEY_FILE`: the export key's 32-byte seed, readable by this service only and never in the repository.
//!   `NP_LIVE_TOKENS_OUT`: where the signed live-token list is written for the deployment to carry, one way, to the
//!   fleet ingest (`NP-INFRA-001` §3.3e (2)). Both are required: without the list, an end would stop no install's
//!   reports but the owner's.
//!
//! `neurone-warranty-registry --generate-export-key <file>` writes a new seed (owner-only) and prints its public half,
//! which is the ingest's `NP_LIVE_TOKENS_KEY_HEX`.
//!
//! No sale record is designed and no mail sender is built, so until each exists this service answers every
//! registration `503`, before anything is written, and email recovery `503` too. Once a sale record exists, no warranty
//! term is set for any configuration (`OI-PRIV-110`), so every registration is then refused `no_warranty_term`.
//!
//! It writes the list again every `EXPORT_INTERVAL`, so the ingest's copy never ages past its limit while nothing
//! changes (UC-274).

use neurone_infra_pg::PgConfig;
use neurone_npps_core::warranty_registry::public_key;
use neurone_warranty_registry::{random, serve, Exporter, Registry, UndefinedTerms};
use std::io::Write;
use std::sync::atomic::Ordering;
use std::sync::Arc;
use std::time::Duration;

/// How often the list is written when nothing has changed (UC-274): well inside the ingest's 24-hour limit.
const EXPORT_INTERVAL: Duration = Duration::from_secs(3600);

fn die(msg: &str) -> ! {
    eprintln!("{msg}");
    std::process::exit(2)
}

fn env(name: &str, default: &str) -> String {
    std::env::var(name).unwrap_or_else(|_| default.to_string())
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn generate(path: &str) -> ! {
    use std::os::unix::fs::OpenOptionsExt;
    let seed: [u8; 32] = random(32).try_into().unwrap();
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(path).unwrap_or_else(|e| die(&format!("{path}: {e}")));
    f.write_all(&seed).unwrap_or_else(|e| die(&format!("{path}: {e}")));
    println!("{}", hex(&public_key(&seed)));
    std::process::exit(0)
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.len() == 3 && args[1] == "--generate-export-key" {
        generate(&args[2]);
    }
    let pg = PgConfig {
        host: env("NP_PG_HOST", "/var/run/postgresql"),
        port: env("NP_PG_PORT", "5432").parse().unwrap_or_else(|_| die("NP_PG_PORT is not a port")),
        user: env("NP_PG_USER", "np_warranty_registry"),
        dbname: env("NP_PG_DB", "warranty"),
    };
    let key_file = std::env::var("NP_EXPORT_KEY_FILE").unwrap_or_else(|_| die("NP_EXPORT_KEY_FILE is not set"));
    let out = std::env::var("NP_LIVE_TOKENS_OUT").unwrap_or_else(|_| die("NP_LIVE_TOKENS_OUT is not set"));
    let seed: [u8; 32] = std::fs::read(&key_file)
        .unwrap_or_else(|e| die(&format!("{key_file}: {e}")))
        .try_into()
        .unwrap_or_else(|_| die(&format!("{key_file}: an export key is 32 bytes")));
    let exporter = Exporter { path: out.into(), seed };
    let registry = Arc::new(Registry::start(pg, Box::new(UndefinedTerms), None, None, Some(exporter)).unwrap_or_else(|e| die(&e)));
    let listen = env("NP_REGISTRY_LISTEN", "127.0.0.1:8090");
    let addr = serve(&listen, registry.clone()).unwrap_or_else(|e| die(&format!("{listen}: {e}")));
    eprintln!("registry listening on {addr}; no warranty term is set (OI-PRIV-110) and no mail sender is built");
    loop {
        if let Err(e) = registry.export() {
            eprintln!("live-token list not written: {e}");
        }
        let c = &registry.counters;
        eprintln!(
            "registered={} ended={} refused={} links_sent={} silent={} failed={} exported={} export_failed={}",
            c.registered.load(Ordering::Relaxed),
            c.ended.load(Ordering::Relaxed),
            c.refused.load(Ordering::Relaxed),
            c.links_sent.load(Ordering::Relaxed),
            c.silent.load(Ordering::Relaxed),
            c.failed.load(Ordering::Relaxed),
            c.exported.load(Ordering::Relaxed),
            c.export_failed.load(Ordering::Relaxed),
        );
        std::thread::sleep(EXPORT_INTERVAL);
    }
}

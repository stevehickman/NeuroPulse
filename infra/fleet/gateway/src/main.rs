//! `neurone-fleet-gateway`: see the library. Configuration is the environment, and the key is read from a file so it can be a secret.
//!
//! * `GATEWAY_KEY_FILE`: one or more keys, two lines each, the key configuration (hex) then the private key (hex), newest first
//!   (blank lines are ignored). `--generate <file> [--key-id N]` writes one key (key id 1 unless given). To rotate
//!   (`NP-INFRA-001` §3.3c): generate a key with a new id, put its two lines first, restart, publish a signed list naming it
//!   first, and remove the old key's lines only after the wait §3.3c gives.
//! * `GATEWAY_KEY_LIST_FILE` (optional): the signed key list `neurone-fleet-keylist` made, served at `GET /keys` and read at
//!   each request, so a list signed again needs no restart. Unset, `GET /keys` answers 404 and the phones use their baked key.
//! * `GATEWAY_LISTEN`: default `0.0.0.0:8080`. `INGEST_ADDR`: `host:port` of the ingest service.
//! * The hop to the ingest is mutual TLS (`REQ-SHDR-07` (j), `NP-INFRA-001` §3.3b), and all four are required; there is no plain
//!   mode. `INGEST_TLS_CA_FILE`: PEM, the CA that issued the ingest's certificate (the only root trusted).
//!   `INGEST_TLS_CERT_FILE` and `INGEST_TLS_KEY_FILE`: PEM, the gateway's client certificate chain and its private key (a
//!   secret, like the key file). `INGEST_TLS_NAME`: the name the ingest's certificate carries, also sent as `Host`.

use neurone_fleet_gateway::{serve, Config, GatewayKey, IngestTls};
use std::io::Read;

fn die(msg: &str) -> ! {
    eprintln!("{msg}");
    std::process::exit(2)
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.get(1).map(String::as_str) == Some("--generate") {
        let path = args.get(2).unwrap_or_else(|| die("--generate needs a file name"));
        // A new key for a rotation needs an id the gateway's other keys do not have (RFC 9458 §4.3).
        let key_id: u8 = match (args.get(3).map(String::as_str), args.get(4)) {
            (None, _) => 1,
            (Some("--key-id"), Some(n)) => n.parse().unwrap_or_else(|_| die("--key-id is 0 to 255")),
            _ => die("usage: --generate <file> [--key-id N]"),
        };
        let mut seed = [0u8; 32];
        std::fs::File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut seed)).unwrap_or_else(|_| die("no random source"));
        // The seed goes to the core as bytes and the private key comes back as bytes, never as text (`SWR-MG-32`); only the
        // file, which is the configuration, holds it as hex.
        let (v, beside) = neurone_fleet_gateway::ask_with_secrets(serde_json::json!({ "op": "ohttpGenerateKey", "seed": { "$secret": 0 }, "keyId": key_id }), &[&seed])
            .unwrap_or_else(|e| die(&e));
        seed.fill(0);
        let private_key: String = beside.first().unwrap_or_else(|| die("the core gave no private key")).iter().map(|b| format!("{b:02x}")).collect();
        use std::os::unix::fs::OpenOptionsExt;
        let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(path).unwrap_or_else(|e| die(&format!("{path}: {e}")));
        use std::io::Write;
        writeln!(f, "{}\n{}", v["keyConfig"].as_str().unwrap(), private_key).unwrap();
        println!("key configuration (publish this, and set it in the apps): {}", v["keyConfig"].as_str().unwrap());
        return;
    }
    let key_file = std::env::var("GATEWAY_KEY_FILE").unwrap_or_else(|_| die("GATEWAY_KEY_FILE is not set"));
    let text = std::fs::read_to_string(&key_file).unwrap_or_else(|e| die(&format!("{key_file}: {e}")));
    let lines: Vec<&str> = text.lines().map(str::trim).filter(|l| !l.is_empty()).collect();
    if lines.is_empty() || lines.len() % 2 != 0 {
        die("the key file needs two lines per key: the key configuration, then the private key");
    }
    let keys: Vec<GatewayKey> =
        lines.chunks(2).map(|pair| GatewayKey { key_config_hex: pair[0].into(), private_key_hex: pair[1].into() }).collect();
    let key_list_file = std::env::var_os("GATEWAY_KEY_LIST_FILE").map(std::path::PathBuf::from);
    let ingest = std::env::var("INGEST_ADDR").unwrap_or_else(|_| die("INGEST_ADDR is not set"));
    let file = |var: &str| -> Vec<u8> {
        let path = std::env::var(var).unwrap_or_else(|_| die(&format!("{var} is not set (the hop to the ingest is mutual TLS)")));
        std::fs::read(&path).unwrap_or_else(|e| die(&format!("{path}: {e}")))
    };
    let name = std::env::var("INGEST_TLS_NAME").unwrap_or_else(|_| die("INGEST_TLS_NAME is not set (the hop to the ingest is mutual TLS)"));
    let ingest_tls = IngestTls::from_pem(&file("INGEST_TLS_CA_FILE"), &file("INGEST_TLS_CERT_FILE"), &file("INGEST_TLS_KEY_FILE"), &name)
        .unwrap_or_else(|e| die(&e));
    let listen = std::env::var("GATEWAY_LISTEN").unwrap_or_else(|_| "0.0.0.0:8080".into());
    let cfg = Config { keys, key_list_file, ingest, ingest_tls };
    let (addr, counters) = serve(&listen, cfg).unwrap_or_else(|e| die(&format!("{listen}: {e}")));
    eprintln!("gateway listening on {addr}");
    loop {
        std::thread::sleep(std::time::Duration::from_secs(3600));
        let c = &counters;
        eprintln!(
            "forwarded={} refused={} ingest_failed={}",
            c.forwarded.load(std::sync::atomic::Ordering::Relaxed),
            c.refused.load(std::sync::atomic::Ordering::Relaxed),
            c.ingest_failed.load(std::sync::atomic::Ordering::Relaxed)
        );
    }
}

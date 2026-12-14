//! `neurone-portal-delivery`: see the library. Configuration is the environment, and the key is read from a file so it can
//! be a secret. Every setting is required unless a default is named.
//!
//! * `PORTAL_KEY_FILE`: two lines, the gateway's key configuration (hex) then its private key (hex); `--generate <file>`
//!   writes one (readable by its owner only; keep it as a secret, never in the repository). The configuration is what the
//!   apps carry as `PortalConfig.GATEWAY_KEY_CONFIG_HEX`.
//! * `PORTAL_STORE_DIR`: the store's directory, this service's alone (`store`).
//! * `PORTAL_LISTEN`: the public listener the relay posts to; default `0.0.0.0:8080`.
//! * `PORTAL_PUBLISH_LISTEN`: the publish listener, reachable from NeurOne's study-review side only. No default, so it is
//!   never opened on an address nobody chose.
//! * `PORTAL_MAX_NOTICES` and `PORTAL_PAGE_SIZE`: the store's total and the page size. The principal left both to whoever
//!   runs the service (ruled 2026-11-21, `OI-PRIV-68`), so neither has a default; each figure, once chosen, is a row in
//!   `docs/status/unjustified-choices.md` (`CLAUDE.md` §19).
//!
//! No push sender is built (the platforms' credentials are a deployment's), so this binary runs with none: devices may
//! subscribe, choose where they start, fetch and supersede, and a request to publish is refused `503 no_push` until a
//! sender exists. Days are the system clock's UTC days.

use neurone_portal_delivery::{ask_with_secrets, random, serve, GatewayKey, Portal, Settings};
use neurone_portal_delivery::store::Store;
use std::sync::atomic::Ordering;
use std::sync::Arc;

fn die(msg: &str) -> ! {
    eprintln!("{msg}");
    std::process::exit(2)
}

fn var(name: &str) -> String {
    std::env::var(name).unwrap_or_else(|_| die(&format!("{name} is not set")))
}

fn count(name: &str) -> usize {
    var(name).trim().parse::<usize>().ok().filter(|n| *n > 0).unwrap_or_else(|| die(&format!("{name} must be a whole number above zero")))
}

fn unhex(text: &str) -> Vec<u8> {
    let t = text.trim();
    if t.len() % 2 != 0 || !t.bytes().all(|b| b.is_ascii_hexdigit()) {
        die("the key file holds something that is not hex");
    }
    (0..t.len()).step_by(2).map(|i| u8::from_str_radix(&t[i..i + 2], 16).unwrap_or(0)).collect()
}

fn generate(path: &str) {
    let mut seed = random(32);
    // The seed goes to the core as bytes and the private key comes back as bytes, never as text (`SWR-MG-32`); only the
    // file, which is the configuration, holds it as hex.
    let (v, beside) = ask_with_secrets(serde_json::json!({ "op": "ohttpGenerateKey", "seed": { "$secret": 0 }, "keyId": 1 }), &[&seed])
        .unwrap_or_else(|e| die(&e));
    seed.fill(0);
    let private_key: String = beside.first().unwrap_or_else(|| die("the core gave no private key")).iter().map(|b| format!("{b:02x}")).collect();
    use std::io::Write;
    use std::os::unix::fs::OpenOptionsExt;
    let mut f = std::fs::OpenOptions::new().write(true).create_new(true).mode(0o600).open(path).unwrap_or_else(|e| die(&format!("{path}: {e}")));
    let config = v["keyConfig"].as_str().unwrap_or_else(|| die("the core gave no key configuration"));
    writeln!(f, "{config}\n{private_key}").unwrap_or_else(|e| die(&format!("{path}: {e}")));
    println!("key configuration (publish this, and set it in the apps as PortalConfig.GATEWAY_KEY_CONFIG_HEX): {config}");
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.get(1).map(String::as_str) == Some("--generate") {
        return generate(args.get(2).unwrap_or_else(|| die("--generate needs a file name")));
    }
    let key_file = var("PORTAL_KEY_FILE");
    let text = std::fs::read_to_string(&key_file).unwrap_or_else(|e| die(&format!("{key_file}: {e}")));
    let mut lines = text.lines();
    let (Some(config), Some(private)) = (lines.next(), lines.next()) else { die("the key file needs two lines") };
    let key = GatewayKey { key_config_hex: config.trim().to_ascii_lowercase(), private_key: unhex(private) };
    let dir = var("PORTAL_STORE_DIR");
    let store = Store::open(std::path::Path::new(&dir)).unwrap_or_else(|e| die(&format!("the store in {dir} was not opened: {e}")));
    let settings = Settings { max_notices: count("PORTAL_MAX_NOTICES"), page_size: count("PORTAL_PAGE_SIZE") };
    let portal = Arc::new(Portal::new(store, None, settings).unwrap_or_else(|e| die(&e)));
    let public = std::env::var("PORTAL_LISTEN").unwrap_or_else(|_| "0.0.0.0:8080".into());
    let publish = var("PORTAL_PUBLISH_LISTEN");
    let (a, b) = serve(&public, &publish, portal.clone(), key).unwrap_or_else(|e| die(&format!("{public} / {publish}: {e}")));
    eprintln!("delivery listening on {a} (relay) and {b} (publish); no push sender: a publish is refused until one exists");
    loop {
        std::thread::sleep(std::time::Duration::from_secs(3600));
        let c = &portal.counters;
        let n = |x: &std::sync::atomic::AtomicU64| x.load(Ordering::Relaxed);
        eprintln!(
            "subscribed={} unsubscribed={} published={} expired={} fetched={} stored={} refused={} unopened={} woken={} dropped={} push_failed={} failed={}",
            n(&c.subscribed), n(&c.unsubscribed), n(&c.published), n(&c.expired), n(&c.fetched), n(&c.stored), n(&c.refused),
            n(&c.unopened), n(&c.woken), n(&c.dropped), n(&c.push_failed), n(&c.failed)
        );
    }
}

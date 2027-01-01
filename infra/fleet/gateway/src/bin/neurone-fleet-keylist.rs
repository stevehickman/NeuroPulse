//! `neurone-fleet-keylist`: signs the gateway's key list (`NP-INFRA-001` §3.3c; `REQ-SHDR-20` (f); `OI-FLEET-01` (d)).
//!
//! The phone takes a gateway key from a list only if it verifies under the key-list public key the app was built with, so
//! this tool, and whoever holds the signing key, decides which gateway keys every phone uses. The signing key belongs offline,
//! held in hardware. Two ways to sign:
//!
//! * with a seed file, for a test or staging deployment, or a signer that keeps the seed offline: `sign`;
//! * with a key that never leaves its hardware: `body` writes the bytes to sign, the hardware signs them (Ed25519, the raw
//!   64-byte signature), and `assemble` joins the two, refusing to write a list that does not verify.
//!
//! The bytes and the checks are the shared core's (`neurone_npps_core::ohttp_key_list`, `CLAUDE.md` §22); this is file
//! handling around them. Every list it writes verifies under the public key it is told is the apps'.
//!
//! ```text
//! neurone-fleet-keylist generate <seed-file>                     a new signing key (32 bytes, hex, readable by its owner only)
//! neurone-fleet-keylist public <seed-file>                       its public half: the apps' KEY_LIST_PUBLIC_KEY_HEX
//! neurone-fleet-keylist sign <seed-file> <list-file> --config <hex> [--config <hex> ...] [--issued <unix>] [--valid-for <seconds>]
//! neurone-fleet-keylist body <body-file> --config <hex> [...] [--issued <unix>] [--valid-for <seconds>]
//! neurone-fleet-keylist assemble <body-file> <signature-file> <public-key-hex> <list-file>
//! neurone-fleet-keylist verify <list-file> <public-key-hex>
//! ```
//!
//! `--config` takes a key configuration as the gateway prints it, newest first: the phone seals to the first it can use.
//! `--issued` defaults to now, and `--valid-for` to [`DEFAULT_VALID_FOR`]. Sign a new list before the old one's `notAfter`, or
//! phones that cannot fetch a newer one go back to the key they were built with.

use neurone_npps_core::ohttp_key_list::{assemble_key_list, decode_key_list, encode_key_list, key_list_body, key_list_public_key};
use std::io::{Read, Write};
use std::os::unix::fs::OpenOptionsExt;

/// How long a list is good for unless `--valid-for` says otherwise: seven days. No derivation (`UC-337`): it bounds how long
/// a phone that cannot fetch a newer list keeps using a key the list has dropped, which after a gateway key's compromise is
/// the exposure (`NP-INFRA-001` §3.3c), and it is how often the list must be signed again.
const DEFAULT_VALID_FOR: u64 = 7 * 24 * 3600;

fn die(msg: &str) -> ! {
    eprintln!("{msg}");
    std::process::exit(2)
}

fn unhex(text: &str, what: &str) -> Vec<u8> {
    let t = text.trim();
    if t.is_empty() || t.len() % 2 != 0 || !t.bytes().all(|b| b.is_ascii_hexdigit()) {
        die(&format!("{what} is not hex"));
    }
    (0..t.len() / 2).map(|i| u8::from_str_radix(&t[2 * i..2 * i + 2], 16).unwrap()).collect()
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn read(path: &str) -> Vec<u8> {
    std::fs::read(path).unwrap_or_else(|e| die(&format!("{path}: {e}")))
}

fn seed_from(path: &str) -> [u8; 32] {
    let text = String::from_utf8(read(path)).unwrap_or_else(|_| die(&format!("{path}: not text")));
    let mut bytes = unhex(&text, "the seed");
    let seed: [u8; 32] = bytes.as_slice().try_into().unwrap_or_else(|_| die("a signing key seed is 32 bytes"));
    bytes.fill(0);
    seed
}

/// Write a new file, never over an existing one, readable by its owner only when it is a secret.
fn write_new(path: &str, bytes: &[u8], secret: bool) {
    let mut f = std::fs::OpenOptions::new()
        .write(true)
        .create_new(true)
        .mode(if secret { 0o600 } else { 0o644 })
        .open(path)
        .unwrap_or_else(|e| die(&format!("{path}: {e}")));
    f.write_all(bytes).unwrap_or_else(|e| die(&format!("{path}: {e}")));
}

/// The `--config`, `--issued` and `--valid-for` options after the positional arguments.
fn list_options(rest: &[String]) -> (Vec<Vec<u8>>, u64, u64) {
    let now = std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).unwrap_or_else(|_| die("the clock is before 1970")).as_secs();
    let (mut configs, mut issued, mut valid_for) = (Vec::new(), now, DEFAULT_VALID_FOR);
    let mut i = 0;
    while i < rest.len() {
        let value = rest.get(i + 1).unwrap_or_else(|| die(&format!("{} needs a value", rest[i])));
        match rest[i].as_str() {
            "--config" => configs.push(unhex(value, "a key configuration")),
            "--issued" => issued = value.parse().unwrap_or_else(|_| die("--issued is Unix seconds")),
            "--valid-for" => valid_for = value.parse().unwrap_or_else(|_| die("--valid-for is seconds")),
            other => die(&format!("unknown option {other}")),
        }
        i += 2;
    }
    if configs.is_empty() {
        die("name at least one --config, newest first");
    }
    let not_after = issued.checked_add(valid_for).unwrap_or_else(|| die("--issued plus --valid-for overflows"));
    (configs, issued, not_after)
}

fn print_list(list: &[u8], public_key: &[u8]) {
    let l = decode_key_list(public_key, list).unwrap_or_else(|e| die(&format!("the list does not verify: {e}")));
    let ids: Vec<String> = l.configs.iter().map(|c| c[0].to_string()).collect();
    println!("issued={} notAfter={} keyIds={} (newest first)", l.issued, l.not_after, ids.join(","));
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let arg = |i: usize, what: &str| -> String { args.get(i).cloned().unwrap_or_else(|| die(&format!("missing {what}"))) };
    match args.get(1).map(String::as_str) {
        Some("generate") => {
            let path = arg(2, "the seed file");
            let mut seed = [0u8; 32];
            std::fs::File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut seed)).unwrap_or_else(|_| die("no random source"));
            let mut text = hex(&seed).into_bytes();
            text.push(b'\n');
            write_new(&path, &text, true);
            text.fill(0);
            println!("key-list public key (the apps' KEY_LIST_PUBLIC_KEY_HEX): {}", hex(&key_list_public_key(&seed)));
            seed.fill(0);
        }
        Some("public") => {
            let mut seed = seed_from(&arg(2, "the seed file"));
            println!("{}", hex(&key_list_public_key(&seed)));
            seed.fill(0);
        }
        Some("sign") => {
            let (seed_path, out) = (arg(2, "the seed file"), arg(3, "the list file"));
            let (configs, issued, not_after) = list_options(&args[4.min(args.len())..]);
            let mut seed = seed_from(&seed_path);
            let list = encode_key_list(&seed, issued, not_after, &configs).unwrap_or_else(|e| die(&e));
            let public_key = key_list_public_key(&seed);
            seed.fill(0);
            // What the phones will refuse is never written.
            decode_key_list(&public_key, &list).unwrap_or_else(|e| die(&format!("the signed list does not verify: {e}")));
            write_new(&out, &list, false);
            print_list(&list, &public_key);
        }
        Some("body") => {
            let out = arg(2, "the body file");
            let (configs, issued, not_after) = list_options(&args[3.min(args.len())..]);
            let body = key_list_body(issued, not_after, &configs).unwrap_or_else(|e| die(&e));
            write_new(&out, &body, false);
            println!("sign these {} bytes with the key-list signing key (Ed25519, a raw 64-byte signature), then `assemble`", body.len());
        }
        Some("assemble") => {
            let (body, signature) = (read(&arg(2, "the body file")), read(&arg(3, "the signature file")));
            let public_key = unhex(&arg(4, "the public key"), "the public key");
            let out = arg(5, "the list file");
            let list = assemble_key_list(&body, &signature).unwrap_or_else(|e| die(&e));
            decode_key_list(&public_key, &list).unwrap_or_else(|e| die(&format!("the list does not verify under that public key: {e}")));
            write_new(&out, &list, false);
            print_list(&list, &public_key);
        }
        Some("verify") => {
            let list = read(&arg(2, "the list file"));
            print_list(&list, &unhex(&arg(3, "the public key"), "the public key"));
        }
        _ => die("usage: neurone-fleet-keylist generate|public|sign|body|assemble|verify (see the source's header)"),
    }
}

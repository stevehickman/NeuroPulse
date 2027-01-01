//! The month keys, and sealing a staged upload under them (`NP-INFRA-001` §3.4, `REQ-SHDR-14` (e)).
//!
//! **What a key does.** Every upload staged in a month is sealed under that month's key before it reaches the
//! database, so the database, its WAL, its replicas and its backups hold ciphertext. When the month's batch is written
//! the key is destroyed, and every copy of the staged records becomes unreadable at once, including copies no `DELETE`
//! can reach. The key never enters the database: it is a 32-byte file in a directory only the ingest can read.
//!
//! **Crash safety.** A key is written with `create_new`, synced, and its directory synced, before the first upload of
//! the month is sealed under it, so a key that sealed a committed row survives a crash of the host. It is destroyed
//! only after the database has recorded the month's batch as written (`np_stage.batches`); a crash between the two
//! leaves a key with nothing to open, which [`KeyStore::sweep`] removes at the next start.
//!
//! **What destroying cannot promise.** The file is overwritten with zeros, synced and unlinked, but a copy-on-write or
//! wear-levelled disk may keep the old blocks, and a backup that included the directory keeps the key. The directory
//! must be excluded from every backup, and should be on encrypted storage (`NP-INFRA-001` §3.4).
//!
//! **The cryptography is the shared core's** (`sealValue`/`openValue`: AES-256-GCM, a random 12-byte nonce, and the
//! value's name as associated data; `CLAUDE.md` §22). The name is `np.shdr-stage:<month>`, so a sealed row moved to
//! another month does not open. This file supplies only entropy (`/dev/urandom`, the platform's part) and files.

use neurone_npps_core::api::migration_secret_json;
use serde_json::{json, Value};
use std::fs::{self, File, OpenOptions};
use std::io::{Read, Write};
use std::os::unix::fs::OpenOptionsExt;
use std::path::{Path, PathBuf};

pub const KEY_LEN: usize = 32;
/// The plaintext of a staged upload is padded to a multiple of this many bytes, the figure the core pads every Oblivious
/// HTTP request to (`NP-INFRA-001` §3.3b, `UC-097`), not a new choice, and it moves with it. Every record the hub writes
/// today is one bucket both there and here (`record::tests`), so a staged row's length says nothing the relay does not
/// see. The staged text is JSON, longer than the record, so a record near a bucket's edge could stage to more buckets
/// than it seals to.
pub const PAD_TO: usize = 1024;

/// As the gateway's `ask_with_secrets` (`infra/fleet/gateway/src/lib.rs`): the key goes to the core as bytes beside the
/// request and never as text (`SWR-MG-32`), in a buffer this overwrites.
fn ask(request: Value, secret: &[u8]) -> Result<Value, String> {
    let mut framed = (secret.len() as u32).to_be_bytes().to_vec();
    framed.extend_from_slice(secret);
    let result = migration_secret_json(&request.to_string(), &framed);
    framed.fill(0);
    let (text, _) = result?;
    serde_json::from_str(&text).map_err(|e| e.to_string())
}

pub fn random(count: usize) -> Vec<u8> {
    let mut b = vec![0u8; count];
    File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut b)).expect("the system random source is unreadable");
    b
}

pub fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

pub fn unhex(t: &str) -> Option<Vec<u8>> {
    if t.len() % 2 != 0 {
        return None;
    }
    (0..t.len() / 2).map(|i| u8::from_str_radix(t.get(2 * i..2 * i + 2)?, 16).ok()).collect()
}

fn name(month: &str) -> String {
    format!("np.shdr-stage:{month}")
}

/// Seals one upload's record (JSON text) under the month's key, padded to [`PAD_TO`]. Returns nonce + ciphertext.
pub fn seal(key: &[u8], month: &str, record: &str) -> Result<Vec<u8>, String> {
    let mut text = record.to_string();
    let target = text.len().div_ceil(PAD_TO).max(1) * PAD_TO;
    text.extend(std::iter::repeat(' ').take(target - text.len())); // JSON ignores trailing whitespace
    let v = ask(json!({ "op": "sealValue", "key": { "$secret": 0 }, "nonce": hex(&random(12)), "name": name(month), "value": text }), key)?;
    unhex(v["sealed"].as_str().ok_or("the core returned no sealed value")?).ok_or_else(|| "the core returned bad hex".into())
}

/// Opens a sealed upload. Fails on a wrong key, another month's row, or an edited one.
pub fn open(key: &[u8], month: &str, sealed: &[u8]) -> Result<String, String> {
    let v = ask(json!({ "op": "openValue", "key": { "$secret": 0 }, "name": name(month), "sealed": hex(sealed) }), key)?;
    if v["ok"] != true {
        return Err(format!("a staged upload did not open: {}", v["reason"].as_str().unwrap_or("unknown")));
    }
    Ok(v["value"].as_str().ok_or("the core returned no value")?.trim_end().to_string())
}

/// The directory of month keys, one file `<YYYY-MM>.key` each.
pub struct KeyStore {
    dir: PathBuf,
}

fn sync_dir(dir: &Path) -> std::io::Result<()> {
    File::open(dir)?.sync_all()
}

impl KeyStore {
    pub fn new(dir: impl Into<PathBuf>) -> std::io::Result<KeyStore> {
        let dir = dir.into();
        fs::create_dir_all(&dir)?;
        Ok(KeyStore { dir })
    }

    fn path(&self, month: &str) -> PathBuf {
        // month is YYYY-MM-DD from the database; the file names the month only.
        self.dir.join(format!("{}.key", &month[..7.min(month.len())]))
    }

    /// The month's key, made (and made durable) if it does not exist and `create` is set.
    pub fn key(&self, month: &str, create: bool) -> Result<Vec<u8>, String> {
        let path = self.path(month);
        if let Ok(k) = fs::read(&path) {
            return if k.len() == KEY_LEN { Ok(k) } else { Err(format!("{}: not a {KEY_LEN}-byte key", path.display())) };
        }
        if !create {
            return Err(format!("no key for month {month}: its staged uploads cannot be opened"));
        }
        let mut key = random(KEY_LEN);
        let made = OpenOptions::new().write(true).create_new(true).mode(0o600).open(&path).and_then(|mut f| {
            f.write_all(&key)?;
            f.sync_all()
        });
        match made {
            Ok(()) => {
                sync_dir(&self.dir).map_err(|e| format!("{}: {e}", self.dir.display()))?;
                Ok(key)
            }
            // Another staging thread made it first: use theirs.
            Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => {
                key.fill(0);
                self.key(month, false)
            }
            Err(e) => Err(format!("{}: {e}", path.display())),
        }
    }

    pub fn exists(&self, month: &str) -> bool {
        self.path(month).exists()
    }

    /// Overwrites, syncs and removes the month's key.
    pub fn destroy(&self, month: &str) -> Result<(), String> {
        let path = self.path(month);
        if !path.exists() {
            return Ok(());
        }
        let wipe = OpenOptions::new().write(true).open(&path).and_then(|mut f| {
            f.write_all(&[0u8; KEY_LEN])?;
            f.sync_all()
        });
        wipe.and_then(|_| fs::remove_file(&path)).and_then(|_| sync_dir(&self.dir)).map_err(|e| format!("{}: {e}", path.display()))
    }

    /// The months that have a key, as `YYYY-MM-01`.
    pub fn months(&self) -> Vec<String> {
        let mut out: Vec<String> = fs::read_dir(&self.dir)
            .into_iter()
            .flatten()
            .flatten()
            .filter_map(|e| e.file_name().to_str()?.strip_suffix(".key").map(|m| format!("{m}-01")))
            .collect();
        out.sort();
        out
    }

    /// Removes every key that can open nothing: a month whose batch is written, and a closed month with no sealed row
    /// (a key made for an upload that then failed to commit). Never a key for a month that still has sealed rows.
    pub fn sweep(&self, written: &[String], closed_with_rows: &[String], current: &str) -> Result<Vec<String>, String> {
        let mut removed = vec![];
        for m in self.months() {
            let open_month = m.as_str() >= current;
            if written.contains(&m) || (!open_month && !closed_with_rows.contains(&m)) {
                self.destroy(&m)?;
                removed.push(m);
            }
        }
        Ok(removed)
    }
}

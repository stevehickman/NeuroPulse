//! The registry's live-token list, as the ingest holds it (`NP-INFRA-001` §3.3e (2), §3.4 item 4; `REQ-SHDR-16`;
//! `OI-PRIV-109`).
//!
//! The warranty registry writes the signed list of tokens whose registration is live (`infra/warranty/registry`,
//! `REQ-WARR-16`), and the deployment carries the file one way to `NP_LIVE_TOKENS_FILE` here. The ingest holds only the
//! registry export key's public half; it never reads the registry, and the list carries nothing but tokens.
//!
//! * A list is taken only if it verifies under that key (`common/npps-core` `warranty_registry`), and never in place
//!   of a newer one it already holds, so an old list replayed into the file cannot bring an ended token back.
//! * An upload under a token on a current list is admitted; under any other token it is answered `410`, which tells
//!   the phone to drop the record (`FleetUploader`), and nothing is stored.
//! * With no list, or a list older than [`MAX_AGE`], whether a token is live is unknown, so the upload is answered
//!   `503` and the phone keeps the record and sends it again. A list that cannot be read never drops anything.
//!
//! The file is checked again whenever its modification time changes, at most once per upload.

use neurone_npps_core::warranty_registry::{decode_live_tokens, LiveTokens};
use std::path::PathBuf;
use std::sync::Mutex;
use std::time::{Duration, SystemTime, UNIX_EPOCH};

/// How old a list may be before the ingest stops trusting it (UC-274). The registry writes one after every change and
/// at least hourly, so a list this old means the carriage has stopped.
pub const MAX_AGE: Duration = Duration::from_secs(24 * 3600);

/// What the list says about one token.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Admission {
    /// On a current list: the upload goes on to be staged.
    Live,
    /// Not on a current list: answered 410, the phone drops the record.
    NotLive,
    /// No current list: answered 503, the phone keeps the record.
    Unknown,
}

struct Held {
    modified: Option<SystemTime>,
    list: Option<LiveTokens>,
}

pub struct LiveTokenGate {
    path: PathBuf,
    key: [u8; 32],
    held: Mutex<Held>,
}

fn now() -> u64 {
    SystemTime::now().duration_since(UNIX_EPOCH).map(|d| d.as_secs()).unwrap_or(0)
}

impl LiveTokenGate {
    /// `key` is the registry export key's public half (`neurone-warranty-registry --generate-export-key` prints it).
    pub fn new(path: impl Into<PathBuf>, key: [u8; 32]) -> LiveTokenGate {
        LiveTokenGate { path: path.into(), key, held: Mutex::new(Held { modified: None, list: None }) }
    }

    /// Reads the file again if it changed. A file that does not verify, or a list older than the one held, changes
    /// nothing.
    fn refresh(&self, held: &mut Held) {
        let modified = std::fs::metadata(&self.path).and_then(|m| m.modified()).ok();
        if modified.is_none() || modified == held.modified {
            return;
        }
        held.modified = modified;
        let Ok(bytes) = std::fs::read(&self.path) else { return };
        let Ok(list) = decode_live_tokens(&self.key, &bytes) else { return };
        if held.list.as_ref().map_or(true, |h| list.issued >= h.issued) {
            held.list = Some(list);
        }
    }

    /// Whether the upload under `token` (64 lowercase hex digits, already checked) may be staged.
    pub fn admit(&self, token: &str) -> Admission {
        let mut held = self.held.lock().unwrap();
        self.refresh(&mut held);
        let Some(list) = held.list.as_ref() else { return Admission::Unknown };
        if now().saturating_sub(list.issued) > MAX_AGE.as_secs() {
            return Admission::Unknown;
        }
        let bytes: Vec<u8> = (0..token.len()).step_by(2).filter_map(|i| u8::from_str_radix(token.get(i..i + 2)?, 16).ok()).collect();
        match <[u8; 32]>::try_from(bytes.as_slice()) {
            Ok(t) if list.contains(&t) => Admission::Live,
            _ => Admission::NotLive,
        }
    }
}

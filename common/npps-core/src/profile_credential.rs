//! A person's profile credential on a shared helmet: the phone's stage, the salt the app keeps, and the profile blob
//! (`NP-FW-EMMC-002` §C.8.9; `REQ-EMMC2-08`, `REQ-EMMC2-11`, `REQ-EMMC2-12`; `NP-FW-HUB-001` §4.9; `OI-PRIV-34`
//! (NP-PRIV-ANALYSIS-004); the user, 2026-12-20).
//!
//! WHAT THIS IS. The hub opens a person's profile only with that person's credential after the memory-hard stage
//! (`REQ-EMMC2-08`: Argon2id at 64 MiB, `t = 4`, `p = 1`), which the hub's RAM cannot run, so the phone runs it. Its salt
//! is the **phone salt**: 32 bytes the app draws from the platform's CSPRNG when it creates a profile, re-binds one or
//! changes its credential, and **keeps** (the user, 2026-12-20: the app keeps the salt; the helmet never serves it). The
//! hub's own stage keeps the profile record's salt, which never leaves the helmet. So no salt crosses the link
//! (`CLAUDE.md` §23), and nothing on the helmet maps a guess to a credential without the phone's salt.
//!
//! This module is that stage, once for every app (`CLAUDE.md` §22), the **salt book** that remembers each phone salt by
//! helmet serial and profile id, and the builder of the 104-byte profile blob the hub's verifier reads
//! (`firmware/hub_control/src/np_profile_cmd.c`). `common/testdata/profile-blob-golden.json` holds vectors made here
//! that the hub's C tests read (`np_profile_cmd_tests`).
//!
//! WHAT THIS IS NOT. It holds no key and draws no random byte: the host supplies the salt (this core never asks for
//! entropy, `Cargo.toml`). It does not store the book: the book is UHDR (§C.8.9: it names a person's profile id beside a
//! helmet serial), so the host seals it in that person's own sealed state and nowhere else. It decides nothing the hub
//! decides. **A missing salt is never replaced** by a guess, a zero salt or the record's salt: the book answers `no_salt`,
//! and the only way back to the profile is its recovery code (`np_uhdr_profile_rebind`, §C.8.6), under a new salt.

use crate::bundle_key::{KDF_ITERATIONS, KDF_MEMORY_KIB, KDF_PARALLELISM};
use argon2::{Algorithm, Argon2, Params, Version};
use serde_json::{json, Map, Value};
use std::collections::BTreeMap;
use zeroize::Zeroizing;

type R<T> = Result<T, String>;

/// The phone salt (§C.8.9): 256 bits, the length of the record's salt (`NP_UHDR_SALT_LEN`) and RFC 9106 §3.1's
/// recommended 128 bits and more.
pub const PHONE_SALT_LEN: usize = 32;
/// The credential the blob carries (`NP-FW-HUB-001` §4.9.1, offset 72): the phone stage's 32-byte output.
pub const CREDENTIAL_LEN: usize = 32;

/// `NP_HUB_PROFILE_MAGIC` (`np_hub_config.h`), little-endian at offset 0: the bytes `55 48 50 4E`.
pub const MAGIC: u32 = 0x4E50_4855;
/// `NP_PROFILE_VERSION`.
pub const VERSION: u16 = 1;
/// `NP_PROFILE_REQUEST_OPEN`.
pub const REQUEST_OPEN: u8 = 0x01;
/// `NP_PROFILE_REQUEST_CLOSE`.
pub const REQUEST_CLOSE: u8 = 0x02;
/// The device serial, as in the descriptor header.
pub const SERIAL_LEN: usize = crate::constants::gatt_sizes::DEVICE_SERIAL_LEN as usize;
/// The one-time upload challenge (`REQ-FWHUB-97`).
pub const CHALLENGE_LEN: usize = crate::constants::gatt_sizes::UPLOAD_CHALLENGE_LEN as usize;
/// `NP_UHDR_PROFILE_ID_LEN`: the opaque profile id.
pub const PROFILE_ID_LEN: usize = 16;
/// `NP_PROFILE_BLOB_LEN`: the whole blob, always this length.
pub const BLOB_LEN: usize = 8 + SERIAL_LEN + CHALLENGE_LEN + PROFILE_ID_LEN + CREDENTIAL_LEN;

const _: () = assert!(BLOB_LEN == 104, "NP-FW-HUB-001 4.9.1: the profile blob is 104 bytes");

/// The book's stored format. A book of another format is refused, never read as empty.
pub const BOOK_FORMAT: u64 = 1;

/// A salt every byte of which is the same is what a failed or missing random source gives (all zero, all 0xFF). The
/// book and the stage refuse it, so a host whose CSPRNG failed cannot bind a profile to a salt anyone could guess.
fn degenerate(b: &[u8]) -> bool {
    b.iter().all(|x| *x == b[0])
}

/// The phone's stage (`REQ-EMMC2-08`, `REQ-EMMC2-11` (a)): Argon2id (RFC 9106, version 0x13) at 64 MiB, `t = 4`,
/// `p = 1`, 32 bytes out, over the person's credential secret with the profile's phone salt. The cost is
/// `bundle_key`'s, the figure `NP-FW-EMMC-001` Rev 1 §6 fixes, so no app can run a cheaper stage.
pub fn phone_stage(secret: &[u8], salt: &[u8]) -> Result<Zeroizing<Vec<u8>>, &'static str> {
    if secret.is_empty() {
        return Err("empty_secret");
    }
    if salt.len() != PHONE_SALT_LEN {
        return Err("salt_length");
    }
    if degenerate(salt) {
        return Err("degenerate_salt");
    }
    let params = Params::new(KDF_MEMORY_KIB as u32, KDF_ITERATIONS as u32, KDF_PARALLELISM as u32, Some(CREDENTIAL_LEN))
        .map_err(|_| "kdf_params")?;
    let mut out = Zeroizing::new(vec![0u8; CREDENTIAL_LEN]);
    Argon2::new(Algorithm::Argon2id, Version::V0x13, params)
        .hash_password_into(secret, salt, &mut out)
        .map_err(|_| "kdf_failed")?;
    Ok(out)
}

fn header(request: u8, serial: &[u8; SERIAL_LEN], challenge: &[u8; CHALLENGE_LEN]) -> Zeroizing<Vec<u8>> {
    let mut out = Zeroizing::new(Vec::with_capacity(BLOB_LEN));
    out.extend_from_slice(&MAGIC.to_le_bytes());
    out.extend_from_slice(&VERSION.to_le_bytes());
    out.push(request);
    out.push(0); // reserved
    out.extend_from_slice(serial);
    out.extend_from_slice(challenge);
    out
}

/// The open blob (`NP-FW-HUB-001` §4.9.1, `REQ-EMMC2-11` (c)): open `profile_id` with `credential`, the phone stage's
/// output. The blob carries the credential, so it is as secret as the credential and is returned zeroised on drop.
pub fn open_blob(
    serial: &[u8; SERIAL_LEN],
    challenge: &[u8; CHALLENGE_LEN],
    profile_id: &[u8; PROFILE_ID_LEN],
    credential: &[u8; CREDENTIAL_LEN],
) -> Zeroizing<Vec<u8>> {
    let mut out = header(REQUEST_OPEN, serial, challenge);
    out.extend_from_slice(profile_id);
    out.extend_from_slice(credential);
    debug_assert_eq!(out.len(), BLOB_LEN);
    out
}

/// The close blob: closes whatever profile is open; its id and credential bytes are zero, as the hub requires.
pub fn close_blob(serial: &[u8; SERIAL_LEN], challenge: &[u8; CHALLENGE_LEN]) -> Vec<u8> {
    let mut out = header(REQUEST_CLOSE, serial, challenge);
    out.resize(BLOB_LEN, 0);
    out.to_vec()
}

/// Why the book refused.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BookError {
    /// No phone salt is kept for this profile on this helmet. Fails closed: the profile opens only by its recovery code.
    NoSalt,
    /// A salt for this profile on this helmet is already kept, so a create cannot be recorded over it.
    Exists,
    /// A change was staged and has not been resolved: until one of its salts opens the profile or the change is abandoned,
    /// the book cannot tell which salt the helmet holds, so it refuses a second change rather than lose one.
    PendingUnresolved,
    /// The salt is not one this book offered for this profile.
    UnknownSalt,
    /// The salt is not 32 bytes, or is degenerate (every byte the same).
    BadSalt,
    /// The stored book is malformed or of another format.
    Malformed,
}

impl BookError {
    pub fn reason(self) -> &'static str {
        match self {
            BookError::NoSalt => "no_salt",
            BookError::Exists => "exists",
            BookError::PendingUnresolved => "pending_unresolved",
            BookError::UnknownSalt => "unknown_salt",
            BookError::BadSalt => "bad_salt",
            BookError::Malformed => "malformed",
        }
    }
}

type Salt = [u8; PHONE_SALT_LEN];

#[derive(Debug, Clone, Default, PartialEq, Eq)]
struct Entry {
    /// The salt the last open, create or confirmed change used.
    current: Option<Salt>,
    /// A salt staged for a re-bind or credential change whose answer the app has not yet seen.
    pending: Option<Salt>,
}

/// The phone salts one person keeps on one install, by helmet serial and profile id (`REQ-EMMC2-12`).
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct SaltBook {
    entries: BTreeMap<(Vec<u8>, Vec<u8>), Entry>,
}

fn salt_of(salt: &[u8]) -> Result<Salt, BookError> {
    let s: Salt = salt.try_into().map_err(|_| BookError::BadSalt)?;
    if degenerate(&s) {
        return Err(BookError::BadSalt);
    }
    Ok(s)
}

impl SaltBook {
    pub fn new() -> SaltBook {
        SaltBook::default()
    }

    fn key(serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN]) -> (Vec<u8>, Vec<u8>) {
        (serial.to_vec(), id.to_vec())
    }

    /// A profile was created on this helmet with `salt` (`REQ-EMMC2-12` (a)). Its id is the hub's, so it is new: a salt
    /// already kept for the same id is never overwritten.
    pub fn record_created(&mut self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN], salt: &[u8]) -> Result<(), BookError> {
        let s = salt_of(salt)?;
        let k = Self::key(serial, id);
        if self.entries.contains_key(&k) {
            return Err(BookError::Exists);
        }
        self.entries.insert(k, Entry { current: Some(s), pending: None });
        Ok(())
    }

    /// Stage `salt` for a re-bind or credential change, before the command is sent (`REQ-EMMC2-12` (b)). The current salt
    /// is kept until the new one is seen to open the profile, so an answer lost on the link loses neither.
    pub fn stage_change(&mut self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN], salt: &[u8]) -> Result<(), BookError> {
        let s = salt_of(salt)?;
        let e = self.entries.entry(Self::key(serial, id)).or_default();
        if e.pending.is_some() {
            return Err(BookError::PendingUnresolved);
        }
        if e.current == Some(s) {
            return Err(BookError::BadSalt);
        }
        e.pending = Some(s);
        Ok(())
    }

    /// The salts to try, in order: a staged salt first, then the current one (`REQ-EMMC2-12` (c)). None kept is
    /// `NoSalt`, and the app sends nothing: it never substitutes a salt.
    pub fn candidates(&self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN]) -> Result<Vec<Salt>, BookError> {
        let e = self.entries.get(&Self::key(serial, id)).ok_or(BookError::NoSalt)?;
        let v: Vec<Salt> = e.pending.iter().chain(e.current.iter()).copied().collect();
        if v.is_empty() {
            return Err(BookError::NoSalt);
        }
        Ok(v)
    }

    /// The hub accepted a command made with `salt`: it is the profile's salt now, and a staged or older one is dropped
    /// (`REQ-EMMC2-12` (b)).
    pub fn confirm(&mut self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN], salt: &[u8]) -> Result<(), BookError> {
        let s = salt_of(salt)?;
        let e = self.entries.get_mut(&Self::key(serial, id)).ok_or(BookError::NoSalt)?;
        if e.pending != Some(s) && e.current != Some(s) {
            return Err(BookError::UnknownSalt);
        }
        *e = Entry { current: Some(s), pending: None };
        Ok(())
    }

    /// The hub refused the staged change outright (before its store wrote anything), so the staged salt is dropped and the
    /// current one stays. An entry left with no salt is removed.
    pub fn abandon_change(&mut self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN]) {
        let k = Self::key(serial, id);
        if let Some(e) = self.entries.get_mut(&k) {
            e.pending = None;
            if e.current.is_none() {
                self.entries.remove(&k);
            }
        }
    }

    /// Forget the profile on this helmet: the hub answered that it holds no such profile (a factory reset, a deletion),
    /// or the person deleted it (`REQ-EMMC2-12` (d)). An erase, never a weakening (`CLAUDE.md` §5.1).
    pub fn forget(&mut self, serial: &[u8; SERIAL_LEN], id: &[u8; PROFILE_ID_LEN]) -> bool {
        self.entries.remove(&Self::key(serial, id)).is_some()
    }

    /// Forget every profile on one helmet (the person's own factory reset of it).
    pub fn forget_helmet(&mut self, serial: &[u8; SERIAL_LEN]) -> usize {
        let before = self.entries.len();
        self.entries.retain(|(s, _), _| s.as_slice() != serial.as_slice());
        before - self.entries.len()
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }

    /// The stored form, which the host seals in the person's own sealed state (§C.8.9).
    pub fn to_json(&self) -> Value {
        let entries: Vec<Value> = self
            .entries
            .iter()
            .map(|((s, i), e)| {
                let mut m = Map::new();
                m.insert("serial".into(), json!(hex(s)));
                m.insert("profileId".into(), json!(hex(i)));
                if let Some(c) = e.current {
                    m.insert("current".into(), json!(hex(&c)));
                }
                if let Some(p) = e.pending {
                    m.insert("pending".into(), json!(hex(&p)));
                }
                Value::Object(m)
            })
            .collect();
        json!({ "format": BOOK_FORMAT, "entries": entries })
    }

    /// Read a stored book. Anything malformed refuses the whole book (`REQ-EMMC2-12` (e)): an unreadable book is never
    /// read as an empty one, which would look like a lost salt and send the person to their recovery code for nothing.
    pub fn from_json(v: &Value) -> Result<SaltBook, BookError> {
        let o = v.as_object().ok_or(BookError::Malformed)?;
        if o.len() != 2 || o.get("format").and_then(Value::as_u64) != Some(BOOK_FORMAT) {
            return Err(BookError::Malformed);
        }
        let mut book = SaltBook::new();
        for e in o.get("entries").and_then(Value::as_array).ok_or(BookError::Malformed)? {
            let eo = e.as_object().ok_or(BookError::Malformed)?;
            if eo.keys().any(|k| !["serial", "profileId", "current", "pending"].contains(&k.as_str())) {
                return Err(BookError::Malformed);
            }
            let field = |name: &str, len: usize| -> Result<Option<Vec<u8>>, BookError> {
                match eo.get(name) {
                    None => Ok(None),
                    Some(Value::String(h)) => match unhex(h) {
                        Some(b) if b.len() == len => Ok(Some(b)),
                        _ => Err(BookError::Malformed),
                    },
                    Some(_) => Err(BookError::Malformed),
                }
            };
            let serial = field("serial", SERIAL_LEN)?.ok_or(BookError::Malformed)?;
            let id = field("profileId", PROFILE_ID_LEN)?.ok_or(BookError::Malformed)?;
            let salt = |name: &str| -> Result<Option<Salt>, BookError> {
                field(name, PHONE_SALT_LEN)?.map(|b| salt_of(&b).map_err(|_| BookError::Malformed)).transpose()
            };
            let entry = Entry { current: salt("current")?, pending: salt("pending")? };
            if entry.current.is_none() && entry.pending.is_none() {
                return Err(BookError::Malformed);
            }
            if book.entries.insert((serial, id), entry).is_some() {
                return Err(BookError::Malformed);
            }
        }
        Ok(book)
    }
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn unhex(s: &str) -> Option<Vec<u8>> {
    if s.len() % 2 != 0 {
        return None;
    }
    (0..s.len())
        .step_by(2)
        .map(|i| s.get(i..i + 2).and_then(|p| u8::from_str_radix(p, 16).ok()))
        .collect()
}

fn fixed<const N: usize>(req: &Value, field: &str) -> R<[u8; N]> {
    let s = req[field].as_str().ok_or_else(|| format!("{field} is required"))?;
    let b = unhex(s).ok_or_else(|| format!("{field} is not hex"))?;
    b.try_into().map_err(|_| format!("{field} must be {N} bytes"))
}

/// The operations of `migration_json` that belong to the profile credential.
pub fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        // The credential secret goes in beside the request; the stage's output comes back beside the answer (`SWR-MG-32`).
        "profilePhoneStage" => (|| {
            let secret = crate::secret_io::secret(req, "secret", &[])?;
            let salt = unhex(req["salt"].as_str().ok_or("salt is required")?).ok_or("salt is not hex")?;
            Ok(match phone_stage(&secret, &salt) {
                Ok(c) => json!({ "ok": true, "credential": crate::secret_io::answer_secret(&c)? }),
                Err(reason) => json!({ "ok": false, "reason": reason }),
            })
        })(),
        "profileOpenBlob" => (|| {
            let serial = fixed::<SERIAL_LEN>(req, "serial")?;
            let challenge = fixed::<CHALLENGE_LEN>(req, "challenge")?;
            let id = fixed::<PROFILE_ID_LEN>(req, "profileId")?;
            let cred = crate::secret_io::secret(req, "credential", &[])?;
            let cred: &[u8; CREDENTIAL_LEN] = cred.as_slice().try_into().map_err(|_| "credential must be 32 bytes".to_string())?;
            Ok(json!({ "blob": crate::secret_io::answer_secret(&open_blob(&serial, &challenge, &id, cred))? }))
        })(),
        "profileCloseBlob" => (|| {
            let serial = fixed::<SERIAL_LEN>(req, "serial")?;
            let challenge = fixed::<CHALLENGE_LEN>(req, "challenge")?;
            Ok(json!({ "blob": hex(&close_blob(&serial, &challenge)) }))
        })(),
        // One step of the book: the host passes the stored book and gets the new one back to seal again.
        "profileSaltBook" => (|| {
            let mut book = match req.get("book") {
                None | Some(Value::Null) => SaltBook::new(),
                Some(b) => match SaltBook::from_json(b) {
                    Ok(b) => b,
                    Err(e) => return Ok(json!({ "ok": false, "reason": e.reason() })),
                },
            };
            let action = req["action"].as_str().ok_or("action is required")?;
            let serial = fixed::<SERIAL_LEN>(req, "serial")?;
            let salt = || unhex(req["salt"].as_str().unwrap_or("")).unwrap_or_default();
            let mut extra = Map::new();
            let r = match action {
                "forgetHelmet" => {
                    extra.insert("forgotten".into(), json!(book.forget_helmet(&serial)));
                    Ok(())
                }
                _ => {
                    let id = fixed::<PROFILE_ID_LEN>(req, "profileId")?;
                    match action {
                        "recordCreated" => book.record_created(&serial, &id, &salt()),
                        "stageChange" => book.stage_change(&serial, &id, &salt()),
                        "candidates" => book.candidates(&serial, &id).map(|v| {
                            extra.insert("candidates".into(), json!(v.iter().map(|s| hex(s)).collect::<Vec<_>>()));
                        }),
                        "confirm" => book.confirm(&serial, &id, &salt()),
                        "abandonChange" => {
                            book.abandon_change(&serial, &id);
                            Ok(())
                        }
                        "forget" => {
                            extra.insert("forgotten".into(), json!(book.forget(&serial, &id)));
                            Ok(())
                        }
                        other => return Err(format!("unknown salt book action '{other}'")),
                    }
                }
            };
            Ok(match r {
                Ok(()) => {
                    extra.insert("ok".into(), json!(true));
                    extra.insert("book".into(), book.to_json());
                    Value::Object(extra)
                }
                Err(e) => json!({ "ok": false, "reason": e.reason() }),
            })
        })(),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    const S: [u8; SERIAL_LEN] = [0x5A; SERIAL_LEN];
    const S2: [u8; SERIAL_LEN] = [0x5B; SERIAL_LEN];
    const ID: [u8; PROFILE_ID_LEN] = [0x11; PROFILE_ID_LEN];

    fn salt(n: u8) -> Vec<u8> {
        (0..PHONE_SALT_LEN as u8).map(|i| i.wrapping_mul(7).wrapping_add(n)).collect()
    }

    // @verifies REQ-EMMC2-11#a
    #[test]
    fn the_phone_stage_is_argon2id_at_64_mib_t4_p1_32_bytes_and_follows_secret_and_salt() {
        let a = phone_stage(b"a person's credential", &salt(1)).unwrap();
        let params = Params::new(65_536, 4, 1, Some(32)).unwrap();
        let mut direct = [0u8; 32];
        Argon2::new(Algorithm::Argon2id, Version::V0x13, params)
            .hash_password_into(b"a person's credential", &salt(1), &mut direct)
            .unwrap();
        assert_eq!(a.as_slice(), &direct);
        assert_ne!(phone_stage(b"a person's credential", &salt(2)).unwrap(), a);
        assert_ne!(phone_stage(b"another credential", &salt(1)).unwrap(), a);
    }

    // @verifies REQ-EMMC2-11#b
    #[test]
    fn the_phone_stage_refuses_a_missing_secret_and_a_short_or_degenerate_salt() {
        assert_eq!(phone_stage(b"", &salt(1)).unwrap_err(), "empty_secret");
        assert_eq!(phone_stage(b"x", &salt(1)[..31]).unwrap_err(), "salt_length");
        assert_eq!(phone_stage(b"x", &[0u8; 32]).unwrap_err(), "degenerate_salt");
        assert_eq!(phone_stage(b"x", &[0xFFu8; 32]).unwrap_err(), "degenerate_salt");
    }

    // @verifies REQ-EMMC2-11#c
    #[test]
    fn the_blobs_have_the_hub_layout() {
        let cred = [0xC5u8; 32];
        let ch: [u8; 16] = core::array::from_fn(|i| i as u8);
        let b = open_blob(&S, &ch, &ID, &cred);
        assert_eq!(b.len(), 104);
        assert_eq!(&b[0..4], b"UHPN");
        assert_eq!(&b[4..8], &[1, 0, REQUEST_OPEN, 0]);
        assert_eq!(&b[8..40], &S);
        assert_eq!(&b[40..56], &ch);
        assert_eq!(&b[56..72], &ID);
        assert_eq!(&b[72..104], &cred);
        let c = close_blob(&S, &ch);
        assert_eq!(c.len(), 104);
        assert_eq!(c[6], REQUEST_CLOSE);
        assert!(c[56..].iter().all(|x| *x == 0));
    }

    // @verifies REQ-EMMC2-12#a
    #[test]
    fn a_created_profile_keeps_its_salt_and_is_never_overwritten() {
        let mut b = SaltBook::new();
        b.record_created(&S, &ID, &salt(1)).unwrap();
        assert_eq!(b.candidates(&S, &ID).unwrap(), vec![<Salt>::try_from(salt(1)).unwrap()]);
        assert_eq!(b.record_created(&S, &ID, &salt(2)), Err(BookError::Exists));
        assert_eq!(b.candidates(&S, &ID).unwrap()[0].to_vec(), salt(1));
        // The same id on another helmet is another profile copy, with its own salt.
        b.record_created(&S2, &ID, &salt(3)).unwrap();
        assert_eq!(b.candidates(&S2, &ID).unwrap()[0].to_vec(), salt(3));
        assert_eq!(b.record_created(&S, &[0x22; 16], &[0u8; 32]), Err(BookError::BadSalt));
    }

    // @verifies REQ-EMMC2-12#b
    #[test]
    fn a_change_keeps_the_old_salt_until_the_new_one_opens_the_profile() {
        let mut b = SaltBook::new();
        b.record_created(&S, &ID, &salt(1)).unwrap();
        b.stage_change(&S, &ID, &salt(2)).unwrap();
        let c = b.candidates(&S, &ID).unwrap();
        assert_eq!((c[0].to_vec(), c[1].to_vec()), (salt(2), salt(1)), "the staged salt is tried first, then the current");
        assert_eq!(b.stage_change(&S, &ID, &salt(3)), Err(BookError::PendingUnresolved));
        assert_eq!(b.confirm(&S, &ID, &salt(9)), Err(BookError::UnknownSalt));
        // The answer was lost and the old salt still opened: the hub kept the old wrap, so the old salt is kept.
        let mut lost = b.clone();
        lost.confirm(&S, &ID, &salt(1)).unwrap();
        assert_eq!(lost.candidates(&S, &ID).unwrap().len(), 1);
        assert_eq!(lost.candidates(&S, &ID).unwrap()[0].to_vec(), salt(1));
        b.confirm(&S, &ID, &salt(2)).unwrap();
        assert_eq!(b.candidates(&S, &ID).unwrap().iter().map(|s| s.to_vec()).collect::<Vec<_>>(), vec![salt(2)]);
        // A refused change drops only the staged salt.
        b.stage_change(&S, &ID, &salt(4)).unwrap();
        b.abandon_change(&S, &ID);
        assert_eq!(b.candidates(&S, &ID).unwrap()[0].to_vec(), salt(2));
        // A re-bind from a phone with no salt (new phone, reinstall) stages one; abandoning it leaves nothing.
        let mut fresh = SaltBook::new();
        fresh.stage_change(&S, &ID, &salt(5)).unwrap();
        fresh.abandon_change(&S, &ID);
        assert_eq!(fresh.candidates(&S, &ID), Err(BookError::NoSalt));
    }

    // @verifies REQ-EMMC2-12#c
    #[test]
    fn no_kept_salt_is_no_salt_and_nothing_is_substituted() {
        let b = SaltBook::new();
        assert_eq!(b.candidates(&S, &ID), Err(BookError::NoSalt));
        let r = op("profileSaltBook", &json!({ "action": "candidates", "serial": hex(&S), "profileId": hex(&ID) })).unwrap().unwrap();
        assert_eq!(r, json!({ "ok": false, "reason": "no_salt" }));
    }

    // @verifies REQ-EMMC2-12#d
    #[test]
    fn forgetting_a_profile_or_a_helmet_removes_its_salts() {
        let mut b = SaltBook::new();
        b.record_created(&S, &ID, &salt(1)).unwrap();
        b.record_created(&S, &[0x22; 16], &salt(2)).unwrap();
        b.record_created(&S2, &ID, &salt(3)).unwrap();
        assert!(b.forget(&S, &ID));
        assert_eq!(b.candidates(&S, &ID), Err(BookError::NoSalt));
        assert_eq!(b.forget_helmet(&S), 1);
        assert_eq!(b.len(), 1);
        assert_eq!(b.candidates(&S2, &ID).unwrap()[0].to_vec(), salt(3));
    }

    // @verifies REQ-EMMC2-12#e
    #[test]
    fn the_book_round_trips_and_a_malformed_book_is_refused_whole() {
        let mut b = SaltBook::new();
        b.record_created(&S, &ID, &salt(1)).unwrap();
        b.stage_change(&S, &ID, &salt(2)).unwrap();
        b.record_created(&S2, &ID, &salt(3)).unwrap();
        let j = b.to_json();
        assert_eq!(SaltBook::from_json(&j).unwrap(), b);
        let bad = [
            json!({}),
            json!({ "format": 2, "entries": [] }),
            json!({ "format": 1, "entries": [], "extra": 0 }),
            json!({ "format": 1, "entries": [{ "serial": hex(&S), "profileId": hex(&ID) }] }),
            json!({ "format": 1, "entries": [{ "serial": hex(&S), "profileId": hex(&ID), "current": hex(&[0u8; 32]) }] }),
            json!({ "format": 1, "entries": [{ "serial": hex(&S), "profileId": hex(&ID), "current": hex(&salt(1)[..31]) }] }),
            json!({ "format": 1, "entries": [{ "serial": hex(&S), "profileId": hex(&ID), "current": hex(&salt(1)), "name": "x" }] }),
            json!({ "format": 1, "entries": [
                { "serial": hex(&S), "profileId": hex(&ID), "current": hex(&salt(1)) },
                { "serial": hex(&S), "profileId": hex(&ID), "current": hex(&salt(2)) }] }),
        ];
        for v in bad {
            assert_eq!(SaltBook::from_json(&v), Err(BookError::Malformed), "{v}");
            let r = op("profileSaltBook", &json!({ "book": v, "action": "candidates", "serial": hex(&S), "profileId": hex(&ID) }))
                .unwrap()
                .unwrap();
            assert_eq!(r["reason"], "malformed");
        }
    }
}

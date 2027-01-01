//! The patient salt card: a person's phone salts, carried by the person, for every helmet they are enrolled on
//! (`NP-FW-EMMC-002` §C.8.10; `REQ-EMMC2-13`, `REQ-EMMC2-14`; `OI-PRIV-34` (NP-PRIV-ANALYSIS-004); the user, 2026-12-20).
//!
//! WHAT THIS IS. A person who unlocks with a passphrase on a clinic's tablet (C2) needs the profile's phone salt
//! (§C.8.9) on whichever tablet they sit at. The user's decisions of 2026-12-20: (1) the patient carries their salts on a
//! card issued at enrolment beside the recovery code, which any clinic tablet reads at the session, so the clinic never
//! stores a salt; (2) one card holds the salts for every helmet the patient is enrolled on, because a clinic with several
//! helmets does not know which one a patient will use on a given visit.
//!
//! This module is the card, once for every app (`CLAUDE.md` §22): its bytes, its QR text, the entry matching and the
//! edits a tablet makes at a create, a change or a reset. The camera, the printer and the screens are the platforms'.
//!
//! # The card (§C.8.10.2)
//!
//! | Offset | Size | Field |
//! |---|---|---|
//! | 0 | 4 | `"NPSC"` |
//! | 4 | 1 | version, 1 |
//! | 5 | 1 | `n`, the number of entries, 0 to [`MAX_ENTRIES`] |
//! | 6 | 16 | the card key `k`, drawn by the host's CSPRNG when the card is first issued |
//! | 22 | 56 `n` | the entries, each `tag (8) ‖ ciphertext (48)` |
//!
//! An entry's plaintext is `profile_id (16) ‖ phone salt (32)`. For a helmet with serial `s`:
//!
//! - `K_mac ‖ K_enc = HKDF-SHA-256(ikm = k, salt = none, info = "NeurOne salt card v1" ‖ s)`, 64 bytes (RFC 5869);
//! - `tag = HMAC-SHA-256(K_mac, plaintext)`, its first 8 bytes;
//! - `ciphertext = plaintext ⊕ HKDF-Expand(K_enc, info = tag, 48)`.
//!
//! This is a deterministic synthetic-IV construction: the tag is both the entry's integrity check and its keystream's
//! nonce, so two entries never share a keystream unless their plaintexts are equal (and then they are the same entry,
//! which the parser refuses). **Without the helmet's serial an entry is 56 pseudo-random bytes:** nothing on the card
//! names a helmet, a profile id or a salt. With a serial, a tablet decrypts each entry and keeps those whose tag verifies:
//! one HMAC per entry, and no salt is ever tried against the helmet to find out which is its own.
//!
//! WHAT THIS IS NOT. It holds no credential and nothing derived from one, so the card is no test of a guessed passphrase.
//! It draws no random byte: the host supplies the card key and every salt. It keeps nothing between calls: the card comes
//! in as bytes and goes out as bytes, beside the request (`SWR-MG-32`), so the tablet holds it in arrays it clears.

use crate::profile_credential::{PHONE_SALT_LEN, PROFILE_ID_LEN, SERIAL_LEN};
use hkdf::Hkdf;
use hmac::{Hmac, Mac};
use serde_json::{json, Map, Value};
use sha2::Sha256;
use zeroize::{Zeroize, Zeroizing};

type R<T> = Result<T, String>;

/// The card's first four bytes.
pub const MAGIC: [u8; 4] = *b"NPSC";
/// The card format. A card of another version is refused, never read as empty.
pub const VERSION: u8 = 1;
/// The card key: 128 random bits, so two cards' entries for one helmet differ and no table of tags can be made once for
/// every card. It is not a secret (it is printed on the card); 128 bits makes a collision between two cards negligible.
pub const CARD_KEY_LEN: usize = 16;
/// The truncated tag. A tablet compares it against every entry, so a false match on one entry happens with probability
/// 2⁻⁶⁴, and a corrupted entry passes with the same probability.
pub const TAG_LEN: usize = 8;
/// One entry: the tag and the encrypted profile id and salt.
pub const ENTRY_LEN: usize = TAG_LEN + PROFILE_ID_LEN + PHONE_SALT_LEN;
/// Magic, version, count and card key.
pub const HEADER_LEN: usize = 4 + 1 + 1 + CARD_KEY_LEN;
/// PROVISIONAL (`UC-418`): the most entries one card holds. Eight entries is a 470-byte card, a version-17 QR code (85 modules a side) at
/// medium error correction, which with its quiet zone prints at about 0.5 mm a module on a 50 mm square of a payment-card-sized card. No
/// clinic count of helmets per patient sets it.
pub const MAX_ENTRIES: usize = 8;
/// At most two entries for one helmet: the current salt and one staged for a change (§C.8.9's lifecycle).
pub const MAX_PER_HELMET: usize = 2;
/// The largest card.
pub const MAX_CARD_LEN: usize = HEADER_LEN + MAX_ENTRIES * ENTRY_LEN;

const _: () = assert!(ENTRY_LEN == 56, "NP-FW-EMMC-002 C.8.10.2: an entry is 56 bytes");
const _: () = assert!(MAX_CARD_LEN == 470, "NP-FW-EMMC-002 C.8.10.2: the largest card is 470 bytes");

const INFO: &[u8] = b"NeurOne salt card v1";

type Entry = [u8; ENTRY_LEN];
type Salt = [u8; PHONE_SALT_LEN];
type ProfileId = [u8; PROFILE_ID_LEN];

/// Why the card refused.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CardError {
    /// The bytes are not a card: another magic or version, a count over [`MAX_ENTRIES`], a length that does not match the
    /// count, a degenerate card key, a duplicated entry, or (found at matching) more than two entries or two profile ids
    /// for one helmet. Refused whole, never read as an empty card.
    Malformed,
    /// No entry on the card is for this helmet. The tablet sends nothing: the profile opens only by its recovery code.
    NoEntry,
    /// The card already holds [`MAX_ENTRIES`] entries. Nothing is dropped to make room: the person chooses which helmet's
    /// entry to leave off (§C.8.10.3).
    Full,
    /// The card already has an entry for this helmet, so a create cannot be added beside it.
    Exists,
    /// This helmet already has a staged change beside its current salt; a second change is refused rather than lose one.
    PendingUnresolved,
    /// The card's entry for this helmet names another profile.
    OtherProfile,
    /// The salt is not one the card holds for this helmet.
    UnknownSalt,
    /// The salt is not 32 bytes, is degenerate (every byte the same), or is the salt already current.
    BadSalt,
    /// The card key is not 16 bytes or is degenerate.
    BadKey,
    /// The serial is all zero (a helmet that cannot read its own serial, `REQ-FWHUB-90`).
    BadSerial,
}

impl CardError {
    pub fn reason(self) -> &'static str {
        match self {
            CardError::Malformed => "malformed",
            CardError::NoEntry => "no_entry",
            CardError::Full => "full",
            CardError::Exists => "exists",
            CardError::PendingUnresolved => "pending_unresolved",
            CardError::OtherProfile => "other_profile",
            CardError::UnknownSalt => "unknown_salt",
            CardError::BadSalt => "bad_salt",
            CardError::BadKey => "bad_key",
            CardError::BadSerial => "bad_serial",
        }
    }
}

fn degenerate(b: &[u8]) -> bool {
    b.iter().all(|x| *x == b[0])
}

fn salt_of(salt: &[u8]) -> Result<Salt, CardError> {
    let s: Salt = salt.try_into().map_err(|_| CardError::BadSalt)?;
    if degenerate(&s) {
        return Err(CardError::BadSalt);
    }
    Ok(s)
}

/// The two keys of one helmet's entries on one card.
struct HelmetKeys {
    mac: Zeroizing<[u8; 32]>,
    enc: Zeroizing<[u8; 32]>,
}

fn helmet_keys(card_key: &[u8; CARD_KEY_LEN], serial: &[u8; SERIAL_LEN]) -> HelmetKeys {
    let mut info = Vec::with_capacity(INFO.len() + SERIAL_LEN);
    info.extend_from_slice(INFO);
    info.extend_from_slice(serial);
    let mut okm = Zeroizing::new([0u8; 64]);
    Hkdf::<Sha256>::new(None, card_key).expand(&info, okm.as_mut()).expect("64 bytes is within HKDF-SHA-256's output");
    let mut mac = Zeroizing::new([0u8; 32]);
    let mut enc = Zeroizing::new([0u8; 32]);
    mac.copy_from_slice(&okm[..32]);
    enc.copy_from_slice(&okm[32..]);
    HelmetKeys { mac, enc }
}

fn hmac(key: &[u8; 32]) -> Hmac<Sha256> {
    <Hmac<Sha256> as Mac>::new_from_slice(key).expect("HMAC takes a key of any length")
}

fn keystream(enc: &[u8; 32], tag: &[u8]) -> Zeroizing<[u8; PROFILE_ID_LEN + PHONE_SALT_LEN]> {
    let mut ks = Zeroizing::new([0u8; PROFILE_ID_LEN + PHONE_SALT_LEN]);
    Hkdf::<Sha256>::from_prk(enc).expect("a 32-byte PRK").expand(tag, ks.as_mut()).expect("48 bytes is within HKDF's output");
    ks
}

fn seal_entry(keys: &HelmetKeys, id: &ProfileId, salt: &Salt) -> Entry {
    let mut plain = Zeroizing::new([0u8; PROFILE_ID_LEN + PHONE_SALT_LEN]);
    plain[..PROFILE_ID_LEN].copy_from_slice(id);
    plain[PROFILE_ID_LEN..].copy_from_slice(salt);
    let mut m = hmac(&keys.mac);
    m.update(plain.as_ref());
    let full = m.finalize().into_bytes();
    let mut out = [0u8; ENTRY_LEN];
    out[..TAG_LEN].copy_from_slice(&full[..TAG_LEN]);
    let ks = keystream(&keys.enc, &out[..TAG_LEN]);
    for i in 0..plain.len() {
        out[TAG_LEN + i] = plain[i] ^ ks[i];
    }
    out
}

/// The profile id and salt of `entry` if it is this helmet's, verified in constant time; `None` otherwise.
fn open_entry(keys: &HelmetKeys, entry: &Entry) -> Option<(ProfileId, Zeroizing<Salt>)> {
    let tag = &entry[..TAG_LEN];
    let ks = keystream(&keys.enc, tag);
    let mut plain = Zeroizing::new([0u8; PROFILE_ID_LEN + PHONE_SALT_LEN]);
    for i in 0..plain.len() {
        plain[i] = entry[TAG_LEN + i] ^ ks[i];
    }
    let mut m = hmac(&keys.mac);
    m.update(plain.as_ref());
    m.verify_truncated_left(tag).ok()?;
    let mut id = [0u8; PROFILE_ID_LEN];
    id.copy_from_slice(&plain[..PROFILE_ID_LEN]);
    let mut salt = Zeroizing::new([0u8; PHONE_SALT_LEN]);
    salt.copy_from_slice(&plain[PROFILE_ID_LEN..]);
    Some((id, salt))
}

/// One profile id and salt the card holds for a helmet.
#[derive(Clone, PartialEq, Eq)]
pub struct Candidate {
    pub profile_id: ProfileId,
    pub salt: Zeroizing<Salt>,
}

impl core::fmt::Debug for Candidate {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        f.write_str("Candidate(<redacted>)")
    }
}

/// A patient salt card (`REQ-EMMC2-13`). Wiped when dropped.
#[derive(Clone, PartialEq, Eq)]
pub struct SaltCard {
    key: [u8; CARD_KEY_LEN],
    entries: Vec<Entry>,
}

impl Drop for SaltCard {
    fn drop(&mut self) {
        self.key.zeroize();
        for e in self.entries.iter_mut() {
            e.zeroize();
        }
    }
}

impl core::fmt::Debug for SaltCard {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        write!(f, "SaltCard({} entries, <redacted>)", self.entries.len())
    }
}

fn serial_ok(serial: &[u8; SERIAL_LEN]) -> Result<(), CardError> {
    if serial.iter().all(|b| *b == 0) {
        return Err(CardError::BadSerial);
    }
    Ok(())
}

impl SaltCard {
    /// A new, empty card under `card_key`, which the host draws from its CSPRNG.
    pub fn new(card_key: &[u8]) -> Result<SaltCard, CardError> {
        let key: [u8; CARD_KEY_LEN] = card_key.try_into().map_err(|_| CardError::BadKey)?;
        if degenerate(&key) {
            return Err(CardError::BadKey);
        }
        Ok(SaltCard { key, entries: Vec::new() })
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }

    /// This helmet's entries, by their index on the card, with what each holds. More than [`MAX_PER_HELMET`], or two
    /// profile ids, is a card no tablet wrote: refused whole.
    fn matches(&self, serial: &[u8; SERIAL_LEN]) -> Result<Vec<(usize, Candidate)>, CardError> {
        serial_ok(serial)?;
        let keys = helmet_keys(&self.key, serial);
        let found: Vec<(usize, Candidate)> = self
            .entries
            .iter()
            .enumerate()
            .filter_map(|(i, e)| open_entry(&keys, e).map(|(profile_id, salt)| (i, Candidate { profile_id, salt })))
            .collect();
        if found.len() > MAX_PER_HELMET || found.windows(2).any(|w| w[0].1.profile_id != w[1].1.profile_id) {
            return Err(CardError::Malformed);
        }
        if found.iter().any(|(_, c)| degenerate(c.salt.as_ref())) {
            return Err(CardError::Malformed);
        }
        Ok(found)
    }

    /// The profile and salts to try for the helmet with `serial`, in the card's order: a staged salt first, then the
    /// current one (`REQ-EMMC2-14` (a)). None is [`CardError::NoEntry`], and the tablet sends nothing.
    pub fn candidates(&self, serial: &[u8; SERIAL_LEN]) -> Result<Vec<Candidate>, CardError> {
        let found = self.matches(serial)?;
        if found.is_empty() {
            return Err(CardError::NoEntry);
        }
        Ok(found.into_iter().map(|(_, c)| c).collect())
    }

    /// A profile was created on this helmet with `salt` (`REQ-EMMC2-14` (b)): a new entry at the end. A helmet the card
    /// already has an entry for is refused, and so is a full card; nothing is overwritten or dropped.
    pub fn record_created(&mut self, serial: &[u8; SERIAL_LEN], id: &ProfileId, salt: &[u8]) -> Result<(), CardError> {
        let s = salt_of(salt)?;
        if !self.matches(serial)?.is_empty() {
            return Err(CardError::Exists);
        }
        if self.entries.len() >= MAX_ENTRIES {
            return Err(CardError::Full);
        }
        let keys = helmet_keys(&self.key, serial);
        self.entries.push(seal_entry(&keys, id, &s));
        Ok(())
    }

    /// Stage `salt` for a re-bind or credential change of profile `id` on this helmet, before the command is sent
    /// (`REQ-EMMC2-14` (c)). It goes just before the current entry, so it is tried first; a helmet with no entry (a re-bind
    /// after a lost card, onto a new one) gets it at the end.
    pub fn stage_change(&mut self, serial: &[u8; SERIAL_LEN], id: &ProfileId, salt: &[u8]) -> Result<(), CardError> {
        let s = salt_of(salt)?;
        let found = self.matches(serial)?;
        if found.len() >= MAX_PER_HELMET {
            return Err(CardError::PendingUnresolved);
        }
        if let Some((_, c)) = found.first() {
            if &c.profile_id != id {
                return Err(CardError::OtherProfile);
            }
            if c.salt.as_ref() == &s {
                return Err(CardError::BadSalt);
            }
        }
        if self.entries.len() >= MAX_ENTRIES {
            return Err(CardError::Full);
        }
        let keys = helmet_keys(&self.key, serial);
        let at = found.first().map(|(i, _)| *i).unwrap_or(self.entries.len());
        self.entries.insert(at, seal_entry(&keys, id, &s));
        Ok(())
    }

    /// The hub accepted a command made with `salt`: its entry is this helmet's only one now (`REQ-EMMC2-14` (c)).
    pub fn confirm(&mut self, serial: &[u8; SERIAL_LEN], salt: &[u8]) -> Result<(), CardError> {
        let s = salt_of(salt)?;
        let found = self.matches(serial)?;
        if found.is_empty() {
            return Err(CardError::NoEntry);
        }
        if !found.iter().any(|(_, c)| c.salt.as_ref() == &s) {
            return Err(CardError::UnknownSalt);
        }
        let drop: Vec<usize> = found.iter().filter(|(_, c)| c.salt.as_ref() != &s).map(|(i, _)| *i).collect();
        for i in drop.into_iter().rev() {
            self.entries.remove(i).zeroize();
        }
        Ok(())
    }

    /// The hub refused the change staged with `salt` before its store wrote anything: that entry is removed and any other
    /// for the helmet stays (`REQ-EMMC2-14` (c)).
    pub fn abandon_change(&mut self, serial: &[u8; SERIAL_LEN], salt: &[u8]) -> Result<(), CardError> {
        let s = salt_of(salt)?;
        let found = self.matches(serial)?;
        let i = found.iter().find(|(_, c)| c.salt.as_ref() == &s).map(|(i, _)| *i).ok_or(CardError::UnknownSalt)?;
        self.entries.remove(i).zeroize();
        Ok(())
    }

    /// Forget this helmet: the hub answered that it holds no such profile (a factory reset, a deletion), or the person
    /// chose to leave it off the card (`REQ-EMMC2-14` (d)). An erase, never a weakening (`CLAUDE.md` §5.1).
    pub fn forget_helmet(&mut self, serial: &[u8; SERIAL_LEN]) -> Result<usize, CardError> {
        let found = self.matches(serial)?;
        for (i, _) in found.iter().rev() {
            self.entries.remove(*i).zeroize();
        }
        Ok(found.len())
    }

    /// The card's bytes (§C.8.10.2).
    pub fn to_bytes(&self) -> Zeroizing<Vec<u8>> {
        let mut out = Zeroizing::new(Vec::with_capacity(HEADER_LEN + self.entries.len() * ENTRY_LEN));
        out.extend_from_slice(&MAGIC);
        out.push(VERSION);
        out.push(self.entries.len() as u8);
        out.extend_from_slice(&self.key);
        for e in &self.entries {
            out.extend_from_slice(e);
        }
        out
    }

    /// Read a card (`REQ-EMMC2-13` (a)). Anything malformed refuses the whole card.
    pub fn from_bytes(b: &[u8]) -> Result<SaltCard, CardError> {
        if b.len() < HEADER_LEN || b[..4] != MAGIC || b[4] != VERSION {
            return Err(CardError::Malformed);
        }
        let n = b[5] as usize;
        if n > MAX_ENTRIES || b.len() != HEADER_LEN + n * ENTRY_LEN {
            return Err(CardError::Malformed);
        }
        let mut card = SaltCard::new(&b[6..HEADER_LEN]).map_err(|_| CardError::Malformed)?;
        for chunk in b[HEADER_LEN..].chunks_exact(ENTRY_LEN) {
            let e: Entry = chunk.try_into().expect("chunks_exact");
            if card.entries.contains(&e) {
                return Err(CardError::Malformed);
            }
            card.entries.push(e);
        }
        Ok(card)
    }

    /// The card as QR text: its bytes in Base45 (RFC 9285), every character of which is in the QR alphanumeric set.
    pub fn to_qr_text(&self) -> Zeroizing<String> {
        base45_encode(&self.to_bytes())
    }

    /// Read a card from QR text (`REQ-EMMC2-13` (b)).
    pub fn from_qr_text(text: &str) -> Result<SaltCard, CardError> {
        let b = base45_decode(text).ok_or(CardError::Malformed)?;
        SaltCard::from_bytes(&b)
    }
}

const B45: &[u8; 45] = b"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";

/// Base45 (RFC 9285 §4).
pub fn base45_encode(b: &[u8]) -> Zeroizing<String> {
    let mut out = Zeroizing::new(String::with_capacity(b.len().div_ceil(2) * 3));
    for pair in b.chunks(2) {
        if pair.len() == 2 {
            let n = (pair[0] as u32) * 256 + pair[1] as u32;
            out.push(B45[(n % 45) as usize] as char);
            out.push(B45[((n / 45) % 45) as usize] as char);
            out.push(B45[(n / 2025) as usize] as char);
        } else {
            let n = pair[0] as u32;
            out.push(B45[(n % 45) as usize] as char);
            out.push(B45[(n / 45) as usize] as char);
        }
    }
    out
}

/// Base45 decoding (RFC 9285 §4.2): `None` for a character outside the alphabet, a dangling character, or a group whose
/// value does not fit its bytes.
pub fn base45_decode(s: &str) -> Option<Zeroizing<Vec<u8>>> {
    let digits: Vec<u32> = s.bytes().map(|c| B45.iter().position(|x| *x == c).map(|p| p as u32)).collect::<Option<_>>()?;
    let mut out = Zeroizing::new(Vec::with_capacity(digits.len() / 3 * 2 + 1));
    for g in digits.chunks(3) {
        match g {
            [c, d, e] => {
                let n = c + d * 45 + e * 2025;
                if n > 0xFFFF {
                    return None;
                }
                out.push((n >> 8) as u8);
                out.push((n & 0xFF) as u8);
            }
            [c, d] => {
                let n = c + d * 45;
                if n > 0xFF {
                    return None;
                }
                out.push(n as u8);
            }
            _ => return None,
        }
    }
    Some(out)
}

/// The QR code of a card, as `size * size` module bytes (1 dark, 0 light), row by row, without the quiet zone. Medium error
/// correction, as every other code the apps draw (`qr.rs`).
pub fn qr_modules(card: &SaltCard) -> R<(usize, Zeroizing<Vec<u8>>)> {
    let text = card.to_qr_text();
    let code = qrcodegen::QrCode::encode_text(&text, qrcodegen::QrCodeEcc::Medium).map_err(|_| "card is too long for a QR code".to_string())?;
    let size = code.size() as usize;
    let mut out = Zeroizing::new(Vec::with_capacity(size * size));
    for y in 0..size as i32 {
        for x in 0..size as i32 {
            out.push(code.get_module(x, y) as u8);
        }
    }
    Ok((size, out))
}

fn unhex(s: &str) -> Option<Vec<u8>> {
    if s.len() % 2 != 0 {
        return None;
    }
    (0..s.len()).step_by(2).map(|i| s.get(i..i + 2).and_then(|p| u8::from_str_radix(p, 16).ok())).collect()
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn fixed<const N: usize>(req: &Value, field: &str) -> R<[u8; N]> {
    let s = req[field].as_str().ok_or_else(|| format!("{field} is required"))?;
    let b = unhex(s).ok_or_else(|| format!("{field} is not hex"))?;
    b.try_into().map_err(|_| format!("{field} must be {N} bytes"))
}

fn refused(e: CardError) -> Value {
    json!({ "ok": false, "reason": e.reason() })
}

fn card_answer(card: &SaltCard, mut extra: Map<String, Value>) -> R<Value> {
    extra.insert("ok".into(), json!(true));
    extra.insert("entries".into(), json!(card.len()));
    extra.insert("card".into(), crate::secret_io::answer_secret(&card.to_bytes())?);
    Ok(Value::Object(extra))
}

/// The operations of `migration_json` that are the salt card. The card, the card key, every salt and the camera's picture
/// cross only as bytes beside the request (`SWR-MG-32`), so the tablet holds none of them as text.
pub fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "saltCardNew" => (|| {
            let key = crate::secret_io::secret(req, "cardKey", &[])?;
            match SaltCard::new(&key) {
                Ok(c) => card_answer(&c, Map::new()),
                Err(e) => Ok(refused(e)),
            }
        })(),
        "saltCardCandidates" => (|| {
            let bytes = crate::secret_io::secret(req, "card", &[])?;
            let serial = fixed::<SERIAL_LEN>(req, "serial")?;
            let card = match SaltCard::from_bytes(&bytes) {
                Ok(c) => c,
                Err(e) => return Ok(refused(e)),
            };
            match card.candidates(&serial) {
                Ok(v) => {
                    let mut list = Vec::with_capacity(v.len());
                    for c in &v {
                        list.push(json!({ "profileId": hex(&c.profile_id), "salt": crate::secret_io::answer_secret(c.salt.as_ref())? }));
                    }
                    Ok(json!({ "ok": true, "candidates": list }))
                }
                Err(e) => Ok(refused(e)),
            }
        })(),
        "saltCardEdit" => (|| {
            let bytes = crate::secret_io::secret(req, "card", &[])?;
            let serial = fixed::<SERIAL_LEN>(req, "serial")?;
            let mut card = match SaltCard::from_bytes(&bytes) {
                Ok(c) => c,
                Err(e) => return Ok(refused(e)),
            };
            let action = req["action"].as_str().ok_or("action is required")?;
            let salt = || crate::secret_io::secret(req, "salt", &[]);
            let mut extra = Map::new();
            let r = match action {
                "recordCreated" => card.record_created(&serial, &fixed::<PROFILE_ID_LEN>(req, "profileId")?, &salt()?),
                "stageChange" => card.stage_change(&serial, &fixed::<PROFILE_ID_LEN>(req, "profileId")?, &salt()?),
                "confirm" => card.confirm(&serial, &salt()?),
                "abandonChange" => card.abandon_change(&serial, &salt()?),
                "forgetHelmet" => card.forget_helmet(&serial).map(|n| {
                    extra.insert("forgotten".into(), json!(n));
                }),
                other => return Err(format!("unknown salt card action '{other}'")),
            };
            match r {
                Ok(()) => card_answer(&card, extra),
                Err(e) => Ok(refused(e)),
            }
        })(),
        "saltCardQr" => (|| {
            let bytes = crate::secret_io::secret(req, "card", &[])?;
            let card = match SaltCard::from_bytes(&bytes) {
                Ok(c) => c,
                Err(e) => return Ok(refused(e)),
            };
            let (size, modules) = qr_modules(&card)?;
            Ok(json!({ "ok": true, "size": size, "modules": crate::secret_io::answer_secret(&modules)? }))
        })(),
        // A camera picture of the card: brightness bytes beside the request, as `qrDecode` takes them as hex.
        "saltCardScan" => (|| {
            let width = req["width"].as_u64().ok_or("width is required")? as usize;
            let height = req["height"].as_u64().ok_or("height is required")? as usize;
            let luma = crate::secret_io::secret(req, "luma", &[])?;
            let text = match crate::qr::decode(width, height, &luma)? {
                None => return Ok(json!({ "found": false })),
                Some(t) => Zeroizing::new(t),
            };
            Ok(match SaltCard::from_qr_text(&text) {
                Ok(card) => {
                    let mut extra = Map::new();
                    extra.insert("found".into(), json!(true));
                    card_answer(&card, extra)?
                }
                Err(e) => json!({ "found": true, "ok": false, "reason": e.reason() }),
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
    const ID: ProfileId = [0x11; PROFILE_ID_LEN];
    const ID2: ProfileId = [0x22; PROFILE_ID_LEN];

    fn key(n: u8) -> Vec<u8> {
        (0..CARD_KEY_LEN as u8).map(|i| i.wrapping_mul(13).wrapping_add(n)).collect()
    }
    fn salt(n: u8) -> Vec<u8> {
        (0..PHONE_SALT_LEN as u8).map(|i| i.wrapping_mul(7).wrapping_add(n)).collect()
    }
    fn serial(n: u8) -> [u8; SERIAL_LEN] {
        core::array::from_fn(|i| (i as u8).wrapping_add(n))
    }
    fn salts(v: &[Candidate]) -> Vec<Vec<u8>> {
        v.iter().map(|c| c.salt.to_vec()).collect()
    }

    // @verifies REQ-EMMC2-13#a
    #[test]
    fn a_card_round_trips_and_a_malformed_one_is_refused_whole() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        c.record_created(&S2, &ID2, &salt(2)).unwrap();
        let b = c.to_bytes();
        assert_eq!(b.len(), HEADER_LEN + 2 * ENTRY_LEN);
        assert_eq!(&b[..6], &[b'N', b'P', b'S', b'C', 1, 2]);
        assert_eq!(SaltCard::from_bytes(&b).unwrap(), c);
        let mut bad: Vec<Vec<u8>> = vec![vec![], b[..HEADER_LEN - 1].to_vec(), b[..b.len() - 1].to_vec()];
        let mut v = b.to_vec();
        v[0] = b'X';
        bad.push(v);
        let mut v = b.to_vec();
        v[4] = 2;
        bad.push(v);
        let mut v = b.to_vec();
        v[5] = 3;
        bad.push(v);
        let mut v = b.to_vec();
        v.push(0);
        bad.push(v);
        let mut v = b[..HEADER_LEN].to_vec();
        v[6..HEADER_LEN].fill(0);
        bad.push(v);
        // The same entry twice.
        let mut v = b[..HEADER_LEN + ENTRY_LEN].to_vec();
        v[5] = 2;
        v.extend_from_slice(&b[HEADER_LEN..HEADER_LEN + ENTRY_LEN]);
        bad.push(v);
        let mut v = vec![b'N', b'P', b'S', b'C', 1, (MAX_ENTRIES + 1) as u8];
        v.extend_from_slice(&key(1));
        v.extend((0..(MAX_ENTRIES + 1) * ENTRY_LEN).map(|i| i as u8));
        bad.push(v);
        for v in bad {
            assert_eq!(SaltCard::from_bytes(&v), Err(CardError::Malformed), "{}", hex(&v));
        }
        assert_eq!(SaltCard::new(&[0u8; 16]), Err(CardError::BadKey));
        assert_eq!(SaltCard::new(&key(1)[..15]), Err(CardError::BadKey));
    }

    // @verifies REQ-EMMC2-13#b
    #[test]
    fn base45_is_rfc_9285_and_the_card_is_qr_alphanumeric_text() {
        // RFC 9285 §4.3's examples.
        for (plain, text) in [("AB", "BB8"), ("Hello!!", "%69 VD92EX0"), ("base-45", "UJCLQE7W581"), ("ietf!", "QED8WEX0")] {
            assert_eq!(base45_encode(plain.as_bytes()).as_str(), text);
            assert_eq!(base45_decode(text).unwrap().as_slice(), plain.as_bytes());
        }
        assert!(base45_decode("GGW").is_none(), "RFC 9285 §6: 65536 does not fit two bytes");
        assert!(base45_decode("A").is_none());
        assert!(base45_decode("ab").is_none());
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        let t = c.to_qr_text();
        assert!(t.bytes().all(|b| B45.contains(&b)));
        assert_eq!(SaltCard::from_qr_text(&t).unwrap(), c);
        assert_eq!(SaltCard::from_qr_text("NOT A CARD"), Err(CardError::Malformed));
    }

    // @verifies REQ-EMMC2-13#c
    #[test]
    fn a_full_card_refuses_another_entry_and_drops_none() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        for n in 0..MAX_ENTRIES as u8 {
            c.record_created(&serial(n), &ID, &salt(n + 1)).unwrap();
        }
        let before = c.clone();
        assert_eq!(c.record_created(&serial(100), &ID, &salt(200)), Err(CardError::Full));
        assert_eq!(c.stage_change(&serial(0), &ID, &salt(201)), Err(CardError::Full));
        assert_eq!(c, before);
        assert_eq!(c.to_bytes().len(), MAX_CARD_LEN);
        // The largest card is a version-17 code at medium error correction (UC-418's figure).
        let (size, modules) = qr_modules(&c).unwrap();
        assert_eq!(size, 17 + 4 * 17);
        assert_eq!(modules.len(), size * size);
    }

    // @verifies REQ-EMMC2-13#d
    #[test]
    fn without_the_serial_an_entry_names_no_helmet_profile_or_salt() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        let b = c.to_bytes();
        let body = &b[HEADER_LEN..];
        for needle in [&S[..], &ID[..], &salt(1)[..]] {
            assert!(!body.windows(8).any(|w| needle.windows(8).any(|n| n == w)), "the entry carries plaintext");
        }
        // Another card for the same helmet, profile and salt has another entry: no tag is shared across cards.
        let mut d = SaltCard::new(&key(2)).unwrap();
        d.record_created(&S, &ID, &salt(1)).unwrap();
        assert_ne!(&d.to_bytes()[HEADER_LEN..], body);
        // Another helmet finds nothing, and no salt is offered for it.
        assert_eq!(c.candidates(&S2), Err(CardError::NoEntry));
        // A flipped bit makes the entry no helmet's.
        let mut v = b.to_vec();
        v[HEADER_LEN + 20] ^= 1;
        assert_eq!(SaltCard::from_bytes(&v).unwrap().candidates(&S), Err(CardError::NoEntry));
        let mut v = b.to_vec();
        v[HEADER_LEN] ^= 1;
        assert_eq!(SaltCard::from_bytes(&v).unwrap().candidates(&S), Err(CardError::NoEntry));
    }

    // @verifies REQ-EMMC2-14#a
    #[test]
    fn the_tablet_finds_only_the_helmet_in_front_of_it() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        for n in 0..5u8 {
            c.record_created(&serial(n), &[n; 16], &salt(n + 1)).unwrap();
        }
        for n in 0..5u8 {
            let v = c.candidates(&serial(n)).unwrap();
            assert_eq!(v.len(), 1);
            assert_eq!(v[0].profile_id, [n; 16]);
            assert_eq!(v[0].salt.to_vec(), salt(n + 1));
        }
        assert_eq!(c.candidates(&serial(9)), Err(CardError::NoEntry));
        assert_eq!(c.candidates(&[0u8; SERIAL_LEN]), Err(CardError::BadSerial));
        // Three entries for one helmet, or two profile ids, is no card a tablet wrote.
        let keys = helmet_keys(&c.key, &S);
        let mut odd = SaltCard::new(&key(1)).unwrap();
        odd.entries = vec![seal_entry(&keys, &ID, &salt(1).try_into().unwrap()), seal_entry(&keys, &ID2, &salt(2).try_into().unwrap())];
        assert_eq!(odd.candidates(&S), Err(CardError::Malformed));
        odd.entries = (1..=3).map(|n| seal_entry(&keys, &ID, &salt(n).try_into().unwrap())).collect();
        assert_eq!(odd.candidates(&S), Err(CardError::Malformed));
    }

    // @verifies REQ-EMMC2-14#b
    #[test]
    fn a_create_adds_an_entry_and_never_overwrites_one() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        assert_eq!(c.record_created(&S, &ID2, &salt(2)), Err(CardError::Exists));
        assert_eq!(salts(&c.candidates(&S).unwrap()), vec![salt(1)]);
        assert_eq!(c.record_created(&S2, &ID, &[0u8; 32]), Err(CardError::BadSalt));
        assert_eq!(c.record_created(&S2, &ID, &salt(1)[..31]), Err(CardError::BadSalt));
    }

    // @verifies REQ-EMMC2-14#c
    #[test]
    fn a_change_is_staged_before_the_current_salt_and_resolved_by_the_hub() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S2, &ID2, &salt(9)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        c.stage_change(&S, &ID, &salt(2)).unwrap();
        assert_eq!(salts(&c.candidates(&S).unwrap()), vec![salt(2), salt(1)], "the staged salt is tried first");
        assert_eq!(c.stage_change(&S, &ID, &salt(3)), Err(CardError::PendingUnresolved));
        assert_eq!(c.confirm(&S, &salt(7)), Err(CardError::UnknownSalt));
        let mut lost = c.clone();
        lost.confirm(&S, &salt(1)).unwrap();
        assert_eq!(salts(&lost.candidates(&S).unwrap()), vec![salt(1)]);
        c.confirm(&S, &salt(2)).unwrap();
        assert_eq!(salts(&c.candidates(&S).unwrap()), vec![salt(2)]);
        assert_eq!(c.stage_change(&S, &ID, &salt(2)), Err(CardError::BadSalt), "the current salt is not a change");
        assert_eq!(c.stage_change(&S, &ID2, &salt(4)), Err(CardError::OtherProfile));
        c.stage_change(&S, &ID, &salt(4)).unwrap();
        c.abandon_change(&S, &salt(4)).unwrap();
        assert_eq!(salts(&c.candidates(&S).unwrap()), vec![salt(2)]);
        assert_eq!(c.abandon_change(&S, &salt(4)), Err(CardError::UnknownSalt));
        // The other helmet's entry is untouched throughout.
        assert_eq!(salts(&c.candidates(&S2).unwrap()), vec![salt(9)]);
        // A re-bind after a lost card, onto a new card with no entry for the helmet.
        let mut fresh = SaltCard::new(&key(3)).unwrap();
        fresh.stage_change(&S, &ID, &salt(5)).unwrap();
        fresh.confirm(&S, &salt(5)).unwrap();
        assert_eq!(salts(&fresh.candidates(&S).unwrap()), vec![salt(5)]);
    }

    // @verifies REQ-EMMC2-14#d
    #[test]
    fn forgetting_a_helmet_removes_its_entries_and_no_other() {
        let mut c = SaltCard::new(&key(1)).unwrap();
        c.record_created(&S, &ID, &salt(1)).unwrap();
        c.stage_change(&S, &ID, &salt(2)).unwrap();
        c.record_created(&S2, &ID2, &salt(3)).unwrap();
        assert_eq!(c.forget_helmet(&S), Ok(2));
        assert_eq!(c.candidates(&S), Err(CardError::NoEntry));
        assert_eq!(c.len(), 1);
        assert_eq!(salts(&c.candidates(&S2).unwrap()), vec![salt(3)]);
        assert_eq!(c.forget_helmet(&S), Ok(0));
    }

    // @verifies REQ-EMMC2-13#e
    #[test]
    fn the_card_and_its_salts_cross_the_boundary_only_as_bytes() {
        let r = op("saltCardCandidates", &json!({ "card": "4e505343", "serial": hex(&S) })).unwrap();
        assert!(r.unwrap_err().contains("hex_key_refused"));
        let r = op("saltCardNew", &json!({ "cardKey": hex(&key(1)) })).unwrap();
        assert!(r.unwrap_err().contains("hex_key_refused"));
    }
}

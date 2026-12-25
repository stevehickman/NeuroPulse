//! The warranty registry service (`NP-FW-EMMC-002` §A.4a; `REQ-WARR-12` to `REQ-WARR-15`; `OI-PRIV-109`; restated
//! for `OI-PRIV-118`).
//!
//! It runs in the warranty project, never the fleet's, behind the edge in `infra/warranty/Caddyfile`, which terminates
//! TLS 1.3 (the apps pin its certificate) and logs no address and no request header. It reaches the registry database
//! (`ci/warranty/warranty_registration_schema.sql`) over the local socket with peer authentication, and every rule about
//! what is kept, for how long and what an end removes is the schema's; this service only decides who may ask.
//!
//! **It holds nothing the fleet holds** (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B;
//! `OI-PRIV-118`). A registration names its helmet by `helmetCommitment`, which the owner's app computes from the
//! helmet's ID and a secret kept in the warranty owner's sealed store, and which this service stores as given and
//! cannot open. The serial number is still sent, because NeurOne's sale record proves the purchase by it
//! (`REQ-WARR-12` (g), (h)), and it is passed to the sale record and kept nowhere. No warranty token is sent or kept.
//!
//! | Request | Body (JSON) | Answer |
//! |---------|-------------|--------|
//! | `POST /v1/registrations` | the §A.4a (1) fields | `200 {"result":"registered"}`, or a refusal (`REQ-WARR-12`) |
//! | `POST /v1/registrations/end` | `commitment`, `signature` | `200 {"result":"ended"\|"held"}`, or `403 end_not_verified` (`REQ-WARR-13`) |
//! | `POST /v1/end-links` | `email` | `202 {"result":"sent_if_registered"}`, whatever the email (`REQ-WARR-14`) |
//! | `POST /v1/end-links/follow` | `link` | `200 {"result":"ended"\|"held"}`, or `403 link_not_valid` |
//!
//! A refusal is `{"refusal": <code>}` (with `"field"` for `malformed`): `commitment_registered`, `registration_ended` and
//! `transaction_spent` (409), `market_unsupported`, `no_warranty_term` and `transaction_not_matched` (422), `malformed`
//! (400). **A request that carries only a token
//! gets no answer at all** (`REQ-WARR-15`): the service closes the connection without writing a byte.
//!
//! **Four seams, each failing closed.** [`WarrantyTerms`] gives a model and tier's warranty term; the only one shipped,
//! [`UndefinedTerms`], has none, because no configuration has a term and a mapping yet (`OI-PRIV-110`), so every
//! registration is refused `no_warranty_term` rather than stored with an invented expiry. [`SaleRecord`] is NeurOne's
//! record of each helmet's sale or shipment to an end user, which gives the purchase date and spends the purchase
//! transaction ID that proves the first registration (the rulings on `OI-PRIV-110` Q3′ and Q3″); none is designed, so
//! with no sale record a registration is answered `503` before anything is written. [`Mailer`] sends an end link; none
//! is built, so with no mailer an email-recovery request is answered `503` before any lookup. [`TransferSecrets`]
//! computes the digest of the transfer secret a registration presents from the helmet's previous registration
//! (`REQ-WARR-07` (a)); the construction is the cryptography reviewer's (`OI-EMMC2-02`; `OI-PRIV-118` (2)) and is not
//! written, so the only one shipped, [`UnreviewedTransferSecrets`], has none, and a registration that presents a
//! previous secret is answered `503` before anything is written. A first registration presents none and needs no seam.
//!
//! **No live-token list** (`REQ-WARR-16`, withdrawn): the registry holds no token, so it has none to publish to the
//! fleet ingest. With no list the ingest answers every upload `503` and the phone keeps the record; how the fleet
//! accepts reports only from registered helmets is a blind-signed credential this service is to issue at registration
//! (ruled 2026-12-25, `OI-PRIV-122`; not built).
//!
//! **What it logs:** nothing per request. Counts only.

use neurone_infra_pg::{Pg, PgConfig, PgError};
use neurone_npps_core::warranty_registry as forms;
use serde_json::{json, Map, Value};
use std::fs::File;
use std::io::{Read, Write};
use std::net::{Shutdown, SocketAddr, TcpListener, TcpStream};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::thread;
use std::time::Duration;

const MAX_HEAD: usize = 8 * 1024;
/// The largest request body: a registration is a few hundred bytes, and an address the largest field (UC-275).
pub const MAX_BODY: usize = 16 * 1024;
const TIMEOUT: Duration = Duration::from_secs(30);

/// The tiers the schema accepts (`warranty_registrations.warranty_tier`).
pub const TIERS: [&str; 4] = ["STANDARD", "PREMIUM", "PRO_ENTRY", "PRO_FULL"];

/// A model and tier's warranty term, in months from the original purchase (`OI-SVC-01` C4), never from registration.
pub trait WarrantyTerms: Send + Sync {
    fn months(&self, model: &str, tier: &str) -> Option<u32>;
}

/// The only terms there are: none. Only Home Premium has a written term, and nothing maps a configuration to a tier
/// (`OI-PRIV-110`), so every registration is refused `no_warranty_term`.
pub struct UndefinedTerms;

impl WarrantyTerms for UndefinedTerms {
    fn months(&self, _model: &str, _tier: &str) -> Option<u32> {
        None
    }
}

/// What the sale record answers when a registration claims a purchase transaction ID.
#[derive(Debug, Clone, PartialEq)]
pub enum Claim {
    /// The ID belongs to the serial and was unspent; it is now spent. The purchase date, `YYYY-MM-DD`.
    Date(String),
    /// The ID is not this serial's, or the sale record has no such ID (a sale nobody reported).
    NotMatched,
    /// The ID was this serial's and has already proved a registration: it works once (Q3″ (c)).
    Spent,
    /// The sale record could not be asked.
    Unavailable,
}

/// NeurOne's record of each helmet's sale or shipment to an end user (`NP-FW-EMMC-002` §A.4a (1); the rulings on
/// `OI-PRIV-110` Q3′ and Q3″, 2026-12-10). It holds NeurOne's own sales and shipments and the sales resellers report;
/// every helmet shipped to an end user has a transaction ID, whether or not money changes hands. **It is told the serial
/// and the ID and nothing about who is registering**, and the registry is told only the match and the date, so neither
/// learns the other's person (Q3″ (b)). No sale record is designed.
pub trait SaleRecord: Send + Sync {
    /// Spends `transaction_id` if it is `serial`'s and unspent, and returns the purchase date. Spending at the claim,
    /// not after the registration is stored, means two registrations racing on one ID cannot both succeed.
    fn claim(&self, serial: &str, transaction_id: &str) -> Claim;
    /// Unspends an ID this service claimed for a registration it then did not store. If this fails the ID stays spent,
    /// and the owner registers by the override (`OI-PRIV-111`): an ID never proves two registrations.
    fn release(&self, serial: &str, transaction_id: &str);
}

/// Sends a one-time end link to a registered email (`REQ-WARR-14` (b)). The link is 64 hex digits; the mail's text
/// and the page the link opens (which must post the link on the owner's click, so that a mail scanner fetching it ends
/// nothing) are the sender's, localized when built (`CLAUDE.md` §17). No sender is built.
///
/// The mail names the model, never a serial: the registry holds none (`OI-PRIV-118`).
pub trait Mailer: Send + Sync {
    fn send_end_link(&self, to: &str, model: &str, link_hex: &str) -> Result<(), String>;
}

/// The digest the registry keeps of a helmet's transfer secret `e` (the ruling's `SHA-256(e)`; `REQ-WARR-07` (a)). The
/// registry sees a secret only when a later registration presents it, and keeps only the digest of the new one, which
/// the owner's app sends. Computing it is cryptographic code for `common/npps-core` (`CLAUDE.md` §22), written once the
/// cryptography reviewer has settled the construction (`OI-EMMC2-02`; `OI-PRIV-118` (2)).
pub trait TransferSecrets: Send + Sync {
    /// The digest of a 32-byte transfer secret, or `None` while no construction is settled.
    fn digest(&self, secret: &[u8; 32]) -> Option<[u8; 32]>;
}

/// The only construction there is: none, until the review. A registration that presents a previous transfer secret is
/// answered `503` before anything is written, so no helmet changes hands on an unreviewed digest.
pub struct UnreviewedTransferSecrets;

impl TransferSecrets for UnreviewedTransferSecrets {
    fn digest(&self, _secret: &[u8; 32]) -> Option<[u8; 32]> {
        None
    }
}

/// What the service answers: a status and a JSON body, or nothing at all.
#[derive(Debug, Clone, PartialEq)]
pub enum Answer {
    Json(u16, Value),
    /// No byte is written and the connection is closed (`REQ-WARR-15`).
    Silence,
}

fn refusal(status: u16, code: &str) -> Answer {
    Answer::Json(status, json!({ "refusal": code }))
}

fn malformed(field: &str) -> Answer {
    Answer::Json(400, json!({ "refusal": "malformed", "field": field }))
}

fn result(status: u16, r: &str) -> Answer {
    Answer::Json(status, json!({ "result": r }))
}

#[derive(Default)]
pub struct Counters {
    pub registered: AtomicU64,
    pub ended: AtomicU64,
    pub refused: AtomicU64,
    pub links_sent: AtomicU64,
    pub silent: AtomicU64,
    pub failed: AtomicU64,
}

pub struct Registry {
    pg: PgConfig,
    conn: Mutex<Option<Pg>>,
    terms: Box<dyn WarrantyTerms>,
    sales: Option<Box<dyn SaleRecord>>,
    mailer: Option<Box<dyn Mailer>>,
    transfers: Box<dyn TransferSecrets>,
    pub counters: Counters,
}

// ── Field checks ────────────────────────────────────────────────────────────────────────────────────────────────────

fn is_hex(s: &str, len: usize) -> bool {
    s.len() == len && s.bytes().all(|b| b.is_ascii_digit() || (b'a'..=b'f').contains(&b))
}

fn unhex(s: &str) -> Vec<u8> {
    (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap_or(0)).collect()
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// Printable text of 1 to `max` characters with no control character and not only space.
fn text_ok(s: &str, max: usize) -> bool {
    let n = s.chars().count();
    n >= 1 && n <= max && !s.trim().is_empty() && !s.chars().any(char::is_control)
}

/// An identifier (serial, model): 1 to `max` printable ASCII characters, no space.
fn ident_ok(s: &str, max: usize) -> bool {
    !s.is_empty() && s.len() <= max && s.bytes().all(|b| b.is_ascii_graphic())
}

/// An address of the form `local@domain`: one `@`, both sides present, no space or control character, at most 254.
pub fn email_ok(s: &str) -> bool {
    let s = s.trim();
    let mut parts = s.split('@');
    let (Some(local), Some(domain), None) = (parts.next(), parts.next(), parts.next()) else { return false };
    s.len() <= 254 && !local.is_empty() && domain.contains('.') && !domain.starts_with('.') && !domain.ends_with('.')
        && s.chars().all(|c| !c.is_whitespace() && !c.is_control())
}

/// `YYYY-MM-DD` in form; the database checks it is a real day.
fn date_ok(s: &str) -> bool {
    s.len() == 10 && s.bytes().enumerate().all(|(i, b)| if i == 4 || i == 7 { b == b'-' } else { b.is_ascii_digit() })
}

/// The first column of the first row, or `None` when the query returns no row (`Pg::value` treats that as an error).
fn first(c: &mut Pg, sql: &str, params: &[Option<&str>]) -> Result<Option<String>, PgError> {
    Ok(c.query(sql, params)?.into_iter().next().and_then(|r| r.into_iter().next()).flatten())
}

fn str_field<'a>(o: &'a Map<String, Value>, k: &str) -> Result<Option<&'a str>, ()> {
    match o.get(k) {
        None | Some(Value::Null) => Ok(None),
        Some(Value::String(s)) => Ok(Some(s)),
        _ => Err(()),
    }
}

/// A body with no field outside `allowed`; the first unknown field is named.
fn only(o: &Map<String, Value>, allowed: &[&str]) -> Result<(), Answer> {
    match o.keys().find(|k| !allowed.contains(&k.as_str())) {
        Some(k) => Err(malformed(k)),
        None => Ok(()),
    }
}

/// A registration as the §A.4a (1) call carries it, checked.
struct Registration<'a> {
    /// `c`, 64 hex digits: stored as given (`OI-PRIV-118`).
    commitment: &'a str,
    /// The digest of the helmet's new transfer secret, from the owner's app: stored as given.
    transfer_digest: &'a str,
    /// The secret of the helmet's previous registration, when the helmet had one: its digest marks that one transferred.
    prior_secret: Option<&'a str>,
    /// Passed to the sale record and kept nowhere (`REQ-WARR-12` (h)).
    serial: &'a str,
    model: &'a str,
    tier: &'a str,
    name: &'a str,
    email: String,
    address: Option<&'a str>,
    market: &'a str,
    transaction_id: &'a str,
    retailer: Option<&'a str>,
    support_contact: bool,
    owner_key: &'a str,
}

const REGISTRATION_FIELDS: [&str; 14] = [
    "helmetCommitment", "transferDigest", "priorTransferSecret", "serial", "model", "tier", "name", "email", "address", "market",
    "transactionId", "retailer", "supportContact", "ownerPublicKey",
];

fn registration(o: &Map<String, Value>) -> Result<Registration<'_>, Answer> {
    only(o, &REGISTRATION_FIELDS)?;
    let req = |k: &'static str, ok: &dyn Fn(&str) -> bool| -> Result<&str, Answer> {
        match str_field(o, k) {
            Ok(Some(s)) if ok(s) => Ok(s),
            _ => Err(malformed(k)),
        }
    };
    let opt = |k: &'static str, ok: &dyn Fn(&str) -> bool| -> Result<Option<&str>, Answer> {
        match str_field(o, k) {
            Ok(None) => Ok(None),
            Ok(Some(s)) if ok(s) => Ok(Some(s)),
            _ => Err(malformed(k)),
        }
    };
    let commitment = req("helmetCommitment", &|s| is_hex(s, 64))?;
    let transfer_digest = req("transferDigest", &|s| is_hex(s, 64))?;
    let prior_secret = opt("priorTransferSecret", &|s| is_hex(s, 64))?;
    let serial = req("serial", &|s| ident_ok(s, 32))?;
    let model = req("model", &|s| ident_ok(s, 32))?;
    let tier = req("tier", &|s| TIERS.contains(&s))?;
    let name = req("name", &|s| text_ok(s, 128))?;
    let email = req("email", &email_ok)?.trim().to_string();
    // The address is optional (§A.4a (1)); its bound is the body's.
    let address = opt("address", &|s| text_ok(s, MAX_BODY))?;
    let market = req("market", &|s| s.len() == 2 && s.bytes().all(|b| b.is_ascii_uppercase()))?;
    // The purchase transaction ID on the receipt or the shipping documents (§A.4a (1)). Its form is the sale record's,
    // which is not designed; its bound is the body's. The owner gives no purchase date: a `purchaseDate` is an unknown
    // field.
    let transaction_id = req("transactionId", &|s| text_ok(s, MAX_BODY))?;
    let retailer = opt("retailer", &|s| text_ok(s, 128))?;
    // Unticked by default (REQ-WARR-01): absent is no.
    let support_contact = match o.get("supportContact") {
        None | Some(Value::Null) => false,
        Some(Value::Bool(b)) => *b,
        _ => return Err(malformed("supportContact")),
    };
    let owner_key = req("ownerPublicKey", &|s| is_hex(s, 64) && forms::is_owner_key(&unhex(s)))?;
    Ok(Registration { commitment, transfer_digest, prior_secret, serial, model, tier, name, email, address, market, transaction_id, retailer, support_contact, owner_key })
}

// ── The token-only rule (REQ-WARR-15) ───────────────────────────────────────────────────────────────────────────────

/// Whether a body is a bare token: 64 hex digits (either case, quoted or not, with surrounding space) or 32 raw bytes
/// that are not a JSON object.
pub fn is_bare_token(body: &[u8]) -> bool {
    if body.len() == forms::TOKEN_LEN && !body.starts_with(b"{") {
        return true;
    }
    let Ok(text) = std::str::from_utf8(body) else { return false };
    let t = text.trim();
    let t = t.strip_prefix('"').and_then(|t| t.strip_suffix('"')).unwrap_or(t).trim();
    t.len() == 64 && t.bytes().all(|b| b.is_ascii_hexdigit())
}

/// Whether a parsed body carries a token and nothing else.
pub fn is_token_only(o: &Map<String, Value>) -> bool {
    !o.is_empty() && o.keys().all(|k| k == "token")
}

// ── The service ─────────────────────────────────────────────────────────────────────────────────────────────────────

impl Registry {
    /// Connects once to check the database is reachable. `sales` and `mailer` may be absent: then a registration and
    /// email recovery are answered `503`.
    pub fn start(
        pg: PgConfig,
        terms: Box<dyn WarrantyTerms>,
        sales: Option<Box<dyn SaleRecord>>,
        mailer: Option<Box<dyn Mailer>>,
        transfers: Box<dyn TransferSecrets>,
    ) -> Result<Registry, String> {
        let c = Pg::connect(&pg).map_err(|e| e.to_string())?;
        Ok(Registry { pg, conn: Mutex::new(Some(c)), terms, sales, mailer, transfers, counters: Counters::default() })
    }

    /// Runs `f` on the connection, reconnecting first if it broke. An error from the database is a `503`.
    fn with_db<T>(&self, f: impl FnOnce(&mut Pg) -> Result<T, PgError>) -> Result<T, PgError> {
        let mut guard = self.conn.lock().unwrap();
        if guard.as_ref().map_or(true, Pg::is_broken) {
            *guard = Some(Pg::connect(&self.pg)?);
        }
        f(guard.as_mut().unwrap())
    }

    fn unavailable(&self) -> Answer {
        self.counters.failed.fetch_add(1, Ordering::Relaxed);
        refusal(503, "unavailable")
    }

    fn refused(&self, a: Answer) -> Answer {
        self.counters.refused.fetch_add(1, Ordering::Relaxed);
        a
    }

    /// `POST /v1/registrations` (`REQ-WARR-12`).
    pub fn register(&self, o: &Map<String, Value>) -> Answer {
        let r = match registration(o) {
            Ok(r) => r,
            Err(a) => return self.refused(a),
        };
        // No sale record, no purchase date and no proof of the owner: nothing is written (REQ-WARR-12 (g)).
        let Some(sales) = self.sales.as_ref() else { return self.unavailable() };
        // A previous transfer secret with no settled construction: nothing is written (REQ-WARR-07 (a); OI-EMMC2-02).
        let prior = match r.prior_secret {
            None => None,
            Some(h) => match self.transfers.digest(&unhex(h).try_into().unwrap_or([0; 32])) {
                Some(d) => Some(format!("\\x{}", hex(&d))),
                None => return self.unavailable(),
            },
        };
        let commitment = format!("\\x{}", r.commitment);
        let transfer_digest = format!("\\x{}", r.transfer_digest);
        // Whether this request spent its ID at the sale record, so a registration not stored gives it back.
        let mut claimed = false;
        // Checked inside the transaction that inserts, so the answer is about the row as it was written.
        let outcome = self.with_db(|c| {
            c.exec("BEGIN", &[])?;
            let inner = (|| -> Result<Answer, PgError> {
                let state = first(c, "SELECT (ended_on IS NOT NULL)::text FROM warranty_registrations WHERE helmet_commitment = $1::bytea", &[Some(&commitment)])?;
                match state.as_deref() {
                    Some("true") => return Ok(refusal(409, "registration_ended")),
                    Some(_) => return Ok(refusal(409, "commitment_registered")),
                    None => {}
                }
                if first(c, "SELECT 1 FROM warranty_retention_policy WHERE market = $1", &[Some(r.market)])?.is_none() {
                    return Ok(refusal(422, "market_unsupported"));
                }
                let Some(months) = self.terms.months(r.model, r.tier) else { return Ok(refusal(422, "no_warranty_term")) };
                // The ID is claimed last, so a registration refused for any other reason leaves it unspent.
                let date = match sales.claim(r.serial, r.transaction_id) {
                    Claim::Date(d) => {
                        claimed = true;
                        d
                    }
                    Claim::NotMatched => return Ok(refusal(422, "transaction_not_matched")),
                    Claim::Spent => return Ok(refusal(409, "transaction_spent")),
                    Claim::Unavailable => return Ok(refusal(503, "unavailable")),
                };
                // A date the sale record gives is checked as the owner's once was: a real day, not in the future. One
                // that fails is the sale record's fault, not the owner's, so it is unavailable, not malformed.
                if !date_ok(&date) {
                    return Ok(refusal(503, "unavailable"));
                }
                match c.value("SELECT ($1::date > CURRENT_DATE)::text", &[Some(&date)]) {
                    Ok(Some(f)) if f == "false" => {}
                    Ok(_) => return Ok(refusal(503, "unavailable")),
                    Err(e) if e.code.starts_with("22") => return Ok(refusal(503, "unavailable")),
                    Err(e) => return Err(e),
                }
                let months = months.to_string();
                let contact = if r.support_contact { "true" } else { "false" };
                let key = format!("\\x{}", r.owner_key);
                // The purchase date is stored; the transaction ID and the serial are not (Q3″ (b); OI-PRIV-118).
                c.exec(
                    "INSERT INTO warranty_registrations (helmet_commitment, transfer_digest, device_model, warranty_tier, registered_name, \
                     registered_email, registered_address, owner_public_key, market, purchase_date, purchase_retailer, \
                     support_contact_ok, warranty_expires) \
                     VALUES ($1::bytea, $2::bytea, $3, $4, $5, $6, $7, $8::bytea, $9, $10::date, $11, $12::boolean, \
                     ($10::date + make_interval(months => $13::int))::date)",
                    &[
                        Some(&commitment), Some(&transfer_digest), Some(r.model), Some(r.tier), Some(r.name), Some(&r.email), r.address,
                        Some(&key), Some(r.market), Some(&date), r.retailer, Some(contact), Some(&months),
                    ],
                )?;
                // The helmet's previous registration, if its secret names one, is transferred in the same transaction
                // (REQ-WARR-07 (a)). Whether one was marked is not answered: the registration stands either way.
                if let Some(d) = prior.as_deref() {
                    c.exec("SELECT np_warranty_transfer($1::bytea)", &[Some(d)])?;
                }
                Ok(result(200, "registered"))
            })();
            match inner {
                Ok(a @ Answer::Json(200, _)) => {
                    c.exec("COMMIT", &[])?;
                    Ok(a)
                }
                Ok(a) => {
                    c.exec("ROLLBACK", &[])?;
                    Ok(a)
                }
                Err(e) => {
                    let _ = c.exec("ROLLBACK", &[]);
                    // A row written between the check and the insert (two phones at once), or a transfer digest already
                    // held, is refused by the database.
                    match e.code.as_str() {
                        "23505" => Ok(refusal(409, "commitment_registered")),
                        "23503" => Ok(refusal(422, "market_unsupported")),
                        c if c.starts_with("22") || c == "23514" || c == "23502" => Ok(malformed("registration")),
                        _ => Err(e),
                    }
                }
            }
        });
        let stored = matches!(outcome, Ok(Answer::Json(200, _)));
        if claimed && !stored {
            sales.release(r.serial, r.transaction_id);
        }
        match outcome {
            Ok(a @ Answer::Json(200, _)) => {
                self.counters.registered.fetch_add(1, Ordering::Relaxed);
                a
            }
            Ok(Answer::Json(503, _)) | Err(_) => self.unavailable(),
            Ok(a) => self.refused(a),
        }
    }

    /// `POST /v1/registrations/end` (`REQ-WARR-13`). The owner signs the registration's commitment with the
    /// `NP-WARRANTY-END-V1` form, which signs 32 bytes; since `OI-PRIV-118` they are the commitment, not a token.
    pub fn end(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["commitment", "signature"]) {
            return self.refused(a);
        }
        let (Ok(Some(t)), Ok(Some(s))) = (str_field(o, "commitment"), str_field(o, "signature")) else {
            return self.refused(malformed(if matches!(str_field(o, "commitment"), Ok(Some(_))) { "signature" } else { "commitment" }));
        };
        if !is_hex(t, 64) {
            return self.refused(malformed("commitment"));
        }
        if !is_hex(s, 128) {
            return self.refused(malformed("signature"));
        }
        let commitment = format!("\\x{t}");
        let signature = unhex(s);
        let receipt = forms::end_receipt(&signature);
        let outcome = self.with_db(|c| {
            let row = c.query(
                "SELECT encode(owner_public_key, 'hex'), encode(end_receipt, 'hex') FROM warranty_registrations WHERE helmet_commitment = $1::bytea",
                &[Some(&commitment)],
            )?;
            let (key, kept) = match row.into_iter().next() {
                Some(mut r) => (r.remove(0), r.remove(0)),
                None => (None, None),
            };
            if let Some(k) = key {
                if forms::verify_end(&unhex(&k), &unhex(t), &signature) {
                    let r = c.value("SELECT np_warranty_end_signed($1::bytea, $2::bytea)", &[Some(&commitment), Some(&format!("\\x{}", hex(&receipt)))])?;
                    return Ok(Some(r.unwrap_or_default()));
                }
            }
            // The key went with the identity: the same signed end, resent after a lost answer, is recognised by its receipt.
            if kept.as_deref() == Some(hex(&receipt).as_str()) {
                return Ok(Some("ended".to_string()));
            }
            Ok(None)
        });
        match outcome {
            Ok(Some(r)) => {
                self.counters.ended.fetch_add(1, Ordering::Relaxed);
                result(200, &r)
            }
            // One answer whatever the cause: no registration under the commitment, no key, or a signature that does not verify.
            Ok(None) => self.refused(refusal(403, "end_not_verified")),
            Err(_) => self.unavailable(),
        }
    }

    /// `POST /v1/end-links` (`REQ-WARR-14` (a), (b)). The answer does not depend on whether the email is registered.
    pub fn request_link(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["email"]) {
            return self.refused(a);
        }
        let email = match str_field(o, "email") {
            Ok(Some(e)) if email_ok(e) => e.trim().to_string(),
            _ => return self.refused(malformed("email")),
        };
        let Some(mailer) = self.mailer.as_ref() else { return self.unavailable() };
        let candidates = match self.with_db(|c| c.query("SELECT registration_id::text, device_model FROM np_warranty_end_link_candidates($1)", &[Some(&email)])) {
            Ok(rows) => rows,
            Err(_) => return self.unavailable(),
        };
        for row in candidates {
            let (Some(id), Some(model)) = (row[0].clone(), row[1].clone()) else { continue };
            let link = random(32);
            let digest = format!("\\x{}", hex(&forms::link_digest(&link)));
            let put = self.with_db(|c| c.value("SELECT np_warranty_end_link_put($1::bigint, $2::bytea)::text", &[Some(&id), Some(&digest)]));
            if put.ok().flatten().as_deref() != Some("true") {
                continue;
            }
            if mailer.send_end_link(&email, &model, &hex(&link)).is_ok() {
                self.counters.links_sent.fetch_add(1, Ordering::Relaxed);
            } else {
                // Unsent, so unusable: removed, so the owner may ask again at once.
                self.counters.failed.fetch_add(1, Ordering::Relaxed);
                let _ = self.with_db(|c| c.exec("DELETE FROM warranty_end_links WHERE link_digest = $1::bytea", &[Some(&digest)]));
            }
        }
        result(202, "sent_if_registered")
    }

    /// `POST /v1/end-links/follow` (`REQ-WARR-14` (d)).
    pub fn follow_link(&self, o: &Map<String, Value>) -> Answer {
        if let Err(a) = only(o, &["link"]) {
            return self.refused(a);
        }
        let link = match str_field(o, "link") {
            Ok(Some(l)) if is_hex(l, 64) => unhex(l),
            _ => return self.refused(malformed("link")),
        };
        let digest = format!("\\x{}", hex(&forms::link_digest(&link)));
        match self.with_db(|c| c.value("SELECT np_warranty_end_link_follow($1::bytea)", &[Some(&digest)])) {
            Ok(Some(r)) => {
                self.counters.ended.fetch_add(1, Ordering::Relaxed);
                result(200, &r)
            }
            Ok(None) => self.refused(refusal(403, "link_not_valid")),
            Err(_) => self.unavailable(),
        }
    }

    /// One request, as the HTTP layer hands it over: the route, whether the fleet's token header came with it, the
    /// content type and the body.
    pub fn answer(&self, method: &str, path: &str, token_header: bool, content_type: Option<&str>, body: &[u8]) -> Answer {
        // A token alone, in the fleet's header or as the whole body, is never answered (REQ-WARR-15).
        // Whatever the route or the content type: a token alone is never answered (REQ-WARR-15).
        let parsed = serde_json::from_slice::<Value>(body).ok();
        let token_only_object = matches!(&parsed, Some(Value::Object(o)) if is_token_only(o));
        if token_header || is_bare_token(body) || token_only_object {
            self.counters.silent.fetch_add(1, Ordering::Relaxed);
            return Answer::Silence;
        }
        let route = match (method, path) {
            ("GET", "/healthz") => return result(200, "ok"),
            ("POST", "/v1/registrations") => 0,
            ("POST", "/v1/registrations/end") => 1,
            ("POST", "/v1/end-links") => 2,
            ("POST", "/v1/end-links/follow") => 3,
            (_, "/v1/registrations" | "/v1/registrations/end" | "/v1/end-links" | "/v1/end-links/follow" | "/healthz") => {
                return refusal(405, "method")
            }
            _ => return refusal(404, "not_found"),
        };
        let json_type = content_type.map(|t| t.split(';').next().unwrap_or("").trim().eq_ignore_ascii_case("application/json"));
        if json_type != Some(true) {
            return self.refused(refusal(415, "content_type"));
        }
        let Some(Value::Object(o)) = parsed else { return self.refused(malformed("body")) };
        match route {
            0 => self.register(&o),
            1 => self.end(&o),
            2 => self.request_link(&o),
            _ => self.follow_link(&o),
        }
    }
}

/// Bytes from the system's random source: a link.
pub fn random(count: usize) -> Vec<u8> {
    let mut b = vec![0u8; count];
    File::open("/dev/urandom").and_then(|mut f| f.read_exact(&mut b)).expect("the system random source is unreadable");
    b
}

// ── HTTP ────────────────────────────────────────────────────────────────────────────────────────────────────────────

struct Request {
    method: String,
    path: String,
    token_header: bool,
    content_type: Option<String>,
    body: Vec<u8>,
}

fn read_request(stream: &mut TcpStream) -> Result<Request, u16> {
    let mut buf = Vec::new();
    let mut chunk = [0u8; 4096];
    let end = loop {
        if let Some(i) = buf.windows(4).position(|w| w == b"\r\n\r\n") {
            break i;
        }
        if buf.len() > MAX_HEAD {
            return Err(431);
        }
        match stream.read(&mut chunk) {
            Ok(0) | Err(_) => return Err(400),
            Ok(n) => buf.extend_from_slice(&chunk[..n]),
        }
    };
    let head = std::str::from_utf8(&buf[..end]).map_err(|_| 400u16)?;
    let mut lines = head.split("\r\n");
    let mut first = lines.next().unwrap_or("").split(' ');
    let (method, path) = (first.next().unwrap_or("").to_string(), first.next().unwrap_or("").to_string());
    let (mut token_header, mut content_type, mut length) = (false, None, None);
    for l in lines {
        let Some((k, v)) = l.split_once(':') else { return Err(400) };
        match k.trim().to_ascii_lowercase().as_str() {
            "x-np-device-token" => token_header = true,
            "content-type" => content_type = Some(v.trim().to_string()),
            "content-length" => length = Some(v.trim().parse::<usize>().map_err(|_| 400u16)?),
            "transfer-encoding" => return Err(411),
            _ => {}
        }
    }
    let want = length.unwrap_or(0);
    if want > MAX_BODY {
        return Err(413);
    }
    let mut body = buf[end + 4..].to_vec();
    while body.len() < want {
        match stream.read(&mut chunk) {
            Ok(0) | Err(_) => return Err(400),
            Ok(n) => body.extend_from_slice(&chunk[..n]),
        }
    }
    body.truncate(want);
    Ok(Request { method, path, token_header, content_type, body })
}

fn reply(stream: &mut TcpStream, status: u16, body: &[u8]) {
    let reason = match status {
        200 => "OK",
        202 => "Accepted",
        400 => "Bad Request",
        403 => "Forbidden",
        404 => "Not Found",
        405 => "Method Not Allowed",
        409 => "Conflict",
        411 => "Length Required",
        413 => "Payload Too Large",
        415 => "Unsupported Media Type",
        422 => "Unprocessable Content",
        431 => "Request Header Fields Too Large",
        503 => "Service Unavailable",
        _ => "Error",
    };
    let head = format!(
        "HTTP/1.1 {status} {reason}\r\nContent-Type: application/json\r\nContent-Length: {}\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
        body.len()
    );
    let _ = stream.write_all(head.as_bytes()).and_then(|_| stream.write_all(body));
}

fn handle(mut stream: TcpStream, registry: &Registry) {
    let _ = stream.set_read_timeout(Some(TIMEOUT));
    let _ = stream.set_write_timeout(Some(TIMEOUT));
    let answer = match read_request(&mut stream) {
        Ok(r) => registry.answer(&r.method, &r.path, r.token_header, r.content_type.as_deref(), &r.body),
        Err(code) => Answer::Json(code, json!({ "refusal": "request" })),
    };
    match answer {
        Answer::Json(status, body) => reply(&mut stream, status, body.to_string().as_bytes()),
        Answer::Silence => {
            let _ = stream.shutdown(Shutdown::Both);
        }
    }
}

/// Binds and serves on a thread per connection. Returns the bound address (for port 0).
pub fn serve(listen: &str, registry: Arc<Registry>) -> std::io::Result<SocketAddr> {
    let listener = TcpListener::bind(listen)?;
    let addr = listener.local_addr()?;
    thread::spawn(move || {
        for stream in listener.incoming().flatten() {
            let r = registry.clone();
            thread::spawn(move || handle(stream, &r));
        }
    });
    Ok(addr)
}

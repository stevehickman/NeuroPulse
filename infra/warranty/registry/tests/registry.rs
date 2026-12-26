//! The warranty registry service against a real PostgreSQL loaded with `ci/warranty/warranty_registration_schema.sql`
//! (`REQ-WARR-07` (a), `REQ-WARR-12` to `REQ-WARR-15`; `OI-PRIV-109`, `OI-PRIV-118`).
//!
//! Each test starts its own throwaway cluster from the PostgreSQL binaries on PATH or under
//! `/usr/lib/postgresql/<v>/bin`, listening on a Unix socket in its own directory only, as the fleet ingest's tests do.
//! `initdb` refuses to run as root, so as root the server runs as the `postgres` user. One market's periods are a test
//! fixture (the shipped schema has none, `OI-PRIV-85`), and the warranty term and the sale record are test fixtures too
//! (`OI-PRIV-110`), as is the transfer-secret digest, whose construction waits on the cryptography reviewer
//! (`OI-EMMC2-02`): the fixture here is a byte map, not a hash, because the service only passes on what it computes.

use neurone_infra_pg::{Pg, PgConfig};
use neurone_npps_core::warranty_registry::{public_key, sign_end};
use neurone_warranty_registry::{
    serve, Answer, Claim, Mailer, Registry, SaleRecord, TransferSecrets, UndefinedTerms, UnreviewedTransferSecrets, WarrantyTerms,
};
use serde_json::{json, Map, Value};
use std::io::{Read, Write};
use std::net::TcpStream;
use std::path::PathBuf;
use std::process::Command;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};

const ROOT: &str = concat!(env!("CARGO_MANIFEST_DIR"), "/../../..");

fn bin(name: &str) -> PathBuf {
    if let Some(p) = std::env::var_os("PATH").and_then(|path| std::env::split_paths(&path).map(|d| d.join(name)).find(|p| p.exists())) {
        return p;
    }
    let mut versions: Vec<PathBuf> = std::fs::read_dir("/usr/lib/postgresql").expect("no PostgreSQL installed").flatten().map(|e| e.path()).collect();
    versions.sort();
    versions.last().map(|v| v.join("bin").join(name)).filter(|p| p.exists()).unwrap_or_else(|| panic!("{name} not found"))
}

fn is_root() -> bool {
    Command::new("id").arg("-u").output().map(|o| String::from_utf8_lossy(&o.stdout).trim() == "0").unwrap_or(false)
}

static NEXT: AtomicUsize = AtomicUsize::new(0);

struct Cluster {
    dir: PathBuf,
    root: bool,
}

impl Cluster {
    fn run(&self, program: PathBuf, args: &[&str]) -> std::process::Output {
        let mut cmd = if self.root {
            let mut c = Command::new("runuser");
            c.args(["-u", "postgres", "--"]).arg(&program);
            c
        } else {
            Command::new(&program)
        };
        cmd.args(args).env("LC_ALL", "C").env("LANG", "C").output().expect("could not run a PostgreSQL binary")
    }

    fn start() -> Cluster {
        let dir = std::env::temp_dir().join(format!("np-registry-{}-{}", std::process::id(), NEXT.fetch_add(1, Ordering::SeqCst)));
        let _ = std::fs::remove_dir_all(&dir);
        std::fs::create_dir_all(&dir).unwrap();
        let root = is_root();
        if root {
            assert!(Command::new("chown").args(["postgres", dir.to_str().unwrap()]).status().unwrap().success());
        }
        let c = Cluster { dir, root };
        let data = format!("{}/data", c.dir.display());
        let out = c.run(bin("initdb"), &["-D", &data, "-U", "np", "--auth=trust"]);
        assert!(out.status.success(), "initdb: {}", String::from_utf8_lossy(&out.stderr));
        let mut f = std::fs::OpenOptions::new().append(true).open(format!("{data}/postgresql.conf")).unwrap();
        writeln!(f, "\nlisten_addresses = ''\nunix_socket_directories = '{}'", c.dir.display()).unwrap();
        let out = c.run(bin("pg_ctl"), &["-D", &data, "-l", &format!("{}/pg.log", c.dir.display()), "-w", "start"]);
        assert!(out.status.success(), "pg_ctl start: {}", String::from_utf8_lossy(&out.stderr));
        let out = Command::new(bin("createdb")).args(["-h", c.sock(), "-U", "np", "warranty"]).output().unwrap();
        assert!(out.status.success(), "createdb: {}", String::from_utf8_lossy(&out.stderr));
        let path = format!("{ROOT}/ci/warranty/warranty_registration_schema.sql");
        let out = Command::new(bin("psql")).args(["-h", c.sock(), "-U", "np", "-d", "warranty", "-X", "-q", "-v", "ON_ERROR_STOP=1", "-f", &path]).output().unwrap();
        assert!(out.status.success(), "{path}: {}", String::from_utf8_lossy(&out.stderr));
        c.sql()
            .exec(
                "INSERT INTO warranty_retention_policy (market, registration_months_after_expiry, note_days_after_resolution, \
                 registration_period_source, note_period_source, contact_floor_source, confirmed_by, confirmed_on) \
                 VALUES ('GB', 24, 30, 'test fixture', 'test fixture', 'test fixture: none', 'test fixture counsel', '2026-12-01')",
                &[],
            )
            .unwrap();
        c
    }

    fn sock(&self) -> &str {
        self.dir.to_str().unwrap()
    }

    fn config(&self) -> PgConfig {
        PgConfig { host: self.sock().into(), port: 5432, user: "np".into(), dbname: "warranty".into() }
    }

    fn sql(&self) -> Pg {
        Pg::connect(&self.config()).expect("connect")
    }

    fn one(&self, q: &str, p: &[Option<&str>]) -> Option<String> {
        self.sql().query(q, p).unwrap().into_iter().next().and_then(|r| r.into_iter().next()).flatten()
    }
}

impl Drop for Cluster {
    fn drop(&mut self) {
        self.run(bin("pg_ctl"), &["-D", &format!("{}/data", self.dir.display()), "-m", "immediate", "stop"]);
        let _ = std::fs::remove_dir_all(&self.dir);
    }
}

/// A test term: every model and tier has a two-year warranty. The real terms are `OI-PRIV-110`'s.
struct TwoYears;
impl WarrantyTerms for TwoYears {
    fn months(&self, _model: &str, _tier: &str) -> Option<u32> {
        Some(24)
    }
}

/// A mail sender that keeps what it was asked to send, and can be told to fail.
#[derive(Default)]
struct Outbox {
    sent: Mutex<Vec<(String, String, String)>>,
    fail: Mutex<bool>,
}
struct OutboxMailer(Arc<Outbox>);
impl Mailer for OutboxMailer {
    fn send_end_link(&self, to: &str, model: &str, link_hex: &str) -> Result<(), String> {
        if *self.0.fail.lock().unwrap() {
            return Err("the test mailer is failing".into());
        }
        self.0.sent.lock().unwrap().push((to.into(), model.into(), link_hex.into()));
        Ok(())
    }
}

/// A test sale record. An ID `<anything>@<serial>` is that serial's, sold on 2026-11-01, except `FUTURE@<serial>`,
/// which gives a day in the future, and `DOWN@<serial>`, which cannot be asked; any other ID is no sale it holds. It
/// keeps the IDs spent and everything it was told.
#[derive(Default)]
struct Ledger {
    spent: Mutex<Vec<String>>,
    told: Mutex<Vec<(String, String)>>,
}
struct LedgerSales(Arc<Ledger>);
impl SaleRecord for LedgerSales {
    fn claim(&self, serial: &str, transaction_id: &str) -> Claim {
        self.0.told.lock().unwrap().push((serial.into(), transaction_id.into()));
        let Some((kind, of)) = transaction_id.split_once('@') else { return Claim::NotMatched };
        if of != serial {
            return Claim::NotMatched;
        }
        if kind == "DOWN" {
            return Claim::Unavailable;
        }
        let mut spent = self.0.spent.lock().unwrap();
        if spent.iter().any(|x| x == transaction_id) {
            return Claim::Spent;
        }
        spent.push(transaction_id.into());
        Claim::Date(if kind == "FUTURE" { "2999-01-01".into() } else { "2026-11-01".into() })
    }
    fn release(&self, _serial: &str, transaction_id: &str) {
        self.0.spent.lock().unwrap().retain(|x| x != transaction_id);
    }
}

/// A test digest for transfer secrets: each byte plus 0x40, so `secret(n)` maps to `digest(n)`. A stand-in, not a hash:
/// the construction is the reviewer's (`OI-EMMC2-02`), and the service only passes the digest on.
struct ByteMap;
impl TransferSecrets for ByteMap {
    fn digest(&self, secret: &[u8; 32]) -> Option<[u8; 32]> {
        Some(secret.map(|b| b.wrapping_add(0x40)))
    }
}

fn registry_with(c: &Cluster) -> (Registry, Arc<Outbox>, Arc<Ledger>) {
    let outbox = Arc::new(Outbox::default());
    let ledger = Arc::new(Ledger::default());
    let r = Registry::start(
        c.config(),
        Box::new(TwoYears),
        Some(Box::new(LedgerSales(ledger.clone()))),
        Some(Box::new(OutboxMailer(outbox.clone()))),
        Box::new(ByteMap),
    )
    .unwrap();
    (r, outbox, ledger)
}

fn registry(c: &Cluster) -> (Registry, Arc<Outbox>) {
    let (r, outbox, _) = registry_with(c);
    (r, outbox)
}

/// Registration n's helmet commitment: 32 bytes the app computes and the registry stores as given.
fn commitment(n: u8) -> [u8; 32] {
    [n; 32]
}

/// The transfer secret the helmet keeps for registration n, and its digest under the test map.
fn secret(n: u8) -> [u8; 32] {
    [0x40 + n; 32]
}

fn digest(n: u8) -> [u8; 32] {
    [0x80 + n; 32]
}

/// A 32-byte value as the fleet's token: what a token-only request carries (`REQ-WARR-15`).
fn token(n: u8) -> [u8; 32] {
    [n; 32]
}

fn com_param(n: u8) -> String {
    format!("\\x{}", hex(&commitment(n)))
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn owner_seed(n: u8) -> [u8; 32] {
    [0x10 + n; 32]
}

fn body(n: u8, serial: &str) -> Map<String, Value> {
    let v = json!({
        "helmetCommitment": hex(&commitment(n)), "transferDigest": hex(&digest(n)), "serial": serial, "model": "NP-T1-HOME-STD", "tier": "STANDARD", "name": "A. Owner",
        "email": format!("owner{n}@example.invalid"), "address": "1 Street", "market": "GB", "transactionId": format!("TX{n}@{serial}"),
        "retailer": "A shop", "supportContact": false, "ownerPublicKey": hex(&public_key(&owner_seed(n))),
    });
    v.as_object().unwrap().clone()
}

fn with(mut o: Map<String, Value>, k: &str, v: Value) -> Map<String, Value> {
    if v.is_null() {
        o.remove(k);
    } else {
        o.insert(k.into(), v);
    }
    o
}

fn refusal(a: &Answer) -> (u16, String) {
    match a {
        Answer::Json(s, v) => (*s, v["refusal"].as_str().unwrap_or("").to_string()),
        Answer::Silence => (0, "silence".into()),
    }
}

fn end_body(n: u8, seed: [u8; 32]) -> Map<String, Value> {
    json!({ "commitment": hex(&commitment(n)), "signature": hex(&sign_end(&seed, &commitment(n))) }).as_object().unwrap().clone()
}

fn identity(c: &Cluster, n: u8) -> String {
    c.one(
        "SELECT coalesce(registered_name, '-') || coalesce(registered_email, '-') || coalesce(encode(owner_public_key, 'hex'), '-') \
         FROM warranty_registrations WHERE helmet_commitment = $1::bytea",
        &[Some(&com_param(n))],
    )
    .unwrap()
}

// @verifies REQ-WARR-12#a
#[test]
fn a_registration_is_stored_with_its_key_and_computed_expiry_and_answered_registered() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    assert_eq!(r.register(&body(1, "SN-1")), Answer::Json(200, json!({ "result": "registered" })));
    let row = c
        .one(
            "SELECT encode(helmet_commitment, 'hex') || '|' || encode(transfer_digest, 'hex') || '|' || warranty_expires || '|' \
             || support_contact_ok || '|' || encode(owner_public_key, 'hex') FROM warranty_registrations",
            &[],
        )
        .unwrap();
    assert_eq!(
        row,
        format!("{}|{}|2028-11-01|false|{}", hex(&commitment(1)), hex(&digest(1)), hex(&public_key(&owner_seed(1)))),
        "the commitment and digest as sent, and the sale record's purchase date plus the term"
    );
    assert_eq!(c.one("SELECT purchase_date::text FROM warranty_registrations", &[]).as_deref(), Some("2026-11-01"));
    // Contact is opt-in: an absent choice is no; a ticked one is kept.
    r.register(&with(body(2, "SN-2"), "supportContact", Value::Bool(true)));
    assert_eq!(
        c.one("SELECT support_contact_ok::text FROM warranty_registrations WHERE helmet_commitment = $1::bytea", &[Some(&com_param(2))]).as_deref(),
        Some("true")
    );
}

// @verifies REQ-WARR-12#b,c,d
#[test]
fn a_registration_is_refused_for_a_registered_or_ended_commitment_or_a_market_with_no_period() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    r.register(&body(1, "SN-1"));
    // The same commitment again, under any identity: refused, and the first registration is untouched.
    let again = with(with(body(1, "SN-9"), "name", json!("Someone Else")), "transferDigest", json!(hex(&digest(9))));
    assert_eq!(refusal(&r.register(&again)), (409, "commitment_registered".into()));
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_registrations", &[]).as_deref(), Some("1"));
    // A transferred registration's commitment is not taken again.
    r.register(&with(body(2, "SN-1"), "priorTransferSecret", json!(hex(&secret(1)))));
    assert_eq!(refusal(&r.register(&with(body(1, "SN-1"), "transferDigest", json!(hex(&digest(8)))))), (409, "commitment_registered".into()));
    // A transfer digest another registration holds is refused the same way: a digest names one registration.
    assert_eq!(refusal(&r.register(&with(body(5, "SN-5"), "transferDigest", json!(hex(&digest(2)))))), (409, "commitment_registered".into()));
    // An ended registration's commitment stays ended (REQ-WARR-08): one commitment per registration.
    assert_eq!(r.end(&end_body(2, owner_seed(2))), Answer::Json(200, json!({ "result": "ended" })));
    assert_eq!(refusal(&r.register(&with(body(2, "SN-1"), "transferDigest", json!(hex(&digest(7)))))), (409, "registration_ended".into()));
    // A market with no period stores nothing.
    assert_eq!(refusal(&r.register(&with(body(3, "SN-3"), "market", json!("FR")))), (422, "market_unsupported".into()));
    assert_eq!(
        c.one("SELECT count(*)::text FROM warranty_registrations WHERE helmet_commitment = $1::bytea", &[Some(&com_param(3))]).as_deref(),
        Some("0")
    );
}

// @verifies REQ-WARR-12#e
#[test]
fn a_malformed_missing_or_unknown_field_is_refused_by_name_and_stores_nothing() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    let cases: Vec<(&str, Map<String, Value>)> = vec![
        ("helmetCommitment", with(body(1, "SN-1"), "helmetCommitment", json!("AB".repeat(32)))),
        ("helmetCommitment", with(body(1, "SN-1"), "helmetCommitment", Value::Null)),
        ("transferDigest", with(body(1, "SN-1"), "transferDigest", json!("ab"))),
        ("priorTransferSecret", with(body(1, "SN-1"), "priorTransferSecret", json!(7))),
        // The fleet's token is no field of a registration (OI-PRIV-118).
        ("token", with(body(1, "SN-1"), "token", json!("ab".repeat(32)))),
        ("serial", with(body(1, "SN-1"), "serial", Value::Null)),
        ("serial", with(body(1, "SN-1"), "serial", json!("SN 1"))),
        ("tier", with(body(1, "SN-1"), "tier", json!("GOLD"))),
        ("name", with(body(1, "SN-1"), "name", json!("   "))),
        ("email", with(body(1, "SN-1"), "email", json!("not-an-address"))),
        ("market", with(body(1, "SN-1"), "market", json!("gb"))),
        ("transactionId", with(body(1, "SN-1"), "transactionId", Value::Null)),
        ("transactionId", with(body(1, "SN-1"), "transactionId", json!("   "))),
        ("transactionId", with(body(1, "SN-1"), "transactionId", json!(7))),
        // The owner gives no purchase date: the field is not the call's (§A.4a (1)).
        ("purchaseDate", with(body(1, "SN-1"), "purchaseDate", json!("2026-11-01"))),
        ("supportContact", with(body(1, "SN-1"), "supportContact", json!("yes"))),
        ("ownerPublicKey", with(body(1, "SN-1"), "ownerPublicKey", Value::Null)),
        ("ownerPublicKey", with(body(1, "SN-1"), "ownerPublicKey", json!(format!("02{}", "00".repeat(31))))),
        ("dateOfBirth", with(body(1, "SN-1"), "dateOfBirth", json!("1970-01-01"))),
    ];
    for (field, b) in cases {
        assert_eq!(r.register(&b), Answer::Json(400, json!({ "refusal": "malformed", "field": field })), "field {field}");
    }
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_registrations", &[]).as_deref(), Some("0"));
}

// @verifies REQ-WARR-12#f
#[test]
fn with_no_warranty_term_every_registration_is_refused_and_nothing_is_stored() {
    let c = Cluster::start();
    let ledger = Arc::new(Ledger::default());
    let r = Registry::start(c.config(), Box::new(UndefinedTerms), Some(Box::new(LedgerSales(ledger.clone()))), None, Box::new(ByteMap)).unwrap();
    assert_eq!(refusal(&r.register(&body(1, "SN-1"))), (422, "no_warranty_term".into()));
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_registrations", &[]).as_deref(), Some("0"));
    assert!(ledger.spent.lock().unwrap().is_empty(), "a registration refused for its term spent its transaction ID");
}

// @verifies REQ-WARR-12#g
#[test]
fn a_transaction_id_proves_one_registration_of_its_own_helmet_and_gives_its_date() {
    let c = Cluster::start();
    let (r, _, ledger) = registry_with(&c);
    let count = || c.one("SELECT count(*)::text FROM warranty_registrations", &[]);
    // Another helmet's ID, or one the sale record does not hold (a sale nobody reported): refused, nothing stored.
    assert_eq!(refusal(&r.register(&with(body(1, "SN-1"), "transactionId", json!("TX1@SN-2")))), (422, "transaction_not_matched".into()));
    assert_eq!(refusal(&r.register(&with(body(1, "SN-1"), "transactionId", json!("NO-SUCH-SALE")))), (422, "transaction_not_matched".into()));
    // A registration refused for another reason is refused before the sale record is asked, so its ID stays unspent.
    assert_eq!(refusal(&r.register(&with(body(1, "SN-1"), "market", json!("FR")))), (422, "market_unsupported".into()));
    assert!(ledger.spent.lock().unwrap().is_empty());
    assert_eq!(count().as_deref(), Some("0"));
    // The ID registers its own helmet, once, with the sale record's date.
    assert_eq!(r.register(&body(1, "SN-1")), Answer::Json(200, json!({ "result": "registered" })));
    assert_eq!(c.one("SELECT purchase_date || '|' || warranty_expires FROM warranty_registrations", &[]).as_deref(), Some("2026-11-01|2028-11-01"));
    // Spent: after an end, the ID registers nobody, its owner included (transfer and the override, OI-PRIV-111, remain).
    assert_eq!(r.end(&end_body(1, owner_seed(1))), Answer::Json(200, json!({ "result": "ended" })));
    assert_eq!(refusal(&r.register(&with(body(2, "SN-1"), "transactionId", json!("TX1@SN-1")))), (409, "transaction_spent".into()));
    assert_eq!(count().as_deref(), Some("1"));
    // A registration the sale record answered but the registry did not store gives its ID back. A day in the future is
    // the sale record's fault, not the owner's.
    assert_eq!(refusal(&r.register(&with(body(3, "SN-3"), "transactionId", json!("FUTURE@SN-3")))), (503, "unavailable".into()));
    assert!(!ledger.spent.lock().unwrap().iter().any(|x| x == "FUTURE@SN-3"), "an ID stayed spent for a registration not stored");
    // A sale record that cannot be asked stores nothing.
    assert_eq!(refusal(&r.register(&with(body(4, "SN-4"), "transactionId", json!("DOWN@SN-4")))), (503, "unavailable".into()));
    assert_eq!(count().as_deref(), Some("1"));
}

// @verifies REQ-WARR-12#h REQ-WARR-18#c
#[test]
fn the_registry_keeps_no_transaction_id_and_no_serial_and_with_no_sale_record_stores_nothing() {
    let c = Cluster::start();
    let (r, _, ledger) = registry_with(&c);
    r.register(&with(body(1, "SERIAL-0042"), "transactionId", json!("RECEIPT-0042@SERIAL-0042")));
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_registrations", &[]).as_deref(), Some("1"));
    assert_eq!(
        c.one("SELECT count(*)::text FROM warranty_registrations w WHERE w::text LIKE '%RECEIPT-0042%'", &[]).as_deref(),
        Some("0"),
        "the registration holds the transaction ID"
    );
    // The serial proves the purchase at the sale record and is kept nowhere (OI-PRIV-118).
    for table in ["warranty_registrations", "warranty_safety_notice_contacts", "warranty_claims", "warranty_end_links"] {
        assert_eq!(
            c.one(&format!("SELECT count(*)::text FROM {table} w WHERE w::text LIKE '%SERIAL-0042%'"), &[]).as_deref(),
            Some("0"),
            "{table} holds the serial"
        );
    }
    // The sale record is told the serial and the ID: nothing about who is registering.
    assert_eq!(*ledger.told.lock().unwrap(), vec![("SERIAL-0042".to_string(), "RECEIPT-0042@SERIAL-0042".to_string())]);
    // With no sale record there is no date and no proof: every registration is unavailable and nothing is written.
    let bare = Registry::start(c.config(), Box::new(TwoYears), None, None, Box::new(ByteMap)).unwrap();
    assert_eq!(refusal(&bare.register(&body(2, "SN-2"))), (503, "unavailable".into()));
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_registrations", &[]).as_deref(), Some("1"));
}

// @verifies REQ-WARR-13#c,d
#[test]
fn an_end_is_made_only_on_the_owners_signature_and_every_other_end_gets_one_refusal() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    r.register(&body(1, "SN-1"));
    r.register(&body(2, "SN-2"));
    let refused = Answer::Json(403, json!({ "refusal": "end_not_verified" }));
    // Another owner's key, a signature for another commitment, a bent signature, and a commitment nobody registered: all
    // alike.
    assert_eq!(r.end(&end_body(1, owner_seed(2))), refused);
    let mut other = end_body(1, owner_seed(1));
    other.insert("signature".into(), json!(hex(&sign_end(&owner_seed(1), &commitment(2)))));
    assert_eq!(r.end(&other), refused);
    let mut bent = end_body(1, owner_seed(1));
    let s = bent["signature"].as_str().unwrap().to_string();
    bent.insert("signature".into(), json!(format!("{}{}", if s.starts_with('0') { "1" } else { "0" }, &s[1..])));
    assert_eq!(r.end(&bent), refused);
    assert_eq!(r.end(&end_body(9, owner_seed(9))), refused, "a commitment with no registration is refused like a bad signature");
    assert!(identity(&c, 1).contains("A. Owner"), "a refused end changed the registration");
    // The owner's own signature ends it, and only it.
    assert_eq!(r.end(&end_body(1, owner_seed(1))), Answer::Json(200, json!({ "result": "ended" })));
    assert_eq!(identity(&c, 1), "---", "the end left the name, email or key");
    assert!(identity(&c, 2).contains("A. Owner"));
    // A signature field that is not one is malformed, not a refusal of the end.
    let short = with(end_body(2, owner_seed(2)), "signature", json!("00"));
    assert_eq!(r.end(&short), Answer::Json(400, json!({ "refusal": "malformed", "field": "signature" })));
}

// @verifies REQ-WARR-13#e
#[test]
fn a_resent_end_is_answered_ended_after_the_key_has_gone_and_another_is_not() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    r.register(&body(1, "SN-1"));
    assert_eq!(r.end(&end_body(1, owner_seed(1))), Answer::Json(200, json!({ "result": "ended" })));
    // The answer was lost; the app sends the same signed end again.
    assert_eq!(r.end(&end_body(1, owner_seed(1))), Answer::Json(200, json!({ "result": "ended" })));
    // Another key's end is still refused, though the registration has ended.
    assert_eq!(r.end(&end_body(1, owner_seed(2))), Answer::Json(403, json!({ "refusal": "end_not_verified" })));
}

// @verifies REQ-WARR-14#a,b
#[test]
fn a_recovery_request_sends_one_link_per_live_registration_and_answers_alike() {
    let c = Cluster::start();
    let (r, outbox) = registry(&c);
    r.register(&body(1, "SN-1"));
    r.register(&with(body(2, "SN-2"), "email", json!("Owner1@Example.invalid")));
    let sent_if = Answer::Json(202, json!({ "result": "sent_if_registered" }));
    let ask = |email: &str| r.request_link(json!({ "email": email }).as_object().unwrap());
    assert_eq!(ask("nobody@example.invalid"), sent_if, "an unregistered email is answered as a registered one is");
    assert!(outbox.sent.lock().unwrap().is_empty());
    assert_eq!(ask(" owner1@example.invalid "), sent_if);
    let sent: Vec<_> = outbox.sent.lock().unwrap().clone();
    assert_eq!(sent.len(), 2, "one link per registration holding the email");
    assert!(sent.iter().all(|s| s.1 == "NP-T1-HOME-STD"), "a mail named something other than the model");
    assert!(sent.iter().all(|s| s.0 == "owner1@example.invalid"), "a link went somewhere other than the registered email");
    assert_ne!(sent[0].2, sent[1].2);
    // The registry keeps the digest, never the link.
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_end_links WHERE encode(link_digest, 'hex') = $1", &[Some(&sent[0].2)]).as_deref(), Some("0"));
    // Asking again sends nothing while the links are live.
    assert_eq!(ask("owner1@example.invalid"), sent_if);
    assert_eq!(outbox.sent.lock().unwrap().len(), 2);
    // A link that could not be sent is removed, so the owner may ask again at once.
    r.register(&body(3, "SN-3"));
    *outbox.fail.lock().unwrap() = true;
    assert_eq!(ask("owner3@example.invalid"), sent_if);
    assert_eq!(c.one("SELECT count(*)::text FROM warranty_end_links", &[]).as_deref(), Some("2"));
    *outbox.fail.lock().unwrap() = false;
    ask("owner3@example.invalid");
    assert_eq!(outbox.sent.lock().unwrap().len(), 3);
    // With no mail sender, the request is unavailable whatever the email, before any lookup.
    let bare = Registry::start(c.config(), Box::new(TwoYears), None, None, Box::new(ByteMap)).unwrap();
    assert_eq!(refusal(&bare.request_link(json!({ "email": "owner1@example.invalid" }).as_object().unwrap())), (503, "unavailable".into()));
}

// @verifies REQ-WARR-14#d
#[test]
fn a_link_ends_its_registration_once_and_any_other_link_is_refused_alike() {
    let c = Cluster::start();
    let (r, outbox) = registry(&c);
    r.register(&body(1, "SN-1"));
    r.request_link(json!({ "email": "owner1@example.invalid" }).as_object().unwrap());
    let link = outbox.sent.lock().unwrap()[0].2.clone();
    let follow = |l: &str| r.follow_link(json!({ "link": l }).as_object().unwrap());
    let refused = Answer::Json(403, json!({ "refusal": "link_not_valid" }));
    assert_eq!(follow(&"ab".repeat(32)), refused, "an unknown link");
    assert_eq!(follow(&link), Answer::Json(200, json!({ "result": "ended" })));
    assert_eq!(identity(&c, 1), "---");
    assert_eq!(follow(&link), refused, "a link worked twice");
}

// @verifies REQ-WARR-15#a
#[test]
fn a_request_carrying_only_a_token_gets_no_byte_in_answer() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    r.register(&body(1, "SN-1"));
    let addr = serve("127.0.0.1:0", Arc::new(r)).unwrap();
    let send = |path: &str, headers: &str, body: &[u8]| -> Vec<u8> {
        let mut s = TcpStream::connect(addr).unwrap();
        let head = format!("POST {path} HTTP/1.1\r\nHost: x\r\n{headers}Content-Length: {}\r\n\r\n", body.len());
        s.write_all(head.as_bytes()).unwrap();
        s.write_all(body).unwrap();
        let mut out = vec![];
        let _ = s.read_to_end(&mut out);
        out
    };
    let json_type = "Content-Type: application/json\r\n";
    let t = hex(&token(1));
    for path in ["/v1/registrations", "/v1/registrations/end", "/v1/end-links", "/v1/end-links/follow", "/v1/anything"] {
        assert!(send(path, json_type, json!({ "token": t }).to_string().as_bytes()).is_empty(), "{path}: a token-only body was answered");
        assert!(send(path, "", t.as_bytes()).is_empty(), "{path}: a bare token was answered");
        assert!(send(path, json_type, format!("\"{}\"", t.to_uppercase()).as_bytes()).is_empty(), "{path}: a quoted token was answered");
        assert!(send(path, "", &token(1)).is_empty(), "{path}: 32 raw bytes were answered");
        assert!(send(path, &format!("X-NP-Device-Token: {t}\r\n"), b"").is_empty(), "{path}: the fleet's token header was answered");
    }
    // A registered token and one nobody registered are treated the same: nothing either way.
    assert!(send("/v1/registrations/end", json_type, json!({ "token": hex(&token(7)) }).to_string().as_bytes()).is_empty());
    // Control: a request that is more than a token is answered.
    let answered = send("/v1/registrations/end", json_type, json!({ "commitment": t, "signature": "00" }).to_string().as_bytes());
    assert!(String::from_utf8_lossy(&answered).starts_with("HTTP/1.1 400"), "{}", String::from_utf8_lossy(&answered));
    assert!(identity(&c, 1).contains("A. Owner"), "a token-only request changed the registration");
}

// @verifies REQ-WARR-12#a
#[test]
fn the_http_routes_answer_json_and_refuse_other_routes_and_types() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    let addr = serve("127.0.0.1:0", Arc::new(r)).unwrap();
    let send = |method: &str, path: &str, ctype: &str, body: &str| -> String {
        let mut s = TcpStream::connect(addr).unwrap();
        let head = format!("{method} {path} HTTP/1.1\r\nHost: x\r\nContent-Type: {ctype}\r\nContent-Length: {}\r\n\r\n{body}", body.len());
        s.write_all(head.as_bytes()).unwrap();
        let mut out = String::new();
        let _ = s.read_to_string(&mut out);
        out
    };
    let b = Value::Object(body(1, "SN-1")).to_string();
    let ok = send("POST", "/v1/registrations", "application/json; charset=utf-8", &b);
    assert!(ok.starts_with("HTTP/1.1 200") && ok.ends_with(r#"{"result":"registered"}"#), "{ok}");
    assert!(ok.contains("Cache-Control: no-store"));
    assert!(send("POST", "/v1/registrations", "text/plain", &b).starts_with("HTTP/1.1 415"));
    assert!(send("GET", "/v1/registrations", "application/json", "").starts_with("HTTP/1.1 405"));
    assert!(send("POST", "/v1/registrations?token=x", "application/json", &b).starts_with("HTTP/1.1 404"), "a query string is no route");
    assert!(send("POST", "/v1/other", "application/json", &b).starts_with("HTTP/1.1 404"));
}

// @verifies REQ-WARR-07#a
#[test]
fn a_registration_presenting_the_helmets_previous_secret_transfers_that_registration_and_no_other() {
    let c = Cluster::start();
    let (r, _) = registry(&c);
    r.register(&body(1, "SN-1"));
    r.register(&body(3, "SN-3"));
    let transferred = |n: u8| {
        c.one("SELECT (transferred_on IS NOT NULL)::text FROM warranty_registrations WHERE helmet_commitment = $1::bytea", &[Some(&com_param(n))])
    };
    // Helmet 1 changes hands: the new owner's app presents the secret the helmet kept for registration 1.
    let next = with(body(2, "SN-1"), "priorTransferSecret", json!(hex(&secret(1))));
    assert_eq!(r.register(&next), Answer::Json(200, json!({ "result": "registered" })));
    assert_eq!(transferred(1).as_deref(), Some("true"), "the previous registration was not marked transferred");
    assert_eq!(identity(&c, 1), "---", "the previous owner's identity stayed");
    assert_eq!(transferred(2).as_deref(), Some("false"));
    assert_eq!(transferred(3).as_deref(), Some("false"), "another helmet's registration was marked");
    // A secret that names no registration (a helmet whose secret was lost to a factory reset) registers, and marks nothing.
    let orphan = with(body(4, "SN-4"), "priorTransferSecret", json!(hex(&secret(9))));
    assert_eq!(r.register(&orphan), Answer::Json(200, json!({ "result": "registered" })));
    assert_eq!(transferred(3).as_deref(), Some("false"));
    // With no reviewed construction, a registration that presents a secret is unavailable and writes nothing, and a
    // first registration still registers (OI-EMMC2-02).
    let ledger = Arc::new(Ledger::default());
    let unreviewed =
        Registry::start(c.config(), Box::new(TwoYears), Some(Box::new(LedgerSales(ledger.clone()))), None, Box::new(UnreviewedTransferSecrets))
            .unwrap();
    let hand_on = with(body(5, "SN-3"), "priorTransferSecret", json!(hex(&secret(3))));
    assert_eq!(refusal(&unreviewed.register(&hand_on)), (503, "unavailable".into()));
    assert_eq!(transferred(3).as_deref(), Some("false"));
    assert!(ledger.spent.lock().unwrap().is_empty(), "an unavailable transfer spent its transaction ID");
    assert_eq!(unreviewed.register(&body(6, "SN-6")), Answer::Json(200, json!({ "result": "registered" })));
}

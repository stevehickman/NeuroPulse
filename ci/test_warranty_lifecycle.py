#!/usr/bin/env python3
"""
Warranty registry lifecycle tests, on a live PostgreSQL — OI-PRIV-54
Requirements: REQ-WARR-05 (retention, and the sources of its periods, OI-PRIV-85),
REQ-WARR-06 (erasure), REQ-WARR-07 (transfer); from OI-PRIV-101 (OI-PRIV-103):
REQ-WARR-11 (ending a registration), REQ-WARR-09 (the safety-notice list),
REQ-WARR-11 (the complaint route, OI-PRIV-86); from OI-PRIV-109: REQ-WARR-13 (the owner key and
the end receipt), REQ-WARR-14 (the end links). Since OI-PRIV-118 (2026-12-25) a registration is
named by its helmet commitment, transfer is detected by the helmet's transfer secret, and the
live-token list (REQ-WARR-16) is withdrawn with the token
(docs/reference/data-architecture-detail.md §5.7)

The principal's ruling of 2026-11-30 on OI-PRIV-54 is carried by triggers and
functions in ci/warranty/warranty_registration_schema.sql. A static reading of
the DDL cannot tell whether a trigger fires, whether a cascade reaches a note, or
whether a legal hold actually stops a delete, so each rule is tested here against
a real PostgreSQL: every test creates a fresh database, loads the schema, and
checks one rule by what the tables hold afterwards.

  REQ-WARR-05  a registration's date is warranty expiry plus its market's period,
               recomputed on every write; a market with no period is refused; the
               job deletes what is past its date unless a claim is open or held; a
               note's date follows its claim's resolution; a claim and its notes go
               with their registration; a market's periods are refused without
               the source of each figure, who confirmed them and when, and a
               period changed later is refused without a new source.
  REQ-WARR-06  erasure removes the registration, its claims and their notes, except
               a claim under hold, which keeps itself, its notes and its registration
               until the hold ends.
  REQ-WARR-07  a registration that presents the digest of an earlier registration's
               transfer secret marks that one transferred, turns its contact off and
               removes its identity (deferred while a claim is held); a secret naming
               no registration, or one already transferred, marks nothing; two
               registrations never hold one digest; only a transferred or ended
               registration may lack identity.
  REQ-WARR-08  ending a registration removes its identity, turns contact off and
               marks it ended in one call (deferred while a claim is held); an end
               is final and an identity once removed is not written back; the rest
               is kept until its own date.
  REQ-WARR-09  a registration's contact details join a safety-notice list that
               holds contact details and a random key only, with no foreign key;
               the daily job rewrites it in random order under new keys, so no
               row shares a transaction or a physical position with the
               registration it came from; ending, transferring or erasing a
               registration leaves its row.
  REQ-WARR-13  a live registration carries a 32-byte owner key, removed with the
               identity and never written back; a signed end leaves the SHA-256
               of its signature as a receipt that never changes (OI-PRIV-109).
  REQ-WARR-14  one live end link per live registration, issued to the registered
               email's registrations only, kept as a digest, valid to the end of
               the next day; it ends its registration once; an expired link ends
               nothing and the job removes it; a released registration's link goes.
  REQ-WARR-18  no registry column holds a token, a serial or a helmet ID, and a
               registration is named only by a 32-byte commitment that no other
               registration holds (OI-PRIV-118).
  REQ-WARR-11  every claim gets its own complaint_ref without the caller giving one,
               and none may be empty or shared; a note is withdrawn only through
               np_warranty_note_withdraw(), only by its own role, which reads no note,
               and never while its claim is held; the withdrawal removes that note
               alone and returns the claim's complaint_ref.

Dates that need to be in the past (a note whose period has run) are set with the
date trigger disabled for that one statement: the test stands in for elapsed days,
which the schema deliberately gives no way to write.

Needs a server: DATABASE_URL (as CI provides, a role that may CREATE DATABASE), or
PGHOST with PGPORT / PGUSER / PGPASSWORD. With neither, the run FAILS rather than
skipping, because a gate that passes when it cannot run has shown nothing.

Usage:
  DATABASE_URL=postgres://np:np@127.0.0.1:5432/postgres python3 ci/test_warranty_lifecycle.py
  ... python3 ci/test_warranty_lifecycle.py --self-test   # each test fails on a broken schema

CI-Kind: gate
CI-Self-Test: python3 ci/test_warranty_lifecycle.py --self-test
CI-Self-Test-Reads-Tree: every mutant is the PRODUCTION warranty schema with one trigger, cascade, hold test or constraint broken, loaded into a live PostgreSQL, so each test is proven to fail on the file it guards
CI-Scan-Probe: external — needs a live PostgreSQL server
CI-Scans: the retention, erasure, transfer, ending, safety-notice-list and complaint-route behaviour of the warranty registration schema's triggers and functions, against a live PostgreSQL
CI-Scan-Paths: ci/warranty/warranty_registration_schema.sql
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import uuid
from contextlib import contextmanager
from pathlib import Path
from urllib.parse import quote, urlsplit, urlunsplit

SCHEMA_PATH = Path(__file__).parent / "warranty" / "warranty_registration_schema.sql"

# The schema every test loads. --self-test swaps in a mutant.
_schema_text: str | None = None


def schema() -> str:
    return _schema_text if _schema_text is not None else SCHEMA_PATH.read_text(encoding="utf-8")


# ---------------------------------------------------------------------------
# Server access through psql (no driver dependency)
# ---------------------------------------------------------------------------

def admin_url() -> str:
    url = os.environ.get("DATABASE_URL")
    if url:
        return url
    host = os.environ.get("PGHOST")
    if host:
        user = quote(os.environ.get("PGUSER", "postgres"))
        pw = os.environ.get("PGPASSWORD")
        cred = f"{user}:{quote(pw)}@" if pw else f"{user}@"
        return f"postgresql://{cred}{host}:{os.environ.get('PGPORT', '5432')}/postgres"
    raise SystemExit("ERROR: no PostgreSQL server: set DATABASE_URL, or PGHOST (with PGPORT, PGUSER, PGPASSWORD).")


def url_for(db: str) -> str:
    parts = urlsplit(admin_url())
    return urlunsplit((parts.scheme, parts.netloc, "/" + db, parts.query, parts.fragment))


def psql(url: str, sql: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["psql", "-X", "-q", "-tA", "-F", "\t", "-v", "ON_ERROR_STOP=1", url],
        input=sql, text=True, capture_output=True,
    )


class Database:
    def __init__(self, url: str):
        self.url = url

    def run(self, sql: str) -> list[list[str]]:
        r = psql(self.url, sql)
        if r.returncode != 0:
            raise AssertionError(f"SQL failed: {r.stderr.strip()[:300]}\n--- in ---\n{sql.strip()[:300]}")
        return [line.split("\t") for line in r.stdout.splitlines() if line != ""]

    def one(self, sql: str) -> str:
        rows = self.run(sql)
        assert len(rows) == 1 and len(rows[0]) == 1, f"expected one value, got {rows!r} from: {sql.strip()[:120]}"
        return rows[0][0]

    def refuses(self, sql: str) -> bool:
        return psql(self.url, sql).returncode != 0


@contextmanager
def fresh():
    """A new database holding the schema under test, dropped afterwards."""
    name = "np_warranty_" + uuid.uuid4().hex[:12]
    admin = Database(admin_url())
    admin.run(f"CREATE DATABASE {name};")
    try:
        db = Database(url_for(name))
        r = psql(db.url, schema())
        if r.returncode != 0:
            raise AssertionError(f"schema did not load: {r.stderr.strip()[:300]}")
        db.run(POLICY)
        yield db
    finally:
        admin.run(f"DROP DATABASE IF EXISTS {name} WITH (FORCE);")


# Test periods only: GB keeps a registration 24 months past expiry and a note 30
# days past resolution; US 12 months and 7 days. The shipped schema has no row, and
# these figures and their "sources" are fixtures, not counsel's (OI-PRIV-85).
POLICY_COLUMNS = ("market, registration_months_after_expiry, note_days_after_resolution, registration_period_source, "
                  "note_period_source, contact_floor_source, confirmed_by, confirmed_on")


def policy_row(market: str, months: int, days: int, reg_src: str = "'test fixture: registration'",
               note_src: str = "'test fixture: note'", floor_src: str = "'test fixture: no floor'",
               by: str = "'test fixture counsel'", on: str = "'2026-12-01'") -> str:
    return f"('{market}', {months}, {days}, {reg_src}, {note_src}, {floor_src}, {by}, {on})"


POLICY = (f"INSERT INTO warranty_retention_policy ({POLICY_COLUMNS}) VALUES "
          f"{policy_row('GB', 24, 30)}, {policy_row('US', 12, 7)};")


def com(n: int) -> str:
    """Registration n's helmet commitment (OI-PRIV-118). Any 32 bytes stand in for SHA-256("np-warranty-v1" || helmet
    ID || r): the registry stores it as given and computes nothing from it."""
    return f"decode('{n:064x}', 'hex')"


def dig(n: int) -> str:
    """The SHA-256 of registration n's transfer secret, which the service would compute: any 32 bytes stand in here."""
    return f"decode('{n:02x}' || repeat('d1', 31), 'hex')"


def rid(n: int) -> str:
    """Registration n's own key, which claims and end links reference."""
    return f"(SELECT id FROM warranty_registrations WHERE helmet_commitment = {com(n)})"


def reg(n: int, prior: int | None = None, market: str = "GB", expires: str = "2030-01-01",
        name: str = "'Owner'", email: str = "'owner@example.invalid'", contact: str = "TRUE",
        address: str = "'1 Street'", key: str | None = None) -> str:
    """Registration n. With `prior`, it is made with the helmet registration `prior` was for: it presents that
    registration's transfer secret, as the service does in the transaction that inserts it (REQ-WARR-07 (a))."""
    # The owner's public key (REQ-WARR-13 (a)): any 32 bytes stand in for one here, a distinct value per registration.
    key = key if key is not None else f"decode('{n:02x}' || repeat('ee', 31), 'hex')"
    sql = (
        "INSERT INTO warranty_registrations (helmet_commitment, transfer_digest, device_model, registered_name, "
        "registered_email, registered_address, owner_public_key, market, purchase_date, warranty_expires, support_contact_ok) VALUES "
        f"({com(n)}, {dig(n)}, 'T1-HOME', {name}, {email}, {address}, {key}, '{market}', '2026-01-01', '{expires}', {contact});"
    )
    if prior is not None:
        sql += f"SELECT np_warranty_transfer({dig(prior)});"
    return sql


def claim(n: int, status: str = "OPEN", hold: str = "FALSE") -> str:
    return (f"INSERT INTO warranty_claims (registration_id, claim_type, claim_status, legal_hold) "
            f"VALUES ({rid(n)}, 'PBM_MODULE', '{status}', {hold}) RETURNING id;")


def which(db: Database) -> set[str]:
    """The registrations left, by number (the last hex digit of the commitment)."""
    return {r[0][-1] for r in db.run("SELECT encode(helmet_commitment, 'hex') FROM warranty_registrations;")}


def count(db: Database, table: str, where: str = "TRUE") -> int:
    return int(db.one(f"SELECT count(*) FROM {table} WHERE {where};"))


# ---------------------------------------------------------------------------
# REQ-WARR-05 — retention (Q1, Q2)
# ---------------------------------------------------------------------------

# @verifies REQ-WARR-05#a
def test_registration_date_is_expiry_plus_market_period():
    with fresh() as db:
        db.run(reg(1, expires="2030-01-01", market="GB") + reg(2, expires="2030-01-01", market="US"))
        assert db.one(f"SELECT retain_until FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "2032-01-01"
        assert db.one(f"SELECT retain_until FROM warranty_registrations WHERE helmet_commitment = {com(2)};") == "2031-01-01"
        db.run(f"UPDATE warranty_registrations SET retain_until = '2099-01-01' WHERE helmet_commitment = {com(1)};")
        assert db.one(f"SELECT retain_until FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "2032-01-01", \
            "a hand-written retain_until survived"
        db.run("UPDATE warranty_retention_policy SET registration_months_after_expiry = 36, "
               "registration_period_source = 'test fixture: revised', confirmed_on = '2026-12-02' WHERE market = 'GB';")
        assert db.one(f"SELECT retain_until FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "2033-01-01", \
            "a change to the market's period did not reach its registrations"


# @verifies REQ-WARR-05#b
def test_market_without_period_is_refused():
    with fresh() as db:
        assert db.refuses(reg(1, market="FR")), "a registration in a market with no period was accepted"
        assert count(db, "warranty_registrations") == 0
        db.run(reg(1, market="GB"))
        assert db.refuses("DELETE FROM warranty_retention_policy WHERE market = 'GB';"), \
            "the periods of a market in use were removed"
        assert count(db, "warranty_registrations") == 1


# @verifies REQ-WARR-05#c
def test_job_deletes_expired_registration_unless_claim_open_or_held():
    with fresh() as db:
        db.run(reg(1, expires="2000-01-01")             # expired, no claim
               + reg(2, expires="2000-01-01") + claim(2, "OPEN")
               + reg(3, expires="2000-01-01") + claim(3, "RESOLVED", "TRUE")
               + reg(4, expires="2099-01-01") + claim(4, "RESOLVED"))
        db.run("SELECT np_warranty_expire();")
        left = which(db)
        assert left == {"2", "3", "4"}, f"after expiry: {sorted(left)} (expected 2 open, 3 held, 4 in date)"
        db.run(f"UPDATE warranty_claims SET claim_status = 'RESOLVED' WHERE registration_id = {rid(2)};"
               f"UPDATE warranty_claims SET legal_hold = FALSE WHERE registration_id = {rid(3)};"
               "SELECT np_warranty_expire();")
        left = which(db)
        assert left == {"4"}, f"after the claim closed and the hold ended: {sorted(left)}"
        assert count(db, "warranty_claims") == 1


# @verifies REQ-WARR-05#d
def test_note_date_follows_claim_resolution():
    with fresh() as db:
        db.run(reg(1))
        cid = db.one(claim(1, "OPEN"))
        db.run(f"INSERT INTO warranty_claim_notes (claim_id, note, retain_until) VALUES ({cid}, 'n', '2099-01-01');")
        assert db.one("SELECT coalesce(retain_until::text, 'none') FROM warranty_claim_notes;") == "none", \
            "a note on an open claim has a date, or a hand-written one survived"
        db.run(f"UPDATE warranty_claims SET claim_status = 'RESOLVED' WHERE id = {cid};")
        assert db.one("SELECT retain_until = CURRENT_DATE + 30 FROM warranty_claim_notes;") == "t", \
            "a note's date is not its claim's resolution day plus the market's note period"
        db.run(f"UPDATE warranty_claims SET claim_status = 'IN_PROGRESS' WHERE id = {cid};")
        assert db.one("SELECT coalesce(retain_until::text, 'none') FROM warranty_claim_notes;") == "none", \
            "a reopened claim's note kept its date"
        # The notes role writes a note on a resolved claim and gets the date without reading the claim.
        db.run(f"UPDATE warranty_claims SET claim_status = 'DENIED' WHERE id = {cid};"
               f"SET ROLE warranty_claim_notes_access; INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({cid}, 'm'); RESET ROLE;")
        assert count(db, "warranty_claim_notes", "retain_until = CURRENT_DATE + 30") == 2


# @verifies REQ-WARR-05#d
def test_job_deletes_expired_notes_unless_claim_held():
    with fresh() as db:
        db.run(reg(1) + reg(2))
        open_cid = db.one(claim(1, "RESOLVED"))
        held_cid = db.one(claim(2, "RESOLVED", "TRUE"))
        db.run(f"INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({open_cid}, 'a'), ({held_cid}, 'b');"
               "ALTER TABLE warranty_claim_notes DISABLE TRIGGER warranty_note_dates;"
               "UPDATE warranty_claim_notes SET retain_until = '2000-01-01';"
               "ALTER TABLE warranty_claim_notes ENABLE TRIGGER warranty_note_dates;"
               "SELECT np_warranty_expire();")
        assert [r[0] for r in db.run("SELECT note FROM warranty_claim_notes;")] == ["b"], \
            "the job kept a note past its date, or deleted a held claim's note"
        assert count(db, "warranty_claims") == 2, "deleting a note deleted its claim"


# @verifies REQ-WARR-05#e
def test_claim_and_notes_go_with_their_registration():
    with fresh() as db:
        db.run(reg(1) + reg(2))
        cid = db.one(claim(1, "RESOLVED"))
        db.run(claim(2) + f"INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({cid}, 'n');"
               f"DELETE FROM warranty_registrations WHERE helmet_commitment = {com(1)};")
        assert count(db, "warranty_claims") == 1 and count(db, "warranty_claim_notes") == 0, \
            "a claim or note outlived its registration"


# @verifies REQ-WARR-05#f
def test_period_without_its_source_is_refused():
    with fresh() as db:
        # Each source, and who confirmed and when, missing or blank: the market gets no row.
        for col, bad in (("reg_src", "NULL"), ("reg_src", "'  '"), ("note_src", "NULL"), ("note_src", "''"),
                         ("floor_src", "NULL"), ("floor_src", "' '"), ("by", "NULL"), ("by", "''"), ("on", "NULL")):
            row = policy_row("FR", 24, 30, **{col: bad})
            assert db.refuses(f"INSERT INTO warranty_retention_policy ({POLICY_COLUMNS}) VALUES {row};"), \
                f"a market's periods were accepted with {col} = {bad}"
        # Periods alone, as the table took them before the source columns.
        assert db.refuses("INSERT INTO warranty_retention_policy (market, registration_months_after_expiry, "
                          "note_days_after_resolution) VALUES ('FR', 24, 30);"), "a market's periods were accepted with no source"
        assert count(db, "warranty_retention_policy", "market = 'FR'") == 0
        assert db.refuses(reg(1, market="FR")), "a registration was accepted in a market whose periods were refused"
        # A source cannot be blanked on a row already in service.
        assert db.refuses("UPDATE warranty_retention_policy SET contact_floor_source = '' WHERE market = 'GB';"), \
            "a market's contact-floor source was blanked"


# @verifies REQ-WARR-05#f
def test_changed_period_needs_a_new_source():
    with fresh() as db:
        db.run(reg(1, expires="2030-01-01", market="GB"))
        assert db.refuses("UPDATE warranty_retention_policy SET registration_months_after_expiry = 36, "
                          "confirmed_on = '2026-12-02' WHERE market = 'GB';"), \
            "the registration period changed with its old source"
        assert db.refuses("UPDATE warranty_retention_policy SET note_days_after_resolution = 60, "
                          "confirmed_on = '2026-12-02' WHERE market = 'GB';"), \
            "the note period changed with its old source"
        assert db.refuses("UPDATE warranty_retention_policy SET registration_months_after_expiry = 36, "
                          "registration_period_source = 'test fixture: revised' WHERE market = 'GB';"), \
            "a period changed with no new confirmation day"
        assert db.one(f"SELECT retain_until FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "2032-01-01", \
            "a refused period change still moved a registration's date"
        # With its new source and day, the change is accepted; a source alone may be corrected.
        db.run("UPDATE warranty_retention_policy SET note_days_after_resolution = 60, note_period_source = "
               "'test fixture: revised', confirmed_on = '2026-12-02' WHERE market = 'GB';"
               "UPDATE warranty_retention_policy SET confirmed_by = 'test fixture counsel (renamed)' WHERE market = 'GB';")
        assert db.one("SELECT note_days_after_resolution FROM warranty_retention_policy WHERE market = 'GB';") == "60"


# ---------------------------------------------------------------------------
# REQ-WARR-06 — erasure (Q3)
# ---------------------------------------------------------------------------

# @verifies REQ-WARR-06#a
def test_erasure_removes_registration_claims_and_notes():
    with fresh() as db:
        db.run(reg(1) + reg(2))
        cid = db.one(claim(1, "RESOLVED"))
        db.run(claim(1, "OPEN") + claim(2) + f"INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({cid}, 'n');")
        assert db.one(f"SELECT np_warranty_erase({com(1)});") == "erased"
        assert count(db, "warranty_registrations", f"helmet_commitment = {com(1)}") == 0
        assert count(db, "warranty_claims", f"registration_id = {rid(1)}") == 0
        assert count(db, "warranty_claim_notes") == 0
        assert count(db, "warranty_registrations") == 1 and count(db, "warranty_claims") == 1, \
            "erasing one owner touched another's registration or claim"


# @verifies REQ-WARR-06#b
def test_erasure_under_hold_keeps_only_what_is_held():
    with fresh() as db:
        db.run(reg(1))
        held = db.one(claim(1, "IN_PROGRESS", "TRUE"))
        free = db.one(claim(1, "RESOLVED"))
        db.run(f"INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({held}, 'kept'), ({free}, 'gone');")
        assert db.one(f"SELECT np_warranty_erase({com(1)});") == "held"
        assert [r[0] for r in db.run("SELECT id FROM warranty_claims;")] == [held], "a claim not under hold survived erasure"
        assert [r[0] for r in db.run("SELECT note FROM warranty_claim_notes;")] == ["kept"]
        row = db.run("SELECT registered_name IS NOT NULL, erasure_requested_on = CURRENT_DATE, support_contact_ok "
                     "FROM warranty_registrations;")
        assert row == [["t", "t", "f"]], f"held registration: identity kept / request recorded / contact off = {row}"
        db.run("SELECT np_warranty_expire();")
        assert count(db, "warranty_registrations") == 1, "the job finished an erasure while the hold stood"
        db.run(f"UPDATE warranty_claims SET legal_hold = FALSE WHERE id = {held}; SELECT np_warranty_expire();")
        assert (count(db, "warranty_registrations"), count(db, "warranty_claims"), count(db, "warranty_claim_notes")) == (0, 0, 0), \
            "the erasure was not finished once the hold ended"


# ---------------------------------------------------------------------------
# REQ-WARR-07 — transfer (Q4)
# ---------------------------------------------------------------------------

# @verifies REQ-WARR-07#a
def test_transfer_marks_previous_registration_and_turns_contact_off():
    with fresh() as db:
        db.run(reg(1) + reg(3) + reg(2, prior=1, name="'New owner'"))
        rows = db.run("SELECT encode(helmet_commitment, 'hex'), transferred_on = CURRENT_DATE, support_contact_ok "
                      "FROM warranty_registrations ORDER BY id;")
        marks = {r[0][-1]: (r[1], r[2]) for r in rows}
        assert marks["1"] == ("t", "f"), f"previous owner: transferred / contact = {marks['1']}"
        assert marks["2"] == ("", "t"), f"new owner was marked: {marks['2']}"
        assert marks["3"] == ("", "t"), f"another helmet's registration was marked: {marks['3']}"
        # A secret that names no registration marks nothing; one already used marks nothing again.
        assert db.one(f"SELECT np_warranty_transfer({dig(9)})::text;") == "false", "an unknown transfer secret marked a registration"
        assert db.one(f"SELECT np_warranty_transfer({dig(1)})::text;") == "false", "a registration was transferred twice"
        # A registration may not keep the secret it presents: its digest is the earlier registration's.
        assert db.refuses(reg(4).replace(dig(4), dig(2))), "two registrations hold one transfer digest"


# @verifies REQ-WARR-07#b
def test_transfer_removes_identity_unless_held():
    with fresh() as db:
        db.run(reg(1) + reg(3))
        held = db.one(claim(3, "OPEN", "TRUE"))
        db.run(reg(2, prior=1) + reg(4, prior=3))
        ident = dict((r[0][-1], r[1:]) for r in db.run(
            "SELECT encode(helmet_commitment, 'hex'), coalesce(registered_name, '-'), coalesce(registered_email, '-'), "
            "coalesce(registered_address, '-') FROM warranty_registrations;"))
        assert ident["1"] == ["-", "-", "-"], f"previous owner's identity kept after transfer: {ident['1']}"
        assert ident["3"] != ["-", "-", "-"], "identity removed while a claim of the registration was held"
        db.run(f"UPDATE warranty_claims SET legal_hold = FALSE WHERE id = {held}; SELECT np_warranty_expire();")
        assert db.one(f"SELECT registered_name IS NULL AND registered_email IS NULL AND registered_address IS NULL "
                      f"FROM warranty_registrations WHERE helmet_commitment = {com(3)};") == "t", \
            "identity not removed by the job once the hold ended"


# @verifies REQ-WARR-07#c
def test_transferred_registration_kept_until_its_date():
    with fresh() as db:
        db.run(reg(1, expires="2099-01-01"))
        cid = db.one(claim(1, "RESOLVED"))
        db.run(reg(2, prior=1) + "SELECT np_warranty_expire();")
        row = db.run(f"SELECT device_model, transferred_on IS NOT NULL FROM warranty_registrations WHERE helmet_commitment = {com(1)};")
        assert row == [["T1-HOME", "t"]], f"the transferred registration was not kept: {row}"
        assert db.one(f"SELECT count(*) FROM warranty_claims WHERE id = {cid};") == "1", "its claim was not kept"


# @verifies REQ-WARR-07#d
def test_only_a_transferred_registration_may_lack_identity():
    with fresh() as db:
        assert db.refuses(reg(1, name="NULL")), "a registration with no name was accepted"
        db.run(reg(1))
        assert db.refuses(f"UPDATE warranty_registrations SET registered_email = NULL WHERE helmet_commitment = {com(1)};"), \
            "the identity of a registration that was never transferred was removed"


# ---------------------------------------------------------------------------
# REQ-WARR-08 — ending a registration (OI-PRIV-101)
# ---------------------------------------------------------------------------

def identity_of(db: Database, n: int) -> list[str]:
    return db.run(f"SELECT coalesce(registered_name, '-'), coalesce(registered_email, '-'), coalesce(registered_address, '-') "
                  f"FROM warranty_registrations WHERE helmet_commitment = {com(n)};")[0]


# @verifies REQ-WARR-08#a
def test_ending_removes_identity_at_once():
    with fresh() as db:
        db.run(reg(1) + reg(2))
        assert db.one(f"SELECT np_warranty_end({com(1)});") == "ended"
        assert identity_of(db, 1) == ["-", "-", "-"], f"identity kept after the registration ended: {identity_of(db, 1)}"
        row = db.run(f"SELECT ended_on = CURRENT_DATE, support_contact_ok FROM warranty_registrations WHERE helmet_commitment = {com(1)};")
        assert row == [["t", "f"]], f"ended registration: marked ended / contact = {row}"
        assert identity_of(db, 2) != ["-", "-", "-"], "another registration lost its identity"
        assert db.one(f"SELECT ended_on IS NULL AND support_contact_ok FROM warranty_registrations WHERE helmet_commitment = {com(2)};") == "t", \
            "another registration was ended"
        assert db.one(f"SELECT np_warranty_end({com(1)});") == "ended", "ending an ended registration again did not answer 'ended'"
        assert db.refuses(f"UPDATE warranty_registrations SET ended_on = NULL WHERE helmet_commitment = {com(1)};"), \
            "an ended registration was reopened"
        assert db.refuses(f"UPDATE warranty_registrations SET ended_on = CURRENT_DATE + 1 WHERE helmet_commitment = {com(1)};"), \
            "an ended registration was re-dated"
        assert db.refuses(f"UPDATE warranty_registrations SET support_contact_ok = TRUE WHERE helmet_commitment = {com(1)};"), \
            "support contact was turned back on for an ended registration"
        assert db.refuses(f"UPDATE warranty_registrations SET registered_email = 'back@example.invalid' "
                          f"WHERE helmet_commitment = {com(1)};"), "an ended registration's identity was written back"
        assert db.refuses(f"SELECT np_warranty_end({com(9)});"), "ending a token with no registration was not refused"


# @verifies REQ-WARR-08#b
def test_ending_under_hold_defers_removal():
    with fresh() as db:
        db.run(reg(1))
        held = db.one(claim(1, "IN_PROGRESS", "TRUE"))
        assert db.one(f"SELECT np_warranty_end({com(1)});") == "held"
        assert identity_of(db, 1) != ["-", "-", "-"], "identity removed while a claim of the registration was held"
        assert db.run("SELECT ended_on = CURRENT_DATE, support_contact_ok FROM warranty_registrations;") == [["t", "f"]], \
            "a held registration was not marked ended with contact off"
        db.run("SELECT np_warranty_expire();")
        assert identity_of(db, 1) != ["-", "-", "-"], "the job removed the identity while the hold stood"
        db.run(f"UPDATE warranty_claims SET legal_hold = FALSE WHERE id = {held}; SELECT np_warranty_expire();")
        assert identity_of(db, 1) == ["-", "-", "-"], "identity not removed by the job once the hold ended"
        assert (count(db, "warranty_registrations"), count(db, "warranty_claims")) == (1, 1), \
            "the end deleted the registration or its claim instead of removing only the identity"


# @verifies REQ-WARR-08#c
def test_ended_registration_kept_until_its_date():
    with fresh() as db:
        db.run(reg(1, expires="2099-01-01"))
        cid = db.one(claim(1, "RESOLVED"))
        db.run(f"SELECT np_warranty_end({com(1)}); SELECT np_warranty_expire();")
        row = db.run(f"SELECT device_model, ended_on IS NOT NULL FROM warranty_registrations WHERE helmet_commitment = {com(1)};")
        assert row == [["T1-HOME", "t"]], f"the ended registration was not kept: {row}"
        assert db.one(f"SELECT count(*) FROM warranty_claims WHERE id = {cid};") == "1", "its claim was not kept"


# ---------------------------------------------------------------------------
# REQ-WARR-09 — the safety-notice list (OI-PRIV-101)
# ---------------------------------------------------------------------------

LIST = "warranty_safety_notice_contacts"


# @verifies REQ-WARR-09#a
def test_registration_contact_joins_safety_list():
    with fresh() as db:
        db.run(reg(1, name="'First'", email="' Owner@Example.invalid '", address="'1 Street'"))
        rows = db.run(f"SELECT contact_name, contact_email, contact_address FROM {LIST};")
        assert rows == [["First", "owner@example.invalid", "1 Street"]], f"the registration's contact was not copied: {rows}"
        db.run(reg(2, name="'First Again'", email="'owner@example.invalid'", address="'2 Road'"))
        rows = db.run(f"SELECT contact_name, contact_address FROM {LIST};")
        assert rows == [["First Again", "2 Road"]], f"the same person registering again: {rows}"
        db.run(reg(3, email="'other@example.invalid'"))
        assert count(db, LIST) == 2, "a second person's contact did not join the list"


# @verifies REQ-WARR-09#b
def test_safety_list_holds_contact_details_only():
    with fresh() as db:
        cols = db.run(f"SELECT column_name, data_type FROM information_schema.columns WHERE table_name = '{LIST}' "
                      "ORDER BY column_name;")
        assert cols == [["contact_address", "text"], ["contact_email", "character varying"], ["contact_key", "uuid"],
                        ["contact_name", "character varying"]], f"the list holds more than contact details and a key: {cols}"
        fks = db.one(f"SELECT count(*) FROM pg_constraint WHERE contype = 'f' "
                     f"AND (conrelid = '{LIST}'::regclass OR confrelid = '{LIST}'::regclass);")
        assert fks == "0", "a foreign key ties the list to another table"


# @verifies REQ-WARR-09#c
def test_safety_list_key_and_order_tie_nothing():
    with fresh() as db:
        default = db.one(f"SELECT column_default FROM information_schema.columns WHERE table_name = '{LIST}' "
                         "AND column_name = 'contact_key';")
        assert default == "gen_random_uuid()", f"the list's key is not random: {default}"
        assert db.one(f"SELECT count(*) FROM pg_depend d JOIN pg_class s ON s.oid = d.objid AND s.relkind = 'S' "
                      f"WHERE d.refobjid = '{LIST}'::regclass;") == "0", "a sequence numbers the list"
        n = 30
        # One statement per registration, so each is its own transaction, as the registry service makes them.
        db.run("".join(reg(i, email=f"'owner{i:02d}@example.invalid'") for i in range(1, n + 1)))
        tied = ("SELECT count(*) FROM warranty_safety_notice_contacts c "
                "JOIN warranty_registrations r ON r.xmin::text = c.xmin::text;")
        assert db.one(tied) == str(n), "precondition: a fresh row shares its registration's transaction"
        keys_before = {r[0] for r in db.run(f"SELECT contact_key FROM {LIST};")}
        db.run("SELECT np_warranty_expire();")
        assert count(db, LIST) == n, "the job lost or added rows of the list"
        assert db.one(tied) == "0", "after the job a row of the list still shares a transaction with a registration"
        keys_after = {r[0] for r in db.run(f"SELECT contact_key FROM {LIST};")}
        assert not keys_before & keys_after, "a key written beside its registration survived the job"
        physical = [r[0] for r in db.run(f"SELECT contact_email FROM {LIST} ORDER BY ctid;")]
        assert physical != sorted(physical), "the list's physical order still follows the order of registration"


# @verifies REQ-WARR-09#e
def test_safety_list_outlives_registration():
    with fresh() as db:
        db.run(reg(1, email="'ended@example.invalid'") + reg(2, email="'erased@example.invalid'")
               + reg(3, email="'sold@example.invalid'"))
        db.run(f"SELECT np_warranty_end({com(1)}); SELECT np_warranty_erase({com(2)});")
        db.run(reg(4, prior=3, email="'buyer@example.invalid'") + "SELECT np_warranty_expire();")
        emails = sorted(r[0] for r in db.run(f"SELECT contact_email FROM {LIST};"))
        assert emails == ["buyer@example.invalid", "ended@example.invalid", "erased@example.invalid", "sold@example.invalid"], \
            f"ending, erasing or transferring a registration removed its safety-notice contact: {emails}"


# ---------------------------------------------------------------------------
# REQ-WARR-11 — the route out for an injury or a symptom (OI-PRIV-86)
# ---------------------------------------------------------------------------

def note(db: Database, claim_id: str, text: str = "fault noted") -> str:
    return db.one(f"INSERT INTO warranty_claim_notes (claim_id, note) VALUES ({claim_id}, '{text}') RETURNING id;")


@contextmanager
def plain_role(db: Database):
    """A role granted nothing, standing for PUBLIC. Roles are cluster-wide, so it is dropped afterwards."""
    name = "np_warranty_plain_" + uuid.uuid4().hex[:8]
    db.run(f"CREATE ROLE {name} NOLOGIN;")
    try:
        yield name
    finally:
        db.run(f"DROP OWNED BY {name}; DROP ROLE {name};")


# @verifies REQ-WARR-11#a
def test_every_claim_gets_its_own_complaint_ref():
    with fresh() as db:
        db.run(reg(1))
        db.run(claim(1)); db.run(claim(1, status="RESOLVED"))
        assert count(db, "warranty_claims", "complaint_ref IS NULL") == 0, "a claim was written with no complaint_ref"
        assert int(db.one("SELECT count(DISTINCT complaint_ref) FROM warranty_claims;")) == 2, \
            "two claims share a complaint_ref"
        assert db.refuses(f"INSERT INTO warranty_claims (registration_id, claim_type, complaint_ref) "
                          f"VALUES ({rid(1)}, 'AUDIO', NULL);"), "a claim with no complaint_ref was accepted"
        assert db.refuses(f"INSERT INTO warranty_claims (registration_id, claim_type, complaint_ref) "
                          f"SELECT {rid(1)}, 'AUDIO', complaint_ref FROM warranty_claims LIMIT 1;"), \
            "a second claim was keyed to the first claim's complaint record"


# @verifies REQ-WARR-11#b
def test_withdrawal_removes_only_that_note_and_names_the_complaint_record():
    with fresh() as db:
        db.run(reg(1))
        c1 = db.one(claim(1))
        c2 = db.one(claim(1))
        n1, n2, n3 = note(db, c1), note(db, c1), note(db, c2)
        ref = db.one(f"SET ROLE warranty_claim_notes_correction; SELECT np_warranty_note_withdraw({n1});")
        assert ref == db.one(f"SELECT complaint_ref FROM warranty_claims WHERE id = {c1};"), \
            "the withdrawal did not return the complaint_ref of the note's claim"
        assert count(db, "warranty_claim_notes", f"id = {n1}") == 0, "the withdrawn note is still there"
        assert count(db, "warranty_claim_notes", f"id IN ({n2}, {n3})") == 2, "the withdrawal removed another note"
        assert db.refuses(f"SET ROLE warranty_claim_notes_correction; SELECT np_warranty_note_withdraw({n1});"), \
            "a note that no longer exists was withdrawn again without complaint"


# @verifies REQ-WARR-11#b
def test_withdrawal_is_refused_while_the_claim_is_held():
    with fresh() as db:
        db.run(reg(1))
        c1 = db.one(claim(1, hold="TRUE"))
        n1 = note(db, c1)
        assert db.refuses(f"SET ROLE warranty_claim_notes_correction; SELECT np_warranty_note_withdraw({n1});"), \
            "a note on a claim under legal hold was withdrawn"
        assert count(db, "warranty_claim_notes", f"id = {n1}") == 1, "a held note was deleted"


# @verifies REQ-WARR-11#b
def test_only_the_correction_role_may_withdraw_and_it_reads_no_note():
    with fresh() as db:
        db.run(reg(1))
        n1 = note(db, db.one(claim(1)))
        assert db.refuses(f"SET ROLE warranty_claim_notes_access; SELECT np_warranty_note_withdraw({n1});"), \
            "the notes role, which writes notes, withdrew one"
        assert db.refuses(f"SET ROLE warranty_claim_notes_access; DELETE FROM warranty_claim_notes WHERE id = {n1};"), \
            "the notes role deleted a note directly"
        with plain_role(db) as plain:
            assert db.refuses(f"SET ROLE {plain}; SELECT np_warranty_note_withdraw({n1});"), \
                "a role granted nothing (PUBLIC) withdrew a note"
        assert db.refuses("SET ROLE warranty_claim_notes_correction; SELECT count(*) FROM warranty_claim_notes;"), \
            "the correction role read the notes table"
        assert count(db, "warranty_claim_notes", f"id = {n1}") == 1, "a refused withdrawal deleted the note"


# ---------------------------------------------------------------------------
# REQ-WARR-13, REQ-WARR-14, REQ-WARR-16 — what the registry service stores (OI-PRIV-109)
# The service itself is tested live in infra/warranty/registry/tests/registry.rs.
# ---------------------------------------------------------------------------

def key_of(db: Database, n: int) -> str:
    return db.one(f"SELECT coalesce(encode(owner_public_key, 'hex'), '-') FROM warranty_registrations WHERE helmet_commitment = {com(n)};")


# @verifies REQ-WARR-13#a
def test_owner_key_is_required_while_the_identity_is():
    with fresh() as db:
        assert db.refuses(reg(1, key="NULL")), "a live registration was accepted with no owner key"
        assert db.refuses(reg(1, key="decode(repeat('ee', 31), 'hex')")), "an owner key that is not 32 bytes was accepted"
        db.run(reg(1))
        assert key_of(db, 1) == "01" + "ee" * 31


# @verifies REQ-WARR-13#b
def test_owner_key_goes_with_the_identity():
    with fresh() as db:
        db.run(reg(1) + reg(2) + reg(3))
        db.run(f"SELECT np_warranty_end({com(1)});")
        assert key_of(db, 1) == "-", "the owner key outlived the end"
        db.run(reg(4, prior=2))  # helmet 2 changes hands
        assert key_of(db, 2) == "-", "the previous owner's key outlived the transfer"
        assert key_of(db, 4) != "-" and key_of(db, 3) != "-", "another registration lost its key"
        assert db.refuses(f"UPDATE warranty_registrations SET owner_public_key = decode(repeat('aa', 32), 'hex') "
                          f"WHERE helmet_commitment = {com(1)};"), "an ended registration's key was written back"
        held = db.one(claim(3, "IN_PROGRESS", "TRUE"))
        db.run(f"SELECT np_warranty_end({com(3)});")
        assert key_of(db, 3) != "-", "the key went while a claim of the registration was held (it is part of the identity)"
        db.run(f"UPDATE warranty_claims SET legal_hold = FALSE WHERE id = {held}; SELECT np_warranty_expire();")
        assert key_of(db, 3) == "-", "the key was not removed with the identity once the hold ended"


# @verifies REQ-WARR-13#e
def test_a_signed_end_leaves_its_receipt_and_the_receipt_is_final():
    with fresh() as db:
        db.run(reg(1) + reg(2))
        receipt = "decode(repeat('5a', 32), 'hex')"
        assert db.one(f"SELECT np_warranty_end_signed({com(1)}, {receipt});") == "ended"
        assert db.one(f"SELECT encode(end_receipt, 'hex') FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "5a" * 32
        assert key_of(db, 1) == "-" and identity_of(db, 1) == ["-", "-", "-"], "a signed end did not remove the identity"
        assert db.one(f"SELECT np_warranty_end_signed({com(1)}, decode(repeat('6b', 32), 'hex'));") == "ended"
        assert db.one(f"SELECT encode(end_receipt, 'hex') FROM warranty_registrations WHERE helmet_commitment = {com(1)};") == "5a" * 32, \
            "a second end replaced the receipt of the first"
        assert db.refuses(f"UPDATE warranty_registrations SET end_receipt = decode(repeat('6b', 32), 'hex') WHERE helmet_commitment = {com(1)};"), \
            "an end receipt was changed"
        assert db.refuses(f"UPDATE warranty_registrations SET end_receipt = {receipt} WHERE helmet_commitment = {com(2)};"), \
            "a live registration took an end receipt"


def link(n: int) -> str:
    return f"decode('{n:02x}' || repeat('1c', 31), 'hex')"


# @verifies REQ-WARR-14#b,c
def test_one_live_end_link_per_live_registration():
    with fresh() as db:
        db.run(reg(1, email="'Owner@Example.invalid'") + reg(2, email="'owner@example.invalid'")
               + reg(3, email="'other@example.invalid'"))
        cands = {r[0] for r in db.run(f"SELECT c.registration_id IN ({rid(1)}, {rid(2)}), c.device_model "
                                      "FROM np_warranty_end_link_candidates(' OWNER@example.invalid ') c;")}
        assert cands == {"t"} and len(db.run("SELECT 1 FROM np_warranty_end_link_candidates(' OWNER@example.invalid ');")) == 2, \
            "the registrations a recovery request reaches are not the two with that email"
        assert db.one(f"SELECT np_warranty_end_link_put({rid(1)}, {link(1)});") == "t"
        assert db.one(f"SELECT expires_on = CURRENT_DATE + 1 FROM warranty_end_links WHERE registration_id = {rid(1)};") == "t", \
            "a link does not expire at the end of the day after it was issued"
        assert db.one(f"SELECT np_warranty_end_link_put({rid(1)}, {link(9)});") == "f", "a second live link was issued"
        assert count(db, "warranty_end_links") == 1
        cands = [r[0] for r in db.run(f"SELECT registration_id = {rid(2)} FROM np_warranty_end_link_candidates('owner@example.invalid');")]
        assert cands == ["t"], "a registration with a live link is still a candidate"
        # Only the digest is kept: the table holds the bytes passed, nothing derived from the registration or the email.
        assert db.one("SELECT encode(link_digest, 'hex') FROM warranty_end_links;") == "01" + "1c" * 31
        db.run(f"SELECT np_warranty_end({com(3)});")
        assert db.one(f"SELECT np_warranty_end_link_put({rid(3)}, {link(3)});") == "f", "an ended registration was issued a link"


# @verifies REQ-WARR-14#d,e
def test_an_end_link_ends_once_and_expires():
    with fresh() as db:
        db.run(reg(1) + reg(2) + reg(3))
        db.run(f"SELECT np_warranty_end_link_put({rid(1)}, {link(1)}); SELECT np_warranty_end_link_put({rid(2)}, {link(2)});"
               f"SELECT np_warranty_end_link_put({rid(3)}, {link(3)});")
        assert db.one(f"SELECT np_warranty_end_link_follow({link(1)});") == "ended"
        assert identity_of(db, 1) == ["-", "-", "-"] and key_of(db, 1) == "-", "following the link did not end the registration"
        assert db.one(f"SELECT coalesce(np_warranty_end_link_follow({link(1)}), 'refused');") == "refused", "a link worked twice"
        assert db.one(f"SELECT coalesce(np_warranty_end_link_follow({link(7)}), 'refused');") == "refused", "an unknown link worked"
        # Link 2 runs out: it no longer ends anything, the job removes it, and a new one may be issued.
        db.run(f"UPDATE warranty_end_links SET expires_on = CURRENT_DATE - 1 WHERE registration_id = {rid(2)};")
        assert db.one(f"SELECT coalesce(np_warranty_end_link_follow({link(2)}), 'refused');") == "refused", "an expired link worked"
        assert identity_of(db, 2) != ["-", "-", "-"], "an expired link ended its registration"
        db.run("SELECT np_warranty_expire();")
        assert count(db, "warranty_end_links", f"registration_id = {rid(2)}") == 0, "the job kept an expired link"
        assert db.one(f"SELECT np_warranty_end_link_put({rid(2)}, {link(8)});") == "t", "no new link after the old one expired"
        # A registration released another way (here, by the signed end) takes its live link with it.
        db.run(f"SELECT np_warranty_end_signed({com(3)}, decode(repeat('5a', 32), 'hex'));")
        assert count(db, "warranty_end_links", f"registration_id = {rid(3)}") == 0, "an ended registration kept its live link"


# ---------------------------------------------------------------------------
# REQ-WARR-18 — the registry holds nothing the fleet keys a helmet on (OI-PRIV-118)
# ---------------------------------------------------------------------------

# @verifies REQ-WARR-18#a,b
def test_registry_holds_no_fleet_key_and_names_a_helmet_only_by_its_commitment():
    with fresh() as db:
        cols = [r[0] for r in db.run("SELECT table_name || '.' || column_name FROM information_schema.columns "
                                     "WHERE table_schema = 'public';")]
        assert cols, "the registry has no column at all"
        linked = [c for c in cols if any(k in c.split(".")[1] for k in ("token", "serial", "helmet_id", "device_id", "uid"))]
        assert linked == [], f"registry columns the fleet could join on: {linked}"
        # The commitment is 32 bytes, required and unique: one registration per commitment, stored as given.
        db.run(reg(1))
        assert db.one(f"SELECT encode(helmet_commitment, 'hex') FROM warranty_registrations;") == f"{1:064x}"
        assert db.refuses(reg(1).replace(dig(1), dig(7))), "two registrations hold one commitment"
        assert db.refuses(reg(2).replace(com(2), "decode('ab', 'hex')")), "a commitment that is not 32 bytes was stored"
        assert db.refuses(reg(3).replace(com(3), "NULL")), "a registration with no commitment was stored"


# ---------------------------------------------------------------------------
# Self-test: each test fails on a schema with its rule broken
# ---------------------------------------------------------------------------

# (test, [(old, new), ...]) — every edit must apply to the production schema.
MUTANTS: list[tuple[str, list[tuple[str, str]]]] = [
    ("test_registration_date_is_expiry_plus_market_period",
     [("make_interval(months => months)", "make_interval(months => 0)")]),
    ("test_market_without_period_is_refused",
     [("REFERENCES warranty_retention_policy(market) ON DELETE RESTRICT", ""),
      ("RAISE EXCEPTION 'no retention period is set for market %', NEW.market;", "months := 0;")]),
    # One mutant per protection, so each is shown to be load-bearing on its own.
    ("test_period_without_its_source_is_refused",
     [("TEXT          NOT NULL CHECK (btrim(registration_period_source) <> '')", "TEXT          NOT NULL")]),
    ("test_period_without_its_source_is_refused",
     [("note_period_source                TEXT          NOT NULL CHECK", "note_period_source                TEXT          CHECK")]),
    ("test_period_without_its_source_is_refused",
     [("TEXT          NOT NULL CHECK (btrim(contact_floor_source) <> '')", "TEXT          NOT NULL")]),
    ("test_period_without_its_source_is_refused",
     [("confirmed_by                      VARCHAR(128)  NOT NULL CHECK", "confirmed_by                      VARCHAR(128)  CHECK")]),
    ("test_period_without_its_source_is_refused",
     [("confirmed_on                      DATE          NOT NULL", "confirmed_on                      DATE")]),
    ("test_changed_period_needs_a_new_source",
     [("CREATE TRIGGER warranty_policy_source BEFORE UPDATE ON warranty_retention_policy\n"
       "    FOR EACH ROW EXECUTE FUNCTION np_warranty_policy_source();", "")]),
    ("test_changed_period_needs_a_new_source",
     [("        RAISE EXCEPTION 'market %: the note period changed without a new source', NEW.market;", "        NULL;")]),
    ("test_changed_period_needs_a_new_source",
     [("        RAISE EXCEPTION 'market %: a period changed without a new confirmation day', NEW.market;", "        NULL;")]),
    ("test_job_deletes_expired_registration_unless_claim_open_or_held",
     [("AND (c.legal_hold OR c.claim_status IN ('OPEN', 'IN_PROGRESS')));", "AND c.claim_status IN ('OPEN', 'IN_PROGRESS'));")]),
    ("test_note_date_follows_claim_resolution",
     [("CREATE TRIGGER warranty_claim_notes_follow AFTER UPDATE ON warranty_claims\n"
       "    FOR EACH ROW EXECUTE FUNCTION np_warranty_claim_notes_follow();", "")]),
    ("test_job_deletes_expired_notes_unless_claim_held",
     [("       AND NOT EXISTS (SELECT 1 FROM warranty_claims c WHERE c.id = n.claim_id AND c.legal_hold);", ";")]),
    ("test_claim_and_notes_go_with_their_registration",
     [("REFERENCES warranty_claims(id) ON DELETE CASCADE", "REFERENCES warranty_claims(id)")]),
    ("test_erasure_removes_registration_claims_and_notes",
     [("registration_id      BIGINT       NOT NULL REFERENCES warranty_registrations(id) ON DELETE CASCADE,\n    -- What failed",
       "registration_id      BIGINT       NOT NULL REFERENCES warranty_registrations(id),\n    -- What failed"),
      ("    DELETE FROM warranty_claims WHERE registration_id = rid AND NOT legal_hold;\n", "")]),
    ("test_erasure_under_hold_keeps_only_what_is_held",
     [("DELETE FROM warranty_claims WHERE registration_id = rid AND NOT legal_hold;",
       "DELETE FROM warranty_claims WHERE registration_id = rid;")]),
    ("test_transfer_marks_previous_registration_and_turns_contact_off",
     [("     WHERE transfer_digest = p_prior_digest\n", "     WHERE FALSE\n")]),
    ("test_transfer_marks_previous_registration_and_turns_contact_off",
     [("       SET transferred_on = CURRENT_DATE, support_contact_ok = FALSE\n     WHERE transfer_digest",
       "       SET transferred_on = CURRENT_DATE\n     WHERE transfer_digest")]),
    ("test_transfer_marks_previous_registration_and_turns_contact_off",
     [("       AND transferred_on IS NULL;\n    marked := FOUND;", ";\n    marked := FOUND;")]),
    ("test_transfer_marks_previous_registration_and_turns_contact_off",
     [("    transfer_digest      BYTEA        NOT NULL UNIQUE CHECK", "    transfer_digest      BYTEA        NOT NULL CHECK")]),
    ("test_transfer_removes_identity_unless_held",
     [("       AND NOT EXISTS (SELECT 1 FROM warranty_claims c WHERE c.registration_id = r.id AND c.legal_hold);\n    DELETE FROM warranty_end_links",
       ";\n    DELETE FROM warranty_end_links")]),
    ("test_transferred_registration_kept_until_its_date",
     [("    marked := FOUND;\n    PERFORM np_warranty_clear_released_identity();",
       "    marked := FOUND;\n    DELETE FROM warranty_registrations WHERE transferred_on IS NOT NULL;")]),
    ("test_only_a_transferred_registration_may_lack_identity",
     [("    CONSTRAINT identity_until_released CHECK (transferred_on IS NOT NULL OR ended_on IS NOT NULL OR (registered_name IS NOT NULL AND registered_email IS NOT NULL AND owner_public_key IS NOT NULL)),\n", "")]),
    # REQ-WARR-08: one mutant per protection.
    ("test_ending_removes_identity_at_once",
     [("     WHERE (r.transferred_on IS NOT NULL OR r.ended_on IS NOT NULL)", "     WHERE r.transferred_on IS NOT NULL")]),
    ("test_ending_removes_identity_at_once",
     [("CREATE TRIGGER warranty_released_is_final BEFORE UPDATE ON warranty_registrations\n"
       "    FOR EACH ROW EXECUTE FUNCTION np_warranty_released_is_final();", "")]),
    ("test_ending_removes_identity_at_once",
     [("    CONSTRAINT no_contact_once_released CHECK ((transferred_on IS NULL AND ended_on IS NULL) OR NOT support_contact_ok)\n", ""),
      ("identity_until_released CHECK (transferred_on IS NOT NULL OR ended_on IS NOT NULL OR (registered_name IS NOT NULL AND registered_email IS NOT NULL AND owner_public_key IS NOT NULL)),",
       "identity_until_released CHECK (transferred_on IS NOT NULL OR ended_on IS NOT NULL OR (registered_name IS NOT NULL AND registered_email IS NOT NULL AND owner_public_key IS NOT NULL))")]),
    ("test_ending_removes_identity_at_once",
     [("        RAISE EXCEPTION 'no registration holds this commitment';", "        RETURN 'ended';")]),
    ("test_ending_under_hold_defers_removal",
     [("       AND NOT EXISTS (SELECT 1 FROM warranty_claims c WHERE c.registration_id = r.id AND c.legal_hold);\n    DELETE FROM warranty_end_links",
       ";\n    DELETE FROM warranty_end_links")]),
    ("test_ended_registration_kept_until_its_date",
     [("    PERFORM np_warranty_clear_released_identity();\n    IF EXISTS",
       "    DELETE FROM warranty_registrations WHERE id = rid;\n    IF EXISTS")]),
    # REQ-WARR-09.
    ("test_registration_contact_joins_safety_list",
     [("CREATE TRIGGER warranty_safety_notice_copy AFTER INSERT ON warranty_registrations\n"
       "    FOR EACH ROW EXECUTE FUNCTION np_warranty_safety_notice_copy();", "")]),
    ("test_registration_contact_joins_safety_list",
     [("    ON CONFLICT (contact_email) DO UPDATE\n        SET contact_name = EXCLUDED.contact_name, contact_address = EXCLUDED.contact_address;",
       "    ON CONFLICT (contact_email) DO NOTHING;")]),
    ("test_safety_list_holds_contact_details_only",
     [("    contact_address      TEXT\n);", "    contact_address      TEXT,\n    listed_on            DATE         NOT NULL DEFAULT CURRENT_DATE\n);")]),
    ("test_safety_list_holds_contact_details_only",
     [("    contact_address      TEXT\n);",
       "    contact_address      TEXT,\n    serial_number        VARCHAR(32)\n);")]),
    ("test_safety_list_key_and_order_tie_nothing",
     [("    contact_key          UUID         PRIMARY KEY DEFAULT gen_random_uuid(),", "    contact_key          BIGSERIAL    PRIMARY KEY,")]),
    ("test_safety_list_key_and_order_tie_nothing",
     [("    PERFORM np_warranty_safety_notice_shuffle();\n", "")]),
    ("test_safety_list_key_and_order_tie_nothing",
     [("array_agg(c ORDER BY random())", "array_agg(c ORDER BY c.contact_email)")]),
    ("test_safety_list_outlives_registration",
     [("    DELETE FROM warranty_registrations WHERE id = rid;\n    RETURN 'erased';",
       "    DELETE FROM warranty_safety_notice_contacts WHERE contact_email IN (SELECT lower(btrim(registered_email)) "
       "FROM warranty_registrations WHERE id = rid);\n"
       "    DELETE FROM warranty_registrations WHERE id = rid;\n    RETURN 'erased';")]),
    # One mutant per protection of the complaint_ref, so each is shown to be load-bearing.
    ("test_every_claim_gets_its_own_complaint_ref",
     [("complaint_ref        UUID         NOT NULL DEFAULT gen_random_uuid() UNIQUE",
       "complaint_ref        UUID         DEFAULT gen_random_uuid() UNIQUE")]),
    ("test_every_claim_gets_its_own_complaint_ref",
     [("complaint_ref        UUID         NOT NULL DEFAULT gen_random_uuid() UNIQUE",
       "complaint_ref        UUID         NOT NULL DEFAULT gen_random_uuid()")]),
    ("test_withdrawal_removes_only_that_note_and_names_the_complaint_record",
     [("    DELETE FROM warranty_claim_notes WHERE id = p_note_id;\n    RETURN ref;",
       "    DELETE FROM warranty_claim_notes n USING warranty_claim_notes m WHERE m.id = p_note_id AND n.claim_id = m.claim_id;\n    RETURN ref;")]),
    ("test_withdrawal_is_refused_while_the_claim_is_held",
     [("     WHERE n.id = p_note_id AND NOT c.legal_hold;", "     WHERE n.id = p_note_id;")]),
    ("test_only_the_correction_role_may_withdraw_and_it_reads_no_note",
     [("REVOKE ALL ON FUNCTION np_warranty_note_withdraw(BIGINT) FROM PUBLIC;\n", "")]),
    ("test_only_the_correction_role_may_withdraw_and_it_reads_no_note",
     [("GRANT EXECUTE ON FUNCTION np_warranty_note_withdraw(BIGINT) TO warranty_claim_notes_correction;",
       "GRANT EXECUTE ON FUNCTION np_warranty_note_withdraw(BIGINT) TO warranty_claim_notes_correction, warranty_claim_notes_access;")]),
    ("test_only_the_correction_role_may_withdraw_and_it_reads_no_note",
     [("GRANT SELECT, INSERT ON warranty_claim_notes TO warranty_claim_notes_access;",
       "GRANT SELECT, INSERT, DELETE ON warranty_claim_notes TO warranty_claim_notes_access;")]),
    ("test_only_the_correction_role_may_withdraw_and_it_reads_no_note",
     [("GRANT EXECUTE ON FUNCTION np_warranty_note_withdraw(BIGINT) TO warranty_claim_notes_correction;",
       "GRANT EXECUTE ON FUNCTION np_warranty_note_withdraw(BIGINT) TO warranty_claim_notes_correction;\n"
       "GRANT SELECT ON warranty_claim_notes TO warranty_claim_notes_correction;")]),
    # REQ-WARR-13, REQ-WARR-14 (OI-PRIV-109): one mutant per protection.
    ("test_owner_key_is_required_while_the_identity_is",
     [("registered_email IS NOT NULL AND owner_public_key IS NOT NULL)),", "registered_email IS NOT NULL)),")]),
    ("test_owner_key_is_required_while_the_identity_is",
     [("CHECK (owner_public_key IS NULL OR octet_length(owner_public_key) = 32)", "")]),
    ("test_owner_key_goes_with_the_identity",
     [(", owner_public_key = NULL\n", "\n")]),
    ("test_owner_key_goes_with_the_identity",
     [("         OR (OLD.owner_public_key IS NULL AND NEW.owner_public_key IS NOT NULL)) THEN", ") THEN")]),
    ("test_a_signed_end_leaves_its_receipt_and_the_receipt_is_final",
     [("end_receipt = COALESCE(end_receipt, p_receipt)", "end_receipt = p_receipt")]),
    ("test_a_signed_end_leaves_its_receipt_and_the_receipt_is_final",
     [("    IF OLD.end_receipt IS NOT NULL AND NEW.end_receipt IS DISTINCT FROM OLD.end_receipt THEN\n"
       "        RAISE EXCEPTION 'an end receipt cannot be changed';\n    END IF;\n", "")]),
    ("test_a_signed_end_leaves_its_receipt_and_the_receipt_is_final",
     [("    CONSTRAINT receipt_only_when_ended CHECK (end_receipt IS NULL OR ended_on IS NOT NULL),\n", "")]),
    ("test_one_live_end_link_per_live_registration",
     [("    ON CONFLICT (registration_id) DO NOTHING;", "    ON CONFLICT (registration_id) DO UPDATE SET link_digest = EXCLUDED.link_digest;")]),
    ("test_one_live_end_link_per_live_registration",
     [("VALUES (p_digest, p_registration, CURRENT_DATE + 1)", "VALUES (p_digest, p_registration, CURRENT_DATE + 30)")]),
    ("test_one_live_end_link_per_live_registration",
     [("                    WHERE id = p_registration AND ended_on IS NULL AND transferred_on IS NULL) THEN",
       "                    WHERE id = p_registration) THEN")]),
    ("test_one_live_end_link_per_live_registration",
     [("     WHERE lower(btrim(r.registered_email)) = lower(btrim(p_email))", "     WHERE r.registered_email = p_email")]),
    ("test_an_end_link_ends_once_and_expires",
     [("    DELETE FROM warranty_end_links WHERE link_digest = p_digest AND expires_on >= CURRENT_DATE\n",
       "    SELECT registration_id INTO rid FROM warranty_end_links WHERE link_digest = p_digest;\n"
       "    SELECT helmet_commitment INTO c FROM warranty_registrations WHERE id = rid;\n    RETURN np_warranty_end(c);\n"
       "    DELETE FROM warranty_end_links WHERE link_digest = p_digest\n")]),
    ("test_an_end_link_ends_once_and_expires",
     [("    DELETE FROM warranty_end_links WHERE link_digest = p_digest AND expires_on >= CURRENT_DATE\n",
       "    DELETE FROM warranty_end_links WHERE link_digest = p_digest\n")]),
    ("test_an_end_link_ends_once_and_expires",
     [("    DELETE FROM warranty_end_links WHERE expires_on < CURRENT_DATE;\n    -- Transferred", "    -- Transferred")]),
    ("test_an_end_link_ends_once_and_expires",
     [("    DELETE FROM warranty_end_links l\n     USING warranty_registrations r\n", "    SELECT FROM warranty_end_links l, warranty_registrations r\n")]),
    # REQ-WARR-18 (OI-PRIV-118): the registry keeps a fleet key again, or loses the commitment's rules.
    ("test_registry_holds_no_fleet_key_and_names_a_helmet_only_by_its_commitment",
     [("    device_model         VARCHAR(32)  NOT NULL,\n    -- Identity.",
       "    serial_number        VARCHAR(32),\n    device_model         VARCHAR(32)  NOT NULL,\n    -- Identity.")]),
    ("test_registry_holds_no_fleet_key_and_names_a_helmet_only_by_its_commitment",
     [("    device_model         VARCHAR(32)  NOT NULL,\n    -- Identity.",
       "    warranty_token       BYTEA,\n    device_model         VARCHAR(32)  NOT NULL,\n    -- Identity.")]),
    ("test_registry_holds_no_fleet_key_and_names_a_helmet_only_by_its_commitment",
     [("    helmet_commitment    BYTEA        NOT NULL UNIQUE CHECK (octet_length(helmet_commitment) = 32),",
       "    helmet_commitment    BYTEA        NOT NULL CHECK (octet_length(helmet_commitment) = 32),")]),
    ("test_registry_holds_no_fleet_key_and_names_a_helmet_only_by_its_commitment",
     [("    helmet_commitment    BYTEA        NOT NULL UNIQUE CHECK (octet_length(helmet_commitment) = 32),",
       "    helmet_commitment    BYTEA        NOT NULL UNIQUE,")]),
]


def tests() -> list[tuple[str, callable]]:
    return [(n, f) for n, f in globals().items() if n.startswith("test_") and callable(f)]


def run_tests(selected: list[tuple[str, callable]], quiet: bool = False) -> list[tuple[str, str]]:
    failed = []
    for name, fn in selected:
        try:
            fn()
            if not quiet:
                print(f"  PASS  {name}")
        except AssertionError as e:
            failed.append((name, str(e)))
            if not quiet:
                print(f"  FAIL  {name}\n          <<< {e}")
    return failed


def self_test() -> int:
    global _schema_text
    production = SCHEMA_PATH.read_text(encoding="utf-8")
    by_name = dict(tests())
    problems = []
    covered = {name for name, _ in MUTANTS}
    for name in sorted(set(by_name) - covered):
        problems.append(f"{name} has no mutant: nothing proves it can fail")
    print("Warranty lifecycle self-test (OI-PRIV-54): each test against the schema with its rule broken\n")
    for name, edits in MUTANTS:
        text = production
        for old, new in edits:
            if old not in text:
                problems.append(f"{name}: mutant is stale, {old[:60]!r} is not in the schema")
                break
            text = text.replace(old, new, 1)
        else:
            # A mutant that does not load would fail its test for the wrong reason.
            probe = "np_warranty_probe_" + uuid.uuid4().hex[:8]
            admin = Database(admin_url())
            admin.run(f"CREATE DATABASE {probe};")
            try:
                loads = psql(url_for(probe), text).returncode == 0
            finally:
                admin.run(f"DROP DATABASE IF EXISTS {probe} WITH (FORCE);")
            if not loads:
                problems.append(f"{name}: its mutant schema does not load, so its failure proves nothing")
                print(f"  FAIL  {name}: mutant does not load")
                continue
            _schema_text = text
            if run_tests([(name, by_name[name])], quiet=True):
                print(f"  PASS  {name} fails on its mutant")
            else:
                problems.append(f"{name} passed on a schema with its rule broken")
                print(f"  FAIL  {name} passed on its mutant")
    _schema_text = None
    control = run_tests(tests(), quiet=True)
    for name, err in control:
        problems.append(f"control: {name} fails on the production schema: {err[:120]}")
    print()
    if problems:
        print(f"SELF-TEST FAIL — {len(problems)} problem(s):")
        for p in problems:
            print(f"  {p}")
        return 1
    print(f"SELF-TEST PASS — {len(MUTANTS)} mutant(s) caught; every test passes on the production schema.")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Warranty registry lifecycle tests (OI-PRIV-54)")
    ap.add_argument("--self-test", action="store_true", help="Prove each test fails on a schema with its rule broken")
    args = ap.parse_args()
    admin_url()  # fail now, not per test, when there is no server
    if args.self_test:
        return self_test()
    print("NeurOne warranty registry lifecycle tests — OI-PRIV-54, OI-PRIV-103, OI-PRIV-86, OI-PRIV-109 (REQ-WARR-05 to REQ-WARR-09, REQ-WARR-11, REQ-WARR-13, REQ-WARR-14, REQ-WARR-16)")
    print(f"Schema: {SCHEMA_PATH}\n")
    all_tests = tests()
    failed = run_tests(all_tests)
    print()
    if failed:
        print(f"RESULT: FAIL — {len(failed)} of {len(all_tests)} test(s) failed")
        return 1
    print(f"RESULT: PASS — {len(all_tests)} test(s) passed on a live PostgreSQL")
    return 0


if __name__ == "__main__":
    sys.exit(main())

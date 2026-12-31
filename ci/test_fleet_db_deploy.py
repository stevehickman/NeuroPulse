#!/usr/bin/env python3
"""The SHDR fleet database's deployment audits its readers, never an arriving upload, and keeps the month keys out of
every backup, and only the return to the helmet and a claim's handling read the predicted faults (NP-INFRA-001 §3.4
items 5 and 6; REQ-SHDR-23, REQ-SHDR-26 (d); OI-PRIV-76 (b), OI-PRIV-123 (8)).

The ingest checks the server settings it can read for itself (settings.rs, REQ-SHDR-15). What it cannot see is in the
reference files under infra/fleet/ingest/deploy/, and this gate holds them to the rules:

  D1  pgaudit.conf loads pgaudit, audits through the object-audit role np_auditor, turns session auditing off
      (pgaudit.log = 'none', which the ingest also requires of its own session), logs no statement text and no
      values (pgaudit.log_statement = off, pgaudit.log_parameter = off), and puts the user and the time on every
      line (log_line_prefix with %u and %m): who, when, which table, and nothing a reader typed;
  D2  audit.sql makes np_auditor a role nobody logs in as or is granted, gives it every privilege on the SHDR tables,
      and on staging only what the month's batch does once a month: SELECT and DELETE on np_stage.sealed, never
      INSERT (each upload makes one), nothing but writes on np_stage.batches (each upload reads it), and no USAGE on
      the np_stage schema (the ingest refuses a server where another role reaches it);
  D3  the reference key directory (ingest.env, NP_INGEST_KEY_DIR) is outside PostgreSQL's data directory and is
      listed in backup-exclude.txt;
  D4  month-keys.rules logs reads, writes and attribute changes in that directory by every account but the ingest's;
  D5  roles.sql, in one transaction, takes predictions and predictions_for_claims back from the ingest and the readers
      after the grants on every table, gives np_prediction_return SELECT on predictions and nothing else and
      np_claims_reader (never a login) SELECT on predictions_for_claims and nothing else, and gives the return's login,
      and no other, no audit role.

On a live server with pgaudit (`--live`, or whenever pgaudit is installed; CI installs it), it loads the schema, the
batch writer, roles.sql and audit.sql under postgresql.conf and pgaudit.conf, and asks the server's own log:

  L1  a reader's SELECT on the SHDR tables is logged, under the reader's name, with neither the statement nor the
      device token it named;
  L2  staging an upload, as the ingest does it, writes no audit line and no line naming the device;
  L3  a superuser's SELECT on np_stage.sealed is logged;
  L4  the month's batch is logged, and no line names the device;
  L5  every SHDR table and view is audited for SELECT, INSERT, UPDATE and DELETE, np_auditor cannot log in and has no
      members, and no role but the ingest and the superusers reaches np_stage;
  L6  no role but np_prediction_return holds any right on predictions, which is SELECT, none but np_claims_reader and
      its members on predictions_for_claims, likewise, and neither of the two holds a right on any other table;
  L7  the return's read of predictions writes no audit line (it happens at every admitted upload), a claims handler's
      read of the view is logged under their name without the device token, a superuser's read of predictions is logged,
      and the return, a reader and a claims handler are each refused what L6 says they do not hold.

`--self-test` breaks each rule on a copy of the files, one way at a time, and shows the check goes red, statically and
(with pgaudit) on the live server.

Usage: python3 ci/test_fleet_db_deploy.py [--live] [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_fleet_db_deploy.py --self-test --live
CI-Self-Test-Reads-Tree: each case copies the real deploy files and breaks the copy in one way, so the real files are the base the mutants are made from
CI-Scan-Probe: external — the live checks need a PostgreSQL server with pgaudit
CI-Scans: the fleet database's reference deployment files, for audit settings, audit grants, the key directory's backup exclusion and read audit, and who reads the predictions (D1-D5), and the same files on a live PostgreSQL with pgaudit (L1-L7)
CI-Scan-Paths: infra/fleet/ingest/deploy/** infra/fleet/ingest/shdr_batch_writer.sql ci/shdr/shdr_fleet_schema.sql
"""
# @verifies-file REQ-SHDR-23#a,c REQ-SHDR-26#d
from __future__ import annotations

import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEPLOY = os.path.join(ROOT, "infra", "fleet", "ingest", "deploy")
SCHEMA = os.path.join(ROOT, "ci", "shdr", "shdr_fleet_schema.sql")
WRITER = os.path.join(ROOT, "infra", "fleet", "ingest", "shdr_batch_writer.sql")
FILES = ("postgresql.conf", "pgaudit.conf", "roles.sql", "audit.sql", "ingest.env", "backup-exclude.txt",
         "month-keys.rules")
PG_DATA_ROOT = "/var/lib/postgresql"   # Debian and Ubuntu's data directory root; a key directory under it is in pg backups
TOKEN = "5ee1" * 16                     # the device token the live checks look for in the log


def load() -> dict[str, str]:
    return {f: open(os.path.join(DEPLOY, f)).read() for f in FILES}


def conf(text: str) -> dict[str, str]:
    """name -> value of a postgresql.conf-style file (last setting wins, quotes removed)."""
    out = {}
    for line in text.splitlines():
        m = re.match(r"\s*([A-Za-z_.]+)\s*=\s*('(?:[^']*)'|[^#\s]+)", line)
        if m:
            out[m.group(1)] = m.group(2).strip("'")
    return out


def sql_code(text: str) -> str:
    """SQL with comments removed and whitespace collapsed, upper-cased."""
    return re.sub(r"\s+", " ", re.sub(r"--[^\n]*", "", text)).upper()


def key_dir(files: dict[str, str]) -> str:
    m = re.search(r"^NP_INGEST_KEY_DIR=(\S+)", files["ingest.env"], re.M)
    return m.group(1) if m else ""


# ── Static checks ─────────────────────────────────────────────────────────────

def d1(files: dict[str, str]) -> list[str]:
    c, bad = conf(files["pgaudit.conf"]), []
    if "pgaudit" not in [x.strip() for x in c.get("shared_preload_libraries", "").split(",")]:
        bad.append("D1 pgaudit.conf does not preload pgaudit")
    if c.get("pgaudit.role") != "np_auditor":
        bad.append("D1 pgaudit.role is not np_auditor")
    if c.get("pgaudit.log", "") not in ("", "none"):
        bad.append(f"D1 pgaudit.log = '{c.get('pgaudit.log')}': session auditing would log the ingest's statements")
    for k in ("pgaudit.log_statement", "pgaudit.log_parameter"):
        if c.get(k) != "off":
            bad.append(f"D1 {k} is not off: the audit line would carry what the reader typed, device tokens included")
    prefix = c.get("log_line_prefix", "")
    if "%u" not in prefix or "%m" not in prefix:
        bad.append("D1 log_line_prefix lacks %u or %m: an audit line would not say who or when")
    return bad


def d2(files: dict[str, str]) -> list[str]:
    s, bad = sql_code(files["audit.sql"]), []
    if not re.search(r"CREATE ROLE NP_AUDITOR NOLOGIN", s) or not re.search(r"ALTER ROLE NP_AUDITOR NOLOGIN", s):
        bad.append("D2 np_auditor is not made and held NOLOGIN")
    if re.search(r"GRANT NP_AUDITOR TO", s) or re.search(r"NP_AUDITOR [^;]*\bLOGIN\b", s.replace("NOLOGIN", "")):
        bad.append("D2 np_auditor can log in or is granted to a role")
    if "GRANT SELECT, INSERT, UPDATE, DELETE ON ALL TABLES IN SCHEMA PUBLIC TO NP_AUDITOR" not in s:
        bad.append("D2 np_auditor does not hold every privilege on the SHDR tables")
    for m in re.finditer(r"GRANT ([A-Z, ]+) ON (?:TABLE )?NP_STAGE\.(\w+) TO NP_AUDITOR", s):
        privs = {p.strip() for p in m.group(1).split(",")}
        if m.group(2) == "SEALED" and "INSERT" in privs | ({"INSERT"} if "ALL" in privs else set()):
            bad.append("D2 np_auditor holds INSERT on np_stage.sealed: every upload would write a dated audit line")
        if m.group(2) == "BATCHES" and privs & {"SELECT", "ALL"}:
            bad.append("D2 np_auditor holds SELECT on np_stage.batches: every upload would write a dated audit line")
    if re.search(r"GRANT [A-Z, ]*\b(?:SELECT|ALL)\b[A-Z, ]* ON (?:TABLE )?NP_STAGE\.SEALED TO NP_AUDITOR", s) is None:
        bad.append("D2 np_auditor does not hold SELECT on np_stage.sealed: a look at staging would not be logged")
    if re.search(r"GRANT [^;]*ON SCHEMA NP_STAGE TO NP_AUDITOR", s):
        bad.append("D2 np_auditor holds a right on schema np_stage")
    return bad


def d3(files: dict[str, str]) -> list[str]:
    k, bad = key_dir(files), []
    if not k.startswith("/"):
        return ["D3 ingest.env names no absolute NP_INGEST_KEY_DIR"]
    if os.path.normpath(k).startswith(PG_DATA_ROOT + "/") or os.path.normpath(k) == PG_DATA_ROOT:
        bad.append(f"D3 the key directory {k} is under PostgreSQL's data root {PG_DATA_ROOT}")
    listed = [l.strip().rstrip("/") for l in files["backup-exclude.txt"].splitlines()
              if l.strip() and not l.lstrip().startswith("#")]
    if not any(k == p or k.startswith(p + "/") for p in listed):
        bad.append(f"D3 the key directory {k} is not in backup-exclude.txt")
    return bad


def d4(files: dict[str, str]) -> list[str]:
    k = key_dir(files)
    rules = [l for l in files["month-keys.rules"].splitlines() if l.strip() and not l.lstrip().startswith("#")]
    for r in rules:
        f = dict(re.findall(r"-F (\w+)([!=<>]+\S+)", r) and [(m[0], m[1]) for m in re.findall(r"-F (\w+)([!=<>]+\S+)", r)])
        perm = f.get("perm", "")[1:] if f.get("perm", "").startswith("=") else ""
        if (r.startswith("-a always,exit") and f.get("dir") == "=" + k and "r" in perm and "w" in perm
                and f.get("uid") == "!=np-ingest"):
            return []
    return [f"D4 month-keys.rules has no rule logging access to {k} by every account but np-ingest"]


def d5(files: dict[str, str]) -> list[str]:
    s, bad = sql_code(files["roles.sql"]), []
    if not re.match(r" ?BEGIN;", s) or not re.search(r"COMMIT; ?$", s) or s.count("COMMIT;") != 1:
        bad.append("D5 roles.sql is not one transaction: a grant on every table would reach predictions until its revoke")
    revoke = s.find("REVOKE ALL ON PREDICTIONS, PREDICTIONS_FOR_CLAIMS FROM NP_INGEST, NP_SHDR_READER;")
    if revoke < 0 or s.rfind("ON ALL TABLES IN SCHEMA PUBLIC") > revoke:
        bad.append("D5 predictions are not taken back from np_ingest and np_shdr_reader after the grants on every table")
    for role, rel in (("NP_PREDICTION_RETURN", "PREDICTIONS"), ("NP_CLAIMS_READER", "PREDICTIONS_FOR_CLAIMS")):
        grants = re.findall(rf"GRANT ([^;]*?) TO [^;]*\b{role}\b[^;]*;", s)
        if grants != [f"SELECT ON {rel}"]:
            bad.append(f"D5 {role.lower()} is granted {grants or 'nothing'}, not SELECT on {rel.lower()} alone")
    if "CREATE ROLE NP_CLAIMS_READER NOLOGIN" not in s:
        bad.append("D5 np_claims_reader is not made NOLOGIN: a shared login names nobody in the audit log")
    if re.findall(r"ALTER ROLE (\w+) SET PGAUDIT\.\w+[^;]*;", s) != ["NP_PREDICTION_RETURN"]:
        bad.append("D5 np_prediction_return, and no other role, must be set to have no audit role")
    return bad


STATIC = (d1, d2, d3, d4, d5)


def static_findings(files: dict[str, str]) -> list[str]:
    return [f for check in STATIC for f in check(files)]


# ── Live checks ───────────────────────────────────────────────────────────────

def pg_bin(name: str) -> str:
    found = shutil.which(name)
    if found:
        return found
    for cand in sorted(glob.glob(f"/usr/lib/postgresql/*/bin/{name}"), reverse=True):
        return cand
    raise SystemExit(f"ERROR: {name} not found")


def pgaudit_installed() -> bool:
    try:
        libdir = subprocess.run([pg_bin("pg_config"), "--pkglibdir"], capture_output=True, text=True).stdout.strip()
    except SystemExit:
        return False
    return os.path.exists(os.path.join(libdir, "pgaudit.so"))


class Live:
    """A throwaway server under the given deploy files, the schema and the writer loaded."""

    def __init__(self, files: dict[str, str]) -> None:
        self.dir = tempfile.mkdtemp(prefix="np-fleet-deploy-")
        self.as_pg = ["runuser", "-u", "postgres", "--"] if os.geteuid() == 0 else []
        if self.as_pg:
            shutil.chown(self.dir, "postgres")
        self.data, self.log = os.path.join(self.dir, "data"), os.path.join(self.dir, "pg.log")
        env = dict(os.environ, LC_ALL="C", LANG="C")
        subprocess.run(self.as_pg + [pg_bin("initdb"), "-D", self.data, "-U", "np", "--auth=trust"],
                       check=True, capture_output=True, env=env)
        with open(os.path.join(self.data, "postgresql.conf"), "a") as f:
            f.write("\n" + files["postgresql.conf"] + "\n" + files["pgaudit.conf"] +
                    f"\nlisten_addresses = ''\nunix_socket_directories = '{self.dir}'\n")
        r = subprocess.run(self.as_pg + [pg_bin("pg_ctl"), "-D", self.data, "-l", self.log, "-w", "start"],
                           capture_output=True, text=True, env=env)
        if r.returncode != 0:
            raise RuntimeError(f"the server did not start: {r.stderr}\n{self.read_log(0)}")
        subprocess.run([pg_bin("createdb"), "-h", self.dir, "-U", "np", "shdr"], check=True, capture_output=True)
        for text in (open(SCHEMA).read(), open(WRITER).read(), files["roles.sql"], files["audit.sql"],
                     "CREATE ROLE alice LOGIN; GRANT np_shdr_reader TO alice;"
                     "CREATE ROLE carol LOGIN; GRANT np_claims_reader TO carol;"):
            self.sql("np", text)

    def sql(self, user: str, text: str) -> str:
        r = subprocess.run([pg_bin("psql"), "-h", self.dir, "-U", user, "-d", "shdr", "-X", "-q", "-tA",
                            "-v", "ON_ERROR_STOP=1"], input=text, capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError(f"psql as {user} failed: {r.stderr.strip()}")
        return r.stdout.strip()

    def refused(self, user: str, text: str) -> bool:
        """Whether the server refuses `text` to `user` for want of a right."""
        try:
            self.sql(user, text)
        except RuntimeError as e:
            return "permission denied" in str(e)
        return False

    def mark(self) -> int:
        return os.path.getsize(self.log)

    def read_log(self, since: int) -> list[str]:
        with open(self.log, errors="replace") as f:
            f.seek(since)
            return f.read().splitlines()

    def stop(self) -> None:
        subprocess.run(self.as_pg + [pg_bin("pg_ctl"), "-D", self.data, "-m", "immediate", "stop"], capture_output=True)
        shutil.rmtree(self.dir, ignore_errors=True)


def upload_json() -> str:
    t = "\\x" + TOKEN
    return json.dumps({
        "devices": [{"warranty_token": t, "device_model": "NP-T1-HOME-STD", "hw_revision": "B",
                     "manufacture_date": "2026-01-01", "factory_id": "F1", "record_seq": 7}],
        "power_telemetry": [{"warranty_token": t, "pd_lowest_watts": 65, "pd_negotiation_failures": 0,
                             "supercap_capacitance_f": 22.0}],
    })


def live_findings(files: dict[str, str]) -> list[str]:
    srv, bad = Live(files), []
    try:
        month = srv.sql("np", "SELECT (DATE_TRUNC('month', NOW()) - INTERVAL '1 month')::date;")
        audit = lambda lines: [l for l in lines if "AUDIT:" in l]

        # L2 first, so the token is in no earlier line: the ingest's staging transaction, as lib.rs runs it.
        at = srv.mark()
        srv.sql("np_ingest", f"BEGIN; SELECT np_stage_begin('{month}'); SELECT np_batch_begin();"
                             f" SELECT np_batch_load(0, $j${upload_json()}$j$::jsonb);"
                             f" INSERT INTO np_stage.sealed (month, sealed) VALUES ('{month}', decode(repeat('ab', 1024), 'hex'));"
                             " COMMIT;")
        lines = srv.read_log(at)
        if audit(lines):
            bad.append(f"L2 staging an upload wrote {len(audit(lines))} audit line(s): {audit(lines)[0]}")
        if any(TOKEN in l for l in lines):
            bad.append("L2 staging an upload wrote the device token to the server log")

        # L3: a superuser looks at staging.
        at = srv.mark()
        srv.sql("np", "SELECT count(*) FROM np_stage.sealed;")
        if not any("np_stage.sealed" in l for l in audit(srv.read_log(at))):
            bad.append("L3 a superuser's SELECT on np_stage.sealed was not audited")

        # L4: the month's batch, as lib.rs runs it.
        at = srv.mark()
        srv.sql("np_ingest", f"BEGIN; SELECT np_batch_begin(); SELECT count(*) FROM np_batch_ids('{month}');"
                             f" SELECT count(*) FROM np_batch_fetch('{month}', ARRAY(SELECT np_batch_ids('{month}')));"
                             f" SELECT np_batch_load_many(0, jsonb_build_array($j${upload_json()}$j$::jsonb));"
                             f" SELECT count(*) FROM np_batch_write_part('{month}');"
                             f" SELECT np_batch_finish('{month}'); COMMIT;")
        lines = srv.read_log(at)
        # An append table's INSERT reads nothing, so only an INSERT privilege logs it (an UPDATE reads its target and
        # is logged through SELECT alone).
        if not any("WRITE,INSERT,TABLE,public.power_telemetry" in l for l in audit(lines)):
            bad.append("L4 the month's batch inserted into power_telemetry without an audit line")
        if any(TOKEN in l for l in lines):
            bad.append("L4 the month's batch wrote the device token to the server log")

        # L1: a person reads, naming the device.
        at = srv.mark()
        srv.sql("alice", f"SELECT count(*) FROM devices WHERE warranty_token = '\\x{TOKEN}';")
        lines = audit(srv.read_log(at))
        if not any("public.devices" in l and "alice@" in l for l in lines):
            bad.append("L1 a reader's SELECT on devices was not audited under the reader's name")
        if any(TOKEN in l or "WARRANTY_TOKEN" in l.upper() for l in lines):
            bad.append("L1 the audit line carries the reader's statement or the device token")

        # L5: the catalog.
        missing = srv.sql("np", "SELECT string_agg(c.relname || ':' || p, ' ') FROM pg_class c"
                                " JOIN pg_namespace n ON n.oid = c.relnamespace"
                                " CROSS JOIN unnest(ARRAY['SELECT','INSERT','UPDATE','DELETE']) p"
                                " WHERE n.nspname = 'public' AND c.relkind IN ('r', 'v')"
                                " AND NOT has_table_privilege('np_auditor', c.oid, p);")
        if missing:
            bad.append(f"L5 np_auditor does not audit: {missing}")
        role = srv.sql("np", "SELECT rolcanlogin::text || ' ' || (SELECT count(*) FROM pg_auth_members m"
                             " WHERE m.roleid = r.oid)::text FROM pg_roles r WHERE rolname = 'np_auditor';")
        if role != "false 0":
            bad.append(f"L5 np_auditor can log in or has members ({role or 'missing'})")
        reach = srv.sql("np", "SELECT string_agg(rolname, ', ') FROM pg_roles r WHERE NOT rolsuper"
                              " AND rolname NOT IN ('np_ingest') AND rolname !~ '^pg_'"
                              " AND has_schema_privilege(r.oid, 'np_stage', 'USAGE');")
        if reach:
            bad.append(f"L5 roles other than the ingest reach np_stage: {reach}")

        # L6: who holds what on the predictions, and what else the two roles hold. np_auditor holds every right and is
        # nobody (L5); a superuser is not listed, and is audited (L7).
        rights = ("SELECT r.rolname || ' ' || c.relname || ' ' || p FROM pg_roles r CROSS JOIN pg_class c"
                  " JOIN pg_namespace n ON n.oid = c.relnamespace"
                  " CROSS JOIN unnest(ARRAY['SELECT','INSERT','UPDATE','DELETE','TRUNCATE','REFERENCES','TRIGGER']) p"
                  " WHERE NOT r.rolsuper AND r.rolname <> 'np_auditor' AND r.rolname !~ '^pg_'"
                  " AND n.nspname IN ('public', 'np_stage') AND c.relkind IN ('r', 'v')"
                  " AND (has_table_privilege(r.oid, c.oid, p) OR (p IN ('SELECT','INSERT','UPDATE','REFERENCES')"
                  " AND has_any_column_privilege(r.oid, c.oid, p)))"
                  " AND (c.relname LIKE 'predictions%' OR r.rolname IN ('np_prediction_return', 'np_claims_reader', 'carol'))"
                  " ORDER BY 1;")
        held = set(srv.sql("np", rights).splitlines())
        want = {"np_prediction_return predictions SELECT", "np_claims_reader predictions_for_claims SELECT",
                "carol predictions_for_claims SELECT"}
        if held != want:
            bad.append(f"L6 rights on or beside the predictions: unexpected {sorted(held - want) or 'none'},"
                       f" missing {sorted(want - held) or 'none'}")

        # L7: the two reads as they are made, and what each role is refused. The batch above wrote the device.
        srv.sql("np", "INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version)"
                      f" VALUES ('\\x{TOKEN}', 'HELMET', 'SUPERCAP', 'capacitance_low', 'p1-0');")
        at = srv.mark()
        got = srv.sql("np_prediction_return", "SELECT part_kind, part_type, socket_number, accessory_slot, module_ref,"
                                              f" fault_type, model_version FROM predictions WHERE warranty_token = '\\x{TOKEN}';")
        lines = srv.read_log(at)
        if got != "HELMET|SUPERCAP||||capacitance_low|p1-0":
            bad.append(f"L7 the return did not read the helmet's prediction: {got!r}")
        if audit(lines) or any(TOKEN in l for l in lines):
            bad.append("L7 the return's read of predictions was logged: a line per upload dates every arrival")
        at = srv.mark()
        srv.sql("carol", f"SELECT part_type, fault_type FROM predictions_for_claims WHERE warranty_token = '\\x{TOKEN}';")
        lines = srv.read_log(at)
        if not any("public.predictions_for_claims" in l and "carol@" in l for l in audit(lines)):
            bad.append("L7 a claims handler's read of the view was not audited under their name")
        if any(TOKEN in l for l in lines):
            bad.append("L7 a claims handler's read wrote the device token to the server log")
        at = srv.mark()
        srv.sql("np", "SELECT count(*) FROM predictions;")
        if not any("public.predictions" in l for l in audit(srv.read_log(at))):
            bad.append("L7 a superuser's read of predictions was not audited")
        for user, text in (("np_prediction_return", "SELECT count(*) FROM devices;"),
                           ("np_prediction_return", "SELECT count(*) FROM predictions_for_claims;"),
                           ("np_prediction_return", "DELETE FROM predictions;"),
                           ("carol", "SELECT count(*) FROM predictions;"), ("carol", "SELECT count(*) FROM devices;"),
                           ("carol", "UPDATE predictions_for_claims SET fault_type = 'x';"),
                           ("alice", "SELECT count(*) FROM predictions;"),
                           ("alice", "SELECT count(*) FROM predictions_for_claims;"),
                           ("np_ingest", "SELECT count(*) FROM predictions;"),
                           ("np_ingest", "UPDATE predictions_for_claims SET fault_type = 'x';")):
            if not srv.refused(user, text):
                bad.append(f"L7 {user} was not refused: {text}")
    finally:
        srv.stop()
    return bad


# ── Self-test ─────────────────────────────────────────────────────────────────

def sub(file: str, old: str, new: str):
    def mutate(files: dict[str, str]) -> dict[str, str]:
        assert old in files[file], f"self-test mutation does not apply: {old!r} not in {file}"
        return dict(files, **{file: files[file].replace(old, new, 1)})
    return mutate


STATIC_MUTANTS = [
    ("D1", "pgaudit not preloaded", sub("pgaudit.conf", "shared_preload_libraries = 'pgaudit'", "shared_preload_libraries = ''")),
    ("D1", "another audit role", sub("pgaudit.conf", "pgaudit.role = 'np_auditor'", "pgaudit.role = 'auditor'")),
    ("D1", "session auditing on", sub("pgaudit.conf", "pgaudit.log = 'none'", "pgaudit.log = 'read'")),
    ("D1", "statement text logged", sub("pgaudit.conf", "pgaudit.log_statement = off", "pgaudit.log_statement = on")),
    ("D1", "values logged", sub("pgaudit.conf", "pgaudit.log_parameter = off", "pgaudit.log_parameter = on")),
    ("D1", "no user in the prefix", sub("pgaudit.conf", "%q%u@%d ", "%q%d ")),
    ("D2", "auditor can log in", sub("audit.sql", "CREATE ROLE np_auditor NOLOGIN", "CREATE ROLE np_auditor LOGIN")),
    ("D2", "auditor granted to a person", sub("audit.sql", "REVOKE ALL ON SCHEMA", "GRANT np_auditor TO alice;\nREVOKE ALL ON SCHEMA")),
    ("D2", "SHDR writes not audited", sub("audit.sql", "GRANT SELECT, INSERT, UPDATE, DELETE ON ALL", "GRANT SELECT ON ALL")),
    ("D2", "staging inserts audited", sub("audit.sql", "GRANT SELECT, DELETE ON np_stage.sealed", "GRANT SELECT, INSERT, DELETE ON np_stage.sealed")),
    ("D2", "staging reads not audited", sub("audit.sql", "GRANT SELECT, DELETE ON np_stage.sealed", "GRANT DELETE ON np_stage.sealed")),
    ("D2", "batch-month lookups audited", sub("audit.sql", "GRANT INSERT, UPDATE, DELETE ON np_stage.batches", "GRANT SELECT, INSERT, UPDATE, DELETE ON np_stage.batches")),
    ("D2", "auditor reaches np_stage", sub("audit.sql", "REVOKE ALL ON SCHEMA np_stage FROM np_auditor", "GRANT USAGE ON SCHEMA np_stage TO np_auditor")),
    ("D3", "key directory not excluded", sub("backup-exclude.txt", "\n/var/lib/neurone-fleet-ingest/keys", "\n")),
    ("D3", "key directory in the data root", sub("ingest.env", "NP_INGEST_KEY_DIR=/var/lib/neurone-fleet-ingest/keys", "NP_INGEST_KEY_DIR=/var/lib/postgresql/keys")),
    ("D4", "the ingest's reads not excluded", sub("month-keys.rules", " -F uid!=np-ingest", "")),
    ("D5", "not one transaction", sub("roles.sql", "\nBEGIN;\n", "\n")),
    ("D5", "the ingest keeps predictions", sub("roles.sql", "FROM np_ingest, np_shdr_reader", "FROM np_shdr_reader")),
    ("D5", "a grant on every table after the revoke", sub("roles.sql", "COMMIT;", "GRANT SELECT ON ALL TABLES IN SCHEMA public TO np_shdr_reader;\nCOMMIT;")),
    ("D5", "the return reads a fleet table", sub("roles.sql", "GRANT SELECT ON predictions TO", "GRANT SELECT ON devices TO np_prediction_return;\nGRANT SELECT ON predictions TO")),
    ("D5", "claims read the whole prediction", sub("roles.sql", "GRANT SELECT ON predictions_for_claims TO", "GRANT SELECT ON predictions TO")),
    ("D5", "claims share a login", sub("roles.sql", "CREATE ROLE np_claims_reader NOLOGIN", "CREATE ROLE np_claims_reader LOGIN")),
    ("D5", "readers go unaudited too", sub("roles.sql", "COMMIT;", "ALTER ROLE np_shdr_reader SET pgaudit.role = '';\nCOMMIT;")),
    ("D4", "reads not logged", sub("month-keys.rules", "perm=rwa", "perm=wa")),
]

LIVE_MUTANTS = [
    ("L2", "staging inserts audited", sub("audit.sql", "GRANT SELECT, DELETE ON np_stage.sealed", "GRANT SELECT, INSERT, DELETE ON np_stage.sealed")),
    ("L2", "batch-month lookups audited", sub("audit.sql", "GRANT INSERT, UPDATE, DELETE ON np_stage.batches", "GRANT SELECT, INSERT, UPDATE, DELETE ON np_stage.batches")),
    ("L1", "statement text logged", sub("pgaudit.conf", "pgaudit.log_statement = off", "pgaudit.log_statement = on")),
    ("L1", "no user in the prefix", sub("pgaudit.conf", "%q%u@%d ", "%q%d ")),
    ("L3", "staging reads not audited", sub("audit.sql", "GRANT SELECT, DELETE ON np_stage.sealed", "GRANT DELETE ON np_stage.sealed")),
    ("L4", "SHDR writes not audited", sub("audit.sql", "GRANT SELECT, INSERT, UPDATE, DELETE ON ALL", "GRANT SELECT ON ALL")),
    ("L6", "the ingest keeps predictions", sub("roles.sql", "FROM np_ingest, np_shdr_reader", "FROM np_shdr_reader")),
    ("L6", "the claims view stays writable by the ingest", sub("roles.sql", "REVOKE ALL ON predictions, predictions_for_claims", "REVOKE ALL ON predictions")),
    ("L6", "claims read the fleet tables", sub("roles.sql", "GRANT SELECT ON predictions_for_claims TO np_claims_reader", "GRANT SELECT ON predictions_for_claims, devices TO np_claims_reader")),
    ("L7", "the return's reads audited", sub("roles.sql", "ALTER ROLE np_prediction_return SET pgaudit.role = ''", "ALTER ROLE np_prediction_return SET pgaudit.role = 'np_auditor'")),
    ("L7", "nobody's reads of predictions audited", sub("audit.sql", "GRANT SELECT, DELETE ON np_stage.sealed", "REVOKE ALL ON predictions, predictions_for_claims FROM np_auditor;\nGRANT SELECT, DELETE ON np_stage.sealed")),
    ("L5", "auditor reaches np_stage", sub("audit.sql", "REVOKE ALL ON SCHEMA np_stage FROM np_auditor", "GRANT USAGE ON SCHEMA np_stage TO np_auditor")),
]


def self_test(live: bool) -> int:
    base, failures = load(), 0
    if static_findings(base):
        print(f"FAIL  self-test: the real files are not clean, so no mutant can be told apart: {static_findings(base)}")
        return 1
    cases = [(c, d, m, static_findings) for c, d, m in STATIC_MUTANTS]
    cases += [(c, d, m, live_findings) for c, d, m in LIVE_MUTANTS] if live else []
    for check, desc, mutate, run in cases:
        found = run(mutate(base))
        if any(f.startswith(check) for f in found):
            print(f"PASS  self-test [{check}: {desc}] caught: {[f for f in found if f.startswith(check)][0]}")
        else:
            failures += 1
            print(f"FAIL  self-test [{check}: {desc}] not caught; found: {found or 'nothing'}")
    return failures


def main() -> int:
    args = sys.argv[1:]
    live = "--live" in args or pgaudit_installed()
    if "--live" in args and not pgaudit_installed():
        print("FAIL  --live: pgaudit is not installed for this server (Ubuntu: postgresql-<v>-pgaudit)")
        return 1
    if "--self-test" in args:
        failures = self_test(live)
        print(f"\nFleet database deployment self-test{'' if live else ' (static only: no pgaudit)'}: "
              f"{'PASS' if failures == 0 else f'{failures} FAIL'}")
        return 0 if failures == 0 else 1
    files = load()
    found = static_findings(files) + (live_findings(files) if live else [])
    for f in found:
        print(f"FAIL  {f}")
    checks = "D1-D5" + (", L1-L7" if live else " (live checks skipped: no pgaudit)")
    print(f"\nFleet database deployment ({checks}): {'PASS' if not found else f'{len(found)} FAIL'}")
    return 0 if not found else 1


if __name__ == "__main__":
    sys.exit(main())

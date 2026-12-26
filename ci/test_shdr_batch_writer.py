#!/usr/bin/env python3
"""
ci/test_shdr_batch_writer.py — the SHDR batch writer leaves no docking order in xmin or ctid.

Document: NP-INFRA-001 §3.4; OI-PRIV-76; REQ-SHDR-14 (docs/reference/data-architecture-detail.md).

This is the SQL layer. It loads ci/shdr/shdr_fleet_schema.sql and infra/fleet/ingest/shdr_batch_writer.sql into a
REAL PostgreSQL, loads a month of uploads from many devices into the session's input tables IN ARRIVAL ORDER (the
worst case: the ingest service shuffles them first, and this shows the writer does not rely on it), writes the
month's batch, and asks the database itself what it recorded:

  * every row the batch wrote carries one xmin (one transaction);
  * the physical order of the rows (ctid) is uncorrelated with arrival order, both for single records and
    for "which device docked first";
  * every merge ignores arrival order: a device's uploads are ordered by its own counters, for devices and for
    each of the six snapshot tables, and an older upload that arrives late changes no snapshot row;
  * a resent upload (a phone whose 200 was lost) is written once, in the same month or the next, in the tables
    with no natural key too (OI-PRIV-76 (d));
  * the sealed staging table is logged and closed to PUBLIC, the batch deletes its month's sealed rows and
    records the month, and a batch that fails writes nothing and keeps them;
  * an open month, or one already written, is refused, and every month column the batch writes is its month;
  * an upload that is not one well-formed upload is refused when it is loaded;
  * every table in the SHDR schema is written by the writer.

The sealing, the keys and the crash behaviour are the ingest service's, and its own tests run them
(infra/fleet/ingest/tests).

THE ORDER THRESHOLD IS DERIVED, NOT CHOSEN. Under the null hypothesis (physical order is a random
permutation of arrival order) Spearman's rho over n items has mean 0 and standard deviation 1/sqrt(n-1).
A check fails when |rho| >= 5/sqrt(n-1): a false failure on a correct writer has probability about 6e-7
per check, and a writer that inserts in arrival order scores rho near 1 (the self-test shows it).

Two modes:
  * $DATABASE_URL set (CI, a postgres service): creates and drops its own databases on that server.
  * otherwise: starts a throwaway cluster on a free loopback port (initdb refuses root, so as root it runs
    the server as the `postgres` user) and removes it afterwards.

Usage:
  python3 ci/test_shdr_batch_writer.py              the gate
  python3 ci/test_shdr_batch_writer.py --self-test  shows the order checks catch a writer that does not batch

CI-Kind: gate
CI-Self-Test: python3 ci/test_shdr_batch_writer.py --self-test
CI-Self-Test-Reads-Tree: the falsification runs the real schema and the order checks against a naive writer on a live PostgreSQL, so the schema is the base the mutant writers run on
CI-Scan-Probe: external — needs a live PostgreSQL server
CI-Scans: the SHDR batch writer, on a live PostgreSQL: one xmin per batch, ctid order against arrival order, order-free merges for every table, a month written in parts by device equal to one part, a resent upload written once, sealed staging's lifetime, month handling and upload validation
CI-Scan-Paths: infra/fleet/ingest/shdr_batch_writer.sql ci/shdr/shdr_fleet_schema.sql
"""
from __future__ import annotations

import glob
import json
import math
import os
import random
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import traceback
import urllib.parse

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCHEMA = os.path.join(REPO, "ci", "shdr", "shdr_fleet_schema.sql")
WRITER = os.path.join(REPO, "infra", "fleet", "ingest", "shdr_batch_writer.sql")

MONTH = "2026-10-01"       # a closed month: the writer refuses an open one
EARLIER = "2026-09-01"


# ── PostgreSQL plumbing ───────────────────────────────────────────────────────

def pg_bin(name: str) -> str:
    found = shutil.which(name)
    if found:
        return found
    for cand in sorted(glob.glob(f"/usr/lib/postgresql/*/bin/{name}"), reverse=True):
        return cand
    raise SystemExit(f"ERROR: {name} not found and no DATABASE_URL set")


class Server:
    """A PostgreSQL server: the one $DATABASE_URL names, or a throwaway cluster."""

    def __init__(self) -> None:
        self.cluster: str | None = None
        url = os.environ.get("DATABASE_URL")
        if url:
            self.base = urllib.parse.urlsplit(url)
            return
        port = next(p for p in range(55480, 55530) if self._free(p))
        self.cluster = tempfile.mkdtemp(prefix="np-shdr-batch-")
        as_root = os.geteuid() == 0
        if as_root:
            shutil.chown(self.cluster, "postgres")
        data = os.path.join(self.cluster, "pgdata")
        run_as = ["runuser", "-u", "postgres", "--"] if as_root else []
        env = dict(os.environ, LC_ALL="C", LANG="C")
        subprocess.run(run_as + [pg_bin("initdb"), "-D", data, "-U", "np", "--auth=trust"],
                       check=True, capture_output=True, env=env)
        subprocess.run(run_as + [pg_bin("pg_ctl"), "-D", data, "-l", os.path.join(self.cluster, "pg.log"),
                                 "-o", f"-p {port} -c unix_socket_directories= -c listen_addresses=127.0.0.1",
                                 "start"], check=True, capture_output=True, env=env)
        self.run_as, self.data = run_as, data
        self.base = urllib.parse.urlsplit(f"postgres://np@127.0.0.1:{port}/postgres")
        for _ in range(60):
            if subprocess.run([pg_bin("pg_isready"), "-h", "127.0.0.1", "-p", str(port)],
                              capture_output=True).returncode == 0:
                break
            time.sleep(0.5)
        else:
            raise SystemExit("ERROR: throwaway cluster did not become ready")

    @staticmethod
    def _free(port: int) -> bool:
        with socket.socket() as s:
            return s.connect_ex(("127.0.0.1", port)) != 0

    def url(self, db: str) -> str:
        return urllib.parse.urlunsplit(self.base._replace(path="/" + db))

    def admin(self, sql: str) -> None:
        maint = self.base.path.lstrip("/") or "postgres"
        psql(self.url(maint), sql)

    def stop(self) -> None:
        if self.cluster:
            subprocess.run(self.run_as + [pg_bin("pg_ctl"), "-D", self.data, "-m", "immediate", "stop"],
                           capture_output=True)
            shutil.rmtree(self.cluster, ignore_errors=True)


def psql(url: str, sql: str, *, check: bool = True) -> subprocess.CompletedProcess:
    r = subprocess.run([pg_bin("psql"), url, "-X", "-q", "-tA", "-F", "|", "-v", "ON_ERROR_STOP=1"],
                       input=sql, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise RuntimeError(f"psql failed:\n{r.stderr.strip()}\n--- sql ---\n{sql[:2000]}")
    return r


def rows(url: str, sql: str) -> list[list[str]]:
    out = psql(url, sql).stdout.strip()
    return [line.split("|") for line in out.splitlines() if line]


class Db:
    """A fresh database holding the schema and the writer, cloned from a template."""

    counter = 0

    def __init__(self, server: Server, template: str) -> None:
        Db.counter += 1
        self.server = server
        self.name = f"np_batch_{os.getpid()}_{Db.counter}"
        server.admin(f'CREATE DATABASE "{self.name}" TEMPLATE "{template}"')
        self.url = server.url(self.name)

    def sql(self, sql: str) -> list[list[str]]:
        return rows(self.url, sql)

    def drop(self) -> None:
        self.server.admin(f'DROP DATABASE IF EXISTS "{self.name}"')


# ── Uploads ───────────────────────────────────────────────────────────────────

def bx(hexstr: str) -> str:
    """A bytea as jsonb_populate_recordset reads it."""
    return "\\x" + hexstr


class Upload:
    """One docking's record, as the ingest service hands it to np_batch_load."""

    def __init__(self, token: str, sessions: int,
                 modules: list[str] | None = None, extra: dict | None = None) -> None:
        # `sessions` is the record's content version: it is the record_seq (schema Rev J, OI-PRIV-123 (1)), and the
        # values below that differ between a device's uploads are drawn from it, so one record_seq is one content.
        self.token, self.sessions = token, sessions
        self.modules = modules if modules is not None else []
        self.extra = extra or {}

    def record(self) -> dict:
        t, s = bx(self.token), self.sessions
        # Schema Rev I (OI-PRIV-82): every general table is latest state, so a value that differs between a
        # device's uploads (pd_negotiation_failures, wear_indicator_slc, the PD-ratio trend) shows which upload won.
        rec = {
            "devices": [{"warranty_token": t, "device_model": "NP-T1-HOME-STD", "hw_revision": "B",
                         "manufacture_date": "2026-01-01", "factory_id": "F1", "record_seq": s}],
            "hub_thermal_telemetry": [{"warranty_token": t, "ntc_reference_drift_flag": s % 2 == 0}],
            "power_telemetry": [{"warranty_token": t, "pd_lowest_watts": 65, "pd_negotiation_failures": s,
                                 "supercap_capacitance_f": 22.0}],
            "storage_health": [{"warranty_token": t, "pre_eol_info": 1, "wear_indicator_slc": s % 256}],
        }
        if self.modules:
            rec["module_life"] = [{"warranty_token": t, "module_ref": bx(m), "module_part_type": "T1-A-PBM-BASE",
                                   "module_manufacture_date": "2026-01-01",
                                   "pd_ratio_trend_per_session": -0.001 * s} for m in self.modules]
        for table, rows in self.extra.items():
            rec[table] = [dict(r, warranty_token=t) for r in rows]
        return rec


def fleet(n_devices: int, seed: int, first: int = 1) -> list[Upload]:
    """Uploads in arrival order: each device docks 1-4 times, its own uploads in session order. Devices are
    numbered from `first`, so two fleets with different `first` share no device."""
    rng = random.Random(seed)
    queues = []
    for i in range(first - 1, first - 1 + n_devices):
        token = f"{i + 1:064x}"
        modules = [f"{(i + 1) * 16 + k:032x}" for k in (1, 2)]
        start = rng.randrange(1, 200)
        queues.append([Upload(token, start + n, modules=modules) for n in range(rng.randint(1, 4))])
    arrivals: list[Upload] = []
    while any(queues):
        q = rng.choice([q for q in queues if q])
        arrivals.append(q.pop(0))
    return arrivals


def load_sql(uploads: list[Upload]) -> str:
    return "\n".join(f"SELECT np_batch_load({i}, $j${json.dumps(u.record())}$j$::jsonb);"
                     for i, u in enumerate(uploads))


def write_batch(db: Db, uploads: list[Upload], month: str, *, check: bool = True,
                seal: bool = True) -> subprocess.CompletedProcess:
    """One transaction: the input tables, the uploads in the order given, the batch.

    With `seal`, one stand-in sealed row per upload is staged first (committed, as the service's would be), so the
    batch's check that it loaded every sealed row of its month holds."""
    if seal:
        seal_placeholders(db, month, len(uploads))
    return psql(db.url, f"BEGIN;\nSELECT np_batch_begin();\n{load_sql(uploads)}\n"
                        f"SELECT * FROM np_batch_write('{month}');\nCOMMIT;", check=check)


def seal_placeholders(db: Db, month: str, n: int) -> None:
    """Stand-ins for the service's sealed rows (random bytes): the SQL layer never opens them."""
    db.sql(f"INSERT INTO np_stage.sealed (month, sealed) SELECT '{month}', decode(md5(g::text) || md5(g::text), 'hex')"
           f" FROM generate_series(1, {n}) g;")


# ── The order checks (shared by the gate and the self-test) ───────────────────

WRITTEN = ("devices", "module_life", "hub_thermal_telemetry", "power_telemetry", "storage_health")


def all_xmins(db: Db) -> set[str]:
    """Every xmin the SHDR tables hold now."""
    union = " UNION ALL ".join(f"SELECT xmin::text AS x FROM {t}" for t in WRITTEN)
    return {r[0] for r in db.sql(f"SELECT DISTINCT x FROM ({union}) u;")}


def distinct_xmins(db: Db, month: str, earlier: set[str] | None = None) -> int:
    """The distinct xmin values of the rows of every device last seen in `month`, less those an earlier batch wrote
    (`earlier`). Since schema Rev I only devices carries a month (OI-PRIV-82 Q3 A), so a child row is placed in a
    month by its device; a child row a later batch rightly left alone (its upload was older) keeps the earlier
    batch's xmin, which says nothing about the later month."""
    if earlier:
        listed = ", ".join(f"'{x}'" for x in sorted(earlier))
        union = " UNION ALL ".join(
            f"SELECT t.xmin::text AS x FROM {t} t JOIN devices d USING (warranty_token)"
            f" WHERE d.last_seen_month = '{month}' AND t.xmin::text NOT IN ({listed})"
            if t != "devices" else f"SELECT xmin::text AS x FROM devices WHERE last_seen_month = '{month}'"
            for t in WRITTEN)
        return int(db.sql(f"SELECT count(DISTINCT x) FROM ({union}) u;")[0][0])
    union = " UNION ALL ".join(
        f"SELECT t.xmin::text AS x FROM {t} t JOIN devices d USING (warranty_token) WHERE d.last_seen_month = '{month}'"
        if t != "devices" else f"SELECT xmin::text AS x FROM devices WHERE last_seen_month = '{month}'"
        for t in WRITTEN)
    return int(db.sql(f"SELECT count(DISTINCT x) FROM ({union}) u;")[0][0])


def ctid_key(ctid: str) -> tuple[int, int]:
    block, offset = ctid.strip("()").split(",")
    return int(block), int(offset)


def ranks(values: list) -> list[float]:
    order = sorted(range(len(values)), key=lambda i: values[i])
    r = [0.0] * len(values)
    for pos, i in enumerate(order):
        r[i] = float(pos)
    return r


def spearman(a: list, b: list) -> float:
    ra, rb = ranks(a), ranks(b)
    n = len(ra)
    ma, mb = sum(ra) / n, sum(rb) / n
    cov = sum((x - ma) * (y - mb) for x, y in zip(ra, rb))
    va = math.sqrt(sum((x - ma) ** 2 for x in ra))
    vb = math.sqrt(sum((y - mb) ** 2 for y in rb))
    return cov / (va * vb)


def limit(n: int) -> float:
    return 5.0 / math.sqrt(n - 1)


def first_docked_rho(db: Db, arrivals: list[Upload]) -> tuple[float, int]:
    """Spearman's rho between the order devices first docked in and the order of their first row on disk."""
    first_arrival: dict[str, int] = {}
    for i, u in enumerate(arrivals):
        first_arrival.setdefault(u.token, i)
    first_ctid: dict[str, tuple[int, int]] = {}
    for t, c in db.sql("SELECT encode(warranty_token,'hex'), ctid::text FROM hub_thermal_telemetry;"):
        k = ctid_key(c)
        if t not in first_ctid or k < first_ctid[t]:
            first_ctid[t] = k
    toks = sorted(first_ctid)
    return spearman([first_arrival[t] for t in toks], [first_ctid[t] for t in toks]), len(toks)


def devices_order_rho(db: Db, arrivals: list[Upload]) -> tuple[float, int]:
    """The same question asked of the devices table, whose rows are one per device."""
    first_arrival: dict[str, int] = {}
    for i, u in enumerate(arrivals):
        first_arrival.setdefault(u.token, i)
    got = db.sql("SELECT encode(warranty_token,'hex'), ctid::text FROM devices;")
    return spearman([first_arrival[t] for t, _ in got], [ctid_key(c) for _, c in got]), len(got)


def order_findings(db: Db, arrivals: list[Upload], month: str) -> list[str]:
    """Every way the stored rows still say who docked first. Empty means none found."""
    found = []
    x = distinct_xmins(db, month)
    if x != 1:
        found.append(f"the month's rows carry {x} distinct xmin values, not 1")
    # Since schema Rev I no general table holds a row per upload (OI-PRIV-82 Q2 A), so the per-record order
    # check of Rev G has nothing to read; the per-device orders remain.
    for name, fn in (("first-docked device", first_docked_rho), ("devices table", devices_order_rho)):
        rho, n = fn(db, arrivals)
        if abs(rho) >= limit(n):
            found.append(f"{name} ctid order follows arrival order: rho={rho:.3f} over {n}, limit {limit(n):.3f}")
    return found


# ── The gate's tests ──────────────────────────────────────────────────────────

ARRIVALS = fleet(n_devices=400, seed=76)


def tok(n: int) -> str:
    return f"{n:064x}"


def uid(n: int) -> str:
    """A 16-byte module_ref (schema Rev I, OI-PRIV-82 Q5 A)."""
    return f"{n:032x}"


# @verifies REQ-SHDR-14#a,b
def test_batch_leaves_no_docking_order(srv: Server, tmpl: str) -> None:
    """One xmin for the whole batch; ctid order says nothing about which device docked first."""
    db = Db(srv, tmpl)
    try:
        assert len(ARRIVALS) > 800, len(ARRIVALS)  # many devices dock more than once: the merge is exercised
        write_batch(db, ARRIVALS, MONTH)
        problems = order_findings(db, ARRIVALS, MONTH)
        assert not problems, "\n".join(problems)
    finally:
        db.drop()


# @verifies REQ-SHDR-14#a
def test_each_month_is_one_transaction(srv: Server, tmpl: str) -> None:
    """Two months written as two batches: one xmin per month, two in all."""
    db = Db(srv, tmpl)
    try:
        first, second = fleet(150, seed=1), fleet(150, seed=2, first=1001)
        write_batch(db, first, EARLIER)
        write_batch(db, second, MONTH)
        assert distinct_xmins(db, MONTH) == 1
        union = " UNION ALL ".join(f"SELECT xmin::text AS x FROM {t}" for t in WRITTEN)
        total = int(db.sql(f"SELECT count(DISTINCT x) FROM ({union}) u;")[0][0])
        assert total == 2, f"{total} distinct xmin values over two batches"
    finally:
        db.drop()


# @verifies REQ-SHDR-14#c
def test_open_or_written_month_is_refused(srv: Server, tmpl: str) -> None:
    db = Db(srv, tmpl)
    try:
        current = db.sql("SELECT DATE_TRUNC('month', NOW())::date;")[0][0]
        r = write_batch(db, fleet(3, seed=9), current, check=False)
        assert r.returncode != 0 and "has not closed" in r.stderr, r.stderr
        write_batch(db, fleet(3, seed=9), MONTH)
        r = write_batch(db, fleet(3, seed=10), MONTH, check=False)
        assert r.returncode != 0 and "already written" in r.stderr, r.stderr
        r = write_batch(db, fleet(3, seed=9), "2026-10-15", check=False, seal=False)
        assert r.returncode != 0 and "first of a month" in r.stderr, r.stderr
    finally:
        db.drop()


# @verifies REQ-SHDR-14#c
def test_month_columns_are_the_batch_month(srv: Server, tmpl: str) -> None:
    """A loaded row's own month (here its default, the month the test runs in) is replaced by the batch's."""
    db = Db(srv, tmpl)
    try:
        write_batch(db, fleet(20, seed=3), MONTH)
        # Since schema Rev I devices.last_seen_month is the only month column a general table has (OI-PRIV-82 Q3 A).
        got = db.sql("SELECT DISTINCT last_seen_month::text FROM devices;")
        assert got == [[MONTH]], f"devices.last_seen_month: {got}"
    finally:
        db.drop()


def _both_orders(srv: Server, tmpl: str, older: Upload, newer: Upload, query: str,
                 before: list[Upload] | None = None) -> list[list[str]]:
    """Writes the two uploads in both arrival orders, each in a fresh database, and requires the same result."""
    results = []
    for seq in ([older, newer], [newer, older]):
        db = Db(srv, tmpl)
        try:
            if before:
                write_batch(db, before, EARLIER)
            write_batch(db, seq, MONTH)
            results.append(db.sql(query))
        finally:
            db.drop()
    assert results[0] == results[1], f"arrival order changed the merge: {results}"
    return results[0]


# @verifies REQ-SHDR-14#d
def test_devices_and_module_life_merge_by_the_devices_counters(srv: Server, tmpl: str) -> None:
    got = _both_orders(srv, tmpl, Upload(tok(0xA1), 10, modules=[uid(0xB1)]), Upload(tok(0xA1), 20, modules=[uid(0xB1)]),
                       "SELECT d.record_seq, p.pd_negotiation_failures,"
                       " m.pd_ratio_trend_per_session, (SELECT count(*) FROM hub_thermal_telemetry)"
                       " FROM devices d JOIN module_life m USING (warranty_token) JOIN power_telemetry p USING (warranty_token);")
    seq, failures, trend, hub_rows = got[0]
    assert (int(seq), int(failures), int(hub_rows)) == (20, 20, 1), got
    assert abs(float(trend) - (-0.020)) < 1e-6, trend


# @verifies REQ-SHDR-14#d
def test_a_snapshot_takes_the_newest_upload_even_when_lower(srv: Server, tmpl: str) -> None:
    """A latest-state value can fall (a flag clears, a verdict improves), so the newest upload wins, not the
    largest value."""
    def u(s: int, wear: int) -> Upload:
        return Upload(tok(0xA4), s, extra={"storage_health": [{"pre_eol_info": 1, "wear_indicator_slc": wear}]})
    got = _both_orders(srv, tmpl, u(10, 40), u(12, 2), "SELECT wear_indicator_slc FROM storage_health;")
    assert got == [["2"]], got


# @verifies REQ-SHDR-14#d
def test_module_inventory_follows_a_module_that_moved(srv: Server, tmpl: str) -> None:
    """A module that moved from socket 3 to socket 5 ends in socket 5 whatever the arrival order, and the
    one-socket-per-module index never fires part-way through."""
    def inv(s: int, at3: str | None, at5: str | None) -> Upload:
        rows = [{"socket_number": 3, "module_ref": bx(at3) if at3 else None},
                {"socket_number": 5, "module_ref": bx(at5) if at5 else None}]
        return Upload(tok(0xA5), s, extra={"module_inventory": rows})
    q = "SELECT socket_number, encode(module_ref,'hex') FROM module_inventory ORDER BY socket_number;"
    got = _both_orders(srv, tmpl, inv(10, uid(0xC1), None), inv(11, None, uid(0xC1)), q)
    assert got == [["3", ""], ["5", uid(0xC1)]], got
    # The same move when the old placement is already stored from an earlier batch.
    got = _both_orders(srv, tmpl, inv(11, None, uid(0xC1)), inv(11, None, uid(0xC1)), q,
                       before=[inv(10, uid(0xC1), None)])
    assert got == [["3", ""], ["5", uid(0xC1)]], got


# @verifies REQ-SHDR-14#d
def test_socket_life_takes_its_condition_from_the_newest(srv: Server, tmpl: str) -> None:
    def u(s: int, trend: float, flag: bool) -> Upload:
        return Upload(tok(0xA6), s, extra={
            "socket_life": [{"socket_number": 7, "contact_resistance_trend_per_cycle": trend,
                             "contact_degraded_flag": flag}]})
    got = _both_orders(srv, tmpl, u(30, 0.5, True), u(31, 0.1, False),
                       "SELECT contact_resistance_trend_per_cycle, contact_degraded_flag FROM socket_life;")
    assert got == [["0.1", "f"]], got


# @verifies REQ-SHDR-14#d
def test_an_older_upload_arriving_late_changes_no_snapshot_row(srv: Server, tmpl: str) -> None:
    """A newer upload is stored in September; an older one (another phone held it) arrives in October."""
    db = Db(srv, tmpl)
    try:
        newer = Upload(tok(0xA8), 30, modules=[uid(0xB8)])
        older = Upload(tok(0xA8), 5, modules=[uid(0xB8)])
        write_batch(db, [newer], EARLIER)
        write_batch(db, [older], MONTH)
        got = db.sql("SELECT d.record_seq, p.pd_negotiation_failures, m.pd_ratio_trend_per_session,"
                     " s.wear_indicator_slc, d.last_seen_month::text, (SELECT count(*) FROM hub_thermal_telemetry)"
                     " FROM devices d JOIN module_life m USING (warranty_token)"
                     " JOIN power_telemetry p USING (warranty_token) JOIN storage_health s USING (warranty_token);")
        sessions, failures, trend, wear, seen, hub_rows = got[0]
        assert (int(sessions), int(failures), int(wear), seen, int(hub_rows)) == (30, 30, 30, MONTH, 1), got
        assert abs(float(trend) - (-0.030)) < 1e-6, trend
    finally:
        db.drop()


# Tables whose rows have no natural key, so nothing in the schema stops a resent record's rows being stored twice
# (OI-PRIV-76 (d)). Since schema Rev I the characterisation window's table is the only one (OI-PRIV-82 Q2 A); its
# row here is the constraint tests' valid row.
NO_KEY = ("shdr_accel_characterisation",)
FAULT = {"shdr_accel_characterisation": [{"char_programme_id": 1, "char_consent_granted": True,
                                          "char_consent_epoch": 1, "char_record_seq": 1, "impact_g_bin_6": 1,
                                          "impact_event_count": 1, "gap_index": 0}]}


def counts(db: Db, tables: tuple[str, ...]) -> list[str]:
    return db.sql("SELECT " + ", ".join(f"(SELECT count(*) FROM {t})" for t in tables) + ";")[0]


# @verifies REQ-SHDR-14#d
def test_redelivered_upload_is_written_once(srv: Server, tmpl: str) -> None:
    """A phone whose 200 was lost sends the record again; both copies are staged in the month. Every table, those
    with no natural key included, holds the record once."""
    db = Db(srv, tmpl)
    try:
        u = Upload(tok(0xA3), 7, modules=[uid(0xB3)], extra=FAULT)
        other = Upload(tok(0xA4), 7, extra=FAULT)      # the same counters on another device is another upload
        write_batch(db, [u, other, u], MONTH)
        got = counts(db, ("hub_thermal_telemetry", "module_life", "devices") + NO_KEY)
        assert got == ["2", "1", "2", "2"], got
    finally:
        db.drop()


# @verifies REQ-SHDR-14#d
def test_resend_in_a_later_month_writes_nothing(srv: Server, tmpl: str) -> None:
    """The answer to an upload staged at the end of a month is lost, and the phone sends it again in the next month:
    the second month's batch finds the device's stored counters equal to the upload's and writes none of it. An older
    upload that was never written (a second phone's) still writes its append rows."""
    db = Db(srv, tmpl)
    try:
        newer, older = Upload(tok(0xA5), 9, extra=FAULT), Upload(tok(0xA5), 6, extra=FAULT)
        write_batch(db, [newer], EARLIER)
        before = counts(db, NO_KEY)
        write_batch(db, [newer], MONTH)
        assert counts(db, NO_KEY) == before == ["1"], (before, counts(db, NO_KEY))
        # The resend writes no row, but the device is seen in the later month (schema Rev J: an unchanged
        # record_seq is also how an unchanged helmet uploads, and survival analysis needs its last month seen).
        assert db.sql("SELECT last_seen_month::text FROM devices;") == [[MONTH]]
        assert db.sql(f"SELECT count(*) FROM np_stage.sealed WHERE month = '{MONTH}';") == [["0"]]
        write_batch(db, [older], "2026-11-01")
        assert counts(db, NO_KEY) == ["2"], counts(db, NO_KEY)
    finally:
        db.drop()


# @verifies REQ-SHDR-14#d
def test_an_unchanged_helmet_writes_nothing_but_is_seen_each_month(srv: Server, tmpl: str) -> None:
    """Schema Rev J: a helmet whose record has not changed sends the same record_seq. A later month's batch writes
    none of its rows, its append rows included, but moves the device's last_seen_month to that month; a changed
    record then writes as usual."""
    db = Db(srv, tmpl)
    try:
        same = Upload(tok(0xA9), 4, modules=[uid(0xB9)], extra=FAULT)
        write_batch(db, [same], EARLIER)
        xmins = all_xmins(db)
        write_batch(db, [same, same], MONTH)
        assert db.sql("SELECT last_seen_month::text, record_seq FROM devices;") == [[MONTH, "4"]]
        assert counts(db, ("module_life", "power_telemetry") + NO_KEY) == ["1", "1", "1"]
        child = " UNION ALL ".join(f"SELECT xmin::text FROM {t}" for t in ("module_life", "power_telemetry", "storage_health"))
        assert {r[0] for r in db.sql(child + ";")} <= xmins, "an unchanged upload rewrote a child row"
        write_batch(db, [Upload(tok(0xA9), 5, modules=[uid(0xB9)], extra=FAULT)], "2026-11-01")
        assert db.sql("SELECT last_seen_month::text, record_seq FROM devices;") == [["2026-11-01", "5"]]
        assert db.sql("SELECT pd_negotiation_failures FROM power_telemetry;") == [["5"]]
        assert counts(db, NO_KEY) == ["2"]
    finally:
        db.drop()


# @verifies REQ-SHDR-14#g
def test_malformed_upload_is_refused_when_loaded(srv: Server, tmpl: str) -> None:
    db = Db(srv, tmpl)
    try:
        good = Upload(tok(0xAA), 3).record()
        cases = {
            "no devices row": {k: v for k, v in good.items() if k != "devices"},
            "two devices rows": dict(good, devices=good["devices"] * 2),
            "unknown table": dict(good, warranty_db=[{"warranty_token": bx(tok(0xAA))}]),
            "unknown column": dict(good, hub_thermal_telemetry=[dict(good["hub_thermal_telemetry"][0], g_force=9)]),
            "a removed column": dict(good, storage_health=[dict(good["storage_health"][0], session_index=3)]),
            "another device's row": dict(good, power_telemetry=[dict(good["power_telemetry"][0],
                                                                     warranty_token=bx(tok(0xAB)))]),
            "a CHECK the table enforces": dict(good, power_telemetry=[dict(good["power_telemetry"][0],
                                                                           pd_lowest_watts=7)]),
            "a day in a month column": dict(good, devices=[dict(good["devices"][0],
                                                               last_seen_month="2026-10-17")]),
        }
        for name, rec in cases.items():
            r = psql(db.url, f"BEGIN; SELECT np_batch_begin(); SELECT np_batch_load(0, $j${json.dumps(rec)}$j$::jsonb);"
                             f" COMMIT;", check=False)
            assert r.returncode != 0, f"{name}: accepted"
        r = psql(db.url, f"BEGIN; SELECT np_batch_begin(); SELECT np_batch_load(0, $j${json.dumps(good)}$j$::jsonb);"
                         f" COMMIT;", check=False)
        assert r.returncode == 0, r.stderr
    finally:
        db.drop()


# @verifies REQ-SHDR-14#e
def test_sealed_staging_is_logged_closed_and_emptied_by_its_batch(srv: Server, tmpl: str) -> None:
    db = Db(srv, tmpl)
    try:
        got = db.sql("SELECT c.relname, c.relpersistence FROM pg_class c JOIN pg_namespace n ON n.oid = c.relnamespace"
                     " WHERE n.nspname = 'np_stage' AND c.relkind = 'r' ORDER BY 1;")
        assert got == [["batches", "p"], ["sealed", "p"]], f"staging must be logged, so it survives a crash: {got}"
        db.sql("DO $$ BEGIN IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_reader')"
               " THEN CREATE ROLE np_reader; END IF; END $$;")
        got = db.sql("SELECT has_schema_privilege('np_reader', 'np_stage', 'USAGE'),"
                     " has_table_privilege('np_reader', 'np_stage.sealed', 'SELECT');")
        assert got == [["f", "f"]], f"staging readable by a role the ingest did not grant: {got}"
        seal_placeholders(db, EARLIER, 4)
        write_batch(db, fleet(6, seed=5), MONTH)
        got = db.sql("SELECT month::text, count(*) FROM np_stage.sealed GROUP BY 1 ORDER BY 1;")
        assert got == [[EARLIER, "4"]], f"the batch must delete its own month's sealed rows and no other: {got}"
        assert db.sql("SELECT month::text FROM np_stage.batches;") == [[MONTH]]
    finally:
        db.drop()


# @verifies REQ-SHDR-14#e
def test_batch_refuses_unless_every_sealed_row_is_loaded(srv: Server, tmpl: str) -> None:
    """The month's sealed rows are deleted by the batch, so a batch that loaded fewer uploads than are sealed (a
    row committed after it read them, or one it skipped) writes nothing; and staging into a written month fails."""
    db = Db(srv, tmpl)
    try:
        seal_placeholders(db, MONTH, 1)
        r = write_batch(db, fleet(4, seed=7), MONTH, check=False)
        assert r.returncode != 0 and "nothing written" in r.stderr, r.stderr
        assert db.sql("SELECT count(*) FROM devices;") == [["0"]]
        db.sql("DELETE FROM np_stage.sealed;")
        write_batch(db, fleet(4, seed=7), MONTH)
        r = psql(db.url, f"BEGIN; SELECT np_stage_begin('{MONTH}'); COMMIT;", check=False)
        assert r.returncode != 0 and "already written" in r.stderr, r.stderr
        r = psql(db.url, f"BEGIN; SELECT np_stage_begin('{EARLIER}'); COMMIT;", check=False)
        assert r.returncode == 0, r.stderr
    finally:
        db.drop()


# @verifies REQ-SHDR-14#e
def test_failed_batch_writes_nothing_and_keeps_staging(srv: Server, tmpl: str) -> None:
    """A failure late in the batch (the last table written) leaves every SHDR table untouched and staging whole."""
    db = Db(srv, tmpl)
    try:
        arrivals = fleet(30, seed=6)
        seal_placeholders(db, MONTH, len(arrivals))
        db.sql("CREATE FUNCTION np_test_fail() RETURNS trigger LANGUAGE plpgsql AS"
               " $$ BEGIN RAISE EXCEPTION 'injected failure'; END $$;"
               " CREATE TRIGGER np_test_fail BEFORE INSERT ON storage_health"
               " FOR EACH ROW EXECUTE FUNCTION np_test_fail();")
        r = write_batch(db, arrivals, MONTH, check=False, seal=False)
        assert r.returncode != 0 and "injected failure" in r.stderr, r.stderr
        written = db.sql("SELECT (SELECT count(*) FROM devices) + (SELECT count(*) FROM module_life)"
                         " + (SELECT count(*) FROM hub_thermal_telemetry) + (SELECT count(*) FROM np_stage.batches);")
        assert written == [["0"]], f"a failed batch wrote rows: {written}"
        assert db.sql("SELECT count(*) FROM np_stage.sealed;") == [[str(len(arrivals))]]
        db.sql("DROP TRIGGER np_test_fail ON storage_health;")
        write_batch(db, arrivals, MONTH, seal=False)
        assert distinct_xmins(db, MONTH) == 1
    finally:
        db.drop()


def write_in_parts(db: Db, parts: list[list[Upload]], month: str, *, check: bool = True,
                   seal: bool = True) -> subprocess.CompletedProcess:
    """One transaction, as the service writes a month: each part loaded and written (np_batch_write_part), then
    np_batch_finish. With `seal`, one stand-in sealed row per upload is staged first."""
    n = sum(len(p) for p in parts)
    if seal:
        seal_placeholders(db, month, n)
    sql, i = ["BEGIN;", "SELECT np_batch_begin();"], 0
    for part in parts:
        if part:
            sql.append(f"SELECT np_batch_load_many({i}, $j${json.dumps([u.record() for u in part])}$j$::jsonb);")
        i += len(part)
        sql.append(f"SELECT count(*) FROM np_batch_write_part('{month}');")
    sql += [f"SELECT np_batch_finish('{month}');", "COMMIT;"]
    return psql(db.url, "\n".join(sql), check=check)


def by_device_parts(arrivals: list[Upload], n_parts: int, seed: int) -> list[list[Upload]]:
    """The uploads dealt into parts as the service deals them: every upload of a device in one part, devices at
    random; each part keeps its uploads in arrival order (the writer's own random order is what is tested)."""
    rng = random.Random(seed)
    part_of = {}
    for u in arrivals:
        part_of.setdefault(u.token, rng.randrange(n_parts))
    return [[u for u in arrivals if part_of[u.token] == k] for k in range(n_parts)]


def contents(db: Db) -> dict[str, list[str]]:
    """Every SHDR table's rows as text, sorted: what a reader sees, without xmin or ctid, and without a column the
    table fills with a random UUID of its own (a surrogate key, different on every insert)."""
    tables = [r[0] for r in db.sql("SELECT tablename FROM pg_tables WHERE schemaname = 'public' ORDER BY 1;")]
    out = {}
    for t in tables:
        cols = [r[0] for r in db.sql(
            "SELECT quote_ident(a.attname) FROM pg_attribute a LEFT JOIN pg_attrdef d"
            " ON d.adrelid = a.attrelid AND d.adnum = a.attnum"
            f" WHERE a.attrelid = 'public.{t}'::regclass AND a.attnum > 0 AND NOT a.attisdropped"
            " AND COALESCE(pg_get_expr(d.adbin, d.adrelid), '') NOT LIKE '%gen_random_uuid%' ORDER BY a.attnum;")]
        out[t] = sorted(r[0] for r in db.sql(f"SELECT ROW({', '.join(cols)})::text FROM {t};"))
    return out


# @verifies REQ-SHDR-14#a,b,h
def test_a_month_in_parts_writes_what_one_part_writes(srv: Server, tmpl: str) -> None:
    """The month the order test uses, written in five parts by device after a month already stored for the same
    devices: every table holds exactly what the one-part batch writes and the month still carries one xmin. Written
    in parts with nothing before it, its ctid order still says nothing about arrival."""
    one, parts = Db(srv, tmpl), Db(srv, tmpl)
    try:
        prior = fleet(400, seed=12)
        for db in (one, parts):
            write_batch(db, prior, EARLIER)
        earlier = all_xmins(parts)
        write_batch(one, ARRIVALS, MONTH)
        write_in_parts(parts, by_device_parts(ARRIVALS, 5, seed=13), MONTH)
        a, b = contents(one), contents(parts)
        differ = [t for t in a if a[t] != b[t]]
        assert not differ, f"written in parts, these tables differ from the one-part batch: {differ}"
        assert sum(len(v) for v in b.values()) > 2000, "the comparison saw too few rows to mean anything"
        assert distinct_xmins(parts, MONTH, earlier) == 1, "the month written in parts carries more than one xmin"
        # The ctid tests read every row of a table, so they are asked of a database holding this month alone.
        alone = Db(srv, tmpl)
        try:
            write_in_parts(alone, by_device_parts(ARRIVALS, 5, seed=14), MONTH)
            problems = order_findings(alone, ARRIVALS, MONTH)
            assert not problems, "\n".join(problems)
        finally:
            alone.drop()
    finally:
        one.drop()
        parts.drop()


# @verifies REQ-SHDR-14#h,e
def test_a_device_split_across_parts_is_refused(srv: Server, tmpl: str) -> None:
    """A device's two uploads in two parts would let the part decide the merge: the second part is refused and
    nothing is written. Parts that loaded fewer uploads than are sealed are refused at the finish, after their
    writes, and those writes are rolled back."""
    db = Db(srv, tmpl)
    try:
        a5, a6, b1 = Upload(tok(0xC1), 5, extra=FAULT), Upload(tok(0xC1), 6, extra=FAULT), Upload(tok(0xC2), 1)
        r = write_in_parts(db, [[a5, b1], [a6]], MONTH, check=False)
        assert r.returncode != 0 and "two parts" in r.stderr, r.stderr
        assert counts(db, ("devices", "shdr_accel_characterisation", "np_stage.batches")) == ["0", "0", "0"]
        db.sql("DELETE FROM np_stage.sealed;")
        seal_placeholders(db, MONTH, 1)
        r = write_in_parts(db, [[a5, a6], [b1]], MONTH, check=False)
        assert r.returncode != 0 and "loaded 3 uploads but 4 are sealed" in r.stderr, r.stderr
        assert counts(db, ("devices", "shdr_accel_characterisation", "np_stage.batches")) == ["0", "0", "0"]
        db.sql("DELETE FROM np_stage.sealed;")
        write_in_parts(db, [[a5, a6], [b1]], MONTH)
        assert counts(db, ("devices", "shdr_accel_characterisation", "np_stage.sealed")) == ["2", "2", "0"]
        assert distinct_xmins(db, MONTH) == 1
    finally:
        db.drop()


# @verifies REQ-SHDR-14#f
def test_every_shdr_table_is_written_by_the_batch(srv: Server, tmpl: str) -> None:
    db = Db(srv, tmpl)
    try:
        # predictions is written by the prediction model, never by an upload (REQ-SHDR-26), so the batch leaves it out.
        tables = {r[0] for r in db.sql("SELECT tablename FROM pg_tables WHERE schemaname = 'public';")} - {"predictions"}
        handled = {r[0] for r in db.sql("SELECT target FROM np_batch_tables();")}
        assert tables == handled, (f"not written by the batch: {sorted(tables - handled)};"
                                   f" named but not in the schema: {sorted(handled - tables)}")
    finally:
        db.drop()


GATE_TESTS = [
    test_batch_leaves_no_docking_order,
    test_each_month_is_one_transaction,
    test_open_or_written_month_is_refused,
    test_month_columns_are_the_batch_month,
    test_devices_and_module_life_merge_by_the_devices_counters,
    test_a_snapshot_takes_the_newest_upload_even_when_lower,
    test_module_inventory_follows_a_module_that_moved,
    test_socket_life_takes_its_condition_from_the_newest,
    test_an_older_upload_arriving_late_changes_no_snapshot_row,
    test_redelivered_upload_is_written_once,
    test_resend_in_a_later_month_writes_nothing,
    test_an_unchanged_helmet_writes_nothing_but_is_seen_each_month,
    test_malformed_upload_is_refused_when_loaded,
    test_sealed_staging_is_logged_closed_and_emptied_by_its_batch,
    test_batch_refuses_unless_every_sealed_row_is_loaded,
    test_failed_batch_writes_nothing_and_keeps_staging,
    test_every_shdr_table_is_written_by_the_batch,
    test_a_month_in_parts_writes_what_one_part_writes,
    test_a_device_split_across_parts_is_refused,
]


# ── The self-test: the order checks catch writers that do not batch ──────────

def naive_write(db: Db, arrivals: list[Upload], month: str, one_transaction: bool) -> None:
    """Writes each upload straight into the SHDR tables in arrival order, as an unbatched ingest would.

    Month columns are set to the batch month exactly as the real writer sets them, so the only difference
    the checks can see is the one under test: xmin and ctid.
    """
    upsert = {
        "devices": " ON CONFLICT (warranty_token) DO UPDATE SET"
                   " record_seq = GREATEST(devices.record_seq, EXCLUDED.record_seq)",
    }
    blocks = []
    for u in arrivals:
        stmts = []
        for table, rows in u.record().items():
            for row in rows:
                if table == "devices":
                    row = dict(row, last_seen_month=month)
                elif table == "shdr_accel_characterisation":
                    row = dict(row, ingest_month=month)
                cols = ", ".join(row)
                stmts.append(f"INSERT INTO public.{table} ({cols}) SELECT {cols} FROM jsonb_populate_record("
                             f"NULL::public.{table}, $j${json.dumps(row)}$j$::jsonb){upsert.get(table, ' ON CONFLICT DO NOTHING')};")
        body = "\n".join(stmts)
        blocks.append(body if one_transaction else f"BEGIN;\n{body}\nCOMMIT;")
    sql = "\n".join(blocks)
    psql(db.url, f"BEGIN;\n{sql}\nCOMMIT;" if one_transaction else sql)


def self_test(srv: Server, tmpl: str) -> int:
    failures = 0
    for label, one_tx, expect in (
        ("one transaction per upload, arrival order", False, ("xmin", "ctid")),
        ("one transaction, arrival order (no shuffle)", True, ("ctid",)),
    ):
        db = Db(srv, tmpl)
        try:
            naive_write(db, ARRIVALS, MONTH, one_tx)
            found = order_findings(db, ARRIVALS, MONTH)
            text = " | ".join(found)
            missing = [e for e in expect if e not in text]
            if missing:
                failures += 1
                print(f"FAIL  self-test [{label}]: the checks did not report {missing}; found: {found or 'nothing'}")
            else:
                print(f"PASS  self-test [{label}]: caught — {text}")
            if "xmin" not in expect and any("xmin" in f for f in found):
                failures += 1
                print(f"FAIL  self-test [{label}]: a one-transaction writer was reported for xmin: {found}")
        finally:
            db.drop()
    return failures


# ── Driver ───────────────────────────────────────────────────────────────────

def main() -> int:
    mode_self_test = "--self-test" in sys.argv[1:]
    srv = Server()
    tmpl = f"np_batch_tmpl_{os.getpid()}"
    try:
        srv.admin(f'CREATE DATABASE "{tmpl}"')
        psql(srv.url(tmpl), open(SCHEMA).read())
        psql(srv.url(tmpl), open(WRITER).read())
        if mode_self_test:
            failures = self_test(srv, tmpl)
            print(f"\nSHDR batch writer self-test: {'PASS' if failures == 0 else f'{failures} FAIL'}")
            return 0 if failures == 0 else 1
        failures = 0
        for t in GATE_TESTS:
            try:
                t(srv, tmpl)
                print(f"PASS  {t.__name__}")
            except Exception:
                failures += 1
                print(f"FAIL  {t.__name__}\n{traceback.format_exc()}")
        print(f"\nSHDR batch writer: {len(GATE_TESTS) - failures}/{len(GATE_TESTS)} PASS")
        return 0 if failures == 0 else 1
    finally:
        try:
            srv.admin(f'DROP DATABASE IF EXISTS "{tmpl}"')
        finally:
            srv.stop()


if __name__ == "__main__":
    sys.exit(main())

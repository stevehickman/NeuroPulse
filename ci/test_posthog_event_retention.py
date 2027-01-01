#!/usr/bin/env python3
"""Tests for infra/posthog/apply_event_retention.py against a fake ClickHouse (NP-ANALYTICS-001 §3.4, OI-ANALYTICS-01 (3)).

The fake keeps one table's DDL and answers the two queries the script makes. The cases that matter are the failures: a TTL that
differs must exit 1 and be named, a table that silently keeps its old TTL must fail the read-back, anything unreadable must count
as not met (exit 2), and a value above the telemetry policy's 30 days must say so. The same holds for PostHog's query archive
(REQ-SW03-34 (f)), whose row TTL must also follow np-privacy.xml's query_log TTL, and whose text columns' own TTLs must never be
read as the row TTL. Since 2026-12-15 (OI-PRIV-56, REQ-SW03-34 (h)) also the tables a live stack showed the app's events to
reach: the TTL is set on those with none or a longer one, and those whose own TTL is shorter are only read, never changed, and
must stay at or under the retention (PostHog writes their TTLs in weeks as well as days).

Run: python3 ci/test_posthog_event_retention.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_posthog_event_retention.py --self-test
CI-Scans: the event-retention script's behaviour against a fake ClickHouse (a differing, ignored, unreadable or out-of-range retention must not read as met), for the events table and PostHog's query archive, and that the archive's default follows np-privacy.xml's query_log TTL
CI-Scan-Paths: infra/posthog/apply_event_retention.py infra/posthog/clickhouse/np-privacy.xml infra/posthog/clickhouse/np-retention-user.xml
CI-Self-Test-Reads-Tree: the mutants are made by patching the real apply_event_retention.py module that the suite imports from infra/posthog
"""
# @verifies-file REQ-SW03-34
import importlib.util
import io
import pathlib
import re
import xml.etree.ElementTree as ET
import sys
import os
import unittest
import unittest.mock
import urllib.error
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("apply_event_retention", ROOT / "infra/posthog/apply_event_retention.py")
aer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(aer)

TABLE = "posthog.sharded_events"
# The tables a live stack at the pinned commit showed the app's events to reach, or to reach on a warning, a failure or a
# duplicate (2026-12-15, OI-PRIV-56; NP-ANALYTICS-001 §7.6). Written out here, not read from the script, so a script that drops
# one fails. The bounded tables' TTLs are PostHog's own, as the live stack printed them.
SET_TABLES = ("posthog.sharded_events", "posthog.sharded_events_json", "posthog.sharded_tophog", "posthog.ingestion_warnings_v2")
POSTHOG_TTLS = {
    "posthog.sharded_events_recent": "toDate(inserted_at) + toIntervalDay(9)",
    "posthog.sharded_events_json_recent": "toDate(inserted_at) + toIntervalDay(9)",
    "posthog.events_dead_letter_queue": "toDate(_timestamp) + toIntervalWeek(4)",
    "posthog.duplicate_events": "inserted_at + toIntervalDay(7)",
}


class FakeBounded:
    """The bounded tables alone, each with the TTL in `ttls` (None: no TTL; absent: not in system.tables). Every ALTER is kept."""

    def __init__(self, ttls=None):
        self.ttls = dict(POSTHOG_TTLS if ttls is None else ttls)
        self.alters = []

    def __call__(self, request, timeout=None):
        args = urllib.parse.parse_qs(urllib.parse.urlparse(request.full_url).query)
        query = args["query"][0]
        if query.startswith("ALTER"):
            self.alters.append(query)
            return Response()
        table = f"{args['param_db'][0]}.{args['param_t'][0]}"
        if table not in self.ttls:
            return Response("")
        ttl = f"\nTTL {self.ttls[table]}" if self.ttls[table] else ""
        return Response(f"CREATE TABLE {table} (`uuid` UUID, `x` String TTL toDate(_timestamp) + toIntervalDay(400))\n"
                        f"ENGINE = ReplicatedReplacingMergeTree\nORDER BY uuid{ttl}\nSETTINGS index_granularity = 512")


def run_bounded(fake, days=30, apply=False, tables=tuple(POSTHOG_TTLS)):
    err = io.StringIO()
    with unittest.mock.patch("sys.stdout", io.StringIO()):
        return aer.run_bounded(store(fake), list(tables), days, apply, err=err), err.getvalue()


class Response:
    def __init__(self, body="", status=200):
        self.body, self.status = body, status

    def read(self):
        return self.body.encode()

    def __enter__(self):
        return self

    def __exit__(self, *a):
        return False


class FakeClickHouse:
    """The events table and PostHog's query archive. `ignore_alter` keeps the old TTLs after an ALTER; `status` and `unreachable`
    fail every request; `missing` and `archive_missing` leave a table out of system.tables. The archive starts at the script's
    default, so a case about the events table is not disturbed by it."""

    def __init__(self, ttl_days=None, ignore_alter=False, status=None, unreachable=False, missing=False,
                 archive_days=aer.ARCHIVE_DEFAULT_DAYS, archive_missing=False, archive_column_ttl="toIntervalMonth(3)"):
        self.ttl_days, self.ignore_alter, self.status, self.unreachable, self.missing = ttl_days, ignore_alter, status, unreachable, missing
        self.archive_days, self.archive_missing, self.archive_column_ttl = archive_days, archive_missing, archive_column_ttl
        self.seen = []

    def ddl(self):
        ttl = f"\nTTL toDate(timestamp) + toIntervalDay({self.ttl_days})" if self.ttl_days else ""
        return f"CREATE TABLE posthog.sharded_events (`uuid` UUID, `timestamp` DateTime64(6))\nENGINE = MergeTree\nORDER BY uuid{ttl}\nSETTINGS index_granularity = 8192"

    def archive_ddl(self):
        """As PostHog's migration 0378 builds it: TTLs on the text columns, in the column list, and (once set) a row TTL."""
        column_ttl = f" TTL toDateTime(initial_query_start_time) + {self.archive_column_ttl}"
        ttl = f"\nTTL toDateTime(initial_query_start_time) + toIntervalDay({self.archive_days})" if self.archive_days else ""
        return ("CREATE TABLE posthog.sharded_query_log_archive_v3 (`initial_query_start_time` DateTime64(6, 'UTC'), "
                f"`query` SimpleAggregateFunction(max, String){column_ttl}, `exception` SimpleAggregateFunction(max, String){column_ttl})\n"
                "ENGINE = ReplicatedAggregatingMergeTree('/clickhouse/tables/{shard}/posthog.sharded_query_log_archive_v3_by_chain', '{replica}')\n"
                "PARTITION BY toYYYYMM(initial_query_start_time)\nORDER BY (toStartOfHour(initial_query_start_time), initial_query_start_time)"
                f"{ttl}\nSETTINGS index_granularity = 8192")

    def __call__(self, request, timeout=None):
        if self.unreachable:
            raise urllib.error.URLError("down")
        args = urllib.parse.parse_qs(urllib.parse.urlparse(request.full_url).query)
        query = args["query"][0]
        self.seen.append((query, request.headers))
        if self.status:
            return Response("", self.status)
        archive = "sharded_query_log_archive_v3" in query or args.get("param_t") == ["sharded_query_log_archive_v3"]
        if query.startswith("ALTER TABLE"):
            if not self.ignore_alter:
                days = int(query.rsplit("toIntervalDay(", 1)[1].rstrip(")"))
                if archive:
                    self.archive_days = days
                else:
                    self.ttl_days = days
            return Response()
        if archive:
            return Response("" if self.archive_missing else self.archive_ddl())
        return Response("" if self.missing else self.ddl())


def store(fake):
    return aer.ClickHouse("http://localhost:8123", "np_retention", "secret", opener=fake)


def main_with(env, fake):
    """Run the script's main() with exactly this environment, its store answered by `fake`. Returns (exit code, headers sent)."""
    real = aer.ClickHouse

    class Faked(real):
        def __init__(self, url, user, password, opener=None):
            super().__init__(url, user, password, opener=fake)

    with unittest.mock.patch.dict(os.environ, env, clear=True), unittest.mock.patch.object(aer, "ClickHouse", Faked), \
            unittest.mock.patch("sys.stderr", io.StringIO()), unittest.mock.patch("sys.stdout", io.StringIO()):
        code = aer.main(["--url", "http://localhost:8123", "--check"])
    return code, [h for _, h in fake.seen]


def run(fake, days=30, apply=False):
    err = io.StringIO()
    return aer.run(store(fake), [TABLE], days, apply, err=err), err.getvalue()


def run_archive(fake, days=aer.ARCHIVE_DEFAULT_DAYS, apply=False):
    err = io.StringIO()
    with unittest.mock.patch("sys.stdout", io.StringIO()):
        return aer.run_archive(store(fake), days, apply, err=err), err.getvalue()


def query_log_ttl_days():
    """The days of np-privacy.xml's system.query_log TTL, the figure the archive's default follows."""
    root = ET.fromstring((ROOT / "infra/posthog/clickhouse/np-privacy.xml").read_text())
    ttl = root.findtext("query_log/ttl") or ""
    m = re.fullmatch(r"\s*event_date\s*\+\s*INTERVAL\s+(\d+)\s+DAY\s+DELETE\s*", ttl, re.I)
    return int(m.group(1)) if m else None


class Retention(unittest.TestCase):
    def test_a_table_at_the_required_days_is_met(self):
        code, err = run(FakeClickHouse(30))
        self.assertEqual((code, err), (0, ""))

    def test_a_different_ttl_is_named_and_exits_1(self):
        code, err = run(FakeClickHouse(90))
        self.assertEqual(code, 1)
        self.assertIn(f"{TABLE}: TTL is 90 days, required 30 days", err)

    def test_no_ttl_at_all_is_not_met(self):
        code, err = run(FakeClickHouse(None))
        self.assertEqual(code, 1)
        self.assertIn("TTL is none", err)

    def test_check_changes_nothing(self):
        fake = FakeClickHouse(90)
        run(fake)
        self.assertFalse([q for q, _ in fake.seen if q.startswith("ALTER")])
        self.assertEqual(fake.ttl_days, 90)

    def test_apply_sets_the_ttl_and_reads_it_back(self):
        fake = FakeClickHouse(90)
        code, _ = run(fake, apply=True)
        self.assertEqual((code, fake.ttl_days), (0, 30))
        self.assertTrue(fake.seen[-1][0].startswith("SELECT"), "the last thing it does is read the TTL back")

    def test_a_table_that_keeps_its_old_ttl_after_apply_fails(self):
        code, err = run(FakeClickHouse(90, ignore_alter=True), apply=True)
        self.assertEqual(code, 1)
        self.assertIn("after --apply", err)

    def test_the_password_travels_in_a_header_not_the_url(self):
        fake = FakeClickHouse(30)
        run(fake)
        self.assertTrue(all(h.get("X-clickhouse-key") == "secret" for _, h in fake.seen))

    def test_unreadable_is_never_met(self):
        for fake in (FakeClickHouse(status=403), FakeClickHouse(unreachable=True), FakeClickHouse(missing=True)):
            with self.assertRaises(aer.RetentionError):
                run(fake)

    def test_above_the_policy_says_which_policy_and_by_how_many_days(self):
        code, err = run(FakeClickHouse(90), days=90)
        self.assertEqual(code, 0)
        self.assertIn("NP-APP-TELEMETRY-001 §5", err)
        self.assertIn("for 60 days", err)

    def test_at_or_below_the_policy_says_nothing(self):
        for days in (7, 30):
            self.assertEqual(run(FakeClickHouse(days), days=days)[1], "")

    def test_the_default_is_the_policys_30(self):
        self.assertEqual((aer.DEFAULT_DAYS, aer.POLICY_DAYS), (30, 30))

    def test_the_days_are_a_whole_number_of_1_to_365(self):
        self.assertEqual(aer.parse_days(" 45 "), 45)
        for bad in ("0", "-1", "366", "thirty", "", "1.5"):
            with self.assertRaises(aer.RetentionError, msg=bad):
                aer.parse_days(bad)

    def test_a_table_name_is_not_spliced_into_the_query_unchecked(self):
        with self.assertRaises(aer.RetentionError):
            aer.run(store(FakeClickHouse(30)), ["posthog.events; DROP TABLE x"], 30, False, err=io.StringIO())

    # @verifies REQ-SW03-34#e
    def test_it_runs_as_its_own_clickhouse_user_by_default(self):
        code, headers = main_with({"RETENTION_CLICKHOUSE_PASSWORD": "secret"}, FakeClickHouse(30))
        self.assertEqual(code, 0)
        self.assertTrue(headers and all(h.get("X-clickhouse-user") == "np_retention" for h in headers))

    # @verifies REQ-SW03-34#e
    def test_it_refuses_posthogs_application_user_and_sends_nothing(self):
        for name in ("posthog", " posthog "):
            fake = FakeClickHouse(30)
            code, headers = main_with({"RETENTION_CLICKHOUSE_USER": name, "RETENTION_CLICKHOUSE_PASSWORD": "secret"}, fake)
            self.assertEqual((code, headers), (2, []), name)

    # @verifies REQ-SW03-34#e
    def test_the_application_password_alone_does_not_run_it(self):
        code, headers = main_with({"CLICKHOUSE_USER": "posthog", "CLICKHOUSE_PASSWORD": "secret"}, FakeClickHouse(30))
        self.assertEqual((code, headers), (2, []))

    # @verifies REQ-SW03-34#f
    def test_the_archive_at_its_days_is_met(self):
        self.assertEqual(run_archive(FakeClickHouse(30)), (0, ""))

    # @verifies REQ-SW03-34#f
    def test_the_archive_with_only_posthogs_column_ttls_is_not_met(self):
        code, err = run_archive(FakeClickHouse(30, archive_days=None))
        self.assertEqual(code, 1)
        self.assertIn(f"{aer.ARCHIVE_TABLE}: row TTL is none, required {aer.ARCHIVE_DEFAULT_DAYS} days", err)

    # @verifies REQ-SW03-34#f
    def test_a_column_ttl_in_days_is_not_read_as_the_row_ttl(self):
        fake = FakeClickHouse(30, archive_days=None, archive_column_ttl=f"toIntervalDay({aer.ARCHIVE_DEFAULT_DAYS})")
        self.assertEqual(run_archive(fake)[0], 1)

    # @verifies REQ-SW03-34#f
    def test_a_different_archive_ttl_is_named(self):
        code, err = run_archive(FakeClickHouse(30, archive_days=90))
        self.assertEqual(code, 1)
        self.assertIn("row TTL is 90 days", err)

    # @verifies REQ-SW03-34#f
    def test_apply_sets_the_archive_ttl_and_reads_it_back(self):
        fake = FakeClickHouse(30, archive_days=None)
        self.assertEqual(run_archive(fake, apply=True)[0], 0)
        self.assertEqual(fake.archive_days, aer.ARCHIVE_DEFAULT_DAYS)
        self.assertIn(f"ALTER TABLE {aer.ARCHIVE_TABLE} MODIFY TTL toDateTime(initial_query_start_time) + toIntervalDay(", fake.seen[0][0])
        self.assertTrue(fake.seen[-1][0].startswith("SELECT"), "the last thing it does is read the TTL back")

    # @verifies REQ-SW03-34#f
    def test_an_archive_that_keeps_its_old_ttl_after_apply_fails(self):
        code, err = run_archive(FakeClickHouse(30, archive_days=None, ignore_alter=True), apply=True)
        self.assertEqual(code, 1)
        self.assertIn("after --apply", err)

    # @verifies REQ-SW03-34#f
    def test_a_missing_archive_is_never_met(self):
        with self.assertRaises(aer.RetentionError):
            run_archive(FakeClickHouse(30, archive_missing=True))

    # @verifies REQ-SW03-34#f
    def test_archive_days_above_the_policy_are_refused_not_warned(self):
        self.assertEqual(aer.parse_archive_days(" 7 "), 7)
        for bad in ("0", "31", "90", "three", ""):
            with self.assertRaises(aer.RetentionError, msg=bad):
                aer.parse_archive_days(bad)
        with self.assertRaises(aer.RetentionError):
            run_archive(FakeClickHouse(30, archive_days=31), days=31)

    # @verifies REQ-SW03-34#f
    def test_the_archive_default_is_the_query_logs_own_ttl(self):
        self.assertIsNotNone(query_log_ttl_days(), "np-privacy.xml has no query_log TTL in days to follow")
        self.assertEqual(aer.ARCHIVE_DEFAULT_DAYS, query_log_ttl_days())

    # @verifies REQ-SW03-34#f
    def test_every_run_checks_the_archive_too(self):
        code, _ = main_with({"RETENTION_CLICKHOUSE_PASSWORD": "secret"}, FakeClickHouse(30, archive_days=None))
        self.assertEqual(code, 1, "an events table at 30 days must not hide an archive with no row TTL")
        code, _ = main_with({"RETENTION_CLICKHOUSE_PASSWORD": "secret", "ARCHIVE_RETENTION_DAYS": "45"}, FakeClickHouse(30))
        self.assertEqual(code, 2)

    # ── the tables (OI-PRIV-56) ───────────────────────────────────────────────────────────────────────────────────────

    # @verifies REQ-SW03-34#h
    def test_the_ttl_is_set_on_every_table_the_live_stack_showed_without_a_shorter_one(self):
        self.assertEqual(aer.DEFAULT_TABLES, SET_TABLES)
        self.assertEqual(aer.BOUNDED_TABLES, tuple(POSTHOG_TTLS))
        grants = {q.text.strip() for q in ET.parse(ROOT / "infra/posthog/clickhouse/np-retention-user.xml").getroot().iter("query")}
        for table in SET_TABLES:
            self.assertIn(f"GRANT ALTER MODIFY TTL ON {table}", grants)
        for table in POSTHOG_TTLS:
            self.assertIn(f"GRANT SHOW TABLES ON {table}", grants)
            self.assertNotIn(f"GRANT ALTER MODIFY TTL ON {table}", grants, "a bounded table is never changed")

    # @verifies REQ-SW03-34#h
    def test_posthogs_own_shorter_ttls_are_met_weeks_included_and_apply_changes_none(self):
        fake = FakeBounded()
        self.assertEqual(run_bounded(fake, apply=True), (0, ""))
        self.assertEqual(fake.alters, [])
        self.assertEqual(aer.current_days(store(fake), "posthog.events_dead_letter_queue", aer.BOUND_TTL_IN_DDL), 28)
        self.assertEqual(aer.current_days(store(fake), "posthog.duplicate_events", aer.BOUND_TTL_IN_DDL), 7)

    # @verifies REQ-SW03-34#h
    def test_a_bounded_table_with_no_ttl_or_a_longer_one_is_named(self):
        for ttl, said in ((None, "none"), ("toDate(_timestamp) + toIntervalWeek(5)", "35 days"),
                          ("toDate(inserted_at) + toIntervalDay(31)", "31 days")):
            ttls = dict(POSTHOG_TTLS, **{"posthog.events_dead_letter_queue": ttl})
            code, err = run_bounded(FakeBounded(ttls))
            self.assertEqual(code, 1, ttl)
            self.assertIn(f"posthog.events_dead_letter_queue: PostHog's TTL is {said}, required at most 30 days", err)
        self.assertEqual(run_bounded(FakeBounded(), days=7)[0], 1, "9 days and 4 weeks exceed a 7-day retention")

    # @verifies REQ-SW03-34#h
    def test_a_bounded_table_that_is_missing_is_never_met(self):
        ttls = {k: v for k, v in POSTHOG_TTLS.items() if k != "posthog.duplicate_events"}
        with self.assertRaises(aer.RetentionError):
            run_bounded(FakeBounded(ttls))

    # @verifies REQ-SW03-34#h
    def test_every_run_checks_the_bounded_tables_too(self):
        class Both(FakeClickHouse):
            def __call__(self, request, timeout=None):
                args = urllib.parse.parse_qs(urllib.parse.urlparse(request.full_url).query)
                t = args.get("param_t", [""])[0]
                if not args["query"][0].startswith("ALTER") and f"posthog.{t}" in POSTHOG_TTLS:
                    return FakeBounded(dict(POSTHOG_TTLS, **{"posthog.duplicate_events": None}))(request, timeout)
                return super().__call__(request, timeout)

        code, _ = main_with({"RETENTION_CLICKHOUSE_PASSWORD": "secret"}, Both(30))
        self.assertEqual(code, 1, "the set tables at 30 days must not hide a bounded table with no TTL")

    def test_a_password_is_required_and_a_clear_text_remote_url_is_refused(self):
        self.assertEqual(aer.main(["--url", "http://localhost:8123", "--check"]), 2)
        with self.assertRaises(aer.RetentionError):
            aer.ClickHouse("http://analytics.example.org:8123", "u", "p")


def run_suite() -> int:
    result = unittest.TextTestRunner(stream=io.StringIO()).run(unittest.defaultTestLoader.loadTestsFromTestCase(Retention))
    return 0 if result.wasSuccessful() else 1


def self_test() -> int:
    """The suite must go red when the script is broken in the ways that matter, and stay green on the real one.

    Mutant 1: the comparison says every table is fine. Mutant 2: --apply trusts its ALTER and skips the read-back.
    Mutant 3: the policy warning is dropped (someone raises the value above 30 and is told nothing).
    Mutant 4: the refusal of PostHog's application user is dropped (OI-PRIV-47: the script would read as PostHog in any log).
    Mutant 5: the archive check always passes. Mutant 6: the row TTL is searched for in the whole DDL, column TTLs included.
    Mutant 7: the archive's default drifts from the query log's TTL.
    Mutant 8: the TTL is set on the events table alone (OI-PRIV-56). Mutant 9: the bounded check always passes.
    Mutant 10: a TTL in weeks is not read. Mutant 11: --apply sets the TTL on the bounded tables too.
    """
    problems = []
    if run_suite() != 0:
        problems.append("the suite is not green on the real script")
    real_diff, real_run, real_notice = aer.differences, aer.run, aer.POLICY_NOTICE
    try:
        aer.differences = lambda *a: []
        if run_suite() == 0:
            problems.append("mutant 1 (comparison always passes) was not caught")
    finally:
        aer.differences = real_diff

    def trusting(store, tables, days, apply, err=sys.stderr):
        if apply:
            for t in tables:
                store.query(f"ALTER TABLE {t} MODIFY TTL {aer.ttl_expression(days)}")
            return 0
        return real_run(store, tables, days, apply, err)

    try:
        aer.run = trusting
        if run_suite() == 0:
            problems.append("mutant 2 (--apply without a read-back) was not caught")
    finally:
        aer.run = real_run
    try:
        aer.POLICY_NOTICE = ""
        if run_suite() == 0:
            problems.append("mutant 3 (no policy warning above 30) was not caught")
    finally:
        aer.POLICY_NOTICE = real_notice
    real_app = aer.APPLICATION_USER
    try:
        aer.APPLICATION_USER = "\0no such user"
        if run_suite() == 0:
            problems.append("mutant 4 (runs as PostHog's application user) was not caught")
    finally:
        aer.APPLICATION_USER = real_app
    real_archive = aer.run_archive
    try:
        aer.run_archive = lambda *a, **k: 0
        if run_suite() == 0:
            problems.append("mutant 5 (archive check always passes) was not caught")
    finally:
        aer.run_archive = real_archive
    real_current = aer.current_days

    def whole_ddl(store, table, pattern=aer.TTL_IN_DDL):
        database, name = table.split(".")
        ddl = store.query("SELECT create_table_query FROM system.tables WHERE database = {db:String} AND name = {t:String}", db=database, t=name)
        if not ddl.strip():
            raise aer.RetentionError("missing")
        found = pattern.search(ddl)
        return int(found.group(1)) if found else None

    try:
        aer.current_days = whole_ddl
        if run_suite() == 0:
            problems.append("mutant 6 (a column TTL read as the row TTL) was not caught")
    finally:
        aer.current_days = real_current
    real_default = aer.ARCHIVE_DEFAULT_DAYS
    try:
        aer.ARCHIVE_DEFAULT_DAYS = real_default + 4
        if run_suite() == 0:
            problems.append("mutant 7 (the archive default drifts from query_log's TTL) was not caught")
    finally:
        aer.ARCHIVE_DEFAULT_DAYS = real_default
    for label, name, value in (
            ("mutant 8 (the events table alone)", "DEFAULT_TABLES", ("posthog.sharded_events",)),
            ("mutant 9 (the bounded check always passes)", "run_bounded", lambda *a, **k: 0),
            ("mutant 10 (weeks not read)", "BOUND_TTL_IN_DDL",
             re.compile(r"\bTTL\s+(?:toDate(?:Time)?\()?\s*\w+\s*\)?\s*\+\s*toInterval(Day)\((\d+)\)"))):
        real = getattr(aer, name)
        try:
            setattr(aer, name, value)
            if run_suite() == 0:
                problems.append(f"{label} was not caught")
        finally:
            setattr(aer, name, real)
    real_bounded = aer.run_bounded

    def changes_bounded(store, tables, days, apply, err=None):
        if apply:
            for t in tables:
                store.query(f"ALTER TABLE {t} MODIFY TTL {aer.ttl_expression(days)}")
        return real_bounded(store, tables, days, apply, err)

    try:
        aer.run_bounded = changes_bounded
        if run_suite() == 0:
            problems.append("mutant 11 (--apply changes a bounded table) was not caught")
    finally:
        aer.run_bounded = real_bounded
    for p in problems:
        print("FAIL self-test: " + p, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if problems else "PASS — the suite goes red on each broken script"))
    return 1 if problems else 0


if __name__ == "__main__":
    if "--self-test" in sys.argv[1:]:
        sys.exit(self_test())
    print(f"scanned: {unittest.defaultTestLoader.loadTestsFromTestCase(Retention).countTestCases()} retention cases")
    unittest.main(verbosity=2)

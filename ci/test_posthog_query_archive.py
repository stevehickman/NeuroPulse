#!/usr/bin/env python3
"""Tests for infra/posthog/stop_query_archive.py against a fake ClickHouse (NP-ANALYTICS-001 §7.6; OI-ANALYTICS-03; REQ-SW03-34 (g)).

The fake keeps the state the script reads and changes: the materialized views by database and name with their definitions, the
archive tables with their engines and row counts, and the Distributed tables' queued inserts. It also behaves like the archive:
while a view that reads system.query_log exists, every statement the script runs is copied into the archive's Buffer, as
ClickHouse's query log and PostHog's view would copy it. So a script that empties the archive before dropping the view leaves
rows behind, as it would on a real store. The cases that matter are the failures: a copying view (under any name), rows in any
archive table, or queued inserts must each exit 1 and be named; a view in another database is named and not dropped; the check
must read no row of the archive; an unreachable store exits 2.

Run: python3 ci/test_posthog_query_archive.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_posthog_query_archive.py --self-test
CI-Scans: the query-archive stop script's behaviour against a fake ClickHouse (a view still copying the query log, an archive table with rows or queued inserts, or a stop that empties before it drops the view, must not read as stopped)
CI-Scan-Paths: infra/posthog/stop_query_archive.py
CI-Self-Test-Reads-Tree: the mutants are made by patching the real stop_query_archive.py module that the suite imports from infra/posthog
"""
# @verifies-file REQ-SW03-34
import contextlib
import importlib.util
import io
import pathlib
import re
import sys
import unittest
import urllib.error
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parent.parent


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / f"infra/posthog/{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


sqa = load("stop_query_archive")
retention = load("apply_event_retention")

PH_VIEW = ("posthog", "ops_query_log_archive_v3_mv")
PH_VIEW_DDL = ("CREATE MATERIALIZED VIEW posthog.ops_query_log_archive_v3_mv TO posthog.writable_query_log_archive_v3 "
               "(`initial_query_start_time` DateTime64(6)) AS SELECT initial_query_start_time FROM system.query_log AS ql")
OTHER_VIEW = ("posthog", "events_json_mv")
OTHER_VIEW_DDL = "CREATE MATERIALIZED VIEW posthog.events_json_mv TO posthog.writable_events AS SELECT * FROM posthog.kafka_events_json"


def live_tables():
    return {"sharded_query_log_archive_v3": ["ReplicatedAggregatingMergeTree", 120],
            "query_log_archive_v3_buffer": ["Buffer", 4],
            "writable_query_log_archive_v3": ["Distributed", None],
            "query_log_archive": ["Distributed", None]}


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
    def __init__(self, views=None, tables=None, queue=None, down=False):
        self.views = {PH_VIEW: PH_VIEW_DDL, OTHER_VIEW: OTHER_VIEW_DDL} if views is None else dict(views)
        self.tables = live_tables() if tables is None else {k: list(v) for k, v in tables.items()}
        self.queue = dict(queue or {})
        self.down = down
        self.statements = []

    def copying(self):
        return [k for k, ddl in self.views.items() if k[0] != "system" and "system.query_log" in ddl.lower()]

    def __call__(self, request, timeout=None):
        if self.down:
            raise urllib.error.URLError("down")
        q = urllib.parse.parse_qs(urllib.parse.urlparse(request.full_url).query)
        sql = q["query"][0]
        params = {k[len("param_"):]: v[0] for k, v in q.items() if k.startswith("param_")}
        self.statements.append(sql)
        try:
            return self.answer(sql, params)
        finally:
            # The query log copies this statement into the archive through every view that still reads it.
            if self.copying() and "query_log_archive_v3_buffer" in self.tables:
                self.tables["query_log_archive_v3_buffer"][1] += 1

    def answer(self, sql, params):
        if sql == sqa.VIEWS_SQL:
            assert params["src"] == "system.query_log"
            return Response("".join(f"{d}\t{n}\n" for d, n in sorted(self.copying())))
        if sql == sqa.TABLES_SQL:
            assert (params["db"], params["mark"]) == ("posthog", "query_log_archive")
            null = "\\N"
            return Response("".join(f"{n}\t{e}\t{null if r is None else r}\n" for n, (e, r) in sorted(self.tables.items())))
        if sql == sqa.QUEUE_SQL:
            return Response("".join(f"{n}\t{f}\n" for n, f in sorted(self.queue.items()) if f > 0))
        m = re.fullmatch(r"DROP VIEW IF EXISTS `(\w+)`\.`(\w+)`", sql)
        if m:
            self.views.pop((m.group(1), m.group(2)), None)
            return Response()
        m = re.fullmatch(r"SYSTEM FLUSH DISTRIBUTED `posthog`\.`(\w+)`", sql)
        if m:
            files = self.queue.pop(m.group(1), 0)
            if files and "query_log_archive_v3_buffer" in self.tables:
                self.tables["query_log_archive_v3_buffer"][1] += files
            return Response()
        # ClickHouse 26.9 (the live stack at the pin, 2026-12-15, OI-PRIV-56): a Buffer cannot be truncated (code 48,
        # NOT_IMPLEMENTED, HTTP 501), and OPTIMIZE on it flushes what it holds into the table behind it.
        m = re.fullmatch(r"OPTIMIZE TABLE `posthog`\.`(\w+)`", sql)
        if m and self.tables.get(m.group(1), [None])[0] == "Buffer":
            held, self.tables[m.group(1)][1] = self.tables[m.group(1)][1], 0
            if "sharded_query_log_archive_v3" in self.tables:
                self.tables["sharded_query_log_archive_v3"][1] += held
            return Response()
        m = re.fullmatch(r"TRUNCATE TABLE `posthog`\.`(\w+)`", sql)
        if m and self.tables.get(m.group(1), [None])[0] == "Buffer":
            return Response("Code: 48. DB::Exception: Truncate is not supported by storage Buffer. (NOT_IMPLEMENTED)", 501)
        if m and m.group(1) in self.tables:
            self.tables[m.group(1)][1] = 0 if self.tables[m.group(1)][1] is not None else None
            return Response()
        return Response("unknown statement", 400)


def stopped():
    return FakeClickHouse(views={OTHER_VIEW: OTHER_VIEW_DDL},
                          tables={n: [e, None if r is None else 0] for n, (e, r) in live_tables().items()})


def run_with(fake, apply=False):
    err, out = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out):
        code = sqa.run(sqa.ClickHouse("http://clickhouse:8123", "default", "", opener=fake), apply, err=err)
    return code, err.getvalue()


class QueryArchive(unittest.TestCase):
    # @verifies REQ-SW03-34#g
    def test_a_stopped_empty_archive_passes_the_check(self):
        self.assertEqual(run_with(stopped()), (0, ""))

    # @verifies REQ-SW03-34#g
    def test_a_live_archive_fails_the_check_naming_the_view_and_the_rows(self):
        code, err = run_with(FakeClickHouse())
        self.assertEqual(code, 1)
        self.assertIn("posthog.ops_query_log_archive_v3_mv copies system.query_log", err)
        self.assertIn("posthog.sharded_query_log_archive_v3 holds 120 rows", err)
        self.assertIn("posthog.query_log_archive_v3_buffer holds", err)
        self.assertNotIn("events_json_mv", err)

    # @verifies REQ-SW03-34#g
    def test_apply_drops_the_view_first_empties_every_table_and_keeps_the_tables(self):
        fake = FakeClickHouse(queue={"writable_query_log_archive_v3": 3})
        code, err = run_with(fake, apply=True)
        self.assertEqual((code, err), (0, ""))
        changes = [s for s in fake.statements if not s.startswith("SELECT")]
        self.assertEqual(changes[0], "DROP VIEW IF EXISTS `posthog`.`ops_query_log_archive_v3_mv`")
        self.assertIn("SYSTEM FLUSH DISTRIBUTED `posthog`.`writable_query_log_archive_v3`", changes)
        self.assertIn("OPTIMIZE TABLE `posthog`.`query_log_archive_v3_buffer`", changes)
        self.assertNotIn("TRUNCATE TABLE `posthog`.`query_log_archive_v3_buffer`", changes)
        self.assertLess(changes.index("OPTIMIZE TABLE `posthog`.`query_log_archive_v3_buffer`"),
                        changes.index("TRUNCATE TABLE `posthog`.`sharded_query_log_archive_v3`"),
                        "the Buffer is flushed before the table it flushes into is emptied")
        self.assertIn("TRUNCATE TABLE `posthog`.`sharded_query_log_archive_v3`", changes)
        self.assertFalse(any(s.startswith(("DROP TABLE", "TRUNCATE TABLE `posthog`.`query_log_archive`")) for s in changes))
        self.assertEqual(set(fake.tables), set(live_tables()), "the tables stay; PostHog's query language reads them")
        self.assertIn(OTHER_VIEW, fake.views, "a view that does not read the query log is left alone")
        self.assertTrue(fake.statements[-1].startswith("SELECT"), "--apply ends by reading the state back")

    # @verifies REQ-SW03-34#g
    def test_a_renamed_view_is_found_by_its_definition(self):
        renamed = ("posthog", "query_log_archive_v4_mv")
        fake = FakeClickHouse(views={renamed: PH_VIEW_DDL.replace("v3_mv", "v4_mv").replace("system.query_log", "SYSTEM.QUERY_LOG")})
        self.assertIn("query_log_archive_v4_mv copies", run_with(fake)[1])
        self.assertEqual(run_with(fake, apply=True), (0, ""))
        self.assertNotIn(renamed, fake.views)

    # @verifies REQ-SW03-34#g
    def test_a_view_in_another_database_is_named_and_not_dropped(self):
        stray = ("default", "my_query_copy")
        fake = FakeClickHouse(views={stray: "CREATE MATERIALIZED VIEW default.my_query_copy AS SELECT query FROM system.query_log"})
        code, err = run_with(fake, apply=True)
        self.assertEqual(code, 1)
        self.assertIn("default.my_query_copy copies system.query_log", err)
        self.assertIn(stray, fake.views)

    # @verifies REQ-SW03-34#g
    def test_queued_inserts_are_named(self):
        code, err = run_with(FakeClickHouse(views={}, tables={"writable_query_log_archive_v3": ["Distributed", None]},
                                            queue={"writable_query_log_archive_v3": 2}))
        self.assertEqual(code, 1)
        self.assertIn("writable_query_log_archive_v3 has 2 queued insert files", err)

    # @verifies REQ-SW03-34#g
    def test_the_check_reads_no_row_of_the_archive(self):
        fake = FakeClickHouse()
        run_with(fake)
        for sql in fake.statements:
            self.assertTrue(re.search(r"\bFROM system\.(tables|distribution_queue)\b", sql), sql)
            self.assertNotRegex(sql, r"(?i)\bFROM\s+`?posthog`?\.")

    # @verifies REQ-SW03-34#g
    def test_an_unreachable_store_exits_2_and_odd_names_or_counts_are_refused(self):
        with contextlib.redirect_stderr(io.StringIO()), contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(sqa.main(["--url", "http://127.0.0.1:1", "--check"], env={}), 2)
        with self.assertRaises(sqa.ArchiveError):
            run_with(FakeClickHouse(views={("posthog", "x`; DROP TABLE y"): PH_VIEW_DDL}), apply=True)
        with self.assertRaises(sqa.ArchiveError):
            run_with(FakeClickHouse(views={}, tables={"query_log_archive_v3_buffer": ["Buffer", "lots"]}))
        with self.assertRaises(sqa.ArchiveError):
            sqa.ClickHouse("http://analytics.example.org:8123", "default", "")

    # @verifies REQ-SW03-34#g
    def test_the_ttl_backstop_names_a_table_this_script_empties(self):
        database, table = retention.ARCHIVE_TABLE.split(".")
        self.assertEqual(database, sqa.DATABASE)
        self.assertIn(sqa.ARCHIVE_MARK, table)
        self.assertIn(table, live_tables())


def run_suite() -> int:
    result = unittest.TextTestRunner(stream=io.StringIO()).run(unittest.defaultTestLoader.loadTestsFromTestCase(QueryArchive))
    for _, tb in result.failures + result.errors:
        print(tb.strip().splitlines()[-1], file=sys.stderr)
    return 0 if result.wasSuccessful() else 1


def self_test() -> int:
    """The suite must go red when the script is broken in the ways that matter, and stay green on the real one.

    Mutant 1: the check finds nothing. Mutant 2: --apply empties the archive before it drops the view (the view copies the
    emptying statements back in). Mutant 3: --apply leaves the Buffer alone. Mutant 4: the check ignores copying views.
    Mutant 5: --apply truncates the Buffer, which ClickHouse 26.9 refuses (OI-PRIV-56). Mutant 6: --apply flushes the Buffer
    after emptying the table it flushes into.
    """
    problems = []
    if run_suite() != 0:
        problems.append("the suite is not green on the real script")
    saved = sqa.differences, sqa.stop
    real_diff = sqa.differences

    def empties_first(store):
        tables = sqa.archive_tables(store)
        for name, engine, _ in tables:
            if engine == "Buffer" or engine.endswith("MergeTree"):
                store.query(f"TRUNCATE TABLE {sqa._name(sqa.DATABASE, name)}")
        for database, view in sqa.copying_views(store):
            if database == sqa.DATABASE:
                store.query(f"DROP VIEW IF EXISTS {sqa._name(database, view)}")

    def truncates_buffer(store):
        for database, view in sqa.copying_views(store):
            if database == sqa.DATABASE:
                store.query(f"DROP VIEW IF EXISTS {sqa._name(database, view)}")
        for name, engine, _ in sqa.archive_tables(store):
            if engine == "Buffer" or engine.endswith("MergeTree"):
                store.query(f"TRUNCATE TABLE {sqa._name(sqa.DATABASE, name)}")

    def flushes_last(store):
        for database, view in sqa.copying_views(store):
            if database == sqa.DATABASE:
                store.query(f"DROP VIEW IF EXISTS {sqa._name(database, view)}")
        tables = sqa.archive_tables(store)
        for name, engine, _ in tables:
            if engine.endswith("MergeTree"):
                store.query(f"TRUNCATE TABLE {sqa._name(sqa.DATABASE, name)}")
        for name, engine, _ in tables:
            if engine == "Buffer":
                store.query(f"OPTIMIZE TABLE {sqa._name(sqa.DATABASE, name)}")

    def skips_buffer(store):
        for database, view in sqa.copying_views(store):
            if database == sqa.DATABASE:
                store.query(f"DROP VIEW IF EXISTS {sqa._name(database, view)}")
        for name, engine, _ in sqa.archive_tables(store):
            if engine.endswith("MergeTree"):
                store.query(f"TRUNCATE TABLE {sqa._name(sqa.DATABASE, name)}")

    mutants = (
        ("the check finds nothing", lambda: setattr(sqa, "differences", lambda store: [])),
        ("apply empties before dropping the view", lambda: setattr(sqa, "stop", empties_first)),
        ("apply leaves the Buffer", lambda: setattr(sqa, "stop", skips_buffer)),
        ("apply truncates the Buffer", lambda: setattr(sqa, "stop", truncates_buffer)),
        ("apply flushes the Buffer last", lambda: setattr(sqa, "stop", flushes_last)),
        ("the check ignores copying views", lambda: setattr(sqa, "differences", lambda store: [d for d in real_diff(store) if "copies" not in d])),
    )
    for label, break_it in mutants:
        try:
            break_it()
            if run_suite() == 0:
                problems.append(f"mutant '{label}' survived")
        finally:
            sqa.differences, sqa.stop = saved
    for p in problems:
        print("FAIL " + p, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if problems else "PASS — the suite goes red on each broken script"))
    return 1 if problems else 0


def main(argv) -> int:
    if "--self-test" in argv:
        return self_test()
    code = run_suite()
    print("scanned: 1 script (infra/posthog/stop_query_archive.py)")
    print("query archive: " + ("FAIL" if code else "OK"))
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

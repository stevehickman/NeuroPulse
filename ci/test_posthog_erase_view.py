#!/usr/bin/env python3
"""Tests for infra/posthog/apply_erase_view.py against a fake ClickHouse (NP-ANALYTICS-001 §7.6; OI-ANALYTICS-03 (5), OI-PRIV-48).

The fake keeps the state the script creates and reads: the definer user (and the hosts it may log in from), its grants, and the
views by name. The cases that matter are the failures: a definer that can log in, a definer with any right beyond reading
distinct_id on the events table, a missing view, a view that runs as its caller (INVOKER) or with another definer, or one whose
query is not the narrow one, must each exit 1 and be named; an unreachable store exits 2; --apply must create exactly the
narrow pieces and read them back.

Run: python3 ci/test_posthog_erase_view.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_posthog_erase_view.py --self-test
CI-Scans: the erasure view script's behaviour against a fake ClickHouse (a definer that can log in or holds more than one column right, a view that is missing, runs as its caller or answers more than the narrow question, or a batch table that is missing, on disk or of another shape, must not read as in place)
CI-Scan-Paths: infra/posthog/apply_erase_view.py
CI-Self-Test-Reads-Tree: the mutants are made by patching the real apply_erase_view.py module that the suite imports from infra/posthog
"""
# @verifies-file REQ-SW03-22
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
spec = importlib.util.spec_from_file_location("apply_erase_view", ROOT / "infra/posthog/apply_erase_view.py")
aev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(aev)

TABLE = "posthog.sharded_events"
VIEW = "posthog.np_erase_present_sharded_events"
# As ClickHouse 26.9.5.2-posthog-c73aad4ad67d stored it on the live stack at the pin (2026-12-15, OI-PRIV-56): the parameter in
# parentheses, the map key in parentheses, quotes escaped. The authored text never appears verbatim.
GOOD_DDL = ("CREATE VIEW posthog.np_erase_present_sharded_events (`distinct_id` String) DEFINER = np_erase_definer "
            "SQL SECURITY DEFINER AS SELECT DISTINCT distinct_id FROM posthog.sharded_events WHERE distinct_id IN ({ids:Array(String)})")
TOPHOG = "posthog.sharded_tophog"
TOPHOG_DDL = ("CREATE VIEW posthog.np_erase_present_sharded_tophog (`distinct_id` String) DEFINER = np_erase_definer "
              "SQL SECURITY DEFINER AS SELECT DISTINCT key[\\'distinct_id\\'] AS distinct_id FROM posthog.sharded_tophog "
              "WHERE (key[\\'distinct_id\\']) IN ({ids:Array(String)})")
LIVE_TABLES = ("posthog.sharded_events", "posthog.sharded_events_json", "posthog.sharded_events_recent",
               "posthog.sharded_events_json_recent", TOPHOG)


def format_26_9(select: str) -> str:
    """The SELECT as ClickHouse 26.9 prints it (formatQuerySingleLine, and the stored view): seen live, not guessed."""
    select = select.replace("IN {ids:Array(String)}", "IN ({ids:Array(String)})")
    select = select.replace("WHERE key['distinct_id'] IN", "WHERE (key['distinct_id']) IN")
    return select.replace("'", "\\'")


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
    """Answers the script's statements from a small model of ClickHouse's access and table state."""

    def __init__(self, definer=True, hosts="[]\t[]\t[]\t[]", grants=None, views=None, down=False, batch="Memory",
                 batch_columns=None):
        self.batch = batch  # the batch table's engine, or None when it does not exist
        self.batch_columns = list(aev.BATCH_COLUMNS) if batch_columns is None else list(batch_columns)
        self.definer = definer
        self.hosts = hosts
        self.grants = [f"GRANT SELECT(distinct_id) ON {TABLE} TO np_erase_definer"] if grants is None else list(grants)
        self.views = {VIEW: GOOD_DDL} if views is None else dict(views)
        self.down = down
        self.statements = []

    def __call__(self, request, timeout=None):
        if self.down:
            raise urllib.error.URLError("down")
        q = urllib.parse.parse_qs(urllib.parse.urlparse(request.full_url).query)
        sql = q["query"][0]
        params = {k[len("param_"):]: v[0] for k, v in q.items() if k.startswith("param_")}
        self.statements.append(sql)
        if sql.startswith("CREATE USER IF NOT EXISTS"):
            if not self.definer:
                self.definer, self.hosts = True, "[]\t[]\t[]\t[]"
            return Response()
        if sql.startswith("ALTER USER") and sql.endswith("HOST NONE"):
            self.hosts = "[]\t[]\t[]\t[]"
            return Response()
        if sql.startswith("REVOKE ALL"):
            self.grants = []
            return Response()
        if sql.startswith("GRANT "):
            self.grants.append(sql)
            return Response()
        if sql.startswith("CREATE OR REPLACE VIEW"):
            m = re.match(r"CREATE OR REPLACE VIEW (\S+) \(distinct_id String\) (.* AS )(SELECT .*)$", sql)
            self.views[m.group(1)] = f"CREATE VIEW {m.group(1)} (`distinct_id` String) {m.group(2)}{format_26_9(m.group(3))}"
            return Response()
        if sql.startswith("SELECT formatQuerySingleLine"):
            return Response(format_26_9(params["q"]) + "\n")
        if sql.startswith("SELECT host_ip"):
            return Response(self.hosts + "\n" if self.definer and params.get("u") == "np_erase_definer" else "")
        if sql.startswith("SHOW GRANTS FOR"):
            return Response("\n".join(self.grants) + "\n") if self.definer else Response("", 404)
        if sql.startswith("CREATE TABLE IF NOT EXISTS"):
            if self.batch is None:
                m = re.match(r"CREATE TABLE IF NOT EXISTS \S+ \((.*)\) ENGINE = (\w+)", sql)
                self.batch = m.group(2)
                self.batch_columns = [tuple(c.split()[:2]) for c in m.group(1).split(", ")]
            return Response()
        if sql.startswith("SELECT engine FROM system.tables"):
            return Response((self.batch or "") + "\n" if f"{params['db']}.{params['t']}" == aev.BATCH_TABLE else "\n")
        if sql.startswith("SELECT name, type FROM system.columns"):
            if self.batch is None:
                return Response("")
            return Response("".join(f"{n}\t{t}\n" for n, t in self.batch_columns))
        if sql.startswith("SELECT create_table_query"):
            return Response(self.views.get(f"{params['db']}.{params['t']}", "") + "\n")
        return Response("unknown statement", 400)


def run_with(fake, apply=False, tables=(TABLE,)):
    err = io.StringIO()
    out = io.StringIO()
    saved = sys.stdout
    sys.stdout = out
    try:
        code = aev.run(aev.ClickHouse("http://clickhouse:8123", "default", "", opener=fake), list(tables), apply, err=err)
    finally:
        sys.stdout = saved
    return code, err.getvalue()


class ErasureView(unittest.TestCase):
    # @verifies REQ-SW03-45#c
    def test_it_refuses_to_run_as_posthogs_users_or_without_a_password(self):
        # PostHog's application and every script are separate ClickHouse users (NP-ANALYTICS-001 §7.7 (3)); the store is never
        # reached when the script is told to run as one of PostHog's users.
        for user in sorted(aev.POSTHOG_USERS):
            with self.subTest(user=user), contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(aev.main(["--url", "http://127.0.0.1:9", "--check"],
                                          env={"ERASE_VIEW_CLICKHOUSE_USER": user, "ERASE_VIEW_CLICKHOUSE_PASSWORD": "x"}), 2)
        with contextlib.redirect_stderr(io.StringIO()) as err:
            self.assertEqual(aev.main(["--url", "http://127.0.0.1:9", "--check"], env={}), 2)
        self.assertIn("ERASE_VIEW_CLICKHOUSE_PASSWORD", err.getvalue())
        self.assertEqual(aev.DEFAULT_USER, "np_access_admin")

    # @verifies REQ-SW03-22#g
    def test_the_narrow_view_in_place_passes_the_check(self):
        self.assertEqual(run_with(FakeClickHouse()), (0, ""))

    # @verifies REQ-SW03-22#g
    def test_apply_creates_the_definer_with_no_host_one_right_and_the_view_then_reads_them_back(self):
        fake = FakeClickHouse(definer=False, grants=[], views={})
        code, err = run_with(fake, apply=True)
        self.assertEqual((code, err), (0, ""))
        joined = "\n".join(fake.statements)
        self.assertIn("HOST NONE", joined)
        self.assertIn(f"GRANT SELECT(distinct_id) ON {TABLE} TO np_erase_definer", fake.statements)
        create = next(s for s in fake.statements if s.startswith("CREATE OR REPLACE VIEW"))
        self.assertIn("DEFINER = np_erase_definer SQL SECURITY DEFINER", create)
        self.assertIn("WHERE distinct_id IN {ids:Array(String)}", create)
        self.assertTrue(fake.statements.index("REVOKE ALL ON *.* FROM np_erase_definer") <
                        fake.statements.index(f"GRANT SELECT(distinct_id) ON {TABLE} TO np_erase_definer"))
        create_at = fake.statements.index(create)
        self.assertTrue(any(s.startswith("SELECT create_table_query") for s in fake.statements[create_at:]),
                        "--apply ends by reading the view back")
        self.assertFalse(any(s.startswith(("CREATE", "GRANT", "REVOKE", "ALTER")) for s in fake.statements[create_at + 2:]),
                         "after the view and the batch table are made, --apply only reads")

    # @verifies REQ-SW03-22#g
    def test_a_definer_that_can_log_in_is_named(self):
        code, err = run_with(FakeClickHouse(hosts="['::/0']\t[]\t[]\t[]"))
        self.assertEqual(code, 1)
        self.assertIn("can log in", err)

    # @verifies REQ-SW03-22#g
    def test_a_definer_with_more_than_the_one_column_right_is_named(self):
        for extra in ("GRANT SELECT ON posthog.sharded_events TO np_erase_definer",
                      "GRANT SELECT(distinct_id, properties) ON posthog.sharded_events TO np_erase_definer",
                      "GRANT ALTER DELETE ON posthog.sharded_events TO np_erase_definer"):
            fake = FakeClickHouse(grants=[f"GRANT SELECT(distinct_id) ON {TABLE} TO np_erase_definer", extra])
            code, err = run_with(fake)
            self.assertEqual(code, 1, extra)
            self.assertIn("holds", err)

    # @verifies REQ-SW03-22#g
    def test_a_missing_definer_or_view_is_named(self):
        self.assertEqual(run_with(FakeClickHouse(definer=False))[0], 1)
        code, err = run_with(FakeClickHouse(views={}))
        self.assertEqual(code, 1)
        self.assertIn("does not exist", err)

    # @verifies REQ-SW03-22#g
    def test_a_view_that_runs_as_its_caller_or_answers_more_is_named(self):
        for ddl in (GOOD_DDL.replace("SQL SECURITY DEFINER", "SQL SECURITY INVOKER"),
                    GOOD_DDL.replace("DEFINER = np_erase_definer", "DEFINER = default"),
                    GOOD_DDL.replace(" WHERE distinct_id IN ({ids:Array(String)})", ""),
                    GOOD_DDL.replace("SELECT DISTINCT distinct_id", "SELECT DISTINCT distinct_id, properties")):
            code, err = run_with(FakeClickHouse(views={VIEW: ddl}))
            self.assertEqual(code, 1, ddl)
            self.assertIn("not the narrow view", err)

    # @verifies REQ-SW03-22#g
    def test_an_unreachable_store_exits_2_and_a_bad_table_name_is_refused(self):
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(aev.main(["--url", "http://127.0.0.1:1", "--check"], env={}), 2)
        with self.assertRaises(aev.ViewError):
            run_with(FakeClickHouse(), tables=("posthog.events; DROP TABLE x",))
        with self.assertRaises(aev.ViewError):
            aev.ClickHouse("http://analytics.example.org:8123", "default", "")

    # @verifies REQ-SW03-22#g
    def test_the_view_is_named_after_its_table(self):
        self.assertEqual(aev.view_name(TABLE), VIEW)

    # @verifies REQ-SW03-22#g
    def test_the_check_reads_the_view_as_the_server_prints_it_not_as_it_was_authored(self):
        self.assertNotIn(aev.view_select(TABLE), GOOD_DDL, "26.9 does not store the authored text")
        self.assertEqual(run_with(FakeClickHouse())[0], 0)
        loose = GOOD_DDL.replace("WHERE distinct_id IN ({ids:Array(String)})", "WHERE 1")
        code, err = run_with(FakeClickHouse(views={VIEW: loose}))
        self.assertEqual(code, 1)
        self.assertIn("is not the narrow view", err)

    # @verifies REQ-SW03-22#i
    def test_apply_creates_the_batch_table_in_memory_and_the_check_reads_it_back(self):
        fake = FakeClickHouse(definer=False, grants=[], views={}, batch=None)
        self.assertEqual(run_with(fake, apply=True), (0, ""))
        create = next(s for s in fake.statements if s.startswith("CREATE TABLE"))
        self.assertEqual(create, "CREATE TABLE IF NOT EXISTS posthog.np_erase_batch "
                                 "(batch String, id String, at DateTime DEFAULT now()) ENGINE = Memory")
        self.assertIn("SELECT engine FROM system.tables", "\n".join(fake.statements[fake.statements.index(create):]))

    # @verifies REQ-SW03-22#i
    def test_a_missing_batch_table_one_on_disk_or_one_of_another_shape_is_named(self):
        cases = ((dict(batch=None), "posthog.np_erase_batch does not exist"),
                 (dict(batch="MergeTree"), "posthog.np_erase_batch is a MergeTree table; it must be a Memory table"),
                 (dict(batch_columns=[("batch", "String"), ("id", "String")]), "posthog.np_erase_batch has the columns"))
        for kwargs, named in cases:
            with self.subTest(**{k: str(v) for k, v in kwargs.items()}):
                code, err = run_with(FakeClickHouse(**kwargs))
                self.assertEqual(code, 1)
                self.assertIn(named, err)

    # @verifies REQ-SW03-22#i
    def test_apply_does_not_replace_a_batch_table_of_the_wrong_engine_and_says_so(self):
        fake = FakeClickHouse(batch="MergeTree")
        code, err = run_with(fake, apply=True)
        self.assertEqual(code, 1)
        self.assertIn("after --apply, posthog.np_erase_batch is a MergeTree table", err)
        self.assertFalse(any(s.startswith("DROP") for s in fake.statements), "dropping is left to a person")

    # @verifies REQ-SW03-22#h
    def test_the_five_tables_and_the_tophog_key(self):
        self.assertEqual(aev.DEFAULT_TABLES, LIVE_TABLES)
        self.assertEqual(aev.definer_grant(TOPHOG), f"GRANT SELECT(key) ON {TOPHOG} TO np_erase_definer")
        for table in LIVE_TABLES[:-1]:
            self.assertEqual(aev.definer_grant(table), f"GRANT SELECT(distinct_id) ON {table} TO np_erase_definer")
        self.assertEqual(aev.view_select(TOPHOG), "SELECT DISTINCT key['distinct_id'] AS distinct_id FROM posthog.sharded_tophog "
                                                  "WHERE key['distinct_id'] IN {ids:Array(String)}")

    # @verifies REQ-SW03-22#h
    def test_apply_on_all_five_tables_passes_the_check_and_a_tophog_view_on_the_wrong_column_is_named(self):
        fake = FakeClickHouse(definer=False, grants=[], views={})
        self.assertEqual(run_with(fake, apply=True, tables=LIVE_TABLES)[0], 0)
        self.assertEqual(fake.views[aev.view_name(TOPHOG)], TOPHOG_DDL)
        self.assertEqual(sorted(g for g in fake.grants), sorted(aev.definer_grant(t) for t in LIVE_TABLES))
        wrong = dict(fake.views)
        wrong[aev.view_name(TOPHOG)] = TOPHOG_DDL.replace("key[\\'distinct_id\\']", "distinct_id")
        code, err = run_with(FakeClickHouse(grants=fake.grants, views=wrong), tables=LIVE_TABLES)
        self.assertEqual(code, 1)
        self.assertIn("np_erase_present_sharded_tophog is not the narrow view", err)


def run_suite() -> int:
    result = unittest.TextTestRunner(stream=io.StringIO()).run(unittest.defaultTestLoader.loadTestsFromTestCase(ErasureView))
    for _, tb in result.failures + result.errors:
        print(tb.strip().splitlines()[-1], file=sys.stderr)
    return 0 if result.wasSuccessful() else 1


def self_test() -> int:
    """The suite must go red when the script is broken in the ways that matter, and stay green on the real one.

    Mutant 1: the check finds nothing wrong. Mutant 2: the view runs as its caller (the relay's user would then need the
    column). Mutant 3: the definer may log in from anywhere. Mutant 4: the check ignores rights beyond the one column.
    Mutant 5: the check compares the authored text, which ClickHouse 26.9 never stores (OI-PRIV-56). Mutant 6: tophog's view
    reads a distinct_id column it does not have. Mutant 7: the batch table is not checked. Mutant 8: the batch table is made
    on disk (OI-PRIV-56).
    """
    problems = []
    if run_suite() != 0:
        problems.append("the suite is not green on the real script")
    saved = (aev.differences, aev.create_view_sql, aev.run, aev.ClickHouse.query, aev.ID_EXPRESSIONS, aev.batch_differences,
             aev.create_batch_sql)
    real_query = aev.ClickHouse.query

    def authored_text(store, sql, **params):
        return "" if sql.startswith("SELECT formatQuerySingleLine") else real_query(store, sql, **params)

    real_create, real_run, real_diff, real_batch = aev.create_view_sql, aev.run, aev.differences, aev.create_batch_sql

    def no_host_none_run(store, tables, apply, err=sys.stderr):
        if apply:
            store.query(f"CREATE USER IF NOT EXISTS {aev.DEFINER} IDENTIFIED BY 'x'")
            for t in tables:
                store.query(aev.definer_grant(t))
                store.query(aev.create_view_sql(t))
        return 0

    def ignores_extra_rights(store, tables):
        return [d for d in real_diff(store, tables) if "holds" not in d]

    mutants = (
        ("the check finds nothing", lambda: setattr(aev, "differences", lambda store, tables: [])),
        ("the view runs as its caller", lambda: setattr(aev, "create_view_sql", lambda t: real_create(t).replace("SQL SECURITY DEFINER", "SQL SECURITY INVOKER"))),
        ("the definer may log in", lambda: setattr(aev, "run", no_host_none_run)),
        ("rights beyond the column are ignored", lambda: setattr(aev, "differences", ignores_extra_rights)),
        ("the authored text is compared", lambda: setattr(aev.ClickHouse, "query", authored_text)),
        ("tophog read by a distinct_id column", lambda: setattr(aev, "ID_EXPRESSIONS", {})),
        ("the batch table is not checked", lambda: setattr(aev, "batch_differences", lambda store: [])),
        ("the batch table is made on disk", lambda: setattr(aev, "create_batch_sql", lambda: real_batch().replace("Memory", "MergeTree ORDER BY at"))),
    )
    for label, break_it in mutants:
        try:
            break_it()
            if run_suite() == 0:
                problems.append(f"mutant '{label}' survived")
        finally:
            (aev.differences, aev.create_view_sql, aev.run, aev.ClickHouse.query, aev.ID_EXPRESSIONS, aev.batch_differences,
             aev.create_batch_sql) = saved
    for p in problems:
        print("FAIL " + p, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if problems else "PASS — the suite goes red on each broken script"))
    return 1 if problems else 0


def main(argv) -> int:
    if "--self-test" in argv:
        return self_test()
    code = run_suite()
    print("scanned: 1 script (infra/posthog/apply_erase_view.py)")
    print("erasure view: " + ("FAIL" if code else "OK"))
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

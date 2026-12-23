#!/usr/bin/env python3
"""Tests for infra/posthog/erase_relay.py against a fake ClickHouse (NP-ANALYTICS-001 §7.6, OI-ANALYTICS-01, OI-PRIV-48).

The relay is the server half of the app's erasure contract (REQ-SW03-19): 200 means the store holds no events under the ID and
the app drops it; 202 means the relay has queued it for a batched delete and the app keeps it; 5xx or no answer means it is kept
and retried. The cases that matter are the ones where that contract could be broken: a 200 for an ID the store still holds, a
202 for an ID that was not durably queued, a batch that failed but left the queue, an ID spliced into a query, a refused request
that spends the rate limit, an unbounded caller, and an ID or address that reaches a log. Since 2026-12-15 (OI-PRIV-56) also
that the relay reaches every table a live stack showed the ID in, and no fewer: an ID held in one table only is not answered 200,
the tophog metrics are read and deleted by their map key, and the live self-check writes its probe into every table and fails
if any keeps it.

Run: python3 ci/test_posthog_erase_relay.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_posthog_erase_relay.py --self-test
CI-Scans: the erasure relay's behaviour against a fake ClickHouse (200 only when no table holds anything under the ID, 202 only after the ID is queued on disk, a failed batch stays queued, IDs are bound parameters, malformed requests are refused before the rate limit, excessive requests are refused, nothing identifying is logged), and that the relay, the view script, the compose default and np_erase's grants name the same five tables the live map found (OI-PRIV-56)
CI-Scan-Paths: infra/posthog/erase_relay.py infra/posthog/apply_erase_view.py infra/posthog/docker-compose.neurone.yml infra/posthog/clickhouse/np-erase-user.xml
CI-Self-Test-Reads-Tree: the mutants are made by patching the real erase_relay.py module that the suite imports from infra/posthog
"""
# @verifies-file REQ-SW03-22
import contextlib
import http.client
import http.server
import importlib.util
import io
import json
import os
import pathlib
import re
import stat
import sys
import tempfile
import threading
import time
import unittest
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("erase_relay", ROOT / "infra/posthog/erase_relay.py")
er = importlib.util.module_from_spec(spec)
spec.loader.exec_module(er)

GOOD_ID = "0b1c2d3e-4f50-6172-8394-a5b6c7d8e9f0"
OTHER_ID = "ffffffff-0000-1111-2222-333333333333"
THIRD_ID = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"
USER, PASSWORD = "eraser", "s3cret-pass"
# Every table a live stack at the pinned commit showed an event of the app's shape to reach (2026-12-15, OI-PRIV-56;
# NP-ANALYTICS-001 §7.6), and the one that keeps the ID under another name. Written out here, not read from the relay, so that a
# relay that drops a table fails.
LIVE_TABLES = (
    "posthog.sharded_events",
    "posthog.sharded_events_json",
    "posthog.sharded_events_recent",
    "posthog.sharded_events_json_recent",
    "posthog.sharded_tophog",
)
TOPHOG = "posthog.sharded_tophog"
VIEW = re.compile(r"FROM (\w+)\.np_erase_present_(\w+)\(")
INTO = re.compile(r"^INSERT INTO (\w+\.\w+) ")
ALTER = re.compile(r"^ALTER TABLE (\w+\.\w+) ")
LAST_BUCKET = []  # the bucket of the relay most recently started, for the self-test's token-order mutant


BATCH = er.BATCH_TABLE
BATCH_READ = f"(SELECT id FROM {BATCH} WHERE batch = {{batch:String}})"


def as_kept(query, params):
    """A query as ClickHouse keeps a mutation's command (system.mutations, ZooKeeper): every bound parameter's value written in
    (seen on the live stack: `IN {ids:Array(String)}` is kept as `IN _CAST(['<id>'], 'Array(String)')`, OI-PRIV-56)."""
    return re.sub(r"\{(\w+):[^}]+\}", lambda m: params.get("param_" + m.group(1), ""), query)


class FakeClickHouse:
    """A store that holds events under the IDs in `held` (in every table) and in `held_in[table]` (in that table only). It answers
    a view's SELECT with the IDs among those asked about that its table holds, its ALTER ... DELETE by forgetting them in that
    table, and an INSERT (the self-check's probe) by holding `param_id` in that table. The batch table is modelled too: an INSERT
    into it keeps (token, id, at) rows, a delete that reads it by token forgets the IDs of that token's rows, and a delete on it
    forgets the rows of a token or those older than an age, against the fake's own clock `now`. Every delete on an events table
    is also kept as ClickHouse keeps a mutation's command (`kept`, parameters written in), and system.mutations is answered from
    it. `select_status` / `delete_status` / `batch_status` force an answer (None drops the connection); `direct_status` answers
    a direct read of a table (not through a view); a table in `ignore_delete_in` answers a delete 200 and forgets nothing. Every
    request is recorded as (kind, params, headers)."""

    def __init__(self, held=()):
        self.held = set(held)
        self.held_in = {}
        self.select_status = 200
        self.delete_status = 200
        self.batch_status = 200
        self.direct_status = None
        self.ignore_delete_in = set()
        self.batch_rows = []
        self.kept = []
        self.now = 1_000_000.0
        self.seen = []
        outer = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def log_message(self, *a):
                pass

            def do_POST(self):
                params = {k: v[0] for k, v in urllib.parse.parse_qs(urllib.parse.urlparse(self.path).query).items()}
                query = params.get("query", "")
                if query.startswith((f"INSERT INTO {BATCH} ", f"ALTER TABLE {BATCH} ")):
                    kind = "batch"
                elif query.startswith((f"SELECT count() FROM {BATCH} ", "SELECT count() FROM system.mutations ")):
                    kind = "meta"
                else:
                    kind = "delete" if query.startswith("ALTER TABLE") else "select" if query.startswith("SELECT") else "other"
                outer.seen.append((kind, params, {k.lower(): v for k, v in self.headers.items()}))
                status = {"delete": outer.delete_status, "batch": outer.batch_status}.get(kind, outer.select_status)
                view = VIEW.search(query)
                if kind == "select" and not view and outer.direct_status is not None:
                    status = outer.direct_status
                if kind in ("other", "meta"):
                    status = 200
                if status is None:
                    self.connection.close()
                    return
                body = b""
                if status == 200:
                    ids = re.findall(r"'([0-9A-Za-z-]+)'", params.get("param_ids", ""))
                    if kind == "select" and view:
                        table = f"{view.group(1)}.{view.group(2)}"
                        body = "".join(i + "\n" for i in ids if i in outer.holds(table)).encode()
                    elif kind == "select":
                        body = "".join(i + "\n" for i in outer.held).encode()
                    elif kind == "batch" and query.startswith("INSERT"):
                        outer.batch_rows += [(params["param_batch"], i, outer.now) for i in ids]
                    elif kind == "batch" and "param_batch" in params:
                        outer.batch_rows = [r for r in outer.batch_rows if r[0] != params["param_batch"]]
                    elif kind == "batch":
                        age = float(params["param_age"])
                        outer.batch_rows = [r for r in outer.batch_rows if r[2] >= outer.now - age]
                    elif kind == "meta" and "system.mutations" in query:
                        body = f"{sum(1 for c in outer.kept if params['param_id'] in c)}\n".encode()
                    elif kind == "meta":
                        body = f"{sum(1 for r in outer.batch_rows if r[1] == params['param_id'])}\n".encode()
                    elif kind == "delete":
                        table = ALTER.match(query).group(1)
                        outer.kept.append(as_kept(query, params))
                        if BATCH_READ in query:
                            ids = [r[1] for r in outer.batch_rows if r[0] == params.get("param_batch")]
                        if table not in outer.ignore_delete_in:
                            outer.held -= set(ids)
                            outer.held_in[table] = outer.held_in.get(table, set()) - set(ids)
                    elif INTO.match(query):
                        outer.held_in.setdefault(INTO.match(query).group(1), set()).add(params.get("param_id", ""))
                self.send_response(status)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

        self.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.url = f"http://127.0.0.1:{self.server.server_address[1]}"
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def holds(self, table):
        """The IDs `table` holds: those held everywhere, while no delete has run on it, and its own."""
        return self.held | self.held_in.get(table, set())

    def kinds(self):
        return [k for k, _, _ in self.seen]

    def close(self):
        self.server.shutdown()
        self.server.server_close()


class Relay:
    def __init__(self, store, queue_path, rate=1000, burst=1000, clock=None, tables=er.DEFAULT_TABLES):
        self.eraser = er.ClickHouseEraser(store.url, USER, PASSWORD, tables=tables)
        self.bucket = er.TokenBucket(rate, burst, clock) if clock else er.TokenBucket(rate, burst)
        LAST_BUCKET[:] = [self.bucket]
        self.queue = er.EraseQueue(queue_path)
        self.server = er.make_server(("127.0.0.1", 0), self.eraser, self.bucket, self.queue)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def call(self, method, path, body=None, headers=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        try:
            conn.request(method, path, body=body, headers=headers or {})
            return conn.getresponse().status
        finally:
            conn.close()

    def erase(self, payload):
        raw = payload if isinstance(payload, bytes) else json.dumps(payload).encode()
        return self.call("POST", "/np/erase", raw, {"Content-Type": "application/json"})

    def batch(self, limit=er.DEFAULT_BATCH_MAX):
        return er.run_batch(self.eraser, self.queue, self.server.counters, limit)

    def close(self):
        self.server.shutdown()
        self.server.server_close()


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class EraseRelay(unittest.TestCase):
    def setUp(self):
        self.store = FakeClickHouse()
        self.addCleanup(lambda: self.store.close())
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.queue_path = os.path.join(self.dir.name, "queue")

    def start(self, **kw):
        relay = Relay(self.store, self.queue_path, **kw)
        self.addCleanup(relay.close)
        return relay

    def queued_on_disk(self):
        if not os.path.exists(self.queue_path):
            return []
        with open(self.queue_path) as f:
            return f.read().split()

    # ── the answers ───────────────────────────────────────────────────────────────────────────────────────────────────

    def test_an_id_the_store_does_not_hold_answers_200_and_is_not_queued(self):
        relay = self.start()
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 200)
        self.assertEqual(self.store.kinds(), ["select"] * len(er.DEFAULT_TABLES), "one view read per table")
        self.assertEqual(self.queued_on_disk(), [])

    def test_an_id_the_store_holds_is_queued_on_disk_and_answers_202_without_deleting_yet(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
        self.assertEqual(self.queued_on_disk(), [GOOD_ID])
        self.assertNotIn("delete", self.store.kinds())
        self.assertEqual(self.store.held, {GOOD_ID})

    def test_a_queued_id_answers_202_again_without_reading_the_store(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        before = len(self.store.seen)
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
        self.assertEqual(len(self.store.seen), before)
        self.assertEqual(self.queued_on_disk(), [GOOD_ID])

    def test_after_the_batch_the_id_leaves_the_queue_and_the_next_ask_answers_200(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
        self.assertEqual(relay.batch(), 1)
        self.assertEqual(self.store.held, set())
        self.assertEqual(self.queued_on_disk(), [])
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 200)

    def test_events_that_arrive_after_a_delete_are_queued_again(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        relay.batch()
        self.store.held.add(GOOD_ID)  # an event still in transit when the batch ran
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
        self.assertEqual(self.queued_on_disk(), [GOOD_ID])

    # ── the batch ─────────────────────────────────────────────────────────────────────────────────────────────────────

    # @verifies REQ-SW03-22#f,i
    def test_a_batch_writes_its_ids_under_a_token_deletes_once_per_table_by_the_token_and_then_drops_its_rows(self):
        self.store.held = {GOOD_ID, OTHER_ID}
        relay = self.start(tables=("posthog.sharded_events", "posthog.other_events"))
        relay.erase({"distinct_id": GOOD_ID})
        relay.erase({"distinct_id": OTHER_ID})
        self.store.seen.clear()
        relay.batch()
        kinds = [(k, p["query"].split(" (")[0].split(" DELETE")[0]) for k, p, _ in self.store.seen]
        self.assertEqual(kinds, [("batch", f"INSERT INTO {BATCH}"), ("delete", "ALTER TABLE posthog.sharded_events"),
                                 ("delete", "ALTER TABLE posthog.other_events"), ("batch", f"ALTER TABLE {BATCH}")],
                         "the IDs go into the batch table first, its rows are dropped last")
        insert = self.store.seen[0][1]
        self.assertEqual(insert["param_ids"], f"['{GOOD_ID}','{OTHER_ID}']", "the IDs are a bound parameter of the insert")
        token = insert["param_batch"]
        self.assertRegex(token, r"^[0-9a-f]{32}$", "a random token, 128 bits")
        deletes = [p for k, p, _ in self.store.seen if k == "delete"]
        for params, table in zip(deletes, ("posthog.sharded_events", "posthog.other_events")):
            self.assertEqual(params["query"], f"ALTER TABLE {table} DELETE WHERE distinct_id IN {BATCH_READ}")
            self.assertEqual(params["param_batch"], token)
            self.assertNotIn("param_ids", params, "the delete carries no ID, bound or written in")
            self.assertEqual(params["mutations_sync"], "2", "the batch waits for the mutation before the IDs leave the queue")
            self.assertEqual(params["allow_nondeterministic_mutations"], "1", "ClickHouse refuses a subquery on a replicated table without it")
        self.assertEqual(self.store.seen[-1][1]["param_batch"], token, "the batch drops its own rows, by its token")
        self.assertEqual(self.store.batch_rows, [])
        self.assertEqual(self.store.held, set())

    # @verifies REQ-SW03-22#i
    def test_no_command_the_store_keeps_names_an_erased_id(self):
        self.store.held = {GOOD_ID, OTHER_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        relay.erase({"distinct_id": OTHER_ID})
        self.assertEqual(relay.batch(), 2)
        self.assertEqual(len(self.store.kept), len(LIVE_TABLES), "one kept command per table")
        for command in self.store.kept:
            self.assertNotIn(GOOD_ID, command)
            self.assertNotIn(OTHER_ID, command)

    # @verifies REQ-SW03-22#i
    def test_a_failed_batch_still_drops_its_rows_from_the_batch_table(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        for status in (500, None):
            with self.subTest(status=status):
                self.store.delete_status = status
                self.assertEqual(relay.batch(), 0)
                self.assertEqual(self.store.batch_rows, [], "the clean-up runs whatever the deletes did")
                self.assertEqual(self.queued_on_disk(), [GOOD_ID])

    # @verifies REQ-SW03-22#i
    def test_a_batch_whose_rows_cannot_be_dropped_stays_queued(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        real = relay.eraser._post

        def refuse_clean_up(params, timeout):
            if params["query"].startswith(f"ALTER TABLE {BATCH} "):
                raise er.EraseFailed("refused")
            return real(params, timeout)

        relay.eraser._post = refuse_clean_up
        self.assertEqual(relay.batch(), 0)
        self.assertEqual(self.queued_on_disk(), [GOOD_ID], "kept, so the next batch drops the rows")
        self.assertEqual(relay.server.counters.failed, 1)

    # @verifies REQ-SW03-22#i
    def test_the_sweep_drops_rows_older_than_the_longest_batch_and_never_a_running_batchs(self):
        eraser = er.ClickHouseEraser(self.store.url, USER, PASSWORD)
        bound = eraser.batch_bound_seconds()
        self.assertEqual(bound, 2 * er.TIMEOUT_SECONDS + len(LIVE_TABLES) * er.DEFAULT_MUTATION_TIMEOUT_SECONDS,
                         "derived from the two timeouts and the number of tables, never set on its own")
        now = self.store.now
        self.store.batch_rows = [("crashed", GOOD_ID, now - bound - 1), ("running", OTHER_ID, now - bound + 1)]
        eraser.sweep()
        self.assertEqual(self.store.batch_rows, [("running", OTHER_ID, now - bound + 1)])
        params = next(p for k, p, _ in self.store.seen if k == "batch")
        self.assertNotIn(OTHER_ID, params["query"])

    # @verifies REQ-SW03-22#i
    def test_every_worker_tick_sweeps_even_with_nothing_queued(self):
        relay = self.start()
        worker = er.BatchWorker(relay.eraser, relay.queue, relay.server.counters, every=60, limit=500)
        self.store.batch_rows = [("crashed", GOOD_ID, self.store.now - relay.eraser.batch_bound_seconds() - 1)]
        with contextlib.redirect_stderr(io.StringIO()):
            worker.tick()
        self.assertEqual(self.store.batch_rows, [])
        self.store.batch_status = 500
        with contextlib.redirect_stderr(io.StringIO()) as err:
            worker.tick()
        self.assertEqual(err.getvalue(), "could not sweep the batch table\n", "said, with no ID")

    # @verifies REQ-SW03-22#i
    def test_a_batch_that_ran_longer_than_its_bound_fails_and_stays_queued(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        times = iter([0.0, relay.eraser.batch_bound_seconds() + 1])
        with self.assertRaises(er.EraseFailed):
            relay.eraser.erase([GOOD_ID], clock=lambda: next(times))
        times = iter([0.0, relay.eraser.batch_bound_seconds()])
        relay.eraser.erase([GOOD_ID], clock=lambda: next(times))

    def test_the_store_check_binds_the_id_and_never_puts_it_in_the_query_text(self):
        self.start().erase({"distinct_id": GOOD_ID})
        _, params, _ = self.store.seen[0]
        self.assertEqual(params["param_ids"], f"['{GOOD_ID}']")
        self.assertNotIn(GOOD_ID, params["query"])
        # Through the table's narrow view, never the table: np_erase holds no right on its columns (OI-ANALYTICS-03 (5)).
        self.assertEqual(params["query"], "SELECT distinct_id FROM posthog.np_erase_present_sharded_events(ids = {ids:Array(String)}) FORMAT TabSeparated")
        self.assertNotIn("FROM posthog.sharded_events", params["query"])

    def test_the_relay_names_the_same_view_the_view_script_creates(self):
        import importlib.util
        spec = importlib.util.spec_from_file_location("apply_erase_view", ROOT / "infra/posthog/apply_erase_view.py")
        aev = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(aev)
        for table in ("posthog.sharded_events", "posthog.other_events"):
            self.assertEqual(er.present_view(table), aev.view_name(table))

    def test_a_failed_batch_keeps_the_ids_queued_for_the_next(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        for status in (500, None):
            with self.subTest(status=status):
                self.store.delete_status = status
                self.assertEqual(relay.batch(), 0)
                self.assertEqual(self.queued_on_disk(), [GOOD_ID])
                self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
        self.store.delete_status = 200
        self.assertEqual(relay.batch(), 1)
        self.assertEqual(self.queued_on_disk(), [])

    def test_a_batch_takes_at_most_its_limit_oldest_first(self):
        self.store.held = {GOOD_ID, OTHER_ID, THIRD_ID}
        relay = self.start()
        for i in (GOOD_ID, OTHER_ID, THIRD_ID):
            relay.erase({"distinct_id": i})
        self.assertEqual(relay.batch(limit=2), 2)
        self.assertEqual(self.queued_on_disk(), [THIRD_ID])

    def test_an_empty_queue_makes_no_request(self):
        relay = self.start()
        self.assertEqual(relay.batch(), 0)
        self.assertEqual(self.store.seen, [])

    # ── the queue ─────────────────────────────────────────────────────────────────────────────────────────────────────

    def test_the_queue_survives_a_restart_and_is_readable_by_its_owner_only(self):
        q = er.EraseQueue(self.queue_path)
        q.add(GOOD_ID)
        q.add(OTHER_ID)
        q.add(GOOD_ID)
        self.assertEqual(stat.S_IMODE(os.stat(self.queue_path).st_mode), 0o600)
        again = er.EraseQueue(self.queue_path)
        self.assertEqual(again.batch(10), [GOOD_ID, OTHER_ID])
        again.remove([GOOD_ID])
        self.assertEqual(er.EraseQueue(self.queue_path).batch(10), [OTHER_ID])

    def test_the_queue_ignores_lines_that_are_not_ids(self):
        with open(self.queue_path, "w") as f:
            f.write(f"{GOOD_ID}\nnot an id\n' OR 1=1\n\n{OTHER_ID}\n")
        self.assertEqual(er.EraseQueue(self.queue_path).batch(10), [GOOD_ID, OTHER_ID])

    def test_an_id_that_cannot_be_queued_answers_502_and_not_202(self):
        self.store.held = {GOOD_ID}
        relay = self.start()

        def refuse(_id):
            raise OSError("disk full")

        relay.queue.add = refuse
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 502)

    # ── failures of the store ─────────────────────────────────────────────────────────────────────────────────────────

    def test_a_store_that_refuses_the_check_answers_502_so_the_app_keeps_the_id(self):
        self.store.select_status = 500
        self.assertEqual(self.start().erase({"distinct_id": GOOD_ID}), 502)
        self.assertEqual(self.queued_on_disk(), [])

    def test_a_store_that_does_not_answer_answers_502(self):
        self.store.select_status = None
        self.assertEqual(self.start().erase({"distinct_id": GOOD_ID}), 502)

    def test_a_store_that_is_down_answers_502(self):
        relay = self.start()
        self.store.close()
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 502)
        self.store = FakeClickHouse()  # so the cleanup has something to close

    def test_credentials_travel_in_headers_and_not_in_the_url(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        relay.batch()
        for _, params, headers in self.store.seen:
            self.assertNotIn(PASSWORD, json.dumps(params))
            self.assertEqual(headers.get("x-clickhouse-key"), PASSWORD)
            self.assertEqual(headers.get("x-clickhouse-user"), USER)

    # ── refusals and the rate limit ───────────────────────────────────────────────────────────────────────────────────

    def test_malformed_bodies_are_400_and_reach_no_store(self):
        relay = self.start()
        bad = [
            b"",
            b"not json",
            b"[]",
            b'"' + GOOD_ID.encode() + b'"',
            json.dumps({}).encode(),
            json.dumps({"distinct_id": 7}).encode(),
            json.dumps({"distinct_id": ""}).encode(),
            json.dumps({"distinct_id": "short"}).encode(),
            json.dumps({"distinct_id": "a" * 65}).encode(),
            json.dumps({"distinct_id": GOOD_ID + "' OR 1=1"}).encode(),
            json.dumps({"distinct_id": GOOD_ID, "extra": 1}).encode(),
            json.dumps({"distinct_id": GOOD_ID, "email": "a@b.c"}).encode(),
            b"\xff\xfe",
        ]
        for body in bad:
            with self.subTest(body=body):
                self.assertEqual(relay.erase(body), 400)
        self.assertEqual(self.store.seen, [])

    def test_refused_requests_do_not_spend_the_rate_limit(self):
        relay = self.start(rate=0.001, burst=1, clock=FakeClock())
        for _ in range(10):
            self.assertEqual(relay.erase(b"junk"), 400)
        self.assertEqual(relay.erase(b"x" * (er.MAX_BODY_BYTES + 1)), 413)
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 200, "the one token is still there for a real request")
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 429)

    def test_a_body_over_the_cap_is_413(self):
        relay = self.start()
        self.assertEqual(relay.erase(b"x" * (er.MAX_BODY_BYTES + 1)), 413)
        self.assertEqual(self.store.seen, [])

    def test_a_request_with_no_length_is_400(self):
        relay = self.start()
        conn = http.client.HTTPConnection("127.0.0.1", relay.port, timeout=10)
        conn.putrequest("POST", "/np/erase")
        conn.endheaders()
        self.assertEqual(conn.getresponse().status, 400)
        conn.close()

    def test_calls_beyond_the_burst_are_429_and_refill_with_time(self):
        clock = FakeClock()
        relay = self.start(rate=1, burst=3, clock=clock)
        self.assertEqual([relay.erase({"distinct_id": GOOD_ID}) for _ in range(5)], [200, 200, 200, 429, 429])
        self.assertEqual(len(self.store.seen), 3 * len(er.DEFAULT_TABLES))
        clock.now += 2
        self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 200)

    def test_other_paths_and_methods_are_refused(self):
        relay = self.start()
        self.assertEqual(relay.call("POST", "/other", b"{}", {}), 404)
        self.assertEqual(relay.call("GET", "/np/erase"), 405)
        self.assertEqual(relay.call("PUT", "/np/erase", b"{}"), 405)
        self.assertEqual(relay.call("DELETE", "/np/erase"), 405)
        self.assertEqual(relay.call("GET", "/nothing"), 404)
        self.assertEqual(relay.call("GET", "/healthz"), 200)
        self.assertEqual(self.store.seen, [])

    # ── what it keeps ─────────────────────────────────────────────────────────────────────────────────────────────────

    def test_neither_the_id_nor_the_address_is_written_to_stdout_or_stderr(self):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            self.store.held = {GOOD_ID}
            relay = self.start()
            relay.erase({"distinct_id": GOOD_ID})
            relay.erase(b"junk")
            relay.batch()
            self.store.select_status = 500
            relay.erase({"distinct_id": GOOD_ID})
        text = out.getvalue() + err.getvalue()
        self.assertNotIn(GOOD_ID, text)
        self.assertNotIn("127.0.0.1", text)

    def test_the_counters_hold_numbers_and_no_ids(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        relay.erase({"distinct_id": OTHER_ID})
        relay.erase(b"junk")
        relay.batch()
        self.store.select_status = 500
        relay.erase({"distinct_id": GOOD_ID})
        c = relay.server.counters
        self.assertEqual((c.queued, c.gone, c.erased, c.refused, c.failed), (1, 1, 1, 1, 1))
        self.assertFalse(any(isinstance(v, str) for v in vars(c).values()))

    def test_the_id_list_refuses_anything_that_is_not_an_id(self):
        for bad in ("short", GOOD_ID + "'", "a b c d e f g h i j", 7):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                er._id_array([GOOD_ID, bad])

    # ── configuration ─────────────────────────────────────────────────────────────────────────────────────────────────

    # @verifies REQ-SW03-22#e
    def test_the_self_check_fails_while_the_relay_can_read_the_events_table_directly(self):
        # The relay reads only through the view (OI-PRIV-48): a store that answers a direct read means np_erase still holds a
        # column right, so the live self-check must fail. The probe names no ID.
        eraser = er.ClickHouseEraser(self.store.url, USER, PASSWORD, tables=("posthog.sharded_events", "posthog.other_events"))
        self.store.select_status = 403
        self.assertTrue(er.direct_read_refused(eraser))
        self.store.select_status = 200
        self.assertFalse(er.direct_read_refused(eraser))
        reads = [p["query"] for k, p, _ in self.store.seen if k == "select"]
        self.assertTrue(reads and all("{ids" not in q and "param_ids" not in q for q in reads))
        self.assertEqual(reads[0], "SELECT distinct_id FROM posthog.sharded_events LIMIT 1 FORMAT TabSeparated")

    # ── the tables (OI-PRIV-56) ───────────────────────────────────────────────────────────────────────────────────────

    # @verifies REQ-SW03-22#h
    def test_the_relay_erases_every_table_the_live_stack_showed_the_id_in(self):
        self.assertEqual(er.DEFAULT_TABLES, LIVE_TABLES)
        self.assertEqual(er.ID_EXPRESSIONS, {TOPHOG: "key['distinct_id']"})

    # @verifies REQ-SW03-22#h
    def test_the_view_script_the_compose_default_and_the_grants_name_the_same_tables(self):
        import importlib.util
        import xml.etree.ElementTree as ET
        spec = importlib.util.spec_from_file_location("apply_erase_view", ROOT / "infra/posthog/apply_erase_view.py")
        aev = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(aev)
        self.assertEqual(aev.DEFAULT_TABLES, LIVE_TABLES)
        self.assertEqual(aev.ID_EXPRESSIONS, er.ID_EXPRESSIONS)
        compose = (ROOT / "infra/posthog/docker-compose.neurone.yml").read_text()
        default = re.search(r"ERASE_TABLES: \$\{ERASE_TABLES:-([^}]*)\}", compose).group(1)
        self.assertEqual(tuple(default.split(",")), LIVE_TABLES)
        root = ET.parse(ROOT / "infra/posthog/clickhouse/np-erase-user.xml").getroot()
        grants = {q.text.strip() for q in root.iter("query")}
        want = set()
        for table in LIVE_TABLES:
            want |= {f"GRANT ALTER DELETE ON {table}", f"GRANT SELECT ON {er.present_view(table)}"}
        want.add(f"GRANT INSERT, SELECT, ALTER DELETE ON {BATCH}")
        self.assertEqual(grants, want)

    # @verifies REQ-SW03-22#i
    def test_the_relay_and_the_view_script_name_the_same_batch_table(self):
        import importlib.util
        spec = importlib.util.spec_from_file_location("apply_erase_view", ROOT / "infra/posthog/apply_erase_view.py")
        aev = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(aev)
        self.assertEqual(er.BATCH_TABLE, aev.BATCH_TABLE)
        self.assertEqual(er.BATCH_TABLE, "posthog.np_erase_batch")

    # @verifies REQ-SW03-22#h
    def test_an_id_held_in_one_table_only_is_queued_and_never_answered_200(self):
        relay = self.start()
        for table in LIVE_TABLES:
            with self.subTest(table=table):
                self.store.held_in = {table: {GOOD_ID}}
                self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 202)
                self.assertEqual(relay.batch(), 1)
                self.assertEqual(self.store.holds(table), set())
                self.assertEqual(relay.erase({"distinct_id": GOOD_ID}), 200)

    # @verifies REQ-SW03-22#h
    def test_the_tophog_metrics_are_read_and_deleted_by_their_map_key(self):
        self.store.held = {GOOD_ID}
        relay = self.start()
        relay.erase({"distinct_id": GOOD_ID})
        self.store.seen.clear()
        relay.batch()
        deletes = {ALTER.match(p["query"]).group(1): p["query"] for k, p, _ in self.store.seen if k == "delete"}
        self.assertEqual(set(deletes), set(LIVE_TABLES))
        self.assertEqual(deletes[TOPHOG], f"ALTER TABLE posthog.sharded_tophog DELETE WHERE key['distinct_id'] IN {BATCH_READ}")
        for table in LIVE_TABLES:
            if table != TOPHOG:
                self.assertIn(f" DELETE WHERE distinct_id IN {BATCH_READ}", deletes[table])
        self.store.direct_status = 403
        er.direct_read_refused(relay.eraser)
        reads = [p["query"] for k, p, _ in self.store.seen if k == "select" and not VIEW.search(p["query"])]
        self.assertIn("SELECT key['distinct_id'] FROM posthog.sharded_tophog LIMIT 1 FORMAT TabSeparated", reads)

    # @verifies REQ-SW03-22#h
    def test_the_self_check_probes_every_table_and_fails_if_one_keeps_the_probe(self):
        env = {"CLICKHOUSE_URL": self.store.url, "ERASE_CLICKHOUSE_USER": USER, "ERASE_CLICKHOUSE_PASSWORD": PASSWORD,
               "ERASE_CHECK_CLICKHOUSE_USER": "checker", "ERASE_CHECK_CLICKHOUSE_PASSWORD": "pw"}
        self.store.direct_status = 403
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(er.self_check(env), 0)
        self.assertIn("(in 5 of 5 tables)", out.getvalue())
        inserts = {INTO.match(p["query"]).group(1): p for k, p, _ in self.store.seen if k == "other" and INTO.match(p.get("query", ""))}
        self.assertEqual(set(inserts), set(LIVE_TABLES))
        self.assertIn("map('distinct_id', {id:String})", inserts[TOPHOG]["query"])
        self.assertTrue(all(p["materialized_views_ignore_errors"] == "1" for p in inserts.values()))
        self.store.ignore_delete_in = {TOPHOG}
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(er.self_check(env), 1)
        self.assertIn("seen after True (posthog.sharded_tophog)", out.getvalue())

    # @verifies REQ-SW03-22#i
    def test_the_self_check_fails_if_the_batch_table_or_a_kept_mutation_still_holds_the_probe(self):
        env = {"CLICKHOUSE_URL": self.store.url, "ERASE_CLICKHOUSE_USER": USER, "ERASE_CLICKHOUSE_PASSWORD": PASSWORD,
               "ERASE_CHECK_CLICKHOUSE_USER": "checker", "ERASE_CHECK_CLICKHOUSE_PASSWORD": "pw"}
        self.store.direct_status = 403
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(er.self_check(env), 0)
        self.assertIn("left in the batch table False, named in a kept mutation False", out.getvalue())
        reads = [(p, h) for k, p, h in self.store.seen if k == "meta" and "system.mutations" in p["query"]]
        self.assertEqual(reads[0][1]["x-clickhouse-user"], "checker", "system.mutations is read as the check's user")
        real_post = er.ClickHouseEraser._post

        def kept_with_ids(eraser, params, timeout):
            if params.get("query", "").startswith("ALTER TABLE") and BATCH_READ in params["query"]:
                ids = [r[1] for r in self.store.batch_rows if r[0] == params["param_batch"]]
                self.store.kept.append("DELETE WHERE distinct_id IN " + repr(ids))
            return real_post(eraser, params, timeout)

        er.ClickHouseEraser._post = kept_with_ids
        try:
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(er.self_check(env), 1)
        finally:
            er.ClickHouseEraser._post = real_post
        self.assertIn("named in a kept mutation True", out.getvalue())
        real_erase = er.ClickHouseEraser.erase

        def leaves_rows(eraser, ids, clock=None):
            saved = self.store.batch_rows
            real_erase(eraser, ids)
            self.store.batch_rows = saved + [("left", ids[0], self.store.now)]

        er.ClickHouseEraser.erase = leaves_rows
        try:
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(er.self_check(env), 1)
        finally:
            er.ClickHouseEraser.erase = real_erase
        self.assertIn("left in the batch table True", out.getvalue())

    def test_a_table_that_is_not_database_dot_table_is_refused_at_start(self):
        for bad in ("events", "a.b; DROP TABLE x", "a.b.c", ""):
            with self.subTest(table=bad), self.assertRaises(ValueError):
                er.ClickHouseEraser("http://x", "u", "p", tables=(bad,))

    def test_configuration_without_credentials_does_not_start(self):
        with self.assertRaises(SystemExit):
            er.from_environment({"CLICKHOUSE_URL": "http://x"})
        env = {"CLICKHOUSE_URL": "http://x", "ERASE_CLICKHOUSE_USER": "u", "ERASE_CLICKHOUSE_PASSWORD": "p"}
        address, eraser, _, settings = er.from_environment(env)
        self.assertEqual(address, ("0.0.0.0", 8080))
        self.assertEqual(eraser.tables, LIVE_TABLES)
        self.assertEqual(settings, {"queue_path": er.DEFAULT_QUEUE_PATH, "batch_seconds": 60, "batch_max": 500})
        self.assertEqual(eraser.mutation_timeout, 600)
        for name in ("ERASE_BATCH_SECONDS", "ERASE_BATCH_MAX", "ERASE_MUTATION_TIMEOUT_SECONDS"):
            with self.subTest(name=name), self.assertRaises(SystemExit):
                er.from_environment({**env, name: "0"})


def run_suite() -> int:
    """The number of failed or errored tests when the suite runs against the module as it currently is."""
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(EraseRelay)
    result = unittest.TextTestRunner(stream=io.StringIO(), verbosity=0).run(suite)
    return len(result.failures) + len(result.errors)


def self_test() -> int:
    """The suite must go red when the relay is broken in the ways that matter, and stay green on the real one.

    Mutant 1: any body is accepted as an ID (validation off).
    Mutant 2: the rate limit never says no.
    Mutant 3: a refused request spends a token (the limit is taken before validation).
    Mutant 4: the store check is skipped, so an ID the store holds is answered 200 (the app would drop it).
    Mutant 5: a 202 is sent without the ID reaching the disk (a restart would lose it).
    Mutant 6: a failed batch still takes its IDs out of the queue.
    Mutant 7: the IDs are spliced into the delete's query text instead of bound.
    Mutant 8: the relay erases the events table alone, the default before the live map (OI-PRIV-56).
    Mutant 9: every table is read and deleted by its distinct_id column, tophog's map key forgotten.
    Mutant 10: the deletes bind the IDs themselves, as before 2026-12-23, so the kept command names them (OI-PRIV-56).
    Mutant 11: the batch drops its rows only when it succeeded.
    Mutant 12: the worker tick does not sweep.
    Mutant 13: the sweep drops every row, a running batch's too.
    Mutant 14: a batch that ran past its bound is taken as done.
    """
    problems = []
    if run_suite() != 0:
        problems.append("the suite is not green on the real relay")

    real = {
        "parse": er.parse_request,
        "take": er.TokenBucket.take,
        "present": er.ClickHouseEraser.present,
        "add": er.EraseQueue.add,
        "erase": er.ClickHouseEraser.erase,
    }

    def mutant(name, apply, restore):
        try:
            apply()
            if run_suite() == 0:
                problems.append(f"{name} was not caught")
        finally:
            restore()

    mutant("mutant 1 (validation off)",
           lambda: setattr(er, "parse_request", lambda raw: GOOD_ID),
           lambda: setattr(er, "parse_request", real["parse"]))
    mutant("mutant 2 (no rate limit)",
           lambda: setattr(er.TokenBucket, "take", lambda self: True),
           lambda: setattr(er.TokenBucket, "take", real["take"]))

    def taking_first(raw):
        if LAST_BUCKET:
            LAST_BUCKET[0].take()
        return real["parse"](raw)

    mutant("mutant 3 (token taken before validation)",
           lambda: setattr(er, "parse_request", taking_first),
           lambda: setattr(er, "parse_request", real["parse"]))
    mutant("mutant 4 (store check skipped)",
           lambda: setattr(er.ClickHouseEraser, "present", lambda self, ids: set()),
           lambda: setattr(er.ClickHouseEraser, "present", real["present"]))

    def memory_only(self, distinct_id):
        with self.lock:
            if distinct_id not in self._ids:
                self._ids = self._ids + [distinct_id]

    mutant("mutant 5 (202 without the disk)",
           lambda: setattr(er.EraseQueue, "add", memory_only),
           lambda: setattr(er.EraseQueue, "add", real["add"]))

    def swallowing(self, ids):
        try:
            real["erase"](self, ids)
        except er.EraseFailed:
            pass

    mutant("mutant 6 (failed batch leaves the queue)",
           lambda: setattr(er.ClickHouseEraser, "erase", swallowing),
           lambda: setattr(er.ClickHouseEraser, "erase", real["erase"]))

    def splicing(self, ids):
        for table in self.tables:
            listed = ",".join(f"'{i}'" for i in ids)
            self._post({"query": f"ALTER TABLE {table} DELETE WHERE distinct_id IN ({listed})", "mutations_sync": "2"},
                       self.mutation_timeout)

    mutant("mutant 7 (IDs spliced into the delete)",
           lambda: setattr(er.ClickHouseEraser, "erase", splicing),
           lambda: setattr(er.ClickHouseEraser, "erase", real["erase"]))

    tables = er.DEFAULT_TABLES
    mutant("mutant 8 (the events table alone)",
           lambda: setattr(er, "DEFAULT_TABLES", ("posthog.sharded_events",)),
           lambda: setattr(er, "DEFAULT_TABLES", tables))
    expressions = er.ID_EXPRESSIONS
    mutant("mutant 9 (tophog's map key forgotten)",
           lambda: setattr(er, "ID_EXPRESSIONS", {}),
           lambda: setattr(er, "ID_EXPRESSIONS", expressions))

    def binding_ids(self, ids, clock=None):
        for table in self.tables:
            query = f"ALTER TABLE {table} DELETE WHERE {er.id_expression(table)} IN {{ids:Array(String)}}"
            self._post({"query": query, "param_ids": er._id_array(ids), "mutations_sync": "2"}, self.mutation_timeout)

    mutant("mutant 10 (the deletes bind the IDs)",
           lambda: setattr(er.ClickHouseEraser, "erase", binding_ids),
           lambda: setattr(er.ClickHouseEraser, "erase", real["erase"]))

    def clean_on_success_only(self, ids, clock=time.monotonic):
        token = "0" * 32
        self._post({"query": f"INSERT INTO {er.BATCH_TABLE} (batch, id) SELECT {{batch:String}}, arrayJoin({{ids:Array(String)}})",
                    "param_batch": token, "param_ids": er._id_array(ids)}, er.TIMEOUT_SECONDS)
        for table in self.tables:
            self._post({"query": f"ALTER TABLE {table} DELETE WHERE {er.id_expression(table)} IN "
                                 f"(SELECT id FROM {er.BATCH_TABLE} WHERE batch = {{batch:String}})",
                        "param_batch": token, "mutations_sync": "2", "allow_nondeterministic_mutations": "1"}, self.mutation_timeout)
        self._post({"query": f"ALTER TABLE {er.BATCH_TABLE} DELETE WHERE batch = {{batch:String}}", "param_batch": token},
                   er.TIMEOUT_SECONDS)

    mutant("mutant 11 (rows dropped on success only)",
           lambda: setattr(er.ClickHouseEraser, "erase", clean_on_success_only),
           lambda: setattr(er.ClickHouseEraser, "erase", real["erase"]))
    sweep, bound = er.ClickHouseEraser.sweep, er.ClickHouseEraser.batch_bound_seconds
    mutant("mutant 12 (no sweep)",
           lambda: setattr(er.ClickHouseEraser, "sweep", lambda self: None),
           lambda: setattr(er.ClickHouseEraser, "sweep", sweep))

    def sweeping_all(self):
        self._post({"query": f"ALTER TABLE {er.BATCH_TABLE} DELETE WHERE at < now() - toIntervalSecond({{age:UInt32}})",
                    "param_age": "0"}, er.TIMEOUT_SECONDS)

    mutant("mutant 13 (the sweep drops a running batch's rows)",
           lambda: setattr(er.ClickHouseEraser, "sweep", sweeping_all),
           lambda: setattr(er.ClickHouseEraser, "sweep", sweep))

    def no_bound(self, ids, clock=time.monotonic):
        return real["erase"](self, ids, clock=lambda: 0.0)

    mutant("mutant 14 (a batch past its bound taken as done)",
           lambda: setattr(er.ClickHouseEraser, "erase", no_bound),
           lambda: setattr(er.ClickHouseEraser, "erase", real["erase"]))

    for p in problems:
        print("FAIL self-test: " + p, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if problems else "PASS — the suite goes red on each broken relay"))
    return 1 if problems else 0


if __name__ == "__main__":
    if "--self-test" in sys.argv[1:]:
        sys.exit(self_test())
    print(f"scanned: {len(unittest.defaultTestLoader.getTestCaseNames(EraseRelay))} relay behaviours")
    unittest.main(verbosity=2)

#!/usr/bin/env python3
"""The analytics erasure relay (NP-ANALYTICS-001 §7.6, OI-ANALYTICS-01, OI-PRIV-48, REQ-SW03-22).

When a person withdraws research analytics the app sends their old pseudonymous analytics ID here, as

    POST /np/erase   {"distinct_id": "<the old ID>"}

and this service makes sure the analytics store holds no events under that ID. The app keeps the ID queued until it is told the
events are gone, so the answers are the contract (the app's side is AnalyticsErasureQueue, REQ-SW03-19):

    200  the store holds no events under the ID: they were deleted, or there were none. The app drops the ID.
    202  the store still holds events under the ID and the relay has queued it for its next batched delete (OI-PRIV-48). The
         app keeps the ID and asks again later; the relay deletes it whether or not the app asks again.
    400  the request is malformed (not one JSON object with one well-formed distinct_id); the app keeps the ID
    404  any other path; 405 any other method; 413 the body is too large. The app keeps the ID on these and on every other
         4xx too: only a 200 makes it drop one (REQ-SW03-19 (b)), so a relay deployed at the wrong path loses nothing
    429  too many requests just now; the app keeps the ID and asks again at its next launch
    502  the store could not be read, or the ID could not be queued; the app keeps the ID and asks again later

There is no account and no Authorization header. The ID is a random value only the phone and the analytics store know, so
presenting it is the proof the request is the owner's, and the only thing a caller can do with an ID is have it erased.

ORDER OF RELEASE. An app released before OI-PRIV-48's app half drops an ID on any 2xx, so a 202 sent to it loses an ID the store
still holds. Do not deploy this relay where such apps are still in use (NP-ANALYTICS-001 §7.6).

HOW IT WORKS.
- A request is validated before it takes a rate-limit token, so refused requests cannot starve real withdrawals.
- An ID already in the queue is answered 202. Otherwise the store is asked whether it holds events under the ID: none is 200,
  some is queued (durably, before the answer) and 202.
- A worker deletes the queued IDs in batches, one `ALTER TABLE ... DELETE` per table, and waits for the mutation to finish
  (`mutations_sync=2`). Only then does an ID leave the queue. A batch that fails stays queued for the next.
- The delete names no ID (OI-PRIV-56, REQ-SW03-22 (i)). ClickHouse keeps every mutation's command in system.mutations until 100
  later mutations on the table, and a replicated table's command also goes into ZooKeeper's transaction log: a command that
  listed the IDs left a list of exactly the IDs people asked to have erased, kept without bound on a quiet stack (seen on the
  live stack of 2026-12-15). So a batch writes its IDs into the in-memory table posthog.np_erase_batch under a random batch
  token, each delete reads them with `IN (SELECT id FROM posthog.np_erase_batch WHERE batch = '<token>')`, and the batch's rows
  are deleted when it ends, whether it succeeded or not. The kept command then holds the token and nothing else. The batch
  table is a Memory table: its rows are never written to disk or to ZooKeeper, and a ClickHouse restart empties it. A row a
  crashed batch left behind is deleted by the sweep every worker tick runs, once it is older than the longest a batch can run
  (`batch_bound_seconds`), so no ID stays in the table longer than that and a tick. ClickHouse calls a mutation with a subquery
  nondeterministic and refuses it on a replicated table unless `allow_nondeterministic_mutations` is set, which the delete
  sets: each replica evaluates the subquery against its own copy of the batch table, so this holds for the single-node store
  the stack runs (NP-ANALYTICS-001 §2) and must be revisited before a second replica is added.
- The queue holds the IDs still to be deleted and nothing else: no list of erased IDs is kept, because that list is what erasure
  exists to remove. That is why a later ask is answered from the store itself and not from memory.

What it keeps: the queue file (pending IDs only, mode 0600) and a few counters in memory. No ID and no source address is written
to any log (`log_message` is silent). Caddy removes the client address before it forwards (np_analytics_001 §3.4), so the rate
limit is one bucket for the whole service, not per caller.

WHICH TABLES (OI-PRIV-56). Every table an event of the app's shape reaches at the pinned commit, as found on a live stack on
2026-12-15 (NP-ANALYTICS-001 §7.6, NP-MAN-OPS-001 §4 step 2): posthog.sharded_events and posthog.sharded_events_json (both fed
from the clickhouse_events_json topic; the second has no TTL of PostHog's), posthog.sharded_events_recent (copied from
sharded_events on insert) and posthog.sharded_events_json_recent (both with PostHog's 9-day TTL), and posthog.sharded_tophog,
PostHog's per-ID ingestion metrics, which keep the ID under key['distinct_id'] (ID_EXPRESSIONS). A delete on one table does not
reach another: a materialized view copies rows on insert only.

The ClickHouse user may delete from the events tables and read one view per table, and nothing else
(clickhouse/np-erase-user.xml). The view (apply_erase_view.py, OI-ANALYTICS-03 (5)) answers only "which of these IDs still have
events": it runs with its definer's right to read distinct_id (SQL SECURITY DEFINER), so the relay's user holds no right on the
table's columns and cannot list the pseudonymous IDs the store holds (OI-PRIV-48); an ID is found only by naming it.

The table list was read from a live stack at the pinned commit (OI-PRIV-56, 2026-12-15); a PostHog upgrade can add or rename a
table, so NP-MAN-OPS-001 §4 step 2 maps it again after every move (NP-ANALYTICS-001 §7.3). `--self-check` checks the grants and
the mutation against a live stack: it writes a test event under a throwaway ID, erases it through this code and reads it back.

Configuration is from the environment: CLICKHOUSE_URL (http://clickhouse:8123), ERASE_CLICKHOUSE_USER, ERASE_CLICKHOUSE_PASSWORD,
ERASE_TABLES (default the five tables above, comma separated), ERASE_LISTEN (default 0.0.0.0:8080), ERASE_RATE_PER_SECOND
(default 5), ERASE_BURST (default 20), ERASE_QUEUE_PATH (default /var/lib/np-erase/queue), ERASE_BATCH_SECONDS (default 60),
ERASE_BATCH_MAX (default 500), ERASE_MUTATION_TIMEOUT_SECONDS (default 600). The last three have no derivation (UC-210). The
password is never printed.
"""
import http.server
import json
import os
import re
import secrets
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

MAX_BODY_BYTES = 1024
TIMEOUT_SECONDS = 30
# What PostHog's SDKs generate as an anonymous ID is a UUID; this accepts that and any ID of the same alphabet and a sane length.
DISTINCT_ID = re.compile(r"^[0-9A-Za-z-]{16,64}$")
TABLE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*\.[A-Za-z_][A-Za-z0-9_]*$")
# Every table the app's events reach at the pinned commit, found on a live stack (OI-PRIV-56; module docstring). Keep the same
# tuple in apply_erase_view.py: ci/test_posthog_erase_relay.py fails if the two differ.
DEFAULT_TABLES = (
    "posthog.sharded_events",
    "posthog.sharded_events_json",
    "posthog.sharded_events_recent",
    "posthog.sharded_events_json_recent",
    "posthog.sharded_tophog",
)
# A table that keeps the ID under another name: the expression that reads it (the same map is in apply_erase_view.py). Every
# other table keeps it in its distinct_id column. PostHog's tophog metrics key each row by a map whose distinct_id entry is the ID
# (seen on the live stack, OI-PRIV-56).
ID_EXPRESSIONS = {"posthog.sharded_tophog": "key['distinct_id']"}
# The in-memory table a batch's IDs are written to, so that the deletes name a batch token and no ID (OI-PRIV-56). Created by
# apply_erase_view.py, with the same name (ci/test_posthog_erase_relay.py fails if the two differ).
BATCH_TABLE = "posthog.np_erase_batch"
DEFAULT_QUEUE_PATH = "/var/lib/np-erase/queue"
# No derivation (UC-210): a batch a minute keeps a withdrawal's deletion far inside the 30 days NP-APP-TELEMETRY-001 §5 allows
# while running few mutations; 500 IDs keeps one mutation's IN list and URL small; 600 s is a guess at the longest one mutation
# over a 30-day events table takes. A batch that times out stays queued and is tried again.
DEFAULT_BATCH_SECONDS = 60
DEFAULT_BATCH_MAX = 500
DEFAULT_MUTATION_TIMEOUT_SECONDS = 600


class EraseFailed(Exception):
    """The store could not be read or did not take the deletion (the request answers 502, so the app keeps the ID)."""


def _id_array(ids):
    """A ClickHouse Array(String) literal of validated IDs, for a bound parameter. Refuses anything that is not an ID."""
    for i in ids:
        if not isinstance(i, str) or not DISTINCT_ID.match(i):
            raise ValueError("not a distinct_id")
    return "[" + ",".join(f"'{i}'" for i in ids) + "]"


class TokenBucket:
    """One bucket for the whole service: `rate` tokens a second up to `burst`. `take()` is False when empty."""

    def __init__(self, rate, burst, clock=time.monotonic):
        self.rate, self.burst, self.clock = float(rate), float(burst), clock
        self.tokens, self.last = float(burst), clock()
        self.lock = threading.Lock()

    def take(self):
        with self.lock:
            now = self.clock()
            self.tokens = min(self.burst, self.tokens + (now - self.last) * self.rate)
            self.last = now
            if self.tokens >= 1:
                self.tokens -= 1
                return True
            return False


def present_view(table):
    """The view that answers for `table` (the same name apply_erase_view.py creates): posthog.sharded_events ->
    posthog.np_erase_present_sharded_events."""
    database, name = table.split(".")
    return f"{database}.np_erase_present_{name}"


def id_expression(table):
    """The expression that reads the analytics ID in `table`: its distinct_id column, unless ID_EXPRESSIONS names another."""
    return ID_EXPRESSIONS.get(table, "distinct_id")


class ClickHouseEraser:
    """Reads which IDs the configured ClickHouse tables hold events under, and deletes a batch of IDs from them. The IDs are a
    bound parameter, never spliced into the query, and the credentials travel in headers, never in the URL."""

    def __init__(self, url, user, password, tables=DEFAULT_TABLES, opener=urllib.request.urlopen,
                 mutation_timeout=DEFAULT_MUTATION_TIMEOUT_SECONDS):
        for table in tables:
            if not TABLE.match(table):
                raise ValueError(f"not a database.table name: {table!r}")
        self.url, self.user, self.password, self.tables, self.opener = url, user, password, tuple(tables), opener
        self.mutation_timeout = mutation_timeout

    def _post(self, params, timeout):
        url = self.url.rstrip("/") + "/?" + urllib.parse.urlencode(params)
        request = urllib.request.Request(url, method="POST", headers={"X-ClickHouse-User": self.user, "X-ClickHouse-Key": self.password})
        try:
            with self.opener(request, timeout=timeout) as response:
                if not 200 <= response.status < 300:
                    raise EraseFailed(f"the store answered {response.status}")
                return response.read().decode()
        except urllib.error.HTTPError as error:
            raise EraseFailed(f"the store answered {error.code}") from None
        except (urllib.error.URLError, OSError, UnicodeDecodeError) as error:
            raise EraseFailed(f"the store could not be reached ({type(error).__name__})") from None

    def present(self, ids):
        """The subset of `ids` that any table still holds events under, asked through each table's narrow view."""
        found = set()
        for table in self.tables:
            found.update(self.present_in(table, ids))
        return found

    def present_in(self, table, ids):
        """The subset of `ids` that `table` still holds, asked through its narrow view."""
        ids = list(ids)
        if not ids:
            return set()
        query = f"SELECT distinct_id FROM {present_view(table)}(ids = {{ids:Array(String)}}) FORMAT TabSeparated"
        text = self._post({"query": query, "param_ids": _id_array(ids)}, TIMEOUT_SECONDS)
        return {line for line in text.splitlines() if line in ids}

    def batch_bound_seconds(self):
        """The longest one batch can run: the insert and the clean-up, each within TIMEOUT_SECONDS, and one delete per table, each
        within the mutation timeout. Derived from those two, never set on its own: the sweep deletes only rows older than this, so
        it can never empty a batch that is still running, and a batch that has run longer is treated as failed."""
        return 2 * TIMEOUT_SECONDS + len(self.tables) * self.mutation_timeout

    def erase(self, ids, clock=time.monotonic):
        """Delete every event under `ids` from every table, and return only once the mutations have finished. The IDs go into the
        batch table under a random token, the deletes name only the token, and the batch's rows are deleted whatever happens."""
        ids = list(ids)
        if not ids:
            return
        token = secrets.token_hex(16)
        started = clock()
        try:
            self._post({"query": f"INSERT INTO {BATCH_TABLE} (batch, id) SELECT {{batch:String}}, arrayJoin({{ids:Array(String)}})",
                        "param_batch": token, "param_ids": _id_array(ids)}, TIMEOUT_SECONDS)
            for table in self.tables:
                query = (f"ALTER TABLE {table} DELETE WHERE {id_expression(table)} IN "
                         f"(SELECT id FROM {BATCH_TABLE} WHERE batch = {{batch:String}})")
                self._post({"query": query, "param_batch": token, "mutations_sync": "2",
                            "allow_nondeterministic_mutations": "1"}, self.mutation_timeout)
        finally:
            self._post({"query": f"ALTER TABLE {BATCH_TABLE} DELETE WHERE batch = {{batch:String}}", "param_batch": token},
                       TIMEOUT_SECONDS)
        if clock() - started > self.batch_bound_seconds():
            # The sweep may have emptied the batch table while a delete still read it, so a part could have kept an ID.
            raise EraseFailed("the batch ran longer than its bound")

    def sweep(self):
        """Delete the batch table's rows older than the longest a batch can run: the rows of a batch that crashed before its own
        clean-up. The rows of a batch still running are younger, so they are never touched."""
        self._post({"query": f"ALTER TABLE {BATCH_TABLE} DELETE WHERE at < now() - toIntervalSecond({{age:UInt32}})",
                    "param_age": str(int(self.batch_bound_seconds()))}, TIMEOUT_SECONDS)


class EraseQueue:
    """The IDs still to be deleted, kept in one file so a restart loses none. Each change is written to a new file, flushed to
    disk and moved over the old one, so a crash leaves the old list or the new one, never a torn one. The file holds pending IDs
    and nothing else, and is readable by the relay's user only."""

    def __init__(self, path):
        self.path = path
        self.lock = threading.Lock()
        self._ids = []
        if os.path.exists(path):
            with open(path, encoding="ascii") as f:
                self._ids = [line.strip() for line in f if DISTINCT_ID.match(line.strip())]

    def __contains__(self, distinct_id):
        with self.lock:
            return distinct_id in self._ids

    def __len__(self):
        with self.lock:
            return len(self._ids)

    def add(self, distinct_id):
        """Queue an ID, on disk, before returning. Raises OSError when it cannot be written; the ID is then not queued."""
        if not DISTINCT_ID.match(distinct_id):
            raise ValueError("not a distinct_id")
        with self.lock:
            if distinct_id in self._ids:
                return
            self._write(self._ids + [distinct_id])

    def batch(self, limit):
        """The oldest `limit` queued IDs, left in the queue."""
        with self.lock:
            return list(self._ids[:limit])

    def remove(self, ids):
        with self.lock:
            gone = set(ids)
            self._write([i for i in self._ids if i not in gone])

    def _write(self, ids):
        directory = os.path.dirname(os.path.abspath(self.path))
        os.makedirs(directory, mode=0o700, exist_ok=True)
        fd, tmp = tempfile.mkstemp(dir=directory, prefix=".queue-")
        try:
            with os.fdopen(fd, "w", encoding="ascii") as f:
                os.fchmod(f.fileno(), 0o600)
                f.write("".join(i + "\n" for i in ids))
                f.flush()
                os.fsync(f.fileno())
            os.replace(tmp, self.path)
        except BaseException:
            with_suppressed_unlink(tmp)
            raise
        dir_fd = os.open(directory, os.O_RDONLY)
        try:
            os.fsync(dir_fd)
        finally:
            os.close(dir_fd)
        self._ids = ids


def with_suppressed_unlink(path):
    try:
        os.unlink(path)
    except OSError:
        pass


class Counters:
    """Numbers only; never an ID or an address."""

    def __init__(self):
        self.gone = self.queued = self.erased = self.refused = self.limited = self.failed = 0
        self.started = int(time.time())

    def snapshot(self) -> dict:
        return {"started": self.started, "gone": self.gone, "queued": self.queued, "erased": self.erased,
                "refused": self.refused, "limited": self.limited, "failed": self.failed}


def write_counters(counters, path):
    """Write the counters, and nothing else, to `path` for the read-log forwarder (A11, NP-ANALYTICS-001 §7.8; REQ-SW03-42 (e)).
    Written to a temporary file and renamed, so a reader never sees half a file. `started` changes when the relay restarts, which
    is how a reader tells a reset (counts in between lost) from no failures."""
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(counters.snapshot(), f)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)


def run_batch(eraser, queue, counters, limit=DEFAULT_BATCH_MAX):
    """Delete the oldest queued IDs and take them out of the queue once the store has. A batch that fails stays queued."""
    ids = queue.batch(limit)
    if not ids:
        return 0
    try:
        eraser.erase(ids)
    except EraseFailed:
        counters.failed += 1
        return 0
    queue.remove(ids)
    counters.erased += len(ids)
    return len(ids)


class BatchWorker(threading.Thread):
    def __init__(self, eraser, queue, counters, every, limit, metrics_path=None):
        super().__init__(daemon=True)
        self.eraser, self.queue, self.counters, self.every, self.limit = eraser, queue, counters, every, limit
        self.metrics_path = metrics_path
        self.stopped = threading.Event()

    def tick(self):
        try:
            self.eraser.sweep()
        except EraseFailed:  # the store is down or refused: a crashed batch's rows wait for the next tick, and say so
            print("could not sweep the batch table", file=sys.stderr, flush=True)
        try:
            run_batch(self.eraser, self.queue, self.counters, self.limit)
        except OSError:  # the queue could not be rewritten: the IDs stay queued, and the next batch deletes nothing and removes them
            self.counters.failed += 1
        if self.metrics_path:
            try:
                write_counters(self.counters, self.metrics_path)
            except OSError:
                print("could not write the counters file", file=sys.stderr, flush=True)

    def run(self):
        while not self.stopped.wait(self.every):
            self.tick()


def parse_request(raw):
    """The distinct_id in a body that is exactly one JSON object with exactly that one well-formed string, else None."""
    try:
        body = json.loads(raw)
    except (ValueError, UnicodeDecodeError):
        return None
    if not isinstance(body, dict) or set(body) != {"distinct_id"}:
        return None
    value = body["distinct_id"]
    return value if isinstance(value, str) and DISTINCT_ID.match(value) else None


def make_server(address, eraser, bucket, queue, counters=None):
    counters = counters or Counters()

    class Handler(http.server.BaseHTTPRequestHandler):
        server_version = "np-erase"
        sys_version = ""

        def log_message(self, *args):
            """Silent by design: neither the ID nor the source address is written anywhere."""

        def _answer(self, status):
            self.send_response(status)
            self.send_header("Content-Length", "0")
            self.end_headers()

        def do_POST(self):
            if self.path != "/np/erase":
                return self._answer(404)
            try:
                length = int(self.headers.get("Content-Length", "-1"))
            except ValueError:
                length = -1
            if length < 0:
                counters.refused += 1
                return self._answer(400)
            if length > MAX_BODY_BYTES:
                counters.refused += 1
                return self._answer(413)
            distinct_id = parse_request(self.rfile.read(length))
            if distinct_id is None:
                counters.refused += 1
                return self._answer(400)
            # Only a well-formed request takes a token (OI-PRIV-48), so refused ones cannot starve real withdrawals.
            if not bucket.take():
                counters.limited += 1
                return self._answer(429)
            if distinct_id in queue:
                counters.queued += 1
                return self._answer(202)
            try:
                held = distinct_id in eraser.present([distinct_id])
            except EraseFailed:
                counters.failed += 1
                return self._answer(502)
            if not held:
                counters.gone += 1
                return self._answer(200)
            try:
                queue.add(distinct_id)
            except OSError:
                counters.failed += 1
                return self._answer(502)
            counters.queued += 1
            self._answer(202)

        def do_GET(self):
            if self.path == "/healthz":
                return self._answer(200)
            self._answer(404 if self.path != "/np/erase" else 405)

        do_PUT = do_DELETE = do_PATCH = lambda self: self._answer(405 if self.path == "/np/erase" else 404)

    server = http.server.ThreadingHTTPServer(address, Handler)
    server.counters = counters
    server.queue = queue
    return server


def _positive(env, name, default, cast=float):
    value = cast(env.get(name, default))
    if value <= 0:
        raise SystemExit(f"{name} must be above zero")
    return value


def from_environment(env=os.environ):
    """(address, eraser, bucket, queue settings) from the environment. Refuses to start without the store's credentials."""
    for name in ("CLICKHOUSE_URL", "ERASE_CLICKHOUSE_USER", "ERASE_CLICKHOUSE_PASSWORD"):
        if not env.get(name):
            raise SystemExit(f"{name} is not set")
    tables = tuple(t.strip() for t in env.get("ERASE_TABLES", ",".join(DEFAULT_TABLES)).split(",") if t.strip())
    timeout = _positive(env, "ERASE_MUTATION_TIMEOUT_SECONDS", DEFAULT_MUTATION_TIMEOUT_SECONDS)
    eraser = ClickHouseEraser(env["CLICKHOUSE_URL"], env["ERASE_CLICKHOUSE_USER"], env["ERASE_CLICKHOUSE_PASSWORD"], tables,
                              mutation_timeout=timeout)
    host, _, port = env.get("ERASE_LISTEN", "0.0.0.0:8080").rpartition(":")
    bucket = TokenBucket(float(env.get("ERASE_RATE_PER_SECOND", "5")), float(env.get("ERASE_BURST", "20")))
    settings = {
        "queue_path": env.get("ERASE_QUEUE_PATH", DEFAULT_QUEUE_PATH),
        "batch_seconds": _positive(env, "ERASE_BATCH_SECONDS", DEFAULT_BATCH_SECONDS),
        "batch_max": _positive(env, "ERASE_BATCH_MAX", DEFAULT_BATCH_MAX, int),
    }
    return (host, int(port)), eraser, bucket, settings


def direct_read_refused(eraser):
    """True when the store refuses the relay's own user a direct read of each events table. The relay reads only through the
    view (OI-PRIV-48), so a read that succeeds means np_erase still holds a right on the table's columns and its password can
    list the IDs the store holds. The query names no ID."""
    for table in eraser.tables:
        try:
            eraser._post({"query": f"SELECT {id_expression(table)} FROM {table} LIMIT 1 FORMAT TabSeparated"}, TIMEOUT_SECONDS)
        except EraseFailed:
            continue
        return False
    return True


def probe_insert(table):
    """The statement that writes the self-check's probe row into `table`, with the ID bound as {id:String}."""
    if id_expression(table) == "key['distinct_id']":
        return f"INSERT INTO {table} (timestamp, metric, key) VALUES (now(), 'np_erase_probe', map('distinct_id', {{id:String}}))"
    return (f"INSERT INTO {table} (uuid, event, distinct_id, team_id, timestamp) "
            "VALUES (generateUUIDv4(), 'np_erase_probe', {id:String}, 0, now())")


def self_check(env=os.environ):
    """Against a live stack: write one row under a throwaway ID into EVERY table the relay erases, erase it through this code,
    read each table back through its view, and try a direct read of each table as the relay's own user. Exit 0 only if every
    table showed the probe before and none after, the queue is empty, every direct read was refused (OI-PRIV-48, OI-PRIV-56),
    the batch table no longer holds the probe, and no command in system.mutations names it (REQ-SW03-22 (i)). The last is read
    as the check's user, which needs SELECT on system.mutations for it (NP-MAN-OPS-001 §4 step 5); a refusal fails the check.

    The probe goes into each table directly, with materialized_views_ignore_errors=1: the materialized views PostHog hangs on
    posthog.sharded_events run with the inserting user's rights (seen on the live stack, OI-PRIV-56), so without it np_check
    would need to read the whole events table, and with them the probe would also reach tables the relay does not erase. Needs ERASE_CHECK_CLICKHOUSE_USER / _PASSWORD with the right to
    INSERT (the relay's own user cannot)."""
    import uuid

    _, eraser, _, _ = from_environment(env)
    probe = str(uuid.uuid4())
    base = eraser.url.rstrip("/")
    headers = {
        "X-ClickHouse-User": env.get("ERASE_CHECK_CLICKHOUSE_USER", ""),
        "X-ClickHouse-Key": env.get("ERASE_CHECK_CLICKHOUSE_PASSWORD", ""),
    }
    def as_checker(params):
        url = base + "/?" + urllib.parse.urlencode(params)
        with urllib.request.urlopen(urllib.request.Request(url, method="POST", headers=headers), timeout=TIMEOUT_SECONDS) as r:
            return r.read().decode()

    for table in eraser.tables:
        as_checker({"query": probe_insert(table), "param_id": probe, "materialized_views_ignore_errors": "1"})
    seen = sum(1 for table in eraser.tables if probe in eraser.present_in(table, [probe]))
    before = seen == len(eraser.tables)
    with tempfile.TemporaryDirectory() as d:
        queue = EraseQueue(os.path.join(d, "queue"))
        queue.add(probe)
        run_batch(eraser, queue, Counters())
        left = len(queue)
    left_in = [table for table in eraser.tables if probe in eraser.present_in(table, [probe])]
    after = bool(left_in)
    refused = direct_read_refused(eraser)
    try:
        batch_held = eraser._post({"query": f"SELECT count() FROM {BATCH_TABLE} WHERE id = {{id:String}} FORMAT TabSeparated",
                                   "param_id": probe}, TIMEOUT_SECONDS).strip() != "0"
    except EraseFailed:
        batch_held = True
    try:
        named = as_checker({"query": "SELECT count() FROM system.mutations WHERE position(command, {id:String}) > 0 "
                                     "FORMAT TabSeparated", "param_id": probe}).strip() != "0"
    except (urllib.error.URLError, OSError):
        named = True
    print(f"self-check: seen before the erase {before} (in {seen} of {len(eraser.tables)} tables), left in the queue {left}, "
          f"seen after {after}{' (' + ', '.join(left_in) + ')' if left_in else ''}, direct read of the events table refused {refused}, "
          f"left in the batch table {batch_held}, named in a kept mutation {named}")
    return 0 if before and not after and left == 0 and refused and not batch_held and not named else 1


def main(argv):
    if "--self-check" in argv:
        return self_check()
    address, eraser, bucket, settings = from_environment()
    queue = EraseQueue(settings["queue_path"])
    server = make_server(address, eraser, bucket, queue)
    worker = BatchWorker(eraser, queue, server.counters, settings["batch_seconds"], settings["batch_max"],
                         os.environ.get("ERASE_METRICS_PATH") or None)
    worker.start()
    print(f"erasure relay listening on {address[0]}:{address[1]}", file=sys.stderr, flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        worker.stopped.set()
        c = server.counters
        print(f"gone={c.gone} queued={c.queued} erased={c.erased} refused={c.refused} limited={c.limited} failed={c.failed} "
              f"pending={len(queue)}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

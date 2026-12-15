#!/usr/bin/env python3
"""Stop PostHog's query archive, or check that it is stopped (NP-ANALYTICS-001 §7.6; OI-ANALYTICS-03; REQ-SW03-34 (g)).

    python3 stop_query_archive.py --url http://clickhouse:8123 --check
    python3 stop_query_archive.py --url http://clickhouse:8123 --apply

WHY. PostHog's hobby migration 0378 builds a materialized view, posthog.ops_query_log_archive_v3_mv, that copies every finished
query from system.query_log into its query archive (writable_query_log_archive_v3, a Distributed table, into the Buffer
query_log_archive_v3_buffer, into sharded_query_log_archive_v3; posthog/clickhouse/query_log_archive.py at the pinned commit).
ClickHouse fills query parameters into the text it logs (src/Interpreters/executeQuery.cpp, ReplaceQueryParameterVisitor), so
the erasure relay's lookups and deletes put every erased ID there. The archive was bounded to 3 days by a row TTL
(apply_event_retention.py, REQ-SW03-34 (f)); it still was a second place erased IDs live, for query history that
system.query_log already holds for the same 3 days, and nothing NeurOne builds reads it. THE PRINCIPAL CHOSE TO STOP IT ON
2026-12-02 (option B of docs/human-input/oi-analytics-03-query-archive.md). The row TTL stays, so a PostHog migration that builds
the view again copies into a table that still keeps a row no more than 3 days, until --check reports the view.

WHAT --apply DOES, then reads everything back as --check does:

  1. DROP VIEW every materialized view in the `posthog` database whose definition reads system.query_log. Found by its
     definition, not its name, so a view PostHog renames is found too. The view goes first, so no query copies into the
     archive while it is being emptied. A view in another database is reported by the check and not dropped: NeurOne did not
     put it there, and an operator decides.
  2. Empty every archive table in `posthog` (a name containing query_log_archive) that holds rows: SYSTEM FLUSH DISTRIBUTED on a
     Distributed table (it stores none, but may hold a queue of inserts), then OPTIMIZE each Buffer, which flushes what it
     holds into the table behind it, then TRUNCATE each MergeTree-family table. A Buffer cannot be truncated: ClickHouse 26.9
     refuses it ("Truncate is not supported by storage Buffer", NOT_IMPLEMENTED, seen on the live stack at the pin on
     2026-12-15, OI-PRIV-56), so it is emptied into the table that is truncated next. A Buffer's row count reads through to
     that table, so it is 0 once both are done. The tables themselves stay: PostHog's query language reads them (its query_log table) and its
     migrations alter them, so dropping them could break PostHog; empty, they answer nothing.

--check changes nothing and READS NO ROW OF THE ARCHIVE. It exits 0 only if no materialized view in any database reads
system.query_log, every archive table's row count in system.tables (total_rows) is 0, and no archive table has inserts queued in
system.distribution_queue. A Distributed table's total_rows is NULL (it stores none) and is skipped; its queue is checked.

WHO IT RUNS AS. Dropping a view and truncating PostHog's tables need PostHog's administrator, `default`
(STOP_ARCHIVE_CLICKHOUSE_USER and _PASSWORD; PostHog's `default` has an empty password and is admitted from analytics-internal
and loopback only, np-posthog-users.xml). That is the interim operator path of NP-MAN-OPS-001 §4 until each operator has a
ClickHouse user of their own (OI-PRIV-47, NP-ANALYTICS-001 §7.7 "To build"). Run it in a container on analytics-internal after
PostHog has migrated, and --check again after every PostHog upgrade (NP-ANALYTICS-001 §7.3): a migration can build the view
again, as PostHog's 0391 did (it drops and recreates the view to add a column).

ClickHouse refuses to TRUNCATE a table larger than max_table_size_to_drop (50 GB by default); 3 days of query log is far below it.

Exit codes: 0 stopped and empty; 1 something differs (named on stderr); 2 the store could not be read or changed.
Run on a live stack at the pin on 2026-12-15 (OI-PRIV-56): --apply and --check exit 0 once a Buffer is flushed, not truncated.
NP-MAN-OPS-001 §4 step 4 runs it.
"""
import argparse
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request

DATABASE = "posthog"
SOURCE = "system.query_log"
ARCHIVE_MARK = "query_log_archive"
DEFAULT_USER = "default"
TIMEOUT_SECONDS = 30
IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
LOCAL_HOSTS = ("localhost", "127.0.0.1", "::1")

# Every materialized view, in any database but `system`, whose definition reads the query log.
VIEWS_SQL = ("SELECT database, name FROM system.tables WHERE engine = 'MaterializedView' AND database != 'system' "
             "AND positionCaseInsensitive(create_table_query, {src:String}) > 0 ORDER BY database, name FORMAT TabSeparated")
# The archive's tables in `posthog`, with the row count ClickHouse keeps for each (NULL for a table that stores none).
TABLES_SQL = ("SELECT name, engine, total_rows FROM system.tables WHERE database = {db:String} "
              "AND position(name, {mark:String}) > 0 AND engine NOT IN ('MaterializedView', 'View', 'LiveView', 'WindowView') "
              "ORDER BY name FORMAT TabSeparated")
QUEUE_SQL = ("SELECT table, data_files FROM system.distribution_queue WHERE database = {db:String} "
             "AND position(table, {mark:String}) > 0 AND data_files > 0 ORDER BY table FORMAT TabSeparated")


class ArchiveError(Exception):
    pass


class ClickHouse:
    """Runs a query over ClickHouse's HTTP interface. Credentials travel in headers, never in the URL."""

    def __init__(self, url, user, password, opener=urllib.request.urlopen):
        parsed = urllib.parse.urlparse(url)
        if parsed.scheme not in ("http", "https") or not parsed.hostname:
            raise ArchiveError("--url must be a URL such as http://clickhouse:8123")
        if parsed.scheme == "http" and parsed.hostname not in LOCAL_HOSTS and not parsed.hostname.endswith(".internal") and "." in parsed.hostname:
            raise ArchiveError("--url must be https:// unless it is a local or compose-internal host")
        self.url, self.user, self.password, self.opener = url.rstrip("/"), user, password, opener

    def query(self, sql: str, **params) -> str:
        args = {"query": sql, **{f"param_{k}": v for k, v in params.items()}}
        request = urllib.request.Request(self.url + "/?" + urllib.parse.urlencode(args), method="POST",
                                         headers={"X-ClickHouse-User": self.user, "X-ClickHouse-Key": self.password})
        try:
            with self.opener(request, timeout=TIMEOUT_SECONDS) as response:
                if not 200 <= response.status < 300:
                    raise ArchiveError(f"the store answered {response.status}")
                return response.read().decode()
        except urllib.error.HTTPError as e:
            raise ArchiveError(f"the store answered {e.code}") from None
        except (urllib.error.URLError, OSError) as e:
            raise ArchiveError(f"the store could not be reached ({type(e).__name__})") from None


def _rows(text: str) -> list:
    return [line.split("\t") for line in text.splitlines() if line.strip()]


def _name(*parts) -> str:
    """A quoted database.table name; a name ClickHouse would need escaped is refused, never interpolated."""
    for part in parts:
        if not IDENTIFIER.match(part):
            raise ArchiveError(f"refusing an unexpected name: {part!r}")
    return ".".join(f"`{p}`" for p in parts)


def copying_views(store: ClickHouse) -> list:
    return [(row[0], row[1]) for row in _rows(store.query(VIEWS_SQL, src=SOURCE))]


def archive_tables(store: ClickHouse) -> list:
    """(name, engine, rows), rows None where ClickHouse keeps no count (a table that stores nothing)."""
    out = []
    for row in _rows(store.query(TABLES_SQL, db=DATABASE, mark=ARCHIVE_MARK)):
        if len(row) != 3:
            raise ArchiveError(f"unreadable row from system.tables: {row!r}")
        name, engine, total = row
        try:
            rows = None if total in ("\\N", "NULL", "") else int(total)
        except ValueError:
            raise ArchiveError(f"unreadable row count for {name}: {total!r}") from None
        out.append((name, engine, rows))
    return out


def differences(store: ClickHouse) -> list:
    out = [f"{d}.{n} copies {SOURCE}: it must not exist" for d, n in copying_views(store)]
    for name, _engine, rows in archive_tables(store):
        if rows:
            out.append(f"{DATABASE}.{name} holds {rows} rows: it must be empty")
    for row in _rows(store.query(QUEUE_SQL, db=DATABASE, mark=ARCHIVE_MARK)):
        out.append(f"{DATABASE}.{row[0]} has {row[1] if len(row) > 1 else 'some'} queued insert files: it must have none")
    return out


def stop(store: ClickHouse) -> None:
    for database, view in copying_views(store):
        if database == DATABASE:
            store.query(f"DROP VIEW IF EXISTS {_name(database, view)}")
    tables = archive_tables(store)
    for name, engine, _rows_ in tables:
        if engine == "Distributed":
            store.query(f"SYSTEM FLUSH DISTRIBUTED {_name(DATABASE, name)}")
    for name, engine, _rows_ in tables:
        if engine == "Buffer":
            store.query(f"OPTIMIZE TABLE {_name(DATABASE, name)}")
    for name, engine, _rows_ in tables:
        if engine.endswith("MergeTree"):
            store.query(f"TRUNCATE TABLE {_name(DATABASE, name)}")


def run(store: ClickHouse, apply: bool, err=sys.stderr) -> int:
    if apply:
        stop(store)
    diffs = differences(store)
    for line in diffs:
        print(("after --apply, " if apply else "") + line, file=err)
    if diffs:
        return 1
    print(f"PostHog's query archive is stopped: no view copies {SOURCE}, and every {ARCHIVE_MARK} table is empty")
    return 0


def main(argv, env=os.environ) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--url", required=True, help="ClickHouse's HTTP address, e.g. http://clickhouse:8123")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--apply", action="store_true")
    mode.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    try:
        store = ClickHouse(a.url, env.get("STOP_ARCHIVE_CLICKHOUSE_USER", DEFAULT_USER), env.get("STOP_ARCHIVE_CLICKHOUSE_PASSWORD", ""))
        return run(store, a.apply)
    except ArchiveError as e:
        print(f"stop_query_archive: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

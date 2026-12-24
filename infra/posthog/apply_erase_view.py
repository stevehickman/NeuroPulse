#!/usr/bin/env python3
"""Create, or check, the erasure relay's narrow view of the events table (NP-ANALYTICS-001 §7.6; OI-ANALYTICS-03 (5), OI-PRIV-48).

    python3 apply_erase_view.py --url http://clickhouse:8123 --check
    python3 apply_erase_view.py --url http://clickhouse:8123 --apply

WHY. The relay answers a later ask about an ID without keeping a list of erased IDs, so it must ask the store "do you still hold
events under these IDs?". Until this view, its ClickHouse user (np_erase) could only do that by reading the events table's
`distinct_id` column, which let whoever held its password list every pseudonymous ID the store holds (OI-PRIV-48). This view
answers exactly the question and nothing more: given a list of IDs, it returns the ones that still have events. It runs with its
DEFINER's right to read the column (SQL SECURITY DEFINER, ClickHouse 24.2; on parameterized views, 24.10, ClickHouse PR #69984),
so np_erase needs SELECT on the view alone. An ID can only be found by naming it; guessing random 16-64 character IDs is not a way
to list them. The principal made this the design for a ClickHouse of 24.10 or later on 2026-11-26 (OI-ANALYTICS-03 (5)).

WHAT --apply DOES, for each events table (default: the five tables the app's events reach at the pinned commit, found on a live
stack, OI-PRIV-56; erase_relay.py's DEFAULT_TABLES), and then reads every piece back as --check does:

  1. CREATE USER np_erase_definer ... HOST NONE: the view's definer, a user nobody can log in as from any address (its
     password is random and kept by no one).
  2. Its rights are exactly SELECT(distinct_id) on each events table: everything else is revoked first.
  3. CREATE OR REPLACE VIEW <db>.np_erase_present_<table> (distinct_id String) DEFINER = np_erase_definer SQL SECURITY DEFINER
     AS SELECT DISTINCT distinct_id FROM <table> WHERE distinct_id IN {ids:Array(String)}

posthog.sharded_tophog keeps the ID under key['distinct_id'] (ID_EXPRESSIONS): its view selects that expression AS distinct_id,
and the definer's right there is SELECT(key), the column that holds it.

  4. CREATE TABLE IF NOT EXISTS posthog.np_erase_batch (batch String, id String, at DateTime DEFAULT now()) ENGINE = Memory:
     the table a relay batch writes its IDs into, so that its deletes name a random batch token and no ID (OI-PRIV-56,
     REQ-SW03-22 (i); erase_relay.py's BATCH_TABLE). It must be a Memory table, whose rows are never written to disk or to
     ZooKeeper and are lost on a restart; --check names any other engine or any other column. A table of the wrong shape is
     not replaced: drop it by hand and --apply again.

np_erase is granted SELECT on that view, and ALTER DELETE on the table, in clickhouse/np-erase-user.xml; it no longer has any
right on the table's columns. ClickHouse checks only ALTER DELETE for `ALTER TABLE ... DELETE WHERE ...`, not SELECT on the
predicate's columns (src/Interpreters/InterpreterAlterQuery.cpp, getRequiredAccessForCommand, at v26.9.5.2-stable), so the
relay's deletes do not need the column.

--check changes nothing and exits 0 only if the definer exists with no host it can log in from and exactly those rights, and
each view's definition is the one above with that definer and SQL SECURITY DEFINER, as the server prints it: the SELECT is
compared after ClickHouse's own formatQuerySingleLine, because ClickHouse 26.9 stores `IN ({ids:Array(String)})` for the
authored `IN {ids:Array(String)}` (found on the live stack, OI-PRIV-56).

WHO IT RUNS AS. Creating a user, granting a right and naming another user as a view's definer need user management, so the
script runs as the ClickHouse access administrator, np_access_admin (ERASE_VIEW_CLICKHOUSE_USER, default np_access_admin, and
ERASE_VIEW_CLICKHOUSE_PASSWORD, its password from .env's ACCESS_ADMIN_CLICKHOUSE_PASSWORD; clickhouse/np-access-admin-user.xml).
It refuses to run as any of PostHog's own ClickHouse users (`default` among them) or with no password: PostHog's application and
every script and operator are separate users (NP-ANALYTICS-001 §7.7 (3), OI-PRIV-47, REQ-SW03-45). Run it in a container on
analytics-internal after PostHog has migrated (the events table must exist), and again after every PostHog upgrade
(NP-ANALYTICS-001 §7.3): a recreated or renamed table leaves the view answering nothing.

Exit codes: 0 every piece is as required; 1 a piece differs (named on stderr); 2 the store could not be read or changed.
Run on a live stack at the pin on 2026-12-15 (OI-PRIV-56): --apply and --check exit 0 for the five tables. NP-MAN-OPS-001 §4
step 5 runs it, and the relay's --self-check then reads through the views as np_erase.
"""
import argparse
import os
import re
import secrets
import sys
import urllib.error
import urllib.parse
import urllib.request

# The same tuple and map as erase_relay.py (ci/test_posthog_erase_relay.py fails if they differ): the tables the app's events
# reach at the pinned commit, found on a live stack (OI-PRIV-56), and the expression that reads the ID in a table that keeps it
# under another name, with the column that expression reads.
DEFAULT_TABLES = (
    "posthog.sharded_events",
    "posthog.sharded_events_json",
    "posthog.sharded_events_recent",
    "posthog.sharded_events_json_recent",
    "posthog.sharded_tophog",
)
ID_EXPRESSIONS = {"posthog.sharded_tophog": "key['distinct_id']"}
ID_COLUMNS = {"posthog.sharded_tophog": "key"}
DEFINER = "np_erase_definer"
DEFAULT_USER = "np_access_admin"
# PostHog's own ClickHouse users at the pinned commit (reference/docker/clickhouse/users.xml; np-posthog-users.xml), and the old
# layout's `posthog`. The script refuses each (REQ-SW03-45 (c)).
POSTHOG_USERS = frozenset({"default", "api", "app", "dict_reader", "signals", "posthog"})
TIMEOUT_SECONDS = 30
TABLE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*\.[A-Za-z_][A-Za-z0-9_]*$")
LOCAL_HOSTS = ("localhost", "127.0.0.1", "::1")


class ViewError(Exception):
    pass


def view_name(table: str) -> str:
    """The view that answers for `table`: posthog.sharded_events -> posthog.np_erase_present_sharded_events."""
    database, name = table.split(".")
    return f"{database}.np_erase_present_{name}"


def id_expression(table: str) -> str:
    return ID_EXPRESSIONS.get(table, "distinct_id")


def view_select(table: str) -> str:
    expr = id_expression(table)
    column = "distinct_id" if expr == "distinct_id" else f"{expr} AS distinct_id"
    return f"SELECT DISTINCT {column} FROM {table} WHERE {expr} IN {{ids:Array(String)}}"


def create_view_sql(table: str) -> str:
    return (f"CREATE OR REPLACE VIEW {view_name(table)} (distinct_id String) DEFINER = {DEFINER} SQL SECURITY DEFINER "
            f"AS {view_select(table)}")


# The relay's batch table (erase_relay.py's BATCH_TABLE; ci/test_posthog_erase_relay.py fails if the two differ) and its exact
# shape, as system.columns prints it.
BATCH_TABLE = "posthog.np_erase_batch"
BATCH_COLUMNS = (("batch", "String"), ("id", "String"), ("at", "DateTime"))


def create_batch_sql() -> str:
    columns = ", ".join(f"{name} {kind}" + (" DEFAULT now()" if name == "at" else "") for name, kind in BATCH_COLUMNS)
    return f"CREATE TABLE IF NOT EXISTS {BATCH_TABLE} ({columns}) ENGINE = Memory"


def batch_differences(store) -> list:
    """The batch table exists, is a Memory table, and has exactly the three columns: a table on disk would keep the IDs of every
    batch until its parts were merged away, which is the residue the table exists to remove (OI-PRIV-56)."""
    database, name = BATCH_TABLE.split(".")
    engine = store.query("SELECT engine FROM system.tables WHERE database = {db:String} AND name = {t:String} FORMAT TabSeparated",
                         db=database, t=name).strip()
    if not engine:
        return [f"{BATCH_TABLE} does not exist"]
    out = []
    if engine != "Memory":
        out.append(f"{BATCH_TABLE} is a {engine} table; it must be a Memory table, whose rows never reach the disk")
    rows = store.query("SELECT name, type FROM system.columns WHERE database = {db:String} AND table = {t:String} "
                       "ORDER BY position FORMAT TabSeparated", db=database, t=name)
    columns = tuple(tuple(line.split("\t")) for line in rows.splitlines() if line.strip())
    if columns != BATCH_COLUMNS:
        out.append(f"{BATCH_TABLE} has the columns {list(columns)}, required exactly {list(BATCH_COLUMNS)}")
    return out


def definer_grant(table: str) -> str:
    return f"GRANT SELECT({ID_COLUMNS.get(table, 'distinct_id')}) ON {table} TO {DEFINER}"


class ClickHouse:
    """Runs a query over ClickHouse's HTTP interface. Credentials travel in headers, never in the URL."""

    def __init__(self, url, user, password, opener=urllib.request.urlopen):
        parsed = urllib.parse.urlparse(url)
        if parsed.scheme not in ("http", "https") or not parsed.hostname:
            raise ViewError("--url must be a URL such as http://clickhouse:8123")
        if parsed.scheme == "http" and parsed.hostname not in LOCAL_HOSTS and not parsed.hostname.endswith(".internal") and "." in parsed.hostname:
            raise ViewError("--url must be https:// unless it is a local or compose-internal host")
        self.url, self.user, self.password, self.opener = url.rstrip("/"), user, password, opener

    def query(self, sql: str, **params) -> str:
        args = {"query": sql, **{f"param_{k}": v for k, v in params.items()}}
        request = urllib.request.Request(self.url + "/?" + urllib.parse.urlencode(args), method="POST",
                                         headers={"X-ClickHouse-User": self.user, "X-ClickHouse-Key": self.password})
        try:
            with self.opener(request, timeout=TIMEOUT_SECONDS) as response:
                if not 200 <= response.status < 300:
                    raise ViewError(f"the store answered {response.status}")
                return response.read().decode()
        except urllib.error.HTTPError as e:
            raise ViewError(f"the store answered {e.code}") from None
        except (urllib.error.URLError, OSError) as e:
            raise ViewError(f"the store could not be reached ({type(e).__name__})") from None


def _norm(sql: str) -> str:
    """A statement as ClickHouse's SHOW and system tables print it, reduced for comparison: unescaped, one space, no quotes."""
    sql = sql.replace("\\n", " ").replace("\\'", "'").replace("`", "")
    return re.sub(r"\s+", " ", sql).strip()


def differences(store: ClickHouse, tables) -> list:
    out = []
    hosts = store.query("SELECT host_ip, host_names, host_names_regexp, host_names_like FROM system.users "
                        "WHERE name = {u:String} FORMAT TabSeparated", u=DEFINER)
    if not hosts.strip():
        return [f"the definer {DEFINER} does not exist"]
    if any(field.strip() not in ("", "[]") for field in hosts.strip().split("\t")):
        out.append(f"the definer {DEFINER} can log in from {hosts.strip()!r}; it must have no host (HOST NONE)")
    grants = sorted(_norm(g) for g in store.query(f"SHOW GRANTS FOR {DEFINER} FORMAT TabSeparated").splitlines() if g.strip())
    want = sorted(_norm(definer_grant(t)) for t in tables)
    if grants != want:
        out.append(f"the definer {DEFINER} holds {grants}, required exactly {want}")
    for table in tables:
        database, name = view_name(table).split(".")
        # Compared with the server's own printing of the authored SELECT, not the authored text: ClickHouse 26.9 stores
        # `IN ({ids:Array(String)})` and `(key['distinct_id']) IN`, so the authored text never matched (seen on the live stack at
        # the pin on 2026-12-15, OI-PRIV-56). formatQuerySingleLine prints it exactly as the server stores it; the comparison
        # stays exact.
        select = _norm(store.query("SELECT formatQuerySingleLine({q:String}) FORMAT TabSeparated", q=view_select(table)))
        ddl = _norm(store.query("SELECT create_table_query FROM system.tables WHERE database = {db:String} AND name = {t:String} "
                                "FORMAT TabSeparated", db=database, t=name))
        if not ddl:
            out.append(f"{view_name(table)} does not exist")
            continue
        for piece in (f"DEFINER = {DEFINER}", "SQL SECURITY DEFINER", select or _norm(view_select(table))):
            if piece not in ddl:
                out.append(f"{view_name(table)} is not the narrow view: its definition lacks {piece!r}")
    return out + batch_differences(store)


def run(store: ClickHouse, tables, apply: bool, err=sys.stderr) -> int:
    for table in tables:
        if not TABLE.match(table):
            raise ViewError(f"not a database.table name: {table!r}")
    if apply:
        # A random password nobody keeps: HOST NONE already refuses every login, and this needs no allow_no_password.
        # (token_hex is hexadecimal only, so it is safe as a literal; DDL takes no query parameters.)
        store.query(f"CREATE USER IF NOT EXISTS {DEFINER} IDENTIFIED BY '{secrets.token_hex(32)}' HOST NONE")
        store.query(f"ALTER USER {DEFINER} HOST NONE")
        store.query(f"REVOKE ALL ON *.* FROM {DEFINER}")
        for table in tables:
            store.query(definer_grant(table))
            store.query(create_view_sql(table))
        store.query(create_batch_sql())
    diffs = differences(store, tables)
    for line in diffs:
        print(("after --apply, " if apply else "") + line, file=err)
    if diffs:
        return 1
    print("the erasure relay's narrow view is in place: " + ", ".join(view_name(t) for t in tables)
          + f"; its batch table {BATCH_TABLE} is a Memory table")
    return 0


def main(argv, env=os.environ) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--url", required=True, help="ClickHouse's HTTP address, e.g. http://clickhouse:8123")
    ap.add_argument("--tables", default=",".join(DEFAULT_TABLES), help="comma separated database.table names (ERASE_TABLES)")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--apply", action="store_true")
    mode.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    user = env.get("ERASE_VIEW_CLICKHOUSE_USER", DEFAULT_USER)
    password = env.get("ERASE_VIEW_CLICKHOUSE_PASSWORD", "")
    if user in POSTHOG_USERS:
        print(f"apply_erase_view: refuses to run as PostHog's ClickHouse user {user!r}: run as np_access_admin "
              "(NP-ANALYTICS-001 §7.7)", file=sys.stderr)
        return 2
    if not password:
        print("apply_erase_view: ERASE_VIEW_CLICKHOUSE_PASSWORD is not set (np_access_admin's password)", file=sys.stderr)
        return 2
    try:
        store = ClickHouse(a.url, user, password)
        return run(store, [t.strip() for t in a.tables.split(",") if t.strip()], a.apply)
    except ViewError as e:
        print(f"apply_erase_view: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

#!/usr/bin/env python3
"""The analytics read log's forwarder: entries off the analytics host to the locked bucket, and the alerts they raise
(NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47; REQ-SW03-42 (b) to (f)).

EACH CYCLE (every FORWARD_SECONDS):

  1. Take the page recorder's spool (page_recorder.py): rename it aside, so the recorder starts a new file, and read its entries.
  2. Read ClickHouse's system.query_log after the last row already sent, as its own user `np_readlog`, which may read only the
     columns used here. Each row becomes an entry through read_log.from_query_log(), which reads the query's text and the
     client's address only to classify the query, and keeps neither.
  3. Add a heartbeat entry if HEARTBEAT_SECONDS have passed since the last one, so the bucket receives an object at least that
     often even when nobody reads anything. Alert A8 is raised in AWS when it stops (infra/read-log-aws), not here: a forwarder
     that has stopped cannot report itself.
  4. Number the entries from the stored sequence and upload them as ONE object to the locked bucket. Only after the bucket has
     accepted it are the sequence, the query-log position and the heartbeat time stored, and the spool files deleted. An upload
     that fails leaves everything to be sent again next cycle, with the same numbers.
  5. Raise the alerts the uploaded entries cause (read_log.entry_alerts: A1, A2, A3, A5, A6, A7), the erasure relay's (A11, from
     its counters file) and the drift checks' (A10, from drift_check.py's results file), and publish each to the SNS topic its
     routing names, plus the CEO's topic where read_log.alert() says so. An alert that cannot be published is kept and retried.

WHAT LEAVES THE HOST. Entries in the format read_log.validate() enforces, and alert texts built from those entries: a rule, a
source, an account or user name, a redacted page or table names, a time and a sequence number. No analytics ID, query text,
query value or address.

CONFIGURATION (environment). Required: READLOG_BUCKET, SNS_TOPIC_IMMEDIATE, SNS_TOPIC_WEEK, SNS_TOPIC_CEO, APPROVED_PATH (a JSON
file {"identities": [...], "privacy_lead": [...]}: the CEO-approved Cognito accounts and the ClickHouse users of §7.7, and the
Privacy Lead's own identities), POSTHOG_APP_HOSTS (the compose names of PostHog's own containers, comma separated, for A2),
READLOG_CLICKHOUSE_PASSWORD, ERASE_METRICS_PATH (the relay's counters file, for A11) and DRIFT_RESULTS_PATH (drift_check.py's
results, for A10). Optional: CLICKHOUSE_URL, READLOG_CLICKHOUSE_USER (np_readlog), POSTHOG_CLICKHOUSE_USERS (PostHog's own
ClickHouse users, comma separated, for A2; default posthog), SPOOL_PATH,
STATE_PATH, READLOG_PREFIX, FORWARDER_NAME, FORWARD_SECONDS. AWS credentials
come from the standard AWS environment or profile, for the IAM user infra/read-log-aws creates, which may only put objects in the
bucket and publish to the three topics. The forwarder refuses to start without the approved list or PostHog's hosts (without them
every read would raise A1 or A2), or without the two files A10 and A11 are read from.

WIRED, NOT DEPLOYED: docker-compose.neurone.yml runs it as read-log-forwarder, with boto3 installed from a hashed pin
(read-log-forwarder.requirements.txt). Not yet exercised against a live stack.
"""
import glob
import json
import os
import socket
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import read_log  # noqa: E402

# The cycle. NOT DERIVED: UC-225 (OI-PRIV-47). It must be no longer than read_log.HEARTBEAT_SECONDS (checked at start), so a
# heartbeat is never late by more than one cycle; nothing sets the value inside that bound.
DEFAULT_FORWARD_SECONDS = 60
QUERY_LOG_LIMIT = 10000
TIMEOUT_SECONDS = 30
QUERY_LOG_SQL = (
    "SELECT user, toString(event_time_microseconds) AS t, tables, result_rows, toString(normalized_query_hash) AS h, "
    "exception_code, toString(initial_address) AS addr, query FROM system.query_log "
    "WHERE event_time_microseconds > toDateTime64({since:String}, 6, 'UTC') AND type != 'QueryStart' AND user != {me:String} "
    "ORDER BY event_time_microseconds LIMIT {limit:UInt32} FORMAT JSONEachRow"
)
EPOCH = "1970-01-01 00:00:00.000000"


class ForwarderError(Exception):
    pass


# ── State ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────

def load_state(path):
    try:
        with open(path, encoding="utf-8") as f:
            state = json.load(f)
    except FileNotFoundError:
        state = {}
    state.setdefault("seq", 0)
    state.setdefault("since", EPOCH)
    state.setdefault("last_heartbeat", 0)
    state.setdefault("unsent_alerts", [])
    return state


def save_state(path, state):
    tmp = path + ".tmp"
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(state, f, sort_keys=True)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)


# ── Sources ────────────────────────────────────────────────────────────────────────────────────────────────────────────────────

def take_spool(spool_path):
    """Rename the recorder's spool aside and return every taken file not yet sent, oldest first, with its entries."""
    if os.path.exists(spool_path):
        os.replace(spool_path, f"{spool_path}.{time.time_ns()}.taken")
    taken = sorted(glob.glob(glob.escape(spool_path) + ".*.taken"))
    entries = []
    for path in taken:
        with open(path, encoding="utf-8") as f:
            for text in f:
                if text.strip():
                    entries.append(read_log.validate(json.loads(text)))
    return taken, entries


def parse_ch_time(text):
    return datetime.strptime(text, "%Y-%m-%d %H:%M:%S.%f").replace(tzinfo=timezone.utc)


def normalise_address(addr):
    """ClickHouse reports IPv4 clients as IPv4-mapped IPv6; compare both forms alike."""
    addr = (addr or "").strip()
    return addr[7:] if addr.lower().startswith("::ffff:") else addr


class QueryLog:
    def __init__(self, url, user, password, opener=urllib.request.urlopen):
        self.url, self.user, self.password, self.opener = url.rstrip("/"), user, password, opener

    def rows_after(self, since):
        args = {"query": QUERY_LOG_SQL, "param_since": since, "param_me": self.user, "param_limit": str(QUERY_LOG_LIMIT)}
        request = urllib.request.Request(self.url + "/?" + urllib.parse.urlencode(args), method="POST",
                                         headers={"X-ClickHouse-User": self.user, "X-ClickHouse-Key": self.password})
        try:
            with self.opener(request, timeout=TIMEOUT_SECONDS) as response:
                body = response.read().decode()
        except (urllib.error.URLError, OSError) as e:
            raise ForwarderError(f"the query log could not be read ({type(e).__name__})") from None
        return [json.loads(line) for line in body.splitlines() if line.strip()]


def query_log_entries(rows, application_addresses):
    """(entries, newest time) for query-log rows. The rows' text and addresses go no further than this function."""
    apps = {normalise_address(a) for a in application_addresses}
    entries, newest = [], None
    for row in rows:
        entries.append(read_log.from_query_log(0, {
            "user": row["user"], "event_time": parse_ch_time(row["t"]), "tables": row.get("tables") or [],
            "result_rows": row.get("result_rows") or 0, "normalized_query_hash": int(row["h"]),
            "exception_code": row.get("exception_code") or 0, "query": row.get("query") or "",
            "initial_address": normalise_address(row.get("addr")),
        }, apps))
        newest = row["t"]
    return entries, newest


def resolve(hosts, getaddrinfo=socket.getaddrinfo):
    out = set()
    for host in hosts:
        try:
            out.update(info[4][0] for info in getaddrinfo(host, None))
        except OSError:
            pass
    return out


def read_json(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (FileNotFoundError, ValueError):
        return None


# ── Upload and alerts ──────────────────────────────────────────────────────────────────────────────────────────────────────────

def object_key(prefix, now, first, last):
    return f"{prefix}{now:%Y/%m/%d}/{first:012d}-{last:012d}.jsonl"


def upload(s3, bucket, key, entries):
    body = "".join(read_log.line(e) + "\n" for e in entries).encode()
    s3.put_object(Bucket=bucket, Key=key, Body=body, ContentType="application/x-ndjson", ChecksumAlgorithm="SHA256")


def alert_message(a):
    subject = f"[NeurOne read log] {a['rule']} ({a['routing']}): {a['what']}"[:100]
    return subject, f"{a['rule']}: {a['what']}\nRouting: {a['routing']}\nCause: {a['cause']}\n"


def publish(sns, topics, alerts):
    """Publish each alert; return those that could not be published."""
    failed = []
    for a in alerts:
        subject, body = alert_message(a)
        targets = [topics["immediate" if a["routing"] == "immediate" else "week"]]
        if "ceo" in a["to"]:
            targets.append(topics["ceo"])
        try:
            for arn in targets:
                sns.publish(TopicArn=arn, Subject=subject, Message=body)
        except Exception:  # noqa: BLE001 - any failure keeps the alert for the next cycle
            failed.append(a)
    return failed


def erasure_alerts(state, metrics):
    """A11 from the relay's counters file. A changed `started` is a restart: the failures in between are unknown."""
    if not metrics:
        return []
    prev = state.get("relay")
    state["relay"] = {"started": metrics.get("started"), "failed": int(metrics.get("failed", 0))}
    if prev is None:
        return read_log.erasure_alerts(0, state["relay"]["failed"])
    if prev.get("started") != state["relay"]["started"]:
        return read_log.erasure_alerts(1, 0) + read_log.erasure_alerts(0, state["relay"]["failed"])
    return read_log.erasure_alerts(prev["failed"], state["relay"]["failed"])


def drift_check_alerts(state, results, now):
    """A10 once per new set of drift-check results, and once per check interval while the checks are overdue."""
    if results and results.get("at") and results["at"] != state.get("drift_at"):
        state["drift_at"] = results["at"]
        at = datetime.fromisoformat(results["at"].replace("Z", "+00:00"))
        return read_log.drift_alerts(results.get("results") or {}, at, now)
    last = datetime.fromisoformat(state["drift_at"].replace("Z", "+00:00")) if state.get("drift_at") else None
    overdue = last is None or (now - last).total_seconds() > read_log.A10_MAX_INTERVAL_SECONDS
    if overdue and now.timestamp() - state.get("drift_overdue_alerted", 0) >= read_log.A10_CHECK_INTERVAL_SECONDS:
        state["drift_overdue_alerted"] = now.timestamp()
        return [read_log.alert("A10", "the drift checks have not run within the week")]
    return []


# ── One cycle ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────

def cycle(cfg, state, s3, sns, query_log, now=None, getaddrinfo=socket.getaddrinfo):
    """Run one cycle. Returns the number of entries uploaded. Saves state only after a successful upload."""
    now = now or datetime.now(timezone.utc)
    taken, entries = take_spool(cfg["spool_path"])
    newest = None
    try:
        rows = query_log.rows_after(state["since"])
        ch_entries, newest = query_log_entries(rows, resolve(cfg["app_hosts"], getaddrinfo))
        entries += ch_entries
    except ForwarderError as e:
        print(f"read-log forwarder: {e}", file=sys.stderr, flush=True)
    if now.timestamp() - state["last_heartbeat"] >= read_log.HEARTBEAT_SECONDS:
        entries.append(read_log.heartbeat(0, now, cfg["name"]))
    uploaded = 0
    if entries:
        first = state["seq"]
        for i, e in enumerate(entries):
            e["seq"] = first + i
        upload(s3, cfg["bucket"], object_key(cfg["prefix"], now, first, first + len(entries) - 1), entries)
        uploaded = len(entries)
        state["seq"] = first + len(entries)
        if newest:
            state["since"] = newest
        if any(e["source"] == "heartbeat" for e in entries):
            state["last_heartbeat"] = now.timestamp()
        save_state(cfg["state_path"], state)
        for path in taken:
            os.remove(path)
    alerts = list(state["unsent_alerts"])
    for e in entries:
        alerts += read_log.entry_alerts(e, cfg["approved"], cfg["app_user"], cfg["privacy_lead"])
    if cfg["erase_metrics_path"]:
        alerts += erasure_alerts(state, read_json(cfg["erase_metrics_path"]))
    if cfg["drift_results_path"]:
        alerts += drift_check_alerts(state, read_json(cfg["drift_results_path"]), now)
    state["unsent_alerts"] = publish(sns, cfg["topics"], alerts) if alerts else []
    save_state(cfg["state_path"], state)
    return uploaded


def config_from(env):
    missing = [k for k in ("READLOG_BUCKET", "SNS_TOPIC_IMMEDIATE", "SNS_TOPIC_WEEK", "SNS_TOPIC_CEO", "APPROVED_PATH",
                           "POSTHOG_APP_HOSTS", "READLOG_CLICKHOUSE_PASSWORD", "ERASE_METRICS_PATH", "DRIFT_RESULTS_PATH")
               if not env.get(k)]
    if missing:
        raise ForwarderError("not set: " + ", ".join(missing))
    approved = read_json(env["APPROVED_PATH"])
    if not approved or not approved.get("identities"):
        raise ForwarderError("APPROVED_PATH holds no approved identities: every read would raise A1")
    every = int(env.get("FORWARD_SECONDS", DEFAULT_FORWARD_SECONDS))
    if not 1 <= every <= read_log.HEARTBEAT_SECONDS:
        raise ForwarderError(f"FORWARD_SECONDS must be 1 to {read_log.HEARTBEAT_SECONDS}, the heartbeat interval")
    return {
        "bucket": env["READLOG_BUCKET"], "prefix": env.get("READLOG_PREFIX", "read-log/"),
        "topics": {"immediate": env["SNS_TOPIC_IMMEDIATE"], "week": env["SNS_TOPIC_WEEK"], "ceo": env["SNS_TOPIC_CEO"]},
        "approved": set(approved["identities"]), "privacy_lead": set(approved.get("privacy_lead") or ()),
        "app_hosts": [h.strip() for h in env["POSTHOG_APP_HOSTS"].split(",") if h.strip()],
        "app_user": [u.strip() for u in env.get("POSTHOG_CLICKHOUSE_USERS", "posthog").split(",") if u.strip()], "name": env.get("FORWARDER_NAME", "read-log-forwarder"),
        "spool_path": env.get("SPOOL_PATH", "/var/lib/np-readlog/spool/proxy.jsonl"),
        "state_path": env.get("STATE_PATH", "/var/lib/np-readlog/state.json"),
        "erase_metrics_path": env.get("ERASE_METRICS_PATH"), "drift_results_path": env.get("DRIFT_RESULTS_PATH"),
        "every": every,
    }


def main(argv) -> int:
    try:
        cfg = config_from(os.environ)
    except ForwarderError as e:
        print(f"read-log forwarder: {e}", file=sys.stderr)
        return 2
    import boto3  # the only third-party dependency; imported here so the tests need none
    s3, sns = boto3.client("s3"), boto3.client("sns")
    query_log = QueryLog(os.environ.get("CLICKHOUSE_URL", "http://clickhouse:8123"),
                         os.environ.get("READLOG_CLICKHOUSE_USER", "np_readlog"), os.environ["READLOG_CLICKHOUSE_PASSWORD"])
    state = load_state(cfg["state_path"])
    while True:
        try:
            cycle(cfg, state, s3, sns, query_log)
        except Exception as e:  # noqa: BLE001 - keep running; nothing advanced, so the next cycle sends it again
            print(f"read-log forwarder: cycle failed ({type(e).__name__})", file=sys.stderr, flush=True)
            state = load_state(cfg["state_path"])
        time.sleep(cfg["every"])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

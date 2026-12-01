#!/usr/bin/env python3
"""The analytics read log's pipeline: page recorder, forwarder, drift-check runner, relay counters and the AWS configuration
(NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47; REQ-SW03-42).

Nothing here touches AWS, ClickHouse or oauth2-proxy: each is a fake, and the AWS configuration is checked by reading its text.
The cases that matter are the failures. A read is never let through without its entry on disk. An upload that fails advances
nothing and loses nothing. No entry or alert carries a raw path, query text or address. A changed retention mode, a missing
second factor or a forwarder that can delete is caught in the Terraform. The wiring into the stack is read from
docker-compose.neurone.yml and the Caddyfile: every PostHog page passes the recorder first, and oauth2-proxy keeps no request or
auth log (ci/test_posthog_infra.py renders the stack and checks the rest).

`--self-test` proves the suite goes red on each broken copy: a recorder that allows a read it could not record, a forwarder that
advances before the upload, no heartbeat, no CEO copy, a relay that does not mark restarts, a drift runner that reports a crash
as success, Terraform in governance mode, and oauth2-proxy with its auth log on.

Run: python3 ci/test_posthog_read_log_pipeline.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_posthog_read_log_pipeline.py --self-test
CI-Scans: the page recorder, the read-log forwarder, the drift-check runner and the erasure relay's counters against fakes, and the read log's Terraform and its wiring into the compose file and Caddyfile by their text
CI-Scan-Paths: infra/posthog/docker-compose.neurone.yml infra/posthog/caddy/Caddyfile infra/posthog/page_recorder.py infra/posthog/read_log_forwarder.py infra/posthog/drift_check.py infra/posthog/erase_relay.py infra/posthog/clickhouse/np-readlog-user.xml infra/read-log-aws/main.tf infra/read-log-aws/variables.tf
CI-Self-Test-Reads-Tree: the mutants patch the real modules the suite imports from infra/posthog, and copy the real main.tf text broken in one way
"""
import http.client
import importlib.util
import io
import json
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import threading
import unittest
import urllib.error
import xml.etree.ElementTree as ET
from datetime import datetime, timedelta, timezone

ROOT = pathlib.Path(__file__).resolve().parent.parent
INFRA = ROOT / "infra" / "posthog"
TF = ROOT / "infra" / "read-log-aws" / "main.tf"
sys.path.insert(0, str(INFRA))


def load(name):
    spec = importlib.util.spec_from_file_location(name, INFRA / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


rl = load("read_log")
sys.modules["read_log"] = rl
rec = load("page_recorder")
fwd = load("read_log_forwarder")
drift = load("drift_check")
relay = load("erase_relay")

NOW = datetime(2026, 11, 29, 10, 0, 0, tzinfo=timezone.utc)
AN_ID = "0190c3a2-7d4e-7b1a-9c55-2f6e8a1b3c4d"


# ── Fakes ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────────

class Headers(dict):
    def get(self, k, d=None):
        return super().get(k, d)


class AuthResponse:
    def __init__(self, status, headers):
        self.status, self.headers = status, Headers(headers)

    def __enter__(self):
        return self

    def __exit__(self, *a):
        return False


def oauth(signed_in=True, who="analytics.lead", down=False, status=202):
    def opener(request, timeout=None):
        if down:
            raise urllib.error.URLError("down")
        if not signed_in:
            raise urllib.error.HTTPError(request.full_url, 401, "no", {}, None)
        return AuthResponse(status, {"X-Auth-Request-User": who} if who else {})
    return opener


class FakeS3:
    def __init__(self, fail=False):
        self.fail, self.objects = fail, []

    def put_object(self, **kw):
        if self.fail:
            raise OSError("bucket unreachable")
        self.objects.append(kw)


class FakeSNS:
    def __init__(self, fail=False):
        self.fail, self.sent = fail, []

    def publish(self, **kw):
        if self.fail:
            raise OSError("sns unreachable")
        self.sent.append(kw)


class FakeQueryLog:
    def __init__(self, rows=(), fail=False):
        self.rows, self.fail, self.asked = list(rows), fail, []

    def rows_after(self, since):
        self.asked.append(since)
        if self.fail:
            raise fwd.ForwarderError("down")
        return self.rows


def ch_row(query="SELECT count() FROM events", user="alice", t="2026-11-29 09:59:00.000001", code=0, addr="::ffff:10.0.0.9"):
    return {"user": user, "t": t, "tables": ["posthog.sharded_events"], "result_rows": 3, "h": "99", "exception_code": code,
            "addr": addr, "query": query}


def getaddrinfo(host, port):
    return [(None, None, None, None, ("10.0.0.2", 0))] if host == "web" else []


class Tmp(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.spool = os.path.join(self.dir.name, "spool", "proxy.jsonl")

    def tearDown(self):
        self.dir.cleanup()

    def cfg(self, **over):
        c = {"bucket": "b", "prefix": "read-log/", "topics": {"immediate": "arn:i", "week": "arn:w", "ceo": "arn:c"},
             "approved": {"analytics.lead", "alice", "posthog", "np_erase", "np_retention"}, "privacy_lead": {"pl"},
             "app_hosts": ["web"], "app_user": "posthog", "name": "fwd", "spool_path": self.spool,
             "state_path": os.path.join(self.dir.name, "state.json"), "erase_metrics_path": None, "drift_results_path": None,
             "every": 60}
        c.update(over)
        return c

    def spooled(self):
        try:
            return [json.loads(x) for x in open(self.spool, encoding="utf-8")]
        except FileNotFoundError:
            return []


# ── (a) The page recorder ──────────────────────────────────────────────────────────────────────────────────────────────────────

class Recorder(Tmp):
    # @verifies REQ-SW03-42#a
    def test_a_signed_in_read_is_recorded_redacted_before_it_is_allowed(self):
        status, headers = rec.decide(f"/project/2/person/{AN_ID}?q={AN_ID}", "c=1", "http://o/auth", rec.Spool(self.spool),
                                     now=NOW, opener=oauth())
        self.assertEqual((status, headers), (200, {"X-Auth-Request-User": "analytics.lead"}))
        [entry] = self.spooled()
        self.assertEqual((entry["object"], entry["kind"], entry["who"]), ("/project/:id/person/:id", "single_installation",
                                                                          "analytics.lead"))
        self.assertNotIn(AN_ID[:16], open(self.spool).read())

    # @verifies REQ-SW03-42#a
    def test_not_signed_in_is_401_and_nothing_is_recorded(self):
        self.assertEqual(rec.decide("/project/2", None, "http://o/auth", rec.Spool(self.spool), opener=oauth(False))[0], 401)
        self.assertEqual(self.spooled(), [])

    # @verifies REQ-SW03-42#a
    def test_it_fails_closed(self):
        spool = rec.Spool(self.spool)
        self.assertEqual(rec.decide("/x", "c", "http://o/auth", spool, opener=oauth(down=True))[0], 503)
        self.assertEqual(rec.decide("/x", "c", "http://o/auth", spool, opener=oauth(who=""))[0], 503)
        blocked = rec.Spool(os.path.join(self.dir.name, "file-not-dir", "proxy.jsonl"))
        open(os.path.join(self.dir.name, "file-not-dir"), "w").close()
        self.assertEqual(rec.decide("/project/2", "c", "http://o/auth", blocked, now=NOW, opener=oauth())[0], 503)

    # @verifies REQ-SW03-42#a
    def test_a_signed_out_browser_is_sent_to_sign_in_and_a_script_gets_401(self):
        spool = rec.Spool(self.spool)
        status, headers = rec.decide(f"/project/2/person/{AN_ID}", None, "http://o/auth", spool, opener=oauth(False),
                                     method="GET", accept="text/html,application/xhtml+xml")
        self.assertEqual(status, 302)
        self.assertTrue(headers["Location"].startswith("/oauth2/start?rd=%2Fproject%2F2%2Fperson%2F"))
        self.assertEqual(rec.decide("/api/projects/2/", None, "http://o/auth", spool, opener=oauth(False),
                                    method="GET", accept="application/json")[0], 401)
        self.assertEqual(rec.decide("/x", None, "http://o/auth", spool, opener=oauth(False), method="POST",
                                    accept="text/html")[0], 401)
        self.assertEqual(self.spooled(), [])

    # @verifies REQ-SW03-42#a
    def test_only_the_immutable_username_names_the_reader(self):
        def preferred_only(request, timeout=None):
            return AuthResponse(202, {"X-Auth-Request-Preferred-Username": "someone.else",
                                      "X-Auth-Request-Email": "x@example.org"})
        self.assertEqual(rec.decide("/project/2", "c", "http://o/auth", rec.Spool(self.spool), opener=preferred_only)[0], 503)
        self.assertEqual(self.spooled(), [])

    # @verifies REQ-SW03-42#a
    def test_static_assets_are_allowed_unrecorded(self):
        for path in ("/static/app.123.js", "/favicon.ico"):
            self.assertEqual(rec.decide(path, "c", "http://o/auth", rec.Spool(self.spool), opener=oauth())[0], 200)
        self.assertEqual(self.spooled(), [])

    # @verifies REQ-SW03-42#a
    def test_over_http_the_server_writes_no_request_log(self):
        server = rec.make_server(("127.0.0.1", 0), "http://o/auth", rec.Spool(self.spool), opener=oauth())
        threading.Thread(target=server.serve_forever, daemon=True).start()
        err = io.StringIO()
        real, sys.stderr = sys.stderr, err
        try:
            conn = http.client.HTTPConnection("127.0.0.1", server.server_address[1], timeout=5)
            conn.request("GET", "/", headers={"X-Forwarded-Uri": f"/project/2/person/{AN_ID}", "Cookie": "c=1"})
            response = conn.getresponse()
            self.assertEqual((response.status, response.getheader("X-Auth-Request-User")), (200, "analytics.lead"))
        finally:
            sys.stderr = real
            server.shutdown()
        self.assertNotIn(AN_ID, err.getvalue())
        self.assertEqual(len(self.spooled()), 1)


# ── (b) to (d) The forwarder ───────────────────────────────────────────────────────────────────────────────────────────────────

class Forwarder(Tmp):
    def proxy_read(self, path=f"/project/2/person/{AN_ID}", who="analytics.lead"):
        rec.Spool(self.spool).append(rl.from_proxy(0, NOW, who, path))

    # @verifies REQ-SW03-42#b
    def test_entries_go_up_as_one_numbered_object_without_text_or_address(self):
        self.proxy_read()
        s3, state = FakeS3(), fwd.load_state(self.cfg()["state_path"])
        n = fwd.cycle(self.cfg(), state, s3, FakeSNS(), FakeQueryLog([ch_row(f"SELECT * FROM e WHERE distinct_id = '{AN_ID}'")]),
                      now=NOW, getaddrinfo=getaddrinfo)
        [obj] = s3.objects
        lines = [json.loads(x) for x in obj["Body"].decode().splitlines()]
        self.assertEqual([e["seq"] for e in lines], list(range(n)))
        self.assertEqual([e["source"] for e in lines], ["proxy", "clickhouse", "heartbeat"])
        for gone in (AN_ID, "SELECT", "10.0.0.9", "distinct_id ="):
            self.assertNotIn(gone, obj["Body"].decode())
        self.assertEqual(obj["ChecksumAlgorithm"], "SHA256")
        self.assertTrue(obj["Key"].startswith("read-log/2026/11/29/000000000000-"))
        self.assertEqual((state["seq"], state["since"]), (3, "2026-11-29 09:59:00.000001"))
        self.assertEqual(glob_taken(self.spool), [])

    # @verifies REQ-SW03-42#b
    def test_a_failed_upload_advances_nothing_and_loses_nothing(self):
        self.proxy_read()
        cfg = self.cfg()
        state = fwd.load_state(cfg["state_path"])
        with self.assertRaises(OSError):
            fwd.cycle(cfg, state, FakeS3(fail=True), FakeSNS(), FakeQueryLog([ch_row()]), now=NOW, getaddrinfo=getaddrinfo)
        saved = fwd.load_state(cfg["state_path"])
        self.assertEqual((saved["seq"], saved["since"], saved["last_heartbeat"]), (0, fwd.EPOCH, 0))
        self.assertEqual(len(glob_taken(self.spool)), 1)
        s3, q = FakeS3(), FakeQueryLog([ch_row()])
        fwd.cycle(cfg, saved, s3, FakeSNS(), q, now=NOW, getaddrinfo=getaddrinfo)
        self.assertEqual(q.asked, [fwd.EPOCH])
        self.assertEqual(json.loads(s3.objects[0]["Body"].decode().splitlines()[0])["seq"], 0)

    # @verifies REQ-SW03-42#b
    def test_an_unreadable_query_log_still_sends_the_rest(self):
        self.proxy_read()
        s3 = FakeS3()
        fwd.cycle(self.cfg(), fwd.load_state(self.cfg()["state_path"]), s3, FakeSNS(), FakeQueryLog(fail=True), now=NOW,
                  getaddrinfo=getaddrinfo)
        self.assertEqual([json.loads(x)["source"] for x in s3.objects[0]["Body"].decode().splitlines()], ["proxy", "heartbeat"])

    # @verifies REQ-SW03-42#c
    def test_a_heartbeat_when_due_and_not_before(self):
        cfg = self.cfg()
        state, s3 = fwd.load_state(cfg["state_path"]), FakeS3()
        fwd.cycle(cfg, state, s3, FakeSNS(), FakeQueryLog(), now=NOW)
        fwd.cycle(cfg, state, s3, FakeSNS(), FakeQueryLog(), now=NOW + timedelta(seconds=rl.HEARTBEAT_SECONDS - 1))
        self.assertEqual(len(s3.objects), 1, "nothing to send and no heartbeat due: no object")
        fwd.cycle(cfg, state, s3, FakeSNS(), FakeQueryLog(), now=NOW + timedelta(seconds=rl.HEARTBEAT_SECONDS))
        self.assertEqual(len(s3.objects), 2)

    # @verifies REQ-SW03-42#d
    def test_alerts_go_to_their_routing_with_the_ceo_copy(self):
        self.proxy_read(who="mallory")
        sns = FakeSNS()
        fwd.cycle(self.cfg(), fwd.load_state(self.cfg()["state_path"]), FakeS3(), sns,
                  FakeQueryLog([ch_row("SELECT 1", user="pl", code=497), ch_row("SELECT 1", user="posthog")]), now=NOW,
                  getaddrinfo=getaddrinfo)
        sent = sorted((m["TopicArn"], m["Subject"].split()[3]) for m in sns.sent)
        self.assertIn(("arn:i", "A1"), sent)
        self.assertIn(("arn:w", "A6"), sent)
        self.assertIn(("arn:i", "A2"), sent, "posthog from an address that is not PostHog's container")
        self.assertIn(("arn:w", "A3"), sent)
        self.assertIn(("arn:c", "A3"), sent, "caused by the Privacy Lead's own account")
        self.assertTrue(all(AN_ID not in m["Message"] for m in sns.sent))

    # @verifies REQ-SW03-42#d
    def test_an_alert_that_cannot_be_published_is_kept(self):
        self.proxy_read(who="mallory")
        cfg = self.cfg()
        state = fwd.load_state(cfg["state_path"])
        fwd.cycle(cfg, state, FakeS3(), FakeSNS(fail=True), FakeQueryLog(), now=NOW)
        self.assertEqual([a["rule"] for a in fwd.load_state(cfg["state_path"])["unsent_alerts"]], ["A1", "A6"])
        sns = FakeSNS()
        fwd.cycle(cfg, state, FakeS3(), sns, FakeQueryLog(), now=NOW + timedelta(seconds=1))
        self.assertEqual(len(sns.sent), 2)
        self.assertEqual(fwd.load_state(cfg["state_path"])["unsent_alerts"], [])

    # @verifies REQ-SW03-42#b
    def test_it_refuses_to_start_without_what_would_make_every_read_an_alert(self):
        approved = os.path.join(self.dir.name, "approved.json")
        env = {"READLOG_BUCKET": "b", "SNS_TOPIC_IMMEDIATE": "i", "SNS_TOPIC_WEEK": "w", "SNS_TOPIC_CEO": "c",
               "APPROVED_PATH": approved, "POSTHOG_APP_HOSTS": "web", "READLOG_CLICKHOUSE_PASSWORD": "x",
               "ERASE_METRICS_PATH": "m", "DRIFT_RESULTS_PATH": "d"}
        json.dump({"identities": []}, open(approved, "w"))
        with self.assertRaises(fwd.ForwarderError):
            fwd.config_from(env)
        json.dump({"identities": ["a"]}, open(approved, "w"))
        self.assertEqual(fwd.config_from(env)["approved"], {"a"})
        for broken in ({**env, "POSTHOG_APP_HOSTS": ""}, {**env, "FORWARD_SECONDS": str(rl.HEARTBEAT_SECONDS + 1)},
                       {**env, "DRIFT_RESULTS_PATH": ""}, {**env, "ERASE_METRICS_PATH": ""}):
            with self.assertRaises(fwd.ForwarderError):
                fwd.config_from(broken)


def glob_taken(spool):
    return sorted(p for p in os.listdir(os.path.dirname(spool)) if p.endswith(".taken")) if os.path.isdir(os.path.dirname(spool)) else []


# ── (e) The erasure relay's counters, A11 ─────────────────────────────────────────────────────────────────────────────────────

class RelayCounters(Tmp):
    # @verifies REQ-SW03-42#e
    def test_the_relay_writes_numbers_only_with_its_start_time(self):
        c = relay.Counters()
        c.failed = 2
        path = os.path.join(self.dir.name, "counters.json")
        relay.write_counters(c, path)
        data = json.load(open(path))
        self.assertEqual(set(data), {"started", "gone", "queued", "erased", "refused", "limited", "failed"})
        self.assertTrue(all(isinstance(v, int) for v in data.values()))

    # @verifies REQ-SW03-42#e
    def test_a_rise_or_a_restart_raises_a11(self):
        state = {}
        self.assertEqual(fwd.erasure_alerts(state, {"started": 1, "failed": 0}), [])
        self.assertEqual(fwd.erasure_alerts(state, {"started": 1, "failed": 0}), [])
        self.assertEqual([a["rule"] for a in fwd.erasure_alerts(state, {"started": 1, "failed": 2})], ["A11"])
        self.assertEqual([a["rule"] for a in fwd.erasure_alerts(state, {"started": 9, "failed": 0})], ["A11"])


# ── (f) The drift checks, A10 ─────────────────────────────────────────────────────────────────────────────────────────────────

class Drift(Tmp):
    # @verifies REQ-SW03-42#f
    def test_codes_are_recorded_and_a_crash_counts_as_drift(self):
        class Done:
            def __init__(self, code):
                self.returncode = code

        def runner(argv, **kw):
            if "apply_event_retention.py" in argv[1]:
                raise OSError("cannot start")
            return Done(0)
        self.assertEqual(drift.run_checks({}, runner), {"apply_project_settings.py": 0, "apply_event_retention.py": 2})
        path = os.path.join(self.dir.name, "drift.json")
        drift.write_results(path, {"a": 1}, now=NOW)
        self.assertEqual(json.load(open(path)), {"at": "2026-11-29T10:00:00Z", "results": {"a": 1}})

    # @verifies REQ-SW03-42#f
    def test_a10_on_new_failed_results_and_once_per_interval_when_overdue(self):
        state = {}
        ok = {"at": "2026-11-29T09:00:00Z", "results": {"apply_project_settings.py": 0, "apply_event_retention.py": 0}}
        self.assertEqual(fwd.drift_check_alerts(state, ok, NOW), [])
        self.assertEqual(fwd.drift_check_alerts(state, ok, NOW), [], "the same results are not raised twice")
        bad = {"at": "2026-11-30T09:00:00Z", "results": {"apply_event_retention.py": 1}}
        self.assertEqual([a["rule"] for a in fwd.drift_check_alerts(state, bad, NOW + timedelta(days=1))], ["A10"])
        late = NOW + timedelta(days=9)
        self.assertEqual([a["rule"] for a in fwd.drift_check_alerts(state, bad, late)], ["A10"])
        self.assertEqual(fwd.drift_check_alerts(state, bad, late + timedelta(hours=1)), [], "once per interval")


# ── (g) The AWS configuration and the forwarder's ClickHouse user ────────────────────────────────────────────────────────────────

def tf_problems(text):
    out = []
    def need(pattern, why):
        if not re.search(pattern, text, re.S):
            out.append(why)
    need(r'resource "aws_s3_bucket" "log" \{[^}]*object_lock_enabled\s*=\s*true', "the log bucket is not Object Lock enabled")
    if len(re.findall(r'mode\s*=\s*"COMPLIANCE"', text)) != 2 or "GOVERNANCE" in text:
        out.append("both buckets must lock in COMPLIANCE mode, never GOVERNANCE")
    need(r"retention_years\s*=\s*1\b", "retention is not 12 months (§7.7)")
    m = re.search(r"expire_after_days\s*=\s*(\d+)", text)
    if not m or not 365 <= int(m.group(1)) <= 367:
        out.append("the lifecycle does not delete just after the 12-month lock")
    hb = re.search(r"heartbeat_seconds\s*=\s*(\d+)", text)
    miss = re.search(r"heartbeat_missed\s*=\s*(\d+)", text)
    if not hb or not miss or (int(hb.group(1)), int(miss.group(1))) != (rl.HEARTBEAT_SECONDS, rl.HEARTBEAT_MISSED):
        out.append("the A8 alarm's figures differ from read_log.py's heartbeat")
    need(r'treat_missing_data\s*=\s*"breaching"', "A8 must treat no data as the log stopping")
    need(r"allow_admin_create_user_only\s*=\s*true", "Cognito allows self sign-up")
    need(r'mfa_configuration\s*=\s*"ON"', "Cognito does not require a second factor")
    need(r'name\s*=\s*"admin_only"', "Cognito allows self-service recovery")
    need(r'event_target" "a9_privacy_lead".*?aws_sns_topic\.immediate', "A9 does not reach the Privacy Lead at once")
    need(r'event_target" "a9_ceo".*?aws_sns_topic\.ceo', "A9 does not copy the CEO")
    need(r'event_target" "a5_cognito".*?aws_sns_topic\.week', "A5 for Cognito is not routed within the week")
    policy = re.search(r'resource "aws_iam_user_policy" "forwarder".*?\n\}', text, re.S)
    actions = set(re.findall(r'Action\s*=\s*"([^"]+)"', policy.group(0))) if policy else set()
    if actions != {"s3:PutObject", "sns:Publish"}:
        out.append(f"the forwarder may do more than put entries and publish alerts: {sorted(actions)}")
    if "aws_iam_access_key" in text:
        out.append("an access key would put the forwarder's secret in the Terraform state")
    regions = re.search(r"contains\(\[([^\]]*)\], var\.region\)", text + open(TF.parent / "variables.tf").read())
    if not regions or any(not r.strip().strip('"').startswith("eu-") for r in regions.group(1).split(",")):
        out.append("the region is not limited to the EU")
    return out


class AwsConfig(unittest.TestCase):
    # @verifies REQ-SW03-42#g
    def test_the_terraform_keeps_the_policys_settings(self):
        self.assertEqual(tf_problems(TF.read_text()), [])

    # @verifies REQ-SW03-42#g
    def test_a_weakened_copy_is_caught(self):
        text = TF.read_text()
        for broken in (text.replace('mode  = "COMPLIANCE"', 'mode  = "GOVERNANCE"', 1),
                       text.replace('mfa_configuration = "ON"', 'mfa_configuration = "OPTIONAL"'),
                       text.replace('Action   = "s3:PutObject"', 'Action   = ["s3:PutObject", "s3:DeleteObject"]'),
                       re.sub(r"heartbeat_seconds\s*=\s*300", "heartbeat_seconds = 3600", text)):
            self.assertTrue(tf_problems(broken))

    # @verifies REQ-SW03-42#b
    def test_the_forwarders_clickhouse_user_reads_only_the_query_log(self):
        user = ET.parse(INFRA / "clickhouse" / "np-readlog-user.xml").getroot().find("users/np_readlog")
        grants = [q.text.strip() for q in user.findall("grants/query")]
        self.assertEqual(len(grants), 1)
        self.assertRegex(grants[0], r"^GRANT SELECT\([a-z_, ]+\) ON system\.query_log$")
        self.assertEqual(user.find("password").get("from_env"), "READLOG_CLICKHOUSE_PASSWORD")
        self.assertEqual(user.find("networks/host").text, "read-log-forwarder")
        columns = {c.strip() for c in re.search(r"\((.*)\)", grants[0]).group(1).split(",")}
        used = set(re.findall(r"\b(user|event_time_microseconds|tables|result_rows|normalized_query_hash|exception_code|"
                              r"initial_address|query|type)\b", fwd.QUERY_LOG_SQL))
        self.assertEqual(used - columns, set(), "the forwarder reads a column its user may not")


# ── (h) The wiring into the stack ────────────────────────────────────────────────────────────────────────────────────────────

COMPOSE = INFRA / "docker-compose.neurone.yml"
CADDYFILE = INFRA / "caddy" / "Caddyfile"
_spec = importlib.util.spec_from_file_location("test_posthog_infra", ROOT / "ci" / "test_posthog_infra.py")
infra_gate = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(infra_gate)


def service_block(compose: str, name: str) -> str:
    found = re.search(rf"^( +){re.escape(name)}:\n(.*?)(?=^\1\S|^\S|\Z)", compose, re.M | re.S)
    return found.group(2) if found else ""


def wiring_problems(compose: str) -> list:
    """(h) on docker-compose.neurone.yml's text: the four services run what they must, with the logs that would keep raw paths or
    addresses turned off, and the forwarder sees the files A10 and A11 are read from."""
    out = []
    want = {"page-recorder": "/app/page_recorder.py", "read-log-forwarder": "/app/read_log_forwarder.py",
            "drift-check": "/app/drift_check.py"}
    for name, script in want.items():
        if script not in service_block(compose, name):
            out.append(f"{name} does not run {script}")
    o2p = service_block(compose, "oauth2-proxy")
    for flag in ("--request-logging=false", "--auth-logging=false", "--set-xauthrequest=true", "--cookie-secure=true"):
        if not re.search(rf"^\s*- {re.escape(flag)}\s*$", o2p, re.M):
            out.append(f"oauth2-proxy does not run with {flag}")
    fwd_block = service_block(compose, "read-log-forwarder")
    if "--require-hashes" not in fwd_block:
        out.append("the forwarder installs its dependency without checking hashes")
    for var in ("ERASE_METRICS_PATH", "DRIFT_RESULTS_PATH", "APPROVED_PATH", "POSTHOG_APP_HOSTS", "POSTHOG_CLICKHOUSE_USERS"):
        if not re.search(rf"^\s+{var}:\s*\S", fwd_block, re.M):
            out.append(f"the forwarder is not given {var}")
    metrics = re.search(r"^\s+ERASE_METRICS_PATH:\s*(\S+)", service_block(compose, "erase-relay"), re.M)
    if not metrics or metrics.group(1) not in fwd_block:
        out.append("the erasure relay does not write its counters where the forwarder reads them (A11)")
    if "READLOG_CLICKHOUSE_PASSWORD:" not in service_block(compose, "clickhouse"):
        out.append("ClickHouse is not given np_readlog's password")
    return out


class Wiring(unittest.TestCase):
    # @verifies REQ-SW03-42#h
    def test_every_posthog_page_passes_the_recorder_first(self):
        caddy = CADDYFILE.read_text()
        self.assertEqual(infra_gate.caddy_route_problems(caddy), [])
        self.assertEqual(infra_gate.caddy_problems(caddy), [])
        unrecorded = re.sub(r"    forward_auth page-recorder:4190 \{.*?\n    \}\n", "", caddy, count=1, flags=re.S)
        self.assertTrue(any("page recorder" in p for p in infra_gate.caddy_route_problems(unrecorded)))

    # @verifies REQ-SW03-42#h
    def test_the_stack_runs_the_read_log_services(self):
        compose = COMPOSE.read_text()
        self.assertEqual(wiring_problems(compose), [])
        for broken in (compose.replace("- --request-logging=false", "- --request-logging=true"),
                       compose.replace("--require-hashes ", ""),
                       compose.replace("ERASE_METRICS_PATH: /var/lib/np-erase-metrics/counters.json", "ERASE_METRICS_PATH: /tmp/x", 1)):
            self.assertTrue(wiring_problems(broken))

    # @verifies REQ-SW03-42#h
    def test_only_the_sign_in_and_the_forwarder_of_the_read_log_reach_outside(self):
        plan = infra_gate.NETWORK_PLAN
        out = {name for name, nets in plan.items() if infra_gate.EXTERNAL in nets}
        self.assertEqual(out, {infra_gate.PROXY, "oauth2-proxy", "read-log-forwarder"})
        # Neither service that reaches outside is where PostHog's passwordless `default` user is admitted.
        for name in ("oauth2-proxy", "read-log-forwarder"):
            self.assertNotIn(infra_gate.INTERNAL, plan[name], name)
        self.assertNotIn("page-recorder", out)
        self.assertNotIn("drift-check", plan)  # so analytics-internal only


SUITES = (Recorder, Forwarder, RelayCounters, Drift, AwsConfig, Wiring)


def run_suite() -> int:
    suite = unittest.TestSuite([unittest.defaultTestLoader.loadTestsFromTestCase(s) for s in SUITES])
    return 0 if unittest.TextTestRunner(stream=io.StringIO()).run(suite).wasSuccessful() else 1


def self_test() -> int:
    problems = []
    if run_suite() != 0:
        problems.append("the suite is not green on the real tree")

    def mutant(label, module, attr, value):
        real = getattr(module, attr)
        setattr(module, attr, value)
        try:
            if run_suite() == 0:
                problems.append(f"mutant ({label}) was not caught")
        finally:
            setattr(module, attr, real)

    class LenientSpool(rec.Spool):
        def append(self, entry):
            try:
                super().append(entry)
            except rec.SpoolError:
                pass
    mutant("the recorder allows a read it could not record", rec, "Spool", LenientSpool)
    real_cycle = fwd.cycle

    def advancing_cycle(cfg, state, s3, sns, query_log, now=None, getaddrinfo=None):
        state["seq"] += 1000
        fwd.save_state(cfg["state_path"], state)
        state["seq"] -= 1000
        return real_cycle(cfg, state, s3, sns, query_log, now=now, getaddrinfo=getaddrinfo or fwd.socket.getaddrinfo)
    mutant("the forwarder advances before the upload", fwd, "cycle", advancing_cycle)
    mutant("no heartbeat", rl, "HEARTBEAT_SECONDS", 10 ** 9)
    mutant("no CEO copy", fwd, "publish", lambda sns, topics, alerts: [sns.publish(TopicArn=topics["immediate" if a["routing"] ==
                                                                        "immediate" else "week"], Subject=fwd.alert_message(a)[0],
                                                                        Message=fwd.alert_message(a)[1]) for a in alerts] and [])
    mutant("a restart is not raised", fwd, "erasure_alerts",
           lambda state, m: rl.erasure_alerts(state.get("relay", {}).get("failed", 0), m["failed"]) if (state.update(relay={"failed": m["failed"]}) or True) else [])

    def crash_is_success(env, runner=subprocess.run):
        return {name: 0 for name in drift.commands(env)}
    mutant("a crashed drift check counts as success", drift, "run_checks", crash_is_success)
    TF_broken = TF.read_text().replace('mode  = "COMPLIANCE"', 'mode  = "GOVERNANCE"')
    if not tf_problems(TF_broken):
        problems.append("Terraform in governance mode was not caught")
    if not wiring_problems(COMPOSE.read_text().replace("- --auth-logging=false", "")):
        problems.append("oauth2-proxy with its auth log on was not caught")
    for p in problems:
        print("FAIL self-test: " + p, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if problems else "PASS — the suite goes red on each broken copy"))
    return 1 if problems else 0


if __name__ == "__main__":
    if "--self-test" in sys.argv[1:]:
        sys.exit(self_test())
    count = sum(unittest.defaultTestLoader.loadTestsFromTestCase(s).countTestCases() for s in SUITES)
    print(f"scanned: {count} read-log pipeline cases")
    suite = unittest.TestSuite([unittest.defaultTestLoader.loadTestsFromTestCase(s) for s in SUITES])
    sys.exit(0 if unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful() else 1)

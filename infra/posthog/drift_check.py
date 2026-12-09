#!/usr/bin/env python3
"""Run the analytics stack's privacy-drift checks and write their exit codes for the read-log forwarder (alert A10;
NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47; REQ-SW03-42 (f)).

It runs `apply_project_settings.py --check` and `apply_event_retention.py --check`, which change nothing, and writes
{"at": <UTC time>, "results": {<script>: <exit code>}} to DRIFT_RESULTS_PATH (temporary file, then rename). The forwarder raises
A10 for any code that is not 0 (2, unreadable, counts as drift), and when no new results have arrived for 7 days.

It runs once a day (read_log.A10_CHECK_INTERVAL_SECONDS; the daily figure is UC-222): docker-compose.neurone.yml's drift-check
service runs it, then sleeps a day. It needs what the two scripts need, from the environment: POSTHOG_URL and POSTHOG_PROJECT_ID with
POSTHOG_PERSONAL_API_KEY for the first; CLICKHOUSE_URL with RETENTION_CLICKHOUSE_PASSWORD (the np_retention user) and
EVENT_RETENTION_DAYS for the second. A script that cannot be started, or that runs past its time limit, is recorded as exit 2.
The scripts' own output is not copied anywhere: only the codes leave this process.
"""
import json
import os
import subprocess
import sys
from datetime import datetime, timezone

HERE = os.path.dirname(os.path.abspath(__file__))
TIMEOUT_SECONDS = 300


def commands(env):
    return {
        "apply_project_settings.py": [sys.executable, os.path.join(HERE, "apply_project_settings.py"),
                                      "--host", env.get("POSTHOG_URL", ""), "--project-id", env.get("POSTHOG_PROJECT_ID", ""),
                                      "--check"],
        "apply_event_retention.py": [sys.executable, os.path.join(HERE, "apply_event_retention.py"),
                                     "--url", env.get("CLICKHOUSE_URL", "http://clickhouse:8123"), "--check"],
    }


def run_checks(env, runner=subprocess.run):
    results = {}
    for name, argv in commands(env).items():
        try:
            done = runner(argv, env=dict(env), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=TIMEOUT_SECONDS)
            results[name] = done.returncode
        except (OSError, subprocess.TimeoutExpired):
            results[name] = 2
    return results


def write_results(path, results, now=None):
    now = now or datetime.now(timezone.utc)
    record = {"at": now.strftime("%Y-%m-%dT%H:%M:%SZ"), "results": results}
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(record, f, sort_keys=True)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)
    return record


def main(argv) -> int:
    path = os.environ.get("DRIFT_RESULTS_PATH")
    if not path:
        print("DRIFT_RESULTS_PATH is not set", file=sys.stderr)
        return 2
    record = write_results(path, run_checks(os.environ))
    return 0 if all(code == 0 for code in record["results"].values()) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

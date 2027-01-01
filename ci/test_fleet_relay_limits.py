#!/usr/bin/env python3
"""The reference relay's two per-address limits refuse calls, each on its own route and nowhere else, run by the plugin the
relay is built with (NP-INFRA-001 §3.3b, §3.3f; REQ-CONSENT-42 (h); the principal, 2026-12-12).

ci/test_fleet_relay_config.py reads the Caddyfile; only the running plugin shows that the limits work. This runs the image built
from infra/fleet/relay/Dockerfile (RELAY_IMAGE, default neurone-relay:ci) and fails if any of these no longer holds:

  L1  the relay does not start with any limit's figure unset (`caddy validate` refuses the Caddyfile), and does with all set;
  L2  with each limit set to one call an hour, a second call from one address on /portal/supersede is refused 429, and so is a
      second on /portal/subscribe;
  L3  the limits are apart: the first call on /portal/subscribe is passed on after /portal/supersede has refused one;
  L4  nothing else is limited: /portal and /relay pass every call on.

The relay runs on plain HTTP on a loopback port with both upstreams at a closed port, so the relay answers a call it passes on
502 itself and a call it refuses 429. The figures are this test's, chosen so the second call is refused; they are not limits,
which are the relay operator's (NP-INFRA-001 §3.3f).

`--self-test` runs the same checks in the same image against copies of the real Caddyfile broken in one way each, and fails
unless each check goes red. Needs docker. Run: RELAY_IMAGE=<image> python3 ci/test_fleet_relay_limits.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_fleet_relay_limits.py --self-test
CI-Self-Test-Reads-Tree: each mutant is the real reference Caddyfile with one limit removed, moved or written in, run in the real relay image, so the file and the plugin are the base the mutants run on
CI-Scan-Probe: external — needs docker and the relay image built from infra/fleet/relay
CI-Scans: the reference relay's two per-address limits, running in the relay image: unset figures refuse to start, a second call refused on each limited route, the limits apart, no other route limited (L1-L4)
CI-Scan-Paths: infra/fleet/relay/Caddyfile infra/fleet/relay/Dockerfile
"""
# @verifies-file REQ-CONSENT-42#h
import http.client
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
CADDYFILE = ROOT / "infra" / "fleet" / "relay" / "Caddyfile"
IMAGE = os.environ.get("RELAY_IMAGE", "neurone-relay:ci")
# Nothing listens on port 9 inside the container, so a call the relay passes on is answered 502 by the relay itself.
CLOSED = "http://127.0.0.1:9"
BASE = {"RELAY_HOST": ":8080", "GATEWAY_UPSTREAM": CLOSED, "PORTAL_UPSTREAM": CLOSED}
# This test's figures, chosen so that the second call on a limited route is refused. Not limits (see the module's note).
FIGURES = {
    "SUPERSEDE_LIMIT_EVENTS": "1", "SUPERSEDE_LIMIT_WINDOW": "1h",
    "SUBSCRIBE_LIMIT_EVENTS": "1", "SUBSCRIBE_LIMIT_WINDOW": "1h",
}


def docker(*args, check=True):
    return subprocess.run(["docker", *args], capture_output=True, text=True, check=check, timeout=180)


def env_args(env):
    return [a for k, v in env.items() for a in ("-e", f"{k}={v}")]


def mount(caddyfile):
    return ["-v", f"{caddyfile}:/etc/caddy/Caddyfile:ro"] if caddyfile else []


def validates(env, caddyfile):
    """Whether `caddy validate` in the image accepts its Caddyfile (or `caddyfile`, mounted over it) with `env`."""
    r = docker("run", "--rm", "--pull=never", *env_args(env), *mount(caddyfile), IMAGE,
               "caddy", "validate", "--config", "/etc/caddy/Caddyfile", "--adapter", "caddyfile", check=False)
    return r.returncode == 0


class Relay:
    """The relay image running on a loopback port, every figure set, with its own Caddyfile or `caddyfile` over it."""

    def __init__(self, caddyfile):
        self.caddyfile = caddyfile

    def __enter__(self):
        self.id = docker("run", "-d", "--pull=never", "-p", "127.0.0.1::8080", *env_args({**BASE, **FIGURES}),
                         *mount(self.caddyfile), IMAGE).stdout.strip()
        try:
            self.port = int(docker("port", self.id, "8080/tcp").stdout.split()[0].rsplit(":", 1)[1])
            deadline = time.time() + 30
            while True:
                try:
                    if self.call("GET", "/") == 404:
                        return self
                except OSError:
                    pass
                if time.time() > deadline:
                    raise RuntimeError("the relay did not answer within 30 s: " + docker("logs", self.id, check=False).stderr[-1500:])
                time.sleep(0.5)
        except BaseException:
            docker("rm", "-f", self.id, check=False)
            raise

    def __exit__(self, *exc):
        docker("rm", "-f", self.id, check=False)

    def call(self, method, path):
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        try:
            if method == "POST":
                c.request("POST", path, body=b"x", headers={"Content-Type": "message/ohttp-req"})
            else:
                c.request(method, path)
            r = c.getresponse()
            r.read()
            return r.status
        finally:
            c.close()


def problems(caddyfile=None):
    out = []
    for var in FIGURES:
        if validates({**BASE, **{k: v for k, v in FIGURES.items() if k != var}}, caddyfile):
            out.append(f"L1 the relay accepts its Caddyfile with {var} unset")
    if not validates({**BASE, **FIGURES}, caddyfile):
        out.append("L1 the relay refuses its Caddyfile with every figure set")
        return out
    with Relay(caddyfile) as relay:
        supersede = [relay.call("POST", "/portal/supersede") for _ in range(2)]
        subscribe = [relay.call("POST", "/portal/subscribe") for _ in range(2)]
        for path, (first, second) in (("/portal/supersede", supersede), ("/portal/subscribe", subscribe)):
            if second != 429:
                out.append(f"L2 a second call on {path} was answered {second}, not refused 429")
        if subscribe[0] == 429:
            out.append("L3 the first call on /portal/subscribe was refused after /portal/supersede refused one: the limits are not apart")
        if supersede[0] == 429:
            out.append("L2 the first call on /portal/supersede was refused")
        for path in ("/portal", "/relay"):
            answers = [relay.call("POST", path) for _ in range(3)]
            if 429 in answers:
                out.append(f"L4 {path} is limited: three calls were answered {answers}")
    return out


def test_the_relay_limits_hold():
    """L1-L4 on the real image and file, as a unit the requirement trace can count."""
    assert problems() == []


# A limit on the general delivery route, written as the real limits are; the mutant that puts it there must be caught by L4.
GENERAL_LIMIT = ("\t\trate_limit {\n\t\t\tzone portal_general {\n\t\t\t\tkey {remote_host}\n\t\t\t\tevents 1\n\t\t\t\twindow 1h\n"
                 "\t\t\t}\n\t\t\tdisable_metrics\n\t\t}\n")
# One limit counting both limited routes together, before every route; the mutant that uses it in place of the two must be
# caught by L3.
SHARED_LIMIT = ("\trate_limit {\n\t\tzone portal_both {\n\t\t\tmatch {\n\t\t\t\tpath /portal/supersede /portal/subscribe\n\t\t\t}\n"
                "\t\t\tkey {remote_host}\n\t\t\tevents 1\n\t\t\twindow 1h\n\t\t}\n\t\tdisable_metrics\n\t}\n")
ROUTE_LIMIT = re.compile(r"\t\trate_limit \{\n.*?\n\t\t\}\n", re.S)


def self_test(text):
    failures = []

    def expect(label, broken, tag):
        if broken == text:
            failures.append(f"self-test: '{label}' changed nothing in the Caddyfile")
            return
        with tempfile.TemporaryDirectory() as d:
            f = pathlib.Path(d) / "Caddyfile"
            f.write_text(broken)
            f.chmod(0o644)
            got = problems(f)
        if not any(p.startswith(tag) for p in got):
            failures.append(f"self-test: '{label}' did not raise {tag} (got {got})")

    expect("no limits", ROUTE_LIMIT.sub("", text), "L2")
    expect("a limit's figure written in", text.replace("events {$SUPERSEDE_LIMIT_EVENTS}", "events 1"), "L1")
    expect("one limit for both routes",
           ROUTE_LIMIT.sub("", text).replace("\t@relay {", SHARED_LIMIT + "\t@relay {", 1), "L3")
    expect("the general delivery route limited",
           text.replace("\t\trewrite * /gateway\n\t\treverse_proxy {$PORTAL_UPSTREAM}",
                        GENERAL_LIMIT + "\t\trewrite * /gateway\n\t\treverse_proxy {$PORTAL_UPSTREAM}"), "L4")
    for f in failures:
        print("FAIL " + f, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if failures else "PASS — each check goes red on a relay broken in its way"))
    return 1 if failures else 0


if __name__ == "__main__":
    if "--self-test" in sys.argv[1:]:
        sys.exit(self_test(CADDYFILE.read_text()))
    found = problems()
    for p in found:
        print("FAIL " + p, file=sys.stderr)
    print(f"scanned: 1 image ({IMAGE}), running infra/fleet/relay/Caddyfile")
    print("fleet relay limits: " + (f"{len(found)} problem(s)" if found else "L1-L4 hold"))
    sys.exit(1 if found else 0)

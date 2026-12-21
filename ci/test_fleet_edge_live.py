#!/usr/bin/env python3
"""The fleet ingest edge, running, keeps no source address and no device token in any log, hands the ingest no address, and
admits only a gateway (NP-INFRA-001 §3.3a, §3.3b; REQ-SHDR-06 (a)-(c); REQ-SHDR-07 (j); OI-FLEET-01 (e), (f)).

ci/test_fleet_ingest_config.py reads the Caddyfile. Only Caddy running it shows what the edge really logs and forwards, and only
a deployment's own edge shows that the deployment is the reference (OI-FLEET-01 (e)). So this sends the edge what the gateway
sends, with a probe device token and a probe address in every header a proxy can carry one in, and fails if any of these no
longer holds:

  E1  only a gateway gets in: a client with no certificate, one whose certificate another CA issued, and one that offers no
      TLS above 1.2 are each refused at the handshake, and the gateway's own certificate is admitted;
  E2  the ingest gets the request with the device token and with no header that can carry the client's address, and the probe
      address appears nowhere in what it gets (the reference run only: a deployment's ingest is not watched);
  E3  an upload leaves no access-log line, while a request to another path leaves one (OI-FLEET-01 (f), the user 2026-12-21);
      the access log holds neither the token, nor the probe address, nor the client's address, and no line of it carries
      the client's address or port or any request header as a field;
  E4  the runtime log records the error of an upload the ingest did not answer, and holds none of them either;
  E5  a path other than POST /v1/shdr is answered 404 and never reaches the ingest;
  E6  the edge does not start with no log retention set: the retention is the operator's, and the file holds no default
      (the reference run only).

Two ways to run it:

  python3 ci/test_fleet_edge_live.py [--self-test]
      The reference: `infra/fleet/Caddyfile` in CADDY_IMAGE (default caddy:2.8-alpine, the image CI validates the file with),
      with throwaway certificates made here, and a stand-in ingest on this host that records what it is sent. E4 stops the
      stand-in, so the second request fails at the edge. `--self-test` runs the same checks against copies of the real file
      broken in one way each, and fails unless each check goes red. Needs docker and openssl.

  python3 ci/test_fleet_edge_live.py --deployed HOST:PORT --server-ca FILE --client-cert FILE --client-key FILE \\
      --log FILE [--log FILE ...] [--client-address ADDR ...]
      A deployment's own edge, run as root on the edge host by whoever deploys it (NP-MAN-OPS-001 §10.3). The client
      certificate is a gateway's; the logs are the edge's access and runtime logs; the client address is the one the edge
      sees this host connect from (every address of this host when not given). E1, E3 and E5 run against the deployment
      (E3 as: no line of any log read names the upload's path, and one names the other path's); E2 cannot (its ingest is not
      watched), E4 is not provoked (the ingest is not stopped) and E6 is the deployment's own configuration. The edge need not be Caddy:
      the probe is an ordinary client, and the logs are searched as text (a line in a JSON format is also checked field by
      field). The probe is posted to the real
      ingest under a random token that is on no live-token list, so the ingest refuses it and stores nothing (REQ-SHDR-16).

CI-Kind: gate
CI-Self-Test: python3 ci/test_fleet_edge_live.py --self-test
CI-Self-Test-Reads-Tree: each mutant is the real reference Caddyfile broken in one way, run in the real Caddy image, so the file and the image are the base the mutants run on
CI-Scan-Probe: external — needs docker and the Caddy image
CI-Scans: the reference fleet ingest edge, running: the handshake admits only a gateway, the ingest gets the token and no address, an upload leaves no access-log line, the access and runtime logs hold no token and no address, other paths answered 404, no retention default (E1-E6)
CI-Scan-Paths: infra/fleet/Caddyfile
"""
# @verifies-file REQ-SHDR-06#a,b,c REQ-SHDR-07#j
import argparse
import http.client
import http.server
import json
import os
import pathlib
import re
import secrets
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
CADDYFILE = ROOT / "infra" / "fleet" / "Caddyfile"
IMAGE = os.environ.get("CADDY_IMAGE", "caddy:2.8-alpine")
LOGS = ("/var/log/caddy/access.log", "/var/log/caddy/runtime.log")
# Every header a proxy can put the client's address in: the reference removes each by name (ci/test_fleet_ingest_config.py F3).
ADDRESS_HEADERS = (
    "X-Forwarded-For", "X-Real-IP", "Forwarded", "True-Client-IP", "CF-Connecting-IP", "X-Client-IP",
    "X-Cluster-Client-IP", "Fastly-Client-IP", "Via",
)
# Fields a log line must not carry: the connection's address and port, and the request headers (which hold the token).
ADDRESS_FIELDS = ("remote_ip", "remote_port", "client_ip", "headers")
# The probe address is in TEST-NET-3 (RFC 5737), so it is no real host's.
PROBE_ADDRESS = "203.0.113.77"


def run(*args, check=True, timeout=180):
    return subprocess.run(list(args), capture_output=True, text=True, check=check, timeout=timeout)


# ── Certificates ──────────────────────────────────────────────────────────────

def make_certs(d: pathlib.Path) -> dict:
    """A gateway CA and a gateway client certificate it issued, another CA and a client certificate it issued, and the edge's
    own self-signed certificate for localhost. Throwaway, one day."""
    def ca(name):
        run("openssl", "req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:P-256", "-nodes", "-days", "1",
            "-subj", f"/CN={name}", "-keyout", str(d / f"{name}.key"), "-out", str(d / f"{name}.crt"))

    def client(name, issuer):
        ext = d / f"{name}.ext"
        ext.write_text("extendedKeyUsage=clientAuth\nbasicConstraints=CA:FALSE\n")
        run("openssl", "req", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:P-256", "-nodes", "-subj", f"/CN={name}",
            "-keyout", str(d / f"{name}.key"), "-out", str(d / f"{name}.csr"))
        run("openssl", "x509", "-req", "-in", str(d / f"{name}.csr"), "-CA", str(d / f"{issuer}.crt"), "-CAkey",
            str(d / f"{issuer}.key"), "-CAcreateserial", "-days", "1", "-extfile", str(ext), "-out", str(d / f"{name}.crt"))

    ca("gateway-ca")
    ca("other-ca")
    client("gateway", "gateway-ca")
    client("stranger", "other-ca")
    run("openssl", "req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:P-256", "-nodes", "-days", "1",
        "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost", "-keyout", str(d / "edge.key"),
        "-out", str(d / "edge.crt"))
    for f in d.iterdir():
        f.chmod(0o644)
    return {k: str(d / v) for k, v in {
        "server_ca": "edge.crt", "gateway_cert": "gateway.crt", "gateway_key": "gateway.key",
        "stranger_cert": "stranger.crt", "stranger_key": "stranger.key"}.items()}


# ── The client side: what a gateway, and what a stranger, sends ───────────────

class Edge:
    """Where the edge listens and which CA its certificate chains to."""

    def __init__(self, host, port, server_ca):
        self.host, self.port, self.server_ca = host, port, server_ca

    def context(self, cert=None, key=None, max_tls12=False):
        c = ssl.create_default_context(cafile=self.server_ca)
        if cert:
            c.load_cert_chain(cert, key)
        if max_tls12:
            c.maximum_version = ssl.TLSVersion.TLSv1_2
        return c

    def call(self, ctx, method, path, body=b"", headers=None):
        """The status, or None when the TLS handshake or the request on it was refused."""
        conn = http.client.HTTPSConnection(self.host, self.port, context=ctx, timeout=15)
        try:
            conn.request(method, path, body=body, headers={"Host": "localhost", **(headers or {})})
            r = conn.getresponse()
            r.read()
            return r.status
        except (ssl.SSLError, ConnectionError, OSError):
            return None
        finally:
            conn.close()


def probe_headers(token):
    """What the gateway sends, plus the probe address in every header a proxy on the way could have added."""
    h = {"X-NP-Device-Token": token, "Content-Type": "application/octet-stream"}
    for name in ADDRESS_HEADERS:
        h[name] = f"for={PROBE_ADDRESS}" if name == "Forwarded" else PROBE_ADDRESS
    return h


def handshake_findings(edge, certs, stranger):
    """E1. `stranger` is a client certificate and key that no gateway CA issued."""
    out = []
    if edge.call(edge.context(), "GET", "/") is not None:
        out.append("E1 a client with no certificate was answered")
    if edge.call(edge.context(*stranger), "GET", "/") is not None:
        out.append("E1 a client whose certificate another CA issued was answered")
    if edge.call(edge.context(certs["gateway_cert"], certs["gateway_key"], max_tls12=True), "GET", "/") is not None:
        out.append("E1 a gateway offering no TLS above 1.2 was answered")
    if edge.call(edge.context(certs["gateway_cert"], certs["gateway_key"]), "GET", "/") is None:
        out.append("E1 the gateway's own certificate was refused")
    return out


def log_findings(name, text, token, client_addresses, want_line, forbid_line=None):
    """E3/E4 on one log's text. `want_line` is the positive control: a line this log must hold, or the check proves nothing.
    `forbid_line` is a line it must not hold (an upload's, in the access log)."""
    out = []
    if want_line and not re.search(want_line, text):
        out.append(f"{name} recorded nothing for the probe (expected a line matching {want_line!r}), so its silence proves nothing")
    if forbid_line:
        hit = next((l for l in text.splitlines() if re.search(forbid_line, l)), None)
        if hit is not None:
            out.append(f"{name} has a line for an upload: {hit[:200]}")
    if token in text:
        out.append(f"{name} holds the device token")
    if PROBE_ADDRESS in text:
        out.append(f"{name} holds the probe address from a forwarded header")
    for a in client_addresses:
        if a in text:
            out.append(f"{name} holds the client's address {a}")
    for line in text.splitlines():
        try:
            entry = json.loads(line)
        except ValueError:
            continue
        request = entry.get("request") if isinstance(entry, dict) else None
        found = [f for f in ADDRESS_FIELDS if isinstance(request, dict) and f in request]
        if found:
            out.append(f"{name} has a line carrying {', '.join(found)} as a field: {line[:200]}")
            break
    return out


# ── The reference: Caddy in docker, and a stand-in ingest on this host ────────

class Ingest:
    """A stand-in for the ingest service: answers 200 and records every request's path and headers."""

    def __init__(self):
        got = self.got = []

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_POST(self):
                self.rfile.read(int(self.headers.get("Content-Length") or 0))
                got.append((self.path, dict(self.headers.items())))
                self.send_response(200)
                self.send_header("Content-Length", "0")
                self.end_headers()

            do_GET = do_POST

            def log_message(self, *a):
                pass

        self.server = http.server.ThreadingHTTPServer(("0.0.0.0", 0), Handler)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def stop(self):
        self.server.shutdown()
        self.server.server_close()


class Reference:
    """`caddyfile` running in the Caddy image on a loopback port, with `certs`, its upstream the stand-in ingest on this host."""

    def __init__(self, caddyfile, certs, ingest_port):
        self.caddyfile, self.certs, self.ingest_port = caddyfile, certs, ingest_port

    def __enter__(self):
        tls = pathlib.Path(self.certs["server_ca"]).parent
        # The logs are a directory of this host's, and Caddy runs as this host's user, so the files it writes (mode 0600) can
        # be read here without root; `docker cp` cannot read a tmpfs.
        self.logs = pathlib.Path(tempfile.mkdtemp(prefix="np-edge-logs-"))
        env = {"FLEET_HOST": "localhost:8443", "FLEET_UPSTREAM": f"host.docker.internal:{self.ingest_port}",
               "FLEET_TLS_CERT": "/tls/edge.crt", "FLEET_TLS_KEY": "/tls/edge.key", "FLEET_CLIENT_CA": "/tls/gateway-ca.crt",
               "FLEET_LOG_KEEP": "72h"}
        self.id = run("docker", "run", "-d", "--pull=never", "-p", "127.0.0.1::8443", "--user", f"{os.getuid()}:{os.getgid()}",
                      "--add-host", "host.docker.internal:host-gateway", "--tmpfs", "/data", "--tmpfs", "/config",
                      "-v", f"{self.logs}:/var/log/caddy", *[a for k, v in env.items() for a in ("-e", f"{k}={v}")],
                      "-v", f"{tls}:/tls:ro", "-v", f"{self.caddyfile}:/etc/caddy/Caddyfile:ro", IMAGE,
                      "caddy", "run", "--config", "/etc/caddy/Caddyfile", "--adapter", "caddyfile").stdout.strip()
        try:
            port = None
            deadline = time.time() + 30
            while time.time() < deadline:
                state = run("docker", "inspect", "-f", "{{.State.Running}}", self.id).stdout.strip()
                if state != "true":
                    break
                mapped = run("docker", "port", self.id, "8443/tcp", check=False).stdout.split()
                if mapped:
                    port = int(mapped[0].rsplit(":", 1)[1])
                    edge = Edge("localhost", port, self.certs["server_ca"])
                    gw = edge.context(self.certs["gateway_cert"], self.certs["gateway_key"])
                    if edge.call(gw, "GET", "/ready-probe") is not None:
                        self.edge = edge
                        return self
                time.sleep(0.5)
            raise RuntimeError("the edge did not answer within 30 s: " + run("docker", "logs", self.id, check=False).stderr[-1000:]
                               + self.log(LOGS[1])[-2000:])
        except BaseException:
            run("docker", "rm", "-f", self.id, check=False)
            shutil.rmtree(self.logs, ignore_errors=True)
            raise

    def __exit__(self, *exc):
        run("docker", "rm", "-f", self.id, check=False)
        shutil.rmtree(self.logs, ignore_errors=True)

    def log(self, path):
        """A log file's text, from the directory mounted at /var/log/caddy."""
        f = self.logs / pathlib.Path(path).name
        return f.read_text(errors="replace") if f.exists() else ""

    def client_addresses(self):
        """The address the edge sees a client on this host connect from: the bridge's gateway."""
        net = json.loads(run("docker", "inspect", self.id).stdout)[0]["NetworkSettings"]
        return sorted({v["Gateway"] for v in net.get("Networks", {}).values() if v.get("Gateway")})


def reference_problems(caddyfile, certs):
    out = []
    ingest = Ingest()
    try:
        with Reference(caddyfile, certs, ingest.port) as ref:
            edge = ref.edge
            gw = edge.context(certs["gateway_cert"], certs["gateway_key"])
            out += handshake_findings(edge, certs, (certs["stranger_cert"], certs["stranger_key"]))

            # E2: what the ingest gets.
            token = secrets.token_hex(32)
            before = len(ingest.got)
            status = edge.call(gw, "POST", "/v1/shdr", body=b"probe", headers=probe_headers(token))
            got = [h for p, h in ingest.got[before:] if p == "/v1/shdr"]
            if status != 200 or not got:
                out.append(f"E2 the gateway's POST /v1/shdr did not reach the ingest (answered {status})")
            else:
                headers = {k.lower(): v for k, v in got[-1].items()}
                if headers.get("x-np-device-token") != token:
                    out.append("E2 the ingest did not get the device token (the positive control)")
                for name in ADDRESS_HEADERS:
                    if name.lower() in headers:
                        out.append(f"E2 the ingest was handed {name}: {headers[name.lower()]}")
                if any(PROBE_ADDRESS in v for v in headers.values()):
                    out.append("E2 the probe address reached the ingest")

            # E5: another path.
            before = len(ingest.got)
            other = edge.call(gw, "POST", "/v1/other", body=b"probe", headers=probe_headers(token))
            if other != 404 or len(ingest.got) != before:
                out.append(f"E5 POST /v1/other was answered {other} and reached the ingest {len(ingest.got) - before} time(s)")

            # E4: a request the ingest does not answer, so the edge logs an error.
            ingest.stop()
            failed = edge.call(gw, "POST", "/v1/shdr", body=b"probe", headers=probe_headers(token))
            if failed is None or failed < 500:
                out.append(f"E4 a request with the ingest down was answered {failed}, not an error, so no error was logged")
            time.sleep(1)
            addresses = ref.client_addresses()
            # The other path's line is the positive control; neither upload (E2's, which the ingest answered, nor E4's, which it
            # did not) may leave one.
            out += [f"E3 {p}" for p in log_findings("the access log", ref.log(LOGS[0]), token, addresses,
                                                    r'"uri":\s*"/v1/other"', r'"uri":\s*"/v1/shdr"')]
            out += [f"E4 {p}" for p in log_findings("the runtime log", ref.log(LOGS[1]), token, [], r'"level":\s*"error"')]
    finally:
        try:
            ingest.stop()
        except Exception:
            pass
    return out + retention_findings(caddyfile)


def retention_findings(caddyfile):
    """E6: Caddy refuses the file when FLEET_LOG_KEEP is unset, so no deployment runs on a retention it did not choose."""
    d = pathlib.Path(tempfile.mkdtemp(prefix="np-edge-nokeep-"))
    try:
        (d / "c.crt").write_text("")
        env = {"FLEET_HOST": "localhost:8443", "FLEET_UPSTREAM": "ingest:8080", "FLEET_TLS_CERT": "/c/c.crt",
               "FLEET_TLS_KEY": "/c/c.crt", "FLEET_CLIENT_CA": "/c/c.crt"}
        r = run("docker", "run", "--rm", "--pull=never", "--user", f"{os.getuid()}:{os.getgid()}", "--tmpfs", "/data",
                "--tmpfs", "/config", *[a for k, v in env.items() for a in ("-e", f"{k}={v}")], "-v", f"{d}:/c:ro",
                "-v", f"{caddyfile}:/etc/caddy/Caddyfile:ro", IMAGE, "caddy", "adapt", "--config", "/etc/caddy/Caddyfile",
                "--adapter", "caddyfile", check=False)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    if r.returncode == 0:
        return ["E6 the file adapts with no log retention set, so a deployment can run on a retention it did not choose"]
    if "roll_keep_for" not in r.stderr + r.stdout:
        return [f"E6 the file was refused for another reason, so the check proves nothing: {(r.stderr or r.stdout)[-300:]}"]
    return []


# ── A deployment's own edge ───────────────────────────────────────────────────

def deployed_problems(args):
    host, _, port = args.deployed.rpartition(":")
    edge = Edge(host, int(port), args.server_ca)
    certs = {"gateway_cert": args.client_cert, "gateway_key": args.client_key}
    sizes = {p: (os.path.getsize(p) if os.path.exists(p) else 0) for p in args.log}
    with tempfile.TemporaryDirectory() as d:
        dp = pathlib.Path(d)
        run("openssl", "req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:P-256", "-nodes", "-days", "1",
            "-subj", "/CN=not-a-gateway", "-addext", "extendedKeyUsage=clientAuth", "-keyout", str(dp / "s.key"),
            "-out", str(dp / "s.crt"))
        out = handshake_findings(edge, certs, (str(dp / "s.crt"), str(dp / "s.key")))
    gw = edge.context(args.client_cert, args.client_key)
    token = secrets.token_hex(32)
    status = edge.call(gw, "POST", "/v1/shdr", body=b"probe", headers=probe_headers(token))
    if status is None:
        out.append("E2 the probe could not be posted to the edge")
    other = edge.call(gw, "POST", "/v1/other", body=b"probe", headers=probe_headers(token))
    if other != 404:
        out.append(f"E5 POST /v1/other was answered {other}, not 404")
    time.sleep(1)
    text = ""
    for p in args.log:
        if not os.path.exists(p):
            continue  # a log the edge never wrote: the positive control below then fails
        with open(p, errors="replace") as f:
            f.seek(min(sizes[p], os.path.getsize(p)))
            text += f.read()
    # The address the edge sees this client connect from: given, or else every address of this host (behind NAT or a
    # container bridge it is neither, so give it; the field check below holds either way).
    seen = set(args.client_address) or {a[4][0] for a in socket.getaddrinfo(socket.gethostname(), None)} | {"127.0.0.1", "::1"}
    # Any server's access log names the path, whatever its format: the edge need not be Caddy (NP-INFRA-001 §3.4 item 2).
    out += [f"E3 {p}" for p in log_findings("the log text read", text, token, sorted(seen), r"/v1/other", r"/v1/shdr")]
    print(f"probe posted under token {token[:8]}…, answered {status} (a real ingest refuses a token on no live-token list and "
          "stores nothing)")
    return out


# ── The gate and its self-test ────────────────────────────────────────────────

def test_the_reference_edge_keeps_no_address_and_admits_only_a_gateway():
    """E1-E6 on the real file in the real image, as a unit the requirement trace can count."""
    with tempfile.TemporaryDirectory() as d:
        assert reference_problems(CADDYFILE, make_certs(pathlib.Path(d))) == []


def mutants(text):
    """Copies of the real Caddyfile, each broken in one way, and the check that must catch it."""
    site = text.index("{$FLEET_HOST} {")
    access = text.index("\tlog {", site)

    def once(old, new, start=0):
        i = text.index(old, start)
        return text[:i] + new + text[i + len(old):]

    return [
        ("E1", "client certificate not required", once("\t\tclient_auth {\n\t\t\tmode require_and_verify\n",
                                                        "\t\tclient_auth {\n\t\t\tmode request\n", site)),
        ("E1", "TLS 1.2 admitted", once("\t\tprotocols tls1.3\n", "\t\tprotocols tls1.2 tls1.3\n", site)),
        ("E2", "X-Forwarded-For handed on", once("\t\t\theader_up -X-Forwarded-For\n", "", site)),
        ("E2", "X-Real-IP handed on", once("\t\t\theader_up -X-Real-IP\n", "", site)),
        ("E3", "access log keeps the headers", once("\t\t\t\trequest>headers delete\n", "", access)),
        ("E3", "access log keeps the address", once("\t\t\t\trequest>remote_ip delete\n", "", access)),
        ("E4", "runtime log keeps the headers", once("\t\t\t\trequest>headers delete\n", "")),
        ("E4", "runtime log keeps the address", once("\t\t\t\trequest>remote_ip delete\n", "")),
        ("E3", "an upload logged", once("\t\tlog_skip\n", "", site)),
        ("E3", "every request skipped", once("\thandle {\n\t\trespond 404\n", "\thandle {\n\t\tlog_skip\n\t\trespond 404\n", site)),
        ("E5", "every path passed on", once("\thandle {\n\t\trespond 404\n\t}\n",
                                            "\thandle {\n\t\treverse_proxy {$FLEET_UPSTREAM}\n\t}\n", site)),
        ("E6", "a retention default", text.replace("roll_keep_for {$FLEET_LOG_KEEP}", "roll_keep_for {$FLEET_LOG_KEEP:72h}")),
    ]


def self_test():
    failures = 0
    text = CADDYFILE.read_text()
    with tempfile.TemporaryDirectory() as d:
        dp = pathlib.Path(d)
        (dp / "tls").mkdir()
        certs = make_certs(dp / "tls")
        clean = reference_problems(CADDYFILE, certs)
        if clean:
            print("FAIL  self-test: the real reference fails before any mutation:\n  " + "\n  ".join(clean))
            return 1
        print("PASS  self-test [the real reference]: no finding")
        for check, label, broken in mutants(text):
            if broken == text:
                print(f"FAIL  self-test [{check}: {label}]: the mutation changed nothing")
                failures += 1
                continue
            f = dp / f"Caddyfile.{check}.{len(label)}"
            f.write_text(broken)
            f.chmod(0o644)
            found = reference_problems(f, certs)
            caught = [p for p in found if p.startswith(check)]
            if caught:
                print(f"PASS  self-test [{check}: {label}] caught: {caught[0]}")
            else:
                print(f"FAIL  self-test [{check}: {label}]: not caught; found: {found or 'nothing'}")
                failures += 1
        # The deployed mode, against the same running edges, as a deployment would run it: it must pass the real reference and
        # catch each break it can see from outside (E1, E3, E5).
        for check, label, broken in [("clean", "the real reference", text)] + [m for m in mutants(text) if m[0] in ("E1", "E3", "E5")]:
            f = dp / "Caddyfile.deployed"
            f.write_text(broken)
            f.chmod(0o644)
            ingest = Ingest()
            try:
                with Reference(f, certs, ingest.port) as ref:
                    found = deployed_problems(argparse.Namespace(
                        deployed=f"localhost:{ref.edge.port}", server_ca=certs["server_ca"], client_cert=certs["gateway_cert"],
                        client_key=certs["gateway_key"], log=[str(ref.logs / pathlib.Path(p).name) for p in LOGS],
                        client_address=ref.client_addresses()))
            finally:
                ingest.stop()
            ok = not found if check == "clean" else any(p.startswith(check) for p in found)
            print(f"{'PASS' if ok else 'FAIL'}  self-test [--deployed, {check}: {label}]: {found[0] if found else 'no finding'}")
            failures += 0 if ok else 1
    return failures


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--deployed", metavar="HOST:PORT")
    ap.add_argument("--server-ca")
    ap.add_argument("--client-cert")
    ap.add_argument("--client-key")
    ap.add_argument("--log", action="append", default=[])
    ap.add_argument("--client-address", action="append", default=[])
    args = ap.parse_args()
    if args.deployed:
        missing = [n for n in ("server_ca", "client_cert", "client_key") if not getattr(args, n)] + ([] if args.log else ["log"])
        if missing:
            ap.error("--deployed needs " + ", ".join("--" + m.replace("_", "-") for m in missing))
        found = deployed_problems(args)
        for p in found:
            print(f"FAIL  {p}")
        print(f"\nDeployed fleet ingest edge (E1, E3, E5): {'PASS' if not found else 'FAIL'}")
        return 1 if found else 0
    if args.self_test:
        failures = self_test()
        print(f"\nFleet ingest edge, live, self-test: {'PASS' if failures == 0 else f'{failures} FAIL'}")
        return 1 if failures else 0
    with tempfile.TemporaryDirectory() as d:
        found = reference_problems(CADDYFILE, make_certs(pathlib.Path(d)))
    for p in found:
        print(f"FAIL  {p}")
    print(f"\nFleet ingest edge, live (E1-E6): {'PASS' if not found else 'FAIL'}")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())

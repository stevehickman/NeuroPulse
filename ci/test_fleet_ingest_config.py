#!/usr/bin/env python3
"""The SHDR fleet ingest edge keeps no source address and no device token in any log (NP-INFRA-001 §3.3a; privacy review Finding 6).

`infra/fleet/Caddyfile` is the reference edge for `POST /v1/shdr`. This test reads it and fails if any of these no longer holds:

  F1  every `log` block (the named access log and the default/runtime logger) writes through a `filter` format, so no log line is
      unfiltered;
  F2  each of those filters deletes the client's address (request>remote_ip, request>client_ip, request>remote_port) and the
      whole request-header map (request>headers), which holds the device token and every header a proxy on the way may put
      the address in. Deleting named headers is not enough: a header nobody listed would still be logged (OI-PRIV-51);
  F3  every reverse_proxy hands the upstream none of the headers that can carry the client's address (CLIENT_ADDRESS_HEADERS,
      each as `header_up -NAME`), and sets none of them to a value;
  F4  every log file is rolled by age (`roll_keep_for`) and by size (`roll_size`, in whole MiB), at most MAX_ROLL_MIB.
      `roll_keep_for` deletes rolled files only, and Caddy rolls the active file at 100 MiB unless told otherwise, so
      without a size the active file keeps every line far longer than the retention on a quiet edge (OI-FLEET-01 (f),
      privacy review of infra/ Finding I4). How long is the operator's choice (the user, 2026-12-21): the reference states
      no figure, only the parse-time {$FLEET_LOG_KEEP}, which Caddy refuses to run without; a deployment's own file
      (--caddyfile) may write its figure in;
  F5  the site address is a parse-time {$VAR} (a runtime {env.VAR} is refused by Caddy as a site address);
  F6  the site is mutual TLS 1.3: a `tls` block naming the edge's certificate and key, `protocols tls1.3` and nothing older,
      and `client_auth` with `mode require_and_verify` and a `trust_pool file` (the gateway CA), so the record and its token do
      not cross the internal network in the clear and only a gateway may post (OI-PRIV-49, REQ-SHDR-07 (j));
  F7  the ingest route (`handle @ingest`) carries `log_skip`, so an upload leaves no access-log line, and nothing else
      does, so every request to another path is still logged (OI-FLEET-01 (f), the user 2026-12-21; REQ-SHDR-06 (d)).

`--self-test` proves each check goes red on a copy broken in exactly that way. `--caddyfile PATH` checks a deployment's own
file instead of the reference (NP-MAN-OPS-001 §10.3). Run: python3 ci/test_fleet_ingest_config.py [--self-test | --caddyfile PATH]

CI-Kind: gate
CI-Self-Test: python3 ci/test_fleet_ingest_config.py --self-test
CI-Self-Test-Reads-Tree: each case copies the real reference Caddyfile and breaks the copy in one way, so the real file is the base the mutants are made from
CI-Scans: the fleet ingest reference Caddyfile, for the log filters, the upstream headers, the log retention, the site address, mutual TLS and the uploads left out of the access log (F1-F7)
CI-Scan-Paths: infra/fleet/Caddyfile
"""
# @verifies-file REQ-SHDR-06 REQ-SHDR-07#j
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CADDYFILE = ROOT / "infra" / "fleet" / "Caddyfile"

# The smallest size Caddy rolls a log at (it counts whole megabytes and rounds a fraction up), so the active file holds as little
# as Caddy allows. It bounds the file's size, not the age of its oldest line, which depends on traffic (UC-335).
MAX_ROLL_MIB = 1
MUST_DELETE = ("request>remote_ip", "request>remote_port", "request>client_ip", "request>headers")
# The request headers a proxy can carry the client's address in. Caddy forwards every header it does not set itself, so each is
# removed by name; the log side deletes the whole map instead, because a log can, and a forwarded request cannot do without headers.
CLIENT_ADDRESS_HEADERS = (
    "X-Forwarded-For", "X-Real-IP", "Forwarded", "True-Client-IP", "CF-Connecting-IP", "X-Client-IP",
    "X-Cluster-Client-IP", "Fastly-Client-IP", "Via",
)


def blocks(text, opener):
    """The bodies of every `opener { ... }` block (braces balanced), outermost match first."""
    out = []
    for m in re.finditer(opener, text, re.M):
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        out.append(text[m.end():i - 1])
    return out


def check(text, reference=True):
    """F1-F7 on a Caddyfile. `reference` is the repository's file, which leaves the retention to the operator."""
    problems = []
    code = "\n".join(line.split("#", 1)[0] for line in text.splitlines())  # comments do not count
    logs = blocks(code, r"^\s*log(?:\s+default)?\s*\{")
    if len(logs) < 2:
        problems.append(f"F1 expected the access log and the default logger, found {len(logs)} log block(s)")
    for n, body in enumerate(logs, 1):
        if not re.search(r"format\s+filter\s*\{", body):
            problems.append(f"F1 log block {n} does not write through a `filter` format")
            continue
        fields = " ".join(blocks(body, r"fields\s*\{"))
        for f in MUST_DELETE:
            if not re.search(re.escape(f) + r"\s+delete\b", fields):
                problems.append(f"F2 log block {n} does not delete {f}")
        if not blocks(body, r"output\s+file\s+\S+\s*\{") or "roll_keep_for" not in body:
            problems.append(f"F4 log block {n} has no `roll_keep_for` retention")
        keep = re.findall(r"roll_keep_for\s+(\S+)", body)
        if reference and any(k != "{$FLEET_LOG_KEEP}" for k in keep):
            problems.append(f"F4 log block {n} states its own retention ({', '.join(keep)}): in the reference it is the "
                            "operator's, the parse-time {$FLEET_LOG_KEEP}")
        sizes = re.findall(r"roll_size\s+(\S+)", body)
        if not blocks(body, r"output\s+file\s+\S+\s*\{") or not sizes:
            problems.append(f"F4 log block {n} has no `roll_size`: the active file keeps every line until Caddy's 100 MiB default")
        for size in sizes:
            m = re.fullmatch(r"(\d+)MiB", size)
            if not m:
                problems.append(f"F4 log block {n} states its roll size as {size}, not in whole MiB")
            elif not 1 <= int(m.group(1)) <= MAX_ROLL_MIB:
                problems.append(f"F4 log block {n} rolls at {size}, outside 1 to {MAX_ROLL_MIB} MiB (0 is Caddy's default, 100 MiB)")
    proxies = blocks(code, r"reverse_proxy\s+\S+\s*\{")
    if not proxies:
        problems.append("F3 no reverse_proxy block found to check")
    for n, body in enumerate(proxies, 1):
        for h in CLIENT_ADDRESS_HEADERS:
            if not re.search(rf"^\s*header_up\s+-{re.escape(h)}\s*$", body, re.M | re.I):
                problems.append(f"F3 reverse_proxy {n} does not remove {h} (header_up -{h})")
            if re.search(rf"^\s*header_up\s+{re.escape(h)}\s+\S", body, re.M | re.I):
                problems.append(f"F3 reverse_proxy {n} sets {h} to a value")
    if "{env." in text.split("\n\n")[-1] or re.search(r"^\{env\.", text, re.M):
        problems.append("F5 a site address uses the runtime {env.VAR} placeholder")
    if not re.search(r"^\{\$FLEET_HOST\}\s*\{", text, re.M):
        problems.append("F5 the site address is not the parse-time {$FLEET_HOST}")
    tls = blocks(code, r"^\s*tls\s+\S+\s+\S+\s*\{")
    if len(tls) != 1:
        problems.append(f"F6 expected one `tls <cert> <key> {{ ... }}` block, found {len(tls)}")
    for body in tls:
        if not re.search(r"^\s*protocols\s+tls1\.3\s*$", body, re.M):
            problems.append("F6 the tls block does not limit the protocols to `protocols tls1.3`")
        auth = blocks(body, r"client_auth\s*\{")
        if not auth:
            problems.append("F6 the tls block has no client_auth: any client may post")
        for a in auth:
            if not re.search(r"^\s*mode\s+require_and_verify\s*$", a, re.M):
                problems.append("F6 client_auth does not use `mode require_and_verify`")
            if not re.search(r"^\s*trust_pool\s+file\s+\S", a, re.M):
                problems.append("F6 client_auth names no `trust_pool file` (the gateway CA)")
    skips = re.findall(r"^\s*log_skip\b", code, re.M)
    ingest = blocks(code, r"^\s*handle\s+@ingest\s*\{")
    if not any(re.search(r"^\s*log_skip\s*$", b, re.M) for b in ingest):
        problems.append("F7 the ingest route has no `log_skip`: every upload leaves an access-log line with its time and size")
    if len(skips) > 1:
        problems.append(f"F7 `log_skip` appears {len(skips)} times: only the ingest route may skip the access log, so that "
                        "every other request is logged")
    return problems


def nth(text, old, new, n):
    """`text` with the n-th occurrence of `old` (from 1) replaced, so a mutant breaks one log block and not the other."""
    i = -1
    for _ in range(n):
        i = text.find(old, i + 1)
        if i < 0:
            return text
    return text[:i] + new + text[i + len(old):]


def self_test():
    good = CADDYFILE.read_text()
    mutants = {
        "F1": lambda t: t.replace("format filter {\n\t\t\twrap json", "format json {\n\t\t\twrap json", 1),
        "F2 address": lambda t: t.replace("request>remote_ip delete", "request>remote_ipX delete"),
        "F2 headers by name": lambda t: t.replace("request>headers delete",
                                                  "request>headers>X-Forwarded-For delete\n\t\t\t\trequest>headers>X-Np-Device-Token delete", 1),
        "F2 headers in a comment": lambda t: t.replace("request>headers delete", "# request>headers delete", 1),
        "F3": lambda t: t.replace("header_up -X-Real-IP", "header_up X-Real-IP {remote_host}"),
        "F3 Forwarded": lambda t: t.replace("\t\t\theader_up -Forwarded\n", ""),
        "F3 Via in a comment": lambda t: t.replace("header_up -Via", "# header_up -Via"),
        "F4 no age roll": lambda t: nth(t, "\t\t\troll_keep_for {$FLEET_LOG_KEEP}\n", "", 1),
        "F4 a figure in the reference": lambda t: nth(t, "roll_keep_for {$FLEET_LOG_KEEP}", "roll_keep_for 72h", 2),
        "F4 no size roll on the access log": lambda t: nth(t, "\t\t\troll_size 1MiB\n", "", 2),
        "F4 no size roll on the runtime log": lambda t: nth(t, "\t\t\troll_size 1MiB\n", "", 1),
        "F4 size roll in a comment": lambda t: nth(t, "roll_size 1MiB", "# roll_size 1MiB", 2),
        "F4 big": lambda t: nth(t, "roll_size 1MiB", "roll_size 100MiB", 1),
        "F4 zero is the default": lambda t: nth(t, "roll_size 1MiB", "roll_size 0MiB", 2),
        "F4 size unit": lambda t: nth(t, "roll_size 1MiB", "roll_size 1GiB", 1),
        "F5": lambda t: t.replace("{$FLEET_HOST} {", "{env.FLEET_HOST} {"),
        "F6 no tls": lambda t: re.sub(r"\ttls \{\$FLEET_TLS_CERT\}.*?\n\t\}\n", "", t, count=1, flags=re.S),
        "F6 tls1.2": lambda t: t.replace("protocols tls1.3", "protocols tls1.2 tls1.3"),
        "F6 no client_auth": lambda t: re.sub(r"\t\tclient_auth \{.*?\n\t\t\}\n", "", t, count=1, flags=re.S),
        "F6 optional client": lambda t: t.replace("mode require_and_verify", "mode verify_if_given"),
        "F6 no trust pool": lambda t: t.replace("trust_pool file {$FLEET_CLIENT_CA}", "# trust_pool file {$FLEET_CLIENT_CA}"),
        "F7 no log_skip": lambda t: t.replace("\t\tlog_skip\n", ""),
        "F7 log_skip in a comment": lambda t: t.replace("\t\tlog_skip\n", "\t\t# log_skip\n"),
        "F7 every request skipped": lambda t: t.replace("\thandle {\n\t\trespond 404", "\thandle {\n\t\tlog_skip\n\t\trespond 404"),
    }
    failures = []
    if check(good):
        failures.append("the real Caddyfile does not pass: " + "; ".join(check(good)))
    for name, mutate in mutants.items():
        broken = mutate(good)
        if broken == good:
            failures.append(f"mutant {name}: the mutation changed nothing (the test and the file have drifted)")
        elif not check(broken):
            failures.append(f"mutant {name}: the broken file still passes")
    return failures


def main(argv):
    if "--self-test" in argv:
        failures = self_test()
        for f in failures:
            print("FAIL " + f, file=sys.stderr)
        print("SELF-TEST " + ("FAIL" if failures else "PASS — each check goes red on an input broken in its way"))
        return 1 if failures else 0
    # A deployment that runs Caddy checks its own file the same way (NP-MAN-OPS-001 §10.3, OI-FLEET-01 (e)).
    path = pathlib.Path(argv[argv.index("--caddyfile") + 1]) if "--caddyfile" in argv else CADDYFILE
    problems = check(path.read_text(), reference=path == CADDYFILE)
    for p in problems:
        print("FAIL " + p, file=sys.stderr)
    print(f"scanned: 1 file ({path.relative_to(ROOT) if path.is_relative_to(ROOT) else path})")
    print("fleet ingest: " + (f"{len(problems)} problem(s)" if problems else "F1-F7 hold"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

#!/usr/bin/env python3
"""The warranty registry's edge keeps no client address and no request header in any log (NP-INFRA-001 §3.3e (1); REQ-WARR-17).

`infra/warranty/Caddyfile` is the reference edge in front of the registry service (`infra/warranty/registry`). This test reads
it and fails if any of these no longer holds:

  W1  every `log` block (the named access log and the default/runtime logger) writes through a `filter` format;
  W2  each of those filters deletes the client's address (request>remote_ip, request>client_ip, request>remote_port) and the
      whole request-header map (request>headers): a header nobody listed would otherwise be logged (OI-PRIV-51);
  W3  every reverse_proxy hands the upstream none of the headers that can carry the client's address (each as
      `header_up -NAME`), and sets none of them to a value;
  W4  every log file is rolled by age (`roll_keep_for`), for the operator's retention, `{$REGISTRY_LOG_KEEP}`, with no figure
      and no default written in (the retention is chosen and recorded for each deployment, OI-FLEET-01 (f), the user
      2026-12-21), and by size (`roll_size`, in whole MiB), at most MAX_ROLL_MIB: `roll_keep_for` deletes rolled files only,
      so without a size the active file keeps every line until Caddy's 100 MiB default (the fleet edge's F4);
  W5  the site address is the parse-time {$REGISTRY_HOST} (a runtime {env.VAR} is refused by Caddy as a site address);
  W6  the site is TLS 1.3 only: a `tls <cert> <key>` block with `protocols tls1.3` and nothing older;
  W7  only the registry's routes reach the service (one `path` matcher naming exactly REGISTRY_ROUTES, one reverse_proxy, in
      the handle that matcher selects), and every other request is answered 404;
  W8  a request the service leaves unanswered is not answered by the edge either: `handle_errors` holds `abort` and nothing
      that responds (REQ-WARR-15 (b));
  W9  a request to the registry's routes writes no access-log line: `log_skip` is in the handle the route matcher selects, and
      nowhere else, so every other request is still logged (OI-FLEET-01 (f), the user 2026-12-21).

`--self-test` proves each check goes red on a copy broken in exactly that way.
Run: python3 ci/test_warranty_registry_config.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_warranty_registry_config.py --self-test
CI-Self-Test-Reads-Tree: each case copies the real reference Caddyfile and breaks the copy in one way, so the real file is the base the mutants are made from
CI-Scans: the warranty registry reference Caddyfile, for the log filters, the upstream headers, the log retention, the site address, TLS 1.3, the routes, the unanswered request and no access-log line for the registry's routes (W1-W9)
CI-Scan-Paths: infra/warranty/Caddyfile
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CADDYFILE = ROOT / "infra" / "warranty" / "Caddyfile"

# The operator's retention: every roll_keep_for reads it, and the file holds no figure (OI-FLEET-01 (f)).
KEEP = "{$REGISTRY_LOG_KEEP}"
MAX_ROLL_MIB = 1  # the smallest size Caddy rolls a log at, as the fleet edge's check (UC-335)
MUST_DELETE = ("request>remote_ip", "request>remote_port", "request>client_ip", "request>headers")
CLIENT_ADDRESS_HEADERS = (
    "X-Forwarded-For", "X-Real-IP", "Forwarded", "True-Client-IP", "CF-Connecting-IP", "X-Client-IP",
    "X-Cluster-Client-IP", "Fastly-Client-IP", "Via",
)
# The service's routes (infra/warranty/registry/src/lib.rs); nothing else is passed to it.
REGISTRY_ROUTES = ("/v1/registrations", "/v1/registrations/end", "/v1/end-links", "/v1/end-links/follow")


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


def check(text):
    problems = []
    code = "\n".join(line.split("#", 1)[0] for line in text.splitlines())  # comments do not count
    logs = blocks(code, r"^\s*log(?:\s+default)?\s*\{")
    if len(logs) < 2:
        problems.append(f"W1 expected the access log and the default logger, found {len(logs)} log block(s)")
    for n, body in enumerate(logs, 1):
        if not re.search(r"format\s+filter\s*\{", body):
            problems.append(f"W1 log block {n} does not write through a `filter` format")
            continue
        fields = " ".join(blocks(body, r"fields\s*\{"))
        for f in MUST_DELETE:
            if not re.search(re.escape(f) + r"\s+delete\b", fields):
                problems.append(f"W2 log block {n} does not delete {f}")
        if not blocks(body, r"output\s+file\s+\S+\s*\{") or "roll_keep_for" not in body:
            problems.append(f"W4 log block {n} has no `roll_keep_for` retention")
        for keep in re.findall(r"roll_keep_for\s+(\S+)", body):
            if keep != KEEP:
                problems.append(f"W4 log block {n} keeps its files for {keep}, not the operator's retention {KEEP}")
        sizes = re.findall(r"roll_size\s+(\S+)", body)
        if not blocks(body, r"output\s+file\s+\S+\s*\{") or not sizes:
            problems.append(f"W4 log block {n} has no `roll_size`: the active file keeps every line until Caddy's 100 MiB default")
        for size in sizes:
            m = re.fullmatch(r"(\d+)MiB", size)
            if not m:
                problems.append(f"W4 log block {n} states its roll size as {size}, not in whole MiB")
            elif not 1 <= int(m.group(1)) <= MAX_ROLL_MIB:
                problems.append(f"W4 log block {n} rolls at {size}, outside 1 to {MAX_ROLL_MIB} MiB (0 is Caddy's default, 100 MiB)")
    proxies = blocks(code, r"reverse_proxy\s+\S+\s*\{")
    if len(proxies) != 1:
        problems.append(f"W7 expected one reverse_proxy, found {len(proxies)}")
    for n, body in enumerate(proxies, 1):
        for h in CLIENT_ADDRESS_HEADERS:
            if not re.search(rf"^\s*header_up\s+-{re.escape(h)}\s*$", body, re.M | re.I):
                problems.append(f"W3 reverse_proxy {n} does not remove {h} (header_up -{h})")
            if re.search(rf"^\s*header_up\s+{re.escape(h)}\s+\S", body, re.M | re.I):
                problems.append(f"W3 reverse_proxy {n} sets {h} to a value")
    if not re.search(r"^\{\$REGISTRY_HOST\}\s*\{", text, re.M):
        problems.append("W5 the site address is not the parse-time {$REGISTRY_HOST}")
    if re.search(r"^\{env\.", text, re.M):
        problems.append("W5 a site address uses the runtime {env.VAR} placeholder")
    tls = blocks(code, r"^\s*tls\s+\S+\s+\S+\s*\{")
    if len(tls) != 1:
        problems.append(f"W6 expected one `tls <cert> <key> {{ ... }}` block, found {len(tls)}")
    for body in tls:
        if not re.search(r"^\s*protocols\s+tls1\.3\s*$", body, re.M):
            problems.append("W6 the tls block does not limit the protocols to `protocols tls1.3`")
    matchers = re.findall(r"^\s*@(\w+)\s+path\s+(.+?)\s*$", code, re.M)
    if len(matchers) != 1:
        problems.append(f"W7 expected one `@name path ...` matcher, found {len(matchers)}")
    else:
        name, paths = matchers[0]
        if tuple(sorted(paths.split())) != tuple(sorted(REGISTRY_ROUTES)):
            problems.append(f"W7 the matcher names {paths.split()}, not exactly the registry's routes {list(REGISTRY_ROUTES)}")
        handled = blocks(code, rf"^\s*handle\s+@{name}\s*\{{")
        if len(handled) != 1 or not re.search(r"reverse_proxy\s", handled[0]):
            problems.append(f"W7 the reverse_proxy is not inside `handle @{name}`")
    others = blocks(code, r"^\s*handle\s*\{")
    if len(others) != 1 or not re.fullmatch(r"\s*respond\s+404\s*", others[0]):
        problems.append("W7 every other request is not answered `respond 404` by a bare `handle` block")
    errors = blocks(code, r"^\s*handle_errors\s*\{")
    if len(errors) != 1:
        problems.append(f"W8 expected one handle_errors block, found {len(errors)}")
    for body in errors:
        if not re.search(r"^\s*abort\s*$", body, re.M):
            problems.append("W8 handle_errors does not `abort`: an unanswered request would be answered by the edge")
        if re.search(r"\b(respond|error|redir|file_server|reverse_proxy)\b", body):
            problems.append("W8 handle_errors also answers the request")
    skips = re.findall(r"^\s*log_skip\s*$", code, re.M)
    routed = blocks(code, rf"^\s*handle\s+@{matchers[0][0]}\s*\{{") if len(matchers) == 1 else []
    if len(routed) != 1 or not re.search(r"^\s*log_skip\s*$", routed[0], re.M):
        problems.append("W9 the registry's routes are not skipped from the access log (`log_skip` in the handle the matcher selects)")
    if len(skips) != 1:
        problems.append(f"W9 `log_skip` appears {len(skips)} times: only the registry's routes are skipped, every other request is logged")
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
        "W1": lambda t: t.replace("format filter {\n\t\t\twrap json", "format json {\n\t\t\twrap json", 1),
        "W2 address": lambda t: t.replace("request>remote_ip delete", "request>remote_ipX delete"),
        "W2 headers by name": lambda t: t.replace("request>headers delete", "request>headers>X-Forwarded-For delete", 1),
        "W2 headers in a comment": lambda t: t.replace("\t\t\t\trequest>headers delete\n\t\t\t}\n\t\t}\n\t}\n}",
                                                       "\t\t\t\t# request>headers delete\n\t\t\t}\n\t\t}\n\t}\n}", 1),
        "W3": lambda t: t.replace("header_up -X-Real-IP", "header_up X-Real-IP {remote_host}"),
        "W3 Forwarded": lambda t: t.replace("\t\t\theader_up -Forwarded\n", ""),
        "W4 no age roll": lambda t: nth(t, "\t\t\troll_keep_for {$REGISTRY_LOG_KEEP}\n", "", 1),
        "W4 a figure": lambda t: nth(t, "roll_keep_for {$REGISTRY_LOG_KEEP}", "roll_keep_for 72h", 2),
        "W4 a default": lambda t: nth(t, "roll_keep_for {$REGISTRY_LOG_KEEP}", "roll_keep_for {$REGISTRY_LOG_KEEP:72h}", 1),
        "W4 no size roll on the access log": lambda t: nth(t, "\t\t\troll_size 1MiB\n", "", 2),
        "W4 no size roll on the runtime log": lambda t: nth(t, "\t\t\troll_size 1MiB\n", "", 1),
        "W4 size roll in a comment": lambda t: nth(t, "roll_size 1MiB", "# roll_size 1MiB", 2),
        "W4 big": lambda t: nth(t, "roll_size 1MiB", "roll_size 100MiB", 1),
        "W4 zero is the default": lambda t: nth(t, "roll_size 1MiB", "roll_size 0MiB", 2),
        "W4 size unit": lambda t: nth(t, "roll_size 1MiB", "roll_size 1GiB", 1),
        "W5": lambda t: t.replace("{$REGISTRY_HOST} {", "{env.REGISTRY_HOST} {"),
        "W6 no tls": lambda t: re.sub(r"\ttls \{\$REGISTRY_TLS_CERT\}.*?\n\t\}\n", "", t, count=1, flags=re.S),
        "W6 tls1.2": lambda t: t.replace("protocols tls1.3", "protocols tls1.2 tls1.3"),
        "W7 extra route": lambda t: t.replace("/v1/end-links/follow\n", "/v1/end-links/follow /v1/registrations/lookup\n", 1),
        "W7 wildcard": lambda t: t.replace("@registry path /v1/registrations /v1/registrations/end /v1/end-links /v1/end-links/follow",
                                           "@registry path /v1/*"),
        "W7 no 404": lambda t: t.replace("\thandle {\n\t\trespond 404\n\t}\n", "\thandle {\n\t\treverse_proxy {$REGISTRY_UPSTREAM}\n\t}\n"),
        "W8 no handle_errors": lambda t: re.sub(r"\thandle_errors \{.*?\n\t\}\n", "", t, count=1, flags=re.S),
        "W8 answers": lambda t: t.replace("\thandle_errors {\n\t\tabort\n\t}", "\thandle_errors {\n\t\trespond 502\n\t}"),
        "W9 no log_skip": lambda t: t.replace("\t\tlog_skip\n", "", 1),
        "W9 log_skip in a comment": lambda t: t.replace("\t\tlog_skip\n", "\t\t# log_skip\n", 1),
        "W9 every request skipped": lambda t: t.replace("\thandle {\n\t\trespond 404\n", "\thandle {\n\t\tlog_skip\n\t\trespond 404\n", 1),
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


# @verifies REQ-WARR-17#a,b,c,d,e,f REQ-WARR-15#b
def test_the_reference_edge_holds_w1_to_w9():
    problems = check(CADDYFILE.read_text())
    assert not problems, "; ".join(problems)


# @verifies-none the gate's own self-check: each check goes red on a copy broken in its way (NP-CONV-001 §4.0.1a).
def test_each_check_goes_red_on_its_mutant():
    failures = self_test()
    assert not failures, "; ".join(failures)


def main(argv):
    if "--self-test" in argv:
        failures = self_test()
        for f in failures:
            print("FAIL " + f, file=sys.stderr)
        print("SELF-TEST " + ("FAIL" if failures else "PASS — each check goes red on an input broken in its way"))
        return 1 if failures else 0
    problems = check(CADDYFILE.read_text())
    for p in problems:
        print("FAIL " + p, file=sys.stderr)
    # The same check, as the test unit req-trace names (CLAUDE.md §21).
    if not problems:
        test_the_reference_edge_holds_w1_to_w9()
    print("scanned: 1 file (infra/warranty/Caddyfile)")
    print("warranty registry edge: " + (f"{len(problems)} problem(s)" if problems else "W1-W9 hold"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

#!/usr/bin/env python3
"""The Oblivious HTTP relay's reference configuration keeps no log and passes no address on (NP-INFRA-001 §3.3b, §3.3f;
REQ-SHDR-07 (g), REQ-CONSENT-42 (g), (h)).

`infra/fleet/relay/Caddyfile` is the reference relay for the fleet upload and for the study request delivery service (one relay,
ruled 2026-12-11, `OI-PRIV-68`). The relay is the half of Oblivious HTTP that sees the phone's address, so the only things that
can undo the protection in its own configuration are a log, a forwarded header, and a route that passes a call somewhere other
than its own place. This reads the file and fails if any of these no longer holds:

  R1  no `log` block other than the default logger, and the default logger's output is `discard` (no access log, no runtime log);
  R2  every upstream is handed no X-Forwarded-For, X-Real-IP, Forwarded, Cookie or Authorization (`header_up -NAME` in each
      reverse_proxy block, one block for each route);
  R3  exactly the five routes of ROUTES are served, each matched by exactly its own lines and passed to its own path, and
      everything else is `respond 404`: for the fleet, `POST /relay` and `GET /keys` (the gateway's signed key list,
      NP-INFRA-001 §3.3c, REQ-SHDR-20 (d)); for the delivery service, `POST /portal`, `POST /portal/supersede` and
      `POST /portal/subscribe`, passed to its `/gateway`, `/gateway/supersede` and `/gateway/subscribe`, so that the operator's
      per-address limits on notices and on subscriptions are each set on one route (the principal, 2026-12-11); every POST
      route carries `Content-Type message/ohttp-req`;
  R4  the request body of every POST route is capped (`request_body` with `max_size`);
  R5  the site address and every upstream are parse-time {$VAR}s: the fleet gateway's for the fleet's routes and the delivery
      service's for its own;
  R6  exactly the supersede and subscribe routes are limited (the principal, 2026-12-12), each by a rate_limit of its own:
      one zone, named for the route, keyed by the address the relay sees (`{remote_host}`), an IPv6 address counted by its /64
      (`ipv6_prefix 64`), and its figures the operator's parse-time {$VAR}s; and beside the zone `disable_metrics` and nothing
      else, so no `log_key`, `distributed` or `storage`, and the limiter keeps no address anywhere but its own memory.

It cannot check that the relay is run by someone other than the gateways' operator, which is the other half of the protection,
nor that the limits refuse calls, which needs the plugin running (ci/test_fleet_relay_limits.py). `--self-test` proves each
check goes red on a copy broken in exactly that way. Run: python3 ci/test_fleet_relay_config.py [--self-test]

CI-Kind: gate
CI-Self-Test: python3 ci/test_fleet_relay_config.py --self-test
CI-Self-Test-Reads-Tree: each case copies the real reference Caddyfile and breaks the copy in one way, so the real file is the base the mutants are made from
CI-Scans: the fleet relay reference Caddyfile, for logs, forwarded headers, the five routes and where each goes, the body caps, the site address and the two limits (R1-R6)
CI-Scan-Paths: infra/fleet/relay/Caddyfile
"""
# @verifies-file REQ-SHDR-07#g REQ-SHDR-20#d REQ-CONSENT-42#g,h
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CADDYFILE = ROOT / "infra" / "fleet" / "relay" / "Caddyfile"
MUST_STRIP = ("X-Forwarded-For", "X-Real-IP", "Forwarded", "Cookie", "Authorization")
POST_OHTTP = ["method POST", "header Content-Type message/ohttp-req"]
# Each route the relay serves: its matcher's lines (exactly these), the path it is rewritten to (None: passed on as it came), and
# its upstream. The delivery service's three are one per gateway route, so each per-address limit is set on one route (R3).
ROUTES = {
    "@relay": (POST_OHTTP + ["path /relay"], "/gateway", "{$GATEWAY_UPSTREAM}"),
    "@keys": (["method GET", "path /keys"], None, "{$GATEWAY_UPSTREAM}"),
    "@portal": (POST_OHTTP + ["path /portal"], "/gateway", "{$PORTAL_UPSTREAM}"),
    "@portal_supersede": (POST_OHTTP + ["path /portal/supersede"], "/gateway/supersede", "{$PORTAL_UPSTREAM}"),
    "@portal_subscribe": (POST_OHTTP + ["path /portal/subscribe"], "/gateway/subscribe", "{$PORTAL_UPSTREAM}"),
}
# The two limited routes (R6): the zone each one's limit is kept in, and the stem of the parse-time {$VAR}s for its figures.
LIMITS = {
    "@portal_supersede": ("portal_supersede", "SUPERSEDE_LIMIT"),
    "@portal_subscribe": ("portal_subscribe", "SUBSCRIBE_LIMIT"),
}


def code_of(text):
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def blocks(text, opener):
    """The bodies of every `opener { ... }` block (braces balanced), in order."""
    out = []
    for m in re.finditer(opener, text, re.M):
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        out.append(text[m.end():i - 1])
    return out


def top_level(body):
    """A block body's own lines, and the headers of the blocks nested in it; a {placeholder} on a line opens nothing."""
    depth, lines, headers = 0, [], []
    for t in (" ".join(l.split()) for l in body.splitlines()):
        if not t:
            continue
        if depth == 0:
            (headers if t.endswith("{") else lines).append(t)
        depth += t.count("{") - t.count("}")
    return lines, headers


def problems(text):
    code = code_of(text)
    out = []
    logs = re.findall(r"^\s*log\b([^\n{]*)\{", code, re.M)
    if [l.strip() for l in logs] != ["default"]:
        out.append(f"R1 the only log block allowed is `log default`, found {[l.strip() for l in logs]}")
    m = re.search(r"^\s*log\s+default\s*\{(.*?)^\s*\}", code, re.M | re.S)
    if not m or not re.search(r"^\s*output\s+discard\s*$", m.group(1), re.M):
        out.append("R1 the default logger's output is not `discard`")
    proxies = blocks(code, r"reverse_proxy\s+\S+\s*\{")
    if len(proxies) != len(ROUTES):
        out.append(f"R2 expected a reverse_proxy for each of the {len(ROUTES)} routes, found {len(proxies)}")
    for n, block in enumerate(proxies, 1):
        for h in MUST_STRIP:
            if not re.search(rf"^\s*header_up\s+-{re.escape(h)}\s*$", block, re.M):
                out.append(f"R2 upstream {n} is not stripped of {h} (header_up -{h})")
    for h in MUST_STRIP:
        if re.search(rf"^\s*header_up\s+{re.escape(h)}\s+\S", code, re.M):
            out.append(f"R2 the Caddyfile sets {h} to a value")
    handles = re.findall(r"^\s*handle\b\s*(\S*)\s*\{", code, re.M)
    if sorted(handles) != sorted(["", *ROUTES]):
        out.append(f"R3 more or fewer than the {len(ROUTES)} routes and the 404 are served (found {handles})")
    for name, (lines, rewrite, upstream) in ROUTES.items():
        m = re.search(rf"^\s*{re.escape(name)}\s*\{{(.*?)\n\s*\}}", code, re.M | re.S)
        found = sorted(l.strip() for l in (m.group(1) if m else "").strip().splitlines() if l.strip())
        if found != sorted(lines):
            out.append(f"R3 the route {name} is not matched by exactly {sorted(lines)} (found {found})")
        body = (blocks(code, rf"^\s*handle\s+{re.escape(name)}\s*\{{") or [""])[0]
        rewrites = re.findall(r"^\s*rewrite\s+\*\s+(\S+)\s*$", body, re.M)
        if rewrites != ([rewrite] if rewrite else []):
            out.append(f"R3 the route {name} is not passed to {rewrite or 'the path it came by'} (it is rewritten to {rewrites})")
        if "method POST" in lines and not re.search(r"request_body\s*\{[^}]*max_size\s+\S+", body, re.S):
            out.append(f"R4 the request body of the route {name} is not capped")
        if re.findall(r"reverse_proxy\s+(\S+)", body) != [upstream]:
            out.append(f"R5 the route {name} is not passed to the parse-time {upstream}")
    if not re.search(r"^\s*handle\s*\{\s*respond\s+404\s*\}", code, re.M | re.S):
        out.append("R3 there is no catch-all `respond 404`")
    if not re.search(r"^\{\$RELAY_HOST\}\s*\{", code, re.M):
        out.append("R5 the site address is not the parse-time {$RELAY_HOST}")
    upstreams = re.findall(r"reverse_proxy\s+(\S+)", code)
    allowed = {u for _, _, u in ROUTES.values()}
    if not upstreams or any(u not in allowed for u in upstreams):
        out.append(f"R5 an upstream is not one of the parse-time {sorted(allowed)} (found {upstreams})")
    found = blocks(code, r"^\s*rate_limit\s*\{")
    if len(found) != len(LIMITS):
        out.append(f"R6 expected a rate_limit on each of the {len(LIMITS)} limited routes and nowhere else, found {len(found)}")
    for name in ROUTES:
        mine = blocks((blocks(code, rf"^\s*handle\s+{re.escape(name)}\s*\{{") or [""])[0], r"^\s*rate_limit\s*\{")
        if name not in LIMITS:
            if mine:
                out.append(f"R6 the route {name} is limited; only the supersede and subscribe routes are")
            continue
        zone, var = LIMITS[name]
        if len(mine) != 1:
            out.append(f"R6 the route {name} has {len(mine)} rate_limit blocks, not one")
            continue
        lines, headers = top_level(mine[0])
        if headers != [f"zone {zone} {{"] or lines != ["disable_metrics"]:
            out.append(f"R6 the route {name}'s limit is not one zone, {zone}, beside disable_metrics alone (found {headers + lines})")
        want = sorted(["key {remote_host}", f"events {{${var}_EVENTS}}", f"window {{${var}_WINDOW}}", "ipv6_prefix 64"])
        body = (blocks(mine[0], rf"^\s*zone\s+{re.escape(zone)}\s*\{{") or [""])[0]
        got = sorted(" ".join(l.split()) for l in body.splitlines() if l.strip())
        if got != want:
            out.append(f"R6 the route {name}'s limit is not keyed by the address, IPv6 by its /64, with the operator's figures (found {got})")
    return out


def test_the_reference_relay_config_holds():
    """R1-R5 on the real file, as a unit the requirement trace can count."""
    assert problems(CADDYFILE.read_text()) == []


def nth(text, old, new, n):
    """`text` with the n-th occurrence of `old` (from 1) replaced, so a mutant breaks one route and not the other."""
    i = -1
    for _ in range(n):
        i = text.find(old, i + 1)
        if i < 0:
            return text
    return text[:i] + new + text[i + len(old):]


def self_test(text):
    failures = []

    def expect(label, broken, tag):
        got = problems(broken)
        if not any(p.startswith(tag) for p in got):
            failures.append(f"self-test: '{label}' did not raise {tag} (got {got})")

    if problems(text):
        failures.append(f"self-test: the real Caddyfile should be clean but raised {problems(text)}")
    expect("an access log", text + '\n{$RELAY_HOST} {\n\tlog {\n\t\toutput stdout\n\t}\n}\n', "R1")
    expect("default log to a file", text.replace("output discard", "output file /var/log/caddy/r.log"), "R1")
    for h in MUST_STRIP:
        expect(f"{h} not stripped", re.sub(rf"^\s*header_up -{h}\n", "", text, flags=re.M), "R2")
        for n, route in enumerate(ROUTES, 1):
            expect(f"{h} not stripped on the route {route}", nth(text, f"\t\t\theader_up -{h}\n", "", n), "R2")
    expect("forwards the address", text.replace("header_up -X-Forwarded-For", "header_up X-Forwarded-For {remote_host}"), "R2")
    expect("any method", text.replace("method POST", "method GET"), "R3")
    expect("any path", text.replace("path /relay", "path /*"), "R3")
    expect("any content type", re.sub(r"\n\s*header Content-Type message/ohttp-req", "", text), "R3")
    expect("no 404", text.replace("respond 404", "respond 200"), "R3")
    expect("key list by any method", text.replace("\t\tmethod GET\n", ""), "R3")
    expect("key list by POST", text.replace("method GET", "method POST"), "R3")
    expect("key list at any path", text.replace("path /keys", "path /*"), "R3")
    expect("another route", text.replace("\thandle {\n\t\trespond 404", "\thandle /admin {\n\t\trespond 200\n\t}\n\thandle {\n\t\trespond 404"), "R3")
    expect("a delivery route at a prefix", text.replace("path /portal\n", "path /portal*\n"), "R3")
    expect("the subscribe route by any method", text.replace("\t\tmethod POST\n\t\tpath /portal/subscribe", "\t\tpath /portal/subscribe"), "R3")
    expect("the supersede route of any content type",
           text.replace("path /portal/supersede\n\t\theader Content-Type message/ohttp-req\n", "path /portal/supersede\n"), "R3")
    expect("notices passed to the general route", text.replace("rewrite * /gateway/supersede", "rewrite * /gateway"), "R3")
    expect("subscriptions passed to the notice route", text.replace("rewrite * /gateway/subscribe", "rewrite * /gateway/supersede"), "R3")
    expect("the general delivery route passed on as it came", nth(text, "\t\trewrite * /gateway\n", "", 2), "R3")
    expect("no subscribe route", re.sub(r"\t# Subscriptions and unsubscriptions alone.*?(?=\thandle \{\n\t\trespond 404)", "", text, flags=re.S), "R3")
    expect("no body cap", re.sub(r"request_body \{\s*max_size 1MB\s*\}", "", text), "R4")
    expect("no body cap on the subscribe route", nth(text, "\t\trequest_body {\n\t\t\tmax_size 1MB\n\t\t}\n", "", 4), "R4")
    expect("runtime site address", text.replace("{$RELAY_HOST} {", "{env.RELAY_HOST} {"), "R5")
    expect("literal upstream", text.replace("{$GATEWAY_UPSTREAM}", "https://gw.example"), "R5")
    expect("literal key-list upstream", nth(text, "{$GATEWAY_UPSTREAM}", "https://gw.example", 2), "R5")
    expect("literal delivery upstream", text.replace("{$PORTAL_UPSTREAM}", "https://portal.example"), "R5")
    expect("subscriptions passed to the fleet gateway", nth(text, "{$PORTAL_UPSTREAM}", "{$GATEWAY_UPSTREAM}", 3), "R5")
    expect("fleet uploads passed to the delivery service", nth(text, "{$GATEWAY_UPSTREAM}", "{$PORTAL_UPSTREAM}", 1), "R5")
    keep = "\t\t\tdisable_metrics\n"
    expect("a limit logs the address", nth(text, keep, keep + "\t\t\tlog_key\n", 1), "R6")
    expect("a limit counts calls per address in metrics", nth(text, keep, "", 2), "R6")
    expect("a limit shares its state", nth(text, keep, keep + "\t\t\tdistributed\n", 2), "R6")
    expect("a limit stores its state", nth(text, keep, keep + "\t\t\tdistributed {\n\t\t\t\tread_interval 5s\n\t\t\t}\n", 1), "R6")
    expect("a limit keyed by a header", nth(text, "key {remote_host}", "key {http.request.header.X-Forwarded-For}", 1), "R6")
    expect("a limit with a figure written in", text.replace("events {$SUPERSEDE_LIMIT_EVENTS}", "events 10"), "R6")
    expect("an IPv6 address counted alone", nth(text, "\t\t\t\tipv6_prefix 64\n", "", 2), "R6")
    expect("the subscribe route unlimited",
           re.sub(r"\t\trate_limit \{\n\t\t\tzone portal_subscribe \{.*?\n\t\t\}\n", "", text, flags=re.S), "R6")
    expect("the general delivery route limited", text.replace(
        "\t\trewrite * /gateway\n\t\treverse_proxy {$PORTAL_UPSTREAM}",
        "\t\trate_limit {\n\t\t\tzone portal {\n\t\t\t\tkey {remote_host}\n\t\t\t\tevents 1\n\t\t\t\twindow 1h\n\t\t\t}\n"
        "\t\t\tdisable_metrics\n\t\t}\n\t\trewrite * /gateway\n\t\treverse_proxy {$PORTAL_UPSTREAM}"), "R6")
    expect("the two limits in one zone", text.replace("zone portal_subscribe {", "zone portal_supersede {"), "R6")
    for f in failures:
        print("FAIL " + f, file=sys.stderr)
    print("SELF-TEST " + ("FAIL" if failures else "PASS — each check goes red on an input broken in its way"))
    return 1 if failures else 0


if __name__ == "__main__":
    text = CADDYFILE.read_text()
    if "--self-test" in sys.argv[1:]:
        sys.exit(self_test(text))
    found = problems(text)
    for p in found:
        print("FAIL " + p, file=sys.stderr)
    print("scanned: 1 file (infra/fleet/relay/Caddyfile)")
    print("fleet relay: " + (f"{len(found)} problem(s)" if found else "R1-R6 hold"))
    sys.exit(1 if found else 0)

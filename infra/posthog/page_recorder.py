#!/usr/bin/env python3
"""The sign-in check in front of PostHog's pages, which records each page it lets through (NP-ANALYTICS-001 §7.7, §7.8; OI-PRIV-47;
REQ-SW03-42 (a)).

HOW IT SITS. Caddy asks this service about every request for a PostHog page or API path before proxying it (Caddy `forward_auth`,
which sends the request's cookies and the original path in `X-Forwarded-Uri`). This service asks oauth2-proxy whether the cookie
belongs to a signed-in Cognito account (`GET /oauth2/auth`). Then:

    signed in    -> append ONE read-log entry, built by read_log.from_proxy(), to the spool; answer 200 with X-Auth-Request-User,
                    and Caddy proxies the request to PostHog.
    not signed in -> answer 401; Caddy sends the browser to oauth2-proxy's sign-in.
    anything else -> answer 503 (the entry could not be written, oauth2-proxy did not answer, or no identity came back).

FAIL CLOSED. A read is let through only after its entry is on disk (written and flushed). A spool that cannot be written stops
every read: a read that is not recorded is what §7.7 forbids.

WHAT IT KEEPS. The entry and nothing else. The raw path, the query string, the cookie, the client's address and every header are
read and dropped: the path goes only through read_log.redact_path(), which keeps fixed route words and nothing else. The service
writes no request log, and its error messages name no path. oauth2-proxy's own request log must be turned off
(`--request-logging=false`), because it writes the raw path.

WHAT IS NOT RECORDED. Static assets: a path under /static/ or one of the browser's own files (favicon, robots, manifest). These
are the same for every viewer, and they carry no analytics data. The /static/ test is on the redacted template; the browser files
are matched as whole fixed paths, so neither test depends on anything an ID could be.

The spool is one JSON Lines file (SPOOL_PATH). Each write opens, appends, flushes and closes the file, so the forwarder can rename
it at any moment and the next write starts a new one. Each entry carries seq 0; the forwarder numbers entries when it uploads them.

    PAGE_RECORDER_LISTEN=0.0.0.0:4190 OAUTH2_PROXY_AUTH_URL=http://oauth2-proxy:4180/oauth2/auth \\
    SPOOL_PATH=/var/lib/np-readlog/spool/proxy.jsonl python3 page_recorder.py

NOT YET DEPLOYED OR WIRED: adding it to docker-compose.neurone.yml and the Caddyfile of the rebuilt stack (OI-ANALYTICS-03) is the
next change.
"""
import http.server
import json
import os
import sys
import threading
import urllib.error
import urllib.request
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import read_log  # noqa: E402

TIMEOUT_SECONDS = 5
# oauth2-proxy's response headers that carry the signed-in identity, in order of preference.
IDENTITY_HEADERS = ("X-Auth-Request-Preferred-Username", "X-Auth-Request-User", "X-Auth-Request-Email")
STATIC_PREFIXES = ("/static",)
STATIC_FILES = frozenset({"/favicon.ico", "/robots.txt", "/manifest.json"})


class SpoolError(Exception):
    """The entry could not be written."""


class Spool:
    """Appends one entry per line. A lock keeps two requests' lines from interleaving."""

    def __init__(self, path):
        self.path, self.lock = path, threading.Lock()

    def append(self, entry: dict):
        line = read_log.line(entry) + "\n"
        try:
            with self.lock:
                os.makedirs(os.path.dirname(self.path) or ".", exist_ok=True)
                fd = os.open(self.path, os.O_WRONLY | os.O_APPEND | os.O_CREAT, 0o600)
                try:
                    os.write(fd, line.encode())
                    os.fsync(fd)
                finally:
                    os.close(fd)
        except OSError as e:
            raise SpoolError(type(e).__name__) from None


def is_static(path: str) -> bool:
    bare = path.split("?", 1)[0].split("#", 1)[0]
    template = read_log.redact_path(path)
    return bare in STATIC_FILES or any(template == p or template.startswith(p + "/") for p in STATIC_PREFIXES)


def ask_oauth2_proxy(auth_url, cookie, opener=urllib.request.urlopen):
    """(True, identity) when signed in, (False, None) when not. Raises OSError when oauth2-proxy cannot be asked."""
    try:
        request = urllib.request.Request(auth_url, method="GET", headers={"Cookie": cookie} if cookie else {})
    except ValueError:
        raise OSError("OAUTH2_PROXY_AUTH_URL is not a URL") from None
    try:
        with opener(request, timeout=TIMEOUT_SECONDS) as response:
            status, headers = response.status, response.headers
    except urllib.error.HTTPError as e:
        if e.code in (401, 403):
            return False, None
        raise OSError(f"oauth2-proxy answered {e.code}") from None
    if status not in (200, 202):
        raise OSError(f"oauth2-proxy answered {status}")
    for name in IDENTITY_HEADERS:
        value = (headers.get(name) or "").strip()
        if value:
            return True, value
    raise OSError("oauth2-proxy named no identity")


def decide(path, cookie, auth_url, spool, now=None, opener=urllib.request.urlopen):
    """The status and the headers to answer Caddy with. Writes the entry before allowing the read."""
    try:
        signed_in, who = ask_oauth2_proxy(auth_url, cookie, opener)
    except OSError:
        return 503, {}
    if not signed_in:
        return 401, {}
    if not is_static(path):
        try:
            spool.append(read_log.from_proxy(0, now or datetime.now(timezone.utc), who, path))
        except (SpoolError, read_log.EntryError):
            return 503, {}
    return 200, {"X-Auth-Request-User": who}


def make_server(address, auth_url, spool, opener=urllib.request.urlopen):
    class Handler(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *args):  # no request log: the request line carries the raw path
            pass

        def do_GET(self):
            status, headers = decide(self.headers.get("X-Forwarded-Uri") or "/", self.headers.get("Cookie"), auth_url, spool,
                                     opener=opener)
            self.send_response(status)
            for name, value in headers.items():
                self.send_header(name, value)
            self.send_header("Content-Length", "0")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()

        do_HEAD = do_POST = do_PUT = do_PATCH = do_DELETE = do_OPTIONS = do_GET

    return http.server.ThreadingHTTPServer(address, Handler)


def main(argv) -> int:
    host, _, port = os.environ.get("PAGE_RECORDER_LISTEN", "0.0.0.0:4190").rpartition(":")
    auth_url = os.environ.get("OAUTH2_PROXY_AUTH_URL", "http://oauth2-proxy:4180/oauth2/auth")
    spool = Spool(os.environ.get("SPOOL_PATH", "/var/lib/np-readlog/spool/proxy.jsonl"))
    server = make_server((host, int(port)), auth_url, spool)
    print(f"page recorder listening on {host}:{port}", file=sys.stderr, flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

# NeurOne Oblivious HTTP relay, reference build (NP-INFRA-001 §3.3b, §3.3f; REQ-CONSENT-42 (h))
#
# Caddy with one plugin, mholt/caddy-ratelimit (Apache-2.0), for the relay's two per-address limits on the study request
# delivery service's routes: notices (POST /portal/supersede) and subscriptions (POST /portal/subscribe). Stock Caddy has no rate
# limit; the principal chose on 2026-12-12 that the reference relay carry both limits itself (OI-PRIV-68).
#
# Every input is pinned: the images by digest, the plugin by commit. The commit is past the plugin's one tag (v0.1.0, 2024-08),
# because that tag predates the network-prefix keying the limits use (ipv6_prefix, 2026-05). That keying needs Caddy 2.10 or
# later, so this relay runs a Caddy of its own, apart from the fleet edge's (infra/fleet/Caddyfile).
#
# Build, then run with every setting the Caddyfile names (none has a default):
#   docker build -t neurone-relay infra/fleet/relay
#
# Check it: python3 ci/test_fleet_relay_limits.py   (RELAY_IMAGE names the image; CI: fleet-infra-ci.yml)

FROM caddy:2.11.9-builder-alpine@sha256:eb9c50343f779a125fd9d5fc3fbafcde2bafb6d61454af0bdad174f3a4eb6ae6 AS build
RUN xcaddy build v2.11.9 --with github.com/mholt/caddy-ratelimit@5625512f24f6f59d6f64fb3aafe5eecff0b286db

FROM caddy:2.11.9-alpine@sha256:003a97808e781aa9f7e75cc2f43d34d461099031faf5e20faefb9f61126836f0
COPY --from=build /usr/bin/caddy /usr/bin/caddy
COPY Caddyfile /etc/caddy/Caddyfile

# NeurOne Infrastructure Setup Guide

**Project:** NeurOne

**Document:** NP-INFRA-001

**Revision:** 31

**Date:** 2026-12-31

**Status:** ACTIVE

**Effective Date:** 2026-06-14

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** —

**Related Issues:** —

**Gate:** Required before TestFlight beta and T1 launch

**IEC 62304 Class:** —

---

## 1. Purpose and scope

This document is the operational reference for every external service the [NeurOne](GLOSSARY.md#neurone) app contacts at runtime: the one shared [Kotlin Multiplatform](GLOSSARY.md#kotlin-multiplatform) app (`app/NeurOneUI` over `common/core`) on Android, iOS, the desktop and the browser, which replaced the Swift iOS app this document was first written for (retired 2026-11-21, `OI-UI-KMP-05`). It covers what to purchase, how to configure each service, what the [API](GLOSSARY.md#api) contract is, and what must be done before first public exposure (TestFlight beta, launch).

**Four services are in scope:**

| Service | Domain / Host | First required |
|---------|--------------|----------------|
| [SHDR](GLOSSARY.md#shdr) [fleet database](GLOSSARY.md#fleet-database) | `fleet.neurone.internal`, reached only through the relay and the gateway; the app connects to the relay (§3.3b) | [T1](GLOSSARY.md#t1) launch |
| [OTA](GLOSSARY.md#ota) firmware distribution | `firmware.neurone.life` | T1 launch |
| Consumable shop | `neurone.life` | TestFlight beta |
| Analytics | `eu.i.posthog.com` (PostHog EU cloud) | TestFlight beta |

Everything here is cross-referenced to the source that names each host, so the infrastructure team can trace a service back to exactly where the app uses it: a file in `common/core`, which every platform's app shares, or for analytics the build setting each app reads (§6). Where no current code names a host, the section says so.

---

## 2. Domain registrations required

Purchase these domains from your registrar (Namecheap, Cloudflare Registrar, etc.) before any external-facing work begins. Trademark clearance for `neurone` is a pending action — confirm clearance before registering (see docs/status/pending-decisions.md §13.1).

| Domain | Why | Notes |
|--------|-----|-------|
| `neurone.life` | Customer-facing shop, consumable reorder links, and the OTA firmware distribution subdomain (`firmware.neurone.life`, §4; the user, 2026-12-12, in place of `firmware.neurone.ai`) | Primary brand domain. Also register `.io`, `.co`, `.health` as defensive registrations |

`fleet.neurone.internal` is an internal hostname resolved by private [DNS](GLOSSARY.md#dns) — no registrar purchase required. Configure in your private DNS zone (e.g. Route53 private hosted zone, Cloudflare Zero Trust, or /etc/hosts in development).

---

## 3. SHDR fleet database — `fleet.neurone.internal`

**Source file:** [`common/core/src/commonMain/kotlin/life/neurone/core/analytics/FleetUploader.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/analytics/FleetUploader.kt), with the hosts, the gateway key and the relay's pins in [`FleetConfig.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/analytics/FleetConfig.kt) and the sealing in [`FleetOhttp.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/analytics/FleetOhttp.kt). One implementation for Android, iOS and the desktop; the browser cannot pin a certificate and has no fleet upload (`REQ-SHDR-07` (i)).

### 3.1 Purpose

The app uploads SHDR (System Health Data Record) binary blobs after each [USB-C](GLOSSARY.md#usb-c) session. SHDR is device-condition telemetry only — [LED](GLOSSARY.md#led) degradation, [NTC](GLOSSARY.md#ntc) temperatures, impedance trends, firmware version history — never user biology (CLAUDE.md §5.1). See `NP-FW-EMMC-001 Rev 1 §7` for the full SHDR data schema.

### 3.2 Architecture

```
App (FleetUploader, common/core)
  │  POST /v1/shdr, sealed to the gateway's key (Oblivious HTTP, §3.3b)
  │  X-NP-Device-Token: <64-char hex opaque warranty token>
  │  Body: the SHDR record staged for that helmet (ShdrStaging, one per helmet)
  │  TLS to the relay: SPKI-pinned (FleetConfig.PINNED_SPKI_HASHES, §3.5)
  ▼
relay (FleetConfig.RELAY_HOST) → gateway (infra/fleet/gateway) → mutual TLS 1.3
  ▼
fleet.neurone.internal:443 (the ingest edge)
  ├── Receives SHDR blob
  ├── Associates with opaque device token (NP-FW-EMMC-002 Rev 1 §A)
  └── Writes to fleet analytics database
```

The device token is a 256-bit [TRNG](GLOSSARY.md#trng) opaque [warranty token](GLOSSARY.md#warranty-token). The ingest joins it to nothing: the fleet DB links each record to the hub device only. **The warranty token also keys the helmet's [warranty registration](GLOSSARY.md#warranty-registration), and NeurOne may link a fleet record to the registered [warranty owner](GLOSSARY.md#warranty-owner), outside the ingest, to contact the owner about a fault the fleet predicts** ([the principal](GLOSSARY.md#the-principal), 2026-11-29, `OI-PRIV-55`; `NP-FW-EMMC-002` §A, the note before §A.6; §3.3d). It is never joined to a user's (wearer's) identity: the warranty owner is not assumed to be the user or the only one (`CLAUDE.md` §6.0), and SHDR must say nothing about anyone's use, which the fields are being checked against (`OI-PRIV-82`). `ci/test_warranty_nojoin.py` (`OI-EMMC2-06`) is a static check that neither schema references the other's tables and that SHDR holds no personal-data column.

> **Rev 27 (2026-12-26) — the token no longer keys the warranty registration (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B; `OI-PRIV-118`). This note
> governs the paragraph above, retained as written.** The registry keeps neither the token nor the serial number; it ties
> a registration to its helmet by a commitment that only the owner's secret opens, at a claim (`NP-FW-EMMC-002` §A.7;
> `REQ-WARR-18`, built). **NeurOne cannot link a fleet record to a registered owner**, except for the one helmet whose
> owner makes a claim, and does not contact an owner about a predicted fault: the prediction goes back to the helmet
> (§3.3d, withdrawn; `NP-FW-EMMC-002` §A.7 (4)). The fleet is to key a helmet's history on an ID the helmet holds and does
> not print (`NP-FW-EMMC-002` §A.7 (5)); until that is designed the ingest stores records under the token as above
> (`OI-PRIV-119`). `ci/test_warranty_nojoin.py` now also fails a registry column that holds a token, a serial or a helmet
> ID (NOLINK-WARRANTY-01).

### 3.3 API contract

**Endpoint:** `POST https://fleet.neurone.internal/v1/shdr`, the ingest edge. Only the gateway connects to it, under the name in `INGEST_TLS_NAME`, over mutual [TLS](GLOSSARY.md#tls) (§3.3b); the phone connects only to the relay.

**`fleet.neurone.life` is not a second host.** It is the authority the phone writes inside the sealed request (`FleetConfig.FLEET_AUTHORITY`), and it names this same service. The two names come from the two apps that preceded the shared one: until the rename of 2026-07-08 the Android app posted to `fleet.neuropulse.com` and the Swift app to `fleet.neuropulse.internal`, and the rename made them `fleet.neurone.life` and `fleet.neurone.internal`. The common uploader kept the Android app's name. The gateway checks the sealed request's method and path, never its authority, so nothing reads that name and nothing connects to a host of that name: it needs no DNS record and no certificate.

| Field | Value |
|-------|-------|
| Method | POST |
| Content-Type | `application/octet-stream` |
| `X-NP-Device-Token` header | 64-char lowercase hex string (256-bit opaque TRNG token) |
| Body | The SHDR record as the hub wrote it, in the wire format of `NP-FW-HUB-001` §6.12, passed on by the app unread (Rev 22, `OI-FLEET-02`) |
| Success response | `200 OK`, with the helmet's predicted faults as its body (§3.3g) |
| Error responses | `400` for a malformed token, or a record the ingest refuses (not stored); `410` for a token not on the warranty registry's live-token list (not stored, §3.3e (2), `REQ-SHDR-16`); `415` for another content type; `503` for a record of a format or schema revision the ingest does not read (`NP-FW-HUB-001` §6.12, `REQ-SHDR-22`), while it has no current live-token list, or while the database is unavailable. The app deletes its staged record on a `2xx`, and on the fleet service's own `410`, whose registration is not live and which will never be taken (`FleetUploader.uploadStaged`, `FleetOhttp.outcome`); after any other answer, `400` included, it keeps the record and sends it again at its next USB-C connection. `200` is sent only once the upload is sealed and committed (§3.4 item 5, `REQ-SHDR-15`) |

The ingest does not correlate `X-NP-Device-Token` with any user identity, email or purchase record, and needs no such correlation to store a record: it holds no copy of the warranty registry and no role that reads it. The token is the sole linkage key between the SHDR blob and any warranty record. Linking a record to its warranty owner is a separate process with its own role and purpose (§3.3d), never the ingest. See NP-FW-EMMC-002 §A for the token architecture, and the note before its §A.6 for the ruling that allows that link.

> **Rev 27 (2026-12-26) — no correlation is possible, by any process (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B; `OI-PRIV-118`). This note governs the
> paragraph above, retained as written.** The token is no longer a linkage key to any warranty record: the registry holds
> no token (`REQ-WARR-18`), and the separate linking process of §3.3d is withdrawn. Two changes follow and are not built.
> (1) **The answer to an upload is to carry that helmet's predicted faults** back to the app, on the same sealed exchange
> (`NP-FW-EMMC-002` §A.7 (4); `CLAUDE.md` §23), so "body ignored by client" in the table above changed with that
> design (`OI-PRIV-120`; built, §3.3g, `OI-PRIV-126`). (2) **The `410` for a token off the live-token list has no list to come from:** the registry
> publishes none (`REQ-WARR-16`, retired), so the ingest answers every upload `503` and the phone keeps the record
> (`REQ-SHDR-16` (c)) until the blind-signed credential that replaces the list is built (`OI-PRIV-122`).

### 3.3a What the ingest keeps and what it cannot hide (Rev 2, privacy review Finding 6)

The device token is permanent, and the server sees the connection's source address. A record that holds both places a device on a household, clinic or employer network, which is the link `CLAUDE.md` §5.1 says SHDR never has. So the edge in front of `POST /v1/shdr` must:

1. **Write the source address and the token in no log.** The access log and the runtime/error log both drop the client address and port and **every request header** (`request>headers`), which holds the `X-NP-Device-Token` header and any header a proxy on the way may put the address in (`REQ-SHDR-06` (a)). Deleting named headers was not enough: a header nobody listed was still logged (`OI-PRIV-51`).
2. **Not pass the address on.** Caddy forwards every header it does not set itself, so the edge removes each header a proxy can carry the address in: `X-Forwarded-For`, `X-Real-IP`, `Forwarded`, `True-Client-IP`, `CF-Connecting-IP`, `X-Client-IP`, `X-Cluster-Client-IP`, `Fastly-Client-IP` and `Via` (`REQ-SHDR-06` (b), `OI-PRIV-51`), so the ingest service cannot write one beside the token. A header outside that list would still reach the ingest service; the logs, which delete the whole header map, would not keep it.
3. **Write no line for an upload, and keep what it does log for as long as the operator has chosen** (Rev 25, `OI-FLEET-01` (f), the user 2026-12-21). An access-log line per upload kept its arrival time and its size, and the size follows the record's length, which the monthly batch and the padding hide (`REQ-SHDR-14`, `REQ-SHDR-07` (b)); so the ingest route writes none (`log_skip`), and every other request is still logged: a request to another path comes only from a holder of a gateway certificate probing the edge, which is what an access log is kept to show. An upload that fails is still in the runtime log as an error, and the pgaudit and auditd records of §3.4 are where access to the SHDR itself is traced. How long the logs are kept is the operator's choice for each deployment, recorded with its reason (`FLEET_LOG_KEEP`; `NP-MAN-OPS-001` §10.5): the reference sets no figure and Caddy refuses it without one, so no deployment runs on a retention nobody chose (`REQ-SHDR-06` (c)). The reference's former 72 hours and its one-week ceiling had no derivation and are retired (`UC-095`). **They are rolled by size too** (Rev 16, `OI-FLEET-01` (f), the privacy review of `infra/` of 2026-11-21, Finding I4): `roll_keep_for` deletes rolled files only, and Caddy rolls the active file at 100 MiB unless told otherwise, so on a quiet edge the active file kept the time, path and status of every upload far longer than the retention. Both edges, this one and the warranty registry's (§3.3e (1)), now roll at 1 MiB, the smallest size Caddy rolls at (it counts whole megabytes), and the checks refuse a larger size or none (`ci/test_fleet_ingest_config.py` F4, `ci/test_warranty_registry_config.py` W4; `UC-335`). That bounds what the active file holds, not how old its oldest line is, which depends on how busy the edge is: Caddy's file log, in the version CI validates the references with (2.8), rolls by size and deletes by age, and has no schedule. A deployment that needs a time bound rolls the file from outside, or keeps no access log.

`infra/fleet/Caddyfile` is the reference edge. `ci/test_fleet_ingest_config.py` checks the file, and `ci/test_fleet_edge_live.py` runs it in Caddy (Rev 24, `OI-FLEET-01` (e)) and sends it what the gateway sends, with a probe token and a probe address in every header a proxy could add: a client with no certificate, a certificate from another CA or no TLS above 1.2 is refused at the handshake; the ingest gets the token and no address header; an upload leaves no access-log line and a request to another path leaves one; neither log holds the token or any address, the runtime log included when the ingest is down; every other path is answered 404; and Caddy refuses the file with no retention set (both in CI: `fleet-infra-ci.yml`). **The deployed edge is not in this repository**, so CI shows the reference does this, not that a deployment does. A deployment shows it with the same probe run against its own edge and logs (`--deployed`; it need not be Caddy), and the file check on its own Caddyfile if it is one (`--caddyfile`), and records both (`NP-MAN-OPS-001` §10).

**What this does not remove, and what removes it.** The address still reaches whatever the phone connects to, because the connection needs it, and the network path (an internet provider, a corporate proxy) sees that a device talks to that host at some time and how much it sends. §3.3b moves that host from the fleet service to a relay, so the party that reads the record no longer sees the address. **The notice the warranty owner is shown before the first upload must say so:** that a relay run separately from the fleet service sees the connection's network address while it passes the report on, that it does not keep it and cannot read the report, that the fleet service does not see the address, that the record carries a device token and no name, and that NeurOne can match that token to the helmet's warranty registration and may use the report to contact the registered owner about a fault it predicts, if the owner agreed to be contacted (§3.3d). The Helmet owner screen shows it in a dialog before reports can be turned on, and turning on is the only call to `WarrantyAnalyticsGate.grant()` (`REQ-SW03-23`); the wording is `WARRANTY_FLEET_NOTICE_BODY` in `locales/en.json` and must be changed with this paragraph. **It is true only of a deployment that meets §3.3b**, which none yet does (`OI-FLEET-01`).

> **Rev 27 (2026-12-26) — the notice no longer says NeurOne can match a report to the registration (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B; `OI-PRIV-118`).
> This note governs the paragraph above, retained as written.** The notice must say instead that the record carries a
> device code and no name, **that NeurOne cannot tell whose helmet a report comes from, and cannot match it to the warranty
> registration, unless the owner makes a warranty claim**, and that a fault the fleet predicts is shown in the app the
> next time the helmet's report is sent, rather than by NeurOne contacting the owner. The relay sentences are unchanged.
> `WARRANTY_FLEET_NOTICE_BODY` and `WARRANTY_FLEET_BODY` say so in all eleven locales, English until translated
> (`REQ-SW03-23`, `NP-SW-001`). The app does not yet show a prediction (`OI-PRIV-120`); the sentence says how one will
> reach the owner.

### 3.3b The Oblivious HTTP relay and gateway (Rev 5, `OI-FLEET-01` (1), `REQ-SHDR-07`)

The fleet upload is [Oblivious HTTP](GLOSSARY.md#ohttp) ([RFC 9458](GLOSSARY.md#rfc-9458)). The phone seals the request (`POST /v1/shdr`, the device token header and the SHDR record) to the **gateway's** public key, and posts the sealed message to a **relay**. The relay forwards it to the gateway; the gateway opens it, passes the record to the ingest service on the internal network over mutual TLS, and seals the ingest's status back along the same path.

| Party | Sees the phone's address | Reads the record and the token |
|---|---|---|
| Relay | Yes | No (ciphertext) |
| Gateway | No (the relay's) | Yes |
| Ingest | No (the gateway's) | Yes |
| The internal network between gateway and ingest | No | No (TLS 1.3, Rev 9) |

- **The relay and the gateway must be run by different parties.** One party running both can join the address to the record by timing and size, which is exactly the link this removes. Nothing in the repository, and no test, can check this; it is a deployment fact and a contract with whoever runs the relay, and until it is true §3.3a's notice must not be shown. A NeurOne-run relay beside a NeurOne-run gateway protects against a breach of one, not against NeurOne.
- **The relay keeps no log.** `infra/fleet/relay/Caddyfile` configures no access log, discards the runtime log, strips every forwarded header and serves only `POST /relay` carrying `message/ohttp-req`, `GET /keys`, the signed key list of §3.3c, and the three routes of the study request delivery service, `POST /portal`, `POST /portal/supersede` and `POST /portal/subscribe` (§3.3f item 1; ruled 2026-12-11) (`REQ-SHDR-07` (g), `REQ-CONSENT-42` (g), `ci/test_fleet_relay_config.py`).
- **The relay's software** (`infra/fleet/relay/Dockerfile`; the principal, 2026-12-12). Caddy 2.11.9 with one plugin, `mholt/caddy-ratelimit` (Apache-2.0) at commit `5625512f`, for the two per-address limits of §3.3f item 5; the images are pinned by digest and the plugin by commit. The plugin's one tag, v0.1.0, predates the network-prefix keying the limits use, which needs Caddy 2.10 or later, so the relay runs a Caddy of its own, apart from the fleet edge's 2.8. It is in no [SOUP](GLOSSARY.md#soup) document, because the relay is its operator's software, not NeurOne's (the first rule above): NeurOne ships it as a reference. **Read at that commit, the plugin can keep addresses in three ways, and the Caddyfile shuts each:** it counts calls per address in metrics, which it registers whenever Caddy has a metrics registry (`disable_metrics` on each limit); it logs, at Info, the address of every call it refuses (the default logger discards everything); and it can share its state through storage (no `distributed`). What a per-address limit must hold, each limited address's recent calls for one window, it holds in memory only (`REQ-CONSENT-42` (h); `ci/test_fleet_relay_config.py` R6 reads the file, `ci/test_fleet_relay_limits.py` runs the image).
- **The gateway** is `infra/fleet/gateway` ([Rust](GLOSSARY.md#rust), on the shared core's `ohttp.rs`, `CLAUDE.md` §22). It forwards only `POST /v1/shdr`, with only the token and content-type headers, and answers anything else sealed to it with a sealed 403. It writes no per-request log. `neurone-fleet-gateway --generate <file>` makes its key (a file readable by its owner only: keep it as a secret, never in the repository); the key configuration it prints is what the apps carry as `GATEWAY_KEY_CONFIG_HEX`, and `GET /ohttp-keys` serves the same. It may hold several keys, and it serves the signed key list at `GET /keys` (§3.3c).
- **The hop from the gateway to the ingest is mutual TLS 1.3** (Rev 9; `OI-PRIV-49`, the principal 2026-11-26, after `docs/human-input/oi-priv-49-gateway-to-ingest-transport.md`; `REQ-SHDR-07` (j)). What crosses it is every record with its permanent device token, the whole fleet database as it is written, so it is not left to the internal network's boundary as the analytics stack's traffic is (`OI-ANALYTICS-02` (4)). **The gateway** (`rustls`, `ring` provider, `NP-SOUP-RUST-001` §2a) trusts only the CA in `INGEST_TLS_CA_FILE` (no public roots), checks that the ingest's certificate names `INGEST_TLS_NAME` (sent as `Host` too), presents the client certificate and key in `INGEST_TLS_CERT_FILE` and `INGEST_TLS_KEY_FILE`, and completes the handshake before it writes a byte of the request. All four settings are required and **there is no plain mode**: a failed handshake is a sealed 502 to the phone, which keeps the record. **The ingest edge** (`infra/fleet/Caddyfile`) serves TLS 1.3 only with its certificate from the internal CA (§3.5) and requires and verifies a client certificate from `FLEET_CLIENT_CA`, so anything that is not a gateway is refused at the handshake, before a request is read (`ci/test_fleet_ingest_config.py` F6). **Certificates:** the fleet's internal CA issues the edge's server certificate (the one §3.5 already plans); a **separate CA that issues only gateway client certificates** is the client trust pool, because the edge accepts any certificate its pool issued. The gateway's private key is a secret beside its OHTTP key file, never in the repository. The certificate lifetimes and the renewal procedure are deployment choices with no derivation: each is registered (`CLAUDE.md` §19) when it is set, and neither exists yet (`OI-FLEET-01` (b)). **What it does not protect against:** a compromise of the gateway's or the ingest's host (each reads the record by design); a stolen gateway client key, until its certificate expires (no revocation list is configured); and a recording of the traffic decrypted later by a quantum computer, since the key exchange is classical like the rest of the fleet path (`OI-PRIV-73`).
- **The phone** carries four build settings, one definition for every app (`FleetConfig`): the relay's host and its [SPKI](GLOSSARY.md#spki) pins (§3.5, now the relay's certificate, not the fleet's), the gateway's key configuration, and the key-list public key of §3.3c (`KEY_LIST_PUBLIC_KEY_HEX`, empty until the signing key exists). With no key configuration, neither the build's nor a signed list's, the app sends nothing, and a release build refuses the build's empty (`scripts/check-release-pins.ts`, P4).
- **Key rotation is built (§3.3c) and not deployed.** Until the signing key exists and its public half is in the apps, a key configuration change still needs an app release.
- **What it does not hide.** The relay, or the network between the phone and the relay, still sees that this phone sends something to the fleet's relay at some time and about how much (the padding is to 1 KiB, `UC-097`). A phone that connects only to upload makes the timing a signal. The gateway sees the relay's address, so a relay that is one machine shows the gateway one address for every phone.
- **Tested against published vectors and one independent implementation** (`REQ-SHDR-07` (h)): [RFC 9180](GLOSSARY.md#rfc-9180) A.1.1, RFC 9458 Appendix A, and Mozilla's `ohttp` crate in both directions. That crate uses the same `hpke` crate, so it does not test it; no third-party relay or gateway product was tried (`NP-SOUP-RUST-001` §6.2).

### 3.3c Key rotation (built, not deployed; `OI-FLEET-01` (d), `REQ-SHDR-20`)

> **Rev 16 (2026-12-11) — built, not deployed** (`OI-FLEET-01` (d); `REQ-SHDR-20`): the list's form and its checks in
> the shared core, the fetch, the cache and the fallback in the common uploader, the relay's `GET /keys`, a gateway holding several
> keys, and the signing tool. **Still owed, all deployment:** the signing key itself (offline, in hardware), its public half in the
> apps' `KEY_LIST_PUBLIC_KEY_HEX`, and someone to sign the list again before each window ends. Until then the apps fetch nothing
> and use the key they were built with, as before.

The phone must use the gateway's real key, and nobody on the path may be able to substitute another. Fetching the key configuration from the gateway directly shows the gateway the phone's address, which is what Oblivious HTTP removes. Fetching it through the relay lets the relay hand the phone its own key and read every record. Baking one key into the app avoids both and makes every rotation, and every key compromise, an app release.

**The design: a signed key list, fetched through the relay.**

- NeurOne holds an [Ed25519](GLOSSARY.md#ed25519) **key-list signing key**, offline (hardware-held). Its public half is a build setting, one definition for every app (`KEY_LIST_PUBLIC_KEY_HEX`, `FleetConfig`), and changes only by app release, which should be rare. The key configuration baked into the app (`GATEWAY_KEY_CONFIG_HEX`) stays as the fallback. With the public key empty, the app fetches nothing.
- The gateway operator publishes a **signed key list** (`common/npps-core/src/ohttp_key_list.rs`): the context `np-ohttp-keys-v1` and a newline (17 bytes), `issued` and `notAfter` (Unix seconds, 8 bytes each, big-endian), the key configurations as `application/ohttp-keys` (each behind a 16-bit big-endian length, newest first), and an Ed25519 signature (64 bytes) over everything before it. The gateway serves the list from a file it reads at each request (`GATEWAY_KEY_LIST_FILE`), so a list signed again needs no restart, and the relay passes `GET /keys` to it, so the phone fetches the list without the gateway seeing the phone's address.
- The phone verifies it in the shared core (`ohttpKeyListOpen`, on the existing Ed25519 `verify_strict`; no new crate). The core refuses a list whose signature does not verify, whose key section is not whole configurations, whose `notAfter` is not after its `issued`, that is longer than the gateway takes (`UC-097`), or that offers no configuration for this build's suite; as the phone takes a fetched list in, it also refuses one whose `notAfter` has passed or whose `issued` is older than the list it holds (a relay replaying an old list). The phone seals to the first configuration that offers its suite.
- **When the phone fetches** (`FleetKeyList`, in common code, so every host that uploads does the same): before an upload, when the list it holds was fetched 24 hours ago or more, or it holds none (`UC-336`). It fetches over the transport that pins the relay, and only once the warranty owner's consent has opened that upload, so a helmet without consent causes no request.
- **What the phone keeps:** the last good list and the time it fetched it, under the per-install key `np.fleet.key-list` (`common/npps/migration-keys.json`), sealed as the store seals every per-install key outside the device tier, and never under the warranty owner's key: the list is the install's, the same on every phone, and says nothing about anyone. It is verified again when read back, and its `notAfter` is checked at each use. A store that cannot be read or written, such as a run the [presence gate](GLOSSARY.md#presence-gate) has locked, costs only the cache: the list fetched in that run is still used.
- **Fallback:** with no good list held, or the one held past its `notAfter`, the phone seals to the key its build carries. A list that cannot be fetched or does not verify changes nothing else.
- The gateway holds **several keys** (`GATEWAY_KEY_FILE`, two lines per key, newest first) and opens each request with the key whose `key_id` it names (RFC 9458 §4.3), answering 400, with nothing passed on, to one that names a key it does not hold, so a retiring key keeps working while phones catch up. It refuses to start with two keys of one id.
- **The signing tool**, `neurone-fleet-keylist` (built with the gateway), signs a list from a seed file (`sign`), or writes the bytes to sign (`body`) for a key that never leaves its hardware and joins the signature made there to them (`assemble`). Either way it writes no list that does not verify under the public key it is given. A list's window is seven days unless the signer says otherwise (`UC-337`).

**Rotation:** (1) `neurone-fleet-gateway --generate <file> --key-id <n>`, with an id no key in use has; put its two lines first in `GATEWAY_KEY_FILE` and restart the gateway. (2) Sign a list naming the new key first and the old second, and put it at `GATEWAY_KEY_LIST_FILE`. (3) Wait longer than the refresh interval plus the window of the last list that named the old key first: 24 hours and seven days with the defaults. (4) Remove the old key's lines, restart, and sign a list without it. A phone that has not fetched since, or whose relay withholds the list, seals to its build's key; while that is the old key it is answered 400 and keeps its record until it fetches, so an app release carrying the new key belongs before step 4. **Sign the list again before each window ends:** a phone whose list has expired seals to its build's key. **Compromise of a gateway key:** sign a list without it. A phone that can fetch moves within the refresh interval; one whose relay withholds the list keeps using the compromised key until its list expires, so the window bounds the exposure (`UC-337`). **Compromise of the signing key** lets its holder point every phone at their key: the worst case, and the reason it is offline and the reason this design does not try to survive it (only an app release recovers).

**What it does not solve:** a relay can withhold the list (the phone falls back to its cache, then its baked key, so a withheld list delays a rotation and does not break uploads), and can serve a stale list inside its window.

**Tests:** the list's form and checks (`ohttp_key_list.rs`), the fetch, cache and fallback and an upload sealed to a rotated key (`FleetKeyListTests`), the gateway's keys, `GET /keys` and the signing tool (`infra/fleet/gateway/tests/gateway.rs`), and the relay's route (`ci/test_fleet_relay_config.py`).

**The interim token.** Until the hub delivers its own (OI-BLE-01), the app sends a token it made for the connected helmet, kept per helmet and never per phone (`REQ-SHDR-05`).

### 3.3d Warranty contact from a fleet prediction (designed, not built; `OI-PRIV-82`) — WITHDRAWN

> **Rev 27 (2026-12-26) — withdrawn (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B; `OI-PRIV-118`; brief
> `docs/human-input/oi-priv-82-shdr-fields-linked-to-named-owner.md` §10.7).** There is to be no standing link between
> the fleet and the registry, so no role reads both and nothing joins them: the registry holds no token and no serial
> (`REQ-WARR-18`). **A fault the fleet predicts goes back to the helmet** with the answer to its next upload and is shown in
> the app, and the owner decides whether to claim (`NP-FW-EMMC-002` §A.7 (4); `OI-PRIV-120`). `support_contact_ok` no
> longer gates a prediction (`REQ-WARR-01` (c), restated). What is lost: reaching, by email or phone, an owner who ignores
> the app. The ruling reopens if counsel finds that a market requires NeurOne to reach a registered owner without the
> app. The section below is retained as written and describes nothing in force; Q8's rule (a message names the part and
> the fault, never how much or when the helmet was used) now applies to what the app shows and to a claim's handling.

The principal ruled on 2026-11-29 that linking SHDR to the warranty owner is allowed and wanted, so NeurOne can contact the owner when the fleet predicts a warranty fault (`NP-FW-EMMC-002` §A, the note before §A.6; `OI-PRIV-55`). That contact is the only purpose this section serves. No part of it is built, and no process anywhere in the repository contacts an owner today.

1. **It is not the ingest.** It runs under a role that reads the warranty registry and the fleet database, or a query that joins them, used for this stated purpose with Privacy Lead sign-off, and every read of either database is audited (`NP-FW-EMMC-002` §A.5 as reworded; read auditing is not built). The ingest keeps no such role (§3.3).
2. **It contacts only an owner who agreed to be contacted.** A registration is contacted about a predicted fault only when its `support_contact_ok` is `TRUE` (`REQ-WARR-01` (c), `docs/reference/data-architecture-detail.md` §5.7). That column is opt-in, `FALSE` by default, and turned off when the helmet changes hands (`REQ-WARR-07`); a token with no registration has no one to contact. **Not checked before 2026-12-06:** the column existed, and only its default was tested; nothing conditioned any contact on it, because no contact process exists.
3. **It tells the owner the truth beforehand.** The owner notice says that NeurOne may use the report for this contact, if the owner agreed to be contacted (`WARRANTY_FLEET_BODY`, `WARRANTY_FLEET_NOTICE_BODY`, §3.3a; `REQ-SW03-23`).

**Waiting on the principal** (`docs/human-input/oi-priv-82-shdr-fields-linked-to-named-owner.md`): which fleet fields stay now that a record can be read beside a name (the brief's §5); whether this process reads only a table of predictions rather than the fleet tables, and what a message may say (Q8: the recommendation is the part and the predicted fault, never how much or when the helmet was used, because the owner may not be the one who used it); and whether a field safety notice or recall is outside the opt-in (Q9).

### 3.3e The warranty registry's edge and the live-token list (ruled 2026-12-09, not built; `OI-PRIV-104`, `OI-PRIV-109`)

> **Rev 13 (2026-12-10) — the user's ruling on `OI-PRIV-104`** (`docs/human-input/oi-priv-104-warranty-registration-api.md`
> §11; the API itself is `NP-FW-EMMC-002` §A.4a). Nothing in this section is built or deployed.

> **Rev 14 (2026-12-10) — built (`OI-PRIV-109`), not deployed.** The edge is `infra/warranty/Caddyfile`,
> checked by `ci/test_warranty_registry_config.py` (`REQ-WARR-17`); the registry service is `infra/warranty/registry`
> (`REQ-WARR-12` to `REQ-WARR-16`); the ingest's side of the list is `infra/fleet/ingest/src/live_tokens.rs`
> (`REQ-SHDR-16`), and the phone drops a record on its `410` (`FleetUploader`). **Still owed:** the carriage of the list
> from the warranty project to the fleet's, which is a deployment fact, and the Privacy Lead's sign-off on the export
> (`OI-PRIV-109` (7)).

> **Rev 27 (2026-12-26) — the live-token list is withdrawn (the user's ruling of 2026-12-24 on `OI-PRIV-82`, Q10 A and Q11 B; `OI-PRIV-118`). This note governs (2) and (3)
> below, retained as written; (1), the edge, is unchanged.** The registry holds no token (`REQ-WARR-18`), so it publishes no
> list (`REQ-WARR-16`, retired): `np_warranty_live_tokens()`, the service's export, `NP_EXPORT_KEY_FILE`,
> `NP_LIVE_TOKENS_OUT` and `--generate-export-key` are removed. The ingest's side (`REQ-SHDR-16`) is unchanged and, with no
> list, answers every upload `503`, so no phone drops a record. The purpose (2) served, that an end stops the helmet's
> reports from every install and that reports come only from registered helmets, is to be met by a **blind-signed
> credential** the registry issues at registration and the app presents with each upload (the user's ruling of
> 2026-12-25 on `OI-PRIV-118` (8); RFC 9474; `NP-FW-EMMC-002` §A.7 (7)). The fleet checks the registry's signature and
> cannot tell which registration issued it. Its design and build, the ingest's check included, are `OI-PRIV-122`. `UC-274`'s hourly write goes with the export; its 24-hour limit stays
> on the ingest.

1. **The registry's edge.** The app registers and ends a registration by [HTTPS](GLOSSARY.md#https) (TLS 1.3) to a registry service in the
   warranty project, its certificate pinned in the apps as §3.5 pins the relay's. Its edge writes **no client address and
   no request header** in any log, for the same reason §3.3a (1) gives: the address beside a token, or beside a name, adds
   a network location nothing needs. **A request to the registry's routes writes no access-log line, and how long the edge
   keeps its logs is the operator's choice for each deployment, recorded with its reason** (Rev 26,
   `REGISTRY_LOG_KEEP`, no default; `OI-FLEET-01` (f), the user 2026-12-21, as the fleet edge's in §3.3a item 3): a line per
   request kept when a person registered, ended a registration or followed an end link. Every other request is still logged.
   Two things differ from the fleet edge. A failed request to those routes leaves no line either, because the edge's
   `handle_errors` handles it and Caddy writes no error it has handled (shown with Caddy 2.8.4). And this edge is public, so a
   client hammering the registry's routes leaves nothing at the edge; the service counts refused, silent and failed requests
   in memory, and nothing reads those counts yet. The former 72 hours and one-week ceiling are retired (`UC-095`). It is not
   routed through the relay and gateway of §3.3b, which serve the fleet only, and it shares no host, project or role with
   the fleet (`NP-FW-EMMC-002` §A.5 as reworded).
2. **The live-token list.** Ending a registration must stop the helmet's reports from every install, not only the owner's
   (`OI-PRIV-101`; `REQ-SHDR-08` is per install). The registry therefore publishes the set of tokens whose registration is
   live (neither ended nor transferred), one way, to the ingest. It carries tokens only, never a name, email, address,
   serial or date. The ingest refuses an upload under a token not in the set, with an answer distinct from `400` that tells
   the phone to drop the staged record rather than keep and resend it (§3.3 keeps a record after any non-`2xx`). This is
   the mechanism §3.4 item 4 asks for. It is a flow between the two projects for a stated purpose, which
   `NP-FW-EMMC-002` §A.5 (as reworded) admits with the Privacy Lead's sign-off; that sign-off on the deployed export is
   owed. How the set is carried, how often, and how stale the ingest may let it get are `OI-PRIV-109`'s to design; any
   interval chosen without a derivation is registered then (`CLAUDE.md` §19).
3. **As built (`OI-PRIV-109`).** The list is a file, `NP-LIVE-TOKENS-V1` (`common/npps-core` `warranty_registry`): the
   live tokens in ascending order, the time it was made, and an Ed25519 signature by the registry's export key. The
   registry writes it after every registration and end it accepts and at least hourly (`NP_LIVE_TOKENS_OUT`); the
   deployment carries it, one way, to the ingest's `NP_LIVE_TOKENS_FILE`, and the ingest holds only the export key's
   public half (`NP_LIVE_TOKENS_KEY_HEX`). The ingest takes a list only if it verifies and is no older than the one it
   holds, answers `410` for a token not on it, and answers `503` (the phone keeps the record) when it has no list or
   its list is older than 24 hours, so a carriage that stops never drops a record (the two intervals are `UC-274`). The
   ingest refuses to start without the list configured. Both services and their configuration share no host, project
   or role; the shared [PostgreSQL](GLOSSARY.md#postgresql) client (`infra/pg`) is code, not a deployment. **The carriage is not built**: whoever
   deploys gives the registry write access to one drop in the fleet project and the fleet no read of the warranty
   project.

### 3.3f Study request delivery (built, not deployed; `OI-PRIV-68`, `OI-PRIV-69`)

> **Rev 15 (2026-12-11).** New. `NP-SW-PORTAL-API-001` §6a, which this serves, is DRAFT; the routes and JSON
> below are the service's reading of it, because that document leaves them unspecified (its §7).

> **Rev 19 (2026-12-14) — ruled by the principal on the six questions of PR #1396.** The service stays its
> own Oblivious HTTP gateway; its routes are on the fleet's relay, run by that relay's operator; `supersede` has a route
> of its own, and so do `subscribe` and `unsubscribe`, each for a per-address limit, which the reference relay carries
> with the operator's figures (2026-12-12, with the `caddy-ratelimit` plugin); a request is kept until its signed expiry
> day has passed; each request and notice is kept with its UTC day, so a device can choose by age where it starts (items
> 1, 4, 5 and 6; §3.3b). Checking a push token at `subscribe` waits for the push senders (`OI-PRIV-68`).

The server half of §6a is `infra/portal/delivery` (Rust, on the shared core, `CLAUDE.md` §22): devices subscribe with a
push channel, NeurOne publishes study requests, every subscribed channel is sent the same wake (the latest request and
notice sequence numbers, nothing else), devices fetch what follows their cursors in pages, and a person's new device sends
a superseded notice, which the service verifies with the core's `supersededNoticeVerify` before it keeps the highest count
per key id (`REQ-CONSENT-40` to `REQ-CONSENT-42`). The app's side is `StudyRequestChannel` in `common/core`
(`REQ-SW03-77` to `REQ-SW03-79`). It is not deployed and nothing calls it.

1. **Every device call is Oblivious HTTP, through the relay, and the service is its own gateway** (ruled 2026-12-11, the
   principal; the fleet's gateway forwards only `POST /v1/shdr`). It opens a request sealed to its key, answers the call
   inside it and seals the answer, padded to a whole number of 1 KiB blocks (`UC-340`), so it sees the relay's address and
   never the phone's. No route answers a device call in the clear. **It has three gateway routes, one for each limit the
   relay may set** (ruled 2026-12-11): `POST /gateway/supersede` answers `supersede` alone, `POST /gateway/subscribe`
   answers `subscribe` and `unsubscribe` alone, and `POST /gateway` answers `cursors` and `fetch`; a call sealed into a
   route not its own is refused inside the seal (`421 route`), so neither a `supersede` nor a `subscribe` can pass the
   relay's limit on it by arriving on another route. **The relay is the fleet's, run by the fleet relay's operator**
   (ruled 2026-12-11, question 2 of PR #1396): the reference relay (§3.3b) serves `POST /portal`, `POST /portal/supersede`
   and `POST /portal/subscribe` on the fleet relay's host, each passed to the gateway route of the same name at
   `PORTAL_UPSTREAM` (`REQ-CONSENT-42` (g)), and the app posts to them (`PortalConfig`, `UC-341`). One operator for both
   flows is one contract, one no-log audit and the host the apps already pin; the cost is that the operator sees an
   address's SHDR uploads and its calls here together, which is chiefly that the address sends `supersede` (every current
   device subscribes and fetches). Who that operator is remains `OI-FLEET-01` (a). The relay and the gateway must be run by
   different parties and the relay must keep no log, as in §3.3b.
   `neurone-portal-delivery --generate <file>` makes the gateway's key, which the apps carry as
   `PortalConfig.GATEWAY_KEY_CONFIG_HEX`; it is empty until the service exists, and then nothing is sent.
2. **Publishing is a second listener**, `POST /v1/requests` at `PORTAL_PUBLISH_LISTEN`, for NeurOne's study-review side
   only: whoever reaches it can wake every subscribed device, though a request nobody signed is refused on every device
   (`OI-CONSENT-07`). It has no default address. A request is the signed [study descriptor](GLOSSARY.md#study-descriptor) as a [JSON](GLOSSARY.md#json) object
   (`application/json`), of which the service reads only `expiresOnDay` (item 4).
3. **No push sender is built.** Sending needs the platforms' credentials (an [APNs](GLOSSARY.md#apns) key, an [FCM](GLOSSARY.md#fcm) service account), which are a
   deployment's. With none the service refuses to publish (`503 no_push`) rather than keep a request it cannot announce;
   subscriptions, fetches and notices still work.
4. **What it keeps** is §6a's list and the published requests, which that list leaves out but the fetch needs, in a
   directory of its own (`PORTAL_STORE_DIR`), apart from the research store, the fleet database and the warranty
   database: the channels, written in sorted order with no time; the requests, appended and synced before a publish is
   answered; the notices, rewritten whole on each change. **A request is kept until its signed expiry day has passed**
   (ruled 2026-12-11): the service reads the descriptor's `expiresOnDay`, the last day a device may act on it, which the
   descriptor's signature covers (`NP-SW-PORTAL-API-001` §4a); it refuses a descriptor whose day cannot be read
   (`400 malformed`) or has passed (`422 expired`), and on the first UTC day after the expiry day it drops the request from
   every answer and from the disk. It cannot check the signature (no key exists, `OI-CONSENT-07`): a day changed after
   signing is refused on every device, so the day it reads decides only how long it keeps the bytes. The request log is
   then rewritten whole, starting with the latest sequence number and day, so no number a device has passed is used
   again. **Each request and each notice is kept with the UTC day it was kept** (ruled 2026-12-11, for item 6), never a day
   before the previous one's, and no finer time; a fetch does not send it. For a notice this is the day a person's latest
   move reached the service, under their key id. A store that does not read back, or holds a notice that no longer
   verifies, stops the service at start; only a last request whose append never finished is cut off, because it was never
   answered or announced. Rewriting a whole file per change suits a reference service, not a fleet of millions.
5. **Two figures are the operator's** (ruled 2026-11-21, `OI-PRIV-68`): the store's total (`PORTAL_MAX_NOTICES`) and the
   page size (`PORTAL_PAGE_SIZE`). Neither has a default, and each is a register row when it is set (`CLAUDE.md` §19).
   **The relay's two per-address limits are built into the reference relay** (the principal, 2026-12-12; §3.3b): one on
   `supersede` calls, on `/portal/supersede` (ruled 2026-11-21), and one on `subscribe` and `unsubscribe` calls, on
   `/portal/subscribe` (ruled 2026-12-11, question 4 of PR #1396), each counted apart and limiting no other route
   (`REQ-CONSENT-42` (h)). Their figures, how many calls in how long (`SUPERSEDE_LIMIT_EVENTS`, `SUPERSEDE_LIMIT_WINDOW`,
   `SUBSCRIBE_LIMIT_EVENTS`, `SUBSCRIBE_LIMIT_WINDOW`), are the operator's, with no default, so the relay does not start
   without them; each is a register row when set. An [IPv6](GLOSSARY.md#ip-address) address is counted by its /64, because the network sets those
   bits and the host chooses the rest and may change them at will (RFC 4291 §2.5.1, RFC 8981; both read against their text
   on 2026-12-12); a client holding a wider prefix can still spread its calls. An IPv4 address is counted alone, although
   carrier-grade NAT can put many phones behind one, which the operator weighs in its figures. Who may subscribe (a device current for at least one of its users)
   limits nothing the service can check, because a subscription carries no user, consent or signature (ruled
   2026-11-21); a token the push service reports invalid is dropped at the next publish (`REQ-CONSENT-40` (d)), and
   checking a token at `subscribe` waits for the push senders (item 3).
6. **Where a device starts is its own choice, by age** (ruled 2026-12-11). `POST /v1/cursors`, sealed on the general route,
   takes a maximum age in days for requests and one for notices, each optional, and answers for each the cursor just
   before the first one kept that recently, so the next fetch brings everything that recent and nothing older; without an
   age, the cursor is the latest, and the device starts from now. The call carries nothing that names the device or its
   channel. A device that holds people's keys must choose a notice age no shorter than the age of the counts it holds (the
   day its backup was made, say): a notice it starts after can leave it current for a person who has moved
   (`SWR-MG-35`). The service cannot check that. The app's side of this call is not built.

### 3.3g The prediction return (`OI-PRIV-120`, `OI-PRIV-126`, `REQ-SHDR-27`; the fleet's side built)

> **Rev 29 (2026-12-31) — new (the user's ruling of 2026-12-24 on `OI-PRIV-82` Q10 A; `NP-FW-EMMC-002` §A.7 (4);
> `OI-PRIV-120`).** It replaces the warranty contact of §3.3d, withdrawn. This section is the fleet's side. How the app
> keeps and shows a prediction is `NP-SW-001` §6.3.11 (`SWR-PF-01` to `SWR-PF-06`; the user's answers of 2026-12-29):
> never safety-critical, kept on the helmet, shown to the wearer for a part fitted now and to the owner for every part.
> Building both is `OI-PRIV-126`.
>
> **Rev 31 (2026-12-31) — items 1 to 5 and 7 are built** (`OI-PRIV-126`): the list's form and the padded answer
> in the core, the ingest's answer, and the gateway that passes it on. Nothing reaches a helmet yet (item 8).

A fault the fleet predicts for a helmet goes back to that helmet with the answer to its next upload, and the app shows it.
The owner then decides whether to claim. **NeurOne contacts no owner about a predicted fault** (`REQ-WARR-01` (c)).

1. **Only an upload the ingest has taken gets predictions.** The answer carries a list only with `200`, sent once the
   upload is sealed and committed (§3.3, `REQ-SHDR-15`), which is after the ingest has checked whatever admits an upload:
   today the token, and once they are built the blind-signed credential (`OI-PRIV-122`) and the helmet's signature over
   its record (`NP-FW-EMMC-002` §A.7 (5)). A `400`, `410`, `415` or `503` carries no list, so a request the ingest did
   not admit learns nothing of any helmet. An unchanged helmet's upload, which writes nothing but marks the helmet seen in
   the month (`REQ-SHDR-14` (d)), is still answered `200` with its list.
2. **The list is the helmet's complete current set,** read from `predictions` (`REQ-SHDR-26`) for the helmet the upload
   names: today the token in its header, and the helmet's fleet ID once the fleet keys on it (`OI-PRIV-119`). The service
   reads it on a second connection, as the role `np_prediction_return`, which can read that table and no other
   (`REQ-SHDR-26` (d), §3.4 item 5); its own role, `np_ingest`, holds no right on it. It is
   not a delta: the app's set for the helmet is replaced by it, so a prediction the model withdraws is gone at the next
   answer. An empty list is a valid answer and means that the fleet predicts nothing for the helmet.
3. **Each entry is one `predictions` row and nothing else:** the part's kind, its type, its socket, slot or `module_ref`
   where the kind has one, the fault and the model version (`REQ-SHDR-26` (a)). It carries no date, horizon, count or
   anything else about the helmet's use (`OI-PRIV-82` Q8 A; the user's answer P2 A), and no era. Predictions are keyed on
   the helmet, not on an owner, so a new owner's answer carries whatever earlier eras' records fed the model and nothing
   of those records (`OI-PRIV-105` Q5, advice only). A module is named only by its `module_ref`, which the helmet resolves
   (`REQ-FWHUB-143`); the fleet holds no [UID](GLOSSARY.md#uid) (`MODREF-01`).
4. **The wire form, `NP-PREDICTIONS-V1`** (`common/npps-core/src/predictions.rs`, whose header is its layout; `CLAUDE.md`
   §22): the magic `NPPF` and a format byte, the entry count in one byte, and the entries, each with its fields in a fixed
   order, the text fields as length-prefixed ASCII within `REQ-SHDR-26`'s column widths. The content type is
   `application/octet-stream`. **The entries are in one order**, by the bytes of their part and fault, whatever order the
   database gave the rows in, so the order says nothing and a repeated part and fault is seen. A list holds at most 255
   entries (`UC-470`). A set the form cannot carry is not cut down to one it can: that upload's `200` has no list and the
   ingest counts it (`no_list`). A reader refuses a list it cannot read whole, keeps the set it held, and shows nothing
   from the refused list. The hub checks a list by the same rules, held to the core's by the lists in
   `common/testdata/predictions-golden.json`.
5. **Padding.** The answer is padded to a multiple of 1 KiB, as the request is (`UC-097`), so the relay, which sees the
   sealed answer's length beside the phone's address, cannot count a helmet's predicted faults. The core pads every
   response as it pads every request (`common/npps-core/src/ohttp.rs`; RFC 9292 §3.8 allows trailing zeros), so an answer
   with no list, one with an empty list and one with a few faults are one length. A list longer than about 1 KiB takes a
   second bucket, and the relay then learns that the helmet has more than some twenty predicted faults.
6. **Authentication.** The answer is the Oblivious HTTP response to the upload (RFC 9458 §4.4): sealed under a key derived
   from that one request's ephemeral secret, which only the phone that sealed the request and the holder of the gateway's
   key can derive. So a list the app opens comes from the gateway, answers this upload and was not changed by the relay or
   the network (`CLAUDE.md` §23). This is built and tested for the status (`FleetOhttp.open`); the body is the same
   message. **What it does not cover:** the gateway reads everything by design, so the gateway, or anyone holding its key,
   can write any list. Whether the list also needs an end-to-end signature by a key the prediction service holds, which
   would also let the helmet check a list an app writes to it, is the cryptography reviewer's question (`OI-EMMC2-02`).
   No construction is chosen here, and no code for one is written before that review.
7. **The gateway passes the answer's body on** (`infra/fleet/gateway/src/lib.rs`): it seals the ingest's body and content
   type with the status, and writes no log of either. It passes on a body of the list's content type and no other, and
   only one that arrived whole: an answer cut short is a sealed `502`, and the phone, which then keeps its record, sends
   it again.
8. **While the ingest answers every upload `503`** (`REQ-SHDR-16` (c), until `OI-PRIV-122`), no answer carries a list. The app
   keeps the staged record and the set it last held, and no prediction reaches any helmet. How the app presents that is
   `NP-SW-001`'s.
9. **What the fleet learns.** Nothing new: the answer goes back on the exchange the upload already made, and the ingest
   records nothing of what it returned. A helmet whose app never uploads gets no predictions, and nothing about it is
   predicted anyway, because the fleet has no record of it.

### 3.4 Infrastructure setup

1. **Private DNS:** add an A/CNAME record for `fleet.neurone.internal` in your private DNS zone pointing to the fleet service host. The `.internal` TLD is not publicly routable — this is intentional.

2. **Server:** provision an HTTPS server (nginx, Caddy, or a cloud API gateway). Minimum spec for T1 at 10,000 devices: 2 vCPU, 4 GB RAM, 500 GB block storage.

3. **Database:** PostgreSQL, loaded from `ci/shdr/shdr_fleet_schema.sql` as it stands (checked by `shdr-schema-ci.yml`). **Not keyed by a timestamp:** SHDR holds no time finer than a month (`REQ-SHDR-11`). Rows are keyed by a random [UUID](GLOSSARY.md#uuid) (`gen_random_uuid()`), never a sequence, and ordered only by per-device counters (`session_index`, `gap_index`); every date is the first of a month, the manufacture dates included. **Run it with `track_commit_timestamp = off`** (the PostgreSQL default), so the server records no commit time per row (`OI-PRIV-53`). A different engine (ClickHouse, say) does not carry the schema's CHECKs and is not a drop-in: it would need the same constraints shown to hold. *Corrected 2026-11-22: this item said "keyed by `(device_token, session_timestamp)`", which put a per-session clock beside the token.* What the database still records on its own, the insert order in each row's `xmin` and `ctid`, is removed by item 5, the batching (`OI-PRIV-76`).

4. **Upload gate:** the app uploads a helmet's staged record only when that helmet's warranty owner has consented on this install (`FleetUploadGate`; consent is per helmet, `REQ-SHDR-08`, and the owner is not assumed to be the wearer, `CLAUDE.md` §6.0), and only when the hub notifies that an upload is pending (`SHDR_UPLOAD_STATUS` `0x01`). When it notifies is the hub's to decide; the app does not check the power source. The fleet server should enforce that a token was seen before (i.e. registered during warranty onboarding) and reject unknown tokens to prevent blind data injection. **The mechanism is §3.3e (2): the registry's live-token list (ruled 2026-12-09; built, not deployed, `OI-PRIV-109`, `REQ-SHDR-16`).**

5. **The ingest stages sealed and writes monthly batches, never upload by upload (deployment rule; `REQ-SHDR-14`, `REQ-SHDR-15`, `OI-PRIV-76`).** PostgreSQL gives every row a transaction ID (`xmin`, in commit order across the database) and a physical position (`ctid`), and anyone who can run [SQL](GLOSSARY.md#sql) reads both, frozen or not; `VACUUM FULL` and `CLUSTER` keep `xmin`. An ingest that writes each upload in its own transaction therefore orders every device's dockings within a month and groups one docking's rows in every table, and any outside time anchor turns that into a date. The ingest is `infra/fleet/ingest` (Rust; the SQL half is `shdr_batch_writer.sql`, loaded after the schema). It works like this:
   - **Arrival.** The record is parsed into rows, every row is given the header's token, and the rows are checked against the SHDR tables' constraints in the session's temporary tables, which PostgreSQL never writes to the [WAL](GLOSSARY.md#wal). The record is then sealed (AES-256-GCM, the shared core's `sealValue`) under that month's key and stored as one row of `np_stage.sealed`: the month and the ciphertext, padded to 1 KiB, nothing else. **What is sealed is the record as it arrived, with its token** (Rev 28; `OI-PRIV-123` (6), the user's choice of 2026-12-26), not the rows it parses into: the hub writes every record at one length (`REQ-FWHUB-152`; the user, 2026-12-31; 5,120 bytes today), so every upload is staged at one length whatever tables it carries, where its rows as JSON would not be. The batch parses it again after opening it, so an ingest that reads a new schema revision is deployed only after every month staged under the old one is written; a staged record that no longer parses stops its month, which then keeps its staging and its key. `200` is sent only after that commits, so a crash afterwards loses nothing. A record the tables refuse is `400` and is not stored; the phone keeps it and sends it again at its next connection, as after any answer that is not `2xx`.
   - **The month's batch.** After the month ends, one transaction writes the whole month into the SHDR tables, so every row it writes carries one `xmin`. It first opens every sealed row a chunk at a time only to learn its device (the token the staged record begins with), then deals the devices at random into parts of about 10,000 uploads (`UC-417`), never by arrival; for each part it shuffles the uploads, opens, parses and loads them a chunk of 128 at a time, and writes them into the SHDR tables in random order (`INSERT … SELECT … ORDER BY random()`), with every month column set to the batch month. A device's uploads are all in one part, because the merges below are per device; a device found in two parts is refused and nothing is written. When the parts together have loaded every sealed row of the month, it records the month as written and deletes its sealed rows. Then the month's key is destroyed (`OI-FLEET-03`, `REQ-SHDR-14` (h)). A failure, or a sealed row that does not open, writes nothing and keeps both. A transaction staging at midnight holds its month until it commits, so the batch never misses it, and staging into a written month is refused.
   - **Merges ignore arrival order.** Every upload carries one `devices` row, whose `(session_count, usb_c_insertion_count)` orders that device's uploads. A one-row-per-key table (`module_life`, `module_inventory`, `socket_life`, `socket_part_type_wear`, `consumable_counts`, `module_rotation_advice`) takes each key from the newest upload carrying it, and an upload older than the newest already stored for its device (a second phone that held it) changes none of those rows. Grow-only counters merge by `GREATEST`. `module_inventory` and `module_rotation_advice` are written in an order that never trips their one-socket-per-module and one-pending-advice indexes partway through. No write is wrapped in an exception handler: a subtransaction has its own `xid`, so its rows would carry their own `xmin`. **A resent upload writes nothing** (`OI-PRIV-76` (d)): the phone sends a record again when its `200` was lost, and an upload carrying the device and the counters of another upload in the batch, or of the device's stored row, is dropped before anything is written, so the twelve append tables with no natural key (`power_telemetry`, `fault_log`, `storage_health` and others) hold its rows once. Nothing is stored to do it. A digest of each record, checked at staging, was not used: stored beside the sealed row, it would outlive the month key and let anyone who rebuilds a record from the SHDR tables match it to its staged row's arrival in an old backup. **Left:** an upload older than the device's newest written one, sent again after the newer one was written (a lost answer on one phone, a newer record from a second phone in between), cannot be told from one never written, and is written twice; telling them apart would need every written pair kept per device.
   - **Why a calendar month and not a count.** A month batch's shared `xmin` says exactly what `ingest_month` says, which every row already carries (`REQ-SHDR-11`). A count would close a batch partway through a month, at a moment set by traffic, and `xmin` would place each row before or after it. A small month is no worse: every row of a batch shares one `xmin` whatever the count.
   - **Why sealed staging.** It is an ordinary logged table, so it survives a crash. Its rows, the WAL, replicas and backups still hold arrival order and arrival time, but of ciphertext that names no device and no table, and the edge already knows when uploads arrive. Destroying the key makes every copy unreadable at once, including copies in backups that no `DELETE` reaches. The test reads the staging table's file and every WAL segment for the device token and finds none, then finds it once the batch writes it.
   - **How long a month's batch takes, measured (`OI-PRIV-76` (c), `OI-FLEET-03`, `UC-244`, `UC-407`).** `infra/fleet/ingest/bench/batch_month.sh` stages a synthetic month on a throwaway PostgreSQL with this item's settings, sealed as the service seals, and runs the service's own batch on it. Each docking is a full snapshot of all 80 sockets plus one session's append rows: 495 rows, about 117 KB of record. On PostgreSQL 16.15, 4 CPUs and 16 GB, 2026-12-20, with the batch in parts (above):

     | Dockings in the month | Batch, all | Parts | Longest statement | Loading the uploads | Writing the parts | Service memory (peak) | Server process (peak) | Temporary tables | WAL | SHDR tables after |
     |---|---|---|---|---|---|---|---|---|---|---|
     | 3,000 (100 helmets × 30) | 91 s | 1 | 14 s | 38 s | 14 s | 0.09 GB | 0.46 GB | 0.25 GB | 0.73 GB | 0.17 GB |
     | 9,000 (300 × 30) | 269 s | 1 | 46 s | 117 s | 46 s | 0.10 GB | 0.46 GB | 0.76 GB | 2.36 GB | 0.53 GB |
     | 30,000 (1,000 × 30) | 876 s | 4 | 59 s | 394 s | 156 s | 0.09 GB | 0.53 GB | 0.88 GB | 8.01 GB | 1.75 GB |

     **What stays flat as the month grows:** the service's memory (one chunk of records, about 0.1 GB), the server process, the temporary tables (one part's) and the longest statement, which is one part's write, 59 s at 10,000 uploads, a tenth of the 600 s the service's PostgreSQL client gives a statement to answer (`infra/pg/src/lib.rs` `IO_TIMEOUT`). A load call of 128 uploads takes about 1.7 s. **What grows, in proportion to the dockings:** the batch's time, about 29 ms a docking at 30,000; the WAL it writes, about 270 KB a docking; and the one statement that does: the finish, which counts and deletes the month's sealed rows, 0.8, 2.3 and 7.8 s, about 0.26 ms an upload. So `UC-407`'s month of 10,000 helmets (300,000 dockings) is about 2.4 hours, 80 GB of WAL written and a finish of about 80 s, every statement inside the bound; the bound would be passed first by the finish, at about 2 million uploads a month. *Before `OI-FLEET-03` (2026-12-15):* the service held the whole month in memory (6.91 GB at 30,000 dockings) and wrote it in one statement (254 s at 30,000, passing 600 s at about 70,000), and the same month took 1,150 s. **One transaction, not one per part:** a part committed on its own would give its rows their own `xmin`, and the order the parts committed in would be visible; in one transaction the parts leave nothing, and because they are drawn by device at random they would order nothing even if they did. The 600 s, the hour and these figures are `UC-244`; the parts and chunks are `UC-417`; the fleet the extrapolation uses is `UC-407`.
   - **The month keys** are 32-byte files in `NP_INGEST_KEY_DIR`, readable by the ingest only. Where the directory lives, who owns it, its backup exclusion and its encryption are item 6. Losing the directory loses the open month's staged uploads.
   - **The server settings are checked by the ingest itself**, on every connection, and it refuses to run when one is wrong: no statement logging (`log_statement = none`, `log_min_duration_statement = -1`, `log_min_duration_sample = -1`, `log_transaction_sample_rate = 0`), no values logged on error (`log_parameter_max_length_on_error = 0`), **`log_error_verbosity = terse`** (at the default, a refused row is logged as `DETAIL: Failing row contains (…)`, device token included), `track_commit_timestamp = off`, no `auto_explain` logging and no `pgaudit.log` for its own session, and `fsync = on` with `synchronous_commit` on, so an upload answered `200` survives a crash. `deploy/postgresql.conf` is the reference that passes.
   - **Access.** The ingest connects over the local Unix socket with peer authentication and holds no password; its PostgreSQL client accepts nothing else. It refuses to run when any role but itself and the superusers can reach `np_stage`, directly, through membership, or through a built-in role such as `pg_read_all_data`. `deploy/roles.sql` is the reference: `np_ingest`, and `np_shdr_reader`, which reads the SHDR tables and never `np_stage`. **Neither holds any right on the predicted faults** (`REQ-SHDR-26` (d), `OI-PRIV-123` (8)): `predictions` is read only by `np_prediction_return`, a second login of the same service for the prediction return (§3.3g), and `predictions_for_claims` only by `np_claims_reader`, granted to each claims handler's own login; each reads that one relation and no other. Until 2026-12-31 `np_ingest`'s grant on every table reached `predictions` too, so the upload path could have written a prediction. `roles.sql` is one transaction, because its grants on every table reach the predictions until its revoke.
   - **What the ingest cannot check, and the deployment must do,** is item 6: the audit of the people who read the fleet database, the key directory, and who holds root; and run the relay and the gateway as different parties (§3.3b).
   - **The record parser reads the hub's format** (Rev 22, `OI-FLEET-02`): `infra/fleet/ingest/src/record.rs` reads format 2 of schema revision K (`NP-FW-HUB-001` §6.12), answers `400` to such a record that breaks the format and `503` to one of a format or revision it does not read (`REQ-SHDR-21`, `REQ-SHDR-22`). It is tested on the records the hub's own writer produced (`common/testdata/shdr-record-golden.json`), staged and written on a real PostgreSQL (`infra/fleet/ingest/tests/ingest.rs`; the SQL layer in `ci/test_shdr_batch_writer.py`, both in CI). The hub writes no record yet: it keeps neither its identity nor a USB-C insertion count, and its transfer to the app is not built (`OI-FLEET-02`).

6. **What the ingest cannot check: the deployment rules for its database (deployment rule; `REQ-SHDR-23`, `OI-PRIV-76` (b)).** The ingest reads the server settings it can see (item 5). The rest are in the reference files in `infra/fleet/ingest/deploy/`, which `ci/test_fleet_db_deploy.py` holds to these rules, as text and on a live PostgreSQL with pgaudit, in CI. `NP-MAN-OPS-001` §9 has the steps, the checks and the record a deployment keeps.
   - **Every read and write by a person is audited, and an arriving upload never is.** pgaudit's object auditing (`pgaudit.conf`, `audit.sql`) logs a statement on a table when its audit role, `np_auditor`, holds the privilege the statement uses. `np_auditor` holds every privilege on the SHDR tables. On staging it holds only what the month's batch uses once a month: `SELECT` and `DELETE` on `np_stage.sealed` and the writes on `np_stage.batches`. It never holds `INSERT` on `np_stage.sealed` or `SELECT` on `np_stage.batches`, which every upload uses: a line per upload would date every arrival, the order item 5 removes. Session auditing stays off (`pgaudit.log = 'none'`, which the ingest also requires of its own session). Each line says who (`log_line_prefix` with `%u`), when, which table, the kind of statement and the number of rows, and holds no statement text and no values (`pgaudit.log_statement = off`, `pgaudit.log_parameter = off`): a reader's `WHERE` clause can name a device token, and `NP-ANALYTICS-001` §7.7 keeps query values out of its read log for the same reason. `np_auditor` cannot log in, is granted to nobody and has no right on the `np_stage` schema, so the ingest's own access check still passes. **One login is left out:** `np_prediction_return` has no audit role (`ALTER ROLE … SET pgaudit.role = ''`, which applies at login), because the prediction return reads `predictions` at every admitted upload, and a line for each would date every arrival. It can read nothing else, and everyone else's read of `predictions`, a superuser's included, is audited. `roles.sql` and `audit.sql` run again after every schema change. **Shown on a live server:** a reader's `SELECT` is logged under the reader's name without the token it named; staging an upload logs nothing; a superuser's `SELECT` on staging is logged; the month's batch is logged, naming no device; the prediction return's read logs nothing, and a claims handler's read of `predictions_for_claims` is logged under their name.
   - **Who keeps and reviews the audit log: `NP-ANALYTICS-001` §7.7's policy, applied to this log.** The server log, with the key directory's access lines, goes off the host to write-once storage with a deletion lock, owned by the Privacy Lead; the people who run the database can neither edit nor delete it. It is kept 12 months from each entry and then deleted ([CNIL](GLOSSARY.md#cnil) deliberation 2021-122 and the UK [NCSC](GLOSSARY.md#ncsc), as §7.7 cites them). The Privacy Lead reviews it at least quarterly (`UC-405`), and whenever a line shows what should never happen: a read of `np_stage` outside a month's batch, a write to the SHDR tables by anyone but `np_ingest`, an access to the key directory, or a superuser session.
   - **The month keys.** `NP_INGEST_KEY_DIR` (reference `/var/lib/neurone-fleet-ingest/keys`, `ingest.env`) belongs to the ingest's own OS account, `np-ingest`, mode `0700`. That account is not `postgres` and not in its group. The directory is outside PostgreSQL's data directory, so no database backup takes it; on its own encrypted file system, because overwriting a file does not erase it from a copy-on-write or wear-levelled disk; and in the host's backup exclusion list (`backup-exclude.txt`), because a backed-up key outlives its destruction and opens every copy of its month's staging. Every access to it by another account, root's included, is logged by the kernel audit (`month-keys.rules`) and forwarded with the database's log. The ingest's own reads are left out: it reads the key at every upload.
   - **Superusers and root.** No person has a PostgreSQL superuser login; the only superuser is the bootstrap role `postgres`, reached by peer authentication from the host's `postgres` account. pgaudit's README says superusers cannot be reliably audited ("Caveats"; settings are the superuser's to change), so the rule is few of them rather than an audited one. A superuser's file access (`pg_read_binary_file`, `COPY … FROM PROGRAM`) runs as the `postgres` OS account, which cannot open the key directory. **So the one account that reaches both staging and the keys is root on the host.** Root is held by at most two people, named, each approved by the CEO before access is given and recorded in the deployment's change log (`UC-406`); schema and role changes are theirs, as `postgres`.
   - **What remains.** Root can read `np_stage`'s files and the open month's key, and so the open month's arrival order and times, and can stop the kernel audit before doing it; a superuser can turn off its own session's pgaudit. The audit shows such access only when the person does not stop it first. Nothing recovers a written month's order once its key is destroyed.

### 3.5 TLS and SPKI pinning — pre-launch actions

The phone connects to the relay and to no other fleet host, so it pins the relay's certificate (§3.3b): `FleetConfig.PINNED_SPKI_HASHES` in `common/core`, one definition for every app, read by the pinned transport of each platform that uploads (`PlatformServices.fleetTransport`: OkHttp on Android, `NSURLSession` on iOS, the [JDK](GLOSSARY.md#jdk)'s client on the desktop; `REQ-SHDR-04`). The browser cannot pin and has no fleet upload. The study request calls are to use the same relay host and the same pins (`PortalConfig`, §3.3f). Placeholder hashes ship in the app; they match nothing real, so all fleet uploads fail until replaced.

**Before launch:**

```bash
# The ingest edge (§3.3b): a certificate for fleet.neurone.internal from the fleet's internal CA.
# Only the gateway connects to it and trusts that CA (INGEST_TLS_CA_FILE); the phone never sees it.
#
# The relay: its certificate, from the relay's operator. Derive its SPKI SHA-256 hash;
# a pin is "sha256/" followed by the output:
openssl x509 -in relay-cert.pem -pubkey -noout \
  | openssl pkey -pubin -outform der \
  | openssl dgst -sha256 -binary \
  | base64
```

**An Android release build refuses the placeholders (Rev 3, privacy review Finding 9); an iOS or desktop release build does not.** The placeholders fail closed, so a release built with them looks fine and uploads no SHDR record, ever. The Android `assembleRelease` / `bundleRelease` tasks depend on `checkReleaseFleetPins` (`app/android/app/build.gradle.kts`), which runs `bun scripts/check-release-pins.ts --release`; it fails naming the file while any pin is one repeated character or the gateway key is empty. The iOS Release pre-build phase that also ran it was in the Swift app's project (`app/ios/project.yml`) and was retired with it: the shared app's iOS host (`app/NeurOneUI/iosApp/project.yml`) and the desktop packaging (`app/NeurOneUI/desktop`) do not run it, so on those two the release gate of `REQ-SHDR-04` is not met today. Debug builds and CI are unaffected. The pins are in one place, `FleetConfig.PINNED_SPKI_HASHES`, which every app reads. The gate does not check that a real-looking pin matches the real certificate.

Replace the placeholders in `FleetConfig.PINNED_SPKI_HASHES` with at least two pins: the relay's current key and one backup (for zero-downtime key rotation). The backup should correspond to a pre-generated key pair held offline.

---

## 4. OTA firmware distribution — `firmware.neurone.life`

> **Which apps use this host.** The host's name is the user's (2026-12-12): a subdomain of `neurone.life`,
> so no domain is registered for it. Since the user's ruling B
> (2026-12-10), the Android and iOS apps carry the firmware inside the app release and fetch nothing
> from this host (`NP-SW-001` `REQ-SW03-74`). Which apps fetch from it, and how, is open
> (`OI-OTA-01`): the desktop and browser apps have no firmware source yet. The client this section
> describes, the Swift `FirmwareUpdateService` with its manifest model and its pins, was retired with
> the Swift app (`app/ios` is deleted), and the shared app has no network source and no pins
> (`UC-102`, retired). §4.2's client and §4.6 therefore describe no current code.

**Source file:** none. No current code names this host (the note above).  
**Related:** the shared app's firmware update, which reads the §4.4 manifest and the image from its own release: `FirmwareManifest`, `BundledFirmwareSource` and `FirmwareConfig` in [`common/core/src/commonMain/kotlin/life/neurone/core/ota/FirmwareUpdate.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/ota/FirmwareUpdate.kt), driven by `OtaManager` in [`app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ota/OtaManager.kt`](../app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ota/OtaManager.kt).

### 4.1 Purpose

The app periodically fetches a manifest from `firmware.neurone.life` to check whether a hub firmware update is available. If a newer version exists, the app downloads the signed `.npfw` binary and transfers it to the hub over [BLE](GLOSSARY.md#ble). The hub independently verifies the Ed25519 signature before flashing (dual-layer security: TLS pinning on the download + Ed25519 on the image).

### 4.2 Architecture

```
iOS App (FirmwareUpdateService)
  │
  ├── GET /manifest.json  ─────────────────────────────────→ CDN origin
  │   No device ID, no version, no auth. Identical for all clients.
  │   Response: FirmwareManifest JSON (see §4.4)
  │
  └── GET /firmware/main-<version>.npfw  ─────────────────→ CDN origin
      Static path derived from version string only.
      Response: Ed25519-signed binary firmware image
                (verified by hub before flashing — NP-FW-EMMC-001 Rev 1 §8)
```

**Privacy design:** all requests are anonymous. The [CDN](GLOSSARY.md#cdn) receives no user, device, or session identifier. The manifest [URL](GLOSSARY.md#url) is the same for every client. Download URLs are deterministically derived from the version string in the manifest; no presigned or personalised URLs are used.

### 4.3 Domain and CDN setup

1. **No domain to register:** the host is a subdomain of `neurone.life` (§2).

2. **Create a CDN distribution** ([AWS](GLOSSARY.md#aws) CloudFront, Cloudflare R2, Fastly, or [GCS](GLOSSARY.md#gcs) with custom domain):
   - Object storage origin bucket: `neurone-firmware` (or equivalent)
   - Create a CNAME: `firmware.neurone.life` → CDN distribution domain

3. **Enable HTTPS** on the CDN distribution. Obtain a TLS certificate for `firmware.neurone.life` (e.g. ACM on AWS, or Cloudflare Universal SSL).

4. **Public read access:** all objects under `/manifest.json` and `/firmware/` must be publicly readable (no auth required — privacy design decision, see §4.2).

5. **Cache headers:**
   - `manifest.json`: `Cache-Control: no-cache` or short TTL (30–60s) so clients see the latest version promptly.
   - `firmware/*.npfw`: long TTL (e.g. `immutable, max-age=31536000`) — a given version never changes.

### 4.4 Manifest format

The manifest is a JSON object at `https://firmware.neurone.life/manifest.json`. The shared app decodes the same format as `FirmwareManifest` (`common/core`, `FirmwareUpdate.kt`), from the `firmware/manifest.json` its release carries; no current code fetches it from this host.

```json
{
  "version":              "1.2.3",
  "releaseDate":          "2026-06-14",
  "imageSizeBytes":       2097152,
  "sha256Hex":            "a3f1...e9b2",
  "ed25519KeyFingerprint":"c7d0...8812",
  "isSafetyMCUFirmware":  false,
  "releaseNotes":         "Fixes cardiac interlock lockout wrap bug (OI-SW01-M05-06)."
}
```

| Field | Type | Description |
|-------|------|-------------|
| `version` | String | Semantic version `major.minor.patch`. Must parse as three non-negative integers. The hub's [GATT](GLOSSARY.md#gatt) `firmware_version` characteristic encodes this as a uint32 LE: bits [23:16]=major, [15:8]=minor, [7:0]=patch. |
| `releaseDate` | String | [ISO 8601](GLOSSARY.md#iso-8601) date, `YYYY-MM-DD`. The shared app checks the form only (`FirmwareManifest.toFirmwareImage`), and offers no update from a manifest whose date or version is malformed. |
| `imageSizeBytes` | Int | Exact byte count of the `.npfw` binary. The app validates download size matches before transferring to hub. |
| `sha256Hex` | String | Lowercase hex [SHA-256](GLOSSARY.md#sha-256) of the `.npfw` binary. Used by the hub for post-transfer integrity check. |
| `ed25519KeyFingerprint` | String | Hex fingerprint of the Ed25519 public key used to sign this image. Shown to the user in the OTA confirmation screen before they approve the update. |
| `isSafetyMCUFirmware` | Bool | `true` if this image targets the [STM32G071](GLOSSARY.md#stm32g071) [Safety MCU](GLOSSARY.md#safety-mcu). Safety MCU updates trigger a separate explicit user confirmation flow (per NP-FW-EMMC-001 Rev 1 §8). |
| `releaseNotes` | String | Plain-text release notes shown to user. Keep concise — the OTA [UI](GLOSSARY.md#ui) card has limited vertical space. |

### 4.5 Firmware image path convention

Images are hosted at:
```
https://firmware.neurone.life/firmware/main-<version>.npfw
```

Example: `https://firmware.neurone.life/firmware/main-1.2.3.npfw`

The file is the Ed25519-signed binary produced by the secure build pipeline (manufacturing root key — see NP-FW-EMMC-001 Rev 1 §8.1 and `firmware/bootloader/src/np_signature.c`). The manufacturing root Ed25519 private key must be stored in an [HSM](GLOSSARY.md#hsm) and never exposed in CI.

**Signing workflow:**
```bash
# Build the unsigned firmware binary
cmake --build build/ --target np_main_processor_fw

# Sign with manufacturing root private key (HSM-backed in production)
openssl pkeyutl -sign -inkey mfg_root_private.pem -rawin \
  -in firmware.bin -out firmware.sig

# Append 64-byte signature to binary (format expected by np_signature.c)
cat firmware.bin firmware.sig > main-1.2.3.npfw

# Upload to CDN
aws s3 cp main-1.2.3.npfw s3://neurone-firmware/firmware/main-1.2.3.npfw \
  --cache-control "immutable, max-age=31536000"
```

### 4.6 TLS and SPKI pinning — pre-launch actions

No current code pins this host. The Swift `FirmwarePinningDelegate` and its placeholder hashes were retired with the Swift app, and the shared app's `FirmwareConfig` holds no host and no pins (`UC-102`, retired). The steps below are for the client that will fetch from the host, once `OI-OTA-01` settles which apps do (the note at the top of §4).

**Before launch:**

```bash
openssl s_client -connect firmware.neurone.life:443 2>/dev/null \
  | openssl x509 -noout -pubkey \
  | openssl pkey -pubin -outform DER \
  | openssl dgst -sha256 -binary \
  | xxd -p -c 256
```

Pin the resulting hashes in that client, at least two (active + backup key). `FirmwareUpdateService.pinnedSPKIHashes`, where they went before, was retired with the Swift app.

---

## 5. Consumable shop — `neurone.life`

**Source file:** [`common/core/src/commonMain/kotlin/life/neurone/core/consumable/ConsumableModels.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/consumable/ConsumableModels.kt) (`ConsumableKind.shopSlug`, `ConsumableKind.orderUrl`); the Order button is in [`app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/ConsumablesScreen.kt`](../app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/ConsumablesScreen.kt)

### 5.1 Purpose

When the SHDR consumable count crosses a threshold, the app shows a reminder, as a notification where the platform's app has one (`ReminderNotifier`: Android, iOS, the desktop). The notification carries no link: each consumable on the Consumables screen has an **Order** button, which opens its product page on `neurone.life` in the system's browser. This is the primary consumable [MRR](GLOSSARY.md#mrr) driver (CLAUDE.md §2.3: intranasal sleeves drive $19/month subscription revenue).

### 5.2 URL routing

The app builds each URL from `ConsumableKind.shopSlug`, a fixed string per kind: `https://neurone.life/consumables/<slug>` (`ConsumableKind.orderUrl`). A slug does not depend on the enum's order, so reordering or inserting kinds changes no link; a new kind needs its slug and its product page, added together. (This document's first issue gave integer paths, `/consumables/0` to `/consumables/3`, from `ConsumableKind.rawValue`; the Swift app replaced them with these slugs on 2026-06-15, and the shared app kept them.)

| URL path | `ConsumableKind` | Product | Price |
|----------|------------------|---------|-------|
| `/consumables/intranasal-sleeves` | `INTRANASAL_SLEEVES` | Intranasal Sleeves | $19 / 30-pack or $19/mo subscription |
| `/consumables/electrode-hydrogel-tips` | `ELECTRODE_HYDROGEL` | Electrode [Hydrogel](GLOSSARY.md#hydrogel) Tips | $12–16 / 8-pack or $9.99/mo subscription |
| `/consumables/vns-clip-pads` | `VNS_PADS` | [VNS](GLOSSARY.md#vns) Clip Pads | $8 / 2-pack |
| `/consumables/audio-cup-foam` | `AUDIO_CUP_FOAM` | Audio Cup Foam | $24 / set |

Each path must return `200 OK` with the correct product page before TestFlight beta. A `404` silently breaks the Order button: the app opens the link and checks nothing about the page, so a broken path is missed without pre-launch testing.

### 5.3 Domain setup

1. **Register `neurone.life`** (and defensive registrations: `.co`, `.io`, `.health`, `.care`).
2. **Configure DNS:** point `neurone.life` to your e-commerce platform or web server.
3. **HTTPS:** required — every link the app opens is `https://` (`ConsumableKind.orderUrl`).
4. **E-commerce platform:** Shopify, WooCommerce, or custom. The URL path structure `/consumables/<slug>` (§5.2) must be configured as a route in whatever platform is used.
5. **Subscription setup:** intranasal sleeves and electrode tips have monthly subscription options (CLAUDE.md §2.3). Configure recurring billing before T1 launch (Shopify Subscriptions, ReCharge, or equivalent).

### 5.4 Pre-launch checklist

- [ ] `https://neurone.life/consumables/intranasal-sleeves` returns 200, shows Intranasal Sleeves product page with $19 price and subscription option
- [ ] `https://neurone.life/consumables/electrode-hydrogel-tips` returns 200, shows Electrode Hydrogel Tips product page
- [ ] `https://neurone.life/consumables/vns-clip-pads` returns 200, shows VNS Clip Pads product page
- [ ] `https://neurone.life/consumables/audio-cup-foam` returns 200, shows Audio Cup Foam product page
- [ ] Each page renders correctly when opened from the app's Order button on an Android phone and on an iPhone (not just in a desktop browser)
- [ ] Subscription billing configured for `/consumables/intranasal-sleeves` ($19/mo) and `/consumables/electrode-hydrogel-tips` ($9.99/mo)

### 5.5 Future-proofing the URL scheme

Done. The slug scheme this section proposed is in place (§5.2): the `ConsumableKind.shopSlug` property it named replaced the integer paths in the Swift app on 2026-06-15, a day after this document's first issue, and the shared app kept it. A new consumable type needs its slug and its product page, added together.

---

## 6. Analytics — PostHog EU cloud

**Source file:** [`common/core/src/commonMain/kotlin/life/neurone/core/analytics/PostHogAnalyticsBackend.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/analytics/PostHogAnalyticsBackend.kt), with the host and the token each app's build supplies in [`AnalyticsHost.kt`](../common/core/src/commonMain/kotlin/life/neurone/core/analytics/AnalyticsHost.kt) (`AnalyticsConfig`)  
**Related:** [`docs/np_app_telemetry_001.md`](np_app_telemetry_001.md), [`docs/np_analytics_001.md`](np_analytics_001.md)

### 6.1 Two deployment options

The code names no analytics host: each app's build supplies the host (`ANALYTICS_HOST`, a bare host name) and the project token (`POSTHOG_PROJECT_TOKEN`), and a build without both sends nothing (§6.2 item 3; `REQ-SW03-20`, `REQ-SW03-25`). **PostHog EU cloud** (`eu.i.posthog.com`) is one value the host can take. A separate self-hosted PostHog deployment specification exists in `docs/np_analytics_001.md` (NP-ANALYTICS-001 Rev 1). **The app sends its erasure requests to the same host:** when a person withdraws research analytics, it posts their old ID to `/np/erase` there (`AnalyticsErasureQueue`, `REQ-SW03-19`), a route that only the self-hosted stack's erasure relay serves (`NP-ANALYTICS-001` §7.6). PostHog EU cloud has no such route, so on that option the app's erasure requests reach nothing that erases.

| Option | Host | DPA required | Data residency | When to use |
|--------|------|-------------|----------------|-------------|
| **PostHog EU cloud** | `eu.i.posthog.com` | Yes — PostHog's DPA | EU (by default) | Fastest path to TestFlight beta; the app's erasure requests are not served there (above) |
| **Self-hosted PostHog** | Your server | No third-party DPA | Your EU server | Preferred for [T2](GLOSSARY.md#t2) clinical cloud; eliminates third-party DPA (STEP-05 in NP-PRIV-REM-001) |

**For TestFlight beta:** use PostHog EU cloud (fastest setup). **For T1 launch:** decision pending — if self-hosted is not deployed before launch, execute PostHog's DPA before any EU/EEA user activates the app.

### 6.2 PostHog EU cloud setup

1. **Create a PostHog EU account** at [https://eu.posthog.com](https://eu.posthog.com) (not `us.posthog.com` — EU data residency is required under [GDPR](GLOSSARY.md#gdpr) Art. 44 for EU/EEA users).

2. **Create a project:** name it "NeurOne App". Note the Project API Key (format: `phc_<chars>`).

3. **Configure the build settings:** every app reads the host and the token from its build, never from source (`AnalyticsConfig`); either one missing, or left unexpanded, turns analytics off on that build. **Never commit the token.** The SwiftLint rule that refused one in source (`no_hardcoded_secret`, ISC-9 of the retired `NP-APP-ISA-001`) went with the Swift app, and no check in this repository replaces it.

   | App | Reads | Set by |
   |-----|-------|--------|
   | Android | `BuildConfig.ANALYTICS_HOST`, `BuildConfig.POSTHOG_PROJECT_TOKEN` | `ANALYTICS_HOST` and `POSTHOG_PROJECT_TOKEN` in the environment or as Gradle properties (`app/android/app/build.gradle.kts`) |
   | iOS | the Info.plist keys `AnalyticsHost`, `PostHogProjectToken` | the `ANALYTICS_HOST` and `POSTHOG_PROJECT_TOKEN` build settings (`app/NeurOneUI/iosApp/project.yml`), set locally in `Signing.local.xcconfig`, which git ignores |
   | Desktop | the system properties `neurone.analytics.host`, `neurone.analytics.token`, else the environment variables `ANALYTICS_HOST`, `POSTHOG_PROJECT_TOKEN` | the environment; the desktop packaging does not set the properties yet |
   | Browser | nothing | none: the browser sends no analytics (`REQ-SW03-25` (e)) |

   - **CI (GitHub Actions):** add `ANALYTICS_HOST` and `POSTHOG_PROJECT_TOKEN` as repository secrets and pass them to each release build's environment. No workflow does yet.

4. **PostHog project settings (UI):** after account creation, navigate to Project Settings and confirm:

   | Setting | Required value |
   |---------|---------------|
   | IP address collection | Mask full IP address |
   | Session recording | Disabled |
   | Autocapture | Off |
   | Heatmaps | Off |
   | Event retention | 90 days |
   | Person retention | 90 days |

5. **Server-side property filter:** install the PostHog "Property Filter" transformation (Data Pipeline → Transformations). Add all prohibited properties from `NP-APP-TELEMETRY-001 Rev 2 §3` to the denylist. Full property list: see `docs/np_analytics_001.md §8.2`.

6. **Execute PostHog DPA:** download and sign PostHog's [Data Processing Agreement](GLOSSARY.md#data-processing-agreement) from your account settings before any EU/EEA user data flows through the account. File with NP-LEGAL.

### 6.3 Token flow (no source changes needed)

```
PostHog dashboard
  → Project API Token: phc_xxxxx, and the ingestion host
       ↓
Build settings: ANALYTICS_HOST=<host>, POSTHOG_PROJECT_TOKEN=phc_xxxxx (§6.2 item 3)
       ↓
Each app's build turns them into AnalyticsConfig(host, projectToken)
  (Android: BuildConfig; iOS: Info.plist AnalyticsHost, PostHogProjectToken; desktop: system properties or environment)
       ↓
AnalyticsHost.baseUrl(host) → https://<host>   (a bare host name only; anything else gives no URL, and nothing is sent)
       ↓
PostHogAnalyticsBackend → POST https://<host>/capture/
AnalyticsErasureQueue   → POST https://<host>/np/erase
```

### 6.4 Migrating to self-hosted

When the self-hosted stack (NP-ANALYTICS-001 Rev 1, `docs/np_analytics_001.md`) is deployed in an EU region:

1. Obtain the self-hosted PostHog project API token (from the self-hosted UI)
2. Update the `POSTHOG_PROJECT_TOKEN` build variable to point to the new token
3. Set `ANALYTICS_HOST` to the self-hosted host, a bare host name (e.g. `analytics.neurone.internal`); the code names no host (`REQ-SW03-20`)
4. No source changes required: the app calls PostHog's capture API itself, with no vendor [SDK](GLOSSARY.md#sdk) (`PostHogAnalyticsBackend`), and the self-hosted stack serves the erasure route the app already uses (`NP-ANALYTICS-001` §7.6)

---

## 7. Master pre-launch infrastructure checklist

### TestFlight beta (required before any external tester)

- [ ] **Analytics:** PostHog EU account created; `ANALYTICS_HOST` and `POSTHOG_PROJECT_TOKEN` set in CI secrets; property filter installed; DPA executed
- [ ] **Consumables shop:** all four `/consumables/<slug>` paths (§5.2) return 200 with correct product pages on `neurone.life`; tested from the app's Order button on a physical Android phone and iPhone

### T1 launch (required before App Store and Google Play submission)

- [ ] **Fleet:** `fleet.neurone.internal` server provisioned; `POST /v1/shdr` endpoint operational; the relay's SPKI hashes derived and replaced in `FleetConfig.PINNED_SPKI_HASHES` (§3.5); no-join CI test passing (OI-EMMC2-07)
- [ ] **OTA:** `firmware.neurone.life` CDN live; first signed `manifest.json` uploaded; first `.npfw` binary uploaded; SPKI hashes derived and pinned in the client that fetches from the host, once `OI-OTA-01` settles which apps do (§4.6; no current code pins it); OTA tested end-to-end on physical device
- [ ] **Consumables shop:** subscription billing configured for intranasal sleeves ($19/mo) and electrode tips ($9.99/mo)
- [ ] **PostHog:** PostHog DPA executed (if still on EU cloud) or self-hosted stack deployed in EU region
- [ ] **Trademark clearance:** `neurone` cleared before domains are publicly associated with marketing material (docs/status/pending-decisions.md §13.1)

---

## 8. Related documents

| Document | Relationship |
|----------|-------------|
| `docs/np_fw_emmc_001.docx` (NP-FW-EMMC-001 Rev 1) | SHDR partition schema; dual-bank OTA bootloader protocol |
| `docs/np_fw_emmc_002.md` (NP-FW-EMMC-002 Rev 1 §A) | Warranty token architecture; no-join rule for fleet DB |
| `docs/np_app_telemetry_001.md` (NP-APP-TELEMETRY-001 Rev 2) | Permitted/prohibited analytics event properties; `engagement_tier` enum |
| `docs/np_analytics_001.md` (NP-ANALYTICS-001 Rev 1) | Full self-hosted PostHog deployment specification |
| `docs/np_priv_rem_001.md` (NP-PRIV-REM-001) | STEP-05 (analytics DPA), STEP-19 (EU data residency for T2 cloud) |
| `docs/np_app_roadmap_001.md` (NP-APP-ROADMAP-001 Rev 2) | iOS app development phases; OTA Watch app phases |
| `docs/np_sw_001.md` (NP-SW-001) | The shared app's requirements, among them the analytics host as a build setting (`REQ-SW03-20`) and one analytics implementation in common code (`REQ-SW03-25`). The retired iOS app's ISA that this row named before (`app/ios/ISA.md`: ISC-3/8/9, SwiftLint enforcement; ISC-157, a single PostHog integration point) is `docs/superseded/np_app_isa_001.md` |

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 7 | 2026-11-21 | NeurOne Software Engineering | **§3.3a: the fleet edge's logs delete every request header, and the edge removes nine client-address headers before the ingest service, not two (`OI-PRIV-51`, `REQ-SHDR-06`).** |
| 8 | 2026-11-22 | NeurOne Software Engineering | **§3.4: the fleet store is the SHDR schema as it stands, keyed by a random UUID and never by a timestamp (the item said `(device_token, session_timestamp)`), run with `track_commit_timestamp = off`; `OI-PRIV-53`, `OI-PRIV-76`.** |
| 9 | 2026-11-29 | NeurOne Software Engineering | **§3.3b: the hop from the Oblivious HTTP gateway to the ingest is mutual TLS 1.3 (OI-PRIV-49, the principal 2026-11-26, option A; REQ-SHDR-07 (j)). The gateway trusts only the CA it is given, checks the ingest's name, presents a client certificate and has no plain mode; the reference ingest edge requires and verifies a gateway client certificate. The certificates, a separate CA for gateway client certificates, and what it does not protect against (either host, a stolen client key until expiry, classical key exchange under OI-PRIV-73) are stated.** |
| 10 | 2026-12-02 | NeurOne Software Engineering | **§3.3: the error answers now say 400 for a refused record, 415 and 503, and that the app keeps its record after any answer that is not 2xx. §3.4 item 5 (new): the ingest stages each upload sealed under a month key held outside the database and destroyed after the month's batch, writes each closed calendar month in one transaction in random order, merges by each device's own counters, and checks the server's settings and access at every connection (log_error_verbosity = terse among them); the key directory stays out of backups; what the ingest cannot check is listed. Item 3 points at item 5 (REQ-SHDR-14, REQ-SHDR-15, OI-PRIV-76, OI-FLEET-02).** |
| 11 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 12 | 2026-12-06 | NeurOne Software Engineering | **§3.2, §3.3: the ingest still correlates the token with nothing and needs no correlation, while a separate process may link a fleet record to its registered warranty owner (the principal's ruling of 2026-11-29 on `OI-PRIV-55`); §3.3a: the required notice adds that contact; new §3.3d: the warranty-contact process, designed and not built, outside the ingest, under the `NP-FW-EMMC-002` §A.5 role, and only for a registration whose `support_contact_ok` is `TRUE` (`REQ-WARR-01` (c)); the field rulings wait on the principal (`OI-PRIV-82`).** |
| 13 | 2026-12-10 | NeurOne Software Engineering | **§3.3e (new): the warranty registry's edge (pinned HTTPS, no address or header logged, outside the fleet relay) and the live-token list the registry exports one way to the ingest, which refuses any other token with an answer that tells the phone to drop the record; §3.4 item 4 now names it (the user's ruling on `OI-PRIV-104`). Not built (`OI-PRIV-109`).** |
| 14 | 2026-12-10 | NeurOne Software Engineering | **§3.3: the ingest answers `410` for a token not on the registry's live-token list, and the app drops its staged record on it; §3.3e: built (`OI-PRIV-109`) and item (3), the list as built (`NP-LIVE-TOKENS-V1`, written after every change and hourly, stale after 24 hours, `UC-274`); §3.4 item 4: the mechanism is built (`REQ-SHDR-16`). Not deployed; the carriage of the list and the Privacy Lead's sign-off are owed.** |
| 15 | 2026-12-11 | NeurOne Software Engineering | **§3.3f (new): the study request delivery service (`OI-PRIV-68`, `OI-PRIV-69`): its own Oblivious HTTP gateway at `POST /gateway` behind the relay, answers padded to 1 KiB blocks (`UC-340`); how the existing relay reaches it is open (`UC-341`); publishing on a second listener; no push sender (it refuses to publish without one); what it keeps, in a directory of its own, the published requests included and kept with no expiry; the store's total and page size required, with no default; the relay's supersede limit not built.** |
| 16 | 2026-12-11 | NeurOne Software Engineering | **§3.3a: the edges' logs are rolled at 1 MiB as well as by age, because `roll_keep_for` deletes rolled files only (privacy review of `infra/` Finding I4; `UC-335`); the bound is on the active file's size, not its oldest line's age. §3.3b: the relay also serves `GET /keys`, the gateway may hold several keys, and the phone carries a fourth build setting, the key-list public key. §3.3c: built, not deployed (`OI-FLEET-01` (d), `REQ-SHDR-20`): the list's exact bytes and checks, when the phone fetches it (24 hours, `UC-336`), where it keeps it (the per-install key `np.fleet.key-list`), the fallback, the multi-key gateway, the signing tool and its seven-day default window (`UC-337`), and the rotation as numbered steps. Owed: the signing key and its public half in the apps.** |
| 17 | 2026-12-12 | NeurOne Software Engineering | **§1, §2, §4, §7: the firmware host is `firmware.neurone.life` (the user, 2026-12-12, answering GitHub #1381's question 2), replacing `firmware.neurone.ai`.** It is a subdomain of `neurone.life`, so §2 lists it on that domain's row and drops the `neurone.ai` row, and §4.3 registers no domain. §4 opens with a note: since the user's ruling B (2026-12-10) the Android and iOS apps carry the firmware in the app release and fetch nothing from the host (`NP-SW-001` `REQ-SW03-74`), which apps fetch from it is open (`OI-OTA-01`), and the Swift client the section describes is retired with its pins, so §4.2's client and §4.6 describe no current code. The §7 checklist's pin step says the same. |
| 18 | 2026-12-13 | NeurOne Software Engineering | **§1, §3, §4, §5, §6, §7, §8: the document follows the shared Kotlin Multiplatform app (`app/NeurOneUI` over `common/core`) in place of the Swift iOS app it was written for (retired 2026-11-21, `OI-UI-KMP-05`).** The seven references into the deleted `app/ios` now name the current sources (`FleetUploader`, `FleetConfig`, `FleetOhttp`; `FirmwareUpdate.kt`, `OtaManager`; `ConsumableModels`, `ConsumablesScreen`; `PostHogAnalyticsBackend`, `AnalyticsHost`; `NP-SW-001`, with the retired ISA at `docs/superseded/np_app_isa_001.md`), and §4 says that no current code names the firmware host. §3.2, §3.5, §7: the phone pins the relay's certificate, in `FleetConfig.PINNED_SPKI_HASHES`, one definition for every app, where the steps named `SHDRFleetPinningDelegate.pinnedHashes`; only the Android release build runs the release-pin gate, so the gate of `REQ-SHDR-04` is not met on iOS or the desktop. §3.3: `fleet.neurone.life` (`FleetConfig.FLEET_AUTHORITY`) names the same service as `fleet.neurone.internal`, a name inside the sealed request that the gateway never reads, not a second host. §3.4 item 4: the upload gate is the helmet's own warranty-owner consent (`REQ-SHDR-08`) and the hub's upload-pending notice, not a per-install flag and a power check. §4.4: the shared app decodes the manifest as `FirmwareManifest` and checks the date's form. §4.6, §7: no current code pins the firmware host, where the steps named `FirmwareUpdateService.pinnedSPKIHashes`. §5: the shop paths are slugs (`ConsumableKind.shopSlug`, since 2026-06-15), and the Order button is on the Consumables screen and opens the system browser. §6: the analytics host and token are each app's build settings; the app sends erasure requests to `/np/erase` on that host, which PostHog EU cloud does not serve; no check keeps the token out of source since the SwiftLint rule went. |
| 19 | 2026-12-14 | NeurOne Software Engineering | **§3.3b: the reference relay also serves the study request delivery service's three routes, and is built (`infra/fleet/relay/Dockerfile`) as Caddy 2.11.9 with the `caddy-ratelimit` plugin, pinned, kept from holding addresses anywhere but its memory. §3.3f: three gateway routes (`POST /gateway/supersede` for `supersede`, `POST /gateway/subscribe` for `subscribe` and `unsubscribe`, `POST /gateway` for the rest, a call on a route not its own refused inside the seal); the relay is the fleet's, run by its operator; its two per-address limits, on `/portal/supersede` and `/portal/subscribe`, are built into the reference relay (the principal, 2026-12-12), an IPv6 address counted by its /64, the figures the operator's with no default; a request is a JSON descriptor of which the service reads only `expiresOnDay`, refused when unreadable or past and dropped on the first UTC day after it, with the request log rewritten so no sequence number is reused; each request and notice kept with its UTC day; new item 6, `cursors`, where a device starts by age, and the notice-age rule for a device that holds keys (the principal, 2026-12-11).** |
| 20 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 21 | 2026-12-20 | NeurOne Software Engineering | **§3.4 item 5: a resent upload writes nothing, and what is left (`OI-PRIV-76` (d)); how long a month's batch takes, measured, and why the service must stream it (`OI-PRIV-76` (c), `OI-FLEET-03`). Item 6 (new): the deployment rules the ingest cannot check (`REQ-SHDR-23`): pgaudit object auditing through `np_auditor`, never of an upload's staging; the audit log's store, retention and review; the month-key directory; no superuser login and root held by at most two; what remains.** |
| 22 | 2026-12-20 | NeurOne Software Engineering | **§3.3: the body is the record in `NP-FW-HUB-001` §6.12's format, and `503` now means a format or revision the ingest does not read (`REQ-SHDR-22`). §3.4: the record parser reads the hub's format (`OI-FLEET-02`, `REQ-SHDR-21`), tested on the records the hub's writer produced.** |
| 23 | 2026-12-20 | NeurOne Software Engineering | **§3.4 item 5: the month's batch is written in parts of about 10,000 uploads, drawn by device at random and never by arrival, in the one transaction, a chunk of 128 uploads loaded at a time; a device in two parts is refused (`OI-FLEET-03`, `REQ-SHDR-14` (h)). The measurement is rerun: at 30,000 dockings the batch took 876 s (was 1,150), the service 0.09 GB (was 6.91) and the longest statement 59 s (was 254), flat as the month grows; the only statement that grows, the finish's delete, is about 0.26 ms an upload, so `UC-407`'s month runs about 2.4 hours with every statement inside the 600 s (`UC-244`, `UC-417`).** |
| 24 | 2026-12-21 | NeurOne Software Engineering | **§3.3a: the reference edge is run in Caddy and probed as the gateway posts (`ci/test_fleet_edge_live.py`): only a gateway's certificate over TLS 1.3 is admitted, the ingest gets the token and no address, neither log holds the token or an address, other paths are 404. A deployment runs the same probe against its own edge, and the file check against its own Caddyfile, and records them in `NP-MAN-OPS-001` §10 (`OI-FLEET-01` (e), `REQ-SHDR-06` (d)).** |
| 25 | 2026-12-21 | NeurOne Software Engineering | **§3.3a item 3: the ingest route writes no access-log line (`log_skip`), every other request is still logged and a failed upload stays in the runtime log; the retention is the operator's, set for each deployment with its reason (`FLEET_LOG_KEEP`), and the reference has no figure, so Caddy refuses it without one. The former 72 hours and one-week ceiling are retired (`UC-095`). The live check also shows the upload leaves no line, the other path leaves one, and Caddy refuses the file with no retention (`OI-FLEET-01` (f), the user 2026-12-21; `REQ-SHDR-06` (c)).** |
| 26 | 2026-12-21 | NeurOne Software Engineering | **§3.3e (1): the registry edge's routes write no access-log line (`log_skip`), every other request is still logged, and the retention is the operator's, set for each deployment with its reason (`REGISTRY_LOG_KEEP`, no default); the former 72 hours and one-week ceiling are retired (`UC-095`). Unlike the fleet edge, a failed request to those routes leaves no line either, and a client hammering them leaves nothing at this public edge; the service's counts are not read yet (`OI-FLEET-01` (f), the user 2026-12-21; `REQ-WARR-17` (c)).** |
| 27 | 2026-12-26 | NeurOne Software Engineering | **§3.2, §3.3, §3.3a, §3.3e (notes), §3.3d WITHDRAWN: the token no longer keys the warranty registration and nothing can correlate a fleet record with a registered owner (the user's ruling of 2026-12-24 on OI-PRIV-82, Q10 A; OI-PRIV-118). The upload's answer is to carry the helmet's predicted faults (OI-PRIV-120); with the live-token list withdrawn (REQ-WARR-16 retired) the ingest answers every upload 503 until OI-PRIV-118 (8) is settled; the required owner notice says NeurOne cannot match a report to the registration unless the owner claims, and that a predicted fault is shown in the app; the warranty-contact process is withdrawn.** |
| 28 | 2026-12-26 | NeurOne Software Engineering | **§3.4 item 5: the ingest seals each upload as the record it received, with its token, not the rows it parses into, and the month's batch parses it again after opening it (OI-PRIV-123 (6), staging A, the user 2026-12-26): the hub's longest record, 208 bytes with the accessory slots' 19 rows, stages as one 1 KiB bucket, where those rows as JSON took three; an ingest that reads a new schema revision is deployed only after every month staged under the old one is written.** |
| 29 | 2026-12-31 | NeurOne Software Engineering | **§3.3g new (`OI-PRIV-120`; the user's ruling of 2026-12-24 on `OI-PRIV-82` Q10 A): the fleet's side of returning predicted faults to the helmet. Only a `200` to an admitted, committed upload carries a list; the list is the helmet's complete current `predictions` set, `REQ-SHDR-26` (a)'s columns only, no era; padded to 1 KiB (`UC-097`); authenticated as the Oblivious HTTP response; the gateway must pass the body on. An end-to-end signature is left to the cryptography reviewer (`OI-EMMC2-02`). Replaces §3.3d, withdrawn. Not built.** |
| 30 | 2027-01-01 | NeurOne Software Engineering | **§3.4 items 5 and 6, §3.3g (REQ-SHDR-26 (d), REQ-SHDR-23 (a); OI-PRIV-123 (8)): the predictions table is read only by np_prediction_return, a second login of the ingest service, and predictions_for_claims only by np_claims_reader; np_ingest and np_shdr_reader hold no right on either, where np_ingest could until now write a prediction. np_prediction_return has no audit role, because its read at each admitted upload would write a dated line per arrival; every other read of predictions is audited. §3.4 item 5: every upload stages at one length (REQ-FWHUB-152), and the parser reads format 2 of schema revision K.** |
| 31 | 2026-12-31 | NeurOne Software Engineering | **§3.3, §3.3g: items 1 to 5 and 7 are built (OI-PRIV-126, REQ-SHDR-27). The list's entries are in one order and at most 255, and a set the form cannot carry is returned as no list, not cut; the core pads every response to a multiple of 1 KiB; the gateway passes on only a whole body of the list's content type, and answers a sealed 502 for one cut short.** |

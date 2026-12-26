# NeurOne PostHog Analytics — Self-Hosted Configuration Reference

**Project:** NeurOne

**Document:** NP-ANALYTICS-001

**Revision:** 30

**Date:** 2026-12-23

**Status:** ACTIVE

**Effective Date:** 2026-06-13

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** —

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** —

---

> **Deployment option context:** [NeurOne](GLOSSARY.md#neurone) supports two PostHog deployment paths.
> The iOS app (`PostHogAnalyticsBackend.swift`) currently points to the **PostHog EU cloud**
> (`eu.i.posthog.com`) as the fastest path to TestFlight beta. This document covers the
> **self-hosted** alternative — preferred for [T1](GLOSSARY.md#t1) launch and required for [T2](GLOSSARY.md#t2) clinical cloud
> (eliminates the third-party analytics DPA). For EU cloud setup, see
> `docs/np_infra_001.md §6`. For the decision matrix, see `docs/np_infra_001.md §6.1`.

---

## 1. Purpose and scope

This document is the configuration reference for NeurOne's self-hosted PostHog analytics instance. It covers:

- Privacy constraints and how each is enforced
- First-time setup and required UI-level project settings
- The server-side property denylist and how to modify it
- [HTTPS](GLOSSARY.md#https) configuration for device testing and production
- Upgrading, backup, and data management
- Prohibited properties reference
- Relationship to other NP compliance documents

PostHog replaces the need for a third-party analytics vendor, eliminating the DPA/BAA requirement with an analytics provider, simplifying `PrivacyInfo.xcprivacy`, and giving NeurOne full control over data residency.

---

## 2. Architecture

The stack is **PostHog's own hobby deployment at one pinned commit**, with NeurOne's controls layered on top (`OI-ANALYTICS-03`, §7.3). Three compose files in `infra/posthog`, applied in order (`COMPOSE_FILE` in `.env`):

| File | What it is | Edited by |
|------|------------|-----------|
| `docker-compose.hobby.yml` (+ `docker-compose.base.yml`, `.env.services`, `compose/`) | PostHog's files at the pinned commit, byte for byte | `pin_posthog.py` only |
| `docker-compose.pin.yml`, `posthog-pin.json` | every image PostHog versions or builds, by digest, and the record of the pin | `pin_posthog.py` only |
| `docker-compose.neurone.yml` | NeurOne's controls: networks, ports, log bounds, privacy switches, Caddy, the erasure relay, ClickHouse's NeurOne config and users | by hand |

```
App  ──HTTPS (or http://localhost:8000 on this machine)──▶  Caddy (NeurOne's; the only entrance; strips the client address)
                                                              │ /capture/, /batch, /e, /i/v0  ──▶  capture (Rust)  ──▶  Redpanda (Kafka API)
                                                              │ /np/erase                    ──▶  erasure relay ──▶  ClickHouse
                                                              │ everything else (UI, API)    ──▶  web (Django)
                                                              │ PostHog's other endpoints    ──▶  404
   analytics-internal (no route out):  web · worker · plugins and the Node ingestion services ─▶ ClickHouse 26.9 (PostHog's build)
                                       Postgres · Redis · Valkey · ZooKeeper · SeaweedFS · Temporal · the personhog services · …
```

**Five networks** (`docker-compose.neurone.yml`, `ci/test_posthog_infra.py` P5; `OI-ANALYTICS-03` (4); the read log's, §7.8):

| Network | Who is on it | Route out |
|---------|--------------|-----------|
| `analytics-internal` (fixed subnet, `ANALYTICS_INTERNAL_SUBNET`) | every PostHog service and ClickHouse | none |
| `analytics-front` | Caddy, and the services it routes to: web, capture, the erasure relay, and the read log's `oauth2-proxy` and page recorder | none |
| `analytics-erase` | the erasure relay and ClickHouse | none |
| `analytics-readlog` | the read-log forwarder and ClickHouse (as `np_readlog`) | none |
| `analytics-external` | Caddy, and the read log's `oauth2-proxy` and forwarder | yes: Caddy is the stack's one entrance; `oauth2-proxy` asks Cognito and the forwarder writes to S3 and [SNS](GLOSSARY.md#sns) |

The services that face the internet (Caddy and the erasure relay) or reach it (`oauth2-proxy` and the read-log forwarder) are not on `analytics-internal`. Caddy cannot reach ClickHouse, [Postgres](GLOSSARY.md#postgresql) or any data service at all; the relay reaches ClickHouse alone, on `analytics-erase`.

At the commit pinned on 2026-11-27 the hobby file defines 48 services; NeurOne adds the erasure relay. **What is and isn't in this stack:**

| Component | Present | Reason |
|-----------|---------|--------|
| Session recordings | Refused at the proxy | `/s` is not routed (`ci/test_posthog_infra.py` P14); the project setting is the second layer (§3.4). PostHog's replay services still run: `OBJECT_STORAGE_ENABLED` no longer stops recording on this layout |
| GeoIP database (MaxMind) | No | `DISABLE_MMDB=true` on every app and Node service, and the database is never downloaded (`share/` stays empty) |
| PostHog telemetry to posthog.com | No | `OPT_OUT_CAPTURE=true`; and no service but Caddy has a route out (P5) |
| [LLM](GLOSSARY.md#llm), OpenTelemetry, object-storage, live-event, webhook, survey, remote-config and flag endpoints | Refused at the proxy | 404 (P14); a feature that needs one is a decision, not a routing detail |
| Caddy HTTPS proxy | Always | The capture service is reachable only through it |
| ClickHouse replication | No | Single node; ZooKeeper still required for PostHog's schema |

**PostHog's own credentials, and the boundary that replaces them** (`OI-ANALYTICS-03` (4), 2026-11-30). PostHog's layout connects to Postgres as `posthog:posthog` and to ClickHouse through PostHog's own `users.xml`, whose `default` user has an empty password and whose `api`, `app`, `dict_reader` and `signals` users have the fixed passwords of its `.env.services`, every one admitted from any address. The old layout's `POSTGRES_PASSWORD` and `CLICKHOUSE_PASSWORD` gated the equivalent users; nothing on this layout reads them, so `.env.example` no longer asks for them. The boundary is the network instead: `clickhouse/np-posthog-users.xml` admits each of PostHog's ClickHouse users (and `np_retention`) from `analytics-internal`'s subnet and loopback only, and neither internet-facing service is on that network (P5, P15). Before this, the erasure relay's container could have connected as `default` and read every table, which made its narrow `np_erase` user pointless. Inside `analytics-internal` every PostHog service is trusted, as before. Not yet exercised on a live stack (`NP-MAN-OPS-001` §4 step 1 refuses `default` from the relay's container).

---

## 3. First-time setup

### 3.1 Generate secrets

```bash
cd infra/posthog
cp .env.example .env && chmod 600 .env
# Fill in every empty value; .env.example says how to generate each.
```

### 3.2 Start the stack

```bash
cd infra/posthog
python3 pin_posthog.py --check        # the pin holds (offline)
python3 pin_posthog.py --fetch-tree   # PostHog's mounted config files, at the pinned commit (./posthog)
docker compose up -d                  # COMPOSE_FILE in .env names the three files

# Watch for PostHog to finish migrating the database and start serving
docker compose logs -f web
# First start takes several minutes (database migrations)
```

**Never run PostHog's `bin/deploy-hobby` or `bin/upgrade-hobby` here.** They report the install to PostHog, download a GeoIP database and move the stack to whatever `master` is that day.

### 3.3 Create the organization and project

1. Open `http://localhost:8000` (Caddy's plain-HTTP site, on this machine only)
2. Complete the PostHog signup flow (creates the first admin user)
3. Create an organization named **"NeurOne"**
4. Create a project named **"NeurOne App"**
5. Note the **Project [API](GLOSSARY.md#api) Key** shown at the end — this is what the iOS [SDK](GLOSSARY.md#sdk) uses

### 3.4 Required project-level privacy settings (UI)

Three of these settings are scripted (Rev 3, privacy review Finding 4): `infra/posthog/apply_project_settings.py --check` reads the project's `anonymize_ips`, `session_recording_opt_in` and `autocapture_opt_out` and exits non-zero if one differs, and `--apply` sets them and reads them back (`POSTHOG_PERSONAL_API_KEY` from the environment). **The script has not been run against a real PostHog instance** (`OI-ANALYTICS-02`); run `--check` against yours before relying on it. Heatmaps, web analytics, event and person retention, and the Property Filter transformation are not covered and stay manual. They are not configurable via environment variables. Complete them immediately after project creation.

**The network address (Rev 7; `NP-APP-TELEMETRY-001` §4.1, `OI-PRIV-05` (5)).** [The principal](GLOSSARY.md#the-principal) decided on 2026-11-19 that analytics events are to reach this host through an [Oblivious HTTP](GLOSSARY.md#ohttp) relay, so that it never receives the sender's address; that is not built, and nothing in this stack provides it yet. Until it is, the floor is the proxy's: `caddy/Caddyfile` removes every header a proxy can carry the address in (`X-Forwarded-For`, `X-Real-IP`, `Forwarded`, `True-Client-IP`, `CF-Connecting-IP`, `X-Client-IP`, `X-Cluster-Client-IP`, `Fastly-Client-IP`, `Via`) before PostHog and before the erasure relay, and neither of its logs keeps the client's address, its port or any request header (`OI-PRIV-51`; before 2026-11-21 only `X-Forwarded-For` and `X-Real-IP` were removed, and the logs deleted only those two headers). `ci/test_posthog_infra.py` checks the header removal (P6), the log filter on both logs (P8) and that Caddy accepts the file (P9). The setting below is a second layer behind that floor.

**Navigate to: Project Settings → Privacy**

| Setting | Value | Why |
|---------|-------|-----|
| [IP address](GLOSSARY.md#ip-address) collection | **Mask full IP address** | No IP data stored even though DISABLE_MMDB already prevents geolocation |
| Session recording | **Disabled** | Belt-and-suspenders — OBJECT_STORAGE_ENABLED=false already makes recording non-functional |
| Person display name | Leave as default | n/a |

**Navigate to: Project Settings → Data Management → Data Retention**

| Setting | Value | Why |
|---------|-------|-----|
| Event retention | **30 days** (`EVENT_RETENTION_DAYS`, §7.1) | `NP-APP-TELEMETRY-001` §5: a withdrawn person's analytics ID is deleted from the vendor within 30 days. The principal set 30 on 2026-11-20 (`OI-ANALYTICS-01` (3)). Enforced by `infra/posthog/apply_event_retention.py`, not by the PostHog [UI](GLOSSARY.md#ui). |
| Person retention | **30 days** | Anonymous person records only; matches event retention. **Manual UI step, no script and no check:** procedure in the note below. |

> **Retention is enforced by a ClickHouse TTL, not by the UI setting (`REQ-SW03-34`).** `apply_event_retention.py --apply` sets `TTL toDate(timestamp) + toIntervalDay(N)` on the event tables of §7.6's data map that had none or a longer one, checks that the others' own TTLs are no longer (`REQ-SW03-34` (h)), sets a row TTL of 3 days on PostHog's query archive (§7.6, `REQ-SW03-34` (f)), and reads them back; `--check` verifies it, and must be run after every PostHog upgrade (a recreated table loses its TTL). It ran once on a live throwaway stack at the pin (2026-12-15, `NP-MAN-OPS-001` Appendix A), not yet on a deployment (`OI-ANALYTICS-01` (2)). The person-retention row stays a manual UI step.

> **Manual step: person retention (no script covers it).** `apply_event_retention.py` sets the TTL on the *event* tables and the query archive only (§7.6), and `apply_project_settings.py` has no field for person retention (no API field was confirmed), so this one is done by hand in PostHog and nothing checks it.
> 1. Open **Project Settings → Data Management → Data Retention**.
> 2. Set **Person retention** to the same number of days as `EVENT_RETENTION_DAYS` (30 by default). Do not set it longer: a person record outliving its events keeps the anonymous ID after the events are gone, which is the ID `NP-APP-TELEMETRY-001` §5 promises to delete within 30 days.
> 3. Save, and write the date and the value in the deployment's change log. That record is the only evidence the step was done.
> 4. **Repeat it, and re-check it, whenever `EVENT_RETENTION_DAYS` changes, after every PostHog upgrade, and when the project is recreated.** A recreated project starts with PostHog's default, not this value.
>
> The app sets `personProfiles = .never` (§7.6), so PostHog may hold no person record for an ID at all, and then this setting has nothing to delete. It is kept as a second line behind the events TTL and is not what meets the 30 days. As with event retention, a self-hosted PostHog may not enforce the setting (below), so a saved value is a record of intent, not proof of deletion.

> **Retention is unverified in PostHog itself (Rev 3).** The Data Retention settings above are what this document has always asked for, but I could not confirm from PostHog's documentation that a **self-hosted** instance enforces them at all: the retention feature may exist only on PostHog Cloud. Until it is shown to delete old events on this stack, treat the 90 days (and the 30 of `NP-APP-TELEMETRY-001` §5) as a wish, not a control (`OI-ANALYTICS-02`).

> **Note:** "Person" records in PostHog are anonymous identifiers (the `$device_id` the iOS SDK generates). They are not linked to a NeurOne account or any [UHDR](GLOSSARY.md#uhdr) data. 30-day retention satisfies data minimisation.

> **Retention against the withdrawal rule (Rev 2).** `NP-APP-TELEMETRY-001` §5 says a withdrawn person's analytics ID is deleted from the vendor within **30 days**. With 90-day retention the events of a person who withdrew could stay for up to 90 days. **The principal decided on 2026-11-20 to set retention to 30 days** (`OI-ANALYTICS-01` (3)), which meets the 30 days whether or not the erasure relay of §7.6 works; the cost is trend data older than 30 days.

**Navigate to: Project Settings → Autocapture & Heatmaps**

| Setting | Value |
|---------|-------|
| Enable Autocapture | **Off** |
| Enable Heatmaps | **Off** |
| Enable Web Analytics | **Off** (this is for websites, not relevant) |

### 3.5 Copy the Project API Key

From Project Settings → Project API Key. This value goes into the iOS SDK configuration as `POSTHOG_API_KEY` in the app's configuration. It is **not a secret** — it is safe to commit to the iOS source code or include in the app binary. It only allows *writing* events to your PostHog instance; it cannot read data.

---

## 4. Server-side property denylist

The PostHog **Property Filter** app (a built-in PostHog app) runs in the plugin server and drops configured properties *before* events are written to ClickHouse. This is the server-side enforcement layer for NP-APP-TELEMETRY-001's prohibited property list.

### 4.1 Installing the Property Filter app

1. Navigate to: **Data Pipeline → Transformations → + New transformation**
2. Search for **"Property Filter"**
3. Click **Enable**
4. Configure as below

### 4.2 Denied properties (baseline — matches NP-APP-TELEMETRY-001)

Enter the following properties in the **Properties to filter out** field, one per line:

```
imp
impedance
impedance_flags
pass_flags
session_sequence
eeg
hrv
rmssd
ppg
coherence_raw
heart_rate
bpm
adaptation_event
adapt_trigger
session_timestamp
completedAt
epoch
rr_interval
```

**Also deny all PostHog default person properties that capture device fingerprints:**

```
$initial_referring_domain
$initial_current_url
$referrer
$referring_domain
$current_url
```

### 4.3 Adding a property to the denylist

When NP-APP-TELEMETRY-001 is updated to prohibit a new property:

1. Go to Data Pipeline → Transformations → Property Filter → Edit
2. Add the property name to the list
3. Click Save
4. The change takes effect immediately for new events; it does not retroactively purge existing ClickHouse data

If a property was already written to ClickHouse and must be purged, use the person/event deletion API (see §7.2).

### 4.4 Verifying the denylist

After installing the Property Filter, send a test event from the iOS simulator containing a prohibited property (e.g. `impedance: 100`). Then query PostHog:

1. Navigate to Activity → Live Events
2. Find the test event
3. Confirm the prohibited property is absent from the event properties panel

---

## 5. iOS SDK configuration

The iOS SDK must be configured to match these server-side controls. The iOS SDK integration is tracked in `app/ios/ISA.md` (ISC group: Analytics). The required SDK configuration is:

```swift
// PostHog SDK setup — call during app init, AFTER consent is obtained
// Never call before the consent flow completes (AUDIT-02 requirement)
let config = PostHogConfig(
    apiKey: "YOUR_PROJECT_API_KEY",   // from Project Settings
    host: "http://localhost:8000"      // or your production URL
)

// Disable all automatic data collection
config.captureApplicationLifecycleEvents = false
config.captureScreenViews = false
config.sessionReplay = false

// Send events in batches rather than immediately
config.flushAt = 20
config.flushIntervalSeconds = 30

PostHogSDK.shared.setup(config)
// Do NOT call .setup() here. Call it only after consent is confirmed:
// See AnalyticsGate in the iOS app — PostHogSDK.shared.setup() is called
// inside AnalyticsGate.enable(), which is wired to ConsentStore.
```

**Consent integration (AUDIT-02):**

The SDK must not be initialized until after the user completes the consent flow. `AnalyticsGate.enable()` calls `PostHogSDK.shared.setup(config)`. `AnalyticsGate.reset()` calls `PostHogSDK.shared.optOut()` and discards the client. This is already wired in the iOS app (see `AnalyticsGate.reset()` — NP-PRIV-ANALYSIS-002).

**Permitted events:**

Only the event names `NP-APP-TELEMETRY-001` §3.3 lists may be sent, and the list is enforced in the shared core (`events` in `common/npps/analytics-properties.json`, `REQ-SW03-07`; Rev 6, `OI-PRIV-05`). That section is the authority; this table repeats it:

| Event name | When fired | Permitted properties |
|------------|-----------|---------------------|
| `app_opened` | App foreground | Any of `NP-APP-TELEMETRY-001` §3 |
| `onboarding_step_completed` | Each onboarding screen | Any of §3. No property names the step |
| `screen_viewed` | One of the four screens of §3.1 | `screen_name` and any other of §3 |
| `feature_used` | Feature tap (non-health) | Any of §3. No property names the feature |
| `error_reported` | One of the app failures of §3.4 | `error_code` and any other of §3 |
| `app_crashed` | On next launch after crash | Any of §3 (no stack trace — crash traces are local-only) |

**`consent_granted` and `consent_revoked` are removed** (they were listed here through Rev 5): no event is named for a consent, a session or a clinician. **`step_name` and `feature_name` were never permitted properties**: `NP-APP-TELEMETRY-001` §3 names neither, so the core drops an event that carries one. **Nor is `onboarding_step` any longer:** its values named the steps of the research consent flow, and it was removed with them (`NP-APP-TELEMETRY-001` §3, `OI-PRIV-05` (f)).

**Prohibited in all events:** any property in the NP-APP-TELEMETRY-001 prohibited list. The iOS SDK's `PostHogSDK.shared.capture()` must never be called with these properties. The server-side Property Filter (§4) is a backstop, not the primary control.

---

## 6. HTTPS setup

### 6.1 iOS Simulator (HTTP is sufficient)

The iOS Simulator runs on the Mac and shares its network stack. `http://localhost:8000` works without HTTPS because:
- The iOS Simulator is exempt from App Transport Security
- No physical network hops; data never leaves the Mac

### 6.2 Physical device testing on local network

A physical device reaches the stack through Caddy's [TLS](GLOSSARY.md#tls) site and no other way. Caddy's plain-HTTP port is published on `127.0.0.1` only (`docker-compose.neurone.yml`, checked by `ci/test_posthog_infra.py` P4), so that no client can skip Caddy's TLS: `http://<your Mac's LAN IP>:8000` does not answer from another device, and an App Transport Security exception for plain [HTTP](GLOSSARY.md#http) has nothing to reach. **Do not republish PostHog's port on the LAN to make plain HTTP work** (`OI-PRIV-50`); `.env.example` suggests no such address (P12).

```bash
# In .env, name the Mac's LAN IP so Caddy issues its certificate for it and PostHog's links match:
#   POSTHOG_HOST=192.168.x.x
#   DOMAIN=192.168.x.x
docker compose up -d

# Install Caddy's CA into the Mac Keychain
docker exec $(docker compose ps -q proxy) caddy trust

# Then in Keychain Access: find "Caddy Local Authority" → Get Info → Trust → Always Trust

# For physical devices: export the CA cert and install via AirDrop or email
# Settings → General → VPN & Device Management → Install Certificate
# Then: Settings → General → About → Certificate Trust Settings → Enable full trust
```

The app's host is then `https://192.168.x.x`.

### 6.3 Production / EU data residency

For T2 clinical cloud (NP-PRIV-REM-001 STEP-19 — EU data residency):

1. Deploy the stack on an EU-region cloud instance (e.g. [AWS](GLOSSARY.md#aws) eu-west-1, GCP europe-west1)
2. Point [DNS](GLOSSARY.md#dns): `analytics.yourdomain.example` → instance public IP
3. Ensure ports 80 and 443 are open inbound
4. Update `.env`:
   ```
   DOMAIN=analytics.yourdomain.example
   POSTHOG_HOST=analytics.yourdomain.example
   ```
5. Start: `docker compose up -d`
6. Caddy obtains and auto-renews the Let's Encrypt certificate

**EU-specific:** All Docker volumes store data on the instance's local disk. Confirm with your cloud provider that local disks in the chosen region are indeed EU-resident (they are for the major providers in their EU regions, but verify for your specific instance type and any backup policies).

---

## 7. Data management

### 7.1 Adjusting event retention

Event retention is `EVENT_RETENTION_DAYS` in `.env` (default **30**), applied as a ClickHouse TTL by `infra/posthog/apply_event_retention.py` (`REQ-SW03-34`). It is not the PostHog UI slider, which a self-hosted instance may not enforce (§3.4).

**Why 30, and what changing it means.** `NP-APP-TELEMETRY-001` §5 promises that a person who withdraws research consent has their pseudonymous analytics ID deleted from the vendor within **30 days**. Retention is what keeps that true while the erasure relay is unverified (`OI-ANALYTICS-01`). **Raising the value above 30 breaks that promise for each day over 30**, and the script says so on stderr; that is the principal's decision, not a tuning choice. Lowering it only loses trend data.

To change:
- Set `EVENT_RETENTION_DAYS` in `.env`, then run `python3 apply_event_retention.py --url <clickhouse> --apply` and then `--check`, with `RETENTION_CLICKHOUSE_PASSWORD` exported: the script runs as its own ClickHouse user, `np_retention`, which may read `system.tables` and change the TTL and nothing else, and it refuses to run as `posthog` (§7.7, `REQ-SW03-34` (e))
- A TTL removes rows when ClickHouse next merges the parts, not at the instant they expire
- Re-run `--check` after every PostHog upgrade

**Considerations for changing retention:**
- 30 days (the default): meets the telemetry policy's 30-day deletion promise, but loses trend data older than that
- Longer (e.g. 180 days): more trend visibility, but **breaks that promise** and carries higher storage and privacy liability
- **Never exceed 365 days** without a formal DPA review — this exceeds what NP-APP-TELEMETRY-001 currently justifies

### 7.2 Responding to a right-to-erasure request

PostHog supports person deletion via the API or UI. Since our PostHog persons are anonymous device IDs (not linked to named users), erasure requests would come via the NeurOne app's privacy controls rather than directly to PostHog.

If an erasure is required:

**Via UI:**
1. Navigate to Persons & Groups
2. Search by the anonymous `distinct_id` the iOS SDK used for that user
3. Click the person → Delete person + their events

**Via API:**
```bash
curl -X DELETE \
  "http://localhost:8000/api/projects/<project_id>/persons/<person_id>/?delete_events=true" \
  -H "Authorization: Bearer <personal_api_key>"
```

The `delete_events=true` flag ensures ClickHouse event records are also queued for deletion (processed asynchronously by the Celery worker).

### 7.3 Upgrading PostHog: the pin-by-commit rule (`OI-ANALYTICS-03`, the principal, 2026-11-26)

PostHog publishes **no versioned self-hosted releases**: its hobby deployment follows `master`, and the `release-x.y.z` tags this section used to name stopped. The version of this stack is therefore **one PostHog commit**, recorded in `infra/posthog/posthog-pin.json`.

**The rule.**

1. **The whole stack is pinned to one commit.** PostHog's compose files (`docker-compose.hobby.yml`, `docker-compose.base.yml`), `.env.services` and the scripts PostHog's installer writes into `compose/` are that commit's, byte for byte. NeurOne never edits them; its changes live in `docker-compose.neurone.yml`.
2. **ClickHouse, and every other image whose version PostHog's compose sets, is taken from that same commit's file, never chosen on its own**, because PostHog's queries and migrations target the ClickHouse it names (`ghcr.io/posthog/clickhouse-posthog:26.9.5.2-posthog-c73aad4ad67d` at the current pin). Each is recorded by the digest its tag named when the pin was made.
3. **Images PostHog builds itself and floats on `master` or `latest`** (the Django app, the Node services and the [Rust](GLOSSARY.md#rust) services: capture, feature flags, personhog and the rest) are pinned by digest to the build the floating tag named when the commit was chosen. PostHog rebuilds an image only when its own code changes, so no commit has a full set of builds of its own; each build's `org.opencontainers.image.revision` must be the pinned commit or an ancestor of it, and `pin_posthog.py` refuses the pin otherwise (the principal's option A, 2026-11-26: `docs/human-input/oi-analytics-03-pin-mechanism.md`).
4. **An image PostHog leaves unversioned** (its proxy's `caddy`) is not PostHog's choice to inherit: NeurOne names it in `docker-compose.neurone.yml` (`caddy:2.8-alpine`, which replaces PostHog's proxy).
5. **A minimum-version guard sits on top of the pin, never in place of it.** `clickhouse_version_guard.py` asks `SELECT version()` and refuses a ClickHouse older than **24.10**, the release that extended `SQL SECURITY DEFINER` to parameterized views (ClickHouse changelog, PR #69984), which the erasure relay's narrow design needs (`OI-ANALYTICS-03` (5), `OI-PRIV-48`). The erasure relay runs it before it starts. It catches a store that is not the pinned one (an image override, an edited file, a store run elsewhere), which the pin alone cannot see.

`python3 pin_posthog.py --check` verifies 1–3 offline (the vendored files unedited, every service pinned, every PostHog-built image's revision checked); `ci/test_posthog_infra.py` P2 and `ci/test_posthog_pin.py` run it in CI (`REQ-SW03-41`).

**Upgrading is a deliberate move of the whole stack to a newer commit.** Never `docker compose pull` on a floating tag, never edit an image line, never run PostHog's `bin/upgrade-hobby`.

1. Choose the commit: normally PostHog's current `master` head (`git ls-remote https://github.com/PostHog/posthog refs/heads/master`). Read what changed in its compose files and in `docker/clickhouse/` since the current pin.
2. `python3 pin_posthog.py --commit <40-hex SHA>`. It refuses if a PostHog-built image's current build is newer than the commit (choose a newer commit), if PostHog's installer writes different scripts into `compose/`, or if any image cannot be resolved. It prints every image that moved.
3. `python3 ci/test_posthog_infra.py` and `python3 pin_posthog.py --check`. **A service PostHog has added fails P5 and P10** until it is listed in `docker-compose.neurone.yml` with the bounded logging and the internal network, so nothing joins the stack unreviewed; a new public endpoint in PostHog's proxy is a P14 decision (serve it or refuse it), not a detail.
4. `python3 pin_posthog.py --fetch-tree`, then `docker compose up -d`. PostHog migrates on start.
5. **Re-run the checks that an upgrade can silently undo**, against the running stack, in the procedure of `NP-MAN-OPS-001` §4: the version guard (the erasure relay's log), the retention TTL (`apply_event_retention.py --check`; an upgrade that recreates the events table drops it, §7.1), the project settings (`apply_project_settings.py --check`, §3.4), the erasure relay's narrow views (`apply_erase_view.py --check`; an upgrade that recreates or renames an erased table leaves its view answering nothing, §7.6), the stopped query archive (`stop_query_archive.py --check`; a PostHog migration can build the archive's view again, as its 0391 did, §7.6), and the erasure relay's self-check (§7.6; an upgrade that renames the events table leaves the relay deleting nothing). **Redo the data map of §7.6** (`NP-MAN-OPS-001` §4 step 2): a new commit can add a table the app's events land in, which neither the relay nor the TTL then reaches. Record the commit moved from and to, and each result.
6. Commit the changed files (`posthog-pin.json`, `docker-compose.pin.yml`, the vendored files and the `reference/` copies) in one change that names both commits.

**Reference copies.** `reference/docker/clickhouse/` holds, hash-recorded in the pin, PostHog's `users.xml`, `config.xml` and its `config.d` `default.xml` and `hobby.xml` at the commit. The running stack mounts them from `./posthog`, and `--fetch-tree` refuses a tree that differs; CI checks NeurOne's ClickHouse files against these copies (P15: every PostHog user is confined; P16: the system logs merged as ClickHouse merges them). An upgrade that adds a PostHog ClickHouse user, or turns on a system log, therefore fails CI until NeurOne's files cover it. `pin_posthog.py --vendor-only` adds a newly listed reference file for the commit already pinned, without moving any image (files at a commit never change; a file already recorded that differs is refused).

**Started once, on a throwaway stack (2026-12-15, `OI-PRIV-56`).** The pinned images were pulled by digest and the stack started from the pinned files in a cloud container, with two local overrides the host needed and the deployment must not copy: every service logged to `json-file`, because that host had no journald, and Redpanda was given 20,000 open files, because the container's limit was below its minimum. ClickHouse applied NeurOne's user files, and the relay's guard read the pinned build. Three faults in NeurOne's files were found and fixed: the guard refused the build suffix (`REQ-SW03-41` (b)), `.env.example`'s recipe for `ENCRYPTION_SALT_KEYS` gave a key PostHog's migrations refuse (it must be exactly 32 characters), and the archive stop truncated a Buffer, which 26.9 refuses (§7.6). Some of PostHog's own services did not run there, and none of them carries the app's events: `feature-flags` (no GeoIP file), `property-defs-rs` (the host had no IPv6), and `capture-logs`, `ingestion-logs`, `oauth2-proxy` and `read-log-forwarder` (no real [OIDC](GLOSSARY.md#oidc) provider or AWS account); web's database migrations took about half an hour. That PostHog's services start with no route out was not tested, because that host's network was itself restricted. The run and its deviations are recorded in `NP-MAN-OPS-001` Appendix A; a deployment's own run of §4 is still needed (`OI-ANALYTICS-01` (2)).

### 7.4 Backups

PostHog's analytics data lives in:
- Docker volume `neurone-analytics_postgres_data` — PostgreSQL (metadata)
- Docker volume `neurone-analytics_clickhouse_data` — ClickHouse (events)

Back up both volumes regularly. For production:

```bash
# PostgreSQL backup (runs inside the db container)
docker compose exec db pg_dump -U posthog posthog | gzip > posthog-pg-$(date +%Y%m%d).sql.gz

# ClickHouse backup (use clickhouse-backup or native backup command)
docker compose exec clickhouse clickhouse-client \
  --user posthog --password "$CLICKHOUSE_PASSWORD" \
  --query "BACKUP DATABASE posthog TO File('/var/lib/clickhouse/backup/$(date +%Y%m%d)')"
```

**Privacy note:** backups of PostHog data contain only analytics event data (engagement_tier, feature_used, etc.) — no UHDR data. They are still internal NeurOne operational data and should be stored with appropriate access controls, not on the same storage as UHDR backups.

### 7.5 Disk usage

Expected steady-state disk usage at 90-day retention (the former default; 30 days needs about a third of the event storage) with ~10,000 MAU:
- ClickHouse data: 5–20 GB (events compress well in ClickHouse columnar storage)
- PostgreSQL data: <1 GB
- Redpanda (the Kafka API): 24-hour retention of closed segments (`redpanda/.bootstrap.yaml`, `UC-237`); since 2026-12-23 a segment closes at one hour (`log_segment_ms`, `UC-457`) or 128 MiB, so a record leaves the broker within about 25 hours (§7.6; before, at Redpanda's 14 days, a quiet topic held one for about 15 days)

Monitor with: `docker compose exec clickhouse clickhouse-client -q "SELECT formatReadableSize(sum(bytes_on_disk)) FROM system.parts WHERE active"`

---

### 7.6 The erasure relay (built; run once on a live throwaway stack at the pin, `OI-ANALYTICS-01`, `OI-PRIV-56`)

When a person withdraws research analytics the app sends their old pseudonymous analytics ID to a NeurOne service, the **erasure relay**, which holds the PostHog private API key (the key must never be in the app) and deletes what PostHog holds under that ID. The app side is built: the ID is queued on the phone and retried until the relay answers (`AnalyticsErasureQueue`, `REQ-SW03-19`). The relay is `infra/posthog/erase_relay.py` (`REQ-SW03-22`), run by the `erase-relay` service of the `https` compose profile behind Caddy's `/np/erase` route. **Its `--self-check` passed on a live throwaway stack at the pinned commit on 2026-12-15** (the data map below, `NP-MAN-OPS-001` Appendix A). That shows the code, the tables and the grants are right for that commit and that ClickHouse build; it is not the deployment's own run. **On a deployment, treat no ID as erased until `NP-MAN-OPS-001` §4 has passed on that stack.**

What the app sends and expects:

| | |
|---|---|
| Request | `POST https://<analytics host>/np/erase`, `Content-Type: application/json`, body `{"distinct_id": "<the old ID>"}` and nothing else. No account, device name, token or consent record, and no `Authorization` header: the ID is a random value only the phone and PostHog know, so presenting it is the proof the request is the owner's. |
| `200` | The store holds no events under the ID: they were deleted, or there were none. The call is idempotent. The app drops the ID from its queue. |
| `202` | The store still holds events under the ID and the relay has queued it for its next batched delete (`OI-PRIV-48`); the relay deletes it whether or not the app asks again. **The app keeps the ID**, asks about it again at its next drain, and goes on to the next queued ID. In a device erase or clear, where nothing can keep the ID, a `202` counts as accepted. |
| `4xx` other than `408` and `429` | Refused. **The app keeps the ID** and asks again at its next launch (it goes on to the next queued ID in the same drain). The queue holds the only copy, and a `401`, `403` or `404` is what a misdeployed relay or a proxy in front of it answers, so no refusal drops an ID (`OI-PRIV-08` (2), `REQ-SW03-19` (b)). The app queues only IDs of the shape the relay accepts, so a `400` from the relay itself is not expected. |
| `408`, `429`, `5xx`, any other status (another `2xx` included), no answer | Try later. The app keeps the ID and asks again at its next launch; the rest of the queue waits. |

What the relay does (`OI-PRIV-48`, decided by the principal 2026-11-24, GitHub #971; built 2026-11-25):

- **Validates before the rate limit.** A body that is one [JSON](GLOSSARY.md#json) object with the single key `distinct_id` and a 16–64 character value of letters, digits and hyphens is accepted; anything else is `400`, and over 1 KiB is `413`. Only then does the request take a token from the one bucket the service has (5 a second, burst 20; `ERASE_RATE_PER_SECOND`, `ERASE_BURST`, `UC-096`), so refused requests cannot starve real withdrawals. An empty bucket is `429`.
- **Answers from the queue, then the store.** An ID already queued is `202`. Otherwise the relay asks ClickHouse whether any table of the data map below holds events under it, through each table's narrow view (`SELECT DISTINCT distinct_id … WHERE distinct_id IN {ids:Array(String)}`, the ID bound); one table that still holds the ID is enough to queue it. None is `200`: deleted, or there were none. Some is queued, on disk, and only then answered `202`. A store that cannot be read, or a queue that cannot be written, is `502`, so the app keeps the ID.
- **Deletes in batches, in ClickHouse, not through PostHog's API.** The app sets `personProfiles = .never`, so PostHog may hold no person record for the ID, and the person-deletion call of §7.2 needs one. Every `ERASE_BATCH_SECONDS` a worker takes up to `ERASE_BATCH_MAX` queued IDs, oldest first, writes them into the Memory table `posthog.np_erase_batch` under a random token, and runs one `ALTER TABLE … DELETE WHERE distinct_id IN (SELECT id FROM posthog.np_erase_batch WHERE batch = {batch:String})` per table (on `sharded_tophog`, `WHERE key['distinct_id'] IN …`) with `mutations_sync=2`, so the call returns when the rows are gone; then it deletes the batch's rows. Since 2026-12-23 the delete names the token and no ID, so the command ClickHouse keeps lists no one (`REQ-SW03-22` (i), residues (1) and (2) below). Only then do the IDs leave the queue; a batch that fails or times out (`ERASE_MUTATION_TIMEOUT_SECONDS`) stays queued for the next. The three figures (60 s, 500, 600 s) have no derivation (`UC-210`).
- **The app's later ask is answered from the store.** The relay keeps no list of erased IDs, so an ID that has left the queue is checked again: no events is `200`. Events that arrived after the delete (an event still in Kafka when the batch ran) are found and queued again.
- **Connects as `np_erase`**, a ClickHouse user that may `ALTER DELETE` on each table the relay erases and `SELECT` from each one's narrow view, and nothing else (five tables since 2026-12-15, `OI-PRIV-56`): it holds no right on any column of the table, and cannot insert into it or drop it (`clickhouse/np-erase-user.xml`). Since 2026-12-23 it may also insert into, read and delete from its own batch table, `posthog.np_erase_batch`, which holds nothing but the IDs of the batch it is running (`SELECT` because ClickHouse checks the delete's subquery against the user). **The narrow view** (since 2026-12-01, `OI-ANALYTICS-03` (5), the principal's design of 2026-11-26) is what lets a later ask be answered without a list of erased IDs: `posthog.np_erase_present_sharded_events` takes a list of IDs and returns the ones that still have events (`SELECT DISTINCT distinct_id FROM posthog.sharded_events WHERE distinct_id IN {ids:Array(String)}`), and runs with its definer's right to read the column (`SQL SECURITY DEFINER`, on parameterized views from ClickHouse 24.10, PR #69984; the version guard holds the stack to that). Its definer, `np_erase_definer`, may log in from no host and holds exactly `SELECT(distinct_id)` on the table. An ID is found only by naming it, so **whoever holds `np_erase`'s password can no longer list the pseudonymous IDs the store holds**, as they could while it read the column itself (`OI-PRIV-48`). ClickHouse checks only `ALTER DELETE` for `ALTER TABLE … DELETE WHERE …` (`InterpreterAlterQuery.cpp` at v26.9.5.2-stable), so the delete needs no column right. `infra/posthog/apply_erase_view.py --apply` creates the definer and the view, as the access administrator `np_access_admin` (§7.7; it refuses to run as any of PostHog's users), after PostHog has migrated; `--check` verifies them (`REQ-SW03-22` (g), `NP-MAN-OPS-001` §4 step 5). Until it has run, the relay's check fails and the app keeps the ID. **ClickHouse admits the user from the relay's container only** (`OI-PRIV-50`): its `<networks>` is `<host>erase-relay</host>`, so ClickHouse resolves the relay's compose service name when a client connects and refuses any address the name does not resolve to. Another container that has the password is refused, and a name that does not resolve admits nobody. Since 2026-11-30 the relay is on `analytics-front` and `analytics-erase` only, never on `analytics-internal`, so PostHog's own users, `default` among them, are not admitted from it either (§2, P15): `np_erase` is the only way it can connect. It is a name, not a fixed address, so it needs no subnet and carries into any compose file whose relay service keeps the name and shares a network with ClickHouse, the rebuilt stack of `OI-ANALYTICS-03` included; `ci/test_posthog_infra.py` P11 finds the relay by the script it runs and fails if the file admits anything else, if the two share no network, or if another service claims the name. **Exercised on 2026-12-15:** ClickHouse admitted `np_erase` from the relay's container by name, and the views took the ID as a query parameter inside the view's argument. One limit was found: ClickHouse caches what a name resolves to (`dns_cache_update_period`, 15 s on the pinned build), so a self-check container given the name `erase-relay` while the relay itself runs is refused until the cache moves to it; `NP-MAN-OPS-001` §4 step 5 stops the relay and waits 20 s first.
- **Keeps the pending IDs only.** The queue is one file on the `erase_queue` volume (`ERASE_QUEUE_PATH`), mode `0600`, rewritten whole and flushed to disk on each change; it holds the IDs still to be deleted and nothing else. Neither the source address (Caddy strips it, the relay logs none) nor any ID is written to a log; the counters (gone, queued, erased, refused, limited, failed) are numbers, printed at shutdown.

**Order of release.** The app treats `202` as "keep the ID and go on to the next" and drops an ID only on `200` (`REQ-SW03-19` (b), built 2026-11-24). An app released before that drops on any `2xx`, so a `202` sent to it would drop an ID the store still holds. **Do not deploy this relay where such an app is still in use.**

**Before relying on it** (`OI-ANALYTICS-01` (2)): the full procedure, with the retention and proxy checks around it and the record to keep, is `NP-MAN-OPS-001` §4. The relay's part is: on the real stack, with `ERASE_CHECK_CLICKHOUSE_USER` and `_PASSWORD` set to a user that may insert and select, run `docker compose run --rm --use-aliases erase-relay python /app/erase_relay.py --self-check`. Without `--use-aliases`, `docker compose run` does not give its container the service name, and ClickHouse refuses `np_erase` from it (`OI-PRIV-50`). It writes a probe row under a throwaway ID into every table the relay erases (with `materialized_views_ignore_errors`, because PostHog's materialized views on the events table run with the inserting user's rights and would need every column), erases it through the relay's own code and reads it back from each; exit 0 means the tables, the grants and the mutations are right for the pinned PostHog commit (§7.3), and it prints in how many tables it saw the probe. A PostHog upgrade can rename or add a table, so repeat it after §7.3, and repeat the data map below when the pin moves.

**Where the ID lives: the data map** (`OI-PRIV-56`; **observed on a live stack** on 2026-12-15, PostHog at `b70ceb9c3d423a66e11546a422d9623de69ade6a`, ClickHouse `26.9.5.2-posthog-c73aad4ad67d`; true for that pair only). A throwaway ID was captured through the proxy in exactly the app's shape (`PostHogAnalyticsBackend`: `distinct_id`, `$process_person_profile=false`, `$geoip_disable=true`, no `$session_id`, no timestamp), then searched for in every ClickHouse table with rows, every Redpanda topic, every Postgres database, Redis and Valkey, the object-storage, [SeaweedFS](GLOSSARY.md#seaweedfs), etcd, Postgres and ZooKeeper volumes, and every container's log. The queries and their output are in `NP-MAN-OPS-001` Appendix A. **A change to the app's capture shape** (a `$session_id`, person processing, a property PostHog indexes) **or a move of the pin reopens the map**: PostHog writes the session tables, the person tables and others only for events that carry those.

| Place | Holds the ID | Erased by the relay | TTL | Kept otherwise |
|-------|--------------|---------------------|-----|----------------|
| `posthog.sharded_events` | every event | yes | 30 days, set (`REQ-SW03-34` (a)) | none (PostHog sets no TTL) |
| `posthog.sharded_events_json` (the JSON-typed copy, from topic `clickhouse_events_json`) | every event | yes | 30 days, set | **none: PostHog sets no row TTL**, only 60 days on two temporary-property columns |
| `posthog.sharded_events_recent`, `posthog.sharded_events_json_recent` | every event | yes | PostHog's own 9 days from insert, checked to be at most 30 (`REQ-SW03-34` (h)) | a whole day's part is dropped once all of it has expired (`ttl_only_drop_parts`) |
| `posthog.sharded_tophog` (ingestion metrics) | every event, five rows, as `key['distinct_id']` | yes, by the map key | 30 days, set (PostHog's own was also 30) | as above, a day's part at a time |
| `posthog.ingestion_warnings_v2` | only an event ingestion warns about | no | 30 days, set (PostHog's own was 90) | — |
| `posthog.events_dead_letter_queue` | only an event ingestion fails | no | PostHog's own 4 weeks, checked | — |
| `posthog.duplicate_events` | only a duplicate event | no | PostHog's own 7 days, checked | — |
| Session tables (`raw_sessions`, `raw_sessions_v3`, `sessions`), person and group tables, `person_distinct_id*` | **not written for the app's shape** (no `$session_id`, person processing off) | — | — | reopen the map if the shape changes |
| Postgres (`posthog_person`, `posthog_persondistinctid`, `posthog_personlessdistinctid`; the CDP and Temporal databases) | not seen | — | — | — |
| Redis, Valkey, object storage, SeaweedFS, etcd | not seen | — | — | — |
| Redpanda topics `events_plugin_ingestion` (key `<token>:<distinct_id>`, value and a `distinct_id` header), `clickhouse_events_json`, `clickhouse_tophog` | every event | no | `retention.ms` 24 hours, which applies to **closed segments only** | **about 25 hours**: since 2026-12-23 a segment closes at one hour (`log_segment_ms` 3,600,000 in `redpanda/.bootstrap.yaml`, `UC-457`, checked by P17) or 128 MiB, even on a topic nothing writes to again (seen on the pinned build on 2026-12-23: with one and two minutes, a record written once was gone 2.5 minutes later), and is deleted a day after. On the run of 2026-12-15, with Redpanda's default of 14 days, a quiet topic kept the ID about 15 days |
| `system.mutations` | each erase batch's command, one row per table. **Since 2026-12-23 it names a random batch token and no ID** (`REQ-SW03-22` (i)); on the run of 2026-12-15 it held the IDs in plain text | — | none | until 100 later mutations on that table (`finished_mutations_to_keep`), and it holds no ID |
| ZooKeeper's transaction log (`/datalog/version-2/log.*`) | the replicated mutation's command: since 2026-12-23 the batch token, and no ID (searched for on the pinned build on 2026-12-23; on the run of 2026-12-15 it held the IDs) | — | none | until the log rolls (every 100,000 transactions by ZooKeeper's default) and autopurge (3 snapshots, hourly) removes it, and it holds no ID |
| `posthog.np_erase_batch` (a Memory table, since 2026-12-23) | the IDs of the batch running now, under its token | — | — | until the batch ends, whether it succeeded or not; a crashed batch's, until the relay's sweep: at most the longest a batch can run (51 minutes at the defaults: two 30-second requests and five deletes of at most 600 s) and one worker tick. Never written to disk or to ZooKeeper; a ClickHouse restart empties it |
| `system.query_log` | each relay lookup and delete, with the IDs filled in, and any operator query that names an ID | — | 3 days (`np-privacy.xml`) | — |
| PostHog's query archive | nothing (stopped, `REQ-SW03-34` (g)); 0 rows after the run | — | 3 days | — |
| Outdated parts on disk after a mutation | the rows before the delete | — | — | `old_parts_lifetime` (480 s); gone at the recheck half an hour later |
| Container logs (Caddy and the relay included) | not seen | — | — | 30 days by journald (below) |
| Backups | none in the stack as run | no | — | as long as a backup is kept (§7.4) |

So **the relay erases every table an event of the app's shape lands in**, and the TTL holds every ClickHouse table that can hold the ID to at most 30 days. **What neither reaches** is listed under the residues below. Since 2026-12-23 none of them keeps an erased ID without a bound: `system.mutations` and ZooKeeper's log, which did, now hold a batch token in its place (`OI-PRIV-56`, closed).

**Known residues** (the data map above). **(1) and (2), closed on 2026-12-23 (`OI-PRIV-56`): the erase commands ClickHouse keeps name no ID.** On the run of 2026-12-15, `system.mutations` kept every erase batch's command with the erased IDs in plain text, one row per table, until 100 later mutations on that table, and ZooKeeper's transaction log kept the same command until it rolled: a list of exactly the IDs people asked to have erased, without bound on a quiet stack. Bounding either by time was not possible: `finished_mutations_to_keep` counts mutations and has no age, and ZooKeeper rolls its log by transaction count. So the relay no longer writes the IDs into the command. Each batch writes them into `posthog.np_erase_batch`, a Memory table that `apply_erase_view.py` creates, under a random 128-bit token; each delete reads them with `IN (SELECT id FROM posthog.np_erase_batch WHERE batch = '<token>')`; and the batch's rows are deleted when it ends, whether it succeeded or not. A crashed batch's rows are deleted by the sweep each worker tick runs, once they are older than the longest a batch can run, which is derived from the request and mutation timeouts. The kept command then holds the token and nothing else: on the pinned build on 2026-12-23, `system.mutations` and ZooKeeper's data and log directories held the token, and a search for the erased ID found it in none of them (`REQ-SW03-22` (i); the relay's `--self-check` now fails if a kept command names its probe). The IDs still reach `system.query_log`, in the batch's insert, for its 3 days (5). ClickHouse calls a delete with a subquery nondeterministic and refuses it on a replicated table without `allow_nondeterministic_mutations`, which the relay sets: every replica evaluates the subquery against its own copy of the batch table, so the design holds for the single node this stack runs (§2) and must change before a second replica is added. A stack that ran a relay from before 2026-12-23 keeps that relay's commands; none is deployed. **(3) Redpanda keeps the ID about 25 hours, closed on 2026-12-23 (`OI-PRIV-56`):** `log_retention_ms` (`redpanda/.bootstrap.yaml`, `UC-237`) deletes only closed segments, and a segment now closes at one hour (`log_segment_ms`, `UC-457`) or 128 MiB, so a record leaves within about 25 hours, where at Redpanda's default of 14 days a quiet topic kept it about 15 days. P17 checks both and that together they stay within the 30 days of `NP-APP-TELEMETRY-001` §5. Redpanda's own default retention is seven days and PostHog's one-hour Kafka variables are not read by it (a stack whose Redpanda volume predates the file keeps its old values: `NP-MAN-OPS-001` §4 step 1 reads both back). **(4) The warning, dead-letter and duplicate tables are not erased**, only held to their TTLs (30 days, 4 weeks, 7 days); an event of the app's shape reaches them only when ingestion warns, fails or sees a duplicate. **(5) `system.query_log` keeps the relay's lookups and deletes with their IDs for 3 days**, which is what lets the read log (§7.7) record them. **(6) Replicas and backups** (§7.4) are not touched by the relay; the stack as run had neither, and a second replica would also defeat the batch table of (1) and (2). An event still in the broker when a batch runs is written afterwards; the next ask for that ID finds it and queues it again, but an ID the app has already dropped is not asked about again, so such an event stays until the TTL. **Container logs and ClickHouse's server log are bounded by age, to the 30 days of `NP-APP-TELEMETRY-001` §5** (Rev 18, `OI-PRIV-46`). Every service in `docker-compose.neurone.yml` logs to the host's journald (`x-logging`, driver `journald`), and ClickHouse keeps no server file log: `clickhouse/np-privacy.xml` removes `clickhouse-server.log` and `.err.log` and logs to the console at `warning`, so its output joins the rest. On the host, `infra/posthog/host/journald-np-analytics.conf` sets journald's `MaxRetentionSec`, and `np-journal-vacuum.timer` rotates and deletes at that age once a day, because journald deletes a file only when its oldest entry is older than `MaxRetentionSec` and only when something rotates or deletes; so the retention is 30 days less the period, 29 days (`UC-236` is the period). `ci/test_posthog_infra.py` P10 checks the driver of every service and the three host files together, and P13 checks the logger. **What CI cannot check:** that the host files are installed and the timer is running, which `NP-MAN-OPS-001` §3 step 0 and §4 step 1 cover; and that the host runs systemd-journald at all. The journal is the whole host's, so the stack should have a host of its own. The erasure relay writes no ID to its log (`REQ-SW03-22`), and Caddy's logs keep no address and no request header. **A failed query is still logged at `error` with its text**, so a failed erase batch can leave its IDs in the journal, now for at most the same 30 days.

**Re-checked on PostHog's layout (2026-11-30, `OI-ANALYTICS-03` (4); statically, against PostHog's files at the pin).**
- **The events table** is still `posthog.sharded_events` (PostHog's `posthog/models/event/sql.py`), so `ERASE_TABLES`, the grants and the TTL name the right table. **It is not the only table holding the ID:** PostHog's schema also defines `sharded_events_recent` (its own 9-day TTL), a JSON-typed events table and session, warning, dead-letter and person tables with a `distinct_id` column. **Listed on a live stack on 2026-12-15:** the data map above (`OI-PRIV-56`; `UC-200` moved to the register's justified table). The relay now erases five tables and the TTL is set on four and checked on four more.
- **The relay can be refused while another mutation is pending.** PostHog's `default` profile, which `np_erase` uses, sets `number_of_mutations_to_throw` to 1, so an `ALTER … DELETE` fails while any other mutation on the table is unfinished. A failed batch stays queued and is tried again at the next interval; nothing is lost, the deletion is later. The retention script's `MODIFY TTL` is subject to the same.
- **ClickHouse's system logs.** `np-privacy.xml` merges after PostHog's `config.xml` and `hobby.xml`, and until 2026-11-30 it turned back on the query-thread, text and metric logs that PostHog's `hobby.xml` removes; it also set a per-user setting inside `<query_log>`, which ClickHouse ignored, and two more at server level. Now only `query_log`, `session_log`, `crash_log` and `backup_log` are on, each with a TTL of at most 30 days and rows deleted at that age (PostHog's `ttl_only_drop_parts=1` kept a row until its whole monthly part expired), and every other system log is switched off in NeurOne's file itself (P16, `UC-235`).
- **PostHog's query archive held every erased ID for three months; it is now stopped, with a 3-day row TTL behind it** (TTL 2026-12-01, `REQ-SW03-34` (f); stopped by the principal's decision of 2026-12-02, `REQ-SW03-34` (g)). PostHog's hobby migration 0378 copies every finished query from `system.query_log` into `posthog.sharded_query_log_archive_v3` (read through `posthog.query_log_archive`); PostHog clears its text columns after three months and keeps the rest of each row with no limit. **Passing an ID as a query parameter does not keep it out of that text.** ClickHouse fills the parameters into the query before logging it (`src/Interpreters/executeQuery.cpp`, `ReplaceQueryParameterVisitor`, the same in 23.12 and in current master), so every lookup and every batch delete of the erasure relay is logged with its IDs. Until this change this section said the opposite, unchecked. `apply_event_retention.py` now sets a row TTL on that table, `toDateTime(initial_query_start_time) + toIntervalDay(3)`, with `--apply`, and checks it with `--check`, which the daily drift check (A10) runs. 3 days is not chosen on its own: the archive is a copy of `system.query_log`, so it keeps a row no longer than `query_log` does (`np-privacy.xml`, `UC-235`), and a test fails if the two differ; `ARCHIVE_RETENTION_DAYS` may set 1 to 30 and nothing above. **Left:** `system.query_log` itself keeps the IDs 3 days, which is what lets the read log (§7.7) record the relay's reads; a TTL removes rows when parts merge, not at the instant they expire; the table name, the expression and the `MODIFY TTL` grant on PostHog's replicated table, and the stop below, were exercised on the live run of 2026-12-15 (`NP-MAN-OPS-001` Appendix A). **Stopped (the principal, 2026-12-02, option B of `docs/human-input/oi-analytics-03-query-archive.md`).** Under the TTL alone the archive was a second place erased IDs live, for 3 days of query history that `system.query_log` already holds, and nothing NeurOne builds reads it. `stop_query_archive.py --apply` drops every materialized view in `posthog` whose definition reads `system.query_log` (found by its definition, so a renamed view is found too; PostHog's is `ops_query_log_archive_v3_mv`), the view first so that nothing is copied while the archive is emptied, then empties every archive table (a Distributed table's queue flushed, the Buffer flushed with `OPTIMIZE` into the data table, and the data table truncated: ClickHouse 26.9 refuses to truncate a Buffer, found on the live run of 2026-12-15). It keeps the tables: PostHog's `query_log` table in its query language reads them, and now answers nothing. `--check` reads no row of the archive: it passes only if no view in any database reads `system.query_log`, every archive table's `total_rows` is 0 and no insert is queued. It runs as PostHog's administrator (the interim operator path of §7.7), at setup and after every upgrade (§7.3); the daily drift check (A10) does not run it, and the TTL, which it does check, bounds a rebuilt view's copy until then. A view in another database is reported and not dropped. Tested against a fake ClickHouse (`ci/test_posthog_query_archive.py`) and run once on a live throwaway stack, where `--apply` and `--check` exited 0 and the archive held no row (`NP-MAN-OPS-001` §3 step 6, §4 steps 4 and 7, Appendix A).
- **The read log's query-log columns** (`read_log.py`) were written for ClickHouse 23.12; `system.query_log` on 26.9 is to be compared on the live stack.

### 7.7 Who may read the analytics data, and the read log (`OI-PRIV-47`, decided by the principal 2026-11-24; GitHub #970)

The analytics store holds each installation's event timeline under its pseudonymous ID. NeurOne holds no link from that ID to a person, but a timeline per installation is still an internal read that needs an owner and a record. This section is the policy. **Built:** the erasure relay's ClickHouse user (`np_erase`, §7.6), the retention script's (`np_retention`, §7.1), and the read log's entry format and alert rules as a module that nothing runs yet (§7.8). Everything else here is decided and not built.

**Who holds an account.**

- A PostHog account is held only by the **Analytics Lead** role.
- The **CEO** approves each account before it is created.

**Separate users.**

- PostHog's application reaches ClickHouse as its own user, and nothing else uses that credential.
- Each script and each operator has its own ClickHouse user, with only the rights its task needs: `np_erase` may only delete and ask the narrow view which IDs still have events (§7.6), and the retention script's user, `np_retention`, may only read `system.tables` and change the TTL (§7.1; `clickhouse/np-retention-user.xml`, built 2026-11-26). The compose file refuses to start ClickHouse without each of these users' passwords, because a `from_env` password whose variable is unset is an empty one. An operator who needs to read data does so as a named user of their own, so the read log shows who. **Operators and the access administrator** (Rev 23, `OI-PRIV-47`, `REQ-SW03-45`): `np_access_admin` (`clickhouse/np-access-admin-user.xml`, its own password, `analytics-internal` and loopback only) creates users and the one operator role and runs `apply_erase_view.py`; it holds no delete right, and holds with grant option exactly the rights it hands on. Each operator is a user of their own with the role `np_operator` (`clickhouse/np-operator-role.sql`), which grants exactly the reads, probe inserts and `OPTIMIZE` that the checks of `NP-MAN-OPS-001` §4 run, and nothing else; the self-check's temporary user is given `INSERT` only. So no person runs a query as PostHog's `default`, and every operator's reads are in the query log under their own name. `ci/test_posthog_read_access.py` holds the grants on the text. **Not exercised on a live ClickHouse.**

**Every read is recorded.**

- **Reads through PostHog** are recorded by a sign-in proxy in front of PostHog's pages. It records the signed-in person and each page they view. ClickHouse cannot do this, because every PostHog query reaches it as PostHog's one application user. The capture endpoints the apps post to, and `/np/erase`, stay outside the proxy: they read nothing.
- **Reads directly in ClickHouse** are recorded per user, which the separate users make attributable.
- **What an entry holds:** who, when, which page or table, the number of rows returned, and a hash of the query. **No analytics ID and no query values.** A page whose path carries an ID (a person or event view) is recorded with the ID removed. Otherwise the log would be a second copy of the IDs that erasure (§7.6) cannot reach.

**Where the log is kept.**

- Off the analytics host, in write-once storage with a deletion lock (S3 Object Lock, [GCS](GLOSSARY.md#gcs) bucket lock or Azure immutable blob), owned by the **Privacy Lead**. The Analytics Lead and the CEO can neither edit nor delete it.
- In an EU region wherever EU users are in scope (§6.3).
- **Kept for 12 months, rolling, from each entry's creation, then deleted.** The lock is set to 12 months and a deletion rule follows it, so write-once does not become kept-forever. Sources, both checked against their text on 2026-12-10 (`OI-PRIV-47`): [CNIL](GLOSSARY.md#cnil) deliberation 2021-122 of 14 October 2021, its recommendation on logging measures, recommends keeping logs for between six months and one year, which it judges enough in most cases (§8), and asks for a precise, documented justification for a longer period (§16 to §17 where the log serves internal control, §20 to §21 otherwise; read from the deliberation published on cnil.fr). The UK [NCSC](GLOSSARY.md#ncsc)'s *10 Steps to Cyber Security: logging and monitoring* recommends storing the most important logs for at least 6 months, because incidents can take months to detect. 12 months is the top of the CNIL's range and above the NCSC's floor. "Rolling" is this document's word for counting from each entry's creation, not the CNIL's.

**Review.**

- The **Privacy Lead** reviews the log **at least quarterly**, and whenever an alert fires. The quarterly minimum is the principal's choice, with no external source (`UC-209`). What raises an alert is listed below.
- **The Privacy Lead's review records are a separate record from the log.** They say what was reviewed, when, and what was found, and they hold no analytics data. They are kept for **no more than 3 years** (the principal, 2026-11-24). **No external source states that figure for these records** (`UC-390`). It was credited to the same CNIL recommendation as the usual maximum for internal-control records, but read against the deliberation's text (2026-12-10, `OI-PRIV-47`), its three years is the longest it judges justifiable, in the most common cases, for keeping the **logs themselves** where logging serves internal control (§19), and only where the controller shows a risk of misuse and has documented investigation procedures (§17). It sets no period for records of reviewing a log. **They are kept in a restricted folder in the company's document system** (decided by the principal 2026-11-24): only the Privacy Lead can write there and the CEO can read, version history stays on so an edit to a record shows, and a retention label deletes each record 3 years after it is created. They are kept out of this repository, whose readers are too many and whose history cannot delete at 3 years.

**Alerts** (decided by the principal 2026-11-24). Each trigger below is something that should never happen, so every occurrence raises an alert and none needs a threshold:

| # | Trigger | What it catches |
|---|---|---|
| A1 | A read by an identity not on the approved list | A PostHog account the CEO did not approve, or a ClickHouse user not in the list of users |
| A2 | PostHog's own ClickHouse credential used from anywhere but the PostHog container | Direct use of the application's credential, which the separate-users rule forbids |
| A3 | A refused query on an analytics table | A script or a person attempting more than their grant |
| A4 | A PostHog page reached without passing through the sign-in proxy | A read that would never reach the log |
| A5 | An account or permission created, changed or removed | A PostHog account, ClickHouse user or grant, checked against a CEO approval |
| A6 | One installation's events viewed on their own | Looking at a single pseudonymous timeline instead of aggregates: a single-installation page in PostHog (the page type survives the ID's removal), or a ClickHouse query filtering on `distinct_id` by any user but `np_erase` (whose reads go through its narrow view, run as `np_erase_definer`) |
| A7 | An export or bulk download | Data leaving the store in bulk |
| A8 | The read log stops arriving | A stopped forwarder, which would silence every other alert; detected by a heartbeat entry that goes missing |
| A9 | The locked bucket's lock, retention or deletion rule changed, or a deletion attempted | Tampering with the audit trail |
| A10 | A privacy setting drifts | IP anonymisation off, session recording or autocapture on, or the event TTL changed; found by running `apply_project_settings.py --check` and `apply_event_retention.py --check` on a schedule |
| A11 | An erasure fails | The relay answered `502`, so a withdrawal's deletion is at risk (§7.6) |

**Routing** (decided by the principal 2026-11-24). A1, A2, A4, A8, A9 and A11 alert the Privacy Lead **immediately**: each means a control is failing or being bypassed. A3, A5, A6, A7 and A10 alert the Privacy Lead **within the week**: they are often legitimate (an approved new account, a planned export), and each needs a recorded reason. **The CEO is copied on A9, and on any alert caused by the Privacy Lead's own account**, so the person who reviews the log is not the one person it cannot catch. Every alert and its outcome goes into the Privacy Lead's review records.

**Deferred until a baseline exists.** Three triggers need a threshold: (B1) rows returned by one person in a day well above their measured normal; (B2) access at an unusual time or from a new device or location, where the identity provider's own signal is preferred; (B3) a burst of `429` answers from the erasure relay (`OI-PRIV-48`). Their values are set from the measured log at the first quarterly review after the log is running, not chosen beforehand, so each rests on a measurement (`CLAUDE.md` §19).

**To build** (`OI-PRIV-47`; what is built is in §7.8): the sign-in proxy and the identity provider behind it, recording each page's type so A6 and A7 can be seen; the log forwarder, its heartbeat (A8) and the locked bucket; ~~a ClickHouse user per remaining script and per operator~~ (built in Rev 23: the access administrator, the operator role and a user per operator, above; creating them on the deployed stack is `NP-MAN-OPS-001` §3 step 3a); alerts A1 to A11 wired to a channel, including the schedule A10 runs on and counters the erasure relay exposes while it runs (today it prints them only at shutdown) for A11; and a check, against the pinned PostHog commit (§7.3), of whether PostHog records page views itself (as far as is known, self-hosted PostHog records changes, not views).

### 7.8 The read log: entry format, pipeline and alert rules (`OI-PRIV-47`; built and wired, not deployed)

`infra/posthog/read_log.py` is the part of §7.7 that does not wait on the deployment: what one entry is, how a proxied page or a ClickHouse query becomes one, and which entries raise which alert, routed how (`REQ-SW03-40`, tested by `ci/test_posthog_read_access.py`). It forwards nothing, stores nothing and sends nothing itself.

**The pipeline built on it** (2026-11-29, `REQ-SW03-42`, tested against fakes by `ci/test_posthog_read_log_pipeline.py`):

- `infra/posthog/page_recorder.py` is the sign-in check Caddy asks before every PostHog page. It asks oauth2-proxy who is signed in, writes the page's entry to a spool, and only then lets the read through. Only the account's username names the reader, because a Cognito user may be allowed to edit their email or preferred name. A browser that is not signed in is sent to the sign-in and back; anything else not signed in gets 401, and a read it cannot record gets 503. Static assets pass unrecorded. It keeps no request log.
- `infra/posthog/read_log_forwarder.py` takes the spool and the ClickHouse query log, the latter as its own user `np_readlog` (`clickhouse/np-readlog-user.xml`), which may read only the query-log columns it uses. It adds a heartbeat every 300 s and uploads one numbered object per cycle to the locked bucket. Nothing advances until the bucket has accepted the object. It then publishes the entries' alerts to SNS. The cycle is every 60 s, no longer than the heartbeat; the figure is `UC-225`.
- `infra/posthog/drift_check.py` runs the two `--check` scripts once a day and writes their exit codes for A10.
- The erasure relay now writes its counters to a file after each batch tick (`ERASE_METRICS_PATH`), so A11 sees failures while it runs.
- `infra/read-log-aws/` is the AWS side, as Terraform: the locked bucket, CloudTrail into a second locked bucket, the A8 alarm, the A9 and A5 (Cognito) rules, the three SNS email topics, the Cognito user pool and its `oauth2-proxy` client, and the forwarder's [IAM](GLOSSARY.md#iam) user, which may only put objects and publish. Its README gives the apply steps and the `oauth2-proxy` settings.

**Wired into the stack** (2026-11-30, `REQ-SW03-42` (h)): `docker-compose.neurone.yml` runs `oauth2-proxy`, the page recorder, the forwarder and the daily drift check, and mounts the `np_readlog` user with its password required. The Caddyfile sends `/oauth2/*` to `oauth2-proxy`, and asks the recorder (`forward_auth`) before every other request that goes to PostHog's web server; `ci/test_posthog_infra.py` P14 fails a route to PostHog that skips it. What the wiring settles, and what it leaves:

- **Two read-log services reach outside the host**, `oauth2-proxy` (it asks Cognito) and the forwarder (it writes to S3 and SNS), on `analytics-external`. Neither is on `analytics-internal`, where PostHog's passwordless `default` user is admitted: `oauth2-proxy` and the page recorder sit on `analytics-front`, where Caddy reaches them, and the forwarder reaches ClickHouse on `analytics-readlog`, a network only the two of them share (P5's network plan names each).
- **A2 watches every ClickHouse user PostHog connects as.** At the pinned commit that is `default`, `api`, `app`, `billing`, `dict_reader` and `signals`, not one `posthog` user, from seven of its containers. Both lists are in the compose file, and are re-read at every upgrade (§7.3): a user or container PostHog adds raises A1 or A2 until it is listed. The approved list (`read-log-approved.json`, git-ignored, from the example beside it) names the same users.
- **The drift check reaches PostHog's API directly** on the internal network, so it does not pass the recorder. Its key is scoped `project:read` only, which reads the project's settings and no event, person or query; it is a different key from the one `apply_project_settings.py --apply` needs.
- **The forwarder's one third-party dependency**, boto3, is installed at start from a pin that names every file by its sha256 (`read-log-forwarder.requirements.txt`), so a changed package is refused.
- **Not confirmed:** the `oauth2-proxy` flag names (the release's documentation could not be read when this was written; an unknown flag stops it from starting, and then no page is served), and which claim it returns as `X-Auth-Request-User` (the approved list must name exactly that value, or every read raises A1). Both are checked on the running stack before it is relied on.

**Not done yet.** Nothing is applied or deployed, and nothing has run against a live stack. **Terraform checks the AWS side in CI** (since 2026-12-10, `OI-PRIV-47`): the `read-log-terraform` job of `posthog-infra-ci.yml` runs `terraform fmt -check`, `terraform init -backend=false` and `terraform validate` on `infra/read-log-aws/` whenever it changes, at the version pinned in `.github/toolchain.json`, with no backend and no AWS credentials. `terraform plan` needs the account, so it is still the first apply's step.

**Working assumption: AWS, with Amazon Cognito as the identity provider (the user, 2026-11-27), and email to role addresses as the alert channel (the user, 2026-11-29).** The company has no cloud or identity provider yet, so nothing else decided either. It may be revisited before anything is deployed. What it means for the build:

- **The locked bucket** is S3 with Object Lock in compliance mode, a default retention of 12 months, and a lifecycle rule that expires each object after it. It sits in an EU region (Frankfurt or Ireland) wherever EU users are in scope (§6.3). It lives in its own AWS account under an AWS Organization, separate from any account that runs the analytics host, and the Privacy Lead is that account's only administrator.
- **A9** reads CloudTrail for that account. It needs management events, which cover changes to the lock, retention, lifecycle or bucket policy. It also needs S3 data events for deletes and retention changes on objects; these must be switched on and cost extra.
- **The identity provider is Amazon Cognito** (the user, 2026-11-27): a user pool in the same account as the bucket, behind `oauth2-proxy` over [OIDC](GLOSSARY.md#oidc). It holds only the CEO-approved accounts (§7.7), and the account name is the entry's `who`. Self sign-up is off. Multi-factor sign-in is required, because the account reads every installation's timeline: [NIST SP 800-63B-4](GLOSSARY.md#nist-sp-800-63b) (August 2025, which supersedes the 2017 revision) requires proof of possession and control of two distinct authentication factors at its assurance level 2 (section 2, *Authentication Assurance Level 2* and its *Permitted Authenticator Types*), as the 2017 revision did (§4.2). The pool's password rule follows the same document's *Password Verifiers*: a password used only with a second factor may be shorter than the 15 characters a single-factor password needs, but at least eight, and no composition rule is imposed. Checked against the text on 2026-12-10 (`OI-PRIV-47`). Cognito's own sign-in events (where its tier provides them) are the identity-provider signal B2 prefers. The proxy's own request log must be turned off, because it writes raw paths with the IDs in them; the page record comes from `read_log.from_proxy()` instead. For the same reason, a load balancer's built-in sign-in and its access logs must not be used to record pages.
- **The alert channel is email to role addresses** (the user, 2026-11-29): Amazon SNS in the same account, with three topics. *Immediate* and *week* go to the Privacy Lead's role address, and *CEO* goes to the CEO's. A role address, not a person's own, survives a change of person. An email address receives nothing until it confirms its subscription.

**One entry** is one JSON object on one line:

| Key | Holds |
|---|---|
| `v` | `1`, the format version |
| `seq` | The forwarder's counter, one more per entry, so a lost entry shows as a gap (A8) |
| `at` | When the read happened, UTC, whole seconds |
| `source` | `proxy` (a PostHog page), `clickhouse` (a query) or `heartbeat` |
| `who` | The identity provider's account name, the ClickHouse user, or the forwarder's name |
| `object` | `proxy`: the path with every segment not on the module's list of route words replaced by `:id`, and no query string. `clickhouse`: the tables read. `heartbeat`: empty |
| `kind` | `read`, `single_installation` (A6), `export` (A7), `access_change` (A5) or `heartbeat` |
| `rows` | Rows returned, or `null` for a page (the proxy cannot see them) |
| `query` | ClickHouse's `normalized_query_hash`, which ClickHouse computes with every literal removed, or `null` |
| `outcome` | `ok`, `refused` (A3) or `error` |
| `origin` | For a query: `application` if it came from PostHog's own container, else `other` (A2). The address it was decided from is not kept |

**What is never in an entry:** an analytics ID, a query's text or any value in it, a client address, a user agent or a request header. The redaction is unconditional (`CLAUDE.md` §5.1 rule 2): it keeps the segments on a fixed list and replaces every other segment, so it never has to recognise an ID, and a route word PostHog adds later is recorded as `:id` until the list learns it. The query's text and address are read only to classify the query, then dropped. The module refuses to produce an entry that breaks any of this. **Known limit:** the per-query `kind` reads the query text with patterns, so a single-installation filter written in a form the pattern does not know is recorded as `read`. That makes A6 for ClickHouse a best effort. The table and the user are still recorded.

**Where each alert comes from:**

| # | Raised by | Built |
|---|---|---|
| A1, A2, A3, A5, A6, A7 | One entry: an identity not on the approved list; `posthog` with origin `other`; outcome `refused`; kind `access_change`; kind `single_installation` from anyone but `np_erase`; kind `export` | Built: the forwarder raises them for each uploaded entry. A5 for the Cognito pool comes from an EventBridge rule |
| A4 | PostHog's own request log showing a page the proxy did not record | No detector. Prevented instead: PostHog is reachable only through Caddy, and Caddy sends every page through the recorder first (`ci/test_posthog_infra.py` P14). The drift check's settings read is the one API call that does not pass it, and its key reads no analytics data |
| A8 | No object for `HEARTBEAT_SECONDS` × `HEARTBEAT_MISSED` (300 s × 3), or a gap in `seq`. The forwarder writes a heartbeat every 300 s whether or not anyone read anything | Built: a CloudWatch alarm on the bucket's put count, in AWS, because a stopped forwarder cannot report itself. The gap rule is in `read_log.py` for the review. The figures are `UC-221` |
| A9 | CloudTrail for the bucket's account: management events, and the bucket's object-level write events | Built as Terraform, not applied: an EventBridge rule to the immediate and CEO topics, which also catches changes to the trail itself |
| A10 | `apply_project_settings.py --check` or `apply_event_retention.py --check` not exiting 0 (exit 2, unreadable, counts), or the checks not run in the last 7 days. They run once a day | Built: `drift_check.py` writes the codes, and the forwarder raises the alert. The 7-day bound follows from A10's within-the-week routing; the daily schedule is `UC-222` and is not yet installed on a host |
| A11 | The erasure relay's `failed` counter rising, or resetting (a restart loses the counts in between, so a reset is raised too) | Built: the relay writes its counters after each batch tick, and the forwarder compares them |

Routing is as §7.7 decides: every alert goes to the Privacy Lead; A1, A2, A4, A8, A9 and A11 at once, the rest within the week; the CEO is copied on A9 and on any alert whose `who` is one of the Privacy Lead's own identities.

**What the forwarder must establish on a real stack before it is trusted:** that ClickHouse's query log records every query of every named user. `np-privacy.xml` keeps the query log for 3 days and sets `log_queries_min_query_duration_ms` to 1000 inside the `<query_log>` element, which is a per-query setting, not a log setting, so whether short queries are logged is unconfirmed. The forwarder must read the log well inside 3 days, and must keep only the fields above when it does.

## 8. Permitted and prohibited property reference

This section is the PostHog-specific view of NP-APP-TELEMETRY-001. The authoritative source is `docs/np_app_telemetry_001.md`.

### 8.1 Permitted properties (complete list)

```
engagement_tier          "new" | "active" | "established" — never raw count
step_name                onboarding step identifier (string enum)
feature_name             non-health feature name (string enum)
```

**This list is out of date and is not the authority** (Rev 6): the permitted properties are the eight of `NP-APP-TELEMETRY-001` §3 (nine until `onboarding_step` was removed, `OI-PRIV-05` (f)), which name neither `step_name` nor `feature_name`, and the core drops an event that carries either.

`engagement_tier` is the only property permitted to describe app usage intensity. It is defined as:
- `"new"` — 1–5 app launches
- `"active"` — 6–50 app launches
- `"established"` — 51+ app launches

It counts app launches, not stimulation sessions. It resets on uninstall.

### 8.2 Prohibited properties (complete list for PostHog denylist)

The following must never reach ClickHouse. The server-side Property Filter (§4) drops them as a backstop; the iOS SDK must not send them in the first place.

**Biometric / UHDR-adjacent:**
- `imp`, `impedance`, `impedance_flags`, `pass_flags` — [electrode impedance](GLOSSARY.md#electrode-impedance)
- `eeg`, `eeg_*` — any EEG-related property
- `hrv`, `rmssd`, `heart_rate`, `bpm`, `ppg` — cardiac data
- `coherence_raw`, `coherence_score` — [HRV](GLOSSARY.md#hrv) coherence
- `rr_interval`, `rr_*` — [R-R interval](GLOSSARY.md#r-r-interval) data
- `adapt_trigger`, `adaptation_event`, `adapted_*` — adaptation log data
- `session_timestamp`, `completedAt`, `epoch` — exact timestamps (UHDR-class)
- `session_sequence`, `session_count` — raw session count integer (use `engagement_tier`)

**Device / location:**
- `$geoip_*` — any GeoIP property (DISABLE_MMDB makes these empty but deny as belt-and-suspenders)
- `$ip` — raw IP address
- `$initial_current_url`, `$current_url`, `$referrer`, `$referring_domain`, `$initial_referring_domain`

### 8.3 How to modify this list

To add a prohibited property:
1. Update `docs/np_app_telemetry_001.md` (source of truth, requires doc revision)
2. Add the property to the PostHog Property Filter app (§4.3)
3. Update the iOS SDK to ensure the property is never sent (PR with test)
4. Update §8.2 of this document to match

---

## 9. Health monitoring

PostHog's web service exposes a health check endpoint. Ask it inside its container: through the proxy, Caddy sends `/_health` through the operator login like every path it does not serve itself (§7.7), and on the live run of 2026-12-15 it answered 503 there while the login was down (`NP-MAN-OPS-001` Appendix A).

```bash
docker compose exec web curl -fsS http://localhost:8000/_health
# → ok
```

Container health:
```bash
docker compose ps          # all containers should show "healthy" or "running"
docker compose logs --tail=50 posthog
docker compose logs --tail=50 posthog-plugin-server
```

ClickHouse query activity:
```bash
docker compose exec clickhouse clickhouse-client \
  --user posthog --password "$CLICKHOUSE_PASSWORD" \
  --query "SELECT count() FROM system.query_log WHERE event_date = today()"
```

---

## 10. Relationship to other NP documents

| Document | Relationship |
|----------|-------------|
| `docs/np_app_telemetry_001.md` (NP-APP-TELEMETRY-001 Rev 2) | **Source of truth** for permitted/prohibited properties and SDK init gate |
| `docs/np_priv_audit_001.md` (NP-PRIV-AUDIT-001 Rev 1) | AUDIT-01 (analytics vendor not selected) and AUDIT-02 (SDK init gate) — self-hosting closes AUDIT-01 |
| `docs/np_priv_analysis_002.md` (NP-PRIV-ANALYSIS-002) | AnalyticsGate.reset() wired to consent withdrawal — applies equally to PostHog SDK |
| `docs/np_priv_rem_001.md` (NP-PRIV-REM-001) | STEP-05 (analytics vendor DPA) — self-hosting eliminates the third-party DPA requirement |
| `docs/np_priv_notice_001.md` (NP-PRIV-NOTICE-001) | §3 (app analytics disclosure) — references self-hosted analytics; no third-party name needed |
| `infra/posthog/docker-compose.neurone.yml` | NeurOne's controls over PostHog's hobby compose file (§2, §7.3) |
| `infra/posthog/pin_posthog.py`, `posthog-pin.json`, `docker-compose.pin.yml` | The pin to one PostHog commit and its check (§7.3) |
| `infra/posthog/clickhouse_version_guard.py` | The ClickHouse minimum-version guard (§7.3) |
| `infra/posthog/.env.example` | Environment variable reference |
| `infra/posthog/clickhouse/np-privacy.xml` | ClickHouse system log TTLs |
| `infra/posthog/caddy/Caddyfile` | The stack's only entrance: TLS, address stripping, which endpoints are served |

---

## 11. Compliance checklist — close AUDIT-01

The following must be completed to close AUDIT-01 (analytics vendor not selected, blocking external beta):

- [ ] Deploy PostHog locally using this configuration
- [ ] Complete first-time UI setup (§3.3 and §3.4)
- [ ] Install and configure the Property Filter app (§4.1 and §4.2)
- [ ] Verify denylist enforcement (§4.4) using a test event from the simulator
- [ ] Integrate PostHog iOS SDK with `AnalyticsGate` — SDK init only post-consent
- [ ] Verify `AnalyticsGate.reset()` calls `PostHogSDK.shared.optOut()` on consent withdrawal
- [x] Pin the stack to one PostHog commit (§7.3; `posthog-pin.json`)
- [ ] Update `PrivacyInfo.xcprivacy` — PostHog SDK will have required entries; self-hosting means no third-party domain disclosure needed for data *transmission* (only the SDK binary's API usage declarations)
- [ ] Update `docs/np_app_telemetry_001.md` to record PostHog as the selected analytics platform

---

*Self-hosting PostHog eliminates the third-party analytics DPA (NP-PRIV-REM-001 STEP-05), simplifies PrivacyInfo.xcprivacy, and satisfies EU data residency requirements by deploying in an EU cloud region.*

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 5 | 2026-11-21 | NeurOne Software Engineering | **§7.6: the app keeps a queued ID on every 4xx and asks again at its next launch; only a 2xx drops it, so a relay deployed at the wrong path or behind a refusing proxy loses nothing (`OI-PRIV-08` (2), `REQ-SW03-19` (b)).** |
| 6 | 2026-11-16 | NeurOne Software Engineering | **Permitted events table follows `NP-APP-TELEMETRY-001` §3.3: `consent_granted` and `consent_revoked` removed, `screen_viewed` and `error_reported` added; §8.1 marked out of date (`step_name` and `feature_name` were never permitted) (`OI-PRIV-05`).** |
| 7 | 2026-11-19 | NeurOne Software Engineering | **§3.4: the proxy's access log and default logger delete the client's address, port and forwarding headers, checked by `ci/test_posthog_infra.py` P8 and P9; the relay of `NP-APP-TELEMETRY-001` §4.1 is decided and not built.** |
| 8 | 2026-11-20 | NeurOne Software Engineering | **§3.4 and §7.1: the principal set event retention to 30 days on 2026-11-20 (`NP-APP-TELEMETRY-001` §5 promises deletion of a withdrawn person's ID within 30 days). It is `EVENT_RETENTION_DAYS`, applied as a ClickHouse TTL by `apply_event_retention.py` and checked with `--check`; the policy is cited beside the value, and a value above 30 is flagged as breaking it. Not run against a real stack.** |
| 9 | 2026-11-21 | NeurOne Software Engineering | **The network-address paragraph: the analytics proxy removes nine client-address headers before PostHog and the erasure relay, and its logs keep no request header (`OI-PRIV-51`).** |
| 10 | 2026-11-25 | NeurOne Software Engineering | **New §7.7: the analytics access policy decided on OI-PRIV-47, with its alerts. Analytics Lead accounts approved by the CEO; separate ClickHouse users; every read recorded (PostHog through a sign-in proxy); a minimised log in write-once storage owned by the Privacy Lead, kept 12 months (CNIL 2021-122, UK NCSC); quarterly review; review records kept apart for at most 3 years. §7.6: the erasure relay's 202 for queued, decided on OI-PRIV-48 and built in both halves; the relay answers from its queue and the store and deletes in batches.** |
| 11 | 2026-11-25 | NeurOne Software Engineering | **§7.6 Known residues: container logs are bounded by size, not age (P10, `UC-211`); ClickHouse's own server log is unbounded (`OI-PRIV-46` (2)).** |
| 12 | 2026-11-27 | NeurOne Software Engineering | **§6.2: a physical device goes through Caddy (the https profile) and no other way; the plain-HTTP App Transport Security option is removed, because PostHog is published on 127.0.0.1 only (OI-PRIV-50). §7.6: np_erase is admitted from the host name erase-relay only, which carries into the rebuilt stack (OI-ANALYTICS-03), checked by P11; the self-check runs with --use-aliases.** |
| 13 | 2026-11-27 | NeurOne Software Engineering | **§7.1, §7.7, new §7.8: the retention script's ClickHouse user `np_retention` is built, and ClickHouse refuses to start without each script user's password; §7.8 specifies the read log's entry format and where each alert comes from, with the A8 heartbeat (`UC-221`) and A10's schedule (`UC-222`). Nothing is deployed (`OI-PRIV-47`).** |
| 14 | 2026-11-27 | NeurOne Software Engineering | **§7.6 Known residues: ClickHouse's server log is bounded by size, not age (`np-privacy.xml` `<logger>` at `warning`, three archived files of 10 MB per log, `UC-223`, checked by `ci/test_posthog_infra.py` P13 with the mount); a failed query is still logged with its text; neither log is bounded by age (`OI-PRIV-46`).** |
| 15 | 2026-11-27 | NeurOne Software Engineering | **§7.8: AWS and Amazon Cognito are the working assumptions for the read log (the user, 2026-11-27): S3 Object Lock in compliance mode in its own account, with A9 read from CloudTrail; the identity provider is Amazon Cognito behind `oauth2-proxy`, with self sign-up off and multi-factor sign-in required (NIST SP 800-63B); the alert channel stays open (`OI-PRIV-47`).** |
| 16 | 2026-11-29 | NeurOne Software Engineering | **§2, §3.1, §3.2, §6, §7.3, §10, §11: the stack is PostHog's hobby compose at one pinned commit plus NeurOne's layer; new §7.3 states the pin-by-commit rule (ClickHouse and every image PostHog versions come from the commit's file; PostHog-built images by digest with a checked ancestor revision, option A), the 24.10 version guard on top of it, and the upgrade procedure; Caddy always runs and refuses PostHog's other public endpoints; the known gap of PostHog's passwordless ClickHouse default user is stated (OI-ANALYTICS-03).** |
| 17 | 2026-11-29 | NeurOne Software Engineering | **§7.8: the read log's pipeline is built (page recorder, forwarder with its `np_readlog` user, drift-check runner, the relay's live counters, the AWS side as Terraform), not deployed or wired; email to role addresses is the alert channel (the user, 2026-11-29); the alert table says where each alert is built; the forwarder's cycle is `UC-225` (`OI-PRIV-47`).** |
| 18 | 2026-11-30 | NeurOne Software Engineering | **§2: four networks, and PostHog's ClickHouse users admitted from analytics-internal and loopback only, so the erasure relay connects as np_erase alone and Caddy cannot reach ClickHouse (P5, P15). §7.3: reference copies of PostHog's ClickHouse files and --vendor-only. §7.5, §7.6: Redpanda keeps topics 24 hours (P17, UC-237); the system logs merged over PostHog's config (only four on, each at most 30 days, P16, UC-235); the events table confirmed; the tables beyond it, the mutation limit, PostHog's three-month query archive and the read-log columns recorded as open (OI-ANALYTICS-03). Also (OI-PRIV-46, #1153): §7.6 Known residues: container logs and ClickHouse's server log are bounded by age to the 30 days of NP-APP-TELEMETRY-001 §5. Every service logs to the host's journald, ClickHouse keeps no file log and logs to the console, and the host's journald keeps 29 days with a daily rotate-and-vacuum timer (30 days less the period, UC-236); CI P10 and P13 check it (OI-PRIV-46).** |
| 19 | 2026-11-30 | NeurOne Software Engineering | **§7.8: the read log is wired into the stack (compose services, Caddy `forward_auth` before every PostHog route, `np_readlog` mounted); the recorder trusts only the Cognito username and sends a signed-out browser to the sign-in; A2 covers all six ClickHouse users PostHog connects as; the drift check's key is `project:read` only; the A4 row says how it is prevented; still not deployed (`OI-PRIV-47`).** |
| 20 | 2026-12-01 | NeurOne Software Engineering | **Revision references corrected, no content change: the network-address note is Rev 7 (was 5); the permitted-events note, the out-of-date §8.1 note and the literal-list note are Rev 6 (were 5); "listed here through Rev 5" (was 4). Each was written as a token by its own pull request and resolved by another fragment's assignment (#1165).** |
| 21 | 2026-12-01 | NeurOne Software Engineering | **§7.6: the query-archive residue corrected (ClickHouse fills query parameters into the logged text, so the relay's lookups and deletes archived every erased ID for three months) and repaired (a 3-day row TTL, `REQ-SW03-34` (f)); §3.4 notes the script covers the archive.** |
| 22 | 2026-12-01 | NeurOne Software Engineering | **§7.3, §7.6, §7.7: np_erase holds ALTER DELETE on the events table and SELECT on its narrow view, np_erase_present_sharded_events, which returns, for a list of IDs, those that still have events and runs as np_erase_definer (no host, exactly SELECT(distinct_id)); its password can no longer list the IDs; apply_erase_view.py creates and checks the view, and the upgrade procedure re-checks it (OI-ANALYTICS-03 (5)).** |
| 23 | 2026-12-02 | NeurOne Software Engineering | **§7.6, §7.7: apply_erase_view.py runs as np_access_admin; each operator is a ClickHouse user of their own with the role np_operator, and the self-check user is given INSERT only; the per-operator users leave §7.7's To-build list (OI-PRIV-47, REQ-SW03-45).** |
| 24 | 2026-12-02 | NeurOne Software Engineering | **§7.3, §7.6: PostHog's query archive is stopped (the principal, 2026-12-02, option B): stop_query_archive.py drops every view that copies system.query_log and empties the archive's tables, and its check reads no archive row; the upgrade procedure re-checks it; the 3-day row TTL stays as the backstop (OI-ANALYTICS-03, REQ-SW03-34 (g)).** |
| 25 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 26 | 2026-12-11 | NeurOne Software Engineering | **§7.7: the CNIL 2021-122 (§8, six months to one year; §16 to §21, a documented justification for longer) and UK NCSC (at least 6 months for the most important logs) citations checked against their text, and the 12-month retention stands on them; the 3-year bound on the Privacy Lead's review records has no external source, because the CNIL's three years (§19) is a ceiling for keeping logs that serve internal control, not for review records (UC-390). §7.8: CI checks infra/read-log-aws with terraform fmt -check, init -backend=false and validate (posthog-infra-ci.yml, read-log-terraform); the NIST SP 800-63B-4 citations checked (two distinct factors at AAL2; Password Verifiers: at least eight characters for a password used only with a second factor, no composition rules) (OI-PRIV-47).** |
| 27 | 2026-12-11 | NeurOne Software Engineering | **§5 (permitted events), §8.1: `onboarding_step_completed` carries no `onboarding_step`, and the permitted properties are eight; the property was removed with its consent-flow values (`NP-APP-TELEMETRY-001` §3, `OI-PRIV-05` (f)).** |
| 28 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 29 | 2026-12-15 | NeurOne Software Engineering | **§7.6: the data map of where the ID lives, observed on a live stack at the pin on 2026-12-15 (five ClickHouse tables, three Redpanda topics, nothing in Postgres, Redis, object storage or the logs); the relay erases the five tables and the TTL covers every ClickHouse table that can hold the ID; residues named: system.mutations and ZooKeeper's log keep erased IDs without bound on a quiet stack, Redpanda keeps the ID about 15 days, not 24 hours, the warning, dead-letter and duplicate tables are bounded, not erased (OI-PRIV-56). §3.4, §7.3, §7.5, §9: the run of 2026-12-15 and what it found (the archive's Buffer is flushed, not truncated; the health check asks web directly).** |
| 30 | 2026-12-23 | NeurOne Software Engineering | **§7.5, §7.6: residues (1) to (3) closed (`OI-PRIV-56`). The relay's deletes read the IDs from the in-memory batch table, so `system.mutations` and ZooKeeper's log keep a batch token and no ID (checked on the pinned build); the batch table added to the data map; Redpanda's `log_segment_ms` is one hour (`UC-457`), so a record leaves the broker within about 25 hours, not 15 days; the batch table holds on a single-node ClickHouse only.** |

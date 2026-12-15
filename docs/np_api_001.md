# T2 Clinical Scripting API Specification

**Project:** NeurOne

**Document:** NP-API-001

**Revision:** 9

**Date:** 2026-12-15

**Status:** DRAFT

**Effective Date:** 2026-06-07

**Author:** SmartyPants / PAI

**Approved By:** TBD (Privacy Lead sign-off required before external publication)

**References:** [NP-INT-FHIR-001](np_int_fhir_001.md) Rev 1, [NP-PRIV-REM-001](np_priv_rem_001.md) Rev 1 (STEP-15), [NP-LEGAL-BAA-001](np_legal_baa_001.md) Rev 1, np_npps_ref_001.md, [NP-SW-001](np_sw_001.md) Rev 1, [NP-APP-TELEMETRY-001](np_app_telemetry_001.md) Rev 2

**Related Issues:** —

**Gate:** NP-COORD-001 G1 (NP-PRIV-REM-001 STEP-15)

**IEC 62304 Class:** —

**Supersedes:** —

**Parent Document:** —

---

## §1 Purpose and Scope

The [NeurOne](GLOSSARY.md#neurone) [T2](GLOSSARY.md#t2) Clinical Scripting [API](GLOSSARY.md#api) enables authorised researchers and clinicians to:
- Send a custom [NPPS](GLOSSARY.md#npps) [session protocol](GLOSSARY.md#session-protocol), sealed, to a patient's NeurOne app, which compiles it, shows it to the patient and
  signs it on the patient's own device (§3.1)
- Follow a live session's progress (phase only, no [UHDR](GLOSSARY.md#uhdr), §4.4) via WebSocket, in the room
- Receive the session data the patient granted, sealed by the patient's app, and build [FHIR](GLOSSARY.md#fhir) R4 resources from it on the
  clinic's side (§3.4)
- Query [SHDR](GLOSSARY.md#shdr) device health metrics for fleet monitoring

~~Upload and compile custom NPPS session protocols to a patient's NeurOne T2 device~~ and ~~Retrieve FHIR R4-formatted
session outcome data~~ were retired 2026-12-08 ([the principal](GLOSSARY.md#the-principal), `OI-PRIV-96`, option A): a NeurOne server compiled the
first and served the second from data it could read (§3).

**This is not a consumer API.** Every API key holder must:
1. Have an active [Business Associate Agreement](GLOSSARY.md#baa) (BAA, NP-LEGAL-BAA-001) on file before key issuance. Which party is the
   covered entity and which the business associate, now that NeurOne holds T2 health data only as ciphertext with no key
   (§3.0), is put to counsel (`OI-PRIV-99`)
2. Receive Privacy Lead approval for their intended use case
3. Be subject to an independent security audit (NP-SEC-PENTEST-002, STEP-26) before any external clinical key is issued

This document is a G1 gate deliverable per NP-COORD-001 and NP-PRIV-REM-001 STEP-15. No T2 API code may be written before this specification is approved.

---

## §2 Authentication and Authorization

### 2.1 API Key Issuance

- **Prerequisite:** executed BAA on file; Privacy Lead approval; clinical tier assignment documented
- **Key format:** 256-bit cryptographically random, encoded as 64-character lowercase hex
- **[HTTP](GLOSSARY.md#http) header:** `Authorization: Bearer NP-T2-{64-hex-chars}`
- **Expiry:** 90 days from issuance; enforced at API gateway; expired keys return `401 INVALID_KEY`
- **Rotation:** issuer provides new key; 7-day grace period for old key; old key revoked after grace period
- **Revocation:** immediate; in-flight requests with revoked key return `401 INVALID_KEY`
- **Key storage requirement:** keys must never be stored in client source code; key vault required (e.g. HashiCorp Vault, [AWS](GLOSSARY.md#aws) Secrets Manager, environment variable injection at runtime)

### 2.2 Clinical Access Tiers

| Tier | Fee | UHDR elements accessible via API | BAA required |
|------|-----|-----------------------------------|--------------|
| Monitor | $49/patient/month | Session timestamps, duration, protocol parameters only | Yes |
| Assess | $149/patient/month | + [EEG](GLOSSARY.md#eeg) band power ratios, [neurofeedback](GLOSSARY.md#neurofeedback) scores, dose logs (J/cm², mC) | Yes |
| Full Clinical | $299/patient/month | + [HRV](GLOSSARY.md#hrv) [RMSSD](GLOSSARY.md#rmssd), coherence score, adaptation events, outcome logs | Yes |
| Research | $599/study/month | IRB-defined minimum; k≥10 anonymisation; no patient IDs | Yes + [IRB](GLOSSARY.md#irb) |

**The tier is enforced on the patient's device, not by this API** (2026-12-08, `OI-PRIV-96`). The patient's app seals
to a clinician only the elements the grant's use cases need (`docs/reference/consent-engine.md` `REQ-CONSENT-15`), so
the server never holds an element outside the tier and has no tier to check. A queue (§3.0) carries no tier. ~~How a
clinic is billed per patient and per tier, when the server must not tie a queue to a tier, is `OI-PRIV-100` (5).~~
**API use is billed per queue pair per month, at one price for every tier** (the principal, 2026-12-08, `OI-PRIV-100`
(5), option (b)): the server can count a clinic's queue pairs and nothing else. The per-tier fees in the table are the
clinician tiers of `CLAUDE.md` §6.1 and no longer describe what this API bills. The price per queue pair is not set
(`OI-CONSENT-08`). The
Research row is not this API's: research data leaves the device only as the on-device anonymised extract (§6.4,
`CLAUDE.md` §5.3).

### 2.3 UHDR Three-Condition Access Gate — on the patient's device

**The gate runs in the patient's app, before anything is sealed** (2026-12-08, `OI-PRIV-96`). A server that holds only
ciphertext cannot evaluate consent or scope, and has nothing readable to withhold. The app seals an element to a
clinician only while all three conditions hold. An element that fails is never sealed, so it never reaches the
server.

**ALL THREE of the following conditions must be simultaneously true for any UHDR element to be sealed to a clinician:**

1. **Explicit consent grant** — the user has actively consented to clinical data access via the app (separate from onboarding consent; revocable at any time independently)
2. **API access toggle enabled** — the user has enabled the API access toggle in the NeurOne app (a distinct user-controlled setting, independent of consent)
3. **Element within use-case scope** — the requested data element falls within the requesting tier's documented minimum-necessary scope (§2.2)

If **any** condition is false, the app seals nothing of that element. Never seal partial UHDR data with one or two
conditions met.

**Consent withdrawal:** when the patient revokes the grant (`REQ-CONSENT-26`), lets it expire (`REQ-CONSENT-18`) or
withdraws, the app seals nothing more to that clinician, for any data period, and closes the grant's queues (§3.0).
Anything still waiting in them, unfetched, is deleted with them. What the clinic already fetched stays with the clinic,
as any disclosure does, and the patient is told so when they grant.

Retired 2026-12-08 (`OI-PRIV-96`): ~~If **any** condition is false: return `403 Forbidden` with `"np_error_code":
"UHDR_ACCESS_DENIED"`.~~ ~~On user consent withdrawal, all API requests for that `patient_token` return `403
UHDR_ACCESS_DENIED` immediately, for all data periods including historical sessions. This is enforced at the API gateway
layer independently of device-level enforcement.~~ The gateway could enforce this only by reading the data.

---

## §3 REST API Endpoints

**Ruling 2026-12-07 (the principal, `OI-PRIV-96`, option A): the cloud behind this API holds UHDR only as ciphertext,
under keys the person and their granted clinician hold.** NeurOne holds no key to it (`CLAUDE.md` §5.1). §3.1 to §3.7 as
written do not meet the ruling. §3.1 compiles and signs protocols on a NeurOne server, §3.2 stores a schedule against a
`patient_token`, and §3.4 to §3.7 build and serve FHIR resources from data the server can read. ~~They are under redesign
(`OI-PRIV-96`), and none of them may be built as written.~~

**Design 2026-12-08 (the principal, `OI-PRIV-96`, option A): the API is a sealed mailbox.** The patient's app and the
clinician's tool seal everything to each other under keys only they hold. The server stores ciphertext and delivers it
(§3.0). A clinician's protocol is compiled, shown to the patient and signed by the patient's own app, with the key the
helmet already trusts (§3.1). FHIR resources are built on the clinic's side from what the clinic decrypts (§3.4,
§3.5). §3.1 to §3.7 below give the redesigned endpoint first and keep the Rev 1 text, retired, after it. **Built:** the
patient's side of §3.0, in the shared core and the consent store (`docs/reference/consent-engine.md` §6.6). **Not
built:** the server, the clinician's tool and the rest of §3 (`OI-PRIV-100`). Which party the BAA casts as covered entity under this design is for counsel
(`OI-PRIV-99`).

**Base [URL](GLOSSARY.md#url):** `https://api.neurone.life/t2/v1`

All requests require:
- `Authorization: Bearer NP-T2-{key}` header
- `Content-Type: application/json` (for POST/PUT)
- [TLS](GLOSSARY.md#tls) 1.3 (no TLS 1.2 fallback permitted)

Rate limits apply globally (see §7).

### 3.0 The sealed mailbox (2026-12-08, `OI-PRIV-96`)

**Keys.** NeurOne holds no key of either party.

- **The patient's app** makes a mailbox for each clinician grant when it scans the clinician's code: a random seed for
  that grant, from which it derives one key to open what is sealed to it and one to sign what it sends. The seed is kept
  with the grant in the patient's consent store, sealed under the patient's key, so it is UHDR, and it is erased when the
  grant's queues close. ~~It moves with the patient and is erased with them. Only the device that is current for the
  patient (`CLAUDE.md` §6.3) sends and fetches, so one device speaks for the grant.~~ **The device that holds the grant
  sends and fetches** (the principal, 2026-12-08, `OI-PRIV-100` (4)). Grants are never carried by a migration (#569),
  so the seed is not either: after a move the patient grants again on the new device, which makes a new mailbox, and
  the old grant's queues close (`docs/reference/consent-engine.md` `REQ-CONSENT-30`).
- **The clinician's tool** (the NeurOne clinician app, or clinic software built on the shared core) makes the
  clinician's pair on the clinician's device, and the private half never leaves it.
- Sealing, signing and their primitives are the shared core's (`CLAUDE.md` §22), `common/npps-core/src/mailbox.rs`:
  [HPKE](GLOSSARY.md#hpke) ([RFC 9180](GLOSSARY.md#rfc-9180)) with [X25519](GLOSSARY.md#x25519), HKDF-SHA256 and AES-128-GCM for sealing, and [Ed25519](GLOSSARY.md#ed25519) ([RFC 8032](GLOSSARY.md#rfc-8032)) for signing, the suite
  the core already uses, with no new crate (the principal, 2026-12-08, `OI-PRIV-100` (1)).

**Key exchange at the grant (item (vi))** (the principal, 2026-12-08, `OI-PRIV-100` (2)). The patient grants in the
room, with their presence established (`REQ-CONSENT-29` (b)). ~~The two devices exchange public keys there, by [QR code](GLOSSARY.md#qr-code).
Where only one side can scan, the keys that come back through the server are confirmed by a check code derived from
both keys, compared on both screens before the grant is saved.~~ The exchange needs one camera, the patient's:

1. The clinician's tool shows a code holding the clinician's public sealing and signing keys and a one-time random
   128-bit nonce.
2. The patient's phone scans it, makes the grant's mailbox (keys, the two queue identifiers and the patient's
   capabilities for them) and seals a reply to the clinician's key, signed by the patient's new signing key. The reply
   carries the nonce, the patient's public keys, the queue identifiers, a hash of each capability and the grant's
   expiry day.
3. The patient's app posts the reply under a handshake identifier derived from the nonce
   (`POST /handshakes/{handshake_id}`, no account; the server keeps it a short while and then drops it).
4. The clinician's tool, which knows the nonce, fetches the reply (`GET /handshakes/{handshake_id}`), opens it,
   accepts it only if it carries its own nonce and the signature holds, and then registers the queues (`POST /queues`).

No server is trusted for a key: the server can drop the reply but cannot read it, or substitute one the clinician
would accept, because only the clinician's key opens it and only the nonce the clinician made matches. No check code
is compared (`docs/reference/consent-engine.md` `REQ-CONSENT-31`).

**Queues.** Each grant has two queues, one per direction, named by random identifiers the patient's app makes at the
grant. A queue names no person, device, helmet, protocol, element or tier.

- The clinician's tool registers the pair under the clinic's account (`POST /queues`, authenticated by the API key,
  §2.1), sending the identifiers and a hash of each patient capability.
- The patient's app reaches its queues with its capabilities, random secrets made at the grant and kept with it. The
  patient has no NeurOne account.

**Messages.** Each message is sealed to the recipient's key and signed inside by the sender's key, so the server can
neither read nor alter one undetected. ~~Every message on a queue is the same size: padded to the largest message the
grant's elements can produce in a day, a size computed from the grant and never chosen.~~ **Every message on every
queue is the same size, 65,536 bytes**, whatever the tier and the direction, so a message's size reveals neither the
tier nor the elements granted (the principal, 2026-12-08, `OI-PRIV-100` (3)). The size is a capacity choice with no
derivation yet (`UC-266`). A day's data larger than one message is carried over, in order, to the following days'
messages; none is dropped (`REQ-CONSENT-32`). The
recipient fetches and then deletes (`GET` and `DELETE /queues/{queue_id}/messages`).

**Timing (item (iv)).** The server must not learn when or how often sessions run, a session's time being UHDR
(`docs/reference/data-architecture-detail.md` §5.1).

- **Patient to clinician.** The current device sends one message per queue per day, holding that day's granted data, or
  padding on a day with nothing to send. One a day reveals nothing finer, because the finest time granted data carries
  is a day (§3.4; NP-INT-FHIR-001 §5). A day the device does not reach the server is sent late. The server then learns
  when the phone was online, not when a session ran.
- **Clinician to patient.** The clinician's tool holds what it sends, and deposits one message per queue per day at a
  time it picks at random at the grant, with padding on a day with nothing to send. The server does not learn when a
  clinician changed a patient's protocol.

**Revocation and expiry (item (vi)).** When the patient revokes the grant (`REQ-CONSENT-26`), the app seals nothing
more to the clinician. It deletes both queues with its capabilities the next time it reaches the server, and anything
unfetched goes with them. The app does the same the day after the expiry day (`REQ-CONSENT-18`). A clinician's tool
that finds a queue closed (`410 QUEUE_CLOSED`) stops. A request to widen the grant (`REQ-CONSENT-15` (f)) travels
sealed, and is decided in the patient's app.

**What the server still sees** (accepted with option A, each item stated so that none is assumed away):

- that a clinic's account holds a queue pair;
- the day the pair opens and the day it closes (the grant's start, and its revocation or expiry);
- one message each way per day, and when each side fetches;
- each connection's network address while the connection lasts.

None of these names the person. The server logs no client address and keeps, per queue, only what delivery needs:
the messages waiting.

### 3.1 Protocol delivery, clinician to patient — `POST /queues/{queue_id}/messages` (item (i))

The clinician's tool sends NPPS source text, sealed, with a label and an optional suggested time (§3.2). The
patient's app then does the following.

1. It checks the clinician's signature against the key exchanged at the grant, and refuses the message unless the
   grant is in force (`REQ-CONSENT-18`).
2. It refuses a protocol that uses a modality outside the grant's tier. This check was ~~`403 MODALITY_NOT_IN_TIER`~~ on
   the server.
3. It compiles the source through the shared core and runs the pre-signing checks every protocol meets. A protocol
   outside a `CLAUDE.md` §3 ceiling is refused, never reshaped, and a modality without the patient's treatment consent
   is offered the consent screen (`CLAUDE.md` §6.4).
4. It shows the protocol in the protocol menu with its colour (`CLAUDE.md` §6.4).
5. On the patient's confirmation, with their presence established, it signs the protocol with the app's protocol key,
   exactly as it signs any protocol (`CLAUDE.md` §4.2; `NP-FW-HUB-001` `REQ-FWHUB-76`).

**The helmet trusts no new signer.** No clinic key can program a helmet, and the patient sees every clinician protocol
before it can run. A refusal, and its reason, return to the clinician sealed in the next day's message (§3.4).

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~Protocol Compilation — `POST /protocols`. Compiles NPPS
protocol source text and returns a signed binary session descriptor.~~ The server saw the protocol's parameters, which
are UHDR, and a NeurOne signing key a helmet accepted could sign a protocol for any helmet. Its request and response
were:

**Request body:**
```json
{
  "npps_source": "<NPPS protocol text>",
  "target_tier": "T2",
  "modalities": ["tms", "eeg", "hd_tdcs"],
  "label": "depression_protocol_v3"
}
```

**Response 200:**
```json
{
  "protocol_id": "proto_7f3a2b1c",
  "signed_descriptor_b64": "<base64-encoded signed .npps binary>",
  "compiled_at": "2026-06-07T09:00:00Z",
  "modalities_included": ["tms", "eeg", "hd_tdcs"],
  "duration_seconds": 1800,
  "requires_tier": "Full Clinical",
  "signature_key_id": "NP-SIGN-2026-001",
  "dose_limits_checked": true
}
```

**Errors (retired with it):** ~~`400 NPPS_COMPILE_ERROR` (includes line/column); `403 MODALITY_NOT_IN_TIER`; `422 DOSE_LIMIT_EXCEEDED`~~

### 3.2 Session scheduling — inside the §3.1 message (item (ii))

The suggested time travels sealed, in the same message as the protocol. The patient's app reminds the patient at it.
**A session starts only when the patient starts it**, as every session does (`CLAUDE.md` §4.6), never by itself at a
time a server holds. The server stores no schedule and no `patient_token`, and it knows no device. The clinic learns
that a session ran from the next day's message (§3.4), so the webhook is retired with this endpoint (`OI-API-05`).

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~Session Scheduling — `POST /devices/{device_id}/sessions`.
Schedules a signed protocol for delivery to a patient's device.~~ It stored `scheduled_at`, a session timestamp, against a
`patient_token` and a device, and did not say how the descriptor reached the helmet. Its request and response were:

**Request body:**
```json
{
  "patient_token": "<opaque-32-char-token>",
  "signed_descriptor_b64": "<from §3.1>",
  "scheduled_at": "2026-06-08T09:00:00Z",
  "notify_webhook_url": "https://clinic.example.com/webhooks/np"
}
```

**Response 201:**
```json
{
  "session_id": "sess_a1b2c3d4",
  "status": "scheduled",
  "device_id": "dev_xyz",
  "scheduled_at": "2026-06-08T09:00:00Z"
}
```

**Errors (retired with it):** ~~`403 UHDR_ACCESS_DENIED`; `404 DEVICE_NOT_FOUND`; `409 SESSION_CONFLICT`~~

### 3.3 Device Status (SHDR only) — `GET /devices/{device_id}/status`

Returns SHDR device health metrics. **No UHDR. No patient identity visible to caller.**

**Response 200:**
```json
{
  "device_id": "dev_xyz",
  "shdr": {
    "firmware_version": "1.4.2",
    "session_count": 52,
    "led_pd_ratio_zone1": 0.93,
    "emf_attenuation_db": 41.8,
    "supercap_cycles": 318,
    "hub_temp_c": 36.5,
    "pre_eol_info": "01",
    "last_ota": "2026-05-28",
    "contact_resistance_kohm": 1.2
  }
}
```

### 3.4 Session data, patient to clinician — `GET /queues/{queue_id}/messages` (item (iii))

Each day's message from the patient's app holds the granted elements recorded that day (§2.3), with the outcome of any
§3.1 message. The clinician's tool decrypts it, checks the patient's signature against the key exchanged at the grant,
and builds NP-Observation resources from it on the clinic's side, to the NP-INT-FHIR-001 profiles (§5). Timestamps in
the resources are day precision, never finer, as before. The resources go into the clinic's own record, under the
clinic's own agreements. No NeurOne server builds, holds or serves a FHIR resource.

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~FHIR Observation Query — `GET
/patients/{patient_token}/fhir/Observation`. Requires: Assess tier or above; UHDR three-condition gate.~~ The server read
the observations it served. Its parameters were:
- `date`: ISO week string (e.g. `2026-W23`) or ISO date (`2026-06-07`)
- `code`: LOINC code or NP local code (e.g. `80404-7` for RMSSD, `NP-EEG-ALPHA`)
- `_count`: max 100 per request

**Response 200:** FHIR Bundle (resourceType: "Bundle") of NP-Observation resources per NP-INT-FHIR-001.

Timestamps in returned observations are rounded to **day precision** — never finer. Observation effective[x] is an effectivePeriod spanning a calendar day (UTC).

**Errors (retired with it):** ~~`403 UHDR_ACCESS_DENIED`; `400 INVALID_FHIR_DATE`~~

### 3.5 Diagnostic report — built by the clinician's tool

The clinician's tool builds the weekly NP-DiagnosticReport (one per [ISO](GLOSSARY.md#iso) week, NP-INT-FHIR-001 §6) from the §3.4
messages it has decrypted. The API has no endpoint for it.

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~FHIR Diagnostic Report — `GET
/patients/{patient_token}/fhir/DiagnosticReport`. Requires: Assess tier or above; UHDR gate. Returns weekly session
summary reports (NP-DiagnosticReport resources, per NP-INT-FHIR-001). One report per ISO week. Reports aggregate
multiple NP-Observation resources.~~

### 3.6 Procedure record — kept in the clinic's own record

The clinic writes its procedure record (NP-Procedure, NP-INT-FHIR-001 §7) in its own record, from what it decrypted.
This API stores none.

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~FHIR Procedure (write) — `POST
/patients/{patient_token}/fhir/Procedure`. Requires: Full Clinical tier; UHDR gate. Creates a session audit record for
the patient's clinical record.~~ It put a session's start and end, to the minute, on a NeurOne server. Its body was:

**Request body (FHIR Procedure):**
```json
{
  "resourceType": "Procedure",
  "status": "completed",
  "code": { "coding": [{ "system": "http://snomed.info/sct", "code": "229070002" }] },
  "subject": { "reference": "Patient/{patient_token}" },
  "performedPeriod": {
    "start": "2026-06-07T09:00:00Z",
    "end": "2026-06-07T09:30:00Z"
  },
  "outcome": { "coding": [{ "code": "NP-SESSION-SATISFACTORY" }] }
}
```

~~Permitted status values: `completed` only. Time precision: minute (not second).~~ (The profile's own rules, in
NP-INT-FHIR-001 §7, still bind the clinic's tool.)

### 3.7 Bulk export — retired

The server holds only ciphertext, and the clinic already has what it fetched (§3.4). A bulk export would therefore
return nothing the clinic could not read already, and nothing NeurOne could read. Research data leaves the device only
as the on-device anonymised extract (§6.4, `CLAUDE.md` §5.3), never through this API.

**Rev 1 text, retired 2026-12-08 (`OI-PRIV-96`), kept:** ~~Bulk Export — `GET /patients/{patient_token}/export`.
Requires: Full Clinical or Research tier; bulk-export credential (separate from standard API key); UHDR gate; for
Research tier, IRB protocol ID required in header `X-NP-IRB-ID`. Bulk-export credentials: issued per request via `POST
/credentials/bulk-export`. Requires standard API key + Privacy Lead-authorised justification in request body. Credential
is 256-bit random, single-use, valid 24 hours. Response: `202 Accepted` with `{ "export_job_id": "export_abc123" }`.
Poll `GET /export-jobs/{id}` for status. Download link valid 1 hour when ready.~~

### 3.8 Audit Log — `GET /audit`

Returns the caller's own API audit log entries. Query parameters: `from`, `to` ([ISO 8601](GLOSSARY.md#iso-8601) datetimes), `_count` (max 1,000).
An entry names a queue, never a patient: ~~`patient_token`~~ is retired 2026-12-08 (`OI-PRIV-96`), with the endpoints it
named.

**Response 200:**
```json
{
  "entries": [
    {
      "log_id": "audit_abc123",
      "key_id": "NP-T2-7f3a2b1c...",
      "queue_id": "q_opaque32",
      "endpoint": "GET /queues/{queue_id}/messages",
      "timestamp_utc": "2026-06-07T14:32:00.000Z",
      "result": "success",
      "np_error_code": null,
      "http_status": 200,
      "messages_returned": 1
    }
  ]
}
```

---

## §4 WebSocket Session Control API

### 4.1 Connection

**Endpoint:** `ws://{device-ip}:9000` (direct, in the room or on the clinic's network).

**The socket carries the `CLAUDE.md` §23 secure channel, and nothing outside it (the principal, 2026-12-07, `OI-PRIV-93`,
option B).** `ws://` is framing only. Every WebSocket message is a record of the `OI-SIMFW-71` channel, the same channel
the helmet speaks over [Bluetooth](GLOSSARY.md#bluetooth) and [USB-C](GLOSSARY.md#usb-c) (`docs/human-input/oi-simfw-71-secure-channel-design.md`). The first
connection pairs with the code printed on the helmet, and every later connection opens a fresh session. Each message
listed in §4.3 travels inside it. The keys are held by the two ends and never by NeurOne. A client speaks the channel
through the shared core (`CLAUDE.md` §22: its C [ABI](GLOSSARY.md#abi) or [WebAssembly](GLOSSARY.md#webassembly)), never through its own implementation. The helmet
refuses anything that is not a record of a paired session. **Not built:** the channel (`OI-SIMFW-71`) and any network
path on the hub, either Wi-Fi (`OI-FWHUB-43`) or wired through a USB-C Ethernet adapter (`OI-FWHUB-44`). Until both
exist, this endpoint does not exist.

**Retired 2026-12-07 (the principal, `OI-PRIV-92`, option A):** ~~`wss://hub.neurone.life/t2/session` (cloud proxy)~~. TLS ended on a NeurOne server, so the proxy saw the clinic, the device, the `patient_token` in `SESSION_START` and when each session started, paused and stopped. A session's time is UHDR (`docs/reference/data-architecture-detail.md` §5.1), and NeurOne never accesses UHDR (`CLAUDE.md` §5.1). This socket is used only where the clinician is with the helmet; a clinician elsewhere sends a protocol, sealed, through §3.1 (2026-12-08, `OI-PRIV-96`). A relay comes back only if a remote live stream is designed (`OI-PRIV-94`). The REST API's own handling of UHDR on NeurOne servers is `OI-PRIV-96`.

**Authentication:** Present API key in HTTP upgrade header: `Authorization: Bearer NP-T2-{key}`. On the direct endpoint the secure channel's pairing authenticates the client to the helmet; what the API key adds there, and how a helmet checks it with no NeurOne server, is settled with the channel's build (`OI-FWHUB-44`).

### 4.2 Client Roles

- `controller` — sends session commands; receives telemetry and fault events
- `display` — receives session state broadcasts (for clinical monitoring [UIs](GLOSSARY.md#ui))

### 4.3 Message Types

| Type | Direction | Payload summary |
|------|-----------|-----------------|
| `CLIENT_HELLO` | Client → Server | `{ "role": "controller", "version": "1.0" }` |
| `CONNECTED` | Server → Client | `{ "version": "1.4.2", "capabilities": [...] }` |
| `SESSION_START` | Controller → Hub | `{ "signed_descriptor_b64": "...", "patient_token": "..." }` — Ed25519 verified by hub before any [GPIO](GLOSSARY.md#gpio) enable |
| `SESSION_PAUSE` | Controller → Hub | `{}` |
| `SESSION_STOP` | Controller → Hub | `{}` |
| ~~`ZONE_CONFIG`~~ | ~~Controller → Hub~~ | **Retired 2026-12-06 (`OI-PRIV-90`): the hub has no such command.** It finds its [zone modules](GLOSSARY.md#zone-module) itself, by [UID](GLOSSARY.md#uid) auto-inventory (`np_module_map`, NP-HW-HUB-001 §9.1), and an app cannot install one. A zone layout travels only inside the signed `SESSION_START`. The row was unsigned beside it, so a controller could change zones outside the signed protocol. Was ~~`{ "zone_id": 1, "config": {...} }`~~ |
| ~~`ACCESSORY_CONFIG`~~ | ~~Controller → Hub~~ | **Retired 2026-12-06 (`OI-PRIV-90`): the hub has no such command.** An accessory is hardware the hub detects on its accessory slots (`task_module_detect`, NP-FW-HUB-001), not a state an app sets; `visible` had meaning only in the simulator's 3D view. Was ~~`{ "name": "intranasal_probe", "visible": true }`~~ |
| `TELEMETRY` | Hub → Controller | See §4.4 — ≥10 Hz during active session |
| `FAULT` | Hub → Controller | `{ "fault_code": "CHARGE_DENSITY_LIMIT", "module": "SW01-M03", "session_id": "..." }` |
| `SESSION_COMPLETE` | Hub → Controller | `{ "session_id": "...", "uhdr_written": true }`. `duration_s` is retired (2026-12-06, `OI-PRIV-81`): a session's duration is UHDR (`data-architecture-detail.md` §5.1). Was ~~`"duration_s": 1800`~~ |
| `ERROR` | Server → Client | `{ "np_error_code": "...", "message": "...", "request_id": "..." }` |

### 4.4 Telemetry Payload

```json
{
  "session_id": "sess_a1b2c3d4",
  "phase": "running",
  "hub_temp_c": null
}
```

- `session_id` is random, one per session. It names no protocol, person, device or time.
- `phase` is `running`, `paused` or `stopped`.
- `hub_temp_c` is `null` until `OI-NVRAM-24` shows the hub temperature carries no user biology; until then it is not
  device data on this path (`CLAUDE.md` §5.1, rule 1).

**No UHDR value crosses this socket, gated or not (the principal, 2026-12-06, `OI-PRIV-81`, option A).** The fields
below are retired in place. Each is UHDR under `docs/reference/data-architecture-detail.md` §5.1. The §2.3 gate was
written for REST requests and had no form for a live stream. A clinician reads their tier's elements (§2.2) through the
REST API, behind §2.3. A clinician's live view is in the room only, in the NeurOne app on the device the helmet is connected to, never over this API (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29`, `OI-PRIV-91`); a remote live stream is `OI-PRIV-94`. This matches the
simulator (`NP-SIM-FW-001` `REQ-SIMFW-31`).

| Field | Why it is UHDR | Was |
|-------|----------------|-----|
| ~~`ts_ms`~~, ~~`elapsed_s`~~ | Session time stamps and duration | ~~ungated~~ |
| ~~`impedance_ok`~~ | The in-session impedance check (`OI-PRIV-40`) | ~~ungated~~ |
| ~~`bes_charge_uc_cm2`~~ | Protocol parameters used (the [commanded dose](GLOSSARY.md#commanded-dose)) | ~~ungated~~ |
| ~~`pbm_dose_j_cm2`~~ | [PBM](GLOSSARY.md#pbm) dose per zone | ~~ungated~~ |
| ~~`adaptation_events_since_last`~~ | Closed-loop adaptation events | ~~ungated~~ |
| ~~`eeg_bands`~~, ~~`hrv_rmssd_ms`~~, ~~`coherence_x100`~~ | EEG, neurofeedback and HRV values | ~~behind the §2.3 gate, evaluated at session start~~ |

`phase` was ~~`"steady"`~~: a protocol's own stages (ramp, steady) describe the protocol, so only whether the session
is running, paused or stopped is sent.

### 4.5 Connection Lifecycle

- **Heartbeat:** 30-second server → client ping; client must pong within 10 s or connection is closed
- **Reconnect:** exponential backoff (1 s, 2 s, 4 s, 8 s, max 30 s); session continues on hub in [Autonomous operation](GLOSSARY.md#autonomous) (autonomous) regardless of WebSocket connectivity
- **Session persistence:** hub runs session to completion even if all WebSocket connections drop; UHDR is written on-device

---

## §5 FHIR Data Model

See NP-INT-FHIR-001 Rev 1 for full resource profiles. Summary:

| Resource | Usage | Key constraint |
|----------|-------|----------------|
| NP-Patient | Patient identity | Opaque clinic-assigned MRN only; no name, DOB, telecom, address |
| NP-Observation | Clinical measurements | EEG band ratios, HRV RMSSD, coherence score, dose; day-precision timestamps |
| NP-DiagnosticReport | Weekly session summary | ISO week granularity; status: final only |
| NP-Procedure | Session audit (Full Clinical) | completed status; minute-precision time; SNOMED 229070002 |

**Prohibited FHIR resource types:** RelatedPerson, Coverage, Claim, Condition, MedicationRequest, ImagingStudy, AllergyIntolerance.

**Data minimisation:** the patient's app seals only the elements the grant's use cases need (§2.3), and the clinician's tool builds resources to these profiles on the clinic's side (§3.4). No NeurOne server builds or holds one (2026-12-08, `OI-PRIV-96`). Was ~~the FHIR API enforces [HIPAA](GLOSSARY.md#hipaa) minimum necessary — only the elements required for the stated clinical tier use case are returned~~.

---

## §6 Privacy and Data Governance

### 6.1 SHDR-only default

The only readable data the API returns is SHDR (§3.3). UHDR crosses it only as ciphertext the patient's app sealed after the §2.3 gate, which runs on the patient's device. Partial satisfaction seals nothing (2026-12-08, `OI-PRIV-96`). Was ~~All API responses are SHDR-only by default. No UHDR element is returned unless all three conditions in §2.3 are simultaneously satisfied.~~

### 6.2 Consent withdrawal

On consent withdrawal, revocation or expiry, the patient's app seals nothing more and closes the grant's queues (§2.3, §3.0). The server cannot enforce withdrawal, having nothing readable to withhold (2026-12-08, `OI-PRIV-96`). Was ~~`403 UHDR_ACCESS_DENIED` is returned for all subsequent requests for that `patient_token`, for all data time periods; the API enforces it at the gateway layer independently and redundantly~~.

### 6.3 Audit log schema

Every API call (including denied requests) is logged:

```json
{
  "log_id": "audit_{uuid}",
  "key_id": "NP-T2-{first-8-chars-of-key}...",
  "queue_id": "{opaque}",
  "endpoint": "{method} {path-template}",
  "timestamp_utc": "{ISO-8601-ms}",
  "result": "success | denied | error",
  "np_error_code": "{code or null}",
  "http_status": 200,
  "messages_returned": 1
}
```

Retired 2026-12-08 (`OI-PRIV-96`): ~~`patient_token`~~ (an entry names a queue, §3.0), ~~`records_returned`~~ (the
server cannot count records inside a sealed message) and ~~`bulk_export_job_id`~~ (§3.7).

Audit logs are retained for 7 years (HIPAA minimum). Callers can retrieve their own audit log (§3.8); NeurOne support can retrieve all logs under BAA. What a business associate holding only ciphertext must log, and for how long, is put to counsel (`OI-PRIV-99`).

### 6.4 Research tier anonymisation

Research tier responses use on-device anonymisation (NP-FW-ANON-001 Rev 1): [k-anonymity](GLOSSARY.md#k-anonymity) k≥10, l-diversity l≥3, differential privacy ε≤1.0, δ≤10⁻⁵. NeurOne never processes raw UHDR — anonymisation is performed entirely on-device; only the anonymised extract is transmitted. NP-ANON-CERT-[study_id] (signed Expert Determination certification) required before each [study descriptor](GLOSSARY.md#study-descriptor) is deployed (NP-PRIV-REM-001 STEP-32).

---

## §7 Rate Limits and Quotas

| Limit | Value | Scope | HTTP on violation |
|-------|-------|-------|-------------------|
| Standard requests | 1,000 / hour | Per API key | 429 |
| Standard requests | 10,000 / day | Per API key | 429 |
| ~~FHIR observation queries~~ | ~~500 / hour~~ | Retired 2026-12-08 with §3.4's query (`OI-PRIV-96`) | — |
| ~~Bulk export jobs~~ | ~~5 / day~~ | Retired 2026-12-08 with §3.7 (`OI-PRIV-96`) | — |
| Messages deposited | One per queue per day, by design (§3.0) | Per queue; a device that missed days sends them late, one message each, so the server does not refuse a second | — |
| WebSocket connections | 3 concurrent | Per API key | 429 on upgrade |
| ~~Protocol compilations~~ | ~~100 / hour~~ | Retired 2026-12-08 with §3.1's compiler (`OI-PRIV-96`) | — |

All 429 responses include a `Retry-After` header (seconds). ~~Bulk-export credential requests are not rate-limited but require Privacy Lead justification per request.~~ (retired with §3.7)

---

## §8 Error Codes

All error responses: `{ "np_error_code": "...", "message": "...", "request_id": "..." }`

| HTTP | np_error_code | Meaning |
|------|---------------|---------|
| ~~400~~ | ~~NPPS_COMPILE_ERROR~~ | ~~NPPS source validation failure; includes line/column~~ Retired 2026-12-08 (`OI-PRIV-96`): the patient's app compiles (§3.1) |
| ~~400~~ | ~~INVALID_FHIR_DATE~~ | ~~Date parameter not ISO week or ISO date~~ Retired 2026-12-08 (`OI-PRIV-96`): no FHIR query (§3.4) |
| 401 | INVALID_KEY | API key absent, malformed, or expired |
| ~~403~~ | ~~UHDR_ACCESS_DENIED~~ | ~~Three-condition gate not satisfied~~ Retired 2026-12-08 (`OI-PRIV-96`): the gate runs on the patient's device (§2.3) |
| ~~403~~ | ~~MODALITY_NOT_IN_TIER~~ | ~~Requested modality exceeds caller's clinical tier~~ Retired 2026-12-08 (`OI-PRIV-96`): checked by the patient's app (§3.1) |
| 403 | BAA_NOT_ON_FILE | No active BAA on file for this key |
| ~~403~~ | ~~BULK_EXPORT_CREDENTIAL_REQUIRED~~ | ~~Standard key cannot perform bulk export~~ Retired 2026-12-08 (`OI-PRIV-96`): no bulk export (§3.7) |
| 404 | DEVICE_NOT_FOUND | device_id not registered or not associated with account |
| ~~404~~ | ~~PATIENT_NOT_FOUND~~ | ~~patient_token not registered~~ Retired 2026-12-08 (`OI-PRIV-96`): the server knows no patient (§3.0) |
| ~~409~~ | ~~SESSION_CONFLICT~~ | ~~Device already has a pending or active session~~ Retired 2026-12-08 (`OI-PRIV-96`): the server holds no schedule (§3.2) |
| ~~422~~ | ~~DOSE_LIMIT_EXCEEDED~~ | ~~Protocol exceeds NeurOne safety dose limits~~ Retired 2026-12-08 (`OI-PRIV-96`): the patient's app refuses it before signing (§3.1) |
| 400 | MESSAGE_SIZE_MISMATCH | A message is not the fixed message size (§3.0) |
| 401 | CAPABILITY_INVALID | The patient capability does not match the queue (§3.0) |
| 404 | QUEUE_NOT_FOUND | No such queue |
| 410 | QUEUE_CLOSED | The queue was closed by revocation or expiry (§3.0) |
| 429 | RATE_LIMIT_EXCEEDED | Rate limit hit; see Retry-After header |
| 500 | INTERNAL_ERROR | Server error; include request_id when contacting support |
| 503 | HUB_UNAVAILABLE | Device hub not reachable (device offline or unreachable) |

---

## §9 Security Requirements

1. **TLS 1.3 mandatory** — all REST connections; no TLS 1.2 fallback; permitted cipher suites: TLS_AES_256_GCM_SHA384, TLS_CHACHA20_POLY1305_SHA256. The WebSocket session socket (§4) is encrypted by the `CLAUDE.md` §23 secure channel instead, end to end between client and helmet (2026-12-07, `OI-PRIV-93`)
2. **[Certificate pinning](GLOSSARY.md#certificate-pinning)** — REST clients pin the NeurOne intermediate CA certificate ([SPKI](GLOSSARY.md#spki) [SHA-256](GLOSSARY.md#sha-256) hash); implementation pattern per NP-PRIV-ANALYSIS-002 LOW-11. ~~Hub WebSocket clients pin the NeurOne intermediate CA~~: retired 2026-12-07 (`OI-PRIV-92`, `OI-PRIV-93`). The cloud proxy is gone, and a session-socket client trusts the helmet through the secure channel's pairing, not a NeurOne CA
3. **Key vault required** — API keys must never be stored in source code, config files, or logs; key vault injection at runtime required for all automated callers
4. **Independent security audit** — NP-SEC-PENTEST-002 scope and execution required before any external clinical API key is issued; audit must cover: authentication bypass, ~~UHDR gate bypass~~ queue capability bypass and cross-clinic queue access, rate-limit bypass, key expiry bypass, [SPI](GLOSSARY.md#spi) injection via WebSocket
5. **CI boundary enforcement** — the following must have automated tests in the API server's CI pipeline:
   - Expired key returns `401` (not `200`)
   - 1,001st request in one hour returns `429`
   - A queue is not reachable without its capability (`401 CAPABILITY_INVALID`) or from another clinic's key
   - A message that is not the fixed message size is refused (`400 MESSAGE_SIZE_MISMATCH`)
   - No log line holds a client address
   - Retired 2026-12-08 (`OI-PRIV-96`), the gate having moved to the patient's device, where the app's own tests carry them: ~~`UHDR_ACCESS_DENIED` returned when any of the three gate conditions is false~~; ~~Bulk export with standard key returns `403 BULK_EXPORT_CREDENTIAL_REQUIRED`~~; ~~Consent withdrawal propagates to `403` within one request cycle~~ (in the app: nothing is sealed after a revocation, and the queues are closed)
6. **[SBOM](GLOSSARY.md#sbom)** — all API server dependencies included in NP-SBOM-001 (Year 2, before [510(k)](GLOSSARY.md#510k) submission)

---

## §10 Open Items

| ID | Item | Owner | Target |
|----|------|-------|--------|
| OI-API-01 | Privacy Lead sign-off on §6 (data governance) required before external publication of this document | Privacy Lead | Before G1 close |
| ~~OI-API-02~~ | ~~Legal review of bulk-export credential flow (§3.7) — confirm Privacy Lead justification process satisfies HIPAA minimum-necessary~~ **Retired 2026-12-08 (`OI-PRIV-96`):** §3.7 is retired. Counsel's view of the whole API under the sealed mailbox is `OI-PRIV-99` | Legal + Privacy Lead | — |
| OI-API-03 | Define NP-SEC-PENTEST-002 audit scope document; enumerate all endpoints, auth flows, UHDR gate bypass scenarios | Security + Privacy Lead | Month 12 |
| OI-API-04 | Research tier: define IRB protocol ID validation API flow with institutional IRB offices | Clinical | Month 9 |
| ~~OI-API-05~~ | ~~Specify webhook push model for session-complete notifications (§3.2 `notify_webhook_url`) — HMAC-SHA256 signature on webhook payload~~ **Retired 2026-12-08 (`OI-PRIV-96`):** a session-complete push would tell the server when a session ran. The clinic learns it from the day's sealed message (§3.2, §3.4) | Engineering | — |
| OI-API-06 | FHIR Subscription resource support for real-time observation streaming — Full Clinical tier; FHIR R4 Subscription backport. **Waits on `OI-PRIV-94` (2026-12-07):** real-time observations to a remote clinician are a remote live stream, which is not decided; `OI-PRIV-94` is dormant until a named use case needs a remote live view (the principal, 2026-12-07, option B), and this item is dormant with it | Engineering | Month 12 |
| ~~OI-API-07~~ | ~~[LSL](GLOSSARY.md#lsl) streaming endpoint specification — used by T2 research integration; reference NP-INT-FHIR-001 §5~~ **Retired 2026-12-07 (`OI-PRIV-91`):** this API has no LSL endpoint. LSL is published by the NeurOne app in the room onto the clinic's network (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29` (e)) | Engineering | — |

---

## §11 Revision History

| Rev | Date | Author | Description |
|-----|------|--------|-------------|
| 1 | 2026-06-07 | SmartyPants / PAI | Initial issue — G1 gate deliverable; NP-PRIV-REM-001 STEP-15 |
| 2 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change. Also, carried from #1179, whose fragment could not apply after #1178: §5.3.1 `REQ-SW03-19` (h) and §6.3.7 `SWR-MG-30` (g): on a host whose removal runs none of the app's code (iOS and Android), the Settings analytics section, while analytics is on, says to turn it off while online before removing the app, or the vendor keeps the events until its retention period ends; the cloud accounts screen, while an account is kept, says to sign out first, or the access may remain at the provider (the principal, 2026-12-01, `OI-PRIV-78` Q3). Computers and the browser show neither. Two strings, English in all eleven locales and marked for legal review.** |
| 3 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 4 | 2026-12-06 | NeurOne Software Engineering | **§4.3: `ZONE_CONFIG` and `ACCESSORY_CONFIG` retired in place (struck through, kept). The hub has neither command: it finds zone modules by UID auto-inventory and detects accessories on its slots, and a zone layout travels only inside the signed `SESSION_START`. Now agrees with `NP-SIM-FW-001` `REQ-SIMFW-29` (e) (`OI-PRIV-90`, the principal, 2026-12-06).** |
| 5 | 2026-12-06 | NeurOne Software Engineering | **§4.3 and §4.4: no UHDR value crosses the session socket, gated or not (the principal, 2026-12-06, `OI-PRIV-81`, option A). `SESSION_COMPLETE` is `{session_id, uhdr_written}`, with `duration_s` retired in place. `TELEMETRY` is `{session_id, phase, hub_temp_c}`: `phase` is `running`, `paused` or `stopped`, and `hub_temp_c` is `null` until `OI-NVRAM-24` has its demonstration. The other fields are retired in place, each with its §5.1 reason. §1 and §4.1 say so, and §4.1 names both endpoints as open (`OI-PRIV-92`, `OI-PRIV-93`). A gated live stream is `OI-PRIV-91`.** |
| 6 | 2026-12-07 | NeurOne Software Engineering | **§4.4: a clinician's live view is in the room only, in the NeurOne app, never over this API (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29`); a remote live stream is `OI-PRIV-94`. §10: `OI-API-07` (an LSL endpoint) retired in place, LSL being published by the app on the clinic's network; `OI-API-06` (real-time FHIR observations) waits on `OI-PRIV-94` (the principal, 2026-12-07, `OI-PRIV-91`). §4.1: the cloud-proxy endpoint `wss://hub.neurone.life/t2/session` is retired in place: it ended TLS on a NeurOne server and saw the `patient_token` and each session's timing, which is UHDR; the socket is used only where the clinician is with the helmet, and a clinician elsewhere schedules through §3.2 (the principal, 2026-12-07, `OI-PRIV-92`, option A). The REST API's handling of UHDR is `OI-PRIV-96`. §3: the principal ruled on `OI-PRIV-96` (option A): the cloud behind this API holds UHDR only as ciphertext under keys the person and their granted clinician hold, NeurOne holding no key; §3.1 to §3.7 as written do not meet it, are under redesign and may not be built as written. §4.1: the direct endpoint carries the `CLAUDE.md` §23 secure channel inside the WebSocket and nothing outside it: every message a record of the `OI-SIMFW-71` channel, paired with the printed code, keys held by the two ends, spoken through the shared core; it does not exist until the channel and a network path on the hub (Wi-Fi `OI-FWHUB-43`, USB-C Ethernet `OI-FWHUB-44`) are built. §9: TLS 1.3 is required of REST, and the session socket's pinning to a NeurOne CA is retired (the principal, 2026-12-07, `OI-PRIV-93`, option B). §10: `OI-API-06` is dormant with `OI-PRIV-94`, which stays open until a named use case needs a remote live view (the principal, 2026-12-07, option B).** |
| 7 | 2026-12-08 | NeurOne Software Engineering | **§3 is a sealed mailbox (the principal, 2026-12-08, `OI-PRIV-96`, option A). New §3.0: keys per grant, made by the patient's app and the clinician's tool and held by them alone; exchanged in the room by QR code, with a check code where only one side scans; two queues per grant naming no person, device, helmet, protocol, element or tier; every message sealed and signed, one per queue per day each way at a fixed size computed from the grant, so the server does not learn when sessions run; revocation and expiry close the queues from the patient's app; what the server still sees is listed. §3.1: a clinician's protocol travels sealed to the patient's app, which checks the grant and tier, compiles it, runs the pre-signing checks, shows it and on the patient's confirmation signs it as any protocol; the helmet trusts no new signer. §3.2: the suggested time travels in the same message, and a session starts only when the patient starts it. §3.4 to §3.6: the clinician's tool builds FHIR resources from what it decrypts. §3.7: bulk export retired. Each Rev 1 endpoint is kept, struck through, after its replacement. §1, §2.2, §2.3, §5, §6.1 to §6.3, §7, §8 and §9: the tier and the three-condition gate are enforced on the patient's device; the audit log names a queue, never a patient; rate limits, error codes and the server's CI tests follow. §10: `OI-API-02` and `OI-API-05` retired. The BAA role is `OI-PRIV-99`; building §3 is `OI-PRIV-100`.** |
| 8 | 2026-12-08 | NeurOne Software Engineering | **The sealed mailbox's open details decided (the principal, 2026-12-08, `OI-PRIV-100`, option B). §3.0 keys: the patient's app derives a grant's keys from a seed kept with the grant; the device that holds the grant sends, grants not being carried by a migration, so after a move the patient grants again and the old queues close. §3.0 primitives: HPKE (X25519, HKDF-SHA256, AES-128-GCM) and Ed25519 in `common/npps-core/src/mailbox.rs`, no new crate. §3.0 key exchange: the clinician's code carries a one-time nonce; the patient's phone scans it and posts a sealed, signed reply carrying the nonce under a handshake identifier derived from it (`POST` and `GET /handshakes/{handshake_id}`); the check code is retired in place. §3.0 messages: one size for every queue, tier and direction, 65,536 bytes (`UC-266`), a day's data that does not fit carried over; the size computed from the grant is retired in place. §2.2: API use billed per queue pair per month at one price for every tier, the price not set (`OI-CONSENT-08`). §3 preamble: the patient's side is built. §8, §9: the size error names the one fixed size.** |
| 9 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

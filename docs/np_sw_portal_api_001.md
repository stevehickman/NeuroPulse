# Device-Facing Consent Channel — Study Descriptors and Clinician Portal

**Project:** NeurOne

**Document:** NP-SW-PORTAL-API-001

**Revision:** 10

**Date:** 2026-12-15

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Systems Engineering

**Approved By:** — (new document)

**Revision note:** Rev 2 (2026-09-14) adds §4a — the canonical signing form and the Ed25519 verifier that implements it. No Rev 1 conclusion changed; §4(a)'s key-management finding is unaffected, and `OI-CONSENT-07` stays open for the reason it gave.

**References:** [CLAUDE.md](../CLAUDE.md) §4.6, §5.1, §5.3, §6.0, §6.1, §6.2, §6.3, §17 · [NP-CONV-001](np_conv_001.md) · [`docs/reference/consent-engine.md`](reference/consent-engine.md) · [`docs/reference/data-architecture-detail.md`](reference/data-architecture-detail.md) §5.1/§5.3 · [`docs/status/pending-decisions.md`](status/pending-decisions.md) (OI-CONSENT-03, -05, -07)

**Related Issues:** Issue #338; PR #326 (OI-CONSENT-02), PR #329 (OI-CONSENT-03)

**Gate:** None yet — this document is the precondition for one, not a gate itself.

**IEC 62304 Class:** Class B (main processor / app). The channel owns no stimulation enable line; the safety MCU's §4.2 interlocks are unaffected by anything here.

**Supersedes:** None.

**Parent Document:** None.

---

> **⚠ This specifies a channel that does not exist, and it does not build one.**
> `OI-CONSENT-03` and `OI-CONSENT-05` record the same absence at two ends: study invitations
> have no ingestion path, and an access-expansion request can be answered but never received or
> replied to. `OI-CONSENT-07` records the third: the transport itself. `pending-decisions.md`
> observes that the two items "likely share one transport", and §2 below concludes that they do.
>
> **The reason none of them closes by writing an [HTTP](GLOSSARY.md#http) client is in §4.** The trust anchor is a
> signing key the product does not have yet, and it cannot be delivered over the channel it
> authenticates. Everything else here is downstream of that.

---

## §0 — Scope

**In scope:** what crosses the boundary between a [NeurOne](GLOSSARY.md#neurone) app and NeurOne's services for the two
consent channels; what each side may learn from the exchange; and which of those properties are
consequences of locked decisions rather than choices left to the implementer.

**Out of scope:** the services' own internals, the clinician-facing portal [UI](GLOSSARY.md#ui), storage, the
[research suggestion portal](GLOSSARY.md#research-suggestion-portal) of §6.3, and anything the headset does. The headset is not a party here at all — see §1.

## §1 — The device is not the client; the app is

CLAUDE.md §4.6 gives the headset four modes, none of which is "talks to a server": connectivity is
[USB-C](GLOSSARY.md#usb-c) first with the antennas in the [control hub](GLOSSARY.md#control-hub), and Autonomous runs a full closed loop with no phone
present. Every consent surface — `ConsentStore`, `ConsentEngine`, the dashboards — is app-side on
both platforms.

So "device-facing [API](GLOSSARY.md#api)" means **app ↔ NeurOne service**. This is not a naming quibble. It is why
§5.3's *all anonymisation happens on-device, in the app, before anything leaves the device* is
implementable at all, and it is what makes the app, not the headset, the last gate on a descriptor.

## §2 — One transport, two payload families

`OI-CONSENT-03` and `OI-CONSENT-05` are different counterparties — NeurOne inviting a subject to a
study, versus a clinician asking to widen a grant they already hold — and `pending-decisions.md`
records that as the reason they are separate items. They are nonetheless one transport, for three
reasons that are properties of the design rather than convenience:

1. **Both are pull-only, and for the same reason** (§3).
2. **Both carry a signed object whose signature, not the transport, is what admits it** (§4).
3. **Both must answer identically whether or not the user has consented to anything** (§5). A
   second transport would have to re-derive that property, and a transport that re-derives it
   differently is a leak.

They remain two payload families on one channel: `study-descriptor` and `clinician-request`. What
differs is the signer and the schema, not the mechanics.

## §3 — Pull-only, unconditional, on a schedule the user's state does not affect

> **Amended 2026-11-21 for research study requests only (`OI-PRIV-68`, [the principal](GLOSSARY.md#the-principal)).** A study request is no longer pulled: the app **subscribes** and NeurOne **publishes** to subscribed devices (§6a). The reasons below were about a push token that addressed *the user's app* and about polling that depended on the user's state. The new subscription belongs to a *device*, only while it is the current device for at least one of its users, and it carries no consent, user or study, so it tells the server nothing the paragraphs below were written to hide except that the device is current for someone. The cost that remains, and that the principal accepted, is that NeurOne holds a stable channel address for each subscribed device and the platform's push service learns that the app receives these broadcasts. **Clinician requests (`OI-CONSENT-05`) are not changed by this amendment and stay pull-only.**

**No push.** A push token is a stable identifier held by NeurOne and addressable to one device.
§5.1 links [SHDR](GLOSSARY.md#shdr) to "device ID + opaque [TRNG](GLOSSARY.md#trng) [warranty token](GLOSSARY.md#warranty-token) **only** — never to user identity", and
§6.0 keeps the [warranty owner](GLOSSARY.md#warranty-owner) and the user distinct precisely because the registering entity may be
a clinic. A push token for consent traffic would be an identifier that is neither: it addresses the
*user's* app, and NeurOne would hold it. There is no way to hold it that satisfies §5.

**Polling is unconditional.** The app polls on foreground whether or not the user has L1 contact
consent, whether or not any category is selected, and whether or not [blanket consent](GLOSSARY.md#blanket-consent) is on. This is
CLAUDE.md §5.1's second general rule applied to a network trace rather than a record: *a redaction
applied conditionally on a sensitive predicate leaks that predicate*. An app that polls only when
the user is contactable tells the server the user is contactable, by the fact of the request. The
filtering is on-device and after receipt, which is where §5.3 already puts it.

**The schedule carries no signal either.** Fixed interval with jitter; no back-off that varies with
what was returned, and no immediate re-poll after a user decision. "Polled again right after we
sent descriptor X" is an acceptance oracle.

## §4 — The trust anchor, and why `OI-CONSENT-07` cannot close without it

§5.3 has studies arriving as **cryptographically signed descriptors**. The signature is what admits
a descriptor; the transport is not. Three consequences, in the order they bind:

**(a) The verifying key ships with the app build, pinned.** It may not be fetched over this
channel. A channel that delivers both the object and the key that authenticates it authenticates
nothing — it proves only that the same party sent both, which is what [TLS](GLOSSARY.md#tls) already proves. This is
the single fact that makes `OI-CONSENT-07` a key-management item rather than a coding item, and it
is why `RefusingStudyDescriptorVerifier` refuses by default rather than accepting and logging: a
transport cannot be wired up without also supplying the check.

**(b) Transport authentication is not descriptor authentication.** TLS with [SPKI](GLOSSARY.md#spki) pinning (the
`SHDRUploader` precedent) protects the *conversation*. It says nothing about whether the study
behind a descriptor was reviewed, and a descriptor that arrives over an authenticated channel from
a compromised service is still a forged descriptor. The signature check runs on the parsed
descriptor, after receipt, on every payload, regardless of how it arrived.

**(c) The clinician channel needs its own anchor, and it is not the same one.** A [study descriptor](GLOSSARY.md#study-descriptor)
is signed by NeurOne's study-review key. An expansion request is made by a clinician, whose
authority to ask comes from holding an active grant on *this* device. The device already knows
which grants it issued; the request is therefore bound to a grant ID the device can check locally,
and a request naming a grant the device did not issue is refused without any network opinion being
consulted. What the portal's signature adds is that the *clinician* asked — that the request was
not forged by the transport. Until a clinician-identity key exists, the honest default is the same
one `OI-CONSENT-03` took: refuse.

## §4a — What a signature actually covers, and the one schema decision this document takes

§0 says no endpoint and no schema is specified here, and §7 says why. **The canonical signing form
is the exception, and it has to be**: §5.3 locks that descriptors are *cryptographically signed*,
which is not implementable until something says **what** is signed. A verifier cannot exist without
it, and two platforms cannot agree without it being written down rather than inferred from whichever
serializer each happens to use.

It is specified in code — `StudyDescriptorCanonicalForm` on both platforms — and pinned by its exact
bytes in a test on each, because a form described in prose twice is a form that drifts.

```
NP-STUDY-DESCRIPTOR-V2\n
<byte length>:<studyID>\n
<byte length>:<studyTitle>\n
<byte length>:<researchCategories, in issued order, comma-joined>\n
<byte length>:<requestedElements, sorted, comma-joined>\n
<byte length>:<kAnonymity>\n
<byte length>:<dateRoundingDays>\n
<byte length>:<issued day, YYYY-MM-DD, UTC>\n
<byte length>:<expiry day, YYYY-MM-DD, UTC>\n
```

Four properties are load-bearing, and each is a decision rather than a formatting choice.

**Length-prefixed, not delimited.** `studyTitle` is the one field that is server-supplied text and
stays text, so it can contain any byte including the separator. A delimiter-joined encoding would
let a title carrying that delimiter shift the field boundaries and produce the same bytes as a
different descriptor — and a signature over an ambiguous encoding signs more than one message. Both
test suites carry the forgery attempt this prevents.

**Sets are sorted; lists are not re-ordered.** `requestedElements` is a set with no inherent order,
so the encoding must impose one or the same descriptor signs differently depending on iteration
order. `researchCategories` is a list and keeps the order the issuer sent.

**Categories and elements are named by a stable wire spelling**, not by whatever each platform's
serializer emits. On iOS that is `rawValue`, already the persisted Codable value; on Android it is
now an explicit `wireName` with `displayName` derived from it, so that when localization reaches
`:core` (CLAUDE.md §17) the display side can become a key lookup without moving the wire. Both
suites pin all twenty strings: changing one invalidates every descriptor already issued, which
should be a decision and not a rename.

**Dates are UTC days, not instants** — and this one is a finding, not a preference. iOS models the
issue date as a `Date` and Android as `"yyyy-MM-dd"`, so the coarser representation is the only one
both platforms can produce; anything finer would have one of them computing different bytes for the
same descriptor and rejecting every signature. The consequence is worth stating rather than
discovering: **time of day is not covered by the signature**, so an issuer must not rely on it to
distinguish two descriptors. `studyID` is what does that. The day is rendered in UTC on a fixed
Gregorian calendar, so a descriptor cannot verify in one time zone and fail in another.

**The audit-trail hash digests the signed bytes**, not the parsed object: `sha256:<hex>` over
exactly the sequence above. Anything else would record a hash of the device's *reading* of a
descriptor rather than of the descriptor, which is not what §5.3's audit trail is for.

**Algorithm: [Ed25519](GLOSSARY.md#ed25519), and one key format.** Deterministic signatures — no per-signature entropy for
the signing side to get wrong — small keys, and available on the [JDK](GLOSSARY.md#jdk) since 15, which matters because
Android's `:core` is pure-JVM by design and may not reach for an Android provider. The key is the
**raw 32 bytes** on both platforms, even though the JDK's `KeyFactory` wants SubjectPublicKeyInfo:
if each side accepted what its own library prefers, "the NeurOne study-signing key" would be two
different artifacts and a build could ship the wrong one to one platform. The DER wrapper is a fixed
12-byte prefix for this algorithm, so that conversion belongs in the verifier, not in whoever holds
the key.

**None of this closes `OI-CONSENT-07`.** `Ed25519StudyDescriptorVerifier` cannot be constructed
without a public key and there is no key to construct it with, so
`RefusingStudyDescriptorVerifier` remains what `ConsentStore` defaults to — see §4(a), which is the
reason. A key that is absent, malformed or the wrong length yields **no verifier at all** rather
than one that throws at the first descriptor, so a misconfigured build falls back to refusing.
What exists now is that the canonical form is executable, the two platforms are pinned against each
other, and whoever eventually supplies the key is supplying only a key.

## §5 — Fixed response shapes

§5.1's rule 2 governs the wire as it governs a record: a response whose *shape* varies with a
sensitive predicate leaks the predicate, and the "no such user" versus "wrong password" failure
shape is the canonical case.

- **One response schema per payload family**, populated identically whether the app will end up
  showing the object to the user or discarding it on the floor. The service does not learn which.
- **No acknowledgement of receipt that is conditional on the user's state.** The app acknowledges
  *delivery*, never *admission*: "received descriptor X" is fine and is needed for retry; "admitted
  descriptor X" is a consent oracle, and "refused descriptor X for integrity" is the same oracle by
  complement, because the service knows what it sent.
- **No per-refusal reason reaches the service.** `ConsentEngine.admit()`'s refusal reasons are
  legible on-device and in a test, and stay there.
- **The study audit trail is unchanged by this document, and it is [UHDR](GLOSSARY.md#uhdr).** §5.3 logs study ID,
  descriptor hash, enrolment day, transmission day, byte count and withdrawal day on the device
  under the person's key (`OI-PRIV-07`, the principal, 2026-11-20), never in SHDR and never shared
  with researchers.

## §6 — The outbound direction, and the one thing NeurOne must not read

§6.1's third response to an expansion request is *asks questions*. The question is free text the
user wrote about their own care, addressed to their clinician. By §5.1's defining test — *does this
record tell us something about the person?* — it is UHDR, and §5 puts it permanently beyond
NeurOne's reach.

It therefore cannot be relayed as plaintext through a NeurOne service, which is the obvious
implementation and the wrong one. The question must be [end-to-end encrypted](GLOSSARY.md#e2e) to the clinician, with
NeurOne carrying ciphertext and routing metadata only, or the feature must not ship. Both are
acceptable; relaying plaintext is not. **This is an open decision, not a specification** — it needs
a clinician key distribution story, which is the clinician-identity anchor of §4(c) again, from the
other side.

The approve / deny answers are different: they are facts about a grant NeurOne's *clinician* holds,
and they carry a grant ID rather than anything about the user's biology. They may be sent as-is.

## §6a — Delivery of study requests by subscription (`OI-PRIV-68`), DRAFT

> **DRAFT, not in force.** It records what the principal ruled on 2026-11-20 and 2026-11-21 (`pending-decisions.md`
> `OI-PRIV-68`; `data-architecture-detail.md` §5.3 step 1a). It amends §3 for study requests only. The endpoint and
> [JSON](GLOSSARY.md#json) are not specified (§7).

> **Rev 8 (2026-12-11) — built, not deployed.** The server half is `infra/portal/delivery`
> (`NP-INFRA-001` §3.3f; `REQ-CONSENT-40` to `REQ-CONSENT-42`): `subscribe`, `unsubscribe`, `publish`, the fetch by
> cursor and `supersede`, verified with the core's `supersededNoticeVerify`, the highest verified count kept per key
> id. The app's side fetches and supersedes through the relay (`StudyRequestChannel`, `NP-SW-001` `REQ-SW03-77` to
> `REQ-SW03-79`). The routes and JSON they use are the build's reading, not this section's: this section stays DRAFT and
> §7 still leaves the endpoint open, so a change here changes them. Not built: the push senders (the platforms'
> credentials are a deployment's), the app's `subscribe`, the relay's route to the service and its `supersede` limit.

> **Rev 9 (2026-12-14) — ruled by the principal on the six questions of PR #1396, and written into
> the calls below.** (1) The delivery service is its own Oblivious HTTP gateway. (2) Its relay routes are on the fleet's
> relay, run by the fleet relay's operator. (3) `supersede` has a relay route of its own. (4) So do `subscribe` and
> `unsubscribe`, on which the relay's operator limits calls per address; a push token is checked at `subscribe` once the
> push senders exist. (5) The server reads the signed descriptor's expiry day and keeps the request until that day has
> passed. (6) A subscriber chooses by age how much earlier data it takes, rather than only none or all (call 3b). On
> 2026-12-12 the principal chose that the reference relay carry both per-address limits itself; their figures stay the
> operator's. Built in `infra/portal/delivery`, the reference relay and `StudyRequestChannel` (`REQ-CONSENT-40` (f), (g),
> `REQ-CONSENT-42` (d) to (h), `REQ-SW03-79` (b), (d), (e)). Not built: the token check, and the app's `cursors`, push
> registration and choice of when to subscribe.

**What the server keeps, and nothing else:** the push channels of subscribed devices (platform and token), and the
superseded notices it has been sent (public key, key id, count, signature), each with a sequence number: for each
key id, the notice with the highest count that verified (ruled 2026-11-26, `OI-PRIV-68`, option B). It never expires
one (ruled 2026-11-21). The published requests, which the fetch needs, until their signed expiry day has passed
(ruled 2026-12-11). Each request and notice with the UTC day it was kept, the finest time kept, so a device can choose
by age where it starts (ruled 2026-12-11; call 3b). No user, no consent, no study, no history of who subscribed when. It is kept apart from the research store, the SHDR [fleet database](GLOSSARY.md#fleet-database) and the warranty
database.

**Six calls, all with fixed response shapes (§5).**

1. **`subscribe`** (device to server, through the relay, on a route of its own that it shares with `unsubscribe`; ruled
   2026-12-11): the push channel. A device subscribes only while it is current for at least one of its users, once,
   however many users it holds. No signature: the channel is the device's own, and holding it is the whole claim, so the
   server cannot check who subscribes. The relay's operator therefore limits how many calls one address makes on this
   route (ruled 2026-12-11, question 4 of PR #1396; the reference relay carries the limit, 2026-12-12), and once the push
   senders exist the server checks a token with its push service before it keeps it (ruled; not built).
2. **`unsubscribe`** (device to server, on the same route): the same channel. A device current for no one unsubscribes.
   A channel the push service reports invalid is dropped by the server.
3. **`publish`** (server to every subscribed channel, the same to all): **a wake and nothing else.** The push
   carries the latest request sequence number and the latest notice sequence number and no descriptor (ruled
   2026-11-21, `OI-PRIV-68`: the smallest push limit found is 4096 bytes and a descriptor can exceed what is left of
   it, and the push service then learns that something was published and not what). A request is published once and
   is never re-published when a device becomes current (ruled). **The server reads the signed descriptor's expiry day**
   (ruled 2026-12-11): it refuses a descriptor whose expiry day cannot be read or has passed, and drops a request from
   every answer on the first UTC day after its expiry day. It cannot check the signature until the key of §4(a) exists;
   a descriptor whose expiry day was changed after signing is refused on every device, so what the server reads decides
   only how long it keeps the request.
3a. **`fetch`** (device to server, through the relay): the device sends its cursors and receives the study
    descriptors and the notices after them, in pages (§6a, junk notices). It fetches only because a push woke it.
    The app does not fetch on opening, which would be a poll. A push that is dropped, or does not wake the app,
    means the request is missed (deliver-once). **A device whose notice cursor is behind the latest notice sequence
    extracts for no one until it has fetched up to it** (ruled 2026-11-21; `SWR-MG-35`). Each notice in a page is
    checked by the core (`supersededCatchUp`): one at or below the cursor is skipped, every one above it moves the
    cursor whether or not it verifies, so junk cannot stall a device, and a person is retired only by a notice that
    verifies against the key the device holds and carries a higher count than the device knows. A device records its
    own move's count before it fetches, so its own notice, an equal count, retires no one.
3b. **`cursors`** (device to server, through the relay; ruled 2026-12-11): where a device starts. It sends a maximum age
    in days for requests and one for notices, each optional, and receives for each the cursor just before the first one
    the server kept that recently, so its next fetch brings everything that recent and nothing older; with no age, the
    cursor is the latest, and it starts from now. The call names neither the device nor its channel, so the choice is
    tied to no subscription. A device that holds people's keys chooses a notice age no shorter than the age of the
    counts it holds, because a notice it starts after can leave it current for a person who has moved (`SWR-MG-35`); the
    server cannot check that.
4. **`supersede`** (device to server, on a relay route of its own (ruled 2026-12-11), then broadcast to every subscribed
   channel): the signed form below. The server answers it only on that route and answers nothing else there, so the
   relay's limit on `supersede` calls per address (junk notices, below) applies to it alone and cannot be passed by
   sending a notice on the route the other calls use. The cost: the relay learns which addresses send a notice. The
   person's current-device key signs it, and the notice carries the public key beside the signed fields. **The server
   verifies before it stores** (ruled 2026-11-26, `OI-PRIV-68`, option B): the key id must be the [SHA-256](GLOSSARY.md#sha-256) of the public
   key sent and the signature must be valid under the strict check, the same check the devices run
   (`supersededNoticeVerify` in `common/npps-core`, `SWR-MG-34` (c); `CLAUDE.md` §22). A notice that fails is refused
   and never stored. Of those that pass, it keeps the highest count per key id, gives it a sequence number and
   broadcasts it. The server holds no key of its own: the public key arrives in the notice, and the key id the server
   already keeps is a hash of it, so it links no more than the key id does. A device that holds the key still checks
   the signature and the count itself; a notice that does not verify is ignored.

```
NP-SUPERSEDED-V1\n
<byte length>:<key id: SHA-256 of the person's current-device public key, hex>\n
<byte length>:<count, decimal>\n
```

Length-prefixed and not delimited, for the reason in §4a, and the first line is the domain separator so a signature
made for this form can be read as nothing else the key signs. The signature is Ed25519. The count rises by one with
each move and is carried with the key, so a person who goes from A to B and back to A is current on A again; a
notice with a count no higher than a device knows changes nothing. There is no date: the count orders them.

**Ruled 2026-11-21 (`OI-PRIV-68`), written into the calls above (Rev 5):** the server keeps notices with
no expiry, gives each a sequence number, every `publish` carries the latest sequence, and a device behind it fetches
the notices after its cursor before it extracts (the device's half is built in the core, `SWR-MG-35`). **Ruled
2026-11-26 (`OI-PRIV-68`, option B; brief `docs/human-input/oi-priv-68-forged-high-count.md`), written into call 4:**
"only the highest-count notice per key id" is kept, but only among notices the server has verified. As first ruled,
a server that could not verify would keep a junk notice with a count at the top of the range for any key id it had
seen broadcast, drop the person's real notice, and drop every later move of theirs, so their old device would never
be retired. Verifying first means only the holder of a person's private key can displace their notice. What remains
is a flood of notices for keys made for the purpose, which verify; that stays bounded by the relay limit and the
store's total below. Junk notices are handled (ruled 2026-11-21, `OI-PRIV-68`) by the relay limiting `supersede` calls per sender address, the server refusing new notices when its store is full and never dropping one it holds, and a paged fetch, the figures being operational settings with a register row each when set; **ruled 2026-11-21 (`OI-PRIV-69`): `subscribe`, `unsubscribe`, `supersede` and the fetch all go through the [Oblivious HTTP](GLOSSARY.md#ohttp) relay and gateway of `NP-INFRA-001` §3.3b, so the server never sees which device sent them, and none ships before the relay does;** what stops someone
flooding the server with notices nobody can verify; push size (ruled 2026-11-21, `OI-PRIV-68`, and written in call 3: the push carries only sequence numbers and the device always fetches; the limits cited are the push services' own); (all four
limits now read at their sources: [APNs](GLOSSARY.md#apns), WNS, [RFC 8030](GLOSSARY.md#rfc-8030), and [FCM](GLOSSARY.md#fcm)'s 4096 bytes on Firebase's "message types" page,
2026-11-25); and the
desktop and web apps and Android without Google's push service (proposed in `OI-PRIV-68`, not ruled, except that web is eligible with a neutral notice on every publish, ruled 2026-11-22: Web Push for web, the platform's own push for Windows and macOS where the host can, UnifiedPush optional, no persistent connection to NeurOne because it cannot go through the relay and would be a poll). The key and
its signature are cryptographic and are written once in `common/npps-core` (`CLAUDE.md` §22).

## §7 — What this leaves open

| Item | What is still needed | Owner |
|------|---------------------|-------|
| `OI-CONSENT-07` | The study-review signing key: who holds it, how it is rotated, and how it reaches an app build. §4(a). The verification side is built (§4a); the key is not. | App Lead + Security |
| `OI-CONSENT-05` (inbound) | A clinician-identity anchor so a request can be shown to have come from the clinician who holds the grant. §4(c). | App Lead + Security |
| `OI-CONSENT-05` (outbound) | E2E encryption of the user's question to the clinician, or a decision not to ship the question path. §6. | App Lead |
| Endpoint + schema | Deliberately not specified here. Writing a [URL](GLOSSARY.md#url) and a JSON body before §4 is settled would make the unsolved part look solved, which is the failure `RefusingStudyDescriptorVerifier` exists to prevent. | — |

## §8 — What stands in for the channel until it ships

Both platforms carry a **refusing port** rather than an absence:

- `StudyDescriptorVerifier` / `RefusingStudyDescriptorVerifier` (`OI-CONSENT-03`) — no descriptor is
  admitted, and the missing signing key is the reason given. `Ed25519StudyDescriptorVerifier` is the
  implementation waiting behind it (§4a); it is not the default and cannot be built without a key.
- `ClinicianPortalChannel` / `RefusingClinicianPortalChannel` (this document, §4(c)) — no expansion
  request is ingested, and the missing clinician-identity anchor is the reason given.

A port with a refusing default is not a stub. It is the shape that makes the gap impossible to
close by accident: the type system requires an implementation before a transport can exist, and the
default one refuses, so a half-built channel fails closed rather than admitting whatever arrives.

The decision surfaces the user reaches — approve, deny, ask, accept, decline, withdraw — are
reachable and exercised from the dashboards today, and `scripts/check-consent-reachability.ts`
holds that. What is missing is only the thing that puts an object in front of them.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 3 | 2026-11-19 | NeurOne Software Engineering | **§4a: the canonical form a study descriptor is signed over is `NP-STUDY-DESCRIPTOR-V2`, which adds the expiry day as its last field (`REQ-CONSENT-09` i). No V1 descriptor was ever issued.** |
| 4 | 2026-11-21 | NeurOne Software Engineering | **§4a: the study audit trail is UHDR, held on the device, never in SHDR (OI-PRIV-07); §3 amended for study requests (subscribe and publish, not pull; clinician requests stay pull-only); new §6a (DRAFT): the subscribe, unsubscribe, publish, fetch and supersede calls and the NP-SUPERSEDED-V1 form, all through the Oblivious HTTP relay (OI-PRIV-68, OI-PRIV-69).** |
| 5 | 2026-11-26 | NeurOne Software Engineering | **§6a: notices are kept with a sequence number and never expire (the earlier "until they expire" is corrected); the fetch call states the catch-up rule and the extract gate (SWR-MG-35); supersede: the notice carries the public key and the server verifies it with the core's check before storing, keeping the highest verified count per key id, because otherwise a junk notice with a top count would hide every later real move (OI-PRIV-68 option B, the principal, 2026-11-26); all four push limits now read at their sources; web eligibility ruled 2026-11-22 noted.** |
| 6 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 7 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 8 | 2026-12-11 | NeurOne Software Engineering | **§6a: callout, built and not deployed: the server half is `infra/portal/delivery` (`NP-INFRA-001` §3.3f, `REQ-CONSENT-40` to `REQ-CONSENT-42`) and the app fetches and supersedes through the relay (`StudyRequestChannel`, `REQ-SW03-77` to `REQ-SW03-79`). The routes and JSON are the build's reading; §6a stays DRAFT and §7 still leaves the endpoint open. Not built: the push senders, the app's subscribe, the relay's route to the service and its supersede limit.** |
| 9 | 2026-12-14 | NeurOne Software Engineering | **§6a: the principal's rulings of 2026-12-11 on PR #1396's six questions written into the calls: the service is its own gateway; its relay routes are on the fleet's relay, run by that relay's operator; `subscribe` and `unsubscribe` (calls 1 and 2) have a relay route of their own, limited per address by the relay's operator, with a push token checked at `subscribe` once the push senders exist; the reference relay carries both per-address limits (2026-12-12); `supersede` (call 4) has a relay route of its own and is answered only there; the server reads the signed descriptor's expiry day, refuses an unreadable or past one and drops a request after it; a new call, 3b `cursors`, lets a device choose by age how much earlier data it takes; each request and notice is kept with its UTC day.** |
| 10 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

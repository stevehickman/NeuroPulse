# Question for the principal: does the research anonymisation engine run on the hub or in the app, and what does a device show the token issuer?

**Status:** ANSWERED 2026-12-11: the app; a device shows the token issuer the helmet's own key, relayed by the app (the
user). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none. The question was put and answered in one working session (2026-12-10 to 2026-12-11), so
nothing was left open to track.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering, from an analysis of where research anonymisation runs (2026-12-10). A triage
that day found the contradiction below with no [open item](../GLOSSARY.md#open-item) owning it, so this file is named for the document it changes
(rule 1's precedent: `np-qms-dc-001-revision-assignment.md`).

**To:** [the principal](../GLOSSARY.md#the-principal), who rules, since `CLAUDE.md` §5.3 is locked. The second question is part of `OI-PRIV-74`.

**Response needed:** a placement, an answer for the token issuer, and your name and the date.

## 1. The question

`NP-FW-ANON-001` §1 and §2 put the research anonymisation engine on the [i.MX RT1062](../GLOSSARY.md#imx-rt1062) [main processor](../GLOSSARY.md#main-processor) of the hub: a
[FreeRTOS](../GLOSSARY.md#freertos) task unlocks the [User Health Data Record](../GLOSSARY.md#uhdr) (UHDR), stages it in the [eMMC](../GLOSSARY.md#emmc) Scratch partition and sends the extract
"[BLE](../GLOSSARY.md#ble)/USB-C to app → researcher". Locked `CLAUDE.md` §5.3 says the opposite: "All anonymization happens on-device, in
the app, before anything leaves the device", and `docs/reference/data-architecture-detail.md` §5.3 step 2 has the app
read the UHDR and anonymise it. `OI-PRIV-74` waits on the answer: the token issuer of `NP-FW-ANON-001` §7.3 must be shown
that a device is genuine, by the hub's key or by the phone platform's app attestation.

**Q1.** Where does the engine run: on the hub, in the app, or split between them?

**Q2 (`OI-PRIV-74`).** What does a device show the token issuer to prove it is genuine?

## 2. What was known

**Placed on the hub:** `NP-FW-ANON-001` §1 and §2 (written 2026-06-03); `NP-SW-001` `REQ-SW02-01` (the hub pipeline's
atomicity); `NP-FW-EMMC-002` §D (Scratch encryption for research); `NP-IRB-001` §7 (data security); the researcher guide.
The `NP-DHF-001` note on `NP-FW-ANON-001` also said the specification "supersedes the informally-described
anonymisation architecture in CLAUDE.md §5.3 for all firmware implementation purposes", which a locked section does not
allow.

**Placed in the app:** `CLAUDE.md` §5.3 (in this form since 2026-05-07, before `NP-FW-ANON-001` existed);
`data-architecture-detail.md` §5.3, whose steps 1a, 3 and 4 and audit trail treat "device" as the app install (push
subscription, current-device key, [Oblivious HTTP](../GLOSSARY.md#ohttp) relay, once-per-person participation record, an audit trail the person
reads in the app); `NP-SW-001` §5.3, module `SW03-M03` (the [SW-02](../GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) module table has no anonymisation module);
`NP-SW-PORTAL-API-001` §1 ("the device is not the client; the app is").

**Code:** nothing is built on either side. `firmware/anon/` holds the Scratch encryption and an atomic orchestrator
(`REQ-SW02-01`), linked into the application and called by nothing, with no grouping, noise, descriptor parser or
envelope. The app has the descriptor gate (`ConsentEngine.admit()`, `REQ-CONSENT-09`), a verifier that refuses every
descriptor, and no extractor (`OI-CONSENT-07`). `common/npps-core` has the current-device catch-up (`SWR-MG-35`) and the
Oblivious HTTP sealing, and no token or anonymisation code.

**Constraints that decide it:**
- **The hub cannot open a person's UHDR without the phone.** The credential is stretched on the phone (64 MiB [Argon2id](../GLOSSARY.md#argon2),
  `REQ-EMMC2-08`) and each person's files open only under that person's key (`NP-FW-EMMC-002` §C.4, §C.8).
- **A helmet holds part of a person's history.** A helmet holds at most 24 profiles, "loaded from the app as needed"
  (§C.8.5), so a person who uses several helmets has their sessions spread across them. The user-entered outcome logs
  are made in the app. The app is "the one place that sees all of a person's sessions" (the UHDR session identity row of
  `data-architecture-detail.md` §5.1).
- **[Autonomous sessions](../GLOSSARY.md#autonomous) give the hub nothing.** A session run with no app goes to the `guest` log, which "reaches no
  clinician grant and no research extract" until a user claims it through an app (§C.8.3). The hub has no path to
  NeurOne (`NP-FW-HUB-001` `OI-FWHUB-43` (4)).
- **The rest of a study's flow is the app's.** Descriptor admission, consent, current-device catch-up, the relay, the
  token and the audit trail are all in the app.
- **RT1062:** 1 MB of on-chip [SRAM](../GLOSSARY.md#sram) and no external [SDRAM](../GLOSSARY.md#sdram) (`NP-SW-CI-001` §4.13; `OI-SWCI-47`); [AES-256](../GLOSSARY.md#aes) runs in
  software. Compute is ample, so the hub's limits are the data and the dependencies, not the processor.
- **`CLAUDE.md` §23:** on the hub, a descriptor upload and an extract download would be two new transfers, conformant
  only once the [USB-C](../GLOSSARY.md#usb-c) record layer exists (`OI-SIMFW-71`). In the app there is no new hub transfer.
- **Regulatory:** SW-02 and SW-03 are both [IEC 62304](../GLOSSARY.md#iec-62304) Class B (`NP-SW-001` §3.1). The 45 [CFR](../GLOSSARY.md#cfr) 46.104(d)(4) argument of
  `NP-IRB-001` §5 holds in either place, since the data is [de-identified](../GLOSSARY.md#de-identification) on the person's own equipment.
- **Token attestation:** App Attest covers iOS and iPadOS, with Mac support uncertain; Play Integrity needs Google Play
  services; Windows and the browser have none. Yet a Windows or web install can be current for research (§5.3 step 1a).

**Found in passing, for any placement:** a device groups its own records, so k counts records and not people. That is
`OI-PRIV-115`, raised separately.

## 3. Options

- **A. In the app.** One [Rust](../GLOSSARY.md#rust) implementation in `common/npps-core`, reached by every app (`CLAUDE.md` §22).
  - *Gains:* agrees with locked §5.3 and every ruling since; the only place with a person's whole history; no new hub
    transfer and no load on the hub; faster iteration than a helmet firmware release; a vetted differential-privacy
    library can be used.
  - *Costs:* a phone is a less controlled place to run code. The hub specification's guarantees (no partial extract,
    nothing decrypted at rest, zeroed buffers) must be carried into the core. Platform attestation leaves Windows and the
    web without a token.
- **B. On the hub, as `NP-FW-ANON-001` said.**
  - *Gains:* runs in signed firmware, with hardware attestation and the Scratch pipeline already built.
  - *Costs:* partial and duplicate extracts across a person's helmets, against `OI-PRIV-70`'s once per person. The app is
    still needed for every other step. Two new §23 transfers. Outcome logs moved onto the helmet. Reverses locked §5.3.
- **C1. Split: the app anonymises, the helmet attests.** A, plus a helmet attestation key used only when tokens are
  collected and relayed by the app. It must be kept apart from the key that signs [SHDR](../GLOSSARY.md#shdr) (`OI-PRIV-106` (4), whose public
  key the factory lists against the serial), or issuance could be joined to the serial and the [warranty registration](../GLOSSARY.md#warranty-registration).
- **C2. Split: the hub computes per-session features, the app anonymises.** A, with derived features added to the UHDR
  session records. This is `OI-ANON-06` (2)'s question, and it also changes the consent and clinician element table.
- **C3. Each helmet anonymises, the app merges:** not offered. Merging grouped, noised parts breaks k, composes the
  privacy budget across parts and keeps the duplicates.

## 4. Recommendation

**Q1: A, the app. Q2: C1, the helmet's own key relayed by the app, if every platform is to be able to contribute.** The
engine follows the person, not the helmet: the person's whole, consented history comes together in the app, which is
also the only place with the person present and a path to the research store. The hub's two real advantages,
tamper-resistant execution and hardware attestation, are had through C1 without moving the engine.

## 5. What each ruling changes

| Ruling | Changes |
|--------|---------|
| A | `NP-FW-ANON-001` §1, §2, §4 to §6, §8 to §10; the `NP-DHF-001` row and note; `NP-SW-001` `REQ-SW02-01` and `SW03-M03`; `NP-FW-EMMC-002` §D; `NP-IRB-001` §5, §7; `NP-PRIV-REM-001` STEP-11; `NP-DT-001` DO-FW-09; the researcher guide. No change to `CLAUDE.md`. Retiring the hub module is code work for later |
| B | `CLAUDE.md` §5.3 (a reversed locked decision); `data-architecture-detail.md` §5.3; `consent-engine.md`; `NP-SW-001`; `NP-SW-PORTAL-API-001` §1; `NP-FW-HUB-001` §2 (two new transfers); `NP-FW-EMMC-002` §C.8 (outcome logs on the helmet) |
| C1 | A's changes, plus `NP-FW-ANON-001` §7.3 and the `OI-PRIV-74` row (the helmet's attestation key, kept apart from the key that signs SHDR) |

## 6. Answer

**ANSWERED 2026-12-11 by the user: "recommendation accepted"; Q2: "Helmet key via app".** Q1 is A, the app. Q2 is C1: a
device shows the token issuer the helmet's own key, relayed by the app, kept apart from the key that signs SHDR. Recorded
in `NP-FW-ANON-001` §1, §2 and §7.3, the `OI-PRIV-74` row, `data-architecture-detail.md` §5.3 steps 2 and 3, and the
decisions log. The work the ruling leaves is `OI-ANON-07` (retire the hub's research module), `OI-CONSENT-07` (build the
extractor in the core) and `OI-PRIV-74` (the attestation key and the issuer). No reopening condition was given.

# Checklist: the principal

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`, from each request's status line and the rulings recorded in it. Not a
controlled document; see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (24)

- [ ] **`NP-ACC-PRIORITY-001`**, the accessory priority set: [np-acc-priority-001-signoff.md](../np-acc-priority-001-signoff.md). *DRAFT, ready to send.*
  - **Asked of you:** Q1, sign off the ranking criterion (`NP-ACC-PRIORITY-001` §3); Q2, the one flagged placement (rank 16=, the EC lens: C4 or C5); Q3, ratify the mastoid-boss provision (§7), which has already been made; Q4, who re-runs the ranking when a §6 trigger fires.
  - **With:** Product.
- [ ] **`OI-CONSENT-08`**, clinician tiers: [oi-consent-08-clinician-tiers.md](../oi-consent-08-clinician-tiers.md). *SENT 2026-12-08 (GitHub #727).*
  - **Asked of you:** Q1 to Q5: which User Health Data Record (UHDR) elements each clinician tier reaches, whether tier sets stay derived, whether each use case's elements match its tier, whether any element is reachable only through a study, and whether the prices are decided; Q6 (added 2026-11-25): does each use case name only the elements it needs (adopt the proposed minimum sets, adopt them with changes, or keep the tier-wide sets); and a sign-off of the two tables and the use-case library.
  - **With:** a clinical adviser.
- [ ] **`OI-FWHUB-35`** (which limit), saying which limit a refused protocol exceeded: [oi-fwhub-35-which-limit-frame.md](../oi-fwhub-35-which-limit-frame.md). *DRAFT, not sent.*
  - **Asked of you:** Part 1, how a refused upload says which limit (a status per limit is recommended first); Part 2, what "the protocol language should not have max or min values embedded" should mean (six questions).
  - **With:** Software and Firmware (FW Hub).
- [ ] **`OI-IFU-09`**, body-contact cleaning: [oi-ifu-09-body-contact-cleaning.md](../oi-ifu-09-body-contact-cleaning.md). *DRAFT, ready to send; leans to option B on Q1.*
  - **Asked of you:** Q1 only, with Regulatory: is each headset a single-person device, and is it reprocessed between uses?
  - **Others:** Regulatory (Q2, Q4) and Risk (Q3).
- [ ] **`OI-NPPS-CLAMP-01`**, the refused library and resolution: [oi-npps-clamp-01-refused-library-and-resolution.md](../oi-npps-clamp-01-refused-library-and-resolution.md). *DRAFT, not sent.*
  - **Asked of you:** Q1 to Q3: nine shipped CW protocols no longer compile with a duty above 25 % (leave refused, withdraw or re-author); is rounding to a whole Hz or register step acceptable; an audio beat of 66 to 100 Hz validates and cannot be carried.
  - **Note:** no clinical or regulatory addressee is named; the file says Q1 may need one.
- [ ] **`OI-PRIV-09`**, backup metadata: [oi-priv-09-backup-metadata.md](../oi-priv-09-backup-metadata.md). *DRAFT, ready to send; leans to "no" on Q3.*
  - **Asked of you:** Q1 to Q7: padding the bundle and the recordings, the object names, removing the claim and confirmation after a move, what leaves the clear header, showing a new phone which backup it was given, restoring an older bundle on purpose. Q8 (added 2026-12-10, `OI-BACKUP-01` (3)), whether a deletion reaches the backup, is answered once, with `OI-PRIV-80` (2) below.
  - **With:** the Privacy Lead.
- [ ] **`OI-PRIV-80`** (2), whether deleting a person's EEG recordings also deletes them from the backup the app keeps: [oi-priv-80-deletion-and-backups.md](../oi-priv-80-deletion-and-backups.md). *DRAFT, not sent; recommends B.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** one option: the device only, as built, with the screens corrected (A); every folder backup the app can open (B); ask each time (C); or mirror the device (D, not recommended). It also answers `OI-PRIV-09` Q8.
  - **With:** a BIPA legal view (counsel, on the Regulatory list), the Privacy Lead and Software (the App Lead).
- [ ] **`OI-PRIV-64`** (a) and (b), a commit made while the research record is unreadable, and what is kept after a decision: [oi-priv-64-quarantined-commit-and-retention.md](../oi-priv-64-quarantined-commit-and-retention.md). *DRAFT, not sent; recommends (a) A, (b) agree.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1, whether a commit with blanket consent off and categories ticked, made while the record cannot be read, is "saying stop"; Q2, agreement to reducing a closed invitation to study id, posture, decision and day, and to keeping a decided expansion while its grant's record is kept.
  - **With:** the Privacy Lead and Software (the App Lead).
- [ ] **`OI-CONSENT-07`**, the study-review signing key, and two elements an extract may carry: [oi-consent-07-study-signing-key-and-extract-elements.md](../oi-consent-07-study-signing-key-and-extract-elements.md). *DRAFT, not sent; recommends Q1 A, Q2 A, Q3 A, Q4 B.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1, who holds the key; Q2, how it is changed; Q3, where the build takes the pinned key from; Q4, whether per-zone PBM dose logs and sequences of session times may leave in an extract (finding M7).
  - **With:** the App Lead and Security (Q1 to Q3); a privacy adviser (Q4).
- [ ] **`OI-BACKUP-02`**, Android backup folders that show when each backup ran: [oi-backup-02-android-folder-file-times.md](../oi-backup-02-android-folder-file-times.md). *DRAFT, not sent; recommends A.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** accept it and say so on the backup screen (A); write to a place the app controls and have the person move the file (B); or rewrite every file at each run (C).
  - **With:** the Privacy Lead, and Software, which owns the item.
- [ ] **`OI-EDF-01`**, what the iOS Documents folder shows, and sealing the recordings the app keeps: [oi-edf-01-ios-documents-and-recordings-at-rest.md](../oi-edf-01-ios-documents-and-recordings-at-rest.md). *DRAFT, not sent; recommends Q1 A, Q2 A, Q3 A.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1, what Documents holds; Q2, whether the app seals the recordings it keeps, on every host, writing plain EDF+ only on export; Q3, their protection class.
  - **With:** the Privacy Lead and Software (the App Lead).
- [ ] **`OI-PRIV-25`**, the safety MCU's cutoff-log erasure: [oi-priv-25-safety-mcu-cutoff-log-erasure.md](../oi-priv-25-safety-mcu-cutoff-log-erasure.md). *DRAFT, not sent; recommends Q1 A, Q2 yes, Q3 A.*
  - **Asked of you:** Q1, what a factory reset does to the cutoff log; Q2, must production set RDP; Q3, do option B as well.
  - **With:** Safety (the RISK-25 owner) and the Quality Lead (the re-score).
- [ ] **`OI-PRIV-32`** (key), the RPMB key source: [oi-priv-32-rpmb-key-source.md](../oi-priv-32-rpmb-key-source.md). *DRAFT, not sent; recommends Q1 A, Q2 (b) then (a), Q3 (b) if it fits.*
  - **Asked of you:** Q1, where each helmet's RPMB key comes from; Q2, who may program a blank RPMB after manufacture; Q3, C or `no_std` Rust for the bootloader's KDF and MAC. `OI-RESET-05`'s Q2 ruling (2026-12-04) is conditional on Q1 choosing the fused-key path.
  - **Also named as needing to see it:** Firmware, Manufacturing, Security and Service.
- [x] **`OI-PRIV-59`**, one install, several wearers: [oi-priv-59-one-install-several-wearers.md](../oi-priv-59-one-install-several-wearers.md). *ANSWERED 2026-12-09 by the user: Q1 and Q2 confirmed, Q3 A, Q4 A, Q5 A, Q6 as drawn. Left for the cryptography reviewer: the wraps' constructions (`OI-EMMC2-02`).*
  - **Asked of you:** confirm Q1 (several people per install, each with their own state) and Q2 (each profile sealed under its own key), which `REQ-SHDR-10` (g) to (k) now require; Q3, what becomes of today's state on upgrade; Q4, how each person identifies at the gate on a shared install; Q5, how a person's data moves when the owner moves it without them; Q6, which state is per person.
  - **With:** the App Lead; the cryptography reviewer (Q2, Q5).
- [ ] **`OI-PRIV-66`**, at-rest rollback: [oi-priv-66-at-rest-rollback.md](../oi-priv-66-at-rest-rollback.md). *DRAFT, not sent; recommends A.*
  - **Asked of you:** keep host stores out of OS backups (A), bind a write generation (B), both (C), or accept (D).
- [ ] **`OI-PRIV-73`**, post-quantum key exchange: [oi-priv-73-post-quantum-key-exchange.md](../oi-priv-73-post-quantum-key-exchange.md). *DRAFT, not sent.*
  - **Asked of you:** Q1, whether the `CLAUDE.md` §23 helmet channel becomes hybrid with ML-KEM-768 on every connection, at pairing only, or stays classical.
  - **Others:** the cryptography reviewer (Q2 to Q4).
- [ ] **`OI-PRIV-77`**, analytics and blanket consent: [oi-priv-77-analytics-and-blanket-consent.md](../oi-priv-77-analytics-and-blanket-consent.md). *DRAFT, not sent; recommends Q1 A, Q2 A.*
  - **Asked of you:** Q1, what app analytics requires: its own consent, independent of L1 to L4 (A), blanket consent (L3) (B), or any research consent (C); Q2, if A, does a withdrawal of blanket consent still turn analytics off?
- [ ] **`OI-PRIV-81`**, User Health Data Record (UHDR) fields in the device API: [oi-priv-81-device-api-uhdr-fields.md](../oi-priv-81-device-api-uhdr-fields.md). *DRAFT, put to you in the session of 2026-11-27.*
  - **Asked of you:** Q1, how `NP-API-001` §4.3 and §4.4, whose session messages name fields `CLAUDE.md` §5.1 classes UHDR, are brought into line: no UHDR value on the session socket (A), every UHDR field behind the §2.3 gate (B), or some fields ruled device data, each with §5.1's positive demonstration (C).
- [ ] **`OI-PRIV-82`**, fleet (SHDR) fields now that a record is linked to a named warranty owner: [oi-priv-82-shdr-fields-linked-to-named-owner.md](../oi-priv-82-shdr-fields-linked-to-named-owner.md). *DRAFT, not sent; recommends Q1 B and the §5 table; §2a (the `OI-PRIV-101` ruling) added 2026-12-08.*
  - **Asked of you:** Q1 to Q8: how to read "says nothing about anyone's use" (condition passes, activity does not, recommended); whether any per-session or per-event record leaves the helmet; which month anchors stay; counts of use coarsened or removed; `module_ref` for module UIDs; accepting faults that reveal a modality; the characterisation window; what the warranty-contact role reads and may tell the owner; and a ruling per field (§5), or "accepted".
  - **With:** the Privacy Lead; Quality or Regulatory for Q9.
- [x] **`OI-PRIV-105`**, how the fleet knows one helmet across warranty tokens: [oi-priv-105-fleet-helmet-link.md](../oi-priv-105-fleet-helmet-link.md). *ANSWERED 2026-12-09 by the principal: Q1 A, the helmet reports its serial number; Q2 moot; Q3 to Q5 as recommended (GitHub #1345).* Added 2026-12-09, after the snapshot.
  - **Asked of you:** Q1, which value lets the fleet join a helmet's eras: its serial in SHDR (A), token lineage from the registry (B) or a random identifier of its own (C); Q2, whether "by its serial number" is the requirement or the means; Q3 to Q5, signing, `OI-EMMC2-08`, and what a new owner sees of earlier eras.
  - **With:** the Privacy Lead (Q3 to Q5); Firmware on the costs.
- [x] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *ANSWERED 2026-12-08 by the user: A for Q1 to Q5, as recommended. Left for others: Clinical's and Regulatory's reading of Q5's wording, and the cryptography reviewer's check of Q1 (`OI-EMMC2-02`).*
  - **Asked of you:** Q1 to Q5: the key that seals a guest log until it is claimed; who may see the guest list; whether `guest` is a profile slot; unclaimed guest logs at a factory reset and in the owner's backup; whether the clinician grant, the research consent screens and the clinician's view say that a profile's records may not match who wore the helmet.
  - **With:** Firmware and the cryptography reviewer (Q1, Q3); the Privacy Lead (Q2, Q4); Clinical and Regulatory (Q5); the App Lead (Q2, Q5).
- [x] **`OI-PRIV-86`**, an injury or symptom reported in a warranty claim: [oi-priv-86-injury-report-route.md](../oi-priv-86-injury-report-route.md). *ANSWERED 2026-12-09 by the principal: every recommendation accepted (Q1 A, Q2 B, every warranty claim opening a complaint record, Q3 A with B and D, Q4 B); recorded in `NP-PMS-001` §3.2, §3.3 and `REQ-WARR-11`. Clinical's step-6 wording is `OI-PMS-07`; counsel's answers are `OI-PMS-06`.*
  - **Asked of you:** Q1, which process receives the report (the complaint process of `NP-PMS-001` §3, for both tiers, is recommended); Q2, what the warranty registry records of it, and under B whether every warranty claim opens a complaint record; Q3, what keeps the report out of the claim's notes; Q4, where the complaint record sits against UHDR and SHDR and what an erasure reaches; and approval of the draft support instruction (§6).
  - **With:** the Quality Lead, Regulatory (counsel, under the RISK-03 engagement) and the Privacy Lead on Q3 and Q4; Clinical words step 6 of the instruction.
- [ ] **`OI-PRIV-85`**, the warranty registry's retention periods per market: [oi-priv-85-warranty-retention-periods.md](../oi-priv-85-warranty-retention-periods.md). *P1 to P3 answered 2026-12-08; counsel's questions not sent. §3a (S1 to S7, `OI-PRIV-102`, SHDR ownership and the erasure when a registration ends) added 2026-12-08, not sent.* Added 2026-12-08, after the snapshot.
  - **Asked of you:** ~~P1 to P3~~ (answered 2026-12-08: T1 and T2 in the US, EU/EEA, UK and Canada; the EU/EEA at once; privacy and consumer-law counsel); still owed: engaging that counsel and sending §3 to §5, then, once counsel answers, the market key (§7, recommends A wherever counsel accepts the longest period across a country).
  - **Others:** counsel (R1 to R6, K1 to K3).
- [x] **`OI-PRIV-89`**, the warranty owner role and login on a shared install: [oi-priv-89-owner-role-and-login.md](../oi-priv-89-owner-role-and-login.md). *ANSWERED 2026-12-09 by the user: Q1 with a change (a company's profile holds the owner role only, and its agents are never users through it), Q2 A, Q3 as drawn, Q4 A, Q5 A; recorded in `REQ-SW03-48`, `REQ-SHDR-10` (n) and `NP-APP-PRESENCE-001` §3. One reading of Q1 is offered back (brief §8).*
  - **Asked of you:** Q1, confirm a party is an individual profile and the owner role is held by one; Q2, where acceptance is recorded (the helmet's admin pairing and the install's role record); Q3, the offer, a decline, a hand-over within the install and giving the role up; Q4, the key that seals the owner's records; Q5, whether today's limit stands until then.
  - **With:** the App Lead (every question), Firmware (Q2), the cryptography reviewer (Q4) and the Privacy Lead (Q2, Q3).
- [x] **`OI-PRIV-104`**, the warranty registration API that registering and ending a registration call: [oi-priv-104-warranty-registration-api.md](../oi-priv-104-warranty-registration-api.md). *ANSWERED 2026-12-09 by the user: every recommendation accepted (Q1 P1, Q2 A with B, Q3 A, Q4 R-A and E-A, Q5 S-A); recorded in `NP-FW-EMMC-002` §A.4a, `REQ-SW03-23` (c) and `NP-INFRA-001` §3.3e. Left: building it (`OI-PRIV-103` (1), `OI-PRIV-108`, `OI-PRIV-109`), the Privacy Lead's sign-off on the token export (`OI-PRIV-109` (7)), and the warranty terms (`OI-PRIV-110`).* Added 2026-12-09, after the snapshot.
  - **Asked of you:** Q2, how an end proves the owner (an owner key in the warranty owner's store, with the email as recovery, is recommended; never the token, which is `OI-PRIV-33` Q3); Q3, re-registering without a factory reset (a new token on an admin-signed command is recommended); Q5, found while writing, whether the registry may export live tokens one way to the fleet ingest so an end stops every install's reports.
  - **With:** Software Engineering and the Privacy Lead, who own Q1 (the call and its path) and Q4 (the app offline) within your answers; Firmware for Q3's cost.
- [ ] **`OI-PRIV-106`**, the recall block's design (`REQ-WARR-10`): [oi-priv-106-recall-block-design.md](../oi-priv-106-recall-block-design.md). *PARTLY ANSWERED 2026-12-09 by the user (§14): the carrier (an app update the owner chooses to install), the block in the updated app only, what dealt with means, who certifies and where it is kept; a record to NeurOne once dealt with, never waited for; P2, P3 and P7 fell away. the helmet signs it with a per-helmet key certified at the factory. Open: P5, P8, P9.* Added 2026-12-09, after the snapshot.
  - **Asked of you:** ~~P1 to P4, P6, P7, Q6~~ (answered or fallen away 2026-12-09); still owed: P5 (what else the updated app refuses), P8 and P9 (the record's path, basis and form), from the original P1 to P9 (§11): the carrier, the recall-signing key, sticky recalls, enforcement in the hub's main processor and not the safety MCU, refusing only session start, a per-helmet key certified at the factory (reopens `OI-SIMFW-71` Q9 for this purpose), a fallback when NeurOne's service cannot be reached or has ended, no warranty token or consent gate on the record, and one record or two.
  - **With:** Regulatory (R1), Risk (R2), Firmware, Software and Manufacturing.
- [ ] **`OI-PRIV-110`**, when a helmet's warranty expires in the registry: [oi-priv-110-warranty-terms.md](../oi-priv-110-warranty-terms.md). *DRAFT, not sent; proposes no term. Narrowed 2026-12-10 by your `OI-SVC-01` rulings (A2, B1, C4); Q3′ and Q3″ answered 2026-12-10; the override's record raised as `OI-PRIV-111`.* Added 2026-12-09, after the snapshot.
  - **Asked of you:** Q2′, what keys the term in the registry now that one rule covers every configuration (a terms table with each figure's source and no `STANDARD` default, recommended); ~~Q3′~~ (answered 2026-12-10: the date is NeurOne's, from the sale, and the first registration is proved by the purchase transaction ID); ~~Q3″~~ (answered and clarified 2026-12-10: an ID on every helmet shipped to an end user, money or not, and resellers' reports; a match and the date only; the ID works once; an override only by a NeurOne or partner employee, recorded naming them; the ID on every receipt); Q4′, a module bought later; Q5′, whether a service contract moves the expiry date or sits beside it, and whether it covers Pro Entry. The period itself is `OI-SVC-01` A2's, not asked again. Also: send §10 to the `OI-PRIV-85` counsel in the same pass (recommended).
  - **With:** Product on Q4′; counsel on C1 to C7 (the market floors, sent once with `OI-SVC-01` A2, and whether warranty work may require registering).
- [x] **`OI-PRIV-111`**, the manual override of a warranty registration and its record: [oi-priv-111-override-record.md](../oi-priv-111-override-record.md). *ANSWERED 2026-12-10 by the principal (§11); written in `NP-FW-EMMC-002` §A.4a (7). Corrected the same day on Q1, Q2 and Q6 (§11d). Held: `OI-PRIV-112` (the owner key on an employee-entered registration; confirm the owner's own app route stays), `OI-PRIV-113` (card details, the typed justification) and `OI-PRIV-114` (kept until the owner ends it, against `REQ-WARR-05` and `-07`).* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1, the mechanism (an override code, recommended), who authorizes and what is checked; Q2, whether the employee sees the sale record's purchaser; Q3, a gift recipient with no receipt; Q5, whether a partner-directory staff ID names the employee.
  - **With:** the Privacy Lead (Q4 to Q6, the close condition) and the service owner (Q1, which tiers).
- [ ] **`OI-PWRSRC-15`**, the charger key: [oi-pwrsrc-15-charger-key.md](../oi-pwrsrc-15-charger-key.md). *DRAFT, ready to send.*
  - **Asked of you:** Q1 (D-12), should the charger policy of `CLAUDE.md` §2.2 change from "configuration" to a configuration floor plus a protocol-set choice; Q2 (D-6, with Safety), is the arbitration-in-hardware decision taken; Q3 (D-9), is the device-bound signed entitlement decided.
- [ ] **`OI-SIMFW-04`** (a), the twin's clock domains: [oi-simfw-04-clock-domains.md](../oi-simfw-04-clock-domains.md). *DRAFT, not sent.*
  - **Asked of you:** Q1 to Q5: how the hub's FreeRTOS tasks get virtual time, which offsets and spreads are the named scenarios and where their figures come from, whether jitter is modelled, how wall time relates to virtual time, and what a timing result may be evidence for.
  - **With:** the safety MCU owner (Q2), Quality (Q5), the bench and first-article owner (Q4, Q5).
- [ ] **`OI-SIMFW-21`** (1), the sleeve re-check trigger: [oi-simfw-21-sleeve-recheck-trigger.md](../oi-simfw-21-sleeve-recheck-trigger.md). *DRAFT, not sent; recommends option A.*
  - **Asked of you:** when the intranasal driver must re-read the sleeve authentication and contact: each drive command, each tick, on change, or never.
  - **With:** Firmware (hub drivers) and Risk.
- [ ] **`OI-SIMFW-34`**, trust in the charge monitor's inputs: [oi-simfw-34-charge-monitor-trust.md](../oi-simfw-34-charge-monitor-trust.md). *DRAFT, not sent; recommends option D.*
  - **Asked of you, jointly with the safety MCU owner:** is the hub trusted for the electrode area and phase the charge monitor uses (trusted and stated, monotonic checks at the MCU, bound to the signed hash, or both in turn)?
  - **With:** Risk.
- [ ] **`OI-SINK-10`**, the re-loft's thermal cost: [oi-sink-10-reloft-thermal.md](../oi-sink-10-reloft-thermal.md). *DRAFT, ready to send.*
  - **Asked of you:** accept the slightly worse scalp-side figure from the 3 mm re-loft, take the re-loft on the inner face only, or wait for `THERM-1b`.
  - **With:** Thermal and Mechanical Engineering.
- [ ] **`OI-SW02-01`**, the RPMB MAC in the bootloader: [oi-sw02-01-rpmb-mac-in-the-bootloader.md](../oi-sw02-01-rpmb-mac-in-the-bootloader.md). *DRAFT, not sent.*
  - **Asked of you:** HMAC-SHA256 in C on the existing SHA-256 as a recorded `CLAUDE.md` §22 exception (A), `no_std` Rust from `common/npps-core` (B), or the DCP hash engine (C). The device build refuses every image until it is decided; Firmware builds the answer.
- [ ] **`OI-UI-KMP-10`**, release and variant rules: [oi-ui-kmp-10-release-and-variant-rules.md](../oi-ui-kmp-10-release-and-variant-rules.md). *DRAFT, ready to send.*
  - **Asked of you:** must a protocol's `version` be `major.minor`; is a variant unique within a release or within a family; what happens to two entries of one release for one hardware version; what an import does with content the family already holds.
- [ ] **`OI-UPG-08`**, scoping the factory step: [oi-upg-08-factory-step-scoping.md](../oi-upg-08-factory-step-scoping.md). *DRAFT, ready to send.*
  - **Asked of you:** the seven decisions: key custody and the signing service, one key or a list, who keeps the released-versions list, how the board revision is read, every unit or a sample, a wrong-version unit's disposition, and whether the key may be replaced before a silicon run of the lock.
  - **With:** Manufacturing, Security, Safety (the safety firmware) and Quality (Q6 is Quality's to decide).

## Partly answered: what is left for you (9)

- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** confirm or correct the agent's DRAFT reading of what the twelve mask bits mean per eye, which you asked for.
  - **Others:** FW Hub and Software (Q1's addressees) on the twelve bits; Clinical with FW Hub on the rest of Q2; EE on Q3 (added 2026-11-29: the goggles' drive channels), then FW Hub and Software for its wire definition.
- [x] **`OI-FWHUB-40`**, the photic refusal's upper edge: [oi-fwhub-40-photic-zone-edges.md](../oi-fwhub-40-photic-zone-edges.md). *ANSWERED 2026-12-07 by the principal: B, the upper edge is 65 Hz; the lower edge (Q1) answered 2026-11-29 (1 Hz).*
  - **Left for you:** should the refusal reach 65 Hz rather than 60: keep 60 Hz (A), raise it to 65 Hz now (B), or keep 60 Hz until the 2005 review is read (C, recommended).
  - **With:** the risk owner (`NP-RM-001`) and a clinical reviewer.
- [ ] **`OI-PRIV-33`**, warranty token release: [oi-priv-33-warranty-token-release.md](../oi-priv-33-warranty-token-release.md). *PARTLY ANSWERED 2026-11-26; recommends A with B, and Q3 "never".*
  - **Left for you:** Q1, who the hub releases its warranty token to (options A to E); Q3, whether the registration API may ever take the token as a credential. Q2 is answered: your answer to `OI-PRIV-27` Q10 (2026-11-26) says the warranty owner is the `OI-SIMFW-71` Q8 admin pairing and that it also answers this question.
  - **With:** Firmware and Software, for the costs. The Privacy Lead only if you want a second reader.
- [ ] **`OI-PRIV-35`**, the UHDR key and Argon2id: [oi-priv-35-uhdr-xts-key-and-argon2id.md](../oi-priv-35-uhdr-xts-key-and-argon2id.md). *Q1 answered 2026-11-23; Q2 settled 2026-11-24 (option C).*
  - **Left for you:** confirm §2.5's reading that the two-stage Argon2id is not a weakening (your part of Q2), and Q5: should any number of failures ever erase the UHDR partition or lock it for good (recommended: never)?
  - **Others:** the cryptography reviewer (confirming Q2, Q3, Q4).
- [ ] **`OI-PRIV-47`**, the analytics read log's deployment: [oi-priv-47-read-log-deployment.md](../oi-priv-47-read-log-deployment.md). *PARTLY ANSWERED 2026-11-27 and 2026-11-29.*
  - **Left for you (or whoever you name to run the analytics stack):** for Q2, the account the read log's bucket lives in and who administers it (the file requires an account apart from the analytics host, with the Privacy Lead as its only administrator); Q1 (Amazon Cognito) and Q2 (AWS) stand as working assumptions to confirm before anything is deployed. The file also raises, unnumbered, whether the analytics store itself might move to ClickHouse Cloud (it recommends keeping it self-hosted).
- [ ] **`OI-SIMFW-05`** (a), the twin's temporary file: [oi-simfw-05-temporary-file.md](../oi-simfw-05-temporary-file.md). *Q1 and Q2 answered 2026-11-11; Q3 and Q4 in part.*
  - **Left for you:** N1 to N4 (what "session" means after your correction); the rest of Q3 (how the directory is picked safely for a local run, V1 to V7, D1, D4 to D6, S1, S2, S5, R0 to R6, C1 to C6); the rest of Q4; Q5.
  - **With:** Quality (Q5) and the bench and first-article owner (Q3, Q5).
- [ ] **`OI-SIMFW-05`** (b), the saved file: [oi-simfw-05-saved-file.md](../oi-simfw-05-saved-file.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** B, C, the rest of D, E, F, H to K, the second half of L, M1, confirming M2's reading, M3 to M7, and P1 to P8.
  - **With:** Quality (E).
- [ ] **`OI-UI-KMP-05`**, retiring the SwiftUI app: [oi-ui-kmp-05-swift-app-retirement-plan.md](../oi-ui-kmp-05-swift-app-retirement-plan.md). *PARTLY ANSWERED 2026-11-04.*
  - **Left for you:** question 5, whether the provisioning profile and App ID for `life.neurone.app` are in place with HealthKit off. Only the Apple Developer account shows it; it blocks a signed device build and TestFlight, not the deletion.
- [ ] **`OI-UI-KMP-11`**, cloud storage, build or adopt: [oi-ui-kmp-11-cloud-storage-build-or-adopt.md](../oi-ui-kmp-11-cloud-storage-build-or-adopt.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** Q3, what must be shown before a cloud route carries a migration, and who creates the test accounts and registrations (or a statement that they are deferred). The Google Drive test waits on it.

## Noted, not counted

- **`OI-PRIV-29`** ([oi-priv-29-active-user-tag-safety.md](../oi-priv-29-active-user-tag-safety.md)): you are addressed only if Safety's answer to Q1 reopens your per-user scope decision of 2026-09-22.
- **`OI-NVRAM-24`** (f) ([oi-nvram-24-pre-demonstration-counts.md](../oi-nvram-24-pre-demonstration-counts.md)): Firmware and the Privacy Lead answer it; it comes to you only if option B (keep the counts in the UHDR partition) is chosen.

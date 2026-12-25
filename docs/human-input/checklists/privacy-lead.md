# Checklist: the Privacy Lead

**Who:** the Privacy Lead. Three requests record the role as held by [the principal](../../GLOSSARY.md#the-principal) for now
(`oi-priv-05-analytics-relay.md`, `oi-priv-54-warranty-retention-and-erasure.md`, `oi-priv-86-injury-report-route.md`).

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (8)

- [ ] **`OI-NVRAM-24`** (f), working-environment counts before the demonstration: [oi-nvram-24-pre-demonstration-counts.md](../oi-nvram-24-pre-demonstration-counts.md). *DRAFT, not sent; recommends A if the answer to Q2 is no.*
  - **Asked of you:** with Firmware, Q1: where the band totals counted before the worn and not-worn demonstration passes may be kept (nowhere, as built; the [User Health Data Record](../../GLOSSARY.md#uhdr) (UHDR) partition, moved to Config once it passes, which then goes to the principal; or a new store tied to no person); Q2: will any helmet reach a customer before the demonstration passes?
- [x] **`OI-PRIV-80`** (2), whether deleting a person's [EEG](../../GLOSSARY.md#eeg) recordings also deletes them from the backup the app keeps: [oi-priv-80-deletion-and-backups.md](../oi-priv-80-deletion-and-backups.md). *ANSWERED 2026-12-11 by the principal: B, every folder backup the app can open; counsel's [BIPA](../../GLOSSARY.md#bipa) view, still asked, did not hold it up.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** with the principal (lead), the option, and what the published retention policy (`NP-PRIV-NOTICE-001` §10) and the release say deleting reaches under it.
- [x] **`OI-PRIV-64`** (a) and (b), a commit made while the research record is unreadable, and what is kept after a decision: [oi-priv-64-quarantined-commit-and-retention.md](../oi-priv-64-quarantined-commit-and-retention.md). *ANSWERED 2026-12-11 by the principal: Q1 A, not a stop (as built); Q2 agreed, "held" read as while the grant's record is kept, active or revoked.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** with the principal (lead), Q1 ("saying stop") and Q2 (the reduced invitation and the expansion kept with its grant's record).
- [ ] **`OI-CONSENT-07`** (Q4), whether per-zone [PBM](../../GLOSSARY.md#pbm) dose logs and sequences of session times may leave in an extract: [oi-consent-07-study-signing-key-and-extract-elements.md](../oi-consent-07-study-signing-key-and-extract-elements.md). *DRAFT, not sent; recommends Q4 B.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** with the principal (lead), Q4 (finding M7), as the privacy adviser the [open item](../../GLOSSARY.md#open-item) names, unless another is named.
- [x] **`OI-BACKUP-02`**, Android backup folders that show when each backup ran: [oi-backup-02-android-folder-file-times.md](../oi-backup-02-android-folder-file-times.md). *ANSWERED 2026-12-11 by the principal: A, the times accepted and the backup screen says so.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** with the principal (lead), whether a folder chosen through Android's folder dialog may show when each backup file was written, if the backup screen says so.
- [x] **`OI-EDF-01`**, what the iOS Documents folder shows, and sealing the recordings the app keeps: [oi-edf-01-ios-documents-and-recordings-at-rest.md](../oi-edf-01-ios-documents-and-recordings-at-rest.md). *ANSWERED 2026-12-11 by the principal ("ok", read as the recommendation): Q1 A, Q2 A, Q3 A.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** with the principal (lead), Q1 (what Documents holds) and Q2 (sealing the recordings at rest).
- [ ] **`OI-PRIV-115`**, [k-anonymity](../../GLOSSARY.md#k-anonymity) counts a device's records, not people: [oi-priv-115-k-counts-records-not-people.md](../oi-priv-115-k-counts-records-not-people.md). *DRAFT, not sent; recommends Q1 A, Q2 A.* Added 2026-12-11, after the snapshot.
  - **Asked of you:** with the principal (who rules), Q1 (what k≥10 promises) and Q2 (who counts people), and how the guarantee is shown to hold.
- [ ] **`OI-PRIV-102`**, what each market's law leaves a [warranty owner](../../GLOSSARY.md#warranty-owner) once [SHDR](../../GLOSSARY.md#shdr) sent for [predictive maintenance](../../GLOSSARY.md#predictive-maintenance) is [NeurOne](../../GLOSSARY.md#neurone)'s, and whether that SHDR is personal data for NeurOne while it cannot be matched to the owner (revised 2026-12-24 for `OI-PRIV-82` Q10 A and Q11 B): [oi-priv-85-warranty-retention-periods.md](../oi-priv-85-warranty-retention-periods.md) §3a. *DRAFT, not sent; goes to privacy and consumer-law counsel with `OI-PRIV-85`.* Added 2026-12-08, after the snapshot.
- [ ] **`OI-PRIV-82`**, fleet (SHDR) fields now that a record is linked to a named warranty owner: [oi-priv-82-shdr-fields-linked-to-named-owner.md](../oi-priv-82-shdr-fields-linked-to-named-owner.md). *PARTLY ANSWERED 2026-12-24 by the user: Q10 A (no standing fleet-registry link; a commitment opened only at a claim) and Q11 B (the fleet keys on an unprinted helmet ID); carried out under `OI-PRIV-118`. Q1 to Q9 DRAFT, not sent; revised 2026-12-25 for that ruling and ready to send, with Q1 D (the user's reading: a field fails only if tied unequivocally to one person) and Q4a (what reaches the fleet before the buckets are chosen from data) added, neither ruled.*
  - **Asked of you:** with the principal, Q1 to Q8 and the field-by-field table (§5).
  - **With:** the principal (lead); Quality or Regulatory for Q9.
- [x] **`OI-PRIV-105`**, how the fleet knows one helmet across [warranty tokens](../../GLOSSARY.md#warranty-token): [oi-priv-105-fleet-helmet-link.md](../oi-priv-105-fleet-helmet-link.md). *ANSWERED 2026-12-09 by the principal: Q1 A, the helmet reports its serial number; Q2 moot; Q3 to Q5 as recommended (GitHub #1345).* Added 2026-12-09, after the snapshot.
  - **Asked of you:** with the principal, Q3 (a link only on a record signed with the helmet's key), Q4 (`OI-EMMC2-08` narrowed once resale is linked by design) and Q5 (a new owner sees only the advice computed from earlier eras).
  - **With:** the principal (lead); Firmware on the costs.
- [x] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *PARTLY ANSWERED 2026-12-08 by the user: A for Q1 to Q5, as recommended. Left for others: Clinical's and Regulatory's reading of Q5's wording, and the cryptography reviewer's check of Q1 (`OI-EMMC2-02`).*
  - **Asked of you:** with the principal, Q2 (who may see the guest list) and Q4 (unclaimed guest logs at a factory reset and in the owner's backup).
  - **With:** the principal (lead); Firmware and the cryptography reviewer (Q1, Q3); Clinical and Regulatory (Q5).
- [x] **`OI-PRIV-86`**, an injury or symptom reported in a warranty claim: [oi-priv-86-injury-report-route.md](../oi-priv-86-injury-report-route.md). *ANSWERED 2026-12-09 by the principal: every recommendation accepted (Q1 A, Q2 B, every warranty claim opening a complaint record, Q3 A with B and D, Q4 B); recorded in `NP-PMS-001` §3.2, §3.3 and `REQ-WARR-11`. Clinical's step-6 wording is `OI-PMS-07`; counsel's answers are `OI-PMS-06`.*
  - **Asked of you (consulted):** Q3, what keeps an injury or symptom report out of the warranty claim's notes, and Q4, where the complaint record sits against UHDR and SHDR and what an erasure reaches.
  - **Lead:** the principal.
- [x] **`OI-PRIV-89`**, the warranty owner role and login on a shared install: [oi-priv-89-owner-role-and-login.md](../oi-priv-89-owner-role-and-login.md). *ANSWERED 2026-12-09 by the user: Q1 with a change (a company's profile holds the owner role only, and its agents are never users through it), Q2 A, Q3 as drawn, Q4 A, Q5 A; recorded in `REQ-SW03-48`, `REQ-SHDR-10` (n) and `NP-APP-PRESENCE-001` §3. One reading of Q1 is offered back (brief §8).*
  - **Asked of you:** with the principal (lead), Q2 (the install's role record, read before any login, shows which random profile id holds the role for which salted helmet hash) and Q3 (a hand-over carries every owner decision; giving the role up forgets them).
- [x] **`OI-PRIV-104`**, the [warranty registration](../../GLOSSARY.md#warranty-registration) [API](../../GLOSSARY.md#api) that registering and ending a registration call: [oi-priv-104-warranty-registration-api.md](../oi-priv-104-warranty-registration-api.md). *ANSWERED 2026-12-09 by the user: every recommendation accepted (Q1 P1, Q2 A with B, Q3 A, Q4 R-A and E-A, Q5 S-A); recorded in `NP-FW-EMMC-002` §A.4a, `REQ-SW03-23` (c) and `NP-INFRA-001` §3.3e. Left: building it (`OI-PRIV-103` (1), `OI-PRIV-108`, `OI-PRIV-109`), the Privacy Lead's sign-off on the token export (`OI-PRIV-109` (7)), and the warranty terms (`OI-PRIV-110`).* Added 2026-12-09, after the snapshot.
  - **Asked of you:** with Software Engineering, Q1 (what the registration sends and the edge's no-log rule) and Q4 (what the app keeps while the registry is unreachable); Q5's one-way token export between the registry and fleet projects needs your sign-off under `NP-FW-EMMC-002` §A.5 as reworded.
  - **With:** the principal (lead on Q2, Q3, Q5).
- [x] **`OI-PRIV-111`**, the manual override of a warranty registration and its record: [oi-priv-111-override-record.md](../oi-priv-111-override-record.md). *ANSWERED 2026-12-10 by the principal (§11); written in `NP-FW-EMMC-002` §A.4a (7). Corrected the same day on Q1, Q2 and Q6 (§11d). Held: `OI-PRIV-112` (the owner key on an employee-entered registration; confirm the owner's own app route stays), `OI-PRIV-113` (card details, the typed justification) and `OI-PRIV-114` (kept until the owner ends it, against `REQ-WARR-05` and `-07`).* Added 2026-12-10, after the snapshot.
  - **Asked of you:** sign-off on Q4 (where the record lives: its own registry table, recommended), Q5 (its fields) and Q6 (retention and readers), which closes the item.
  - **Lead:** the principal.
- [ ] **`OI-FWHUB-43`**, pairing and uploads over Wi-Fi: [oi-fwhub-43-wifi-pairing-and-uploads.md](../oi-fwhub-43-wifi-pairing-and-uploads.md). *DRAFT, not sent (GitHub #1406).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** Q2, what the hub may announce on a network, and Q3, where a network's name and password are kept, since they can locate a person (`CLAUDE.md` §5.1's test).
  - **Lead:** the principal.
- [ ] **`OI-ACC-05`**, measuring mesh fouling in the audio cup: [oi-acc-05-mesh-fouling-measurement.md](../oi-acc-05-mesh-fouling-measurement.md). *DRAFT, not sent; no recommendation until the bench answers exist (GitHub #1411).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** Q4, whether a reading from the in-cup microphone, which includes the wearer's ear canal, is UHDR, with only a derived pass or fail eligible for SHDR.
  - **Lead:** Hardware (Q1 to Q3).
- [ ] **`OI-ACC-12`** (Q-PRIV-1), who may hold the vibrotactile pad study's participant data, and what NeurOne receives: [oi-acc-12-study-data-holder.md](../oi-acc-12-study-data-holder.md). *SENT 2026-12-20 to the Privacy Lead on GitHub #31; the Privacy Lead is not named yet. Recommends Q1 A, Q2 A, Q3 B, Q4 A.* Added 2026-12-20, after the snapshot.
  - **Asked of you:** with the principal (who rules), Q1 to Q4: whether `CLAUDE.md` §5.1's "anonymized aggregate only" binds the study site's own investigators, whether no NeurOne person may see participant data in any role, what NeurOne receives about an adverse event, and whether the eye video is kept after scoring.
  - **With:** Clinical (Q2, Q3: the site, the monitor, the cost) and Regulatory (Q3, Q4: Q-R1) consulted.

## Partly answered: what is left for you (1)

- [ ] **`OI-PRIV-09`**, backup metadata: [oi-priv-09-backup-metadata.md](../oi-priv-09-backup-metadata.md). *PARTLY ANSWERED 2026-12-11: Q8 answered by the `OI-PRIV-80` (2) ruling (B); Q1 to Q7 DRAFT, ready to send; leans to "no" on Q3.*
  - **Left for you:** with the principal (lead), Q1 to Q7, what the backup location can still learn (padding, object names, the claim and confirmation, the clear header, and the two follow-ons from the epoch).

## Noted, not counted

- **`OI-PRIV-33`** ([oi-priv-33-warranty-token-release.md](../oi-priv-33-warranty-token-release.md)): the Privacy Lead is named only as a second reader, if the principal wants one.
- **`OI-PRIV-47`** ([oi-priv-47-read-log-deployment.md](../oi-priv-47-read-log-deployment.md)): the read log's bucket must have the Privacy Lead as its only administrator; the open part of Q2 (which account, who administers it) is the principal's.
- **`OI-SVC-08`** ([oi-svc-08-partner-safety-report.md](../oi-svc-08-partner-safety-report.md)): you are consulted on Q4, which counsel and the principal answer.

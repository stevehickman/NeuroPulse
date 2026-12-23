# Checklist: Software

**Who:** Software Engineering (the shared core and the apps), including the App Lead where a request names one. No name
is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (4)

- [ ] **`OI-FWHUB-35`** (which limit), saying which limit a refused protocol exceeded: [oi-fwhub-35-which-limit-frame.md](../oi-fwhub-35-which-limit-frame.md). *DRAFT, not sent.*
  - **Asked of you:** with [the principal](../../GLOSSARY.md#the-principal) (lead) and FW Hub, Part 1 (how a refused upload says which limit) and Part 2 (what a protocol language with no embedded limits would mean).
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. **Software Engineering (lead).**
  - **Asked of you:** the option: A (one shared-core function over the compiled descriptor, module designs as versioned data), B (port the uncalled TypeScript check into the Kotlin core) or C (leave it to the hub's run-time refusal); (a) the authority for module designs, versioned in the hardware profile; (b) where the fit check lives; (c) the shortfall list before upload, and whether a partly covered protocol is usable or not loadable (amending `REQ-NPPS-19` or `SWR-TC-05`); (d) the app advises and the hub's placement check decides, and whether the hub also refuses at load; (e) fitted modules only.
  - **With:** Hardware Engineering on (a) and (e); Safety on (f); Firmware consulted on (a) and (d).
- [x] **`OI-PRIV-59`**, one install, several wearers: [oi-priv-59-one-install-several-wearers.md](../oi-priv-59-one-install-several-wearers.md). *ANSWERED 2026-12-09 by the user: Q1 and Q2 confirmed, Q3 A, Q4 A, Q5 A, Q6 as drawn. Left for the cryptography reviewer: the wraps' constructions (`OI-EMMC2-02`).* **The App Lead.**
  - **Asked of you:** with the principal (lead), Q1 to Q6: confirm several people per install, each sealed under their own key; today's state on upgrade; identifying each person at the gate; moving a person's data without them; which state is per person.
- [x] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *PARTLY ANSWERED 2026-12-08 by the user: A for Q1 to Q5, as recommended. Left for others: Clinical's and Regulatory's reading of Q5's wording, and the cryptography reviewer's check of Q1 (`OI-EMMC2-02`).*
  - **Asked of you:** the App Lead, with the principal, Q2 (the guest list served only to an app with a profile open) and Q5 (where the statement appears); `OI-PRIV-59` decides how much Q2 protects.
  - **Others:** the principal (lead); Firmware and the cryptography reviewer (Q1, Q3); the Privacy Lead (Q4); Clinical and Regulatory (Q5).
- [x] **`OI-PRIV-89`**, the [warranty owner](../../GLOSSARY.md#warranty-owner) role and login on a shared install: [oi-priv-89-owner-role-and-login.md](../oi-priv-89-owner-role-and-login.md). *ANSWERED 2026-12-09 by the user: Q1 with a change (a company's profile holds the owner role only, and its agents are never users through it), Q2 A, Q3 as drawn, Q4 A, Q5 A; recorded in `REQ-SW03-48`, `REQ-SHDR-10` (n) and `NP-APP-PRESENCE-001` §3. One reading of Q1 is offered back (brief §8).*
  - **Asked of you:** the App Lead, with the principal (lead), Q1 to Q5: profiles as parties, the role record and the offer, a hand-over, the owner key and its wraps, and the interim limit.
- [x] **`OI-PRIV-104`**, the [warranty registration](../../GLOSSARY.md#warranty-registration) [API](../../GLOSSARY.md#api) that registering and ending a registration call: [oi-priv-104-warranty-registration-api.md](../oi-priv-104-warranty-registration-api.md). *ANSWERED 2026-12-09 by the user: every recommendation accepted (Q1 P1, Q2 A with B, Q3 A, Q4 R-A and E-A, Q5 S-A); recorded in `NP-FW-EMMC-002` §A.4a, `REQ-SW03-23` (c) and `NP-INFRA-001` §3.3e. Left: building it (`OI-PRIV-103` (1), `OI-PRIV-108`, `OI-PRIV-109`), the Privacy Lead's sign-off on the token export (`OI-PRIV-109` (7)), and the warranty terms (`OI-PRIV-110`).* Added 2026-12-09, after the snapshot.
  - **Asked of you:** own Q1 (the registration call, its service and path) and Q4 (the app while the registry is unreachable) within the principal's answers to Q2, Q3 and Q5, then write the API into a controlled document so `OI-PRIV-103` (1) can be built.
  - **With:** the principal (lead on Q2, Q3, Q5), the Privacy Lead, and Firmware for Q3 option A's cost.
- [x] **`OI-PRIV-80`** (2), whether deleting a person's [EEG](../../GLOSSARY.md#eeg) recordings also deletes them from the backup the app keeps: [oi-priv-80-deletion-and-backups.md](../oi-priv-80-deletion-and-backups.md). *ANSWERED 2026-12-11 by the principal: B, every folder backup the app can open; counsel's [BIPA](../../GLOSSARY.md#bipa) view, still asked, did not hold it up.* Added 2026-12-10, after the snapshot. **The App Lead.**
  - **Asked of you:** with the principal (lead), confirm what is built: the backup's index never drops a recording, and a restore puts a deleted one back (brief §2.2).
- [x] **`OI-PRIV-64`** (a) and (b), a commit made while the research record is unreadable, and what is kept after a decision: [oi-priv-64-quarantined-commit-and-retention.md](../oi-priv-64-quarantined-commit-and-retention.md). *ANSWERED 2026-12-11 by the principal: Q1 A, not a stop (as built); Q2 agreed, "held" read as while the grant's record is kept, active or revoked.* Added 2026-12-10, after the snapshot. **The App Lead.**
  - **Asked of you:** with the principal (lead), confirm what is built (brief §2), and what Q1 B would cost the consent record and the migration merge.
- [ ] **`OI-CONSENT-07`** (Q1 to Q3), the study-review signing key: [oi-consent-07-study-signing-key-and-extract-elements.md](../oi-consent-07-study-signing-key-and-extract-elements.md). *DRAFT, not sent; recommends Q1 A, Q2 A, Q3 A.* Added 2026-12-10, after the snapshot. **The App Lead.**
  - **Asked of you:** with the principal (lead) and Security, Q1 to Q3: who holds the key, how it is changed, and where the build takes the pinned key from (`NP-SW-PORTAL-API-001` §7 names you and Security as its owners).
- [x] **`OI-BACKUP-02`**, Android backup folders that show when each backup ran: [oi-backup-02-android-folder-file-times.md](../oi-backup-02-android-folder-file-times.md). *ANSWERED 2026-12-11 by the principal: A, the times accepted and the backup screen says so.* Added 2026-12-10, after the snapshot. **The item's owner.**
  - **Asked of you:** with the principal (lead), the option, and the cost of B to the automatic backup on Android.
- [x] **`OI-EDF-01`**, what the iOS Documents folder shows, and sealing the recordings the app keeps: [oi-edf-01-ios-documents-and-recordings-at-rest.md](../oi-edf-01-ios-documents-and-recordings-at-rest.md). *ANSWERED 2026-12-11 by the principal ("ok", read as the recommendation): Q1 A, Q2 A, Q3 A.* Added 2026-12-10, after the snapshot. **The App Lead.**
  - **Asked of you:** with the principal (lead), Q1 to Q3, on the iOS host and the shared core.
- [ ] **`OI-HWPROF-01`** (3), where the vibrotactile figures live: [oi-hwprof-01-vibrotactile-profile.md](../oi-hwprof-01-vibrotactile-profile.md). *DRAFT, not sent; recommends A (GitHub #1409).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** with Firmware and Systems, the helmet profile (A, recommended), an accessory profile keyed to the pad (B), or `constants.json` until `OI-ACC-11` (C).

## Partly answered: what is left for you (2)

- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** with FW Hub, the meaning of the twelve mask bits per eye (the rest of Q1; the agent's DRAFT reading is in the file), and, once EE has answered Q3 (the goggles' drive channels), its wire definition.
- [ ] **`OI-PRIV-33`**, [warranty token](../../GLOSSARY.md#warranty-token) release: [oi-priv-33-warranty-token-release.md](../oi-priv-33-warranty-token-release.md). *PARTLY ANSWERED 2026-11-26 (Q2).*
  - **Left for you:** with Firmware, the costs of the options for Q1, for the principal's ruling.

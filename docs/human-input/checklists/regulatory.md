# Checklist: Regulatory

**Who:** the regulatory lead or reviewer, and counsel (regulatory or legal) where a request asks for counsel. No name is
assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (15)

- [ ] **`OI-CHARGE-06`**, the DC [charge ceiling](../../GLOSSARY.md#charge-ceiling): [oi-charge-06-dc-charge-ceiling.md](../oi-charge-06-dc-charge-ceiling.md). *SENT 2026-12-08 (GitHub #386); the reviewer is not named yet.*
  - **Asked of you (lead):** Q1, is 150 mC/cm² per session acceptable as a [T1](../../GLOSSARY.md#t1) wellness ceiling for [tDCS](../../GLOSSARY.md#tdcs); Q2, does it apply to [T2](../../GLOSSARY.md#t2) [HD-tDCS](../../GLOSSARY.md#hd-tdcs); Q3, should a current-density criterion sit beside it; Q4, how this relates to [IEC 60601-2-10](../../GLOSSARY.md#iec-60601-2-10) and VE-11.
  - **With:** a clinical reviewer on Q2.
- [ ] **`OI-CVNS-16`**, which side of the neck a [cervical VNS](../../GLOSSARY.md#tcvns) block stimulates: [oi-cvns-16-cervical-side.md](../oi-cvns-16-cervical-side.md). *DRAFT, not sent; recommends Q2 A and Q3 A on the engineering side (GitHub #1599).* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1 with Clinical: which sides keep the [510(k)](../../GLOSSARY.md#510k) argument (`NP-REG-CVNS-001` §3.2 and Q2), and (d) which side or sides the predicate's labelling names. Q3 with Clinical: does writing the right side alone stay as the interim, on condition that no T2 unit ships first?
  - **Lead:** Clinical, with Firmware.
- [ ] **`OI-HLIM-18`**, Rossi 2009's [TMS](../../GLOSSARY.md#tms) train tables: [oi-hlim-18-rossi-tms-train-tables.md](../oi-hlim-18-rossi-tms-train-tables.md). *DRAFT, not sent; recommends no option.* Added 2026-12-10, after the snapshot.
  - **Asked of you (with Clinical and Safety):** Q1, are Tables 4 and 5 the train control that `OI-TMS-03` must name before T2 release and the 510(k), and in which form: a refusal before signing (A), an acknowledgement (B), a warning (C), or not adopted with the reason (D)?
  - **With:** Clinical, who leads Q2 and Q3; Safety on Q1; [the principal](../../GLOSSARY.md#the-principal) rules.
- [ ] **`OI-IFU-07`**, T1 contraindications: [oi-ifu-07-t1-contraindications.md](../oi-ifu-07-t1-contraindications.md). *DRAFT, ready to send.*
  - **Asked of you:** Q4, is the instruction a contraindication list, a warning, or both?
  - **Others:** Clinical (Q1, Q2, Q3 with Risk, Q5).
- [ ] **`OI-IFU-09`**, body-contact cleaning: [oi-ifu-09-body-contact-cleaning.md](../oi-ifu-09-body-contact-cleaning.md). *DRAFT, ready to send; leans to option B on Q1.*
  - **Asked of you:** Q1 with the principal (a single-person device, reprocessed between uses?); Q2, which disinfection levels for which parts if shared use is allowed; Q4, the cervical gel pad's reuse by one person.
  - **Others:** Risk (Q3, the nasal probe).
- [ ] **`OI-NPPS-IRLT-01`** (2), whether the RISK-03 opinion must also cover retinal [PBM](../../GLOSSARY.md#pbm): [oi-npps-irlt-01-retinal-pbm-opinion-scope.md](../oi-npps-irlt-01-retinal-pbm-opinion-scope.md). *DRAFT, not sent.* Added 2026-12-10, after the snapshot.
  - **Asked of you (lead):** Q1, must `NP-REG-PBM1064-001` Q13 also cover retinal PBM, and does retinal PBM run meanwhile (A to D)? Best answered before the `OI-RISK2-04` engagement is sent, to save a second round.
  - **With:** Safety (Q1, Q2); Clinical consulted.
- [ ] **`OI-PRIV-82`**, fleet ([SHDR](../../GLOSSARY.md#shdr)) fields now that a record is linked to a named [warranty owner](../../GLOSSARY.md#warranty-owner): [oi-priv-82-shdr-fields-linked-to-named-owner.md](../oi-priv-82-shdr-fields-linked-to-named-owner.md). *PARTLY ANSWERED 2026-12-24 by the user: Q10 A and Q11 B; carried out under `OI-PRIV-118`. Every question ruled by the user 2026-12-25, Q9 as A. Yours is Q9's confirmation, DRAFT, not sent: confirm that a recall or field safety notice stays outside the `support_contact_ok` opt-in, which now governs only contact [NeurOne](../../GLOSSARY.md#neurone) starts.*
  - **Asked of you:** Q9 only, with Quality: is a recall or [field safety corrective action](../../GLOSSARY.md#fsca) outside the warranty owner's contact opt-in (`support_contact_ok`)?
  - **Others:** the principal and the Privacy Lead (Q1 to Q8).
- [ ] **`OI-PRIV-86`**, an injury or symptom reported in a warranty claim: [oi-priv-86-injury-report-route.md](../oi-priv-86-injury-report-route.md). *Q1 to Q4 answered 2026-12-09 by the principal; your answers are still owed, now `OI-PMS-06` (`NP-PMS-001` §3.2, §3.3): per market and tier, whether a law keeps complaint records and for how long, the [GDPR](../../GLOSSARY.md#gdpr) basis and Art. 17(3) reading, and [CPSA](../../GLOSSARY.md#cpsa) §15(b) for T1. The markets are now the US, the EU/EEA, the UK and Canada.* **Counsel, under the RISK-03 engagement** (the Regulatory Lead post is unfilled).
  - **Asked of you:** an answer on each row of §2 marked *Regulatory to confirm*, per market (T1 and T2, US and EU), and the complaint record's retention period under Q4, with its source. The file's regulatory readings are an engineering reading, not legal advice.
  - **Lead:** the principal, with the Quality Lead.

- [ ] **`OI-PRIV-85`**, the warranty registry's retention periods per market: [oi-priv-85-warranty-retention-periods.md](../oi-priv-85-warranty-retention-periods.md). *DRAFT, not sent; the principal's P1 to P3 answered 2026-12-08. §3a (S1 to S7, `OI-PRIV-102`, SHDR ownership and whether it is personal data for [NeurOne](../../GLOSSARY.md#neurone)) added 2026-12-08, revised 2026-12-24 for `OI-PRIV-82` Q10 A and Q11 B, not sent.* Added 2026-12-08, after the snapshot. **Privacy and consumer-law counsel** (P3), not the RISK-03 engagement; not yet named.
  - **Asked of you (counsel):** for the US, the EU/EEA (all member states at once), the UK and Canada, both tiers, R1 the registration period past warranty expiry, R2 the note period past a claim's resolution, R3 any recall or safety-notice duty that sets a floor, R4 to R6 (per tier, the notice, legal hold), and K1 to K3 (the market unit and which market a registration belongs to); each figure with its source, in the form of §6.
  - **Lead:** the principal.

- [ ] **`OI-PRIV-106`**, the recall block's design (`REQ-WARR-10`): [oi-priv-106-recall-block-design.md](../oi-priv-106-recall-block-design.md). *PARTLY ANSWERED 2026-12-09 by the user (§14); your R1 is still open.* Added 2026-12-09, after the snapshot.
  - **Asked of you:** R1 (§10): whether a serial, a month and counts per reporting date meet a recall's effectiveness check and status reports in each market, whether a notified count is needed (it decides P9, one record or two), and whether 21 [CFR](../../GLOSSARY.md#cfr) Parts 7 and 806 reach T1.

- [ ] **`OI-PRIV-110`**, when a helmet's warranty expires in the registry: [oi-priv-110-warranty-terms.md](../oi-priv-110-warranty-terms.md). *PARTLY ANSWERED 2026-12-10 (Q3′ and Q3″); counsel's questions are DRAFT, not sent.* Added 2026-12-09, after the snapshot. **Privacy and consumer-law counsel** (the `OI-PRIV-85` engagement, same pass recommended), not the RISK-03 engagement; not yet named.
  - **Asked of you (counsel):** for the US, the EU/EEA, the UK and Canada, both tiers: C1 any minimum length for a manufacturer's warranty (the same floor `OI-SVC-01` A2 asks for: answer once); C2 the seller's duties if [NeurOne](../../GLOSSARY.md#neurone) sells directly; C3 whether warranty work may require registering, which now means sending reports; C4 the US implied-warranty duration; C5 T2 sold to clinics; C6 a module bought later; C7 what the warranty statement must say.
  - **Lead:** the principal.

- [ ] **`OI-PRIV-99`**, NeurOne's [HIPAA](../../GLOSSARY.md#hipaa) role when the T2 cloud holds only ciphertext: [oi-priv-99-baa-role-ciphertext-cloud.md](../oi-priv-99-baa-role-ciphertext-cloud.md). *DRAFT, not sent; recommends A on Q1.* Added 2026-12-08, after the snapshot.
  - **Asked of you (counsel):** Q1, the clinic as covered entity and NeurOne its no-view business associate (A), a conduit (B) or something else (C); Q2, is the sealed data secured [PHI](../../GLOSSARY.md#phi); Q3, is the queue metadata PHI, and the audit log's retention; Q4, what `NP-LEGAL-BAA-001` §3.5 to §3.7 should say for a business associate with no key.
  - **With:** the principal.

- [ ] **`OI-REGSTRAT-01`, `OI-REGSTRAT-02`, `OI-UPG-02`**, device status and class per market: [oi-regstrat-01-02-device-status-and-class.md](../oi-regstrat-01-02-device-status-and-class.md). *DRAFT, not sent; the principal's F1 to F3 come first (GitHub #1597, #1598).* Added 2026-12-10, after the snapshot. **Regulatory counsel**, under the RISK-03 engagement if the principal chooses F1 A; not yet named.
  - **Asked of you (counsel):** D1 to D4, whether T1 is a device in the EU/EEA with Northern Ireland, Great Britain and Canada, and which modalities bring it in; M1 to M4, T2's class per modality and for the system (two tables to fill in); E1 to E4, the bodies, the representatives, CE recognition or [UKCA](../../GLOSSARY.md#ukca), and the labelling languages; UPG-Q1, UPG-Q2 (the A13 clip by name), UPG-Q6 and UPG-Q7.
  - **Lead:** the principal (F1 to F3 first), with the CEO on `OI-UPG-02`. The Regulatory Lead (post unfilled) records the answers.
- [ ] **`OI-FWHUB-44`**, a wired network path through a [USB-C](../../GLOSSARY.md#usb-c) Ethernet adapter: [oi-fwhub-44-usb-ethernet-path.md](../oi-fwhub-44-usb-ethernet-path.md). *DRAFT, not sent; recommends Q5 A (GitHub #1407).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** with EE, the isolation point of Q4: a cable joins a worn device with conductive applied parts to a building's network, and Ethernet's isolation is specified by [IEEE 802.3](../../GLOSSARY.md#ieee-8023), not [IEC 60601-1](../../GLOSSARY.md#iec-60601-1).
  - **Lead:** EE and Firmware; the principal (Q5).
- [x] **`OI-SVC-09`**, the issue checklist for the three draft service procedures: [oi-svc-09-issue-checklist.md](../oi-svc-09-issue-checklist.md). *ANSWERED 2026-12-24 by the principal: the recommendations accepted, with three amendments (section 6; GitHub #1326). The item stays open and no procedure is issued.* Added 2026-12-11, after the snapshot.
  - **Asked of you (Legal and Regulatory):** the rows of §2 and §3 that name you.
  - **Lead:** the principal (service owner).
- [ ] **`OI-ACC-12`** (Q-R1), what regulatory regime the vibrotactile pad tolerability study runs under: [oi-acc-12-study-regulatory-status.md](../oi-acc-12-study-regulatory-status.md). *SENT 2026-12-20 to Regulatory on GitHub #31; the reviewer is not named yet. Recommends Q1 A, Q2 B.* Added 2026-12-20, after the snapshot.
  - **Asked of you:** Q1, whether the study is a US device investigation (with a non-significant-risk determination, recommended), not one, or significant risk; Q2, [ISO](../../GLOSSARY.md#iso) 14155 conformance or its structure only; Q3, which countries the site may be in and what each needs; Q4 to Q6, adverse-event reporting and what the manufacturer must receive, source-data monitoring and keeping the eye video, and public registration. Each with its source, per jurisdiction.
  - **With:** counsel where a legal reading is needed; Clinical on Q3 and the cost. Q4 and Q5 decide the privacy request's Q2 to Q4 (`oi-acc-12-study-data-holder.md`).

## Partly answered: what is left for you (7)

- [ ] **`OI-REGSTRAT-07`**, whether [FDA](../../GLOSSARY.md#fda)'s wellness policy covers Home's electrical stimulation: [oi-regstrat-07-us-wellness-electrical-stimulation.md](../oi-regstrat-07-us-wellness-electrical-stimulation.md). *The principal answered F1 A and F2 A 2027-01-01 (GitHub #1650); W1 to W5 DRAFT, not sent.* Added 2027-01-01, after the snapshot. **Regulatory counsel**, under the RISK-03 engagement, ahead of the rest of it; not yet named.
  - **Left for you (counsel):** W1 to W5: whether the policy covers each electrical modality (a table to fill in), which claims are allowed, the US route if it is not covered, what NeurOne may say, sell or place in studies until then, and whether to ask FDA.
  - **Lead:** the CEO commissions the engagement (`OI-RISK2-04`). The Regulatory Lead (post unfilled) records the answers.
- [ ] **`OI-HLIM-02`**, health or hardware limit: [oi-hlim-02-health-or-hardware-limit.md](../oi-hlim-02-health-or-hardware-limit.md). *Filled 2026-11-13 by the principal's direction, not by a reviewer. SENT 2026-12-08 to Clinical, with Risk and Regulatory (GitHub #563); the reviewers are not named yet.*
  - **Left for you:** with Clinical (lead) and Risk, confirm or correct the classes in Tables A and B and question Q-C.
- [ ] **`OI-PRIV-27`** ([BIPA](../../GLOSSARY.md#bipa) text), the biometric release's erasure wording: [oi-priv-27-bipa-release-wording.md](../oi-priv-27-bipa-release-wording.md). *DRAFT, not sent to counsel; the principal answered Q1 to Q4 on 2026-12-04 (§9).*
  - **Left for you (counsel):** review Draft 2b, the long release restored in Draft 1b's form, and Draft 3, the published policy the principal approved subject to your review (§9.2), with the two caveats of §6 that still apply; and decide Q4: does the policy need a BIPA 15(a) retention schedule? Nothing ships until counsel answers.
- [ ] **`OI-PRIV-27`** (f), the factory reset's [eMMC](../../GLOSSARY.md#emmc) SANITIZE as the approved Purge: [oi-priv-27-sanitize-purge-approval.md](../oi-priv-27-sanitize-purge-approval.md). *PARTLY ANSWERED 2026-11-30 (Q1, option A, by the principal).*
  - **Left for you (regulatory review):** Q2: [IEEE 2883](../../GLOSSARY.md#ieee-2883) Annex C makes no recommendation for medical equipment, so does the Q1 approval extend to T2, or does T2's regulatory route need its own basis for sanitization?
- [ ] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *PARTLY ANSWERED 2026-12-08 by the user: A for Q1 to Q5.*
  - **Left for you:** with Clinical, the wording of Q5's statement (brief §4, and the clinician's version), as consent and clinician text, before it enters the eleven locales. The user answered Q5 A on 2026-12-08.
  - **Others:** the principal (lead, Q1 to Q5); Firmware and the cryptography reviewer (Q1, Q3); the Privacy Lead (Q2, Q4).
- [ ] **`OI-SVC-01`**, the warranty terms, the partner-app record and the Depot's terms: [oi-svc-01-warranty-and-depot-terms.md](../oi-svc-01-warranty-and-depot-terms.md). *PARTLY ANSWERED 2026-12-10 by the principal (GitHub #1326).* Added 2026-12-11, after the snapshot.
  - **Left for you (counsel):** each market's statutory minimum warranty for Part A, one pass per market, the same engagement as `OI-PRIV-85`.
  - **Lead:** the principal (service owner).
- [ ] **`OI-SVC-08`**, what a service partner reports, how fast and through which channel: [oi-svc-08-partner-safety-report.md](../oi-svc-08-partner-safety-report.md). *PARTLY ANSWERED 2026-12-10 and 2026-12-24 by the principal (GitHub #1326).* Added 2026-12-11, after the snapshot.
  - **Left for you (counsel):** Q2, Q3 and your parts of Q7 (the retention period, liability, and whether the duty is a condition of training), under the RISK-03 engagement (GitHub #5).
  - **Lead:** the principal.

## Answered, legal view still asked (1)

- [ ] **`OI-PRIV-80`** (2), whether deleting a person's [EEG](../../GLOSSARY.md#eeg) recordings also deletes them from the backup the app keeps: [oi-priv-80-deletion-and-backups.md](../oi-priv-80-deletion-and-backups.md). *ANSWERED 2026-12-11 by the principal: B, every folder backup the app can open, without waiting for this view (brief §0).* Added 2026-12-10, after the snapshot. **Counsel, for a BIPA legal view;** not yet named.
  - **Still asked of you (counsel):** whether BIPA's retention and destruction duty (740 [ILCS](../../GLOSSARY.md#ilcs) 14/15(a)) reaches copies of EEG recordings that the person keeps in a place of their own choosing, which NeurOne never holds. The principal ruled B without waiting for the view, as the brief recommended (§4); the view says whether the law requires more than B.
  - **Lead:** the principal.

## Noted, not counted

- **`OI-NPPS-CLAMP-01`** ([oi-npps-clamp-01-refused-library-and-resolution.md](../oi-npps-clamp-01-refused-library-and-resolution.md)): no regulatory addressee is named; the file says Q1 may need one.
- **`OI-RISK2-04`** ([oi-risk2-04-counsel-engagement.md](../oi-risk2-04-counsel-engagement.md)): asks the CEO whether to commission outside regulatory counsel; counsel is engaged only if the CEO says so.
- **`OI-PRIV-54`** ([oi-priv-54-warranty-retention-and-erasure.md](../oi-priv-54-warranty-retention-and-erasure.md)), answered: the retention periods may need regulatory counsel per market; the file notes it and asks counsel nothing.
- **`OI-PRIV-83`** (1) ([oi-priv-83-per-person-safety-controls.md](../oi-priv-83-per-person-safety-controls.md)), partly answered: Q5's raw-EEG question was asked of counsel under the answers of 2026-12-03; the user's answers of 2026-12-04 replaced Q5 with option B (no raw EEG kept), so nothing is left for counsel.

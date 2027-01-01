# Checklist: Quality

**Who:** the Quality Lead and the Quality owner. Two requests record the Quality Lead role as held by the CEO for now
(`oi-risk2-05-closure-confirmation.md`, `np-qms-dc-001-revision-assignment.md`). `oi-priv-86-injury-report-route.md` names [the principal](../../GLOSSARY.md#the-principal) as interim in its
addressee line, citing `NP-QMS-001`, which names the CEO, as the request's own §1 table does.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (16)

- [ ] **`OI-FMEA-08`**, the charge cutoff and the [tDCS](../../GLOSSARY.md#tdcs) ramp: [oi-fmea-08-charge-cutoff-ramp.md](../oi-fmea-08-charge-cutoff-ramp.md). *DRAFT, not sent; recommends Q1 yes, Q2 B, Q3 (b). SAFETY-SENSITIVE.* Added 2026-12-10, after the snapshot. **Quality Lead.**
  - **Asked of you:** Q2, with the [safety MCU](../../GLOSSARY.md#safety-mcu) owner (A or B); Q3, the gap between what the validator counts and what the safety MCU counts: record it as a limit (a), close it in the shared core and the hub with no Class C change (b), or lower what the [MCU](../../GLOSSARY.md#mcu) counts (c)? And what the documents must then say (§6): `NP-SW-001` §5.1 and the stale 95 % lines in §6.2 and §8.2, `DI-SAFE-07`, `NP-FMEA-001` §3.3.
  - **Lead:** the safety MCU owner; Risk consulted on Q5.
- [ ] **`OI-LFS-15`**, replicated records and emission limits: [oi-lfs-15-replicated-records-and-emission.md](../oi-lfs-15-replicated-records-and-emission.md). *DRAFT, not sent.*
  - **Asked of you (the Quality Lead):** Q2, with Risk: an owner-cleared [photoparoxysmal](../../GLOSSARY.md#photoparoxysmal-response) override can come back from its `REPLICATED` record. Not applied from storage (A), a `RISK-LFS-09` row now and a control later (B), or accepted with a Risk rating (C)?
  - **Lead:** Firmware (`NP-SOUP-LFS-001`'s owner), which also has Q1.
- [ ] **`OI-PRIV-25`**, the safety MCU's cutoff-log erasure: [oi-priv-25-safety-mcu-cutoff-log-erasure.md](../oi-priv-25-safety-mcu-cutoff-log-erasure.md). *DRAFT, not sent.*
  - **Asked of you:** the re-score under `NP-RM-001` §8.2 that each option implies, with Safety (the RISK-25 owner) and the principal.
- [ ] **`OI-PRIV-82`**, fleet ([SHDR](../../GLOSSARY.md#shdr)) fields now that a record is linked to a named [warranty owner](../../GLOSSARY.md#warranty-owner): [oi-priv-82-shdr-fields-linked-to-named-owner.md](../oi-priv-82-shdr-fields-linked-to-named-owner.md). *PARTLY ANSWERED 2026-12-24 by the user: Q10 A and Q11 B; carried out under `OI-PRIV-118`. Every question ruled by the user 2026-12-25, Q9 as A. Yours is Q9's confirmation, DRAFT, not sent: confirm that a recall or field safety notice stays outside the `support_contact_ok` opt-in, which now governs only contact [NeurOne](../../GLOSSARY.md#neurone) starts.*
  - **Asked of you:** Q9 only, with Regulatory: is a recall or [field safety corrective action](../../GLOSSARY.md#fsca) outside the warranty owner's contact opt-in (`support_contact_ok`)?
  - **Others:** the principal and the Privacy Lead (Q1 to Q8).
- [x] **`OI-PRIV-86`**, an injury or symptom reported in a warranty claim: [oi-priv-86-injury-report-route.md](../oi-priv-86-injury-report-route.md). *ANSWERED 2026-12-09 by the principal: every recommendation accepted (Q1 A, Q2 B, every warranty claim opening a complaint record, Q3 A with B and D, Q4 B); recorded in `NP-PMS-001` §3.2, §3.3 and `REQ-WARR-11`. Clinical's step-6 wording is `OI-PMS-07`; counsel's answers are `OI-PMS-06`.*
  - **Asked of you (the Quality Lead):** with the principal (lead), Q1 to Q4 and the draft support instruction (§6). Under Q1's recommended option the report goes to the complaint process of `NP-PMS-001` §3, which the Quality Lead owns: classification, a [CAPA](../../GLOSSARY.md#capa), and the reportability decision.
  - **With:** Regulatory (counsel) and the Privacy Lead (Q3, Q4).
- [ ] **`OI-RISK2-01`**, re-scoring the carried risks: [oi-risk2-01-rescore-carried-risks.md](../oi-risk2-01-rescore-carried-risks.md). *DRAFT, not sent.*
  - **Asked of you:** with Mechanical Engineering, commission the S × P re-score: scope, order, scorer and approver, inputs, record form, a date. The Quality Lead approves any re-score.
- [ ] **`OI-RISK2-02`**, commissioning the hazard analysis: [oi-risk2-02-hazard-analysis-commission.md](../oi-risk2-02-hazard-analysis-commission.md). *DRAFT, not sent.*
  - **Asked of you:** with Systems, owners, register location, scope, order and DRAFT-spec handling for the hazard analysis of A11, A12, A13 and A15.
- [ ] **`OI-RISK2-03`**, a second reader: [oi-risk2-03-second-reader.md](../oi-risk2-03-second-reader.md). *DRAFT, not sent.*
  - **Asked of you:** you own the item; name a second reader who did not write or approve the five RETIRED risk dispositions.
  - **Then:** the second reader confirms or challenges them ([second-reader.md](second-reader.md)).
- [ ] **`OI-RISK2-05`**, confirming the closure: [oi-risk2-05-closure-confirmation.md](../oi-risk2-05-closure-confirmation.md). *DRAFT, not sent. The item itself is closed.*
  - **Asked of the Quality Lead:** approve, challenge or defer each re-derived residual; is "host-tested, not on silicon" an acceptable basis for P1; is the [IWDG](../../GLOSSARY.md#iwdg) timeout acceptable, or back to Firmware; who closes `OI-SWCI-49` and owns the IWDG silicon test.
  - **With:** Firmware.
- [ ] **`OI-RISK2-07`**, the update-path test: [oi-risk2-07-update-path-test.md](../oi-risk2-07-update-path-test.md). *DRAFT, not sent.*
  - **Asked of you:** with Firmware, confirm the owed NV-pages-survive-update test, where it binds and who carries it. It waits on the first safety-MCU update path.
- [ ] **`OI-SIMFW-04`** (a), the twin's clock domains: [oi-simfw-04-clock-domains.md](../oi-simfw-04-clock-domains.md). *DRAFT, not sent.*
  - **Asked of you:** Q5, what a timing result from the twin may be evidence for.
  - **Lead:** the principal.
- [ ] **`OI-SW03-01`**, the app's [software safety class](../../GLOSSARY.md#software-safety-class): [oi-sw03-01-app-safety-class.md](../oi-sw03-01-app-safety-class.md). *DRAFT, ready to send.*
  - **Asked of you:** with Safety, Q1 to Q4: is Class B still right for the companion app and the shared core it runs on?
- [ ] **`OI-SW03-01`** (evidence), the refusal-independence table: [oi-sw03-01-refusal-independence-table.md](../oi-sw03-01-refusal-independence-table.md). *DRAFT, not sent.*
  - **Asked of you:** with Safety, corrections to the 31-row code reading, and for each "app only" row, a gap or an accepted residual risk.
- [ ] **`OI-UPG-08`**, scoping the factory step: [oi-upg-08-factory-step-scoping.md](../oi-upg-08-factory-step-scoping.md). *DRAFT, ready to send.*
  - **Asked of you:** Q6, the disposition of a unit written with a wrong version (scrap, or rebuild if its board is compatible), which the file says Quality decides; and the other decisions as one of the item's owners.
  - **With:** the principal, Manufacturing, Security and Safety (the safety firmware).
- [ ] **`OI-NPPS-COMP-01`**, the merged-result ceilings and the two refused composites: [oi-npps-comp-01-merged-ceiling-and-refused-composites.md](../oi-npps-comp-01-merged-ceiling-and-refused-composites.md). *DRAFT, not sent; recommends Q6 C, Q7 B (GitHub #1412).* Added 2026-12-11, after the snapshot.
  - **Asked of you (with Safety):** Q1 to Q5 of the merged-result ceiling review.
  - **Others:** the principal (Q6, Q7).
- [x] **`OI-SVC-09`**, the issue checklist for the three draft service procedures: [oi-svc-09-issue-checklist.md](../oi-svc-09-issue-checklist.md). *ANSWERED 2026-12-24 by the principal: the recommendations accepted, with three amendments (section 6; GitHub #1326). The item stays open and no procedure is issued.* Added 2026-12-11, after the snapshot.
  - **Asked of you:** the rows of §2 and §3 that name Quality.
  - **Lead:** the principal (service owner).
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-01`, the pad's vestibular hazard: [oi-acc-12-risk-vibpad-01-rating.md](../oi-acc-12-risk-vibpad-01-rating.md). *SENT 2026-12-21 to Clinical and Safety on GitHub #31, for your approval.* Added 2026-12-21, after the snapshot. **Quality Lead.**
  - **Asked of you:** approve the rating once Clinical and Safety return it (`NP-RM-001` §8.2 item 3), and, if they find the per-device probability scale does not fit a per-session symptom (Q2), whether that is raised against `NP-RM-001`.
  - **Raters:** Clinical and Safety.
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-02`, the skin at the pad's contact: [oi-acc-12-risk-vibpad-02-rating.md](../oi-acc-12-risk-vibpad-02-rating.md). *SENT 2026-12-22 to Clinical and Safety on GitHub #31; for your approval.* Added 2026-12-22, after the snapshot. **Quality Lead.**
  - **Asked of you:** approve the rating once Clinical and Safety return it (`NP-RM-001` §8.2 item 3).
  - **Raters:** Clinical and Safety.

## Partly answered: what is left for you (4)

- [ ] **`OI-PRIV-29`**, the active-user tag: [oi-priv-29-active-user-tag-safety.md](../oi-priv-29-active-user-tag-safety.md). *Q2 answered 2026-11-23; Q1 DRAFT, not sent.*
  - **Left for you:** Q1, with the embedded safety team: does hazard 25-c still hold when any encrypted central can name an active-user tag and so get round a person's cardiac hold?
- [ ] **`OI-PRIV-83`** (1), per-person safety controls in guest sessions: [oi-priv-83-per-person-safety-controls.md](../oi-priv-83-per-person-safety-controls.md). *PARTLY ANSWERED 2026-12-04, replacing 2026-12-03.*
  - **Left for you (the Quality Lead):** with the embedded safety team, the risk owner's view on Q1 and Q2, which change the analysis of `NP-RISK-002` hazard 25-c and which the request asked for beside the principal's; the re-scoring of 25-c; and Q2 B's risk control for app-less [cervical VNS](../../GLOSSARY.md#tcvns).
- [ ] **`OI-SIMFW-05`** (a), the twin's temporary file: [oi-simfw-05-temporary-file.md](../oi-simfw-05-temporary-file.md). *Q1 and Q2 answered 2026-11-11.*
  - **Left for you:** Q5, what a saved file may be evidence for.
- [ ] **`OI-SIMFW-05`** (b), the saved file: [oi-simfw-05-saved-file.md](../oi-simfw-05-saved-file.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** question E, a header stating what the file is, which touches Q5 of the temporary-file request.

## Answered, review still owed (1)

- [ ] **`OI-FWHUB-53`**, who may confirm [cervical VNS](../../GLOSSARY.md#tcvns) re-enable: [oi-fwhub-53-reenable-confirm-sender.md](../oi-fwhub-53-reenable-confirm-sender.md). *ANSWERED 2026-12-15 by the user: Q1, the app whose protocol key signed the running session or a physical action on the helmet (`REQ-FWHUB-138`, not built); Q2, keep accepting until then (GitHub #1476).*
  - **Owed by you:** with the safety lead, the review of `NP-RISK-002` RISK-25 control C3 as now recorded, and of the residual while any encrypted central can still confirm.

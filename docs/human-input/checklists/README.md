# Who still owes an answer: one checklist per recipient type

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`. Built by reading every request in `docs/human-input/` (119
files): its status line, its addressee lines and the rulings recorded in it, checked against the decision logs. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md).

**Refreshed 2026-12-11** against `main` at `1c84641b` (157 requests). The 13 open requests that no list carried were
added, entries whose request's status had changed were brought up to date, and every count was taken again. The last
section keeps the snapshot's calls and adds the requests made since. An entry added after the snapshot says so. The
recipients of a request already listed were not derived again.

**Updated 2026-12-11** for [the principal](../../GLOSSARY.md#the-principal)'s rulings of that day on `OI-PRIV-80` (2), `OI-PRIV-64`, `OI-BACKUP-02` and
`OI-EDF-01`, which also answer `OI-PRIV-09` Q8: those entries are ticked or moved, and the counts taken again.

**Updated 2026-12-11** against `main` at `13c1d29cd` (158 requests): `NP-FW-ANON-001`, raised and answered that day
(#1420), is added to the answered requests below, and `OI-SIMFW-71`'s new §15 (`OI-SIMFW-72`, answered that day, #1419)
is noted there. Neither leaves a question open, so no list changes. `OI-PRIV-115`'s brief now says the engine runs in
the app; its questions stand, and its entries are unchanged.

**Updated 2026-12-13** against `main` at `a01f1d3bc` (158 requests): `OI-SIMFW-27`'s premise was corrected 2026-12-12
(a stop cuts [tDCS](../../GLOSSARY.md#tdcs) at once; only a pause ramps it, #1433), and its entries on the Safety and Risk lists say so. No request
changed state.

**Updated 2026-12-13** after a full cross-check of all 158 requests against every list, on `main` at `00be3bdde`: every
open request is on a list, and every tick matches its request. One gap closed: `OI-PRIV-99`, addressed to counsel "with the
principal", was on the Regulatory list only, and is now on the principal's too (46 waiting).

**Updated 2026-12-25** for `OI-PRIV-82`: Q1 to Q9 are revised for the ruling on Q10 and Q11 and ready to send, with Q1 D
and Q4a added from the user's messages of that day (neither ruled). Its entries on the principal's, the Privacy Lead's,
Quality's, Regulatory's and the cryptography reviewer's lists say so; Q9 names Quality or Regulatory. No request changed
state, so no count changes. **The same day** the user ruled Q1 D, Q4 and Q4a A, and the principal's and the Privacy
Lead's entries say so; later that day the user accepted every other recommendation, so those two entries are ticked,
and only the Q9 confirmation on Quality's and Regulatory's lists is left. The request stays partly answered until it is given.

**Updated 2026-12-26** for the user's answers of 2026-12-11 to the questions of #1382. `OI-HLIM-18` now also asks Safety, and is
on that list. Hardware engineering has a list of its own: `OI-HWFIT-01`'s entry moves to it from the Electrical engineering
list, and `OI-CVNS-16` is added, because its brief names Hardware for the drive and no list carried that part. The counts of
those three lists are taken again. No request changed state.

**Updated 2027-01-01** (`OI-QMS-04`) after the status line of every request was compared with its index row and its entries
here. Ticked: `OI-PRIV-32` (key), answered 2026-12-20, and `OI-SVC-09`, answered 2026-12-24 (its item stays open). Corrected:
`OI-SVC-08`, whose Q4 and Q7 the principal answered 2026-12-24; `OI-PRIV-110`, moved to the principal's partly answered
requests; and `OI-NPPS-CLAMP-01`, whose Q3 is settled. Added: `OI-SVC-03`'s Q4, which was on no list, to Hardware
engineering. The counts of every list are taken again. The list of every request below stays the one of 2026-12-11, apart
from the entries that carry a later date. **Later the same day** `OI-REGSTRAT-07` is raised and the
principal answers its F1 and F2: it is ticked on the principal's list and is partly answered on Regulatory's and the CEO's,
whose counts go up by one.

## How the lists were built

- **A request is answered** when every question it asks has a recorded ruling, from the principal or from the
  addressee. Its status line then opens with `ANSWERED <date>` (README rule 2). A request with any question still open
  is on at least one checklist.
- **Who is on a request's list:** every recipient the file names for a question that is still open, as the lead or as
  "with". A request that asks several recipients is on each of their lists, and each entry names the others.
- **Not counted:** readers a file names only to see it, optional second readers, and recipients a file names only if
  another answer reopens something. Each checklist notes these at its end.
- **One answered request is still listed:** `OI-FWHUB-35` (d), the phase clamp. The principal answered it, and the file
  says the [safety MCU](../../GLOSSARY.md#safety-mcu) owner's review is still owed. It is on the Safety list as a review.
- **Counsel is on the Regulatory list.** At the snapshot two requests asked counsel: the [BIPA](../../GLOSSARY.md#bipa) text of `OI-PRIV-27`,
  addressed to "regulatory and legal review", and Q5 of `OI-PRIV-83`, which no longer does: the user's answers of
  2026-12-04 replaced it. Several made since do too, and each is on that list.
- **Roles held for now by someone else.** Two requests record the Quality Lead role as held by the CEO, and three record
  the Privacy Lead as the principal. Those lists are kept separate so they can be handed over. One request,
  `OI-PRIV-86`, names the principal as the interim Quality Lead in its addressee line, citing `NP-QMS-001`, which
  names the CEO.
- **When an answer arrives:** record it in the request and its owning file (README rule 8), set the request's status
  line, then tick the box on every list the request is on.

### Calls a reader may want to check

- **`OI-PRIV-33` counts Q2 as answered.** The principal's answer to `OI-PRIV-27` Q10 (2026-11-26) says it also answers
  this request's Q2; the request's status line now says so. Q1 and Q3 are still open.
- **`OI-PRIV-65` counts as answered.** Q2 had no separate ruling: the brief's proposal (destroy the earlier form
  unread) was built and the item closed (decisions log, 2026-11-24).
- **`OI-PRIV-47` stays partly answered**, as its status line says: Q1 to Q3 have answers, but Q1 and Q2 are working
  assumptions and the account and administrator Q2 asks for are not named.
- **`OI-PRIV-83` is partly answered**, not answered: every question has the user's answer (2026-12-04, replacing
  2026-12-03), but the risk owner's view on Q1 and Q2, the 25-c re-scoring and Q2 B's risk control are still owed (§8).
  Counsel's and Clinical's parts went with the 2026-12-03 answers.
- **`OI-FWHUB-29` (C), item 3** (the zone's bounds) is still listed. The principal has since sourced the zone and moved
  it to 1 to 65 Hz (`OI-FWHUB-37`, `OI-FWHUB-38`, `OI-FWHUB-40`), but the request does not say whether that answers item 3.

## The checklists

| Recipient type | Requests waiting | Of them, partly answered | Checklist |
|---|---|---|---|
| The principal | 43 | 13 | [principal.md](principal.md) |
| Safety (safety lead, embedded safety team, safety MCU owner) | 30 | 4, plus 2 answered with a review owed | [safety.md](safety.md) |
| Clinical (clinical reviewer or adviser, Clinical/HFE) | 29 | 4 | [clinical.md](clinical.md) |
| Regulatory (the regulatory lead or reviewer, and counsel) | 22 | 7, plus 1 answered with a legal view still asked | [regulatory.md](regulatory.md) |
| Risk (the risk lead, reviewer or owner) | 19 | 4 | [risk.md](risk.md) |
| Quality (the Quality Lead and the Quality owner) | 20 | 4, plus 1 answered with a review owed | [quality.md](quality.md) |
| Firmware (hub firmware, `NP-SOUP-LFS-001`'s owner) | 18 | 3 | [firmware.md](firmware.md) |
| The Privacy Lead | 8 | 1 | [privacy-lead.md](privacy-lead.md) |
| Electrical engineering | 9 | 1 | [electrical-engineering.md](electrical-engineering.md) |
| Software (including the App Lead) | 6 | 2 | [software.md](software.md) |
| The cryptography reviewer | 6 | 4 | [cryptography-reviewer.md](cryptography-reviewer.md) |
| Bench and first-article test owner | 4 | 1 | [bench-and-first-article-owner.md](bench-and-first-article-owner.md) |
| Device and test-account testers | 4 | 0 | [device-and-account-testers.md](device-and-account-testers.md) |
| Mechanical and thermal engineering | 4 | 0 | [mechanical-thermal-engineering.md](mechanical-thermal-engineering.md) |
| Product | 3 | 0 | [product.md](product.md) |
| The CEO | 3 | 1 | [ceo.md](ceo.md) |
| Systems engineering | 3 | 0 | [systems-engineering.md](systems-engineering.md) |
| Security | 2 | 0 | [security.md](security.md) |
| Hardware engineering | 3 | 1 | [hardware-engineering.md](hardware-engineering.md) |
| Manufacturing | 1 | 0 | [manufacturing.md](manufacturing.md) |
| The [IRB](../../GLOSSARY.md#irb) adviser | 1 | 0 | [irb-adviser.md](irb-adviser.md) |
| Translators (native-speaker reviewers) | 1 | 0 | [translators.md](translators.md) |
| The independent second reader | 1 | 0 | [second-reader.md](second-reader.md) |

One list is not by recipient: [service-open-questions.md](service-open-questions.md) gathers the open questions of
`OI-SVC-01` to `OI-SVC-09` in one place, grouped by decider (principal, counsel, Hardware and Firmware, Quality). It is a
snapshot of 2026-12-13 and is not counted in the table above. The briefs, not this list, are the record.

## Every request, by state on 2026-12-11

The snapshot's calls are kept. In the 2026-12-11 refresh an entry moved only where its request's status line now says
so plainly, and each request the snapshot did not list was placed by its status line: one that opens with `ANSWERED` is
answered, one that records any answer or ruling is partly answered, and any other is not answered.

**Answered: every question ruled (63).**
[`NP-FW-ANON-001`](../np-fw-anon-001-engine-placement.md) (2026-12-11, after the refresh),
[`NP-QMS-DC-001`](../np-qms-dc-001-revision-assignment.md),
[`OI-ANALYTICS-03` (pin)](../oi-analytics-03-pin-mechanism.md),
[`OI-ANALYTICS-03` (query archive)](../oi-analytics-03-query-archive.md),
[`OI-BACKUP-02`](../oi-backup-02-android-folder-file-times.md) (2026-12-11, after the refresh),
[`OI-EDF-01`](../oi-edf-01-ios-documents-and-recordings-at-rest.md) (2026-12-11, after the refresh),
[`OI-FWHUB-29`](../oi-fwhub-29-photoparoxysmal-detector-not-built.md),
[`OI-FWHUB-35` (d)](../oi-fwhub-35-safety-mcu-phase-clamp-proposal.md) (review owed),
[`OI-FWHUB-40`](../oi-fwhub-40-photic-zone-edges.md) (2026-12-07, after the snapshot),
[`OI-FWHUB-48` (3)](../oi-fwhub-48-protocol-signing-keys.md),
[`OI-HLIM-01`](../oi-hlim-01-rule-where-no-limit-exists.md),
[`OI-NVRAM-22` (c)](../oi-nvram-22-dose-accum-wavelengths.md),
[`OI-NVRAM-24` (sensor cost)](../oi-nvram-24-environment-sensing-cost.md),
[`OI-NVRAM-24` (sensor)](../oi-nvram-24-working-environment-sensor.md),
[`OI-NVRAM-26`, `OI-NVRAM-28`](../oi-nvram-26-28-general-consent-prompts.md),
[`OI-NVRAM-30`](../oi-nvram-30-map3-char-window.md),
[`OI-PRIV-02`](../oi-priv-02-unauthenticated-claim.md),
[`OI-PRIV-04`](../oi-priv-04-warranty-consent-per-helmet.md),
[`OI-PRIV-05` (5)](../oi-priv-05-analytics-relay.md),
[`OI-PRIV-07`](../oi-priv-07-study-audit-trail-record.md),
[`OI-PRIV-11` (2)](../oi-priv-11-share-export.md),
[`OI-PRIV-12`](../oi-priv-12-key-boundary-design.md),
[`OI-PRIV-22`](../oi-priv-22-detector-interlocks-in-shdr.md),
[`OI-PRIV-24`](../oi-priv-24-resume-and-the-section-23-exception.md),
[`OI-PRIV-27` (reset command)](../oi-priv-27-factory-reset-command.md),
[`OI-PRIV-31`](../oi-priv-31-protocol-freshness.md),
[`OI-PRIV-32`](../oi-priv-32-firmware-rollback-floor-and-dfu.md),
[`OI-PRIV-32` (key)](../oi-priv-32-rpmb-key-source.md) (2026-12-20, after the refresh),
[`OI-PRIV-34`](../oi-priv-34-several-users-one-helmet.md),
[`OI-PRIV-38`](../oi-priv-38-map3-journal-and-insertion-records.md),
[`OI-PRIV-40`](../oi-priv-40-impedance-bit-in-fault-latch-status.md),
[`OI-PRIV-41`](../oi-priv-41-session-ordinal-and-cardiac-cause.md),
[`OI-PRIV-49`](../oi-priv-49-gateway-to-ingest-transport.md),
[`OI-PRIV-54`](../oi-priv-54-warranty-retention-and-erasure.md),
[`OI-PRIV-55`](../oi-priv-55-warranty-token-keyed-hash.md),
[`OI-PRIV-59`](../oi-priv-59-one-install-several-wearers.md) (the cryptography reviewer's constructions owed, `OI-EMMC2-02`),
[`OI-PRIV-60` (2)](../oi-priv-60-owner-sees-usage.md),
[`OI-PRIV-62` (5)](../oi-priv-62-held-writes.md),
[`OI-PRIV-63` (3)](../oi-priv-63-owner-records-on-a-users-clear.md),
[`OI-PRIV-64` (NP-PRIV-ANALYSIS-007)](../oi-priv-64-quarantined-commit-and-retention.md) (2026-12-11, after the refresh),
[`OI-PRIV-65` (2)](../oi-priv-65-automatic-backup-secret.md),
[`OI-PRIV-67`](../oi-priv-67-research-store-key.md),
[`OI-PRIV-68` (forged count)](../oi-priv-68-forged-high-count.md),
[`OI-PRIV-74`](../oi-priv-74-extract-authenticity.md),
[`OI-PRIV-78`](../oi-priv-78-phone-erase.md),
[`OI-PRIV-79`](../oi-priv-79-web-backup-file-sealing.md),
[`OI-PRIV-80` (2)](../oi-priv-80-deletion-and-backups.md) (2026-12-11, after the refresh; counsel's BIPA view still asked),
[`OI-PRIV-81`](../oi-priv-81-device-api-uhdr-fields.md),
[`OI-PRIV-86`](../oi-priv-86-injury-report-route.md) (Clinical's and Regulatory's parts owed, now `OI-PMS-06` and `OI-PMS-07`),
[`OI-PRIV-89`](../oi-priv-89-owner-role-and-login.md) (the cryptography reviewer's constructions owed, `OI-EMMC2-02`),
[`OI-PRIV-104`](../oi-priv-104-warranty-registration-api.md),
[`OI-PRIV-105`](../oi-priv-105-fleet-helmet-link.md),
[`OI-PRIV-111`](../oi-priv-111-override-record.md),
[`OI-RESET-05`](../oi-reset-05-config-survives-reset.md),
[`OI-SIMFW-04`](../oi-simfw-04-time-model.md),
[`OI-SIMFW-05`](../oi-simfw-05-storage-block-device.md),
[`OI-SIMFW-71`](../oi-simfw-71-secure-channel-design.md) (§15, `OI-SIMFW-72`, answered 2026-12-11),
[`OI-SVC-07`](../oi-svc-07-module-replacement.md),
[`OI-SVC-09`](../oi-svc-09-issue-checklist.md) (2026-12-24, after the refresh; the item stays open),
[`OI-SWCI-10`](../oi-swci-10-build-all-red.md),
[`OI-SWCI-54`](../oi-swci-54-main-ruleset.md),
[`OI-UI-KMP-10` (H3)](../oi-ui-kmp-10-wavelength-rules-versioning.md),
[`OI-VNSCLIP-08`](../oi-vnsclip-08-frequency-ceiling.md).

**Partly answered: some questions ruled, some open (25).**
[`OI-FWHUB-29` (C)](../oi-fwhub-29-c-detection-criterion.md),
[`OI-FWHUB-35`](../oi-fwhub-35-zone-mask-and-cvns-duration.md),
[`OI-HLIM-02`](../oi-hlim-02-health-or-hardware-limit.md),
[`OI-PRIV-09`](../oi-priv-09-backup-metadata.md) (Q8, 2026-12-11),
[`OI-PRIV-27` (BIPA text)](../oi-priv-27-bipa-release-wording.md),
[`OI-PRIV-27` (f)](../oi-priv-27-sanitize-purge-approval.md),
[`OI-PRIV-29`](../oi-priv-29-active-user-tag-safety.md),
[`OI-PRIV-33`](../oi-priv-33-warranty-token-release.md),
[`OI-PRIV-35`](../oi-priv-35-uhdr-xts-key-and-argon2id.md),
[`OI-PRIV-47`](../oi-priv-47-read-log-deployment.md),
[`OI-PRIV-82`](../oi-priv-82-shdr-fields-linked-to-named-owner.md) (every question ruled by the user, 2026-12-24 and 2026-12-25; Quality's or Regulatory's confirmation of Q9 left),
[`OI-PRIV-83` (1)](../oi-priv-83-per-person-safety-controls.md),
[`OI-PRIV-83` (2) to (4)](../oi-priv-83-guest-holder-key-and-statements.md),
[`OI-PRIV-85`](../oi-priv-85-warranty-retention-periods.md),
[`OI-PRIV-106`](../oi-priv-106-recall-block-design.md),
[`OI-PRIV-110`](../oi-priv-110-warranty-terms.md),
[`OI-REGSTRAT-07`](../oi-regstrat-07-us-wellness-electrical-stimulation.md) (2027-01-01, after the refresh; F1 and F2),
[`OI-SIMFW-05` (a)](../oi-simfw-05-temporary-file.md),
[`OI-SIMFW-05` (b)](../oi-simfw-05-saved-file.md),
[`OI-SIMFW-27`](../oi-simfw-27-interruption-policy.md),
[`OI-SVC-01`](../oi-svc-01-warranty-and-depot-terms.md),
[`OI-SVC-08`](../oi-svc-08-partner-safety-report.md),
[`OI-SWCI-54` (token)](../oi-swci-54-ruleset-live-token.md),
[`OI-UI-KMP-05`](../oi-ui-kmp-05-swift-app-retirement-plan.md),
[`OI-UI-KMP-11`](../oi-ui-kmp-11-cloud-storage-build-or-adopt.md).

**Not answered (71).**
[`NP-ACC-PRIORITY-001`](../np-acc-priority-001-signoff.md),
[`OI-ACC-05`](../oi-acc-05-mesh-fouling-measurement.md),
[`OI-CHARGE-06`](../oi-charge-06-dc-charge-ceiling.md),
[`OI-CONSENT-07`](../oi-consent-07-study-signing-key-and-extract-elements.md),
[`OI-CONSENT-08`](../oi-consent-08-clinician-tiers.md),
[`OI-CVNS-13`](../oi-cvns-13-nuisance-cutoff-rate.md),
[`OI-CVNS-16`](../oi-cvns-16-cervical-side.md),
[`OI-FMEA-08`](../oi-fmea-08-charge-cutoff-ramp.md),
[`OI-FWHUB-28`](../oi-fwhub-28-app-stop-latency.md),
[`OI-FWHUB-35` (which limit)](../oi-fwhub-35-which-limit-frame.md),
[`OI-FWHUB-36`](../oi-fwhub-36-device-only-impedance-test.md),
[`OI-FWHUB-42`](../oi-fwhub-42-run-control.md),
[`OI-FWHUB-43`](../oi-fwhub-43-wifi-pairing-and-uploads.md),
[`OI-FWHUB-44`](../oi-fwhub-44-usb-ethernet-path.md),
[`OI-FWHUB-50`](../oi-fwhub-50-signature-binds-protocol.md),
[`OI-HEXTILE-06`, `OI-PWR-07`](../oi-hextile-06-socket-population.md),
[`OI-HLIM-17`](../oi-hlim-17-antal-per-day-scope.md),
[`OI-HLIM-18`](../oi-hlim-18-rossi-tms-train-tables.md),
[`OI-HRV-08`](../oi-hrv-08-tavns-gate-path.md),
[`OI-HWFIT-01`](../oi-hwfit-01-two-stage-vetting.md),
[`OI-HWPROF-01` (3)](../oi-hwprof-01-vibrotactile-profile.md),
[`OI-I18N-04`](../oi-i18n-04-audit-string-translations.md),
[`OI-IFU-07`](../oi-ifu-07-t1-contraindications.md),
[`OI-IFU-09`](../oi-ifu-09-body-contact-cleaning.md),
[`OI-LFS-15`](../oi-lfs-15-replicated-records-and-emission.md),
[`OI-NPPS-CLAMP-01`](../oi-npps-clamp-01-refused-library-and-resolution.md),
[`OI-NPPS-COMP-01`](../oi-npps-comp-01-merged-ceiling-and-refused-composites.md),
[`OI-NPPS-IRLT-01` (2)](../oi-npps-irlt-01-retinal-pbm-opinion-scope.md),
[`OI-NPPS-LIMITS-01`](../oi-npps-limits-01-stroke-protocol-30hz.md),
[`OI-NPPS-VNS-01` (a)](../oi-npps-vns-01-movement-cue.md),
[`OI-NPPS-VNS-01`](../oi-npps-vns-01-right-and-bilateral-side.md),
[`OI-NVRAM-24` (f)](../oi-nvram-24-pre-demonstration-counts.md),
[`OI-PRES-06`](../oi-pres-06-android-device-run.md),
[`OI-PRES-07`](../oi-pres-07-ios-device-run.md),
[`OI-PRIV-25`](../oi-priv-25-safety-mcu-cutoff-log-erasure.md),
[`OI-PRIV-66` (5)](../oi-priv-66-at-rest-rollback.md),
[`OI-PRIV-70`](../oi-priv-70-tracking-declaration.md),
[`OI-PRIV-73`](../oi-priv-73-post-quantum-key-exchange.md),
[`OI-PRIV-77`](../oi-priv-77-analytics-and-blanket-consent.md),
[`OI-PRIV-99`](../oi-priv-99-baa-role-ciphertext-cloud.md),
[`OI-PRIV-115`](../oi-priv-115-k-counts-records-not-people.md),
[`OI-PWRSRC-11`](../oi-pwrsrc-11-hub-hold-up.md),
[`OI-PWRSRC-15`](../oi-pwrsrc-15-charger-key.md),
[`OI-REGSTRAT-01`, `OI-REGSTRAT-02`, `OI-UPG-02`](../oi-regstrat-01-02-device-status-and-class.md),
[`OI-RISK2-01`](../oi-risk2-01-rescore-carried-risks.md),
[`OI-RISK2-02`](../oi-risk2-02-hazard-analysis-commission.md),
[`OI-RISK2-03`](../oi-risk2-03-second-reader.md),
[`OI-RISK2-04`](../oi-risk2-04-counsel-engagement.md),
[`OI-RISK2-05`](../oi-risk2-05-closure-confirmation.md),
[`OI-RISK2-06`](../oi-risk2-06-clinical-question.md),
[`OI-RISK2-07`](../oi-risk2-07-update-path-test.md),
[`OI-RISK2-09`](../oi-risk2-09-cvns-detection-adequacy.md),
[`OI-SIMFW-04` (a)](../oi-simfw-04-clock-domains.md),
[`OI-SIMFW-10`](../oi-simfw-10-bench-apparatus.md),
[`OI-SIMFW-15`](../oi-simfw-15-stim-seam-contract.md),
[`OI-SIMFW-21` (1)](../oi-simfw-21-sleeve-recheck-trigger.md),
[`OI-SIMFW-24`](../oi-simfw-24-thermal-divider-bench.md),
[`OI-SIMFW-32`](../oi-simfw-32-restored-fault-latch.md),
[`OI-SIMFW-33`](../oi-simfw-33-signature-lock-recovery.md),
[`OI-SIMFW-34`](../oi-simfw-34-charge-monitor-trust.md),
[`OI-SIMFW-35`](../oi-simfw-35-uncommitted-compaction.md),
[`OI-SIMFW-41`](../oi-simfw-41-open-ntc.md),
[`OI-SINK-10`](../oi-sink-10-reloft-thermal.md),
[`OI-SW02-01`](../oi-sw02-01-rpmb-mac-in-the-bootloader.md),
[`OI-SW03-01` (evidence)](../oi-sw03-01-refusal-independence-table.md),
[`OI-SW03-01`](../oi-sw03-01-app-safety-class.md),
[`OI-UI-KMP-10`](../oi-ui-kmp-10-release-and-variant-rules.md),
[`OI-UI-KMP-11` (Drive test)](../oi-ui-kmp-11-google-drive-claim-experiment.md),
[`OI-UPG-08`](../oi-upg-08-factory-step-scoping.md),
[`OI-VNSCLIP-09`](../oi-vnsclip-09-current-ceiling.md),
[`OI-ZONE-01`](../oi-zone-01-safety-zones.md).

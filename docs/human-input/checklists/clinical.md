# Checklist: Clinical

**Who:** a clinical reviewer or adviser. For the [photoparoxysmal](../../GLOSSARY.md#photoparoxysmal-response) criterion the request asks for an epileptologist or a
clinical neurophysiologist. Entries addressed to Clinical/HFE (human factors) say so. No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (25)

- [ ] **`OI-CHARGE-06`**, the DC [charge ceiling](../../GLOSSARY.md#charge-ceiling): [oi-charge-06-dc-charge-ceiling.md](../oi-charge-06-dc-charge-ceiling.md). *SENT 2026-12-08 to Regulatory, with Clinical for Q2 (GitHub #386); the reviewers are not named yet.*
  - **Asked of you:** the [T2](../../GLOSSARY.md#t2) question, Q2: does the 150 mC/cm² ceiling apply to T2, in particular to [HD-tDCS](../../GLOSSARY.md#hd-tdcs) (it does not fit the 3.5 mm electrode as declared)?
  - **Lead:** Regulatory (Q1 to Q4).
- [ ] **`OI-CONSENT-08`**, clinician tiers: [oi-consent-08-clinician-tiers.md](../oi-consent-08-clinician-tiers.md). *SENT 2026-12-08 to [the principal](../../GLOSSARY.md#the-principal) (GitHub #727); the clinical adviser is not named yet.*
  - **Asked of you:** advise the principal on Q1 to Q6, above all which [User Health Data Record](../../GLOSSARY.md#uhdr) (UHDR) elements each clinician tier reaches, whether each use case's elements match its tier, and Q6 (added 2026-11-25): confirm or change the proposed minimum element set for each use case, including whether any use case should reach the raw [PPG](../../GLOSSARY.md#ppg) signal.
  - **Lead:** the principal.
- [ ] **`OI-CVNS-13`**, the nuisance cutoff rate: [oi-cvns-13-nuisance-cutoff-rate.md](../oi-cvns-13-nuisance-cutoff-rate.md). *DRAFT, not sent.*
  - **Asked of you:** question 1, how often a [cervical VNS](../../GLOSSARY.md#tcvns) session may be cut by a false cardiac alarm (the acceptable false-cutoff rate). It drives hazards 25-c and 25-e.
  - **Others:** the embedded safety team measures the missed and split R-peak rates (question 2).
- [ ] **`OI-CVNS-16`**, which side of the neck a cervical VNS block stimulates: [oi-cvns-16-cervical-side.md](../oi-cvns-16-cervical-side.md). *DRAFT, not sent; recommends Q2 A and Q3 A on the engineering side (GitHub #1599).* Added 2026-12-10, after the snapshot.
  - **Asked of you (lead):** Q1, which sides may run, and may the right side alone run at all (A to E): (a) a clinical reason to prefer or forbid a side for transcutaneous cervical stimulation at ≤ 2 mA; (b) whether the auricular sources' cardiac remarks bear on the neck; (c) whether the usual account of why implanted [VNS](../../GLOSSARY.md#vns) is left-sided holds, and whether it reaches transcutaneous stimulation. Q3 with Regulatory: does the right side alone stay as the interim?
  - **With:** Regulatory and Firmware.
- [ ] **`OI-FWHUB-28`**, the app's stop latency: [oi-fwhub-28-app-stop-latency.md](../oi-fwhub-28-app-stop-latency.md). *SENT 2026-12-22 to Risk, with Clinical/HFE (GitHub #848); not named yet.* **Clinical/HFE.**
  - **Asked of you:** does the app's Stop or Pause need a latency bound, and from which hazard: no bound (A), a bound from a named hazard (B), or an out-of-cycle heartbeat (C)?
  - **With:** Risk (lead) and the [safety MCU](../../GLOSSARY.md#safety-mcu) owner.
- [ ] **`OI-HLIM-17`**, whether Antal 2017's 60 minutes a day is a limit: [oi-hlim-17-antal-per-day-scope.md](../oi-hlim-17-antal-per-day-scope.md). *DRAFT, not sent; recommends no reading.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q1, read the sentence as the review's scope (A, the survey's reading), a per-day limit (B) or a per-session limit (C), citing the passage it rests on; Q3, if B or C, whether the "<4 mA" half binds T2 clinical [tACS](../../GLOSSARY.md#tacs) at 4 mA.
  - **Lead:** the principal.
- [ ] **`OI-HLIM-18`**, Rossi 2009's [TMS](../../GLOSSARY.md#tms) train tables: [oi-hlim-18-rossi-tms-train-tables.md](../oi-hlim-18-rossi-tms-train-tables.md). *DRAFT, not sent; recommends no option.* Added 2026-12-10, after the snapshot.
  - **Asked of you (lead, with Regulatory):** Q1, whether Tables 4 and 5 are the train control for T2 TMS, and in which form (A to D); Q2 (a) to (d), what a check would read (the trains and pauses, the intensity, the target, the pattern); Q3, confirm that no session, pulse or daily total is added, or name the source that states one.
  - **With:** Regulatory and Safety on Q1; the principal rules.
- [ ] **`OI-HLIM-15`**, the limits proposed for the 40 Hz vibrotactile pad: [oi-hlim-15-vibrotactile-pad-limits.md](../oi-hlim-15-vibrotactile-pad-limits.md). *SENT 2026-12-20 to Clinical on GitHub #563 (Q1, Q2, Q5); the reviewer is not named yet. Recommends Q1 C, with A as the working figure.* Added 2026-12-20, after the snapshot.
  - **Asked of you (lead):** Q1, how to read the 0.2 mm skull-vibration nystagmus amplitude the 1.2 G ceiling is computed from (peak A, peak-to-peak B, or not transferable C); Q2 (with Systems), each of the ten proposed limits L1 to L10, yes or no; Q5, the exclusions for the [instructions for use](../../GLOSSARY.md#ifu).
  - **With:** Systems on Q2 and Q3 (a safety-MCU enable line for the pad); the principal on Q4 (refusal or acknowledgement past the session limit).
- [ ] **`OI-ACC-14`**, what the draft pad tolerability study does not yet test: [oi-acc-14-vibpad-study-gaps.md](../oi-acc-14-vibpad-study-gaps.md). *SENT 2026-12-20 to Clinical (GitHub #31); the reviewer is not named yet. Recommends Q1 B, Q2 A, Q3 A, Q4 B, Q5 A, Q6 A, Q7 A.* Added 2026-12-20, after the snapshot.
  - **Asked of you (lead):** Q1 to Q7, one per gap in `NP-CLIN-VIBPAD-001` §16 C12 to C18: repeated daily use; the contact force; whether 0.6 G is felt; acceleration at the skin on a head; an onset rating for the 2 s ramp; a standing balance test after the drive; how a bench driver is stopped.
  - **With:** EE on Q7.
- [ ] **`OI-IFU-07`**, [T1](../../GLOSSARY.md#t1) contraindications: [oi-ifu-07-t1-contraindications.md](../oi-ifu-07-t1-contraindications.md). *DRAFT, ready to send.*
  - **Asked of you:** Q1, is the `NP-RM-001` §6.1 list right and complete; Q2, what a user must be told per modality; Q3 (with Risk), a safe listening level; Q5, skin type.
  - **Others:** Regulatory (Q4).
- [ ] **`OI-NPPS-IRLT-01`** (2), whether the RISK-03 opinion must also cover retinal [PBM](../../GLOSSARY.md#pbm): [oi-npps-irlt-01-retinal-pbm-opinion-scope.md](../oi-npps-irlt-01-retinal-pbm-opinion-scope.md). *DRAFT, not sent.* Added 2026-12-10, after the snapshot. **Consulted.**
  - **Asked of you:** on Q1, what retinal PBM is for, and whether any protocol needs it before the opinion.
  - **Lead:** Regulatory, with Safety.
- [ ] **`OI-NPPS-LIMITS-01`**, the stroke protocol at 30 Hz: [oi-npps-limits-01-stroke-protocol-30hz.md](../oi-npps-limits-01-stroke-protocol-30hz.md). *DRAFT, ready to send; recommends A.*
  - **Asked of you:** re-cite the shipped [taVNS](../../GLOSSARY.md#tavns) stroke protocol to auricular evidence at or below 25 Hz (A), keep 30 Hz and withdraw it (B), or establish that 25 Hz is adequate and keep it there (C). The `OI-VNSCLIP-08` ruling does not answer this, and neither does the item's photic half, decided 2026-11-26.
- [ ] **`OI-NPPS-VNS-01`** (a), the movement cue: [oi-npps-vns-01-movement-cue.md](../oi-npps-vns-01-movement-cue.md). *DRAFT, ready to send.*
  - **Asked of you:** Q1 to Q4 (where the cue for paired stimulation comes from, what the signed descriptor bounds, what happens when a cue is missed, doubled or lost); Q4, the latency the therapy needs and how reliable detection must be, is the clinical adviser's in particular.
  - **With:** Firmware (hub) and Safety.
- [ ] **`OI-NPPS-VNS-01`**, right-ear and bilateral auricular VNS: [oi-npps-vns-01-right-and-bilateral-side.md](../oi-npps-vns-01-right-and-bilateral-side.md). *DRAFT, ready to send; recommends B.*
  - **Asked of you, as adviser to Risk:** refuse right and bilateral (A), allow with a warning the clinician acknowledges (B), or allow ungated (C); and whether a right-ear ruling depends on current.
  - **Lead:** Risk.
- [ ] **`OI-PRIV-86`**, an injury or symptom reported in a warranty claim: [oi-priv-86-injury-report-route.md](../oi-priv-86-injury-report-route.md). *Q1 to Q4 answered 2026-12-09 by the principal; your step-6 wording is still owed, now `OI-PMS-07` (`NP-PMS-001` §3.3), and until you approve it those sentences are not said.*
  - **Asked of you:** the wording of step 6 of the draft support instruction (§6), marked "Clinical to approve": asking the person not to use the helmet until Quality has been in touch, and to get medical help if they need it. "What to send back" asks for it; the addressee line does not name Clinical.
  - **Lead:** the principal.
- [ ] **`OI-RISK2-06`**, the clinical question for hazard 25-d: [oi-risk2-06-clinical-question.md](../oi-risk2-06-clinical-question.md). *DRAFT, not sent.*
  - **Asked of you:** should a cervical cardiac cutoff also withhold auricular VNS from the same person: no (A), yes (B), or conditionally (C)? It can be answered together with `OI-RISK2-09`.
- [ ] **`OI-RISK2-09`**, cardiac detection adequacy: [oi-risk2-09-cvns-detection-adequacy.md](../oi-risk2-09-cvns-detection-adequacy.md). *DRAFT, not sent.*
  - **Asked of you:** is `REQ-CVNS-09`'s cardiac detection requirement clinically adequate for cervical VNS? Sub-questions (a) to (e).
- [ ] **`OI-SIMFW-35`**, the uncommitted compaction: [oi-simfw-35-uncommitted-compaction.md](../oi-simfw-35-uncommitted-compaction.md). *DRAFT, not sent.* **Clinical/HFE, optional.**
  - **Asked of you:** §2 Q2, is the person told why cervical VNS is withheld?
  - **Lead:** the safety MCU owner, with Risk.
- [ ] **`OI-VNSCLIP-09`**, the auricular current ceiling: [oi-vnsclip-09-current-ceiling.md](../oi-vnsclip-09-current-ceiling.md). *DRAFT, ready to send.*
  - **Asked of you:** Q1 to Q4: does the clip need a current ceiling, in what quantity, enforced where? The 40 mA figure is a stop-gap with no hazard named.
  - **With:** Risk.
- [ ] **`OI-ZONE-01`**, the safety zones: [oi-zone-01-safety-zones.md](../oi-zone-01-safety-zones.md). *DRAFT, ready to send.*
  - **Asked of you:** Part A, Q1 to Q3: are the placeholder boundaries acceptable as app-side advisories, should any danger boundary be on the safety MCU, is the acknowledgement design acceptable?
  - **With:** Risk. Part B is a device run.
- [ ] **`OI-FWHUB-42`**, the control that starts an [Autonomous session](../../GLOSSARY.md#autonomous): [oi-fwhub-42-run-control.md](../oi-fwhub-42-run-control.md). *DRAFT, not sent; recommends Q1 B, Q4 A (GitHub #1405).* Added 2026-12-11, after the snapshot.
  - **Asked of you (or human factors):** the actuation pattern that starts a session (Q1) and whether the control also stops one (Q4).
  - **Lead:** the principal (Q1); EE, ME and Firmware.
- [ ] **`OI-HEXTILE-06`** and **`OI-PWR-07`**, socket population and a whole-vault low-irradiance mode: [oi-hextile-06-socket-population.md](../oi-hextile-06-socket-population.md). *DRAFT, not sent; recommends deciding Q2 before Q1 (GitHub #1413). It sets no cost or price figure.* Added 2026-12-11, after the snapshot.
  - **Asked of you (with Product):** Q2, whether a whole-vault low-irradiance mode is a named non-dose feature (coverage, comfort or maintenance), never a dose claim.
  - **Lead:** the principal.
- [ ] **`OI-ACC-12`** (C1 to C11), what Clinical sets in the pad tolerability study protocol: [oi-acc-12-study-clinical-items.md](../oi-acc-12-study-clinical-items.md). *SENT 2026-12-21 to Clinical on GitHub #31; the reviewer is not named yet.* Added 2026-12-21, after the snapshot.
  - **Asked of you:** each of C1 to C11 in `NP-CLIN-VIBPAD-001` §16 (n, pass criteria, site, cost, instruments, age range and exclusion windows, stopping thresholds, schedule, analysis parameters, sides and control frequency, masking), or acceptance of the draft's proposal, with its source.
  - **With:** Safety on C7. C3 waits on Regulatory's Q-R1 Q3; C12 to C18 are `OI-ACC-14`, listed separately.
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-01`, the pad's vestibular hazard: [oi-acc-12-risk-vibpad-01-rating.md](../oi-acc-12-risk-vibpad-01-rating.md). *SENT 2026-12-21 to Clinical and Safety on GitHub #31; not named yet.* Added 2026-12-21, after the snapshot.
  - **Asked of you (with Safety):** Q1 to Q4: which harms are rated (symptoms, and a fall), how the per-device probability scale reads for a per-session symptom, each row's severity, probability and result initial and residual, with the undiagnosed-asymmetry residual stated, and whether to rate now and re-rate after the study.
  - **Approval:** the Quality Lead (`NP-RM-001` §8.2).
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-02`, the skin at the pad's contact: [oi-acc-12-risk-vibpad-02-rating.md](../oi-acc-12-risk-vibpad-02-rating.md). *SENT 2026-12-22 to Clinical and Safety on GitHub #31; not named yet.* Added 2026-12-22, after the snapshot.
  - **Asked of you (with Safety):** Q1 to Q4: which harms are rated (vibration and pressure, the material, heat), how the per-device probability scale reads for a per-session event (as `RISK-VIBPAD-01` Q2), each row's severity, probability and result initial and residual, whether to raise an [open item](../../GLOSSARY.md#open-item) for the face's [ISO 10993-1](../../GLOSSARY.md#iso-10993-1) evaluation, and whether to rate now and re-rate later.
  - **Approval:** the Quality Lead (`NP-RM-001` §8.2).

## Partly answered: what is left for you (4)

- [ ] **`OI-FWHUB-29`** (C), the photoparoxysmal detection criterion: [oi-fwhub-29-c-detection-criterion.md](../oi-fwhub-29-c-detection-criterion.md). *Items 1, 4, 5 and 6 ruled by the principal 2026-11-05. SENT 2026-12-23 (GitHub #848); the reviewer is not named yet.*
  - **Left for you:** item 2 (the acceptable miss and false-halt rates), item 3 (the source for the zone's bounds, or others) and a check of the criterion against the 2001 paper. Since the file was written the principal has sourced the zone and moved it to 1 to 65 Hz (`OI-FWHUB-37`, 2026-11-25; `OI-FWHUB-38`, 2026-11-30; `OI-FWHUB-40`, 2026-12-07); the file does not say whether that settles item 3.
  - **With:** Risk and FW Hub / Safety.
- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you:** the rest of Q2, addressed to Clinical with FW Hub: should a cervical descriptor whose `ramp_s` or `baseline_req` differ from what the driver does be refused?
- [x] **`OI-FWHUB-40`**, the photic refusal's upper edge: [oi-fwhub-40-photic-zone-edges.md](../oi-fwhub-40-photic-zone-edges.md). *ANSWERED 2026-12-07 by the principal: B, the upper edge is 65 Hz; the lower edge answered 2026-11-29 (1 Hz).*
  - **Left for you, as the clinical reviewer:** should the goggles' refusal reach 65 Hz rather than 60 (A keep 60, B raise to 65 now, C keep 60 until the 2005 review is read, recommended)?
  - **Lead:** the principal, with the risk owner.
- [ ] **`OI-HLIM-02`**, health or hardware limit: [oi-hlim-02-health-or-hardware-limit.md](../oi-hlim-02-health-or-hardware-limit.md). *Filled 2026-11-13 by the principal's direction, not by a reviewer. SENT 2026-12-08 to Clinical, with Risk and Regulatory (GitHub #563); the reviewers are not named yet.*
  - **Left for you:** confirm or correct each row of Tables A and B and question Q-C (limits across modalities), with a source for each.
  - **With:** Risk and Regulatory.
- [ ] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *PARTLY ANSWERED 2026-12-08 by the user: A for Q1 to Q5.*
  - **Left for you:** with Regulatory, the wording of Q5's statement (brief §4, and the clinician's version) before it enters the eleven locales. The user answered Q5 A on 2026-12-08: the statement goes on the clinician grant, research consent screen S2 and the clinician's view.
  - **Others:** the principal (lead, Q1 to Q5); Firmware and the cryptography reviewer (Q1, Q3); the Privacy Lead (Q2, Q4).

## Noted, not counted

- **`OI-NPPS-CLAMP-01`** ([oi-npps-clamp-01-refused-library-and-resolution.md](../oi-npps-clamp-01-refused-library-and-resolution.md)): no clinical addressee is named; the file says Q1 (the nine refused [CW](../../GLOSSARY.md#cw) protocols) may need one.
- **`OI-SIMFW-27`** ([oi-simfw-27-interruption-policy.md](../oi-simfw-27-interruption-policy.md)): the addressee line names Clinical/HFE "where marked"; no question is marked for them.
- **`OI-PRIV-83`** (1) ([oi-priv-83-per-person-safety-controls.md](../oi-priv-83-per-person-safety-controls.md)), partly answered: the screening list was asked of you under the answers of 2026-12-03; the user's answers of 2026-12-04 replaced Q2 with option B, which names cervical VNS and TMS itself, so nothing is left for you.

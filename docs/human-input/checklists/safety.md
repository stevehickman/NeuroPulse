# Checklist: Safety

**Who:** the requests name three safety roles, and each entry says which it asks: the **safety lead**, the **embedded
safety team**, and the **[safety MCU](../../GLOSSARY.md#safety-mcu) owner** (`SW-01`, [IEC 62304](../../GLOSSARY.md#iec-62304) Class C). No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (26)

- [ ] **`OI-CVNS-13`**, the nuisance cutoff rate: [oi-cvns-13-nuisance-cutoff-rate.md](../oi-cvns-13-nuisance-cutoff-rate.md). *DRAFT, not sent.* **Embedded safety team.**
  - **Asked of you:** question 2, measure the missed and split R-peak detection rates at `RPEAK_IN` on real A13 hardware.
  - **Others:** Clinical sets the acceptable rate (question 1).
- [ ] **`OI-FMEA-08`**, the charge cutoff and the [tDCS](../../GLOSSARY.md#tdcs) ramp: [oi-fmea-08-charge-cutoff-ramp.md](../oi-fmea-08-charge-cutoff-ramp.md). *DRAFT, not sent; recommends Q1 yes, Q2 B, Q3 (b). SAFETY-SENSITIVE.* Added 2026-12-10, after the snapshot. **Safety MCU owner (lead).**
  - **Asked of you:** Q1, is the question confined to the DC class (tDCS, [HD-tDCS](../../GLOSSARY.md#hd-tdcs))? Q2, a Class C margin with a ramp to zero then a latch (A), or a charge cutoff abrupt by design, with the 30 s ramp binding only a person's stop and pause (B)? Q4, only if A: the margin derived per channel from current, ramp, area and ceiling (no fixed 95 %), how the ramp request reaches the hub (the reply's status byte has no free bit), what the rest of the session does during the ramp, and what bounds the ramp.
  - **With:** the Quality Lead (Q2, Q3); Risk consulted on Q5.
- [ ] **`OI-FWHUB-28`**, the app's stop latency: [oi-fwhub-28-app-stop-latency.md](../oi-fwhub-28-app-stop-latency.md). *SENT 2026-12-22 to Risk, with the safety MCU's owner (GitHub #848); not named yet.* **Safety MCU owner.**
  - **Asked of you:** with Risk (lead) and Clinical/HFE, does the app's Stop or Pause need a latency bound (A, B, or an out-of-cycle heartbeat, C)?
- [ ] **`OI-FWHUB-36`**, the device-only [electrode impedance](../../GLOSSARY.md#electrode-impedance) test: [oi-fwhub-36-device-only-impedance-test.md](../oi-fwhub-36-device-only-impedance-test.md). *DRAFT, not sent.* **Safety MCU owner.**
  - **Asked of you:** Q3, where pass or fail is decided: the in-session gate unchanged (A, recommended, with two loads per channel), the safety MCU returning ohms to the hub (B, a Class C change), or the safety MCU reading the presence signal itself (C, the largest Class C change).
  - **Lead:** Electrical and Mechanical Engineering (Q1, Q2, Q4, Q5).
- [ ] **`OI-HLIM-18`**, Rossi 2009's [TMS](../../GLOSSARY.md#tms) train tables: [oi-hlim-18-rossi-tms-train-tables.md](../oi-hlim-18-rossi-tms-train-tables.md). *DRAFT, not sent; recommends no option (GitHub #563, #569).* Added 2026-12-26, after the snapshot. **Safety lead.**
  - **Asked of you (with Clinical and Regulatory):** Q1, are Tables 4 and 5 the patient-facing control on a TMS train that `OI-TMS-03` says is missing, and in which form: a refusal before signing (A), an acknowledgement (B), a warning (C), or not adopted with the reason (D)? And is a check in the app before signing enough by itself, when nothing below the app reads a train today?
  - **With:** Clinical, who leads Q2 and Q3; Regulatory on Q1; [the principal](../../GLOSSARY.md#the-principal) rules.
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. **Safety.**
  - **Asked of you:** (f), who writes the table of immutable rules and where each is enforced (recommended: Safety, with Software tracing each row to the code), and whether each missing rule goes into the compiler or the pre-signing check (`OI-HEXTILE-31`).
  - **Lead:** Software Engineering, with Hardware Engineering.
- [ ] **`OI-NPPS-IRLT-01`** (2), whether the RISK-03 opinion must also cover retinal [PBM](../../GLOSSARY.md#pbm): [oi-npps-irlt-01-retinal-pbm-opinion-scope.md](../oi-npps-irlt-01-retinal-pbm-opinion-scope.md). *DRAFT, not sent; recommends Q2 (a) A and Q2 (b) B.* Added 2026-12-10, after the snapshot. **Safety.**
  - **Asked of you:** Q1 with Regulatory, is retinal PBM's exposure the one the [IRLT](../../GLOSSARY.md#irlt) gate exists for? Q2 (a), does the compiler's fixed 50 % level stand as a recorded default (`UC-380`)? Q2 (b), should the compiler write 808 nm, which is what the hub drives?
  - **Lead:** Regulatory on Q1; Clinical consulted.
- [ ] **`OI-NPPS-VNS-01`** (a), the movement cue: [oi-npps-vns-01-movement-cue.md](../oi-npps-vns-01-movement-cue.md). *DRAFT, ready to send.* **Safety.**
  - **Asked of you:** with Firmware (hub) and a clinical adviser, Q1 to Q4: the cue's source, what the descriptor bounds, what happens when a cue is wrong, the latency and reliability needed.
- [ ] **`OI-PRIV-25`**, the cutoff-log erasure: [oi-priv-25-safety-mcu-cutoff-log-erasure.md](../oi-priv-25-safety-mcu-cutoff-log-erasure.md). *DRAFT, not sent; recommends Q1 A, Q2 yes, Q3 A.* **The RISK-25 owner.**
  - **Asked of you:** with the Quality Lead and [the principal](../../GLOSSARY.md#the-principal), Q1 (what a factory reset does to the cutoff log), Q2 ([RDP](../../GLOSSARY.md#rdp) in production), Q3 (option B as well).
- [ ] **`OI-PWRSRC-11`**, the hub's hold-up: [oi-pwrsrc-11-hub-hold-up.md](../oi-pwrsrc-11-hub-hold-up.md). *DRAFT, ready to send.* **Safety lead.**
  - **Asked of you:** with the EE lead, what the outputs do when the last power source goes, the acceptance criterion, the bench measurement, and what `IFU-01` may say. It gates the cable-pull instruction.
- [ ] **`OI-PWRSRC-15`**, the charger key: [oi-pwrsrc-15-charger-key.md](../oi-pwrsrc-15-charger-key.md). *DRAFT, ready to send.* **Safety.**
  - **Asked of you:** Q2 (D-6), with the principal: is the arbitration-in-hardware decision taken (three small Class C elements on the safety MCU: a latched `PWR_ADEQUATE`, a time-at-limit counter and the entitlement check)? The sender found no logged ruling.
- [ ] **`OI-SIMFW-04`** (a), the twin's clock domains: [oi-simfw-04-clock-domains.md](../oi-simfw-04-clock-domains.md). *DRAFT, not sent.* **Safety MCU owner.**
  - **Asked of you:** Q2, which offsets and spreads are the named scenarios and where their figures come from.
  - **Lead:** the principal.
- [ ] **`OI-SIMFW-24`**, the thermal divider on the bench: [oi-simfw-24-thermal-divider-bench.md](../oi-simfw-24-thermal-divider-bench.md). *DRAFT, not sent.* **Safety MCU owner.**
  - **Asked of you:** with the bench owner (lead) and EE, measure the [NTC](../../GLOSSARY.md#ntc) sense circuit: is it the stated one? The table was regenerated from the stated circuit on 2026-11-29 (it now cuts above a true 61.0 °C and re-arms at 55.0 °C), in a [pull request](../../GLOSSARY.md#pull-request) that waits on your review (Class C) and on this bench.
- [ ] **`OI-SIMFW-32`**, the restored [fault latch](../../GLOSSARY.md#fault-latch): [oi-simfw-32-restored-fault-latch.md](../oi-simfw-32-restored-fault-latch.md). *DRAFT, not sent; recommends Q1 A, Q2 A.* **Safety MCU owner (lead).**
  - **Asked of you:** with Risk, should a fault restored after a warm reset keep its slot, and is power-on the only clear?
- [ ] **`OI-SIMFW-33`**, recovery from the signature lock: [oi-simfw-33-signature-lock-recovery.md](../oi-simfw-33-signature-lock-recovery.md). *DRAFT, not sent; recommends Q1 B, Q2 A.* **Safety MCU owner (lead).**
  - **Asked of you:** with Risk, what ends the three-failure signature lock (power-on, or a good signature as built), and is a corrupt-frame fault recoverable at a session start?
- [ ] **`OI-SIMFW-34`**, trust in the charge monitor's inputs: [oi-simfw-34-charge-monitor-trust.md](../oi-simfw-34-charge-monitor-trust.md). *DRAFT, not sent; recommends option D.* **Safety MCU owner.**
  - **Asked of you:** jointly with the principal, and with Risk, is the hub trusted for the electrode area and phase the charge monitor uses?
- [ ] **`OI-SIMFW-35`**, the uncommitted compaction: [oi-simfw-35-uncommitted-compaction.md](../oi-simfw-35-uncommitted-compaction.md). *DRAFT, not sent; recommends option A.* **Safety MCU owner (lead).**
  - **Asked of you:** with Risk, is withholding [cervical VNS](../../GLOSSARY.md#tcvns) from every user after a compaction that lost its COMMIT intended? Clinical/HFE has the optional §2 Q2.
- [ ] **`OI-SIMFW-41`**, the open NTC: [oi-simfw-41-open-ntc.md](../oi-simfw-41-open-ntc.md). *DRAFT, not sent; recommends option B.* **Safety MCU owner (lead).**
  - **Asked of you:** with Risk, must an open NTC be detected?
- [ ] **`OI-SW03-01`**, the app's [software safety class](../../GLOSSARY.md#software-safety-class): [oi-sw03-01-app-safety-class.md](../oi-sw03-01-app-safety-class.md). *DRAFT, ready to send.* **Safety.**
  - **Asked of you:** with Quality, Q1 to Q4: is Class B still right for the companion app and the shared core?
- [ ] **`OI-SW03-01`** (evidence), the refusal-independence table: [oi-sw03-01-refusal-independence-table.md](../oi-sw03-01-refusal-independence-table.md). *DRAFT, not sent.* **Safety.**
  - **Asked of you:** with Quality, correct the 31-row reading of what in [SW-01](../../GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) or SW-02 independently enforces each refusal, and rule each "app only" row a gap or an accepted residual risk.
- [ ] **`OI-UPG-08`**, scoping the factory step: [oi-upg-08-factory-step-scoping.md](../oi-upg-08-factory-step-scoping.md). *DRAFT, ready to send.* **Safety firmware.**
  - **Asked of you:** with the principal, Manufacturing, Security and Quality, the seven decisions. The file does not split them by owner; the one closest to the safety firmware is Q7, whether the placeholder key may be replaced by a production key before a silicon run of the lock (read-out protection, step 7).
- [ ] **`OI-FWHUB-42`**, the control that starts an [Autonomous session](../../GLOSSARY.md#autonomous): [oi-fwhub-42-run-control.md](../oi-fwhub-42-run-control.md). *DRAFT, not sent; recommends Q1 B, Q4 A (GitHub #1405).* Added 2026-12-11, after the snapshot.
  - **Asked of you:** Q3, with Firmware, confirm what each Autonomous run checks again (every admission check but the upload challenge, and the helmet's state now).
  - **Lead:** the principal (Q1); Firmware (Q2 to Q4).
- [ ] **`OI-FWHUB-50`**, the safety MCU's signature check and the protocol that runs: [oi-fwhub-50-signature-binds-protocol.md](../oi-fwhub-50-signature-binds-protocol.md). *DRAFT, not sent; recommends Q1 A (GitHub #1408). Safety-sensitive: options A and B change Class C code.* Added 2026-12-11, after the snapshot.
  - **Asked of you:** Q4, which hazard this is recorded against and whether any residual is acceptable before Q1 is built. The safety MCU owner also answers Q1 to Q3, with hub firmware.
  - **With:** hub firmware and the safety MCU firmware owner.
- [ ] **`OI-NPPS-COMP-01`**, the merged-result ceilings and the two refused composites: [oi-npps-comp-01-merged-ceiling-and-refused-composites.md](../oi-npps-comp-01-merged-ceiling-and-refused-composites.md). *DRAFT, not sent; recommends Q6 C, Q7 B (GitHub #1412).* Added 2026-12-11, after the snapshot.
  - **Asked of you (with Quality):** Q1 to Q5 of the merged-result ceiling review: merging PBM channels from two layers before the sum check exists, the averaging window, where the check lives, the hazard record, and whether the charge and visual limits need anything composite-specific.
  - **Others:** the principal (Q6, Q7).
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-01`, the pad's vestibular hazard: [oi-acc-12-risk-vibpad-01-rating.md](../oi-acc-12-risk-vibpad-01-rating.md). *SENT 2026-12-21 to Clinical and Safety on GitHub #31; not named yet.* Added 2026-12-21, after the snapshot. **Safety lead.**
  - **Asked of you (with Clinical):** Q1 to Q4, as for Clinical; an [ALARP](../../GLOSSARY.md#alarp) result names the options considered, a safety-MCU enable line for the pad among them (`OI-HLIM-15` Q3).
  - **Approval:** the Quality Lead (`NP-RM-001` §8.2).
- [ ] **`OI-ACC-12`**, the rating of `RISK-VIBPAD-02`, the skin at the pad's contact: [oi-acc-12-risk-vibpad-02-rating.md](../oi-acc-12-risk-vibpad-02-rating.md). *SENT 2026-12-22 to Clinical and Safety on GitHub #31; not named yet.* Added 2026-12-22, after the snapshot. **Safety lead.**
  - **Asked of you (with Clinical):** Q1 to Q4, as for Clinical; for the heat row, whether the fault case (DC stuck on the coil) is rated as its own sequence and what counts as its control.
  - **Approval:** the Quality Lead (`NP-RM-001` §8.2).

## Partly answered: what is left for you (4)

- [ ] **`OI-FWHUB-29`** (C), the [photoparoxysmal](../../GLOSSARY.md#photoparoxysmal-response) detection criterion: [oi-fwhub-29-c-detection-criterion.md](../oi-fwhub-29-c-detection-criterion.md). *Items 1, 4, 5 and 6 ruled 2026-11-05. SENT 2026-12-23 to Clinical, with Risk and FW Hub / Safety (GitHub #848); not named yet.* **FW Hub / Safety.**
  - **Left for you:** with Clinical (lead) and Risk, item 2 (the rates) and item 3 (the source of the zone's bounds; the principal has since sourced the zone and moved it to 1 to 65 Hz, `OI-FWHUB-37`, `OI-FWHUB-38`, `OI-FWHUB-40`).
- [ ] **`OI-PRIV-29`**, the active-user tag: [oi-priv-29-active-user-tag-safety.md](../oi-priv-29-active-user-tag-safety.md). *Q2 answered 2026-11-23; Q1 DRAFT, not sent.* **Embedded safety team.**
  - **Left for you:** Q1, with the Quality Lead: does hazard 25-c still hold when any encrypted central can name an active-user tag? If the answer reopens the per-user scope decision of 2026-09-22, the principal is asked too.
- [ ] **`OI-PRIV-83`** (1), per-person safety controls in guest sessions: [oi-priv-83-per-person-safety-controls.md](../oi-priv-83-per-person-safety-controls.md). *PARTLY ANSWERED 2026-12-04, replacing 2026-12-03.* **Embedded safety team.**
  - **Left for you:** with the Quality Lead, the risk owner's view on Q1 and Q2, which change the analysis of `NP-RISK-002` hazard 25-c. Q1's ruling (the hub tells the safety MCU "no user" at power-on and when the app link drops) is a Class C change. Under Q2 B, app-less sessions keep cervical VNS and [TMS](../../GLOSSARY.md#tms) never runs app-less.
- [ ] **`OI-SIMFW-27`**, the interruption policy: [oi-simfw-27-interruption-policy.md](../oi-simfw-27-interruption-policy.md). *PARTLY ANSWERED 2026-11-10 (Q1 to Q8, by the principal); its premise corrected 2026-12-12: a stop cuts tDCS at once, and only a pause ramps it (PR-4).* **Safety MCU owner.**
  - **Left for you:** review the principal's answers to Q1 to Q8 (not yet sent to you; you may still object), the parameter values, and Q9: how `DI-SAFE-02` and `DI-SAFE-09` read once the policy is accepted (recommends A, amend them).
  - **With:** Risk.

## Answered, review still owed (2)

- [ ] **`OI-FWHUB-35`** (d), the declared-phase clamp: [oi-fwhub-35-safety-mcu-phase-clamp-proposal.md](../oi-fwhub-35-safety-mcu-phase-clamp-proposal.md). *ANSWERED 2026-11-11 by the principal: option C, the clamp removed and a compile-time check added (built).* **Safety MCU owner.**
  - **Owed by you:** the review, and the rest of the Class C change control (`NP-FW-HUB-001` `OI-FWHUB-35` (d)).
- [ ] **`OI-FWHUB-53`**, who may confirm [cervical VNS](../../GLOSSARY.md#tcvns) re-enable: [oi-fwhub-53-reenable-confirm-sender.md](../oi-fwhub-53-reenable-confirm-sender.md). *ANSWERED 2026-12-15 by the user: Q1, the app whose protocol key signed the running session or a physical action on the helmet (`REQ-FWHUB-138`, not built); Q2, keep accepting until then (GitHub #1476).* **Safety lead.**
  - **Owed by you:** with the Quality Lead, the review of `NP-RISK-002` RISK-25 control C3 as now recorded, and of the residual while any encrypted central can still confirm.

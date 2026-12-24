# Checklist: Risk

**Who:** the risk lead or reviewer ([ISO 14971](../../GLOSSARY.md#iso-14971), `NP-RM-001`), the risk owner where a request names one. No name is
assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (15)

- [ ] **`OI-FMEA-08`**, the charge cutoff and the [tDCS](../../GLOSSARY.md#tdcs) ramp: [oi-fmea-08-charge-cutoff-ramp.md](../oi-fmea-08-charge-cutoff-ramp.md). *DRAFT, not sent; recommends Q1 yes, Q2 B, Q3 (b). SAFETY-SENSITIVE.* Added 2026-12-10, after the snapshot. **Consulted on Q5.**
  - **Asked of you:** Q5, does the effect chosen need a hazard row? Under B, tDCS and every other modality stop at once mid-protocol; under A, current continues for up to the ramp time after the margin, under the hub's control. No row in `NP-RM-001` or `NP-RISK-002` to `-004` names either effect. Yes, with severity and probability left to you, or no, with the reason.
  - **Lead:** the [safety MCU](../../GLOSSARY.md#safety-mcu) owner, with the Quality Lead.
- [ ] **`OI-FWHUB-28`**, the app's stop latency: [oi-fwhub-28-app-stop-latency.md](../oi-fwhub-28-app-stop-latency.md). *SENT 2026-12-22 (GitHub #848); the reviewer is not named yet.*
  - **Asked of you (lead):** does the app's Stop or Pause need a latency bound, and from which hazard: no bound, recording the timing (A), a bound from a named hazard (B), or an out-of-cycle heartbeat (C)?
  - **With:** Clinical/HFE and the safety MCU owner.
- [ ] **`OI-IFU-07`**, [T1](../../GLOSSARY.md#t1) contraindications: [oi-ifu-07-t1-contraindications.md](../oi-ifu-07-t1-contraindications.md). *DRAFT, ready to send.*
  - **Asked of you:** Q3 with Clinical: is there a safe listening level to state for the audio modality?
- [ ] **`OI-IFU-09`**, body-contact cleaning: [oi-ifu-09-body-contact-cleaning.md](../oi-ifu-09-body-contact-cleaning.md). *DRAFT, ready to send.*
  - **Asked of you:** Q3, the nasal probe, the one mucosal contact.
  - **Others:** Regulatory (Q1 with [the principal](../../GLOSSARY.md#the-principal), Q2, Q4).
- [ ] **`OI-LFS-15`**, replicated records and emission limits: [oi-lfs-15-replicated-records-and-emission.md](../oi-lfs-15-replicated-records-and-emission.md). *DRAFT, not sent.*
  - **Asked of you:** Q2, with the Quality Lead: the [photoparoxysmal](../../GLOSSARY.md#photoparoxysmal-response) detector's manual override is a `REPLICATED` record that can come back as its previous copy, so an override the owner cleared can return. Is that a hazard to control before the evidence level is raised: not applied from storage (A), a `RISK-LFS-09` row now and a control later (B), or accepted (C, which needs a Risk rating)?
  - **Lead:** Firmware (`NP-SOUP-LFS-001`'s owner).
- [ ] **`OI-NPPS-VNS-01`**, right-ear and bilateral [auricular VNS](../../GLOSSARY.md#tavns): [oi-npps-vns-01-right-and-bilateral-side.md](../oi-npps-vns-01-right-and-bilateral-side.md). *DRAFT, ready to send; recommends B.*
  - **Asked of you (lead):** refuse right and bilateral (A), allow with a warning the clinician acknowledges (B), or allow ungated (C).
  - **With:** a clinical adviser.
- [ ] **`OI-SIMFW-21`** (1), the sleeve re-check trigger: [oi-simfw-21-sleeve-recheck-trigger.md](../oi-simfw-21-sleeve-recheck-trigger.md). *DRAFT, not sent; recommends option A.*
  - **Asked of you:** with the principal (lead) and Firmware, when the intranasal driver must re-read the sleeve authentication and contact.
- [ ] **`OI-SIMFW-32`**, the restored [fault latch](../../GLOSSARY.md#fault-latch): [oi-simfw-32-restored-fault-latch.md](../oi-simfw-32-restored-fault-latch.md). *DRAFT, not sent; recommends Q1 A, Q2 A.*
  - **Asked of you:** with the safety MCU owner (lead), should a fault restored after a warm reset keep its slot, and is power-on the only clear?
- [ ] **`OI-SIMFW-33`**, recovery from the signature lock: [oi-simfw-33-signature-lock-recovery.md](../oi-simfw-33-signature-lock-recovery.md). *DRAFT, not sent; recommends Q1 B, Q2 A.*
  - **Asked of you:** with the safety MCU owner (lead), what ends the three-failure signature lock, and is a corrupt-frame fault recoverable at a session start?
- [ ] **`OI-SIMFW-34`**, trust in the charge monitor's inputs: [oi-simfw-34-charge-monitor-trust.md](../oi-simfw-34-charge-monitor-trust.md). *DRAFT, not sent; recommends option D.*
  - **Asked of you:** with the safety MCU owner and the principal, is the hub trusted for the electrode area and phase the charge monitor uses?
- [ ] **`OI-SIMFW-35`**, the uncommitted compaction: [oi-simfw-35-uncommitted-compaction.md](../oi-simfw-35-uncommitted-compaction.md). *DRAFT, not sent; recommends option A.*
  - **Asked of you:** with the safety MCU owner (lead), is withholding [cervical VNS](../../GLOSSARY.md#tcvns) from every user after a compaction that lost its COMMIT intended?
- [ ] **`OI-PRIV-106`**, the recall block's design (`REQ-WARR-10`): [oi-priv-106-recall-block-design.md](../oi-priv-106-recall-block-design.md). *PARTLY ANSWERED 2026-12-09 by the user (§14); your R2 is still open.* Added 2026-12-09, after the snapshot.
  - **Asked of you:** R2 (§6.3): is the recall check a risk control under ISO 14971 for the defect it blocks? Since 2026-12-09 the check lives in the updated app only (brief §14), so the question is whether an app-side check, which an autonomous helmet or an older app bypasses, is an acceptable control, and at what [software safety class](../../GLOSSARY.md#software-safety-class).
- [ ] **`OI-SIMFW-41`**, the open [NTC](../../GLOSSARY.md#ntc): [oi-simfw-41-open-ntc.md](../oi-simfw-41-open-ntc.md). *DRAFT, not sent; recommends option B.*
  - **Asked of you:** with the safety MCU owner (lead), must an open NTC be detected? `FMEA-M04-02` claims the control; `REQ-SW01-05` and a passing test pin its absence.
- [ ] **`OI-VNSCLIP-09`**, the auricular current ceiling: [oi-vnsclip-09-current-ceiling.md](../oi-vnsclip-09-current-ceiling.md). *DRAFT, ready to send.*
  - **Asked of you:** with Clinical, Q1 to Q4: does the clip need a current ceiling, in what quantity, enforced where?
- [ ] **`OI-ZONE-01`**, the safety zones: [oi-zone-01-safety-zones.md](../oi-zone-01-safety-zones.md). *DRAFT, ready to send.*
  - **Asked of you:** with Clinical, Part A, Q1 to Q3 (the placeholder boundaries as app-side advisories, a danger boundary on the safety MCU, the acknowledgement design).

## Partly answered: what is left for you (4)

- [ ] **`OI-FWHUB-29`** (C), the photoparoxysmal detection criterion: [oi-fwhub-29-c-detection-criterion.md](../oi-fwhub-29-c-detection-criterion.md). *Items 1, 4, 5 and 6 ruled 2026-11-05. SENT 2026-12-23 to Clinical, with Risk and FW Hub / Safety (GitHub #848); not named yet.*
  - **Left for you:** with Clinical (lead) and FW Hub / Safety, item 2 (the acceptable miss and false-halt rates) and item 3 (the source of the zone's bounds). The principal has since sourced the zone and moved it to 1 to 65 Hz (`OI-FWHUB-37`, `OI-FWHUB-38`, `OI-FWHUB-40`); the file does not say whether that settles item 3.
- [x] **`OI-FWHUB-40`**, the photic refusal's upper edge: [oi-fwhub-40-photic-zone-edges.md](../oi-fwhub-40-photic-zone-edges.md). *ANSWERED 2026-12-07 by the principal: B, the upper edge is 65 Hz; the lower edge answered 2026-11-29 (1 Hz).*
  - **Left for you (the risk owner, `NP-RM-001`):** with the principal (lead) and a clinical reviewer, should the refusal reach 65 Hz rather than 60 (A keep 60, B raise to 65 now, C keep 60 until the 2005 review is read, recommended)?
- [ ] **`OI-HLIM-02`**, health or hardware limit: [oi-hlim-02-health-or-hardware-limit.md](../oi-hlim-02-health-or-hardware-limit.md). *Filled 2026-11-13 by the principal's direction, not by a reviewer. SENT 2026-12-08 to Clinical, with Risk and Regulatory (GitHub #563); the reviewers are not named yet.*
  - **Left for you:** with Clinical (lead) and Regulatory, confirm or correct Tables A and B and question Q-C.
- [ ] **`OI-PRIV-83`** (1), per-person safety controls in guest sessions: [oi-priv-83-per-person-safety-controls.md](../oi-priv-83-per-person-safety-controls.md). *PARTLY ANSWERED 2026-12-04, replacing 2026-12-03.*
  - **Left for you (the risk owner):** your view on Q1 and Q2, which the request asked for beside the principal's and which change the analysis of `NP-RISK-002` hazard 25-c; the re-scoring of 25-c after Q1's Class C change; and, under Q2 B, the `NP-RISK-002` risk control for the residual risk that an unscreened person attaches the cervical accessory and runs the stored protocol with no app (left to the [IFU](../../GLOSSARY.md#ifu)).
  - **With:** the embedded safety team and the Quality Lead.
- [ ] **`OI-SIMFW-27`**, the interruption policy: [oi-simfw-27-interruption-policy.md](../oi-simfw-27-interruption-policy.md). *PARTLY ANSWERED 2026-11-10 (Q1 to Q8, by the principal); its premise corrected 2026-12-12: a stop cuts tDCS at once, and only a pause ramps it (PR-4).*
  - **Left for you:** Q9 option A rewords `DI-SAFE-02` and `DI-SAFE-09` to the policy, a design-input change the safety MCU owner and Risk approve; and the review of Q1 to Q8 alongside the owner.

## Noted, not counted

- **`OI-PRIV-24`** ([oi-priv-24-resume-and-the-section-23-exception.md](../oi-priv-24-resume-and-the-section-23-exception.md)), answered: Q3's ruling puts `RISK-HUB-04` in `NP-RISK-004` and leaves its severity and probability to Risk (`NP-RM-001` §8.2). That is Risk's own work; the request is not waiting on it.
- **`OI-PRIV-31`** ([oi-priv-31-protocol-freshness.md](../oi-priv-31-protocol-freshness.md)), answered: its status line says `RISK-HUB-05` in `NP-RISK-004` records the built control and is still to be rated. That is Risk's own work; the request is not waiting on it.

# OI-SVC-09: issue checklist for the three draft service procedures

**Status:** ANSWERED 2026-12-24 (section 6; the recommendations accepted, with three amendments). Written as DRAFT, not sent, and prepared 2026-12-09 as an independent review of `docs/external-facing/service-procedure-intake.md`, `service-procedure-repair.md` and `service-procedure-calibration.md` and the tier documents, checked claim by claim against `docs/reference/service-network.md`, `docs/reference/durability-maintenance.md`, `docs/np_fw_hub_001.md` §2.5, `docs/external-facing/zone-module-placement-guide.md` and `CLAUDE.md` §4.1, §4.2, §5, §23. **`OI-SVC-09` stays open and no procedure is marked issued: both are the service owner's decision.**

**GitHub issue:** #1326 (the issue that raised `OI-SVC-01` to `OI-SVC-09`).

**Asks:** [the principal](../GLOSSARY.md#the-principal) (service owner), with Firmware, Hardware, Quality, Legal and Regulatory where a row names them. Tick a box only when the owner decides it. Not a [controlled document](../GLOSSARY.md#controlled-document) and not a [design input](../GLOSSARY.md#design-input).

## 1. What the review changed in the drafts

Documentation only; no figure was added. Each change makes a draft agree with its sources or removes a step a technician could misread.

| # | Was | Now | Why |
|---|-----|-----|-----|
| C1 | Intake routed a Pro ([T2](../GLOSSARY.md#t2)) or safety-relevant helmet to tier B if it had also been dropped (the dropped row sat above them), and the table named safety reports for Pro units only | Rows are in priority order: safety-relevant or hurt first, then Pro or tier unknown, then the rest; safety reports cover Home and Pro | `service-network-overview.md` rule 5 (2026-12-09) and tier B's "a Pro unit goes to the Depot" |
| C2 | Intake said "tell [NeurOne](../GLOSSARY.md#neurone) the same day by the channel it has given you" | Two business days, to NeurOne support; "same day" withdrawn | "Same day" is in no document and no channel exists (`OI-SVC-08`) |
| C3 | Intake did not forbid saying a helmet was safe, and asked nothing about harm | Do not say it is safe or unsafe to use; do not ask whether it was worn or anyone hurt | The repair rule, applied at the desk; `CLAUDE.md` §18 (no clearance without a hazard decision) |
| C4 | R1 step 7 had the technician check "the placement check passes for a protocol the person owns" and step 8 said not to run a session | Check identification and the sockets-filled count only; never start a protocol to test placement | The only way to see the check is to start a protocol, and a start that is not blocked delivers stimulation |
| C5 | R1 step 5 identified a module by its raised mark | Marks are named as designed and not built; do not rely on them | `zone-module-placement-guide.md` status table |
| C6 | R1 allowed a Pro (T2) plain re-seat at tier B | Every Pro unit goes to the Depot | Tier B, tier C and the intake procedure all say so; no source allows a partner T2 repair |
| C7 | R1 "the fault is in the helmet, not the module" | "not shown to be in the module" | A swap that fails in one socket does not locate the fault |
| C8 | R1 "does not free without effort: stop" with no route | Send it to the Depot | A stop with no destination |
| C9 | R2 said to follow the steps "as far as step 3" | Send the helmet to the Depot; the steps are the shape only | Step 3 needs recovery software that does not exist, and the device build refuses every image until the [RPMB](../GLOSSARY.md#rpmb) key source is built (`np_fw_hub_001.md` §2.5, `OI-PRIV-32`) |
| C10 | R2 "not encrypted by a recorded exception, which is why it carries nothing else" | The one recorded exception to `CLAUDE.md` §23, on condition it carries only a signed image | The sentence ran the cause and the condition together |
| C11 | R3 steps 4 and 5 read as things a technician does | Marked as applying only once step 3 is issued; old-chip handling "not defined" | R3 step 3 routes to the Depot; "destroy it as NeurOne directs" had no direction behind it |
| C12 | R4 told the technician not to say whether the person was wearing it, with no harm route | Do not ask; a harm report follows the top rule | A drop while worn is the likeliest way a harm report arrives |
| C13 | R4 returned "no visible damage and no reported fault" | The wording also says the technician cannot see inside and this is not a clearance | That wording reads as a clearance to a person who has no other |
| C14 | Repair rules said nothing about the person's own app | The person opens and unlocks it; the technician looks at module and connection screens only | Module identification needs an app, the owner's holds [UHDR](../GLOSSARY.md#uhdr) (`CLAUDE.md` §5.1), and no document names a technician's app |
| C15 | Records line named Pro safety findings only | Home and Pro, and any report of harm | Overview rule 5 |
| C16 | C2 said the passive shield "is unaffected" and the fleet "predicts it months ahead" | Both removed; the effect is stated as an expectation (`CLAUDE.md` §4.3) | No source supports either, and "unaffected" reassures |
| C17 | C2 named an app prompt as the source of a request | "once one is defined" | No document defines a measurement that raises it |
| C18 | C2 step 3 said only that the tool writes the scale factors | The tool's path must be signed and encrypted and unable to write the [tier identity](../GLOSSARY.md#tier-identity) | `CLAUDE.md` §4.2, §23; `REQ-UPG-02` |
| C19 | Tier A "Do not carry out an uncalibrated measurement" | "Do not take a measurement" | The old wording allowed a "calibrated" one; C3 allows none |
| C20 | Tier A, tier B: safety reports for Pro units only; tier B "needed every three to five years"; overview "a Pro problem a partner cannot handle"; a repeated sentence in tier A | Home and Pro; "expected", triggered by measurement; any Pro problem; sentence once | Overview rule 5, `CLAUDE.md` §5.2, and agreement across the tier documents |

## 2. What each procedure needs before the service owner can issue it

None is ready to issue as a step-by-step procedure today. "Ready" below means the text is consistent with its sources and could be issued as it stands if its blockers did not exist.

| Section | Verdict | Blocked by | Also needs (found by this review) |
|---------|---------|------------|-----------------------------------|
| Intake steps 1 to 4, 6, 9 to 11 and the record (routing only) | Consistent with tier C's interim triage after C1 to C3; the owner may issue it as a **routing-only** procedure if section 5 stays "not defined" | `OI-SVC-08` (safety-report channel and wording) | G1 below |
| Intake section 5 (warranty, form, hand-off, shipping) | Not written | `OI-SVC-01` | |
| Repair R1 (module) | Closest to ready | `OI-SVC-07` (force limit, gasket judgement, parts) | G2, G3, G4 |
| Repair R2 (failed-update recovery) | Not issuable | `OI-SVC-02` (and so the RPMB key source of `OI-PRIV-32`, still open; `OI-SW02-01` closed 2026-12-10) | |
| Repair R3 (storage chip) | Not issuable; every storage fault goes to the Depot | `OI-SVC-03` | G5 |
| Repair R4 (impact inspection) | Routes only; cannot clear a helmet | `OI-SVC-04` (an [ISO 14971](../GLOSSARY.md#iso-14971) decision to change) | G6 |
| Calibration C1 (what the helmet does itself) | Descriptive, nothing to do; consistent with `durability-maintenance.md` §7.3 | none; the owner confirms it | |
| Calibration C2 (magnetometer) | Not issuable | `OI-SVC-05` | G7 |
| Calibration C3 (tier A reference) | Not issuable | `OI-SVC-06` | G8 |
| Interim routing lines in tier A, B and C | Stay until a procedure is issued | `OI-SVC-09` | |
| First run at a partner | Cannot happen | No hardware is committed | |

## 3. Gaps the review found that no open item tracks

Each is a decision for the service owner, or an [open item](../GLOSSARY.md#open-item) to raise. Nothing here is written into the procedures as a decision.

- [ ] **G1: how a desk tells Home from Pro.** The tier identity is not in force and every unit is [T1](../GLOSSARY.md#t1) until `OI-UPG-08` (`CLAUDE.md` §1), so the helmet cannot answer. The intake procedure routes a Pro or unknown unit to the Depot and says "not known" when it cannot tell. Decide what the desk reads (the serial's record in the partner app, the box, the owner's paperwork).
- [ ] **G2: which app a technician uses to read module identification.** The owner's app holds their data and the [presence gate](../GLOSSARY.md#presence-gate) (`REQ-PRES-09`) applies. C14 makes the owner hold it. Decide whether a partner app can show module status with no UHDR.
- [ ] **G3: how a technician sees the placement check without starting a protocol.** `service-tier-b-electronics-repair.md` says the check "must pass" after a swap; the placement guide describes it only as a refusal to start. Decide a read-only report, or drop the requirement from tier B.
- [ ] **G4: the technician's spare module.** Whether the helmet accepts a module it has not inventoried, and where spares come from.
- [ ] **G5: a storage-chip swap and the rollback floor.** `np_fw_hub_001.md` §2.5 keeps the floor in the [eMMC](../GLOSSARY.md#emmc)'s protected area. A new chip starts with none, which could reopen a downgrade. Add to `OI-SVC-03` (and `OI-SW02-01`): a swap must not reset the floor, and the Depot may need to.
- [ ] **G6: powering on a dropped helmet (R4 step 3)** is in no source. Keep it, or route every drop to the Depot until `OI-SVC-04` closes.
- [ ] **G7: the magnetometer prompt.** No document defines the measurement that raises it, so C2's trigger is empty (`CLAUDE.md` §2.3 and §5.2: [measurement-triggered](../GLOSSARY.md#measurement-triggered) only). Add to `OI-SVC-05`.
- [ ] **G8: tier A has no calibration to do in the design.** `durability-maintenance.md` §7.3 lists the [photodiode](../GLOSSARY.md#photodiode) as needing no service ("None") and §8.2 says the reference photodiode removes the [PBM](../GLOSSARY.md#pbm) calibration visit; the magnetometer is tier B's. `OI-SVC-06` allows "removal of the task from tier A"; this review recommends it, and the owner decides.
- [ ] **G9: Pro (T2) routing is a draft decision, not a design one.** `service-network.md` §8.1 does not bar partners from T2 work; tier A, B and C and the intake all send every Pro unit to the Depot. Confirm it (it avoids partners taking on a manufacturer's obligations, as the 2026-09-23 note says for conversion).
- [ ] **G10: `service-network.md` §8.1 still reads "eMMC data recovery"** for tier B, against `CLAUDE.md` §5.1 (NeurOne and partners never access user data). The partner documents say "storage recovery". The reference file needs the same correction, through a [revision fragment](../GLOSSARY.md#revision-fragment).
- [ ] **G11: `OI-SVC-07` says there is "no extraction-force limit"**, but `durability-maintenance.md` §7.1 gives a design value of 1 N or less. That is a design figure, not an acceptance limit, so the item stands; reword it to say so.
- [ ] **G12: a harm report routes the helmet to the Depot (intake, section 4).** Tier C's triage says only to tell NeurOne. Confirm the helmet should be held out of use and sent in, and the warranty-owner's consent position for [SHDR](../GLOSSARY.md#shdr) on a held helmet (`CLAUDE.md` §6.0).

## 4. Safety walk-through (what a technician could do with the drafts as now written)

- **Bypass a safety, placement or signature check:** every step that touches one says never to bypass it. R2 refuses an unsigned, edited or older image and stops at the first refusal. No step disables the [safety MCU](../GLOSSARY.md#safety-mcu), a heartbeat or an interlock.
- **Read user data:** none does. Residual risk is the technician's use of an app (G2) and the old storage chip (R3, now Depot-only).
- **Imply a helmet is safe:** the drafts never say "safe"; C3 and C13 close the two places where a plain "no fault" could be heard as one. R4 still returns a dropped helmet after a visual look (G6).
- **Start stimulation on a bench:** removed by C4. No other step starts a session.
- **Change the tier identity:** forbidden in every tier document and now in C2's tool.
- **Not covered:** anything about an Rx clip or lens (tier A "Not yet") and any Depot procedure (internal).

## 5. What to send back

For each row in section 2 and each box in section 3: the decision, a short rationale (`CLAUDE.md` §18), and the owner's name and date. `OI-SVC-09` closes only when each procedure is issued and its tier document's interim routing line is replaced.

## 6. Rulings recorded (2026-12-24, the principal)

The recommendations were accepted with three amendments. **No procedure is issued and `OI-SVC-09` stays open:** the procedures still rest on `OI-SVC-01`, `OI-SVC-08` and a first partner run, and that is not changed.

| Gap | Ruling |
|-----|--------|
| **G1** desk tells Home from Pro | **Accepted.** A unit the desk cannot show is Home is treated as Pro and goes to the Depot |
| **G2** which app a technician uses | **Amended.** **Technicians use the owner's app for now,** held and unlocked by the owner. **A technician's own app is to be considered.** Which diagnostics it would run, and whether some are withheld from owners, is **not decided** (`OI-SVC-16`) |
| **G3** the placement check | **Amended.** A protocol can be selected only when its modules are properly placed, so **the placement check has to run, and the protocol does not have to run: it only has to be selectable.** R1 step 7 selects, and never starts. Whether the present app gates selection or only the start is not confirmed (`OI-SVC-17`) |
| **G4** a technician's spare module | **Amended.** **Partners may hold spare modules if they choose to.** The warranty service must send a replacement to a partner that used its own stock (`OI-SVC-01` section 0f; `OI-SVC-07` section 7) |
| **G5** rollback floor on a new chip | **Accepted as settled** by `OI-SVC-03`: tier B does not swap a chip |
| **G6** power-on of a dropped helmet | **Accepted as settled** by `OI-SVC-04` Q4 B |
| **G7** magnetometer prompt | **Accepted as settled** by `OI-SVC-05` Q2 A: no prompt exists |
| **G8** tier A calibration | **Accepted:** tier A has no calibration task and no reference unit is lent. Written into `service-procedure-calibration.md` C3 and `service-tier-a-optical-centers.md`. The locked table in `service-network.md` §8.1 still lists it (`OI-SVC-18`) |
| **G9** Pro units to the Depot | **Accepted.** Confirmed |
| **G10** "eMMC data recovery" wording | **Accepted as already corrected:** §8.1 reads "never reads user data" |
| **G11** "no extraction-force limit" | **Accepted as moot:** the 1 N lever was retired |
| **G12** a harm report routes the helmet to the Depot | **Accepted.** Confirmed; the SHDR consent position on a held helmet stays with counsel |


# Question for the principal: OI-SVC-05, can the fluxgate scale-factor calibration be specified yet, and should tier B keep the task?

**Status:** ANSWERED 2026-12-22 (Q1 to Q3, section 7; [the principal](../GLOSSARY.md#the-principal) accepted the recommendations). Written as DRAFT, not sent, on 2026-12-09. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/pull/1326) (the three draft service procedures; `OI-SVC-05` was raised from it)

**From:** [NeurOne](../GLOSSARY.md#neurone) Service / Systems Engineering (a Claude Code session). `OI-SVC-05` is defined in the `## OPEN` fragment `docs/revisions/pending/claude-service-open-items.md` (PR #1338), so it is not yet in `docs/status/pending-decisions.md`. Evidence read in the repository on 2026-12-09.

**To:** [the principal](../GLOSSARY.md#the-principal) (service owner), with the Hardware and Firmware owners. Names to be assigned.

**Response needed:** an option for each of Q1 to Q3 below; a short rationale (`CLAUDE.md` §18); anything that would reopen it; your name, role and the date.

**How to read it.** **[E]** is established, with the file that shows it. **[I]** is an inference from [E] items, stated so it can be checked. **[N]** is not defined anywhere in the record. **This file proposes no figure.** Where a bound is needed, §4 names what it would be derived from; none is chosen here (`CLAUDE.md` §18, §19). Every [dB](../GLOSSARY.md#db) figure in the cited documents is a design target: `EMF-1` has not run.

## 1. The questions

**Q1. Who holds the task while there is no specification?**
- **A. Depot only, now, and tier B is decided later** (recommended). This is already the position in `service-procedure-calibration.md` C2. The tier B question is taken again once the Depot has a specification, because a tier B procedure cannot be shorter than the Depot's and the Depot's cannot be written yet (§3).
- **B. Remove tier B from the task now.** Closes `OI-SVC-05` by its second path. Costs: `service-network.md` §8.1's tier B row, `service-tier-b-electronics-repair.md` and `service-procedure-calibration.md` C2 are edited, and the network's own table promises the task to tier B ("Fluxgate calibration"). Reversible: a later decision can add it back.
- **C. Keep tier B and hold the item open until the blockers in §5 close.** Same behaviour as A, with the tier B promise left standing. The cost is a promise nothing can yet keep.

**Q2. Which statement stands: that the helmet can detect scale-factor drift itself, or that it cannot?** Two documents say opposite things (§3, F1). The answer decides whether the app has any magnetometer prompt to design (`CLAUDE.md` §2.3: a prompt comes from a measurement).
- **A. It cannot detect drift.** The 3 to 5 year visit stays a calendar-denominated service interval, as `commercial-model.md` §2.3 already carves out. `durability-maintenance.md` §7.3's "geomagnetic field magnitude comparison via phone GPS" is then not a drift check and is reworded.
- **B. It can, and the comparison is a design item.** Then a measurement, a threshold and a Trigger-column row are owed, and §3 F2 says what the comparison needs first.

**Q3. May the raised follow-up items in §5 be opened?** They are proposed, not raised; no open-item ID is assigned.

## 2. What the design documents already define

| Topic | What is there | Where |
|-------|---------------|-------|
| The interval | "3–5 year Tier B service visit"; scale-factor drift "requires Helmholtz test coil". A table row, with no derivation | `docs/reference/durability-maintenance.md` §7.3 **[E]** |
| What the helmet does itself | "Zero-field nulling at session start + geomagnetic field magnitude comparison via phone GPS" | same row **[E]** |
| The zeroing command | `FLUXGATE_NULL_ZERO` (0x04) exists in the app's calibration opcode enum. No firmware source handles it | `common/core/.../ble/GattUuids.kt`; a search of `firmware/` finds none **[E]** |
| The sensor in software | `SW02-M15` "[Fluxgate magnetometer](../GLOSSARY.md#fluxgate-magnetometer)", status "(planned)" | `docs/np_sw_001.md` §5 **[E]** |
| The firmware | No firmware drives the fluxgates or coils. The hub's only trace is the [SHDR](../GLOSSARY.md#shdr) field `emf_gate_active`. `OI-SIMFW-58` asks whether the stage is built at all | `firmware/hub_control/include/np_hub_types.h`; `docs/np_sim_fw_001.md` **[E]** |
| Where the sensors are | 3-axis, bodies on the inner bowl (L1), in the 2.0–2.5 mm socket-wall station. **No part is selected; count, sites and keep-out are unrecorded; fit is unverified** | `docs/np_hex_zm_001.md` §5.3(c) siting paragraph (`OI-EMCCAV-11`) **[E]** |
| The coils | Helmholtz pairs on the outer bowl, co-designed with the [mu-metal](../GLOSSARY.md#mu-metal) "as one magnetic circuit" | `hardware-detail.md` §4.3 D1; `NP-BIB-EMF-001` §7.6 **[E]** |
| The existing recalibration | `REQ-EMI-11`: the coil-drive to field transfer is recalibrated when `np_module_map` rebuilds. It has no temperature trigger (`OI-THBOWL-02`) and no impact trigger (`OI-BIBEMF-06`) | `docs/np_drv_shell_002.md` (`REQ-EMI-11`, §9 requirements table); `NP-THERM-BOWL-001`; `NP-BIB-EMF-001` §7.8 **[E]** |
| The consequence of drift | Degrades the [active cancellation](../GLOSSARY.md#helmholtz-cancellation). The passive shield is unaffected. The active envelope is already SOFT because of fluxgate temperature drift | `service-procedure-calibration.md` C2; `NP-ENV-OPRANGE-001` §2 **[E]** |
| An error budget that exists | The active loop's allowed transfer-function error, derived from the 35–45 dB ELF target less L2's 15–25 dB: ε at most 0.32, about 0.1, 0.032 (10, ~20, 30 dB). "A derivation from a stated target, not a requirement" | `NP-THERM-SINK-001` §7.1 tolerances table **[E]**, itself resting on design targets |
| Tier B kit | [ESD](../GLOSSARY.md#esd) workstation, [eMMC](../GLOSSARY.md#emmc) adapter ($150–200), [DFU](../GLOSSARY.md#dfu) software. Annual cost $4K–18K. **No coil, reference magnetometer or field source** | `service-network.md` §8.1 **[E]** |
| Depot | "Precision fluxgate calibration", all in-house, "not done by partners" | `service-network.md`; `service-depot.md` **[E]** |
| Volume | "0–1 fluxgate calibration" per [T1](../GLOSSARY.md#t1) user over 5 years | `service-network.md` **[E]** |
| Where scale factors are stored | **Nothing.** `NP-FW-NVRAM-001`, `NP-FW-EMMC-002` and `NP-FW-HUB-001` have no record for a magnetometer scale factor, and no command writes one | searched 2026-12-09 **[N]** |

## 3. Findings

**F1. The record contradicts itself on whether drift is detectable.** `durability-maintenance.md` §7.3 gives the helmet a geomagnetic comparison. `commercial-model.md` §2.3's scope note says the 3 to 5 year visit has "no measurement to substitute" and that "scale-factor drift is not self-detectable". `service-procedure-calibration.md` C2 then says "the app flags the need from a measurement", which neither source supports: no threshold, no trigger and no Trigger-column row exists. **[E]** The only trigger the design defines is the calendar interval, which §2.3 allows for service visits. C2's sentence should follow Q2.

**F2. The geomagnetic comparison, if it is to be the measurement, is missing four things.** **[I]**
1. The sensors sit inside the outer-bowl mu-metal and behind the active nulling, so what they read is not the ambient geomagnetic field. A comparison needs the shell's DC shielding factor and the nulling state, and neither is specified.
2. It needs a field model for the phone's position. None is named. The [Autonomous mode](../GLOSSARY.md#autonomous) has no phone.
3. One magnitude cannot separate three axes' scale factors. At most it flags a gross sum error.
4. No threshold exists, so nothing says what difference means "drifted".

**F3. The external coil cannot be specified from the present record, for two reasons.** **[I]**
- The helmet's own Helmholtz pairs cannot be the reference. Their transfer function is what `REQ-EMI-11` measures with the fluxgates, so using them to calibrate the fluxgates is circular. A known field from outside is needed.
- The mu-metal outer bowl shunts and reshapes a nearby coil's flux (D1's own words). The field at the sensors is therefore not the external coil's nominal field. A field-level specification needs the shell's external-field to sensor transfer, which has no owner and rests on `EMF-1`, not yet run.

**F4. A test field is a hazard to the shield.** **[I]** Mu-metal acquires remanence, and no degaussing or remanence procedure exists (`OI-BIBEMF-06`; `NP-BIB-EMF-001` §7.8). A calibration field applied to the shelled helmet can shift the liner and the fluxgate offset. The field levels, and whether a degauss step follows, cannot be chosen without this.

**F5. Order of operations is undefined.** **[I]** New scale factors change what `REQ-EMI-11` measures, so the transfer function needs rerunning after a calibration. The record has no step for it.

**F6. The tool is more than a coil.** **[N]** Writing a scale factor needs a store (the last row of §2), a command, and an authority rule for who may write it. A tier B shop writing a calibration value is a write path to the helmet, so it falls under `CLAUDE.md` §23 (encrypted) and §4.2 (the [safety MCU](../GLOSSARY.md#safety-mcu) owns the enable lines; a bad scale factor reaches only the cancellation loop, per C2, but who may write it is still a decision). The signing-key decision is `OI-FWHUB-48`.

**F7. Whether a tier B shop can be equipped cannot be settled from the record, and the indications run against it.** **[I]** The kit line has nothing for a field source or reference magnetometer, and a coil, a calibrated reference and a controlled ambient field would be new equipment against a $150–200 kit line in a $4K–18K/yr budget. The task is rare (at most one per T1 user in five years), and tier B's training is 2 hours a year. No cost or volume per shop exists. A shop's ambient field (steel, mains wiring, vehicles) bears directly on the ambient limit the procedure needs.

## 4. What a specification needs, and what each item would be derived from

No value below is proposed. Each row is **[N]** until its basis exists.

| Item | Basis it would be derived from | Blocked by |
|------|-------------------------------|------------|
| Sensor part and its range, linearity and temperature coefficient | The selected part's datasheet | `OI-EMCCAV-11` (no part selected) |
| Scale-factor accuracy target per axis | The loop's allowed transfer-function error (`NP-THERM-SINK-001`, ε budget), apportioned between the sensor and the coil | The apportioning; `EMF-1` |
| Test coil: geometry and field uniformity over the helmet volume | The accuracy target, and the helmet's outer dimensions (`NP-HELMET-GEOM-001`) | Accuracy target |
| Field levels (span and number of points) | The sensor's range and the field the active loop must cancel, which is not stated | The sensor part; the cancellation range; F3 and F4 |
| Field at the sensor with the shell present | A measured shell transfer on the built helmet | `EMF-1`, hardware existing |
| Positioning of the helmet in the coil | The coil's uniform volume and the axis alignment error the accuracy target tolerates | Coil geometry |
| Ambient-field limit | The ratio of ambient uncertainty to the smallest applied field the accuracy target allows | Field levels; the shop's measured ambient |
| Reference instrument and its traceability | The accuracy target (the reference must be better than it) | Accuracy target |
| Acceptance limits | The accuracy target and the post-calibration transfer-function check (F5) | Accuracy target |
| Demagnetisation after the field | A remanence measurement | `OI-BIBEMF-06` |
| Store, command and write authority | A firmware decision | `OI-SIMFW-58`; `OI-FWHUB-48` |

Any bound that is chosen before its basis exists is a default. It goes in `docs/status/unjustified-choices.md` with an [open item](../GLOSSARY.md#open-item) (`CLAUDE.md` §19) and is the first thing to revisit.

## 5. Follow-up items proposed (not raised)

1. **Magnetometer scale-factor record, write command and write authority** (Firmware, Safety; with `OI-FWHUB-48` and `OI-SIMFW-58`).
2. **Shell external-field to sensor transfer, and the test field's remanence effect** (EE; with `EMF-1` and `OI-BIBEMF-06`).
3. **The scale-factor accuracy target per axis, derived from the loop's error budget** (Systems).
4. **Reword C2 and `durability-maintenance.md` §7.3 to match Q2** (Service; no design change).

## 6. What this file does not do (as written 2026-12-09)

It writes no figure, edits no procedure and changes no open item's text. `OI-SVC-05` stays open. Nothing in the repository may act as if Q1 to Q3 have been answered (README rule 4).

## 7. Rulings recorded

**2026-12-22, [the principal](../GLOSSARY.md#the-principal):** accepted the recommendation on each of Q1 to Q3. The reasons are the brief's findings. Nothing is built.

| Question | Ruling | Reopens when |
|---|---|---|
| **Q1** who holds the task | **A: the Depot only, now.** Whether tier B ever does it is taken again once the Depot has a specification | The Depot has a specification, or a tier B shop is shown to be equippable (F7) |
| **Q2** can the helmet detect drift | **A: it cannot.** The 3 to 5 year visit stays a calendar-denominated service interval (`commercial-model.md` §2.3). The geomagnetic comparison in `durability-maintenance.md` §7.3 is retired in place (struck through, not deleted) | A measurement, a threshold and a Trigger-column row exist for a comparison (F2) |
| **Q3** the follow-up items | **Yes.** Three are raised as `OI-SVC-12` to `OI-SVC-14` (the scale-factor record and write authority; the shell transfer and the test field's remanence; the accuracy target). The fourth, rewording C2 and §7.3, is done with this ruling | |

**What changed:** `service-procedure-calibration.md` (C2 and the table row), `service-tier-b-electronics-repair.md`, `service-network-overview.md`, and `durability-maintenance.md` §7.3. `OI-SVC-05` stays open for the specification and for whether tier B returns.

## 8. Rulings on the follow-up items (2027-01-01, the principal)

**The recommendations on `OI-SVC-12` to `OI-SVC-14` were accepted.** Nothing is built, and all three items stay open.

| Item | Ruling |
|------|--------|
| **`OI-SVC-12`** write authority | **Decided: only the Depot's NeurOne calibration tool writes a scale factor.** The write path is signed and encrypted (`CLAUDE.md` §4.2, §23), under the key arrangement of `OI-FWHUB-48`, with the signing code in the [Rust](../GLOSSARY.md#rust) core (§22). It cannot write the [tier identity](../GLOSSARY.md#tier-identity) (`REQ-UPG-02`). A bad scale factor reaches only the cancellation loop, so the safety MCU's enable lines are untouched. The calibration date and result describe the device's condition with no user biology, so they are [SHDR](../GLOSSARY.md#shdr), never [UHDR](../GLOSSARY.md#uhdr) |
| **`OI-SVC-12`** the store and the command | **Open, until `OI-SIMFW-58` says whether the fluxgate stage is built.** The intended arrangement is the protected factory region, as ruled for the [warranty token](../GLOSSARY.md#warranty-token) (`OI-SVC-03` Q2; `OI-RESET-07`, unbuilt) |
| **`OI-SVC-13`** the shell transfer and remanence | **Not decidable now** (it needs a built helmet and `EMF-1`). Two measurements are owed to the `EMF-1` plan: the external-field to sensor transfer, and a remanence measurement before and after a test field. **No calibration field is applied to a shelled helmet until a degauss step is defined** (`OI-BIBEMF-06`); a prohibition only raises protection |
| **`OI-SVC-14`** the accuracy target | **Not decidable now, and no figure is chosen.** The target is the loop's allowed transfer-function error (`NP-THERM-SINK-001` §7.1) apportioned between the sensor and the coil, after the sensor part is selected (`OI-EMCCAV-11`); the error budget is a design target until `EMF-1` runs. Any value chosen before then is a default and takes a register row (`CLAUDE.md` §19) |
| **The 3 to 5 year interval** | **It has no derivation, and it now has a register row (`UC-510`).** It is to be derived from the accepted tolerance divided by the sensor's drift rate once the part is chosen |

**Owed, not done here:** the two `EMF-1` plan additions are a change to `docs/np_bib_emf_001.md`'s owner, and no controlled document was edited.


# Risk File Re-Baseline and NP-RISK-001 Disposition

**Project:** NeurOne

**Document:** NP-RISK-002

**Revision:** 27

**Date:** 2027-01-02

**Status:** ACTIVE

**Effective Date:** 2026-08-11

**Author:** NeurOne Quality (interim: Steve Hickman, CEO)

**Approved By:** Steve Hickman, CEO

**References:** [NP-RISK-001](superseded/np_risk_001.docx) Rev 3 (superseded — [`docs/superseded/np_risk_001.docx`](superseded/np_risk_001.docx)); [NP-RM-001](np_rm_001.md) Rev 1 §4 (scales), §8.1 (baseline), §8.2 (change control); [NP-RISK-003](np_risk_003.md) Rev 1; [NP-RISK-004](np_risk_004.md) Rev 1; [NP-ART-001](np_art_001.md) Rev 3; [NP-FAI-001](np_fai_001.md) Rev 2 §2.1, §7; [NP-HW-AUDIO-001](np_hw_audio_001.md) Rev 1 §7; [NP-HW-NASAL-001](np_hw_nasal_001.md) Rev 1 §7; [NP-HW-VNSCLIP-001](np_hw_vnsclip_001.md) Rev 1 §7; [NP-HW-CVNS-001](np_hw_cvns_001.md) Rev 1 §7; [NP-HW-TMS-001](np_hw_tms_001.md) Rev 1 §7; [NP-FMEA-001](np_fmea_001.md) Rev 21; [NP-FW-CVNS-001](np_fw_cvns_001.md) Rev 12; [NP-FMEA-GEOM-001](np_fmea_geom_001.md) Rev 1; [NP-QMS-DC-001](np_qms_dc_001.md) Rev 1; [NP-QMS-CAPA-001](np_qms_capa_001.md) Rev 1; [NP-DHF-001](np_dhf_001.md) Rev 27; [ISO 14971:2019](https://www.iso.org/standard/72704.html)

**Related Issues:** GitHub Issue #343 (RISK-25 FAI-bench blocker restated); GitHub Issue #332 (A11–A15 hardware specifications — `OI-RISK2-02` unblocked); GitHub Issue #554 and #559 (auricular VNS current ceiling: hazard, and a pulse-width- and frequency-dependent cap); GitHub PR #557

**Gate:** NP-COORD-001 G2

**IEC 62304 Class:** N/A (hardware risk file)

**Supersedes:** **NP-RISK-001 Rev 3** — as the ISO 14971 risk file of record. Content is dispositioned in §3, not discarded.

**Parent Document:** NP-RM-001 Rev 1

---

> **⚠ 2026-12-30: the shell and modules several rows below refer to are replaced**
> ([decision log](status/completed-decisions.md), 2026-12-30): one shell with a light socket frame in place of two
> bowls, and one flat hexagon, 45 mm across flats, in 31 sockets in place of ~80 domed 40 mm ones, as helmet version 2
> after people have worn a trial shell. It is calculated, not built. RISK-06, RISK-20 and RISK-22 reason from the 40 mm
> face, the ~80 socket rims and the cluster clamps; a tool now releases each module's own catch. No risk is re-scored
> and no disposition changes here: Quality reviews them for the new design.

> **Read this first.** `NP-RISK-001` was not a stale specification. It was **the [ISO 14971](GLOSSARY.md#iso-14971) baseline
> risk file**: `NP-RM-001` §8.1 placed RISK-01…25 under [QMS](GLOSSARY.md#qms) change control by naming that document,
> `NP-QMS-DC-001` lists it as the risk-management record type, `NP-QMS-CAPA-001` §[CAPA](GLOSSARY.md#capa) routes risk
> updates to it, `NP-DHF-001` carries it as ACTIVE, and `NP-FMEA-GEOM-001` and
> `NP-REQ-FANHEALTH-001` were both written to feed into it. Thirty-eight references point at it.
>
> It was also scoped, in its own title, to *the Zone Module [FPC](GLOSSARY.md#fpc)* — an assembly the 2026-07-15
> hex-tile decision deleted. Both of those things were true at once, which is why it survived four
> months past the architecture that produced it.
>
> **This document re-baselines the risk file. It does not delete a single risk.** §3 gives all
> twenty-six RISK IDs an explicit disposition — retired, carried forward, or still open — with the
> evidence for each. Five are structurally eliminated by the architecture change, twenty carry
> forward into per-artifact registers, and one is closed by having been *confirmed true* rather than
> mitigated.

---

## 1. Scope and structure of the successor risk file

`NP-RISK-001` held one register for one artifact and was then asked to hold the whole system. The
successor is split by artifact, matching `NP-ART-001` §2:

| Document | Covers | Artifacts |
|---|---|---|
| **NP-RISK-002** (this) | Risk file index, `NP-RISK-001` disposition, and risks with no artifact home yet | — |
| **NP-RISK-003** | Hex-tile module — shell, window, gasket, FPC, emitters, metering | A1, A2 |
| **NP-RISK-004** | Shell, socket, interconnect and hub | A3–A9 |

**Identifier rule (`NP-CONV-001` §6).** The `RISK-NN` sequence is append-only and **closed at 26**.
No new hazard takes an `RISK-NN` number, and **no retired number is ever reused** — a reused number
would silently re-point every one of the thirty-eight inbound references. New hazards take
artifact-prefixed IDs: `RISK-HEX-nn`, `RISK-SHELL-nn`, `RISK-HUB-nn`.

---

## 2. What changed, and what did not

| | |
|---|---|
| **Unchanged** | Every severity, probability and acceptability judgement in `NP-RISK-001`. The `NP-RM-001` §4 scales. The ISO 14971 process. No risk is re-scored here — with one stated exception, RISK-16, whose basis is in `NP-RISK-003` §1.3. |
| **Unchanged** | The `RISK-NN` numbers themselves, and their meanings. |
| **Changed** | Which artifact each risk attaches to, and therefore which register holds it and which [FAI](GLOSSARY.md#fai) item controls it. |
| **Changed** | Five risks lose their referent entirely (RISK-01, -07, -09, -11, -15). They are struck through and retained, per `NP-CONV-001` §6 — never deleted. RISK-24 is struck through too, but as CLOSED-CONFIRMED, not retired. |
| **New** | Three risks that the architecture change *created* and one that it *confirmed*. Recorded in §5. |

> **How "unchanged" was established.** Severity labels for all nineteen carried risks that hold a
> register row were extracted mechanically from the superseded `.docx` body and diffed against the
> rows in `NP-RISK-003` / `NP-RISK-004`, per `NP-CONV-001` §8 — *cross-document agreement is verified
> by mechanical diff, never by review*. **The diff earned its cost immediately: it caught three
> silent re-scores in the first draft** — RISK-18 and RISK-21 had drifted HIGH → MEDIUM and RISK-22
> MEDIUM → HIGH during transcription. All three were restored to the source values. Twenty-six rows
> hand-carried out of a binary is exactly where a label flips, and no amount of reading finds it,
> because a wrong severity reads as a severity. The diff now returns exactly one mismatch — RISK-16,
> which is the intended re-rating — and that is the check to re-run on any future revision of these
> registers.

---

## 3. Disposition of RISK-01 … RISK-26

Legend: **RETIRED** — the hazard's mechanism no longer exists in the design. **CARRIED** — the
hazard survives; register named. **OPEN** — carried and still unmitigated. **CLOSED-CONFIRMED** —
the risk was that something might be true; it was investigated and found true, and the design
changed in response.

| ID | Title (abbrev.) | Was | Disposition | Where it goes now, and why |
|---|---|---|---|---|
| ~~RISK-01~~ | Molex SlimStack wrong connector family | CRITICAL / MITIGATED | **RETIRED** | The hazard was a [ZIF](GLOSSARY.md#zif) connector family with a 20–30-cycle rating against a 1,000-cycle requirement. [Hex tiles](GLOSSARY.md#zone-module) have **no connector** — `NP-DRV-SHELL-002` §8.2 replaced the tail with a back-face compression pad array, so module swap actuates zero mating cycles on any ZIF. Nothing to select wrongly. |
| RISK-02 | FPC power trace current capacity underspecified | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | Mechanism survives, numbers change: 24 V rail (D-6) puts ~1.04 A per tile instead of 3.6 A per zone, so conductor sizing is easier — but **OI-HEXTILE-12 leaves the tile stack-up, trace width and copper weight unspecified**, so the risk is not yet re-mitigated at the new numbers. |
| RISK-03 | 400 mW/cm² peak [irradiance](GLOSSARY.md#irradiance) pending regulatory opinion *(Rev 7: now both [PBM](GLOSSARY.md#pbm) ceilings, the peak and the CLAUDE.md Rev 60 average term, `NP-RISK-003` Rev 3)* | HIGH / **OPEN** (external) | **OPEN** → `NP-RISK-003` | Wholly architecture-independent. Regulatory counsel has still not been commissioned. Hardware remains resilient to any outcome — a lower approved ceiling makes every electrical spec easier. **Rev 7:** that covers only a lower ceiling. With the 25 % duty cap retired, an adopted reference that proves too high is scalp over-exposure, which is not a business outcome. The thermal controls that would hold it are unverified at the new averages (`NP-RISK-003` `OI-RISK3-05`) |
| RISK-04 | [PDMS](GLOSSARY.md#pdms)–polyimide [CTE](GLOSSARY.md#cte) mismatch → thermal-cycling delamination | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | A materials property, not a geometry property. The 15:1 CTE mismatch and the SiO₂-interlayer mitigation are unchanged. **Its BLOCKING qualification (FAI-TC02, 200-cycle [IEC 60068-2-14](GLOSSARY.md#iec-60068-2-14)) has still never been run** — see `NP-FAI-001` OI-FAI-01. |
| RISK-05 | [LED](GLOSSARY.md#led) parallel-string current hogging without per-string CCC | HIGH / MITIGATED | **CARRIED, re-scoped** → `NP-RISK-003` | The mitigation moved rather than the hazard: `NP-HW-HEXTILE-001` **D-3** puts a driver on every tile, so per-string regulation is now an on-module design question governed by **OI-HEXTILE-07**, not a [BOM](GLOSSARY.md#bom) line on a shared FPC. |
| RISK-06 | Reference [photodiode](GLOSSARY.md#photodiode) receives direct LED light → dose metering invalid | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | The tile still carries PD1 behind the window and still needs a baffle and lock-in detection. The 40 mm tile makes it **harder**: the baffle competes with emitter area on a much smaller face. Control is `NP-TOOL-HEXTILE-001` F-TH-04. |
| ~~RISK-07~~ | BCR421U 150 mA rating insufficient for 180 mA | HIGH / MITIGATED | **RETIRED** | Part-specific to a shared-FPC linear driver topology that D-3 replaced with an on-module driver. The generic hazard — *a driver operated beyond its rating* — is now inside **OI-HEXTILE-07** and is not a distinct register entry. |
| RISK-08 | LED V_f binning not specified → current matching degraded | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | Still live, and **the mitigation regressed**: `NP-PROC-FPC-001`'s V_f binning requirement was written against emitters that **OI-HEXTILE-02** has now un-selected. There is currently no bound emitter to bin. |
| ~~RISK-09~~ | 0.35 mm pitch connector current rating | MEDIUM / MITIGATED | **RETIRED** | Same basis as RISK-01 — no connector. |
| RISK-10 | FPC fabricator defaults to ED copper unless RA is specified | MEDIUM / MITIGATED | **CARRIED** → `NP-RISK-004` | Applies to any flex in the design. The surviving flex is the **cluster tail** (`NP-DRV-SHELL-002` §8.2, static-only) and the L1 rigid-flex laminate. Attaches to A5, not to the tile. |
| ~~RISK-11~~ | Shell tooling does not enforce 25 mm bend radius at the routing path | MEDIUM / NEEDS REVIEW | **RETIRED — structurally eliminated** | The hazard was fatigue cracking of a dynamically flexed FPC over 1,000 module swaps. `NP-DRV-SHELL-002` §8.2: *"The module interconnect has no dynamic-flex path"* — REQ-BR2-02's dynamic set is **empty**. The residual static bend is a different, milder hazard and is covered by REQ-BR2-01/03/04 and SH2-DRC-04/05. This is the single largest reliability improvement the architecture change bought. |
| RISK-12 | Module alignment tolerance ±0.5 mm not validated by shell tooling | MEDIUM / MITIGATED | **CARRIED, re-scoped** → `NP-RISK-004` | Tolerance tightened and the population grew: ±0.4 mm lateral blind-mate, held **across a full cluster** of up to 6 tiles simultaneously (REQ-SKT-01, SH2-DRC-05a) rather than one module at a time. |
| RISK-13 | LED [PWM](GLOSSARY.md#pwm) carrier frequency unspecified → [EEG](GLOSSARY.md#eeg) band contamination | MEDIUM / MITIGATED | **CARRIED** → `NP-RISK-004` | Survives with a stronger control set: REQ-EMI-03 (sense-quiet windows), REQ-EMI-04 (**spread-spectrum PWM prohibited** — the opposite of the usual [EMI](GLOSSARY.md#emi) remedy, because dither smears energy into the acquisition band), verified by SH2-DRC-16 at < 5 µVpp. |
| RISK-14 | Single PD cannot distinguish LED ageing from PDMS fouling | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | Option B dual-PD (PD1 forward, PD2 backscatter) is retained by the hex tile in every type. The PD2 aperture position is re-derived for the 40 mm face — the retired X=33.0 / Y=39.0 mm coordinates were the centre of a 66 × 78 mm array and do not transfer. |
| ~~RISK-15~~ | Zone keying — wrong module in wrong slot | LOW / MITIGATED | **RETIRED** | Already recorded as structurally eliminated in `NP-RISK-001` Rev 3 itself. Tiles are type-agnostic with an orientation-only key; identity is socket (position) × module [UID](GLOSSARY.md#uid) (type). There is no wrong socket. `NP-TOOL-ZM-SM-001`'s F-SM-03 [smart-module](GLOSSARY.md#smart-module) key went with it. |
| RISK-16 | [IPX4](GLOSSARY.md#ip-code) compliance after user field replacement unvalidated | LOW / MITIGATED | **CARRIED — severity increased** → `NP-RISK-003` | The only risk whose exposure the architecture change made **worse**, and the increase is structural: 5 perimeter seals become ~30, and the qualification cycle count goes from 50 swaps to ~300 (`NP-FAI-001` §5). `NP-HEX-ZM-001` §6 flags a per-tile seam-length budget that has not been set. |
| RISK-17 | FPC routing path not coordinated with shell tooling | MEDIUM / NEEDS REVIEW | **CARRIED, re-scoped** → `NP-RISK-004` | The coordination hazard survives the loss of the FPC. Its mitigation is now `NP-DRV-SHELL-002` (requirements + 33-item DRC) plus `NP-REV-SHELL-001` (the review record that gates first cut). |
| RISK-18 | ZONE_ID ENABLE interlock creates a session-blocking availability failure | HIGH / MITIGATED | **CARRIED, re-scoped** → `NP-RISK-004` | The ZONE_ID pin is gone, but the hazard shape — *a presence-detect false negative blocks a session* — transfers intact to `SEAT#`, and gains a worse sibling: SH2-DRC-10b's partially-seated tile that **answers [I2C](GLOSSARY.md#i2c) while reading a silently wrong dose**. A false negative costs availability; that one costs correctness. `OI-HEXTILE-08` holds the debounce requirement. |
| RISK-19 | Co-moulded silicone gasket may delaminate from the module body | HIGH / MITIGATED | **CARRIED** → `NP-RISK-003` | Groove-plus-primer retention transfers directly to the hex tile perimeter. Multiplied by ~30 gaskets — see RISK-16. |
| RISK-20 | [CFRP](GLOSSARY.md#cfrp) rim Ra ≤ 1.6 µm may require secondary operations | HIGH / **OPEN** | **OPEN** → `NP-RISK-004` | Never mitigated, and never architecture-dependent. Still needs written confirmation from a tooling manufacturer (`NP-PROC-SUP-001` SUP-M-07 / SUP-B-01, both BLOCKING). The rim in question moved from 5 shell slots to ~80 socket rims, which does not change the process question but multiplies its cost consequence. |
| RISK-21 | EEG electrode cable routing inside the shell unspecified | HIGH / MITIGATED | **CARRIED, re-scoped** → `NP-RISK-004` | There are no EEG *cables* to route — electrodes live inside [T1-B](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) tiles on L1 (`NP-DRV-SHELL-002` §3.5, N4 sized by channel count). The integrity requirement survives the disappearance of its subject; see RISK-24. |
| RISK-22 | Gasket compression force and key alignment impede replacement for users with reduced grip or tremor | MEDIUM / MITIGATED | **CARRIED, mechanism changed** → `NP-RISK-004` | The retired mitigation was a per-module eject lever (`NP-TOOL-ZM-001` F-08, 3:1 advantage, ≤ 1 N at the tip). Cluster clamps replace it: one over-centre lever per 3–7 tiles at **34.2–57.0 N plate load**. Whether that is one-handed-achievable at Parkinson's H&Y II–III is **OI-SHELL2-03(b)** and is open. The accessibility requirement is unchanged; the design that satisfies it is not yet shown to. |
| RISK-23 | Mould requires several simultaneous co-moulded features — omission risk before first cut | HIGH / MITIGATED | **CARRIED, re-scoped** → `NP-RISK-003` | The hazard is generic to any multi-feature mould and its control is a consolidated feature checklist — which is precisely what `NP-TOOL-ZM-001` was. Its successor `NP-TOOL-HEXTILE-001` inherits the role. |
| ~~RISK-24~~ | ≥ 15 mm FPC-to-EEG separation may be geometrically unachievable | MEDIUM / MITIGATED | **CLOSED-CONFIRMED** | The risk was that a stated requirement might be impossible. `NP-DRV-SHELL-002` §9.1 investigated it and found it **is** impossible in the hex architecture — electrodes now sit inside tiles on the same layer as the LED bus, so the 15 mm separation cannot exist at any geometry. The requirement was withdrawn and replaced by four mechanisms retaining the **< 5 µVpp** artifact threshold it was a proxy for. This is the one entry in the register that closed by being proven right. |
| RISK-25 | [Cervical VNS](GLOSSARY.md#tcvns) cardiac reflex — bradycardia/asystole near the carotid sheath | ~~LOW / MITIGATED~~ **S5 × P2 = [ALARP](GLOSSARY.md#alarp)** (re-scored 2026-09-23, §4.3; approved by the Quality Lead (interim: Steve Hickman, CEO) 2026-09-23) | **CARRIED** → §4 (no artifact register) | Wholly independent of the cranial architecture. Mitigation (safety-MCU cardiac interlock, [HR](GLOSSARY.md#heart-rate) change > 15 BPM within 5 s → cutoff < 100 ms) stands. Pending its FAI bench. **Restated at Rev 2 (`NP-ART-001` OI-ART-05 closed, GitHub #343):** the bench is blocked by the *specification*, not by a missing checklist. FAI-CV01…CV03 are specified in `NP-FW-CVNS-001` §9; what does not exist is any mechanical or electrical specification for the A14 electrode assembly, cable or connector (GitHub #332), so `NP-FAI-001` §2 F1 fails and A14's artifact checklist stays a named absence in `NP-ART-001` §3.2 (`NP-FAI-001` OI-FAI-07). Rev 1 attributed the blockage to the checklist's non-existence, which inverted cause and effect. |
| RISK-26 | Fan/heatsink airflow loss → scalp face > 42 °C while junction [NTC](GLOSSARY.md#ntc) ≤ 62 °C | HIGH / ALARP | **CARRIED** → `NP-RISK-004` | Path B1 (scalp-facing NTC co-located with PD2) selected; constants provisional pending verification-grade [CFD](GLOSSARY.md#cfd) and the THERM-1b bench. **`OI-SHELL2-11` adds a second heat source on the same path** — 18 continuously dissipating cluster controllers behind the dominant outward resistance — which was not in scope when RISK-26 was scored. |

**Totals — counted from the table above, not asserted:** 26 dispositioned · **5 RETIRED** (RISK-01, -07, -09, -11, -15) · **20 CARRIED** (10 → `NP-RISK-003`, 9 → `NP-RISK-004`, 1 — RISK-25 — held in §4 with no artifact register) · **1 CLOSED-CONFIRMED** (RISK-24).

Of the 20 carried, **three remain OPEN or unmitigated at the new numbers**: RISK-03 (regulatory opinion never commissioned), RISK-16 (no seam-length budget for ~30 seals), RISK-20 (CFRP rim finish unconfirmed). A fourth, RISK-08, has **regressed** — its V_f-binning control was written against emitters that OI-HEXTILE-02 has since un-selected.

> **The counts above were wrong in the first draft of this document** — it claimed 9 retired and 15 carried, from memory rather than from the table. They are now derived by parsing the disposition column. A total that is written rather than counted is exactly the kind of claim that reads as agreement (`NP-CONV-001` §8) and is worth re-deriving on every revision of this table.

---

## 4. Risks with no artifact register

Two carried risks have no per-artifact register because their artifact has no specification document
(`NP-ART-001` OI-ART-04). They remain in the risk file and are held here until one exists, with any hazard entered
for such an artifact after the re-baseline, under an artifact-prefixed ID (`NP-RM-001` §8.1; Rev 20):

| ID | Hazard | Held for | Blocking |
|---|---|---|---|
| RISK-25 | Cervical VNS cardiac reflex | A14 cervical VNS accessory | `NP-ART-001` OI-ART-04, OI-ART-05 |
| — | Intranasal probe, audio cup and auricular clip hazards are **not assessed at all**. `NP-RISK-001` never covered them, and their absence was invisible while the file was zone-module-shaped. | A11, A12, A13 | `NP-ART-001` OI-ART-04 |
| `RISK-VIBPAD-01` | Low-frequency head vibration from the pad reaching the vestibular system: dizziness, nystagmus, headache. **Unscored** (§4.5) | A19 vibrotactile pad | A19 has no specification (`NP-ART-001`); unrated, and the rating is not a release gate ([the principal](GLOSSARY.md#the-principal), 2026-12-11) |
| `RISK-VIBPAD-02` | The pad's contact with the skin of the temple: vibration, the contact face's material, the actuator's heat. **Unscored** (§4.6) | A19 vibrotactile pad | A19 has no specification (`NP-ART-001`) |
| `RISK-TESPAD-01` | Direct current from [tDCS](GLOSSARY.md#tdcs) sessions run back to back: each session's charge is bounded, and the total across sessions is not. **Unscored** (§4.7) | A18 [T1](GLOSSARY.md#t1) [tES](GLOSSARY.md#tes) pads and leads | A18 has no specification (`NP-ART-001` `OI-ART-11`); the rating is open (`OI-RISK2-12`) |

> **This is a gap in the ISO 14971 file, not merely in the documentation.** Three shipping T1
> modalities — intranasal PBM, neural audio [entrainment](GLOSSARY.md#entrainment), [auricular VNS](GLOSSARY.md#tavns)/HRV — have had no hazard
> analysis. Recorded as **OI-RISK2-02**.

### 4.1 The reason for the hold is discharged — the hold is not (Rev 3, 2026-09-20, GitHub #332)

Both rows above are held *because the artifact has no specification document to analyse*. **All four
artifacts now have one** — `NP-HW-AUDIO-001` (A11), `NP-HW-NASAL-001` (A12), `NP-HW-VNSCLIP-001`
(A13) and `NP-HW-CVNS-001` (A14), with `NP-HW-TMS-001` covering A15 — and `NP-ART-001` OI-ART-04 is
discharged into `OI-ART-09`.

**Nothing in §3 or §4 is re-dispositioned, re-scored or moved by this revision.** RISK-25 remains
LOW / MITIGATED and CARRIED, and the three unassessed modalities remain unassessed: **a hazard
analysis is an act, not a consequence of a document existing.** What changes is that
**`OI-RISK2-02` is unblocked**, and each specification supplies the input list its analysis starts
from — `NP-HW-AUDIO-001` §7, `NP-HW-NASAL-001` §7, `NP-HW-VNSCLIP-001` §7, and for A14 and A15
`NP-HW-CVNS-001` §7 and `NP-HW-TMS-001` §7. Each list is deliberately **unscored**, on the same
principle §3 applies: disposition and rating are separate acts (OI-RISK2-01).

**Four inputs those lists carry that this file has never held, and that bear on risks already in
it:**

| Input | Bears on |
|---|---|
| A14's cardiac interlock takes its R-peaks from **A13's [PPG](GLOSSARY.md#ppg) sensor** — a cross-artifact dependency stated in no device description, control set or [IFU](GLOSSARY.md#ifu) (`NP-HW-CVNS-001` §5.2, `OI-CVNSHW-03`) | **RISK-25 directly.** Its mitigation of record is the interlock; the interlock's sensor is in another artifact whose skin contact is a consumable degraded by unrelated use |
| The per-phase [charge ceiling](GLOSSARY.md#charge-ceiling) divides by **unmeasured [PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated) electrode areas** for both the auricular clip (0.5 cm²) and the cervical collar (2 cm²) | `OI-CHARGE-07`; RISK-25's charge limb |
| The intranasal probe has **no exposure ceiling and no temperature sensor** (`OI-NASAL-02`, BLOCKING) | A12's analysis, and `RISK-03`'s scope — which covers 660/808 nm **at the scalp**, not mucosa |
| A15 has **no risk register entry of any kind**; `RISK-PWRTH-01` (coil at 42 °C, no cooling path, **no verification defined**) and `RISK-PWRTH-03` sit in `NP-PWR-THERM-001` §15, a thermal study | §5's list of hazards the architecture created — A15's are held outside the risk file entirely |

**A correction of record.** `NP-ART-001` Rev 1 and Rev 2 marked A13's risk-register column **✅
`NP-RISK-002` §4**. The §4 row it points at is the second row above — the one stating the clip's
hazards are *not assessed at all*. **That is a named absence, not a register entry**, and the tick
read as coverage. Corrected in `NP-ART-001` Rev 3.

---

### 4.2 RISK-25 — the lockout did not survive power loss (Rev 4, 2026-09-23, `NP-SW-FAULTMSG-001`)

**A stated mitigation held only while the device stayed powered.** The row above lists the 30 s
re-enable lockout and app confirmation (`REQ-CVNS-09`) as mitigations. Both were RAM state. The
headset has no battery, so in [Autonomous operation](GLOSSARY.md#autonomous) an unplug and re-plug of the power bank cleared them. Cervical
stimulation could then restart after a cardiac cutoff with no confirmation (`NP-SW-FAULTMSG-001` F1,
`OI-FAULTMSG-01`).

**Fix (principal decision P1, 2026-09-22).** The [safety MCU](GLOSSARY.md#safety-mcu) now records the cutoff in its own flash,
per user, failing closed (`NP-FW-CVNS-001` Rev 6 §5.4.1). By the same decision, a cardiac cutoff
now withholds cervical VNS only, not every channel.

**Not re-scored in this subsection** — re-scored in §4.3 (Rev 5). *Rev 4 text:* RISK-25 stays LOW / MITIGATED and CARRIED. Re-scoring is an act of the risk
analysis, and the fix is not yet verified on silicon. The fix introduces hazards that the analysis
must take up, and none of them is scored here:

1. Reading a flash word torn by a power loss mid-program can raise a double-bit ECC [NMI](GLOSSARY.md#nmi). The NMI
   handler's behaviour on the NV pages is not yet specified.
2. A future safety-MCU firmware update path that erases flash pages 62–63 would silently clear
   every outstanding cutoff.
3. **Per-user scope trusts the profile the app names.** A second person using the device under the
   blocked person's profile is blocked, which is safe. The blocked person using another profile is
   *not* blocked. The control for that is administrative: a blanket warning at connect, and an
   explicit "is this your profile?" confirmation before a cervical upload (`NP-SW-FAULTMSG-001`
   §9.1).
4. Auricular VNS (`NP_SAFETY_EN_VNS`) is outside the cardiac block mask. Whether a cervical cardiac
   cutoff should also withhold auricular VNS is a hazard question this file has not asked.

### 4.3 RISK-25 re-scored (Rev 5, 2026-09-23)

**Trigger (`NP-RM-001` §8.2 item 1):** the design change `NP-SW-FAULTMSG-001` Rev 2. It closed a gap in a
stated control (§4.2) and introduced four new hazards. Re-scoring was performed at the Quality Lead's
direction on 2026-09-23. **Approval (§8.2 item 3): the ratings below were approved by the Quality Lead (interim: Steve Hickman, CEO) on 2026-09-23.** Approval covers the ratings and the ALARP justification as written. It does not close the verification that would move the residual to P1 (§4.3.1), or the two [open items](GLOSSARY.md#open-item) the re-score raised (`OI-RISK2-05`, `OI-RISK2-06`).

#### 4.3.1 Pre-change and post-change rating (§8.2 item 2)

| | Severity | Probability | Rating (`NP-RM-001` §4.3) |
|---|---|---|---|
| **Pre-change, as recorded** | "Critical (S4: could result in serious injury)" (`NP-FW-CVNS-001` §13) | P3 initial → "P1 (unlikely)" residual | Recorded as **LOW / MITIGATED** |
| **Pre-change, against `NP-RM-001`** | **S5** | P3 initial; residual P1 claimed | Initial S5 × P3 = **UNACCEPTABLE**; residual S5 × P1 = **ALARP** — never "LOW" |
| **Post-change (this re-score)** | **S5** | Initial **P3**; residual **P2** now, **P1** target | Initial **UNACCEPTABLE**; residual **S5 × P2 = ALARP** (target S5 × P1, still ALARP) |

**Why the recorded rating was wrong on three counts:**

1. **The severity was mis-scaled.** `NP-RM-001` §4.1 uses *"cardiac arrhythmia from cervical VNS"* as
   its own example of **S5 — Critical**. The entry wrote "Critical" but scored it **S4**, which is the scale's
   "Serious".
2. **"LOW" is not a rating the matrix can produce for S5.** At S5, P1 is **ALARP** and every higher
   probability is ALARP or worse. A residual at S5 therefore requires a §4.4 ALARP justification. None
   existed; §4.3.4 supplies one.
3. **The residual P1 rested on a control that did not exist.** `NP-FMEA-001` FMEA-M05-06 scored the
   power-cycle bypass ACCEPTABLE because the lockout was *"persisted to [STM32G071](GLOSSARY.md#stm32g071) backup registers
   (RTC_BKPxR, battery-backed domain)"*. The headset has **no battery, coin cell or [VBAT](GLOSSARY.md#vbat) rail**
   (CLAUDE.md §4.5), so that domain loses its contents with power. The mitigation was never
   implementable, and the code never contained it. That is how `NP-SW-FAULTMSG-001` F1 went unnoticed.
   It is now corrected in `NP-FMEA-001`.

**Why severity is not reduced.** The interlock acts on an observed heart-rate change of more than
15 BPM from baseline. So the reflex has already begun when it fires. The control shortens exposure,
which lowers the probability of harm. It does not cap the harm of the reflex that trips it.

**Why the residual is P2, not P1, today.** The controls below are specified, implemented and
host-tested, but not one is verified on hardware:

- FAI-CV02 (cutoff latency ≤ 100 ms) has not run.
- The persistence log has not run on silicon.
- The interlock's R-peak source has two open gaps: it depends on A13's PPG (`OI-CVNSHW-03`), and
  the safety MCU has no R-R validity filter, by decision (`OI-CVNS-11`, closed 2026-10-04). A plausible false rhythm on `RPEAK_IN` was `OI-CVNS-14`, closed 2026-10-04 by building the ±5 BPM hub cross-check (host-tested, not run on silicon; its constants and false-trip rate are `OI-CVNS-15`).

P1 is the target once those four close. The rating stays **ALARP** either way, because S5 × P1 is ALARP.

#### 4.3.2 Risk controls (`NP-RM-001` §9 level) and their verification status

| # | Control | Level | Status |
|---|---|---|---|
| C1 | Safety-MCU cardiac interlock: HR change > 15 BPM → CVNS enable cut **within one main-loop iteration** (`NP-FW-CVNS-001` §5.4). *Corrected 2026-09-25: this row said "computed worst case < 5.1 ms", which assumed a TIM6 [ISR](GLOSSARY.md#isr) that does not exist* | 2 | Implemented, host-tested. **FAI-CV02 not run.** **(Rev 8) Does not detect most qualifying changes at resting rates:** the 5 s baseline refresh absorbs a step before the 8-interval mean has moved 15 BPM, so a sustained 70 → 50 BPM fall is never cut (`NP-FW-CVNS-001` OI-CVNS-12, §14.5; `OI-RISK2-08`). The host tests missed it because most of them advance SysTick 1 ms per beat, so no refresh lands. **(Rev 9) Redesigned 2026-10-01** by principal decision (`NP-FW-CVNS-001` Rev 10, OI-CVNS-12 closed). The cut is now against an 18 s history of 1 s snapshots, not a refreshed baseline, and every simulated qualifying change ending at ≥ 40 BPM is cut. Detection takes up to 18 s, and the cutoff is < 100 ms after detection (CLAUDE.md Rev 61 §4.2). Host-tested and mutation-checked. **FAI-CV02 not run. False trips are higher (`NP-FW-CVNS-001` OI-CVNS-13)** **(Rev 12) Re-scored with C1 as redesigned (§4.3.5):** counted as effective on the host for every change `REQ-CVNS-09` requires it to detect. Whether that requirement is clinically adequate is `OI-RISK2-09` |
| C2 | No enable until the baseline arms (8 intervals) (`NP-FW-CVNS-001` §5.4 step 3) | 2 | **Implemented 2026-09-25**, host-tested (`OI-RISK2-05`). *Corrected: until then this row read "Implemented", but the safety MCU granted CVNS on request and only its cutoff waited for arming. "Cross-validated against the hub's baseline" is withdrawn: the safety MCU never receives the hub's baseline* |
| C2a | **R-peak staleness:** while CVNS is granted, 3 s with no R-peak edge is a cardiac cutoff (`NP-FW-CVNS-001` §5.4 step 4) | 2 | **Implemented 2026-09-25**, host-tested (`OI-RISK2-05`) |
| C2b | **Safety-MCU [IWDG](GLOSSARY.md#iwdg):** a hung safety-MCU main loop resets within ~1 s, and the reset path holds every enable off | 2 | **Implemented 2026-09-25**, host-tested; timeout provisional, and running on silicon not yet shown (`NP-SW-CI-001` OI-SWCI-49) |
| C3 | 30 s re-enable lockout, then app confirmation and repeat impedance (`REQ-CVNS-09`). Who may confirm: the app whose protocol key signed the running session, or a physical action on the helmet (`NP-FW-HUB-001` `REQ-FWHUB-138`, the user, 2026-12-15, `OI-FWHUB-53`); not built, and until it is any central on an encrypted link can confirm | 2 | Implemented (the sender binding specified, not built) |
| C4 | **C3 persisted across power loss**, per user, failing closed (`NP-FW-CVNS-001` §5.4.1; SW01-M09) | 2 | Implemented, host-tested (12 fault-injection tests). **Not run on silicon** |
| C5 | A cutoff withholds cervical VNS for the triggering user until re-enabled. Other users are scoped out by the named profile | 2 | Implemented |
| C6 | Blanket warning to every profile, and a one-shot "is this your profile?" confirmation before a cervical upload, in Programming and Autonomous | 3 | Implemented (iOS, Android); the hub side is owed (`OI-FAULTMSG-03`) |
| C7 | Offline-fault explanation, and an unread-cutoff upload gate | 3 | Implemented (apps); the hub side is owed |
| C8 | Stimulation limits (`REQ-CVNS-04`), per-phase charge ceiling 40 µC/cm² | 2 | Implemented; electrode area PROVISIONAL (`OI-CHARGE-07`). *(Rev 17: `REQ-CVNS-04`'s session-length part is retired, 2026-11-11; the frequency, current and pulse-width parts stand. See hazard 25-f, `OI-RISK2-11`.)* |
| C9 | IFU contraindications and warnings (`NP-REG-CVNS-001` §7.3–§7.4) | 3 | Proposed text |

#### 4.3.3 The four hazards introduced by the change (§4.2), scored

| ID | Hazard | S | P | Rating | Basis |
|---|---|---|---|---|---|
| **25-a** | A power-loss-torn flash word raises a double-bit ECC NMI | **S1** | P2 | **ACCEPTABLE** | The NMI handler spins (`b .`), and there is no hardware [watchdog](GLOSSARY.md#watchdog). *(2026-09-25: an IWDG now exists, started just before the main loop. A spin inside the loop's gated NV write now resets the [MCU](GLOSSARY.md#mcu) instead of hanging, and a spin during the boot-time NV read happens before the IWDG starts. Both outcomes remain stimulation-off, so the rating is unchanged.)* **Every NV read runs with all enables off**: at boot before the main loop, or inside a write gated on `granted_mask == 0`. A hang is therefore fail-safe (no stimulation, and the hub's heartbeat detects the silent MCU). The harm is availability: the device hangs at every boot until serviced. Not a patient hazard |
| **25-b** | A future safety-MCU update path erases NV pages 62–63, silently clearing every outstanding cutoff | S5 | P1 | **ALARP** | No such update path exists today. Control: the pages are reserved in the linker script, and `NP-FW-CVNS-001` §5.4.1 requires any update path to preserve them. **A verification test is owed by whichever change adds the path** (`OI-RISK2-07`, carried from `OI-RISK2-05`) |
| **25-c** | Per-user scope trusts the named profile: the blocked person selects another profile and is not blocked | S5 | P2 | **ALARP** | Needs a deliberate act past two warnings (C6). A device-wide block was considered and rejected by the principal (2026-09-22), because it withholds a working therapy from people who had no event. That is the §4.4 item 3 trade-off, recorded in §4.3.4. *(Rev 12: **provisional on OI-CVNS-13.** The P2 rests on a deliberate act being rare. A nuisance cutoff (25-e) gives that act a motive, so a high measured nuisance rate re-opens this rating, §4.3.5)* |
| **25-d** | A cervical cardiac cutoff leaves auricular VNS (`NP_SAFETY_EN_VNS`) available to the same person | S5 | P1 (provisional) | **ALARP (provisional)** | Auricular stimulation has its own contact interlock only. Whether a person who just had a cervical cardiac reflex should also be withheld auricular VNS is a **clinical** question this file cannot settle. The control, if required, is a one-line change to `NP_CARDIAC_BLOCK_MASK` (`OI-RISK2-06`) |
| **25-e** | *(Rev 12)* **Nuisance cutoff:** C1 as redesigned cuts on [heart-rate variability](GLOSSARY.md#hrv), missed or split R-peak detections, or artefacts, with no cardiac event, and cervical VNS is withheld for 30 s, then until app confirmation and a repeat impedance check (`NP-FW-CVNS-001` OI-CVNS-13) | **S1** | **P5** | **ALARP** | The failure is in the fail-safe direction: stimulation stops, and no injury or discomfort is expected. The harm is a lost or interrupted session. **P5 because almost every device will see one:** in simulation, 0–100 % of 120 s sessions trip under white-noise jitter, and 75 % at 100 BPM with 50 ms SD and 1 % artefacts (`NP-FW-CVNS-001` §14.5.1, §14.6). That jitter is pessimistic for real HRV, so the real rate is unmeasured, and the rating is provisional on it. The ALARP justification is §4.3.5. Its second effect is on 25-c, not here |
| **25-f** | *(Rev 17, 2026-11-11)* **Session length is no longer bounded by a hardcoded limit:** over-long or repeated stimulation of the cervical vagus. The firmware's 60–120 s session bounds (`NP_CVNS_SESSION_MIN_S`, `_MAX_S`; `REQ-CVNS-04`, session part) are retired by the principal's decision of 2026-11-11, and a cervical block now runs for the length the signed protocol authors (`NP-FW-HUB-001` `REQ-FWHUB-78` (k)) | **not scored** | **not scored** | **PENDING: evaluation by Quality and Safety. Not accepted, not rated.** | **Entered by the change that retired the bound, not by the risk owner; ISO 14971 risk evaluation and acceptance are not that change's to make.** *What changed:* a block longer than 120 s used to be cut short by the library with no word; it is now delivered as authored, and nothing in the helmet limits how long one block is or how many blocks a protocol or a day holds. *Controls that still apply:* C1 to C4 (the cardiac interlock, `REQ-CVNS-09`, the pre-arm hold, R-peak staleness and the impedance hold) act for as long as stimulation runs, whatever its length; C8's per-phase charge ceiling (40 µC/cm²) and its frequency, current and pulse-width limits are unchanged; the length itself is the protocol's, signed, and visible to its author and reviewer. *What no control covers, from the files read:* cumulative exposure. The per-phase ceiling bounds one phase and says nothing about duration, there is no session or daily dose limit for a [charge-balanced](GLOSSARY.md#charge-balanced-biphasic) channel (the 150 mC/cm² session ceiling is for DC channels only, CLAUDE.md §3), and the retired 120 s bounded one block only, never a treatment or a day. No document in the set states a health or safety basis for a maximum cervical stimulation time; `NP-REG-CVNS-001` §3.2 gives gammaCore's session as 120 s as an equivalence figure, and that labelling has not been checked against its source (register `UC-145`). So the residual risk cannot be stated as a rating from the files: whether long or repeated cervical stimulation is a hazard beyond the cardiac reflex C1 guards, at what duration, and whether the control is a protocol-level limit, a labelled dose or a restored bound with a source, is the evaluation owed. *Consequences recorded elsewhere:* the regulatory argument (`NP-REG-CVNS-001` §3.2 note); the open question whether the language should state a maximum (`NP-FW-HUB-001` `OI-FWHUB-35` (h)). Open item: `OI-RISK2-11` |

#### 4.3.4 ALARP justification (`NP-RM-001` §4.4)

1. **Options considered.**
   - Remove cervical VNS from Autonomous (P1b).
   - Persist the lockout in safety-MCU flash (P1, taken).
   - A device-wide lockout rather than per user.
   - Dedicated cardiac sensing on A14, rather than A13's PPG (`OI-CVNSHW-03`).
   - Adding auricular VNS to the block mask (25-d).
   - *(Rev 12)* Six rules for C1 and its R-peak input: a band-gated baseline refresh; the 18 s lagged comparison (taken, `NP-FW-CVNS-001` Rev 10); a median estimator; a 12-interval window; a longer horizon or a lower floor; and the hub's long-interval pulse gate (taken, Rev 11). The reasons for each are in `NP-FMEA-001` FMEA-M05-09's ALARP justification and `NP-FW-CVNS-001` §14.5.1 and §14.6.1.
2. **Why the selected controls.** C1–C5 are level-2 controls in the Class C processor that owns the
   enable line (CLAUDE.md §4.2). No app-side path can release them.
3. **Why further reduction is not reasonably practicable today.**
   - **P1b** would remove a therapy mode for every user, to cover a gap C4 now closes.
   - **A device-wide lockout** withholds therapy from people with no event. The residual it removes
     (25-c) needs deliberate misuse past two warnings.
   - **Dedicated sensing** is an open design question (`OI-CVNSHW-03`), not a rejected one.
   - **25-d** is deferred to clinical review, not rejected.
4. **Residual risk.** S5 × P2 = ALARP now, S5 × P1 = ALARP after verification. The hazards 25-b, 25-c
   and 25-d are ALARP, and 25-a is ACCEPTABLE.
5. **Benefit versus risk.** Cervical VNS is a [T2](GLOSSARY.md#t2), 510(k)-track therapy with a predicate that uses an
   equivalent interlock concept (gammaCore, K163334/K173323; `NP-REG-CVNS-001`). **This justification
   is provisional:** the benefit–risk conclusion is for the [510(k)](GLOSSARY.md#510k) clinical evaluation. It is recorded
   here so the ALARP rating has the §4.4 content it requires, not in place of that evaluation.

**What would move the rating.**
- **To P1:** FAI-CV02 passes, C4 runs on silicon, and `OI-CVNSHW-03` closes and `OI-CVNS-15` is settled (`OI-CVNS-14` closed 2026-10-04, built, not yet run on silicon).
- **Worse:** a hardware result that breaks the < 100 ms cutoff, or a finding that A13's PPG
  degrades undetected.
- **(Rev 8) Such a finding now exists, on the host rather than hardware:** C1 misses most qualifying
  heart-rate changes (`OI-RISK2-08`). The rating above is **not** re-scored here, because
  re-scoring is the Quality Lead's act (`NP-RM-001` §8.2). It is owed.
- **(Rev 9) The finding is fixed on the host, and the re-score is still owed.** C1 was redesigned on
  2026-10-01 (`NP-FW-CVNS-001` Rev 10). The re-score should weigh C1 as redesigned, including two
  things:
  - Detection now takes up to 18 s from onset, where the old text implied 100 ms.
  - Nuisance cutoffs are more frequent (`OI-CVNS-13`).
- **(Rev 11) The unit-level row now exists:** `NP-FMEA-001` FMEA-M05-09 (Rev 18) scores the failure
  mode and proposes S5 × P1 = ALARP for C1 as redesigned. That proposal is an input to the
  re-score, and it is not the re-score. Two residuals it names belong in the re-score:
  - A change ending between 20 and 40 BPM is not guaranteed to be cut.
  - A change spread over more than 5 s is outside the requirement, and is not cut by design.

  `NP-FW-CVNS-001` §14.6.1 adds two more: 50 → 37.5 BPM, and a 2–3 s pause at ≤ 60 BPM, are no
  longer cut incidentally.
- **(Rev 12) Re-scored, §4.3.5.** The residual stays **S5 × P2 = ALARP**, and P1 is still the target.
  The P1 list now has two more items:
  - `OI-RISK2-09` closes. That is the clinical answer on whether `REQ-CVNS-09`'s detection
    requirement is adequate for cervical VNS.
  - FAI-CV02 passes as amended (`NP-FW-CVNS-001` Rev 10). That means CV02-A (cutoff ≤ 100 ms from
    detection) and CV02-F (every rise and fall detected ≤ 18 s from onset).
- **Worse (Rev 12):** a clinical answer that a change §4.2 leaves undetected is a cervical hazard.
  A measured nuisance rate that makes profile switching (25-c) a likely response would also make it
  worse.

#### 4.3.5 RISK-25 re-scored with C1 as redesigned (Rev 12, 2026-10-01, `OI-RISK2-08` item 1)

**Trigger (`NP-RM-001` §8.2 item 1).** The trigger has two parts:
- **The audit finding.** C1 as built did not detect most qualifying heart-rate changes
  (`NP-FW-CVNS-001` Rev 9, OI-CVNS-12; Rev 8 here).
- **The design changes that followed:**
  - the 18 s lagged comparison (`NP-FW-CVNS-001` Rev 10, principal decision 2026-10-01);
  - the hub's long-interval `RPEAK_IN` pulse gate (Rev 11 there);
  - the unit-level row for the failure mode (`NP-FMEA-001` FMEA-M05-09, Rev 18 there).

The re-score was performed at the Quality Lead's direction on 2026-10-01. **Approval (§8.2 item 3):
the ratings below were approved by the Quality Lead (interim: Steve Hickman, CEO) on 2026-10-01.**
Approval covers four things: this subsection's ratings, hazard 25-e and its ALARP justification, the
note on 25-c, and FMEA-M05-09's residual S5 × P1 = ALARP at unit level. It does not close the
verification that would move RISK-25 to P1, or `OI-RISK2-09`.

**Pre-change and post-change rating (§8.2 item 2).**

| | Severity | Probability | Rating (`NP-RM-001` §4.3) |
|---|---|---|---|
| **As recorded, Rev 5 – Rev 11** | S5 | Initial P3; residual P2, scored on C1 as effective | Residual **S5 × P2 = ALARP** |
| **Correction of record: C1 as built from 2026-09-23 until `NP-FW-CVNS-001` Rev 10** | S5 | Residual **P3**: no control reduced the probability for a sustained change at resting rates | Residual **S5 × P3 = UNACCEPTABLE** |
| **Post-change (this re-score), C1 as redesigned** | **S5** | Initial **P3**; residual **P2** now, **P1** target | Initial **UNACCEPTABLE**; residual **S5 × P2 = ALARP** (target S5 × P1, still ALARP) |

**Why the correction of record is P3.** Control C1 was the only one that acted on a heart-rate
change, and for the RISK-25 hazard direction at resting rates it did not act. A 70 → 50 BPM fall was
cut in 0 % of simulated trials, and FAI-CV02's 70 → 90 BPM rise in about 30 % (`NP-FW-CVNS-001`
§14.5). The other controls did not stand in for it:
- C2a acts only on a gap of 3 s or more, a rhythm below 20 BPM.
- C3–C7 act after a cutoff that did not come.
- C8 bounds the stimulus, and the initial P3 already assumes it.

So the residual for that period equals the initial probability. This is the second time RISK-25's
residual has rested on a control that did not perform as scored. The first was FMEA-M05-06's
battery-backed lockout (§4.3.1).
**No patient was exposed.** The firmware ran only on the host, no A14 unit exists, and T2 is not
released. As at `NP-DHF-001` Rev 49, under the development-mode posture **no QMS/CAPA record is
opened**: this is a design-stage finding corrected before any build.

**Why the post-change residual is P2, unchanged.**
1. **C1 now detects every change `REQ-CVNS-09` (`NP-HW-CVNS-001` §3; CLAUDE.md §4.2 since Rev 62 points there) requires it to detect, on the host.** Every 16–40
   BPM step and 2.5–5 s ramp from 50–110 BPM is cut in 100 % of simulated trials. The longest
   latency is 15.9 s for a final rate ≥ 40 BPM. Seven real-time host tests pin it, and each is
   mutation-checked (`NP-FMEA-001` FMEA-M05-09). The unit-level residual is therefore S5 × P1.
2. **Detection up to 18 s after onset is not a degradation of what Rev 5 scored.** Any detector on
   an 8-interval mean needs about seven post-change beats before the mean has moved 15 BPM. The
   "< 100 ms" in force at Rev 5 could never have held from onset. FAI-CV02's CV02-A counted it
   from the first out-of-window R-peak, and it could not have passed as written even with no
   refresh (`NP-FW-CVNS-001` §14.5).
   The 18 s is the first stated bound on a latency the control always had. Whether that latency is
   clinically adequate has never been answered, then or now, so it goes to `OI-RISK2-09`. It is not
   folded into P.
3. **It is not P1, for the same reasons as §4.3.1.** None of these has happened:
   - FAI-CV02 has not run.
   - C4 has not run on silicon.
   - `OI-CVNSHW-03` and `OI-CVNS-15` are open. (`OI-CVNS-11` and `OI-CVNS-14` closed 2026-10-04; the cross-check behind `OI-CVNS-14` is not run on silicon.)

   `OI-RISK2-09` joins them. A system-level P2 over a unit-level P1 is consistent: the unit row
   counts host verification of the rule, and this rating waits on the hardware and the R-peak
   source.

**Residuals the rule leaves.** They are carried in `OI-RISK2-09`, not scored as separate hazards.
Each is a change that `REQ-CVNS-09` does not require the interlock to detect, so whether it is a
cervical hazard is a clinical question, not a firmware one:
- (i) A change ending between 20 and 40 BPM is not guaranteed to be cut. Below 20 BPM, C2a acts
  (FMEA-M05-09).
- (ii) A change spread over more than 5 s is not cut by design (`test_slow_drift_not_cut`).
- (iii) 50 → 37.5 BPM with every 4th beat absent is no longer cut incidentally (`NP-FW-CVNS-001`
  §14.6.1).
- (iv) A single 2–3 s pause at ≤ 60 BPM is no longer cut incidentally (same section).

**Hazard 25-e (nuisance cutoff): ALARP justification (`NP-RM-001` §4.4).**
1. *Options considered* (`NP-FW-CVNS-001` §14.6, §14.6.1):
   - The hub's long-interval pulse gate. Taken: 1 % missed detections at 50 BPM now trip 0.3–0.7 %
     of sessions, against 61–64 % before.
   - An R-R validity filter on the safety MCU (`OI-CVNS-11`). Not taken: closed 2026-10-04, principal decision, artefact rejection stays upstream (`NP-FW-CVNS-001` §14.4.2).
   - A median estimator.
   - A 12-interval window.
   - A 1 s persistence requirement.
   - An MCU refractory period.
   - A shorter horizon, or a higher threshold.
2. *Why the selected control:* the pulse gate removed the largest cause below 60 BPM with no loss of
   detection. Every qualifying step and ramp is still cut.
3. *Why further reduction is not reasonably practicable today.* Each of these was simulated and
   rejected, or is held open:
   - **The median** never detects dropped-beat bradycardia.
   - **The 12-interval window** breaks the 18 s detection bound.
   - **Persistence** barely helps.
   - **The refractory** adds nothing behind the hub.
   - **A shorter horizon or a higher threshold** lowers detection of an S5 hazard to reduce an S1
     nuisance. That trade is not acceptable.
   - **The residual cause** is missed and split detections. Class C cannot filter it, because a
     missed detection is indistinguishable from a dropped beat. It needs measured A13 detection
     rates (FAI-CV03 or earlier) and a clinical acceptable nuisance rate (`OI-CVNS-13`).
4. *Residual:* S1 × P5 = ALARP. It is provisional, because the rate is a simulation upper bound and
   the real rate is unmeasured.
5. *Benefit versus risk:* a nuisance cutoff costs a session, and a missed cutoff risks a cardiac
   event. The rule is weighted toward the second on purpose.

**Effect on 25-c.** 25-c's P2 assumes that switching to another profile to get round a cutoff is a
rare, deliberate act past two warnings. A frequent false cutoff gives a user a reason to do it. 25-c
stays S5 × P2 = ALARP, **provisional on OI-CVNS-13's measured nuisance rate**. If that rate makes
profile switching a likely response, 25-c is re-scored, and the device-wide lockout rejected in
§4.3.4 has to be weighed again.

### 4.4 Auricular VNS current ceiling changed twice, with no hazard of record (Rev 16, 2026-10-08, GitHub #554, #559, PR #557)

**What changed in the design** (`CLAUDE.md` Rev 67 and Rev 68, on the principal's instruction):

| | Control as it stood | Control now |
|---|---|---|
| Auricular VNS current ceiling (A13) | **≤ 2 mA**, in the validator, the compiler, the hub clamp and the taVNS gate (`REQ-VNSC-03`) | Rev 67 removed it. **Rev 68 set ≤ 40 mA**, a stop-gap derived from the per-phase charge limit: 40 µC/cm² × 0.5 cm² ÷ 500 µs (`VNS_MAX_MILLIAMPS`, register row `UC-079`) |
| Per-phase charge limit, 40 µC/cm², on the safety MCU (`REQ-VNSC-04`) | In force | **Unchanged**; it is now the only hardware-enforced bound, and at the 250 µs default it alone permits 80 mA |
| Contact-impedance confirmation before enable | In force | Unchanged |

**What this file holds about it: nothing.** The 2 mA appears in no hazard analysis, because A13 has none
(`OI-RISK2-02`), and no document says what hazard it controlled (`OI-VNSCLIP-09`, `UC-072`). So this entry
records a change to a control that was never entered as a control. **Removing or relaxing a safety control is an
ISO 14971 decision (`CLAUDE.md` §18), and no risk assessment preceded either change.** The ceiling is 20 times
higher than it was and has no hazard of record to be compared against.

**Hazards this change bears on, recorded unscored** on the principle of §4.1 (disposition and rating are separate
acts, `OI-RISK2-01`). Each also belongs in `NP-HW-VNSCLIP-001` §7's input list:

| Candidate hazard | Why the change bears on it |
|---|---|
| Pain or discomfort at the ear at doses between 2 mA and 40 mA | The studies titrate to the pain threshold, and the 2 mA is gone. The only bound left is a figure derived for tissue damage, not for sensation |
| Skin heating or burn under the pad | Governed by mean and RMS current density, where frequency matters. The zone model's boundaries for it (about 6 mA at 500 µs and 25 Hz) are placeholders (`UC-075`, `UC-076`) and **advisory to the safety MCU** |
| Charge-density overexposure at a smaller real pad | The 40 mA, like the charge limit, scales with an **unmeasured, provisional** 0.5 cm² area (`UC-006`, `OI-CHARGE-07`) |
| Stimulation near the carotid sheath or cardiac effects via the auricular branch | `OI-NPPS-VNS-01` (f); and hazard 25-d, which asks whether auricular VNS should be withheld after a cervical cardiac cutoff (`OI-RISK2-06`) |
| Driver delivers more than commanded (no independent hardware current limit stated) | The auricular driver's compliance voltage and current sense are not in any document (GitHub #559) |

**Not re-scored, not accepted.** No score, control rating or ALARP statement in this file changes. The 40 mA is a
**stop-gap pending a decision**, and nothing here approves it as a risk control. Scoring belongs to the Quality
Lead (interim: Steve Hickman, CEO), with Clinical, and may need input from medical professionals (#559).

### 4.5 A19 vibrotactile pad: the vestibular hazard, entered unscored (Rev 20, 2026-12-11, `OI-ACC-12` (a))

**Why it is here.** A19, the 40 Hz vibrotactile pad (`NP-ART-001`), has no specification and no risk register, so its
hazard is held in this file under §4, as RISK-25 is. `OI-ACC-12` (a) asked for it in `NP-RM-001`, whose §8.1 names
this file, with `NP-RISK-003` and `NP-RISK-004`, as the risk file of record. Being in this file meets the risk-file half
of the pad's second release gate, rated or not (the principal, 2026-12-11; `NP-ACC-PRIORITY-001` §5 rank 1; `OI-ACC-10`,
closed 2026-12-07); the other half is the pad's limits (`OI-HLIM-15`, open).

| ID | Hazard | Sequence of events | Harm reported |
|---|---|---|---|
| `RISK-VIBPAD-01` | Low-frequency vibration of the head reaching the vestibular system | The pad drives 40 Hz vibration into the skull at its site, the temple region of the temporal wing (since 2026-12-08: `NP-ACC-PRIORITY-001` `OI-ACC-13`; the coordinate is open, `NP-TOOL-SHELL-002` `OI-TSHELL2-09`), and the skull carries it to the labyrinth | Dizziness, nystagmus and headache |

**The evidence, as `NP-ACC-PRIORITY-001` §8 cites it** (the sources were not re-read for this entry):
- Vibration at the mastoid is the clinical stimulus for vibration-induced nystagmus. The mastoid is the most effective
  site, and the forehead is considerably less efficient where measured (Dumas et al., *Front Neurol* 2017;8:41).
  Skull vibration anywhere can reach the labyrinth.
- Dizziness and headache were reported with head-worn 40 Hz vibration, in 2 of 30 (Bae et al. 2025).

**The move off the mastoid is not counted as a control.** It was made for a reason of its own (the audio cup's bone
element keeps the mastoid, `OI-ACC-13`), no source measures the pad's site, and skull vibration anywhere can reach the
labyrinth.

| Control or verification | State |
|---|---|
| Limits for the pad: session length, cumulative exposure, per day | None set (`OI-HLIM-15`, open); only an acceleration range is stated |
| Tolerability in healthy adults (dizziness, nystagmus, skin) at the pad's acceleration range and session length | **Protocol drafted** (2026-12-20): `NP-CLIN-VIBPAD-001` Rev 1, DRAFT; Clinical still writes n, pass criteria, sites and cost into it (`OI-ACC-12` (b)). The pad is released only within the acceleration and session length it tests, and it runs after `OI-HLIM-15` sets the limits (the principal, 2026-12-20, its §12.2 Q-P2) |
| Information for safety (`NP-RM-001` §9, level 3): the pad's instructions name diagnosed vestibular disorders as a reason not to use it, and tell the wearer to use the pad seated | **Decided** (the principal, 2026-12-20, `NP-CLIN-VIBPAD-001` §12.2 Q-P3); drafted as `NP-IFU-001` IFU-51, held for Clinical review (`OI-IFU-07`). Not in force: the pad is not released |
| People with an undiagnosed vestibular asymmetry, on whom the hazard falls (Dumas et al. 2017: healthy people with symmetric function rarely show nystagmus to skull vibration) | **No control reaches them**: the instructions name diagnosed disorders only, and the study excludes diagnosed ones and samples undiagnosed ones only by chance. The seated-use instruction addresses the fall. **The rating of this entry states that residual** (the principal, 2026-12-20); the rating stays Clinical and Safety's |

**Not rated.** No severity, probability or rating is entered, and none is implied by the order of this file. Entry and
rating are separate acts (§4.1; `NP-RM-001` §8.2). The rating is Clinical and Safety's (`OI-ACC-12`), approved by the
Quality Lead (`NP-RM-001` §8.2 item 3). Release gate (2) does not wait for the rating (the principal, 2026-12-11).

**The skin at the pad's contact** is entered beside it as `RISK-VIBPAD-02` (§4.6; the principal, 2026-12-11).

### 4.6 A19 vibrotactile pad: the skin at the contact, entered unscored (Rev 21, 2026-12-12, the principal, 2026-12-11)

**Why it is here.** `OI-ACC-12` (a) asked only for the vestibular hazard (§4.5), and the principal asked on 2026-12-11
for the skin at the pad's contact as well. It is held under §4 for the same reason: A19 has no specification and no
register. Every fact below is from `docs/reference/accessories-roadmap.md`, the pad's only description, which is
provisional.

| ID | Hazard | Sequence of events | Harm |
|---|---|---|---|
| `RISK-VIBPAD-02` | The pad's contact with the skin of the temple | (1) The pad vibrates against the skin at 0.6–1.2 G peak, sine, continuously, for a 20-minute session target. (2) A [Shore](GLOSSARY.md#shore-hardness) 30A silicone face rests on the skin for the session. (3) A voice-coil actuator (the bench shortlist, `NP-ACC-PRIORITY-001` `OI-ACC-11`) dissipates power behind that face, and its draw is unmeasured (`OI-ACC-11` (d)) | No source in the document set characterises one. The candidates are those these sequences carry on any part in contact with skin: irritation, redness or abrasion (1); a contact reaction to the material (2); heating of the skin (3) |

| Control or verification | State |
|---|---|
| Tolerability in healthy adults, skin included, at the pad's acceleration range and session length | **Protocol drafted** (2026-12-20): `NP-CLIN-VIBPAD-001` Rev 1, DRAFT, §9.5 (`OI-ACC-12` (b)) |
| Biocompatibility of the contact face for skin contact ([ISO 10993-1](GLOSSARY.md#iso-10993-1)) | Not evaluated: A19 has no specification, and no material is chosen beyond "Shore 30A silicone" |
| Skin temperature at the contact ([IEC 60601-1](GLOSSARY.md#iec-60601-1)'s limits for applied parts) | Not measured: the actuator is not chosen, and its draw is unmeasured (`OI-ACC-11` (d)) |

**Not rated**, as for §4.5: no severity, probability or rating is entered. The rating is Clinical and Safety's, approved
by the Quality Lead (`NP-RM-001` §8.2 item 3).

### 4.7 T1 tDCS: sessions run back to back, entered unscored (Rev 23, 2026-12-12, `NP-RM-001` §6.3)

**Why it is here.** `NP-RM-001` §6.3 lists running tDCS sessions back to back, after a device reset included, as
reasonably foreseeable misuse that hazard identification must address. Until this entry no register in the risk file
named tDCS. The session that closed `OI-HLIM-08` (#1431) found the gap; an unaddressed hazard found in review is the
last trigger of `NP-RM-001` §8.3. T1 tDCS runs through A18, the tES pads and leads (`NP-ART-001` §2.5), which have no
specification and no register (`OI-ART-11`), so the hazard is held under §4, as RISK-25 and the A19 hazards are.

| ID | Hazard | Sequence of events | Harm |
|---|---|---|---|
| `RISK-TESPAD-01` | Direct current through the scalp in tDCS sessions run back to back: each session's charge is bounded, and the total across sessions is not | (1) A session runs, and the safety MCU withdraws the channel's enable when the [commanded charge](GLOSSARY.md#commanded-dose) reaches 150 mC/cm² times the declared pad area (CLAUDE.md §4.2; `NP-DT-001` DI-SAFE-01; `NP-FMEA-001` §3.3). (2) The session ends, and the next one starts from zero: the count is zeroed whenever a session starts (`np_charge_monitor_reset_session()`, on the `session_active` 0→1 transition, `NP-FMEA-001` FMEA-M03-04), and it is held in RAM (`s_charge_nc[]` in `np_charge_monitor.c`), so a device reset clears it too. A pause does not (FMEA-M03-04). (3) An accepted upload starts a session at once (CLAUDE.md §4.6), and nothing counts sessions or charge across sessions (`docs/reference/health-limits.md` §2 item 1): the headset keeps no clock across a power cycle (no [RTC](GLOSSARY.md#rtc) backup, CLAUDE.md §2.3), no daily total is kept, and an owner's `max_sessions_per_day` for `tdcs` is parsed and never checked (`NP-NPPS-REF-001` §7, `REQ-NPPS-63`, not built). (4) So a wearer can run as many sessions as they choose, one after another, each inside the ceiling | For tDCS the document set names mild irritation of the skin under the electrodes, and rates charge beyond the ceiling within one session as S4, serious, without naming the injury. No source in it names a harm of repetition as such (below) |

**Harm, as the document set cites its sources** (the papers were not re-read for this entry):
- **Skin under the electrodes.** Mild irritation (`NP-IFU-001` IFU-39, draft, which takes it from `NP-RM-001` §4.1's S2
  example, "mild scalp irritation from electrode contact"). For tES a burn is named only where contact fails, an
  electrode lifting or its gel drying (`NP-FMEA-001` FMEA-M06-03; `NP-FMEA-GEOM-001` FMEA-G02-01), never for repetition.
- **Tissue.** `NP-FMEA-001` rates charge beyond the ceiling within one session as S4, serious, and names no injury
  (FMEA-M03-01, -02, -05). The one damage threshold for DC in the evidence base is a rat lesion figure of 5,240 mC/cm²
  (Liebetanz et al. 2009, `NP-DT-001` §3.2.1), which `docs/reference/health-limits.md` §6 reads as an extrapolated
  zero-lesion intercept for cathodal stimulation. No source in the set says whether charge from separate sessions adds
  toward either.
- **Repetition.** Bikson et al. 2016 report no serious adverse effect in more than 33,200 sessions of up to 40 min, 4 mA
  and 7.2 C, and no cumulative effect in patients with more than 1,000 sessions (`docs/reference/health-limits.md` §8.3
  row B5). Antal et al. 2017 call conventional tES safe at "<4 mA, up to 60 min duration per day" and ask a rationale for
  longer protocols; whether that is a per-day limit is `OI-HLIM-17`. Two sessions that each run to the ceiling at 2 mA
  last about 62 min together, past that 60, since one reaches it in roughly 31 min on a standard pad (`NP-DT-001`
  §3.2.1). The absence of a named harm is an absence of evidence, not evidence that repetition is safe, as
  `docs/reference/health-limits.md` §8.3 says of doses combined across sites.

| Control or verification | State |
|---|---|
| Commanded-charge ceiling, 150 mC/cm² per session per electrode, on the safety MCU (CLAUDE.md §4.2; `NP-DT-001` DI-SAFE-01; `NP-FMEA-001` SW01-M03) | **In force: the existing control.** It bounds each session and says nothing of the next (`docs/reference/health-limits.md` §2 item 1). The figure is provisional pending Regulatory (`OI-CHARGE-06`), and the pad area it divides by is unmeasured (`OI-CHARGE-07`) |
| A pause cannot restart the count (`NP-FMEA-001` FMEA-M03-04) | In force. It holds within a session, not between sessions |
| App caution at 100 mC/cm² per session (zone model) | Per session. It asks for an acknowledgement and bounds nothing; the boundary is a placeholder (`UC-077`) |
| A daily total, or a count of sessions per day | **None.** None is adopted (`OI-HLIM-01` Q3 A, the principal, 2026-11-13). Whether tDCS needs one is with Clinical (`OI-HLIM-02` row B5, sent 2026-12-08) and the principal (`OI-HLIM-17`). A total kept in the app would not hold in Autonomous operation (`docs/reference/health-limits.md` §8.1 Q3) |
| Information for safety on repeated sessions | **None.** The draft consent text says the safety processor limits the charge "a session" can give, and nothing of repetition (`NP-IFU-001` IFU-39) |

**Not rated.** No severity, probability or rating is entered, and none is implied by the order of this file. Entry and
rating are separate acts (§4.1; `NP-RM-001` §8.2). The file held no rating for this hazard before this revision and
holds none after it (`NP-RM-001` §8.2 item 2). The rating is Clinical and Safety's, approved by the Quality Lead
(`NP-RM-001` §8.2 item 3), and is `OI-RISK2-12`. Whether a limit across sessions is needed is decided apart from it
(`OI-HLIM-02`, `OI-HLIM-17`); if one is adopted, it is a control the rating weighs.

**Not entered.** [HD-tDCS](GLOSSARY.md#hd-tdcs) (T2) is counted and reset the same way (`NP-FMEA-001` §3.3, FMEA-M03-04), and is used under
clinician supervision (`NP-RM-001` §6.2). `NP-RM-001` §6.3 names tDCS only, so HD-tDCS is not entered here; whether it
needs an entry of its own is part of `OI-RISK2-12`. The pad's own hazards, its area among them (`NP-FMEA-001`
FMEA-M03-05), are not entered either (`OI-ART-11`).

## 5. Risks the architecture change created

New hazards, carried in the per-artifact registers under prefixed IDs so the `RISK-NN` sequence
stays closed:

| ID | Hazard | Register | Source |
|---|---|---|---|
| `RISK-HEX-01` | ~30 series perimeter seals for one IPX4 claim, with no per-tile seam-length budget | `NP-RISK-003` | `NP-HEX-ZM-001` §6 |
| `RISK-SHELL-01` | Partially-seated tile answers I2C and returns a plausible but wrong dose reading | `NP-RISK-004` | `NP-DRV-SHELL-002` §5.1.3a, SH2-DRC-10b |
| `RISK-SHELL-02` | 18 continuously dissipating cluster controllers behind the dominant outward thermal resistance | `NP-RISK-004` | `OI-SHELL2-11` |
| `RISK-SHELL-03` | `SAFE_EN[n]` polarity inverted between `NP-DRV-SHELL-002` §6 and the safety MCU — a power-on reset that is "safe" under one convention is "stimulation enabled" under the other | `NP-RISK-004` | `OI-CONV-01` |
| `RISK-HUB-01…03` | Tethered cover reaching the fan intake; finger access through the service door; [Boa](GLOSSARY.md#boa) fatigue at a non-replaceable hub-segment bend | `NP-RISK-004` | `NP-FAI-HUB-001` §9 |

---

## 6. Change-control effect

`NP-RM-001` §8.1 currently reads that RISK-01…25 as documented in `NP-RISK-001` are under QMS change
control effective 2026-05-13. That statement is amended, not withdrawn:

> The ISO 14971 risk file of record is **`NP-RISK-002` together with `NP-RISK-003` and
> `NP-RISK-004`**, effective 2026-08-11. `NP-RISK-001` Rev 3 remains the baseline record for the
> period 2026-05-13 to 2026-08-11 and is retained in `docs/superseded/`. The `RISK-NN` sequence
> remains closed at 26 and append-only. No risk was removed from the file by this re-baseline.

`NP-QMS-DC-001`, `NP-QMS-CAPA-001` §8.2 and `NP-DHF-001` are updated to point here.

---

## 7. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| **OI-RISK2-01** | Re-score the carried risks against the `NP-RM-001` §4 severity × probability scales **at the new architecture's numbers**. This document deliberately re-scores nothing — disposition and re-scoring are separate acts, and mixing them would hide which judgements changed. RISK-16 (5 → ~30 seals) and RISK-22 (≤ 1 N lever → 34.2–57.0 N plate) are the two whose scores most plainly no longer hold. | Quality + ME | ISO 14971 file currency |
| **OI-RISK2-02** | **Hazard analysis for A11 (audio cup), A12 (intranasal [Y-probe](GLOSSARY.md#y-probe)) and A13 (auricular VNS/HRV clip).** Three shipping T1 modalities with no entries in any risk register, ever. ~~Blocked behind `NP-ART-001` OI-ART-04 (they have no specification to analyse).~~ **UNBLOCKED 2026-09-20 (GitHub #332)** — all three now have owning specifications, and each supplies an unscored hazard-input list in its §7 (§4.1). The item stays **OPEN**: the analysis itself has not been performed, and the specifications are DRAFT, so some inputs (electrode area, exposure ceilings, materials) are still open items rather than values. **Extend it to A15**, which has no risk register entry of any kind — `RISK-PWRTH-01` and `-03` sit in `NP-PWR-THERM-001` §15 rather than in this file. | Quality + Systems | **ISO 14971 completeness; T1 release** |
| **OI-RISK2-03** | Confirm the five RETIRED dispositions (RISK-01, -07, -09, -11, -15) with a second reader. *(Rev 15: this said "nine", a count from the first draft that §3 corrects.)* Each rests on a claim that a mechanism no longer exists in the design — the failure mode of this document is a hazard retired because its *old* description stopped matching, while the hazard itself moved somewhere nobody looked. RISK-11 and RISK-15 are the two worth re-testing hardest. | Quality | Risk file integrity |
| ~~**OI-RISK2-05**~~ | **✅ CLOSED 2026-09-25 (GitHub #437).** `NP-FMEA-001` Rev 12 re-derives FMEA-M05-01 to -05 and M02-02/-04 against the code. **Two missing controls were built by principal decision instead of scored away:** an **IWDG** (`np_hal_iwdg.c`), and a Class C **pre-arm hold and 3 s R-peak staleness cutoff** in `np_cardiac_interlock.c` (C2, C2a, C2b above). Rows whose controls still do not exist are routed to `NP-FMEA-001` **OI-FMEA-12** (no heartbeat sequence counter, no tick-liveness check, M05-07's [SPI](GLOSSARY.md#spi) timeout); R-R validity filtering stays with `NP-FW-CVNS-001` OI-CVNS-11. **The update-path test obligation (hazard 25-b) moves to OI-RISK2-07** and is not dropped. Original text: **`NP-FMEA-001` §3.5 (SW01-M05) scores controls the code does not contain.** Found re-scoring RISK-25, and only FMEA-M05-06 is corrected here. FMEA-M05-01 claims a 10 s data-loss soft cutoff, and `NP-FW-CVNS-001` §5.4 item 3 says the safety MCU has none. FMEA-M05-03 describes `uint16_t` saturating arithmetic, and the code uses a signed `int16_t` comparison. FMEA-M05-04 says 5 baseline beats, and the code uses 8. §2's watchdog row relies on a hardware IWDG, and **the safety-MCU firmware configures no IWDG**. Each residual rating resting on these needs re-deriving from the implemented module, as `OI-FMEA-07` did for SW01-M03. Also: any future safety-MCU update path must carry a test that NV pages 62–63 survive it (hazard 25-b). **Added 2026-09-25 (Rev 6, GitHub #437): `NP-FMEA-001` FMEA-M02-05 now depends on this item.** Re-authored under OI-FMEA-11, its residual is **S5×P1 ALARP**. The scenario nothing backstops is a hung safety-MCU main loop, which runs neither the heartbeat check nor the pin writer. **An IWDG is the feasible further reduction whose absence leaves that ALARP justification incomplete.** FMEA-M02-02 and -04, and §3.2's "hardware TIM" claim (the code uses a SysTick counter), still stand unre-derived here | Quality + FW | RISK-25 moving to P1; FMEA-M02-05 ALARP justification |
| **OI-RISK2-06** | **Clinical question for hazard 25-d:** should a cervical cardiac cutoff also withhold auricular VNS from the same person? If yes, add `NP_SAFETY_EN_VNS` to `NP_CARDIAC_BLOCK_MASK`. That is a one-line change, and the principal's "block only what it was meant to block" then has a clinical answer rather than an assumed one | Clinical + Safety | — |
| **OI-RISK2-07** | **Hazard 25-b's owed verification, carried from OI-RISK2-05 when it closed (2026-09-25).** Any change that adds a safety-MCU firmware update path must carry a test that NV pages 62–63 (the persisted per-user cardiac cutoff) survive the update. No such path exists today | Quality + FW | The first safety-MCU update path |
| ~~**OI-RISK2-08**~~ | **✅ CLOSED 2026-10-01 (Rev 12).** Item 1 is done: RISK-25 was re-scored with C1 as redesigned (§4.3.5), at the Quality Lead's direction. The ratings were approved by the Quality Lead (interim: Steve Hickman, CEO) on 2026-10-01. **The residual stays S5 × P2 = ALARP, with a P1 target.** The period when C1 as built missed most changes is corrected of record to S5 × P3 = UNACCEPTABLE, with no patient exposure and no CAPA. New hazard **25-e** (nuisance cutoff) is S1 × P5 = ALARP. 25-c is provisional on OI-CVNS-13. FMEA-M05-09's S5 × P1 is approved. **Carried forward:** the clinical adequacy of `REQ-CVNS-09`'s detection requirement goes to **OI-RISK2-09**, and FAI-CV02 still has not run. Original text: **RISK-25 control C1 does not detect most of the heart-rate changes it exists to catch (raised 2026-09-29).** `NP-FW-CVNS-001` OI-CVNS-12: the safety MCU's unconditional 5 s baseline refresh absorbs a sustained step before the 8-interval mean has moved 15 BPM. At 70 BPM a 20 BPM fall, the RISK-25 hazard direction, is never cut, and FAI-CV02's own +20 BPM step is cut in about 30 % of trials. The residual P2 was scored on C1 as effective. **Owed:** (1) a re-score by the Quality Lead under `NP-RM-001` §8.2, with C1 as it actually performs; (2) an `NP-FMEA-001` SW01-M05 row for "qualifying change absorbed by the baseline refresh", which no row covers; (3) ~~the redesign itself, a principal decision on Class C behaviour (OI-CVNS-12)~~ **done 2026-10-01 (Rev 9):** the principal chose an 18 s lagged comparison (`NP-FW-CVNS-001` Rev 10). Items 1 and 2 remain owed, and the re-score should use C1 as redesigned. ~~`NP-FMEA-001` FMEA-M05-04's "the baseline refreshes every 5 s" is stale since then and belongs to item 2~~ **Corrected 2026-10-01 in `NP-FMEA-001` Rev 17 (Rev 10 here):** M05-04 now describes the 18 s history, with no score changed. ~~Item 2's new row is still owed.~~ Item 2 **done 2026-10-01 (Rev 11):** `NP-FMEA-001` Rev 18 adds FMEA-M05-09, with a residual of S5×P1 = 5 ALARP proposed for Quality Lead approval. **Only item 1, the re-score, remains.** §4.3.4 lists the inputs it should weigh | Quality Lead + principal + Embedded safety | T2 clinical release; FAI-CV02 |
| **OI-RISK2-09** | **Is `REQ-CVNS-09`'s cardiac detection requirement clinically adequate for cervical VNS? (raised 2026-10-01, Rev 12).** The requirement is: a change of > 15 BPM within 5 s, ending ≥ 40 BPM, detected ≤ 18 s from onset. C1 meets it on the host (§4.3.5). Nothing in the file says that a reflex caught at up to 18 s is caught in time, or that what the requirement leaves out is safe to leave out. Questions: (a) is detection ≤ 18 s from onset adequate for a vagally mediated bradycardia or arrhythmia during cervical stimulation? (b) is a change ending at 20–40 BPM a hazard the interlock must detect? (c) is a change spread over more than 5 s? (d) is 50 → 37.5 BPM with every 4th beat absent? (e) is a single 2–3 s pause at ≤ 60 BPM? Each "yes" is a requirement change through `REQ-CVNS-09` (`NP-HW-CVNS-001` §3), `docs/reference/hardware-detail.md` §4.2 and `NP-FW-CVNS-001`, with a derivation under CLAUDE.md §18. It is not a firmware tweak. Until this closes, RISK-25 cannot move to P1 | Clinical + Quality Lead | RISK-25 moving to P1; T2 clinical release |
| **OI-RISK2-10** | **Hazard and risk assessment for the auricular VNS current ceiling (raised 2026-10-08, Rev 16, GitHub #554, #559).** §4.4: the 2 mA ceiling was removed and a 40 mA stop-gap set with no hazard of record. Needed: (1) the hazard the ceiling is for, answered by Clinical (#554); (2) the five candidate hazards in §4.4 scored under `NP-RM-001` §4, with the 40 mA, the charge limit and the zone model as the controls actually in force; (3) whether the safety MCU should enforce a cap depending on pulse width and frequency (#559); (4) the pad area measured (`UC-006`) and the driver's compliance and current limit stated; (5) the ISO 14971 decision on the removal recorded here. Folds into `OI-RISK2-02` for A13 | Quality + Clinical + Risk | The 40 mA ceiling as a risk control; A13's hazard analysis |
| **OI-RISK2-11** | **Evaluate hazard 25-f: cervical VNS session length is no longer bounded by a hardcoded limit (raised 2026-11-11, Rev 17, GitHub [pull request](GLOSSARY.md#pull-request) #840).** The principal retired the firmware's 60–120 s bounds on 2026-11-11 ("move the limit to the protocol definition and the hardcode be retired with a risk-file entry"); the entry is §4.3.3 hazard 25-f, **not scored and not accepted**. Owed: (1) identify whether over-long or repeated cervical stimulation is a hazard separate from the cardiac reflex, with a source; (2) score it; (3) decide the control, if one is needed: a limit in the protocol definition enforced before signing, a labelled dose in the IFU, or a bound with a documented health source; (4) say whether C8's wording ("Stimulation limits (`REQ-CVNS-04`)") still stands now that its session part is retired. Until then the only bound on a block's length is what the protocol's author writes | Quality Lead + Safety, with Clinical and Regulatory | T2 cervical VNS release; `NP-REG-CVNS-001` §3.2 review |
| **OI-RISK2-12** | **Rate `RISK-TESPAD-01`, tDCS sessions run back to back (raised 2026-12-12, Rev 23; found while closing `OI-HLIM-08`, #1431).** §4.7 enters the hazard unscored, from `NP-RM-001` §6.3's misuse line. Owed: (1) severity and probability under `NP-RM-001` §4, with the 150 mC/cm² per-session ceiling as the control in force, and an ALARP justification if it rates ALARP (§4.4); (2) whether a control across sessions is needed, which waits on Clinical (`OI-HLIM-02` row B5) and the principal (`OI-HLIM-17`), and where it would hold, since a daily total kept in the app does not hold in Autonomous operation (`OI-HLIM-01` Q3 A); (3) whether HD-tDCS (T2), counted and reset the same way, needs an entry of its own | Clinical + Safety; the Quality Lead approves the rating | ISO 14971 file completeness (`NP-RM-001` §13 item 2) |
| **OI-RISK2-04** | RISK-03 (400 mW/cm² regulatory opinion) has been OPEN and externally blocked since 2026-05-06 with no counsel commissioned. It is the only risk in the file whose owner is the CEO. **Rev 7:** the question has grown. Counsel is now also asked about the average term adopted at zero margin (CLAUDE.md Rev 60), as `NP-REG-PBM1064-001` §6A Q14–Q18. | CEO / Regulatory Counsel | Irradiance ceiling; RSET values |

---

## 8. Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| **16** | **2026-10-08** | **NeurOne Quality** | **§4.4 added: the auricular VNS current ceiling was removed (CLAUDE.md Rev 67) and a 40 mA stop-gap set (Rev 68), on the principal's instruction, with no hazard of record; `OI-RISK2-10` raised.** Five candidate hazards recorded **unscored**. **No score, control rating or acceptance changed**, and the 40 mA is not accepted as a risk control. The change was made before any risk assessment, which §4.4 states plainly. GitHub #554, #559, PR #557. |
| **15** | **2026-10-05** | **NeurOne Quality** | **Stale "nine" retired-risk counts corrected (§2 "What changed" table, `OI-RISK2-03`).** Both repeated the first draft's figure, which §3 already states was wrong: the disposition table has **five** RETIRED rows (RISK-01, -07, -09, -11, -15), and §3's counted total is unchanged. §2 also notes that RISK-24 is struck through as CLOSED-CONFIRMED, not retired. **No disposition, score or acceptance changed.** |
| **14** | **2026-10-04** | **NeurOne Systems Engineering + principal** | **`OI-CVNS-14` closed: the ±5 BPM hub cross-check is built (`NP-FW-CVNS-001` Rev 14 §14.7), host-tested, not run on silicon; `OI-CVNS-15` raised for its constants and false-trip rate.** No score, control rating or acceptance changed: whether the control lowers RISK-25's probability is the Quality Lead's. |
| **13** | **2026-10-04** | **NeurOne Systems Engineering + principal** | **`OI-CVNS-11` closed (candidate A) and `OI-CVNS-14` raised; wording follows `NP-FW-CVNS-001` Rev 13.** No score, control or acceptance changed. |
| **12** | **2026-10-04** | **NeurOne Quality** | **RISK-25 re-scored with C1 as redesigned (§4.3.5), at the Quality Lead's direction; `OI-RISK2-08` CLOSED; ratings approved by the Quality Lead (interim: Steve Hickman, CEO) 2026-10-01.** **Residual unchanged at S5 × P2 = ALARP, target P1.** Detection ≤ 18 s from onset is the first stated bound on a latency the 8-interval mean always had, not a degradation, and its clinical adequacy is the new **`OI-RISK2-09`**. **Correction of record:** from Rev 5 until `NP-FW-CVNS-001` Rev 10, C1 as built gave a residual of S5 × P3 = UNACCEPTABLE. No patient was exposed and no CAPA is opened (development-mode posture). New hazard **25-e**, nuisance cutoff (OI-CVNS-13), is scored S1 × P5 = ALARP, with an ALARP justification. **25-c is now provisional** on the measured nuisance rate. `NP-FMEA-001` FMEA-M05-09's S5 × P1 = ALARP is approved (`NP-FMEA-001` Rev 21). `NP-FW-CVNS-001` §13 and §14.5 are updated to match (Rev 12). No requirement, threshold or code changed |
| **11** | **2026-10-01** | **NeurOne Systems Engineering** | **`OI-RISK2-08` item 2 done: `NP-FMEA-001` Rev 18 adds FMEA-M05-09** (a qualifying heart-rate change absorbed in transit). The row scores the failure mode as built until `NP-FW-CVNS-001` Rev 9 as UNACCEPTABLE initial. It proposes S5 × P1 = ALARP on the redesigned C1, for Quality Lead approval. §4.3.4 lists the residuals the re-score should weigh. **Item 1 (the RISK-25 re-score) is still owed, so the item stays open.** No score changes here |
| **10** | **2026-10-01** | **NeurOne Systems Engineering** | **`OI-RISK2-08`'s note on FMEA-M05-04 discharged by `NP-FMEA-001` Rev 17.** The row no longer describes the retired 5 s baseline refresh; it states the 18 s history and what a wrong arming mean does under it. No score changed here or there. **Items 1 (RISK-25 re-score) and 2 (a new SW01-M05 row) stay open**, so the item stays open |
| **9** | **2026-10-01** | **NeurOne Firmware Engineering + principal** | **RISK-25 control C1 redesigned (`NP-FW-CVNS-001` Rev 10, OI-CVNS-12 closed by principal decision); `OI-RISK2-08` item 3 done, and items 1 and 2 still owed; not re-scored.** C1 now compares the 8-interval mean with an 18 s history of 1 s snapshots, and the 5 s refresh that absorbed steps in transit is retired. CLAUDE.md Rev 61 §4.2 states detection (≤ 18 s from onset) and cutoff (< 100 ms from detection) separately. §4.3.2 C1 and §4.3.4 record it. False trips are higher (`NP-FW-CVNS-001` OI-CVNS-13). No score changes. |
| **8** | **2026-09-29** | **NeurOne Firmware Engineering** | **RISK-25 control C1 found not to detect most qualifying heart-rate changes; `OI-RISK2-08` raised; not re-scored.** Found while closing `NP-FW-CVNS-001` OI-CVNS-10 (Rev 9). A simulation linking the real Class C code shows that the 5 s baseline refresh absorbs a step in transit (OI-CVNS-12). §4.3.2 C1's status and §4.3.4's "what would move the rating" record it. The re-score is left to the Quality Lead, and no score changes. |
| **7** | **2026-09-29** | **NeurOne Quality** | **RISK-03's index row and `OI-RISK2-04` follow `NP-RISK-003` Rev 3.** The row's "hardware remains resilient to any outcome" covers only a lower approved ceiling. Since the duty cap was retired (CLAUDE.md Rev 59) and the laser skin reference was adopted in full (Rev 60, `NP-HW-HEXTILE-001` D-10), the other outcome is scalp over-exposure. No score changes. |
| **6** | **2026-09-25** | **NeurOne Systems Engineering + principal** | **OI-RISK2-05 closed; no RISK-25 score changes (GitHub #437).** The principal chose to **build** the two missing controls: a safety-MCU **IWDG**, and a Class C **pre-arm hold plus 3 s R-peak staleness cutoff**. `NP-FMEA-001` Rev 12 re-derives the rows against the code. §4.3.2 is corrected: C1's "< 5.1 ms" assumed a non-existent ISR, and C2's "no enable until armed, cross-validated" was not implemented and has no cross-validation. C2a and C2b are added. 25-a's basis is annotated (IWDG now present; the outcome is still stimulation-off). 25-b's owed test moves to the new **OI-RISK2-07**. **RISK-25 stays S5 × P2 = ALARP:** its P1 target waits on hardware verification (§4.3.1), which none of this supplies. |
| **5** | **2026-09-23** | **NeurOne Quality** | **RISK-25 re-scored (§4.3), at the Quality Lead's direction.** The pre-change record was wrong on three counts. The severity was scored S4 where `NP-RM-001` §4.1 names this exact harm as S5. "LOW" is not a rating the matrix produces at S5. And the residual rested on a battery-backed-register control that cannot exist on a device with no battery (`NP-FMEA-001` FMEA-M05-06, now corrected). Post-change: **S5, initial P3 (UNACCEPTABLE), residual P2 → S5 × P2 = ALARP**, with a §4.4 ALARP justification. The target is P1, still ALARP. The four hazards from §4.2 are scored: torn-word NMI **ACCEPTABLE** (it fails with all outputs off); update-path erase, profile switching and auricular VNS **ALARP**. `OI-RISK2-05` (FMEA §3.5 scores controls the code lacks, including an IWDG the safety MCU does not configure) and `OI-RISK2-06` (the auricular VNS clinical question) raised. **Ratings approved by the Quality Lead 2026-09-23** |
| **4** | **2026-09-23** | **NeurOne Quality** | **§4.2 added: RISK-25's lockout mitigation held only while powered; fixed by `NP-SW-FAULTMSG-001` P1. Not re-scored; four new hazards recorded unscored.** |
| **3** | **2026-09-20** | **NeurOne Quality** | **§4's two held rows keep their hold, and the reason for it is discharged (GitHub #332).** Both rows are held because the artifact *"has no specification document to analyse"*; A11–A15 now have owning specifications (`NP-HW-AUDIO-001`, `NP-HW-NASAL-001`, `NP-HW-VNSCLIP-001`, `NP-HW-CVNS-001`, `NP-HW-TMS-001`), so **`OI-RISK2-02` is unblocked and stays OPEN** — new §4.1 records that a hazard analysis is an act, not a consequence of a document existing, and points at the unscored input list each specification supplies in its §7. **No risk is re-dispositioned, re-scored, re-classified or moved; RISK-25 remains LOW / MITIGATED and CARRIED; the three unassessed modalities remain unassessed.** §4.1 carries four inputs this file has never held, one of which bears on **RISK-25 directly**: its mitigation of record is the cardiac interlock, and that interlock's **R-peak source is A13's PPG sensor** — a cross-artifact dependency stated in no device description, control set or IFU (`OI-CVNSHW-03`). The other three: the per-phase charge ceiling divides by **unmeasured PROVISIONAL electrode areas** on both VNS channels (`OI-CHARGE-07`); the intranasal probe has **no exposure ceiling and no temperature sensor** (`OI-NASAL-02`, BLOCKING) while `RISK-03`'s scope is 660/808 nm **at the scalp**; and **A15 has no risk register entry at all**, its two hazard rows living in a thermal study. **Correction of record:** `NP-ART-001` Rev 1 and Rev 2 showed ✅ for A13's risk register against the §4 row that states its hazards are *not assessed* — a named absence read as coverage, corrected in that register's Rev 3. `OI-RISK2-02` is extended to A15. |
| **2** | **2026-09-14** | **NeurOne Quality** | **RISK-25's FAI-bench blocker is restated: it is the missing hardware specification, not a missing checklist.** Rev 1's §4 row said the bench *"cannot run because `NP-FAI-CVNS-001` has never existed"*, which inverted cause and effect — a checklist is absent **because** A14 has no mechanical or electrical specification (GitHub #332), and `NP-FAI-001` §2 F1 forbids writing one against nothing. GitHub #343 closed `NP-ART-001` OI-ART-05 and established that four of the five cited `NP-FAI-*` serials were duplicate names for firmware-specification sections; `NP-FAI-CVNS-001` is the one real absence and stays named in `NP-ART-001` §3.2. FAI-CV01…CV03 themselves are specified in `NP-FW-CVNS-001` §9 and always were. **No risk is re-scored, re-classified or re-dispositioned; no mitigation changes; RISK-25 remains LOW / MITIGATED and CARRIED.** |
| 1 | 2026-08-11 | NeurOne Quality | Initial release. Re-baselines the ISO 14971 risk file after the 2026-07-15 hex-tile architecture change, replacing `NP-RISK-001` Rev 3 as the file of record. **All twenty-six RISK IDs dispositioned individually (§3)** — 5 retired with the mechanism that produced them (RISK-01, -07, -09, -11, -15), 20 carried (10 → `NP-RISK-003`, 9 → `NP-RISK-004`, RISK-25 held in §4), 1 (**RISK-24**) closed by being *confirmed*: the 15 mm PBM-to-EEG separation was found geometrically impossible in the hex architecture and the requirement was replaced by the < 5 µVpp threshold it was a proxy for. Records that **RISK-16 is the one risk the architecture change made worse** (5 → ~30 perimeter seals) and that **RISK-11 is the largest improvement** (dynamic-flex set is now empty). No risk is re-scored — deliberately, and OI-RISK2-01 holds that work. §4 surfaces that three shipping T1 modalities (intranasal, audio, auricular clip) have **never had a hazard analysis**, invisible while the file was zone-module-shaped. §5 records five new hazards the architecture created, under prefixed IDs so the `RISK-NN` sequence stays closed at 26 and append-only. §6 amends `NP-RM-001` §8.1's change-control statement. Raises OI-RISK2-01…04. |
| 17 | 2026-11-11 | NeurOne Firmware Engineering | **§4.3.2 C8, §4.3.3, §7: new hazard 25-f (cervical VNS session length is no longer bounded by a hardcoded limit), entered not scored and not accepted, with the controls that still apply and what none covers; new OI-RISK2-11 for its evaluation by Quality and Safety; C8 notes that REQ-CVNS-04's session part is retired. No existing rating changes.** |
| 18 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 19 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 20 | 2026-12-11 | NeurOne Quality | **§4 and new §4.5 (`OI-ACC-12` (a)): the A19 vibrotactile pad's vestibular hazard entered as `RISK-VIBPAD-01` and held under §4, since A19 has no specification and no register. Unscored: no severity, probability or rating is entered; the rating is Clinical and Safety's, approved by the Quality Lead (`NP-RM-001` §8.2). The move off the mastoid is not counted as a control, and no control is in force (`OI-HLIM-15`, `OI-ACC-12` (b)).** |
| 21 | 2026-12-12 | NeurOne Quality | **§4 and §4.5: an entry in this file meets the A19 pad's release gate (2), rated or not, so the rating of `RISK-VIBPAD-01` is not a gate (the principal, 2026-12-11). New §4.6: the skin at the pad's contact entered as `RISK-VIBPAD-02`, unscored, with its three sequences (vibration, the contact face's material, the actuator's heat) and the verification that does not exist yet (`OI-ACC-12` (b); ISO 10993-1; IEC 60601-1 applied-part temperatures).** |
| 22 | 2026-12-12 | NeurOne Quality | **§4.3.5 and §4.4: §4.4 moved out of §4.3.5's rating table, where its Rev 16 insertion had split the table's separator line. §4.4 now follows §4.3.5 and renders as a section, and §4.3.5's table is whole again. No word is changed.** |
| 23 | 2026-12-12 | NeurOne Quality | **§4 and new §4.7 (`NP-RM-001` §6.3): tDCS sessions run back to back entered as `RISK-TESPAD-01` and held under §4, since A18, the T1 tES pads, has no specification and no register. Unscored: no severity, probability or rating is entered; the rating is Clinical and Safety's, approved by the Quality Lead (`NP-RM-001` §8.2), and is the new `OI-RISK2-12` (§7). The existing control is the safety MCU's 150 mC/cm² commanded-charge ceiling, which bounds each session and restarts with the next; nothing bounds the total across sessions (`OI-HLIM-01` Q3 A; `OI-HLIM-02`, `OI-HLIM-17`). HD-tDCS (T2) is not entered; whether it needs an entry is part of `OI-RISK2-12`.** |
| 24 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 25 | 2026-12-15 | NeurOne Firmware Engineering | **RISK-25 control C3 names who may give the app confirmation: the app whose protocol key signed the running session, or a physical action on the helmet (NP-FW-HUB-001 REQ-FWHUB-138, OI-FWHUB-53, the user, 2026-12-15); specified, not built, and until it is any central on an encrypted link can confirm. No score changed; the safety lead's and the Quality Lead's review is owed.** |
| 26 | 2026-12-20 | NeurOne Systems Engineering | **§4.5 and §4.6: the tolerability study is drafted (`NP-CLIN-VIBPAD-001` Rev 1), and the pad is released only within its tested envelope, the study after `OI-HLIM-15`; new control rows for `RISK-VIBPAD-01`: the instructions name diagnosed vestibular disorders and require seated use (`NP-IFU-001` IFU-51, decided, not in force), and no control reaches people with an undiagnosed asymmetry, a residual the entry's rating states (the principal, 2026-12-20). Still unrated.** |
| 27 | 2027-01-02 | NeurOne Quality | **A note at the top: RISK-06, RISK-20 and RISK-22 reason from the replaced module and shell (decision log, 2026-12-30). No risk is re-scored and no disposition changes.** |

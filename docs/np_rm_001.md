# ISO 14971 Risk Management Plan

**Project:** NeurOne

**Document:** NP-RM-001

**Revision:** 18

**Date:** 2027-01-01

**Status:** ACTIVE

**Effective Date:** 2026-05-13

**Author:** Quality Lead (interim: Steve Hickman, CEO)

**Approved By:** Steve Hickman, CEO

**References:** —

**Related Issues:** GitHub Issue #33

**Gate:** —

**IEC 62304 Class:** —

**Applicable Standard:** ISO 14971:2019 — Medical Devices: Application of Risk Management

**Next Review:** 2027-05-13 (annual) or upon any significant design change

**Applicable Devices:** NeurOne Home (T1), NeurOne Pro (T2)

---

## 1. Purpose

This Risk Management Plan defines the process, responsibilities, criteria, and records for risk management throughout the [NeurOne](GLOSSARY.md#neurone) device lifecycle, in compliance with [ISO 14971:2019](GLOSSARY.md#iso-14971). It formally brings the existing NeurOne risk register (RISK-01 through RISK-25, documented in NP-RISK-001) under [QMS](GLOSSARY.md#qms) change control as of the effective date above.

---

## 2. Scope

Risk management applies to the complete NeurOne device system including:

- All hardware modalities ([T1](GLOSSARY.md#t1) and [T2](GLOSSARY.md#t2))
- All firmware components ([Safety MCU](GLOSSARY.md#safety-mcu) Class C, [main processor](GLOSSARY.md#main-processor) Class B)
- iOS/Android application (Class B)
- Consumables (intranasal sleeves, electrode [hydrogel](GLOSSARY.md#hydrogel) tips, [VNS](GLOSSARY.md#vns) clip pads)
- Accessories ([zone modules](GLOSSARY.md#zone-module), [cervical VNS](GLOSSARY.md#tcvns) module, 40 Hz vibrotactile pad)
- Cloud services (T2 [HIPAA](GLOSSARY.md#hipaa) cloud, [FHIR](GLOSSARY.md#fhir) R4 interface)

Risk management covers the full device lifecycle: concept → design → development → production → post-market → end of life.

---

## 3. Responsibilities

| Role | Risk management responsibility |
|---|---|
| Quality Lead (interim: CEO) | Risk Management Plan owner; final residual risk acceptability decisions; signs Risk Management Report |
| VP Engineering (open) | Technical risk identification; mitigation implementation oversight |
| Lead Hardware Engineer (open) | Hardware hazard identification and mitigation design |
| Lead Firmware Engineer (open) | Software-related hazard identification per [IEC 62304](GLOSSARY.md#iec-62304) §7.1 |
| Regulatory Counsel (external) | Regulatory risk inputs; applicable standards review |
| Clinical Advisor ([SAB](GLOSSARY.md#sab), future) | Clinical hazard identification for T2 modalities |

---

## 4. Risk Acceptability Criteria

### 4.1 Severity classification

| Severity level | Definition | Examples for NeurOne |
|---|---|---|
| S1 — Negligible | No injury or discomfort expected | Minor [LED](GLOSSARY.md#led) colour inconsistency, cosmetic scratching |
| S2 — Minor | Temporary, reversible discomfort or minor injury | Mild scalp irritation from electrode contact, temporary tinnitus from [bone conduction](GLOSSARY.md#bone-conduction) |
| S3 — Moderate | Reversible injury requiring medical attention | Skin burn from [thermal runaway](GLOSSARY.md#thermal-runaway), transient seizure from photostimulation |
| S4 — Serious | Irreversible injury or serious harm | Sustained seizure, significant burns, permanent hearing damage |
| S5 — Critical | Life-threatening or fatal | Cardiac arrhythmia from cervical VNS, fire from battery thermal runaway |

### 4.2 Probability classification

| Probability level | Definition | Approximate frequency |
|---|---|---|
| P1 — Improbable | Unlikely in device lifetime | < 1 in 10,000 devices |
| P2 — Remote | Could occur rarely | 1 in 1,000 – 10,000 devices |
| P3 — Occasional | Could occur in some devices | 1 in 100 – 1,000 devices |
| P4 — Probable | Likely in some devices | 1 in 10 – 100 devices |
| P5 — Frequent | Expected to occur regularly | > 1 in 10 devices |

### 4.3 Risk acceptability matrix

|  | S1 Negligible | S2 Minor | S3 Moderate | S4 Serious | S5 Critical |
|---|---|---|---|---|---|
| **P5 Frequent** | [ALARP](GLOSSARY.md#alarp) | ALARP | UNACCEPTABLE | UNACCEPTABLE | UNACCEPTABLE |
| **P4 Probable** | ACCEPTABLE | ALARP | ALARP | UNACCEPTABLE | UNACCEPTABLE |
| **P3 Occasional** | ACCEPTABLE | ACCEPTABLE | ALARP | ALARP | UNACCEPTABLE |
| **P2 Remote** | ACCEPTABLE | ACCEPTABLE | ACCEPTABLE | ALARP | ALARP |
| **P1 Improbable** | ACCEPTABLE | ACCEPTABLE | ACCEPTABLE | ACCEPTABLE | ALARP |

**ACCEPTABLE:** No further risk reduction required. Document rationale.  
**ALARP:** As Low As Reasonably Practicable — risk reduction measures required unless benefit clearly outweighs residual risk. Document ALARP justification.  
**UNACCEPTABLE:** Design must be modified. Device cannot be released with this risk rating.

### 4.4 ALARP justification requirement

For any risk rated ALARP, the risk file must document:
1. All technically feasible risk control options considered
2. Why selected controls are implemented
3. Why further reduction was not reasonably practicable (cost, technical feasibility, clinical benefit trade-off)
4. The residual risk after controls
5. Confirmation that benefits of use outweigh residual risk

---

## 5. Risk Management Process

The NeurOne risk management process follows ISO 14971:2019 clauses 4–9:

```
┌─────────────────────────────────────────────────────────────┐
│  RISK MANAGEMENT PLANNING (§4)                              │
│  This document — NP-RM-001                                  │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  HAZARD IDENTIFICATION (§5)                                 │
│  Intended use, reasonably foreseeable misuse, hazard lists  │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  RISK ESTIMATION (§5)                                       │
│  Severity × Probability → Risk level                        │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  RISK EVALUATION (§6)                                       │
│  Compare to acceptability criteria                          │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  RISK CONTROL (§7)                                          │
│  Mitigations: design → protective measures → information    │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  OVERALL RESIDUAL RISK EVALUATION (§8)                      │
│  Benefit-risk analysis; overall residual risk acceptable?   │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  RISK MANAGEMENT REVIEW (§9)                                │
│  Completeness check; risk management report                 │
└─────────────────────────┬───────────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────────┐
│  PRODUCTION + POST-MARKET SURVEILLANCE (§10)                │
│  Fleet SHDR monitoring; complaint analysis; PMS plan        │
└─────────────────────────────────────────────────────────────┘
```

---

## 6. Intended Use and Intended Users

### 6.1 Intended use (T1 — NeurOne Home)

NeurOne Home is a general wellness device intended to support user wellbeing through multi-modal neurostimulation and [neurofeedback](GLOSSARY.md#neurofeedback). Intended users are adults (18+) seeking wellness support for focus, relaxation, sleep, and general cognitive function. The device is intended for home use by lay users without clinical training.

**Not intended for:** Diagnosis, treatment, or monitoring of any medical condition; paediatric users (<18); users with active implanted electronic devices; users with known seizure disorders ([photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) [EEG](GLOSSARY.md#eeg) detection required before visual stimulation use); users who are pregnant.

### 6.2 Intended use (T2 — NeurOne Pro)

NeurOne Pro is a prescription-use medical device intended for use under clinician supervision as an adjunctive treatment for neurological and psychiatric conditions. T2 indications will be defined per modality in the [510(k)](GLOSSARY.md#510k) submission. Intended users: trained clinicians and their patients under clinical supervision.

### 6.3 Reasonably foreseeable misuse

The following misuse scenarios must be addressed in hazard identification:
- Using device while driving or operating heavy machinery
- Ignoring [electrode impedance](GLOSSARY.md#electrode-impedance) warnings and using with compromised contact
- Running [tDCS](GLOSSARY.md#tdcs) sessions back to back, including after a device reset (no per-day limit exists to circumvent: the research read for GitHub #563 states none, `docs/reference/health-limits.md` §8, and the per-session charge accumulator restarts with each session; the earlier line named a "3-session daily limit" that no requirement, constant or source states, `OI-HLIM-08`). Entered in the risk file, unscored, as `RISK-TESPAD-01` (`NP-RISK-002` §4.7); its rating is `OI-RISK2-12`
- Using intranasal probe without [hygiene sleeve](GLOSSARY.md#hygiene-sleeve)
- Attempting to modify firmware to exceed stimulation limits
- Using cervical VNS without clinician qualification (T2)
- Charging with non-PD-compliant charger

---

## 7. Hazard Categories

The following hazard categories apply to NeurOne. Each category must be systematically evaluated during design review:

| Category | Hazard sources | Primary interlock |
|---|---|---|
| Electrical stimulation | Excessive current/charge density; charge imbalance; electrode loss of contact | Safety MCU hardware [GPIO](GLOSSARY.md#gpio); 40µC/cm² hardware limit; impedance monitoring |
| Optical / photobiological | Retinal exposure (visual LEDs, [Invisible Retinal Light Therapy](GLOSSARY.md#irlt) (IRLT) [NIR](GLOSSARY.md#nir)); skin thermal injury ([PBM](GLOSSARY.md#pbm) scalp); [IEC 62471](GLOSSARY.md#iec-62471) [MPE](GLOSSARY.md#mpe); **seizure in a photosensitive user from photic driving** (S3 transient, S4 sustained) | Hardware current limit; [Hall sensor](GLOSSARY.md#hall-sensor) goggle lift cutoff; [IR proximity](GLOSSARY.md#ir-proximity-sensor); [NTC](GLOSSARY.md#ntc) thermal throttle; **photic driving refused at 1–65 Hz until the [Oz](GLOSSARY.md#oz) detector is built and validated** (`REQ-FWHUB-65`, `-66`), **and [EMDR](GLOSSARY.md#emdr)'s left-right alternation refused when its flash rate across the field (two flashes a cycle) is in that range, a cadence of 0.5 Hz or more** (`REQ-FWHUB-65` (b), `OI-FWHUB-41`); **the goggles' [HAL](GLOSSARY.md#hal) makes no other flicker: a duty is LED current only, never switching, because the phantom array is seen with full-depth switching up to at least 11 kHz (Kang et al. 2023, doi:10.1038/s41598-023-38477-z; [the principal](GLOSSARY.md#the-principal), 2026-12-09, `OI-FWHUB-47`), and the MPE check judges the drive that is then commanded** (`REQ-FWHUB-105`, `OI-FWHUB-45`) |
| Thermal | Scalp burn from PBM zone; battery / [supercapacitor](GLOSSARY.md#supercapacitor) thermal runaway | NTC per zone → hardware current throttle at 62°C junction; [IEC 60601-1](GLOSSARY.md#iec-60601-1) 42°C limit |
| Electromagnetic | [EMF](GLOSSARY.md#emf) exposure from device operation; interference with external pacemakers/ICDs | 4-layer passive + active Helmholtz shielding (Layer 4 absorber deleted 2026-09-23, `REQ-CAV-04` — no ELF/RF attenuation claim rested on it); contraindication labelling |
| Mechanical | Zone module ejection during use; [Boa](GLOSSARY.md#boa) dial failure; eye goggle impact | Snap-fit detent on eject lever; Boa 50,000-cycle rating; clamshell case |
| Biological / chemical | Skin sensitisation from silicone/PDMS; infection risk from shared intranasal probe | [ISO 10993](GLOSSARY.md#iso-10993) biocompatibility; single-use hygiene sleeves; no shared electrode tips |
| Software / cybersecurity | Malicious [session protocol](GLOSSARY.md#session-protocol); unauthorised firmware; [UHDR](GLOSSARY.md#uhdr) data breach | [Ed25519](GLOSSARY.md#ed25519) session signing; Ed25519 [OTA](GLOSSARY.md#ota) firmware verification; biometric-derived UHDR key |
| Usability | Incorrect zone module insertion; confusion between modalities; failure to notice thermal warning | **Primary control — `np_module_map_check_placement()`:** the live UID-derived inventory is validated against the running protocol's required module map, and a mismatch **blocks the session** (`docs/np_hex_zm_001.md` §4a; gate SW-1). Orientation is enforced by a non-rotationally-symmetric mating feature. Accessible position identification per **NP-HFE-002** (`docs/np_hfe_002.md`): tactile landmark grid on the shell, module-*type* tactile marking, companion-app guided placement with spoken/braille/haptic confirmation. (RISK-15, **REDESIGNED 2026-07-28** — mechanical type/position keying retired under SMART-1; **accessible position-ID gap closed 2026-07-31 by NP-HFE-002**; see `docs/np_hfe_001.md` CT-01.) Bone conduction is confirmed unusable at insertion — it requires head contact, unavailable while accessing a socket (`docs/superseded/np_fw_za_001.md`) — and is retained for while-worn alerts only. Non-dismissible safety alerts |
| Cardiac (T2 cervical VNS) | Vasovagal response; cardiac arrhythmia from carotid stimulation | Safety MCU cardiac monitor; [HR](GLOSSARY.md#heart-rate) change >15 BPM → GPIO cutoff <100ms (RISK-25) |

---

## 8. Existing Risk Register — QMS Formalisation

### 8.1 Baseline risk register

The risk register RISK-01 through RISK-25, documented in NP-RISK-001 (`docs/superseded/np_risk_001.docx`), is hereby formally placed under QMS change control effective 2026-05-13. This constitutes the baseline ISO 14971 risk file.

> **⚠ RE-BASELINED 2026-08-11 — the risk file of record has moved. This paragraph is retained as the record for the period 2026-05-13 to 2026-08-11.**
>
> NP-RISK-001 was scoped, in its own title, to the Zone Module [FPC](GLOSSARY.md#fpc) — an assembly the 2026-07-15 hex-tile decision (`NP-HEX-ZM-001`) deleted. It nonetheless remained the ISO 14971 baseline for four months, because this paragraph named it and nothing else did.
>
> **The risk file of record is now `NP-RISK-002` (index and disposition) together with `NP-RISK-003` (hex-tile module) and `NP-RISK-004` (shell, socket, interconnect and hub), effective 2026-08-11.** NP-RISK-001 Rev 3 is superseded and retained in `docs/superseded/`.
>
> **No risk was removed by the re-baseline.** `NP-RISK-002` §3 dispositions all twenty-six RISK IDs individually: nine RETIRED (the mechanism no longer exists in the design), fifteen CARRIED into the per-artifact registers with their original IDs and meanings, and one — RISK-24 — CLOSED-CONFIRMED, having been investigated and found true, with the ≥15 mm PBM-to-EEG separation requirement withdrawn and replaced by the <5 µVpp artifact threshold it was a proxy for.
>
> **The `RISK-NN` sequence is closed at 26 and remains append-only** (`NP-CONV-001` §6). Hazards arising after the re-baseline take artifact-prefixed IDs (`RISK-HEX-nn`, `RISK-SHELL-nn`, `RISK-HUB-nn`); no retired number is reused, because a reused number would silently re-point the thirty-eight references that cite the old one.
>
> **Nothing was re-scored.** Disposition and re-rating are separate acts under §8.2, and mixing them would hide which judgements changed. Two carried risks plainly no longer hold their original ratings — RISK-16 (perimeter seals 5 → ~30) and RISK-22 (extraction ≤1 N at a lever tip → 34.2–57.0 N of plate load) — and both are held for change orders under `NP-RISK-002` OI-RISK2-01.
>
> **Gap surfaced by the re-baseline:** three shipping T1 modalities — intranasal PBM, neural audio [entrainment](GLOSSARY.md#entrainment), and the [auricular VNS](GLOSSARY.md#tavns)/HRV clip — have **never had a hazard analysis** in any revision of this risk file. They were invisible while the file was zone-module-shaped. Tracked as `NP-RISK-002` OI-RISK2-02, ~~blocked behind `NP-ART-001` OI-ART-04 (those artifacts have no specification to analyse)~~ — **unblocked 2026-09-20 (GitHub #332): all three now have owning specifications** (`NP-HW-AUDIO-001`, `NP-HW-NASAL-001`, `NP-HW-VNSCLIP-001`), each supplying an unscored hazard-input list in its §7. **The analyses themselves have still not been performed**, and the gap in this risk file is therefore unchanged; see `NP-RISK-002` Rev 3 §4.1. The item is also extended to A15, which has no risk register entry of any kind.

**Current status at QMS establishment:**
- 23 risks: **MITIGATED** (residual risk documented with controls in NP-RISK-001)
- 2 risks: **OPEN** — require external action before closure:
  - **RISK-03:** PBM [irradiance](GLOSSARY.md#irradiance) regulatory opinion — not yet obtained. Scope covers: 660/808nm at 400 mW/cm² peak pulsed (original scope, Issue #5); 1064nm irradiance; three-channel aggregate irradiance ceiling (600 mW/cm²); T2 combined 1064nm+1170nm session; depth-tier penetration claim (expanded scope per NP-REG-PBM1064-001 Rev 1, Issue #56). *Blocking for all public marketing claims involving irradiance or depth claims.* Owner: CEO. Action: engage regulatory counsel with NP-REG-PBM1064-001 Rev 1 as the expanded instruction brief (12 questions for counsel, §8 of that document).
  - **RISK-20:** [CFRP](GLOSSARY.md#cfrp) shell slot rim Ra ≤ 1.6 µm — written supplier confirmation not yet received. *Blocking for tooling release.* Owner: VP Engineering (open). Action: obtain letter + coupon measurement data from CFRP shell supplier.
- 1 risk: **MITIGATED — HARDWARE BENCH PENDING:**
  - **RISK-25:** Cervical VNS cardiac reflex. Safety MCU firmware specification complete (NP-FW-CVNS-001 Rev 1). FAI-CV02 hardware timing bench required to confirm <100ms cutoff. Remains software-baselined; full closure requires T2 prototype bench.

**Subsequent register note — RISK-15 (usability, incorrect zone module insertion): control redesigned, severity re-rating PENDING as a change order (2026-07-31).** The five-layer keying scheme RISK-15 was written against is retired (SMART-1, `docs/np_hex_zm_001.md` §4a), and its accessible position-identification gap is closed by **NP-HFE-002 Rev 1**. NP-HFE-002 §10 records a consequence that affects this risk's rating and is flagged here rather than silently applied: the wrong-site-dosing path RISK-15 originally guarded is now closed in software by `np_module_map_check_placement()`, which blocks a session whose live inventory does not match the protocol's required module map. Where a map names a type at a socket, misplacement is detected and blocked before any energy is delivered; where a map is DONT-CARE, misplacement is therapeutically equivalent by that map's own declaration. The residual harm from a placement error is therefore a blocked session and rework — recommended re-rating **S2**, not S3+. **This re-rating is not made here.** Per §8.2 it requires a change order under NP-QMS-DC-001 §8.1 recording pre- and post-change ratings with Quality Lead approval (NP-HFE-002 OI-HFE2-07). One authoring dependency is load-bearing and is tracked as NP-HFE-002 HFE-R-15: a required map must not use DONT-CARE at any socket where module type materially changes the delivered wavelength (a [T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) substituted for a T1-A stays inside firmware dose ceilings but delivers a wavelength the protocol's evidence base does not describe).

### 8.2 Risk register change control

All future changes to the risk register (new risks, revised severity/probability, mitigation updates, risk closure) must follow the change order process in NP-QMS-DC-001 §8.1. Each risk register update must:
1. Reference the triggering event (design change, audit finding, complaint, post-market data)
2. Document the pre-change and post-change risk rating
3. Be approved by the Quality Lead

### 8.3 New risk identification triggers

New risks must be evaluated when:
- A significant design change is approved (NP-QMS-DC-001 §8.1)
- A new modality or accessory is added to the device
- A supplier process change is notified
- A post-market complaint or adverse event is received
- A new applicable standard or regulatory guidance is issued
- An internal audit finding identifies an unaddressed hazard

---

## 9. Risk Control Hierarchy

Per ISO 14971:2019 §7.4 and [21 CFR §820.30](GLOSSARY.md#21-cfr-82030), risk controls shall be applied in this priority order:

1. **Inherently safe design** — eliminate the hazard or reduce risk by design (preferred)
2. **Protective measures in the device or manufacturing process** — guards, interlocks, hardware limits
3. **Information for safety** — labelling, [IFU](GLOSSARY.md#ifu) warnings, on-device alerts (last resort, least effective)

NeurOne design philosophy prioritises level 1 and 2 controls. Examples:
- Hardware-enforced 40µC/cm² [charge density](GLOSSARY.md#charge-density) limit (Safety MCU GPIO, not software) — level 1/2
- Hall sensor goggle lift cutoff at hardware level — level 2
- Ed25519 signed session protocols (safety MCU rejects unsigned protocols) — level 2
- "Not for use by persons with active implanted cardiac devices" — level 3 (supplementary only)

---

## 10. Combination Product and Software Risk Considerations

### 10.1 Software-related hazards (per IEC 62304 §7.1)

Software failure modes that could cause hazards shall be identified and documented in each firmware specification. The Safety MCU (Class C) must document all software failure modes and their consequences at the unit level.

Currently documented software safety requirements:
- [SPI](GLOSSARY.md#spi) heartbeat loss → all-stimulation cutoff within 50ms (NP-FW-CVNS-001, NP-FW-EMMC-001)
- Safety MCU [watchdog](GLOSSARY.md#watchdog) 1.5s → all-stimulation cutoff within 50ms
- HR change >15 BPM → cervical VNS GPIO cutoff within <5.1ms worst-case (NP-FW-CVNS-001)
- Photoparoxysmal EEG detection → goggle LED cutoff within <200ms — **specified, not built** (`OI-FWHUB-29`). In its place the goggles refuse photic driving at 1–65 Hz outright (`REQ-FWHUB-65`; 3–30 Hz until 2026-11-25, `OI-FWHUB-37`; 3–60 Hz until 2026-11-29, `OI-FWHUB-38`; 1–60 Hz until 2026-12-07, `OI-FWHUB-40`); the risk acceptance that rested on the detector is the principal's and Risk's to restate. **EMDR's alternation is refused the same way since 2026-12-08** (`REQ-FWHUB-65` (b), `REQ-FWHUB-66`, `NP-NPPS-REF-001` `REQ-NPPS-14` (h); the principal, `OI-FWHUB-41`): its flash rate is counted across the field, two flashes per left-right cycle, so a cadence of 0.5 Hz or more is refused and the shipped `10-ptsd-emdr-support` (1 Hz) is refused whole, left as authored (the principal). Retinal PBM does not flash at the protocol level, and since 2026-12-08 no HAL may make it, or any drive, flicker in the zone another way: a duty is realised as LED current only, never switching, because the phantom array is seen with full-depth switching up to at least 11 kHz (Kang et al. 2023, doi:10.1038/s41598-023-38477-z; the principal, 2026-12-09, `OI-FWHUB-47`), each EMDR flash carries the descriptor's zones, wavelength and duty, and the MPE check is given the whole drive before any LED call (`NP-FW-HUB-001` `REQ-FWHUB-105`; the principal, `OI-FWHUB-45`). Both bind a device HAL that does not exist yet; the combined photic and EMDR mode, whose light was never defined, is refused at load and at dispatch (`NP-FW-HUB-001` `REQ-FWHUB-78` (m); the principal, 2026-12-08, `OI-FWHUB-46`), and the 3,000 Hz figure is from secondary sources (`OI-FWHUB-47`)
  - **Hazard inputs for photosensitive seizure (2026-11-25, `OI-FWHUB-37`):** (1) provocative flash frequencies run from 3 to 60 per second, most provocative at 15–20 (Fisher et al., *Epilepsia* 2022;63:739-68, read in full), and the 2005 Epilepsy Foundation panel put the hazard band at 3 to 60 Hz (Harding et al., *Epilepsia* 2005;46:1423-5, as that review reports it); the abstract of the 2005 review gives a range of 1–65 Hz, most at 15–25 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41; the paper itself is not read); and the European photic-stimulation method tests from 1 to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24, read in full). This line read 2–60 Hz and 15–20 Hz until 2026-11-29, and cited about 49 % of patients responding at 50 Hz and 15 % at 60 Hz from the 2005 review through secondary summaries; those figures were not confirmed against the paper and are withdrawn (`OI-FWHUB-38` part 1); (2) Cognito's HOPE Phase 3 trial of 40 Hz light and sound (n = 673, mild-to-moderate Alzheimer's disease, 12 months) reported seizures in 0.9 % of the active arm vs 0.3 % on sham (CTAD, 2026-11-16, from press coverage). Input (1) moved the refusal zone's upper edge from 30 to 60 Hz (the principal); input (2) is a weak signal on its own. **(3) Below 3 Hz (2026-11-29, `OI-FWHUB-38` part 2):** about 2 % of photosensitive patients respond at 1 Hz, 2 % at 2 Hz and 3 % at 3 Hz, with the steep rise at 4–5 Hz (Harding and Jeavons 1994, n = 170, as replotted by Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3), PMC11872230); 4 of 48 untreated patients responded at 2 Hz, the lowest frequency tested (Kasteleijn-Nolst Trenité et al., *Drugs Real World Outcomes* 2025;12:503-20, PMC12381318); a response at 1–3 Hz is a hallmark of CLN2 (Specchio et al., *Epilepsia* 2017;58:1380-8) and has preceded diagnosis in adults (Guellerin et al., *J Clin Neurophysiol* 2012;29:160-4). The broadcast and web rules of 3 flashes per second ([ITU-R BT.1702](GLOSSARY.md#itu-r-bt1702), Ofcom, [ISO 9241-391](GLOSSARY.md#iso-9241-391), [WCAG](GLOSSARY.md#wcag) 2.3.1) assume flashes on part of a screen and set an acceptably small risk, not a safe level; the goggles' visible LEDs are full-field and 660 nm red, which the 2005 consensus names as a risk. Input (3) moved the lower edge from 3 to 1 Hz (the principal), which with whole hertz on the wire left only continuous light and 61 Hz and above drivable photically. No risk score changes here; restating the acceptance remains the principal's and Risk's. Most [photosensitive epilepsy](GLOSSARY.md#photosensitive-epilepsy) is undiagnosed until a first seizure, so the intended-use exclusion of known seizure disorders (§ intended use) does not by itself control this hazard (§6.1). Citations checked 2026-11-29 against text read in full where marked (`NP-FW-HUB-001` `OI-FWHUB-38`, closed). The upper edge is input (5).
  - **Hazard input (4), alternating and one-eye flashing (2026-12-08, `OI-FWHUB-41`):** covering one eye "can reduce seizure provocation" and "Reduction of 50% of the visual input substantially reduces the risk", and "binocularity" is one of the key factors (Fisher et al., *Epilepsia* 2022;63:739-68, read in full, citing Panayiotopoulos, *J Neurol Sci* 1974;23:165-73, not read): a reduction, not an exemption. The two hemispheres "act individually and independently", and a discharge occurs when excitation "within the visual cortex of one or both hemispheres exceeds a critical area" (the same review, citing Wilkins et al., *Epilepsia* 2004;45 Suppl 1:7-13, abstract only). Flicker in one half of the field provokes discharges in the opposite hemisphere (Takahashi, *Epilepsia* 1984;25:223-8, one patient, red flicker; Yasuda et al., *NeuroReport* 2000;11, deep-red flicker; abstracts only), and photic-stimulation discharges were lateralised in 57 of 138 photosensitive patients (Binnie et al., *Electroencephalogr Clin Neurophysiol* 1981;52, abstract). Each eye's retina projects to both hemispheres, so a flash filling one lens reaches both occipital cortices, and with the eyes driven alternately each cortex receives every flash; the brain's response to flicker driven out of phase between the eyes moves to twice the flash rate (Richard and Baker, *Vision Res* 2026, abstract). No study of alternating left-right eye flashing at 1–25 Hz in photosensitive people, and no photosensitivity data on EMDR light stimulation, was found. Input (4) is why EMDR is counted across the field (the principal). Not read in their own text: Panayiotopoulos 1974, Wilkins et al. 2004 and the hemifield studies (their publishers' sites were not reachable from the session that did the search).
  - **Hazard input (5), above 60 Hz (2026-12-07, `OI-FWHUB-40`):** of the same 170 patients, 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden 2024, read in full 2026-12-07; the withdrawn 49 % and 15 % of input (1) were these figures, cited through the 2005 review); ISO 9241-391 allows flashing only above 65 per second (as Jordan and Vanderheiden report it; the standard is not read); the 2005 review's full text is still not read. Input (5) moved the upper edge from 60 to 65 Hz (the principal), leaving only continuous light and 66 Hz and above drivable photically; the data stops at 65 Hz with 4 % still responding, so the edge is the end of the evidence, not a measured safe rate. EMDR's flash rate across the field (input (4)) is checked against the same edges, so its refusal moves with them. No risk score changes here; restating the acceptance remains the principal's and Risk's. `OI-FWHUB-40` (the upper edge) closed 2026-12-07.
- 25% [duty cycle](GLOSSARY.md#duty-cycle) ceiling enforced unconditionally for all PBM channels (NP-FW-PBM1064-001)
- OTA firmware requires Ed25519 signature; unsigned firmware rejected at bootloader (NP-FW-EMMC-001)

### 10.2 Cybersecurity risk

Per [FDA](GLOSSARY.md#fda) Cybersecurity Guidance for medical devices (2023), cybersecurity risks must be managed within the risk management framework. Key cybersecurity risk items:
- Malicious session protocol injection (mitigated: Ed25519 signing)
- Unauthorised OTA firmware update (mitigated: Ed25519 verification at bootloader)
- UHDR data exfiltration (mitigated: biometric-derived AES-256-XTS key, never held by NeurOne)
- [USB-C](GLOSSARY.md#usb-c) [DFU](GLOSSARY.md#dfu) exploitation (mitigated: Ed25519 gating on DFU path)
- Stimulation restarted by an unauthorised [Bluetooth](GLOSSARY.md#bluetooth) central (`RISK-HUB-04`, `NP-RISK-004`; partly mitigated: pause and resume need an encrypted link, `REQ-FWHUB-81` (e); and a detector hold is ended only by a stop, `REQ-FWHUB-67`; residual: unauthenticated pairing, `OI-SIMFW-72`; rating pending Risk)

[SBOM](GLOSSARY.md#sbom) requirement: Software Bill of Materials required for 510(k) submission. To be generated from firmware build system (planned: NP-SBOM-001, Year 2).

---

## 11. Overall Residual Risk Evaluation

### 11.1 Pre-release requirement

Before T2 510(k) submission, a formal Overall Residual Risk Evaluation (per ISO 14971:2019 §8) must be performed, documenting:
1. All residual risks remaining after all controls are implemented
2. An aggregate benefit-risk analysis demonstrating that the overall residual risk is acceptable given the clinical benefits
3. Comparison to other marketed devices with similar indications (Vielight, Neuronic, NeuroStar [TMS](GLOSSARY.md#tms), electroCore)

### 11.2 Current overall risk rating

At QMS establishment (pre-prototype), a formal overall residual risk evaluation cannot yet be completed. The following conditions must be met before evaluation:
- All OPEN risks (RISK-03, RISK-20) must be closed
- All ALARP risks must have documented ALARP justification
- Hardware [FAI](GLOSSARY.md#fai) bench tests must be completed to validate mitigation effectiveness
- Human factors summative testing must confirm that usability risks are adequately mitigated

---

## 12. Post-Market Risk Management

### 12.1 Feedback loops

Post-launch, the following data sources feed back into the risk management file:

| Source | Data type | Risk management action |
|---|---|---|
| Fleet [SHDR](GLOSSARY.md#shdr) | LED degradation, thermal profiles, EMF attenuation, impact events | Update probability estimates; trigger [CAPA](GLOSSARY.md#capa) if trend indicates hazard |
| Complaint data | User-reported adverse events, near-misses | Re-evaluate severity and probability; update risk register |
| NP-PMS-001 (planned) | Post-market surveillance plan outputs | Systematic trend analysis; annual risk review |
| Regulatory recalls / field safety notices (industry) | Competitor device failures; new hazard types | Evaluate applicability to NeurOne; update hazard identification |

### 12.2 Post-market risk review triggers

An unscheduled risk management review shall be triggered by:
- Any serious adverse event (injury or death) associated with the device
- Any [field safety corrective action](GLOSSARY.md#fsca) or recall
- New clinical evidence indicating an unrecognised hazard
- Regulatory authority request

---

## 13. Risk Management Report

A Risk Management Report (per ISO 14971:2019 §9) shall be authored and approved before T2 510(k) submission. The report will:
1. Confirm that the risk management plan (this document) was followed
2. Confirm that all identified risks have been evaluated and controlled
3. Document the overall residual risk evaluation and benefit-risk conclusion
4. Be signed by the Quality Lead and VP Engineering

**Target date:** Month 18 (concurrent with 510(k) pre-submission preparation)

---

## 14. Document History

| Rev | Date | Author | Description |
|---|---|---|---|
| 1 | 2026-05-13 | Interim Quality (CEO) | Initial release. Risk Management Plan established at QMS formation. RISK-01 through RISK-25 formally entered under QMS change control. |
| 2 | 2026-11-05 | NeurOne Risk | **§ software safety requirements: the photoparoxysmal EEG detection control is annotated as specified and not built (`OI-FWHUB-29`).** The goggles refuse photic driving at 3–30 Hz outright in its place (`REQ-FWHUB-65`). The control is not removed from the list; the risk acceptance that rested on it is for the principal and Risk to restate. No risk score changed. |
| 3 | 2026-11-13 | NeurOne Software Engineering | **§6.3: the misuse line "circumventing the 3-session tDCS daily limit via device reset" is replaced by running tDCS sessions back to back, because no requirement, constant or source states a 3-session daily limit and the research read for GitHub #563 states no per-day limit (`OI-HLIM-08`).** |
| 4 | 2026-11-24 | NeurOne Risk | **§10.2: `RISK-HUB-04` listed among the cybersecurity risks (the principal, 2026-11-23, `OI-PRIV-24` Q3).** |
| 5 | 2026-11-26 | NeurOne Risk | **§ hazard categories: seizure in a photosensitive user from photic driving added to the optical row, with the 3–60 Hz refusal as its control. §10.1: the refusal is 3–60 Hz, and the photosensitivity literature and HOPE Phase 3 are recorded as hazard inputs (OI-FWHUB-37). No risk score changed.** |
| 6 | 2026-11-30 | NeurOne Risk | **§ hazard categories and §10.1: the photic refusal is 1 to 60 Hz (OI-FWHUB-38 part 2, the principal, 2026-11-29). Hazard input (3) records the evidence below 3 Hz (Harding and Jeavons 1994; Kasteleijn-Nolst Trenité et al. 2025; CLN2 and adult low-frequency responses) and why the 3 per second broadcast rule does not fit a full-field red goggle. Input (1) now quotes the abstract of Fisher et al. 2005, a range of 1 to 65 Hz and a peak at 15 to 25 Hz (it read 2 to 60 Hz and 15 to 20 Hz). No risk score changes.** |
| 7 | 2026-11-30 | NeurOne Firmware Engineering | **Photosensitive-seizure hazard input (1) re-cited to text read in full (Fisher et al. 2022, Harding et al. 2005, Kasteleijn-Nolst Trenité et al. 2012); the 2005 review's 49 %/15 % figures withdrawn; the upper edge is `OI-FWHUB-40`.** |
| 8 | 2026-12-01 | NeurOne Systems Engineering | **"Mode F" is renamed Invisible Retinal Light Therapy (IRLT) in the text (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 9 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 10 | 2026-12-08 | NeurOne Firmware Engineering | **Optical hazard row and §10.1: EMDR's alternation is refused in the photic zone counted across the field (REQ-FWHUB-65 (b), OI-FWHUB-41, the principal); new hazard input (4) on one-eye, hemifield and alternating flashing, with what was and was not read. No risk score changes; restating the acceptance remains the principal's and Risk's.** |
| 11 | 2026-12-07 | NeurOne Risk | **§7 and §10.1: the photic refusal is 1 to 65 Hz; hazard input (5), above 60 Hz, added (OI-FWHUB-40, the principal, 2026-12-07). No risk score changes; restating the acceptance remains the principal's and Risk's.** |
| 12 | 2026-12-08 | NeurOne Firmware Engineering | **Optical hazard row and §10.1: the goggles' HAL makes no flicker the hub cannot see (a duty is LED current or switching at 1,250 Hz or more synchronised to the drive), and the MPE check judges the drive that is then commanded (REQ-FWHUB-105, OI-FWHUB-45, the principal). No risk score changes.** |
| 13 | 2026-12-08 | NeurOne Firmware Engineering | **Optical hazard row and §10.1: the goggles' HAL switches a duty at 3,000 Hz or more, not 1,250 (IEEE 1789-2015's no-observable-effect line; REQ-FWHUB-105, OI-FWHUB-47, the principal). No risk score changes.** |
| 14 | 2026-12-08 | NeurOne Quality | **Visual interlock note: the combined photic and EMDR mode is refused at load and at dispatch (NP-FW-HUB-001 REQ-FWHUB-78 (m), OI-FWHUB-46), where it said its light is undefined; the switching floor whose citation OI-FWHUB-47 checks is 3,000 Hz, where it said 1,250. No control changes.** |
| 15 | 2026-12-09 | NeurOne Firmware Engineering | **Optical hazard row and §10.1: the goggles' HAL realises a duty as LED current only, never switching, because the phantom array is seen with full-depth switching up to at least 11 kHz (REQ-FWHUB-105, OI-FWHUB-47, the principal). No risk score changes.** |
| 16 | 2026-12-12 | NeurOne Risk | **§6.3: the misuse line on tDCS sessions run back to back points at its hazard, entered unscored as `RISK-TESPAD-01` (`NP-RISK-002` §4.7), and at `OI-RISK2-12` for its rating. No risk score changed.** |
| 17 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 18 | 2027-01-01 | NeurOne Quality | **§2: the accessory is named the 40 Hz vibrotactile pad, no longer a mastoid LRA pad (`OI-ACC-15`). No risk or score changed.** |
| A (in-doc note) | 2026-07-31 | Interim Quality (CEO) | §7 usability hazard row and §8.1 updated for **NP-HFE-002 Rev 1**: RISK-15's accessible position-identification gap is closed by the layered design (tactile landmark grid, module-type tactile marking, companion-app guided placement) with `np_module_map_check_placement()` as the primary control. Severity re-rating to S2 is **recommended and flagged, not applied** — it requires a change order per §8.2 / NP-QMS-DC-001 §8.1. No rating in the risk file has been changed by this note. |
| B (in-doc note) | 2026-09-20 | Interim Quality (CEO) | §8's *"Gap surfaced by the re-baseline"* note is updated: `OI-RISK2-02` is **unblocked** — A11, A12 and A13 gained owning hardware specifications on 2026-09-20 (GitHub #332), so the stated blocker (*"those artifacts have no specification to analyse"*) no longer holds, and the item is extended to A15. **The gap itself is unchanged: no hazard analysis has been performed for any of them**, and no risk is added, removed, re-scored or re-classified by this note. File of record for the change is `NP-RISK-002` Rev 3 §4.1. |

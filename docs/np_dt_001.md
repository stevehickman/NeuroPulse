# Design Input/Output Traceability Matrix

**Project:** NeurOne

**Document:** NP-DT-001

**Revision:** 22

**Date:** 2027-01-02

**Status:** DRAFT

**Effective Date:** 2026-06-07

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [NP-QMS-DC-001](np_qms_dc_001.md) Rev 1, [NP-DP-001](np_dp_001.md) Rev 1, [NP-DHF-001](np_dhf_001.md) Rev 6, [NP-RM-001](np_rm_001.md) Rev 1, [NP-SW-001](np_sw_001.md) Rev 8, [21 CFR §820.30](https://www.ecfr.gov/on/2023-02-27/title-21/chapter-I/subchapter-H/part-820), [ISO 13485:2016](https://www.iso.org/standard/59752.html) §7.3

**Related Issues:** GitHub Issue #122

**Gate:** NP-DP-001 §6.4 G2 exit criterion

**IEC 62304 Class:** —

**Supersedes:** —

**Parent Document:** NP-QMS-DC-001

---

**Rev 8 (2026-10-21):** **DI-INT-04 (the Apple Watch sync) is retired in place, with `OI-DT-05` and `VE-13`: the Apple Watch app is retired (the principal, 2026-10-21; `NP-APP-ROADMAP-001` Rev 9, `NP-SW-001` Rev 103).** Nothing is built to it and nothing verifies it; the rows stay, struck through, so the trace is not lost (`CLAUDE.md` §18). `OI-WA-02` retires with it. The therapeutic 40 Hz vibrotactile channel is the mastoid LRA pad, which never depended on the Watch. Nothing else in this matrix changes.

**Rev 7 (2026-10-04):** **DI-SAFE-03's strike-through on the ±5 BPM cross-validation is reversed: it is built** (`NP-FW-CVNS-001` Rev 14 §14.7, OI-CVNS-14 closed by principal decision). The safety MCU compares its own heart rate with the hub's and cuts and latches on a difference over 5 BPM. Host-tested only, not run on silicon, and its constants are chosen rather than derived (OI-CVNS-15). No other row changed.

**Rev 6 (2026-10-01):** **DI-SAFE-03 follows CLAUDE.md Rev 61 §4.2** (`NP-FW-CVNS-001` Rev 10, OI-CVNS-12 closed by principal decision). Detection (≤ 18 s from onset, for a change ending at ≥ 40 BPM) and cutoff (≤ 100 ms from detection) are stated separately, and the "5 s rolling observation window" is gone with the refresh it named. The ±5 BPM cross-validation is struck: it was never built (`NP-FW-CVNS-001` Rev 9 §5.3 step 5).

**Rev 5 (2026-09-25):** **DO-HW-06 re-pointed: `NP-TOOL-SHELL-001` is superseded by `NP-TOOL-SHELL-002` Rev 1** (GitHub #331, `OI-ART-01`). The architecture that document tooled was replaced, so its successor takes a new serial (`NP-CONV-001` §4). The DO-HW-06 row keeps its superseded status text, marked as such. No design input changes, and no traceability link is added or removed: the shell tooling output still traces to the same inputs, and its geometry is still blocked on `MECH-1`.

**Rev 4 (2026-09-23):** **DI-PERF-22 re-stated as a 4-layer passive stack** — the Layer 4 absorber is deleted (`REQ-CAV-04` taken by the principal, GitHub #391; `NP-EMC-CAV-001` §8.2), with the 3 mm outer-bowl re-loft binding. `REQ-CAV-02` is kept on the row because it still binds; it is simply met by the wearer's head. No DO or VE changes: the palladium tooling output and `VE-08` (`EMF-1`) are unaffected. `DI-USE-05` / `DO-HW-01`'s *"five-layer keying"* is the retired RISK-15 scheme and is deliberately untouched.

**Rev 3 (2026-09-15):** **DI-SAFE-01 re-derived and split; DI-SAFE-01a added; new §3.2.1** (`OI-CHARGE-05` (d)). DI-SAFE-01 cited its Source as *"CLAUDE.md §4.2; NP-SW-001 SW01-M03"*; NP-SW-001 asserted the figure with no source; CLAUDE.md locked it with no source. **The chain was circular, and under 21 CFR 820.30(c) a design input whose source is the document asserting it is not yet a design input.** Tracing it found the 40 µC/cm² figure is a correct **per-phase pulsed** limit (Shannon/McCreery) that had been applied to a session-cumulative DC integral, so the input **splits** rather than being replaced: **DI-SAFE-01** is now the DC per-session ceiling (**150 mC/cm²**, derived in §3.2.1 from the conventional large-pad human tDCS envelope in `docs/tdcs_database_full.csv` with a 35× margin to Liebetanz et al. 2009's measured rat epicranial lesion threshold; **PROVISIONAL pending `OI-CHARGE-06`**), and **DI-SAFE-01a** is the per-phase pulsed ceiling (**40 µC/cm²**, unchanged in value, now carrying the citation it always should have had). Both are restated as **commanded-dose** limits rather than charge-density ones, because the monitor reads commanded current from the signed descriptor and never an ADC measurement — a distinction no design input previously drew. §5 traceability gains the DI-SAFE-01a row.

---

## §1 Purpose and Scope

NP-DT-001 is the formal [Design Input](GLOSSARY.md#design-input)/Output Traceability Matrix for the [NeurOne](GLOSSARY.md#neurone) platform ([T1](GLOSSARY.md#t1) Home + [T2](GLOSSARY.md#t2) Pro). It satisfies:
- **[21 CFR §820.30](GLOSSARY.md#21-cfr-82030)(c):** design inputs shall be documented and shall address the intended use of the device, including the needs of the user and patient
- **21 CFR §820.30(d):** design outputs shall be documented and shall be expressed in terms that allow an adequate evaluation of conformance to design input requirements
- **[ISO 13485:2016](GLOSSARY.md#iso-13485) §7.3.3:** design and development inputs shall include functional, performance, usability, safety, and regulatory requirements
- **ISO 13485:2016 §7.3.4:** design and development outputs shall meet design and development input requirements
- **NP-DP-001 §6.4:** G2 gate exit criterion — DI/DO traceability matrix must be complete before Design Verification phase begins
- **NP-QMS-DC-001 §6.2:** "each design output shall meet or be traceable to design inputs"

**Scope:** All T1 (NeurOne Home) and T2 (NeurOne Pro) hardware, firmware, software, and tooling design outputs. Includes the headset assembly, [zone module](GLOSSARY.md#zone-module) system, [control hub](GLOSSARY.md#control-hub), iOS/Android application, and all accessory modules.

**Tier differentiation:** T1 inputs apply to the FDA-exempt wellness configuration (NeurOne Home). T2 inputs apply to the [FDA](GLOSSARY.md#fda) [510(k)](GLOSSARY.md#510k) configuration (NeurOne Pro). Inputs marked T1+T2 apply to the shared platform base and are inherited by both configurations.

---

## §2 Methodology

### §2.1 Design Input (DI) definition and classification

A design input is a requirement the design must satisfy. Design inputs derive from:
- Intended use and indications for use (product design specifications)
- User needs (patient, clinician, caregiver)
- Regulatory standards and statutory requirements
- Safety and risk management outputs ([ISO 14971](GLOSSARY.md#iso-14971) risk controls)
- Interface requirements ([USB-C PD](GLOSSARY.md#usb-pd), [Bluetooth](GLOSSARY.md#bluetooth), [FHIR](GLOSSARY.md#fhir), WatchOS)

**ID format:** `DI-{CAT}-{NN}` where:
- `PERF` = performance and functional requirements
- `SAFE` = safety requirements (all safety MCU-owned interlocks)
- `USE` = usability requirements
- `REG` = regulatory and standards compliance requirements
- `INT` = external interface requirements

**Priority levels:**
- `Safety-Critical` — failure mode analysis required; DO must reference [FMEA](GLOSSARY.md#fmea) and risk register; VE must include hardware bench result or equivalent
- `High` — must be traceable to DO and VE before G3 gate
- `Medium` — must be traceable to DO before G2 gate; VE can be pending lab testing
- `Low` — provisional or T2-roadmap items; traceability required before shipping

### §2.2 Design Output (DO) definition and classification

A design output is a documented design artefact that implements or satisfies one or more design inputs. Design outputs include:
- Hardware specifications and procurement documents
- Tooling specifications
- Firmware specifications and source code modules
- Software application source code
- Risk documents (risk register, FMEA, risk management plan)
- Regulatory documents (510(k) pre-submissions, opinion briefs)
- Test plans and [FAI](GLOSSARY.md#fai) checklists

**ID format:** `DO-{TYPE}-{NN}` where:
- `HW` = hardware specification, tooling specification, or procurement document
- `FW` = firmware specification or firmware source code
- `SW` = software source code
- `API` = [API](GLOSSARY.md#api) or integration specification
- `FHIR` = FHIR ImplementationGuide
- `RISK` = risk document
- `REG` = regulatory document
- `TEST` = test plan, FAI checklist, or verification protocol

### §2.3 Verification Evidence (VE) definition

Verification evidence is a test record, FAI result, software analysis pass, or regulatory opinion that demonstrates a design output meets its corresponding design input(s).

**ID format:** `VE-{NN}`

**Evidence types:**
- `Regulatory opinion` — outside counsel opinion letter (required for [irradiance](GLOSSARY.md#irradiance) claims)
- `Software PASS` — static analysis, unit test, or architecture review passing defined criteria
- `FAI Checklist` — First Article Inspection results against specification
- `Design Review` — gate review record confirming design output completeness
- `Privacy Audit` — independent or systematic code-level privacy analysis
- `FMEA` — failure modes and effects analysis results
- `Standards testing` — accredited laboratory testing against [IEC](GLOSSARY.md#iec)/FCC/FDA standards
- `HFE Testing` — [human factors engineering](GLOSSARY.md#hfe) formative or summative study results

### §2.4 Status codes

| Code | Meaning | G3 implication |
|------|---------|----------------|
| `Traced` | DI→DO→VE chain complete; evidence on file | No action required |
| `Partial` | DO exists and is baselined; VE pending hardware bench, lab testing, or regulatory opinion | VE must be obtained before G3 gate for safety-critical and high-priority inputs |
| `Open` | DO not yet authored, or DO is incomplete; VE necessarily absent | DO must be authored before G2 gate (high) or G3 gate (medium) |

---

## §3 Design Input Registry

### §3.1 Performance inputs (DI-PERF)

| DI-ID | Category | Input Description | Source | Priority | Scope |
|-------|----------|-------------------|--------|----------|-------|
| DI-PERF-01 | Performance | [EEG](GLOSSARY.md#eeg): 8-channel [semi-dry](GLOSSARY.md#semi-dry-electrode) [hydrogel](GLOSSARY.md#hydrogel), 500 Hz, 24-bit ADS1299, Fp1/2 F3/4 C3/4 P3/4; ADS1299 self-calibration at session start | CLAUDE.md §3 modality 3 | High | T1+T2 |
| DI-PERF-02 | Performance | EEG T2: 21-channel wet-gel [qEEG](GLOSSARY.md#qeeg), full [10-20](GLOSSARY.md#10-20-system) + FC3/FC4 + [Oz](GLOSSARY.md#oz) + A1/A2 (linked-ear reference on [VNS](GLOSSARY.md#vns) clips) | CLAUDE.md §3 T2 | High | T2 |
| DI-PERF-03 | Performance | [PBM](GLOSSARY.md#pbm) transcranial: 660nm + 808–830nm on [T1-A](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) base PBM tiles, tiled across the [hex-socket lattice](GLOSSARY.md#tile-socket) (NP-HEX-ZM-001) — [LED](GLOSSARY.md#led) total scales with tiles populated, not a fixed 5-zone count; 120–180 mA/LED, L70 ≥80,000 hours | CLAUDE.md §3 modality 1 | High | T1+T2 |
| DI-PERF-04 | Performance | PBM irradiance: 400 mW/cm² peak pulsed (≤25% [duty cycle](GLOSSARY.md#duty-cycle), firmware-enforced); 200 mW/cm² [CW](GLOSSARY.md#cw) max; 7 frequency presets | CLAUDE.md §3 modality 1 | High | T1+T2 |
| DI-PERF-05 | Performance | Real-time J/cm² dose metering per zone per wavelength; dual-PD (PD1 forward + PD2 scalp backscatter); PD1/PD2 ratio separates fouling from LED aging | CLAUDE.md §3 modality 1, RISK-14 | High | T1+T2 |
| DI-PERF-06 | Performance | 1064 nm [smart module](GLOSSARY.md#smart-module) (T1-C, NP-HEX-ZM-001 §4a): on-module ATtiny402 [I2C](GLOSSARY.md#i2c) driver + 3× IRLML6344 N-FETs, Hamamatsu G12180-010A [InGaAs](GLOSSARY.md#ingaas) PD dose-metering. **⚠ Superseded 2026-07-28:** 550-LED count and ZONE_ID detection were sized for the retired 66×78mm/5-slot module; driver/PD component selection remains relevant, element count and detection mechanism do not. **On hold since 2026-12-30** (decision log, 2026-12-30): the 1064 nm module is out of the home range for now. This input is kept, not deleted, because the module may return; the module type stays reserved, and its socket fit and every limit are unchanged. | CLAUDE.md §3 modality 1; NP-HEX-ZM-001 §4a | High | T1+T2 |
| DI-PERF-07 | Performance | [BES](GLOSSARY.md#bes)/tACS T1: 0.5–40 Hz, ≤1 mA, charge-balanced biphasic; adaptive [EMF](GLOSSARY.md#emf) notch prevents [Helmholtz cancellation](GLOSSARY.md#helmholtz-cancellation) of stimulus | CLAUDE.md §3 modality 4 | High | T1 |
| DI-PERF-08 | Performance | Clinical [tACS](GLOSSARY.md#tacs) T2: ≤4 mA, 21-channel arbitrary waveform (one channel per cap electrode); per-electrode independent current control | CLAUDE.md §3 T2 | High | T2 |
| DI-PERF-09 | Performance | [tDCS](GLOSSARY.md#tdcs): 0.1–2 mA DC, ≤3 electrode pairs, per-electrode impedance monitoring | CLAUDE.md §3 modality 5 | High | T1+T2 |
| DI-PERF-10 | Performance | [Auricular VNS](GLOSSARY.md#tavns): no frequency ceiling (the former 25 Hz is removed in place, Rev 76, `OI-VNSCLIP-08`; the former 1 Hz floor is removed too, Rev 77, `UC-118`; any positive frequency), biphasic charge-balanced, ≤40 mA (Rev 68 stop-gap; the former ≤2 mA ceiling is retired in place, Rev 67; GitHub #554, #559); [PPG](GLOSSARY.md#ppg) [HRV](GLOSSARY.md#hrv) 808–830 nm in same clip; A1/A2 EEG reference contacts on clip pads | CLAUDE.md §3 modality 6 | High | T1+T2 |
| DI-PERF-11 | Performance | [Cervical VNS](GLOSSARY.md#tcvns) (tcVNS) T2: gel electrodes at carotid sheath; ≤2 mA; bilateral or unilateral; 10 s ramp-up, 5 s ramp-down | CLAUDE.md §3 T2 | High | T2 |
| DI-PERF-12 | Performance | [TMS](GLOSSARY.md#tms) T2: focal figure-8 coil, 0.1–0.5 T, [rTMS](GLOSSARY.md#rtms) + [TBS](GLOSSARY.md#tbs); non-conductive [CFRP](GLOSSARY.md#cfrp) window at coil site; EMF gating 5 ms pre-pulse / 50 ms post-pulse hold | CLAUDE.md §3 T2 | High | T2 |
| DI-PERF-13 | Performance | 1170 nm deep PBM T2: laser diodes, 35–40 mm subcortical depth, [TEC](GLOSSARY.md#tec) stabilisation, ≤1,000 mW/cm² **Since 2026-12-30** (decision log, 2026-12-30) a separate applicator carries the laser, not a socket module. The input and its limit are unchanged. | CLAUDE.md §3 T2 | High | T2 |
| DI-PERF-14 | Performance | sLORETA-guided [HD-tDCS](GLOSSARY.md#hd-tdcs) T2: scalar [sLORETA](GLOSSARY.md#sloreta) 2447 voxels × 21 channels; 4×1 ring montage; 7 clinical targets (DLPFC_L/R, VLPFC_L, ACC, [MPFC](GLOSSARY.md#mpfc), M1_L/R); ≤2 mA/electrode | CLAUDE.md §3 T2; NP-FW-HD-001 Rev 1 | High | T2 |
| DI-PERF-15 | Performance | Neural audio [entrainment](GLOSSARY.md#entrainment): over-ear [planar magnetic](GLOSSARY.md#planar-magnetic-driver) ~~40 mm~~ (size not fixed since 2026-11-15, `REQ-AUDIO-02`) + [bone conduction](GLOSSARY.md#bone-conduction) at mastoid; binaural beats + isochronic tones + pink/brown noise; EEG-adaptive frequency | CLAUDE.md §3 modality 7 | Medium | T1+T2 |
| DI-PERF-16 | Performance | Visual stimulation: 108 [micro-LEDs](GLOSSARY.md#micro-led)/lens (660 nm + 808–830 nm), 6 zones/eye; photic driving 0.5–100 Hz; [EMDR](GLOSSARY.md#emdr) L/R alternation; [Invisible Retinal Light Therapy](GLOSSARY.md#irlt) (IRLT) invisible [NIR](GLOSSARY.md#nir) retinal PBM | CLAUDE.md §3 modality 8 | High | T1+T2 |
| DI-PERF-17 | Performance | Closed-loop EEG-adaptive stimulation: autonomous without phone or app in [Autonomous operation](GLOSSARY.md#autonomous); full modality orchestration from signed [session descriptor](GLOSSARY.md#session-protocol) on [eMMC](GLOSSARY.md#emmc) | CLAUDE.md §4.6 | High | T1+T2 |
| DI-PERF-18 | Performance | Operating modes: Connected real-time <1 ms; Programming protocol upload <5 s; Autonomous from any USB-C PD power bank; Download [EDF+](GLOSSARY.md#edf) on reconnect | CLAUDE.md §4.6 | High | T1+T2 |
| DI-PERF-19 | Performance | [UHDR](GLOSSARY.md#uhdr)/SHDR separation: AES-256-XTS Argon2id-derived key; biometric/PIN input; NeurOne never holds decryption key; two-layer UKMD/WKMD wrapper | CLAUDE.md §5; NP-FW-EMMC-002 §C | High | T1+T2 |
| DI-PERF-20 | Performance | Storage: 8 GB industrial eMMC (SLC, 30,000+ P/E cycles), 9-partition GPT layout; [LittleFS](GLOSSARY.md#littlefs); UHDR 6,903 MiB; [SHDR](GLOSSARY.md#shdr) 512 MiB; Scratch 500 MiB zeroed on boot | CLAUDE.md §4.1; NP-FW-EMMC-001 Rev 1 §4 | Medium | T1+T2 |
| DI-PERF-21 | Performance | Dual-bank [OTA](GLOSSARY.md#ota) firmware: [Ed25519](GLOSSARY.md#ed25519) signature verification on all images; SNVS_LPGPR0 bank flag; 9-step OTA sequence with readback; [USB-C](GLOSSARY.md#usb-c) [DFU](GLOSSARY.md#dfu) recovery always available | CLAUDE.md §4.1; NP-FW-EMMC-001 Rev 1 §8 | High | T1+T2 |
| DI-PERF-22 | Performance | EMF shielding: 4-layer passive (CFRP 30–50 [dB](GLOSSARY.md#db) + [mu-metal](GLOSSARY.md#mu-metal) 15–25 dB ELF + palladium fabric 40–60 dB RF + port filters; **Layer 4 absorber foam DELETED 2026-09-23 — `REQ-CAV-04` taken, with the 3 mm outer-bowl re-loft binding; number retired, not reused.** The cavity requirement it was said to meet, `REQ-CAV-02` — loaded Q ≤ 20 over 420 MHz – 3 GHz (≥ 26.2 dB at resonance) — still binds, and is met by the wearer's head (49.8 dB), not by any layer) + active Helmholtz 35–45 dB ELF combined. **Every figure is a design target; none measured (`EMF-1`).** | CLAUDE.md §4.3; **`NP-EMC-CAV-001` §5, §6** | High | T1+T2 |
| DI-PERF-23 | Performance | Fit system: [Boa](GLOSSARY.md#boa) dial 10 cm range, 0.5 mm/click, 50,000-cycle; enclosed PTFE-lined cable channel; 5-position bridge; spring-decoupled electrode pods 80–120 g / ±12 mm; 1 adult [SKU](GLOSSARY.md#sku) covers 52–62 cm **(unproven until a trial shell is worn, see DI-USE-01)** | CLAUDE.md §4.4 | Medium | T1+T2 |
| DI-PERF-24 | Performance | Zone modules: snap-in [field-upgradeable](GLOSSARY.md#field-upgradeable) hex tiles, count scales with sockets populated (not a fixed 5); user self-service swap; connector ≥1,000 insertion cycles; sliding eject lever ≤1 N extraction force. **⚠ Superseded 2026-07-28** — "5 snap-in" and the Hirose FH34S connector-per-zone assumption are retired; see `docs/superseded/np_hw_fpc_001.md`. **⚠ 2026-12-30:** the eject lever is gone and the ≤1 N is not met on paper, see DI-USE-02. | docs/reference/durability-maintenance.md §7.1; NP-HEX-ZM-001 | Medium | T1+T2 |
| DI-PERF-25 | Performance | HRV [biofeedback](GLOSSARY.md#biofeedback): [resonance-frequency breathing](GLOSSARY.md#resonance-breathing) pacer (default 6 BPM, personalised sweep 4–7 BPM); coherence score 0–10; 4 protocols (standalone, HRV+taVNS, HRV+EEG dual, HRV+PBM); software-only | CLAUDE.md §3 modality 6 | Medium | T1+T2 |

### §3.2 Safety inputs (DI-SAFE)

| DI-ID | Category | Input Description | Source | Priority | Scope |
|-------|----------|-------------------|--------|----------|-------|
| DI-SAFE-01 | Safety | **DC commanded-dose limit: 150 mC/cm² per session per electrode**, hardware-enforced by [safety MCU](GLOSSARY.md#safety-mcu) [STM32G071](GLOSSARY.md#stm32g071); app and [main processor](GLOSSARY.md#main-processor) cannot override. Covers the DC channels only — tDCS and HD-tDCS. Enforced against the electrode area declared in the signed descriptor (OI-CHARGE-04), not an assumed one. | **Liebetanz et al. 2009** (measured rat epicranial DC lesion threshold 52,400 C/m² = 5,240 mC/cm²; ceiling is 35× below it) · **`docs/tdcs_database_full.csv`** (conventional large-pad human tDCS envelope; the most-exposed large [RCT](GLOSSARY.md#rct) protocol in it is Brunoni ELECT-TDCS 2013/2017, 2 mA × 30 min on 25 cm² = 144 mC/cm²) · see §3.2.1 | Safety-Critical | T1+T2 |
| DI-SAFE-01a | Safety | **Pulsed/AC commanded-dose limit: 40 µC/cm² per phase per electrode**, hardware-enforced by the same monitor. Covers the charge-balanced biphasic channels — BES/tACS, VNS, cervical VNS, clinical tACS. Phase charge is amplitude × phase width, evaluated per heartbeat against the commanded amplitude; it is NOT integrated over the session, because net delivered charge on these waveforms is ~zero and a session integral of \|I\| is not a dose. *(Rev 9, 2026-11-11: the phase width is the one declared, never clamped; the former 2 s clamp on it is removed, `NP-SW-001` SW01-M03.)* | **Shannon 1992** / **McCreery et al. 1990** (reversible charge-injection limits for pulsed neural stimulation) · see §3.2.1 | Safety-Critical | T1+T2 |
| DI-SAFE-02 | Safety | [SPI](GLOSSARY.md#spi) heartbeat [watchdog](GLOSSARY.md#watchdog): safety MCU receives 200 ms heartbeat; 1.5 s timeout without heartbeat → all stimulation [GPIO](GLOSSARY.md#gpio) cutoff ≤50 ms; fault latch requires explicit clear | CLAUDE.md §4.2; NP-SW-001 SW01-M02 | Safety-Critical | T1+T2 |
| DI-SAFE-03 | Safety | Cervical VNS cardiac interlock: [HR](GLOSSARY.md#heart-rate) change >15 BPM within 5 s, ending ≥40 BPM → detected ≤18 s from onset → CVNS GPIO cutoff ≤100 ms from detection; 30 s lockout; hub PPG-derived HR vs safety-MCU R-peak mean within ±5 BPM, disagreement → cut and latch (built Rev 7; host-tested, not run on silicon) | CLAUDE.md §4.2; NP-FW-CVNS-001 Rev 14 §5.3–§5.4, §14.7; NP-SW-001 SW01-M05 | Safety-Critical | T2 |
| DI-SAFE-04 | Safety | Photoparoxysmal EEG detection at Oz electrode → goggle LED hard cutoff ≤200 ms; clinician-unlock required to re-enable for 3–30 Hz frequency range | CLAUDE.md §3 modality 8; NP-SW-001 SW01-M06 | Safety-Critical | T1+T2 |
| DI-SAFE-05 | Safety | Visual retinal safety: [IEC 62471](GLOSSARY.md#iec-62471) [MPE](GLOSSARY.md#mpe) ceiling enforced by 3 independent hardware layers — [IR proximity sensor](GLOSSARY.md#ir-proximity-sensor), [Hall sensor](GLOSSARY.md#hall-sensor) (goggle lift), and hardware current limit; 50% of exempt group threshold | CLAUDE.md §3 modality 8 | Safety-Critical | T1+T2 |
| DI-SAFE-06 | Safety | Session protocol: Ed25519 cryptographic signature required before any stimulation GPIO enable; headset rejects unsigned or corrupted protocol descriptors | CLAUDE.md §4.2; NP-SW-001 SW01-M07 | Safety-Critical | T1+T2 |
| DI-SAFE-07 | Safety | tDCS ramp: 30 s ramp up / 30 s ramp down. Required, and not built: enforcement by the safety MCU, not overridable by app or main processor; covers both T1 consumer and T2 HD-tDCS. *(Rev 15, 2026-12-12: **not built as stated.** The safety MCU has no ramp or slope code (`firmware/safety_mcu/src/`). The ramp is enforced on the main processor, which this row says must not be able to override it: the validator refuses an authored tDCS ramp shorter than 30 s before signing (`common/npps-core` `validate.rs`), and the hub refuses one at load and at dispatch and never reshapes it (`NP-FW-HUB-001` `REQ-FWHUB-78` (b), `NP_TDCS_MIN_RAMP_S`), commands the ramp, and ramps down on a pause (`NP-SW-001` `SWR-SS-05`). The T2 HD-tDCS ramp may not be shorter (`np_hd_config.h`; its drivers are stubs). The safety MCU check [the principal](GLOSSARY.md#the-principal) chose on 2026-11-10, a maximum slope after every grant of a ramping line, is not built (`OI-SIMFW-27` Q6 B). The [MCU](GLOSSARY.md#mcu) can cut a line but cannot shape a ramp, so every cutoff it makes is abrupt; whether the 30 s ramp-down binds a safety cutoff, an abort or a panic is `OI-FMEA-08`, open. `NP-SW-001` SW01-M01, cited as a source, is the enable-line module and specifies no ramp. The 30 s has no derivation (`UC-057`).)* | CLAUDE.md §3 modality 5; NP-SW-001 SW01-M01 | Safety-Critical | T1+T2 |
| DI-SAFE-08 | Safety | Thermal management: [NTC](GLOSSARY.md#ntc) thermistor per zone; hardware throttle at 62 °C [junction temperature](GLOSSARY.md#junction-temperature); hardware cutoff at 65 °C; [IEC 60601-1](GLOSSARY.md#iec-60601-1) scalp surface ≤42 °C compliance required | CLAUDE.md §4.2; NP-SW-001 SW01-M04 | Safety-Critical | T1+T2 |
| DI-SAFE-09 | Safety | Fault latch: any safety cutoff latches the fault state; explicit app confirmation + repeat impedance check required to re-enable; safety faults cannot be suppressed by [stealth mode](GLOSSARY.md#stealth-mode) | CLAUDE.md §4.2; NP-SW-001 SW01-M08 | Safety-Critical | T1+T2 |
| DI-SAFE-10 | Safety | TMS pulse protection: EMF Helmholtz cancellation gated off 5 ms before pulse trigger; 50 ms hold-off after pulse; non-conductive CFRP window at coil site prevents eddy current field loss | CLAUDE.md §4.2 | Safety-Critical | T2 |
| DI-SAFE-11 | Safety | IRLT retinal PBM: default-off; ~~requires separate explicit user consent distinct from session consent~~ (retired 2026-12-03, the principal: covered by the one consent to treatment until counsel directs otherwise, `NP-SW-001` `SWR-TC-01` (e)); right temple amber LED triple-pulse pattern (3×150 ms) when active and not suppressible; firmware build flag `NP_IRLT_REGULATORY_CLEARED = 0` until RISK-03 Q-13 opinion received | NP-FW-EMMC-002 Rev 1 §F | Safety-Critical | T1+T2 |
| DI-SAFE-12 | Safety | Impedance check: 1 kHz AC synchronous impedance measurement required before any stimulation pulse; no timeout condition shall produce a false PASS; contact not confirmed → GPIO enable held low | CLAUDE.md §4.2; NP-SW-001 SW01-M06 | Safety-Critical | T1+T2 |
| DI-SAFE-13 | Safety | Scalp-facing surface (applied part) ≤42 °C maintained under normal operation **and single-fault loss of forced convection** (fan / heatsink airflow loss): direct scalp-facing NTC co-located with PD2 (SR-FAN-01/02, Path B1) + natural-convection-safe PBM duty derate (SR-FAN-03: halt/trickle on fan loss, ≈4.5 mW/cm² ceiling at 43.3 °C ambient) + firmware ambient/duty envelope gate (NP-ENV-OPRANGE-001 / NP-FW-POE-001). **Base thermal design rejects module heat via BN-boss conductive export to an external heatsink with the shielded interior left un-ventilated** (preserves the EMF-shield / IP-seal). The DI-SAFE-08 junction throttle (62/65 °C) is proven insufficient to bound the face and does not substitute for this requirement (NP-THERM-CFD-R1-001). | NP-REQ-FANHEALTH-001 (SR-FAN-01…06); NP-THERM-CFD-R1-001; NP-SW-001 SW01-M04; IEC 60601-1 | Safety-Critical | T1+T2 |

#### §3.2.1 Derivation of the two charge ceilings (OI-CHARGE-05 (d))

**Why this subsection exists.** Until 2026-09-15 DI-SAFE-01 read *"40 µC/cm²"* and cited its
Source as *"CLAUDE.md §4.2; NP-SW-001 SW01-M03"*. `NP-SW-001` SW01-M03 stated *"aborts at 95% of
40 µC/cm²"* with no source of its own, and CLAUDE.md stated it as a locked invariant with no
source. **The chain was circular: a design input whose source was the document asserting it.**
Under 21 CFR 820.30(c) that is not yet a design input. No paper, no standard and no predicate
device anywhere in the document tree carried the figure. `IEC 60601-2-10` is cited at DI-REG-02,
but for *"current limits and waveform parameters"*; its verification VE-11 is Open, and it is a
nerve/muscle stimulator **output** standard that sets no cortical charge-density ceiling. Git
could not help either — the repository's history begins at `9841aa4` with the figure already
present.

**What the tracing found.** The figure was real, correct, and applied to the wrong thing. Three
independent tells point at the **pulsed** literature, where 40 µC/cm² **per phase** is a
well-founded limit:

1. `docs/np_fw_hd_001.md` — the only place in the tree that names the quantity precisely — calls
   it *"Per-phase [charge density](GLOSSARY.md#charge-density)"*.
2. `docs/ABBREVIATIONS.md` defined **tDCS** as *"0.1–2 mA DC, charge-balanced biphasic pulses"*,
   which is self-contradictory: tDCS is DC by definition, and "charge-balanced biphasic" is the
   BES/tACS/VNS description. The pulsed waveform had already been pasted onto tDCS in the glossary.
3. `NP-FMEA-001` §SW01-M03 describes **one** integrator *"for all electrical stimulation modalities
   (tDCS, BES/tACS, VNS, cervical VNS)"* — the conflation is in the hazard analysis itself, not
   only in the code.

The reading that fits every piece of evidence: a correct per-phase pulsed limit was adopted once,
applied to the whole electrical tier, and survived review because **40 is plausible in both
readings**. So the resolution is a split, not a replacement — DI-SAFE-01a keeps the figure where it
belongs, and DI-SAFE-01 states the DC ceiling that was never actually derived.

**DI-SAFE-01a — per-phase, 40 µC/cm² (unchanged in value).** Shannon (1992) and McCreery et al.
(1990) establish reversible charge-injection limits for pulsed neural stimulation in terms of
charge per phase and charge density per phase. The quantity is amplitude × phase width, which is
what the monitor now computes. Margin at the rated maxima, on the declared geometries:

| Channel | Rated worst case | Charge/phase | Electrode area | Density | % of ceiling |
|---|---|---|---|---|---|
| BES/tACS | 1 mA, 0.5 Hz sinusoid | 637 µC | 25 cm² (provisional) | 25.5 µC/cm² | 64% |
| BES/tACS | 1 mA, 40 Hz sinusoid | 8 µC | 25 cm² (provisional) | 0.3 µC/cm² | 1% |
| VNS auricular | 2 mA, 250 µs (an example dose; no longer a ceiling) | 0.5 µC | 0.5 cm² (provisional) | 1.0 µC/cm² | 3% |
| Cervical VNS | 2 mA, 1000 µs | 2 µC | 2 cm² (provisional) | 1.0 µC/cm² | 3% |

**The 0.5 Hz tACS row is the one to watch**, and it is a real physical result rather than a units
artifact: phase charge scales with phase duration, so the bottom of the tACS band is where this
ceiling actually binds. It passes only because the sinusoid's 2/π factor is applied; treated as a
rectangular phase the same protocol is 40.0 µC/cm², exactly at the ceiling.

**DI-SAFE-01 — DC per session, 150 mC/cm² (new).** Two anchors, both outside this repository's own
assertions:

- **Envelope.** `docs/tdcs_database_full.csv` holds 237 studies, 204 of which state current,
  electrode area and duration together. Their per-session charge densities run 8.6 to 600 mC/cm²,
  median 68.6. 150 mC/cm² admits 92.6% of them, and specifically bounds the conventional large-pad
  protocols: the most-exposed large RCT in the set is Brunoni ELECT-TDCS (2013/2017) at
  2 mA × 30 min on 25 cm² pads = 144 mC/cm². What it excludes is the small-electrode tail
  (4 cm² montages at 300–600 mC/cm²), which is HD-tDCS territory and declares its own much smaller
  geometry on the CLIN_STIM channel rather than running as T1 tDCS.
- **Margin.** Liebetanz et al. (2009) measured a rat epicranial DC lesion threshold of
  52,400 C/m² = **5,240 mC/cm²** — the only *measured* damage threshold for DC in the evidence
  base. 150 mC/cm² is 35× below it.

**The clinical consequence, weighed rather than inherited.** At the retired ceiling read as
40 mC/cm², the routine protocol **2 mA × 20 min on 35 cm² pads (68.6 mC/cm²) was not available**,
and 13 of the 14 shipped predefined tDCS protocols (51.4 to 102.9 mC/cm²) exceeded it. That is not
a defect in the protocols: 68.6 mC/cm² is the single most common protocol in the literature and the
median of the database above. At 150 mC/cm² the whole shipped library is admissible and the ceiling
still binds at roughly 31 minutes of 2 mA on a standard pad.

**This was NOT resolved by inflating declared pad areas.** Those are physical facts about the
hardware, and OI-CHARGE-04 exists precisely to stop software assuming them.

**Status: [PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated) pending Regulatory sign-off (`OI-CHARGE-06`).** The derivation above is
recorded so it can be reviewed, contested and verified — which is more than the figure it replaces
ever had — but 150 mC/cm² has not been through a regulatory review, and VE-11 (accredited-lab
testing, Month 10–14) remains Open. DI-SAFE-01a's 40 µC/cm² is unchanged in value and carries the
citation it always should have had.

**Scope note.** Neither ceiling has a hardware consequence. The current source, electrodes, 30 s
ramp, ≤2 mA, ≤3 electrode pairs, the 42/62 °C thermal cutoffs and the impedance interlock are all
independent and unaffected — no [BOM](GLOSSARY.md#bom), tooling or schematic change.

**What the monitor actually verifies.** Both ceilings are enforced against **commanded** current
from the signed session descriptor, never an [ADC](GLOSSARY.md#adc) measurement. That is a signature-independence
choice, not a privacy one (`NP-FMEA-001` §3.3): a measured value cannot be signed in advance, so a
Class C cutoff keyed to one would inherit the Class B hub's integrity. The consequence — this
control verifies what was *asked for*, never what reached the scalp — is why both inputs above say
**commanded-dose** rather than charge-density, and why the commanded-versus-delivered cross-check
and its SHDR divergence flag (`OI-FMEA-07`) are the control that covers the difference.

### §3.3 Usability inputs (DI-USE)

| DI-ID | Category | Input Description | Source | Priority | Scope |
|-------|----------|-------------------|--------|----------|-------|
| DI-USE-01 | Usability | Head fit: single adult SKU covers 52–62 cm head circumference; 5-position adjustable forehead bridge at 5 mm steps **⚠ 2026-12-30** (decision log, 2026-12-30): the range is unproven until people have worn a trial shell, and the aim is at least 75 % of adults. What "covers" means, and the pass mark, are `OI-HFE-09`. The input is unchanged | CLAUDE.md §4.4 | High | T1+T2 |
| DI-USE-02 | Usability | Zone module extraction: ≤1 N force via 3:1 mechanical advantage sliding eject lever; target user: Parkinson's Hoehn & Yahr stage II–III; RISK-22 Option A eject lever required **⚠ 2026-12-30** (decision log, 2026-12-30): the lever was retired on 2026-12-10 (`OI-SVC-11`), and a tool now releases each module's own catch. On paper that catch does not meet ≤1 N (33 N calculated). The input is not loosened: HFE and Safety decide it | docs/reference/durability-maintenance.md §7.1 RISK-22 | High | T1+T2 |
| DI-USE-03 | Usability | Status LED readability: amber right-temple LED pulses at session frequency; caregiver-readable at ≥3 m to confirm correct protocol is running; fault = power LED red blink | CLAUDE.md §4.7 | Medium | T1+T2 |
| DI-USE-04 | Usability | Interface protection covers: all tethered to headset by integral anchor posts; cannot be permanently lost without deliberate cutting; zone slot plugs 5 colours position-coded | docs/reference/service-network.md §8.3 | Medium | T1+T2 |
| DI-USE-05 | Usability | **REDESIGNED 2026-07-28 (replaces RISK-15 five-layer keying, retired):** all sockets share one identical shape — mechanical type/position keying is gone, replaced by (1) an orientation-only mating feature (not rotationally symmetric where pin alignment requires it) and (2) software placement validation (`np_module_map` [UID](GLOSSARY.md#uid) inventory + `np_module_map_check_placement()` blocks a protocol from running against a mismatched module map), and (3) accessible position identification per **NP-HFE-002 Rev 1** — **gap CLOSED 2026-07-31**. The old braille/raised-numeral and tactile-dot layers were designed for 5 positions and cannot be re-scaled to ~80 sockets: an 80-symbol tactile code is not discriminable by touch, and the tessellating hex lattice leaves only a few mm of structural web between sockets, where an [ISO 17049](GLOSSARY.md#iso-17049) braille cell (~6 × 10 mm) does not fit. NP-HFE-002 replaces them by following the architecture's own identity split: **tactile marking follows module *type*** (closed 3–4 member set, on the module's non-mating face), **position moves to guidance** — a closed set of coarse shell landmarks (dashed midline spine, three coded band ridges, standard-electrode-site markers) plus **companion-app guided placement as the primary channel**, with `np_module_map_check_placement()` as backstop. **Bone-conduction audio (old Layer 5) does not work for this at all, at any socket count** — it requires head contact, but module insertion requires the helmet off-head; retained for while-worn readback only. Requirements HFE-R-01..15. See `docs/np_hfe_002.md`, `docs/np_hfe_001.md` CT-01, `docs/superseded/np_fw_za_001.md`. | docs/reference/durability-maintenance.md §7.1 RISK-15; NP-HFE-002 | High | T1+T2 |
| DI-USE-06 | Usability | EEG pod contact force: spring-decoupled pods 80–120 g contact force, ±12 mm travel, [Shore](GLOSSARY.md#shore-hardness) 30A silicone mount; independent of Boa dial tension; snap-off bayonet hydrogel tips | CLAUDE.md §4.4 | Medium | T1+T2 |
| DI-USE-07 | Usability | Electrode tip replacement: snap-off bayonet; 30–60 sessions per tip; app impedance trend prompts replacement; moisture-barrier hydration caps [WVTR](GLOSSARY.md#wvtr) <0.5 g/m²/day for storage | CLAUDE.md §3 modality 3 | Medium | T1+T2 |

### §3.4 Regulatory and standards inputs (DI-REG)

| DI-ID | Category | Input Description | Source | Priority | Scope |
|-------|----------|-------------------|--------|----------|-------|
| DI-REG-01 | Regulatory | IEC 60601-1 general safety for medical electrical equipment: basic safety + essential performance | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-02 | Regulatory | [IEC 60601-2-10](GLOSSARY.md#iec-60601-2-10) particular requirements for nerve and muscle stimulators: BES, tDCS, tACS, VNS current limits and waveform parameters | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-03 | Regulatory | IEC 62471 photobiological safety: visual stimulation MPE limits; PBM irradiance hazard classification; GoggModee F retinal cumulative dose | docs/reference/regulatory-strategy.md; RISK-03 | Regulatory | T1+T2 |
| DI-REG-04 | Regulatory | [IEC 62133](GLOSSARY.md#iec-62133) battery and power bank safety: hub [supercapacitor](GLOSSARY.md#supercapacitor) + USB-C PD power path | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-05 | Regulatory | [FCC Part 15](GLOSSARY.md#fcc-part-15) RF emissions: BT 5.3 [LE Audio](GLOSSARY.md#le-audio) and [Wi-Fi 6](GLOSSARY.md#wi-fi-6) radios; antennas in hub not headset | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-06 | Regulatory | [IEC 62304](GLOSSARY.md#iec-62304) software lifecycle: [SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) Safety MCU = Class C; SW-02 Main processor = Class B; SW-03 iOS/Android app = Class B; unit-level FMEA required for SW-01 | NP-SW-001 | Regulatory | T1+T2 |
| DI-REG-07 | Regulatory | [IEC 62366-1](GLOSSARY.md#iec-62366-1) human factors engineering: Use-Related Risk Analysis (URRA), formative testing, summative testing plan; [FDA HFE Guidance](GLOSSARY.md#fda-hfe-guidance) 2016 | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-08 | Regulatory | ISO 14971:2019 risk management: NP-RM-001 acceptability matrix S1–S5/P1–P5; residual risk evaluation before 510(k) submission | docs/reference/regulatory-strategy.md; NP-RM-001 | Regulatory | T1+T2 |
| DI-REG-09 | Regulatory | [21 CFR Part 820](GLOSSARY.md#21-cfr-part-820) quality system regulation: design controls; document control; [CAPA](GLOSSARY.md#capa) | docs/reference/regulatory-strategy.md | Regulatory | T2 |
| DI-REG-10 | Regulatory | FDA cybersecurity guidance: [SBOM](GLOSSARY.md#sbom) planned NP-SBOM-001 Year 2; OTA Ed25519 code signing; vulnerability disclosure policy; OTA update process documented | docs/reference/regulatory-strategy.md | Regulatory | T1+T2 |
| DI-REG-11 | Regulatory | [HIPAA](GLOSSARY.md#hipaa) Technical Safeguards: UHDR biometric-derived key architecture; NeurOne infrastructure cannot decrypt UHDR at any point; [BAA](GLOSSARY.md#baa) required for T2 clinical tier | CLAUDE.md §5; NP-LEGAL-BAA-001 | Regulatory | T2 |
| DI-REG-12 | Regulatory | [GDPR](GLOSSARY.md#gdpr) Art. 13(2)(f) adaptive stimulation transparency: classified np_adapt_trigger_t enum (17 values); user-visible AdaptiveAdjustmentsCard in Session History; plain-language description of each trigger | docs/status/pending-decisions.md §13.4 (Issue #98) | Regulatory | T1+T2 |

### §3.5 Interface inputs (DI-INT)

| DI-ID | Category | Input Description | Source | Priority | Scope |
|-------|----------|-------------------|--------|----------|-------|
| DI-INT-01 | Interface | USB-C PD compliance: any PD-compliant charger must work; app displays "power level: reduced" informatively and never blocks session; EU requirement: no proprietary lock-in | CLAUDE.md §2.2 | High | T1+T2 |
| DI-INT-02 | Interface | BT 5.3 LE Audio [GATT](GLOSSARY.md#gatt) custom service: session status, HRV breathing ring, protocol upload; antennas in hub only; single rear toggle; sub-50 ms sync latency target | CLAUDE.md §4.1; NP-APP-ROADMAP-001 | Medium | T1+T2 |
| DI-INT-03 | Interface | FHIR R4 NeurOne T2 Clinical Profile: NP-Patient (opaque MRN), NP-Observation (EEG bands, HRV [RMSSD](GLOSSARY.md#rmssd), coherence, dose), NP-DiagnosticReport, NP-Procedure; [LSL](GLOSSARY.md#lsl) [TLS](GLOSSARY.md#tls) streaming | NP-INT-FHIR-001 Rev 1 | High | T2 |
| DI-INT-04 | Interface | RETIRED (2026-10-21, the Apple Watch app is retired) — Apple Watch WatchConnectivity sync (provisional, HOPE Phase 3 gated): Channel 1 haptic 40 Hz; Channel 2 audio sync; Channel 3 visual flicker ≥100 nits; OI-WA-02 brightness gate | CLAUDE.md §3b; NP-APP-ROADMAP-001 | Low | T1 |
| DI-INT-05 | Interface | LSL streaming for research data acquisition: real-time EEG, HRV, PBM dose, session events over Lab Streaming Layer; TLS encryption required | CLAUDE.md §3 T2 | Medium | T2 |

---

## §4 Design Output Registry

### §4.1 Hardware outputs

| DO-ID | Type | Document / Artefact | Rev | Status | Scope |
|-------|------|---------------------|-----|--------|-------|
| DO-HW-01 | HW Spec | NP-HW-FPC-001 — [FPC](GLOSSARY.md#fpc) Zone Module Specification (20-pin pinout, dual-PD RISK-14 Option B, [PDMS](GLOSSARY.md#pdms) bonding, five-layer keying, gasket, eject lever) | Rev 5 | **Superseded 2026-07-28** — see in-doc note | T1+T2 |
| DO-HW-02 | HW Spec | NP-HW-HUB-001 — Hub [PCB](GLOSSARY.md#pcb) Rev B (Vishay DG2788A [TIA](GLOSSARY.md#tia) gain switch ×5, [NXP](GLOSSARY.md#nxp) PCA9546A I2C mux, GAIN_SEL GPIO sequencing) | Rev 2 | **Superseded 2026-07-28** — needs Rev 3 per SMART-1 | T1+T2 |
| DO-HW-03 | HW Spec | NP-PROC-FPC-001 — FPC Procurement Requirements (LED Vf binning, Hirose FH34S exclusions, BCR421W spec, RA copper) | **Rev 4** *(was cited as Rev 1; the document was at Rev 3 with a stale header — corrected 2026-09-21, GitHub #333)* | Active | T1+T2 |
| DO-HW-04 | HW Spec | NP-TOOL-ZM-001 — Zone Module Tooling Specification (8 features F-01 through F-08, 12-item mould design review checklist, PDMS gasket, eject lever, keying) | Rev 1 | **Superseded 2026-07-28** — replaced by universal hex-tile mould (NP-HEX-ZM-001) | T1+T2 |
| DO-HW-05 | HW Spec | NP-TOOL-ZM-SM-001 — 1064 nm Smart Module Tooling Variant (rigidizer cavity 24×16×3.5 mm, +2.0 mm mechanical key prevents unprotected insertion) | Rev 1 | **Superseded 2026-07-28** — see in-doc note | T1+T2 |
| DO-HW-06 | HW Spec | NP-TOOL-SHELL-001 — Shell Tooling Specification (F-01 zone slot anchor posts ×5, F-02 [accessory port](GLOSSARY.md#accessory-port) anchor posts ×3, F-03 EEG cable routing channel, F-04 temporal wing boss PROVISIONAL) | Rev 3 → **superseded by NP-TOOL-SHELL-002 Rev 1** | **SUPERSEDED 2026-09-25 (GitHub #331, `OI-ART-01`): the design output for shell tooling is now `NP-TOOL-SHELL-002` Rev 1 (DRAFT)**, which carries F-04 as S2-F01 and holds the latch, boss, Hall and lip features as requirements-only pending MECH-1. *Superseded status text:* **PARTIALLY SUPERSEDED 2026-08-18 — reviewed against the file, not inferred.** The ⚠ flag is resolved and **it under-scoped the defect.** **F-01 retired outright** (NP-HEX-ZM-001 §3.4/§4a/§5.1 — no zone slots, no zone identity to colour-code, and sockets moved to the *inner* bowl while F-01 specifies posts on the outer CFRP surface), taking SH-01–SH-05, SH-23, FAI-CV-01–04 and OI-04 with it. **F-03's premise also retired** — not visible from this row's title, which is why the inference-only flag missed it: EEG electrodes now live inside T1-B tiles and NP-DRV-SHELL-002 §5.3 absorbs the EEG harness into the cluster network, so the 8×5 mm channel has no cable to route (§9.1 quotes F-03's own opposite-surfaces rule and calls it unavailable); its <5 µVpp threshold survives as SH2-DRC-16, and this merely aligns the document with `cad/CAD_PARTS_LIST.md`, which already carried EEG-ROUTE-CHANNEL as a RETIRED tombstone. Retired under the current design, not shown impossible — reopening condition is `NP-HW-EEGNET-001` Rev 2 §7.3 (fallback geodesic-net option only; gated on OI-EEGNET-01/-14). **F-02 is architecture-independent but conflicts with NP-TOOL-HUB-001 Rev 1 F-02** on the same hub ports — 50 mm tether vs a safety-derived ≤20 mm maximum (fan-ingestion hazard, FAI-HTOOL-02) — **OI-ART-07** — **closed 2026-09-23: F-02 retired in place (Rev 3), hub port covers owned by NP-TOOL-HUB-001 Rev 3**. **F-04 survives unchanged.** Releasable for F-04 only; re-scope is **OI-ART-01** (blocked on MECH-1) | T1+T2 |
| DO-HW-07 | HW Spec | NP-TOOL-LENS-001 — Lens and Goggle Assembly Tooling (F-01/F-02 sliding rail, F-03/F-04 [N42](GLOSSARY.md#neodymium-magnet) magnet pockets, F-05/F-06 EC driver contacts, P-01 [AgNW](GLOSSARY.md#agnw), P-02 hard coat, P-03 PDMS diffuser, F-07 lens rim guard hooks) | Rev 2 | Active | T1+T2 |

### §4.2 Firmware outputs

| DO-ID | Type | Document / Artefact | Rev | Status | Scope |
|-------|------|---------------------|-----|--------|-------|
| DO-FW-01 | FW Spec | NP-FW-EMMC-001 — eMMC Partition Architecture + OTA Bootloader (9-partition GPT, AES-256-XTS, [Argon2id](GLOSSARY.md#argon2), dual-bank OTA, Ed25519, DFU) | Rev 1 | Active | T1+T2 |
| DO-FW-02 | FW Spec | NP-FW-EMMC-002 — Privacy Remediation Firmware Delta (warranty [TRNG](GLOSSARY.md#trng) token, factory reset, two-layer key, Scratch encryption, EDF+ header, IRLT spec, SHDR accel reclassification) | Rev 1 | Active | T1+T2 |
| DO-FW-03 | FW Spec | NP-FW-HRV-001 — HRV Biofeedback Protocol Firmware (np_hrv_ppg, np_hrv_coherence 256-pt Welch, np_hrv_pacer, np_hrv_tavns_sync RSA slope, np_hrv_eeg_biofeedback, np_hrv_session) | Rev 1 | Active | T1+T2 |
| DO-FW-04 | FW Spec | NP-FW-ZA-001 — Zone Module Bone Conduction Announcement Firmware (RISK-15 Layer 5; LPADC1 ZONE_ID detection; DDS 8 kHz SAI3; 5 parallel slot state machines; SHDR auth log) | Rev 1 | **Superseded 2026-07-28** — detection retired, audio engine reusable, see in-doc note | T1+T2 |
| DO-FW-05 | FW Spec | NP-FW-HD-001 — sLORETA-Guided HD-tDCS Firmware (2447×21 weight matrix, 64-epoch covariance, 4×1 ring selection, ramp state machine, safety MCU SPI, 7 clinical targets) | Rev 1 | Active | T2 |
| DO-FW-06 | FW Spec | NP-FW-CVNS-001 — Cervical VNS Safety Interlock Firmware (STM32G071 TIM6 [ISR](GLOSSARY.md#isr) 5 ms, RPEAK_IN GPIO, baseline cross-validation, 30 s lockout, np_cvns_interlock + np_cvns_stim + np_cvns_session) | Rev 1 | Active | T2 |
| DO-FW-07 | FW Spec | NP-FW-PBM1064-001 — 1064 nm Smart Zone Module Firmware (smart module detection 3.3 kΩ, LPI2C3 400 kHz, CH_A/B/C register map, dose metering, aggregate ceiling 600 mW/cm², T2 combined session) | Rev 1 | **Superseded 2026-07-28** — addressing retired, register map/calibration model reusable, see in-doc note | T1+T2 |
| DO-FW-08 | FW Spec | NP-FW-HUB-001 — Hub Control Program ([FreeRTOS](GLOSSARY.md#freertos) [STM32N657](GLOSSARY.md#stm32n657); module registry, [session runner](GLOSSARY.md#session-runner), session log UHDR/SHDR routing, safety SPI heartbeat; [NPPS](GLOSSARY.md#npps) Ed25519 deserialiser) | Rev 1 | Active | T1+T2 |
| DO-FW-09 | FW Spec | NP-FW-ANON-001 — Research Anonymisation Engine (l-diversity l≥3, DP ε≤1.0, [k-anonymity](GLOSSARY.md#k-anonymity); runs in the app, in memory, since NP-FW-ANON-001 Rev 6, the user, 2026-12-11; on the hub, in the Scratch workspace, until then) | Rev 1 | Active | T1+T2 |
| DO-FW-10 | FW Spec | NP-FMEA-001 — SW-01 Safety MCU Unit-Level FMEA (SW01-M01 through SW01-M08 failure modes, potential harms, response times, mitigations) | Rev 1 | Active | T1+T2 |

### §4.3 Software source outputs

| DO-ID | Type | Document / Artefact | Rev | Status | Scope |
|-------|------|---------------------|-----|--------|-------|
| DO-SW-01 | Source | firmware/bootloader/ — Dual-bank OTA bootloader: np_main.c, np_boot_selector.c, ../platform/src/np_emmc_sdmmc.c (eMMC, [STM32N657](GLOSSARY.md#stm32n657) [SDMMC](GLOSSARY.md#sdmmc)), np_signature.c (Ed25519 self-contained [RFC 8032](GLOSSARY.md#rfc-8032)), np_ota.c (9-step), np_dfu.c (USB DFU 1.1) | — | Active | T1+T2 |
| DO-SW-02 | Source | firmware/hrv_biofeedback/ — HRV biofeedback 6-module static library (np_hrv_ppg, np_hrv_coherence, np_hrv_pacer, np_hrv_tavns_sync, np_hrv_eeg_biofeedback, np_hrv_session) | — | Active | T1+T2 |
| DO-SW-03 | Source | firmware/zone_announce/ — Zone detection + bone-conduction audio (np_zone_detect, np_zone_audio, np_zone_announce; LPADC1, SAI3 [I2S](GLOSSARY.md#i2s), eDMA ping-pong) | — | Active | T1+T2 |
| DO-SW-04 | Source | firmware/sloreta_hdtdcs/ — sLORETA source imaging + HD-tDCS electrode selection and current distribution | — | Active | T2 |
| DO-SW-05 | Source | firmware/cervical_vns/ — Cervical VNS stimulation + cardiac interlock (np_cvns_interlock Pan-Tompkins, np_cvns_stim biphasic, np_cvns_session UHDR/SHDR) | — | Active | T2 |
| DO-SW-06 | Source | firmware/pbm/ — 1064 nm PBM session orchestrator (smart module detect, LPI2C3 driver, duty-cycle ceiling, dose accumulator, T2 combined np_pbm_t2_combined) | — | Active | T1+T2 |
| DO-SW-07 | Source | firmware/hub_control/ — FreeRTOS hub application (SW02-M09..M12: np_hub_module_registry, np_hub_session_runner, np_hub_session_log, np_hub_safety_spi) | — | Active | T1+T2 |
| DO-SW-08 | Source | RETIRED (2026-12-12, NP-DT-001 Rev 16: removed with its tests under NP-FW-ANON-001 OI-ANON-07; the engine runs in the app, in `common/npps-core`, the user, 2026-12-11, NP-FW-ANON-001 §1) — ~~firmware/anon/ — Research anonymisation module (on-device k-anonymity, DP Laplace, Scratch staging, [study descriptor](GLOSSARY.md#study-descriptor) validation, eMMC SANITIZE)~~ | — | Retired | T1+T2 |
| DO-SW-09 | Source | app/ios/ — iOS application ([BLE](GLOSSARY.md#ble) GATT, session display in Connected, Programming and Download, UHDR data, SHDR upload, clinical consent, privacy compliance, consumable tracker, OTA, Watch bridge, AdaptiveAdjustmentsCard) | — | Active | T1+T2 |

### §4.4 Integration, risk, and regulatory outputs

| DO-ID | Type | Document / Artefact | Rev | Status | Scope |
|-------|------|---------------------|-----|--------|-------|
| DO-API-01 | API Spec | NP-API-001 — T2 Clinical Scripting API Specification (multi-patient dashboard, protocol scripting, FHIR export, LSL streaming endpoint) | Rev 1 | Active | T2 |
| DO-FHIR-01 | INT Spec | NP-INT-FHIR-001 — FHIR R4 ImplementationGuide (NP-Patient opaque MRN, NP-Observation EEG/HRV/dose, NP-DiagnosticReport, NP-Procedure; LSL TLS; FHIR validator CI) | Rev 1 | Active | T2 |
| DO-RISK-01 | Risk | **NP-RISK-002 / NP-RISK-003 / NP-RISK-004** — risk file re-baselined 2026-08-11; NP-RISK-002 §3 dispositions all 26 IDs (5 retired, 20 carried, 1 closed-confirmed), NP-RISK-003 holds the hex-tile module, NP-RISK-004 the shell/socket/interconnect/hub. RISK-03 and RISK-20 remain OPEN. *(was NP-RISK-001 — Zone Module Risk Register, superseded)* | Rev 1 | Active | T1+T2 |
| DO-RISK-02 | Risk | NP-RM-001 — ISO 14971 Risk Management Plan (S1–S5/P1–P5 matrix, 9 hazard categories, formal [QMS](GLOSSARY.md#qms) entry of RISK-01..25) | Rev 1 | Active | T1+T2 |
| DO-RISK-03 | Risk | NP-FMEA-001 — SW-01 Safety MCU Unit-Level FMEA (SW01-M01..M08: enable lines, watchdog, charge density, thermal, CVNS interlock, impedance, Ed25519, fault latch) | Rev 1 | Active | T1+T2 |
| DO-REG-01 | Regulatory | NP-REG-PBM1064-001 — RISK-03 Scope Expansion Brief to outside regulatory counsel (12 questions: 1064 nm FDA pathway, aggregate irradiance, T2 combined session, [FTC](GLOSSARY.md#ftc) depth claim) | Rev 1 | Active | T1+T2 |
| DO-REG-02 | Regulatory | NP-REG-CVNS-001 — Cervical VNS 510(k) Pre-Submission Q-Sub (predicate: electroCore gammaCore K163334/K173323; SE argument; 6 Q-Sub questions; Type B meeting Month 20) | Rev 1 | Active | T2 |
| DO-TEST-01 | Test | NP-FAI-ZM-001 — Zone Module FAI Checklist (PDMS adhesion FAI-M01..M03, thermal cycling FAI-TC01..TC06 BLOCKING, accessibility FAI-A09..A15, [IPX4](GLOSSARY.md#ip-code) FAI-IPX-01..04 BLOCKING, lifecycle, system test) | Rev 1 | Active | T1+T2 |
| DO-TEST-02 | Test | NP-COORD-001 — Engineering Coordination Checklist (G1 15 items, G2 14 items, G3 6 items gate structure; G2-10/11/12/14 closed; G3-07/08 software baselined) | Rev 1.8 | Active | T1+T2 |
| DO-TEST-03 | Test | NP-DRV-SHELL-001 — Shell FPC Routing Review (DRC 23-item checklist; EEG cable routing §2.4; DRC-18/22/23 CLOSED; 8×5 mm channel locked routing) | Rev 2 | Active | T1+T2 |
| DO-HFE-01 | HFE Plan | NP-HFE-001 — Human Factors Engineering Plan (IEC 62366-1 / FDA HFE 2016; use specification; CT-01..CT-07 URRA; formative + summative plans) | Rev 1 | Active | T1+T2 |
| DO-HFE-02 | HFE Design | NP-HFE-002 — Accessible Zone-Module Position Identification and Guided Placement (L1 tactile landmark grid; L2 companion-app guided placement; L3 module-type tactile marking; L4 `check_placement` backstop; F tactile placement card; HFE-R-01..15; supersedes RISK-15 Layers 3/4/5) | Rev 1 | DRAFT | T1+T2 |

---

## §5 Traceability Matrix

| DI-ID | Input (brief) | DO-ID(s) | Output (brief) | VE-ID(s) | Status |
|-------|---------------|----------|----------------|----------|--------|
| DI-PERF-01 | 8-ch EEG 500 Hz 24-bit ADS1299 | DO-HW-01, DO-FW-08, DO-SW-07, DO-SW-09 | FPC spec; hub control; iOS app | VE-05 | Partial |
| DI-PERF-02 | 21-ch qEEG (T2) full 10-20 | DO-HW-01, DO-FW-05, DO-SW-04 | FPC spec; HD-tDCS fw; sLORETA source | VE-06 | Open |
| DI-PERF-03 | 660/808nm on hex-tiled T1-A modules (NP-HEX-ZM-001) | DO-HW-01, DO-HW-04, DO-HW-06 | FPC; zone module tooling; shell tooling | VE-07 | Partial |
| DI-PERF-04 | 400 mW/cm² pulsed ≤25% DC | DO-HW-01, DO-FW-07, DO-RISK-01, DO-REG-01 | FPC; 1064 nm fw duty ceiling; risk register; reg opinion | VE-01 | Partial |
| DI-PERF-05 | Real-time J/cm² metering dual-PD | DO-HW-01, DO-FW-07, DO-SW-06 | FPC dual-PD RISK-14; 1064 nm fw dose accumulator; source | VE-01, VE-07 | Partial |
| DI-PERF-06 | 1064 nm smart module ATtiny402 **(on hold since 2026-12-30, see DI-PERF-06 in §3.1)** | DO-HW-01, DO-HW-02, DO-HW-05, DO-FW-07, DO-SW-06 | FPC Rev 5; Hub PCB Rev B TIA switch; mould variant; fw spec | VE-07 | Partial |
| DI-PERF-07 | BES/tACS ≤1 mA 0.5–40 Hz (T1) | DO-FW-08, DO-SW-07, DO-RISK-02 | Hub control session runner; risk plan | VE-05 | Partial |
| DI-PERF-08 | Clinical tACS ≤4 mA 21-ch (T2) | DO-FW-08, DO-SW-07, DO-RISK-02 | Hub control; risk plan | VE-05 | Partial |
| DI-PERF-09 | tDCS 0.1–2 mA ≤3 pairs | DO-FW-08, DO-SW-07, DO-RISK-01 | Hub control; risk register | VE-05 | Partial |
| DI-PERF-10 | Auricular VNS + PPG HRV A1/A2 ref | DO-FW-03, DO-SW-02 | HRV fw spec np_hrv_tavns_sync; source | VE-04 | Traced |
| DI-PERF-11 | Cervical VNS (T2) ≤2 mA ramp | DO-FW-06, DO-SW-05, DO-REG-02 | CVNS fw; source; 510(k) Q-Sub | VE-03 | Partial |
| DI-PERF-12 | TMS focal figure-8 coil (T2) | DO-FW-08, DO-SW-07, DO-HW-07 | Hub control; lens tooling CFRP window | VE-06 | Open |
| DI-PERF-13 | 1170 nm deep PBM laser TEC (T2) | DO-FW-07, DO-SW-06 | 1064+1170 nm T2 combined session | VE-07 | Partial |
| DI-PERF-14 | sLORETA HD-tDCS 7 targets (T2) | DO-FW-05, DO-SW-04 | HD-tDCS fw spec; sLORETA source | VE-06 | Partial |
| DI-PERF-15 | Audio planar + bone conduction | DO-FW-08, DO-SW-07, DO-SW-09 | Hub control; iOS app | VE-05 | Partial |
| DI-PERF-16 | Visual 108 LEDs 0.5–100 Hz EMDR | DO-HW-07, DO-FW-08, DO-SW-07 | Lens tooling; hub control | VE-08 | Partial |
| DI-PERF-17 | Autonomous closed-loop | DO-FW-08, DO-SW-07 | Hub control session runner NPPS Ed25519 | VE-05 | Partial |
| DI-PERF-18 | 4 operating modes <1 ms / <5 s | DO-FW-01, DO-FW-08, DO-SW-01, DO-SW-07 | eMMC spec; hub control; bootloader | VE-02, VE-05 | Partial |
| DI-PERF-19 | UHDR/SHDR [AES-256](GLOSSARY.md#aes) biometric key | DO-FW-01, DO-FW-02, DO-SW-01, ~~DO-SW-08~~ (retired), DO-SW-09 | eMMC spec; priv delta UKMD/WKMD; bootloader; ~~anon~~; iOS | VE-09 | Partial |
| DI-PERF-20 | 8 GB eMMC 9-partition LittleFS | DO-FW-01, DO-SW-01 | eMMC spec Rev 1 §4; bootloader source | VE-02 | Traced |
| DI-PERF-21 | Dual-bank OTA Ed25519 + DFU | DO-FW-01, DO-SW-01 | eMMC spec §8 9-step; bootloader source | VE-02 | Traced |
| DI-PERF-22 | 4-layer EMF + active Helmholtz (L4 deleted 2026-09-23) | DO-HW-06, DO-RISK-01 | Shell tooling palladium fabric; risk register RISK-10 | VE-08 | Partial |
| DI-PERF-23 | Boa dial 50,000-cycle [PTFE](GLOSSARY.md#ptfe) | DO-HW-06, DO-HW-04 | Shell tooling F-03 channel; ZM tooling | VE-08 | Partial |
| DI-PERF-24 | Zone modules field-upgradeable Hirose FH34S | DO-HW-04, DO-HW-05, DO-FW-04, DO-SW-03 | ZM tooling RISK-22 eject lever; zone announce fw | VE-07 | Partial |
| DI-PERF-25 | HRV biofeedback 4 protocols coherence | DO-FW-03, DO-SW-02 | HRV fw spec; source G2-12 CLOSED | VE-04 | Traced |
| DI-SAFE-01 | DC commanded dose 150 mC/cm² per session, safety MCU HW | DO-FW-10, DO-RISK-01, DO-RISK-02, DO-RISK-03 | FMEA SW01-M03; risk register; risk plan | VE-01, VE-10 | Partial |
| DI-SAFE-01a | Pulsed commanded dose 40 µC/cm² per phase, safety MCU HW | DO-FW-10, DO-RISK-01, DO-RISK-02, DO-RISK-03 | FMEA SW01-M03; risk register; risk plan | VE-01, VE-10 | Partial |
| DI-SAFE-02 | SPI heartbeat ≤50 ms watchdog | DO-FW-08, DO-FW-10, DO-SW-07, DO-RISK-03 | Hub safety SPI np_hub_safety_spi; FMEA SW01-M02 | VE-01, VE-10 | Partial |
| DI-SAFE-03 | CVNS cardiac interlock ≤100 ms | DO-FW-06, DO-FW-10, DO-SW-05, DO-RISK-03 | CVNS fw TIM6 ISR; FMEA SW01-M05; source | VE-03, VE-10 | Partial |
| DI-SAFE-04 | Photoparoxysmal Oz ≤200 ms | DO-FW-08, DO-HW-07, DO-SW-07 | Hub control; lens tooling Hall sensor, IR proximity | VE-05, VE-08 | Partial |
| DI-SAFE-05 | IEC 62471 visual MPE 3 HW layers | DO-HW-07, DO-FW-08, DO-RISK-01 | Lens tooling [IR](GLOSSARY.md#ir)+Hall+current; hub control; risk register | VE-08 | Partial |
| DI-SAFE-06 | Ed25519 session signature gate | DO-FW-01, DO-FW-10, DO-SW-01, DO-SW-07 | eMMC spec §8; FMEA SW01-M07; bootloader; hub runner | VE-02, VE-10 | Partial |
| DI-SAFE-07 | tDCS 30 s ramp, enforced by the hub; the safety MCU check is not built (`OI-SIMFW-27` Q6 B) | DO-FW-08, DO-FW-10, DO-SW-07 | Hub control (`np_mod_stim.c`, `np_cmd_limits.h`, `REQ-FWHUB-78` (b)); validator; FMEA SW01-M01 (the enable lines); FMEA-M01-06 (a step in tDCS current, the ramp skipped, shortened or stepped; entered unscored, rating `OI-FMEA-15`); source | VE-05, VE-10 | Partial |
| DI-SAFE-08 | Thermal 62 °C throttle / 65 °C cutoff | DO-FW-08, DO-FW-10, DO-SW-07, DO-RISK-01 | Hub control NTC; FMEA SW01-M04; risk register RISK-07 | VE-05, VE-10 | Partial |
| DI-SAFE-09 | Fault latch + explicit clear required | DO-FW-10, DO-SW-07, DO-SW-09 | FMEA SW01-M08; hub control; iOS confirmation flow | VE-10 | Partial |
| DI-SAFE-10 | TMS EMF gating 5 ms / 50 ms + CFRP | DO-HW-07, DO-FW-08, DO-RISK-01 | Lens tooling CFRP window; hub control; risk register RISK-12 | VE-06 | Open |
| DI-SAFE-11 | IRLT default-off + triple-pulse LED | DO-FW-02, DO-SW-09 | FW priv delta §F regulatory gate flag; the one treatment consent screen (`NP-SW-001` `SWR-TC-01`; the separate IRLT consent screen of the retired iOS app is not carried) | VE-09 | Partial |
| DI-SAFE-12 | 1 kHz AC impedance synchronous | DO-FW-08, DO-FW-10, DO-SW-07 | Hub control; FMEA SW01-M06; source | VE-05, VE-10 | Partial |
| DI-SAFE-13 | Face ≤42 °C under fan/heatsink loss; Path B1 NTC + SR-FAN derate; BN-boss export | DO-FW-08, DO-FW-10 (SW01-M04 ext.), DO-RISK (FMEA-G07-01) | NP-REQ-FANHEALTH-001 §4a Path B1; NP-THERM-CFD-R1-001 (Path A rejected, SR-FAN constants); FMEA-G07-01; THERM-1b bench + verification-grade [CFD](GLOSSARY.md#cfd) pending | VE-05, VE-10 | Open |
| DI-USE-01 | 52–62 cm 1 adult SKU 5-pos bridge | DO-HW-06, DO-HW-04 | Shell tooling; ZM tooling | VE-08 | Partial |
| DI-USE-02 | ≤1 N eject lever Parkinson's target | DO-HW-04, DO-RISK-01 | ZM tooling F-06 eject lever RISK-22; risk register | VE-07 | Partial |
| DI-USE-03 | Amber LED ≥3 m caregiver readable | DO-FW-08, DO-SW-07 | Hub control §4.7 LED driver | VE-05 | Partial |
| DI-USE-04 | Covers tethered anchor posts | DO-HW-06, DO-HW-07 | Shell tooling F-01/F-02 anchor posts; lens tooling F-07 hook | VE-08 | Partial |
| DI-USE-05 | Orientation feature + software placement validation + accessible position ID | DO-HFE-02, ~~DO-HW-04~~, ~~DO-FW-04~~, ~~DO-SW-03~~ | NP-HFE-002 Rev 1 (L1 landmark grid, L2 app guided placement, L3 module-type marking, L4 `check_placement`); superseded outputs struck — the 5-layer keying they implemented is retired. Insertion-time confirmation redirected off bone conduction to the companion app 2026-07-29 (`np_zone_notify`, the separate work item NP-HFE-002 §7.5 constrains); L5 while-worn readback retained behind `np_za_play_worn_cue()` | VE-12 | **Partial** — design output baselined; HFE-R-01..15 evidence pending formative/summative |
| DI-USE-06 | EEG pods 80–120 g ±12 mm travel | DO-HW-06, DO-HW-04 | Shell tooling spring pod seat; ZM tooling | VE-08 | Partial |
| DI-USE-07 | Hydrogel tips snap-off bayonet 30–60 sessions | DO-HW-04, DO-SW-09 | ZM tooling bayonet seat; iOS consumable tracker | VE-07 | Partial |
| DI-REG-01 | IEC 60601-1 general safety | DO-RISK-02, DO-TEST-01, DO-TEST-02 | Risk plan; FAI checklist; coord checklist | VE-11 | Open |
| DI-REG-02 | IEC 60601-2-10 stimulator requirements | DO-RISK-02, DO-REG-02 | Risk plan; CVNS 510(k) Q-Sub | VE-11 | Open |
| DI-REG-03 | IEC 62471 photobiological safety | DO-REG-01, DO-RISK-02 | RISK-03 reg opinion brief; risk plan | VE-01, VE-11 | Partial |
| DI-REG-04 | IEC 62133 battery | DO-RISK-02 | Risk plan hazard category 6 | VE-11 | Open |
| DI-REG-05 | FCC Part 15 RF emissions | DO-HW-06, DO-RISK-02 | Shell tooling antenna separation; risk plan | VE-11 | Open |
| DI-REG-06 | IEC 62304 SW lifecycle Class C/B | DO-FW-10, DO-RISK-03 | FMEA SW-01 unit-level; NP-SW-001 | VE-10, VE-11 | Partial |
| DI-REG-07 | IEC 62366-1 HFE URRA + formative | DO-TEST-02 | Coord checklist G2 HFE items (formative Month 9) | VE-12 | Open |
| DI-REG-08 | ISO 14971 risk management | DO-RISK-01, DO-RISK-02, DO-RISK-03 | Risk register + risk plan + FMEA SW-01 | VE-10 | Traced |
| DI-REG-09 | 21 CFR Part 820 QSR | DO-RISK-02, DO-TEST-02 | Risk plan; coord checklist gate structure | VE-11 | Open |
| DI-REG-10 | FDA cybersecurity OTA Ed25519 | DO-FW-01, DO-SW-01 | eMMC spec §8 signing; bootloader np_signature.c | VE-02 | Partial |
| DI-REG-11 | HIPAA UHDR biometric key | DO-FW-01, DO-FW-02, ~~DO-SW-08~~ (retired), DO-SW-09 | eMMC spec; priv delta UKMD/WKMD; ~~anon fw~~; iOS key mgr | VE-09 | Partial |
| DI-REG-12 | GDPR Art. 13(2)(f) adaptive transparency | DO-FW-08, DO-SW-07, DO-SW-09 | Hub np_adaptation_log.h; hub control; iOS AdaptiveAdjustmentsCard | VE-09 | Traced |
| DI-INT-01 | USB-C PD any-charger compliance | DO-HW-02, DO-FW-08 | Hub PCB Rev B PD negotiation; hub control power mgr | VE-05 | Partial |
| DI-INT-02 | BT 5.3 LE Audio GATT custom service | DO-SW-09 | iOS app BLE GATT session service | VE-05 | Partial |
| DI-INT-03 | FHIR R4 NP T2 Clinical Profile | DO-FHIR-01, DO-API-01 | FHIR IG NP-Patient/Observation/Report; API spec | VE-06 | Partial |
| DI-INT-04 | RETIRED (2026-10-21) — Apple Watch provisional 40 Hz haptic | DO-SW-09 | iOS Watch bridge (deleted) | VE-13 | Retired |
| DI-INT-05 | LSL streaming TLS (T2) | DO-FHIR-01, DO-API-01 | FHIR IG §5 LSL endpoint; API spec §4 | VE-06 | Open |

---

## §6 Verification Evidence Registry

| VE-ID | Evidence Type | Document / Test | Status | Gate |
|-------|---------------|-----------------|--------|------|
| VE-01 | Regulatory opinion | NP-REG-PBM1064-001 Rev 1 — RISK-03 outside counsel opinion letter; 12 questions on irradiance, aggregate IEC 62471, T2 combined 1064+1170 nm, FTC depth claims | Open (external) | G1 close |
| VE-02 | Software PASS | NP-FW-EMMC-001 Rev 1 §8 + firmware/bootloader/ — OTA 9-step sequence, Ed25519 RFC 8032 self-contained, DFU 1.1 [USB](GLOSSARY.md#usb) class, rollback after 3 failed attempts | Complete | — |
| VE-03 | Software PASS | NP-FW-CVNS-001 Rev 1 FAI-CV02 software constants — TIM6 ISR ≤5.1 ms worst-case; cardiac interlock timing PASS on paper analysis; hardware oscilloscope bench pending | Partial (HW bench pending) | G3 |
| VE-04 | Software PASS | NP-FW-HRV-001 Rev 1 — 6-module HRV library PASS; coherence Welch PSD algorithm verified; taVNS RSA slope PASS; G2-12 CLOSED | Complete | — |
| VE-05 | Software PASS | NP-FW-HUB-001 Rev 1 G2-14 PARTIAL — hub control session runner, module registry, session log, safety SPI heartbeat; FAI-HUB-01..03 hardware bench pending | Partial | G2 |
| VE-06 | Software PASS | NP-FW-HD-001 Rev 1 FAI-HD02 — sLORETA electrode mapping software PASS all 6 criteria; FAI-HD01 phantom localisation ≤15 mm and FAI-HD03 [FWHM](GLOSSARY.md#fwhm) ≤25 mm hardware bench pending | Partial (phantom bench pending) | G3 |
| VE-07 | FAI Checklist | NP-FAI-ZM-001 Rev 1 — zone module FAI; PDMS 200-cycle [IEC 60068-2-14](GLOSSARY.md#iec-60068-2-14) thermal cycling BLOCKING (FAI-TC02); IPX4 after 10 swap cycles BLOCKING (FAI-IPX-02); eject lever ≤1 N FAI-A09 pending | Open | G2 |
| VE-08 | Design Review | NP-COORD-001 Rev 1.8 G2 items — shell tooling NP-TOOL-SHELL-001 Rev 1; lens tooling NP-TOOL-LENS-001 Rev 2; G2-11 CLOSED (EEG routing); G2-13 OPEN (lens G2 deliverable) | Partial | G2 |
| VE-09 | Privacy Audit | NP-PRIV-ANALYSIS-002 Rev 1 — iOS app second-pass audit 12 findings all resolved; GDPR Art. 13(2)(f) adaptive trigger enum and disclosure; OI-PA-04 copy sign-off open | Complete (OI-PA-04 process item) | — |
| VE-10 | FMEA | NP-FMEA-001 Rev 1 — SW-01 Safety MCU FMEA SW01-M01..M08 complete; OI-FMEA-01 watchdog GPIO timing hardware bench and OI-FMEA-02 cardiac interlock oscilloscope bench open | Complete (HW bench OI items open) | G3 |
| VE-11 | Standards testing | IEC 60601-1, IEC 60601-2-10, IEC 62471, IEC 62133, FCC Part 15 at accredited laboratory; planned G3 phase Month 10–14 | Open | G3 |
| VE-12 | HFE Testing | NP-HFE-001 Rev 1 (released 2026-07-27) — URRA; formative testing including eject-lever Parkinson's/post-stroke study (n=5) **and the NP-HFE-002 accessible-placement study with blind/low-vision participants (a separate population — NP-HFE-001 OI-HFE-07)**; summative Month 14–18 including NP-HFE-002 HFE-R-13 (blind user completes a standard T1 build unaided) | Open — plans authored, no testing performed | G3 |
| VE-13 | RETIRED (2026-10-21, the Watch app is retired) — Watch App testing | OI-WA-02 — Watch 40 Hz visual flicker brightness characterisation; ≥100 nits at 40 Hz required before phase 4 Watch app development begins | Open | Post-G3 |

---

## §7 Traceability Gaps and Risk

### §7.1 Safety-critical gaps (BLOCKING for G3 closure and 510(k) submission)

| Gap | Affected DIs | Open VE | Action |
|-----|--------------|---------|--------|
| RISK-03 regulatory opinion not received | DI-PERF-04, DI-REG-03 | VE-01 | Outside counsel engagement active; 3–5 weeks ETA from engagement |
| Hardware bench items OI-FMEA-01 (watchdog timing) and OI-FMEA-02 (cardiac interlock oscilloscope) | DI-SAFE-02, DI-SAFE-03 | VE-10 | Blocked until T2 hardware prototype; G3 gate prerequisite |
| Standards lab testing ([IEC 60601](GLOSSARY.md#iec-60601), IEC 62471, FCC Part 15) | DI-REG-01/02/03/04/05/09 | VE-11 | Planned Month 10–14; accredited lab selection target Month 9 |
| sLORETA HD-tDCS phantom bench (FAI-HD01, FAI-HD03, FAI-HD04) | DI-PERF-14, DI-SAFE-03 | VE-06 | Requires T2 prototype; G3-07 hardware gate |
| CVNS cardiac interlock oscilloscope bench (FAI-CV02) | DI-SAFE-03, DI-PERF-11 | VE-03 | Requires oscilloscope + R-peak signal generator bench; G3-08 hardware gate |
| Zone module PDMS thermal cycling and IPX4 FAI (BLOCKING items) | DI-PERF-05, DI-USE-02 | VE-07 | FAI-TC02 and FAI-IPX-02 BLOCKING for production start; supplier engagement required |
| HFE testing — URRA, formative, summative | DI-REG-07 | VE-12 | NP-HFE-001 plan Month 9; formative study Month 10–12; summative Month 14–18 |

### §7.2 Non-blocking gaps (managed, no G1/G2/G3 gate impact)

| Gap | Affected DIs | Notes |
|-----|--------------|-------|
| Apple Watch provisional gated on HOPE Phase 3 | DI-INT-04 | Retired 2026-10-21 with the Watch app; nothing to trace |
| LSL streaming T2 roadmap | DI-INT-05 | No T1 blocker; T2 development roadmap |
| T2 qEEG and TMS | DI-PERF-02, DI-PERF-12 | T2 platform only; not required for T1 launch |
| OI-PA-04 Privacy Lead copy sign-off on AdaptiveAdjustmentsCard | DI-REG-12 | Process gate only; code complete; must not ship without sign-off |
| [BIPA](GLOSSARY.md#bipa) legal opinion (biometric data) | DI-PERF-19, DI-REG-11 | Biometric written-release protection ships to ALL users (universal, 2026-07-10); the legal opinion confirms scope/possession analysis and does NOT gate activation or T1 design |

---

## §8 Summary Statistics

| Metric | Count |
|--------|-------|
| Total design inputs (DIs) | 58 |
| — Safety-Critical (DI-SAFE) | 12 |
| — High priority (DI-PERF + DI-USE + DI-INT) | 30 |
| — Medium priority | 11 |
| — Low / Provisional | 2 |
| — Regulatory (DI-REG) | 12 |
| Total design outputs (DOs) | 35 |
| — Hardware (DO-HW) | 7 |
| — Firmware (DO-FW) | 10 |
| — Software source (DO-SW) | 9 |
| — Integration + risk + regulatory + test (DO-API/FHIR/RISK/REG/TEST) | 9 |
| Total verification evidence (VEs) | 13 |
| — Complete | 4 (VE-02, VE-04, VE-09, VE-10) |
| — Partial (DO exists, VE hardware/lab pending) | 7 (VE-01, VE-03, VE-05, VE-06, VE-07, VE-08, VE-11) |
| — Open (VE not yet started) | 2 (VE-12, VE-13) |
| Traced DI chains | 7 |
| Partial DI chains | 42 |
| Open DI chains | 8 |

---

## §9 DHF Completeness Impact

With NP-DT-001 Rev 1 authored, the [DHF](GLOSSARY.md#dhf) design inputs completeness rating (previously **"Partial"** per NP-DHF-001 §7) is upgraded to **"Good"**.

**DHF completeness progression:**

| Phase | Event | Completeness |
|-------|-------|-------------|
| Pre-NP-DT-001 | DHF Rev 6 design inputs rating | Partial |
| NP-DT-001 Rev 1 issued | 57 DIs documented; DI→DO→VE chains established | Good |
| NP-HFE-001 Rev 1 (Month 9) | URRA complete; VE-12 entered | Good+ |
| Formative HFE testing (Month 10–12) | First VE-12 evidence | Good+ |
| Standards lab testing (G3) | VE-11 results entered | Near-Complete |
| Summative HFE testing + clinical validation (Month 14–18) | VE-12 complete | Complete |

Remaining requirements to reach **"Complete"**:
1. NP-HFE-001 Human Factors Engineering Plan → adds DO and partially completes VE-12
2. HFE formative testing → confirms DI-USE-01 through DI-USE-07 user needs coverage
3. HFE summative testing → fully completes VE-12 and closes DI-REG-07 to Traced
4. IEC 60601/62471/62133/FCC Part 15 accredited lab testing → completes VE-11 and closes all DI-REG-01/02/04/05 to Traced
5. RISK-03 opinion letter → closes VE-01 and traces DI-PERF-04, DI-REG-03

---

## §10 Open Items

| ID | Item | Owner | Target |
|----|------|-------|--------|
| OI-DT-01 | Validate DO-ID list against NP-DHF-001 after each new document release; update DI/DO registry and traceability matrix; mark closed items in revision history | Quality Lead | Rolling |
| OI-DT-02 | Enter VE-11 accredited lab test results when G3 standards testing completes; update all DI-REG-01/02/04/05/09 status to Traced | Quality Lead | G3 (Month 10–14) |
| OI-DT-03 | Author NP-HFE-001 Human Factors Engineering Plan; add as DO entry; update VE-12 status to Partial when plan is complete | Quality Lead | Month 9 |
| OI-DT-04 | Update DI-PERF-04 and DI-REG-03 from Partial to Traced once RISK-03 regulatory opinion letter received from outside counsel | Regulatory Lead | G1 close |
| OI-DT-05 | RETIRED (2026-10-21, the Watch app is retired) — Confirm Apple Watch app DI-INT-04 scope: update from provisional/low to committed/medium if HOPE Phase 3 positive and Watch app moves to committed roadmap | Engineering | Month 12 |
| OI-DT-06 | Enter VE-07 FAI-TC02 (PDMS thermal cycling) and FAI-IPX-02 (IPX4 swap cycles) when PDMS CAT-C supplier qualification complete and 200-cycle test passes | Quality Lead | Pre-production |
| OI-DT-07 | Enter VE-03 hardware bench result (FAI-CV02 oscilloscope) and VE-06 phantom bench results (FAI-HD01/HD03/HD04) once T2 prototype hardware is available | Engineering | G3 hardware bench |
| OI-DT-08 | Update NP-DHF-001 to Rev 7 to reflect NP-DT-001 Rev 1 as active DHF document; update design inputs completeness rating from Partial to Good | Quality Lead | Within 5 business days of NP-DT-001 approval |

---

## §11 Change Control

This document is under QMS change control per NP-QMS-DC-001 Rev 1 §8.3.

**Significant changes** (requiring full Quality Lead review and DHF update):
- Addition of new design inputs (new DI-ID entries)
- Deletion of design inputs (requires documented justification)
- Change in safety classification of any DI-SAFE entry
- Change in scope (T1 vs T2 reclassification)
- Any change that affects a currently Open or Partial safety-critical chain

**Minor changes** (change notification only):
- Status updates (Partial → Traced) when VE evidence is received
- Addition of new DO-IDs for newly authored documents
- [Open item](GLOSSARY.md#open-item) closure with documented evidence
- Typographical corrections

All changes must update the §10 revision history entry.

---

## §12 Revision History

| Rev | Date | Author | Change Summary |
|-----|------|--------|----------------|
| 1 | 2026-06-07 | SmartyPants / PAI | Initial issue — G1 gate deliverable; 57 DIs across PERF/SAFE/USE/REG/INT; 35 DOs covering HW/FW/SW/Risk/Reg/Test; 13 VEs; full DI→DO→VE traceability matrix; §7 gap analysis; §8 statistics; §9 DHF completeness impact upgraded from Partial to Good |
| 2 | 2026-07-22 | Steve Hickman (CEO, interim Quality authority) | **DI-SAFE-13 added** — scalp-facing surface ≤42 °C under single-fault loss of forced convection (fan/heatsink loss): Path B1 scalp-facing NTC at PD2 (SR-FAN-01/02) + natural-convection-safe duty derate (SR-FAN-03) + ambient/duty envelope gate; **base thermal design = BN-boss conductive export to an external heatsink, shielded interior un-ventilated.** Records the THERM-1a first-pass outcome (NP-THERM-CFD-R1-001: DI-SAFE-08 junction throttle proven insufficient to bound the face → Path A rejected). Added to §3.2 registry + §5 DI→DO→VE matrix (status Open — SW01-M04 face-NTC implementation + THERM-1b verification pending); DI total 57 → 58. Traces to NP-REQ-FANHEALTH-001, NP-FMEA-GEOM-001 (FMEA-G07-01), NP-DHF-001 Rev 22. Rev 1 → B. |
| 9 | 2026-11-11 | NeurOne Firmware Engineering | **§3.2 DI-SAFE-01a: a parenthesis that the phase width is the one declared, never clamped (the former 2 s clamp is removed, NP-SW-001 SW01-M03). The limit and its sources are unchanged.** |
| 10 | 2026-12-01 | NeurOne Systems Engineering | **"Mode F" is renamed Invisible Retinal Light Therapy (IRLT) in the text; its identifiers and NPPS tokens follow (`mode_f` → `irlt`, `enable_mode_f` → `enable_irlt`, `NP_MODE_F_*` → `NP_IRLT_*`); the operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 11 | 2026-12-03 | NeurOne Systems Engineering | **DI-SAFE-11: the separate IRLT consent is retired (covered by the one consent to treatment, NP-SW-001 SWR-TC-01); its verification names the one consent screen.** |
| 12 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 13 | 2026-12-08 | NeurOne Systems Engineering | **DO-SW-09: the iOS session display is described by operating mode name (Connected, Programming and Download), where it said Modes 1/2/4 (NP-CONV-001 §6.1).** |
| 14 | 2026-12-12 | NeurOne Software Engineering | **DO-FW-09: the description says the engine runs in the app, in memory, since `NP-FW-ANON-001` Rev 6, and on the hub's Scratch workspace until then (the user, 2026-12-11).** |
| 15 | 2026-12-12 | NeurOne Software Engineering | **§3.2 DI-SAFE-07: the requirement stands and is recorded as not built as stated. The safety MCU has no ramp or slope code; the validator refuses an authored tDCS ramp under 30 s before signing, and the hub refuses one at load and dispatch (NP-FW-HUB-001 REQ-FWHUB-78 (b)) and commands the ramp, on the main processor the row says must not be able to override it. The MCU slope check the principal chose on 2026-11-10 (OI-SIMFW-27 Q6 B) is not built, and whether the ramp-down binds a safety cutoff is OI-FMEA-08. §5: its trace row names the hub and the validator and says no FMEA row analyses a ramp. §4.4 DO-RISK-03: SW01-M01 is the enable lines, not a tDCS ramp.** |
| 16 | 2026-12-12 | NeurOne Software Engineering | **§4.3: DO-SW-08 (firmware/anon/) retired, removed with its tests under NP-FW-ANON-001 OI-ANON-07; DI-PERF-19 and DI-REG-11 no longer trace to it.** |
| 17 | 2026-12-12 | NeurOne Software Engineering | **§5 DI-SAFE-07: the trace's FMEA entry points at FMEA-M01-06 (`NP-FMEA-001` §3.1, unscored, `OI-FMEA-15`), which analyses a step in tDCS current; it said no FMEA row analysed a ramp. No requirement changed.** |
| 18 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 19 | 2026-12-23 | NeurOne Firmware Engineering | **DO-SW-01 names the STM32N657 eMMC driver in place of the deleted i.MX RT1062 one.** |
| 20 | 2026-12-31 | NeurOne Quality | **§3.1 and §5: DI-PERF-06 (1064 nm module) is marked on hold and kept; DI-PERF-13 (1170 nm) notes that a separate applicator carries the laser. No input or limit changed.** |
| 21 | 2027-01-01 | NeurOne Systems Engineering | **§3.2 `DI-SAFE-07`: the opening sentence states enforcement by the safety MCU as required and not built, as the row's own note already said (`OI-FMEA-18`). The requirement is unchanged.** |
| 22 | 2027-01-02 | NeurOne Systems Engineering | **`DI-USE-01`, `DI-USE-02`, `DI-PERF-23`, `DI-PERF-24`: dated notes that the 52 to 62 cm range is unproven (`OI-HFE-09`) and that the new catch does not meet 1 N on paper. `DI-PERF-15`: the retired 40 mm driver size is struck. `DO-FW-08`: the main processor is the STM32N657 (2026-12-22). No input or limit is loosened.** |

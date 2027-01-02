# NP-FMEA-GEOM-001 — Helmet Layer-Stack Hardware FMEA

**Program:** NeurOne chassis / mechanical stack

**Status:** DRAFT — first hardware FMEA for the four-station layer stack. Complements the
**software** FMEA (NP-FMEA-001, SW-01 Safety MCU) and the system risk register
(NP-RISK-002 §3, which dispositions RISK-01…26; hardware entries now live in NP-RISK-003 and NP-RISK-004). Uses the NP-RM-001 §4 severity/probability/acceptability scales.

**Parent:** `docs/np_helmet_geom_001.md` (this closes its §8 **FMEA-RECON** gate)

**Sources:** `docs/np_fmea_001.md` §2 (scales), `docs/np_rm_001.md` §4/§7 (RISK register,
RISK-14/15/20/25), `docs/np_therm_bezel_001.md` (THERM-1 coupling), `CLAUDE.md` §4.2/§4.3.

**Date:** 2026-07-21

---

> **⚠ 2026-12-30: the helmet this document was worked for is replaced** ([decision log](status/completed-decisions.md),
> 2026-12-30): one shell with a light socket frame in place of two bowls, and one flat hexagon, 45 mm across flats, in
> 31 sockets in place of ~80 domed 40 mm ones, as helmet version 2 after people have worn a trial shell. It is
> calculated, not built. Groups G05 (clamps, latches) and G06 (outer bowl) analyse parts the new shell does not have in
> that form. No failure mode is re-scored here: every score and control stands until Quality reviews the new shell.

## 1. Why this document exists (the FMEA-RECON finding)

The parent brief §6 carried **design-stage [MTBF](GLOSSARY.md#mtbf) estimates** with an ad-hoc `$/$$/$$$` cost tag.
Reconciling them against the repo's [FMEA](GLOSSARY.md#fmea) revealed a scope gap, not a numbers mismatch:

- **NP-FMEA-001 covers only [SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) firmware** ([IEC 62304](GLOSSARY.md#iec-62304) Class C). Its §1.2 explicitly excludes
  "hardware-level failure modes outside firmware behaviour (covered in NP-RISK-003 for the hex-tile module and NP-RISK-004 for shell/socket/interconnect/hub; NP-RISK-001 superseded 2026-08-11)."
- **NP-RISK-001** (RISK-01…26) was the system risk register. **Superseded 2026-08-11** by NP-RISK-002 (index + disposition) with NP-RISK-003 / NP-RISK-004; the observation below is what motivated the split. It predates the per-module hex /
  layer-stack redesign and has **no failure-mode-level entries for the L0–L3 mechanical stack**.
- So there is **no hardware FMEA to merge into.** The correct reconciliation is to (a) re-express
  the parent §6 failure modes in the shared NP-RM-001 S×P framework, (b) cross-reference each to the
  existing RISK IDs and software backstops, and (c) hand the quantitative MTBF/L10 numbers to the
  reliability tests that actually produce them (they are not assertable at design stage).

**MTBF vs. FMEA — the honest split.** An FMEA gives *risk* (severity × probability) now; a *number*
(hours, L10 cycles) comes only from reliability testing. This document supplies the S×P risk and
**names the test that will yield each MTBF** (§4 "MTBF source"), replacing the parent's estimates.

Scales (from NP-RM-001 §4 / NP-FMEA-001 §2): S1–S5, P1–P5; **≤4 ACCEPTABLE · 5–9 [ALARP](GLOSSARY.md#alarp) ·
≥10 UNACCEPTABLE**.

---

## 2. Headline: one new, un-interlocked failure mode

**FMEA-G07-01 — outward thermal-path (fan/vent) degradation diverts heat to the scalp while the
junction [NTC](GLOSSARY.md#ntc) still reads safe.** The existing thermal interlock (NP-FMEA-001 FMEA-M04) throttles on
**junction** temperature at 62 °C. THERM-1 (np_therm_bezel_001 §4) established that scalp safety is a
**face-temperature** limit (~44 °C at a 0.6 mm bezel), and that the split between scalp-bound and
outward-bound heat depends on forced convection. If the fan/vents foul, outward resistance rises, a
larger fraction of module heat is forced scalp-ward — and the junction can still sit at or below
62 °C, so **no throttle fires** even as the scalp approaches unsafe temperature. This is a genuine
gap between the two analyses and is the most important output of FMEA-RECON. Mitigation is proposed
in §4 (G07) and raised as **OI-GEOM-FMEA-01**.

---

## 3. Method note

One "module" per layer station, mirroring NP-FMEA-001's module-by-module structure:
G01 L0 optical window · G02 L0 electrode face + cap · G03 L0 gap seal / plugs · G04 L1 socket-layer
structure · G05 L1 clamps/latches + ground bond · G06 L2/L3 outer bowl ([EMF](GLOSSARY.md#emf)+shell) · **G07 thermal
path** (spans L1→L3). The fit system ([Boa](GLOSSARY.md#boa), wings) is already in the risk file (mechanical row, now NP-RISK-004) and is
cross-referenced, not re-derived.

---

## 4. Layer-by-layer failure modes

### G01 — L0 optical window (PDMS / COC)

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G01-01 | [PDMS](GLOSSARY.md#pdms)–PI bond peel under thermal cycling → window delaminates, IP seal + anti-fouling lost | Module fouling; dose-coupling drift (PD-metered); no injury | S2 | P3 | 6 ALARP | **PDMS-QUAL** 200-cycle [IEC 60068-2-14](GLOSSARY.md#iec-60068-2-14) (BLOCKING); PD1/PD2 ratio flags fouling/aging; per-module replaceable | S2 | P1 | 2 | PDMS-QUAL peel-vs-cycles → L10 |
| FMEA-G01-02 | Face scratch/abrasion from cleaning → optical scatter, dose non-uniformity | Mild dose non-uniformity (PD-metered; [PBM](GLOSSARY.md#pbm) already ±15–25 %) | S2 | P3 | 6 ALARP | Hard-coat (COC/PC) or self-healing PDMS; **sacrificial bezel** shields the window (np_therm_bezel §5); PD metering | S2 | P1 | 2 | Taber abrasion → haze vs cycles |

### G02 — L0 electrode face + fouling cap (T1-B / T2)

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G02-01 | Electrode fouled / [hydrogel](GLOSSARY.md#hydrogel) dried (cap not used) → high impedance | On [tES](GLOSSARY.md#tes): uneven current, **skin heating/burn**; on [EEG](GLOSSARY.md#eeg): bad signal | S3 | P3 | 9 ALARP | **Software backstop: NP-FMEA-001 FMEA-M06** pre-session + 1 Hz mid-session impedance, cutoff >5× baseline; tethered hydration caps ([WVTR](GLOSSARY.md#wvtr) <0.5); consumable prompts | S2 | P1 | 2 | Electrode life = consumable spec (30–60 sessions) |
| FMEA-G02-02 | Ag/AgCl chloride depletion / corrosion over life | Half-cell drift → EEG offset, tES current error | S2 | P2 | 4 ACCEPT | Sintered Ag/AgCl; ADS1299 self-cal each session; consumable tip | S2 | P1 | 2 | Accelerated chloride-cycling bench |

### G03 — L0 gap seal / blanking plugs

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G03-01 | Per-socket LSR gasket compression-set / tear → liquid/solid ingress into L1 | Socket corrosion/short (module poll fails closed); local, swappable | S2 | P3 | 6 ALARP | **SEAL-1** ingress test with modules seated/swapped/plugged; LSR compression-set spec; per-socket isolation; module [UID](GLOSSARY.md#uid) health poll fail-closed | S2 | P1 | 2 | SEAL-1 IPX cycling → seal L10 |
| FMEA-G03-02 | Empty socket left unplugged (plug lost/omitted) → ingress + exposed socket contacts | Ingress; user touches socket contacts | ~~S2~~ S3 | P3 | ~~6 ALARP~~ 9 ALARP | Tethered/retained plugs; ~~app inventory poll flags unplugged socket; socket contacts de-energized unless module UID authenticates~~ **Corrected 2026-12-09 ([the principal](GLOSSARY.md#the-principal), `NP-TOOL-SHELL-002` `OI-TSHELL2-10`): two of the three mitigations are not true of the design.** (a) A blanking plug has no UID, so the inventory poll reads a plugged socket and an open one the same, as empty. (b) Lattice tiles are never authenticated (`NP-FW-HUB-001` §3.2), and `VLED` (24 V) is switched per cluster of up to seven sockets (`NP-DRV-SHELL-002` §6), with `VCC_3V3` live whenever the hub is: an empty socket in a powered cluster carries 24 V, 3.3 V and ground on its scalp-facing contacts. **What holds:** the plug is retained while seated (no tether), and a removed plug is stowed in the hard case (`NP-ART-001` A23, A26). **Added 2026-12-09 (the principal, ALARP analysis `NP-RISK-004` §2.4, RISK-SHELL-05): the blanking plug asserts `SEAT#` like a tile, and each cluster's 24 V switch conducts only when every socket position reads `SEAT#` asserted, formed in hardware (`NP-DRV-SHELL-002` REQ-SKT-02); an [IFU](GLOSSARY.md#ifu) warning to fit a plug in every empty socket (`NP-IFU-001` IFU-50). Not built** | S3 | ~~P3~~ P1 | ~~**9 ALARP**~~ **3 ACCEPTABLE, provisional and unverified** (`NP-RM-001` §4.3: S3 × P1; the principal, 2026-12-09). **S3:** the worst credible harm is a DC skin injury on the scalp during a session, from 24 V beside ground on an open socket's contacts, limited only by skin and sweat; unchanged by the control, which acts on probability. **P1:** an open socket is powered only if the hardware gate fails conducting, or a socket reads `SEAT#` asserted with nothing in it; neither rate is measured (UC-271). `VCC_3V3` (3.3 V) stays live on an open socket, inside this residual. **Was 9 ALARP** (S3 × P3, `OI-GEOM-FMEA-04`): an omitted plug was not detected | Plug retention pull-cycle test; `NP-DRV-SHELL-002` SH2-DRC-29 (each socket open, part-seated and lifted mid-session: no `VLED` on the cluster), SH2-DRC-30 (gate circuit and filter) and SH2-DRC-31 (power-up self-test, by fault injection; `NP-DRV-SHELL-002` §6.2); Safety confirms the residual after it passes |

### G04 — L1 socket-layer structure (glass-filled PBT)

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G04-01 | Thermal/load creep → socket misalignment → [10-20](GLOSSARY.md#10-20-system) registration drift | Wrong-site dosing / degraded EEG placement; efficacy, no injury | S2 | P2 | 4 ACCEPT | Low-creep glass-filled [PBT](GLOSSARY.md#pbt); ±12 mm pod travel absorbs drift; **[REG-1](GLOSSARY.md#reg-1)** registration margin verified vs shell [CAD](GLOSSARY.md#cad) | S2 | P1 | 2 | Creep test at 43 °C + load → dim. drift |

### G05 — L1 cluster clamps / latches + ground bond

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G05-01 | Clamp spring/detent fatigue → cluster loosens → module ejection / intermittent contact during use | Module unseats (RISK-001 mechanical: "[zone module](GLOSSARY.md#zone-module) ejection"); session halts on PD/presence loss; no injury | S2 | P2 | 4 ACCEPT | 50k-cycle rating (as Boa); snap-fit detent (RISK-15 keying); module presence poll → fail-closed; 4–12 actuators, not 30–42 | S2 | P1 | 2 | Clamp fatigue cycling → L10 |
| FMEA-G05-02 | BeCu ground-finger fretting/oxidation over clamp cycles → contact R > 50 mΩ | Driven-shield/DRL reference degrades → EEG noise + RF bond loss | S2 | P3 | 6 ALARP | Hard-gold plating (specced); ≤50 mΩ target; [SHDR](GLOSSARY.md#shdr) EMF-attenuation fleet monitoring flags drift | S2 | P1 | 2 | Contact-R vs mate cycles |

### G06 — L2/L3 outer bowl (EMF stack + CFRP shell)

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| FMEA-G06-01 | [CFRP](GLOSSARY.md#cfrp) slot-rim roughness Ra > 1.6 µm → parting-plane RF slot-antenna leakage | RF shielding claim compromised; EEG noise; no injury | S2 | **P?** | **OPEN** | **= RISK-20 (OPEN, BLOCKING for tooling).** Supplier Ra letter + coupon data; conductive elastomer bead + labyrinth lip; SHDR attenuation monitoring | S2 | P1 | 2 | RISK-20 coupon Ra + RF chamber |
| FMEA-G06-02 | Mu-metal liner corrosion/crack at a cutout edge → ELF magnetic shield leak | Reduced ELF shielding | S2 | P2 | 4 ACCEPT | [PETG](GLOSSARY.md#petg) laminate encapsulation + silicone RTV at cutouts (specced); Pd-polyester tarnish-immune (permanent claim); SHDR monitoring | S2 | P1 | 2 | Salt-fog + thermal-cycle on coupon |

### G07 — Thermal path (spans L1→L3) — **new**

| FM-ID | Failure mode | Effect | S | P | Risk | Mitigation | Res S | Res P | Res | MTBF source |
|---|---|---|---|---|---|---|---|---|---|---|
| **FMEA-G07-01** | Fan/vent fouling or fan failure → outward thermal resistance rises → heat diverted scalp-ward → **scalp face > 42 °C while junction NTC ≤ 62 °C (no throttle)** | **Scalp thermal injury** not caught by the junction interlock | **S3** | **P3** | **9 ALARP** | **CLOSURE PATH SELECTED (NP-THERM-CFD-R1-001, 2026-07-22):** THERM-1a first-pass analysis **disproved option (b)** — the 62 °C junction throttle leaves the face ≈ 60 °C (14–21 °C over 42 °C) at the worst fault, and this holds even with the BN-boss conductive export. → **Path B1 committed: scalp-facing NTC co-located with PD2** (option (c)) reads the face directly (NP-REQ-FANHEALTH-001 §4a, SR-FAN-01/02); on face over-temp or forced-convection loss, SW01-M04 derates PBM to the **natural-convection-safe ceiling (SR-FAN-03: halt/trickle, ≈ 4.5 mW/cm² at 43.3 °C ambient)** within T_resp (SR-FAN-04; τ_face tens of min gives wide margin). Option (a) fan-RPM monitoring retained as SR-FAN-05 predictive-maintenance layer + optional Path B2 defense-in-depth. Residual reached once SR-FAN-01/03 implemented + THERM-1b verified. **⚠ CAUSE LIST INCOMPLETE (2026-09-08, `NP-THERM-SINK-001` §11): the fan is not in the tile export path.** The via terminates on the outer bowl ~32 mm out, a median 188 mm from the hub fan, and `SPEC-SINK-03` finds `R_sink` unchanged by fan loss. The mechanism and the hazard are real; the **initiator** is **vault occlusion** (hood, hat, towel, bedding, headrest, pillow under a supine user), which crosses 42 °C at ~90 % coverage at N = 6 on the library floor and which **fan [RPM](GLOSSARY.md#rpm) cannot observe** — so the `SR-FAN-05` predictive layer credited as option (a) does not reach the dominant mechanism. **The Path B1 mitigation is unaffected and still closes this row**: the face NTC reads the effect regardless of cause. Occurrence (P3) should be re-scored against occlusion rather than fan failure, which is likely to raise it. `OI-SINK-04`. | S2 | P1 | 2 | THERM-1a first-pass DONE (NP-THERM-CFD-R1-001); THERM-1b scalp-phantom bench + verification-grade [CFD](GLOSSARY.md#cfd) pending. **Registered as RISK-26 in NP-RISK-001 (Rev C, 2026-07-22, OPEN); SR-FAN-01…06 in NP-SW-001 §6.2 (Rev B).** |

---

## 5. Cross-reference to existing risks & software backstops

| Layer-stack FM | Existing RISK-001 / FMEA-001 tie-in | Relationship |
|---|---|---|
| G01 (optical window) | RISK-14 (PBM dose metering, dual PD) | PD1/PD2 metering is the shared mitigation |
| G02 (electrode/cap) | NP-FMEA-001 **FMEA-M06** (impedance interlock); RISK-001 biological row ([ISO 10993](GLOSSARY.md#iso-10993)) | Software impedance cutoff is the injury backstop |
| G03 (gap seal/plugs) | RISK-15 (module keying); module UID health poll | Fail-closed on socket fault |
| G04 (socket creep) | **REG-1** (10-20 registration) | Registration margin absorbs drift |
| G05 (clamps/bond) | RISK-001 mechanical (ejection); RISK-15; EMF stack | 50k-cycle + presence poll + hard-gold |
| G06 (outer bowl) | **RISK-20** (CFRP Ra, OPEN BLOCKING); RISK-03 (PBM reg) | G06-01 **is** RISK-20 — do not duplicate; track there |
| **G07 (thermal path)** | **NP-FMEA-001 FMEA-M04** (junction NTC); [IEC 60601](GLOSSARY.md#iec-60601) 42 °C | **Gap:** M04 bounds junction, not face — G07 closes it |
| Fit system (Boa/wings) | RISK-001 mechanical (Boa 50k-cycle) | Already covered; not re-derived here |

**Reconciliation verdict:** every parent §6 mechanical failure mode maps to either an existing RISK
ID, a software backstop in NP-FMEA-001, or (G07) a newly identified gap. All residuals are ACCEPTABLE
**except** G06-01 (= RISK-20, OPEN/BLOCKING, tracked in the register) and G07-01 (ALARP until
OI-GEOM-FMEA-01 mitigation lands). No mechanical failure mode reaches UNACCEPTABLE residual.

---

## 6. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| **OI-GEOM-FMEA-01** | Close FMEA-G07-01. **Path selection RESOLVED (NP-THERM-CFD-R1-001):** junction-throttle sufficiency (Path A) disproven → **scalp-facing NTC at PD2 (Path B1) committed** + SR-FAN-03 duty-derate; SR-FAN-01…06 drafted in **NP-REQ-FANHEALTH-001 §4a**. Remaining: implement SR-FAN-01/03/04 in SW01-M04 (OI-FAN-02), verification-grade CFD + THERM-1b (OI-FAN-01/03), accept into NP-SW-001 + NP-RISK-001 (OI-FAN-04). | FW + Thermal | G2 firmware / THERM-1 close |
| OI-GEOM-FMEA-02 | Author L0–L3 hardware failure modes into **NP-RISK-004** (this doc is the feeder; NP-RISK-001 superseded 2026-08-11). **The `RISK-NN` sequence is closed at 26 and append-only (NP-RISK-002 §1), so these take prefixed `RISK-SHELL-nn` IDs, not RISK-2x** — assign under [QMS](GLOSSARY.md#qms) change control. | Quality | Risk-file baseline update |
| OI-GEOM-FMEA-03 | Populate the "MTBF source" column with numbers as each reliability test completes (PDMS-QUAL, SEAL-1, clamp/creep/contact-R benches). | Reliability | Quantitative MTBF claims |
| ~~OI-GEOM-FMEA-04~~ | ~~**Re-rate FMEA-G03-02 on the mitigations that exist**~~ **CLOSED 2026-12-09 (the principal): S3 × P3 = ALARP** (`NP-RM-001` §4.3). Raised the same day from `NP-TOOL-SHELL-002` `OI-TSHELL2-10`, when the residual 2 was found to rest on an inventory poll that cannot see a missing plug and on de-energised contacts the design does not have. The severity is S3 because the worst credible harm is a DC skin injury from 24 V on an open socket's contacts during a session; P3 stands because nothing detects an omitted plug. Rejected: S2 × P3 (ACCEPTABLE), which treats the exposure as minor irritation at worst, and deferring the rating to a bench measurement. **Successor:** the ALARP analysis that `NP-RM-001` §4.4 requires for an ALARP rating is `OI-TSHELL2-10` | Safety | — |
| — | G06-01 tracked as **RISK-20** (already OPEN, BLOCKING) — no new OI. | VP Eng | Tooling release |

## 7. Cross-references

np_helmet_geom_001 §6/§8 · np_therm_bezel_001 (THERM-1) · np_fmea_001 (SW-01; FMEA-M04, M06) ·
np_rm_001 §4/§7 (scales) · risk file: NP-RISK-002 (index) — **RISK-14** in NP-RISK-003, **RISK-20** in NP-RISK-004, **RISK-15 retired** (NP-RISK-002 §3) · CLAUDE.md §4.2/§4.3.

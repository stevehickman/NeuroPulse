# Hex-Tile Module — Risk Register and Problem Analysis

**Project:** NeurOne

**Document:** NP-RISK-003

**Revision:** 6

**Date:** 2027-01-01

**Status:** ACTIVE

**Effective Date:** 2026-08-11

**Author:** NeurOne Quality (interim: Steve Hickman, CEO)

**Approved By:** Steve Hickman, CEO

**References:** [NP-RISK-002](np_risk_002.md) Rev 1 §3 (disposition source); [NP-RM-001](np_rm_001.md) Rev 1 §4 (scales); [NP-HEX-ZM-001](np_hex_zm_001.md) Rev 2 §3, §4a, §6, §7; [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 16 §3–§7, D-3, OI-HEXTILE-01…17 (Rev 26 R-4, D-9, D-10, OI-HEXTILE-30/-31 for RISK-03); [NP-BIB-PBMIRR-001](np_bib_pbmirr_001.md) Rev 1 §3.1; [NP-REG-PBM1064-001](np_reg_pbm1064_001.md) Rev 2 §6A; [NP-TOOL-HEXTILE-001](np_tool_hextile_001.md) Rev 2; [NP-FAI-001](np_fai_001.md) Rev 1 §4–§5; [NP-ART-001](np_art_001.md) Rev 1 §2.1; [NP-OPT-PSF-001](np_opt_psf_001.md) Rev 1; [NP-THERM-BEZEL-001](np_therm_bezel_001.md) Rev 1 §4.5; [ISO 14971:2019](https://www.iso.org/standard/72704.html)

**Related Issues:** GitHub #330

**Gate:** NP-COORD-001 G2 (pre-tooling)

**IEC 62304 Class:** N/A

**Supersedes:** Partially supersedes `NP-RISK-001` Rev 3 — the tile-facing subset, per `NP-RISK-002` §3

**Parent Document:** NP-RISK-002 Rev 1

---

> **⚠ 2026-12-30: this register was scored for the 40 mm domed module, which is replaced** by one rigid flat hexagon,
> 45 mm across flats and 14 mm deep, in 31 sockets ([decision log](status/completed-decisions.md), 2026-12-30; calculated, not
> built). No risk is re-scored here: every score and control stands until Quality reviews it for the new module.

**Artifacts covered:** **A1** hex-tile module shell (one universal 40 mm mould, all types) ·
**A2** hex-tile [FPC](GLOSSARY.md#fpc) and element population ([T1-A](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) base [PBM](GLOSSARY.md#pbm), T1-B [EEG](GLOSSARY.md#eeg)/electrode, T1-C 1064 nm smart,
T2-D 1170 nm laser).

**Not covered:** the socket the tile plugs into (A3) and everything behind it — `NP-RISK-004`. The
boundary is the tile's back-face pad array: the tile owns its pads, the L1 laminate owns the socket.

---

## 1. Problem analysis

### 1.1 The governing change: one part, thirty times

The retired [zone module](GLOSSARY.md#zone-module) was **five large parts, each unique**. The hex tile is **one small part,
repeated ~30 times on a ~80-socket lattice**. Every risk below is a consequence of that trade, and
the trade is not symmetric — it buys enormously on inventory, tooling and mis-insertion, and it
pays on everything that scales with *count of interfaces*.

| Property | Retired zone module | Hex tile | Direction |
|---|---|---|---|
| Distinct moulds | 5 (+1 smart variant) | **1** | strongly better |
| Mis-insertion hazard | keying in 5 layers (RISK-15) | **structurally impossible** — type-agnostic socket | eliminated |
| Perimeter seals per headset | 5 | **~30** | **worse** |
| Emitting-face area per part | 66 × 78 mm | 40 mm hex | worse for baffle/PD packing |
| Dynamic-flex paths | 5 × 3 bend segments | **0** | eliminated |
| Parts to inspect at [FAI](GLOSSARY.md#fai) | 5 unique | 1 design × 30 | better |

Two of those rows are the whole risk story for this artifact. **Seal count went up 6×** and
**emitting-face area went down ~3×** while the same PD1, PD2, baffle, [NTC](GLOSSARY.md#ntc) and gasket groove must all
still fit on it.

### 1.2 The compounding problem: a small face with a fixed furniture list

The retired module's optical furniture — a baffled PD1 with a 1.0 mm aperture and 2.0–3.0 mm height,
a PD2 aperture at the array centre, an NTC, and a continuous 2.5 mm gasket bead — was sized against
a 5,148 mm² face. A 40 mm hex has an area of ~1,039 mm² before the bezel takes its share, and the
bezel's **lateral width**, the share it takes, is undecided (**OI-HEXTILE-01**). The only figure is
2.5 mm, an assumed column input in `NP-HEX-ZM-001` §3.1 that `NP-HW-HEXTILE-001` §3 carries.

> **⚠ Corrected 2026-12-30: ~1,039 mm² is wrong.** A hexagon 40 mm **across flats** has an area of (√3/2) · 40² =
> **1,386 mm²**, as `NP-HEX-ZM-001` §3.1 has it (13.86 cm²). 1,039 mm² is the area of a hexagon 40 mm across its corners.
> The new 45 mm module (decision log, same date) has 1,754 mm². The error made the face look a quarter smaller than it
> is. No score is changed here; whether one should be is for Quality.

The bezel's **height** is decided: 1.0 mm, directed on 2026-08-11 on the strength of
`NP-THERM-BEZEL-001` §4.5. It is the face-to-scalp standoff and does not change the active field.
*(Rev 2: Rev 1 read that 1.0 mm as a competing width, "not yet propagated", and called this "an
unpropagated answer" rather than a hard question. It is the reverse. The height was answered, and
the width was never asked. See `NP-HW-HEXTILE-001` Rev 16.)*

Between a 2.5 mm and a 1.0 mm band the active field differs by **17.9 %** (10.61 vs 12.51 cm²).
The width therefore moves every [irradiance](GLOSSARY.md#irradiance) figure, the emitter count, the baffle's share of the face,
and so the accept criteria of an FAI checklist that cannot yet be written. It is the highest-leverage
[open item](GLOSSARY.md#open-item) on this artifact, and it now needs a derivation: the band has to hold the gasket, the
retention groove and the window edge bead (`NP-TOOL-HEXTILE-001` F-TH-09b, THEX-MDR-08).

### 1.3 Why the seal-count increase is not a linear scaling

[IPX4](GLOSSARY.md#ip-code) for the assembled headset is a **series** property: one leaking seal fails the claim. Going
from 5 seals to ~30 does not multiply the risk by 6 — it multiplies the number of independent
opportunities for a single non-conforming gasket, insertion, or rim finish to fail the whole device.
Meanwhile the *service* exposure multiplies too: `NP-FAI-001` §5's qualification grows from 50 swaps
to ~300.

`NP-HEX-ZM-001` §6 states the requirement — *"a per-tile seam-length budget is required"* — and it
has not been set. That is `RISK-HEX-01`.

### 1.4 What the architecture removed, and why it matters more than what it added

`RISK-11`'s retirement deserves stating plainly, because it is easy to lose in a list of
carried-forward hazards. The retired design's dominant failure mode was **fatigue cracking at a
stiffener edge, catastrophic and immediate, over 1,000 module swap cycles**, on a 20-pin FPC that
every swap actuated through three bend segments. `NP-DRV-SHELL-002` §8.2 makes the module
interconnect's dynamic-flex set **empty**. A whole class of latent, delayed, service-induced failure
is gone — not mitigated, gone.

---

## 2. Risk register

Scales per `NP-RM-001` §4. Status: **MITIGATED** (controls in place, residual acceptable) ·
**OPEN** (no adequate control yet) · **[ALARP](GLOSSARY.md#alarp)** (control selected, verification outstanding).

| ID | Sev | Hazard | Cause | Consequence | Control | Owner | Status |
|---|---|---|---|---|---|---|---|
| **RISK-03** | HIGH | **The PBM irradiance ceilings have no regulatory opinion.** The 400 mW/cm² peak, and since CLAUDE.md Rev 60 the average term Σ Ēᵢ / (200 × [C_A](GLOSSARY.md#c_a)(λᵢ)) ≤ 1, adopted at zero margin to the laser skin reference (`NP-HW-HEXTILE-001` D-10). *(Scope widened Rev 3. Was: "400 mW/cm² peak irradiance has no regulatory opinion".)* | Counsel never commissioned; open since 2026-05-06. Counsel's questions are `NP-REG-PBM1064-001` §6A Q14–Q18. The average term rests on C_A figures that are unverified until `OI-BIBPBM-01` | **Either direction is possible.** **If counsel approves a lower ceiling:** that is a pre-signing constant and an easier hardware spec, because D-10 reverses with no hardware change. **If the adopted reference is too high:** scalp over-exposure. Once the 25 % duty cap is gone (CLAUDE.md Rev 59, `OI-HEXTILE-31`), the average is no longer held to 100 mW/cm². One channel may then average 200 at 660 nm, ≈ 329 at 808 nm and 400 at 1064 nm. *(Rev 1 read "a lower approved ceiling is a business risk, not a hardware one". That held only while the duty cap held the average to 100.)* | **In code today:** the hub's 25 % clamp (`NP_PBM_DUTY_MAX_REG`). It stays until `OI-HEXTILE-31` replaces it with a pre-signing refusal, and that check's C_A constants may not be released before `OI-BIBPBM-01` closes. **Specified, not built:** U3 caps the peak at ≤ 400 (`REQ-TDRV-01`). U4 caps conduction at ≤ 50 % (`REQ-TDRV-02`) and is being redesigned to bound each channel's average (`OI-HEXTILE-30`). The per-tile NTC gives a 62 °C junction throttle, and the scalp limit is 42 °C. **Held by design:** the 400 peak is the only bound keeping 1064 nm below the reference's 1000. It may not be retired while `OI-BIBPBM-03` is open. **Open:** the thermal analyses behind the 42 °C control took the retired duty cap as their input (`OI-RISK3-05`). *(Rev 1: "Hardware sized for the worst case (180 mA / 25 % duty); any lower ceiling makes every spec easier. No hardware action available".)* | CEO / Regulatory Counsel | **OPEN — external** |
| **RISK-04** | HIGH | [PDMS](GLOSSARY.md#pdms)–PI bond delaminates under thermal cycling | 15:1 [CTE](GLOSSARY.md#cte) mismatch (300 vs 18 ppm/°C); plain O₂ plasma gives only 7–12 N/m | Dose metering measures an air gap, not tissue; fouling protection lost; tile replacement | 75 nm [SiO₂](GLOSSARY.md#sio₂) interlayer → 174–860 N/m; per-batch screen FAI-M02/M03; **200-cycle qualification FAI-TC02 [BLOCKING]** | HW EE / Mfg Eng | **ALARP — FAI-TC02 never run** |
| **RISK-06** | HIGH | PD1 sees direct [LED](GLOSSARY.md#led) light → dose metering invalid | No baffle, or baffle too short; edge coupling | Reported J/cm² wrong; window fouling undetected. **This is the primary product differentiator — a wrong measurement makes the claim fraudulent** | Baffle wall (`NP-TOOL-HEXTILE-001` F-TH-04) + RTV perimeter seal + synchronous lock-in detection; first-article opaque-tape test < 1 % of LED-on signal | HW EE / Optical | **MITIGATED — harder on a 40 mm face** |
| **RISK-08** | HIGH | Emitter V_f spread degrades current matching | V_f varies ±50–100 mV within a bin | Overdriven strings run hot; underdriven deliver sub-therapeutic dose; metering unreliable | V_f binning per lot with certificate. **Regressed: `OI-HEXTILE-02` has un-selected the emitters, so there is no part to bin** | HW EE / Procurement | **OPEN — control lost to OI-HEXTILE-02** |
| **RISK-02** | HIGH | Tile power conductors undersized | Stack-up, trace width and copper weight unspecified for a 24 V / 1.04 A tile | Localised heating, copper fatigue, open circuit | 24 V rail (D-6) quarters I²R vs the retired 12 V assumption. **`OI-HEXTILE-12` leaves the stack-up unspecified** | HW EE | **OPEN at the new numbers** |
| **RISK-05** | HIGH | LED string current hogging without per-string regulation | V_f mismatch across parallel strings | [Thermal runaway](GLOSSARY.md#thermal-runaway) on the low-V_f string; sub-dose on the others | Moved on-module by **D-3**; register map and local NTC throttle are `OI-HEXTILE-07` | HW EE | **CARRIED — control not yet specified** |
| **RISK-14** | HIGH | One PD cannot separate LED ageing from window fouling | Both present as reduced measured output | Wrong dose reported, in the direction of over-delivery | Dual PD (PD1 forward, PD2 backscatter); ratio separates the two in firmware. **PD2 aperture position must be re-derived for the 40 mm face** — the retired X=33.0/Y=39.0 mm was a 66 × 78 mm array centre | HW EE | **MITIGATED — geometry re-derivation open** |
| **RISK-16** | **HIGH** *(was LOW)* | IPX4 fails after user field replacement | ~30 co-moulded gaskets in series; no seam-length budget | Water ingress to a tile [PCB](GLOSSARY.md#pcb) or the socket array | Per-tile gasket + groove/primer retention; `NP-FAI-001` FAI-IPX-01…05, **FAI-IPX-02 [BLOCKING]**. **Severity raised here: exposure grew 6× and the budget is unset** | ME | **OPEN — see RISK-HEX-01** |
| **RISK-19** | HIGH | Gasket delaminates from the tile body | Adhesion failure under repeated insertion | Loss of seal → RISK-16 | 0.5 mm undercut retention groove + silicone primer; 50-cycle extraction test | ME | **MITIGATED** |
| **RISK-23** | HIGH | A mandatory moulded feature is omitted before first cut | Cumulative feature complexity on one small part | Tooling modification: $15–40 k and 6–8 weeks per feature | Consolidated mandatory-feature checklist — `NP-TOOL-HEXTILE-001` §2 and its mould design review | ME | **MITIGATED** |
| **RISK-HEX-01** | **HIGH** | No per-tile seam-length budget exists for the ~30-seal IPX4 claim | Requirement stated in `NP-HEX-ZM-001` §6, never set | The IPX4 claim rests on an unbudgeted series of seals | **None yet.** `NP-TOOL-HEXTILE-001` OI-THEX-03 owns it | ME + Quality | **OPEN — new** |
| **RISK-HEX-02** | MEDIUM | Optical furniture does not fit the 40 mm face at the final bezel | Baffle, PD1, PD2 aperture, NTC and gasket groove sized against a 5,148 mm² face; the hex face is ~1,039 mm² before bezel | Either emitter count falls below dose requirement, or the baffle is shortened and RISK-06 returns | Blocked on **OI-HEXTILE-01** (bezel lateral width, underived; 2.5 mm assumed) and **OI-HEXTILE-04** (intra-tile uniformity model) | ME + Optical | **OPEN — new** |
| **RISK-HEX-03** | MEDIUM | T1-B has no emitter count | Electrode pod diameter, and hence depopulated ring count, deferred (`OI-HEXTILE-05`) | PBM coverage at electrode sites is unquantified — the stated reason T1-B keeps PBM at all | `OI-HEXTILE-05`; T1-B layout deferred to a later `NP-HW-HEXTILE-001` revision | HW EE | **OPEN — new** |

---

## 3. Verification map

| Risk | Verified by | Where |
|---|---|---|
| RISK-04 | FAI-M01…M03, FAI-TC01…TC06 | `NP-FAI-001` §4 |
| RISK-16, RISK-HEX-01 | FAI-IPX-01…IPX-05 | `NP-FAI-001` §5 |
| RISK-06 | First-article optical isolation test; `NP-TOOL-HEXTILE-001` THEX-MDR-06 | `NP-TOOL-HEXTILE-001` §4 |
| RISK-19, RISK-23, RISK-HEX-02 | Mould design review, 12 items | `NP-TOOL-HEXTILE-001` §4 |
| RISK-02, RISK-05, RISK-08, RISK-HEX-03 | Blocked — no FAI checklist can be written | `NP-ART-001` §3.2 (`NP-FAI-HEXFPC-001`) |
| RISK-14 | Blocked — PD2 aperture position undefined for the hex face | `NP-ART-001` §3.2 |
| RISK-03 | Counsel's opinion (external, not commissioned); C_A checked against the purchased standards (`OI-BIBPBM-01`); thermal analyses re-run at the D-10 averages (`OI-RISK3-05`) | `NP-REG-PBM1064-001` §6A; `NP-BIB-PBMIRR-001` §6; this document §4 |

---

## 4. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| **OI-RISK3-01** | **Derive the bezel lateral width (OI-HEXTILE-01).** *Re-scoped Rev 2. Was: "propagate the 1.0 mm bezel decision into `NP-HW-HEXTILE-001` §3 … this is not an engineering question".* The directed 1.0 mm is the bezel height (`NP-THERM-BEZEL-001` §1, §4.2), and §3 subtracts a width, so there was nothing to propagate. The width has no derivation in the set, which makes this an engineering question. Until it is answered, the active field area, every irradiance figure, the emitter count and RISK-HEX-02 all sit on a 17.9 % ambiguity (2.5 mm vs 1.0 mm band). | HW EE + ME | **RISK-HEX-02; every tile FAI criterion** |
| **OI-RISK3-02** | Re-derive the PD2 aperture position for the 40 mm hex face. The retired coordinates are the geometric centre of a 66 × 78 mm array and are meaningless here; `NP-TOOL-ZM-001` F-04 marked them POSITION LOCKED, which is exactly the kind of inherited number that survives an architecture change unnoticed. | Optical + ME | RISK-14; mould geometry |
| **OI-RISK3-03** | Set the per-tile seam-length budget (RISK-HEX-01). | ME + Quality | IPX4 claim |
| **OI-RISK3-04** | Re-score RISK-16 formally against the `NP-RM-001` §4 scales. It is carried at HIGH here on the reasoning in §1.3; `NP-RISK-002` OI-RISK2-01 holds the systematic re-scoring, and this one should not wait for it. | Quality | [ISO 14971](GLOSSARY.md#iso-14971) currency |
| **OI-RISK3-05** | **Re-run the thermal analyses at the RISK-03 averages now allowed** (raised Rev 3). `NP-THERM-CFD-001` §4 takes "the firmware duty cap (≤ 25 % pulsed / [CW](GLOSSARY.md#cw) limits)" as its time-averaged input. `NP-THERM-BEZEL-001` cites 100 mW/cm² average at 25 % duty. Since CLAUDE.md Rev 59–60, one channel may average up to 200 at 660 nm, ≈ 329 at 808 nm and 400 at 1064 nm (`NP-HW-HEXTILE-001` D-10). The 42 °C scalp limit and the 62 °C throttle are the controls that hold if the reference proves too high. Their margins have not been re-derived at those inputs. Until they are, the thermal half of RISK-03's control is unverified at the new ceiling. It is not known to fail | Thermal + Safety | RISK-03 verification; `OI-HEXTILE-31` releasing any average above 100 mW/cm² |
| **OI-RISK3-06** | Re-score RISK-03 against the `NP-RM-001` §4 scales. Rev 3 widened its scope and found that its consequence includes scalp over-exposure, not only a business outcome. It is carried at HIGH / OPEN unchanged, and this document does not re-score it (same posture as `OI-RISK3-04`) | Quality | ISO 14971 currency |

---

## 5. Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| 1 | 2026-08-11 | NeurOne Quality | Initial release. Holds the tile-facing subset of the retired `NP-RISK-001` risk file per `NP-RISK-002` §3: RISK-02, -03, -04, -05, -06, -08, -14, -16, -19, -23 carried with their original IDs and meanings, plus three new hazards under prefixed IDs (RISK-HEX-01…03). **Problem analysis (§1) states the governing trade — one part repeated ~30 times instead of five unique parts — and identifies the two rows where it costs**: perimeter seals rise 5 → ~30 for a series IPX4 claim with no seam-length budget, and the emitting face shrinks ~3× while carrying the same optical furniture. **RISK-16 is carried at raised severity** (LOW → HIGH) on that basis. Records that the unpropagated bezel decision (OI-HEXTILE-01, 1.0 vs 2.5 mm, a 14.5 % swing in active area) is the highest-leverage open item on this artifact and is an unpropagated answer rather than an open question. Raises OI-RISK3-01…04. |
| 2 | 2026-09-26 | NeurOne Quality | **§1.2 and `OI-RISK3-01` corrected (GitHub #330). The bezel "conflict" was a height and a width read as one number.** Rev 1 called the 1.0 mm (`NP-THERM-BEZEL-001`) and 2.5 mm (`NP-HW-HEXTILE-001` §3) figures conflicting values of one bezel. It asked for the directed 1.0 mm to be propagated into §3, as *"an unpropagated answer"*. The 1.0 mm is the bezel **height**, the face-to-scalp standoff, and it is settled. §3's 2.5 mm is the in-plane **width** that sets the active field, and **nothing derives it**. The open item is therefore re-scoped from a propagation to a derivation, and the ambiguity it carries is corrected from 14.5 % to **17.9 %** (10.61 vs 12.51 cm²). RISK-HEX-02 is still OPEN with the same blocker, now named correctly. No hazard, severity, control or status changes. |
| 3 | 2026-09-29 | NeurOne Quality | **RISK-03 brought up to CLAUDE.md Rev 59–60 (`NP-HW-HEXTILE-001` Rev 26 D-10; follow-up to GitHub #503).** Its control cell cited "180 mA / 25 % duty", but the duty cap is retired, and its consequence called a lower ceiling "a business risk, not a hardware one". That held only while the cap held the average to 100 mW/cm². The row now names both ceilings, both directions of the consequence, and which controls are in code, specified or held by design. Its Rev 1 wording is kept inline. The verification map names what would verify it. **Raised:** `OI-RISK3-05` (the thermal analyses used the retired cap as input) and `OI-RISK3-06` (re-score). **Not re-scored:** severity and status are unchanged |
| 4 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 5 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 6 | 2027-01-01 | NeurOne Quality | **§1.2: the area of a 40 mm hexagon is corrected from ~1,039 to 1,386 mm². A note at the top: the module it was scored for is replaced (decision log, 2026-12-30). No risk is re-scored.** |

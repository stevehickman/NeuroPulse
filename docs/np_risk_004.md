# Shell, Socket, Interconnect and Hub — Risk Register and Problem Analysis

**Project:** NeurOne

**Document:** NP-RISK-004

**Revision:** 13

**Date:** 2027-01-01

**Status:** ACTIVE

**Effective Date:** 2026-08-16

**Author:** NeurOne Quality (interim: Steve Hickman, CEO)

**Approved By:** Steve Hickman, CEO

**References:** [NP-RISK-002](np_risk_002.md) Rev 1 §3 (disposition source); [NP-RM-001](np_rm_001.md) Rev 1 §4 (scales); [NP-DRV-SHELL-002](np_drv_shell_002.md) Rev 2 §3–§11 (REQ-BR2, REQ-SKT, REQ-EMI, SH2-DRC, OI-SHELL2-01…11); [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 3 §7–§8; [NP-HW-HUB-001](np_hw_hub_001.md) Rev 3 (OI-HUB-C01…C19); [NP-HELMET-GEOM-001](np_helmet_geom_001.md) Rev 1; [NP-TOOL-HUB-001](np_tool_hub_001.md) Rev 1; [NP-FAI-HUB-001](np_fai_hub_001.md) Rev 1 §9; [NP-REQ-FANHEALTH-001](np_req_fanhealth_001.md) Rev 1; [NP-FMEA-GEOM-001](np_fmea_geom_001.md) Rev 1 (FMEA-G07-01); [NP-THERM-CFD-C2-001](np_therm_cfd_c2_001.md) Rev 1 §7; [NP-CONV-001](np_conv_001.md) Rev 2 (OI-CONV-01); [NP-PROC-SUP-001](np_proc_sup_001.docx) Rev 1; [ISO 14971:2019](https://www.iso.org/standard/72704.html)

**Related Issues:** —

**Gate:** NP-COORD-001 G2 (pre-tooling)

**IEC 62304 Class:** N/A (hardware; Class C firmware implications flagged, not specified here)

**Supersedes:** Partially supersedes `NP-RISK-001` Rev 3 — the shell/routing/hub subset, per `NP-RISK-002` §3

**Parent Document:** NP-RISK-002 Rev 1

---

**Artifacts covered:** **A3** socket + 19-contact array · **A4** cluster controller board (18 off) ·
**A5** L1 inner-bowl laminate · **A6** outer bowl (stations L2 + L3) and [EMF](GLOSSARY.md#emf) stack · **A7** cluster clamp plate and
actuator · **A8** hub enclosure · **A9** Hub [PCB](GLOSSARY.md#pcb) Rev C.

> **⚠ 2026-12-30** ([decision log](status/completed-decisions.md), 2026-12-30): the 19 is out of date, because a socket has 20
> contacts, by `P-6` (`NP-HW-HEXTILE-001` §7.2). This register was scored for the two-bowl shell with cluster clamps. The
> new design has one shell with a screwed-in socket frame and a catch on each module; the two bowls are the fallback. It is
> calculated, not built. No risk is re-scored here: every score and control stands until Quality and Safety review it.

---

## 1. Problem analysis

### 1.1 The interconnect stopped being a cable and became a distributed system

The retired design ran five [FPC](GLOSSARY.md#fpc) tails from five modules to one Hub PCB. Every risk it carried was a
*cable* risk: bend radius, chafing, separation from [EEG](GLOSSARY.md#eeg) conductors, connector cycle life.

`NP-DRV-SHELL-002` replaced that with **five physically separated networks (N1–N5) aggregated by 18
cluster controllers**, each an active board with an [STM32G071](GLOSSARY.md#stm32g071), a PCA9548A, a 16:1 PD mux, a shared
switched-gain [TIA](GLOSSARY.md#tia), an 8:1 [NTC](GLOSSARY.md#ntc) mux and a 24 V power gate, laminated into the L1 bowl. The cable risks
went away almost entirely. What replaced them are **system** risks — a computation and an actuator
tier sitting inside the shielded envelope, in a thermally stagnant gap, on the same layer as
microvolt electrode traces.

The two most consequential facts about this change:

1. **Nothing flexes any more.** `NP-DRV-SHELL-002` §8.2: the module interconnect's dynamic-flex set
   is empty. RISK-11 is not mitigated, it is deleted.
2. **Eighteen boards now dissipate continuously.** Emitters are duty-cycled; controllers are not.
   That is a heat source nobody has budgeted, on the *outward* side of L1 — behind
   `NP-THERM-CFD-C2-001` §7's stagnant-air 0.231 m²K/W, which is ~59 % of the entire outward
   resistance and ~4× more resistive than the inward path to the perfused scalp. `NP-DRV-SHELL-002`
   §4.1 claims gap-facing components are "out of the scalp thermal path"; §10.3 and OI-SHELL2-11
   state plainly that this is **not established**.

### 1.2 The EEG separation requirement did not survive, and that is the correct outcome

RISK-21 and RISK-24 both existed to protect a **≥ 15 mm physical separation** between [LED](GLOSSARY.md#led) drive
conductors and EEG signal conductors. In the hex architecture that separation is not achievable at
any geometry: electrodes live *inside* [T1-B](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) tiles on L1, on the same layer as the N1 bus, at
millimetre scale.

`NP-DRV-SHELL-002` §9.1's response is the right shape and worth recording as a pattern — **it kept
the threshold and replaced the mechanism**. The requirement was never really "15 mm"; 15 mm was a
proxy for "< 5 µVpp of artifact in the EEG band with all LEDs at full [PWM](GLOSSARY.md#pwm) load". The threshold is
retained and verified directly by SH2-DRC-16, and four mechanisms replace the distance: broadside
loop-area control (REQ-EMI-06, ≤ 25 mm²), a DRL-driven guard plane on the scalp-facing face,
sense-quiet acquisition windows (REQ-EMI-03), and a **prohibition on spread-spectrum PWM**
(REQ-EMI-04) — which inverts the usual [EMI](GLOSSARY.md#emi) remedy, because dither smears emitter energy across the
acquisition band instead of parking it outside.

A proxy requirement that becomes unsatisfiable is a signal to go back to what it was a proxy *for*.
That is what happened, and RISK-24 closes as **confirmed** rather than mitigated.

### 1.3 The polarity inversion is the most serious open item in this register

`NP-CONV-001` §1.1 required every [active-low](GLOSSARY.md#active-low-signal) signal to end in `#`. Applying that rule mechanically
exposed a disagreement nobody had noticed:

- `NP-DRV-SHELL-002` §6 specifies `SAFE_EN[n]` as **LOW = rail removed = disabled**, so SH2-DRC-13's
  "defaults LOW at reset" is the **safe** state.
- The [safety MCU](GLOSSARY.md#safety-mcu) specifies the opposite for its enable lines: *"Active-LOW open-drain: LOW =
  stimulation enabled"* (`np_safety_config.h:7-8`).

Both are internally coherent and fail-safe **on their own terms**. Together they are inverted.
Anyone implementing `SAFE_EN[n]` to the safety MCU's house convention makes LOW *enable* the cluster
— turning "defaults LOW at power-on reset" from the safe state into **stimulation enabled at
power-on reset**, across the whole cranial lattice.

> **Resolved 2026-09-25 — §2.2 adopted.** The disagreement was two nets joined by an inverting
> buffer that no hardware document specified. It is now specified (`NP-HW-HUB-001` HUB-REQ-C06).
> The re-score is `OI-RISK4-06`. The text below is retained as the finding.

This is `RISK-SHELL-03`. It is a Class C safety-architecture question, it was found by a naming
convention rather than by review, and it is the clearest available argument for `NP-CONV-001` §8's
rule that interface agreement is verified by mechanical diff and never by reading.

### 1.4 Two hazards created by their own mitigations

The hub enclosure carries a pattern worth naming because it recurs: **a control that introduces the
hazard class it was not designed for.**

- Tethered port covers exist for loss prevention (CLAUDE.md §2.3). A tether is a captive object; the
  hub also contains a rotating fan. `RISK-HUB-01`.
- A tool-free fan door exists so users can act on the SR-FAN-05 predictive-maintenance alert —
  without it the alert is useless. A service door is an access path to a rotating blade.
  `RISK-HUB-02`.

Both are bounded by geometry (≤ 20 mm tether that cannot reach the intake; ≤ 6 mm louvres against
the [IEC 60601-1](GLOSSARY.md#iec-60601-1) test finger) and both are `[BLOCKING]` [FAI](GLOSSARY.md#fai) items. Neither was in the retired risk
file, because the hub had no risk entries at all.

---

## 2. Risk register

| ID | Sev | Hazard | Cause | Consequence | Control | Owner | Status |
|---|---|---|---|---|---|---|---|
| **RISK-SHELL-03** | **HIGH** *(re-scored 2026-09-25 from CRITICAL, §2.3; target MEDIUM once HUB-REQ-C07 is verified)* | `SAFE_EN[n]` polarity inverted between the interconnect spec and the safety MCU | `NP-DRV-SHELL-002` §6 declares active-high; `np_safety_config.h:7-8` declares active-low-enables | Implementing to the [MCU](GLOSSARY.md#mcu) convention makes power-on reset **enable** cranial stimulation across the lattice | **Polarity resolved 2026-09-25 (§2.2 adopted):** the MCU pin `PBM_CRANIAL_EN#` is inverted to an active-high `PBM_CRANIAL_PERMIT`, which ANDs with an active-high `SAFE_EN[n]`. Pull-downs hold both disabled when undriven, and the pull-up and buffer share one rail (`NP-HW-HUB-001` **HUB-REQ-C06**). **The residual single fault is detected and cut (2026-09-25, OI-RISK4-06):** the safety MCU reads back `PBM_CRANIAL_PERMIT` and drives an independent Class C vault-feed cut, `VAULT_FEED_EN` (**HUB-REQ-C07**). *Previously: none; `OI-CONV-01`. `OI-HUB-C07` closed 2026-08-16 and the basis changed, see §2.1* | Safety + EE Lead | **OPEN — re-scored HIGH 2026-09-25 (§2.3). Closes on verification of HUB-REQ-C06/-C07 (`NP-HW-HUB-001` OI-HUB-C22, OI-HUB-C23, bench fault injection)** |
| **RISK-26** | HIGH | Fan/heatsink airflow loss → scalp face > 42 °C while junction NTC ≤ 62 °C | Junction throttle at 62 °C leaves the scalp-facing face 14–21 °C over the [IEC 60601](GLOSSARY.md#iec-60601) applied-part limit at the worst fault | Thermal injury to the scalp with no sensor reading out of range — sensor nominal while hazard grows (FMEA-G07-01) | Path B1: scalp-facing NTC co-located with PD2 + SW01-M04 duty derate; SR-FAN-05 predictive alert; FAI-HUB-25/26 verify the telemetry. Constants provisional pending verification-grade [CFD](GLOSSARY.md#cfd) + THERM-1b | Thermal + FW | **[ALARP](GLOSSARY.md#alarp) — path selected** |
| **RISK-SHELL-02** | HIGH | 18 cluster controllers dissipate continuously behind the dominant outward thermal resistance | Rev 2 made the carrier active; emitters [duty-cycle](GLOSSARY.md#duty-cycle), controllers do not | Unbudgeted heat inside the inter-bowl gap; §4.1's "out of the scalp thermal path" claim unestablished; interacts with RISK-26 on the same budget | **None yet.** `OI-SHELL2-11`: needs a per-controller dissipation budget and a CFD case with the source on the gap-facing side of L1 | Thermal + EE Lead | **OPEN — new** |
| **RISK-SHELL-05** | **S3 × P3 = ALARP** (`NP-RM-001` §4.3); **provisional residual S3 × P1 = ACCEPTABLE, unverified** (§2.4) | An open hex socket powered during a session | Blanking plug lost or not fitted (`NP-FMEA-GEOM-001` FMEA-G03-02); `VLED` was switched per cluster with no presence term, and a plug has no [UID](GLOSSARY.md#uid), so nothing detected the open socket | 24 V beside ground on scalp-facing spring pins at 2.00 mm pitch, limited only by skin and sweat: a DC skin injury on the scalp | **REQ-SKT-02** (`NP-DRV-SHELL-002` §6.1): the blanking plug asserts `SEAT#` like a tile, and each cluster's 24 V switch conducts only when every socket position reads `SEAT#` asserted, formed in hardware; plus `NP-IFU-001` IFU-50. **Built as (2026-12-09, `NP-DRV-SHELL-002` §6.2):** an 8-input NOR into a 3-input AND (REQ-SKT-03), an open edge cut with no added delay (REQ-SKT-04), and a power-up self-test after which the hub withholds `SAFE_EN[n]` from a cluster that fails (REQ-SKT-05) | EE + Safety | **ALARP — control selected 2026-12-09 ([the principal](GLOSSARY.md#the-principal)), not built** |
| **RISK-SHELL-01** | HIGH | A partially-seated tile answers [I2C](GLOSSARY.md#i2c) and returns a plausible but wrong dose | Contacts mate progressively; `PD1_K` at elevated resistance still reads | Silent dose under-read — a wrong number, not a missing one. Worse than a detected fault | `SEAT#` asserts only when every other contact is home (`NP-DRV-SHELL-002` §5.1.3a); verified by SH2-DRC-10b partial-insertion sweep | EE + FW | **MITIGATED — unverified** |
| **RISK-20** | HIGH | [CFRP](GLOSSARY.md#cfrp) rim Ra ≤ 1.6 µm may require secondary operations | Moulded CFRP surface finish unconfirmed by any tooling manufacturer in writing | Gasket seat non-conforming → RISK-16; or unbudgeted secondary machining across ~80 rims | Written confirmation required from tooling manufacturer before G2 (`NP-PROC-SUP-001` SUP-M-07, SUP-B-01, both BLOCKING) | ME / Procurement | **OPEN — never mitigated** |
| **RISK-22** | MEDIUM | Cluster clamp force exceeds one-handed capability for users with reduced grip or tremor | 34.2–57.0 N plate load on a 6-tile plate; retired per-module lever (≤ 1 N at the tip) is gone | Users with Parkinson's H&Y II–III cannot service their own device — an accessibility failure in a device sold for neurological conditions | Over-centre lever-throw actuator with per-module spring plungers (`NP-HEX-ZM-001` §5.4a). **Unverified**: `OI-SHELL2-03(b)`, SH2-DRC-10, [HFE](GLOSSARY.md#hfe) formative | ME + HFE | **OPEN — mechanism changed, unverified** |
| **RISK-13** | MEDIUM | LED PWM contaminates the EEG band | Drive switching energy couples into microvolt traces on the same layer | [Neurofeedback](GLOSSARY.md#neurofeedback) and closed-loop adaptation act on artifact | REQ-EMI-03 sense-quiet windows; **REQ-EMI-04 prohibits spread-spectrum/dither**; REQ-EMI-06 loop area ≤ 25 mm²; [DRL](GLOSSARY.md#drl) guard plane. Verified SH2-DRC-16 at **< 5 µVpp** | EE + FW | **MITIGATED — unverified** |
| **RISK-21** | HIGH | EEG signal integrity against LED drive, with no physical separation available | Electrodes are inside tiles on L1, millimetres from the N1 bus | As RISK-13 | Same control set. The ≥ 15 mm separation requirement is **withdrawn** — see §1.2 and RISK-24 | EE | **MITIGATED — mechanism replaced** |
| **RISK-12** | MEDIUM | Blind-mate alignment not held across a cluster | ±0.4 mm lateral tolerance must hold for up to 6 tiles simultaneously, not one | Contact mis-mate; intermittent dose or EEG channel | REQ-SKT-01 two staggered rows; SH2-DRC-05a [CAD](GLOSSARY.md#cad) verification across a full cluster | ME + EE | **CARRIED — unverified** |
| **RISK-18** | HIGH | Presence-detect false negative blocks a session | `SEAT#` debounce; hazard shape inherited from ZONE_ID | Availability failure — user cannot start a session with functional hardware | `OI-HEXTILE-08` holds the debounce requirement, re-scoped from ZONE_ID | FW | **CARRIED** |
| **RISK-17** | MEDIUM | Interconnect design not coordinated with shell tooling before first cut | The coordination hazard survives the loss of the FPC it was written about | Shell retool: one-way decision, $15–40 k and 6–8 weeks per feature | `NP-DRV-SHELL-002` requirements + 33-item DRC; `NP-REV-SHELL-001` is the review record that gates first cut | ME + EE | **MITIGATED** |
| **RISK-10** | MEDIUM | Flex fabricator defaults to ED copper unless RA is specified | Fab default; RA must be an explicit drawing note | Reduced flex fatigue life on the cluster tails and L1 rigid-flex | RA per IPC-4204/11 Type I as a fab note + lot certificate (carried from `NP-PROC-FPC-001`) | HW EE | **MITIGATED** |
| **RISK-HUB-01** | MEDIUM | Tethered port cover reaches the fan intake | A mitigation (loss-prevention tether) creates a captive object near a rotating blade | Foreign object drawn into the fan; fan damage or debris | Tether ≤ 20 mm free length, anchor position chosen so the reachable envelope excludes the intake; **FAI-HUB-23 [BLOCKING]**; `OI-HTOOL-05` 3D sweep | ME | **MITIGATED — unverified** |
| **RISK-HUB-02** | MEDIUM | Finger contact with the fan blade through the open service door | A mitigation (tool-free access for SR-FAN-05) creates an access path | Laceration | Louvre slot ≤ 6.0 mm against the IEC 60601-1 Fig. 6 test finger; **FAI-HUB-24 [BLOCKING]** | ME / Safety | **MITIGATED — unverified** |
| **RISK-HUB-03** | LOW | [Boa](GLOSSARY.md#boa) lace fatigue at a bend inside the hub housing | Hub segment continues the shell's lace channel through a new set of turns | Lace fracture in the one segment that is **not** field-replaceable with the in-box spare and hook tool | ≥ 12 × lace OD at every hub turn; **FAI-HUB-11 is [GATED] on `OI-HTOOL-02`** — the OD is not on file; FAI-HUB-21 50,000-cycle test | ME | **OPEN — criterion not derivable** |
| **RISK-HUB-04** | **not rated** *(Risk to assign severity and probability, `NP-RM-001` §8.2; added 2026-11-23 on the principal's ruling, `OI-PRIV-24` Q3)* | Stimulation restarted by a [Bluetooth](GLOSSARY.md#bluetooth) central the wearer did not authorise | The hub's pause write carried resume (0x02) on a link with no encryption, and took it from any paired-or-not central in radio range, from any paused state, a photoparoxysmal-detector halt included (NP-PRIV-ANALYSIS-004 H4); a central that pairs by Just Works still gets an encrypted link | Stimulation the wearer paused restarts without their decision; after a detector halt, photic stimulation restarts after a detected discharge (the detector is not armed today, and photic driving at 3–30 Hz is refused outright, `REQ-FWHUB-65`) | `REQ-FWHUB-81` (e): pause and resume refused ([ATT](GLOSSARY.md#att) 0x0F) on a link that is not encrypted, whatever holds the session; a resume is a full start-up through every interlock, and the safety MCU grants each line again (`SWR-SS-05`). A hold the detector made is never resumed: only a stop ends it (`REQ-FWHUB-67`, `REQ-FWHUB-69`; the principal, 2026-11-23, `OI-PRIV-24` Q2). **Residual:** an unauthenticated (Just Works) pairing can resume a person's own pause or panic (`OI-SIMFW-72`) | FW + Safety | **MITIGATED in part — residual open** (`OI-SIMFW-72`) |
| **RISK-HUB-05** | **not rated** *(Risk to assign severity and probability, `NP-RM-001` §8.2; added 2026-11-29 on the principal's instruction, `OI-PRIV-31` (NP-PRIV-ANALYSIS-004))* | An older signed protocol uploaded again in place of the one the wearer loaded | The signed header carries no nonce or counter, `compiled_at_unix` is never checked (the hub has no [RTC](GLOSSARY.md#rtc) backup), and the hub keeps no record of descriptors it has accepted, so a copy of a protocol once signed for this helmet passes every check when sent again (NP-PRIV-ANALYSIS-004 M4). Sending it needs a bonded, encrypted Bluetooth link to the upload stream (0x0008, `REQ-FWHUB-80`) or physical [USB-C](GLOSSARY.md#usb-c) access, and [USB-C CDC](GLOSSARY.md#usb-cdc) carries the descriptor unencrypted (CLAUDE.md §23, `OI-SIMFW-62`) | The helmet holds and runs a protocol the wearer did not choose now: an earlier one they or a clinician loaded, within its signed limits. Once the autonomous re-run path exists, the helmet repeats it with no phone present (the principal, 2026-11-23: repeat runs are not gated). A second [UHDR](GLOSSARY.md#uhdr) session record is written under the same session [UUID](GLOSSARY.md#uuid) | What a replay can run is bounded: the [Ed25519](GLOSSARY.md#ed25519) signature, checked by the hub and again by the safety MCU (CLAUDE.md §4.2); every hub limit, the tier, the hardware version, the socket layout and the photic zone at load; the device-serial guard, which refuses a copy signed for another helmet and fails closed when this helmet's serial is unreadable or all zero (`REQ-FWHUB-90`). **Built 2026-11-29 (`REQ-FWHUB-97`, `NP-FW-HUB-001` §4.2; option A, the principal, 2026-11-23, built ahead of `OI-SIMFW-62` on the principal's instruction of 2026-11-29):** a one-time hub challenge per upload, read from the hub on the link and carried in the signed header, used up when the hub takes the blob whatever follows, refuses a re-sent copy with `NP_HUB_ERR_CHALLENGE`; it gates uploads only, never a repeat run. A USB-C CDC upload cannot read a challenge and is refused. **Residual:** none from a captured copy; a protocol freshly signed for the current challenge is accepted, as a reload by the wearer must be | FW + SW + Safety | **OPEN — control built, not yet rated** (`OI-PRIV-31`, closed 2026-12-02 with the control built and tested): Risk to rate and re-assess the residual (`NP-RM-001` §8.2), which this entry now tracks |
| **RISK-SHELL-04** | MEDIUM | Hub enclosure has no environmental rating | No [NeurOne](GLOSSARY.md#neurone) document sets one; CLAUDE.md's [IPX4](GLOSSARY.md#ip-code) scope is the module connector | Ingress path into the hub, which holds the antennas, the PDN and the fan | **None.** `OI-HTOOL-03`; FAI-HUB-16 is `[GATED]` on it | ME + Quality | **OPEN — new** |

### 2.1 RISK-SHELL-03 — basis changed by the OI-HUB-C07 decision, score deliberately not re-assessed

**OI-HUB-C07 / OI-HEXTILE-13 closed on 2026-08-16** (`NP-HW-HUB-001` Rev 4 §7.2.1;
`NP-HW-HEXTILE-001` Rev 5 §8.4.1; `NP-DRV-SHELL-002` Rev 3 §6). The cranial [PBM](GLOSSARY.md#pbm) safety enable is one
Class C broadcast bit; the 18 per-cluster `SAFE_EN[n]` gates are retained as **[IEC 62304](GLOSSARY.md#iec-62304) Class B**
availability gates in series with it.

**What changes for this entry.** The conflicted line is no longer a Class C stimulation enable. The
consequence column's *"power-on reset enables cranial stimulation across the lattice"* was written
when `SAFE_EN[n]` was the safety cut; under the decision, a `SAFE_EN[n]` that comes up enabled at
reset energises a cluster rail **behind** a Class C line that is separately de-asserted.

**What does not change.** The item stays **OPEN** and stays owned by Safety + EE Lead under
**OI-RISK4-01**. Two reasons: a Class B gate defaulting to *enabled* still energises a rail, and the
whole safety argument for that being tolerable rests on the series Class C line — whose own reset
polarity is the same unresolved convention question (`OI-CONV-01`, `OI-FMEA-01`). Resolving the
convention is still the fix; the decision narrows what is downstream of it, it does not supply it.

**The severity is NOT re-scored here, deliberately.** Re-scoring is hazard analysis, not editorial
correction — the precedent set by `NP-FMEA-001` Rev 4, which froze §3.4's scores and marked them
not-to-be-relied-on rather than silently updating them. **Treat CRITICAL as the standing score until
OI-RISK4-01 re-assesses it** *(that duty moved to `OI-RISK4-06` when OI-RISK4-01 closed on 2026-09-25)*, and do not read this note as a downgrade.

**One new input for that re-assessment: `HUB-REQ-C05`** (`NP-HW-HUB-001` §7.2.2) requires the Class B
gate to be commanded from a tier above the cluster controller that carries it. Reset polarity and
commanding authority are the same question asked twice, and should be assessed together.

### 2.2 RISK-SHELL-03 — resolution ADOPTED 2026-09-25 (GitHub #437); score re-assessed separately in §2.3

**Status: ADOPTED 2026-09-25 by the principal (Steve Hickman, CEO; interim Quality authority and
approver of this register).** It was proposed earlier the same day under `OI-RISK4-01`, and that
item and `OI-CONV-01` are now closed. The adoption changes no firmware line and renames no firmware
identifier. It **re-scores nothing**: the re-score is a separate hazard-analysis act, `OI-RISK4-06`.
What adoption carried out is listed at the end of this subsection. The analysis below is kept as
it was proposed.

**The finding is that the two "conventions" describe two different nets.** An inverter joins them,
and no hardware document specifies that inverter. It appears in exactly one place in the tree, a
Class C source comment: `np_gpio_mgr.c:5-7` says *"All lines are active-LOW open-drain with external
pull-ups to Vcc. Asserting a [GPIO](GLOSSARY.md#gpio) LOW enables the downstream stimulation driver **via an inverting
buffer**."* Read that way, the firmware and `NP-DRV-SHELL-002` §6 do not disagree:

| Node | Name under `NP-CONV-001` §1.1 | Active level | Undriven state held by | Specified in |
|---|---|---|---|---|
| Safety-MCU pin | `PBM_CRANIAL_EN#` | LOW | external **pull-up** → HIGH → disabled | `np_safety_config.h:7-8`, `np_safety_hal.h` (`np_hal_gpio_write_pin`) |
| Inverting-buffer output | `PBM_CRANIAL_PERMIT` *(proposed)* | HIGH | buffer output LOW, plus a receiver-side **pull-down** *(proposed)* | **Nowhere.** Firmware comment only (`np_gpio_mgr.c:5-7`) |
| Per-cluster Class B gate | `SAFE_EN[n]` | HIGH | **pull-down** → LOW → disabled | `NP-DRV-SHELL-002` §6 |

Each cluster's 24 V load switch conducts only when `PBM_CRANIAL_PERMIT` **AND** `SAFE_EN[n]` are both
HIGH. Both nets are active-high downstream of the inverter. So `SAFE_EN[n]` needs **no rename**, and
SH2-DRC-13's *"defaults LOW at reset"* is the safe state, as `NP-DRV-SHELL-002` §6 says.

**The tree already mixes the two nodes under one name.** `NP-FMEA-001` **OI-FMEA-01** sets its pass
criterion as *"GPIO cutoff latency from [IWDG](GLOSSARY.md#iwdg) reset to all stimulation GPIO **LOW**"*. At the MCU pin
LOW means *enabled* (`np_safety_config.h:7-8`), so the criterion is correct only at the
buffer-output node. That is the defect `OI-CONV-01` names, found in a third document.

**What adopting the proposal would require.** Each item answers `NP-CONV-001` §7.1's two
questions: what fails if it is not met, and where that is traceable.

1. **Specify the inverting buffer in hardware** (`NP-HW-HUB-001` §3.1/§7.2, and the Hub PCB Rev C
   schematic). *Fails:* suppose a board is built to `NP-DRV-SHELL-002` §6 without the buffer and
   runs the firmware as written. The lattice is then enabled whenever the pin is pulled up, which is
   the disabled state. *Traced:* this subsection's table and `np_gpio_mgr.c:5-7`.
2. **Power the `PBM_CRANIAL_EN#` pull-up and the buffer from the same rail.** *Fails:* suppose the
   pull-up rail is lost while the buffer stays powered. The buffer input then falls LOW and its
   output goes HIGH, so one fault reaches *enabled*. On a shared rail, the same fault de-powers the
   buffer instead. *Traced:* IEC 60601-1 single-fault condition. The pull-up *value* is already
   `NP-SW-CI-001` **OI-SWCI-27**. This item adds its *supply domain* to that review.
3. **Put a pull-down at every receiver of an active-high enable** (`PBM_CRANIAL_PERMIT` and
   `SAFE_EN[n]`). *Fails:* an open connector or an unpowered driver would otherwise leave the gate
   input floating. *Traced:* `NP-DRV-SHELL-002` §6 already relies on this pull-down for
   `SAFE_EN[n]` (*"this one relies on a pull-down and a de-energized gate"*) but specifies no value
   or placement.
4. **Split the name at the inverter.** The MCU pin stays `PBM_CRANIAL_EN#`, and no firmware
   identifier is renamed, so `NP-CONV-001` §3's Class C boundary holds. Hardware documents call the
   buffer output `PBM_CRANIAL_PERMIT`.
   **The two names must differ in their stem, not just in the `#`.** A one-character difference
   is the defect `NP-CONV-001` §1.3 retired `_n` for: it vanishes in a plain-text diff and in
   many fonts. It has already happened to this line. Until its Rev 10, `NP-FW-HUB-001`'s
   References cited `NP-HW-HUB-001` §7.2's active-low cranial line as `PBM_CRANIAL_EN`, with the
   `#` dropped.
   *PERMIT* was chosen for three reasons. It occurs nowhere else in the tree, and *[ARM](GLOSSARY.md#arm)* (the
   obvious alternative) collides with the processor architecture. It also states the net's role:
   the Class C tier *permits* the lattice, while the Class B `SAFE_EN[n]` *enables* each cluster,
   and a cluster runs only with both. `NP-HW-HUB-001` §3.1's diagram, which today shows
   `PBM_CRANIAL_EN#` gating the LED drive stage directly, is redrawn with the buffer.
   **OI-FMEA-01's pass criterion is restated against a named node.** As written, it passes on the
   unsafe pin level.

**What the proposal does NOT settle.** Carry these into the re-assessment:

- **Residual single fault.** An open pull-up, or a pin shorted to GND, with the buffer powered,
  reaches *enabled* on `PBM_CRANIAL_PERMIT`. This is the pin-level form of `NP-HW-HUB-001`
  **OI-HUB-C21**: one bit at Hamming distance 1 from enabled. **The safety MCU does not read its
  enable pins back today.** The primitive exists (`np_hal_pin_read()`, `np_hal_internal.h`), but
  its only caller is the [SPI](GLOSSARY.md#spi) NSS watch in `np_hal_spi.c`. Nothing detects a pin stuck LOW against a
  commanded HIGH. **Decide whether a read-back is a required control before re-scoring.**
- **Commanding authority.** `HUB-REQ-C05` (who commands `SAFE_EN[n]`) is unchanged. The polarity
  becomes answerable, but commanding authority stays open under `NP-FW-HUB-001` `OI-FWHUB-11`
  (GitHub #384).
- **`np_safety_config.h:8`'s wording.** It says reset *"drives HIGH"*. `NP-SW-CI-001` §4.4.2
  established that the pull-up **holds** the line HIGH until `np_hal_gpio_init()` presets it via
  `BSRR`. The comment is Class C source and is not edited from here.

**What adoption carried out (2026-09-25):**

| Proposal item | Landed in | As |
|---|---|---|
| Close the conflict | `NP-CONV-001` **OI-CONV-01**, this register **OI-RISK4-01** | Both **closed** |
| 1 — buffer specified in hardware | `NP-HW-HUB-001` §7.2.5 | **HUB-REQ-C06** (a), (d). Schematic realisation is **OI-HUB-C22** |
| 2 — pull-up and buffer on one rail | `NP-HW-HUB-001` §7.2.5; `NP-SW-CI-001` **OI-SWCI-27** | **HUB-REQ-C06** (b); OI-SWCI-27's pull-up review now covers the supply domain as well as the value |
| 3 — receiver pull-downs | `NP-HW-HUB-001` §7.2.5; `NP-DRV-SHELL-002` §6 | **HUB-REQ-C06** (c) |
| 4 — name split at the inverter | `NP-HW-HUB-001` §3.1 diagram; `NP-CONV-001` §1.1; `NP-FMEA-001` **OI-FMEA-01** | Diagram redrawn with the buffer; `PBM_CRANIAL_PERMIT` recorded; OI-FMEA-01's pass criterion restated against named nodes |
| Unblock the review | `NP-DRV-SHELL-002` §11 SH2-DRC-13; `NP-REV-SHELL-001` | SH2-DRC-13 restated (it named the Safety MCU as `SAFE_EN[n]`'s commander, which HUB-REQ-C05 had already overturned) and moved **BLOCKED → open** |
| Re-score RISK-SHELL-03 | this register | **Done separately, as required: §2.3, CRITICAL → HIGH, after the read-back decision (OI-RISK4-06, closed)** |

**Not carried out, and why:** `np_safety_config.h:8`'s *"drives HIGH"* wording is Class C source,
so it is not edited from a risk register. Correcting it is a firmware change under
`NP-CONV-001` §3.

---

### 2.3 RISK-SHELL-03 — re-scored CRITICAL → HIGH (2026-09-25, OI-RISK4-06)

**This is the hazard-analysis act that §2.1 and §2.2 required, and it follows a design decision.**
`OI-RISK4-06` asked first whether an enable read-back is a required control. The principal
decided on 2026-09-25 that it is, on the cranial permit net, with an independent actuator:
`NP-HW-HUB-001` §7.2.6, **HUB-REQ-C07**. Options considered and not taken: read-back on all ten
enable nets (+10 I/O, which forces a larger safety-MCU package), detection with no actuator, and
no read-back.

**Why CRITICAL no longer applies.** CRITICAL was assigned to a **systematic** cause: two documents
specifying opposite polarities for one interface, so a board built to one and firmware written to
the other energises the whole lattice **on every unit, at every power-on**. That cause is removed
at its source. Both documents now describe the same two nets, and HUB-REQ-C06 fixes the inverter
between them. A systematic defect removed by correcting the specification needs no probability
argument.

**Why it is HIGH, and not lower yet.** What remains is a **random single fault** (a pull-up open,
the pin shorted LOW with the buffer powered, or a buffer fault) that energises the cranial lattice
without a grant. The consequence is the same class as RISK-26 (thermal injury at the scalp, HIGH).
HUB-REQ-C07 makes that outcome need a **second, independent** fault: the fault must also defeat
the read-back or the separate `VAULT_FEED_EN` switch. At boot the feed stays off until the permit
reads disabled. **But that control is specified, not built or verified** ([ISO 14971:2019](GLOSSARY.md#iso-14971) §7.2
requires verification of implementation and effectiveness). The score therefore drops only as far
as removing the systematic cause justifies.

**Target MEDIUM**, when all of the following are met: (1) `NP-HW-HUB-001` OI-HUB-C22 (schematic),
(2) OI-HUB-C23 (firmware and host tests), and (3) bench fault injection of each single fault above,
each measured to feed-off.

**Outside this entry, and still open:** a hung safety-MCU main loop holds `VAULT_FEED_EN` and every
enable pin at their last state. That is `NP-RISK-002` OI-RISK2-05 (no IWDG), and this re-score does
not assume it is solved. The other nine enable lines were outside the decision's scope, and stay at
`NP-FMEA-001` FMEA-M01-05's S5×P1 ALARP.

### 2.4 RISK-SHELL-05 — ALARP justification (2026-12-09, the principal; `NP-TOOL-SHELL-002` OI-TSHELL2-10)

FMEA-G03-02 (an empty socket left unplugged) was re-rated **S3 × P3 = ALARP** on 2026-12-09
(`NP-FMEA-GEOM-001` OI-GEOM-FMEA-04), when two of its three mitigations were found not true of the
design. Lattice tiles are never authenticated and `VLED` is switched per cluster of up to seven
sockets, so an open socket in a powered cluster carries 24 V, 3.3 V and ground; a blanking plug has
no UID, so the inventory poll cannot see that it is missing. Only plug retention while seated and
stowage of a removed plug in the hard case hold. `NP-RM-001` §4.4 requires the five points below.

**(1) Every technically feasible control considered.**

| Control | What it does | Weighed |
|---|---|---|
| **A. Plug asserts `SEAT#`; hardware all-seated term at the cluster's 24 V switch** | Removes `VLED` from any cluster with an open or part-seated socket, with no software in the path | **Selected** |
| B. Plug asserts `SEAT#`; firmware refuses `SAFE_EN[n]` for a cluster with an open socket | Same detection, enforced by hub software | Rejected: `SAFE_EN[n]` is commanded by IEC 62304 Class B software, which a main-processor or bus fault can defeat (`NP-DRV-SHELL-002` §6). An S3 hazard would rest on it |
| C. A 24 V load switch per socket, enabled by that socket's `SEAT#` | De-energises one open socket, no plug change | Rejected for now: about 80 switches on 0.80 mm cluster boards that already compete for the clamp-boss gap (BOARD-1); cost and space unassessed. It improves availability, not safety, over A, since both remove 24 V from the open socket. Revisit if A's availability cost proves unacceptable |
| D. A current limit on each cluster's `VLED` feed | Limits current | Rejected: it must pass the LED load of up to seven tiles, so it cannot bound a current through skin. Not a control for this hazard |
| E. [IFU](GLOSSARY.md#ifu) warning | Tells the user to fit a plug in every empty socket | **Selected, in addition to A**, as information for safety, the weakest control (`NP-RM-001` §9). Never relied on alone |
| F. Tether the plug | Prevents loss | Rejected 2026-12-08 (`NP-TOOL-SHELL-002` OI-TSHELL2-03): 80 tether anchors on the scalp-facing face would sit in the clamp-boss and seal lands. Stowage in the hard case was chosen instead, and it does not stop a plug being left out |

**(2) Why A and E.** A is a control by inherent design in the sense of `NP-RM-001` §9's order: an
open socket is never energised, whatever the user does. It reuses the presence contact every tile
already has (`SEAT#`, pin 19) and the per-cluster switch that already exists, so it adds one gate
input per cluster and two pads and a resistor to the plug. It carries no software class. It also
hardens `RISK-SHELL-01`, because a part-seated tile gets no supply. E covers the user's
understanding of why a cluster stays dark.

**(3) Why further reduction is not reasonably practicable now.** C would also remove 24 V from an
open socket while its neighbours run, which is availability, not further safety. Its cost is about
80 load switches and board area that is not available on the current layout. No control was found
that removes `VCC_3V3` from an open socket short of C extended to the 3.3 V rail.

**(4) Residual after controls: S3 × P1 = ACCEPTABLE, provisional and unverified** (the principal,
2026-12-09). An open socket is powered only if the gate fails conducting, or a socket reads `SEAT#`
asserted with no module in it. Neither failure rate is measured or derived, so P1 is a judgment
until **SH2-DRC-29** passes and Safety confirms the rating (UC-271). Two terms are inside this
residual and not separately controlled: **`VCC_3V3` stays live on an open socket** (3.3 V beside
ground; Safety confirms whether it needs its own control), and a **`SEAT#` false negative now costs a
whole cluster** (RISK-18, availability). **Added 2026-12-09 (`NP-DRV-SHELL-002` §6.2, REQ-SKT-05):**
the gate is tested at every power-up, so a gate stuck at "seated" is detected and its cluster is not
enabled; that is what keeps the gate-failure term small enough for P1. **The test does not see** one
input stuck at "seated" while the others work, or a pull-up failed open on an empty socket (a floating
input). Both stay inside this residual for Safety to weigh.

**(5) Benefit against residual.** At P1 the residual is ACCEPTABLE under `NP-RM-001` §4.3 and needs
no benefit-risk argument. Until it is verified, the device's benefit is not argued against an S3 ×
P3 risk, because the control is a design requirement (`NP-DRV-SHELL-002` REQ-SKT-02): no device is
released without it, and if SH2-DRC-29 fails this analysis is reopened, not argued on benefit.

**What remains open:** building it (`NP-DRV-SHELL-002` OI-SHELL2-15), the plug's design (`NP-ART-001`
A26), and Safety's confirmation of the residual after SH2-DRC-29.

## 3. Verification map

| Risk | Verified by |
|---|---|
| RISK-SHELL-01 | SH2-DRC-10b (partial-insertion sweep with PD readback) |
| RISK-SHELL-03 | **Defined 2026-09-25 (§2.2 adopted):** (1) `NP-DRV-SHELL-002` **SH2-DRC-13**, as restated, at schematic + [BSP](GLOSSARY.md#bsp) review; (2) `NP-HW-HUB-001` **HUB-REQ-C06** at the Hub PCB Rev C schematic review (**OI-HUB-C22**); (3) `NP-FMEA-001` **OI-FMEA-01** bench cutoff timing, measured at the named nodes; (4) **HUB-REQ-C07**: firmware host tests (OI-HUB-C23), plus bench fault injection of pull-up open, pin shorted to GND and buffer supply lost, each measured to feed-off. *Previously: no verification defined, pending `OI-CONV-01` / `OI-FMEA-01`, see §2.1* |
| RISK-SHELL-05 | `NP-DRV-SHELL-002` **SH2-DRC-29** (schematic review, then bench: each socket open, part-seated and lifted mid-session, no firmware in the path), **SH2-DRC-30** (the gate circuit and its filter), **SH2-DRC-31** (the power-up self-test, by fault injection); Safety's confirmation of the §2.4 residual |
| RISK-SHELL-02 | THERM-1a CFD case with source on the gap-facing side of L1 — case does not exist |
| RISK-12 | SH2-DRC-05a |
| RISK-13, RISK-21 | SH2-DRC-16 (oscilloscope, all LEDs at full PWM load, < 5 µVpp) |
| RISK-22 | SH2-DRC-10 + HFE formative |
| RISK-26 | FAI-HUB-25, FAI-HUB-26; THERM-1b bench |
| RISK-HUB-01, -02 | FAI-HUB-23, FAI-HUB-24 — both `[BLOCKING]` |
| RISK-HUB-03, RISK-SHELL-04 | FAI-HUB-11, FAI-HUB-16 — both `[GATED]` |
| RISK-HUB-04 | `np_gatt_server_tests` (`REQ-FWHUB-81#e`), `np_runner_run_tests` (`REQ-FWHUB-67`, `-69`: a detector hold is never resumed) and the end-to-end twin test in `simulator/server/fw-bridge.test.js` — host and simulator only; no radio |
| RISK-HUB-05 | The replay refusal (`REQ-FWHUB-97`): `np_protocol_tests` (`test_upload_challenge`), `np_runner_load_tests` (`test_a_load_without_the_challenge_is_refused_and_leaves_nothing`), `np_gatt_server_tests` (the challenge read, the take, the disconnect), and the bridge test of `REQ-FWHUB-97`#c,d in `simulator/server/fw-bridge.test.js` (the same signed bytes sent again are refused as reason 45, and a fresh challenge is accepted). The bounding controls: `np_protocol_tests` (`REQ-FWHUB-90`, `test_serial_guard_fails_closed`) and the bridge tests of `REQ-FWHUB-90` |
| RISK-20 | `NP-PROC-SUP-001` SUP-M-07 / SUP-B-01 |

All `SH2-DRC-*` items are recorded, with reviewer and evidence, in `NP-REV-SHELL-001`.

---

## 4. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| ~~**OI-RISK4-01**~~ | **✅ CLOSED 2026-09-25 — §2.2 adopted by the principal.** The polarity is resolved and the requirements it produced are HUB-REQ-C06 and OI-HUB-C22. **The re-score this item's text asks for moves to `OI-RISK4-06`** and was not done at closure. Original text: **Resolve `SAFE_EN[n]` polarity (RISK-SHELL-03 / `OI-CONV-01`).** The highest-severity entry in this register and the only CRITICAL one. Two internally-coherent fail-safe conventions that are inverted with respect to each other. Assess jointly with `OI-FMEA-01`; a rename to `SAFE_EN#[n]` may be part of the resolution but is not the resolution. **Updated 2026-08-16:** `OI-HUB-C07` is **closed**, so this item no longer waits on it — the basis changed (the line is now a **Class B** availability gate with a Class C broadcast line in series, §2.1) but the conflict did not resolve, and **the score is deliberately not re-assessed**. Two things to fold into the assessment: the reset polarity of the **Class C broadcast line itself**, which is the one that now carries the safety claim; and **`HUB-REQ-C05`** (commanding authority for the Class B gate) — polarity and commanding authority are the same question asked twice. **Resolution (§2.2, GitHub #437), proposed and adopted 2026-09-25:** the two conventions sit on two nets joined by an inverting buffer that exists only in a firmware comment (`np_gpio_mgr.c:5-7`). `SAFE_EN[n]` stays active-high and unrenamed, and the buffer, its supply domain and the receiver pull-downs become hardware requirements. | Safety + EE Lead | **Cluster-carrier schematic; Hub PCB Rev 4** |
| **OI-RISK4-02** | Budget per-controller dissipation and run a CFD case with the source on the gap-facing side of L1 (RISK-SHELL-02 / `OI-SHELL2-11`). Must be assessed as **one** budget with RISK-26, not separately — they share the outward path, and `OI-HUB-C17c`'s still-open half asks whether this silicon belongs on the tile instead. | Thermal + EE Lead | THERM-1a |
| **OI-RISK4-03** | Close RISK-22's accessibility question (`OI-SHELL2-03(b)`). The retired design had a per-module lever specified to ≤ 1 N at the tip precisely for this population; the replacement has no equivalent number yet. | ME + HFE | [MECH-2](GLOSSARY.md#mech-2) |
| **OI-RISK4-04** | Set the hub enclosure environmental rating (RISK-SHELL-04 / `OI-HTOOL-03`) and obtain the Boa lace OD (`OI-HTOOL-02`). Both unblock currently-unsignable FAI items in an otherwise complete checklist. | ME | `NP-FAI-HUB-001` completion |
| **OI-RISK4-05** | RISK-20 has been OPEN since 2026-05-06 and is BLOCKING two supplier-qualification items. Its scope grew from 5 shell slot rims to ~80 socket rims without being re-examined. | ME / Procurement | **G2; shell tooling** |
| ~~**OI-RISK4-06**~~ | **✅ CLOSED 2026-09-25 — read-back required (principal decision); RISK-SHELL-03 re-scored CRITICAL → HIGH (§2.3).** The read-back senses `PBM_CRANIAL_PERMIT` (not the MCU pin), and an independent Class C vault-feed cut, `VAULT_FEED_EN`, acts on it: `NP-HW-HUB-001` HUB-REQ-C07, built under OI-HUB-C22/-C23. The target is MEDIUM on verification. Original text: **Re-score RISK-SHELL-03 now that its polarity is resolved (§2.2, adopted 2026-09-25).** This must be a hazard-analysis act, never a consequence of the adoption, following the `NP-FMEA-001` Rev 4 precedent that §2.1 applies. **Decide first whether an enable-pin read-back is a required control.** §2.2's residual single fault (a pull-up open or pin shorted LOW, with the buffer powered) reaches *enabled*, and nothing detects it: `np_hal_pin_read()`'s only caller is the SPI NSS watch. That decision is the pin-level half of `NP-HW-HUB-001` **OI-HUB-C21**, so assess the two together. `NP-FMEA-001` FMEA-M01-05 is the same gap from the [FMEA](GLOSSARY.md#fmea) side. Re-authored under OI-FMEA-11 (Rev 11), its residual is now **S5×P1 ALARP, with justification pending this item**: the read-back it once claimed never existed. **CRITICAL stands until this closes.** | Safety + EE Lead | RISK-SHELL-03 closure |

---

## 5. Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| 4 | 2026-09-25 | NeurOne Systems Engineering + principal | **`RISK-SHELL-03`'s polarity resolved: §2.2 proposed and ADOPTED the same day (GitHub #437); the score is NOT re-assessed.** New §2.2 finds that the two polarity conventions describe two nets. An inverting buffer joins them, and only `np_gpio_mgr.c:5-7` stated it; no hardware document did. `PBM_CRANIAL_EN#` (MCU pin, active-low, pull-up) is inverted to the active-high **`PBM_CRANIAL_PERMIT`**, which ANDs with the active-high `SAFE_EN[n]`. So SH2-DRC-13's "defaults LOW" is safe, and no `SAFE_EN#[n]` rename is needed. The buffer output's name differs from the pin's in its stem, not just the `#`, because that slip had already happened in `NP-FW-HUB-001`. **Adopted by the principal 2026-09-25:** `OI-RISK4-01` and `NP-CONV-001` OI-CONV-01 closed. Requirements raised as `NP-HW-HUB-001` **HUB-REQ-C06** / **OI-HUB-C22**. The supply domain was added to `NP-SW-CI-001` OI-SWCI-27. `NP-FMEA-001` OI-FMEA-01's criterion was restated (it passed on the enabled pin level). `NP-DRV-SHELL-002` SH2-DRC-13 was restated and unblocked. Register row, §1.3 and the verification map updated. **Found in passing:** no enable-pin read-back exists in the safety MCU. **New `OI-RISK4-06`** holds the re-score and the read-back decision, and CRITICAL stands until it closes. **Then OI-RISK4-06 CLOSED the same day:** the principal decided the read-back is required, on `PBM_CRANIAL_PERMIT`, with an independent Class C vault-feed cut `VAULT_FEED_EN` (`NP-HW-HUB-001` HUB-REQ-C07). **RISK-SHELL-03 re-scored CRITICAL → HIGH** (new §2.3): the systematic cause is removed by the corrected specification, and the remaining random single fault would need a second, independent fault once HUB-REQ-C07 is built. The target is MEDIUM on verification. The hung-loop case stays with `NP-RISK-002` OI-RISK2-05. |
| 3 | 2026-09-25 | NeurOne Systems Engineering | **Label only (GitHub #331): A6 was called the "L0 outer bowl"; it is the outer bowl, stations L2 + L3.** `NP-HELMET-GEOM-001` §2 owns the radial stack and puts L0 at the scalp face. `NP-TOOL-SHELL-002` §1.4 records the collision. No hazard, score or mitigation changes. `NP-TOOL-SHELL-002` §5.6 asks `OI-RISK4-05` to check whether RISK-20's CFRP scope shrinks to the outer-bowl lip seat, because the ~80 socket rims are on the glass-filled PBT inner bowl. §5.2 finds no hazard row for a session enabled with the bowls open (`OI-TSHELL2-02`). Neither is decided here. |
| 2 | 2026-08-16 | SmartyPants / PAI | **`RISK-SHELL-03` basis changed by the OI-HUB-C07 decision; no score re-assessed, no hazard added or removed.** `OI-HUB-C07` / `OI-HEXTILE-13` closed 2026-08-16 (`NP-HW-HUB-001` Rev 4 §7.2.1): the cranial PBM safety enable is **one Class C broadcast bit**, and the 18 per-cluster `SAFE_EN[n]` gates are retained as **IEC 62304 Class B** availability gates in series with it. The conflicted `SAFE_EN[n]` line is therefore no longer a Class C stimulation enable, which changes what the entry's consequence column describes. **The entry stays OPEN, stays CRITICAL, and is deliberately NOT re-scored** — re-scoring is hazard analysis rather than editorial correction, per the `NP-FMEA-001` Rev 4 precedent; the standing score holds until `OI-RISK4-01` re-assesses it. New §2.1 records the changed basis in full, including that the safety claim now rests on the **Class C broadcast line's** own reset polarity — the same unresolved convention question (`OI-CONV-01`, `OI-FMEA-01`) one level up. `OI-RISK4-01` updated: it no longer waits on OI-HUB-C07, and gains two inputs — the Class C line's reset polarity, and **`HUB-REQ-C05`** (`NP-HW-HUB-001` §7.2.2), which requires the Class B gate to be commanded from a tier above the cluster controller carrying it. Verification map updated to say the item still has no verification defined and why. **No firmware changed; no other register touched.** |
| 1 | 2026-08-11 | NeurOne Quality | Initial release. Holds the shell/routing/hub subset of the retired `NP-RISK-001` risk file per `NP-RISK-002` §3: RISK-10, -12, -13, -17, -18, -20, -21, -22, -26 carried with their original IDs, plus six new hazards under prefixed IDs (RISK-SHELL-01…04, RISK-HUB-01…03). **Problem analysis (§1) records that the interconnect stopped being a cable and became a distributed system** — 18 active controllers laminated into L1 — which deleted the cable risks (RISK-11) and created system ones, chiefly an unbudgeted continuous heat source behind ~59 % of the outward thermal resistance. **§1.2 records the pattern by which the ≥ 15 mm PBM-to-EEG separation requirement was correctly withdrawn**: 15 mm was a proxy for < 5 µVpp, the proxy became unsatisfiable, and the threshold was kept while the mechanism was replaced. **§1.3 records `RISK-SHELL-03`, the only CRITICAL entry** — `SAFE_EN[n]` polarity is inverted between `NP-DRV-SHELL-002` §6 and the safety MCU, so a power-on reset that is safe under one convention is *stimulation enabled at reset* under the other; it was found by applying a naming convention, not by review. §1.4 names two hub hazards created by their own mitigations. Raises OI-RISK4-01…05. |
| 5 | 2026-11-24 | NeurOne Risk | **§2, §3: new `RISK-HUB-04`, stimulation restarted by an unauthorised Bluetooth central (the principal, 2026-11-23, `OI-PRIV-24` Q3). Controls: pause and resume need an encrypted link; a detector hold is never resumed. Not rated: severity and probability are Risk's to assign under `NP-RM-001` §8.2.** |
| 6 | 2026-11-29 | NeurOne Risk | **§2, §3: new `RISK-HUB-05`, an older signed protocol uploaded again in place of the one the wearer loaded (the principal's instruction, 2026-11-29, `OI-PRIV-31` (NP-PRIV-ANALYSIS-004)). Bounding controls: the signature, the load-time limits and the fail-closed device-serial guard (`REQ-FWHUB-90`). The one-time upload challenge that refuses a re-sent copy is decided and not built; it waits for `OI-SIMFW-62`. Not rated: severity and probability are Risk's to assign under `NP-RM-001` §8.2, and Safety's acceptance is owed.** |
| 7 | 2026-11-30 | NeurOne Risk | **§2, §3: `RISK-HUB-05`'s control, the one-time upload challenge, is built (`REQ-FWHUB-97`, `OI-PRIV-31` (NP-PRIV-ANALYSIS-004)), with its verification listed. Still not rated: severity, probability and the residual are Risk's to assign (`NP-RM-001` §8.2).** |
| 8 | 2026-12-02 | NeurOne Risk | **§2: `RISK-HUB-05`'s status cell records that `OI-PRIV-31` closed on 2026-12-02 with the one-time upload challenge built and tested (`REQ-FWHUB-97`). The entry stays OPEN, not rated: Risk to rate and re-assess the residual under `NP-RM-001` §8.2, now tracked here.** |
| 9 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 10 | 2026-12-09 | NeurOne Systems Engineering | **§2: new RISK-SHELL-05, an open hex socket powered during a session (FMEA-G03-02), S3 × P3 = ALARP. New §2.4: the NP-RM-001 §4.4 ALARP justification; controls selected are a hardware all-seated term at each cluster's 24 V switch with the plug asserting SEAT# (NP-DRV-SHELL-002 REQ-SKT-02) and an IFU warning; provisional residual S3 × P1 = ACCEPTABLE, unverified until SH2-DRC-29 passes and Safety confirms it. §3: verification row added.** |
| 11 | 2026-12-09 | NeurOne Systems Engineering | **§2 RISK-SHELL-05 and §2.4 (4): the gate as built (NP-DRV-SHELL-002 §6.2), its power-up self-test detecting a gate stuck at seated; what the test does not see (one input stuck, a pull-up failed open) stays in the residual. §3: SH2-DRC-30 and SH2-DRC-31 added to the verification row.** |
| 12 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 13 | 2027-01-01 | NeurOne Quality | **A note under the artifacts covered: a socket has 20 contacts, and the shell and clamps it was scored for are replaced (decision log, 2026-12-30). No risk is re-scored.** |

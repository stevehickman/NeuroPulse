# Check of review notes A to G4 against the source documents

**Written:** 2026-12-26, session R5

**Tree read:** branch `main-bx8b7l` at `6baaa5f1`

**Status:** Complete for notes A, B, C, D, E, F, G1, G2 and G4. Note G3 was written during this check and is not covered

**Purpose:** Say how far each note can be trusted before a schematic or CAD part is built from it

**Read these rules first**

- The controlled documents win over the notes and over this file. This file decides nothing.
- "Fixed" means the note was edited and carries "corrected 2026-12-26, check.md #n". "Listed" means it needs a judgement or waits on something, and the note was not changed.
- Only a sample was checked. A figure not in section 2 or 3 is unchecked, not confirmed.
- **Severity.** High: could lead to an unsafe or unbuildable circuit. Medium: would cost a redesign or a wasted session. Low: wording.

## 1. Result

| Note | Figures checked | Wrong or out of date | Error rate | Usable for design? |
|---|---|---|---|---|
| A, hub, power, safety | 53 | 8 | 15 % | Yes, after the fixes, but see 13 conductors (section 5) |
| B, tile and socket | 30 | 0 | 0 % | Yes. Tail counts are out of date |
| C, controller and shell wiring | 34 | 4 | 12 % | Yes, after the fixes, but see 13 conductors |
| D, mechanical | 35 | 0 | 0 % | Yes |
| E, EEG and rear wiring node | 32 | 2 | 6 % | Yes, after the fixes, but see 13 conductors |
| F, accessories and T2 | 46 | 2 | 4 % | With care: section 4 lists safety facts it omits |
| G1, shielding and heat | 24 | 0 | 0 % | Yes |
| G2, risk controls | 18 | 2 | 11 % | Yes, after the fixes |
| G4, open items | 18 rows read, 477 line references by script | 0 | 0 % | Yes. One status is about to change (section 5) |

- The counts are approximate, because one table row can hold several figures. The samples are aimed at design-driving figures, so the rates are not estimates for a whole note.
- **Almost no copying errors were found.** Most errors are statuses: a note took one document's older sentence as current when a later document, or a later part of the same one, had replaced it. The most common source is `NP-HW-HUB-001` §7.2.6, §7.4 and §7.5.5.
- A correct copy does not make the source right. Section 6 lists sources that look wrong.

## 2. Errors found and fixed

| # | Note | What the note said | What the source says | Verdict | Severity |
|---|---|---|---|---|---|
| 1 | A §4.5 | `SAFE_EN[n]` must come from the safety MCU, "accepted and required" | The hub main processor commands it, Class B; the safety MCU owns the separate Class C permit (`HUB-REQ-C05`, `-C06`) | Replaced text, and against A's own signal table | High |
| 2 | A §3 | 24 V tile rail is "recommended" and open | Adopted 2026-07-30; `OI-SHELL2-01` closed 2026-08-11 (`np_drv_shell_002:1907`) | Out of date | Medium |
| 3 | A §3 (2 places), §7 | 2 `VLED+` contacts, 0.52 A each | 3 `VLED+` and 3 `PGND`; 0.35 A each, 0.52 A with one lost (`np_drv_shell_002:764`, `:821`) | Out of date | Medium |
| 4 | A §3, §7 | The shell document still assumes 12 V | Recomputed at 24 V; `OI-HUB-C18` closed (`np_hw_hub_001:1885`) | Out of date | Medium |
| 5 | A §8 | `OI-RISK2-05` and `OI-HEXTILE-14` listed as blocking | Closed 2026-09-25 (`np_risk_002:613`) and 2026-08-16 (`np_hw_hextile_001:1552`) | Out of date; A's next table had it right | Medium |
| 6 | A §7 (3 places) | Safety MCU pin clashes are "likely" and have no open item | Confirmed against the datasheet and recorded as `OI-SWCI-58` | Changed on `main` after the note was read (#1591) | High |
| 7 | C §6.3, §8 | No watchdog on the safety MCU; `OI-RISK2-05` open | Built; closed 2026-09-25 | Out of date | Medium |
| 8 | C §8 | `OI-EMCCAV-03` open | Closed 2026-09-23; its condition is on `OI-HUB-C19` (`np_emc_cav_001:1358`) | Out of date | Low |
| 9 | C §3.3 | `SEAT#` is socket pin 16 | HEXTILE pin 19, SHELL2 row 15. 16 is a retired number and is now `ELEC_REC` in the SHELL2 list | Wrong pin | High |
| 10 | C §3.1 | Pin pairs written as 13/17, 14/18 and 12/8 | The order was reversed for `ALERT#`. Now written as SHELL2 row → HEXTILE pin | Ambiguous | Medium |
| 11 | E §1.3 | T2 stimulation electrode, 3.5 mm at 2 mA and 6 A/m², is decided | The three cannot be met together: 2 mA gives 207.9 A/m² (`np_hw_tcap_001:192`, `OI-TCAP-01`) | Status wrong, and against E §4.5 | High |
| 12 | E §7.3 | `SAFE_EN[n]` source conflict, with a consequence that points to the safety MCU | As #1 | Wrong side favoured | High |
| 13 | F §9 | 19-contact socket, quoted from `NP-REG-UPG-001` | 20 contacts since 2026-09-23. `np_reg_upg_001:169` is itself out of date | Out of date | Low |
| 14 | F5.5 | Cardiac cutoff is "enable GPIO low", with no warning | The quote is right, but the built safety MCU lines are active-LOW: LOW is enabled (`np_safety_config.h:7`, `:97`) | Warning added; see section 6 | High |
| 15 | G2 row 46 | Clamp load 34.2 to 57.0 N | 36.0 to 60.0 N at 20 contacts (`np_drv_shell_002:1909`). `NP-RISK-004` still has the 19-contact figure | Out of date | Medium |
| 16 | G2 §6.1 | The pin clash is an inference | Confirmed, `OI-SWCI-58` | Changed on `main` | Medium |

A is counted as 8 because #2, #3, #4 and #6 each cover more than one statement and #5 covers two statuses; repeats of one statement are counted once.

## 3. Figures checked and found right

| Note | Sample |
|---|---|
| A | Photodiode switch resistance and leakage; amplifier values; scan times; safety MCU pins PA0, PB0 to PB8, PA8; enable mask; watchdog 1000 ms; 62 °C and 55 °C; power modes; rail currents; coil supply 176 W, 28 µF, 1,600 V; `HUB-REQ-C05` to `-C07` |
| B | All 20 pins; 40.00, 23.09, 13.86, 2.50, 35.00, 20.21 and 10.61 mm; emitter counts; 566 against 600 mW/cm²; 21 min; sensor circuit; 0.35 and 0.52 A |
| C | Bend radii 12.5 and 25 mm; board 0.80 ±0.08 mm; loop ≤25 mm²; 15.6 mF; 1.46 A; 50 mm; <1 nA; <5 µVpp; <50 ms; 0.231 and 0.393 m²K/W; 36.0 to 60.0 N; gate parts |
| D | Boss, pocket, slot and tether sizes; 15 N and 10 N; gap 5 to 7 mm; crown 186 mm; ±0.80 mm stack; 50,000 cycles; heat sink 1.14 K/W and 0.18 W/K; 80 sockets, nearest pair 19.3 mm, median 32.0 mm (recomputed from the socket map) |
| E | Pod options; 15.9 mm; 9.4 mm with 34 emitters; 140 and 131 nV; ≥10 MΩ and ≥100 kΩ; T1 sites; 6-pin clip cable with two reference wires; `REQ-NET-19`; `OI-HUB-C16` closed |
| F | 85 dB SPL; crest 12 dB; 15, 20 and 25 mm rings; nasal duty 25 %, bit 9, 500 ms; ear clip 500 to 5000 Ω, 6 s, 40 mA stop-gap; `REQ-CVNS-03` to `-14`; coil 18.2 µH, 11.7 mΩ, Q 69, 1,989 A, 516 pulses, 22.1 kT/s, 33 W, 2,886 W; driver 84 mA and 3.4 W at 40 V, 8 bytes, bit 13; cap 57.7 µA, 660×, 20.6 mm, 44 conductors, all 21 channel positions |
| G1 | 1299 and 1125 cm²; 0.031 W/K; 250 and 603 S; 4 to 25 tiles; 0.87 to 1.66 K/W; Q 1.32; 0.26, 18.6, 26.2, 14.2 and 28.2 dB; 420 MHz; Ra 1.6 µm. Recalculated: via 1.4 and 58 K/W, 13 g each and 1.04 kg for 80; film 0.101, 0.193 and 0.191 W/K; 120, 200 and 300 S; 398 cm³ and about 600 g |
| G2 | Bond 174 to 860 N/m; 50 % on-time; tape test <1 %; 200 cycles; 1 Hz and 5× baseline; 4.5 mW/cm²; 3 s staleness; flash pages 62 and 63; 2 cm²; 0.6 to 1.2 G; ±12 mm; `NP-RISK-004` still says no watchdog and 3 to 30 Hz (X3, X8); goggles absent from all four registers |
| G4 | Every one of 477 line references names its item at the commit G4 states, checked by script. 18 rows read, among them `OI-EMCCAV-08`, `-09`, `-11`, `-14`, `OI-HEXTILE-20`, `-23`, `-26`, `OI-FWHUB-34`, `OI-PWR-13`, `OI-PWRSRC-10`, `OI-NASAL-02`, `OI-TACSDRV-01`. The item totals add up |

G4's `PD:` line numbers are for its own commit. In the present `pending-decisions.md` the later ones have moved by a few lines, so search by ID.

## 4. Where notes disagree, or omit something another reading found

### 4.1 Notes against notes

| Subject | Notes | Right answer |
|---|---|---|
| Who commands `SAFE_EN[n]` | A §4.5 and E §7.3 against A §4.1, C and G4 | Hub main processor. Fixed, #1 and #12 |
| Watchdog on the safety MCU | A §8 and C against A §7, G2 X3 and G4 | Built. Fixed, #5 and #7 |
| Light-sensor amplifier, `OI-HUB-C17` (c) | A: open. C: controller, thermal half open. B and G4: controller | On the cluster controller (`np_drv_shell_002:474`). The hub document's row is out of date |
| MCU on the cluster controller | E §7.6 calls it open in the hub document, present in the shell document | Present; which chip is open (`OI-HUB-C03`) |
| Contacts per socket | 19 in older quotations, 20 elsewhere | 20 |
| Does `ALERT#` reach the safety MCU | C §6.1 yes; A and G2 X7 no | Not on any pin list. No thermal control may count on it. Open, G4 §5.1 #14 |
| Shield net | D L-3 carries both nets as decided; G1-01 calls them different nets | Open. Do not draw the bond yet |
| Heat film | D: met by ≥100 µm; G1-02: not by film as sold | Design to 0.18 W/K, not to a thickness |
| Neck module connector | `OI-CVNSHW-01` or `-08` | -01 is the wire assignment, -08 is the connector |

### 4.2 Second readings of A, C and F

The two readings agree on nearly every figure: all charge and light limits, all coil figures and all 21 cap channels match. The items below are in a second reading and are missing or weak in the main note. **Use the second reading for them.** They were not copied across, because most need judgement about where they belong.

| Note | Missing from the main note | Severity |
|---|---|---|
| F | **Contact check:** the safety MCU accepts up to 10 kΩ on one combined reading (`np_safety_config.h:370`). `REQ-CVNS-06` wants 5.0 kΩ or less per electrode, and the ear clip range ends at 5 kΩ | High |
| F | **The T2 cap has no Oz.** Its 21-channel map has O1 and O2 only (`np_hw_tcap_001:120`), while the seizure cut-off names Oz | High |
| F | The neck module's charge balance check needs a current-sense converter input on the safety MCU, and none exists | High |
| F | The chiller and ice pack are described as cooling through the hub heatsink. `SINK-D-2` says that there is none for tile heat | Medium |
| F | Spacing FC3 to C3 is 20.5 mm against 25 mm creepage; the driver's 0.5 to 100 Hz band has no source; the firmware structure is 8 bytes in one place and 10 in another | Medium |
| A | An open temperature sensor reads as about 1 °C in the code, while the failure analysis expects a fault | High |
| A | Stimulation current ramp against an immediate cut; pin count for the safety MCU; storage chip pinout; tile peak 25.0 or 18.6 W | Medium |
| C | 1.46 A per cluster relies on a power governor that is not built. Six full tiles in one cluster would draw about 150 W | High |
| C | Loop area against tail length; guard plane against `REQ-EMI-10`; board position against the 50 mm rule; single-ended tail against the differential link | Medium |

## 5. Changes since the notes were written

**`main` since `b24d0dc0c`.** Only #1591 bears on hardware. It raised `OI-SWCI-58` and `OI-HUB-C25`. A and G2 now cite the first. A §7 and C §7.3 still say that no item owns the missing permit wire: it is `OI-HUB-C25`.

**The controller tail has 13 conductors.** Branch `origin/main-9pbu0f` records the principal's decision of 2026-12-26 on `OI-HUB-C25`, option A. It was **not merged here when this check was written; it is now, through #1594**, so the notes were not changed.

- Conductor 13 is `PBM_CRANIAL_PERMIT`, active-high, with a pull-down at the cluster end.
- Conductors 1 to 12 are unchanged, and `SAFE_EN[n]` stays on 11.
- 13 pins per connector; 234 pins for 18 tails, 260 for 20 positions, in place of 216 and 240.
- The drop from 12 to 11 conductors is closed and not taken.

| Note | What must change once it is merged |
|---|---|
| A | "Read these five first" item 1; §1a connector row; §2 tail connectors, quantities and pinout (12, 216, 240, 198, 220); §7 permit and parting-plane lines; §8 `OI-HEXTILE-14` status; §9 "about 240" becomes about 260 |
| B | §2 "12 conductors"; §3 connector row; §8 `OI-HEXTILE-10` and `-14` |
| C | Scope line; §3.2 table; §3.3; §7.3; §7.6; §8 `OI-HEXTILE-14`; §9 first bullet |
| D | No count is given. Boss group B-6 gains the permit wire |
| E | §1.1; §3.1; §3.2 heading and list; §7.2 rows for 12, 216 and 240 |
| F | None |
| G1 | None |
| G2 | §5 row for `RISK-SHELL-03`; §6.2 |
| G4 | §2.4 `OI-HUB-C25` and §3.1 `OI-HEXTILE-14`; §5; §6.2 decision 2 is answered; §7 row 6 |

**Merge warning.** That branch also adds its own unfinished files named `A` to `E` in this folder. A merge will conflict. Keep the versions here.

**Drafted items.** G1 §8 and G4 §3.2 say that `OI-SHELL2-16`, `OI-SINK-11` and `OI-SINK-12` are lost or on a branch. During this check they were being raised again in the working tree by another session. Update both notes when that is merged.

## 6. Sources that look wrong

These need an owner. None was changed.

| # | Source | Problem | Severity |
|---|---|---|---|
| S1 | `REQ-CVNS-09` and FAI-CV02 (`np_hw_cvns_001:114`, `np_fw_cvns_001:211`) | The cutoff is worded "GPIO low", but the built lines are LOW when enabled. A board or a test built to the words would invert the cardiac cutoff | High |
| S2 | `np_art_001:146`, `:290` | It calls a larger pad the unsafe one. Charge density is charge divided by area, so a real pad **smaller** than declared is unsafe. `np_fmea_001:256` agrees with the arithmetic, and so do notes F, G2 and G4 | High |
| S3 | `np_safety_config.h:370` | 10 kΩ limit against the 5 kΩ in `REQ-CVNS-06` and the ear clip requirement | High |
| S4 | `NP-HW-TCAP-001` §3 | No Oz electrode, while the seizure cut-off names Oz. T1 has a related gap, `OI-FWHUB-34` | High |
| S5 | `np_risk_004:300`, `:395`, `:133`, `:143` | No watchdog; 34.2 to 57.0 N; photic refusal at 3 to 30 Hz. All three are replaced | Medium |
| S6 | `np_hw_hub_001` §7.2.6, §7.4 response 4, §7.5.5, `:1884` | Old text on the watchdog, on who sources `SAFE_EN[n]`, on 12 V and two contacts, and on `OI-HUB-C17` (c) | Medium |
| S7 | `np_hw_hextile_001:1558` | Names pin 13 as the EEG contact. It is 17 | Medium |
| S8 | `np_reg_upg_001:169`, `np_art_001:68` | 19 contacts. It is 20 | Low |
| S9 | `np_fmea_001:293` against `np_thermal_interlock.c:80` | The analysis scores an open temperature sensor as a detected fault. The code reads it as 1 °C, so an open sensor looks cold and nothing is cut | High |

## 7. What stays unreliable

- **Any safety MCU pin.** `OI-SWCI-58` shows that the present map cannot work. Do not draw it from note A.
- **Tail, hub connector and boss counts** in A, B, C and E, until the 13-conductor decision is merged.
- **Status columns in A and C.** They were wrong more often than any figure. Use G4 for a status.
- **Tier, board and "not specified" entries.** "Not specified" was tested for only a few items.
- **Note F sections F1 to F4, F8 and F9** outside the sample, and the parts of its second reading that were not read: the speaker selection package and the detail for A19 to A27.
- **Socket count.** D, E and G1 use the 80 sockets in the documents. The fit study finds that 80 tiles do not fit (G4 §5.1 #1).
- **G1's outside figures.** The film datasheet was not reopened here. Only the arithmetic was repeated.

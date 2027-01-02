# G2: hardware controls the risk registers require

**What this is.** A checklist of every control in the risk registers that a board, a cable or a mechanical part has to
implement. Schematic, layout and CAD sessions use it as an input. The independent safety-chain review tests the
schematics against it.

**Written:** 2026-12-25, session R2. Working notes, not a controlled document.

**How to read it**
- "R2" is `docs/np_risk_002.md` (NP-RISK-002), "R3" is `docs/np_risk_003.md`, "R4" is `docs/np_risk_004.md`, and "GEOM"
  is `docs/np_fmea_geom_001.md`. Section numbers are theirs.
- "Notes A to F" are the six files beside this one in `hardware/design/review/`.
- **(inf)** marks something I inferred. Everything else is what the cited section says.
- **Designed** means a drawing, part or firmware module that implements the control is said to exist. **Specified only**
  means a requirement exists and no design does. **Not designed** means the register names the need and nothing
  specifies it. None of the three means verified on hardware: nothing in this program has been built.
- Nothing here removes, relaxes or re-rates a control. Those are ISO 14971 decisions for people.

---

## 1. Scope and status of each register

All four were read at commit `b24d0dc0c`, the commit the six notes used.

| Register | Covers | Status | Left out of the checklist, and why |
|---|---|---|---|
| NP-RISK-002 Rev 26 (2026-12-20) | Index of RISK-01 to RISK-26, plus hazards whose part has no register: neck stimulation (A14), ear clip (A13), scalp-current pads (A18), vibration pad (A19). Names intranasal probe (A12), audio cup (A11) and coil (A15) as not assessed (§1, §4) | ACTIVE. Several entries unscored | Controls C5 to C7 and C9 (profile scoping, app warnings, instructions), hazards 25-a, 25-c and 25-e (firmware or use behaviour). RISK-01, -07, -09, -11 and -15 are retired and RISK-24 is closed as confirmed (§3) |
| NP-RISK-003 Rev 5 (2026-12-15) | The light tile: shell and window (A1), flex and parts (A2) | ACTIVE. 8 of 13 rows open or without a specified control | None. The regulatory-opinion half of RISK-03 is not hardware |
| NP-RISK-004 Rev 12 (2026-12-15) | Socket (A3), cluster board (A4), inner bowl (A5), outer bowl (A6), clamp (A7), hub enclosure (A8), hub board (A9) | ACTIVE | RISK-HUB-04 and RISK-HUB-05 (Bluetooth resume and protocol replay): firmware controls |
| NP-FMEA-GEOM-001 (2026-07-21, later corrections in the text) | Failure modes of the layer stack, station by station | DRAFT. It feeds NP-RISK-004, and its rows have not been moved there (`OI-GEOM-FMEA-02`) | None |

**The registers do not cover the whole product.** A search of all four finds no entry for these:
- **Goggles and visual stimulation (A10)**, a T1 modality. The words "goggle", "visual", "lens" and "62471" do not occur.
- **Brainwave stimulation (BES/tACS)**, a T1 modality. "BES" and "tACS" do not occur.
- **The T2 21-channel driver (A16) and the T2 cap (A17).**
- **The 1170 nm laser tile**, apart from its name in NP-RISK-003's scope line.

Firmware failure modes for some of these are in NP-FMEA-001, which was outside this review.

---

## 2. Control checklist

### 2.1 From NP-RISK-002: cervical and auricular nerve stimulation, scalp current pads, vibration pad

| # | Risk ID | Hazard in plain words | Control | Board or part | Measurable criterion | Tier | Status | Source |
|---|---|---|---|---|---|---|---|---|
| 1 | RISK-25 (C1) | Neck nerve stimulation slows or stops the heart | The safety processor watches heartbeats and cuts the cervical enable line itself | Hub safety processor; its `RPEAK_IN` input; the cervical enable line and the cervical driver's enable gate | Heart-rate change over 15 BPM within 5 s, ending at 40 BPM or more: detected within 18 s of onset, and cut within 100 ms of detection | T2 | Designed in firmware, host-tested; FAI-CV02 not run; no board | R2 §4.3.2 C1, §4.3.5 |
| 2 | RISK-25 (C2, C2a) | Stimulation starts, or continues, with no heartbeat signal | No enable until 8 beat intervals are seen; 3 s with no beat edge is a cutoff | Safety processor; the beat-pulse wire from the main processor, which must fail to "no edges" if broken (inf) | 8 intervals; 3 s | T2 | Designed in firmware, host-tested | R2 §4.3.2 C2, C2a |
| 3 | RISK-25 (C2b) | The safety processor hangs with an output still on | Internal watchdog resets it, and reset holds every enable off | Safety processor; a hardware bias on every enable line that keeps it off while the pins float in reset (inf: the register says only "the reset path holds every enable off") | About 1 s, provisional | T1 and T2 | Designed in firmware, host-tested; silicon not shown | R2 §4.3.2 C2b |
| 4 | RISK-25 (C3) | Stimulation restarts too soon after a cardiac cutoff | 30 s lockout, then a confirmation and a repeat contact-impedance check | Safety processor; cervical impedance-sense circuit; possibly a physical control on the helmet, which is one of the two ways allowed to confirm | 30 s, then impedance passes | T2 | Lockout designed in firmware; sender binding specified, not built; the helmet control not designed | R2 §4.3.2 C3 |
| 5 | RISK-25 (C4), 25-b | Unplugging the power bank clears the lockout | Cutoff record kept in the safety processor's own flash, per user, failing closed | Safety processor flash pages 62 and 63, reserved. Any programming or update path added to the board must preserve them | Record survives power loss; pages 62 and 63 survive any update | T2 | Designed in firmware, host-tested; not run on silicon; update test owed (`OI-RISK2-07`) | R2 §4.2, §4.3.2 C4, §4.3.3 25-b |
| 6 | RISK-25 (sensor dependency) | The heartbeat signal comes from a different accessory (the ear clip), whose skin contact can degrade | None selected. Dedicated heart sensing on the collar is an open option, not a rejected one | Ear clip (A13) optical pulse sensor and its connector; cervical collar (A14) if dedicated sensing is chosen | None given | T2 | Not designed (`OI-CVNSHW-03`) | R2 §4.1, §4.3.1, §4.3.4 |
| 7 | RISK-25 (C8) | Too much charge into the neck per pulse | Per-phase charge ceiling and the frequency, current and pulse-width limits | Safety processor; cervical driver; the collar electrodes, whose area the ceiling divides by | 40 µC/cm² per phase; electrode area 2 cm² is provisional and unmeasured | T2 | Designed in firmware; electrode area not measured (`OI-CHARGE-07`) | R2 §4.1, §4.3.2 C8 |
| 8 | RISK-25 (25-f) | Very long or repeated neck stimulation | None. The old 60 to 120 s bound was retired, and nothing replaced it | None assigned | None given | T2 | Not designed; not scored (`OI-RISK2-11`) | R2 §4.3.3 25-f |
| 9 | No ID (auricular VNS) | Ear-clip stimulation burns, hurts or over-delivers charge | Per-phase charge ceiling on the safety processor; 40 mA stop-gap ceiling in software | Safety processor; ear-clip driver; clip pad area | 40 µC/cm² per phase; 40 mA; pad area 0.5 cm² is provisional and unmeasured | T1 and T2 | Designed in firmware; hazard never scored (`OI-RISK2-10`) | R2 §4.4 |
| 10 | No ID (auricular VNS) | Ear-clip driver delivers more than commanded | None. No document gives the driver's compliance voltage or current sense, or an independent hardware current limit | Ear-clip driver on the hub (board per note A) | None given | T1 and T2 | Not designed (GitHub #559, `OI-RISK2-10`) | R2 §4.4, table 2 row 5 |
| 11 | No ID (auricular VNS) | Stimulation with the clip not touching skin | Contact-impedance confirmation before enable | Safety processor; ear-clip impedance-sense circuit | None given in the register | T1 and T2 | Named as in force; circuit status is in §3 and §6 | R2 §4.4, table 1 row 3 |
| 12 | RISK-TESPAD-01 | Scalp current sessions run back to back, so total charge is not bounded | Per-session charge ceiling on the safety processor. It does not bound the total | Safety processor; scalp-current driver; pad area | 150 mC/cm² per session; the count is in RAM and a reset clears it | T1 (T2's HD version not entered) | Per-session ceiling designed in firmware; no control across sessions; not scored (`OI-RISK2-12`) | R2 §4.7 |
| 13 | RISK-VIBPAD-01, -02 | Vibration pad causes dizziness, or irritates or heats the temple skin | None in hardware yet: no exposure limits, no chosen actuator, no measured heat, no biocompatibility evaluation | Vibration pad (A19), its actuator, contact face and driver | An acceleration range of 0.6 to 1.2 G peak is stated; no limits | Tier not stated in the register | Not designed; not scored | R2 §4.5, §4.6 |
| 14 | No ID (intranasal light) | Nasal lining over-exposed or overheated by light | None. The probe has no exposure ceiling and no temperature sensor | Intranasal probe (A12) and its driver | None given | T1 and T2 | Not designed (`OI-NASAL-02`, blocking) | R2 §4.1, input 3 |
| 15 | No ID (audio cup) | Not assessed at all | None | Audio cup (A11) | None given | T1 and T2 | Not assessed (`OI-RISK2-02`) | R2 §4, table |
| 16 | No register entry (`RISK-PWRTH-01`, `-03` sit in NP-PWR-THERM-001 §15) | Magnetic coil reaches 42 °C with no cooling path | None verified | Magnetic stimulation coil (A15) | 42 °C coil; no verification defined | T2 | Not designed; outside the risk file | R2 §4.1, input 4; §7 `OI-RISK2-02` |

### 2.2 From NP-RISK-003: the light tile

| # | Risk ID | Hazard in plain words | Control | Board or part | Measurable criterion | Tier | Status | Source |
|---|---|---|---|---|---|---|---|---|
| 17 | RISK-03 | Scalp over-exposed to light: peak too high | Hardware stage U3 on the tile caps peak irradiance (`REQ-TDRV-01`) | Tile board, driver current-limit stage U3 | 400 mW/cm² peak or less. It is also the only bound that holds 1064 nm below the reference's 1000 | T1 and T2 | Specified only ("specified, not built") | R3 §2 RISK-03 |
| 18 | RISK-03 | Scalp over-exposed to light: average too high | Hardware stage U4 on the tile caps conduction time (`REQ-TDRV-02`), being redesigned to bound each channel's average (`OI-HEXTILE-30`) | Tile board, driver timing stage U4 | Conduction 50 % or less today. Target: weighted sum of channel averages 1 or less | T1 and T2 | Specified only, under redesign | R3 §2 RISK-03 |
| 19 | RISK-03 | Tile or scalp overheats at the averages now allowed | Temperature sensor on every tile throttles the drive | Tile temperature sensor and the throttle path | Throttle at 62 °C junction; scalp limit 42 °C | T1 and T2 | Specified only. Thermal analyses still assume the retired 25 % duty cap (`OI-RISK3-05`) | R3 §2 RISK-03, §4 `OI-RISK3-05` |
| 20 | RISK-02 | Tile power conductors overheat or open | 24 V rail, and a specified stack-up, trace width and copper weight | Tile board; its back-face pads | 24 V and 1.04 A per tile; conductor sizes not given (`OI-HEXTILE-12`) | T1 and T2 | Rail specified; conductors not designed | R3 §2 RISK-02 |
| 21 | RISK-05 | One LED string takes too much current and runs away thermally | Current regulation for each string, on the tile, plus a local temperature throttle | Tile driver | None given (`OI-HEXTILE-07`) | T1 and T2 | Not designed: "control not yet specified" | R3 §2 RISK-05 |
| 22 | RISK-08 | LEDs with mismatched forward voltage run hot or under-dose | Forward-voltage binning per lot, with a certificate | Tile bill of materials: 660 and 808 nm emitters | Bin width not given for the new part | T1 and T2 | Not designed: control lost because no emitter is selected (`OI-HEXTILE-02`) | R3 §2 RISK-08; R2 §3 RISK-08 |
| 23 | RISK-06 | Forward light sensor sees LEDs directly, so the dose reading is wrong | Opaque baffle wall, sealed perimeter, and lock-in detection | Tile shell (baffle), tile board (sensor PD1) and the detection chain | Opaque-tape test under 1 % of the LED-on signal | T1 and T2 | Designed as a mould feature; fit on the 40 mm face open (RISK-HEX-02) | R3 §2 RISK-06 |
| 24 | RISK-14 | Cannot tell an ageing LED from a dirty window, so dose is misreported towards over-delivery | Two sensors per tile: PD1 forward, PD2 backscatter | Tile board and window aperture | None given; PD2's position has to be derived again (`OI-RISK3-02`) | T1 and T2 | Specified only; geometry open | R3 §2 RISK-14 |
| 25 | RISK-04 | Window separates from the tile, so dose is measured across an air gap | 75 nm SiO₂ bonding layer; batch screen; 200-cycle thermal qualification | Tile window and flex bond | Bond 174 to 860 N/m; FAI-TC02 (blocking) | T1 and T2 | Specified; FAI-TC02 never run | R3 §2 RISK-04 |
| 26 | RISK-16, RISK-19 | Water reaches a tile board or the socket | Gasket on every tile, in a 0.5 mm undercut groove with primer | Tile shell and gasket; socket rim | FAI-IPX-01 to -05 (-02 blocking); 50-cycle extraction test | T1 and T2 | Groove specified; IPX4 not shown for about 30 seals | R3 §2 RISK-16, RISK-19 |
| 27 | RISK-HEX-01 | About 30 seals in series, with no limit on total seam length | A seam-length budget per tile | Tile gasket; socket rim | None set (`OI-RISK3-03`) | T1 and T2 | Not designed: "None yet" | R3 §2 RISK-HEX-01 |
| 28 | RISK-HEX-02 | Baffle, sensors, temperature sensor and gasket do not all fit the 40 mm face | Set the bezel width, then lay the parts out | Tile shell and tile board layout | None given (`OI-HEXTILE-01`; 2.5 mm assumed) | T1 and T2 | Not designed | R3 §2 RISK-HEX-02 |
| 29 | RISK-23 | A required moulded feature is left out before tooling is cut | Checklist of required features and a mould review | Tile mould drawing | 12-item review | T1 and T2 | Specified; review not shown as run | R3 §2 RISK-23, §3 |

RISK-HEX-03 (no emitter count for the electrode tile) is a coverage question, not a hazard control. It still blocks that
tile's layout (`OI-HEXTILE-05`, R3 §2).

### 2.3 From NP-RISK-004: shell, socket, cluster boards and hub

| # | Risk ID | Hazard in plain words | Control | Board or part | Measurable criterion | Tier | Status | Source |
|---|---|---|---|---|---|---|---|---|
| 30 | RISK-SHELL-03 | Light for the whole head turns on at power-up because two documents disagreed on polarity | An inverting buffer between the safety processor pin `PBM_CRANIAL_EN#` (low enables) and `PBM_CRANIAL_PERMIT` (high enables) (HUB-REQ-C06 a, d) | Hub board | Pin high, permit low, light disabled when undriven | T1 and T2 | Specified only; schematic owed (`OI-HUB-C22`) | R4 §2.2 items 1 and 4, adoption table |
| 31 | RISK-SHELL-03 | Losing one supply rail enables the light | The pin's pull-up and the buffer share one supply rail (HUB-REQ-C06 b) | Hub board | Buffer supply lost by fault injection, measured to feed-off | T1 and T2 | Specified only | R4 §2.2 item 2, §3 |
| 32 | RISK-SHELL-03 | An open connector or unpowered driver leaves an enable floating | A pull-down at **every receiver** of `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]` (HUB-REQ-C06 c) | Each of the 18 cluster boards, not only the hub | Value and placement not given in the register | T1 and T2 | Specified only | R4 §2.2 item 3 |
| 33 | RISK-SHELL-03 | One software-commanded gate could run a cluster alone | Each cluster's 24 V switch conducts only when `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]` are both high | Each cluster board's 24 V load switch | Truth table; both high to conduct | T1 and T2 | Specified only. The permit has to reach every cluster board (see §6.2) | R4 §2.2, node table and text below it |
| 34 | RISK-SHELL-03 | A stuck enable pin or failed buffer turns light on with no grant | The safety processor reads back `PBM_CRANIAL_PERMIT` and drives a separate feed switch, `VAULT_FEED_EN`. The feed stays off at boot until the permit reads disabled (HUB-REQ-C07) | Hub board: read-back line, feed switch, two safety-processor pins | Fault injection of pull-up open, pin shorted to ground and buffer supply lost, each to feed-off. No time limit in the register | T1 and T2 | Specified only (`OI-HUB-C22`, `OI-HUB-C23`) | R4 §2 RISK-SHELL-03, §2.3, §3 |
| 35 | RISK-SHELL-03 | The controller that a gate protects against could command its own gate | `SAFE_EN[n]` is commanded from a tier above the cluster controller that carries it (HUB-REQ-C05) | Hub and cluster wiring for `SAFE_EN[n]` | None given; commanding authority open (`OI-FWHUB-11`) | T1 and T2 | Specified only | R4 §2.1, §2.2 |
| 36 | RISK-SHELL-05 | An empty socket puts 24 V beside ground on pins that touch the scalp | A blanking plug asserts `SEAT#` like a tile, and the cluster's 24 V switch conducts only when every socket reads seated, formed in hardware (REQ-SKT-02) | Blanking plug (2 pads and a resistor); cluster board | SH2-DRC-29: each socket open, part-seated and lifted mid-session, no firmware in the path | T1 and T2 | Control selected, not built | R4 §2 RISK-SHELL-05, §2.4 (1), (2) |
| 37 | RISK-SHELL-05 | As row 36 | 8-input NOR into a 3-input AND (REQ-SKT-03); a socket opening cuts with no added delay (REQ-SKT-04) | Cluster board | SH2-DRC-30 | T1 and T2 | Specified only | R4 §2 RISK-SHELL-05, §3 |
| 38 | RISK-SHELL-05 | The seated gate itself fails and nobody notices | Power-up self-test of the gate; a cluster that fails is not enabled (REQ-SKT-05) | Cluster board, with a test path that can drive the gate's inputs (inf) | SH2-DRC-31, by fault injection | T1 and T2 | Specified only; it does not see one stuck input or an open pull-up on an empty socket | R4 §2.4 (4), §3 |
| 39 | RISK-SHELL-01 | A part-seated tile reports a believable but wrong dose | `SEAT#` mates last, so it asserts only when every other contact is home | Socket contact array and tile pads (contact height) | SH2-DRC-10b partial-insertion sweep | T1 and T2 | Specified; unverified | R4 §2 RISK-SHELL-01 |
| 40 | RISK-18 | A false "not seated" stops a session, and now a whole cluster | Debounce on `SEAT#` | Cluster board and firmware | None given (`OI-HEXTILE-08`) | T1 and T2 | Not designed. It pulls against row 37's "no added delay" (§7) | R4 §2 RISK-18, §2.4 (4) |
| 41 | RISK-26 | A blocked fan burns the scalp while the LED sensor reads normal | A second temperature sensor facing the scalp, beside PD2, which reduces drive; fan-health alert | Tile board (scalp-facing sensor); fan with telemetry; hub fan interface | Scalp face 42 °C; FAI-HUB-25, -26; THERM-1b. Constants provisional | T1 and T2 | Path selected; not verified | R4 §2 RISK-26, §3 |
| 42 | RISK-SHELL-02 | 18 always-on cluster boards add heat nobody budgeted | A power budget per cluster board and a thermal case | Cluster board; inner bowl | None (`OI-RISK4-02`); one budget with RISK-26 | T1 and T2 | Not designed: "None yet" | R4 §2 RISK-SHELL-02 |
| 43 | RISK-13, RISK-21 | LED switching noise corrupts the brain signal that steers stimulation | Loop area limit, driven guard plane, quiet windows for sampling, no spread-spectrum switching | Inner bowl laminate; cluster boards; tile drivers; any switching converter with dither (inf) | Loop area 25 mm² or less; artifact under 5 µVpp with all LEDs at full load (SH2-DRC-16) | T1 and T2 | Specified; unverified | R4 §1.2, §2 RISK-13, RISK-21 |
| 44 | RISK-12 | Contacts miss their pads across a multi-tile clamp | Two staggered contact rows; alignment checked over a full cluster | Socket array; clamp plate; tile | ±0.4 mm lateral across up to 6 tiles (SH2-DRC-05a) | T1 and T2 | Specified; unverified | R4 §2 RISK-12 |
| 45 | RISK-20 | Rough carbon-fibre rim does not seal | Rim surface finish, confirmed in writing by the toolmaker | About 80 socket rims | Ra 1.6 µm or less | T1 and T2 | Not designed: "never mitigated" | R4 §2 RISK-20 |
| 46 | RISK-22 | A user with tremor or weak grip cannot open the clamp | Over-centre lever with spring plungers | Cluster clamp plate and actuator | 36.0 to 60.0 N plate load at 20 contacts; R4 still says 34.2 to 57.0 N, for 19 (corrected 2026-12-26, check.md #15); no hand-force figure (`OI-RISK4-03`) | T1 and T2 | Specified; unverified | R4 §2 RISK-22 |
| 47 | RISK-10 | Flex cracks because the wrong copper was used | Rolled annealed copper called out on the drawing, with a lot certificate | Cluster tail flex; inner bowl rigid-flex | IPC-4204/11 Type I | T1 and T2 | Specified | R4 §2 RISK-10 |
| 48 | RISK-17 | Shell tooling is cut before the wiring design is agreed | Requirements, a design-rule checklist and a review record that gates first cut | Shell and laminate drawings | 33-item check | T1 and T2 | Specified; review not shown as complete | R4 §2 RISK-17 |
| 49 | RISK-HUB-01 | A port cover's tether is drawn into the fan | Short tether, anchored out of reach of the intake | Hub enclosure, port covers | 20 mm or less; FAI-HUB-23 (blocking) | T1 and T2 | Specified; unverified | R4 §2 RISK-HUB-01 |
| 50 | RISK-HUB-02 | Finger touches the fan through the service door | Narrow louvre slots | Hub enclosure fan door | 6.0 mm or less; FAI-HUB-24 (blocking) | T1 and T2 | Specified; unverified | R4 §2 RISK-HUB-02 |
| 51 | RISK-HUB-03 | Fit-system lace breaks inside the hub, where it cannot be replaced | Generous bend radius at every turn | Hub enclosure lace channel | 12 times the lace diameter or more; diameter not on file; 50,000 cycles | T1 and T2 | Not designed: "criterion not derivable" | R4 §2 RISK-HUB-03 |
| 52 | RISK-SHELL-04 | Water enters the hub | None | Hub enclosure | No rating set (`OI-RISK4-04`) | T1 and T2 | Not designed: "None" | R4 §2 RISK-SHELL-04 |

RISK-HUB-04 (a stranger's phone resumes stimulation) and RISK-HUB-05 (an old protocol replayed) are firmware controls. The
one hardware dependency they carry is that the safety processor grants each enable line again after a resume (R4 §2).

### 2.4 From NP-FMEA-GEOM-001: the layer stack

Rows that only repeat a control above are named and not repeated: G01-01 is row 25, G03-02 is rows 36 to 38, and G06-01
is row 45.

| # | Risk ID | Hazard in plain words | Control | Board or part | Measurable criterion | Tier | Status | Source |
|---|---|---|---|---|---|---|---|---|
| 53 | FMEA-G07-01 (RISK-26) | A covered helmet (hat, towel, pillow) burns the scalp while the LED sensor and the fan both read normal | The scalp-facing temperature sensor beside PD2, which reads the face whatever the cause. Fan speed cannot see this cause | Tile board, scalp-facing sensor; its lane through the socket to a converter | Derate to about 4.5 mW/cm² at 43.3 °C ambient (SR-FAN-03) | T1 and T2 | Path selected; not verified (`OI-GEOM-FMEA-01`, `OI-SINK-04`) | GEOM §4 G07 |
| 54 | FMEA-G02-01 | Dried or fouled electrode concentrates current and burns skin | Impedance measured before a session and once a second during it, with a cutoff | Impedance-sense circuit on every electrode that carries stimulation current; safety processor; hydration caps | Cutoff above 5 times baseline; 1 Hz; cap vapour rate under 0.5 | T1 and T2 | Firmware named as the backstop; the sense circuit is not named here (see §6.1) | GEOM §4 G02 |
| 55 | FMEA-G02-02 | Electrode wears and shifts current or signal | Sintered silver chloride tip, replaceable; front-end self-calibration each session | Electrode; EEG front end | None given beyond the self-calibration | T1 and T2 | Specified | GEOM §4 G02 |
| 56 | FMEA-G01-02 | Scratched window scatters light and makes dose uneven | Hard coat, and a bezel that stands proud of the window | Tile window and bezel | Haze against abrasion cycles; no limit given | T1 and T2 | Specified only | GEOM §4 G01 |
| 57 | FMEA-G03-01 | Torn socket gasket lets fluid short a socket | Isolation of each socket from its neighbours; a module poll that fails closed | Socket board; cluster board | SEAL-1 ingress test; no limit given | T1 and T2 | Specified only | GEOM §4 G03 |
| 58 | FMEA-G04-01 | Socket layer creeps, so light and electrodes land in the wrong place | Low-creep glass-filled material | Inner bowl | ±12 mm pod travel absorbs drift; creep test at 43 °C under load | T1 and T2 | Specified only | GEOM §4 G04 |
| 59 | FMEA-G05-01 | Clamp fatigues and a cluster comes loose in use | Cycle-rated clamp; loss of presence stops the cluster | Clamp plate and actuator; `SEAT#` on the cluster board | 50,000 cycles | T1 and T2 | Specified only | GEOM §4 G05 |
| 60 | FMEA-G05-02 | Ground fingers wear, so the shield and EEG reference degrade | Hard-gold plating on the ground fingers | Clamp ground fingers | 50 mΩ or less | T1 and T2 | Specified only | GEOM §4 G05 |
| 61 | FMEA-G06-02 | Magnetic liner cracks at a cutout and shielding drops | Laminate encapsulation, sealant at cutouts | Outer bowl liner | Salt-fog and thermal-cycle coupon; no limit given | T1 and T2 | Specified only | GEOM §4 G06 |

---

## 3. Controls a register relies on that no hardware note mentions

Found by keyword search of notes A to F, so a control described in unusual words could be missed.

| Checklist row | Control | What the notes do say |
|---|---|---|
| 53, 41 | **Covered-helmet overheating.** The scalp-facing sensor has to read the face whatever the cause | No note cites RISK-26 or mentions a covered helmet. Note B §7 item 27 finds the sensor has a pocket in the tile mould and **no part and no socket contact**. Note A §7 finds the fan is not in the tile heat path |
| 41, 53 | Derating to about 4.5 mW/cm² on a hot face or lost convection (SR-FAN-01, -03, -04) | Only SR-FAN-05, the fan alert, appears (note A §5) |
| 54 | Impedance checked once a second during stimulation, with a cutoff above 5 times baseline | Notes A and F describe only a check before enable. Note A §1c: no excitation source or sense amplifier is specified (`OI-SWCI-34`) |
| 5 | Safety processor flash pages 62 and 63 preserved by any programming or update path | Note A lists two debug pins and says programming access is otherwise unspecified (§9). The page rule is not mentioned |
| 2 | 3 s without a beat edge is a cutoff, which needs a beat wire that fails to "no edges" (inf) | Note A §4.1 lists the pull on that input as "not specified" |
| 4 | A physical control on the helmet as one way to confirm after a cardiac cutoff | No note provides one |
| 23 | Lock-in detection for the forward light sensor | Not mentioned. The baffle and the 1 % tape test are in note B §4 |
| 47 | Rolled annealed copper called out on the flex drawings | Not mentioned. Copper weight is listed as unspecified (notes B §6, C §9) |
| 57 | Isolation of each socket from its neighbours if a gasket fails | Not mentioned |
| 55 | Front-end self-calibration each session | Not mentioned |
| 13 | Skin temperature limit and biocompatibility for the vibration pad | Note F9 covers its actuator and drive, not these controls |

---

## 4. Controls the hardware notes describe that no register traces to a hazard

These are real controls with no hazard behind them in the four registers. None should be dropped for that reason: the
missing piece is the hazard entry.

| Control | Where described | Register position |
|---|---|---|
| **Layer-closed interlock:** four latch sensors, and no modality enabled unless all four report closed | Note D §4.2 (H-1, H-2) | None. `OI-TSHELL2-02` itself says there is no hazard row |
| **"Source adequate" input to the safety processor, with a passive discharge path** | Note A §4.5 | None. `RISK-PWRSRC-01`, `-06` and `-07` are in NP-PWRSRC-001, outside the risk file of record |
| Inrush limiting into the 22 F store | Note A §1e | Same: `RISK-PWRSRC-06`, outside the risk file |
| **Goggle eye sensor, seat sensor and LED current drive** | Notes A §2 and §5, D §4.10 | None. No goggle hazard exists in the registers |
| All stimulation cut within 50 ms when the heartbeat from the main processor stops | Note A §4.4 | Mentioned only inside RISK-25 text. No hazard row in these registers |
| Hub temperature cutoff at 62 °C, read by the safety processor | Notes A §4.5 and §6 | None |
| Light rail gated by the safety processor upstream of the cluster controller (HUB-REQ-C02) | Notes A §4.2, C §6.3 | R4 §2.1 cites HUB-REQ-C05 and describes the series line, but not C02 |
| Electrode record/stimulate switch gated by the all-seated and permit chain | Notes C §6.2, E §6.3 | RISK-SHELL-05 covers only the 24 V switch |
| Charge-balance monitoring by a current sense on the safety processor; single-electrode removal detected in 500 ms | Note F5.5 (REQ-CVNS-03, -08) | Not among RISK-25's controls C1 to C9 |
| Presence signal the wearer's body cannot imitate, for the ear clip | Note F3.2 (`OI-VNSCLIP-06`) | None |
| Nasal probe hard stop, dedicated enable line, and both sides off on a partial fault | Note F2.5 | None: A12 not assessed (`OI-RISK2-02`) |
| 85 dB sound ceiling, and insulation of the bone-conduction drive voltage | Note F1.5 | None: A11 not assessed (`OI-RISK2-02`) |
| Coil bleed-down, service interlock, creepage for 1,600 V | Note F6.5 (`OI-TMS-04`) | None: A15 has no register entry (R2 §4.1) |
| T2 functions withheld on a T1 unit | Notes F5.5, F6.5 (`REQ-UPG-01`) | None in these four |

---

## 5. Residual risks that assume hardware that does not exist yet

"Does not exist" means no part, net or circuit in notes A to F.

| Risk | Residual claimed | What it assumes | State of that hardware |
|---|---|---|---|
| RISK-26, FMEA-G07-01 | S2 × P1 = 2 (GEOM §4 G07); ALARP (R4 §2) | A scalp-facing temperature sensor on every tile, acted on by the safety processor's thermal module | No part, no socket contact (note B §7 item 27). No route from tile sensors to the safety processor either: its six temperature inputs are five retired zones plus the hub (note A §5, `OI-FMEA-06`) |
| RISK-03 | OPEN; the thermal limb rests on the tile throttle at 62 °C | The tile can read its own temperature | The tile controller has no temperature input, so the local throttle "is unbuildable" as drawn (note B §7 item 2, `OI-FWTILE-01`) |
| RISK-03 | Peak held at 400 mW/cm² by U3 | One agreed circuit for U3 | Two readings, one per channel and one per string, "are different circuits" (note B §7 item 4, `OI-HEXTILE-27`) |
| RISK-06, RISK-14 | MITIGATED | Light sensors that see 660 and 808 nm | The chosen part's published range starts at 900 nm, so it may see neither (note B §7 item 14, `OI-HEXTILE-26`) |
| RISK-SHELL-03 | HIGH, target MEDIUM (R4 §2.3) | Permit reaches 18 cluster boards; read-back and feed switch exist | Permit wire settled 2026-12-26, conductor 13 (`OI-HUB-C25`; §6.2). Buffer, read-back and feed switch have no schematic (`OI-HUB-C22`) or part, and the last two no pin (note A §4.1) |
| RISK-SHELL-05, FMEA-G03-02 | S3 × P1 = ACCEPTABLE, provisional | All-seated gate, power-up self-test, blanking plug | None built (R4 §2.4). The hold-off time has no value (note C §6.2) |
| FMEA-G02-01 | S2 × P1 = 2 | Impedance sensing during stimulation | Front end not specified, and its inputs clash with the SPI pins (§6.1) |
| FMEA-G01-01 | S2 × P1 = 2 | The two-sensor ratio flags fouling | As RISK-14 |
| RISK-25 | S5 × P2 = ALARP | Heartbeats from the ear clip; repeat impedance check | Clip sensor parts not chosen (`OI-VNSCLIP-05`, note F3.1). Impedance as above |
| RISK-HUB-03 | OPEN | Bend radius of 12 lace diameters | Lace diameter not on file (R4 §2) |

NP-HW-HEXTILE-001 (line 282) also relies on a self-resetting thermal cut-out at about 70 °C as the last hardware backstop.
No note lists one on any board. Only that line was read, so this needs checking against the full tile specification.

---

## 6. Coverage of the seven known gaps

| # | Gap | Covered by a register? |
|---|---|---|
| 6.1 | Contact-impedance inputs share the safety processor's SPI pins | **No.** The registers rely on impedance in three places (R2 §4.3.2 C3, R2 §4.4, GEOM G02-01) and none names the clash. As written, the first impedance test would take the heartbeat pins (note A §7; now confirmed and recorded as `OI-SWCI-58`, corrected 2026-12-26, check.md #16). The likely result is a cutoff, which is safe, but then no impedance-gated modality can run (inf) |
| 6.2 | `PBM_CRANIAL_PERMIT` has no wire in the cluster cable | **Closed 2026-12-26 (the principal, `OI-HUB-C25`): conductor 13 carries it.** As read: **the hazard is covered, the gap is not.** RISK-SHELL-03 requires the permit at every cluster switch (R4 §2.2). It never says how the signal gets there. The 12-wire table has none (note C §7.3). With the receiver pull-down fitted, a missing wire leaves light off. The danger is a designer deleting the permit input to make a board work, which removes the only hardware cut the safety processor has at the cluster (inf) |
| 6.3 | Latch interlock with no electrical owner | **None.** No row for a session run with the bowls open. `OI-TSHELL2-02` says so too |
| 6.4 | Patient isolation and leakage | **None.** "Creepage" and "patient leakage" do not occur in any of the four; "leakage" occurs once, for radio shielding. Note A cites `OI-PWRSRC-10` as blocking; notes E §6.6 and F §9.1 find no limit or barrier |
| 6.5 | Electrode surge protection (static, defibrillator) | **None.** No register mentions either. Note E §6.6 finds nothing specified |
| 6.6 | USB-C power lost during stimulation | **Only one consequence is covered:** the lost lockout record (R2 §4.2, C4). An abrupt end to a current ramp, or output from a collapsing rail, has no entry. It is `RISK-PWRSRC-01` in NP-PWRSRC-001, High, OPEN and BLOCKING, with no verification defined. That row also says pulling the cable is now the accepted way to stop a session when the app link is down, so this is a normal event |
| 6.7 | Which T1 pad-size error is unsafe | **None in the four.** R2 §4.7 says the area is unmeasured and that the pad's own hazards "are not entered". **A real pad smaller than declared is the unsafe one.** NP-FMEA-001 FMEA-M03-05 says so: "Electrode area declared larger than the physical electrode". NP-ART-001 §2.5 says the opposite ("A larger pad under-reports charge density"). The arithmetic agrees with the FMEA: a 20 cm² pad declared as 25 cm² reaches 187.5 mC/cm² at the 150 cutoff (note F §7.5). EE and Safety to confirm; until then, no tolerance should be drawn from NP-ART-001's wording |

---

## 7. Contradictions and open items

| # | One side | Other side | Why it matters |
|---|---|---|---|
| X1 | The 42 °C surface limit is an interlock on the safety processor (note A §4.4, citing NP-HW-HUB-001 §7.2); R4 RISK-26 credits the safety processor's thermal module | It is a Class B response on the tile (note B §5 B, citing NP-HW-HEXTILE-001 §8.4.1) | Decides where every tile temperature signal goes. No wire reaches the safety processor today (`OI-FMEA-06`) |
| X2 | RISK-26's cause is lost fan airflow (R4 §2; R2 §3) | The fan is not in the tile heat path, and the cause is a covered helmet (GEOM §4 G07; note A §7) | The fan alert does not reach the real cause. Likelihood needs re-scoring (`OI-SINK-04`) |
| X3 | The safety processor has no watchdog (R4 §2.3, citing `OI-RISK2-05`) | The watchdog was built 2026-09-25 and `OI-RISK2-05` closed (R2 §4.3.2 C2b, §7) | R4 is stale. Its RISK-SHELL-03 reasoning did not assume a watchdog |
| X4 | `SEAT#` opening cuts the cluster with no added delay (REQ-SKT-04, R4 §2) | `SEAT#` needs debounce so a false reading does not stop a session (RISK-18, `OI-HEXTILE-08`) | A contact flicker will drop a cluster (inf). Safety wins by design; the availability cost has no owner |
| X5 | RISK-20 covers about 80 carbon-fibre socket rims (R4 §2; R2 §3) | Those rims are glass-filled plastic; only the outer bowl's seat is carbon fibre (note D C-02) | Changes where the finish limit applies (`OI-RISK4-05`) |
| X6 | Socket plugs are "tethered/retained" (GEOM G03-02, original text) | No tether: a removed plug goes in the case (GEOM correction; note D §4.3) | Use the correction |
| X7 | `ALERT#` reaches the safety processor (note C §6.1) | `ALERT#` ends at the hub's main processor, and the safety processor has no pin for it (note A §2, §4.1, §5) | If any thermal control counts on it, it does not exist (inf) |
| X8 | Photic driving refused at 3 to 30 Hz (R4 RISK-HUB-04) | Refused at 1 to 65 Hz (note E §6.4) | R4 is stale |
| X9 | R2 §5 lists the new hazards as HEX-01, SHELL-01 to -03, HUB-01 to -03 | R3 and R4 also hold HEX-02, HEX-03, SHELL-04, SHELL-05, HUB-04, HUB-05 | A designer who reads only the index misses six entries |
| X10 | Tile face limit 42 °C (all registers) | Module face about 45.5 °C at the 1.0 mm bezel (note D §5.5, citing NP-THERM-BEZEL-001 §4.5) | Conditions behind the 45.5 °C were not checked here. Thermal to reconcile |

**Open items that hold up a control in this checklist**

| Area | Items |
|---|---|
| Light enable chain | `OI-HUB-C22`, `OI-HUB-C23`, `OI-FWHUB-11`, `OI-SHELL2-15` |
| Heat | `OI-RISK3-05`, `OI-RISK4-02`, `OI-SHELL2-11`, `OI-GEOM-FMEA-01`, `OI-SINK-04`, `OI-FMEA-06`, `OI-FWTILE-01` |
| Tile dose and drive | `OI-HEXTILE-02`, `-07`, `-12`, `-26`, `-27`, `-30`, `OI-RISK3-02` |
| Electrical stimulation | `OI-CHARGE-07`, `OI-RISK2-06`, `-07`, `-09` to `-12`, `OI-CVNSHW-03`, `OI-SWCI-34`, `OI-ART-11` |
| Power and isolation | `OI-PWRSRC-10`, `OI-PWRSRC-11` |
| Hazards never analysed | `OI-RISK2-02` (audio cup, nasal probe, ear clip, coil) |
| Mechanical | `OI-RISK3-01`, `-03`, `OI-RISK4-03` to `-05`, `OI-TSHELL2-02`, `OI-HEXTILE-08` |

**With no open item found in the sources read here:** the scalp-facing sensor's missing part and contact (note B §9.1);
the goggle, brainwave, driver and cap hazards missing from the registers; and electrode surge protection.

---

## 8. What is missing

1. **Hazard entries** for goggles (A10), brainwave stimulation, the T2 driver (A16) and the T2 cap (A17), and analysis for
   A11, A12, A13 and A15. Boards for these have no register to be checked against.
2. **Hazard rows** for shock and leakage, electrode surge, power loss during stimulation, bowls open during a session, and
   wrong pad size.
3. **Numbers:** pull-up and pull-down values, the time allowed from fault to feed-off, the seating hold-off time,
   per-board heat budget, seam length, hub ingress rating, tile conductor sizes, and hand force on the clamp.
4. **Measured electrode areas.** Every charge ceiling divides by one, and all three are provisional.
5. **A link from each register control to a schematic net.** Few register rows name a net; RISK-SHELL-01, -03 and
   -05 do.
6. **The firmware FMEA as a hardware source.** NP-FMEA-001 credits hardware backstops: a thermal fuse near 70 °C on the
   *retired* zone module (FMEA-M04-02, -04) and a schematic check of pin assignments (FMEA-M01-03, FMEA-M08-04). Only
   those rows and FMEA-M03-05 were looked up. It needs the same review as these four.

---

## 9. Check record and reading record

**Checked back, 2026-12-25.** A script looked for the figures and wording of each item on the cited source line. All 33
checks passed.
- **30 checklist rows:** 1 to 4, 7, 10, 12, 14, 17, 18, 21, 23, 25, 30 to 34, 36 to 39, 41, 43, 49, 50, 52, 53, 54, 60.
- **10 claims in sections 5 to 7:** 6.1, 6.2, 6.3, 6.6, 6.7 (both sides), the missing scalp sensor, the tile throttle, the
  light-sensor range, and X10.
- **Not re-checked:** the other 31 rows, which were written straight from the source text. The check proves that the
  words are there. It does not prove that the "board or part" column or a status is right: those are my reading.

**Tier column.** The registers rarely state a tier. "T1 and T2" on tile, shell and hub rows is inferred from the shared
platform (CLAUDE.md §1). T2 on neck-stimulation and coil rows is stated.

**Read**
- The four registers, apart from their revision histories (R2 §8, R3 §5, R4 §5).
- Note A §4 and §7; B §5 B and §7; C §6.1 to §6.3 and §7; D §4.1 to §4.3 and §7; E §6.3 to §7; F's "safety limits"
  sections and §7. The rest of the notes was searched by keyword, not read.
- Single rows only: NP-FMEA-001 (M01-03, M01-05, M03-05, M04-01 to -04, M08-04), NP-PWRSRC-001 (its risk table),
  NP-ART-001 line 290, NP-HW-HEXTILE-001 line 282, NP-TOOL-SHELL-002 (`OI-TSHELL2-02`).

**Not read:** the requirement documents the registers cite (NP-HW-HUB-001, NP-DRV-SHELL-002, NP-FW-CVNS-001 and others),
the rest of NP-FMEA-001, and the unscored hazard lists in section 7 of each accessory document.

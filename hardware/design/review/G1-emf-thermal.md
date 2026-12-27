# G1: EMF shielding, active cancellation, cavity and dome heat path (review notes)

**Written:** 2026-12-25, session R1. **Tree read:** `main` at `b24d0dc0c`. The six source documents named in the task are identical in the local `origin/main` ref.

**Read these rules first**

- Every dB figure is a **design target or a calculation, never a measurement**. `EMF-1` has not run.
- "Layer" (EMF L1, L2, L3, L5) means a shield layer. "Inner bowl" and "outer bowl" are the two shells. In `NP-HEX-ZM-001` and `NP-DRV-SHELL-002`, plain "L1" often means the **inner bowl**, not EMF Layer 1.
- **Layer 4 (absorber) is deleted.** Its number is held. Do not renumber, and do not draw it.
- *(inference)* marks a conclusion or calculation of this review. *(outside source)* marks something not from this repository.

**Short names:** SINK = `NP-THERM-SINK-001` · BIB = `NP-BIB-EMF-001` · CAV = `NP-EMC-CAV-001` · HWD = `hardware-detail.md` · SHELL2 = `NP-DRV-SHELL-002` · COOL = `NP-THERM-COOL-001` · HEXZM = `NP-HEX-ZM-001` · GEOM = `NP-HELMET-GEOM-001` · BOWL = `NP-THERM-BOWL-001`. Notes C, D, E and F are the sibling files in this folder.

## 0. What matters most

1. **A single 100 µm graphite film, as sold, does not meet the spreader requirement.** The model assumes 1500 W/m·K; the maker lists 700. That gives about 0.10 W/K against the required 0.18, and about 4 tiles instead of 10 (§5.3).
2. **The thermal via has no buildable design.** It is modelled as copper, specified as filled polymer, and must cross the gap between two bowls that separate. Eighty copper rods would weigh about 1 kg and appear to conflict with the fluxgate rule *(inference)* (§5.2).
3. **The shell's electrical reference is contradictory.** One paragraph ties the shield to system ground at ≤ 50 mΩ and also calls it the driven DRL shield. Both cannot be true (§3.4).
4. **The active cancellation hardware cannot be drawn.** Only "3-axis fluxgates" and "3 orthogonal coil pairs" exist. No part, count, position, current, driver or interface is specified (§3).
5. **`OI-SINK-10` is a small thermal question with a possibly large mass answer.** The move costs 0.2 K. Holding the exterior with solid carbon fibre would add about 600 g *(inference)* (§6).

## 1. Parts

### 1.1 Shield stack (all on the outer bowl; one outer bowl per helmet)

| Part | Qty | Material and size | Part number | Target | Cite |
|---|---|---|---|---|---|
| EMF L1, structural shell | 1 | CFRP 2.5 mm | not specified | 30–50 dB RF | HWD §4.3; GEOM §2 |
| EMF L2, magnetic liner | 1, unbroken | Mu-metal 0.2 mm in a PETG laminate, 0.5 mm total | not specified | 15–25 dB ELF magnetic | HWD §4.3; GEOM §2 |
| L2 edge sealant | all cutout edges | Silicone RTV | not specified | none | HWD §4.3 |
| EMF L3, inner liner | 1 | Palladium-coated polyester 0.1 mm. **Not silver** | not specified | 40–60 dB RF | HWD §4.3; GEOM §2 |
| EMF L4, absorber | **0, deleted 2026-09-23** (`REQ-CAV-04`) | none | none | none | CAV §8.2 |
| EMF L5, port filters | One set each for USB-C and accessory ports; count not specified | not specified | not specified | 30–50 dB | HWD §4.3 |
| Combined target | | | | 35–45 dB ELF magnetic, 40–60 dB RF | HWD §4.3 |

Only one part may ever return to the L4 station: a thin ceramic-filled pad, volume resistivity ≥ 10¹² Ω·cm and µr ≤ 1.01 (`REQ-CAV-03`, CAV §8.1). It returns only if the clamp plungers cannot cover the ±0.80 mm tolerance stack (`OI-EMCCAV-08`).

### 1.2 Seams, bonds and openings

| Part | Qty | Material | Status | Cite |
|---|---|---|---|---|
| Labyrinth rim lip | 1, full rim | Part of the outer bowl, ≥ 2× overlap | decided | HEXZM §5.3(a) |
| Conductive bead along the lip | 1, continuous | Conductive elastomer; grade and section not specified | needed; continuity is critical (§4.2) | HEXZM §5.3(a); CAV §10 `OI-EMCCAV-16` |
| Shield bond contacts | At the four latches; fingers per latch not specified | Hard-gold BeCu spring fingers, or conductive elastomer; ≤ 50 mΩ | target | HEXZM §5.3(b) |
| Mu-metal chimney collar at the posterior boss | 1 | Mu-metal, length/diameter ≥ 3–5 | leakage unmeasured | COOL §6.2, `OI-THCOOL-06` |
| TMS window | 1, T2 bowls | Non-conductive CFRP; mu-metal routed around it | size and position not specified | HWD §4.3 D3; note D §4.5 W-1 |

### 1.3 Active cancellation

| Part | Qty | Material / part | Where | Cite |
|---|---|---|---|---|
| Fluxgate magnetometers | "3-axis"; sensor count not specified | No part selected | Inner bowl, in the socket-wall station | HEXZM §5.3(c) |
| Helmholtz coils | 3 orthogonal pairs, so 6 windings *(inference)* | Conductor, turns and resistance not specified; copper is assumed in analysis | Outer bowl | HEXZM §5.3.1; BOWL §4 |
| Coil formers | not specified | not specified | Outer bowl; add local thickness; geometry fixed after calibration | GEOM §2; HEXZM §5.3(c) |
| Coil drivers | not specified; 3 channels if each pair is in series *(inference)* | not specified | Board not stated (§3.3) | BOWL §4, §5.1 |
| Fluxgate front end | not specified | not specified | Board not stated | searched, none found |
| Fluxgate/coil harness | 1 | Bend radius ≥ 25 mm | Through the posterior boss | SHELL2 §4.3; note C §5.3 |

### 1.4 Heat path

| Part | Qty | Material and size | Status | Cite |
|---|---|---|---|---|
| Thermal via ("BN boss") | 1 per socket, 80 modelled | Copper r 4 mm (analysed) **or** BN-filled polymer, k 1–10 (specified) | unresolved, `OI-SINK-08` | SINK §2.1, §15 |
| Exterior spreader | 1, over the dome | Pyrolytic graphite, ≥ 100 µm **and** ≥ 0.18 W/K in-plane | required (`SINK-D-4`), BLOCKING (`OI-SINK-01`) | SINK §4 |
| Spreader overwrap and bond | 1 | Dielectric film; type and thickness not specified | open | SINK §7 |
| Hub heatsink for tile heat | **0** | "none is to be specified" | `SINK-D-2` | SINK §13 |
| Gap pads | One per tile if adopted | Must be electrically insulating and non-magnetic | not decided | COOL §6.9.1; note D §5.5 |

**None of the shield stack or active parts has a BOM line** in `NP-COST-001`. The only cost figure in the record is +$6 per headset for palladium over silver (BIB §7.0, `OI-BIBEMF-07`).

## 2. Dimensions, thicknesses and stack position

Note D §3 has the full scalp-to-exterior stack. These are the rows this review adds or qualifies.

| Order, inside to outside | Thickness | Tolerance | Cite |
|---|---|---|---|
| Fluxgate body, inside the inner-bowl socket wall | Must fit 2.0–2.5 mm. **Fit unverified** | ±0.2 | HEXZM §5.3(c) item 4; GEOM §2 |
| Gap between bowls | 5–7 mm, under review | ±0.5 | GEOM §2 |
| EMF L4 station | **0** (was 3.0) | none | GEOM §2 |
| EMF L3 palladium-polyester | 0.1 mm | not specified | GEOM §2 |
| EMF L2 mu-metal and PETG | 0.5 mm | ±0.1 | GEOM §2 |
| EMF L1 CFRP | 2.5 mm | ±0.3 | GEOM §2 |
| Spreader bond line | not specified; "micrometres to tens of micrometres" assumed | not specified | SINK §7.1(2) |
| **Graphite spreader** | ≥ 0.10 mm in the document; about 0.2 mm or more with catalogue film *(inference, §5.3)* | not specified | SINK §4 |
| Dielectric overwrap | not specified | not specified | SINK §7 |

- **The graphite is the outermost functional layer.** It sits outside the CFRP, outboard of every shield layer (SINK §7.1). No radial stack includes it.
- **What it adds:** 0.1 mm of film, plus an unspecified bond and overwrap. For early CAD, reserve 0.5 mm outside the CFRP *(inference: a placeholder, not a derived figure)*.
- **Mass:** 27 g over the current dome, 28 g before the re-loft (SINK §7). The model uses a density of 2100 kg/m³, so a real film may differ (§5.3).
- **Dome area:** gross 1299 cm² (was 1354); effective rejecting area 1125 cm² (was 1180). The difference is 174 cm² of deductions: ears 100, hub 54, Boa dial 20 (SINK §3.2, §3a).
- **Radial total:** 27–32 mm, was 30–35 (HWD §4.3). Via length: about 29 mm, was 32 (SINK §2.1).
- **Cavity:** 23–29 mm of air and dielectric between the scalp and L3 (HEXZM §5.6.1). CAV §2's 26–32 mm scalp-to-conductor figure still includes the deleted 3 mm.
- **Coil formers:** no width, height or position. "Local thickness only" (GEOM §2).
- **Posterior emboss (`BOSS-1`):** projects outward, no deeper than the connector stack needs, including ±0.4 mm lateral and ±0.5 mm axial tolerance (HEXZM §5.3(c)). The spreader must cross it or stop short of it.

## 3. Electrical interfaces

### 3.1 Coils

| Item | Value | Cite |
|---|---|---|
| Arrangement | Three orthogonal pairs, large and enclosing, on the outer bowl | HEXZM §5.3.1 |
| Position in the stack | Not settled. BOWL §3.1 puts them on the bowl's **inner** face; SINK §7.1 says the position relative to the mu-metal is not in the record | §7, G1-03 |
| Drive current, turns, conductor, resistance, inductance | not specified | BOWL §4 |
| Drive type | Not specified: voltage or current (`OI-THBOWL-01`) | BOWL §5.1, §8 |
| Loop bandwidth | not specified | SINK §7.1 |
| Coil temperature | −10 to about 44 °C across the ambient envelope, with 1 W of coil loss | BOWL §4, §6 |
| Coil power | not specified; analysis sweeps 0–2 W, about +1.2 K per W | BOWL §4, §8 |

**Drive type matters now.** Under voltage drive, copper drift limits the feed-forward path to 14.2 dB in the worst envelope case and 28.2 dB within one session. Under current drive, resistance drops out at first order, but the driver needs about 24 % extra voltage headroom (BOWL §5.1, §5.3). **Recommendation *(inference)*: design a current-mode driver.** It removes the largest known drift term and also measures coil resistance.

### 3.2 Fluxgates

- Location: inner bowl, "inside the socket wall + FPC channel" station, never in the gap (HEXZM §5.3(c)).
- Part, package, count, output type (analog or digital), supply, sample rate and noise: **not specified.**
- Sampling must be phase-locked with the EEG frame and must avoid bus edges (`REQ-EMI-03`, SHELL2 §9.5).
- The allowed field from the LED bus at the sensor is not set (`OI-SHELL2-07`).

### 3.3 Which board owns each circuit

| Circuit | Owner | Basis |
|---|---|---|
| Cancellation control loop | Hub controller | Both harnesses "route to the hub controller" (HEXZM §5.3(c)) |
| Coil drivers | **Not stated.** Hub PCB is the best reading *(inference)* | `NP-PWRSRC-001` §4.4 books the coils in the hub's 6–8 W; returns star at the Hub PCB (SHELL2 §4.3) |
| Fluxgate front end | **Not stated.** Hub PCB or PAN | none found |
| DRL amplifier for the shell | **Not stated** | Note E §6.1 |
| L5 port filters | Hub, at the ports *(inference)* | HWD §4.3 names the ports |

**Boss contacts.** The fluxgate/coil group has its own contacts and its own return, joined to the others only at the Hub PCB star point. It may never share a return with LED power; otherwise the coil current corrupts its own sensor's reference (SHELL2 §4.3). This must be fixed before `MECH-1` cuts the boss. Three series pairs need at least 6 coil contacts *(inference)*; the fluxgate count is unknown.

### 3.4 Ground and DRL bond: do not draw yet

- HWD §4.3 bonds the shell to the EEG DRL **output**. That is a driven node.
- HEXZM §5.3(b) says the shield must "stay referenced to hub/system ground", through latch contacts at ≤ 50 mΩ, and says this makes it the driven shield.
- **These are different nets.** Built literally, they short the DRL amplifier's output to system ground *(inference)*. EE must choose one before the latch contacts, boss pins or DRL circuit are drawn.
- The bond point, series resistor and current limit are not specified (note E §6.1).
- If the shell is driven, the user can touch a patient-connected conductor on the outside. Its insulation and leakage need a safety review *(inference)*.
- **How L1, L2 and L3 connect to each other is not specified.** The PETG around the mu-metal is an insulator, so contact cannot be assumed *(inference)*.
- **Fixed rule:** the shell, shield stack, mu-metal and any DRL-driven structure may not carry LED or stimulation return current (`REQ-EMI-08`, SHELL2 §9.4).

### 3.5 Firmware behaviour the hardware must support

- Cancellation gates off 5 ms before each TMS pulse and holds for 50 ms (CLAUDE.md §4.2; note F).
- An adaptive notch at the stimulation frequency, and synchronous coil subtraction from EEG (HWD §4.3).
- Prediction uses **measured** photodiode and dose data, not commanded current (`REQ-EMI-05`).
- Recalibration runs when the module map changes (`REQ-EMI-11`). It has no temperature trigger (`OI-THBOWL-02`) and no impact trigger (`OI-BIBEMF-06`).

## 4. Keep-outs and openings

### 4.1 Table

| Feature | Rule | Cite |
|---|---|---|
| Mu-metal | One unbroken piece on the outer bowl. No butt joints; none on the inner bowl | HEXZM §5.3(d) |
| Posterior boss | The only aperture through the stack for wiring. Do not add a second | SHELL2 §4.3 |
| Boss and coil formers | The emboss must not intersect a former | HEXZM §5.3(c) |
| Forming the mu-metal | Drawing it over the emboss work-hardens it, and it cannot be re-annealed after lamination | HEXZM §5.3(c) |
| TMS window | No conductor over it, **including the graphite film** | SINK §7.1(3), `OI-SINK-09` |
| T1 bowls | Laid up without the window; every T2 bowl has it | Note D §4.5 W-1 |
| Rim slot | Current text: ≤ 2.5 mm (λ/20 at 6 GHz). Proposed: **2.10 mm** at 7.125 GHz, as a maximum discrete opening | HEXZM §5.3(a); `OI-EMCCAV-16` |
| Inner bowl | No added conductor (guard pour, ferrite, shield can) without fluxgate requalification | `REQ-EMI-10` |
| Fluxgate keep-out | None specified; whether one is needed is open. If set, it is a planform area, not a gap dimension | HEXZM §5.3(c) item 3; `OI-EMCCAV-11` |
| Gap pads | Electrically insulating and non-magnetic | COOL §6.9.1 |
| Switching converters | Keep outside the envelope. The 24 V boost stays on the Hub PCB unless the cavity analysis is redone first | CAV §3, §3.1 |
| Vents | Do not draw any through the shield | Note D C-13 |
| Dome covering | Nothing insulating over the dome (§5.4) | SINK §11 |

### 4.2 The seam decides RF performance

- The stack is limited by its openings, not its layers (BIB §7.6).
- Calculated for external 6 GHz Wi-Fi: with a **continuous** bead and only small openings, the internal field limit holds with 16.0 dB to spare at the reference field. With the bead missing or lifted, a continuous 2.5 mm slot **fails by 18.6 dB** (CAV §10 `OI-EMCCAV-06`, `-16`).
- So the bead groove, its compression and its service replacement are critical features. Rim finish of Ra ≤ 1.6 µm is open and blocks tooling (`RISK-20`, BIB §7.6).
- **What the bead touches is not stated.** The inner bowl is unshielded polymer and may not gain conductors, so there is no obvious conductive surface opposite the bead *(inference)*. Resolve this before drawing the lip.
- The helmet mouth, where the rim meets hair and scalp, is a second path nobody has bounded (`OI-EMCCAV-18`).

### 4.3 Cavity limits

| ID | Requirement | Cite |
|---|---|---|
| `REQ-CAV-00` | Band of concern: 420 MHz – 3 GHz | CAV §4.2 |
| `REQ-CAV-01` | Field ≤ 0.5 V/m peak at the electrode plane, session active, bowls closed, head phantom fitted | CAV §5.1 |
| `REQ-CAV-02` | Loaded Q ≤ 20 at every mode, head phantom fitted (≥ 26.2 dB) | CAV §5.2 |
| `REQ-CAV-03` | Anything at the L4 station is insulating and non-magnetic | CAV §8.1 |
| `REQ-CAV-04` | L4 deleted, with the 3 mm re-loft binding | CAV §8.2 |

The wearer's head does the damping: 49.8 dB calculated, giving a loaded Q of 1.32. The absorber supplied 0.26 dB (CAV §6.3, §6.4). The sources are the 18 cluster controllers and the LED drivers, not the radios (CAV §3). `REQ-CAV-01` rests on an assumed 60 dB of amplifier RF immunity that has not been measured (`OI-EMCCAV-01`).

## 5. Heat path

### 5.1 The path

Tile junction → via → outer bowl → spreader → room air. The via carries about 90 % of tile heat (SINK §3a). The shell's outside surface is the heatsink: **1.14 K/W**, band 0.87–1.66 (`SPEC-SINK-01`). A hub heatsink adds no tiles, and losing the fan changes nothing on this path (SINK §2.3, `SPEC-SINK-03`).

| Budget at 25 °C room | Value | Cite |
|---|---|---|
| Face limit | 42 °C, so 17.0 K in total | SINK §2.2 |
| Used by the wearer's own heat, all tiles off | about 6.2 K (5.5 W) | SINK §6 |
| Per-tile via resistance used by the model | 4.29 K/W | SINK §10 |
| Library-floor drive | 1.3 W per tile | SINK §8 |

### 5.2 The via is not a buildable part yet

- **Its resistance is fitted, not designed.** The model back-solves it so that the network reproduces an earlier study's export figure (`scripts/check-thermal-multitile.ts`, `calibrateVia`).
- **Material *(inference, calculated here)*:** a 29 mm rod of 4 mm radius is 1.4 K/W in copper, 58 K/W at k = 10 and 577 K/W at k = 1. The polymer specified in GEOM §3.2 cannot do the job the thermal results assume.
- **Mass *(inference)*:** 80 such copper rods weigh about 1.04 kg (13 g each). SINK §2.2 rejects a copper trunk to the hub because one light enough to wear drops too much heat, but no passage read here totals the vias' mass.
- **Shielding *(inference)*:** copper rods in the inner bowl appear to conflict with `REQ-EMI-10`. If they pass through the outer bowl they also make up to 80 holes in mu-metal that must stay unbroken.
- **If they stop at the bowl's inner face,** the shell under a bare 4 mm footprint adds about 102 K/W *(inference, no spreading credit)*. Heat would have to be spread on the **inner** face too, and no document has such a part.
- **The joint:** the bowls separate for service, so each via needs a contact that opens and closes. None is specified. COOL §3 says about 90 % of the via path's resistance is contact and spreading, not metal.

### 5.3 The spreader requirement and the film disagree

`SPEC-SINK-04` asks for in-plane conductance (Σk·t) ≥ 0.18 W/K, "i.e. bare shell + ≥ 100 µm" of film (SINK §4). The bare shell gives 0.031. The film must therefore supply about 0.15 W/K, which at 100 µm needs **1500 W/m·K**, the value hard-coded in `scripts/check-thermal-sink.ts`.

*(Outside source, datasheet text read)* [Panasonic's PGS datasheet](https://industrial.panasonic.com/cdbs/www-data/pdf/AYA0000/AYA0000C59.pdf) (EYG, 27-Dec-22) lists **700 W/m·K at 100 µm**, **1000 at 70 µm**, 1350 at 40 µm and 1600 at 25 µm, "for reference, not guaranteed". Densities are 0.85, 1.21, 1.80 and 1.90 g/cm³, against the model's 2.1. **The datasheet is marked Discontinued**, so choose a film still in production and use its own figures. Thicker graphite film conducts less per millimetre.

Rerun on a scratch copy of the project's model, with only the film changed *(inference)*. Conditions: 25 °C room, current geometry, 1.3 W per tile.

| Film | Σk·t, W/K | Tiles held | Watts at 6 tiles | Face at 6 tiles |
|---|---|---|---|---|
| None | 0.031 | 1 | 4.6 | 49.2 °C |
| 100 µm at 1500 (as documented) | 0.181 | 10 | 8.8 | 40.9 °C |
| **100 µm at 700 (as sold)** | **0.101** | **4** | **7.2** | **42.9 °C** |
| 2 × 100 µm at 700, or 2 × 70 µm at 1000 | 0.171 | 10 | 8.6 | 41.0 °C |
| 3 × 70 µm at 1000 | 0.241 | 11 | 9.6 | 40.1 °C |

- **Design to the 0.18 W/K figure, not to "100 µm".** With catalogue film, two sheets of either size reach 0.171 and still hold 10 tiles in the model; meeting 0.18 takes a third. Thinner sheets also meet it: 3 × 40 µm (0.193) or 4 × 25 µm (0.191) *(inference)*. The bond between sheets must be thin.
- More film also conducts more electricity. The coil clearance assumes a film sheet conductance ≤ 250 S (SINK §7.1). Check the chosen stack against it: the datasheet's 10 000 S/cm (20 000 at 25 µm) puts 3 × 100 µm at 300 S, over that bound, and 3 × 70 µm at 210 S, 4 × 25 µm at 200 S and 3 × 40 µm at 120 S, under it *(inference)*. The looser 20 dB target allows 603 S.
- Cost, mass and thickness in SINK §7 need redoing for the real film.

### 5.4 Limits the path depends on

- **Nothing may cover the dome.** At 6 tiles with the documented film, the face reaches 42 °C when 64 % of the dome is covered. Fan speed cannot detect that; the face NTC can (SINK §3a, §11).
- **Room temperature.** With the documented film the ceiling falls from 10 tiles at 25 °C to 4 at 30 °C and 2 at 35 °C (SINK §8).
- **6.25 W per tile is never admissible,** with any film or sink in the tested range (SINK §10).
- **The surface coefficient is a textbook estimate.** Across its plausible range the ceiling moves from 4 to 25 tiles. `THERM-1b` has not run (SINK §10).
- **The film must stay attached.** After calibration, delamination or a gouge also shifts the coil calibration (SINK §7.1).

### 5.5 Without the spreader

The shell becomes 80 separate hot spots. The ceiling is **1 tile** at 25 °C and **0** at 30 °C and above. At 6 tiles the face reaches 49.2 °C, and the budget is 4.6 W (SINK §8, §8.1, §9). SINK's own words: "the bare-shell column is not an operating design" (`SINK-D-4`).

## 6. `OI-SINK-10` in plain words

**What happened.** Deleting the 3 mm absorber left a gap. Filling it with still air would have made cooling worse, so the whole outer bowl moved 3 mm inward. That shortened the path outward, but it also made the helmet slightly smaller, and the outside surface is what sheds the heat.

**What it changes** (SINK §3a; model results, not measurements):

| | Before | After |
|---|---|---|
| Heat-shedding area | 1180 cm² | 1125 cm² (−4.6 %) |
| Shell heatsink | 1.08 K/W | 1.14 K/W |
| Face temperature, 6 tiles | 40.7 °C | 40.9 °C |
| Share of the dome covered before 42 °C | 72 % | 64 % |
| Tiles without a spreader | 2 | 1 |
| Tiles with the documented spreader | 10 | 10 |

The smaller surface costs 0.19 K. Removing the foam gives back 0.02 K. No safety limit moves, and the face sensor still protects the wearer.

**The choices**

| Choice | Gain | Cost |
|---|---|---|
| **A. Accept the smaller shell** | Slimmer by 3 mm all round; no rework; matches the current stack | 0.2 K, and less tolerance for a covered dome |
| **B. Keep the original outside, move only the inside** | Recovers up to about 0.2 K and the 72 % margin | A bowl 3 mm thicker. In solid carbon fibre that is about **600 g** *(inference: 398 cm³ at an assumed 1.55 g/cm³)*. A light core weighs far less, but adds thermal resistance the via must cross. Reopens the shell tooling scope |
| **C. Wait for `THERM-1b`** | A measured answer | The outer shape stays open while CAD proceeds |

**What the principal decides:** whether 0.2 K and the covered-dome margin are worth a thicker, heavier bowl. Deleting the absorber is **not** being reopened. A draft question is ready at `docs/human-input/oi-sink-10-reloft-thermal.md`; it is not recorded as answered.

**Recommendation *(this review)*: A.** The spreader is worth about 8 K at 6 tiles, some 40 times this effect. The film shortfall in §5.3 alone costs about 2 K, ten times as much. Settle those first.

**For CAD now:** keep the outer loft offset as one parameter, with 0 and +3 mm as its two values.

## 7. Contradictions

| ID | Conflict | Use for now |
|---|---|---|
| **G1-01** | **Shield net.** DRL output (HWD §4.3) against hub/system ground (HEXZM §5.3(b)). Note D §4.1 L-3 carries both as "decided" | Neither. EE decides; no open item yet (§8) |
| **G1-02** | **Film.** ≥ 0.18 W/K against "≥ 100 µm" (SINK §4). Catalogue film meets the second and not the first. Note D §1.5 and §5.5 repeat "met by ≥ 100 µm" | 0.18 W/K; no open item yet (§8) |
| **G1-03** | **Coil position.** Inner face of the bowl (BOWL §3.1) against "not stated relative to the mu-metal" (SINK §7.1) | Open. It decides whether formers use gap space or exterior space |
| **G1-04** | **Via material.** Polymer (GEOM §3.2) against copper (SINK §2.1). Same as note D C-11 | Open, `OI-SINK-08` |
| **G1-05** | **Via resistance.** 0.0059 m²K/W (SINK §5) against 0.0096 (COOL §3) | 0.0059 when quoting SINK results; say which |
| **G1-06** | **Via against the shield.** Copper vias through both bowls against `REQ-EMI-10` and an unbroken mu-metal liner *(inference)* | Open; no open item yet (§8) |
| **G1-07** | **Where the via ends.** Hub heatsink (COOL §6.7, `NP-TOOL-HUB-001` §2) against the outer bowl (SINK `SINK-D-2`). Same as note D C-12 | Outer bowl |
| **G1-08** | **Coil heat.** Hub (`NP-PWRSRC-001` §4.4) against the outer bowl (HEXZM §5.3.1). Same as note D C-14 | Windings on the bowl; driver loss wherever the driver sits |
| **G1-09** | **Outward resistance.** 0.335 m²K/W (CAV §8.2), 0.350 or 0.355 (SINK §3.1; BOWL §2). They differ in the foam and surface-film assumptions. Note C §6.5 quotes 0.393 from an older study, which predates the deletion *(inference)* | 0.335 for the decision record; run the SINK model for design |
| **G1-10** | **Effect of the deletion.** "Best available" per unit area (CAV §8.2) against slightly worse at the scalp (SINK §3a) | SINK §3a, the only model with an exterior area |
| **G1-11** | **Rim slot.** "Continuous slot ≤ 2.5 mm" (HEXZM §5.3(a)) against a finding that a continuous 2.5 mm slot fails (`OI-EMCCAV-16`). Note D P-1 carries the old wording | Continuous bead; discrete openings ≤ 2.10 mm |
| **G1-12** | **`OI-THCOOL-06`.** BIB §7.2 calls it closed; COOL reopened it on 2026-09-20 | Open and BLOCKING `MECH-1` |
| **G1-13** | **"Hub thermal path" for 6–8 W.** That budget includes coils (G1-08), so the hub figure is not purely hub heat | Re-derive once the driver is designed |

Note D's stack, its ±0.80 mm clamp figure, its spreader summary and its reading of `OI-SINK-10` otherwise agree with the sources. Note C §6.4's `REQ-EMI` table matches SHELL2 §9.

## 8. Open items that block a schematic, layout or CAD part

| ID | What is open | Blocks |
|---|---|---|
| `OI-SINK-01` (BLOCKING) | Spreader part, cost, lamination, edge treatment, ingress | Outer-bowl exterior CAD; BOM |
| `OI-SINK-08` | Via material | Tile heat pickup, socket, inner bowl, gap contact |
| `OI-SINK-09` | Film cut-out at the TMS window | Film outline on T2 bowls |
| `OI-SINK-10` | 3 mm inward move | Final outer loft |
| `OI-THBOWL-01` | Coil drive type and conductor | Coil driver schematic; former CAD |
| `OI-THBOWL-02` | Calibration has no temperature trigger | Whether a coil temperature sensor is needed |
| `OI-THBOWL-04` | Coil power unspecified and booked in the hub | Hub power and thermal budget |
| `OI-EMCCAV-11` | Fluxgate part, count, keep-out | Fluxgate schematic; inner-bowl pockets |
| `OI-SHELL2-02` | Boss contact groups | Boss connector and Hub PCB connector |
| `OI-SHELL2-07` | Allowed LED-bus field at the fluxgates | Cluster feed routing sign-off |
| `OI-THCOOL-06` (BLOCKING) | Mu-metal collar leakage | Posterior boss CAD |
| `RISK-20` (BLOCKING) | Rim finish Ra ≤ 1.6 µm | Rim, lip and bead groove |
| `OI-EMCCAV-16` | Bead continuity and slot wording | Lip depth and bead section |
| `OI-EMCCAV-08` | Plunger travel against ±0.80 mm | Clamp CAD; whether an L4-station pad returns |
| `OI-EMCCAV-09` | Gap dimension | Both bowls |
| `OI-UPG-05` | TMS window as layup or mould feature | T2 outer bowl |
| `OI-BIBEMF-04` | Whether magnetic immunity testing needs L2 | Any change to L2 |
| `OI-BIBEMF-05` | Whether active cancellation is worth its cost | Worth asking before the driver and formers are designed *(inference)* |
| `OI-BIBEMF-07` | No BOM line for the stack | Cost of every item in §1 |
| *Not raised* (G1-01) | DRL against system ground (G1-01) | DRL circuit, latch contacts, boss pins |
| *Not raised* (G1-02) | Film conductivity (G1-02) | Film selection |
| *Not raised* (G1-06) | Via mass, separable joint and shield crossing (§5.2, G1-06) | Via, socket and both bowls |
| `OI-FWHUB-73` | EEG chip's DRL amplifier is off in firmware; needs G1-01 answered first | DRL circuit |
| `OI-THCOOL-05` | Via interface resistance (contact, spreading, sink) | Via contact; close with `OI-SINK-08` and G1-06 |

The three marked *not raised* were drafted as open items on 2026-12-25 from this review, and the drafts were lost before they reached `main` (`G4-open-items.md` §3.2). They are cited here by finding number until each is raised in its owning document.

Tests that would settle figures here, none run: `EMF-1`, `EMF-1a` to `-1f`, `EMF-1-SINK-1`, `EMF-1-SINK-2`, `EMF-2`, `EMF-3`, `THERM-1b`.

## 9. What is missing

**Active cancellation**
- Fluxgate part, count, positions, output type, supply, noise and range.
- Coil diameter, spacing, turns, wire, resistance, inductance, maximum field and maximum current.
- Driver topology, supply rail, current limit, fault behaviour and board.
- Loop bandwidth, calibration method and residual-field target.
- Harness conductor count and boss pinout.
- A degaussing procedure for the mu-metal (`OI-BIBEMF-06`).

**Shield**
- Mu-metal grade, permeability, joining method and anneal state.
- Palladium-polyester supplier and surface resistance.
- How L1, L2 and L3 connect to each other and to the bond point.
- Bead material, section and compression, and the surface it presses on.
- L5 filter parts, values and leakage limits.
- TMS window outline and position.
- `EMF-1` method.

**Heat**
- A selected film, with conductivity, electrical conductivity, thickness, outline, seams on a double curve, bond, overwrap and edge finish.
- A via design: material, length, gap contact, contact force and shield crossing.
- Whether the film is bonded to the shield or left floating (SINK §7.1(2) leaves both open).
- Head-worn mass budget (note D §5.2: no document owns one).

**Not read for these notes:** `NP-THERM-COOL-001`, `NP-DRV-SHELL-002` and `NP-HEX-ZM-001` beyond the cited passages; BIB §5, §6 and §7.3; CAV §4, §5.4, §6.1–§6.2, §6.5 (searched only), §8.3–§8.8 and §9; the thermal studies SINK builds on. Gap dimensions (CAV §8.7) are taken from note D.

## 10. Figure check and reading record

**Checked against the source text, 27 figures, all found as quoted:**

| Source | Figures |
|---|---|
| SINK | 1180 cm²; 1125 cm²; band 0.87–1.66 K/W; ≥ 0.18 W/K; 28 → 27 g; face 40.9 and 49.2 °C at 6 tiles; 5.5 W idle; 4.29 K/W via; 10 / 4 / 2 tiles; +0.19 K |
| CAV | 49.8 dB head; fails by 18.6 dB; 16.0 dB margin; 2.10 mm at 7.125 GHz; ≥ 10¹² Ω·cm; ≤ 0.5 V/m |
| BOWL | 14.2 dB; 28.2 dB; 24.2 % headroom; +1.2 K per W |
| HEXZM | ≤ 50 mΩ; 23–29 mm |
| COOL | 0.0096 m²K/W; collar L/D ≥ 3–5 |
| HWD, BIB, SHELL2 | 27–32 mm; +$6 per headset; 0.393 m²K/W |

This shows that the figures are copied correctly, not that the sources are right. `check-thermal-sink.ts --validate` and `check-cavity-q.ts --validate` both pass. The scratch rerun in §5.3 reproduces the published bare and 100 µm rows (1 and 10 tiles; 4.6 and 8.8 W; 49.2 and 40.9 °C) before the film is changed.

**Read beyond the task's source list,** because the listed documents do not state the coil layout or drive: HEXZM §5.1–§5.3.1 and §5.6.1; BOWL §2–§6 and §8 in part; GEOM §2 rows; the draft `OI-SINK-10` question; note E §6.1. Total reading was somewhat over the 200 KB guide.

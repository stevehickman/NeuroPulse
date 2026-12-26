# G3: 1170 nm laser tile (T2-D) and the enclosure side of TMS (review notes)

**Written:** 2026-12-26, session R3

**Tree read:** branch `main-bx8b7l`, working checkout

**Status:** Read-only extraction. Not a controlled document and not a design. The controlled documents win over this file

**Purpose:** What the Home (T1) and shared design must leave room for, so that Pro (T2) parts are not shut out

**Read these rules first**

- *(inference)* marks a conclusion or calculation of this review. "Missing" means no source was found.
- Shielding dB figures are design targets, never measurements. `EMF-1` has not run.
- A T1 unit never enables a T2 modality, whatever is attached (`REQ-UPG-01`). The safety MCU owns every enable line (CLAUDE.md §4.2).
- Reserving space never means fitting T2 parts to T1. T1 carries "no populated T2 content", only what the shared tools make anyway (UPG §7.4 (1)).
- Note F §F6 holds the TMS coil's parts and electrical figures. They are repeated here only where the enclosure depends on them.

**Short names:** TMS = `NP-HW-TMS-001` · PTH = `NP-PWR-THERM-001` · PWR = `NP-PWR-BUDGET-001` · UPG = `NP-REG-UPG-001` · HEXZM = `NP-HEX-ZM-001` · HT = `NP-HW-HEXTILE-001` · DS = `NP-DRV-SHELL-002` · GEOM = `NP-HELMET-GEOM-001` · TS2 = `NP-TOOL-SHELL-002` · SINK = `NP-THERM-SINK-001` · CFD = `NP-THERM-CFD-001` · SES = `NP-SES-1064-001` · HWD = `hardware-detail.md` · LARGE = `hardware/design/cad/large/large-shape-report.md`. Notes A to G2 are the sibling files here.

## 0. What matters most

1. **Nobody has said how far the TMS coil is from the scalp, and it may decide whether the window is any use.** The window is in the outer bowl, so a coil on it sits about 27–32 mm plus the hair gap away from the scalp. The adequacy study compares fields at 20 mm from the coil. At the real distance the field is about 5 to 8 times weaker again *(inference, §3.3)*, on top of the 4.1× shortfall already recorded in `OI-PWR-02`.
2. **There is one window and seven possible targets.** No document gives its position or size (§3.2).
3. **T2-D has no hardware specification at all.** It is promised to fit the common tile and socket, but nothing checks that its power or heat can (§4, §5).
4. **The laser's heat does not fit the socket's heat path.** A tile at the socket's full 25 W would shed about 19–21 W, against about 2.4 W for one lone tile by the sink study *(inference, §5.1)*. "Own TEC and thermal path" is stated; where that path goes is not.
5. **The laser's enable line has no wire.** The safety MCU has a pin for it, but no cable, boss contact or socket contact carries it (§2.2). This is the same kind of gap as `OI-HUB-C25`.
6. **On the new large shape the coil lies over 8 to 11 of the 35 tiles** *(inference, §3.4)*. Tiles, controller boards and wiring under it are conductors in the pulse field, and no document sets a keep-out for them.

## 1. Parts

### 1.1 T2-D laser tile

| Part | What is recorded | Part number | Status | Cite |
|---|---|---|---|---|
| Laser diodes | 1170 nm, "laser diodes", 35–40 mm stated depth, ≤1,000 mW/cm² | none | Missing: count, power, package, beam shape, lit area | `modality-stack.md` §3 T2; `UC-220` |
| TEC | Stabilises the laser. Firmware target 0 = auto, 37 °C | none | Missing | HEXZM §4a; `np_hub_types.h` `np_mod_pbm_1170nm_params_t` |
| Laser driver | On the tile, not shared with LED tiles | none | Missing: "no successor spec yet" | HEXZM §4a; `CAD_PARTS_LIST.md` TILE-T2D |
| Monitor photodiode | Measures dose; ±15 % at 1000 mW/cm² | none | Stub, bench pending | SES §6.8 FAI-T2-05, §6.9 `OI-SES-T2-02` |
| TEC temperature sensor | Read once a second | none | Stub | SES §6.4; `OI-PBM-08` |
| Housing | The universal 40 mm tile body, no variant allowed | common mould | Decided | TH banner in note B §4; HEXZM §4a |
| Optical window | PDMS, >90 % at 660–1170 nm | common | Specified, not qualified (`OI-HEXTILE-12`) | GEOM §3.1 |
| Quantity per helmet | "T2 depth zones" | — | Missing (`OI-COST-03`) | `NP-COST-001` §OI table; CAD list |

`NP-HW-HEXTILE-001` puts T2-D "out of scope entirely (laser drive ≠ LED drive)", and no other document picks it up.

### 1.2 TMS, enclosure side

| Part | What is recorded | Status | Cite |
|---|---|---|---|
| TMS window (S2-F08) | One. Non-conductive CFRP patch in the outer bowl, mu-metal routed round it, on every T2 bowl including Pro Entry, on no T1 bowl | Material decided. Size, position, thickness and edge detail missing | GEOM §2, §3.3; TS2 §5.4 W-1; UPG §7.4 (2) |
| Graphite film cut-out | The heat-spreader film must not cover the window | Required, not yet in `SPEC-SINK-04` (`OI-SINK-09`) | SINK §7.1(3) |
| Coil housing | "Mates against TMS-WINDOW". Too large for the lattice; not a socket module | Envelope missing (`OI-PWRTH-09`) | CAD list TMS-COIL-HOUSING |
| Coil retention on the shell | "Nothing" | Missing (`OI-TMS-05`) | TMS §2 A15.6 |
| Cable and connector | Not the shared accessory-port connector | Missing (`OI-TMS-06`) | TMS §9 |

## 2. Electrical interface

### 2.1 Power

| Item | Value | Status | Cite |
|---|---|---|---|
| T2 peak, sized for the laser zone only | ~70–74 W device draw, 20 V/5 A (100 W) | Provisional: "Not trustworthy as stated" for T2 as a whole | HWD §4.5; PWR §5, §6 |
| T2 standard | ~44–46 W, 65 W contract | Same | HWD §4.5 |
| Share reaching the modules at T2 peak | ~60–66 W | Estimate | CFD §4 |
| Laser and TEC efficiency | 0.15–0.25 wall-plug, so 75–85 % is heat | Estimate | CFD §4; PWR §5 |
| Socket supply | 24 V on 3 contacts, 0.35 A each, 1.04 A in all, so about 25 W | Decided for LED tiles; not checked for T2-D | Note B §3; HT D-6 |
| Cluster cable supply | 2 × ~0.73 A = ~1.46 A, about 35 W | Sized on **T1** peak | DS §5.4 |
| Boost converter and boss power group | ~35 W, ~1.46 A | Sized on **T1** peak | DS §5.4 |
| TMS during a train | 176 W on a 48 V/5 A (240 W) contract | Conditional on `OI-PWR-02` (BLOCKING); the other answer is ~2,886 W | TMS §4; PTH §7, §9 |
| TMS inlet | On the TMS driver's own enclosure, not on the hub. Fallback: shared inlet if the applicator must be passive | Decided direction, turns on `OI-PWRTH-07` | PTH §11 PWRTH-D-7 |
| TMS with laser | Never together: `max()`, not `sum()`; together 243 W, which no PD class gives | Rule stated; no protocol check found | PTH §9 |

*(inference)* Three consequences:

- **The 24 V chain is short for T2.** 60–66 W at 24 V is 2.5–2.75 A, against 1.46 A. The boss contacts are fixed at `MECH-1`, so their power group is the part to size for T2 now. The boost converter can differ between hub builds.
- **One laser tile cannot draw T2 peak.** At about 25 W per socket, 60 W needs at least three sockets.
- **The socket caps the lit area.** At 1,000 mW/cm² continuous and 0.15–0.25 efficiency, 25 W lights about 3.8–6.3 cm² of a tile.

### 2.2 Signals

| Signal | Laser | TMS |
|---|---|---|
| Safety MCU enable bit | `NP_SAFETY_EN_PBM_1170NM`, bit 12 | `NP_SAFETY_EN_TMS`, bit 11 |
| Safety MCU pin (active-low, provisional) | PB7 | PB6 |
| Hub slot | 13 | 12 |
| Wire from that pin to the part | **Missing.** The 12-wire cluster cable has no spare wire (`OI-HUB-C25`), and the 20 socket contacts name no laser enable | **Missing.** What it must break (charger, gate drive or both) is not stated (note F second reading) |
| Other control | Drive power, dose and TEC temperature: firmware stubs, bus not stated. An I²C tile interface is assumed from the common socket *(inference)* | No trigger or control link. The 5 ms lead before each pulse needs a timing signal nobody specifies |
| Driver firmware | Stub (`np_mod_t2_stubs`) | Stub |

Sources: `firmware/safety_mcu/include/np_safety_config.h` lines 128–131; `np_safety_spi_proto_tests.c` lines 407–408; DS §5.2; `NP-FW-PBM1064-001` §10 `OI-PBM-07`, `-08`.

A laser tile could be cut by the ordinary cranial permit and its cluster's 24 V switch. That would cut the laser and the LED tiles together, and it is not the separate laser line the firmware defines *(inference)*. The tier gate acts on that separate line (UPG §7.7), so a laser that ran only on the cranial permit would escape it.

## 3. Mechanics and keep-outs: TMS

### 3.1 What the shell must do at the window

| Layer, outside in | At the window | Status | Cite |
|---|---|---|---|
| Graphite spreader film | Cut out | Required, not in the film spec (`OI-SINK-09`) | SINK §7.1(3) |
| CFRP shell (EMF L1) | Replaced by non-conductive CFRP | Decided | GEOM §2; HWD §4.3 |
| Mu-metal (EMF L2) | Routed round the window | Decided | GEOM §2 |
| Palladium liner (EMF L3) | **Not mentioned.** It is a conductor | Missing | No source found |
| Helmholtz coil formers | Must miss the window *(inference: windings are conductors)* | Missing | None |
| Inner bowl, tiles, cluster boards, clamps, copper vias | **Not mentioned** | Missing | None |

- **T1 and T2 share one mould.** Whether the window is a layup choice or a mould feature is `OI-UPG-05`, open and due before `MECH-1`. If it is a mould feature it "returns to the principal" (UPG §9).
- **It cannot be added later.** The outer bowl is never opened (UPG §4.2 (ii)).
- **The window is also a hole in the RF shield.** The seam rule keeps any residual slot to about 2.5 mm (λ/20 at 6 GHz, HEXZM §5.3). A window several centimetres across, with both L1 and L2 interrupted, breaks that unless the palladium liner continues across it, and a continuous liner is a conductor under the coil *(inference)*. No document weighs one against the other.

### 3.2 Which site?

The protocol format carries seven targets: left and right DLPFC, left VLPFC, ACC, MPFC, left and right M1 (`np_mod_tms_params_t`; `NP-NPPS-REF-001` §4.10). Left DLPFC is the default. The shell has "the coil site", singular. `modality-stack.md` ties FC3/FC4 to M1 targeting. One window serves one side and one region *(inference)*.

For CAD only, the nearest 10-20 sites on the large shape's inner face, in the frame of `large-shape.json` (x forward, y right, z up) *(inference: the shell treated as a head of its own size)*:

| Site | Position on the inner face, mm | Nearest proposed tile centres |
|---|---|---|
| F3 (commonly used for left DLPFC) | (65, −54, 102) | Tile 7 at 10 mm; tiles 1, 3, 9 at 38–42 mm |
| C3 (near left M1) | (−8, −65, 110) | Tile 14 at 22 mm; tiles 20, 12, 22 at 33–44 mm |
| F4, C4 | Mirror images in y | Mirror tiles |

### 3.3 Coil distance

Two descriptions exist and they do not agree:

- The window, the "coil site", "over the window" and "outside the tile cavity" put the coil **on the outside of the shell** (TMS §2 A15.6; CAD list; `NP-PWRSRC-001` §5 table, line 370).
- "A coil pressed against a scalp" and "coil surface exceeds 42 °C against the scalp" put it **on the head** (PTH §8.4; TMS §7).

The 4.1× shortfall in `OI-PWR-02` compares the coils at 20 mm depth, using a loop falloff that gives 0.48 for the 25 mm wing (PTH §7). That matches a coil 20 mm from the target, so on the scalp *(inference)*.

*(inference)* The same falloff, (1 + (z/25)²)^−1.5, with the shell in between. On the large shape the gap from scalp to inner face at F3 is 7.7 mm for a median head and 1.9 mm for a large one.

| Case | Coil to target | Relative field | Weaker than at 20 mm by |
|---|---:|---:|---:|
| Coil on the scalp, as the study assumes | 20 mm | 0.48 | 1× |
| Outside the shell, 27 mm stack, large head | 49 mm | 0.094 | 5× |
| Outside the shell, 27 mm stack, median head | 55 mm | 0.072 | 7× |
| Outside the shell, 32 mm stack, median head | 60 mm | 0.058 | 8× |

So a coil outside the shell would be roughly 20 to 34 times short of the clinical target, not 4.1. This is a first-order ratio on one axis and leaves out housing thickness, which makes it worse. It is not a field simulation. The new shape changes this little: the 27–32 mm stack dominates, and it is the same on any size.

What follows is a choice nobody has recorded: the coil outside the shell, a coil that passes through an opening in **both** bowls, or TMS given without the helmet. Only the first needs just a window.

### 3.4 Coil footprint on the large shape

*(inference, all of it)* No envelope exists (`OI-PWRTH-09`). From the winding alone, 10 turns of 1.5 mm strip in one flat layer round a 25 mm mean radius give wings about 65 mm across, so a figure-8 of about 130 × 65 mm before insulation and housing. `OI-PWR-02` may require a larger wing.

| Question | Result on the 35-tile layout |
|---|---|
| Tiles under a 130 × 65 mm coil at F3, any angle | 8 to 11, wholly or partly, on 2 to 4 of the 7 boards |
| Same at C3 | 9 to 11, on 4 of the 7 boards |
| Same with 10 mm of housing all round (150 × 85 mm) | F3: 10 to 11. C3: 11 to 14 |
| Does a flat coil lie flat on the shell? | No. If the centre touches, the ends stand off about 9 to 24 mm |

- **80 sockets against 35.** The coil touches about the same number of 40 mm tiles on any shell. Out of 80 that is roughly an eighth of the array; out of 35 it is a quarter to a third. If those tiles had to come out for TMS, the rest of the array would lose that share of its light.
- **Moving the coil means moving over tiles, not between them.** The largest hole in the layout is 29 mm (LARGE §5).
- **The outside is about 275 × 229 mm** (LARGE §1), and the coil's retention, mass and cable load it. The fit system was not characterised for a load there (`REQ-TMS-11`).

### 3.5 Conductors and sensors near the coil

- At the design point dB/dt is 22.1 kT/s (`REQ-TMS-04`). A 10 cm² loop at full field sees about 22 V per turn *(inference)*. The field at the tiles depends on §3.3, but tile copper, 24 V pairs, cluster boards and any copper via sit **between** an outside coil and the head.
- The EEG net has rules of its own: electrode heating ≤2 °C (`REQ-NET-11`), no ferrite or saturable part (`REQ-NET-12`), loop area ≤2 cm² (`REQ-NET-13`), and ≥5 kΩ in series in T2 recording leads (`NP-HW-EEGNET-001` §5.6, §6). **No matching rules exist for tiles, cluster boards or fluxgates.**
- Not stated anywhere: survival and recovery of the fluxgates after a pulse, and force on magnets in the lens rim.

## 4. Mechanics and keep-outs: T2-D

| Item | Value | Status | Cite |
|---|---|---|---|
| Outline | The 40 mm hexagon and the common mould, with no type-specific cavity, insert or colour | Decided | Note B §4; HEXZM §4a |
| Seated depth | 12–16 mm ±0.3; T1-C and T2-D are the deepest | Provisional range; T2-D's own depth missing | GEOM §2 L1 |
| Curvature | Tile and seat at about 87 mm radius. On the large shape the corners are 0.9 mm off typically, 2.3 mm at worst | Decided radius; fit computed | GEOM §2 `CURV-1`; LARGE §5 |
| Bezel | +1.0 ± 0.2 mm air gap, does a thermal job on T2-D | Specified | GEOM §2 |
| Socket | 20 contacts, common to both tiers. Any change lands on both or neither | Decided | `REQ-UPG-03`; HEXZM §4a |
| Does T2-D fit that socket? | "Unspecified" | Missing | UPG §3.3, §4.1 |
| Touch mark | Four bars, a closed square | Designed, not in tooling | `NP-HFE-002` line 297 |
| EEG net over the tile | ≥97 % transmission at 1170 nm; undyed PET absorbs close to that line, so PTFE or FEP struts | Specified | `NP-HW-EEGNET-001` §5.2 |

**On the large shape** *(inference except where cited)*:

- **The tile fits; aiming is coarser.** With 35 sockets the nearest tile centre is 10 mm from F3 and 22 mm from C3. SES §6.5 wants the laser over the brain region sLORETA names, so some targets will have no tile centred over them.
- **Laser tiles displace others.** Each one takes one of 35 sites instead of one of 80. The "deep zones" and the 1064 nm zones are not assigned yet (LARGE §5).
- **EEG by tile would crowd it out.** T2's 21 channels as T1-B tiles (HEXZM §4a) would leave 14 of 35 sockets. A net or cap removes that conflict.
- **Fit to the head matters less than hair.** "Closeness" is what the laser needs, and hair costs more than the gap (`checks/coupling-report.md`).

## 5. Thermal

### 5.1 Laser

| Item | Value | Status | Cite |
|---|---|---|---|
| Worst-zone heat at the emitter plane | ~0.25–0.35 W/cm² | Estimate | CFD §4 |
| Path | "Own TEC and thermal path", "separate" | Named, never described | PTH §9; `NP-PWRSRC-001` line 369 |
| Validation | None (`OI-PWR-05`) | Open | PWR §8 |
| One lone tile, 25 °C room, with the film / bare shell | 2.4 W / 1.3 W of emitter power | Calculated | SINK §8.1, N = 1 |
| Thermal via per socket | 4.29 K/W, fitted, no buildable design | Open (`OI-SINK-08`) | Note G1 §5.1, §5.2 |
| Room temperature | Full dose to +30 °C, derate to +35 °C, block above. The laser's TEC set this for every module | Decided, provisional | `NP-ENV-OPRANGE-001` §2; `OI-OPR-03` |

- **The TEC moves heat, it does not remove it.** Its hot side is inside the sealed gap between the bowls unless a path is built *(inference)*. At 25 W a tile sheds about 19–21 W; through a 4.29 K/W via that alone is over 80 K *(inference)*.
- **The 0.25–0.35 W/cm² figure does not describe the ceiling.** At 1,000 mW/cm² continuous, 0.15–0.25 efficiency gives 3–5.7 W/cm² of heat over the lit area, ten times more or higher *(inference)*. It could hold only for a small lit spot or a low duty.
- **The film matters most here.** SINK §8.1 finds the film's whole benefit is with few tiles lit, which is how a laser tile runs.

### 5.2 TMS

- 33 W in the winding, 516 pulses of headroom, no cooling path (`OI-PWRTH-01`, BLOCKING; note F §F6.5). The window rules out a metal spreader under the coil.
- The film cut-out takes spreading area away from the tiles beside the window (SINK §7.1(3)). No figure exists, because the window has no size.
- Pro Entry carries the window without TMS, so it pays this thermal cost too *(inference from UPG §7.4 (2))*.

## 6. Safety limits and interlocks

Copied, not interpreted. **The safety MCU owns every stimulation enable line** (CLAUDE.md §4.2).

| Limit or interlock | Exact value | Enforcement stated | Built? | Cite |
|---|---|---|---|---|
| PBM deep (T2) | ≤1,000 mW/cm² (1170 nm, TEC-stabilised) | A driver that refuses above it | No, stub | CLAUDE.md §3; `REQ-FWHUB-78` (i) |
| 1170 nm dose per session | 60 J/cm² | "Laser disable on limit" | No source reads the constant | SES §7; `UC-170`; `OI-HLIM-13` |
| TEC fault temperature | 45 °C | 1170 nm step-1 throttle | Software tested; bench pending | SES §7; FAI-T2-06 |
| TEC cutoff temperature | 50 °C | Immediate 1170 nm disable and session abort | Same | SES §7; FAI-T2-06 |
| Skin contact | 42 °C | Safety MCU GPIO interlock | Note B: the scalp-facing sensor has a pocket but no part or contact | SES §7; CLAUDE.md §3 |
| Laser ramp | 30 s up, 30 s down; any fault disables both subsystems within 100 ms | Hub firmware | Software | SES §6.3 |
| Throttle order | 1170 nm, then 1064 nm, 808 nm, 660 nm | Hub firmware | Software | SES §6.4 |
| Open socket | 24 V only when every socket in the cluster is seated | Hardware gate (`REQ-SKT-02`) | Designed | DS §6.1 |
| TMS | EMF cancellation gated off 5 ms before pulse, 50 ms hold | Titled "Coil protection" | No gate output found (note F second reading) | CLAUDE.md §4.2 |
| TMS field | 0.1–0.5 T | None found | No | CLAUDE.md §3; TMS §3 |
| T2 lines | Withheld unless the signed, UID-bound record says T2; fail-closed to T1 | Safety MCU | Built, not in force (`OI-UPG-08`) | CLAUDE.md §4.2 |

- **CLAUDE.md §4.2 has no interlock row of its own for the 1170 nm laser**, only the tier row.
- **Laser safety class is not stated.** IEC 60825-1 is named as the governing standard (`NP-REG-PBM1064-001` §5), but no class, eye-safety interlock, emission indicator or lockout is specified. A laser tile that a user can pull out makes this a socket and shell question *(inference)*.
- **The 1,000 mW/cm² ceiling has no stated basis.** `modality-stack.md` gives the laser skin limit as 200 × C_A, with C_A = 5 at 1064 nm. If the same factor holds at 1170 nm *(outside knowledge, unchecked; the constants are open in `OI-BIBPBM-01`)*, the ceiling equals that limit with no margin.
- TMS has no patient dose limit, noise limit or high-voltage safety case (`OI-TMS-02` to `-04`; note F).

## 7. What the Home and shared design must reserve

**Status words:** *decided* = a document or the principal has settled it · *provisional* = a value exists but is an estimate or awaits a gate · *missing* = no value. "Reserve" states the need, not a chosen solution. Items marked † are inferences of this review with no requirement behind them.

### 7.1 Shell and window

| # | Item | Value to reserve | Status | Source |
|---|---|---|---|---|
| R-1 | TMS window, T2 bowls only, from one shared mould | A bowl mould that can be laid up with or without the window; T1 mu-metal stays unbroken | Decided in principle; method open | UPG §7.4 (2); `OI-UPG-05`, before `MECH-1` |
| R-2 | Window position | One site, not named. F3 on the large shape is (65, −54, 102) mm † | Missing | §3.2 |
| R-3 | Window size | None. The bare winding alone is about 130 × 65 mm † | Missing | `OI-PWRTH-09`, `OI-SINK-09` |
| R-4 | Nothing conductive or structural placed at the site before R-2 is settled: coil formers, latches, the rear boss, copper vias † | Keep the candidate sites clear in the outer-bowl CAD | Missing as a rule | §3.1 |
| R-5 | Palladium liner and RF seal at the window | None | Missing | §3.1 |
| R-6 | Graphite film | Outline that can be cut back at the window on T2 bowls | Decided; not in `SPEC-SINK-04` | SINK §7.1(3); `OI-SINK-09` |
| R-7 | Coil mounting on the outside of the shell | None. 200 g is a calculation input, "not a mass budget" | Missing | `OI-TMS-01`, `-05`; `REQ-TMS-11` |
| R-8 | Inner bowl under the coil: tiles, boards, clamps, wiring † | A rule for what may stay during a pulse, or an opening through both bowls | Missing | §3.3 to §3.5 |

### 7.2 Socket and tile

| # | Item | Value to reserve | Status | Source |
|---|---|---|---|---|
| R-9 | Common tile outline and socket | 40 mm hexagon, 20 contacts, same on both tiers | Decided | `REQ-UPG-03`; note B §3 |
| R-10 | Tile depth | 16 mm ±0.3 at every socket a laser might use; do not shrink the socket to a T1-A tile's depth † | Provisional; T2-D depth missing | GEOM §2 L1 |
| R-11 | Socket power | 24 V, 1.04 A, about 25 W | Decided for LED tiles; T2-D need missing | Note B §3 |
| R-12 | Laser heat path from tile to outside | None. Up to about 19–21 W per tile † | Missing | §5.1; `OI-PWR-05`, `OI-SINK-08` |
| R-13 | Optical path at 1170 nm | Tile window >90 %; anything crossing it ≥97 % | Decided | GEOM §3.1; `NP-HW-EEGNET-001` §5.2 |
| R-14 | Which sockets take laser tiles, and how many | None | Missing | `OI-COST-03`; LARGE §5 |

### 7.3 Power, wiring and hub

| # | Item | Value to reserve | Status | Source |
|---|---|---|---|---|
| R-15 | Boss power contacts, fixed at `MECH-1` | At least 2.5–2.75 A at 24 V for T2, not the 1.46 A sized on T1 † | T1 value decided; T2 value missing | §2.1; DS §5.4; `OI-SHELL2-02` |
| R-16 | Boss contact positions for other T2 content | Positions only, unpopulated on T1 | Decided; count missing | UPG §7.4 (1); TS2 B-8 |
| R-17 | Laser enable from the safety MCU to the tile | One separate line; today no wire, no boss contact, no socket contact | Missing. Settle with `OI-HUB-C25` † | §2.2 |
| R-18 | TMS enable and pulse timing out of the hub | Enable from PB6, plus a signal at least 5 ms ahead of each pulse † | Pin provisional; timing and connector missing | §2.2; CLAUDE.md §4.2 |
| R-19 | Hub outlet for the TMS applicator | Space for a separate port; not the shared accessory connector | Decided that it differs; port missing | `OI-TMS-06`; hub port list F-02 (note F §7.10) |
| R-20 | Hub power inlet | T2 hub build: 20 V/5 A (100 W). TMS power stays off the hub unless the applicator is passive, then 48 V/5 A | Provisional, `OI-PWRTH-07` | HWD §4.5; PTH §11 |
| R-21 | Safety MCU pins | PB6 (TMS) and PB7 (1170 nm) kept free on T1 hubs, held disabled | Provisional pin map | `np_safety_config.h` |

**The deadline is `MECH-1`,** which fixes the outer-bowl layup and the rear boss. R-1 to R-5, R-15, R-16 and the boss part of R-17 cannot be changed cheaply after it. The rest can wait for the T2 programme, provided the common socket is not narrowed.

## 8. Contradictions

| # | One side | Other side | State |
|---|---|---|---|
| G3-01 | Coil over a window on the outer bowl (TMS §2; CAD list) | Coil "pressed against a scalp" (PTH §8.4), and field compared at 20 mm (PTH §7) | Open, no item found |
| G3-02 | "The coil site", one window (GEOM §2) | Seven targets on both sides (`NP-NPPS-REF-001` §4.10) | Open, no item found; also in the second reading of F |
| G3-03 | T2-D is a tile in a socket (HEXZM §4a) | "Laser arm positioning" (SES §6.5), and a "1170 nm applicator" with its own 65 W supply (PTH §12) | Open. The supply half is `OI-PWRTH-03` |
| G3-04 | Laser duty 1–25 % (`NP-NPPS-REF-001` §4.11; hub struct ≤25 %; SES §7 "unconditional") | Laser duty limit 100 % (`NP_T2_1170_DUTY_MAX_PCT`) | Open. It changes tile power up to fourfold *(inference)* |
| G3-05 | Emitter-plane heat ~0.25–0.35 W/cm² (CFD §4) | 3–5.7 W/cm² of lit area at the 1,000 mW/cm² ceiling *(inference, §5.1)* | Open under `OI-PWR-05` |
| G3-06 | "TEC coolant temp" (`np_pbm_config.h`, `np_pbm_hal.h`) | A solid-state TEC, no coolant anywhere | Wording, or an undescribed cooling loop |
| G3-07 | The safety MCU "verifies impedance before enable" for the laser (`np_pbm_hal.h`) | A laser has no electrode to measure | Probably copied text *(inference)* |
| G3-08 | Peak pulse rate "≈ 5 × 10³ T/s" (`NP-HW-EEGNET-001` §5.6) | 22.1 kT/s (`REQ-TMS-04`) | Open. The net's loop voltage is 4.4 times higher at the coil face *(inference)* |
| G3-09 | Dose is stopped at 60 J/cm² (SES §7) | No source reads the constant (`UC-170`) | Known, `OI-HLIM-13` |
| G3-10 | TMS has "zero" electrical specification (CAD list; `NP-PWRSRC-001` line 370) | `SPEC-TMS-01…05` (PTH §8) | Stale text |
| G3-11 | A socket holding a 1170 nm tile counts for a zone needing 660 nm | They are different treatments | Recorded in `docs/human-input/oi-hwfit-01-two-stage-vetting.md` |

## 9. Open items this note depends on

"Own document" means the row is open there and neither status log has an entry.

| Item | What it decides here | State | Where |
|---|---|---|---|
| `OI-UPG-05` | Window by layup or by mould | Open, before `MECH-1` | `pending-decisions.md` line 1254 |
| `OI-SINK-09`, `OI-SINK-01` | Film cut-out; the film itself (BLOCKING) | Open | Lines 1029, 1017 |
| `OI-PWR-02` | Whether this TMS coil is the right part, so window size | Open, BLOCKING | Line 1264 |
| `OI-PWRTH-01`, `-07`, `-09` | Coil cooling; passive or active; envelope | Open, `-01` BLOCKING | Lines 1263, 1267, 1270 |
| `OI-PWRTH-03` | Second Pro charger: spare, or laser supply | Open, to the principal | Line 1266 |
| `OI-PWR-04` | TMS inlet | Narrowed | Line 1041 |
| `OI-PWR-05` | Laser heat and power validation | Open | Own document |
| `OI-TMS-01`, `-05`, `-06` | Mass, positioning, cable | Open | Own document |
| `OI-COST-03` | Laser tiles per helmet | Open | Own document |
| `OI-PBM-07`, `-08`, `OI-SES-T2-02` | Laser drive, readback, dose meter | Open, stubs | Own documents |
| `OI-HUB-SOCKET-02` | Laser addressed by socket, not by slot | Open | Own document |
| `OI-HLIM-13` | Dose figure source and enforcement | Open | Line 1196 |
| `OI-OPR-03` | TEC capacity at high room temperature | Open | Own document |
| `OI-HUB-C25`, `OI-SHELL2-02` | Safety wire route; boss contacts | Open, before `MECH-1` | `NP-HW-HUB-001` §11; DS §12 |
| `OI-UPG-08` | Tier gate in force | Open | Line 1254 |

## 10. Missing, with no open item found

- Coil-to-scalp distance, and whether TMS is given with the helmet on.
- Window position, size, thickness and edge detail; the palladium liner and RF seal there.
- Which TMS targets the product supports.
- A keep-out rule for tiles, boards, vias, coil formers, magnets and fluxgates near the pulse.
- Any T2-D hardware specification: diode, lit area, power, depth, driver, TEC, hot-side path.
- A separate laser enable route, and the TMS timing signal.
- Boss and boost sizing for T2 power.
- Laser safety class and its interlocks; a CLAUDE.md §4.2 row for the laser.
- A risk-register entry for T2-D beyond its name in `NP-RISK-003`'s scope line.

## 11. Method and limits

- **Read in full:** `NP-HW-TMS-001`; LARGE; the program plan. **Read by section:** PTH §7–§9, §11–§16; PWR §4, §5–§8; UPG §3.3–§5, §7.2–§7.7, §9; SES §6, §7; GEOM §2, §3.3, §4; HWD §4.3–§4.5; TS2 §5.4 rows; SINK §7.1(3), §8.1; DS §4.3, §5.2–§5.4; HEXZM §4a; CFD §4. Everything else came from searches for 1170, T2-D, TEC and laser.
- **Coil and tile counts** use `tiles.json` (35-tile case), `large-shape.json` and the head model in `checks/headfit.ts`, run once in a scratch file that is not kept. The coil outline and angles are assumed.
- No field simulation, thermal model or outside datasheet was used.

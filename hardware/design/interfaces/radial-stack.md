# Radial stack of the large helmet

**Status:** Working draft, sub-session P7, 2026-12-26. Not a controlled document.

**Superseded in part, 2026-12-26 and 2026-12-29.** The product is now one shell with a light socket frame, 34 sockets and 20 standard tiles. **Live figures:** the stack, envelope, post and mass are in [structure.md](../structure/structure.md) §3 to §8 (27.0 mm with the 16 mm tile now used in every socket, 270 × 224 × 173 mm outside, 2,100 g with 20 tiles, goggles and ear cups); heat is in [thermal.md](../checks/thermal/thermal.md). Tiles are now flat, so the 87 mm curve in §5 and §6 no longer applies ([flat-face-change.md](../structure/flat-face-change.md)). This file is kept as the record of the two-bowl study. It is also the reference for the fallback of two bowls, if the test piece fails. §7 was recalculated on 2026-12-26 after a grid fault was fixed.

**Basis when written:** Gate 1 in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8: inside 216 × 170 × 146 mm, 35 tiles on seven controller boards, a soft net for EEG only, T1 first with space kept for T2.

**Files:** [radial-stack.ts](radial-stack.ts) makes [radial-stack.json](radial-stack.json) and [radial-stack.svg](radial-stack.svg). `bun hardware/design/interfaces/radial-stack.ts --check` reproduces both in about 17 s.

**Everything here is calculated. Nothing has been measured.** Shielding figures anywhere in the set are design targets.

![Radial section through one tile](radial-stack.svg)

## 1. Results

- **Outside size:** 276 × 230 mm, crown 176 mm above the ear canals. With 16 mm tiles, which T2 needs: 280 × 234 × 178 mm.
- **Recommend building the 16 mm version now.** The socket is common to both tiers (`REQ-UPG-03`), so T1 cannot stay at 14 mm and T2 go to 16.
- **Mass:** about 2.3 kg (1.8 to 3.3) for the two bowls, tiles and boards. This excludes the heat posts, fit parts, net, hub and goggles. No document sets a limit for mass on the head.
- **The layers fit, with three exceptions:**
  - A 4 mm electrode under real tiles works for 77 % of modelled adults, not the 93 % found with a smooth face (§6).
  - One clamp plate shape cannot serve all seven boards (§5).
  - The heat post has no design (§7).
- **Heat (corrected 2026-12-26):** the shell needs about 0.08 W/K of total spreading to hold six spread-out tiles at 42 °C in a 30 °C room, and 0.30 for seven tiles on one board. Five 40 µm graphite sheets give 0.30, so the seven-tile case has no margin at 30 °C.
- **`OI-SINK-10`:** recommend accepting the exterior as stacked (§8).

## 2. The layers

**Superseded:** two bowls. The one-shell stack is in [structure.md](../structure/structure.md) §7.

The datum is the emitting face, which lies on the 216 × 170 × 146 mm shape. Distances run outward from it. "GEOM" is [NP-HELMET-GEOM-001](../../../docs/np_helmet_geom_001.md) §2 and "CAV" is [NP-EMC-CAV-001](../../../docs/np_emc_cav_001.md).

| Layer | Nominal, mm | Min to max, mm | Tolerance, mm | Status | Source |
|---|---|---|---|---|---|
| Scalp | reference | | | | |
| Hair, flattened | 1.3 | 1.3 to 10 studied | person | Assumed | [coupling-report.md](../checks/coupling-report.md) |
| Soft net and electrode | 4 | 4 to 7 | not specified | Provisional | Gate 1; 7 mm is `NET-CAD-01`; `OI-EEGNET-01` |
| Scalp to emitting face, average | 7.9 | 3.7 crown to 11.2 front | person | Calculated | [fit.json](../cad/large/fit.json) |
| Tile bezel, towards the head | 1.0 | 0.6 fallback to 1.0 | ±0.2 | Provisional | GEOM §2; `OI-HEXTILE-01` |
| Optical window | 0.75 | 0.5 to 1.0 | not specified | Provisional | GEOM §2 |
| Tile body | 14 (T2: 16) | 12 to 16 | ±0.3 | Provisional | GEOM §2; [G3](../review/G3-t2-laser-tms.md) |
| Socket wall and flex | 2.25 | 2.0 to 2.5 | ±0.2 | Provisional | GEOM §2; `OI-EMCCAV-11` |
| Socket contacts | within the wall | | not specified | Provisional | `OI-SHELL2-12`, `OI-HEXTILE-28` |
| Clamp station | 3.5 | 3.0 to 4.0 | ±0.3 | Provisional | GEOM §2 |
| Gap between bowls | 6 | 5 to 7 | ±0.5 | Provisional | GEOM §2; `OI-EMCCAV-09` |
| – controller board | 0.8 | | ±0.08 | Provisional | CAV §8.7 |
| – tallest part on it | 1.45 | | | Provisional | CAV §8.7 |
| – wiring tail | 0.20 | | | Provisional | [C](../review/C-controller-shell-wiring.md) |
| – left clear | 3.75 | 1.17 worst case | §5 | Calculated | |
| EMF L4 | 0 | 0 | | Decided: deleted | `REQ-CAV-04` |
| EMF L3, palladium-polyester | 0.1 | | not specified | Decided | GEOM §2 |
| EMF L2, mu-metal 0.2 in PETG 0.3 | 0.5 | | ±0.1 | Decided | GEOM §2 |
| EMF L1, carbon-fibre shell | 2.5 | | ±0.3 | Decided | GEOM §2 |
| Heat spreader, bonds, overwrap | 0.4 | 0.2 to 0.6 | not specified | Assumed | §7; in no other stack |
| **Emitting face to outside** | **30.0 (T2: 32.0)** | **24.1 to 35.9** | **±1.7 worst, ±0.75 RSS** | Calculated | |

RSS is root sum of squares. The min and max totals include the tolerances. L5 is filters at the cable entries, so it adds no radial thickness.

## 3. Outside envelope

**Superseded:** two bowls. Now 266 × 220 × 171 mm ([structure.md](../structure/structure.md) §7).

| From the ear-canal midpoint, mm | T1 as documented, 30.0 | T2 space kept, 32.0 | Smallest | Largest |
|---|---|---|---|---|
| Length | 276 | 280 | 264 | 288 |
| Breadth | 230 | 234 | 218 | 242 |
| Crown, up | 176 | 178 | 170 | 182 |
| Brow, forward | 138 | 140 | 132 | 144 |
| Side | 115 | 117 | 109 | 121 |
| Back | 138 | 140 | 132 | 144 |
| Outside area, cm² | 1,240 | 1,278 | | |

Local bumps are not included: the rear cable boss, latches, dial, hub, and field-cancelling coils. None has a size on file. Moving the stack out by 1 mm (§6) adds 2 mm to length and breadth and 1 mm to the crown.

## 4. Space T2 needs

| T2 need | T1 as documented | Action now |
|---|---|---|
| Tile depth 16 ±0.3 mm at any laser socket | 14 mm nominal, 12 to 16 allowed | Fix 16 mm at all 35 sockets; adds 2 mm per side |
| 19 to 21 W of heat per laser tile | About 2.4 W for one tile alone, and no path for a cooler | No radial space solves this. Open: `OI-PWR-05`, `OI-SINK-08` |
| TMS coil, 130 × 65 mm bare winding | No envelope (`OI-PWRTH-09`); a flat coil's ends stand 9 to 24 mm off the shell | Keep the candidate site over F3 clear of latches, dial and boss |
| Non-conductive window at the coil | T1 shell is conductive everywhere | T2 bowl only (`OI-UPG-05`); graphite cut-out is `OI-SINK-09` |

A coil outside this stack is about 40 mm from the scalp. G3 finds the field there far too weak, so the 32 mm stack does not reserve a working TMS position.

## 5. Tolerance stacks

**Superseded:** two bowls and clamp plates. Contact travel and cap travel for one shell are in [structure.md](../structure/structure.md) §3 and §4.

| Stack | Contributors, ± mm | Worst case | RSS | Against | Result |
|---|---|---|---|---|---|
| Tile to socket, tile seated at its front | body 0.3, wall 0.2, pin height 0.1*, pad plane 0.1*, seat curve 0.1* | ±0.80 | ±0.40 | ±0.5 blind-mate range | Misses at worst case |
| Tile to socket, tile seated on its back | back to pads 0.1*, seat to pin base 0.1*, pin height 0.1*, seat curve 0.1* | ±0.40 | ±0.20 | ±0.5 | Fits |
| Clamp travel, as documented | clamp 0.3, gap 0.5 | ±0.80 | ±0.58 | plunger stroke, not specified | Open |
| Clamp travel, plate shaped for its board | the above, wall 0.2 | ±1.00 | ±0.62 | same | Needs at least 2 mm of stroke |
| Clamp travel, one plate shape for all | the above, plate shape 1.78 | ±2.78 | ±1.88 | same | Needs 5.6 mm; the station is 3.5 |
| Bowl closing | gap 0.5, board 0.08, inner bowl 0.5*, outer bowl 0.5* | ±1.58 | ±0.87 | 3.75 mm nominal clearance | 2.17 mm left |

\* Assumed; see §11.

- **Recommend seating each tile on its back face, beside the contact pads.** Tile depth then leaves the contact stack. The spring contacts need about 1.7 mm of travel, against 2.5 mm the other way.
- **Clamp plates need several shapes.** The tiles on this shape do not sit on one common sphere. The best single plate still misses by up to ±1.78 mm; boards 1 and 3 fit it within 0.3 mm, the other five do not.
- **Do not cut the gap.** At 5 mm the worst case leaves 1.17 mm. At 3 mm the bowls hit the controller parts by 0.83 mm.
- The documented clamp stack leaves out the socket wall. The shape tolerance of the bowls is on no record.
- A flex tail's 12.5 mm smallest bend radius is larger than the 6 mm gap, so tails must lie flat in it.

## 6. Net and electrodes under the tiles

`fit.json` counts room to a smooth inner face. Real tiles take some of it back: the bezel stands 1 mm proud, and a tile's 87 mm curve differs from the shell, so a corner can stand up to 2.3 mm nearer the head. **Since 2026-12-29 the tile is flat:** its corners stand further from the head than its middle, so that part of the loss is gone.

The table gives the room between bare scalp and the first hard surface, before the helmet is raised. The model covers 360 adults in six survey groups. Left and right sites are equal.

| Site | Room, 5th percentile, mm | Median, mm | 95th percentile, mm | Has 4 mm | Limited by |
|---|---|---|---|---|---|
| Fp1, Fp2 | 4.4 | 13.9 | 25.1 | 96 % | bowl; no tile there |
| F3, F4 | 3.3 | 7.7 | 12.1 | 91 % | mostly the window |
| C3, C4 | 0.0 | 3.0 | 6.3 | 31 % | mostly a bezel |
| P3, P4 | 1.3 | 3.8 | 7.5 | 47 % | mostly a bezel |
| Oz | 3.6 | 9.1 | 14.7 | 93 % | mostly a bezel |

The net holds the helmet up until all nine sites clear. "Works" means that the helmet goes on, the nine sites clear, and the forehead and back are still reached.

| Case | Works | Works without raising | Average raise, mm |
|---|---|---|---|
| 4 mm, smooth face (method of `fit.json`) | 93 % | 51 % | 1.2 |
| **4 mm, real tiles, stack as documented** | **77 %** | **22 %** | **2.4** |
| 4 mm, real tiles, bowl between tiles set back 3 mm | 79 % | 23 % | 2.5 |
| 4 mm, real tiles, stack moved out 1 mm | 90 % | 39 % | 1.7 |
| 4 mm, real tiles, stack moved out 2 mm | 96 % | 61 % | 0.8 |
| 7 mm (`NET-CAD-01` today) | 17 % | 1 % | 4.4 |

- **Fp1, Fp2, F3, F4 and Oz work** for more than 90 % of adults. **C3, C4, P3 and P4 do not** without raising.
- **Recommend moving the whole stack out by 1 mm,** so that the bezel tips lie on the design shape. The helmet then goes on 99 % of adults; as documented, the bezels cut that to 97 %. A 3 mm electrode does as much as the 1 mm move.
- Two cheaper things to try first: move tiles so that no bezel edge crosses C3, C4, P3 or P4, or drop the bezel there.
- Longer or thicker hair takes more room. The electrode here is 11.4 mm across and presses to the scalp through the hair.

## 7. Heat

**Two-bowl shape, 35 tiles. For the one-shell product use [thermal.md](../checks/thermal/thermal.md).**

Method: the network and constants of `scripts/check-thermal-sink.ts` and `check-thermal-multitile.ts`, imported and not edited, moved onto this shape with its 35 tiles, its 1,240 cm² outside, and the open scalp between tiles. Cells are joined by the border they really share. The first version joined them by a cut-off distance, which left some lit tiles with only two or three joins and read high. Each tile takes 1.3 W electrical. The hub and dial cover 74 cm².

| Spreader | Film, W/K | With shell, W/K | Sheet conductance, S | Six spread out, 25 / 30 / 35 °C | Seven on one board, 25 / 30 °C | Tiles held at 25 / 30 °C |
|---|---|---|---|---|---|---|
| None | 0 | 0.031 | 0 | 42.5 / 45.4 / 48.4 | 48.4 / 51.2 | 1 / 0 |
| 1 × 100 µm | 0.070 | 0.101 | 100 | 38.6 / 41.5 / 44.5 | 42.3 / 45.2 | 11 / 6 |
| 2 × 100 µm or 2 × 70 µm | 0.140 | 0.171 | 200 or 140 | 37.7 / 40.7 / 43.6 | 40.5 / 43.4 | 13 / 8 |
| 3 × 40 µm | 0.162 | 0.193 | 120 | 37.6 / 40.5 / 43.5 | 40.1 / 43.0 | 13 / 8 |
| 4 × 40 µm | 0.216 | 0.247 | 160 | 37.3 / 40.3 / 43.2 | 39.5 / 42.4 | 13 / 9 |
| **5 × 40 µm** | **0.270** | **0.301** | **200** | **37.1 / 40.1 / 43.0** | **39.0 / 42.0** | **14 / 9** |
| 6 × 40 µm | 0.324 | 0.355 | 240 | 37.0 / 39.9 / 42.9 | 38.7 / 41.7 | 14 / 10 |

Temperatures are of the hottest tile face, in °C, against the fixed 42 °C limit. "Tiles held" has no margin; [thermal.md](../checks/thermal/thermal.md) asks for 2.5 °C, which cuts the count on the one-shell product to five at 25 °C and two at 30 °C.

- **What the shape needs in total:** 0.04 W/K for six spread tiles at 25 °C and 0.08 at 30 °C. Seven tiles on one board need 0.11 and **0.30 W/K**. Full dose is allowed up to 30 °C, so 30 °C is the case to design for. `SPEC-SINK-04` asks for 0.18, which holds six spread tiles but not seven on one board.
- **Recommend five 40 µm sheets.** They stay under the 250 S bound. At 80 % of the datasheet value they still hold six spread tiles, and seven on one board at 25 °C.
- **One 100 µm sheet** holds six spread tiles at 25 °C (38.6 °C) and at 30 °C (41.5 °C, with almost no margin). `OI-SINK-11` found 42.9 °C on the old shell with the faulty grid.
- **Misses, reported and not adjusted:**
  - Above 30 °C no spreader holds six tiles: a perfect one gives 42.1 °C at 35 °C. The existing derating has to act.
  - Seven tiles on one board reach 42.0 °C at 30 °C, which leaves no margin. Spread the dose over several boards, or cut the power per tile.
  - All 35 tiles together can take 25 W at 25 °C or 19 W at 30 °C, against 37.5 W in the documented distributed case.
  - With 70 % of the outside covered, by a pillow for example, only six tiles hold at 30 °C.
  - Light absorbed by hair is in none of these figures. The coupling study puts the scalp at 44.6 to 47.7 °C at 100 mW/cm² if hair absorbs 35 %.

### The documented model read high: found and fixed here

`scripts/check-thermal-sink.ts` and `check-thermal-multitile.ts` join two cells only when they lie closer than 1.35 times the usual spacing. Their cells then have 4.65 joins on average where a full sheet has six, and some driven tiles have only two or three. Heat cannot leave those tiles sideways, so they read hot. This file copied the rule. It now joins cells by shared border and distance, and agrees with a fine mesh:

| Case at 25 °C unless noted | Old join rule, °C | Corrected, °C | Fine mesh, °C |
|---|---|---|---|
| Old 80-socket shell, six tiles, 1 × 100 µm | 42.9 | not rerun | 39.8 |
| This shape, six tiles, 5 × 40 µm | 38.5 | 37.1 | 36.9 |
| This shape, seven on one board, 5 × 40 µm | 42.5 | 39.0 | 38.7 |
| Same, at 30 °C | 45.4 | 42.0 | 41.7 |

The fine mesh matches the exact answer for one heated disc on a sheet within 0.1 K/W, and does not change when halved again. So the 42.9 °C in `OI-SINK-11` came mostly from the grid. The two scripts still hold the fault; they belong to NP-THERM-SINK-001 and are listed in [reconcile-2.md](reconcile-2.md). All of it is calculated, and `THERM-1b` still has to measure it. The model spreads each tile's heat over its full width at the shell; if a post lands on an 8 mm spot, add about 0.9 °C per watt.

### The heat post was assumed here

**Superseded:** the post is now designed. A 13 mm solid aluminium post 15.3 mm long, with a 15 mm cap and a 20 mm insert gives 3.93 K/W in the 16 mm module ([structure.md](../structure/structure.md) §4).

Both models need 4.3 K/W from tile to shell. No such part exists (`OI-SINK-08`, `OI-SINK-12`, `OI-THCOOL-05`).

| Post, 28.9 mm long | K/W | Mass of 35, g |
|---|---|---|
| Copper, 8 mm | 1.4 | 455 |
| Aluminium, 8 mm | 3.4 | 137 |
| Aluminium, 12 mm | 1.5 | 308 |

A post must also come apart when the bowls open, and cross the clamp plate and the unbroken mu-metal layer. An 8 mm aluminium post leaves 0.9 K/W for its joints, which is little. If the post cannot be made, none of the temperatures above hold.

## 8. `OI-SINK-10`: 3 mm smaller exterior

The recorded loss was 4.6 % of area, 1.08 to 1.14 K/W, and +0.2 °C. Recomputed for this shape with five 40 µm sheets on the fine mesh, because the change is smaller than the coarse grid's own error:

| | A. Accept, as stacked | B. Exterior 3 mm larger | Difference |
|---|---|---|---|
| Outside, mm | 276 × 230 × 176 | 282 × 236 × 179 | +6, +6, +3 |
| Cooling area, cm² | 1,166 | 1,224 | +5 % |
| Shell to room, K/W | 1.08 | 1.03 | −0.05 |
| Six tiles spread, 25 °C | 36.9 °C | 36.7 °C | −0.2 °C |
| Seven on one board, 25 °C | 38.7 °C | 38.5 °C | −0.2 °C |
| Seven on one board, 70 % covered | 40.4 °C | 40.1 °C | −0.2 °C |
| Power on one board at the limit | 12.5 W | 12.8 W | +0.3 W |
| Added mass | 0 | 590 g solid carbon, or about 38 g foam core | |

**Recommend A, accept.** One more sheet of film gives more than B does (0.27 °C against 0.23), for about 9 g and no size. Keeping 16 mm tiles already moves the exterior out by 2 mm and recovers most of B. The new shape already has the 1.08 K/W that the deletion had cost.

A third choice is to wait for `THERM-1b`. That holds the outer-bowl tooling for a 0.2 °C question, so I do not recommend it. B would matter only if the exterior must grow for another reason.

## 9. Mass

**Superseded:** two bowls and 35 tiles. The one-shell mass is in [structure.md](../structure/structure.md) §8.

| Part | Nominal, g | Range, g | Basis |
|---|---|---|---|
| 35 tiles | 465 | 361 to 732 | 1.5 mm walls, 2 mm back, 6 g of electronics each |
| Inner bowl | 505 | 423 to 612 | 2.25 mm floor, 1.2 mm pocket walls |
| Seven clamps | 203 | 135 to 363 | station half full, 8 g lever |
| Controller boards, tails, contacts, rear board | 153 | 92 to 291 | allowances |
| EMF L3 | 9 | 7 to 14 | 80 g/m² |
| EMF L2 | 250 | 235 to 266 | 0.2 mm mu-metal, 0.3 mm PETG |
| EMF L1 | 468 | 399 to 542 | 2.5 mm laminate |
| Spreader, bonds, overwrap | 77 | 61 to 115 | five 40 µm sheets |
| Latches, rim, coils, fluxgates | 200 | 115 to 410 | allowances; coils have no design |
| **Total without heat posts** | **2,330** | **1,828 to 3,345** | |
| With 8 mm aluminium posts | 2,467 | | |
| With 8 mm copper posts | 2,785 | | |

Not counted: dial, bridge, wings, net, hub, goggles, ear cups, cables. T2's 16 mm depth is not added to the nominal.

| Material | Density, g/cm³ | Source |
|---|---|---|
| Mu-metal | 8.7 | [Magnetic Shield Corp foil datasheet](https://www.magnetic-shield.com/content/MuMetal%20Fully%20Annealed%20Foil%20Data.pdf), read as a search extract |
| Glass-filled PBT | 1.53 | [Ultradur B 4300 G6](https://materialdatacenter.com/ms/en/Ultradur/BASF/Ultradur®+B+4300+G6/e6521961/369), search extract |
| PC/ABS | 1.18 | [Bayblend FR3010](https://solutions.covestro.com/en/products/bayblend/bayblend-fr3010_00800632-00001688), search extract |
| Graphite film, 40 µm | 1.80 | Panasonic PGS datasheet, as read in [G1](../review/G1-emf-thermal.md) |
| Copper | 8.96 | `scripts/check-thermal-sink.ts` |
| Carbon-fibre laminate, PETG, silicone, aluminium, bonds, L3 cloth | 1.55, 1.27, 1.03, 2.70, 1.30, 80 g/m² | Assumed |

## 10. Datum each layer needs from its neighbour

**Superseded:** two bowls. The frame is now the master for the tiles, and it is screwed to the shell ([structure.md](../structure/structure.md) §1 and §2).

| Layer | Takes its position from | Must be given |
|---|---|---|
| Net and electrodes | Scalp landmarks, not the helmet | Flat pockets or bezel-free ground at the nine sites |
| Tile window and bezel | Tile back face | Depth from back to face |
| Tile | Socket seat beside the contacts (recommended) | Seat plane, one keyed edge |
| Contacts | The same seat | Height above the seat, three mating heights |
| Inner bowl | Is the master; the 216 × 170 × 146 shape | Surface tolerance, which is missing |
| Clamp plate | Bosses on the inner bowl's outer face | Tile back heights for that board |
| Controller board | The same bosses, not the clamp plate | Outline and mounting, which are missing |
| Wiring tail | Inner bowl surface | A flat route to the rear boss |
| Outer bowl | Rim lip and latches | Gap at the rim, and surface tolerance |
| L3, L2 | Inside of L1 | Continuous seat, and earth contact at the rim |
| L1 shell | Its own outer mould | Post and window positions |
| Spreader | Outside of L1 | Post landing areas and T2 cut-out |

## 11. Assumed values for the register

No row has been added to `docs/`. These need one before anyone relies on them.

| Value | Used in |
|---|---|
| Spreader with bonds and overwrap 0.4 mm (0.2 to 0.6) | §2, §3 |
| Emitting face, not bezel tip, lies on the design shape | all |
| Contact stack: pin height, pad plane, seat curve, seat to pin base and back to pads, ±0.1 mm each | §5 |
| Least contact deflection 0.3 mm; 0.6 mm for three mating heights | §5 |
| Each bowl's shape tolerance ±0.5 mm | §5 |
| Electrode 11.4 mm across, 4 mm thick | §6 |
| Bowl between tiles flush with the emitting face, or set back 3 mm | §6 |
| Heat of each tile spread over its full width at the shell | §7 fine mesh |
| Hub and dial cover 74 cm² of the outside; ears cover none | §7, §8 |
| Outside coefficient at the old sphere formula, with this shape's mean diameter | §7 |
| Still air plus 6 W/m²K radiation in the wider scalp gap (sensitivity only) | §7 |
| Foam core 0.1 g/cm³ | §8 |
| Wall thicknesses, fill shares and part allowances | §9 |
| Densities marked assumed | §9 |

Sensitivity of the heat result, corrected grid, five 40 µm sheets, six spread tiles at 25 °C (base 37.1):

| Change | Hottest face, °C |
|---|---|
| Ears also cover 100 cm² | 37.5 |
| Film at 80 % of datasheet | 37.3 |
| Outside coefficient 25 % lower | 38.5 |
| Outside coefficient 25 % higher | 36.1 |
| Scalp gap 7.9 mm | 36.5 |
| 70 % of the outside covered | 38.6 |

## 12. Open questions for the principal

**Status, 2026-12-26:** the head mass has a ceiling of 2.0 kg and a target of 1.7 kg. The other three rows are asked again for one shell in [decisions-needed.md](decisions-needed.md).

| Question | Recommendation |
|---|---|
| Accept the smaller exterior (`OI-SINK-10`)? | Accept |
| Fix 16 mm tile depth at all sockets? | Yes. **Decided 2026-12-29** |
| Move the stack out 1 mm so that bezels do not use up head room? | Yes, unless tiles can be moved off C3, C4, P3 and P4 |
| Set a mass limit for the head? | Yes; 2.3 kg before fit parts and goggles is heavy, and no document judges it |

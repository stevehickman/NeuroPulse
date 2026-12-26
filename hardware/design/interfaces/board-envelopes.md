# Board outlines and first area checks

**Status:** Working draft, sub-session P5 and P8, 2026-12-26. Not a controlled document.

**Basis:** Gate 1 and the early Gate 2 decisions in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8: large helmet, 35 tiles on seven controller boards, T1 first with space kept for T2.

**Files:** [board-envelopes.ts](board-envelopes.ts) makes [board-envelopes.json](board-envelopes.json) and the two drawings below. `bun hardware/design/interfaces/board-envelopes.ts --check` reproduces them in about 13 s.

**Everything here is calculated. Nothing has been measured.** No document gives an outline for any of these boards, so every outline is a proposal. Fixings, forces and mating faces are in [mechanical.md](mechanical.md).

## 1. Results

- **Controller boards:** the parts fit on all seven, with 51 to 54 % of the parts area filled, against a limit of 55 %. Six boards need two small rigid parts areas; only board 2 has room for one.
- **The 50 mm rule fails on all seven as drawn.** `SH2-DRC-03` wants every contact within 50 mm of its controller. The drawn boards reach 72 to 106 mm. On six of them no position would meet it.
- **Tile driver board:** T1-A and T1-C do not quite fit the present 22 × 14 mm outline on one side. A ring-shaped board does, with room to spare, and it leaves the middle free for a heat post.
- **Hub board:** 100 × 64 mm is just enough, with nothing to spare, if the 22 F store sits beside the board and not on it.
- **EEG, node, goggle, accessory and tester boards** fit their proposed outlines.
- **Clamp plates:** seven parts from five designs. One shape for all does not work (§3).

## 2. The seven controller boards

![Seven controller boards laid flat](board-envelopes-controllers.svg)

Boards 4 and 5 are mirror images, and so are 6 and 7. Boards 1, 2 and 3 are their own mirror images in tile position.

| Board | Tiles | Side | Outline box, mm | Area, cm² | Rigid parts areas, mm | Filled | Farthest contact, mm | Best possible to a socket centre, mm | Tail to node, mm |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 31, 32, 33 | Back middle | 80 × 93 | 24.7 | 30 × 18 and 22 × 14 | 54 % | 72 | 30 | 70 |
| 2 | 9 to 13, 18, 19 | Crown and front | 102 × 113 | 40.5 | 50 × 18 | 51 % | 82 | 56 | 297 |
| 3 | 22 to 26 | Back of crown | 82 × 107 | 34.3 | 30 × 18 and 22 × 14 | 54 % | 78 | 60 | 152 |
| 4 | 2, 4, 6, 8, 15 | Front right | 130 × 86 | 34.8 | 32 × 20 and 20 × 12 | 52 % | 106 | 58 | 230 |
| 5 | 1, 3, 5, 7, 14 | Front left | 130 × 86 | 34.7 | 32 × 20 and 20 × 12 | 52 % | 106 | 58 | 230 |
| 6 | 17, 21, 28, 30, 35 | Rear right | 120 × 84 | 32.5 | 32 × 20 and 16 × 14 | 53 % | 81 | 53 | 161 |
| 7 | 16, 20, 27, 29, 34 | Rear left | 120 × 84 | 32.4 | 32 × 20 and 16 × 14 | 53 % | 81 | 53 | 161 |

"Farthest contact" is a straight line from the middle of the main parts area to the far end of the contact field. The trace is longer. The outline polygons, contact fields, posts and boss positions are in the JSON file.

### What all seven share

| Item | Value | Source or status |
|---|---|---|
| Construction | Rigid-flex, 4 layers, 0.80 ± 0.08 mm at the rigid areas, 0.20 mm flex | Decided (`PCB-1`, NP-DRV-SHELL-002) |
| Form | Flat rigid areas joined by flex arms. The bowl curves at about 87 to 96 mm radius | Proposed. A single flat board cannot follow it |
| Bends | At least 12.5 mm radius, and none within 5 mm of a rigid edge | Decided (`REQ-BR2-01`, `REQ-BR2-03`) |
| Gap between rigid areas and contact fields | 13 mm: 5 + 5, and 3 mm for the bend. That turns 14° | Calculated. At 16 mm at least one board has no solution |
| Height over the board | 1.45 mm for the tallest listed part, 2.25 mm with the board | [electronic-candidates.csv](../parts/electronic-candidates.csv), SOT-23-5 |
| Height under the board | 0; it lies on the bowl | Proposed |
| Position | On the outer face of the inner bowl, 17.0 mm from the emitting face, with a cut-out in the clamp plate | Proposed, see below |
| Datum | The clamp boss sets position; one contact field sets the turn | Proposed. The controlled documents say boss, on a regular cluster |
| Fixing | Two 4 mm points on the main rigid area, the rest bonded | Proposed |
| Connectors | One 24 × 8 mm contact field for each socket, 12 mm off its centre; one tail | Field from 20 contacts in two rows at 2.00 mm |
| Keep-outs | 16 mm circle at each socket (post and hook); 10 mm circle at the clamp boss; no conductor loop round the bowl; no board over a fluxgate or cancellation coil | Post is a concept. Fluxgate distance has no figure (`OI-EMCCAV-11`) |
| Copper weight | **No source gives one** | Must follow the LED supply current; seven tiles need the most |

### Where the board sits

Two documents disagree. The controlled documents put the board on the bowl's outer face, inside the clamp's 3.5 mm. The radial stack put it above the clamp. Numbers settle it:

| Position | Least room to the outer bowl, worst case | Verdict |
|---|---|---|
| On the bowl face, plate cut out round it | 2.30 mm (board 2); 4.2 to 4.6 mm for the rest | Works |
| On top of the clamp's 3.5 mm | −1.08 mm (board 2); 0.8 to 1.1 mm for the rest | Board 2 hits the outer bowl |

Worst case includes the 1.58 mm bowl closing error from [radial-stack.md](radial-stack.md). A flat 50 × 18 mm area also stands 3.45 mm off the curve at its corners, so it needs a shaped pad under it.

### Rules these outlines break

| Rule | What happens | Choice |
|---|---|---|
| `SH2-DRC-03`, contacts within 50 mm | The groups are too wide. Board 1 could meet it with its parts area between the three tiles | Re-derive 50 mm for these signals, or move the photodiode amplifier to each contact field |
| `REQ-BR2-05`, no formed bend under a clamp plate or socket | The arms run under the plate by nature | Cut the plate away over each arm, or lay the arms in floor grooves so the plate never loads them |
| `BOARD-1`, parts at the edge nearest the node | The largest free areas are not always there | Accept; the tail is 10 mm wide and can leave from any side |

### The over-temperature signal

Each board now gives the safety processor its own signal (G2-3). The proposed circuit ([safety-circuits.md](safety-circuits.md) §2) needs four quad comparators in 3 × 3 mm packages, eight test pulls, a tap buffer, a ground diode, a test switch, a driver and small parts: about 130 mm² of parts, over a quarter of the 460 mm² total. A control register for the test pulls is not included; it is needed if the controller has no pins left. Safety has not reviewed it.

| Path | Before | After |
|---|---|---|
| Conductors in each tail | 13 | **14** |
| Tail contacts at the node, eight positions | 104 | **112** |
| Rear boss contacts, estimated | 58 | **66 for eight positions; 68 with the latch loop** |
| Safety processor inputs | 0 | **8** |

These signals must stay separate up to the safety processor. Joining them at the node would save contacts and lose which board tripped.

### If the open choices go the other way

| Choice | Effect on these boards |
|---|---|
| 16 mm sockets | The bowl face moves out 2 mm; groups spread by about 2 %; room to the outer bowl is unchanged because both bowls move |
| Tiles moved out 1 mm | Same direction, half the size |
| `OI-SINK-10`, smaller exterior | Any inward move comes straight off the 2.30 mm left over board 2 |

## 3. Clamp plates: one shape or seven?

**Seven parts, from five designs.** Boards 4 and 5 are mirror images of each other, and so are 6 and 7.

| Question | Answer |
|---|---|
| Can one outline serve all? | No. The boards have 3, 7 and 5 tiles |
| Can one outline serve the five boards with 5 tiles? | No. The closest same-hand pair (3 with 4 or 5) misses by 4.2 mm at a tile centre. The post hole allows about 1 mm |
| Can one plate serve both hands? | No. Unmirrored, 4 against 5 misses by 4.6 mm and 6 against 7 by 4.7 mm |
| Can one curve serve all? | A 96 mm radius fits all plates within ±1.78 mm. That uses 3.6 mm of travel, more than the 3.5 mm station |
| Can different plunger lengths fix the curve? | Yes, but it takes nine lengths in 0.5 mm steps, or five in 1 mm steps |

So give each plate its true heights. The levers, springs, hooks and boss can be one design throughout. A regular seven-tile flower for every board would need a different tile layout, which costs coverage.

## 4. The other T1 boards

![Other boards to one scale](board-envelopes-others.svg)

"Needs" is the parts area with 0.25 mm added all round, divided by the fill limit.

| Board | Outline, mm | Form and thickness, mm | Height top / bottom, mm | Needs / has, mm² | Fits |
|---|---|---|---|---|---|
| Tile light board | Hexagon, 37 across flats | Flex on an 87 mm curve, 0.2 | 2.25 / 0 | 1,164 / 1,186 | Yes, full |
| Tile driver T1-A | 22 × 14 | Flat, 0.8 | 2.7 / 0 | 312 / 308 | **No**, by 1 % |
| Tile driver T1-C | 22 × 14 | Flat, 0.8 | 2.7 / 0 | 325 / 308 | **No**, by 6 % |
| Tile driver T1-B (not a T1 part now) | 22 × 14 | Flat, 0.8 | 2.7 / 0 | 242 / 308 | Yes |
| Tile driver, ring form (concept) | Hexagon, 35 across flats, 14 hole | Flat, 0.8 | 2.7 / 0 | 325 / 691 | Yes |
| Blanking plug insert | 20 × 6 | Flat, 0.8 | 0.6 / 0 | 17 / 240 | Yes |
| Wiring node | 60 × 20 | Flat, 1.6 | 6 / 4 | 1,956 / 2,400 | Yes |
| EEG amplifier, two chips, nine channels | 60 × 20 | Flat, 1.0 | 1.5 / 2.5 | 1,755 / 2,400 | Yes |
| Hub | 100 × 64 | Flat, 1.6 | 14 / 4 | 12,800 / 12,800 | **Just**, nothing spare |
| Goggle board, one per side | 45 × 9 | Flat in the arm, 0.8, flex tail | 1.6 / 1.2 | 410 / 810 | Yes |
| Nasal tip | 16 × 6 | Flex, 0.2 | 1.6 / 0 | 58 / 96 | Yes |
| Ear clip heart sensor | 12 × 7 | Flex, 0.2 | 1.2 / 0 | 47 / 84 | Yes |
| Pad, vibration and net plugs | 22 × 8 | Flat, 0.8 | 1.5 / 0 | 50 / 176 | Yes |
| Owner's module tester | 70 × 50 | Flat, 1.6 | 4 / 2 | 2,000 / 3,500 | Yes |

An audio cup needs no board (`REQ-AUDIO-04a`). Parts lists for every row are in the JSON file. **No source gives a copper weight for any board.**

### Mounting, connectors and keep-outs

| Board | Mounting and datum | Connectors | Keep-outs |
|---|---|---|---|
| Tile light board | Bonded to an aluminium plate; lattice centred on the tile axis | Flex tongue to the driver | Whole face is optical |
| Tile driver | Three bosses in the tile wall | 20 pads, 12 mm off the middle | 14 mm hole for the post; seal band |
| Blanking plug | Overmoulded | Two gold pads | Pad places open (`OI-SHELL2-15`) |
| Wiring node | Two bosses on the inner bowl; the rear boss contacts are the datum | Tails inboard, boss contacts outboard | Coils; no loop round the bowl |
| EEG amplifier | Standoffs, inboard of the node | Net connector at the lower edge; 20-way link to the node | LED supply pairs, tail bundle, other clocks |
| Hub | Four screws to its housing; the boss mate is the datum | USB-C and accessories on the lower and side edges | Antenna end; heatsink over the boost; isolation gap (`OI-PWRSRC-10`) |
| Goggle board | Slot in the arm | Lens flex at the front, cable at the back | 8 mm from lens magnets, except the seat sensor |
| Nasal tip, ear clip, plugs | Inside the part | Soldered cable or plug contacts | Optical window; stimulation pads |
| Module tester | Four screws; the socket seat is the datum | USB-C on a short edge | No 24 V supply is fitted, so a module's lights cannot be driven |

### Notes on single boards

- **Tile driver.** The TPS92612 regulator controls one string, so T1-A needs seven of them. That is what fills the board. I assumed T1-C also has seven strings. The outline belongs to the retired tile.
- **Node and EEG board** stack in the 60 × 20 mm strip at the back that no tile covers. Together they are about 17 mm deep, and 26.5 mm is available. The fit parts want the same strip, see [mechanical.md](mechanical.md) §2.
- **EEG board.** Sized for two 64-pin converters (G2-4). A smaller four-channel second chip would free about 80 mm².
- **Hub.** Includes the 64-pin safety processor (G2-1), and 80 mm² for power-loss sensing and a fast cut of the outputs (G2-2). The discharge resistor is inside the store charger's allowance. The goggle limits, second supply cut, extra comparators, contact check switches, stop latch and over-voltage cut in [safety-circuits.md](safety-circuits.md) have no area here. A flat 100 mm board stands 12.4 mm off the shell's curve at its corners. Two boards of 50 mm with a flex joint would lie closer.
- **Module tester** (G2-5). One socket, good and replace lights, no light test. The design is P9's.

## 5. What needs a decision

| Question | Recommendation |
|---|---|
| Keep `SH2-DRC-03` at 50 mm? | Electrical to re-derive it for these boards before layout |
| Ring-shaped tile driver board? | Yes; it also makes room for the heat post |
| Hub store beside the board? | Yes, and allow a slightly larger hub if the housing can take it |
| Copper weight | Electrical to set it from current and temperature rise |

## 6. Assumed values, for the register

None has a source. Each needs a row in the register when the main session accepts it.

| Value | Assumed | Used for |
|---|---|---|
| Fill limit, controller and EEG boards | 55 % | Whether parts fit |
| Fill limit, hub and tester | 50 % | Same |
| Fill limit, small boards and node | 60 % | Same |
| Space added round each part | 0.25 mm each side | Parts area |
| Small parts on a controller | 60 of 0402 size, 6 of 0805 | Parts area |
| Over-temperature circuit | 4 quad comparators, 4 dual transistors, buffer, diode, test switch, driver, 18 small parts | Parts area |
| Keep-out round a post; round the clamp boss | 8 mm; 5 mm radius | Free area |
| Contact field and its offset | 24 × 8 mm, 12 mm | Free area and reach |
| Flex arm and tail width | 10 mm | Outline |
| Board may pass its own tiles by | 5 mm | Free area |
| Node position | Back midline, 13 mm above the ear canals | Tail lengths |
| Hub part groups without a chosen part | See the JSON file, marked `allow` | Hub area |
| Rear boss contacts on the node | 68, itemised in safety-circuits.md §11 | Node area. 78 fitted pins were not checked for area |
| All "other board" outlines in §4 | As listed | Area checks |

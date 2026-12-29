# Board outlines and first area checks

**Status:** Working draft, redrawn 2026-12-26 for the one-shell helmet, and 2026-12-29 for 16 mm sockets. Not a controlled document. The two-bowl version (35 tiles, clamp plates, a rear hub) is in git history.

**Basis:** [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8: one shell, 34 sockets, 20 standard tiles, electronics split on and off the head. Socket positions and numbers are those of [layout34.md](../layout34/layout34.md). The stack, holes and contacts are those of [structure.md](../structure/structure.md).

**Files:** [board-envelopes.ts](board-envelopes.ts) makes [board-envelopes.json](board-envelopes.json) and the two drawings below. `bun hardware/design/interfaces/board-envelopes.ts --check` reproduces them in about a minute.

**Everything here is calculated. Nothing has been measured.** No document gives an outline for any of these boards, so every outline is a proposal. Mating faces are in [mechanical.md](mechanical.md).

## 1. Results

- **Seven boards work, and all seven meet the 50 mm rule** if each amplifier sits near its own sockets. The longest light-sensor trace is 48 mm, 2 mm inside the limit.
- **Five boards need two small analogue areas, and two boards need one.** With one area on every board, five miss at 58 to 64 mm.
- **Nine boards do not fix it.** The best nine-board split still has a 56 mm trace, and the wiring node and the safety processor provide for eight boards.
- **Use the grouping in [structure.md](../structure/structure.md): 3, 3, 5, 5, 6, 6 and 6 sockets.** The grouping proposed in layout34.md leaves one board at 60 mm.
- **Every heat-post hole is 16.4 mm,** and all 20 contacts stay clear of it.
- **The controller's parts fit** on two of each board's stiff plates, 40 to 44 % filled against a limit of 55 %. No part may be taller than 2.0 mm, or 1.3 mm near a plate's corners.
- **The hub is now two boards:** about 96 × 62 mm on the head, best made as two halves, and 62 × 35 mm off the head.
- **The tile's driver board must be the ring form.** The heat post takes the middle of the tile, so the 22 × 14 mm outline can no longer be used. It is cut to 17.3 mm from the middle at the two catches and to 19.5 at the key corner, and still fits with room to spare.
- **The 16 mm sockets cost little here.** The floors move out 2 mm, so boards grow by about 1 % and the longest trace stays at 48 mm. Board A was expected to reach 49.
- **A 1.0 mm spacer goes under the contact pins** of every socket, on the head side of the controller board.

## 2. The seven controller boards

![Seven controller boards laid flat](board-envelopes-controllers.svg)

Each socket gets one flat, stiff plate that lies on the flat floor of its pocket. The plate holds that socket's 20 contacts and has the 16.4 mm hole. Short flex bridges join the plates. The controller's parts sit on two of the plates.

| Board | Sockets | Outline box, mm | Area, cm² | Plates with parts | Filled | Analogue areas, and the sockets each serves | Longest trace, mm | Same with one area, mm | Tail to node, mm |
|---|---|---|---|---|---|---|---|---|---|
| A | 1, 2, 3, 6, 7, 10 | 114 × 132 | 57.0 | 3, 10 | 44 % | On 3: 1, 3, 6, 10. On 7: 2, 7 | 48 | 62 | 298 |
| B | 4, 8, 11, 13, 16, 18 | 118 × 133 | 55.2 | 8, 18 | 44 % | On 11: 4, 8, 11, 18. On 16: 13, 16 | 45 | 58 | 192 |
| C | 5, 9, 12, 14, 17, 19 | 118 × 133 | 55.2 | 9, 19 | 44 % | On 12: 5, 9, 12, 19. On 17: 14, 17 | 45 | 58 | 192 |
| D | 15, 20, 21 | 81 × 90 | 27.3 | 15, 20 | 40 % | On 20: all | 43 | 43 | 186 |
| E | 22, 24, 26, 29, 33 | 120 × 127 | 46.7 | 26, 33 | 44 % | On 26: 22, 26, 29, 33. On 24: 24 | 48 | 64 | 84 |
| F | 23, 25, 27, 30, 34 | 120 × 127 | 46.7 | 27, 34 | 44 % | On 27: 23, 27, 30, 34. On 25: 25 | 48 | 64 | 84 |
| G | 28, 31, 32 | 83 × 91 | 27.6 | 28, 31 | 40 % | On 31: all | 45 | 45 | 53 |

B and C are mirror images, and so are E and F. The trace is measured along the plates and bridges, round the holes, from the middle of the contact field to the middle of the analogue area. A real layout may add a few millimetres, so **board A has no room for detours**. The middle of every contact field, its row direction, every hole and every outline are in the JSON file.

### What all seven share

| Item | Value | Source or status |
|---|---|---|
| Construction | Rigid-flex, 4 layers, 0.80 ± 0.08 mm at the plates, 0.20 mm flex | Decided (`PCB-1`, NP-DRV-SHELL-002) |
| Plate | Hexagon, 34 mm across flats, one per socket; a plate that carries only contacts can be cut smaller | Proposed |
| Heat-post hole | 16.4 mm, on the socket's middle | [structure.md](../structure/structure.md) §4 |
| Contacts | 20 in three rows at 2.54 mm (7 + 7 + 6), field 18 × 7.5 mm, its middle 12.5 mm from the socket's middle | [structure.json](../structure/structure.json), contacts |
| Contact spacer | FR4, 1.0 mm, 8.6 × 18.2 mm, with 20 holes of 2.1 mm. Bonded to the plate's head side, inside the 9.2 × 18.8 mm floor opening. One a socket, 34 in all, 6 g | [structure.md](../structure/structure.md) §3. It stops the plate bending under the springs. The plate's outline, holes and traces do not change |
| Which side the contacts are on | Towards either of the two catch flats; the table uses the better one for each socket. The tile then fits one way round | Proposed |
| Bridges | 10 mm wide. Each needs 5 mm of straight flex at both ends and a 12.5 mm radius: 13 to 17 mm for the 15 to 30° between two floors | Calculated from `REQ-BR2-01` and `REQ-BR2-03`. The gaps are wide enough; one plate edge is cut back 0.4 mm |
| Position | Outer face of the socket frame, 18.25 mm from the emitting face (it was 16.25 with 14 mm tiles) | [structure.md](../structure/structure.md) §7 |
| Height for parts | Within 16 mm of the socket's middle: 3.0 mm nominal, 2.0 worst case. At the plate's corners: 1.3 worst case | Calculated |
| So near the corners | Not the amplifier (1.45 mm) or the ground diode (1.35 mm). At board G's plates 1.5 mm is free | Calculated |
| Fixing and datum | Each plate screws to its own pocket floor; the hole sets position, the contact field sets the turn | Proposed |
| Keep-outs | No conductor loop round the head; no board over a fluxgate or cancellation coil | Fluxgate distance has no figure (`OI-EMCCAV-11`) |
| Copper weight | **No source gives one** | Must follow the LED supply current; six tiles need the most |

**Mass.** Full plates at every socket weigh about 41 g, against 23 g for the stiff areas in the weight estimate. With contact-only plates cut to the contact field, about 29 g. So this layout adds 6 to 18 g to the 2,100 g in structure.md (calculated, copper not counted). The spacers' 6 g are already in the 2,100.

### The 50 mm rule: what it protects, and four ways to meet it

`SH2-DRC-03` limits the run of the photodiode lines `PD1_K` and `PD2_K`, the temperature line `NTC` and their ground, from the tile's contacts to the amplifier (NP-DRV-SHELL-002 §2.2 and §3.3). These lines carry 14 to 72 µA at high impedance and lie beside switched LED current. The rule protects the dose reading, and the EEG from pick-up. It does not limit power or digital lines. No document derives the figure 50 itself.

| Option | Longest trace, mm | Boards over 50 mm | Cost |
|---|---|---|---|
| Seven boards, one amplifier area each | 64 | 5 of 7 | None |
| **(a) Seven boards, one or two local areas** | **48** | **None** | **On five boards: one more amplifier, gain switch and temperature switch, about 40 mm² of parts, and two more analogue inputs or one more selector switch** |
| (b) Nine boards, one area each, sockets regrouped for the shortest trace | 56 | At least 1 of 9 | Two more tails, supply switches and safety signals. The wiring node, `SAFE_EN` and `OT_OK` provide for eight, and the safety processor has six pins free, or four with the second supply cut |
| (c) Seven boards, one area, measured as a straight line to the photodiode contacts instead of the field's far end | 55 straight, 64 as traced | 3 of 7 straight, 5 of 7 traced | Changes the reading, not the pick-up. Regrouping the sockets gives 49 mm straight, but 58 mm or more as traced |

- **Recommend (a).** It meets the rule by the strictest of the readings, and leaves the limit alone.
- **The true origin is further away, not nearer.** The photodiode sits at the middle of the tile's light board, about 27 mm of line before the contacts (assumed route). Counted from there, (a) reaches about 75 mm and one area about 90 mm. The rule counts from the tile's contacts, and the 27 mm is the same in every option. **The tile's own run needs its own shielding rule,** which nobody has written.
- (a) and (b) can be combined with eight boards if board A's layout does not close.
- **The controller has the inputs:** 11 external analogue channels, 2 used, 4 needed. No full pin map exists yet, so check that those pins are free of other jobs.

### The over-temperature signal

Each board gives the safety processor its own signal (G2-3). The proposed circuit ([safety-circuits.md](safety-circuits.md) §2) needs about 130 mm² of parts, over a quarter of the 460 mm² total. Safety has not reviewed it. The tail has 14 conductors and the node 112 tail contacts for eight positions. These signals must stay separate up to the safety processor. The 68 conductors from the node to the head board remain, now as one flex cable that nobody opens ([split-architecture.md](split-architecture.md) §7.1).

### If the open choices go the other way

| Choice | Effect on these boards |
|---|---|
| Back to 14 mm sockets | The floors move in 2 mm. Figures were 1 to 2 % smaller, and the longest trace the same 48 mm |
| Tiles moved out 1 mm | Same direction, half the size |
| `OI-SINK-10`, smaller exterior | Comes straight off the 1.3 mm left at the plate corners |
| 18 mm cap | The contact field moves out 1.6 mm and no longer fits a 34 mm plate |

## 3. Clamp plates

**Superseded:** there are no clamp plates. Each tile has its own two-leaf catch ([structure.md](../structure/structure.md) §2).

## 4. The other T1 boards

![Other boards to one scale](board-envelopes-others.svg)

"Needs" is the parts area with 0.25 mm added all round, divided by the fill limit.

| Board | Outline, mm | Form and thickness, mm | Height top / bottom, mm | Needs / has, mm² | Fits |
|---|---|---|---|---|---|
| Tile light board, T1-A | Hexagon, 37 across flats, cut to 17.35 from the middle over 14.9 at the two catches, and to 19.7 at the key corner | Flat, 0.4 | 2.61 / 0 | 853 / 1,147 | Yes |
| **Tile driver, ring form, T1-A** | Hexagon, 35 across flats, 14 hole, cut to 17.3 from the middle at the two catches and to 19.5 at the key corner | Flat, 0.8 | 2.7 / 0 | 361 / 710 | Yes |
| Tile driver, old 22 × 14 outline | Superseded: the heat post takes the same middle | | | 394 / 308 | **No** |
| Contact spacer | 18.2 × 8.6 | Flat, 1.0 | 0 / 0 | No parts | - |
| Blanking plug insert | 20 × 6 | Flat, 0.8 | 0.6 / 0 | 17 / 240 | Yes |
| Wiring node | 60 × 20 | Flat, 1.6 | 6 / 4 | 1,956 / 2,400 | Yes |
| EEG amplifier, two chips, nine channels | 60 × 20 | Flat, 1.0 | 1.5 / 2.5 | 1,755 / 2,400 | Yes |
| **Head board** | 96 × 62, as two halves of 48 × 62 | Flat halves, flex joint, 1.0 | 14 / 4 | 11,800 / 11,904 | **Just**, nothing spare; T2 needs about 500 mm² more outline |
| **Off-head board** | 62 × 35 | Flat, 1.6 | 14 / 4 | 4,300 / 4,340 | **Just** |
| Hub, 100 × 64 | Superseded by the two boards above | | | | |
| Goggle board, one per side | 45 × 9 | Flat in the arm, 0.8, flex tail | 1.6 / 1.2 | 410 / 810 | Yes |
| Nasal tip | 16 × 6 | Flex, 0.2 | 1.6 / 0 | 58 / 96 | Yes |
| Ear clip heart sensor | 12 × 7 | Flex, 0.2 | 1.2 / 0 | 47 / 84 | Yes |
| Pad, vibration and net plugs | 22 × 8 | Flat, 0.8 | 1.5 / 0 | 50 / 176 | Yes |
| Owner's module tester | 70 × 50 | Flat, 1.6 | 4 / 2 | 1,898 / 3,500 | Yes |

An audio cup needs no board (`REQ-AUDIO-04a`). Parts lists for every row are in the JSON file. **No source gives a copper weight for any board.**

### Mounting, connectors and keep-outs

| Board | Mounting and datum | Connectors | Keep-outs |
|---|---|---|---|
| Tile light board | Bonded flat to the aluminium plate, 3.23 mm behind the face; lattice centred on the tile axis | Flex tongue to the driver | Whole face is optical; the squeezed leaves pass its two cut sides |
| Tile driver | Three bosses in the tile wall; two sides cut for the leaves | 20 pads, 12.5 mm off the middle | 14 mm hole for the post; seal band |
| Blanking plug | Overmoulded | Two gold pads | Pad places open (`OI-SHELL2-15`) |
| Wiring node | Two bosses on the socket frame | Tails inboard, a 68-way flex to the head board outboard | Coils; no loop round the head |
| EEG amplifier | Standoffs, inboard of the node | Net connector at the lower edge; 20-way link to the node | LED supply pairs, tail bundle, other clocks |
| Head board | Screws to the rear of the shell, outside the shield | Cable entry and accessories on the lower and side edges; the 68-way flex through one filtered opening | Isolation gap (`OI-PWRSRC-10`); no fan, so its cover must carry its heat away from the rear tiles |
| Off-head board | Screws to the unit's housing | USB-C, cable to the head, fan | Antenna end; heat plate over the 24 V converter; the 22 F store beside the board |
| Goggle board | Slot in the arm | Lens flex at the front, cable at the back | 8 mm from lens magnets, except the seat sensor |
| Nasal tip, ear clip, plugs | Inside the part | Soldered cable or plug contacts | Optical window; stimulation pads |
| Module tester | Four screws; the socket seat is the datum | USB-C on a short edge | No 24 V supply is fitted, so a module's lights cannot be driven |

### Notes on single boards

- **Tile light board.** It carries 28 near-infrared and 24 red LEDs on a 61-site lattice of 4.4 mm ([tile.md](../tile/tile.md) §3), in place of 90 on a 3.80 mm flex. Six sites stay spare. The 1064 nm tile has no layout yet.
- **Tile driver.** T1-A has six strings, four of 7 near-infrared and two of 12 red, so it has six regulators, each an amplifier with a transistor and a sense resistor. The transistor's body is an allowance: none is chosen, and each may have to lose about 0.5 W at the pulse peak.
- **Node and EEG board** stack in the 60 × 20 mm strip at the back that no tile covers. Together they are about 17 mm deep, and 23.5 mm is available inside the shield (18.25 + 5.25). The fit parts want the same strip, see [mechanical.md](mechanical.md) §2.
- **EEG board.** Sized for two 64-pin converters (G2-4). A smaller four-channel second chip would free about 80 mm².
- **Head board.** The parts and areas are in [split-architecture.md](split-architecture.md) §7.1. As one flat board its corners stand 12 mm off the shell's curve; as two halves, 6 mm.
- **Module tester** (G2-5). One socket, good and replace lights, no light test. The design is P9's.

## 5. What needs a decision

| Question | Recommendation |
|---|---|
| Two local analogue areas on boards A, B, C, E and F? | Yes, seven boards kept |
| Which grouping: structure.md or layout34.md? | structure.md. The frame pieces already follow it |
| Which end of the catch axis does each contact field face? | As drawn. The key corner stands a quarter turn from the contacts ([structure.md](../structure/structure.md) §3), so changing the end turns that socket's key half way round |
| Copper weight | Electrical to set it from current and temperature rise |

## 6. Assumed values, for the register

None has a source. Each needs a row in the register when the main session accepts it.

| Value | Assumed | Used for |
|---|---|---|
| Fill limit, controller and EEG boards | 55 % | Whether parts fit |
| Fill limit, head board, off-head board and tester | 50 % | Same |
| Fill limit, small boards and node | 60 % | Same |
| Space added round each part | 0.25 mm each side | Parts area |
| Small parts on a controller | 60 of 0402 size, 6 of 0805 | Parts area |
| Over-temperature circuit | 4 quad comparators, 4 dual transistors, buffer, diode, test switch, driver, 18 small parts | Parts area |
| Stiff plate | Hexagon, 34 mm across flats | Free area, traces |
| Clear ring round the hole; round the contact field | 0.5 mm; 1 mm | Free area |
| Contact field | 18 × 7.5 mm | Free area and reach |
| Length of the driver board's cuts | 14.9 mm, as the light board | Its area |
| Regulator transistor and reference on the driver | SOT-23 each | Parts area |
| Trace path | Through the middle of each bridge and round each hole at 12.5 mm radius | Trace length |
| Line on the tile, photodiode to contacts | 26.5 mm | §2, option (c) |
| Parts of one analogue area | Two switches, amplifier, gain switch, 10 of 0402 size | Parts area |
| Flex bridge and tail width | 10 mm | Outline |
| Node position | Back midline, 13 mm above the ear canals | Tail lengths |
| Head and off-head board areas | From split-architecture.md §7.1 | Area checks |
| Flex to the head board | 68 ways, itemised in safety-circuits.md §11 | Node area |
| All "other board" outlines in §4 | As listed | Area checks |

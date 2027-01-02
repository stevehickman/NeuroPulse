# Reconciling the interface files with the one-shell helmet

**Status:** Working note, 2026-12-26. Not a controlled document. No limit is changed here and no safety control is removed.

**Basis:** [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8 (one shell, 34 sockets, 20 tiles, split electronics, ear notch), [structure.md](../structure/structure.md), [split-architecture.md](split-architecture.md), [layout34.md](../layout34/layout34.md) and [thermal.md](../checks/thermal/thermal.md).

**Updated 2026-12-26** after the tile, the structure and the test piece were settled ([tile.md](../tile/tile.md), [structure.md](../structure/structure.md), [test-piece.md](../cad/test-piece/test-piece.md)).

**All figures are calculated or assumed. Nothing has been measured.**

## 1. Results

- **Controller boards: keep seven, and give five of them a second small analogue area.** The longest trace is then 48 mm, inside the 50 mm rule. The rule stays as it is.
- **Each board's controller has enough analogue inputs for two amplifier areas,** but nobody has drawn all its pins together (§2).
- **Every live figure now has one value in the interface, parts, checks and test files.** §3 lists where other files still differ.
- **Eight contradictions need a decision** (§3, first table). Four are for Safety or Clinical.
- **Every T1 part now has a bench row.** One row is expected to fail as designed: face temperature at 30 °C. Contact travel now passes at worst case, with 0.01 mm to spare.

## 2. Controller boards

### Where the 50 mm rule comes from

`SH2-DRC-03` limits the run from a tile's contacts to the photodiode amplifier: `PD1_K`, `PD2_K`, `NTC` and their ground (NP-DRV-SHELL-002 §2.2, §3.3, `REQ-EMI-01`).

- **It protects the light dose reading.** The lines carry 14 to 72 µA at high impedance, beside switched LED current.
- **It also protects the EEG** from what those lines pick up and radiate.
- It does not limit power, bus or enable lines.
- **No document derives the figure 50.** That is a reason to ask its owner, not to relax it.

### The comparison

| Option | Longest trace, mm | Boards over 50 mm | Cost |
|---|---|---|---|
| Today: seven boards, one amplifier area each | 63 | 5 of 7 | None |
| **(a) Seven boards, one or two local areas** | **48** | **None** | On five boards, one more amplifier, gain switch and temperature switch: about 40 mm² |
| (b) Nine boards, one area each, sockets regrouped | 56 | At least 1 of 9 | Two more tails, supply switches, `SAFE_EN` and `OT_OK` lines, where eight positions exist |
| (c) Seven boards, one area, distance measured in another way | 54 straight, 63 traced | 3 of 7, or 5 of 7 | None in parts. The pick-up does not change |

**Recommendation: (a).** Boards, socket groups, outlines, contact positions and 16.4 mm holes are in [board-envelopes.md](board-envelopes.md) §2 and its JSON file.

- **(b) does not meet the rule** and uses safety signals that the 64-pin processor can hardly spare: six pins are free, or four with the second supply cut.
- **(c) goes the wrong way.** The true start of the signal is the photodiode, about 27 mm of line before the contacts (assumed route). From there (a) reaches about 75 mm and one area about 90 mm.
- **The first 27 mm, inside the tile, has no shielding rule at all.** The tile's owner should write one.
- layout34.md hoped for nine boards within 47 mm. That is a straight line; as a real trace round the holes it is 56 mm.

**Still open:** board A has 2 mm in hand and no room for detours. The EMC owner should confirm the reading of the rule.

### Does the controller have the analogue inputs?

| Point | Answer |
|---|---|
| External analogue channels on the controller, STM32G071KB in 32 pins | 11 |
| Used by a board with one amplifier area | 2 |
| Needed by a board with two areas | 4 |
| Verdict | **Enough channels.** No selector switch is needed |
| Still open | **No full pin map exists.** The analogue pins must also stay clear of the bus, enable, address and over-temperature lines. Draw the map before the schematic |

## 3. Contradictions

### Need a decision

| # | Figure | One file | Another file | My view | Who decides |
|---|---|---|---|---|---|
| 1 | Where the storage sits | Off the head: PROGRAM_PLAN.md §8 wording | On the head: split-architecture.md §2 | Head. The main processor cannot run its storage over a cable | The principal |
| 2 | Face temperature with the worst six tiles in a 30 °C room | Limit 42 °C | 42.5 °C with the settled post, 42.7 with the first ([thermal.md](../checks/thermal/thermal.md) §5) | It fails, at full design power. Four protocols do pass at 30 °C with typical LEDs, none with margin. The limit stays | Safety (D30) |
| 3 | Over-temperature trip point | 62 °C, CLAUDE.md §4.2 | 65 °C in other documents (D18) | None made | Safety |
| 4 | Contact check limit | 10 kΩ, firmware | 5 kΩ, two requirements (D19) | The stricter, until ruled | Safety and Clinical |
| 5 | Latch interlock | Four closed latches required, NP-TOOL-SHELL2-001 (`OI-TSHELL2-02`) | No latches exist in one shell | Safety must say that it falls away, or name what replaces it | Safety |
| 6 | Connection order of the tile's contacts | Seat contact last, by contact length, NP-DRV-SHELL-002 | One contact height; the pad of contact 19 is set back 0.30 mm, structure.md §3 | An equivalent is proposed, not accepted (D13) | Safety |
| 7 | Worn mass | Ceiling 2,000 g | About 2,040 g, and 14 to 26 g more once the cable end and new boards are counted | Accept for the test piece. Make goggles and cups detachable (D27): 1,840 g without them | The principal (D31) |
| 8 | Travel of the seat contact at worst case | It must close a circuit | 0.01 mm, structure.md §3 | It may not touch, and the socket then stays off. That is the safe way to fail. The other 19 have 0.306 mm against 0.30 wanted | Safety (D33) |

### One file is out of date

Right values are used in the files I edited. "Outside" means that I could not edit the file.

| Figure | Right | Out of date | Owner of the correction |
|---|---|---|---|
| Groups of sockets on the boards | 3, 3, 6, 5, 5, 6 and 6 (structure.md, weight.json) | layout34.md §6: 6, 6, 6, 5, 4, 4 and 3. Its board D reaches 59 mm even with two areas | Marked as history there |
| Tiles lit at once | Any five at 25 °C and any two at 30 °C, with the 2.5 °C margin; any nine and any five without it | "6 to 10" in weight-report.md, "six is easy" in layout34.md | Corrected there |
| Heat post | 3.95 K/W: 13 mm post, 13.7 long, 15 mm cap | 4.07 for the same post when 16.45 long; 4.39 for the first post | Corrected in the interface, parts, test and thermal files. structure.md §5 still gives 39.7 and 42.7 °C for the first post, and says so |
| Post cap | 15 mm; 15.9 is the largest that fits | 18 mm in heat-options.md §5's table and note (d) | Thermal is corrected. heat-options is marked as history |
| Controller board hole | 16.4 mm | 16 mm keep-out in the first board-envelopes.md | Corrected |
| Parts height on the controller | 1.9 mm near the post, 1.2 at plate corners | 1.45 mm everywhere, NP-DRV-SHELL-002 and the R-BOARD slot | EE |
| Contact pattern | Three rows at 2.54 mm | Two rows at 2.00 mm, NP-HW-HEXTILE-001 and NP-DRV-SHELL-002 | Tile and shell owners |
| Contact life | Not settled: 1,000 cycles (shell) or 500 (tile) | Both | EE; I test to 1,000, the stricter |
| Helmet mass | 2,040 g; 1,840 without goggles and cups | 1.99 kg in lighter.md, 2.34 kg in weight-report.md and support-arm.md | Marked as superseded in each |
| Head end of the cable | About 95 g, itemised in split-architecture.md §6.1 | 87 g in structure.md, 110 g in weight-report.md | Structure. The parts register follows structure.md so that the totals agree |
| Stiff area of the controller boards | 29 to 41 g | 23 g in lighter.ts | lighter, outside |
| Tile mass | 12.7 g without post and catch (254 g for 20) | 13.3 g in radial-stack.md (465 g for 35) | Superseded there |
| Heat or supply watts | 18.9 and 14.1 W of supply are 12.3 and 9.2 W of heat, for 20 tiles | Files that say "watts" alone | Say which, each time |
| Tail conductors | 14, or 15 if a second logic ground is added (N4) | 13 in the controlled documents | EE, with Safety |
| `OT_OK` place in the tail | Contact 14, nets.csv | Contact 10 in an earlier draft | Corrected in nets.csv |
| Sockets, tiles, boards | 34, 20 and 7 | About 80 sockets and 18 boards in documents; 35 tiles in cad/large | Documents; cad/large is history |
| Socket contacts | 20 | 19 in NP-ART-001 A3 | NP-ART-001 |
| Near-infrared and red LEDs a tile | 28 and 24, on 61 sites | 45 and 45 on 91 sites, NP-HW-HEXTILE-001 | Tile owner, after the bench test |
| LED strings a tile | Six: 4 of 7 and 2 of 12 | Seven, in the first board-envelopes.md and parts register | Corrected |
| Tile nearest the ear edge | 2.4 mm at six sockets | 5 mm, measured straight up, in older notes | Corrected in layout34.md |
| Light protocols refused with 20 tiles | 11 of 22, and all four composites | Nine, in weight-report.md §B | Corrected in a note there |
| Safety review faults N1 to N12 | Status in split-architecture.md §9 | H-safety-circuits.md lists them all as open | Safety, at its next review |
| Head board | Two halves, 96 × 62 mm together, 5,950 mm² | 95 × 62 mm is 5,890 mm², 10 short of the 5,900 needed | Corrected in board-envelopes.md |
| Goggle seat sensor when the goggles are off | No answer must read as "not seated" | The circuit was drawn for fixed goggles | Safety; noted in the parts register and row F26 |

## 4. Edits owed to controlled documents and shared scripts

None was made. Each needs its owner.

| Document or file | Edit |
|---|---|
| `scripts/check-thermal-multitile.ts` line 230, and `scripts/check-thermal-sink.ts` | The grid joins cells by a distance cut-off, so results depend on the order of the list. Join by shared border and distance, as `radial-stack.ts` now does |
| NP-THERM-SINK-001 §3a, §7, §8 | Recheck after that fix. The graphite film and the post are safety parts |
| NP-DRV-SHELL-002 | Seven boards for 34 sockets; 14 tail conductors; three contact rows; no clamp or lamination; local analogue areas. `SH2-DRC-03` should name its nets and both measuring points |
| NP-TOOL-SHELL2-001, NP-TOOL-SHELL-002 | One shell and a screwed frame: no bowls, latches, clamps or rim bead |
| NP-TOOL-HEXTILE-001 | Catch leaves in place of the plunger (`F-TH-03`); lip in place of the gasket groove; key `F-TH-01` still has no size |
| NP-HW-HEXTILE-001 | Contact rows; seat pad set back on contact 19; ring-shaped driver board, 14 mm hole, cut at the two catches; 61-site light board and six strings; the 70 °C cutoff; a shielding rule for the photodiode run in the tile |
| NP-HEX-ZM-001 | 34 sockets, their numbers and zones; the rim bonding test without latch corners |
| NP-HW-HUB-001, NP-TOOL-HUB-001 §2 | Head board and off-head unit; housing, fan and store off the head |
| NP-FW-HUB-001 §2.5 | The cable link as a new path that must be encrypted; a second signed image |
| NP-PWRSRC-001 §8, §16 | Off-head unit, 24 V cable, power sensed on the head, the tone |
| NP-FMEA-001, NP-FMEA-GEOM-001 and the risk file | Cable faults, snagging at the neck, hot off-head unit, a catch that lets go, a lost heat film. Remove the clamp and latch rows only by Safety's decision |
| NP-ART-001 | Socket frame, catch, blanks, post and insert, head and off-head boards, cable, EEG net and board, goggle board, module tester; 20 contacts |
| NP-EMC-CAV-001 | No bowl seam; the notch as part of the open mouth (`OI-EMCCAV-18`); one cable entry |
| NP-HW-AUDIO-001 | On-ear cups or bone conduction; `REQ-AUDIO-02` |
| NP-FAI-HUB-001, NP-FAI-001 | Checks written for one hub, clamps and latches |
| NP-FW-BENCH-001 and `OI-SIMFW-10` | A rig that includes the cable break-out and a warm dummy head |
| CLAUDE.md §4.1, §4.4, §4.5 | Antennas and store in an off-head unit; one shell. The principal's edit |
| `docs/status/unjustified-choices.md` | Rows for the assumed values in §5 and in each design file's last section |

**Design files still different:** lighter.ts (23 g of stiff board, §3), structure.md §5 (first post) and the cad/large files, which are history.

## 5. Values assumed here, for the register

| Value | Assumed |
|---|---|
| Photodiode to contact field, along the tile | 27 mm |
| Flex bridge | 10 mm wide, with 5 mm of straight at each end |
| Local analogue parts on a board | About 40 mm² |
| Standard bench currents and cable lengths | As split-architecture.md §4 |
| 200 g for a drop, 118 N and 28 to 42 N for the support arm | From structure.md and support-arm.md, where they are assumptions |

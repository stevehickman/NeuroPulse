# Brief for the checking engineer

**Status:** 2026-12-27, for draft D of the design. Not a controlled document.

**Scope:** What an independent electrical engineer should check on the EEG demonstrator, before the board is laid out and before anyone wears it.

## 1. What it is

- A soft net with 11 wet electrodes, a battery box at the waist, and a Bluetooth link to a laptop. It reads brain signals (EEG). It gives no stimulation.
- **Nothing is built.** The design was drawn, simulated and reviewed three times by programs. **No engineer has seen it.**
- It is a one-off for a showing. It is not a product and claims no standard.
- **Nobody wears it until both sign-offs in §5 and §6 are done.** Nothing is released for ordering either.

## 2. The safety idea in four lines

1. Six 100 kΩ resistors stand in every lead: three in a bead, three in a block, sealed apart.
2. Four AA cells give at most 7.3 V. The bound uses 9.74 V.
3. Any single fault in the box: **16.4 µA** at most in one electrode. After one hidden shorted resistor: **19.7**. One sealed place full of salt water: **32.8**. The aim is under 50 µA, direct.
4. No program is needed for any of this.

## 3. Files to open, in this order

| File | Why |
|---|---|
| [safety.md](safety.md) | Fault table, what is not covered, rules in use |
| [np-eeg-demo.pdf](eeg-board/np-eeg-demo.pdf) | Schematic, five pages. Pages 1 and 2 carry the safety |
| `eeg-board/np-eeg-demo.kicad_sch` | The same for KiCad 7 or later. **Run its electrical rules check: we could not** |
| [board.md](eeg-board/board.md) | How it works, simulation results, routing plan |
| [bom.csv](eeg-board/bom.csv) | Parts and where each was confirmed |
| [net.md](net/net.md) §3 | Beads, block, plug, potting |
| [test-plan.md](test-plan.md) | Bench steps before wear |
| [review-3.md](review-3.md), [review-response-3.md](review-response-3.md) | Last review and answers |
| `sim/run.sh`, `eeg-board/build.sh` | Rerun every simulation and check. Needs ngspice, KiCad 7 and Python |

## 4. Known open points

| Point | State |
|---|---|
| **The current limits,** 10 µA normal and 50 µA with one fault, from IEC 60601-1 | From search extracts. **Not read in the standard** |
| **Both sealed places flooded, or the plug cable worn and wet, and then a box fault** | Over the limit: 61 to 161 µA for the cable, no limit at all for both places. Rests on potting, the covering and wet tests |
| **Lithium-ion cells, a cell contact on an electrode line, and one place flooded** | 56.6 µA. D6 and F0 take away every other place that these cells could reach |
| D6 and F0 as a pair | Sums only. F0 must open before D6 overheats, down to 12 V of cells |
| The 1.9 V added for the converter's inner supply | A forum figure for a sister part |
| TL431 current below its threshold | Read by eye from a typical curve, times 1.75 and 2.2 |
| ADS1299-4 pins 1 to 8 | The data sheet is silent. Each pair goes to the supply through 100 kΩ |
| Feeding the kit at its 3.3 V pin | The user manual allows it. What the kit's own regulator does is not known |
| ODU plug | Fit with the socket, pin depth, pull-out force: not answered |
| Epoxy MG Chemicals 832HD | Water uptake not found. Grip on the leads not tested |
| 100 µF part GRM32ER61A107ME20L | Life status to be asked |
| Hum | Rests on assumed couplings |

## 5. Sign off before layout

| No. | Check | Done |
|---|---|---|
| 1 | Schematic read in full. Rules check run in KiCad | |
| 2 | Supply path: F0, D6, F1, Q1, switch, cut-off, regulators. Reversed cells, four lithium-ion cells, a mix, weak cells | |
| 3 | Cut-off on a breadboard: four fresh cells stay on, cold and warm; opens by 7.9 V | |
| 4 | D6 and F0 on a breadboard from a source of 12 and 16.8 V that can give 10 A: the fuse opens, nothing burns | |
| 5 | Every path from box to electrode, from the netlist: six resistors, none missed | |
| 6 | Fault table: is a case missing? Are the limits the right ones for this kit? | |
| 7 | Converters: supply, reference, clock, unused pins, inputs | |
| 8 | Routing plan, distance from battery copper to electrode lines, screen can | |
| 9 | Lid board: can anyone get power and a net together with the case open? | |
| 10 | Bead and block boards: distances, sealing, plug rear | |

## 6. Sign off before wear, on the real kit

**The full list is in [safety.md](safety.md) §7.** These need an engineer's hands:

| No. | Check | Done |
|---|---|---|
| 1 | Test-plan steps 1 to 9 passed, with written figures | |
| 2 | Current from each electrode to every other, in normal use and in each fault | |
| 3 | Soaked, bent and cut sample: bead, block and plug rear | |
| 4 | Wet wipe from electrode to plug, plug mated: over 100 MΩ to every box-side line | |
| 5 | The case and lid, attacked by hand | |
| 6 | The plug: pin depth, pull-out force, what else in the room it fits | |
| 7 | The program stops before the converters' supply is under 4.75 V by a meter. It is set to 4.85 V, as its own reading can be 2 % off | |

**Please give for each:** pass, fail or not checked, the figure measured, and what must change. "Not checked" is a useful answer.

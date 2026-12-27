# Answers to the second desk review

**Status:** 2026-12-27. Answers to [review-2.md](review-2.md), draft C of the design. Checked by program and simulation only. Not a controlled document.

**Scope:** Every point: fixed, changed, rejected or open, and the evidence. "Fixed" means fixed on paper. **Nothing is built. Nobody wears it before an independent human review.**

**Draft D has since corrected parts of this.** See [review-response-3.md](review-response-3.md).

## 1. Result

- **Chosen: four alkaline AA cells, no bias loop, no step-up converter, and six 100 kΩ resistors in each lead, three and three in two sealed places.**
- **Why:** it is the only design tried that stays under 50 µA in every case of [safety.md](safety.md) §5.

| Bound for one electrode | Draft B | Draft C |
|---|---|---|
| Anything at all wrong in the box | 43.4 µA | **16.4 µA** |
| The same after one hidden shorted resistor | 65.1 µA | **19.7 µA** |
| One sealed place flooded | No limit | **32.8 µA** |
| One hidden shorted resistor, then the other place floods | No limit | **49.2 µA**, at the limit |
| Four or six lithium-ion cells, cut-off dead or not fitted | 91 µA | **31.5 µA** |
| Noise, 0.5 to 100 Hz | 1.03 µV | **1.43 µV** |

- **The price:** more noise, more hum, about $225 more, and more hand work.
- **All the review's sums were done again and are right,** but for one. Its 84.8 µA for six lithium-ion cells leaves out the inner supply. With it: 91.

## 2. Must fix before layout

| No. | Outcome | What changed | Evidence |
|---|---|---|---|
| B1 | **Fixed** | The bound now adds the battery and the inner supply. The battery is off the ribbon | `sim/faults.py`; checker rules L1, B1 |
| B2 | **Fixed** | Hardware cut-off at 7.47 to 7.83 V. If it is dead: 31.5 µA, and 37.8 after a hidden short. Shape cannot refuse a cell of the same size. Ribs refuse a reversed one | `sim/cut-off.cir`; checker rule B2, three planted faults. Bench: test-plan step 2 |
| B3 | **Fixed, in hardware** | 19.7 µA with one resistor shorted. The start check is only a help now | Checker rule L1; [safety.md](safety.md) §4.2 |
| B4 | **Fixed on paper** | One rigid lid board with socket and pins. J1 is a socket strip. Ribbon forbidden. Lid off cuts the battery | Checker rule B4, two planted faults; [safety.md](safety.md) §3. **A person must try to beat it** |
| B5 | **Part chosen; fit open** | A52MC7-016MFG0-0000. Real, active, $36.52, not kept in stock, 11 weeks | [net.md](net/net.md) §3 lists what was seen and what to ask ODU |

## 3. The plug and a spill

| Point | Outcome |
|---|---|
| One lump of potting is one event for all leads | **Fixed.** Eleven separate beads, then a tail, then the block |
| Seal the lead entries | **Fixed on paper.** Glue-lined sleeves. Jackets changed to PVC or polyurethane, as epoxy does not stick to fluoropolymer |
| Drops must run away | **Fixed on paper.** The tail hangs in a loop between the two places |
| Soak, bend and cut a sample | **In the plan,** step 1b |
| Chain test between sessions, wet | **In the plan,** §2 |
| Both places flooded | **Not covered.** No limit is left. It needs two broken seals |

## 4. Simpler design

| Point | Outcome |
|---|---|
| Four alkaline cells | **Taken** |
| Three resistors | **Changed to six.** Three pass with a hidden short (46.6 µA), but not when their one block floods |
| One regulator at 4.85 V | **Changed.** A fixed 5.0 V part that sags with the battery. Fewer parts. The converters keep 4.79 V with weak cells at 1.25 V each |
| 3.3 V regulator that feeds the kit | **Taken.** Jumper and the kit's own regulator: bench |
| Drop the second regulator, clamp and 7.0 V stop | **Taken.** The cut-off adds about nine small parts |
| Three cells and a step-up; split supply | **Rejected,** as in the review |

## 5. Bias, noise and contact check

| Point | Outcome |
|---|---|
| Remove the loop, keep the electrode | **Taken further.** The chips' bias output is not joined at all, so no program error can turn it on. Two resistors hold mid-supply |
| Hum misses 60 dB | **Agreed.** Now -59 dB at 10 kΩ with 5 pF of mismatch, and -51 at 60 kΩ. The pass figure is 55 dB, said openly |
| Show the 60 Hz filter as on | **Taken.** On at start, always labelled. A software need |
| Not a clinical-grade amplifier | **Taken.** Said in [demonstrator.md](demonstrator.md) §7 |
| Words at 40 and 100 kΩ | **Taken,** as choices for this showing and not a clinical limit. Error at 40 kΩ: ±7.8 kΩ at worst |
| Resistors of 25 ppm | **Not taken.** They would cut the largest error by eight. The words do not need it. Easy to change later |
| Software | **Open.** The list is in [demonstrator.md](demonstrator.md) §6. Nothing in the software was edited |

## 6. Parts

| Point | Outcome |
|---|---|
| Depth of the bare pins | **Open.** Asked of ODU. Live metal now drives 0.20 mA at 120 V, not 0.40 |
| Block does not fit in the plug | **Agreed.** It sits 60 mm behind, clipped to the clothes, so that no weight hangs on the plug |
| No potting named | **Named:** MG Chemicals 832HD. Figures from search extracts. Its water uptake was not found |
| RV1206 working voltage | **Not confirmed.** Six now share the mains case |
| Missing parts | **In the list:** J1's mate, ribbon and kit end, leads, screen can, potting, bare small boards |
| Life status of two capacitors | GRM3195C1H223JA01D is gone with the loop. **GRM32ER61A107ME20L is still to be asked** |

## 7. For a human to decide

| Review §7 | This design's answer | Who |
|---|---|---|
| 1. The limits, and which apply | 50 µA assumed, **not read in the standard** | Safety reviewer |
| 2. Is an unseen short part of the normal state? | Yes, assumed so | Safety reviewer |
| 3. May potting be the only barrier? | Two separate ones now. Test in step 1b | Safety reviewer |
| 4. Cells and resistors | Four and six | Principal, with the reviewer |
| 5. The contact words | 40 and 100 kΩ | Principal, with the EEG specialist |
| 6. Can the lid be beaten? | Made hard. Not tried | Safety reviewer, by hand |

## 8. Still not confirmed

- The standard, ODU's drawings, the epoxy's full sheet and the sponge maker's page were not read.
- 1.83 V for a fresh lithium primary cell is general knowledge.
- The 1.9 V of inner supply is a forum figure for a sister part.
- Hum figures rest on assumed couplings. Only a real head will tell.
- KiCad's own electrical check was not run. An engineer must read the schematic.

# EEG demonstrator: third independent design check

**Status:** Short check of schematic draft C, 2026-12-27. A desk review by a second Claude session, not by an engineer. Not a controlled document.

**Scope:** Five questions only: the five must-fix points of [review-2.md](review-2.md), the currents, spills and worn cables, the supply, and whether the eyes-closed showing still works.

**Verdict:** **Safe enough on paper for a human engineer's check. Two small things must be fixed before layout, and neither is a redesign.** The battery cut-off will probably switch the box off with fresh cells. And the last 60 mm of cable, between block and plug, has no resistor behind it and no named seal.

## 1. Must fix before layout

| No. | Finding | Evidence | Proposed fix |
|---|---|---|---|
| C1 | **The cut-off probably opens with good, fresh cells.** It fails safe, but the box would not run | A TL431 does not stay fully off below its threshold. TI's figure 6-4 shows about 165 µA at 2.0 V and 255 µA at 2.25 V on its control pin. Only about 130 µA through R62 (4.7 kΩ) turns Q3 on. Own ngspice run with that curve: **it opens at 5.5 V, not 7.5 V.** Fresh cells give 6.0 to 6.6 V. `sim/cut-off.cir` uses an ideal part, so it cannot show this | R62 to 750 Ω and R63 to 2.2 kΩ. The same run then opens at 7.6 V, even with 1.6 times the curve. Then **bench test** at 4.8 to 7.3 V, warm too |
| C2 | **The cable from block to plug is on the box side of every resistor.** If its jacket wears and it is wet, box voltage can reach skin past both sealed places | Netlist: nets `EEG_FP1` to `EEG_BMON` run from the block's resistors to the plug with nothing in between. [net.md](net/net.md) gives it 60 mm, sleeves at the block, and no seal at the plug's solder cups | Make block, 60 mm and plug rear **one covered piece**: one thick outer jacket, potted at both ends. Add it to the bend, soak and wipe tests |

## 2. Are the five points closed?

**Method:** own reader on the five schematic files: 244 parts, 748 pins, no difference from KiCad's export, no loose pin.

| Point | Closed in the schematic? | Remark |
|---|---|---|
| B1 bound | **Yes** | The battery is not on the ribbon. The bound adds the inner supply |
| B2 wrong cells | **Drawn, but see C1** | The cut-off guards only what comes after Q2. The fuse, the switch and Q1 still carry the raw cells. The resistors cover that, see §3 |
| B3 hidden short | **Yes** | 69 resistors, six in each path. No program needed |
| B4 lid | **Yes, on paper** | J1 and J7 are socket strips. J7 in the lid closes Q2's gate link. A person must try to beat it |
| B5 plug | **Part chosen, fit open** | ODU must answer. No desk work can close it |

## 3. My own currents

**Method:** each electrode's path was solved from the netlist, with every one of the 69 resistors shorted in turn. Resistors 1 % low, body at zero ohms. The top box voltage is 7.83 V plus 1.9 V, 9.73 V.

**Limit:** 50 µA direct current with one fault, IEC 60601-1. **Still not read in the standard.**

| Case | Worst pattern, µA | Bound, µA | Against 50 µA |
|---|---|---|---|
| Any single event in the box | 14.9 | **16.4** | Under |
| The same after one hidden short | 17.6 | **19.7** | Under |
| One sealed place flooded, and a box fault | 29.8 | **32.8** | Under |
| One hidden short, the other place floods, and a box fault | 42.7 | **49.2** | Under, just |
| The last row with fresh alkaline cells, 8.5 V | 37.3 | 42.9 | Under |
| Lithium-ion cells, cut-off dead | 28.6 | **31.5** | Under |
| Lithium-ion cells, cut-off dead, one hidden short | 33.7 | 37.8 | Under |
| **Lithium-ion cells, one place flooded, raw cells on a line** | 51.4 | **56.6** | **Over. The cut-off need not be dead** |
| **Worn, wet cable of C2, then a box fault** | 60 to 160 | - | **Over** |

- **All their figures in this list are right.**
- **The 49.2 is good enough.** It needs three separate faults, the highest cut-off voltage and every resistor at its low end. No redesign for this.
- **The 56.6 row corrects the text of [safety.md](safety.md) §4.3.** It says the cut-off must also be dead. It need not be, as Q2 sits after the switch and Q1. It still needs three things wrong: cells, flood, and a wet battery side. No redesign.
- The C2 row assumes 1 to 100 kΩ of wet path to the skin. With a healthy box almost nothing flows. **But a worn jacket is hidden, so the box fault after it counts as the first.**

## 4. Can one spill or one worn cable defeat both places?

| Way | Both defeated? | Why |
|---|---|---|
| Water inside one seal | No | The other holds: 32.8 µA |
| Worn lead above the beads | No | That is the skin side already |
| Worn tail between bead and block, wet | No | The block holds: 32.8 µA |
| **Water film along the outside,** from electrode over bead, tail and block to the plug | **Only if the plug is open to it** | No seal has to break. Own estimate for a 0.8 m film of strong salt water, 0.03 to 0.1 mm thick: **about 25 to 130 kΩ**, far below 600. The loop sheds drops, but a soaked jacket stays wet past the loop |
| **Worn cable between block and plug, wet** | **Yes** | One cable, one wetting. See C2 |
| One bad batch of epoxy | Possibly | The same hand pours both. **Pot one test piece with every batch,** and soak that |

- **So the rear and the front of the plug are the third seal,** and must be named as such. The plug's IP64 holds against splashes when mated, not for its solder side, and not when it is out.
- **Bench tests that settle it:** wipe the whole length from electrode to plug with salt water, plug mated. Measure from each box-side line to the wet outside. Then again after 100 bends at the plug. Over 100 MΩ passes, as in their step 1b.
- Also add a rule: if the bundle is soaked, not just damp, stop and take the net off.

## 5. Does the supply last?

**Yes for a showing of four hours. A bench run must prove it.**

| Item | Figure |
|---|---|
| Regulator drop at 10 mA, TI sheet, today's chip | 98 mV typical, 115 at most, 148 over temperature. **Their simulation uses about 60 at 12 mA, so it is not cautious** |
| Cell voltage needed for 4.75 V at the converters, during a radio burst | About 1.26 V a cell |
| Cell voltage needed for the 4.8 V stop | About 1.27 V a cell |
| Charge for 4 hours at the assumed 60 mA | 0.24 Ah. A good alkaline AA holds over 2 Ah (general knowledge) |

- **Four hours is safe if the 60 mA is right.** The 16 hours is a guess: do not quote it. The capacity down to 1.27 V was not found in a data sheet.
- **Cold, old or mixed cells cut this short.** New cells for every showing.
- **What happens below 4.75 V:** nothing dramatic, which is the trap. The trace goes on and looks normal. TI promises nothing there. I expect the inner 4.5 V reference to lose its headroom and sag. Then the size of the signal is wrong, and the kit's radio bursts leak in, as the regulator no longer filters. **So the stop at 4.8 V is a need, not a help.** Show "battery low" some time before it.
- **Bench:** run the box from a supply lowered to 4.6 V with a known test signal. Write down where its size moves.

## 6. Will the showing work?

**Yes, probably. Safety has cost picture quality, not the showing.**

| Question | Own view |
|---|---|
| Noise | 1.42 µV RMS by my sum. In 8 to 12 Hz only **0.28**. The rhythm is commonly 10 µV or more. Not a problem |
| Hum | Their 40 to 175 µV RMS rests on guessed couplings. A bad room could be three times worse. Even 500 µV is far inside the ±187 mV range |
| Can it be filtered? | Yes. 60 Hz is far from 8 to 12 Hz. **Show 1 to 30 Hz,** as the 60 Hz filter alone leaves 120 and 180 Hz |
| **Movement** | **The larger risk now.** The 150 mm tail hangs behind 300 kΩ, so its swinging makes false slow waves. Clip it so that it keeps its loop but cannot swing. The wearer sits still |
| The wearer | Some people show a weak rhythm. I found no share for it |

**My judgement, not a measurement,** given a working board:

| Conditions | Chance that the change is plain to see |
|---|---|
| Rehearsed in that room, with a wearer known to show the rhythm, wet contacts, 1 to 30 Hz shown | **About 85 %** |
| First try, unknown wearer, unknown room | About 60 % |

**Cheap ways to raise it, no redesign:** choose the wearer early with the bought cap. Rehearse in the room. Sit away from chargers and lamps. Show the 8 to 12 Hz power as a bar beside the trace. Keep a recording, labelled as recorded.

## 7. What only the bench or a person can settle

| Point | Who |
|---|---|
| Cut-off with real parts, cold and warm | Bench, step 2 |
| Potting, plug rear and outside film | Bench, step 1b |
| Current, battery life, signal at low supply | Bench, step 8 |
| Swinging the tail; hum in a real room | Bench, steps 6 and 11 |
| Plug fit, pin depth, pull-out force | ODU |
| The limits, and whether potting may be the barrier | Human safety reviewer |

## 8. Sources

- TI [TL431](https://www.ti.com/lit/ds/symlink/tl431.pdf) figure 6-4, [LP2985](https://www.ti.com/lit/ds/symlink/lp2985.pdf) §5.5, and [ADS1299](https://www.ti.com/lit/ds/symlink/ads1299.pdf) §7.3: 4.75 to 5.25 V. All read here.
- Figure 6-4 is read by eye, and is for a typical part with its two pins joined. In this circuit the cathode sits higher, so I expect no less current.
- Film conductivity of 5 to 8 S/m is general knowledge, for strong salt water.

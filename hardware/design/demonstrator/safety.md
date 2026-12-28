# EEG demonstrator: electrical safety

**Status:** Working draft D, 2026-12-27, after three desk reviews ([first](review.md), [second](review-2.md), [third](review-3.md)). **An analysis for a reviewer, not a clearance.** Not a controlled document.

**Scope:** Shock, burn and leakage risks of the [demonstrator](demonstrator.md). It covers this kit only and may not be used for the helmet.

## 1. The rule

**Nobody wears it until an independent human safety reviewer has signed the checks in §7.** That includes the principal. All three reviews in this folder were made by a program, not by a person. The [engineer's brief](engineer-brief.md) says what a person must check.

## 2. What protects the wearer

**One idea carries the design:** six 100 kΩ resistors in a row stand between the box and every electrode. Three are in one sealed place and three in another. They limit the current whatever fails in the box, and no program is needed.

![From skin to box](figures/chain.svg)

| Protection | How | Strength |
|---|---|---|
| Current limit at every electrode | 600 kΩ at all nine sites, the reference and the bias electrode | One resistor may short unseen, or one sealed place may flood, or both together. The bound stays under 50 µA |
| Two sealed places | A bead in each lead, eleven in all. Then 150 mm of tail that hangs in a loop. Then one block | A spill must break two seals, not one |
| One cover from block to plug | A thick hose, sealed at both ends, over the 60 mm of cable that has no resistor after it | The third seal. If it is worn and wet, a box fault is over the limit: §4.3 |
| Low voltage | Four AA cells, 7.3 V at the very most | Nothing in the box makes more, but for the converter's own inner supply, counted as 1.9 V |
| Wrong cells | D6 conducts above about 9 V and blows the fuse F0 at the holder, in 2 to 20 ms by sum. A cut-off also opens between 7.43 and 7.84 V | Four lithium-ion cells of AA size give 16.8 V. They kill the fuse, and no voltage goes further. **With both protections dead the resistors still hold:** 31.5 µA |
| Reversed cells | Printed ribs in the holder keep a flat end off the plus contact. Q1 blocks a reversed pack | One reversed cell among four gives too little to run. It may leak |
| No bias loop | The body is held at mid-supply by two plain resistors. Both chips' bias amplifiers go nowhere | No program error can turn a drive on |
| No path to the mains | Battery, radio, plastic case, plastic switch, button and light | Main protection |
| Lid | It carries the net socket on one rigid board, and it cuts the battery when it comes off. See §3 | Mechanical, and a link in hardware |
| No charging while worn | No charger and no charging socket | Same |
| Fuses | 1 A in the battery lead, 0.5 A at the board | Heat, not shock |
| Off until told | 10 kΩ pull-downs hold both converters off with no firmware | Hardware |
| Static | Clamps at the socket, behind the resistors | The part's rating is 12 kV contact. **The kit is not tested** |

**A broken chip or regulator is now a repair, not a danger.** Draft B had two regulators in a row and a clamp to stop that. They are gone, as the bound does not need them.

## 3. The case

![Case](figures/case-lid.svg)

- **The net socket, its pins and the lid link are soldered to one small board, screwed to the lid.** The pins enter a socket strip on the main board as the lid closes.
- **No wire and no ribbon may join lid and box.** The socket strip takes no ribbon plug. The assembly note must say so too.
- **Lid off means no socket and no power.** The link opens the cut-off switch by hardware. So the net cannot be worn with the case open, and USB sits inside the case.
- **To beat it,** someone must cut the case, or join a net to the strip by hand.
- **It is a drawing, not a part.** The reviewer must try to beat it with real hands and a real cable.

## 4. Current through the wearer

**Method:** ngspice (`sim/faults.cir`), a hand sum (`sim/faults.py`), and the netlist itself (`check_netlist.py`, which works out all eleven electrodes). They agree. Body and electrodes count as zero ohms. Resistors are 1 % low.

**The bound** is the highest voltage in the box over one electrode's chain. No mix of box faults can pass it. That voltage is 9.74 V: the most that the cut-off lets pass, plus the converter's inner supply.

**Limits:** IEC 60601-1, patient auxiliary current, types B and BF. Direct: 10 µA in normal use, 50 µA with one fault. Alternating: 100 and 500 µA. **These come from search extracts. Nobody here has read the standard. The reviewer must confirm them.** The kit does not claim to meet that standard.

### 4.1 Normal use

| Case | Current, µA | Limit, µA | Result |
|---|---|---|---|
| All chip and clamp leakage together, direct | At most 0.13 | 10 | Pass |
| Contact check, one electrode at a time, alternating | 0.006 | 100 | Pass |

### 4.2 The bound

| Case | Worst pattern, µA | Bound, µA | Against 50 µA |
|---|---|---|---|
| Converter fails, regulators sound, 6.95 V | 10.6 | 11.7 | Under |
| Regulator shorts and breaks the chips, fresh cells, 9.22 V | 14.1 | 15.5 | Under |
| **Single event: anything at all in the box**, water and battery included, 9.74 V | 14.9 | **16.4** | **Under by 67 %** |
| **One resistor shorted unseen, then anything in the box** | 17.6 | **19.7** | **Under by 61 %** |
| **One sealed place full of salt water**, all beads or the whole block, and anything in the box | 29.8 | **32.8** | **Under by 34 %** |
| One resistor shorted unseen, then the other place floods, and anything in the box | 42.8 | **49.2** | **Under by 2 %.** At the limit |
| Lithium-ion cells and the cut-off dead, 18.7 V | 28.6 | 31.5 | Under |
| The same after one hidden short | 33.7 | 37.8 | Under |

- **A single event, or one after one hidden shorted resistor, stays under the limit by the bound.**
- **The 49.2 counts three things together:** a shorted resistor, a flood and a box fault. It has almost no margin.
- **A hidden crack in one seal** is no danger alone. The next spill then finds the other seal: 32.8 µA.

### 4.3 What is not covered

| Case | Current | Remark |
|---|---|---|
| **Both sealed places full of salt water**, and a box fault | **No limit left** | Two broken seals. Only good potting, the loop in the tail and the wet test stop this. **Whether that is enough is a human decision** |
| **Plug cable worn through and wet, then a box fault** | 61 to 161 µA | **Over.** The wear is hidden, so the box fault counts as the first. Look and wet test, §8 |
| **Lithium-ion cells, one place flooded, and a cell contact joined to an electrode line** | **56.6 µA** | **Over, and the cut-off can be healthy.** Cells, flood and a wet cell space: three things wrong. See below |
| The same, but the line is touched anywhere after F0 | 40.1 µA | Under. D6 holds the voltage near 10 V until F0 opens |
| Lithium-ion cells, D6 and cut-off both dead, one place flooded, chips broken | 63.0 µA | Over. Five things wrong |
| Case cut open, USB in, mains fault on the laptop, 120 V | 0.20 mA at each electrode, 2.2 mA in all | **Not acceptable.** Limit 0.5 mA |
| Same at 240 V | 0.40 mA each, 4.4 mA in all | **Not acceptable** |
| Finger on a cell contact while worn | 136 µA through the finger | **Not acceptable.** The cells are behind the lid |
| Net plug pushed into other equipment, or its pins on live metal | V / 594 kΩ: under 50 µA up to 29 V. At 120 V, 0.20 mA for each pin | **The shape must prevent it.** §7, check 6 |

**Can lithium-ion cells be refused?**

- **By shape: no.** They are the same size as AA cells.
- **By voltage: yes, all but at the cells.** D6 (about $0.50) and F0 at the holder were added for this. After F0 opens, the box is dead until someone changes the fuse. One such cell among three good ones gives about 9 V: the cut-off opens, F0 may not.
- **What remains:** the cell contacts themselves and the few centimetres to F0. They lie in the dry cell space. **This is a remaining risk for the human reviewer.**

## 5. Why this design

The second review asked for four cells, and three or four resistors. All were worked out the same way (`sim/faults.py`). Currents are bounds in µA with fresh cells.

| Design | Any event | After one hidden short | One seal floods | Floods after a hidden short | Lithium-ion, no cut-off | Noise, 0.5 to 100 Hz |
|---|---|---|---|---|---|---|
| Draft B: six cells, 3 in one block | 43.4 | **65.1** | **No limit** | **No limit** | **91** | 1.0 µV |
| Six cells, 4 as 2 and 2 | 32.5 | 43.4 | **65** | **130** | **68** | 1.2 |
| Four cells, 3 in one block | 31.0 | 46.6 | **No limit** | **No limit** | **63** | 1.0 |
| Four cells, 4 as 2 and 2 | 23.3 | 31.0 | 47 | **93** | 47 | 1.2 |
| Four cells, 5 as 2 and 3 | 18.6 | 23.3 | 47 | **93** | 38 | 1.3 |
| **C: four cells, 6 as 3 and 3** | **15.5** | **18.6** | **31** | **47** | **31** | **1.4** |

- **C is the only one under 50 in every column.** So it was chosen. The price is noise and hum ([board.md](eeg-board/board.md) §4).
- **The 5 V supply comes from a plain regulator.** Four cells give it enough until about 1.27 V each. A plain regulator cannot give more than the battery, even when it fails.
- **Three cells and a step-up converter: rejected.** If its feedback opens, a step-up has no top voltage of its own. It also adds switching noise. The bound would then rest on a second circuit.
- **A supply split in two halves: rejected.** The total is the same, and so is the current.
- **Nickel cells give about 4.8 V.** The converters need 4.75 V. The box does not run on them, and this is safe. **Alkaline or lithium primary cells only.**

## 6. What the program in the box should do

**No figure in §4 rests on the program.** One step is still **required, for an honest picture:**

- **Stop when the converters read their supply under 4.85 V,** and show "battery low" before that. They can measure it themselves, to about 2 %, so 4.85 V read is at least 4.75 V true. TI promises nothing under 4.75 V. **The trace can look normal there and be wrong.**

These steps help to find a fault early:

- Refuse to start if a contact reading is 60 kΩ or more below its stored zero. A shorted resistor shows as 100 kΩ too little. **A dry contact can hide it.**
- Remember that refusal through a restart and for every paired app. Only the bench re-check clears it ([test-plan.md](test-plan.md) §2).
- Refuse to read electrodes until the net's zeros are stored. Without them a shorted resistor cannot be seen.
- With a net plugged in, run the contact check before anything else.
- Stop if the test current on U2 channel 3 is not about 6 nA.

## 7. What the reviewer must check before first wear

| No. | Check |
|---|---|
| 1 | The limits in §4, read in the current standard, and whether they are the right ones |
| 2 | Each of the 69 resistors before potting, and each bead and block line after it: 300 kΩ, or 400 kΩ in the block from the bias tail to pin 9 and to pin 15 |
| 3 | Current from every electrode to every other, through 1 kΩ, in normal use and in each fault of §4.2, on the real box |
| 4 | **One bead and one block with its hose and plug rear, soaked in salt water, flexed at every entry, measured with a high-ohm meter, then cut open** |
| 5 | The case: try to reach USB, the cells or any contact with the net in. Lift the lid: is the board dead? |
| 6 | **The net plug fits nothing else in the room,** and nothing else fits the box. How deep its pins sit when it is out |
| 7 | Battery: reversed cells, lithium-ion cells (F0 opens, nothing burns), a shorted holder, heat after ten minutes |
| 8 | The cut-off opens between 7.4 and 7.9 V, and passes four fresh cells |
| 9 | The plug pulls free, and the chin strap opens by itself. No loop can tighten round the neck |
| 10 | Skin materials, pressure and the cleaning steps ([net.md](net/net.md) §7) |
| 11 | The written rules below, and the wearer's consent |

## 8. Rules in use

- Net on last, off first.
- **Alkaline AA cells only, all four new and of one kind.** Never lithium-ion.
- **Between sessions:** net off, the whole length from electrode to plug wiped wet, each chain and each box-side line measured with a high-ohm meter ([test-plan.md](test-plan.md) §2).
- **The tail keeps its loop below the block, clipped on both sides,** so that drops run away and it cannot swing.
- **Look at the hose from block to plug before each use.** Any damage: do not wear it.
- **Bundle soaked, not just damp: stop and take the net off.**
- **A blown F0 means wrong cells or a short.** Find out which before changing it.
- **No oscilloscope, meter, programmer or other instrument on the box while worn.** An oscilloscope is joined to the mains earth.
- **Never run the box from a bench supply while worn.** Cells only.
- Laptop on its own battery. It is linked by radio only, so this is a second layer.
- Not in a bath, a wet room or a thunderstorm. Not near a stimulator of any kind.
- Not on broken skin, with an implant, or on anyone but the agreed wearer. Keep the net away from small children.
- Stop on heat, tingling, smell or pain.

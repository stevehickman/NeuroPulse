# EEG demonstrator: electrical safety

**Status:** Working draft B, 2026-12-27, after the [independent desk review](review.md). **An analysis for a reviewer, not a clearance.** Not a controlled document.

**Scope:** Shock, burn and leakage risks of the [demonstrator](demonstrator.md). It covers this kit only and may not be used for the helmet.

## 1. The rule

**Nobody wears it until an independent human safety reviewer has signed the checks in §6.** That includes the principal. The review in this folder was made by a program, not by a person.

## 2. What protects the wearer

**One idea carries the design:** three 100 kΩ resistors in a row, potted in the net plug, stand between the box and every electrode. They limit the current whatever fails in the box.

| Protection | How | Strength |
|---|---|---|
| Current limit at every electrode | 300 kΩ at all nine sites, the reference and the bias electrode. Three separate parts each | One may short. 200 kΩ stays |
| Low voltage | Six AA cells, 11.0 V at the very most | No part of the box makes more, but for the converter's own inner supply. That one is counted below |
| No path to the mains | Battery, radio, plastic case, plastic switch, button and light | Main protection |
| **No USB opening** | The kit's port faces a wall inside the case. The net socket belongs to the lid. See §3 | Mechanical. It can be beaten only by cutting the case |
| No charging while worn | No charger and no charging socket. Cells come out to charge | Same |
| Two regulators in a row | If either one shorts, the converters still see at most 5.40 V. Their limit is 5.5 V | One failure cannot break the chips. The margin is 0.1 V |
| Clamp on the 3.3 V side | At most 3.73 V. The converters' limit is 3.9 V | Covers one failed regulator in the kit, not two |
| Fuses | 1 A in the battery lead, 0.5 A at the board, 0.125 A before the regulators | Heat, not shock |
| Dry cells | Their own space behind a sealed wall. Coated input side. 51 mm from battery copper to the nearest electrode line on the board | The resistors hold even if this fails |
| Off until told | 10 kΩ pull-downs hold both converters off with no firmware | Hardware |
| Static | Clamps at the socket, behind the plug's resistors | The part's rating is 12 kV contact. **The kit is not tested** |

## 3. The case

![Case](figures/case-lid.svg)

- **To reach the USB port the lid must come off.** The net plug lies over the lid screws, so it must come out first.
- **When the lid is off, the net socket has gone with it.** Nothing in the open box accepts a net.
- **The static clamps sit behind the resistors,** so they no longer give a rising box voltage an open way to the skin.
- **It is a drawing, not a part.** The reviewer must try to beat it with real hands and a real cable.

## 4. Current through the wearer

**Method:** ngspice (`sim/faults.cir`) and a hand sum (`sim/faults.py`). They agree. Body and electrodes count as zero ohms. Resistors are 1 % low in the bound, and exact in the cases.

**Limits:** IEC 60601-1, patient auxiliary current, types B and BF. Direct: 10 µA in normal use, 50 µA with one fault. Alternating: 100 and 500 µA. **These come from search extracts. Nobody here has read the standard. The reviewer must confirm them.** The kit does not claim to meet that standard.

### 4.1 Normal use

| Case | Current, µA | Limit, µA | Result |
|---|---|---|---|
| All chip and clamp leakage together, direct | At most 0.13 | 10 | Pass |
| Bias drive at full swing, alternating | 6.3 | 100 | Pass |
| Contact check, one electrode at a time, alternating | 0.006 | 100 | Pass |

### 4.2 One fault

| Case | Current, µA | Limit, µA | Result |
|---|---|---|---|
| **Bound: anything at all wrong in the box**, water and battery included | **37.0** | 50 | Pass, 26 % margin |
| Battery on one electrode line, or on all but one (wet box) | 33.7 | 50 | Pass |
| Regulator shorts and breaks the chips, 7.30 V | 22.4 | 50 | Pass |
| Converter fails, with its inner supply, 6.95 V, worst pattern | 21.3 | 50 | Pass |
| One line on the 5 V supply, or the reference buffer shorted | 15.5 | 50 | Pass |
| Static clamp shorts a line to ground | At most 15.5 | 50 | Pass |
| Firmware picks the largest contact-check current | 15.5 | 50 | Pass |
| Bias output stuck at either end | Under 0.2 | 50 | Pass |
| One plug resistor shorts, all else healthy | No change | 10 | Pass. Found by the contact check, §5 |
| Net plug pushed into some other equipment | V / 300 kΩ | 50 | Pass up to about 14 V. **The shape must prevent it** |
| Battery reversed | None. Q1 blocks it | 50 | Pass |

### 4.3 Two faults

| Case | Current, µA | Against 50 µA |
|---|---|---|
| One plug resistor shorted, and the converter fails | 32.1 | Under |
| Both regulators short and the chips break | 39.5 | Under |
| One plug resistor shorted, and the battery on a line | 48.3. Bound 55.6 | **At the limit** |
| **All three resistors of one electrode bridged**, and the converter fails | **238** | **Over** |
| **All three bridged**, and the battery on a line | **358** | **Over** |

- **The last two rows are the design's weak point.** A bridge across a whole chain means bad potting or salt water inside the plug. Skin-side copper is 24 mm from box-side copper there, and potted.
- **The contact check finds it:** §5.

### 4.4 If the rules are broken

| Case | Current | Limit, alternating | Result |
|---|---|---|---|
| Case cut open, USB in, mains fault on the laptop, 120 V | 0.40 mA at each electrode, 4.4 mA in all | 0.5 mA | **Not acceptable.** Before: about 120 mA |
| Same at 240 V | 0.81 mA each, 8.9 mA in all | 0.5 mA | **Not acceptable** |
| Finger on a battery contact while worn | 407 µA through the finger, direct | 50 µA | **Not acceptable.** The cells are behind the same lid, so the net must be out |

## 5. What the program in the box must do

- **Refuse to start if any contact reading is below its stored zero.** A shorted 100 kΩ shows as 100 kΩ too little. So one failed resistor is found before each session.
- **Stop if the test current on U2 channel 3 is not about 6 nA.** That finds a wrong current setting.
- **Stop the bias drive when the reference is poor or off.**
- **Stop when the first regulator's voltage is wrong** (`VPRE_SENSE`). Then a lost first stage does not stay hidden.
- None of the figures in §4.1 to §4.3 rests on the program.

## 6. What the reviewer must check before first wear

| No. | Check |
|---|---|
| 1 | The limits in §4, read in the current standard, and whether they are the right ones |
| 2 | Each of the 36 resistors before potting, and each chain after it: 300 kΩ, or 400 kΩ from the bias lead to pin 9 and to pin 15 |
| 3 | Current from every electrode to every other, through 1 kΩ, in normal use and in each fault of §4.2, on the real box |
| 4 | Insulation from the electrodes to anything outside the case, dry and wiped with salt water. The plug too |
| 5 | The case: try to reach USB, the cells or any contact with the net in |
| 6 | **The net plug fits nothing else in the room,** and nothing else fits the box. No bare contact on either |
| 7 | Battery: reversed cells, a shorted holder, heat after ten minutes |
| 8 | Real voltages with each regulator bridged in turn: under 5.5 V, and under 3.9 V on the 3.3 V side |
| 9 | The plug pulls free, and the chin strap opens by itself. No loop can tighten round the neck |
| 10 | Skin materials, pressure and the cleaning steps ([net.md](net/net.md) §7) |
| 11 | The written rules below, and the wearer's consent |

## 7. Rules in use

- Net on last, off first.
- **No oscilloscope, meter, programmer or other instrument on the box while worn.** An oscilloscope is joined to the mains earth.
- **Never run the box from a bench supply or charger while worn.** Cells only.
- Laptop on its own battery. It is linked by radio only, so this is a second layer.
- Not in a bath, a wet room or a thunderstorm. Not near a stimulator of any kind.
- Not on broken skin, with an implant, or on anyone but the agreed wearer. Keep the net away from small children.
- Stop on heat, tingling, smell or pain.

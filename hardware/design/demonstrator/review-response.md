# Answers to the independent desk review

**Status:** 2026-12-27. Answers to [review.md](review.md), draft B of the design. Checked by program and simulation only. Not a controlled document.

**Scope:** Every finding: fixed, rejected or open, and the evidence. "Fixed" means fixed on paper. **Nothing is built. Nobody wears it before an independent human review.**

**Draft C has replaced this.** The figures below are draft B's. See [review-response-2.md](review-response-2.md).

## 1. Result

- **Worst single fault: 37.0 µA against 50.** This holds for anything that goes wrong in the box.
- **Worst two faults: 48.3 µA, bound 55.6,** with one plug resistor shorted. With a whole chain of three bridged: **358 µA, over the limit.**
- **Every finding was checked again and is right.** None is rejected.
- **The price is noise:** 1.03 µV RMS, not 0.47, and almost no help from the bias drive against hum.

## 2. Before layout

| No. | Outcome | What changed | Evidence |
|---|---|---|---|
| L1 | **Fixed** | 3 × 100 kΩ at every electrode, reference and bias included, in the net plug. Converter with inner supply: 21.3 µA | `sim/faults.cir`, `sim/faults.py`, checker rule L1 with three planted faults. [safety.md](safety.md) §4 |
| L2 | **Fixed** | Two regulators in a row, at most 5.40 V to the chips. Clamp on the 3.3 V side at 3.73 V. D4 and the old D5 are gone. If the chips break all the same: 22.4 µA | Checker rule L2, three planted faults. Bench: test-plan step 2 |
| L3 | **Fixed** | Battery on a wet line: 33.7 µA. Cells in a dry space, 51 mm of board between them and the inputs, coated input side | Checker rule L3; `place.py` |
| L4 | **Fixed** | No socket on the kit. A keyed 26-way ribbon to a kit beside the board | Checker rule L4 against ST's table; test-plan step 1 |
| L5 | **Fixed** | Same: nothing lies over the antenna | Checker rule L5. Range in the case is still to be tested |
| L6 | **Fixed** | 125 V fuse in the lead, 15 V and 30 V ones on the board | Checker rule L6. Voltages from distributors and the maker |
| L7 | **Fixed** | 10 kΩ pull-downs: at most 0.2 V | Checker rule L7 |

## 3. Before wear

| No. | Outcome | What changed | Evidence |
|---|---|---|---|
| W1 | **Fixed; firmware open** | 22 nF. Margin at least 37.7° up to a 100 MΩ reference contact. Fully open: stable. Firmware must stop the drive on a poor reference | `sim/bias-loop.cir`; test-plan step 7 |
| W2 | **Fixed** | Bias monitor joined on the skin side of the drive's own resistors. Reference reached through U2 channel 2. Each reading moves 6 µV for each kΩ. **Added later:** U2 channel 3 measures the test current itself, as ±20 % behind 300 kΩ would allow no "good" at all. Now ±5 kΩ at worst on 10 kΩ ([demonstrator.md](demonstrator.md) §6) | `sim/contact.cir`, `sim/contact.py`; checker rules W2 and CAL. Bench proof open |
| W3 | **Fixed** | No USB opening. The net socket leaves with the lid. Clamps moved behind the resistors | [safety.md](safety.md) §3; checker rule W3. **A person must try to beat the case** |
| W4 | **Fixed in part; open** | Medical-type 16-way plug, contacts set back. It is still used on other equipment. **Keying and break-away form must be asked of ODU** | Parts list; checker rule W4 |
| W5 | **Fixed** | Bias electrode moved behind the ear. Nearest holders now 30 mm apart, not 4 | `net.py` stops under 20 mm; test-plan step 9 |
| W6 | **Draft written; open** | Cleaning steps, one wearer for each net | [net.md](net/net.md) §7. The reviewer and the ring maker decide |
| W7 | **Fixed on paper; test open** | Break-away chin buckle, 10 to 20 N. Sponges held and counted. Away from children | [net.md](net/net.md) §3, §5; test-plan step 9. The plug's pull-out waits for W4 |

## 4. Minor

| No. | Outcome | What changed |
|---|---|---|
| M1 | **Fixed** | 100 kΩ from `CLK` to ground. Checker rule |
| M2 | **Fixed** | A shorted regulator no longer meets a clamp. F2 and a larger 10 Ω stand before it. **Left over:** two failed regulators in the kit could put about 1 W into R10, which may burn. No shock follows |
| M3 | **Fixed** | Second source struck out. A divider also keeps the gate at two thirds of the battery. Checker rule |
| M4 | **Fixed** | All ended parts replaced. One more was found: the 100 nF GRM188R71H104KA93D. Checker rule |
| M5 | **Fixed** | D4 is gone |
| M6 | **Fixed; star in layout** | 100 nF at pins 54, 56 and 59 of each converter. Star in the routing plan |
| M7 | **Fixed** | Small capacitors 1.8 to 3.2 mm from their pins, larger ones within 5. `place.py` checks |
| M8 | **Room kept; test open** | 100 µF in a larger case; a tantalum part fits. Tap test in step 6 |
| M9 | **Firmware open** | Written as a software need: show "off scale", drop to a gain of 12 |
| M10 | **Test open** | Runs with nickel and alkaline cells. **The 20 hours are not proven** |
| M11 | **Test open** | Start at 80 g. Look at the skin after 10 and 30 minutes |
| M12 | **Fixed; firmware open** | A shorted resistor shows as 100 kΩ below the stored zero. The program must refuse to start |

## 5. What the review could not confirm

| Item | Now |
|---|---|
| ADS1299-4 pins 1 to 8 | **Safe either way:** each pair through 100 kΩ. TI is still to be asked. A full ADS1299 costs about $41 more a board |
| Current from pin 55 | **No longer matters.** The resistors hold without a limit on it |
| Fuse, capacitor, connector, header and most other part numbers | Seen at distributors. Marked line by line in [bom.csv](eeg-board/bom.csv) |
| Small RC0603 values, RC1206 and one RT0603 | Family seen, exact values not. Most second sources not looked up |
| Header kit length | Not needed any more |
| The IEC limits | **Still not read in the standard** |
| KiCad's own electrical check | Still not run. An engineer should open it in version 8 |

## 6. For a human to decide

| Review §9 | This design's answer | Who |
|---|---|---|
| 1. The limits | Built to 50 µA with 26 % margin | Safety reviewer |
| 2. Does a shorted regulator with the chips it breaks count as one fault? | Yes, assumed so | Safety reviewer |
| 3. Is the inner 6.9 V on every input? | Yes, assumed so | Safety reviewer, TI |
| 4. Enough margin? | 37.0 of 50 at worst. A bridged chain is the open risk | Safety reviewer |
| 5. Is water a fault? | Yes, assumed so | Safety reviewer |
| 6. Any USB opening? | None | Settled, unless someone wants one |
| 7. Skin, pressure, cleaning, pull-out | Drafts only | Safety reviewer |

**Layout:** placement and a routing plan exist ([board.md](eeg-board/board.md) §5, §6). No copper was routed, as W4, the pin 1 to 8 answer and an engineer's reading are still open.

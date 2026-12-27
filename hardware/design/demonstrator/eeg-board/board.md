# EEG amplifier board

**Status:** Schematic draft B, 2026-12-27, after the [desk review](../review.md). Checked by program, not yet by an engineer. **Placement study only; no copper is routed. Do not order.** Not a controlled document.

**Scope:** The amplifier board of the [demonstrator](../demonstrator.md) and the small board in the net plug: files, how they work, evidence, placement and routing plan.

## 1. Files

| File | What it is |
|---|---|
| `np-eeg-demo.kicad_sch` and four sub-sheets | Schematic, KiCad 7. [PDF](np-eeg-demo.pdf), pictures in `svg/` |
| `np_eeg.kicad_sym` | Symbols |
| `make_schematic.py` | Writes the schematic, symbols and parts list. **Change this, not the drawing** |
| `np-eeg-demo.net.xml` | Netlist, exported by KiCad |
| `check_netlist.py` | Connection and safety check (§3) |
| `place.py`, two `placement.kicad_pcb` files, `placement.svg`, `plug-placement.svg` | Placement studies (§5) |
| `cap-pins.csv` | Which capacitor serves which converter pin |
| `bom.csv`, `prices.csv` | Parts, second sources, prices and where each came from |
| `build.sh` | Runs everything, about 15 seconds |

## 2. How it works

- **Net plug:** three 100 kΩ resistors in each line, potted. The bias electrode has two shared resistors, then two for the drive and two for the monitor.
- **Site inputs:** clamp, 1 kΩ, converter. A 470 pF capacitor filters against the reference, not against ground. 15 pF to ground balances each site against the reference.
- **Reference (FCz):** a buffer (OPA376) feeds every negative input. It was chosen for low current noise, which matters at 300 kΩ.
- **U1, ADS1299:** eight sites, and the clock for both chips.
- **U2, ADS1299-4:** Oz; the reference line against its buffer, which also shows the board's own noise; the contact-check current, read across R53, R203 and R204; and the bias electrode.
- **Bias drive:** U2 holds the body near mid-supply. It listens to channel 2 only. Loop capacitor 22 nF.
- **Power:** three fuses, a reversed-battery switch, then an LP2951 at 5.2 V and an LP2985 at 5.0 V in a row. The kit's 3.3 V feeds the digital side through a clamp.
- **Kit:** it stands beside the board on a 26-way ribbon, 100 mm long. So nothing covers its antenna, and no socket can be mirrored.
- **U2's pins 1 to 8:** TI's table is silent and its forum answers differ. Each pair goes to the supply through 100 kΩ. That is right if they are inputs, and passes 0.05 mA if they are grounded inside. **A full ADS1299 fits the same pads** and ends the doubt, for about $41 more a board.
- **Bench use:** solder jumper JP1 lets an outside clock in at TP6, for the converter noise test (`OI-EMCSMPS-03`, `OI-EMCSMPS-05`).

## 3. Connection check

**KiCad 7's command line has no electrical rules check.** `check_netlist.py` reads KiCad's own netlist and does this instead:

| Check | Finding it guards | Result |
|---|---|---|
| All 659 pins connected, or listed as open. No two outputs joined | | Pass |
| All 64 pins of both converters, against TI's list typed a second time | | Pass |
| Resistance from every electrode to the whole box, resistors 1 % low | L1 | 297 kΩ. 37.0 µA at 11.0 V |
| The same with any one resistor shorted | L1 | 198 kΩ. 55.6 µA |
| Nothing but resistors on the skin side | L3 | Pass |
| Two regulators in a row; first at most 5.45 V; clamp at most 3.8 V | L2 | 5.40 V, 3.73 V |
| Each kit pin against ST's table; no shield footprint on the board | L4, L5 | Pass |
| Each fuse at least 1.2 times the battery; one in the lead | L6 | Pass |
| Pull-downs hold against 10 µA from each chip | L7, M1 | Pass |
| Loop capacitor; monitors on their own electrodes; contact current measured across known resistors | W1, W2 | Pass |
| No USB anywhere; plug from the agreed family | W3, W4 | Pass |
| Spare pins, gate divider, ended parts, small capacitors | §11, M3, M4, M6 | Pass |
| Self-test: 28 faults put in on purpose, each caught by its own rule | | All 28 caught |

**What it cannot show:** that the values are right, that a part is right for its place, or that a symbol typed wrong twice is wrong. An engineer must still read it, and should open it once in KiCad's own checker.

## 4. Simulation

Decks and logs are in `../sim/`. Run `sim/run.sh`.

| Question | Result | Rests on |
|---|---|---|
| Does the input network pass EEG? | -0.045 dB at 100 Hz, -3 dB at 1.0 kHz | Ideal parts |
| Noise, 0.5 to 100 Hz, inputs joined | 1.00 µV RMS from resistors and buffer. **1.03 with the converter.** Draft A had 0.47 | Converter share scaled from TI's table |
| Common signal turned into difference, 60 Hz, reference at 10 kΩ | Site at 1, 10, 30, 60 kΩ: -70, -89, -64, -56 dB. With 5 pF of mismatch: -72, -65, -58, -53 | Two resistor chains exactly equal. 1 % apart gives -87 at 10 kΩ |
| Hum at one site, 120 V nearby, screened | About 12 µV RMS at 10 kΩ, 27 to 36 at 20 kΩ, 75 to 109 at 50 kΩ | **Assumed** couplings and 2 pF of mismatch. For comparison only |
| Same, no screen can | 21, 36 to 46, 83 to 121 | Same |
| Is the bias loop stable? | Crossover 23 to 43 Hz. Margin at least 68° with a reference contact up to 1 MΩ, **37.7° in the worst case**. Reference fully open: gain below one, stable | TI's typical bandwidth. Body 50 pF to 1 nF, bias electrode 1 kΩ to 1 MΩ, reference 1 kΩ to open |
| Does each contact reading follow its own electrode? | Yes: 6 µV for each kΩ, at sites, bias and reference. With the current measured on channel 3, a 10 kΩ contact is known to ±5 kΩ at worst | `contact.cir`, `contact.py`, 6 nA at 7.8 Hz. [demonstrator.md](../demonstrator.md) §6 |
| Radio bursts reaching the input | 0.3 nV, from 60 mV of battery ripple | Maker's rejection figures only. **It leaves out coupling through copper and air** |
| Fault currents | [safety.md](../safety.md) §4 | Worst case, zero ohm body |

**What safety cost:**

- **Noise doubled.** It is mostly the resistors' own noise and cannot be designed away at 300 kΩ.
- **The bias drive hardly fights hum any more.** At 60 Hz its loop gain is below one. Hum rests on equal, good contacts and on the screen.
- **High lines pick up hum.** The screen can is needed, not optional.

## 5. Placement

![Placement](placement.svg)

- **116 × 66 mm, four layers.** All 154 parts have a place. None overlap. All are on one side.
- **Signal runs left to right:** net socket, clamps, converters, digital, ribbon and battery. Battery copper is 51 mm from the nearest electrode line.
- **Small capacitors sit 1.8 to 3.2 mm from their pins.** The larger ones sit within 5 mm. `place.py` fails if they move away.
- **The ribbon goes to the kit past the right edge.** Keep the kit's antenna end clear of the ribbon, the cells and the wearer's body.

![Net plug board](plug-placement.svg)

- **Net plug board, 40 × 40 mm:** skin side left, box side right, 24 mm apart. It can be split into two stacked boards if the plug is too wide.

## 6. Critical routing plan

**No copper is routed. An engineer should agree this plan first.**

| Order | Net | Rule |
|---|---|---|
| 1 | Layer 2 | One unbroken ground. No split, no trace |
| 2 | Pins 24, 25, 28, 30, 55, 26 | Capacitor on the same layer, no via between pin and capacitor. Ground via beside each |
| 3 | Pins 58 and 59 (charge pump) | Own small loop with C at the pins. It joins ground and supply at one point only |
| 4 | Supply star | Pins 54, 56, 59 and the group 19, 21, 22 each on its own trace from one point at U4's output capacitor |
| 5 | Electrode lines, J1 to the converters | Shortest, equal in length, layer 1 only, guard copper `EEG_GUARD` around them, ground can over them. No other net inside |
| 6 | `REF_IN` | Same length and width as a site line, so that its capacitance matches. Trim with C28 |
| 7 | `REF_BUF` | Wide trace along pins 1 to 15 of both converters |
| 8 | `CLK` | From U1 to U2 on the right side only, over ground, 49.9 Ω at each end |
| 9 | Serial lines and data ready | Right of the converters. Never left of pin 17 or 64 |
| 10 | Battery, `VIN_A`, `VPRE` | Right third of the board. Keep 10 mm of gap to any input copper |
| 11 | Net plug board | No copper pour. Slots between the three resistor columns, for the potting |

## 7. To settle before layout

| Item | Why |
|---|---|
| TI's answer on pins 1 to 8, and on the current that pin 55 can give | Neither changes the safety sums now. The first may change a part |
| ODU's answer on the plug: break-away form, keying, price, dates | It sets the lid and the net plug board |
| Real height of the lid strip and the screen can | They stand side by side at J1 |
| Second source for the converters | None exists |

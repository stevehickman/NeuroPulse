# EEG amplifier board

**Status:** Schematic draft D, 2026-12-27, after the [third desk review](../review-3.md). Checked by program, not yet by an engineer. **Placement study only; no copper is routed. Do not order.** Not a controlled document.

**Scope:** The amplifier board of the [demonstrator](../demonstrator.md) and the small boards in the net lead: files, how they work, evidence, placement and routing plan.

## 1. Files

| File | What it is |
|---|---|
| `np-eeg-demo.kicad_sch` and four sub-sheets | Schematic, KiCad 7. [PDF](np-eeg-demo.pdf), pictures in `svg/` |
| `np_eeg.kicad_sym` | Symbols |
| `make_schematic.py` | Writes the schematic, symbols and parts list. **Change this, not the drawing** |
| `np-eeg-demo.net.xml` | Netlist, exported by KiCad |
| `check_netlist.py` | Connection and safety check (§3) |
| `place.py`, three `placement.kicad_pcb` files, `placement.svg`, `block-placement.svg`, `bead-placement.svg` | Placement studies (§5) |
| `cap-pins.csv` | Which capacitor serves which converter pin |
| `bom.csv`, `prices.csv` | Parts, second sources, prices and where each came from |
| `build.sh` | Runs everything, about 20 seconds |

## 2. How it works

- **Net lead:** six 100 kΩ resistors in each line. Three in a bead, three in the block ([net.md](../net/net.md) §3). The bias electrode has its bead, two shared resistors, then two to mid-supply and two to the monitor.
- **Site inputs:** clamp, 1 kΩ, converter. A 470 pF capacitor filters against the reference, not against ground. 15 pF to ground balances each site against the reference.
- **Reference (FCz):** a buffer (OPA376) feeds every negative input. It was chosen for low current noise, which matters at 600 kΩ.
- **U1, ADS1299:** eight sites, and the clock for both chips.
- **U2, ADS1299-4:** Oz; the reference line against its buffer, which also shows the board's own noise; the contact-check current, read across R53, R203 and R204; and the bias electrode.
- **No bias drive.** Two 10 kΩ resistors and 10 µF make mid-supply (`MID`). It holds the body through 1 kΩ and the bias electrode's own resistors. The second review found that the loop, fed by one input as ours was, cut hum by under 1 dB.
- **Power:** four AA cells, two fuses, a reversed-battery switch, the panel switch, then the cut-off. An LP2985 makes 5.0 V for the converters. A second one makes 3.3 V for the digital side and the kit.
- **Cut-off:** a TL431 (D5) watches the cells. Above 7.43 to 7.84 V it turns Q3 on, and Q2 opens. Q2 also opens when the lid is off, as the lid holds its gate link to ground. **D5 leaks up to 0.7 mA before it switches.** So R62 is only 560 Ω, and that leak cannot turn Q3 on. Draft C had 4.7 kΩ and would have switched off with fresh cells.
- **Lithium-ion cells:** D6 conducts, and F0 at the holder blows.
- **Kit supply:** at its 3V3 pin, jumper JP1 off (ST UM3301 §7.1.1). **What the kit's own regulator does with voltage on its output must be checked on the bench.** The battery never enters the ribbon.
- **Lid:** J1 is a 2 × 8 socket strip and J7 a 1 × 2. The lid board carries the ODU socket and the pins for both. **No ribbon may be used here.**
- **Kit:** it stands beside the board on a 26-way ribbon, 100 mm long. So nothing covers its antenna, and no socket can be mirrored.
- **U2's pins 1 to 8:** TI's table is silent and its forum answers differ. Each pair goes to the supply through 100 kΩ. That is right if they are inputs, and passes 0.05 mA if they are grounded inside. **A full ADS1299 fits the same pads** and ends the doubt, for about $41 more a board.
- **Bench use:** solder jumper JP1 lets an outside clock in at TP6, for the converter noise test (`OI-EMCSMPS-03`, `OI-EMCSMPS-05`).

## 3. Connection check

**KiCad 7's command line has no electrical rules check.** `check_netlist.py` reads KiCad's own netlist and does this instead:

| Check | Finding it guards | Result |
|---|---|---|
| All 750 pins connected, or listed as open. No two outputs joined | | Pass |
| All 64 pins of both converters, against TI's list typed a second time | | Pass |
| Bound at every electrode, resistors 1 % low, 9.74 V | B1, L1 | 594 kΩ. 16.4 µA |
| The same with any one resistor shorted | B3 | 495 kΩ. 19.7 µA |
| All beads, or the block, full of water | Task | 297 kΩ. 32.8 µA |
| One resistor shorted, then the other place floods, both ways round | Task | 198 kΩ. 49.2 µA |
| Lithium-ion cells with the cut-off dead; then one hidden short | B2 | 31.5 and 37.8 µA |
| Three resistors on each side of the tail, and nothing else on it | Task | Pass |
| Nothing but resistors on the skin side | L3 | Pass |
| Battery passes the cut-off before anything else. It opens between 7.43 and 7.84 V | B2 | Pass |
| Fresh cells do not switch the box off: D5's leak times 1.75 leaves Q3 off when warm. R63 can still turn it on | C1 | 0.34 V across R62, limit 0.50. Pass |
| D6 stands behind F0 | C3 | Pass |
| Lid link in the cut-off's gate; socket strips, not ribbon headers | B4 | Pass |
| Battery not on the ribbon; break-away plug | B1, B5 | Pass |
| Each kit pin against ST's table; no shield footprint on the board | L4, L5 | Pass |
| Each fuse rated above the wrong cells, 16.8 V; one in the lead | L6, B2 | Pass |
| Pull-downs hold against 10 µA from each chip | L7, M1 | Pass |
| No bias amplifier joined to anything; monitors on their own electrodes; contact current measured across known resistors | W1, W2 | Pass |
| No USB anywhere; plug from the agreed family | W3, W4 | Pass |
| Spare pins, gate divider, ended parts, small capacitors | §11, M3, M4, M6 | Pass |
| Self-test: 38 faults put in on purpose, each caught by its own rule | | All 38 caught |

**What it cannot show:** that the values are right, that a part is right for its place, or that a symbol typed wrong twice is wrong. An engineer must still read it, and should open it once in KiCad's own checker.

## 4. Simulation

Decks and logs are in `../sim/`. Run `sim/run.sh`.

| Question | Result | Rests on |
|---|---|---|
| Does the input network pass EEG? | -0.17 dB at 100 Hz, -3 dB at 0.51 kHz | Ideal parts |
| Noise, 0.5 to 100 Hz, inputs joined | 1.41 µV RMS from resistors and buffer. **1.43 with the converter.** Draft B had 1.03, draft A 0.47 | Converter share scaled from TI's table |
| Noise, 8 to 12 Hz | **0.29 µV RMS** | Same |
| Common signal turned into difference, 60 Hz, reference at 10 kΩ | Site at 1, 10, 30, 60 kΩ: -69, -85, -65, -56 dB. With 5 pF of mismatch: -62, **-59**, -55, -51 | Two resistor chains exactly equal. 1 % apart gives -80 at 10 kΩ |
| The same at 10 kΩ and 5 pF, other chains | 300 kΩ: -65. 400: -63. 500: -61. 600: -59 | Same |
| Hum at one site, 120 V nearby, screened, no filter | About 40 µV RMS at 10 kΩ, 75 at 20, 175 at 50 | **Assumed** couplings and 2 pF of mismatch. For comparison only |
| Same, no screen can | 42 to 45, 73 to 75, 172 | Same. The can matters less than equal contacts here |
| Supply from old cells | The 4.85 V stop comes at about 1.27 to 1.30 V a cell, not counting the reading's 2 % error. Weak cells at 1.27 V give 4.78 V at the converters, and 1.2 µV of the kit's bursts at the input. At 1.35 V a cell, nothing to see | TI's highest dropout, 148 mV at 10 mA. Cell resistance is a guess |
| Cut-off, slow rise | Draft C's values open at **4.7 to 5.7 V**, so it would not have run. 750 Ω and 2.2 kΩ pass at 7.32 V up to the sheet's worst leak at 60 °C, and fail at 2.2 times the curve. **560 Ω and 2.2 kΩ pass all of these.** They open at 7.51 to 7.82 V | D5's leak from TI's figure 6-4 (SLVS543S), read by eye, times 1, 1.75 and 2.2, at 0, 25 and 60 °C |
| Cut-off, cells put in | At 8.2 V and above it opens in under 0.1 ms. At 9.2 V the board sees at most 7.8 V for that time. At 16.8 V, 0.3 V | Simple models of D5 and Q2 |
| Lithium-ion cells against D6 and F0 | 4 to 12 A. F0 opens in about 2 to 20 ms. D6 takes 0.2 to 0.7 J | Hand sum in `faults.py`. F0's 0.256 A²s from a distributor. **Bench test** |
| Does each contact reading follow its own electrode? | Yes: 6 µV for each kΩ, at sites, bias and reference. A 40 kΩ contact is known to ±8 kΩ at worst | `contact.cir`, `contact.py`, 6 nA at 7.8 Hz. [demonstrator.md](../demonstrator.md) §6 |
| Fault currents | [safety.md](../safety.md) §4 | Worst case, zero ohm body |

**What safety cost:**

- **Noise is three times that of draft A.** It is the resistors' own noise, and cannot be designed away at 600 kΩ.
- **Hum is the weak side.** It rests on equal, fair contacts, on trimming C28, and on the 60 Hz filter in the app. The filter stays on and labelled. The hum is far inside the input range of ±187 mV, so the filter can take it out.
- **Stop when the converters read their supply at 4.85 V.** Their figures hold down to 4.75 V, and their own reading can be 2 % high.

## 5. Placement

![Placement](placement.svg)

- **116 × 66 mm, four layers.** All 158 parts have a place. None overlap. All are on one side.
- **Signal runs left to right:** net socket, clamps, converters, digital, ribbon and battery. Battery copper is 31 mm from the nearest electrode line, clock and data 11 mm.
- **Small capacitors sit 1.8 to 3.2 mm from their pins.** The larger ones sit within 5 mm. `place.py` fails if they move away.
- **The ribbon goes to the kit past the right edge.** Keep the kit's antenna end clear of the ribbon, the cells and the wearer's body.

![Block board](block-placement.svg)

![Bead board](bead-placement.svg)

- **Block board, 42 × 40 mm:** tail side left, box side right, 24 mm apart. It does not fit in the plug, so it is a separate block 60 mm behind it.
- **Bead board, 26 × 5 mm:** skin copper and tail copper are 19 mm apart.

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
| 10 | Battery, `BAT_S`, `VBAT`, `VIN_A` | Right third of the board. Keep 10 mm of gap to any input copper |
| 11 | Block and bead boards | No copper pour. Slots between the three resistor columns, for the potting |

## 7. To settle before layout

| Item | Why |
|---|---|
| TI's answer on pins 1 to 8, and on the current that pin 55 can give | Neither changes the safety sums now. The first may change a part |
| ODU's answers ([net.md](../net/net.md) §3) | They set the lid board |
| Real height of the lid pins, J1 and the screen can | They stand side by side at J1. The pins must enter fully as the lid closes |
| Life status of the 100 µF part, GRM32ER61A107ME20L | Last seen some time ago. Ask before ordering |
| Second source for the converters | None exists |

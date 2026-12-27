# EEG amplifier board

**Status:** Schematic draft A, 2026-12-27. Checked by program, not yet by an engineer. **Placement study only; no copper is routed. Do not order.** Not a controlled document.

**Scope:** The amplifier board of the [demonstrator](../demonstrator.md): files, how it works, evidence, and the placement plan.

## 1. Files

| File | What it is |
|---|---|
| `np-eeg-demo.kicad_sch` and three sub-sheets | Schematic, KiCad 7. [PDF](np-eeg-demo.pdf), pictures in `svg/` |
| `np_eeg.kicad_sym` | Symbols |
| `make_schematic.py` | Writes the schematic, symbols and parts list. **Change this, not the drawing** |
| `np-eeg-demo.net.xml` | Netlist, exported by KiCad |
| `check_netlist.py` | Connection check (§3) |
| `place.py`, `np-eeg-demo-placement.kicad_pcb`, `placement.svg` | Placement study (§5) |
| `bom.csv`, `prices.csv` | Parts, second sources, prices and where each price came from |
| `build.sh` | Runs everything |

## 2. How it works

- **Site inputs:** 2 × 49.9 kΩ, then the converter. A 1 nF capacitor filters against the reference, not against ground, so unequal contacts turn less hum into signal.
- **Reference (FCz):** 2 × 4.99 kΩ into a low-noise buffer (OPA388). It feeds every negative input.
- **U1, ADS1299:** eight sites, and the clock for both chips.
- **U2, ADS1299-4:** Oz, a monitor on the reference electrode, a monitor on the bias electrode, and a channel with both inputs on the reference. That last one shows the board's own noise at all times.
- **Bias drive:** U2 holds the body near mid-supply through 200 kΩ. It listens to the noise channel only.
- **Power:** battery to the kit and to a 5 V linear regulator. The kit's 3.3 V feeds the digital side.
- **Bench use:** solder jumper JP1 lets an outside clock in at TP6, for the converter noise test (`OI-EMCSMPS-03`, `OI-EMCSMPS-05`).

## 3. Connection check

**KiCad 7's command line has no electrical rules check.** That came with version 8. `check_netlist.py` reads KiCad's own netlist and does this instead:

| Check | Result |
|---|---|
| Every one of 474 pins is connected, or listed as meant to be open | Pass |
| No two outputs joined, no input undriven, no supply pin without a source | Pass |
| All 64 pins of both converters, against TI's list typed a second time | Pass |
| Capacitor on each converter pin, at least TI's value | Pass |
| **Least resistance from each electrode to any chip** | 99.8 kΩ at sites and monitors, 9.98 kΩ at the reference |
| Every pin has a pad with the same number | Pass |
| Self-test: eight faults put in on purpose | All eight caught |

**What it cannot show:** that the values are right, that a part is right for its place, or that a symbol typed wrong twice is wrong. An engineer must still read it, and should open it once in KiCad's own checker.

## 4. Simulation

Decks and logs are in `../sim/`. Run `sim/run.sh`.

| Question | Result | Rests on |
|---|---|---|
| Does the input network pass EEG? | -0.008 dB at 100 Hz, -3 dB at 2.5 kHz | Ideal parts |
| Noise, 0.5 to 100 Hz, inputs joined | 0.43 µV RMS from resistors and buffer. **0.47 µV with the converter** | Converter share scaled from TI's table. Slow drift noise of the buffer not modelled |
| Noise with 10 kΩ electrodes | 0.47 µV, 0.50 with the converter | Same. Real electrodes are noisier |
| Common signal turned into difference, 60 Hz, reference at 10 kΩ | Site at 1 kΩ: -68 dB. 10 kΩ: -75. 30 kΩ: -69. 60 kΩ: -59 | Exact capacitor values |
| Hum at one site, 120 V nearby | 1.4 µV RMS at 10 kΩ, 2 to 14 at 20 kΩ, 12 to 60 at 50 kΩ | **Assumed** couplings. Use for comparison only |
| Is the bias loop stable? | Crossover 160 to 189 Hz, phase margin 64° to 79° | TI's typical bandwidth. Body 50 pF to 1 nF, electrode 1 to 100 kΩ |
| Radio bursts reaching the input | About 1 nV from 60 mV of battery ripple | Maker's rejection figures only. **It leaves out coupling through copper and air, which is the likelier route** |
| Fault currents | [safety.md](../safety.md) §4 | Worst case, zero ohm body |

**What the sums say:** matched contacts matter more than the board. One poor electrode brings more hum than every other cause.

## 5. Placement plan

![Placement](placement.svg)

- **118 × 62 mm, four layers,** plugged on top of the kit. All 141 parts have a place. None overlap. All parts are on one side.
- **Signal runs left to right:** net socket, clamps, resistors, converters, digital, power. Nothing digital crosses the input side.
- **The two resistors of each pair sit apart,** so that one solder bridge cannot short both.
- **Layer 2 is one unbroken ground.** Layer 3 is supplies. The guard copper surrounds the inputs as far as the resistors.
- **Capacitors sit on the side of the pins they serve.** The charge pump capacitor (pins 58 and 59) and the reference capacitor (24 and 25) come first, at the shortest distance. **The study has them at about 9 mm from the chip's middle. The layout must pull them in.**

**To settle before layout:**

| Item | Why |
|---|---|
| Keep our board and all copper off the kit's antenna | Our board lies over the kit. The antenna's place must be read from ST's drawing |
| Taller headers, and clearance over the kit's parts | Same |
| Short USB-C extension to the lid | The kit's port is under our board. The sliding plate needs both openings side by side |
| Part numbers marked "check" in the parts list, and all small-part numbers | Most were typed from memory. **Check each at the maker before ordering** |
| Leakage of the SMAJ5.0A clamps at 5.0 V | It can approach 1 mA at the rated voltage and may add noise. A 5.6 V part may be better, with the fault sums redone |
| Second source for the converters | None exists |

# Light tile T1-A with efficient LEDs

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** The principal decided on 2026-12-26 to close the heat gap with better LEDs first, even if the light board changes. A head fan is the fallback only.

**Files:** [tile.ts](tile.ts) makes [tile.json](tile.json) and both drawings. `bun hardware/design/tile/tile.ts --check` reproduces them in about 5 s. Parts are in [tile-parts.csv](tile-parts.csv). The bench test is [led-bench-test.md](led-bench-test.md).

**Everything here is calculated from datasheets. Nothing has been measured.** No limit and no protocol is changed. "Fits" means only that the tile face stays at or below 42 °C.

## 1. Results

- **Real LEDs meet the 50 % aim, on typical figures.** Red reaches about 87 % warm, from datasheets that were opened. Near-infrared reaches about 61 % warm, but **its datasheet could not be opened**: the figures come from search text.
- **At the worst datasheet figures near-infrared falls to about 48 %** and misses the aim. Ordering only the low-voltage group brings it to about 52 %.
- **Six protocols then fit at 25 °C and five at 30 °C,** against three and none today. With the 2.5 °C margin it is five and four.
- **No wellness preset fits as written, at either temperature.** The closest, Deep Sleep, would need 85 % of its light at 25 °C and 64 % at 30 °C. A preset over the limit is refused, not dimmed. Clinical would have to write a new one.
- **The light board must change:** 61 sites at 4.4 mm in place of 91 at 3.80 mm, with 32 near-infrared and 24 red LEDs. This also clears the catch.
- **The 70 °C fuse is real in the documents and missing from the tile.** A resettable fuse cannot do the job. A small temperature switch can (section 6).

## 2. LEDs

Efficiency is light out divided by voltage times current, worked out here. "Read" means the maker's datasheet was opened. "Extract" means search text only. A dash means that no figure was found; none was filled in. No maker gave a life figure in the datasheet.

### Red, 660 to 670 nm

| Part | Evidence | Light at current | Volts, typical | Efficiency, cold | Warm | K/W | Angle | Body, mm | Limits on use |
|---|---|---|---|---|---|---|---|---|---|
| **Cree XP-L Photo Red S Line** | Read | 1085 to 1185 mW at 700 mA | 1.92 | 83 % at 700 mA; 90 % at 100 | 97 % of cold at 60 °C, 95 % at 80 | 1.15 | 125° | 3.45 | 650 to 670 nm in 5 nm groups. Curves start at 100 mA |
| **ams GH CSSRM6.24** | Read | 1113 mW at 700 mA | 1.97 | 81 % at 700; 88 % at 200 | About 97 % light at 60 °C, 94 % at 80 | 1.1 | 120° | 3.0 | **Not below 100 mA** (maker). Shifts about +7 nm at 80 °C |
| ams GH CSSRM5.24 | Read | 1068 mW at 700 mA | 1.99 | 77 % at 700; 83 % at 350 | - | 1.4 | - | 3.0 | Not below 100 mA |
| ams GH CSSRM4.24 | Read | 1045 mW at 700 mA | 2.02 | 74 % at 700; 81 % at 350 | - | - | - | 3.0 | Not below 100 mA |
| Cree XP-G3 Photo Red S Line | Read | 550 mW at least at 350 mA, top group | 1.87 | 84 % at 350 | - | 1.2 | 123° | 3.45 | None seen |
| Luminus SST-20-DR Gen3 | Extract | 525 mW at 350 mA | - | 79 % at 350 | - | 1.3 | - | - | 655 to 670 nm |
| Lumileds SunPlus HPE | Extract | 539 mW at 350 mA | 1.70 to 2.30 | - | - | - | - | - | 655 to 670 nm |
| Luminus MP-2835-1100-DR | Product page read | 63 mW at 60 mA | 2.0 | 53 % | - | - | - | 3.5 × 2.8 | None seen |
| Cree JE2835AHR (fits the present board) | Read | 138 mW at 140 mA | 2.15 | 46 % at 140; 52 % at 40 | 96 % light at 55 °C, 88 % at 85 | 9 | - | 3.5 × 2.8 | 250 mA at most |

### Near-infrared, 808 to 830 nm

| Part | Evidence | Light at current | Volts, typical | Efficiency, cold | Warm | K/W | Angle | Body, mm | Limits on use |
|---|---|---|---|---|---|---|---|---|---|
| **Luminus SST-10-IRD-B130H-V810** | **Extract.** Product page read: active, 810 nm | 615 to 625 mW at 350 mA; groups from 565, ±6 % | 3.0 (2.8 to 3.2) | 59 % at 350; about 64 % at 100 | 61 to 62 % at 60 °C, 59 to 60 % at 80 (calculated from -0.2 %/°C, -3 mV/°C) | 2.4 | 130° or 90° | 3.45 | No life figure. Low current unknown |
| Ushio SMBB830D-1100 | Read | 700 mW typical, **500 least**, at 1 A | 1.7 | 50 % at 100 to 150 mA | - | 10 | ±64° class | 5 × 5.2 | **Too big for the lattice.** 29 % at least light and most volts |
| Luminus SST-06-IRD-810 | Extract | 475 mW at 350 mA | 3.0 | 45 % | - | 8.2 | 90° | - | 1 A at most |
| Ushio SMBB810DS-1100 | Read | 1200 mW at 1 A | 3.4 | 42 % at 100 to 200 mA | - | 10 | ±64° | 5 | Too big |
| Ushio SMBB810D-1100 | Read, preliminary | 550 mW at 800 mA | 1.8 | 42 % at 150 to 200 mA | - | 10 | - | 5 | Too big |
| Ushio SMT830 | Read | 27 mW at 50 mA | 1.6 | 34 % | - | 80 | - | 3.5 × 2.7 | 100 mA at most: 229 mW/cm² on the present board |
| ams SFH 4703AS | Read | 1050 mW at 1 A | 3.3 | 32 % | -0.3 %/K; +0.3 nm/K | 16 | - | 3.85 | Discontinued |
| Lumixtar WL-3P3535EP120IR-810 | Product page read | 300 to 400 mW at 700 mA | 1.5 to 1.8 | About 30 % | - | - | 120° | 3.5 | None seen |

- **One maker holds the whole near-infrared result.** The next best opened part manages about 50 % typical and 29 % at worst, and does not fit.
- **Refused hosts:** download.luminus.com, otmm.lumileds.com, www.vishay.com, datasheet.lcsc.com. Opening the first would settle the most.
- **Wavelength:** 810 nm serves the protocols that name 808 and 810. Three trials name 820, 823 and 830 nm (`OI-LED-W1`).
- **The average limit allows for this.** It is 332 mW/cm² at 810 nm and 200 at 660 to 670.

## 3. Light board

![Light board to scale](tile-light-board.svg)

| Layout | Sites, pitch | LEDs, near-infrared + red | Outer LEDs reach, mm | Left to the catch leaf, mm | Evenness of red with the face 3.7 mm off the skin | Verdict |
|---|---|---|---|---|---|---|
| Present | 91 at 3.80 mm | 45 + 45 | 17.85 | 0.18 | 57 % | Efficient LEDs do not fit |
| **Chosen** | 61 at 4.4 mm | 32 + 24 | 16.97 | 1.06 | 63 % | Takes both LEDs, 2835 parts and the 3.0 mm part |
| Fewer near-infrared | 61 at 4.4 mm | 16 + 24 | 16.97 | 1.06 | 67 % | 161 mA a string; eight in series need 22.7 V cold, over the low rail |
| Fewest | 37 at 5.9 mm | 24 + 12 | 17.05 | 0.98 | 53 % | One red string: one open LED ends the colour |

"Evenness" is the least light divided by the most, inside the lit field and 3.5 mm or more from its edge, averaged over the 3.5 mm circle that the skin limits use.

- **The catch now has room.** Both 0.5 mm notches fit. The tile wall can also stand at 17.2 mm and run down to the face, with 0.23 mm to spare (0.13 mm for the largest body). That closes the slot that let damp in ([structure.md](../structure/structure.md) §5).
- **The heat plate must move.** The structure model leaves 0.4 mm for the board and its LEDs. These LEDs have domes about 2.2 mm high. The plate moves back about 2 mm and the post gets shorter by the same. By the drawing, about 1.4 mm still separates the plate from the driver board's parts. The structure owner must confirm.
- **Four sites stay free:** one for the temperature sensor, one for the 70 °C cutoff, two spare. The photodiodes stay at the centre. Tall LEDs now surround them, so their gain needs a bench check.
- **Mixed parts:** one footprint pattern can serve the Cree, ams and Luminus parts only if their pads agree. That was not checked. The bench coupons avoid the question.

### Light at the skin

| Face to skin, mm | Average, share of rated | Near-infrared, least / most | Red, least / most | Red, brightest spot, share of rated |
|---|---|---|---|---|
| 1.0, bezel touching | 0.80 to 0.82 | 45 % | 29 % | **1.46** |
| 3.7, closest in the fit model | 0.68 to 0.70 | 70 % | 63 % | 0.94 |
| 7.9, average | 0.54 to 0.55 | 65 % | 69 % | 0.68 |
| 11.2, brow | 0.45 to 0.46 | 65 % | 68 % | 0.58 |

- **"Rated" is all the light divided by 10.61 cm².** One tile alone delivers less than that at the skin, because light spreads past its edge. Neighbours give some back.
- **A bright spot can pass 400 mW/cm² if the bezel touches skin.** Any red level above about 274 rated would do it. The present board is worse, 244. The net normally holds the tile off. Optics must decide whether the peak limit is judged at the spot, and whether a diffuser is needed (`OI-HEXTILE-04`).
- **Hair is not in this sum.** Neither are reflections. The bench test covers hair.

### Limits

- **Peak:** I_cap is set so that neither colour passes 400 mW/cm². The LEDs could give far more, so this resistor is a safety part (`OI-HEXTILE-24`).
- **Average:** 21 of the 22 protocols stay at or below 1 on the weighted sum. **Vascular Baseline stands at 2.59 and is refused** whatever the LEDs.
- **Firmware refuses all scalp light today,** and any duty above 25 % (`OI-FWHUB-09`, `OI-HEXTILE-30`, `OI-HEXTILE-31`). The light board changes none of that.
- **Eyes:** 810 nm light is nearly invisible, so nobody looks away. Fewer, brighter points may land in a higher IEC 62471 group than the present board. A lab must assess the whole lit tile, out of its socket. Until then rely on the seat signal, which must drop before power can reach a loose tile.

## 4. Strings and driver

| | Near-infrared | Red |
|---|---|---|
| Strings | 4 of 8 | 2 of 12 |
| Current a string at 400 mW/cm² | 83 mA | 117 mA |
| String volts, cold | 22.0 | 21.3 |
| Share of the 24 V that reaches the LEDs, at the peak | 88 % | 87 % |
| The same at 22 to 60 mW/cm² | 81 to 83 % | 78 to 81 % |
| Light per watt taken from the feed, at the peak | 53 % | 76 % |
| Highest-voltage group | Only 7 fit. Bridge one site | Only 10 fit |

- **The rail allowance is assumed:** 24 V less 5 %, less 0.3 V for the regulator, so 22.5 V (`OI-HEXTILE-18`, `-19`).
- **The driver's loss stays in the tile.** It falls in six transistors on the driver board: up to 0.34 W for each near-infrared string and 0.50 W for each red one at the pulse peak with the feed at 25.2 V. The heat figures include it.
- **32 near-infrared LEDs, not 16,** because half the current brings the string inside the low rail. It may also save about 3 % of the power, which is not counted.
- **The ams red part cannot be used below 342 mW/cm² here,** because of its 100 mA minimum. Cree states none, but its curves stop at 100 mA. The dimmest protocols need about 5 to 20 mA a string (`OI-HEXTILE-29`).
- **Feed current** is 0.57 A with both colours at the peak: 0.19 A in each of three contacts, 0.28 A with one lost. **The contact count stays at 20.**

| Fault | Effect | Found by |
|---|---|---|
| One LED open | Its string goes dark. Near-infrared falls to 75 %, red to 50 %, with a duller patch | Sense voltage of that string reads zero |
| One LED shorted | Light falls by 3 % near-infrared or 4 % red. That regulator takes 0.56 or 0.71 W at the peak | Weak: the photodiode change is small. U1 must also read the string voltage or test at start |
| Regulator transistor shorted | The string is no longer limited. The channel switch still opens it | Sense voltage above the cap |
| Channel switch shorted | The regulators still hold the cap and can be set to zero | Current with the switch commanded off |

**The hub must not raise the other strings to make up for a dark one.** That would brighten part of the field. The tile should stop and report (`OI-FWTILE-01` covers what U1 can sense).

![Tile circuit](tile-circuit.svg)

**Memory:** U1 has a 10-byte serial number and 128 bytes of rewritable memory. Light per mA for each string, photodiode gain for each colour and the starting string voltages take about 40 bytes (estimate). They share the 128 bytes with the hour counter. Its 20 pins would be nearly all used.

## 5. Which protocols fit

Heat allowed comes from the checked solver, for a long session. The present and the thicker post give the same counts.

| LEDs | Fit at 25 °C | At 30 °C | 25 °C with margin | 30 °C with margin | Small zones, 25 / 30 °C |
|---|---|---|---|---|---|
| Design targets, 30 and 40 % | 3 | 0 | 2 | 0 | 4 / 2 |
| **Typical, 60 °C** | **6** | **5** | 5 | 4 | 6 / 6 |
| Typical, 80 °C | 5 | 5 | 5 | 2 | 6 / 6 |
| Worst light, low-voltage group ordered, 80 °C | 5 | 3 | 4 | 0 | 6 / 5 |
| Worst light and voltage, 80 °C | 4 | 0 | 1 | 0 | 5 / 2 |
| Ushio SMBB830D-1100, if it could be fitted | 5 | 3 | 3 | 0 | 6 / 5 |
| The same at its least light | 0 | 0 | 0 | 0 | 2 / 1 |
| *Fallback:* typical LEDs with the front cover and fan | 8 | 6 | 6 | 5 | 9 / 6 |
| *Fallback:* worst LEDs with the front cover and fan | 5 | 3 | 5 | 0 | 6 / 4 |

"Small zones" lights one to four tiles at the trial's own site. That is a Clinical decision and has not been taken.

| Protocol | Heat asked, W a tile, targets | Typical LEDs | Worst | Allowed 25 °C | Allowed 30 °C | Result, typical LEDs |
|---|---|---|---|---|---|---|
| Anxiety, Maiello | 0.54 | 0.32 | 0.57 | 0.72 | 0.54 | Fits at both |
| Depression, Cassano | 0.65 | 0.39 | 0.67 | 0.72 | 0.54 | Fits at both |
| Brain injury, Naeser | 0.40 | 0.24 | 0.42 | 0.52 | 0.39 | Fits at both |
| Alzheimer's, Woźniak-Mitał | 0.55 | 0.30 | 0.54 | 0.52 | 0.39 | Fits at both |
| Parkinson's | 2.22 | 0.68 | 1.33 | 1.38 | 1.03 | Fits at both |
| Mild impairment, Papi | 1.29 | 0.68 | 1.22 | 0.72 | 0.54 | 25 °C only; both with small zones |
| Alzheimer's, Chun | 1.36 | 0.71 | 1.28 | 0.52 | 0.39 | No. Would need 70 % LEDs at 25 °C |
| Deep Sleep | 2.66 | 0.80 | 1.58 | 0.68 | 0.51 | No |
| Anxiety Relief | 2.88 | 0.86 | 1.70 | 0.72 | 0.54 | No |
| ADHD Focus | 3.11 | 0.92 | 1.83 | 0.72 | 0.54 | No |
| Seven other presets | 3.33 to 14.2 | 0.98 to 4.17 | 1.95 to 8.30 | 0.46 to 0.52 | 0.34 to 0.39 | No |
| Depression, Schiffer | 4.53 | 2.40 | 4.30 | 0.95 | 0.71 | No. One lit tile allows 2.14 |
| Anxiety, Wang | 5.61 | 2.93 | 5.26 | 1.08 | 0.81 | No |

**The fan adds little once the LEDs are good:** Anxiety Relief and ADHD Focus at 25 °C, Papi at 30 °C. No wellness preset fits at 30 °C even with it.

Memory Boost and the 1064 nm Alzheimer's protocol need a tile that T1-A is not. Autism asks for 850 nm, which no channel gives.

- **If real LEDs come in at the worst figures,** four fit at 25 °C (Cassano, Maiello, Naeser, Parkinson's) and none at 30 °C.
- **Light that the scalp absorbs is not counted.** [heat-options.md](../checks/heat-options/heat-options.md) §3 finds that Papi and Parkinson's may warm the skin past 42 °C by light alone. **Treat those two as unproven.** That leaves four at 30 °C.
- **Dim protocols gain less,** because the string voltage falls and the regulator takes more of the 24 V. The table includes this. It holds efficiency flat below the lowest current with data.

## 6. The 70 °C fuse

- **Source:** `NP-FMEA-001` FMEA-M04-04 calls for a "PTC thermal fuse on zone module PCB" as a "hardware-independent backstop at ~70 °C". FMEA-M04-02 relies on it when the temperature sensor fails. `NP-HW-HEXTILE-001` and `NP-CONV-001` repeat it. "Zone module" is the part before today's tile, and no tile circuit shows the fuse.
- **It still has a job.** The throttle at 62 °C and the 65 °C cutoff read the same sensor. [safety-circuits.md](../interfaces/safety-circuits.md) lists a loose sensor as an open gap. A second sensor on the tile closes it.
- **Why not a PTC.** It trips on current and heat together. One maker's guide says its holding current halves at 80 °C (search text). One big enough to carry 0.57 A at 62 °C would still carry most of that at 70 °C. So it gives overcurrent protection, not a 70 °C trip.
- **Why not a one-shot fuse.** No solderable part near 70 °C turned up. The ones found open above 175 °C. It would also end the tile's life at the first trip.
- **Proposed: TI TMP390**, 1.6 × 1.6 mm, set to 70 °C by one 18.7 kΩ resistor. The maker gives ±1.5 °C up to 70 °C. It sits on free site T2, over the plate. It pulls down both the current reference and the switch gates, so one shorted transistor cannot defeat it. It has a test input.
- **Two weak points:** it resets when cool (5 to 20 °C lower), and it needs the 3.3 V supply. The gates must therefore fall when 3.3 V is lost. 70 °C is above the 65 °C cutoff by more than both tolerances, so it should not trip first.
- **Safety must decide** whether a resetting switch satisfies FMEA-M04 (`OI-FMEA-06`).

## 7. Decisions and open points

| Question | Who | Recommendation |
|---|---|---|
| Buy samples for the bench test and open the Luminus datasheet | The principal | Yes. It is the cheapest deciding step |
| Accept the new light board | Tile owner | Yes, after the bench test |
| Order only the 2.8 to 3.0 V near-infrared group | Tile owner | Yes. Extract text says groups cannot be ordered singly, so ask the maker (`OI-LED-06`) |
| One near-infrared maker | The principal | Accept for the bench test. Look for a second source before tooling |
| Resetting 70 °C switch | Safety | Accept |
| Peak limit at a spot or over the tile | Optics, Safety | Spot of 3.5 mm |
| Small zones, and dimmer presets | Clinical | Needed: LEDs alone save no wellness preset |

### Assumed values, for the register

| Value | Used for |
|---|---|
| 5 % rail tolerance and 0.3 V regulator drop | String lengths |
| Junction 60 °C usual, 80 °C worst | Warm efficiency |
| 2.4 mm from LED to the tile's face; LED height 2.2 mm (ams 2.17 read) | Light at the skin, plate position |
| Near-infrared voltage below 150 mA from the diode law | String volts, efficiency |
| Efficiency held flat below 100 mA red and 150 mA near-infrared | Heat of dim protocols |

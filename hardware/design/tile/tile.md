# Light tile T1-A with efficient LEDs

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** The principal decided on 2026-12-26 to close the heat gap with better LEDs first, even if the light board changes. A head fan is the fallback only.

**Files:** [tile.ts](tile.ts) makes [tile.json](tile.json) and both drawings. `bun hardware/design/tile/tile.ts --check` reproduces them in about 5 s. Parts are in [tile-parts.csv](tile-parts.csv). The bench test is [led-bench-test.md](led-bench-test.md).

**Everything here is calculated from datasheets. Nothing has been measured.** No limit and no protocol is changed. "Fits" means only that the tile face stays at or below 42 °C.

## 1. Results

- **Real LEDs meet the 50 % aim on typical figures.** Warm, red reaches about 87 % and near-infrared **59 %**. The Luminus datasheet has now been read, and it takes 2 points off the first estimate.
- **At the worst datasheet figures near-infrared falls to 45 %** and misses the aim.
- **Nobody can order their way out of that.** The maker sells one light group, 565 mW or more, and says voltage groups cannot be ordered. The earlier idea of ordering the low-voltage group is withdrawn.
- **Five protocols fit at 25 °C and five at 30 °C** with typical LEDs, against three and none with the design targets. With the 2.5 °C margin it is five and two. Papi, which fitted at 25 °C before, now misses there by 10 %.
- **With the worst LEDs it is five and two.**
- **No wellness preset fits as written, at either temperature.** The closest, Deep Sleep, would need its light cut to 76 % at 25 °C and 57 % at 30 °C. A preset over the limit is refused, not dimmed. Clinical would have to write a new one.
- **The light board must change:** 61 sites at 4.4 mm in place of 91 at 3.80 mm, with 28 near-infrared and 24 red LEDs. Eight near-infrared LEDs in series no longer fit the 24 V feed, so strings are of seven.
- **The tall LEDs fit inside the 14 mm tile.** The light board and heat plate move back 2.7 mm. Nothing outside the tile changes ([structure.md](../structure/structure.md) §7).
- **The 70 °C fuse is real in the documents and missing from the tile.** A resettable fuse cannot do the job. A small temperature switch can (section 6).

## 2. LEDs

Efficiency is light out divided by voltage times current, worked out here. "Read" means the maker's datasheet was opened. "Extract" means search text only. A dash means that no figure was found; none was filled in. No maker gave a life figure in the datasheet.

### Red, 660 to 670 nm

| Part | Evidence | Light at current | Volts, typical | Efficiency, cold | Warm | K/W | Angle | Body, mm | Limits on use |
|---|---|---|---|---|---|---|---|---|---|
| **Cree XP-L Photo Red S Line** | Read | 1085 to 1185 mW at 700 mA | 1.92 | 83 % at 700 mA; 90 % at 100 | 97 % of cold at 60 °C, 95 % at 80 | 1.15 | 125° | 3.45, **2.48 high** | 650 to 670 nm in 5 nm groups. Curves start at 100 mA |
| **ams GH CSSRM6.24** | Read | 1113 mW at 700 mA | 1.97 | 81 % at 700; 88 % at 200 | About 97 % light at 60 °C, 94 % at 80 | 1.1 | 120° | 3.0, 2.17 high | **Not below 100 mA** (maker). Shifts about +7 nm at 80 °C |
| ams GH CSSRM5.24 | Read | 1068 mW at 700 mA | 1.99 | 77 % at 700; 83 % at 350 | - | 1.4 | - | 3.0 | Not below 100 mA |
| ams GH CSSRM4.24 | Read | 1045 mW at 700 mA | 2.02 | 74 % at 700; 81 % at 350 | - | - | - | 3.0 | Not below 100 mA |
| Cree XP-G3 Photo Red S Line | Read | 550 mW at least at 350 mA, top group | 1.87 | 84 % at 350 | - | 1.2 | 123° | 3.45 | None seen |
| Luminus SST-20-DR Gen3 | Read | 525 mW at 350 mA; 990 or 1030 mW at least at 700 mA, ±6 % | 1.90 (1.70 to 2.10) | 79 % at 350 | - | 1.3 | 120° | - | 655 to 670 nm. Shifts about +6 nm at 60 °C |
| Lumileds SunPlus HPE | Extract | 539 mW at 350 mA | 1.70 to 2.30 | - | - | - | - | - | 655 to 670 nm |
| Luminus MP-2835-1100-DR | Product page read | 63 mW at 60 mA | 2.0 | 53 % | - | - | - | 3.5 × 2.8 | None seen |
| Cree JE2835AHR (fits the present board) | Read | 138 mW at 140 mA | 2.15 | 46 % at 140; 52 % at 40 | 96 % light at 55 °C, 88 % at 85 | 9 | - | 3.5 × 2.8 | 250 mA at most |

### Near-infrared, 808 to 830 nm

| Part | Evidence | Light at current | Volts, typical | Efficiency, cold | Warm | K/W | Angle | Body, mm | Limits on use |
|---|---|---|---|---|---|---|---|---|---|
| **Luminus SST-10-IRD-B130H-V810** | **Read**, PDS-003127 Rev 05 | 625 mW at 350 mA; 565 at least, ±6 % | 3.0 (2.8 to 3.2) | 60 % at 350; 62 % at 100 | 59 % at 60 °C, 57 % at 80 | 2.4 | 130° | 3.45, 1.98 high | One light group and no voltage group on order. Curves start at 100 mA. No life figure |
| Ushio SMBB830D-1100 | Read | 700 mW typical, **500 least**, at 1 A | 1.7 | 50 % at 100 to 150 mA | - | 10 | ±64° class | 5 × 5.2 | **Too big for the lattice.** 29 % at least light and most volts |
| Luminus SST-06-IRD-810 | Read, PDS-003022 Rev 01 | 475 mW at 350 mA; 415 at least | 3.0 (2.8 to 3.4) | 45 % | - | 8.2 | 80 to 90° | Tape pocket 3.6 × 3.7 × 2.5 | Weaker at the same voltage |
| Ushio SMBB810DS-1100 | Read | 1200 mW at 1 A | 3.4 | 42 % at 100 to 200 mA | - | 10 | ±64° | 5 | Too big |
| Ushio SMBB810D-1100 | Read, preliminary | 550 mW at 800 mA | 1.8 | 42 % at 150 to 200 mA | - | 10 | - | 5 | Too big |
| Ushio SMT830 | Read | 27 mW at 50 mA | 1.6 | 34 % | - | 80 | - | 3.5 × 2.7 | 100 mA at most: 229 mW/cm² on the present board |
| ams SFH 4703AS | Read | 1050 mW at 1 A | 3.3 | 32 % | -0.3 %/K; +0.3 nm/K | 16 | - | 3.85 | Discontinued |
| Lumixtar WL-3P3535EP120IR-810 | Product page read | 300 to 400 mW at 700 mA | 1.5 to 1.8 | About 30 % | - | - | 120° | 3.5 | None seen |

- **One maker holds the whole near-infrared result.** The next best part manages about 50 % typical and 29 % at worst, and does not fit.
- **Refused hosts:** otmm.lumileds.com, www.vishay.com, datasheet.lcsc.com.
- **Wavelength:** the centre is 810 nm cold and about 819 at 60 °C, read from the curve. The table says 0.3 nm/°C, the curve about 0.25. One group covers peaks from 800 to 830 nm. Three trials name 820, 823 and 830 nm (`OI-LED-W1`).

### What the Luminus datasheet says about our use

| Question | Answer |
|---|---|
| Can a better light group be ordered? | No. The ordering table lists group V only, 565 to 595 mW. Better groups, up to 715, "may be shipped without advance notice" |
| Can the low-voltage group be ordered? | No. "Individual voltage bins are not orderable" |
| Efficiency at our current | 62 % cold at 100 mA, about the same as at 350. Running the LED gently saves only 2 points, not the 5 first assumed |
| Voltage at low current | 2.92 V at 100 mA. The first estimate was 2.77. That is why eight in series no longer fit |
| Voltage when warm | The curve falls 1.94 mV/°C, the table says 3. This file uses the curve, which is the less kind one |
| Below 100 mA | No data. The tile uses 90 mA at its peak and 5 to 30 mA for dim trials. Efficiency is held flat there. The bench test must measure it |
| A flat or thinner part of the same class | None found. The 90° version is taller, 2.33 mm |

- **The average limit allows for this.** It is 332 mW/cm² at 810 nm and 200 at 660 to 670.

## 3. Light board

![Light board to scale](tile-light-board.svg)

| Layout | Sites, pitch | LEDs, near-infrared + red | Outer LEDs reach, mm | Left to the catch leaf, mm | Evenness of red with the face 3.7 mm off the skin | Verdict |
|---|---|---|---|---|---|---|
| Present | 91 at 3.80 mm | 45 + 45 | 17.85 | 0.14 | 57 % | Efficient LEDs do not fit |
| **Chosen** | 61 at 4.4 mm | 28 + 24 | 16.97 | 1.39 | 63 % | Takes both LEDs, 2835 parts and the 3.0 mm part |
| Fewer near-infrared | 61 at 4.4 mm | 14 + 24 | 16.97 | 1.39 | 68 % | 181 mA a string. Near-infrared evenness falls from 66 to 50 %, and one open LED costs half the light |
| Fewest | 37 at 5.9 mm | 21 + 12 | 17.05 | 1.31 | 52 % | One red string: one open LED ends the colour |

"Evenness" is the least light divided by the most, inside the lit field and 3.5 mm or more from its edge, averaged over the 3.5 mm circle that the skin limits use.

- **The tall red LED sets the depth.** It is 2.48 mm high, the near-infrared one 1.98. With 0.25 mm of air behind the 0.5 mm window, the light board's face is 3.23 mm behind the tile's face and its light sources about 2.6. It was drawn at 0.5.

| Way to make room | Result |
|---|---|
| **Move the board and plate back 2.7 mm inside the same tile** | **Chosen.** 3.3 mm stays between the plate and the driver board. The post is 2.8 mm shorter, 0.12 K/W better and 1 g lighter |
| Thinner domed red, ams CSSRM6.24 | Saves 0.3 mm, but must not run below 100 mA, which bars most protocols |
| Flat LED | None found with this efficiency |
| Recessed window | Not needed. It would move the light away from the skin or thin the 1.0 mm border |
| Deeper tile, 16 mm | Not needed. It would add 50 to 60 g to the helmet |

- **The catch now has room.** At the LEDs' depth the squeezed leaf passes 1.39 mm away. The board is cut back to 17.35 mm from the middle, over 14.9 mm, on the two catch sides. That leaves 0.38 mm of board outside the LED bodies.
- **The damp slot is closed.** The window has a 0.5 mm skirt at each leaf, from 17.2 to 17.7 mm, that reaches back to the board. The tile's wall takes over behind it. A stiffer 1.5 mm leaf also fits.
- **Eight sites stay free:** one for the temperature sensor, one for the 70 °C cutoff, six spare. The photodiodes stay at the centre. Tall LEDs now surround them, so their gain needs a bench check.
- **Mixed parts:** one footprint pattern can serve the Cree, ams and Luminus parts only if their pads agree. That was not checked. The bench coupons avoid the question.

### Light at the skin

| Face to skin, mm | Average, share of rated | Near-infrared, least / most | Red, least / most | Red, brightest spot, share of rated |
|---|---|---|---|---|
| 1.0, bezel touching | 0.79 to 0.80 | 38 % | 28 % | **1.41** |
| 3.7, closest in the fit model | 0.67 to 0.68 | 66 % | 63 % | 0.91 |
| 7.9, average | 0.53 | 66 % | 73 % | 0.65 |
| 11.2, brow | 0.44 to 0.45 | 66 % | 71 % | 0.55 |

- **"Rated" is all the light divided by 10.61 cm².** One tile alone delivers less than that at the skin, because light spreads past its edge. Neighbours give some back.
- **A bright spot can pass 400 mW/cm² if the bezel touches skin.** Any red level above about 284 rated would do it. The present board is worse, 244. The net normally holds the tile off. Optics must decide whether the peak limit is judged at the spot, and whether a diffuser is needed (`OI-HEXTILE-04`).
- **Hair is not in this sum.** Neither are reflections. The bench test covers hair.

### Limits

- **Peak:** I_cap is set so that neither colour passes 400 mW/cm². The LEDs could give far more, so this resistor is a safety part (`OI-HEXTILE-24`).
- **Average:** 21 of the 22 protocols stay at or below 1 on the weighted sum. **Vascular Baseline stands at 2.59 and is refused** whatever the LEDs.
- **Firmware refuses all scalp light today,** and any duty above 25 % (`OI-FWHUB-09`, `OI-HEXTILE-30`, `OI-HEXTILE-31`). The light board changes none of that.
- **Eyes:** 810 nm light is nearly invisible, so nobody looks away. Fewer, brighter points may land in a higher IEC 62471 group than the present board. A lab must assess the whole lit tile, out of its socket. Until then rely on the seat signal, which must drop before power can reach a loose tile.

## 4. Strings and driver

| | Near-infrared | Red |
|---|---|---|
| Strings | 4 of 7 | 2 of 12 |
| Current a string at 400 mW/cm² | 90 mA | 117 mA |
| String volts, cold | 20.4 | 21.3 |
| Share of the 24 V that reaches the LEDs, at the peak | 83 % | 87 % |
| The same at 22 to 60 mW/cm² | 80 to 81 % | 78 to 81 % |
| Light per watt taken from the feed, at the peak | 49 % | 76 % |
| Highest-voltage group | 7 still fit, 21.9 V | Only 10 fit. Bridge two sites |

- **The rail allowance is assumed:** 24 V less 5 %, less 0.3 V for the regulator, so 22.5 V (`OI-HEXTILE-18`, `-19`).
- **The driver's loss stays in the tile.** It falls in six transistors on the driver board: up to 0.47 W for each near-infrared string and 0.50 W for each red one at the pulse peak with the feed at 25.2 V. The heat figures include it.
- **Seven in series, not eight.** Eight would need 23.3 V cold, over the 22.5 V allowed. The lost LED costs about 12 points of the feed's voltage. A feed held to 24 V within 1 % could win it back (`OI-HEXTILE-18`, `-19`).
- **The ams red part cannot be used below 342 mW/cm² here,** because of its 100 mA minimum. Cree states none, but its curves stop at 100 mA. The dimmest protocols need about 5 to 20 mA a string (`OI-HEXTILE-29`).
- **Feed current** is 0.60 A with both colours at the peak: 0.20 A in each of three contacts, 0.30 A with one lost. **The contact count stays at 20.**

| Fault | Effect | Found by |
|---|---|---|
| One LED open | Its string goes dark. Near-infrared falls to 75 %, red to 50 %, with a duller patch | Sense voltage of that string reads zero |
| One LED shorted | Light falls by 4 % near-infrared or 4 % red. That regulator takes 0.73 or 0.71 W at the peak | Weak: the photodiode change is small. U1 must also read the string voltage or test at start |
| Regulator transistor shorted | The string is no longer limited. The channel switch still opens it | Sense voltage above the cap |
| Channel switch shorted | The regulators still hold the cap and can be set to zero | Current with the switch commanded off |

**The hub must not raise the other strings to make up for a dark one.** That would brighten part of the field. The tile should stop and report (`OI-FWTILE-01` covers what U1 can sense).

![Tile circuit](tile-circuit.svg)

**Memory:** U1 has a 10-byte serial number and 128 bytes of rewritable memory. Light per mA for each string, photodiode gain for each colour and the starting string voltages take about 40 bytes (estimate). They share the 128 bytes with the hour counter. Its 20 pins would be nearly all used.

## 5. Which protocols fit

Heat allowed comes from the checked solver, for a long session, with the shorter post. The first post gives the same counts.

| LEDs | Fit at 25 °C | At 30 °C | 25 °C with margin | 30 °C with margin | Small zones, 25 / 30 °C |
|---|---|---|---|---|---|
| Design targets, 30 and 40 % | 3 | 0 | 2 | 0 | 4 / 2 |
| **Typical, 60 °C** | 5 | 5 | 5 | 2 | 6 / 6 |
| Typical, 80 °C | 5 | 5 | 5 | 0 | 6 / 6 |
| Worst light, typical voltage, 80 °C | 5 | 2 | 2 | 0 | 6 / 3 |
| **Worst light and voltage, 80 °C** | 5 | 2 | 2 | 0 | 6 / 3 |
| Ushio SMBB830D-1100, if it could be fitted | 5 | 1 | 2 | 0 | 6 / 4 |
| The same at its least light | 0 | 0 | 0 | 0 | 2 / 1 |
| *Fallback:* typical LEDs with the front cover and fan | 6 | 5 | 5 | 5 | 6 / 6 |
| *Fallback:* worst LEDs with the front cover and fan | 5 | 5 | 5 | 2 | 6 / 6 |

"Small zones" lights one to four tiles at the trial's own site. That is a Clinical decision and has not been taken.

| Protocol | Heat asked, W a tile, targets | Typical LEDs | Worst | Allowed 25 °C | Allowed 30 °C | Result, typical LEDs |
|---|---|---|---|---|---|---|
| Anxiety, Maiello | 0.54 | 0.36 | 0.51 | 0.72 | 0.54 | Fits at both, also with the worst LEDs |
| Brain injury, Naeser | 0.40 | 0.26 | 0.38 | 0.52 | 0.39 | Fits at both, also with the worst LEDs |
| Depression, Cassano | 0.65 | 0.43 | 0.61 | 0.72 | 0.54 | Fits at both; 25 °C only with the worst |
| Alzheimer's, Woźniak-Mitał | 0.55 | 0.35 | 0.50 | 0.52 | 0.39 | Fits at both; 25 °C only with the worst |
| Parkinson's | 2.22 | 0.76 | 1.28 | 1.40 | 1.04 | Fits at both; 25 °C only with the worst |
| Mild impairment, Papi | 1.29 | 0.80 | 1.16 | 0.72 | 0.54 | No, by 10 % at 25 °C; both with small zones |
| Alzheimer's, Chun | 1.36 | 0.84 | 1.22 | 0.52 | 0.39 | No. Would need 73 % LEDs at 25 °C |
| Deep Sleep | 2.66 | 0.90 | 1.52 | 0.68 | 0.51 | No |
| Anxiety Relief | 2.88 | 0.97 | 1.65 | 0.72 | 0.54 | No |
| ADHD Focus | 3.11 | 1.04 | 1.77 | 0.72 | 0.54 | No |
| Seven other presets | 3.33 to 14.20 | 1.11 to 4.72 | 1.89 to 8.07 | 0.46 to 0.52 | 0.34 to 0.39 | No |
| Depression, Schiffer | 4.53 | 2.81 | 4.08 | 0.95 | 0.71 | No. One lit tile allows 2.18 |
| Anxiety, Wang | 5.61 | 3.46 | 5.04 | 1.09 | 0.81 | No |

**The fan adds little once the LEDs are good:** Papi at 25 °C, and margin at 30 °C. With the worst LEDs it brings 30 °C from two back to five. No wellness preset fits even with it.

Memory Boost and the 1064 nm Alzheimer's protocol need a tile that T1-A is not. Autism asks for 850 nm, which no channel gives.

- **If real LEDs come in at the worst figures,** five fit at 25 °C (Cassano, Maiello, Naeser, Parkinson's, Woźniak-Mitał) and two at 30 °C (Maiello, Naeser).
- **Light that the scalp absorbs is not counted.** [heat-options.md](../checks/heat-options/heat-options.md) §3 finds that Papi and Parkinson's may warm the skin past 42 °C by light alone. **Treat those two as unproven.** That leaves four at each temperature.
- **Dim protocols gain less,** because the string voltage falls and the regulator takes more of the 24 V. The table includes this. It holds efficiency flat below the lowest current with data.
- **High-voltage LEDs do no extra harm.** They leave less for the regulator to burn, so the two worst rows count the same.

## 6. The 70 °C fuse

- **Source:** `NP-FMEA-001` FMEA-M04-04 calls for a "PTC thermal fuse on zone module PCB" as a "hardware-independent backstop at ~70 °C". FMEA-M04-02 relies on it when the temperature sensor fails. `NP-HW-HEXTILE-001` and `NP-CONV-001` repeat it. "Zone module" is the part before today's tile, and no tile circuit shows the fuse.
- **It still has a job.** The throttle at 62 °C and the 65 °C cutoff read the same sensor. [safety-circuits.md](../interfaces/safety-circuits.md) lists a loose sensor as an open gap. A second sensor on the tile closes it.
- **Why not a PTC.** It trips on current and heat together. One maker's guide says its holding current halves at 80 °C (search text). One big enough to carry 0.60 A at 62 °C would still carry most of that at 70 °C. So it gives overcurrent protection, not a 70 °C trip.
- **Why not a one-shot fuse.** No solderable part near 70 °C turned up. The ones found open above 175 °C. It would also end the tile's life at the first trip.
- **Proposed: TI TMP390**, 1.6 × 1.6 mm, set to 70 °C by one 18.7 kΩ resistor. The maker gives ±1.5 °C up to 70 °C. It sits on free site T2, over the plate. It pulls down both the current reference and the switch gates, so one shorted transistor cannot defeat it. It has a test input.
- **Two weak points:** it resets when cool (5 to 20 °C lower), and it needs the 3.3 V supply. The gates must therefore fall when 3.3 V is lost. 70 °C is above the 65 °C cutoff by more than both tolerances, so it should not trip first.
- **Safety must decide** whether a resetting switch satisfies FMEA-M04 (`OI-FMEA-06`).

## 7. Decisions and open points

| Question | Who | Recommendation |
|---|---|---|
| Buy samples for the bench test | The principal | Yes. The datasheet is read, so the bench is now the cheapest deciding step |
| Accept the new light board | Tile owner | Yes, after the bench test |
| How to live with one light group | Tile owner | Ask Luminus for a written lot limit (`OI-LED-06`). If refused, plan for the worst figures |
| One near-infrared maker | The principal | Accept for the bench test. Look for a second source before tooling |
| Resetting 70 °C switch | Safety | Accept |
| Peak limit at a spot or over the tile | Optics, Safety | Spot of 3.5 mm |
| Small zones, and dimmer presets | Clinical | Needed: LEDs alone save no wellness preset |

### Assumed values, for the register

| Value | Used for |
|---|---|
| 5 % rail tolerance and 0.3 V regulator drop | String lengths |
| Junction 60 °C usual, 80 °C worst | Warm efficiency |
| 0.25 mm of air between the tallest dome and the window | Light at the skin, plate position |
| Near-infrared voltage below 100 mA, carried on from the curve | String volts, efficiency |
| Efficiency held flat below 100 mA, both colours | Heat of dim protocols |

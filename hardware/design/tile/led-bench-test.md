# LED bench test

**Status:** Working draft, 2026-12-26. Not a controlled document. Nothing has been bought or measured.

**Purpose:** Decide whether real LEDs close the heat gap without a fan. Background: [tile.md](tile.md).

## 1. LEDs

Buy 12 of each: 10 to test, 2 spare. Use one reel or lot, and record its light and voltage group.

| Band | Part | Why | Board it can serve |
|---|---|---|---|
| Near-infrared | **Luminus SST-10-IRD-B130H-V810** | First choice; its figures are unconfirmed | New, 4.4 mm |
| Near-infrared | Ushio SMBB830D-1100 | Best part whose datasheet was opened; 820 to 840 nm | None yet; too big |
| Near-infrared | Luminus SST-06-IRD-810 | Smaller chip of the same family | To be checked |
| Near-infrared | Ushio SMT830 | What fits the present board; sets the baseline | Present |
| Red | **Cree XP-L Photo Red S Line** | First choice | New |
| Red | ams GH CSSRM6.24 | Second source at high current | New |
| Red | Luminus SST-20-DR Gen3 | Third source; figures unconfirmed | To be checked |
| Red | Cree JE2835AHR | Fits the present board; baseline | Present |

## 2. Fixture

- **Coupons:** one LED on a 20 × 20 mm copper-core board, with four wires so that lead loss does not count.
- **Heat stage:** aluminium block held at 25, 60 and 80 °C, with a thermocouple at the LED's solder point.
- **Junction temperature:** take the forward voltage at 1 mA against stage temperature first. Then use it as the thermometer right after each reading.
- **Tile mock-up:** one real light board with 32 + 24 LEDs on the tapered plate, behind a 0.5 mm window. Build it only after step 1 of section 5 passes.
- **Safety:** light-tight box with an interlock, and eyewear rated for 650 to 850 nm. The near-infrared beam cannot be seen.

## 3. Measurements

| Test | How | Instrument |
|---|---|---|
| Light per electrical watt | At 5, 10, 20, 40, 85, 120 and 350 mA; stage at 25, 60 and 80 °C; 20 ms pulse, then steady | Integrating sphere calibrated at 660 and 810 nm, spectrometer, four-wire source meter |
| Spectrum | Centroid, peak and width at each point | Spectrometer, 1 nm or better |
| Lifetime screen | 1000 h at 80 °C solder point: half at 120 mA (red) or 85 mA (near-infrared), half at 350 mA. Read at 0, 168, 500, 1000 h | Oven, current source, same sphere |
| Pulses | 40 Hz, 25 % duty at the 400 mW/cm² current; compare with steady light per watt | Fast photodiode, oscilloscope |
| Evenness, bare | Mock-up at 1.0, 3.7, 7.9 and 11.2 mm; 1 mm steps; 3.5 mm aperture | Scanned photodiode, power meter |
| Evenness through hair | The same, with flattened hair of three colours, 1.3 mm deep, on a scattering skin phantom | The same, plus surface thermocouples on the phantom |
| One string open | Repeat the bare scan with each string off | The same |
| Whole tile | Electrical watts in, light out, plate and face temperature, after 40 minutes | Power meter, sphere, thermocouples |

The current points match real use: 5 to 20 mA is what the dim trials need, 83 and 117 mA give 400 mW/cm², and 350 mA is the makers' own test point.

## 4. Pass limits

Efficiency is light out over electrical power into the LED, warm (60 °C junction).

| Limit | Value | Where it comes from |
|---|---|---|
| Near-infrared, full pass | **53 % or more** at 5 to 85 mA | Least that lets Cassano (51 %), Maiello and Naeser (46 %) and Woźniak-Mitał (53 %) fit at 30 °C, with the driver's loss included: `tile.json`, `leastNirEfficiencyPct` |
| Near-infrared, part pass | 46 to 53 % | Maiello and Naeser fit at 30 °C. Cassano fits with small zones, and Papi too from 46 % |
| Near-infrared, fail | Under 46 % | No near-infrared protocol fits at 30 °C in its own zones |
| Red | 68 % or more | Least that lets Parkinson's fit at 30 °C with near-infrared at 53 % (59 % if near-infrared reaches 60 %): `tile.json` |
| Evenness, least over most | No limit set | `OI-HEXTILE-04` has none. Report the value beside the calculated 63 to 70 % at 3.7 mm |
| Brightest 3.5 mm spot | 400 mW/cm² at most, at the highest level allowed | The peak limit, `CLAUDE.md` §3 |
| Wavelength, near-infrared | Record only | Protocols name 808 to 830 nm; Clinical decides what is close enough (`OI-LED-W1`) |
| Light left after 1000 h | Record only | A screen, not a life claim. Reject a part whose light falls more than its own measurement doubt and keeps falling between 500 and 1000 h |

**Sample size.** With 10 parts, the average less 2.36 times the spread is a level that 90 % of the lot beats, with 95 % confidence (one-sided tolerance factor, normal spread; general statistics). Judge **that figure** against the limit. A tile mixes 32 LEDs, so also report the plain average, which sets the heat of a whole tile. Ten parts from one lot say nothing about other lots; repeat with a second lot before tooling.

**Doubt.** A sphere is usually good to a few percent of reading. If a part's figure is nearer to the limit than the calibration's stated doubt, the result is "part pass".

## 5. Decision rule

1. **Coupons first.** Test light per watt and spectrum on all eight parts. About two days of bench time once parts and coupons are in hand (estimate).
2. **Near-infrared full pass and red pass:** build the mock-up. No fan.
3. **Part pass:** build the mock-up, and ask Clinical for small zones. No fan yet.
4. **Mock-up check:** whole-tile heat for Cassano, Woźniak-Mitał and Parkinson's levels must be at or below 0.54, 0.39 and 1.03 W. If it is, stop: LEDs are enough for those trials.
5. **Fan fallback** only if every near-infrared part fails step 1, or the mock-up fails step 4 after one redesign. Before fitting it, ask Clinical about small zones: Cassano and Maiello would then fit at 30 °C with near-infrared LEDs as low as 31 %.
6. **The wellness presets are not a reason for a fan.** With typical LEDs, the front cover and fan would let two of them fit at 25 °C and none at 30 °C (tile.md §5). They need new, dimmer protocols from Clinical.

**Stop at once** if a phantom surface passes 42 °C with the tile's own heat within its allowance. That is the light itself warming the skin, and neither better LEDs nor a fan can fix it.

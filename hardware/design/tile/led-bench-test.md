# LED bench test

**Status:** Working draft, 2026-12-26. Not a controlled document. Nothing has been bought or measured.

**Purpose:** Decide whether real LEDs, seen through a real window, close the heat gap without a fan. Background: [tile.md](tile.md).

**Changed on 2026-12-26 after the review in [I-before-spending.md](../review/I-before-spending.md):** The window's loss is counted, the limits can now stop the spending, and the samples and lab text agree with each other.

## 1. What decides

**P = LED efficiency × share the window passes.** Efficiency is light out over electrical watts into the LED, at a 60 °C junction. The heat of a tile depends on this product, not on the LED alone.

| Result for near-infrared, P | Meaning at 30 °C | What happens to the money |
|---|---|---|
| **Go: 52 % or more** | Cassano, Maiello and Naeser fit | Build the light-board mock-up. No fan |
| **Part: 47 to 52 %** | Maiello and Naeser fit | **Hold the mock-up order.** The principal chooses: a 25 °C room limit, small zones (Clinical), a coated window, or the fan |
| **Stop: under 47 %** | At most Maiello fits | **No mock-up and no light board.** Go back to the LED, the window or the fan |

The limits come from `leastNirProductPct` in [tile.json](tile.json): Cassano 51.5 %, Naeser 47.0 %, Maiello 46.3 %. Woźniak-Mitał would need 55.3 %. All come from the 42 °C face limit, which is not changed.

### Can it really go each way?

Yes. These are the datasheet's own figures at 60 °C and 100 mA:

| LEDs that arrive | LED alone | Window passes 90 % | Window passes 82 % |
|---|---|---|---|
| Typical light and volts | 58.8 % | **53.0 %, go** | 48.2 %, part |
| Least light sold, typical volts | 50.0 % | 45.0 %, stop | 41.0 %, stop |
| Least light, most volts | 46.7 % | 42.1 %, stop | 38.3 %, stop |

### If the LED is measured without a window

| Least LED efficiency for | No loss | 5 % lost | 8 % lost | 10 % lost | 15 % lost |
|---|---|---|---|---|---|
| Woźniak-Mitał | 55 % | 58 % | 60 % | 61 % | 65 % |
| Cassano | 52 % | 54 % | 56 % | 57 % | 61 % |
| Naeser | 47 % | 49 % | 51 % | 52 % | 55 % |
| Maiello | 46 % | 49 % | 50 % | 51 % | 54 % |

### Red

Parkinson's is the only trial with red that can fit. Its red limit depends on the near-infrared result, so read them as a pair:

| Near-infrared P | Least red P for Parkinson's at 30 °C |
|---|---|
| 55 % | 67 % |
| 52 % | 72 % |
| 47 % | 85 %, out of reach |

Typical red is 87 % × 90 % = 78 %. Two parts are enough to see that it is not far off.

## 2. Samples

| Part | Parts tested | On the panel | Buy | Why |
|---|---|---|---|---|
| **Near-infrared, Luminus SST-10-IRD-B130H-V810** | **10** | 14 | 20 | Decides the test. One reel or lot; keep the label with the light and voltage group |
| **Red, Cree XP-L Photo Red S Line** | **2** | 6 | 10 | A check only |

- **Ten of one type, not two of five.** With two parts of a type no conclusion is possible.
- **Dropped for now:** the second and third red LEDs and the red baseline. None could change the decision. The other near-infrared parts fail on paper: 50 % at best, before any window.
- **A second lot** of ten is worth testing before tooling, not now. Ten parts from one lot say nothing about other lots.

### Judging ten parts

- **The average decides,** because 28 LEDs share one tile. Use the average less 0.58 times the spread: the true average is above that with 95 % confidence (one-sided, ten parts; general statistics).
- **Also report** the average less 2.36 times the spread. Nine LEDs in ten of that lot beat it. It does not decide the heat.
- **Then subtract the lab's stated doubt.** If the figure falls into a lower band, the lower band counts. This is for spending, so doubt counts against us.

## 3. Coupons

![Two coupons](coupon/led-coupon-view.png)

**Drawn and ready to order:** [coupon/](coupon/) holds the KiCad board, Gerbers, drill file, positions, parts list and the [rule check report](coupon/drc.rpt): **no errors, nothing unconnected**. `python3 hardware/design/tile/coupon/coupon.py --check` rebuilds it.

| Point | Order as |
|---|---|
| Panel | 100 × 90 mm, 20 coupons of 20 × 20 mm, 5 mm rails at top and bottom. N01 to N14 near-infrared, R01 to R06 red |
| Board | **Aluminium core, one copper layer**, 1.6 mm, 1 oz copper. Tell the maker that B.Cu is empty and not sent |
| Mask, print, finish | White mask, black print, gold finish (ENIG) |
| V scores | 8 lines, on the User.1 layer. Copper stays 0.8 mm away |
| Holes | 40 of 3.2 mm, not plated. Use nylon washers under M3 screws |
| Stencil | From the F.Paste layer, 0.12 mm |
| Fitting | Cathode left and anode right when the print reads upright. Check the first of each type for polarity before soldering the rest |

- **Why aluminium and not copper core:** the LED's own voltage gives its junction temperature, so the board's small rise drops out.
- **Four wires.** Current pads are marked I and voltage pads V. The voltage copper leaves the LED pad on its own, so wire and copper loss do not count. TC is for a thermocouple.
- **Land patterns** are the makers' own drawings: Luminus PDS-003127 Rev 05 page 11, Cree CLD-DS349 Rev 1A page 12.

## 4. What to measure

| Test | How | Instrument |
|---|---|---|
| Light per electrical watt | At **5, 10, 20, 40, 90, 120 and 350 mA**; stage at 25 and 60 °C; a 20 ms pulse, then steady | Integrating sphere calibrated at 660 and 810 nm, four-wire source meter |
| Junction temperature | Volts at 1 mA against stage temperature first. Then the same reading right after each point | The same |
| **Window** | The same LED at 90 mA with and without a flat 0.5 mm sheet, 0.25 mm above the dome, inside a white ring. Three materials: polycarbonate, acrylic, clear silicone | The same sphere, one visit. The ratio is good to better than the reading itself |
| Spectrum | Centroid, peak and width at 90 mA, 25 and 60 °C | Spectrometer, 1 nm or better |
| Pulses | 40 Hz, 25 % duty at 100 mA; compare with steady light per watt | Fast photodiode, oscilloscope |

**Why these currents:** 5 to 31 mA is what the dim trials use, 90 to 130 mA give 400 mW/cm² outside the window, and 350 mA is the maker's own test point. **The datasheet stops at 100 mA, so the points from 5 to 90 mA are what the lab can tell us and the paper cannot.**

**Lifetime** comes later, on spare coupons: 1000 h at an 80 °C solder point, half at 120 mA and half at 350 mA. It is a screen, not a life claim.

**Safety:** light-tight box with an interlock, and eyewear rated for 650 to 850 nm. The near-infrared beam cannot be seen.

## 5. Text to send to the lab

This replaces question 11 in the shopping list.

> We have 12 LED coupons, 20 × 20 mm, aluminium core, one LED on each: ten of one type at 810 nm and two of one type at 660 nm. Each has four-wire pads. The LEDs have a 130° beam.
>
> Please quote for total radiant flux and forward voltage of each coupon in an integrating sphere:
>
> 1. at 5, 10, 20, 40, 90, 120 and 350 mA, four-wire;
> 2. with the coupon held at 25 °C and at 60 °C;
> 3. with a pulse of about 20 ms, and again when steady;
> 4. for three coupons at 90 mA, with and without each of three clear sheets 0.5 mm thick that we supply, in a holder that we supply;
> 5. one spectrum of each type at 90 mA, at 25 °C and 60 °C.
>
> Please tell us: Is your sphere calibrated at 660 nm and at 810 nm, and traceable to what? What is your expanded uncertainty at 810 nm at 5 mA and at 90 mA? We need 4 % of reading or better at 90 mA. Can you hold the coupon temperature inside the sphere? Can you give the raw data? What are the price and the lead time, and what would the price be for near-infrared alone?

**Why 4 %:** at P = 53 % that is 2 points, less than half of the 5 points between go and stop.

## 6. Decision rule

1. **Before ordering coupons,** get the lab's answers. If it cannot measure at 810 nm to 4 %, choose another lab.
2. **Measure, then judge P** by sections 1 and 2.
3. **Go:** order the mock-up: one light board with 28 + 24 LEDs on the tapered plate, behind the chosen window.
4. **Mock-up check:** after 40 minutes the whole-tile heat for Cassano, Naeser and Parkinson's levels must be at or below 0.54, 0.39 and 1.04 W. Measure evenness as well, bare and through hair, at 1.0, 3.7, 7.9 and 11.2 mm. The brightest 3.5 mm spot may not pass 400 mW/cm², the peak limit in `CLAUDE.md` §3. No evenness limit is set (`OI-HEXTILE-04`).
5. **Part or stop:** spend nothing more on light boards until the principal has chosen from the table in section 1.
6. **The wellness presets are not a reason for a fan.** Even with typical LEDs, the front cover and fan let none of them fit ([tile.md](tile.md) §5). They need new, dimmer protocols from Clinical.

**Record only:** the wavelength. Protocols name 808 to 830 nm, and Clinical decides what is close enough (`OI-LED-W1`).

**Stop at once** if a phantom surface passes 42 °C with the tile's own heat within its allowance. That is the light itself warming the skin, and neither better LEDs nor a fan can fix it.

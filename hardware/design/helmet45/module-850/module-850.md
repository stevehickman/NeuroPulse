# Plan: a module with 850 nm and 630 nm light that can also light one patch

2027-01-01. **A plan, calculated, nothing built or measured.** Changes no protocol and no limit. Figures: [module-850.json](module-850.json), made by [module-850.ts](module-850.ts) (`--check` reproduces it, about 30 s).
Why: the trials behind three protocols used light our LEDs do not make, and one lit a single small spot ([protocol-corrections](../../review/protocol-corrections/README.md)).

## 1. What it is

![Light board](light-board.svg)

- **The same module outside.** Same body, key, catches, contacts and sensor places as the [standard module](../module/module.md). It fits every socket. Only the light board and the driver settings change.
- **49 near-infrared LEDs, 850 nm, in seven patches of seven.** Each patch is one string, so it can be lit alone. All seven together light the whole face.
- **Eight red LEDs, 630 nm, in one string.** Naeser's red is 15 % of the light, so few are needed.
- **Eight strings, as now.** The driver board keeps its regulators, processor and number of strings.
- **14 LED places stay empty.**

**Why seven patches, not one in the middle:** on the median head Fp2 lies 20 mm from the middle of module 2, near its edge. A middle spot would miss it. The nearest patch is 7 mm from Fp2. The patches are mirrored, so module 1 serves Fp1 the same way.

| Part | Peak, 25 °C | Light at 350 mA, typical | Fits | Source |
|---|---|---|---|---|
| Luminus SST-10-IRD-B130H-W850 | 850 nm, sold as 840 to 870; 26 nm wide | 640 mW, 595 least | Same body and pads as our 810 nm LED | Datasheet PDS-003128 Rev 04, read |
| Luminus SST-10-R-B130 | 630 nm; 20 nm wide | 415 mW | 3.45 mm square, 1.98 high | Datasheet PDS-002895 Rev 07, read |

Both are drawn for orientation, not chosen. Price and stock have not been looked up.

## 2. Which trials it serves

| Trial | Modules | Light | Face, still air, 76 °F / 86 °F (limit 39.5 °C) | Match |
|---|---|---|---|---|
| Papi | 1 | One patch, the trial's 0.4 W | 31.7 / 35.0 | **Right place, colour and watts. Brightness is open,** see §3 |
| Naeser | 11 (5, then 6) | Whole face, both colours | 33.6 / 36.7 | Right places. 630 for 633. 850 for 870, see below |
| Fradkin, autism | 6 | One patch in each, 50 mW | 30.0 / 33.3 | Right colour. The six places must be read from the full paper |

Typical LEDs. With the worst the maker may ship, the highest is 37.6.

- **870 nm:** our peak is 20 nm short at 25 °C. It moves up 0.3 nm a degree, so about 856 when warm: 14 nm short. An LED from the low end of the maker's range would be 24 short. That breaks the proposed 20 nm rule, so LEDs for Naeser may need sorting.
- **Not served:** Wang (820 nm laser, 1 cm spot). The same board with 810 nm LEDs would give the right colour and watts, but only a quarter of them inside the 1 cm spot. Woźniak-Mitał needs a nasal probe. The 1064 nm protocols need their own module.
- **The standard module should not be regrouped into patches.** Its evenness would fall from 60 to 34 % near-infrared, and from 58 to 32 % red, at the closest modelled gap.

## 3. The one real problem: distance from the skin

Light spreads before it reaches the skin. Papi states 285 mW/cm² over 1.4 cm², but also that 4 cm² of forehead was irradiated from 2 cm away. 285 may be the figure at the lamp, not at the skin.

| Window to skin | The trial's 0.4 W gives, over 1.4 cm² | over 4 cm² | To get 285 over 1.4 cm² needs |
|---|---|---|---|
| 1.0 mm, border touching | 176 mW/cm² | 86 | 0.65 W |
| 3.7 mm, closest in the fit model | 116 | 69 | 0.99 W |
| 7.9 mm, average | 65 | 47 | 1.75 W |
| **The trial itself, 0.4 W** | 285 | 100 | |

- **If 285 is at the lamp,** one patch at 0.4 W is a fair match: 47 to 86 against 100 over the 4 cm².
- **If 285 is at the skin,** it takes up to 1.75 W. The face would settle at 38.8 °C at 76 °F and 42.1 at 86 °F, over the limit. The exposure is only 2.5 min, so it would not reach that, but the warm-up is not calculated.
- **Recommended:** plan on 0.4 W, and ask the authors or Clinical which it is.
- **Narrower lenses were tried.** 90° helps by a third at 7.9 mm but makes the whole face more uneven (20 %, not 28 %). 50° helps more but the LED is 0.4 mm taller than the module allows for, and its spots are too bright. Keep 130°.

## 4. Safety points

1. **Each patch needs its own current cap.** The LEDs are packed closer than in the standard module. About **53 mA a string** keeps the brightest 3.5 mm spot at 400 mW/cm² with the border on the skin. The standard module's cap is set for about 105 mA and must not be copied. Papi at 0.4 W needs 35 mA.
2. **The averaging limiter must watch each string, not the whole module.** A module average would hide one patch running steadily. At 850 nm the average limit works out at 400 mW/cm², the same as the peak, so the cap also covers steady light. Red adds to the sum and must be counted.
3. **One patch warms the plate unevenly:** about 2.6 °C a watt under it, against 0.7 for the whole face. At 0.4 W that adds about half a degree.
4. **The light's own warming of the skin is not in any figure here.** It needs a bench test before anyone wears it.
5. **The light sensors sit in the middle** and see little of an outer patch. Each string's current must be checked as well.
6. **The wrong module must be refused.** A protocol for 850 nm may not run on an 810 nm module, or the reverse. The hub already reads a module type.

## 5. Weak points

- **Whole-face light is less even:** 28 % least over most at the closest modelled gap, against 60 % on the standard module; red is 14 %. Naeser's own lamp was uneven too: 9 red and 52 near-infrared diodes in 22 cm², against our 8 and 49 in 15.
- **Naeser runs the LEDs very low:** 7 mA red and 4 mA near-infrared. The red datasheet gives 100 mA as the least steady current, and both sets of curves start there. Bench test it, or find a smaller red LED.
- **Places are for the median head.** A few millimetres of fit moves the patch (`REG-1`).

## 6. Steps

| # | Step | Needs | Who |
|---|---|---|---|
| 1 | Settle the 20 nm rule, Papi's brightness, and Fradkin's six places | Clinical, two full papers | Clinical; I draft the questions |
| 2 | Add both LEDs to the LED bench test: light at 4 to 50 mA, colour when warm, spot size through the window at 1, 4 and 8 mm | Purchases released | A bench |
| 3 | Lay out the light board; set the cap and the string limiter with the standard module's driver | 2, `OI-HEXTILE-24`, `-30` | Me |
| 4 | Document change through a PR: new module type, 850 and 630 nm channels, how a protocol names a patch | 1 | Me, then reviewers |
| 5 | Firmware, compiler, simulator, and refusing the wrong module | 4 | Me |
| 6 | Build two; check heat, spot and refusal on the bench | 2 to 5 | A bench |
| 7 | Skin warming check, then Safety review | 6 | Safety |

**Steps 3 to 5 do not hold up the first helmet.** The standard module comes first, and this one reuses its body, driver and tests. I recommend doing steps 1 and 2 with the work already planned, and starting 3 after the standard module's bench test.

**Decisions for the principal**

1. **Sell it as one module, or as a set of eleven?** One serves Papi. Naeser needs eleven, three of them in sockets beyond the standard 16. *Recommended: design one, decide on the set after Clinical answers.*
2. **Is it worth doing Naeser with 850 nm,** or wait for a true 870 nm LED? *Recommended: 850, if Clinical accepts the 20 nm rule.*

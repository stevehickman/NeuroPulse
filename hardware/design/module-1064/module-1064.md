# The 1064 nm light module (T1-C): first layout

**Status:** Working draft, 2026-12-29. Not a controlled document. Everything is calculated. Nothing has been built or measured.

**Basis:** Every socket is 14 mm deep, and every module must be able to light in pie slices ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, 2026-12-29). [laser-module.md](../laser-module/laser-module.md) §1 said one drawing could overturn the 14 mm. This is the drawing.

**Files:** [module-1064.ts](module-1064.ts) makes [module-1064.json](module-1064.json), [height.svg](height.svg) and [layout.svg](layout.svg). `bun hardware/design/module-1064/module-1064.ts --check` reproduces them in about 4 s.

**Part figures are search extracts.** The makers' hosts refused this session, so no datasheet was opened. No limit and no protocol is changed.

## 1. Answer

- **14 mm holds.** The module uses 4.58 of the 6.75 mm available. Even the unkindest LED version uses 5.65. Confidence about 95 % (judgement); it was 70 %.
- **Six slices fit,** with no extra height and no extra contacts. Each slice has 5 LEDs at 1060 nm, 2 at 810 nm and 3 red.
- **Use LEDs, not laser chips.** 1060 nm LEDs about 2 mm high now turn some 46 % of their power into light. The part in our documents manages 4.8 %. They beat every priced or listed laser chip found.
- **But neither shipped 1064 nm protocol runs as written,** in a 25 or a 30 °C room. Heat stops both.
- **Recommended: leave this module out of the home range for now.** It fits, but it has no protocol to run.

| Claim | Confidence (judgement) |
|---|---|
| 14 mm is deep enough for a 1064 nm LED module | About 95 % |
| Memory Boost cannot run as written without a fan | About 95 % |
| The whole-head Alzheimer's protocol cannot run as written | About 85 % |
| A 1060 nm LED on sale really reaches 40 % or more when warm | About 65 % |

## 2. What the protocols ask

| Protocol | Light at the skin | Time | Where | Dose, J/cm² | Weighted sum, limit 1 |
|---|---|---|---|---|---|
| Memory Boost (`04`) | 250 mW/cm², steady | 8 min | Right forehead: 6 of the standard 20 modules | 120 | 0.25 |
| Alzheimer's 1064 nm (`clinical-03`) | 100 mW/cm², steady | 6 min | All but the back: 27 of 34 modules | 36 | 0.10 |

- **Average equals peak in both,** because the light is steady. Both are under the 400 mW/cm² peak, which is what holds 1064 nm (`OI-BIBPBM-01` covers the average's constants).
- **Memory Boost passes the 36 J/cm² session limit** after 144 s (`OI-SES-01`).
- **The software refuses both today,** because of the LED figure and the 25 % duty cap (`OI-HEXTILE-31`). The average limiter must also be redesigned before steady light can run (`OI-HEXTILE-30`).
- **The seven presets in [NP-SES-1064-001](../../../docs/np_ses_1064_001.md) §2 cannot be compared.** They state milliamps in a retired module, not light.

**Must the module also carry red and 810 nm?** No shipped protocol mixes 1064 nm with another colour. But the controlled documents define T1-C with 30 LEDs of each, and those seven presets drive all three. Other protocols also use the same sockets, so a 1060-only module would have to be swapped out for them. **I therefore drew all three colours.**

## 3. Light sources

| Source | Light out | Drive | Efficiency, cold | Height, footprint, mm | Beam | Wavelength, spread, nm | Availability and price seen |
|---|---|---|---|---|---|---|---|
| **EPIGAP OCI-460 ID1060, LED** | 210 mW; 545 mW | 350 mA, 1.3 V typical, **1.8 at most**; 1 A, 1.5 V | **46 %**; 36 % | About 2.0 (one dealer, not confirmed), 3.5 × 3.5 | 135° | 1060 (1040 to 1080), 40 to 50 wide | Sheet is marked preliminary. €25.68 each at one dealer |
| Yingfeng HYR35E42N1060AB-D1, LED | 700 to 800 mW | 1 A, 1.2 to 1.6 V | 44 to 67 %. **Treat with doubt** | 1.95, 3.45 × 3.45 | 120° | 1060 to 1080 | Listed by the maker, no price. A 60° version is 2.95 high |
| Similar 3535 LEDs, several sellers | Not stated reliably | 1 W class | Not known | 3535 | - | 1050 to 1060 | $1.40 to 2.00 each on a trading site |
| Ushio SMBB1050GD-1100-05, LED | 750 mW | 1 A, 1.5 V | 50 % | About 1.0, 5.0 × 5.2 (twin part at Roithner) | 128° | 1050 (1030 to 1070), 50 wide | Too wide for this board. Centre lies outside our 1054 to 1074 window |
| EPITEX L1064-02AU, LED (our documents) | 10 mW | 150 mA, 1.40 V | 4.8 % | - | Wide | 1064 | The present reference part |
| DE-RAY 30 mW laser chip | 30 mW | 35 mA | 41 %, in 0.5 ms pulses only | Bare chip | 21° | 1064 | No price shown |
| 3535 laser part, GMKJ | About 2 W | 4 A, 1.5 to 2.1 V | About 28 % | Not found, 3535 | 18° | 1064 | Listed, but its figures disagree |
| Lasermate 1060 nm laser part | 1 W | 1.65 A | 25 %, pulsed | Not found, 3535 | - | 1060 | Listed |
| Best laboratory laser chip | - | - | 63 %; up to 55 % at 50 °C | - | - | 1064 | Not a product |

- **Edge-emitting lasers were ruled out before:** see laser-module.md §3 for height and beam.
- **Efficiency is light divided by volts times amps, worked out here.** No warm curve was found. I take 43 % typical at 60 °C, and 23 % at worst. **Both warm losses are judgement.**
- **LED light is not laser light.** The studies used 1064 nm lasers, except the Alzheimer's trial at 1060 to 1080 nm. A 1060 nm LED spreads over 40 to 50 nm. Clinical must say whether that counts as the same treatment.

**Eye safety and laser rules, for Regulatory. Not decided here.**

- LEDs keep the footing that [NP-REG-PBM1064-001](../../../docs/np_reg_pbm1064_001.md) describes: a lamp under IEC 62471, "not laser". The light is invisible, so nobody looks away. The new LED is about 20 times stronger, so the lit module needs its own lab assessment.
- Laser chips would make a home product a laser product, under IEC 60825-1 and the US laser rules. One home laser hair helmet cleared by the FDA was tested as Class 3R (extract). FDA's 2026 wellness guidance, as our document quotes it, names lasers as a reason for exclusion.

## 4. Height

![Cut through the module, and the height each choice uses](height.svg)

| Choice, mm | Used of 6.75 | Spare | Socket depth needed |
|---|---|---|---|
| **Chosen: three colours of LED, flexible board** | 4.58 | 2.17 | 11.8 |
| Tallest 1060 nm LED found, metal board | 5.65 | 1.10 | 12.9 |
| Chosen, with a diffusing film | 5.33 | 1.42 | 12.6 |
| Laser chips, 2 mm diffuser, no red LED | 6.70 | 0.05 | 14.0 |
| Laser chips, 2 mm diffuser, beside the red LED | 8.18 | **−1.43** | **15.4** |

- **Any LED up to 4.0 mm high fits on a flexible board,** with 0.65 mm kept back. So the unconfirmed 2.0 mm height cannot change the answer.
- **The red LED sets the height, not the 1060 nm one.**
- **Only laser chips under a thick diffuser could break 14 mm.** They also lose on hot spots, regulation and, for parts on sale, heat.
- The cut shows the module wall in place of the catch leaf. The driver parts shown are examples.

## 5. Layout in six slices

![Light board, to scale](layout.svg)

| Check | Result |
|---|---|
| Slices | 6, each 10 LED sites, all the same pattern turned by 60° |
| LEDs | 30 at 1060 nm, 12 at 810 nm, 18 red, on the home module's 61-site pattern |
| Strings | 18: one of each colour in each slice (5, 2 and 3 LEDs) |
| Slice edges | Straight from the middle. They run 1.9 mm beside the corner lines, between LED centres |
| Outer LED to the squeezed catch leaf | 1.36 mm; 0.36 mm of board left |
| At the cut corner | 0.35 mm of board left |
| Free sites | **None.** Light sensors, temperature sensor and 70 °C cutoff share the middle, 5.3 × 4.1 mm. That is not routed and is the tightest spot |

- **Why six.** The hexagon has six equal parts. Twelve would leave five LEDs a slice, too few for three colours. Three would waste light past the brain's edge.
- **The cut corner fixes which slice is which** in every socket. So each socket can have a stored list of slices that face the brain.

**Light at the skin, 1060 nm, all slices lit.** "Rated" is all the light divided by 10.61 cm². The spot is a 3.5 mm circle, as in [tile.md](../tile/tile.md).

| Face to skin, mm | Average, of rated | Evenness, least / most | Brightest spot, of rated | Rated level that brings a spot to 400 |
|---|---|---|---|---|
| 1.0, border touching | 0.83 | 55 % | 1.24 | 323 |
| 3.7, closest in the fit model | 0.70 | 64 % | 0.98 | 410 |
| 7.9, average | 0.55 | 61 % | 0.76 | 526 |

- **Both shipped levels stay under 400 at every spot,** even touching: 250 gives 310. No diffuser is needed. Window bending and hair are left out (`OI-HEXTILE-04`, `OI-HEXTILE-12`).
- **810 nm gets worse than in the home module.** Evenness at 3.7 mm falls from 66 to 43 %. Red rises from 63 to 71 %. Touching, an 810 nm spot reaches 400 at 210 rated.
- **Laser chips need a diffuser.** A 30 mW chip puts 281 mW/cm² in the 3.5 mm circle, but 60 of them give only 153 rated. With 14 larger chips at 250 rated, each spot would reach about 2,000.

**Some slices lit, 1060 nm, one module alone, 3.7 mm from the skin**

| Slices lit | Average in lit slices, of rated | Average in dark slices, of rated | Brightest spot, of rated |
|---|---|---|---|
| 1 | 0.39 | 0.07 | 0.57 |
| 2 | 0.52 | 0.10 | 0.73 |
| 3 | 0.57 | 0.14 | 0.78 |
| 4 | 0.61 | 0.21 | 0.82 |
| 5 | 0.64 | 0.35 | 0.89 |
| 6 | 0.70 | - | 0.98 |

- **The LED current does not change with the number of slices.** It is never raised to make up. So the peak never rises.
- **The edge of the lit area gets less light,** because light spreads. A single slice delivers 0.39 of rated, against 0.70 for a whole module. A lit module next door gives some back. Clinical should know this before a one-slice module counts as covered.

## 6. Switching, sensing and dose

**Power path (proposal):** 24 V → one switching converter in the module → a low rail near 6.7 V → six slice switches → 18 strings, each with its own regulator.

| Part | Job |
|---|---|
| Converter, 24 V to about 6.7 V | Short strings on 24 V would waste three quarters of the power. This brings the share that reaches the LEDs to 83 %, against 75 % for strings of 15 |
| 6 slice switches | One feeds all three strings of a slice |
| 18 string regulators | Hold each string's current. A fixed resistor caps each. Three colour levels are shared by all slices |
| Slice latch, 6 bits | Holds which slices may light |

**How a dark slice stays dark, in hardware**

1. Each slice switch is held off by its own resistor. No power, no processor or a loose wire means off.
2. The latch clears at power-up and whenever the safety processor's enable drops. It can be loaded only while that enable is low, and it cannot change while light is allowed.
3. The safety processor's enable still stops the whole module. The slices add a restriction and never a way round it.
4. The module reads back each slice's feed. A dark slice with voltage on it is a fault: the module stops and reports.
5. **One gap:** a switch stuck on lights its slice at the normal level until step 4 catches it. It cannot pass the cap. Safety must say whether that is enough, and who writes the socket's slice list.

**Light sensing and dose**

- **The level is per cm², so it does not change.** Dose in J/cm² is level times time, as today. Only the lit area and total joules shrink: 1.77 cm² for each slice.
- **The sensors sit at the middle,** where all six slices look alike. The expected reading is the sum of the lit slices' own factory readings. **The number lit must be in the sum,** or a half-lit module looks like a failing one, and a control loop would drive it brighter.
- **At the start, lit slices are pulsed one at a time.** One reading for each colour and slice finds a dead string. Dark slices are not pulsed; they are checked by voltage.
- **A dead string stops the module** or is reported. It is never made up by the others.
- **Records:** the session log must hold the slice list, or the dose record overstates the area. That list tells how the helmet sits on the brain, so its data class needs deciding. The default is the user's own record.
- **1060 nm sensing is not proven.** The home module's silicon sensors are weak and heat-sensitive there (from memory). The one wide-range part found is 5 × 5 mm and does not fit. One of the two sensors must become a small part that sees 1060 nm (`OI-HEXTILE-26`).

**What six slices add**

| | Added to this module | Would carry over to the home module (T1-A) |
|---|---|---|
| Parts | Converter with coil, 6 switches, latch, 12 more regulators | The same circuit, but a rail near 12 V |
| LEDs | 60 in place of 56 | 24 at 810 nm (4 a slice) and 36 red (6 a slice), in place of 28 and 24. Strings of 11.7 and 10.7 V. Light and heat **not calculated** |
| Driver board area | About 190 mm² of parts (estimate). The home board needs 361 of 710 | The same. It should fit; no board is routed |
| Height | None. The coil class found is 2.1 mm high; 2.7 is free | None |
| Contacts | None. The slice list goes over the existing data line | None |
| Mass | About 1 g (estimate). 34 modules: about 35 g | The same. It works against the weight target |
| Heat | 13 % less than strings of 15 at 250 mW/cm² | About the same as today |
| Controller | A chip with more pins, or a small helper chip. The present one is nearly full | The same |
| Voltage spread | 5 LEDs at their highest voltage need 8.9 V. Strings of 15 would have missed the 22.5 V rail | Not checked |

- **Noise is the price.** A switching converter 15 mm from the scalp may disturb the EEG. It needs a fixed frequency and a check on the bench. If it fails, the fallback is slices fed straight from 24 V, which costs far more heat.
- **Reused unchanged:** body, window, catches, contacts, post, plate and LED pattern.

## 7. Heat

The solver is the one in [thermal.md](../checks/thermal/thermal.md), with the 14 mm shell and post. The limit is 42 °C at the face. "Session" starts from a settled helmet with the light off.

**The two protocols, chosen LED, typical figures, all slices lit**

| | Heat a module, W | Allowed at 25 / 30 °C, session | Face at the end, 25 / 30 °C | If left on, 25 / 30 °C | Result |
|---|---|---|---|---|---|
| Memory Boost, 6 modules at 250 | 5.6 | 1.85 / 1.39 | **67 / 70** | 90 / 93 | **Refused** |
| Alzheimer's, 27 modules at 100 | 2.2 | 1.63 / 1.23 | **47 / 50** | 77 / 80 | **Refused** |
| *One module at F4, 250, 8 min* | 5.6 | 2.75 / 2.07 | **55 / 58** | 61 / 64 | *Would be refused. Not a shipped protocol* |

**No source found, not even the laboratory chip, runs either protocol.** A refused protocol is not dimmed to fit (CLAUDE.md §3).

**One module alone, one to six slices lit, hottest point of the face, °C, after 8 min**

| Slices lit | Heat at 100, W | 100 mW/cm², 25 / 30 °C | Heat at 250, W | 250 mW/cm², 25 / 30 °C |
|---|---|---|---|---|
| 1 | 0.37 | 32 / 35 | 0.93 | 36 / 39 |
| 2 | 0.75 | 34 / 37 | 1.86 | **41** / 44 |
| 3 | 1.12 | 36 / 39 | 2.80 | 45 / 48 |
| 4 | 1.50 | 37 / 40 | 3.73 | 48 / 51 |
| 5 | 1.87 | 39 / 41.5 | 4.66 | 51 / 55 |
| 6 | 2.24 | **40** / 43 | 5.59 | 55 / 58 |

- **Heat falls in step with the slices.** The lit part runs up to 2.8 °C hotter than the same heat spread evenly. The plate evens out the rest. The total is always cooler.
- **Slices help the whole-head protocol, but do not clearly save it.** At 25 °C the heat fits if the 27 modules light 4.4 slices on average, with nothing left for doubt. At 30 °C it is 3.3. The top modules face brain with all six. The socket map must settle this, then the solver must be run again.
- **Slices do not save Memory Boost.** It would need two slices or fewer on each module.
- **The whole-head protocol also passes the power supply.** All lit, it draws 89 W. The home supply gives 65, and the home helmet peaks at about 50 (CLAUDE.md §4.5).

**Highest average light under 42 °C, all slices lit, mW/cm², 25 / 30 °C room.** Rows below the third use the same converter.

| Source, warm | Heat at 100, W | One module, left on | One module, 8 min | Right forehead, 8 min | Whole head, 6 min |
|---|---|---|---|---|---|
| **1060 nm LED, typical** | 2.2 | 97 / 73 | 123 / 92 | 83 / 62 | 73 / 55 |
| The same with thermal.md's 2.5 °C for doubt | | 77 / 53 | 98 / 67 | 66 / 45 | 57 / 40 |
| The same LED at worst figures | 5.5 | 40 / 30 | 50 / 38 | 34 / 25 | 30 / 22 |
| Yingfeng LED | 1.9 | 115 / 87 | 146 / 110 | 98 / 74 | 86 / 65 |
| Ushio 1050 nm LED | 2.1 | 104 / 78 | 131 / 99 | 88 / 66 | 78 / 59 |
| Small laser chips, 41 % cold | 3.2 | 68 / 51 | 86 / 64 | 58 / 43 | 51 / 38 |
| Large laser chip, 28 % cold | 5.3 | 41 / 31 | 52 / 39 | 35 / 26 | 31 / 23 |
| Best laboratory laser chip | 1.8 | 120 / 90 | 152 / 114 | 102 / 77 | 90 / 68 |
| The LED in our documents | 24 | 9 / 7 | 12 / 9 | 8 / 6 | 7 / 5 |

- **Memory Boost is out of reach.** At 25 °C, all lit, the LED would have to be 79 % efficient when warm.
- **Doubt.** The session figures credit heat stored in the module, skin and shell. That model has never been measured.
- **Skin heating by the light itself is not counted.** Our evidence file quotes a model with 0.38 °C at 100 mW/cm² and 3.76 at 1,000.

## 8. Recommendation

1. **Keep 14 mm.** Nothing found here argues for more.
2. **Take the six-slice circuit to the home module first.** It is needed there anyway, and its noise and area are the open points.
3. **Leave the 1064 nm module out of the home range for now.** Selling it as an upgrade would promise something it cannot do.
4. **If it is ever built, build the one drawn:** 1060 nm LEDs, three colours, flexible board, no diffuser, no laser chips.
5. **Look at 1064 nm in the separate laser applicator.** The study behind Memory Boost lit one spot, not six modules. That tool's height, heat and safety are not studied here.

| Question | Who |
|---|---|
| Leave T1-C out of the home range for now? It is now listed as an upgrade | The principal |
| Is there a case for a new, weaker 1064 nm protocol: about 60 mW/cm² on the forehead or 90 on one spot? No study at that level was looked for | Clinical |
| Does a 1060 nm LED stand in for a 1064 nm laser? Does a single lit slice count as treatment, at about half the light? | Clinical |
| Is the slice latch with read-back enough? Who owns the slice list? | Safety |
| Eye safety of the lit module; laser rules if chips are ever used | Regulatory |
| Correct the "emitter wall" in `OI-HEXTILE-21`: heat is now the wall, not the LED | Module owner |

**Price band.** 30 LEDs cost about €770 at the €25.68 single price, or $42 to 60 at trading-site prices for unproven parts. No volume price was found.

## 9. The bench test that would decide

**Nothing here is added to purchasing.**

| Step | Parts | Reads | Meaning |
|---|---|---|---|
| 1. Height | 5 each of the EPIGAP and Yingfeng LEDs | Calliper | Over 4.0 mm would reopen the height. Not expected |
| 2. Efficiency | The same | Total light, volts and spectrum at 20, 75, 180 and 300 mA, at 25 and 60 °C | 40 % or more warm: the typical row stands. 53 % warm: the whole-head protocol's heat fits at 25 °C, all lit, though not its power. Under 30 %: drop the idea |
| 3. Life | The same | Light after 1,000 h at 200 mA, 60 °C | No life figure was found |
| 4. Heat | One heater in each of six slices, in the thermal test's module and post | Face map after 8 min with 1, 3 and 6 on, 0.37 W each | Checks the session credit and the 2.8 °C hot side |
| 5. Noise | One converter board near an EEG input | Noise with the converter on and off | Decides converter or fallback |

## 10. Judgement, not sourced

Warm loss of 10 % of light, and 20 % plus 15 % at worst · efficiency held flat below 350 mA · converter passing 90 % · 0.5 V for each regulator and switch · six slices · parts area 190 mm² and mass 1 g · diffuser passing 90 % · film 0.25 mm and its air 0.5 · laser package 1.0 mm · metal board 1.0 mm · 0.65 mm kept back in section 4 · the sharing-out of the 60 LEDs · all confidence figures. Values shared with tile.md (window pass of 90 and 82 %, rail tolerance) are listed there.

## 11. Sources

All read as search extracts.

| Figure | Source |
|---|---|
| OCI-460: light, volts, 135°, 3.5 × 3.5 | [Maker's sheet, preliminary, 19.05.26](https://www.epigap-osa.com/datasheet/OCI-460_ID1060-XS.pdf); [product page](https://www.epigap-osa.com/product/oci-460-id1060/) |
| €25.68 | [AMS Technologies](https://shop.amstechnologies.com/Products/Suppliers/EPIGAP-OSA-Photonics/) |
| Yingfeng D1 | [Maker](https://www.yingfengirled.com/product/hyr35e42n1060ab-d1/) |
| Ushio, 750 mW, 1.5 V | [Maker's sheet, preliminary](https://www.ushio.com/files/specifications/ui/smbb1050gd-1100-05-swir-led-1050nm.pdf) |
| 5.0 × 5.2 × 1.0 mm, 128° | [Roithner sheet](http://www.roithner-laser.com/datasheets/led_highsingle/smb1n-1050gd.pdf) |
| Coil 4.7 µH, 2.1 mm high, about 3 to 4 A | [Coilcraft XGL4020](https://www.coilcraft.com/en-us/products/power/high-voltage-inductors/xgl/xgl4020/xgl4020-472/) |
| $1.40 to 2.00 | Trading-site search result; the listing was not opened |
| Yingfeng 60° version, 2.95 mm high | [Maker](https://www.yingfengirled.com/product/hyr35e42n1060ab-x1/) |
| DE-RAY chip | [Maker](https://deraysemi.com/1064nm-infrared-ir-vcsel-laser-diode-chip/) |
| GMKJ 3535 laser part | [Listing](https://www.alibaba.com/product-detail/Ir-Vcsel-1064-nm-8W-3535_1601548994025.html) |
| Lasermate, 25 % | [Maker's sheet](https://lasermate.com/wp-content/uploads/2026/02/vcx-1060p1wa-ds-rev2.pdf) |
| 63 %; up to 55 % at 50 °C | [Review of laser chips](https://onlinelibrary.wiley.com/doi/10.1002/ifm2.34) |
| Class 3R helmet | FDA 510(k) search result, one of several files; the extract did not make clear which |
| 5 × 5 mm wide-range sensor | Marktech MTSM1346SMF2-100, search result |

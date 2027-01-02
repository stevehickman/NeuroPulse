# The home light module (T1-A) in six slices

**Status:** Working draft, 2026-12-29. Not a controlled document. Everything is calculated. Nothing has been built or measured.

**Basis:** "Cover the brain, light only what faces it" ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, 2026-12-29). The module is 14 mm deep, 40 mm flat to flat, with one cut corner. Method and slice shape come from [module-1064.md](../module-1064/module-1064.md) §5 to §7.

**Files:** [tile-slices.ts](tile-slices.ts) writes [tile-slices.json](tile-slices.json), [light-board.svg](light-board.svg), [driver-board.svg](driver-board.svg), [pair-circuit.svg](pair-circuit.svg) and [tile-slices-parts.csv](tile-slices-parts.csv). The sums are in [calc.ts](calc.ts) and [board.ts](board.ts). `bun hardware/design/tile-slices/tile-slices.ts --check` reproduces all five in about 40 s.

**Part figures are search extracts,** unless the parts list says otherwise. No limit and no protocol is changed.

## 1. Answer

- **It can be done without a voltage converter.** Two neighbouring slices share one string of LEDs. Extra switches light either slice, or both.
- **LEDs:** 21 near-infrared and 36 red, in place of 28 and 24. Slices 1, 3 and 5 have 4 near-infrared LEDs; slices 2, 4 and 6 have 3. All have 6 red.
- **All lit, today's protocol set is kept:** the same five at 25 °C and the same four at 30 °C, with typical LEDs. The light is slightly more even.
- **Slices do not add a protocol.** They stop light and power being wasted beside the brain. They save little heat.
- **It costs about 0.6 g a module,** 20 g for 34 modules (estimate). A converter would cost about twice that, and would add a switching source close to the EEG.
- **It fits on the 0.5 mm driver board,** but the wiring is tight. A real layout must still prove it.
- **One weakness is for Safety to judge.** With one slice of a pair lit, a single failed part can light its neighbour (section 4).

| Claim | Confidence (judgement) |
|---|---|
| Heat when all lit is within 5 % of today's | About 90 % |
| The parts fit on the board | About 85 % |
| Four copper layers are enough to wire it | About 60 % |
| Lighter than a converter design | About 90 % |
| The regulator transistors survive with one slice lit | About 60 %; the safe-area curve has not been read |

![Light board](light-board.svg)

## 2. LEDs and light

The board has 61 sites. Two light sensors take the middle one. That leaves ten sites in each slice.

**All lit.** "Even" is the darkest place as a share of the brightest, over the middle of the module. "Spot" is the brightest 3.5 mm spot as a share of the rated level.

| Near-infrared + red | At 1.0 mm: even, spot | At 3.7 mm: even | At 7.9 mm: even |
|---|---|---|---|
| Today, 28 + 24 | 38 / 28 %, 1.33 / 1.39 | 70 / 63 % | 68 / 71 % |
| **Proposed, 21 + 36** | **41 / 46 %, 1.38 / 1.16** | **73 / 73 %** | **68 / 70 %** |
| 24 + 36, 4 and 6 a slice | 25 / 49 %, 1.34 / 1.20 | 63 / 63 % | 74 / 60 % |
| 24 + 30, 4 and 5 a slice | 20 / 36 %, 1.41 / 1.20 | 54 / 67 % | 71 / 70 % |
| 18 + 36, 3 and 6 a slice | 19 / 59 %, 1.32 / 1.17 | 58 / 76 % | 83 / 67 % |
| 18 + 30, 3 and 5 a slice | 12 / 17 %, 1.74 / 1.11 | 39 / 45 % | 74 / 81 % |

*First figure near-infrared, second red. The gap is from the module's face to the skin. "Today" was recomputed by the same method, so it differs by a few points from [tile.md](../tile/tile.md).*

- **The suggested 24 and 36 is less even** at small gaps, and needs a converter or short strings.
- **Unequal slices are the price.** A slice with 4 LEDs sends out 14 % more near-infrared than the average, one with 3 sends 14 % less. Red is equal.

**Against the 400 mW/cm² peak.** The strongest presets ask for 322:

| Brightest 3.5 mm spot, mW/cm² | Today | Proposed |
|---|---|---|
| Skin 1.0 mm away, near-infrared | 429 | **445** |
| Skin 1.0 mm away, red | 448 | 374 |
| Skin 3.7 mm away, near-infrared / red | 287 / 293 | 284 / 284 |

- **Near-infrared passes 400 at 1.0 mm, as today, and slightly more so.** Protocols at 300 to 310 (Wang, Chun, Alpha Calm and others) do too, at 414 to 428. Where the peak is judged is not settled (`OI-HEXTILE-04`). Safety and Optics must say.
- **None of these runs today,** because of heat. The five that fit stay under 280.

**Against the average limit of 1.** Judged over the whole module, nothing changes. Judged over a 4-LED slice alone, **Wang goes from 0.892 to 1.02 and would be refused.** Heat already refuses it. The other seventeen that pass stay at 0.86 or less. Vascular Baseline is refused today and stays refused.

**Partly lit, skin 3.7 mm away, share of the rated level**

| Slices lit | Near-infrared: lit part, dark part | Red: lit part, dark part |
|---|---|---|
| 1 (with 4 LEDs) | 0.45, 0.08 | 0.43, 0.06 |
| 1 (with 3 LEDs) | 0.37, 0.04 | 0.41, 0.06 |
| 2, one pair | 0.52, 0.09 | 0.55, 0.08 |
| 3 | 0.55 to 0.60, 0.11 to 0.15 | 0.58, 0.12 |
| 4 | 0.61, 0.19 | 0.62, 0.17 |
| 6 | 0.69 | 0.70 |

- **Fewer slices never make a brighter spot,** because the LED current does not change.
- **A lone slice gives its skin 54 to 65 % of the light it gets when all six are lit.** Current must not be raised to make up for it. Whether that counts as treatment is for Clinical.

## 3. How to drive the slices

**How fine must the slices be?** I laid a straight brain edge across a module at every angle and offset. A slice is lit if at least half of it faces the brain.

| Cut | Light wasted | Brain missed | Wasted if any slice that touches the brain is lit |
|---|---|---|---|
| None | 11 % | 13 % | 50 % |
| 2 halves | 9 % | 9 % | 39 % |
| 3 slices | 7 % | 7 % | 31 % |
| 4 slices | 6 % | 6 % | 26 % |
| **6 slices** | **5 %** | **5 %** | **22 %** |
| 12 slices | 4 % | 4 % | 17 % |

Percent of the module's light field. The first two columns allow brain to be missed; the last does not. **The last column fits the decision's words best.** Four slices do not match the hexagon's LED pattern.

**The options**

| Option | Parts | Added mass, 1 module / 34 | Heat, all lit | Heat at the brain's edge | Fits at 25 / 30 °C | EEG noise |
|---|---|---|---|---|---|---|
| Today, no slices | 45 | 0 | 0.51 W | 0.51 W | 5 / 4 | Light pulses only |
| **A. Pairs share 24 V strings** | 129 | **0.6 g / 20 g** | **0.51** | **0.45** | **5 / 4** | **As today** |
| B. Converter to 13 V, 24 + 36 LEDs | 140 | 1.2 g / 39 g | 0.59 | 0.44 | 5 / 2 | 34 more switching sources |
| B with kinder figures | 140 | 1.2 g / 39 g | 0.48 | 0.36 | 5 / 4 | The same |
| C. Three slices of 120° | 78 | 0.4 g / 13 g | 0.51 | 0.41 | 5 / 4 | As today |
| D. Six short strings straight on 24 V | 130 | 0.7 g / 23 g | About 1.1 to 1.2 | High | 0 / 0 | As today |
| E. All slices in series, bypass switches | 84 | 0.6 g / 21 g | 0.66 | 0.77 | 4 / 0 | More steps in each pulse |

*Heat is for near-infrared at 36 mW/cm², typical LEDs. "At the edge" is the average over every brain edge, lighting each slice that touches brain. "Kinder" means 94 % efficiency, 0.02 W fixed loss and a rail trimmed for each module. Mass covers parts, solder and LEDs only.*

- **A wins on mass and noise, not on heat.** A good converter would beat it on heat at the brain's edge. No light-load figure for a 24 V part was found, so that is unproven.
- **A lone slice in a pair is wasteful.** The unused volts turn to heat: one slice makes 0.23 to 0.24 W where a pair makes 0.17 W. At the brain's edge 0.7 pairs per module are split on average, if slices less than half over brain stay dark.
- **C is lightest and coolest,** and the natural fallback. It uses the same light board. Its cost is coarser aim: 31 % wasted instead of 22 %.
- **D fails outright:** more than half the feed power is lost.
- **E does not save power.** The volts of dark slices are burnt in the regulator. Dark slices also need a switch held *on*, so they are not dark without a command. The bypass chips are 7 mm square and do not fit.
- **One converter on each controller board** would weigh least per module. But it doubles the current through the contacts and changes the socket, which both tiers share (`REQ-UPG-03`). Not pursued.
- **3 and 3 near-infrared LEDs in a pair** would make the slices equal. But heat rises, and only 4 and 0 protocols fit.
- **Cost direction:** A costs more than today in small parts and assembly, less than B. Five more LEDs, but seven fewer near-infrared ones. No price is set.

**Noise.** A adds no clock or converter. The pulses stay as large as today at the LEDs, and slightly smaller at the edge. Converters would run freely against each other, and the EEG chip samples near 1.02 MHz, so tones near that could fold into the brain signal (`OI-EMCSMPS-02`, `OI-EMCSMPS-03`).

## 4. The slice switch and its safety

![One pair](pair-circuit.svg)

**How it works**

1. Six bits say which slices light. A small latch holds them.
2. **The latch loads only while the 24 V is absent.** With 24 V on it is frozen. It clears when 3.3 V starts and when 24 V goes away.
3. Resistors hold every switch off. With no command, nothing lights.
4. The processor reads back the voltage between the two slices, and after the second (`OI-FWTILE-05`).
5. If the read-back does not match the command, it lights nothing and reports a fault.

**Why the 24 V?** The socket has no enable contact. The safety processor acts through the 24 V feed. So the slice choice can change only while the light is impossible. Changing slices needs the socket's 24 V to drop briefly.

**It never raises current.** Both transistors of a string share one sense resistor, so their sum stays at the set level. A dark slice does not send its current elsewhere.

**The averaging limiter must change with it.** If it added up the current of all strings, a module with one pair lit could run each LED three times as long. It must average the *set level* that all strings share (`OI-HEXTILE-30`). It then cannot see a shorted transistor; the over-current trip must.

**Every single switch or transistor fault in one pair, checked by the script**

| Command | What one fault can do |
|---|---|
| Both dark | **Nothing lights** |
| Only slice B lit | Slice A stays dark. B may go dark, dim or lose its current control |
| **Only slice A lit** | **Slice B may light:** at the set level or less if a gate sticks, above it if the transistor shorts |
| Both lit | One or both go dark or dim, or lose current control |

- **"Slice A" is 1, 3 or 5.** The weakness exists only while one of these is lit and its partner is dark.
- **A shorted transistor is not held by the regulator.** A separate over-current trip opens the feed and clears the latch. The read-back is slower and is the second line.
- Faults in the latch, gates, wiring or sense resistor were not worked through (`OI-FMEA-06`).

**A dead string.** Today one open near-infrared LED takes away 25 % of that light, and one red 50 %. Now it is 33 % for both. The read-back finds the string at start-up. A split pair loses only its lit slice.

**Questions for Safety. None is decided here.**

| Question |
|---|
| Is "24 V absent" good enough as the permit to change slices, or is a separate line needed? |
| Who owns and signs the slice list? Should the safety processor hold it, or only check the read-back? |
| Is it acceptable that one fault can light slice B beside a lit slice A? |
| Is the over-current trip needed, how fast, and may it reset? |
| Must the safety processor see slice faults itself, or is the module's report enough? |
| May one programmable chip replace the latch and gates? |
| Over what area are the average and the peak judged: module, slice or 3.5 mm spot? |
| Must firmware refuse a slice list that differs from the fitted helmet's map? |

## 5. Heat, protocols and the driver board

**Protocols that fit, typical LEDs, 14 mm module, left on**

| | At 25 °C | At 30 °C | At 25 °C with 2.5 °C for doubt |
|---|---|---|---|
| Today | 5 | 4 | 4 |
| **Proposed, all lit** | **5** | **4** | **4** |
| **Proposed, lower ring half lit** | **5** | **4** | **4** |

- **The five:** Woźniak-Mitał, Cassano, Maiello, Naeser and Parkinson's. **At 30 °C** Woźniak-Mitał drops out: 42.6 °C all lit, 42.3 °C half lit.
- **With the worst LEDs and window:** two at 25 °C, none at 30 °C, as today.
- **No wellness preset fits,** as today. Deep Sleep is closest, at 49.6 °C. A protocol over the limit is refused, never dimmed.

| Protocol | Modules, in lower ring | Face, all lit, 25 / 30 °C | Lower ring half lit | Feed, all / half |
|---|---|---|---|---|
| Woźniak-Mitał | 27, 6 | 39.8 / **42.6** | 39.5 / **42.3** | 19.9 / 18.4 W |
| Cassano | 14, 4 | 38.5 / 41.5 | 38.2 / 41.2 | 12.5 / 11.3 W |
| Maiello | 14, 4 | 37.1 / 40.1 | 36.8 / 39.9 | 10.4 / 9.4 W |
| Naeser | 27, 6 | 37.6 / 40.4 | 37.3 / 40.2 | 14.8 / 13.7 W |
| Parkinson's | 5, 0 | 38.2 / 41.3 | the same | 10.1 W |

- **"Lower ring" is my assumption:** sockets 1, 2, 8, 9, 26, 27 and 29 to 34, each with three slices lit. The `brain-cover/` study should replace it with a list per socket, and the script must then run again.
- **Why so little heat is saved:** three lit slices always split a pair. If the list used whole pairs, a module with four lit would make 0.34 W instead of 0.51 W.

**The warm transistor.** With one slice of a pair lit, one small transistor takes the unused volts. For the five protocols that is 0.12 to 0.26 W on average, about 22 to 48 °C above its board on small copper. At 400 mW/cm² it is 2.1 W during the pulse. The chosen part is meant for switching, so its safe-area curve must be read first.

![Driver board](driver-board.svg)

**Does it fit?**

| Check | Result |
|---|---|
| Room beside the post hole, contacts, bosses, edge | 616 mm² |
| 129 parts with solder lands | 292 mm², plus 34 for the flex tongue |
| At the usual 60 % fill | Needs 487 mm² |
| Clearance between parts | 0.25 mm or more, checked |
| Tallest part | 2.5 mm; 2.7 is free |
| Catches and cut corner | Clear |
| Signal nets | 98; all reach their parts |
| Fullest millimetre | **5 lines of 5 allowed.** No reserve there |
| Board mass, bare | 0.83 g, and about 0.3 g of copper in 4 layers |

- **Plan:** four layers. Outer two for signals, inner two for ground and for 24 V with 3.3 V. Lines and gaps of 0.1 mm.
- **If it does not route:** six layers, or the programmable chip, which saves about eight parts.
- **Quiet side:** the light-sensor lines leave the flex tongue at lower left and must cross to the contacts at the top. Route them on their own, beside a ground line.
- **The flex tongue has 26 ways** at 0.5 mm: 15 for the strings, the rest for sensors and returns. Its place and the three bosses are choices. The pad order is assumed.
- **Processor:** the present 20-pin part has 18 usable pins and this design needs all of them. I propose the 24-pin one (`OI-FWTILE-01`, `OI-FWTILE-03`).

## 6. Light sensing with slices off

The two sensors sit in the middle, but the slices do not count equally: a 4-LED slice next to the middle weighs more.

| Share of the near-infrared signal, skin 3.7 mm away | Each slice |
|---|---|
| Slices 1, 3, 5 | 23.5 % |
| Slices 2, 4, 6 | 9.9 % |
| Red, all slices | 15 to 18 % |

- **Expected reading:** the sum of the factory readings of the lit slices, less the dark reading. That needs 12 stored figures for each sensor (6 slices, 2 colours). The shares move with the gap, so they are a check, not a dose meter.
- **The amplifier must read a tenth of full signal well** (`OI-HEXTILE-26`).
- **Neighbouring modules leak in light.** The check must run while they are dark.
- **Never raise current to correct a low reading.** Report it.
- **Dose record:** the asked level, time, lit area and slice list. **A slice list shows how a helmet sits over a brain, so I treat it as the user's own record (UHDR)** until someone shows otherwise.
- **Ageing and dirt test at start-up:** a short pulse from each slice in turn, compared with its own first reading. One slice falling points to an LED. All falling together points to the window or the sensor. Each slice change needs the 24 V to drop, so all six take six short steps. Which part of the result is device data (SHDR) must follow CLAUDE.md §5.

## 7. What must change elsewhere

| Item | Change |
|---|---|
| **LED coupon** | The single-LED panel stays; its currents cover ours (5 to 134 mA). **Red below 100 mA now matters more.** Add a new light-board coupon with this pattern |
| **Go or stop limits** | Near-infrared heat, all lit, is no higher, so those limits in [led-bench-test.md](../tile/led-bench-test.md) stand. Dim red makes about 5 % more, so Parkinson's red limit must be worked out again |
| **New coupon tests** | One slice of each kind alone, one pair, three, six. Light in lit and dark parts at 1.0, 3.7, 7.9 and 11.2 mm. The brightest 3.5 mm spot. Both sensors |
| **Heat test** | All six; one slice; a split pair. Measure the face, the plate's hottest point and the warm transistor. A lone slice's plate is calculated 2.1 °C per watt hotter than when all six are lit |
| **EEG test** | Pulses with 1, 3 and 6 slices lit, beside an electrode |
| **Parts list** | [tile-slices-parts.csv](tile-slices-parts.csv). LED counts, processor, latch, gates, switches, trips |
| **Module messages** | Set slices; read slices back; string voltages; slice fault; trip; run the slice test; twelve factory light readings. Registers `0x1E` to `0x3F` are free ([NP-FW-HEXTILE-001](../../../docs/np_fw_hextile_001.md) §5.2) |
| **Hub** | Slice list next to its socket mask. Refuse a mismatch. Drop the socket's 24 V to change slices. Count power by lit slices (`OI-FWHUB-09`) |
| **Signed protocol** | Slice list per socket, or a signed helmet map that gives it. Which one is open. A list must be checked against the helmet fitted |
| **Dose and session records** | Slice list, lit area |
| **1064 nm module** | It could use the same idea, but its LED voltages differ. Not checked |

## 8. Decisions needed

| Question | Who |
|---|---|
| Accept pairs with unequal near-infrared slices, or three equal slices of 120°? **I recommend pairs, with three slices as the fallback** | The principal |
| Light a slice if any of it faces brain, or only if half does? | The principal, with Clinical |
| Does a lone slice, at about 60 % of the full light, count as treatment? | Clinical |
| The questions in section 4 | Safety |
| Aperture for average and peak | Safety and Optics |

**Next step:** read the transistor's safe-area curve, then lay out one real pair and the light-board coupon.

## 9. Assumed values and gaps

**Judgement, no source. For the register of unjustified choices; I did not edit it.**

- Converter: 92 % efficient, 0.05 W fixed loss, 0.5 V spare. With 0.02 to 0.10 W the Cassano face at 30 °C is 42.4 to 43.7 °C, so the result stands.
- Densities, part heights, LED mass (42 mg) and 10 % solder. The mass is good to about ±40 %; the order of the options is safer.
- 60 % board fill, 0.25 mm between parts, half of the wiring room kept back.
- Three bosses, tongue place, pad order.
- Lower ring half lit; a straight brain edge; the half and "any" rules.

**Not done:** no datasheet opened, no real board layout, no circuit simulation, no loop stability, no timing for the trip, no noise figure, no stock or price check. The light model leaves out scattering inside the skin and reflections from the module wall.

**Sources, search extracts seen 2026-12-29:** [ATtiny427](https://onlinedocs.microchip.com/), [TLV9064](https://www.ti.com/lit/gpn/tlv9064), [SN74LV164A](https://www.ti.com/product/SN74LV164A), [CSD87502Q2](https://www.ti.com/product/CSD87502Q2), [DMP4065S](https://www.diodes.com/part/view/DMP4065S), [TMUX1208](https://www.ti.com/product/TMUX1208), [TPS92661-Q1](https://www.ti.com/product/TPS92661-Q1), [LMR43610](https://www.ti.com/product/LMR43610), [XGL4020](https://www.coilcraft.com/).

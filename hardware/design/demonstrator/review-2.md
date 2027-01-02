# EEG demonstrator: second independent design review

**Status:** Review of schematic draft B, 2026-12-27. A desk review by a second Claude session, not by an engineer. Not a controlled document.

**Scope:** The changed electronics, battery box, net plug and contact check of the [demonstrator](demonstrator.md), and whether the [first review](review.md) is really answered. The software is left out, except where safety leans on it.

**Verdict:** **Ready for a human engineer's check. Not ready for layout. Not ready to be worn.** Draft B is far safer than draft A, and the wiring is right. But 37.0 µA is not the true worst single fault, wrong battery cells break the limit, and one safety claim rests on a program that does not exist yet. A simpler design with fewer cells looks better.

## 1. Are the first findings closed?

**Method:** I read the five schematic files with my own program, not KiCad's export. 206 parts, 659 pins, no difference from the export. Pin tables of the LP2951, TL431 and OPA376 were read again in TI's sheets.

| First finding | In the schematic? | Remark |
|---|---|---|
| L1 fault current | Yes | 300 kΩ on all 11 electrodes, seen in the files. See §2 for what is left |
| L2 shorted regulator | Yes | LP2951, then LP2985. TL431 clamp. All three match TI's pin tables |
| L3 battery on a line | Yes | The reference has the same 300 kΩ as the sites |
| L4 mirrored connector | Yes | A 26-way ribbon header |
| L5 antenna | Yes, by the ribbon | Rests on the box build |
| L6 fuse rating | Yes | F0, F1 and F2 are drawn |
| L7 weak pull-downs | Yes | 10 kΩ |
| W1 bias loop | Yes | Own model: 33° at worst with the reference open, over 90° with fair contacts. Theirs says 37.7° |
| W2 monitor channels | Yes | Channel 3 lies across known resistors. See §5 |
| W3 USB path | **On paper only** | See B4 |
| W4 plug shape | **Partly** | The priced plug does not let go by itself. See B5 |
| M12 hidden short in the plug | **No** | It is a promise about firmware. See B3 |

## 2. Must fix before layout

| No. | Finding | Evidence | Proposed fix |
|---|---|---|---|
| B1 | **37.0 µA is not the true bound for one event.** It counts the battery and the converter's inner supply apart, never together. A pinched 26-way ribbon can put the battery on the 3.3 V side and break the chips | The logic of the first review's L1 and L2: 11.0 V plus 1.9 V is 12.9 V. Over 297 kΩ that is **43.4 µA**; the worst pattern gives 39.5. [safety.md](safety.md) §4.3 has the 39.5, but calls it two faults | State 43.4 µA as the bound for anything wrong in the box. It still passes |
| B2 | **Wrong cells break the limit.** Lithium-ion cells of AA size exist, at up to 4.2 V each. Six make 25.2 V | **84.8 µA** as a bound, 77.1 in the worst pattern, if that voltage reaches a line. It is over the kit's 12 V input limit, and Q1's gate sees about 17 V against 12. So a common mistake may itself break things | Fewer cells (§4), or a hardware cut-off just above 11 V. A label is not enough |
| B3 | **The one-resistor-shorted case counts as a single fault today.** A short nobody can see is part of the normal state. The next fault is then the first one counted | The battery on a line gives 48.3 µA, with a bound of 55.6. With 12.9 V: **56.7, bound 65.2**. The check that would find it is not written or tested | Four 100 kΩ in each chain (bound 43.4 µA with one shorted), or fewer cells (42.9). Then no program is needed for this |
| B4 | **"The net socket leaves with the lid" is true only if nothing flexible joins them.** With a ribbon, someone can lift the lid, leave it hanging, plug the net in and reach USB | The [drawing](figures/case-lid.svg) shows a rigid strip. J1 is an ordinary ribbon header, and the parts list has no mating part for it | Name the rigid mating part. Forbid a ribbon there. Let the lid also cut the battery |
| B5 | **The net plug does not let go by itself** | The priced S42MC7-P16MFG0-927S is push-pull. The same family has a break-away 16-way plug: **A52MC7-016MFG0-0000**, in distributor listings, about 11 weeks | Ask ODU to confirm that it fits G42MC7-P16LFG0-0071, and which keying |

## 3. Trying to break the fault table

**Method:** Own node sums in Python. Each electrode was tried high or low against every number of others. Body and electrodes count as zero ohms. Resistors are 1 % low. "Bound" is voltage over one chain. "Pattern" is the worst real arrangement.

**Limits:** Direct current, IEC 60601-1, types B and BF: 10 µA normal, 50 µA with one fault. **Not read in the standard,** as before.

| Case | One event? | Pattern, µA | Bound, µA | Against 50 µA |
|---|---|---|---|---|
| Converter fails, regulators healthy, 6.95 V | Yes | 21.3 | 23.4 | Under |
| One regulator shorted, chips broken, 7.30 V | Yes | 22.3 | 24.6 | Under |
| Battery on a line, 11.0 V | Yes | 33.7 | 37.0 | Under |
| **Pinched ribbon or wet board breaks the chips, 12.9 V** | **Yes** | **39.5** | **43.4** | **Under. The true worst single event with the right cells** |
| Both regulators short, clamp dead, any mix of box faults | No | 39.5 | 43.4 | Under |
| One plug resistor shorted unseen, then the battery on a line | **Yes, until the check is proven** | 48.3 | 55.6 | **At the limit** |
| The same, then 12.9 V | **Yes, until the check is proven** | 56.7 | 65.2 | **Over** |
| Six lithium-ion cells, then a line touched | Wrong cells are a use error. Touching is a fault | 77.1 | 84.8 | **Over** |
| One chain bridged by water or a crack, box healthy | Yes | About 0 | - | Under. **But the protection is gone** |
| The same, then the battery on a line | Two, or **one if the same water did both** | 358 | - | **Over** |
| All chains bridged, then the battery on a line | The same | 10,000 | - | **Far over** |
| Battery reversed | Yes | 0 | - | Q1 blocks it |

**What this shows:**

- **Faults inside the box cannot add up past 43.4 µA.** That is the strength of draft B. The hidden ones are a shorted second regulator, an open clamp and a bridged fuse. None matters for the wearer.
- **The plug is now the only thing that matters.** All 36 resistors sit in one lump of potting. One crack with salt water in it is one event for all of them.
- **The start check cannot see water that arrives later.** It runs before the session. The net gets wetter, or is wetted again, during it.
- **A pinched net lead** lies on the skin side. It joins electrodes to each other only.
- **The battery wall matters more than the table says.** It alone keeps "water in the plug" and "battery on a line" from being one spill.

**Proposed for the plug:** repeat the chain test between sessions with a high-ohm meter, net off and plug wet. Seal each lead where it enters the potting. Hang the leads so that drops run away from the plug. Soak and flex one sample plug, then cut it open. **Whether one potted block counts as reliable enough is a human decision.**

## 4. Is there a simpler design?

**Yes, probably: four alkaline AA cells and no bias loop.** The 11 V battery exists because the kit's VIN pin wants 7 to 12 V. Everything else needs 5 V or less.

| Choice | Highest voltage, with the inner supply | Bound, all right | Bound, one resistor shorted | Noise | Remarks |
|---|---|---|---|---|---|
| Draft B: six cells, 3 × 100 kΩ | 12.9 V | 43.4 | **65.2** | 1.03 µV | As drawn |
| Six cells, 4 × 100 kΩ | 12.9 V | 32.6 | 43.4 | About 1.2 µV | Smallest change: 12 more resistors, and a voltage cut-off for wrong cells |
| **Four alkaline cells, 3 × 100 kΩ** | **8.5 V** | **28.6** | **42.9** | 1.03 µV | **Recommended for study.** Passes with a hidden short and no program |
| Four alkaline cells, 2 × 100 kΩ | 8.5 V | 42.9 | **85.9** | 0.86 µV | Quieter, but back to one hidden short being fatal to the claim |
| Three cells and a boost converter | Unknown if it runs away | - | - | - | Adds switching noise and a new fault |
| Split supply, plus and minus 2.5 V | The same total | The same | The same | The same | No safer. More parts |

**What four cells would need:**

- One regulator set to about 4.85 V for the converters. They need at least 4.75 V. The LP2951 already on the board can be set to this.
- One 3.3 V regulator that also feeds the kit's 3.3 V pin instead of VIN. ST allows an outside supply. **The jumper settings must be checked on the bench.**
- The second regulator, the TL431 clamp and the 7.0 V stop could go. A broken chip would then be a repair, not a danger. That makes the claim simpler: **the resistors alone protect the wearer.**
- **Alkaline cells only.** The converters lose their supply near 1.25 V a cell. Nickel cells start there. Expect about half of the cells' charge to be used. The run time must be measured.
- Four lithium-ion cells would still give 16.8 V: 56.6 µA as a bound, 51.4 in the worst pattern. So a cut-off is still wanted, but it is easy at this level. Lithium **primary** AA cells, about 1.8 V each, give 46.5 µA with a hidden short, and pass.

## 5. Bias drive, noise and the contact check

**Remove the bias loop, not the bias electrode.**

- Own model at 60 Hz: the loop lowers the body's hum by **0.4 to 0.7 dB** if one input feeds it, and about 2 dB if two do. That is almost nothing.
- It costs a stability question and a rule to stop it when the reference is poor.
- **No new part is needed.** Set BIAS_SENSP and BIAS_SENSN to zero on both chips and leave the output on. It then holds the body at mid-supply through the same 300 kΩ. The body needs that direct path.
- The contact check still works: 5, 10, 50 and 100 kΩ read right in my model with the loop off, and slightly better than with it on.

**Is it still a usable amplifier? Yes, for the eyes-closed showing.**

| Question | Own figure | Meaning |
|---|---|---|
| Resistor noise, 0.5 to 100 Hz | 1.02 µV RMS | Agrees with their 1.03 |
| Resistor noise, 8 to 12 Hz | **0.20 µV RMS** | The eyes-closed rhythm is commonly several to tens of µV (general knowledge). So the noise does not hide it |
| Common signal turned into difference, 5 pF of mismatch | -65 dB at 10 kΩ, **-59 at 30 kΩ, -55 at 50 kΩ** | Misses the 60 dB goal with ordinary wet contacts |

- **Hum, not noise, is the weak side.** Their estimate is 27 to 109 µV at 20 to 50 kΩ. It is far inside the input range, so a 60 Hz filter can take it out. **Show the filter as on.** A raw trace may look poor.
- Do not call it a clinical-grade amplifier. It fits "shows the eyes-closed rhythm".

**The contact check: sound method, wrong words.**

- The return-path measurement is right. All test current goes home through 201 kΩ of known resistors, and the unknown current cancels. Body capacitance moved a 10 kΩ reading by about 0.1 kΩ in my simpler model; theirs says up to 1.5. Neither spoils it at 7.8 Hz.
- The largest error is the plug's resistors drifting apart with heat: 2.4 kΩ at 200 ppm per degree. Parts of 25 ppm would cut it to about 0.3.
- **"Good" only up to 5 kΩ is not practical.** Wet sponges often sit well above it. One maker's advice, seen in an extract, is to aim at 60 to 100 kΩ for salt-water sponge nets. A published comparison found no real change in any EEG band from under 10 to 40 kΩ. Most real contacts would read "fair" or "poor", and the wearer would press or wet the net for nothing.
- **The 10 kΩ figure belongs to clinical recording with older habits and gel.** It may be shown as a clinical mark. It should not decide "good" here.

**Proposed words, judgement to be confirmed on the resistor head:**

| Reading | Word | Also needed |
|---|---|---|
| Up to 40 kΩ | Good enough for this showing | 60 Hz hum on that channel under a set limit |
| 40 to 100 kΩ | Usable, expect hum | Shown beside the trace |
| Over 100 kΩ | Poor. Wet it again | - |
| No steady reading | Off | - |

- **Say "good enough for this showing", never plain "good".** Show the number too.
- Judge the reference and the bias first. A poor reference spoils every channel.
- Change the requirement in [demonstrator.md](demonstrator.md) openly. With this rule, 20 kΩ no longer reads "poor".

## 6. Parts, plug and potting

| Part | Finding |
|---|---|
| Circuit parts | Makers' numbers are real, going by the listings recorded in the parts list. I did not check stock again |
| ODU plug and socket | Real. Listings give IP64, and "2 MOPP" (two means of patient protection) for the break-away plug and a sister socket. **That says nothing about bare pins on an unplugged net.** ODU's drawing must show how deep they sit |
| Unplugged net on live metal | 300 kΩ passes 0.40 mA at 120 V for each pin. So the set-back pins matter |
| Net plug board, 40 × 40 mm | **It does not fit inside a size 2 plug.** It is a separate block behind it. The block's weight and leverage on a break-away plug are not studied |
| Potting | **No compound is named.** It needs a type, a proof that it sticks to the leads' jacket, a cure without bubbles and a soak test |
| RV1206FR-07100KL | Real. The working voltage of this size is not confirmed. Three share the mains case, so 200 V each would do |
| Missing from the parts list | Mating part for J1, 26-way cable and its kit end, battery and panel leads, screen can, potting |
| GRM32ER61A107ME20L, GRM3195C1H223JA01D | Life status is old in the parts list. Ask before ordering |

## 7. What a human must decide

1. The current limits, read in the standard, and which of them apply to a one-off kit.
2. Whether an unseen shorted resistor counts as normal state. I say yes, until the start check is written and proven.
3. Whether one potted block may be the only barrier, and what test proves it.
4. Six cells with four resistors, or four cells with three.
5. The words of the contact check, and dropping the 10 kΩ mark for this kit.
6. Whether the lid can be beaten by hand.

## 8. What I could not confirm

- IEC 60601-1 was not read. ODU's drawings and the sponge maker's page could not be opened here; their figures come from search extracts.
- The 1.9 V of inner supply is TI's figure for a sister part. Whether a broken converter can still make it from 11 V is not known. I counted it.
- The four-cell design is a sum on paper. No schematic or simulation of it exists.
- The hum estimates rest on assumed couplings. I did not rerun those.
- TI's pins 1 to 8 on the ADS1299-4 stay unclear. The wiring is safe either way.

## 9. Outside sources

- TI [LP2951](https://www.ti.com/lit/ds/symlink/lp2951.pdf), [TL431](https://www.ti.com/lit/ds/symlink/tl431.pdf) and [OPA376](https://www.ti.com/lit/ds/symlink/opa376.pdf), read here. ADS1299 (SBAS499C) and ST UM3301, read for the first review.
- [ODU break-away plug, distributor listing](https://www.digikey.com/en/products/detail/odu/A52MC7-016MFG0-0000/16282717), extract.
- [Sponge net advice, 60 to 100 kΩ](https://pressrelease.brainproducts.com/?p=4271), extract.
- [Scalp electrode impedance, infection risk, and EEG data quality](https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_70656870), extract. [Effects of electrode impedance on data quality](https://pmc.ncbi.nlm.nih.gov/articles/PMC2902592), extract: high impedance adds slow noise, more so in warm, damp rooms.
- [Lithium-ion cells of AA size](https://en.wikipedia.org/wiki/AA_battery), extract.
- [Single fault condition, part 2](https://intertek.com/blog/2011/04-25-single-fault-condition-iec-60601-1-part2), extract: a first fault must be found before a second protection fails, or be very unlikely.

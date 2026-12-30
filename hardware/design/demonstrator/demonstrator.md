# EEG demonstrator

**Status:** Working draft D, 2026-12-27, after three desk reviews ([first](review.md), [second](review-2.md), [third](review-3.md); [answers to the third](review-response-3.md)). Designed on paper and in simulation. **Nothing is built, and nobody may wear it before the safety review.** Not a controlled document.

**Scope:** The kit at the end of funding round 1 ([BUDGET.md](../../purchasing/BUDGET.md) §2, choice (a)). It reads brain signals and shows them live. It gives no light and no stimulation. It is not a helmet.

**Parts of this design:** [architecture.md](architecture.md), [safety.md](safety.md), [the board](eeg-board/board.md), [the net](net/net.md), [test-plan.md](test-plan.md), [engineer's brief](engineer-brief.md), [cost.md](cost.md), [software plan](software/software-plan.md).

## 1. Summary

EEG is electroencephalography: reading the brain's electrical signals from the scalp.

- **What it is:** a soft net with 11 wet electrodes, a small box on battery, and our app on a laptop.
- **What is ours:** the net, the amplifier board and the app. The processor board is bought.
- **How it sends:** Bluetooth only, encrypted. No cable to the laptop while it is worn.
- **What it shows:** nine live traces, whether each electrode touches, and every gap.
- **What holds it back from being worn:** an independent safety check, an electrical engineer's check, and a built and tested board.

![Block diagram](figures/block.svg)

## 2. What it must show

"Sourced" has an outside source. "Derived" is worked out from this design. "Judgement" is our choice, with no proof behind it.

| What | Pass figure | Kind | Reason |
|---|---|---|---|
| Noise, inputs joined | Less than 1 µV peak to peak at any one frequency, 0.5 to 100 Hz | Sourced: American Clinical Neurophysiology Society guideline, 2016. **Read in a search extract only; check the page** | More would be seen on the trace |
| Total noise, inputs joined | At most 1.8 µV RMS, 0.5 to 100 Hz | Derived: 1.43 µV calculated, of which 0.29 lies in 8 to 12 Hz. The spare quarter is judgement. **It was 0.6 in draft A and 1.3 in B.** The safety resistors make the noise, and safety wins | A higher figure means a fault in the board |
| Contact check | With known resistors, 30 kΩ reads "good enough for this showing", 70 kΩ "usable", 150 kΩ "poor", open reads "off". On all nine sites, the reference and the bias | **Judgement, for this showing only. Not a clinical limit** (§6). Draft B asked for 10 kΩ | A bad contact looks like a brain signal |
| Mains hum | A signal common to all inputs is cut by at least 55 dB at 60 Hz, with 10 kΩ in each lead. **The app's 60 Hz display filter is on, and the screen says so** | Derived: 59 to 85 dB calculated. **It was 60; the larger resistors cost that.** At 30 to 60 kΩ, 51 to 65 | Hum hides the signal. Without the filter a raw trace may look poor. Hum on a real head is recorded, not judged |
| Eyes closed | At Oz, 8 to 12 Hz power is at least twice that with eyes open, in 4 of 5 pairs of 20 s | Judgement. That it rises is well documented; the factor is ours | It shows that the signal comes from a brain. **Some people show little. No rise is not proof of a fault** |
| Lost data | One hour: every lost sample shown as a gap, none filled in. Under 1 % lost at 3 m | First part: [software plan](software/software-plan.md) §7.2. The 1 % is judgement | A hidden gap is a false trace |
| Battery | At least 4 hours | Judgement: a showing and its rehearsal. **No longer time is claimed until it is measured.** New cells for every showing | It must not stop on the day |

## 3. What carries over to the helmet

| Carries over | Does not |
|---|---|
| The converter circuit, once the chip is settled (`OI-EEGNET-29`) | The kit, its pins and its radio code |
| The way the contact check measures its own current | The AA battery and the case. **The missing bias drive:** the helmet needs one, so `OI-FWHUB-73` gets no answer here |
| The net's sizes, sites, plug order and electrode trials | The 600 kΩ in the net lead. The helmet puts 1 kΩ in each holder (`REQ-NET-17`) and needs its own fault analysis |
| Encrypted link, contact check, live screen, recording | Any safety result. The helmet also stimulates, so it starts again |

**It does not move the main processor work forward** (`OI-FWHUB-55`).

## 4. What it must never claim

- That it is a helmet, a prototype helmet or a product.
- That it is safe, certified, medical-grade or diagnostic.
- That it helps with any illness, mood, sleep or ability.
- That a trace says anything about the wearer.
- That it adapts by itself, or that any light or stimulation works.
- That a recorded or simulated trace is live.

The full list is in claims.md, kept outside the repository. The weaker wording wins.

## 5. The software's needs, checked

| Need | Met? | How |
|---|---|---|
| Two converters, one clock, one start line, separate selects | Yes | U1 makes the clock for U2. Nets `CLK`, `START`, `CS1_N`, `CS2_N` |
| One radio kit alone | Yes | NUCLEO-WBA55CG: Arm Cortex-M33, 1 MB flash, 128 KB memory |
| Room for the samples beside the radio code | **Yes, in the linked program. Not measured on a chip** | 48.5 KB of fixed memory of 128, sample queue included, and about 12 KB allowed for stacks. About 67 KB is left |
| Reads both converters at 500 a second | Yes, by the sum | 27 + 27 bytes at 2 MHz takes 0.22 ms of every 2 ms. The four-channel part should send 15 bytes, not 27; confirm on the bench |
| Pairing button and status light | Yes | J5 and J6 on the board, to the case. Kit pins A2 and A3 |
| Label with an 8-digit code | Yes | On the case, under a flap |
| Battery only. No USB data or power while worn | Yes | There is no USB opening. The net socket leaves with the lid, and the lid cuts the battery ([safety.md](safety.md) §3) |
| Bias drive on | **No longer there** | The body is held at mid-supply by two resistors. A program error cannot start a drive. **The software plan still asks for it** |
| Battery level | Yes | A quarter of the battery voltage, on A0 |
| Stop at 4.85 V as the converters read their own supply | **Required of the firmware** | Below TI's 4.75 V the trace can look normal and be wrong. Show "battery low" before it. [safety.md](safety.md) §6 |
| Early warning of faults | **Firmware should do it** | [safety.md](safety.md) §6. **The wearer's safety does not rest on it** |
| Bluetooth 5, long packets, messages of 182 bytes or more | The kit supports it | Test on the Mac first |
| Crystal clock | **Not met on the board** | The converter's own clock can be 0.5 % off. Time each data-ready pulse against the kit's crystal instead. That needs no part |
| Seven spare inputs | **No longer there** | The second chip has four channels: Oz, the reference, the test current and the bias electrode. None is spare |

**Settings that differ from the software plan or today's driver** (TI SBAS499C register map):

| Setting | U1 | U2 | Why |
|---|---|---|---|
| CONFIG1 | 0xF5 | 0xD5 | 500 a second. U1 gives out its clock. Each chip is read on its own |
| CONFIG3 | 0xE0 | 0xE0 | Bias amplifiers off |
| BIAS_SENSP, BIAS_SENSN | 0x00 | 0x00 | Same. If set by mistake, nothing happens: the pins go nowhere |
| Contact check, all | 6 nA at **7.8 Hz** (LOFF 0x01), one electrode at a time | Same. **Channel 3 measures that current** each time | See §6. At 31 Hz the body's own capacitance spoils the reading |
| Sites | Current into one site, read the same site | Same for Oz | 6 µV for each kΩ |
| Bias electrode | Current into any site | Read channel 4 | Same |
| Reference | Read any site | Current into channel 2, positive side | Reading channel 2 itself shows nothing |
| Gain | 24. Drop to 12 when a channel is off scale | Same | At 24 the range is ±187 mV. Show "off scale", not a flat line |
| Pins 1 to 8 | | Channels 5 to 8 do not exist. Do not write to them | |
| MISC1, SRB1 bit | 0 | 0 | **The reference is wired to each negative input. Do not switch SRB1 on** |
| Start order | First | Second | Start U1's clock, then send U2 a reset **command**. The reset pin is shared, and would stop the clock |

## 6. What the contact words mean

**These words are choices for this showing. They are not a clinical limit.** They must be proven on the resistor head.

| Reading | Word on the screen | Also needed |
|---|---|---|
| Up to 40 kΩ | **Good enough for this showing** | 60 Hz hum on that channel, before the filter, under a set limit. Set it on the resistor head |
| Over 40, up to 100 kΩ | **Usable, expect hum** | Shown beside the trace |
| Over 100 kΩ | **Poor. Wet it again** | |
| No steady reading | **Off** | |

- **Never plain "good".** Show the number too. 10 kΩ may be drawn as a mark named "clinical habit".
- **Judge the reference and the bias first.** A poor reference spoils every channel.

**Why 40 and 100:**

- Wet sponges on hair often sit well above 10 kΩ. One maker advises 60 to 100 kΩ for salt-water sponge nets.
- One published comparison found no real change in any EEG band from under 10 to 40 kΩ. Another found more slow noise with high contacts in warm, damp rooms.
- All three come from search extracts ([review-2.md](review-2.md) §9). Nobody here has read the papers.
- **Against it:** hum grows with the contact. The sum gives about 40 µV RMS at 10 kΩ, 75 at 20 and 175 at 50, before the filter, from assumed couplings. The filter must earn the word "usable".

**How the reading is made:** TI states the test current to ±20 %. Behind 600 kΩ that would hide any contact. So channel 3 of U2 measures the same current, as it goes home through 201 kΩ of known resistors. The contact comes from the ratio of the two readings, against a ratio stored at 0 Ω. The current itself drops out.

| Error on a 40 kΩ contact | Size | Rests on |
|---|---|---|
| Resistors drift apart with heat | 4.8 kΩ | 200 ppm for each degree, seen for the 5 % sister part; 20 degrees is judgement |
| Body's own capacitance, 50 pF to 1 nF | 1.3 kΩ at 7.8 Hz. **18 at 31 Hz** | `sim/contact.cir` |
| Stored zero | 1.2 kΩ | Judgement |
| Noise and brain signal at 7.8 Hz | 0.5 kΩ | Judgement |
| **All against us** | **±7.8 kΩ** | ±5.1 kΩ if combined as squares |

- **So a reading of 40 kΩ means 32 to 48, and 100 means 92 to 108.** That is fair for these words. It is too coarse for a 10 kΩ mark, so a reading near 10 proves nothing.
- **No sign of current on channel 3** means that the bias electrode is off. Then nothing is judged.

**What the software must change.** It was not edited here, as another session is building it:

| Where | Change |
|---|---|
| `common/npps-channel/src/eeg_contact.rs`, demonstrator limits | Two marks, 40 and 100 kΩ, in place of 10 and 100. The words above |
| Same file, measured lag instead of an assumed 45 degrees | **Done, in computer tests only.** The kit sends the lag measured against channel 3, and the app uses it with its error |
| Same, measured current | Take it from U2 channel 3 across 201 kΩ |
| Path resistance | 601 kΩ for sites and the reference, 500 kΩ for the bias, from the stored zero |
| Test frequency | 7.8 Hz (LOFF 0x01), so 64 samples a cycle, not 16 |
| Kit's message | It must say **which** electrode is driven. Ten steps of about 4 seconds. No brain signal is shown meanwhile |
| Hum limit | New: hum at 60 Hz on the raw channel, beside the word |
| Display | **Show 1 to 30 Hz** at start, as a 60 Hz filter alone leaves 120 and 180 Hz. 60 Hz filter on too. The label "1 to 30 Hz, 60 Hz filter on" is always in view. **No bar for 8 to 12 Hz:** it would be a measure of the wearer (`REQ-SIMFW-51`). The raw signal is what gets recorded |
| Driver and [software plan](software/software-plan.md) | No bias drive. Both chips as in §5 |

## 7. Decisions

**"Decided" means by the principal. All purchases are still on hold, so nothing here is released for ordering.**

| No. | Question | Recommendation |
|---|---|---|
| 1 | May this board use TI's ADS1299 before the maker's answer on its future? `OI-EEGNET-29` asks for that first | **Decided 2026-12-27: yes, for this board, six boards only.** `OI-EEGNET-29` stays open for the helmet |
| 2 | Leave the two main-processor kits out of round 1? | Recommended: yes. Saves about $370 now. **Not decided yet** |
| 3 | Buy a ready-made cap as well as making our own net? | **Decided 2026-12-27: yes,** about $1,000, bought only when the board is ready. It separates board faults from net faults. A public showing should use our net, or say plainly that the cap is bought |
| 4 | Accept about three times the noise of draft A, and more hum, as the price of safety? | Yes, for the eyes-closed showing. The rhythm is commonly several to tens of µV; the noise there is about 0.3. **It is not a clinical-grade amplifier. Do not call it one** |
| 5 | Use a second full ADS1299 in place of the four-channel part? | Only if TI does not answer on pins 1 to 8. About $41 more a board, $247 for six |
| 6 | Accept electrodes wet with salt water? | **Decided 2026-12-27: yes,** for the demonstrator. No dry electrode that passes through hair at 4 mm was found |
| 7 | Accept the contact words of §6 for this showing? | Yes, after the resistor head proves them |

## 8. Not known

- Whether the board works. Only its wiring and small parts of it are checked, by program and simulation.
- The kit's real current and free memory.
- How much hum and movement the net picks up. The sums assume the coupling.
- Whether the kit's antenna works well inside the case and beside a body.
- Whether the electrodes stay wet and in place for a whole showing.
- Whether the break-away plug fits its socket, how deep its pins sit, and whether a rare keying is sold.
- Whether the epoxy sticks to the leads and keeps salt water out. Only a soaked and cut sample can tell.
- Whether the kit runs well from its 3.3 V pin, and what its own regulator does meanwhile.
- Whether the current limits used are the right ones. They were not read in the standard.

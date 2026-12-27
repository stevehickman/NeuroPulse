# EEG demonstrator

**Status:** Working draft B, 2026-12-27, after an [independent desk review](review.md) ([answers](review-response.md)). Designed on paper and in simulation. **Nothing is built, and nobody may wear it before the safety review.** Not a controlled document.

**Scope:** The kit at the end of funding round 1 ([BUDGET.md](../../purchasing/BUDGET.md) §2, choice (a)). It reads brain signals and shows them live. It gives no light and no stimulation. It is not a helmet.

**Parts of this design:** [architecture.md](architecture.md), [safety.md](safety.md), [the board](eeg-board/board.md), [the net](net/net.md), [test-plan.md](test-plan.md), [cost.md](cost.md), [software plan](software/software-plan.md).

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
| Total noise, inputs joined | At most 1.3 µV RMS, 0.5 to 100 Hz | Derived: 1.03 µV calculated. The spare quarter is judgement. **It was 0.6.** The larger safety resistors doubled the noise, and safety wins | A higher figure means a fault in the board |
| Contact check | With known resistors, 5 kΩ reads good, 20 kΩ poor, open reads off, on all nine sites and the reference | The 10 kΩ limit is sourced (same guideline). The test values are judgement | A bad contact looks like a brain signal |
| Mains hum | A signal common to all inputs is cut by at least 60 dB at 60 Hz, with 10 kΩ in each lead | Derived: 65 to 89 dB calculated at 10 kΩ. **It can fail at 30 kΩ**, so contacts must be good | Hum hides the signal. Hum on a real head is recorded, not judged |
| Eyes closed | At Oz, 8 to 12 Hz power is at least twice that with eyes open, in 4 of 5 pairs of 20 s | Judgement. That it rises is well documented; the factor is ours | It shows that the signal comes from a brain. **Some people show little. No rise is not proof of a fault** |
| Lost data | One hour: every lost sample shown as a gap, none filled in. Under 1 % lost at 3 m | First part: [software plan](software/software-plan.md) §7.2. The 1 % is judgement | A hidden gap is a false trace |
| Battery | At least 4 hours | Judgement: a showing and its rehearsal. About 20 hours calculated, from an assumed kit current | It must not stop on the day |

## 3. What carries over to the helmet

| Carries over | Does not |
|---|---|
| The converter circuit, once the chip is settled (`OI-EEGNET-29`) | The kit, its pins and its radio code |
| The bias drive and its settings, which answer part of `OI-FWHUB-73` | The AA battery and the case |
| The net's sizes, sites, plug order and electrode trials | The 300 kΩ in the net plug. The helmet puts 1 kΩ in each holder (`REQ-NET-17`) and needs its own fault analysis |
| Encrypted link, contact check, live screen, recording | Any safety result. The helmet also stimulates, so it starts again |

**It does not move the main processor work forward** (`OI-FWHUB-55`).

## 4. What it must never claim

- That it is a helmet, a prototype helmet or a product.
- That it is safe, certified, medical-grade or diagnostic.
- That it helps with any illness, mood, sleep or ability.
- That a trace says anything about the wearer.
- That it adapts by itself, or that any light or stimulation works.
- That a recorded or simulated trace is live.

The full list is in [claims.md](../../funding/claims.md). The weaker wording wins.

## 5. The software's needs, checked

| Need | Met? | How |
|---|---|---|
| Two converters, one clock, one start line, separate selects | Yes | U1 makes the clock for U2. Nets `CLK`, `START`, `CS1_N`, `CS2_N` |
| One radio kit alone | Yes | NUCLEO-WBA55CG: Arm Cortex-M33, 1 MB flash, 128 KB memory |
| 27 KB free after the radio code | **Expected, not measured** | One published example uses about 82 KB, leaving about 46 KB before our own code. Encryption and program stack must come out of the 19 KB between |
| Reads both converters at 500 a second | Yes, by the sum | 27 + 27 bytes at 2 MHz takes 0.22 ms of every 2 ms. The four-channel part should send 15 bytes, not 27; confirm on the bench |
| Pairing button and status light | Yes | J5 and J6 on the board, to the case. Kit pins A2 and A3 |
| Label with an 8-digit code | Yes | On the case, under a flap |
| Battery only. No USB data or power while worn | Yes | There is no USB opening. The net socket leaves with the lid ([safety.md](safety.md) §3) |
| Bias drive on | Hardware yes. **Firmware must turn it on** | Settings below. `OI-FWHUB-73` |
| Battery level | Yes | A quarter of the battery voltage, on A0 |
| Safe start | **Firmware must do it** | [safety.md](safety.md) §5: refuse a reading below zero, stop the bias on a poor reference, watch `VPRE_SENSE` |
| Bluetooth 5, long packets, messages of 182 bytes or more | The kit supports it | Test on the Mac first |
| Crystal clock | **Not met on the board** | The converter's own clock can be 0.5 % off. Time each data-ready pulse against the kit's crystal instead. That needs no part |
| Seven spare inputs | **No longer there** | The second chip has four channels: Oz, the reference, the test current and the bias electrode. None is spare |

**Settings that differ from the software plan or today's driver** (TI SBAS499C register map):

| Setting | U1 | U2 | Why |
|---|---|---|---|
| CONFIG1 | 0xF5 | 0xD5 | 500 a second. U1 gives out its clock. Each chip is read on its own |
| CONFIG3 | 0xE0 | 0xEC | Bias amplifier on in U2 only, with the inside reference |
| BIAS_SENSP, BIAS_SENSN | 0x00 | 0x02 | Only channel 2 of U2, reference against its buffer, feeds the bias |
| Contact check, all | 6 nA at **7.8 Hz** (LOFF 0x01), one electrode at a time | Same. **Channel 3 measures that current** each time | See §6. At 31 Hz the body's own capacitance spoils the reading |
| Sites | Current into one site, read the same site | Same for Oz | 6 µV for each kΩ |
| Bias electrode | Current into any site | Read channel 4 | Same |
| Reference | Read any site | Current into channel 2, positive side | Reading channel 2 itself shows nothing |
| Gain | 24. Drop to 12 when a channel is off scale | Same | At 24 the range is ±187 mV. Show "off scale", not a flat line |
| Pins 1 to 8 | | Channels 5 to 8 do not exist. Do not write to them | |
| MISC1, SRB1 bit | 0 | 0 | **The reference is wired to each negative input. Do not switch SRB1 on** |
| Start order | First | Second | Start U1's clock, then send U2 a reset **command**. The reset pin is shared, and would stop the clock |

## 6. Can a contact honestly read "good"?

**Yes, but only with the current measured in the same moment.** TI states the test current to ±20 %. Behind 300 kΩ that is ±62 kΩ, so nothing could read "good". A value measured once for each kit is not enough either: every 1 % that the current drifts later adds 3 kΩ, and TI gives no drift figure.

**The way out needs no new part.** All test current goes home through the bias line's own resistors, 201 kΩ in all. Channel 3 of U2 reads the voltage across them. The contact is worked out from the ratio of the two readings, against a ratio stored on the bench at 0 Ω. The current itself drops out.

| Error on a 10 kΩ contact | Size | Rests on |
|---|---|---|
| Plug resistors drift apart with heat | 2.4 kΩ | 200 ppm for each degree, seen for the 5 % sister part; 20 degrees is judgement |
| Body's own capacitance, 50 pF to 1 nF | 1.5 kΩ at 7.8 Hz. **16.6 at 31 Hz** | `sim/contact.cir` |
| Stored zero | 0.6 kΩ | Judgement |
| Noise and brain signal at 7.8 Hz | 0.5 kΩ | Judgement |
| **All against us** | **±5.0 kΩ** | 2.9 kΩ if combined as squares |

- **"Good" may be shown up to a reading of 5 kΩ.** From 5 to 15 kΩ the honest word is "fair, not sure". The 10 kΩ limit itself does not move.
- **If the electrode may lag by 45 degrees,** as our signal code assumes, that falls to 2 kΩ. The lag can be measured against channel 3, because both share one clock. The app should do that.
- **The kit must send which electrode is being driven,** not only that a check is running. Ten steps of about 4 seconds each. The brain signal is not shown meanwhile.
- **The signal code assumes 31.25 Hz** and 16 samples a cycle. It needs 64. Its "measured current" input takes channel 3, with 201 kΩ.
- **No sign of current on channel 3** means that the bias electrode is off. Then nothing is judged.
- **Not proven until the bench test** with 5.0, 10.0 and 20.0 kΩ resistors, cold and warm.

## 7. Decisions for you

| No. | Question | Recommendation |
|---|---|---|
| 1 | May this board use TI's ADS1299 before the maker's answer on its future? `OI-EEGNET-29` asks for that first | Yes, for six boards. It commits the helmet to nothing |
| 2 | Leave the two main-processor kits out of round 1? | Yes. Saves about $370 now |
| 3 | Buy a ready-made cap as well as making our own net? | Yes, about $1,000. It separates board faults from net faults. A public showing should use our net, or say plainly that the cap is bought |
| 4 | Accept about twice the noise as the price of safety? | Yes. The traces and the eyes-closed rhythm are tens of µV. The noise is about 1 |
| 5 | Use a second full ADS1299 in place of the four-channel part? | Only if TI does not answer on pins 1 to 8. About $41 more a board, $247 for six |
| 6 | Accept electrodes wet with salt water? | Yes, for the demonstrator. No dry electrode that passes through hair at 4 mm was found |

## 8. Not known

- Whether the board works. Only its wiring and small parts of it are checked, by program and simulation.
- The kit's real current and free memory.
- How much hum and movement the net picks up. The sums assume the coupling.
- Whether the kit's antenna works well inside the case and beside a body.
- Whether the electrodes stay wet and in place for a whole showing.
- Whether ODU sells the plug in a break-away form with a keying that fits nothing else.
- Whether the current limits used are the right ones. They were not read in the standard.

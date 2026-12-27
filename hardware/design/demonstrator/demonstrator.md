# EEG demonstrator

**Status:** Working draft, 2026-12-27. Designed on paper and in simulation. **Nothing is built, and nobody may wear it before the safety review.** Not a controlled document.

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
| Total noise, inputs joined | At most 0.6 µV RMS, 0.5 to 100 Hz | Derived: 0.47 µV calculated. The spare quarter is judgement | A higher figure means a fault in the board |
| Contact check | With known resistors, 5 kΩ reads good, 20 kΩ poor, open reads off, on all nine sites and the reference | The 10 kΩ limit is sourced (same guideline). The test values are judgement | A bad contact looks like a brain signal |
| Mains hum | A signal common to all inputs is cut by at least 60 dB at 60 Hz, with 10 kΩ in each lead | Derived: 75 dB calculated at 10 kΩ. The allowance for part spread is judgement | Hum hides the signal. Hum on a real head is recorded, not judged |
| Eyes closed | At Oz, 8 to 12 Hz power is at least twice that with eyes open, in 4 of 5 pairs of 20 s | Judgement. That it rises is well documented; the factor is ours | It shows that the signal comes from a brain. **Some people show little. No rise is not proof of a fault** |
| Lost data | One hour: every lost sample shown as a gap, none filled in. Under 1 % lost at 3 m | First part: [software plan](software/software-plan.md) §7.2. The 1 % is judgement | A hidden gap is a false trace |
| Battery | At least 4 hours | Judgement: a showing and its rehearsal. About 20 hours calculated, from an assumed kit current | It must not stop on the day |

## 3. What carries over to the helmet

| Carries over | Does not |
|---|---|
| The converter circuit, once the chip is settled (`OI-EEGNET-29`) | The kit, its pins and its radio code |
| The bias drive and its settings, which answer part of `OI-FWHUB-73` | The AA battery and the case |
| The net's sizes, sites, plug order and electrode trials | The 100 kΩ resistors on the board. The helmet puts 1 kΩ in each holder (`REQ-NET-17`) and needs its own fault analysis |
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
| Battery only. No USB data or power while worn | Yes | A sliding plate opens the net socket or the USB port, never both ([safety.md](safety.md) §3) |
| Bias drive on | Hardware yes. **Firmware must turn it on** | Settings below. `OI-FWHUB-73` |
| Battery level | Yes | A quarter of the battery voltage, on A0 |
| Bluetooth 5, long packets, messages of 182 bytes or more | The kit supports it | Test on the Mac first |
| Crystal clock | **Not met on the board** | The converter's own clock can be 0.5 % off. Time each data-ready pulse against the kit's crystal instead. That needs no part |
| Seven spare inputs | **No longer there** | The second chip has four channels: Oz, two monitors and a noise check. None is spare |

**Settings that differ from the software plan or today's driver** (TI SBAS499C register map):

| Setting | U1 | U2 | Why |
|---|---|---|---|
| CONFIG1 | 0xF5 | 0xD5 | 500 a second. U1 gives out its clock. Each chip is read on its own |
| CONFIG3 | 0xE0 | 0xEC | Bias amplifier on in U2 only, with the inside reference |
| BIAS_SENSP, BIAS_SENSN | 0x00 | 0x08 | Only channel 4 of U2 feeds the bias |
| MISC1, SRB1 bit | 0 | 0 | **The reference is wired to each negative input. Do not switch SRB1 on** |
| Start order | First | Second | Start U1's clock, then send U2 a reset **command**. The reset pin is shared, and would stop the clock |

## 6. Decisions for you

| No. | Question | Recommendation |
|---|---|---|
| 1 | May this board use TI's ADS1299 before the maker's answer on its future? `OI-EEGNET-29` asks for that first | Yes, for six boards. It commits the helmet to nothing |
| 2 | Leave the two main-processor kits out of round 1? | Yes. Saves about $370 now |
| 3 | Buy a ready-made cap as well as making our own net? | Yes, about $1,000. It separates board faults from net faults. A public showing should use our net, or say plainly that the cap is bought |
| 4 | Accept electrodes wet with salt water? | Yes, for the demonstrator. No dry electrode that passes through hair at 4 mm was found |

## 7. Not known

- Whether the board works. Only its wiring and small parts of it are checked, by program and simulation.
- The kit's real current and free memory.
- How much hum and movement the net picks up. The sums assume the coupling.
- Whether the kit's antenna works well under our board and beside a body.
- Whether the electrodes stay wet and in place for a whole showing.

# EEG demonstrator: test plan

**Status:** Working draft D, 2026-12-27. Nothing has been run. Not a controlled document.

**Scope:** From a bare board to the first wear of the [demonstrator](demonstrator.md). Pass figures come from its §2. Row numbers are from [bench-matrix.csv](../test/bench-matrix.csv).

## 1. Order

**Stop at any failure. Steps 1 to 8 have no person connected.**

| Step | Do | Pass | Gear | Matrix row |
|---|---|---|---|---|
| 1 | Look at the board. Measure supply to ground. Buzz out the ribbon, all 26 ways, to the kit's named pins. **Measure all 69 resistors of a net before potting, and each chain after** | No short; each way right; 100 kΩ each; 600 kΩ from site lead to pin; 700 kΩ from bias lead to pins 9 and 15; all within 1 % | Magnifier, meter | Demonstrator only |
| 1b | **Potting sample: one bead, and one whole block piece with its hose and plug rear.** Soak in salt water for 24 hours, but keep the plug's front dry. Bend each lead entry and the cable at the plug 100 times, soak again. Measure from lead to lead, and from lead to water. Then cut both open (the figures are judgement) | Chains unchanged within 1 %. Over 100 MΩ to the water. No water, gap or bubble at a jacket | High-ohm meter, small saw | Demonstrator only |
| 2 | Power our board alone, lid board in, limit 50 mA. Raise it slowly from 4 to 8.5 V, at room heat and at about 45 °C. Take the lid board off. Lower it to 4.6 V with a known test signal and write down where its size moves. **Then, on a spare board, behind a fence:** 12 and 16.8 V from a source that gives 10 A, through F0 | 4.9 to 5.1 V on TP1 and 3.2 to 3.4 V on TP8 from 5.4 to 7.3 V. **Still on at 7.32 V.** Off between 7.4 and 7.9 V. Off without the lid board. F0 opens and nothing burns | Bench supply, meter | Demonstrator only |
| 3 | Join the kit, its jumper JP1 off, fed at its 3V3 pin. Run on cells. Feel the kit's own regulator | Boots; 3.3 V on TP2; nothing warm; total current written down. With no program: TP6 still, START, RESET and PWDN under 0.3 V | Meter | Demonstrator only |
| 4 | Read each converter's identity, set registers, check the clock on U2 | Right identities; 2.048 MHz | Oscilloscope or logic analyser | C6 |
| 5 | Inside test signal on every channel | Right size and beat; both chips in step | App or log | B15, C6 |
| 6 | Resistor head at 0 Ω: all electrode leads joined, through real beads and a block. Record 10 minutes, cells only, case closed. Then tap the case | Both noise figures of §2. Tap marks written down; if large, change the 100 µF part to tantalum | Resistor head | B15 |
| 7 | **First store the net's zeros on the resistor head: the kit refuses electrodes without them.** Then the resistor head (§2 below). **Store the zeros and do the re-check after a fault on the same resistor head,** or the re-check can fail with a good net | Contact words right for sites, reference **and** bias; common signal cut by 55 dB; hum filter label in view; start refused with one resistor bridged, and still refused after a restart and from a second app | Phantom, signal generator | B15, C7 |
| 8 | One-hour radio run with counted test data. Walk away, come back. Then a full battery run, on alkaline cells, down to the stop | Every gap shown; at least 4 hours; "battery low" first, then a clean stop with TP1 at 4.75 V or more by a meter; contact zero steady | Laptop, logic analyser | Demonstrator only |
| 9 | Net alone, on the dummy head: leakage dry and wet, **each pair of neighbours**, over one hour. Pull the plug and the chin buckle with a scale | Leads whole; leakage passes; contacts still good at one hour; plug and buckle let go at 10 to 20 N (judgement) | Meter, high-ohm meter | C1, C2 |
| 10 | **Independent human safety review** ([safety.md](safety.md) §6) | **Signed** | The reviewer's own | None. It gates step 11 |
| 10b | **Outside review of our encryption** (`OI-SIMFW-84`; the principal, 2026-12-28): the link, the keys in the kit and the app's side | **Signed.** Until then the kit sends test signals only | The reviewer's own | None. It gates step 11 |
| 11 | First wear: the principal, bought cap, second person present, 10 minutes | Contacts good; blinks and jaw seen; skin looked at after 10 minutes; stop on any discomfort | Cap, salt water, towel | Demonstrator only |
| 12 | Eyes open and closed, five pairs of 20 s | §2. A miss is recorded, not hidden | App | Demonstrator only |
| 13 | Repeat 11 and 12 with our own net | Same | Our net | C7 |
| 14 | **Rehearsal in the actual room,** with everything that will be switched on there. **The wearer is one whose eyes-closed rise was seen in step 12.** Seated still, tail clipped on both sides of its loop, away from chargers and lamps. Show 1 to 30 Hz, and a no bar for 8 to 12 Hz: it would be a measure of the wearer. New cells | The demonstrator's eyes-closed figure in 4 of 5 pairs. Hum and movement written down. Swing the tail once on purpose, to know its look. Keep a recording, always labelled as recorded | App, clips, spare net | Demonstrator only |

- **C1's limit does not apply:** it asks for 1 kΩ in each holder. This net has none.
- **B14 and H7** test the whole helmet. This kit cannot meet or fail them.

## 2. The resistor head

- One small board in a closed metal tin, on the end of **a real plug with its own beads and block**. It stands where the head would.
- Eleven 10 kΩ resistors from the leads to one common point, the "body".
- Each can be switched to 0, 30, 70, 150 kΩ or open.
- The tin is joined to the box's ground. For the hum test, feed 10 mV at 60 Hz between the common point and ground, through 100 kΩ.
- Cost: inside budget line B543.

**Set the contact check to zero first.** The converter's check current is only good to ±20 %, and it passes through our own 600 kΩ. That is ±120 kΩ. So the current is measured each time on channel 3 of U2 ([demonstrator.md](demonstrator.md) §6). Always 7.8 Hz, one electrode at a time:

1. Measure every site with 0 Ω in the resistor head.
2. Store the reading divided by channel 3's. It stands for the 600 kΩ measured in step 1.
3. Work out each contact from the change in that ratio. **Prove it:** 20, 40 and 100 kΩ resistors of 0.1 %, with beads and block at 15 and at 35 °C, and 1 nF from the common point to the box's ground. Pass: within ±8 kΩ. Do this once for each pair of board and net.
4. A reading 60 kΩ or more **below** the stored zero means a shorted resistor. The program must refuse to start. The 60 is judgement; a short shows as 100. **Safety does not rest on this step** ([safety.md](safety.md) §4).

**Between sessions, net off:** wipe the whole length with salt water, from the electrodes over beads, tail, block and hose to the plug. Do it once with the plug in the lid board and the lid off the box. Measure each chain with a high-ohm meter, and each lead and each box-side line against the wet outside. Pass: chain within 1 % of step 1, over 100 MΩ to the outside (judgement).

## 3. Traps

| Trap | Avoid by |
|---|---|
| An earthed oscilloscope makes the hum look worse, or better | Take noise figures on cells, with nothing attached |
| The generator is joined to the mains | Use it on the resistor head only, never near a wearer |
| A hum filter hides a fault | Judge steps 6 and 7 on unfiltered data |
| Resistors look better than skin | Do not quote phantom results as results on a person |
| Test data taken for real | Label it, as [software-plan.md](software/software-plan.md) §6 says |

## 4. Gear

| Gear | Have in the budget? |
|---|---|
| Oscilloscope, signal generator, logic analyser, soldering station | Yes: B403, B525, B527, B406 |
| Bench supply with a current limit, two meters | Yes: B304, bought in step 1D |
| High-ohm meter | Not among stage 2 lines. The reviewer brings one |
| Resistor head, dummy net, dummy head | Yes: B543 |

**The first noise reading should be done with the EEG specialist present or on a call.** A clean-looking trace can still be wrong.

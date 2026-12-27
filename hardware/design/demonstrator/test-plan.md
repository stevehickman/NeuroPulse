# EEG demonstrator: test plan

**Status:** Working draft, 2026-12-27. Nothing has been run. Not a controlled document.

**Scope:** From a bare board to the first wear of the [demonstrator](demonstrator.md). Pass figures come from its §2. Row numbers are from [bench-matrix.csv](../test/bench-matrix.csv).

## 1. Order

**Stop at any failure. Steps 1 to 8 have no person connected.**

| Step | Do | Pass | Gear | Matrix row |
|---|---|---|---|---|
| 1 | Look at the board. Measure all skin-path resistors, then supply to ground | Resistors within 1 % of plan; no short | Magnifier, meter | Demonstrator only |
| 2 | Power our board alone at 7.5 V, limit 50 mA. Feed 3.3 V to the kit's pin | 4.9 to 5.1 V on TP1; under 20 mA | Bench supply, meter | Demonstrator only |
| 3 | Fit the kit, jumper JP1 on VIN. Run on cells | Boots; 3.3 V on TP2; total current written down | Meter | Demonstrator only |
| 4 | Read each converter's identity, set registers, check the clock on U2 | Right identities; 2.048 MHz | Oscilloscope or logic analyser | C6 |
| 5 | Inside test signal on every channel | Right size and beat; both chips in step | App or log | B15, C6 |
| 6 | Shorted plug: all electrode lines joined. Record 10 minutes, cells only, case closed | Both noise figures of §2 | Shorting plug | B15 |
| 7 | Resistor head (§2 below) | Contact words right; common signal cut by 60 dB; no sign of ringing on the bias line | Phantom, signal generator | B15, C7 |
| 8 | One-hour radio run with counted test data. Walk away, come back. Then a full battery run | Every gap shown; 4 hours | Laptop, logic analyser | Demonstrator only |
| 9 | Net alone, on the dummy head | Leads whole; leakage passes, dry and wet | Meter, high-ohm meter | C1, C2 |
| 10 | **Independent safety review** ([safety.md](safety.md) §5) | **Signed** | The reviewer's own | None. It gates step 11 |
| 11 | First wear: the principal, bought cap, second person present, 10 minutes | Contacts good; blinks and jaw seen; stop on any discomfort | Cap, salt water, towel | Demonstrator only |
| 12 | Eyes open and closed, five pairs of 20 s | §2. A miss is recorded, not hidden | App | Demonstrator only |
| 13 | Repeat 11 and 12 with our own net | Same | Our net | C7 |

- **C1's limit does not apply:** it asks for 1 kΩ in each holder. This net has none.
- **B14 and H7** test the whole helmet. This kit cannot meet or fail them.

## 2. The resistor head

- One small board with a socket for the net plug, in a closed metal tin.
- Eleven 10 kΩ resistors from the lines to one common point, the "body".
- Each can be switched to 0, 5, 20, 50 kΩ or open.
- The tin is joined to the box's ground. For the hum test, feed 10 mV at 60 Hz between the common point and ground, through 100 kΩ.
- Cost: inside budget line B543.

**Set the contact check to zero first.** The converter's check current is only good to ±20 %, and it passes through our own 100 kΩ. That alone could hide a 10 kΩ electrode. So:

1. Measure every site with 0 Ω in the resistor head.
2. Store that reading. It stands for 99.8 kΩ, which is known to 0.1 %.
3. Work out each contact from the change. Do this once for each board.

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

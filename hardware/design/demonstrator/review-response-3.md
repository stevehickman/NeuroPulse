# Answers to the third design check

**Status:** 2026-12-27. Answers to [review-3.md](review-3.md), draft D of the design. Checked by program and simulation only. Not a controlled document.

**Scope:** Every point: fixed, or open, and the evidence. "Fixed" means fixed on paper. **Nothing is built. Nobody wears it before an independent human review.**

## 1. Must fix

| No. | Checked? | Outcome | Evidence |
|---|---|---|---|
| C1, the cut-off | **Right.** With TI's curve, draft C opens at 5.7 V, and at 4.9 V for the sheet's worst part | **Fixed.** R62 is 560 Ω, R63 2.2 kΩ. The review's 750 Ω holds up to the sheet's worst part at 60 °C, but fails at 2.2 times the curve. 560 Ω holds there too. R11 and R36 are now 0.1 % parts, which leaves 0.11 V above the freshest cells allowed | `sim/cut-off.cir`: three sets, four leaks, three temperatures, two references. Checker rule C1, two planted faults. Bench: test-plan step 2 |
| C2, the plug cable | **Right.** 61 to 161 µA once it is worn, wet, and a box fault follows. 4.4 µA with a healthy box | **Fixed on paper.** Block, cable and plug rear are one piece under one hose, sealed at both ends. A stretch without resistors cannot be avoided, and it is stated | [net.md](net/net.md) §3, [the figure](figures/chain.svg), `sim/faults.py`. Now in the soak, bend and wipe tests. **Worn and wet stays a remaining risk** |

**Fresh cells used:** 1.83 V for a lithium primary cell, 7.32 V for four. The maker's handbook says about 1.8 V (search extract). Alkaline cells are lower.

## 2. The rest

| Point | Outcome |
|---|---|
| 56.6 µA with lithium-ion cells, a flood and raw cells on a line | **Right. Our text was wrong,** as the cut-off need not be dead. Corrected in [safety.md](safety.md) §4.3 |
| Can such cells be refused? | **Mostly.** A clamp (D6) now makes them blow F0 at the holder. After F0 it is 40.1 µA. The cell contacts themselves cannot be guarded: **56.6 µA there, for the human reviewer.** Checker rule C3, one planted fault |
| Run time | **Four hours needed, none longer claimed.** The 16 hours is gone |
| Supply simulation not cautious | **Fixed.** It now uses TI's highest dropout. The stop comes at 1.26 to 1.28 V a cell |
| Stop at 4.8 V | **Required now,** with "battery low" before it. A firmware need |
| Film of water along the outside | **Rule and test added:** soaked bundle, stop. Whole length wiped and measured |
| One bad batch of epoxy | **Added:** a test piece from each batch |
| Movement of the tail | **Added:** clipped on both sides of its loop |
| Showing | **Added:** rehearsal in the room, a wearer whose rise is known, 1 to 30 Hz, power bar. Test-plan step 14 |

## 3. Still open

- Everything in §7 of the review: bench, ODU and the human safety reviewer.
- D6 and F0 as a pair are a sum, not a test.
- D5's leak was read by eye from a typical curve.
- The list for the engineer is in [engineer-brief.md](engineer-brief.md).

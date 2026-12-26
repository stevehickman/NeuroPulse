# I: independent check before spending on stages 1 to 3

**Written:** 2026-12-26, 20:35 to 20:50 UTC

**Checks:** The weight test, the LED bench test, the three-socket test piece and the stack in [structure.md](../structure/structure.md), against [BUDGET.md](../../purchasing/BUDGET.md) and [shopping-list.csv](../../purchasing/shopping-list.csv).

**Read as they stood:** Branch `main-bx8b7l` at commit `9d935e47`. Another session was changing `checks/thermal/` and `checks/heat-options/` meanwhile. Those changes were not checked.

**Status:** Working note, not a controlled document. A paper check by a session that did not write the design. Nothing was built or measured. It decides nothing and closes no open item.

## 1. Verdict

| Stage | Likely cost | Verdict | What must change first |
|---|---|---|---|
| 1. Weight test | $210 | **Ready after a named fix** | Cut the notch in the file, not by hand (W1). Write the stopping rule and the fit padding (W2, W3) |
| 2. LED lab result | $3,430 | **Not ready** | Settle the pass limit (L1), the number of parts (L2) and the gate (L3). Draw the coupon |
| 3. Three-socket test piece | $5,710 | **Not ready** | Correct the order (T1). Change what the contact test may decide (T2) and the fallback rule (T3) |

The free enquiries for stages 2 and 3 can go out now, with the changes in L2 and T2.

## 2. Findings, by money or safety at risk

| Rank | ID | Finding | At risk |
|---|---|---|---|
| 1 | L1 | The 55 % limit leaves out light lost in the tile's window. With 8 % lost it is about 60 %, above a typical LED | The "no fan" decision, and stages 5 and 6 |
| 2 | L2 | The lab is asked for 12 coupons across five LED types. The plan's rule needs 10 of one type | $2,500 lab fee |
| 3 | L3 | "Under 47 %" can hardly happen with real parts, so the gate cannot stop the spending | $3,430 |
| 4 | T1 | The order list does not match the test piece. Parts are missing | $5,710, or a second order |
| 5 | T2 | A printed part cannot prove, or disprove, the contact travel | A wrong decision on the contacts |
| 6 | T3 | Two bowls do not cure a heat path that fails | A redesign to a heavier helmet for nothing |
| 7 | W2 | 2.8 kg on volunteers, with no stopping rule written | Neck strain |
| 8 | W1 | "57 mm high" is measured from the ear canal, not from the edge | A spoiled shell, $100 to $200 |

## 3. Stage 1: weight test

I read the STL with my own reader and cast my own rays.

| Check | My result | Verdict |
|---|---|---|
| Closed | 34,560 triangles, every edge shared by two, facing outward | Good |
| Units | Millimetres; 222.0 × 176.0 × 150.5 outside | Good |
| Inside | 216.0 × 170.0, crown at 146.0. The outline fits exponent 2.4 within 0.0002 | **The accepted shape** |
| Wall | 3.00, everywhere sampled | Good |
| Volume | 228 cm³: 290 g in PETG, 231 g in nylon | As listed |
| Ear notch | **None.** The side edge is at 30 mm | Must be cut |

- **W1. The notch.** [weight.ts](../checks/weight/weight.ts) puts the top of the notch 57 mm above the shell's **ear canal level**. The edge is already at 30, so the cut is only **27 mm deep**. It is 40 wide at the top and 64 at the edge, from 45 mm behind the shell's centre to 19 ahead. The weight report says only "57 mm high" and asks for a paper template, but none exists. Someone who cuts 57 from the edge ruins the shell.
  **Fix:** cut it in the file before printing. Hand cutting 3 mm plastic is realistic, but layers can split at the corners.
- **W2. No stopping rule.** The plan says to agree one first. None is written. The top step, 2.8 kg, is 40 % over the report's own ceiling, and the report found no published limit. **Proposed, on judgement:**
  - Leave out people with neck, back or balance trouble, recent head injury or pregnancy.
  - Seated, with a helper within reach. Go up in weight, one step a visit or with a rest as long as the trial.
  - Stop at once for pain, tingling, numbness, dizziness, headache, or a neck rating of 5 in 10. The wearer may stop at any time without a reason.
  - Do not go to the next step after any stop. Use 2.8 kg only with a stand taking the excess, or leave it out.
- **W3. The materials do not hold the shell on a head.** The dial, bridge and side pads are not in the list. The average gap is only 7.9 mm, so the 20 mm foam cannot be the padding. Add foam of 3, 5 and 8 mm. Without a set seating height, the ear result means nothing.
- **W4. The ballast barely fits.** The shell needs 1.42, 1.72, 2.02 and 2.52 kg added. That is about 200, 240, 285 and 355 quarter-ounce pieces. The outside is 796 cm². At about 2.4 cm² each (assumed), the last step covers all of it, so the pieces must be stacked. Cover them with tape or a net so that none can fall in a face.
- **W5. Balance.** The bare shell's centre is 10 mm behind and 86 up. To reach 13 behind and 75 up, the ballast's own centre must be **13 to 14 mm behind and 73 up**, at every step. Check it by hanging the shell from two points.
- **W6. No pass figure.** "Most people cannot wear 2 kg" is not a number. Set the number of people and the pass share before starting.
- **W7. Printing.** It needs a bed of more than 222 mm. Upright, it rests on the back of its uneven edge, and 191 cm² of the inside faces down at more than 45°. Expect supports inside, and ask the shop to price them.
- **Not in this shell:** the tile rims stand 1.0 mm into the space, so real tiles leave about 214 × 168 × 145. A person who just fits here may not fit the helmet ([radial-stack.md](../interfaces/radial-stack.md) §6).

## 4. Stage 2: LED test

### Efficiency, from the datasheet by my own reading

I took the curves from the images in PDS-003127 Rev 05. My points at 120 to 250 mA run 1 % above a straight line through 350 mA. The author's 100 mA point does the same.

| Near-infrared LED | 350 mA, 25 °C | 350 mA, 60 °C | 100 mA, 60 °C | 100 mA, 80 °C |
|---|---|---|---|---|
| Typical: 625 mW, 3.0 V | 59.5 % | 56.8 % | **58.8 %** | 56.7 % |
| Least light, typical volts: 565 mW, 3.0 V | 53.8 % | 51.3 % | **53.2 %** | 51.2 % |
| Least light less 6 %, typical volts | 50.6 % | 48.3 % | 50.0 % | 48.2 % |
| Least light less 6 %, most volts: 531 mW, 3.2 V | 47.4 % | 45.2 % | **46.7 %** | 45.0 % |

- The authors' 59 and 45 % are right, but **they are not at the same temperature**: 59 is at 60 °C, 45 at 80 °C. At 60 °C, where the limits apply, the worst is 47 %.
- One dot of the chart is 3.8 % of the light scale. Read the 100 mA point as ±1 to 2 points.
- **A part at the least light sold, with typical volts, misses 55 %.** So the pass depends on which lot arrives.

### Findings

- **L1. Window loss is left out.** `tile.ts` says so in its heading. The dose is counted at the tile's face, so lost light must be made up and mostly becomes heat. Two plain plastic surfaces usually lose 8 to 10 % (general figure). Some may be recovered by a white board.

| Least near-infrared efficiency at 30 °C | As written | 5 % lost | 8 % lost | 10 % lost |
|---|---|---|---|---|
| Cassano | 52 % | 55 % | 57 % | 58 % |
| Woźniak-Mitał | 55 % | 58 % | **60 %** | 61 % |
| Maiello | 46 % | 48 % | 50 % | 51 % |
| Naeser | 47 % | 50 % | 51 % | 52 % |

  I worked back from the stated limits and allowed heat, with 81 % of the feed reaching the LEDs. **Fix:** measure the loss of a 0.5 mm window sample on the same visit, and reset the limits.
- **L2. The sample and the lab do not agree.** The factor of 2.36 for 10 parts is right. The budget sends 12 coupons for five types, about two each, where the factor is over 20 and no conclusion is possible. **Fix:** 10 near-infrared and 2 red first choice.
  Vendor question 11 also leaves out the currents. Ask for **5, 10, 20, 40, 90 and 350 mA**, four-wire, short pulse and steady. The datasheet stops at 100 mA, so use below 100 is the only thing the lab can tell us that the paper cannot.
- **L3. The gate.** I drew 4,000 lots of ten at 100 mA and 60 °C, without measuring error:

| Lot that arrives | Average | The plan's figure (average less 2.36 spreads) | Chance of 55 % or more |
|---|---|---|---|
| Typical light, middle volts | 58.8 % | 55.5 % | 74 % |
| Least light group, lower volts | 56.6 % | 53.2 % | 2 % |
| Least light group, higher volts | 52.7 % | 49.8 % | 0 % |

  None fell under 47 %. The likely answer is "part pass", which changes nothing: build the mock-up, no fan. A sphere's few percent of doubt widens this further. **Fix:** let the average decide a tile's heat, since 28 LEDs share it, and state what "part pass" does to the budget.
- **L4. Types.** The plan says buy 12 each of eight types. The list buys 15 each of five, with one near-infrared type. The list is right: the other three cannot pass on paper. Correct the plan.
- **L5. Coupons are not drawn,** and the plan asks for copper core while the list says aluminium. Aluminium is fine, because the LED's own voltage gives its temperature.
- **L6.** The red limit of 71 % holds only with near-infrared at 53 %. State the pair, not one figure.

## 5. Stage 3: test piece

### Solids, by my own code

| Check | My result |
|---|---|
| Overlap, 119 solids of the assembly, 891 close pairs | **None** over 0.005 mm³ |
| Way out, nine steps to 16 mm, three tiles, leaves moved in 0.75 | None against frame, board, spacer or neighbours |
| Heat post chain: plate, post, collar, spring, cap, pad, disc | All touch. Cap to post 0.10, the grease gap |
| Cap to contacts; to frame and board | 1.47; 0.70 |
| Tile to tile | 1.87 least |
| STL files | 16, all closed, volumes as the STEP files |
| Leaf squeeze force, soft, nominal, stiff | 4.0, 6.4, 11.6 N; buckling 37, 57, 100 N. As stated |
| Squeezed leaf to tile wall | 0.30, 0.24, 0.15. As stated |

**The tightest place is 0.10, not 0.12 or 0.15.** The finger lip of every leaf passes 0.10 in front of the window. Printed nylon usually varies by 0.2 to 0.3 (general figure). The stiff leaf may therefore rub on a print and be fine in a moulding, or the reverse. Since the stiff leaf is the one permitted fix for a failed hold, measure both gaps on each part before counting a result.

### Findings

- **T1. The order does not match the drawing.**

| Part | Drawing needs | Shopping list has |
|---|---|---|
| Light board, 0.4 mm, one on aluminium | 3 | **Nothing** |
| Contact spacer, 1.0 mm | 3 | **Nothing** |
| Window | 3, milled with a skirt, 4 mm sheet | 2 plus a "window-heater", **1 mm sheet** |
| Target sheet | 0.35 mm | 0.29 mm |
| Test strips, 60 × 10 × 0.7 | 3 | Listed, but **no file** |
| Mould for five seal lips | 1 | **No file, no line.** Its first cost is in stage 6 |
| Sensor and guide for the 200 g drop | 1 | **Nothing** |
| Recorder for 20 lines, test 7 | 1 | **Nothing in stage 3** |
| Cooled block for the heat test | 1 | **Nothing in stage 3** |
| Mu-metal | 0.2 mm in a 0.5 mm film | 0.10 mm foil |

- **T2. Contact travel cannot be decided here.** My sum gives the authors' figures: 0.81 nominal, 0.305 worst, and 0.005 for the seat contact. But:
  - The seat pad's 0.30 step has no tolerance in the sum. With ±0.05 the worst is **−0.045: it never touches**.
  - The usual-spread figure of 0.30 leaves out 0.055 of bending. It is 0.25.
  - If tolerances spread evenly, **10 % of seat contacts** get less than the wanted 0.30. If they bunch in the middle, 1 %.
  - The sum assumes ±0.10. On nylon at ±0.2 the power contacts' worst is 0.005 and the seat's −0.29. So a miss blames the print, and a pass on three sockets says nothing about moulded parts.
  - **Fix:** measure the five sizes on each part and compare each with its share. Reset the step to about 0.20, or lengthen the travel. A smaller step weakens the order of contact, so Safety must agree (`OI-HEXTILE-28`).
- **T3. Heat is the wrong reason for two bowls.** Two bowls need a longer post, and the weight report gives them 4.3 K/W against 4.1 for one. A heat failure should lead to the 18 mm cap, a new bond or less power.
- **T4. The heat test cannot reach its own rule.** It must pass "on all three", but only one light board has an aluminium core. A plain 0.4 mm board adds about 1.4 K/W by itself (my sum, 0.3 W/m·K). Order three alike. The two documents also state different limits, 4.29 and 3.89; use 3.89 and say why in structure.md.
- **T5. What it can decide.** Hold, release, rubbing and splash can fairly **reject** the catch and seal. They cannot prove the shell: rim screws, whole-shell stiffness, bonding and moulded walls are not in the piece. Nor is there a two-bowl sample. Call the result "no reason found to leave one shell".

## 6. Stack in structure.md

| Sum | My figure | Stated |
|---|---|---|
| Window, tile, floor, boards, L3, L2, L1, spreader | 0.75 + 14 + 1.5 + 5.25 + 0.1 + 0.5 + 2.5 + 0.4 = **25.0** | 25.0 |
| The same, 16 mm tile | **27.0** | 27.0 |
| LED face to plate | 0.5 + 0.25 + 2.48 = 3.23; + 0.4 = 3.63; + 1.3 = **4.93** | 4.93 |
| Post | 4.93 to 18.6 = **13.7** | 13.7 |
| Cap on post | **4.0** overlap, 1.4 in; 2.5 overlap when 1.5 out | 4.0, 1.4, 1.5 |
| Collar and spring | 10.8 + 0.8 + 3.0 = **14.6**, the cap's edge | 14.6 |
| Contact travel | 2.16 − 1.5 + 0.25 − 0.1 = **0.81** | 0.81 |
| Greatest travel | 0.91 + 0.35 = **1.26**, of 1.27 | 1.26 |
| Pin tails to shell | 5.15 − 3.05 = **2.1** | 2.1 |
| Outside | 216 + 50, 170 + 50, 146 + 25 = **266 × 220 × 171** | The same |

**The arithmetic closes.** One thing is left out of it: the tile's rim stands 1.0 mm nearer the head than the zero of the stack. The outside sizes therefore hold only if the head gives up that 1 mm. Moving the tiles out 1 mm is still undecided (D9 in [decisions-needed.md](../interfaces/decisions-needed.md)). The top end of the contacts has only 0.01 mm to spare as well.

## 7. What I did not check

- The heat model, the allowed watts, and the fit study behind 99 %.
- Vendor prices, and any part's stock.
- A tilted tile on its way in, and screws and wires.
- The red LED datasheets. I used the authors' figures.

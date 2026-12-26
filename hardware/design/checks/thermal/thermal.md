# Tile face temperature: independent check

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** One shell with 34 sockets and the standard 20 tiles of [layout34.md](../../layout34/layout34.md), with the post and stack of [structure.md](../../structure/structure.md).

**Files:** [thermal.ts](thermal.ts) makes [thermal.json](thermal.json) and [thermal.svg](thermal.svg). `bun hardware/design/checks/thermal/thermal.ts --check` reproduces both in about 27 s.

**Everything here is calculated. Nothing has been measured.** No limit is changed. The limit is 42 °C at the tile face. "Lit" means 1.3 W electrical in a tile unless a figure says otherwise, for long enough to reach a steady temperature.

![Lit tiles and power](thermal.svg)

## 1. Results

- **46.2 °C is wrong. 37.0 °C is right for the inputs used.** My own solver gives 37.0, 39.8, 39.0 and 41.9 °C where the fine mesh in structure.md gives 37.0, 39.9, 39.0 and 41.9. The 37.6 is only near by luck: its joins were tuned to an average.
- **The fault is in how the old grid joins its cells.** It drops real neighbours, so the graphite carries 36 % of the heat it should. With the same cells and the right joins, 46.3 becomes 37.3 °C.
- **But 37.0 °C is not the figure to design to.** It has the lit tiles spread out, and it leaves out the sideways step in the tile plate. Six neighbouring tiles by the ear reach **39.7 °C at 25 °C and 42.7 °C at 30 °C**.
- **The true limit is power.** All 20 tiles together can take 18.7 W at 25 °C, 13.9 at 30 and 9.2 at 35. Most light protocols ask for far more.
- **The heat post misses its 4.29 K/W target** once the plate is counted: 4.39. A cap 18 mm across, not 15, brings it to 4.12 for about 0.2 g a tile.

## 2. Method

Heat leaves the light board three ways: through the face to the head, through the post to the shell, and across still air to the shell. The shell is a curved thin sheet that carries heat sideways and loses it to the room.

| Item | Value | Source |
|---|---|---|
| Heat in a lit tile | 65 % of its electrical watts; the rest leaves as light | `NP-THERM-CFD-001` §4 |
| Body | 37 °C deep in the scalp | `NP-THERM-CFD-R1-001` |
| Board to face, face to skin, skin to body | 0.005, 0.039, 0.066 m²K/W | `check-thermal-multitile.ts` |
| Still air behind a tile, then the shell wall | 0.230, 0.0051 m²K/W | `NP-THERM-SINK-001` §3 |
| Post, without its hot spot | 3.47 K/W, landing on a 20 mm insert | structure.md §4 |
| Tile plate | 1 mm aluminium, worked out in section 4 | [lighter.md](../lighter/lighter.md) |
| Sideways conductance | 0.291 W/K, of which graphite is 0.270 | [radial-stack.md](../../interfaces/radial-stack.md) §7 |
| Room side | Free convection from a sphere (Churchill's formula) plus radiation at 0.90 × 0.85. About 7.7 W/m²K, following the shell's temperature | `NP-THERM-SINK-001` §3.2 |
| Area not cooling | 74 cm² behind the rear dial and cover | radial-stack.md §7 |
| Shell edge | No heat crosses it | Assumed |
| Blanks | No post; heat crosses only the still air | structure.md §2 |

I took the head shape, socket positions and layer values from the project. The solver, its grid and the post sums are my own. It uses curved four-sided elements fitted to the shell's true edge and ear notch. The inputs are shared with the older work, so **this check tests the arithmetic, not the inputs**.

| Check | Result |
|---|---|
| Fin, against the exact answer | 40.081 K/W; error 0.022, 0.006 and 0.001 on three grids; order 2.0 |
| Heated disc on a round sheet, exact | 5.962 K/W; last error 0.003; order about 1.7 |
| Curved sheet, exact | Last error 0.5 % of the peak; order 1.9 |
| Plain stack of resistances, by hand | 52.291 °C both ways |
| Helmet on four grids, 1,025 to 11,665 points | 42.594, 42.615, 42.635, 42.643 °C; order about 2.3 |
| Energy, every flow summed separately | 6.284 W in and out; difference under 0.001 % |

The grid error in the results below is about 0.02 °C.

## 3. Which figure is wrong

**Where:** [structure.ts](../../structure/structure.ts) line 149, `gridMesh`, and the same rule in [radial-stack.ts](../../interfaces/radial-stack.ts) line 97, `cellMesh`. Both follow `scripts/check-thermal-multitile.ts` line 230.

- The rule joins two cells only if they are closer than 1.35 times the usual spacing between nearest cells. Every join then gets the same strength, the one for a perfect honeycomb with six neighbours.
- Blank cells are placed where there is most room, so they sit farther apart than tiles do. The hottest tile's nearest dropped neighbour is 46.0 mm away; the cut-off is 43.2 mm.
- Nothing makes up for a dropped join. The heat stays under the tile.
- One lit tile keeps a single join. Moving the sockets out by 1 mm gives it a second, which is why 46 falls to 41 °C.

I copied the rule and changed one thing at a time. The case is six spread tiles, a 25 °C room and all other inputs as in structure.md.

| Grid | Hottest face, °C | Sideways conductance, share of true |
|---|---|---|
| Old rule, copied | 46.3 | 36 % |
| Old rule, sockets out 1 mm | 41.4 | 37 % |
| Same cells, joined by shared border and distance | 37.3 | 105 % |
| Same, sockets out 1 mm | 37.3 | 106 % |
| My solver | 37.0 | 100 % |

**Effect on earlier results.** The fault always reads hot in the cases I ran, so it hid no overheating. Things left out of those results do (section 6).

| Earlier figure | Same inputs, corrected | Verdict |
|---|---|---|
| One shell, six spread, 25 °C: 46.2 °C | 37.0 | Falls |
| One shell, one board, 30 °C: 50.7 °C | 41.9 | Falls |
| Two bowls, six spread, five sheets, 30 °C: 41.4 °C | 39.8 | Falls; 1.6 °C too hot |
| Two bowls, seven on a board, 30 °C: 45.4 and 43.5 °C | 41.7 | Both fall |
| All 35 tiles can take 23 W at 25 °C, 18 W at 30 °C | 25 and 19 W | Nearly stands: with every tile lit, little heat needs to move sideways |
| Graphite needed at 30 °C: 0.23 W/K | Not recomputed | Falls; it came from the same grid. Keep five sheets |
| Large sheds 23.6 W, small 20.6 W, 25 °C ([TWO_SIZE_REPORT.md](../../TWO_SIZE_REPORT.md)) | 24.9 and 22.0 W | Stands. It uses no cell joins. The small helmet still sheds 12 % less |
| Older 80-socket results, such as 42.9 °C in `OI-SINK-11` | Not recomputed | Suspect: 4.65 joins of six. radial-stack.md's fine mesh gave 39.8 |

## 4. The tile plate and the 4.29 K/W target

**lighter.md is right.** Heat must cross the plate to reach the post. For the real hexagon this adds 0.53 K/W on average and 0.75 at the corners.

- **Does 4.29 already allow for it?** No separate allowance exists. The figure was fitted so that an older model's whole path, from light board to shell, came out right. Any spreading in that model is inside the 4.29, so the plate must fit inside it too.
- **Structure.md's 3.87 leaves it out,** as do its one-shell temperatures with the chosen post. Adding it raises the hottest face by about 0.5 °C at 1.3 W.
- **Two-bowl temperatures used 4.29 itself,** so they need no addition for the average step. They do not show the hotter corners, about 0.2 °C.

| Tile plate and post | Whole path, K/W | If the three doubtful layers are 50 % worse | Added per tile, g |
|---|---|---|---|
| As drawn: flat 1 mm, 11.5 mm post, 15 mm cap | **4.39** | **5.00** | 0 |
| lighter.md's taper, 1.3 to 0.4 mm | **4.37** | **4.97** | −0.6 |
| Flat 0.5 mm | **4.92** | **5.52** | −1.6 |
| Meets 4.29: plate 1.6 to 0.5 mm | 4.27 | **4.87** | 0.0 |
| Meets 4.29: 12 mm post | 4.28 | **4.88** | 0.4 |
| Restores 3.87: 14 mm post, 16 mm cap | 3.80 | **4.37** | 2.4 |
| 18 mm cap only | 4.12 | **4.64** | 0.2 |
| 18 mm cap, taper, 12.5 mm post | 3.86 | **4.38** | 0.5 |
| 18 mm cap, taper, 13 mm post | 3.76 | 4.28 | 1.0 |

**Bold** misses 4.29. No thicker plate alone, up to 2.5 mm, gets back to 3.87.

- **The recommended thin plate is safe to take.** The taper changes face temperature by less than 0.1 °C. The flat 0.5 mm plate adds 0.5 °C, and lighter.md rightly refuses it.
- **Thinner side walls and window** are not on the main heat path. By inference the window moves the face by under 0.1 °C. I did not model the walls.
- **I suggest the last row:** 20 g for 20 tiles, and it still holds if the doubtful layers are bad. The structure session must check that an 18 mm cap clears the controller parts and contacts.
- **Keep it in proportion.** At 1.3 W a tile, 0.1 K/W is worth about 0.1 °C. Which tiles are lit matters far more.

## 5. The standard 20 tiles

Plate step, real hot spots and the nearest-neighbour effect are all in these figures. Every possible choice of tiles was tried.

| Lit at 1.3 W | 25 °C room: coolest to hottest choice | 30 °C | 35 °C |
|---|---|---|---|
| 0 | 29.9 | 32.9 | 35.8 |
| 1 | 34.4 to 35.0 | 37.5 to 38.0 | 40.7 to 41.0 |
| 2 | 35.0 to 36.1 | 38.0 to 39.1 | 41.1 to **42.1** |
| 4 | 36.1 to 38.2 | 39.1 to 41.2 | **42.2 to 44.3** |
| 6 | 37.2 to 39.7 | 40.2 to **42.7** | **43.4 to 45.7** |
| 8 | 38.4 to 41.0 | 41.4 to **44.0** | **44.5 to 47.1** |
| 10 | 39.5 to **42.2** | **42.6 to 45.2** | **45.7 to 48.3** |
| 14 | **42.2 to 44.2** | **45.2 to 47.2** | **48.2 to 50.2** |
| 20 | **46.5** | **49.5** | **52.5** |

**Bold** is over 42 °C.

- **Best six:** 4, 5, 10, 26, 27, 28. **Worst six:** 2, 5, 7, 9, 12, 19, a cluster beside the right ear notch. Its left mirror must be as hot. Neighbours cost 2.5 °C.
- **With all 34 sockets filled,** the worst six reach 40.1, 42.9 and 45.8 °C. All 34 together can take 23.8, 17.9 and 12.0 W.
- **Structure.md's 20-tile case did not use the standard 20.** It took the 20 most spread-out sockets, socket 34 among them.

**Most power in each lit tile, W, before the face reaches 42 °C (hottest choice)**

| Lit | 25 °C | 30 °C | 35 °C |
|---|---|---|---|
| 1 | 3.07 | 2.31 | 1.55 |
| 4 | 1.90 | 1.42 | 0.95 |
| 6 | 1.61 | 1.21 | 0.80 |
| 10 | 1.28 | 0.96 | 0.63 |
| 14 | 1.09 | 0.82 | 0.54 |
| 20 | 0.93 | 0.70 | 0.46 |

**Protocols whose tiles are all in the standard fit**

The watts come from the power audit in `NP-SES-PWR-001` §2 and assume a long session.

| Protocol | Tiles | Needs, W a tile | Allowed at 25 °C | Allowed at 30 °C |
|---|---|---|---|---|
| Anxiety, Maiello | 14 | 0.9 | 1.09 | **0.82** |
| Depression, Cassano | 14 | 1.1 | **1.09** | **0.82** |
| Mild impairment, Papi | 14 | 2.2 | **1.09** | **0.82** |
| Parkinson's | 5 | 3.1 | **2.08** | **1.55** |
| Anxiety Relief | 14 | 4.1 | **1.09** | **0.82** |
| ADHD Focus | 14 | 4.4 | **1.09** | **0.82** |
| Memory Boost | 6 | 6.3 | **1.63** | **1.22** |
| Anxiety, Wang | 6 | 9.6 | **1.63** | **1.22** |

**Bold** is less than the protocol needs. Short sessions run cooler: `NP-THERM-CFD-N1-001` §7 puts a 30-minute session at 75 to 91 % of the full rise. I take no credit for that.

## 6. What moves the answer

The case is the worst six tiles in a 30 °C room, 42.7 °C.

| Change | Change in face, °C | Skin, °C (40.5 before) |
|---|---|---|
| Graphite missing | **+11.7** | 47.9 |
| Graphite at 60 % of its datasheet | +1.4 | 41.3 |
| Graphite at 80 % | +0.6 | 40.8 |
| Outside cooling 25 % weaker | +1.2 | 41.2 |
| Outside cooling 25 % stronger | −0.8 | 39.9 |
| Three doubtful post layers 50 % worse | +0.4 | 40.7 |
| Thick hair, 4 mm more still air | +0.5 | 38.8 |
| Tile on bare skin, half the gap | −0.2 | 41.1 |
| Blood flow low / high | +0.2 / −0.8 | 41.1 / 38.1 |
| 35 % of the light turns to heat in the hair or skin | +1.4 | **44.2** |
| The same, with middling blood flow | +0.6 | 42.0 |
| 2 W of other electronics in the shell | +1.4 | 41.4 |
| 4 W | +2.8 | **42.2** |

- **Graphite is a safety part.** Without it, one tile at 1.3 W already sits at the limit in a 25 °C room (1.28 W allowed). A torn or lifted film would not show.
- **Light absorbed by hair and skin is in no budget.** It heats the skin more than the face, where the planned sensor would not see it. With all the light absorbed there, my crude model gives 47 to 51 °C at the skin. The low-blood-flow value is probably too harsh for this case.
- **The controller boards and head electronics have no heat figure** (`OI-SHELL2-11`, `OI-PWR-14`). Every watt adds about 0.7 °C.

**Margin.** The bad case of each of seven unknowns (post layers, graphite at 80 %, cooling, hair, blood flow, light in hair, 2 W of electronics), combined as independent errors, gives 2.5 °C. All seven at once would give 5.6. I therefore call a condition "met with margin" only at **39.5 °C or below**. This is my statement of doubt, not a new limit.

**Lying on a pillow.** Six tiles lit:

| Shell covered | 25 °C room: coolest to hottest six | 30 °C |
|---|---|---|
| Back, 15 % | 37.8 to 40.1 | 40.7 to **43.0** |
| Back, 30 % | 38.6 to 40.7 | 41.4 to **43.5** |
| Side, 30 % | 38.9 to **42.6** | 41.5 to **45.2** |
| Back, 50 % | 40.0 to **42.5** | **42.5 to 44.9** |
| Side, 70 % | **42.4 to 46.2** | **44.3 to 48.1** |
| 70 % under 3 mm of cloth, side | 38.7 to 41.6 | 41.5 to **44.3** |

A pillow is taken as 1 m²K/W, about 40 mm of foam. The older 70 % case used thin cloth, which is much kinder.

## 7. What meets 42 °C

| Condition at 1.3 W a tile, clear shell, graphite fitted | 25 °C room | 30 °C | 35 °C |
|---|---|---|---|
| Lit tiles, any choice, with 2.5 °C margin | **5** | **2** | **0** |
| Lit tiles, best choice, with margin | 9 | 4 | 0 |
| Lit tiles, any choice, no margin | 9 | 5 | 1 |
| Lit tiles, best choice, no margin | 13 | 9 | 3 |
| All 20 lit: total watts with margin | **14.7** | **10.0** | **5.4** |
| All 20 lit: total watts, no margin | 18.7 | 13.9 | 9.2 |

| Condition | Meets 42 °C? |
|---|---|
| Six spread tiles, 25 °C | Yes, by 4.8 °C |
| Six neighbours, 25 °C | Yes, by 2.3 °C, just short of the margin |
| Six spread tiles, 30 °C | Yes, by 1.8 °C, short of the margin |
| Six neighbours, 30 °C | **No, by 0.7 °C** |
| Six tiles, any choice, 35 °C | **No** |
| Six tiles, lying on one side, 30 % covered, 25 °C | **Not for every choice** |
| Graphite missing | **No, not even one tile at 1.3 W** |
| All 20 tiles at 1.3 W | **No, in any room** |

**Six at once is therefore not a safe rule by itself.** It depends on which six, the room and the watts.

## 8. Where firmware would act

- **Refusal before a session.** The power check, `np_pbm_power_admit`, now refuses all scalp light until it is written (`OI-FWHUB-09`). Its interim 28 W heat figure is above what 20 tiles can shed even at 25 °C (18.7 W). It should weigh which tiles are lit, their watts and the room (`OI-PWRSRC-12`).
- **Room temperature.** `NP-ENV-OPRANGE-001` allows full dose to 30 °C, then derates to a block above 35 °C. Six neighbours already miss at 30 °C, so that ramp alone does not protect them.
- **During a session.** The derate on the face sensor (`SR-FAN-01` to `-04`) is the only control that sees a pillow or a torn film. No part or contact is chosen for that sensor, and a text search of the safety and hub firmware found no code for it.
- **The sensor must allow for the plate.** At 1.3 W the tile's corners run about 0.2 °C above its average, and more in proportion at higher power.

## 9. What `THERM-1b` must measure

Use a warm head form with controlled surface flow (`THERM-1c`) at 25, 30 and 35 °C, and run each case until it settles, noting the time.

| # | Measure | Settles |
|---|---|---|
| 1 | Shell temperature map, one lit tile, with and without graphite. My figure for the hottest face is 35.0 °C at most at 25 °C with graphite | Whether the graphite spreads heat as assumed |
| 2 | Six spread, then the six by one ear. Predicted 37.2 and 39.7 °C at 25 °C | Which grid was right, and the neighbour effect |
| 3 | Total heat lost against shell temperature, clear, then under a real pillow at the back and side | Cooling and covering |
| 4 | Light board to shell on three real posts, at the board's middle and corners | 4.39 K/W and the plate step |
| 5 | Skin-side temperature under light, not heaters, through dark and light hair | The largest unknown, skin above the face |
| 6 | Controllers and head electronics on, light off | Unbudgeted heat |
| 7 | Face sensor against the true hottest point | Whether the derate acts in time |

**Heaters alone cannot settle it,** because they put no light into hair. Test 2 separates the two grids: for six spread tiles the old rule and mine differ by 9 °C.

## 10. Corrections needed in other files

| File | Correction |
|---|---|
| structure.md §1, §5, §10, §11 | 46.2 is a grid fault, now confirmed. Drop the "as written" and "4.65 joins" rows. Quote 39.7 °C at 25 °C and 42.7 °C at 30 °C for the worst six |
| structure.md §4 | Add the plate step: 4.39 K/W, a 2 % miss, or 5.00 with bad layers |
| structure.ts lines 149, 165 to 167 | Join cells by shared border and distance, or use the fine mesh only. Use the standard 20 |
| radial-stack.ts line 97; radial-stack.md §7 | The same grid fix. Redo the film table and tile counts. Drop "keep designing to the documented method" |
| [mechanical.md](../../interfaces/mechanical.md) heat post table | Add the plate step |
| [weight-report.md](../weight/weight-report.md) option E; [layout34.md](../../layout34/layout34.md) heat notes | Tile counts at 30 °C, and "six is easy", need the new figures |
| [split-architecture.md](../../interfaces/split-architecture.md) §4 | "6 to 10 at once, by heat" becomes 5 at 25 °C and 2 at 30 °C for any choice with margin |
| lighter.md §3 | Its finding is confirmed; point here |
| `scripts/check-thermal-multitile.ts` line 230 and `check-thermal-sink.ts` | Same join rule. The owner of `NP-THERM-SINK-001` should recheck §3a, §7 and §8 |

## 11. How sure I am

- **That 46.2 is a grid fault: near certain.** One change to the joins removes it, and exact cases confirm my solver.
- **The temperatures: within about 2.5 °C,** if light in hair and the unbudgeted electronics are no worse than I assumed.
- **Not modelled:** time, air movement, heat from ear cups and goggles, uneven light over a tile, and a post that loses contact.
- Churchill's formula is general knowledge and is the one the project already uses. I did not open the paper.

**Assumed here, for the register:** pillow 1 m²K/W; 35 % of light absorbed in hair; 2 W of electronics; cooling ±25 %; hair adding 4 mm of still air; the spread of heat in a wider cap; no heat across the shell's edge.

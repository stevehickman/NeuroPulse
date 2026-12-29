# Tile face temperature: independent check

**Status:** Working draft, 2026-12-29. Not a controlled document.

**Basis:** One shell with 34 sockets and the standard 20 tiles of [layout34.md](../../layout34/layout34.md), with the post, plate and stack of [structure.md](../../structure/structure.md). **Rerun on 2026-12-29 for the 16 mm module:** 27.0 mm from face to outside, not 25.0; post 13 mm across and 15.3 mm long, not 13.7; plate 1.7 mm thick at the post, not 1.3.

**What is history here:** section 3, "First post" and "14 mm" rows. They describe the 14 mm design and were not changed. Everything else is for the 16 mm module.

**Files:** [thermal.ts](thermal.ts) makes [thermal.json](thermal.json) and [thermal.svg](thermal.svg). `bun hardware/design/checks/thermal/thermal.ts --check` reproduces both in about 30 s.

**Everything here is calculated. Nothing has been measured.** No limit is changed. The limit is 42 °C at the tile face. "Lit" means 1.3 W electrical in a tile unless a figure says otherwise, for long enough to reach a steady temperature.

![Lit tiles and power](thermal.svg)

## 1. Results

- **The verdict has not changed. Six neighbouring tiles by the ear reach 39.2 °C at 25 °C and 42.3 °C at 30 °C,** over the 42 °C limit by 0.3 °C in the 30 °C room. With the 14 mm module they reached 39.4 and 42.5.
- **The 16 mm module is worth about 0.2 °C.** The outside is 36 cm² larger, so it cools better. The heat path is about the same.
- **The true limit is power.** All 20 tiles together can take 19.4 W at 25 °C, 14.4 at 30 and 9.5 at 35 (14 mm: 18.9, 14.1 and 9.3). Most light protocols ask for far more.
- **The heat post meets its 4.29 K/W target** with the plate counted: 3.93, the same as structure.md finds (14 mm: 3.95). If the three doubtful layers are 50 % worse, it still misses, at 4.53.
- **History, 14 mm: 46.2 °C was wrong and 37.0 °C right for the inputs used.** My own solver gives 37.0, 39.8, 39.0 and 41.9 °C where the fine mesh in structure.md gave 37.0, 39.9, 39.0 and 41.9. The old grid dropped real neighbours, so the graphite carried 36 % of the heat it should (section 3).

| Worst six tiles at 1.3 W each, clear shell | 25 °C room | 30 °C | 35 °C |
|---|---|---|---|
| First design: 14 mm module, 11.5 mm post | 39.7 | **42.7** | **45.7** |
| 14 mm module, 13 mm post | 39.4 | **42.5** | **45.5** |
| **16 mm module, now** | 39.2 | **42.3** | **45.4** |

## 2. Method

Heat leaves the light board three ways: through the face to the head, through the post to the shell, and across still air to the shell. The shell is a curved thin sheet that carries heat sideways and loses it to the room.

| Item | Value | Source |
|---|---|---|
| Heat in a lit tile | 65 % of its electrical watts; the rest leaves as light | `NP-THERM-CFD-001` §4 |
| Body | 37 °C deep in the scalp | `NP-THERM-CFD-R1-001` |
| Board to face, face to skin, skin to body | 0.005, 0.039, 0.066 m²K/W | `check-thermal-multitile.ts` |
| Still air behind a tile, then the shell wall | 0.230, 0.0051 m²K/W. Not raised for the 2 mm of extra air inside the module; that path carries about 2 % of the heat | `NP-THERM-SINK-001` §3 |
| Post, without its hot spot and the plate | 3.20 K/W, landing on a 20 mm insert | Section 4; length from structure.json |
| Tile plate | Aluminium, 1.7 mm at the post to 0.4 at the edge, worked out in section 4 | [structure.md](../../structure/structure.md) §4 |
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
| Helmet on four grids, 1,025 to 11,665 points | 42.191, 42.211, 42.231, 42.240 °C; order about 2.0 |
| Energy, every flow summed separately | 6.371 W in and out; difference under 0.001 % |

The grid error in the results below is about 0.02 °C.

## 3. Which figure was wrong

**History: this section is the 14 mm design with the first post.** It tests the method, so it was not moved to 16 mm.

**Where:** the first [structure.ts](../../structure/structure.ts) and [radial-stack.ts](../../interfaces/radial-stack.ts). Both are since corrected. Both followed `scripts/check-thermal-multitile.ts` line 230, which is not.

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

Heat must cross the plate to reach the post. For the present plate this adds 0.33 K/W on average and 0.56 at the corners.

- **Does 4.29 already allow for it?** No separate allowance exists. The figure was fitted so that an older model's whole path, from light board to shell, came out right. Any spreading in that model is inside the 4.29, so the plate must fit inside it too.
- **Two-bowl temperatures used 4.29 itself,** so they need no addition for the average step. They do not show the hotter corners, about 0.2 °C.

| Tile plate and post | Whole path, K/W | If the three doubtful layers are 50 % worse | Added per tile, g |
|---|---|---|---|
| **Present: 13 mm post, 15.3 long, 15 mm cap, plate 1.7 to 0.4 mm** | 3.93 | **4.53** | 0 |
| Same, plate 1.3 to 0.4 mm | 4.02 | **4.62** | −0.6 |
| Same, 12.5 mm post | 4.01 | **4.61** | −0.5 |
| Same, 11.5 mm post | 4.20 | **4.80** | −1.3 |
| Same, flat 1 mm plate | 4.04 | **4.64** | −0.1 |
| Same, flat 0.5 mm plate | **4.47** | **5.07** | −1.7 |
| 18 mm cap on the present post | 3.63 | 4.14 | 0.2 |
| 14 mm module: 13 mm post, 13.7 long, plate 1.3 to 0.4 mm | 3.95 | **4.55** | −1.2 |
| First post, 14 mm module: 11.5 mm, 16.45 long, flat 1 mm plate | **4.39** | **5.00** | −1.0 |

**Bold** figures miss 4.29.

- **The deeper module makes the post 1.6 mm longer.** That adds 0.07 K/W. The thicker plate takes 0.09 off, so the path ends where it was. The thicker plate costs about 0.6 g a tile, 12 g in all.
- **The 18 mm cap would hold even with bad layers, but it does not fit.** It meets the contacts (structure.md §4). I suggested it before; that suggestion is withdrawn.
- **Keep it in proportion.** At 1.3 W a tile, 0.1 K/W is worth about 0.1 °C. Which tiles are lit matters far more.

## 5. The standard 20 tiles

Plate step, real hot spots and the nearest-neighbour effect are all in these figures. Every possible choice of tiles was tried.

| Lit at 1.3 W | 25 °C room: coolest to hottest choice | 30 °C | 35 °C |
|---|---|---|---|
| 0 | 29.8 | 32.8 | 35.8 |
| 1 | 34.0 to 34.6 | 37.2 to 37.6 | 40.3 to 40.7 |
| 2 | 34.6 to 35.7 | 37.7 to 38.7 | 40.8 to 41.8 |
| 4 | 35.6 to 37.8 | 38.7 to 40.8 | 41.8 to **43.9** |
| 6 | 36.8 to 39.2 | 39.8 to **42.3** | **43.0 to 45.4** |
| 8 | 38.0 to 40.6 | 41.0 to **43.6** | **44.1 to 46.7** |
| 10 | 39.1 to 41.7 | **42.2 to 44.8** | **45.3 to 47.9** |
| 14 | 41.7 to **43.7** | **44.7 to 46.7** | **47.8 to 49.8** |
| 20 | **46.0** | **49.0** | **52.1** |

**Bold** is over 42 °C. Ten lit at 25 °C in the hottest choice pass by 0.3 °C, far inside the error.

- **Best six:** 4, 5, 10, 26, 27, 28. **Worst six:** 2, 5, 7, 9, 12, 19, a cluster beside the right ear notch. Its left mirror must be as hot. Neighbours cost 2.4 °C.
- **With all 34 sockets filled,** the worst six reach 39.6, 42.5 and 45.4 °C. All 34 together can take 24.6, 18.4 and 12.3 W.

**Most power in each lit tile, W, before the face reaches 42 °C (hottest choice)**

| Lit | 25 °C | 30 °C | 35 °C |
|---|---|---|---|
| 1 | 3.30 | 2.47 | 1.65 |
| 4 | 1.99 | 1.49 | 0.99 |
| 6 | 1.68 | 1.26 | 0.83 |
| 10 | 1.33 | 0.99 | 0.66 |
| 14 | 1.14 | 0.85 | 0.56 |
| 20 | 0.97 | 0.72 | 0.47 |

**Protocols whose tiles are all in the standard fit**

The watts come from the power audit in `NP-SES-PWR-001` §2, rest on the old LED design targets and assume a long session. **Live protocol counts with real LEDs are in [tile.md](../../tile/tile.md) §5:** five fit at 25 °C and four at 30 °C with typical LEDs, once light lost in the window is counted. That file uses the present post and plate with the smaller shell of the 14 mm module, which is the safe side. I ran it once with the larger shell: the counts for typical LEDs stay at five and four.

| Protocol | Tiles | Needs, W a tile | Allowed at 25 °C | Allowed at 30 °C |
|---|---|---|---|---|
| Anxiety, Maiello | 14 | 0.9 | 1.14 | **0.85** |
| Depression, Cassano | 14 | 1.1 | 1.14 | **0.85** |
| Mild impairment, Papi | 14 | 2.2 | **1.14** | **0.85** |
| Parkinson's | 5 | 3.1 | **2.19** | **1.64** |
| Anxiety Relief | 14 | 4.1 | **1.14** | **0.85** |
| ADHD Focus | 14 | 4.4 | **1.14** | **0.85** |
| Memory Boost | 6 | 6.3 | **1.71** | **1.27** |
| Anxiety, Wang | 6 | 9.6 | **1.71** | **1.27** |

**Bold** is less than the protocol needs. Cassano passes at 25 °C by 0.04 W: too close to rely on. Short sessions run cooler: `NP-THERM-CFD-N1-001` §7 puts a 30-minute session at 75 to 91 % of the full rise. I take no credit for that.

## 6. What moves the answer

The case is the worst six tiles in a 30 °C room, 42.3 °C.

| Change | Change in face, °C | Skin, °C (40.2 with no change) |
|---|---|---|
| Graphite missing | **+11.8** | **47.7** |
| Graphite at 60 % of its datasheet | +1.4 | 41.1 |
| Graphite at 80 % | +0.6 | 40.6 |
| Outside cooling 25 % weaker | +1.2 | 41.0 |
| Outside cooling 25 % stronger | −0.8 | 39.7 |
| The first post and plate | +0.3 | 40.4 |
| Three doubtful post layers 50 % worse | +0.4 | 40.5 |
| Thick hair, 4 mm more still air | +0.4 | 38.7 |
| Tile on bare skin, half the gap | −0.2 | 40.8 |
| Blood flow low / high | +0.2 / −0.7 | 40.8 / 38.0 |
| 35 % of the light turns to heat in the hair or skin | +1.4 | **43.9** |
| The same, with middling blood flow | +0.7 | 41.9 |
| 2 W of other electronics in the shell | +1.4 | 41.1 |
| 4 W | +2.7 | 41.9 |

- **Graphite is a safety part.** Without it, one tile at 1.3 W already sits at the limit in a 25 °C room (1.32 W allowed). A torn or lifted film would not show.
- **Light absorbed by hair and skin is in no budget.** It heats the skin more than the face, where the planned sensor would not see it. With all the light absorbed there, my crude model gives 47 to 51 °C at the skin. The low-blood-flow value is probably too harsh for this case.
- **The controller boards and head electronics have no heat figure** (`OI-SHELL2-11`, `OI-PWR-14`). Every watt adds about 0.7 °C.

**Margin.** The bad case of each of seven unknowns (post layers, graphite at 80 %, cooling, hair, blood flow, light in hair, 2 W of electronics), combined as independent errors, gives 2.4 °C. I keep 2.5. All seven at once would give 5.5. I therefore call a condition "met with margin" only at **39.5 °C or below**. This is my statement of doubt, not a new limit.

**Lying on a pillow.** Six tiles lit:

| Shell covered | 25 °C room: coolest to hottest six | 30 °C |
|---|---|---|
| Back, 15 % | 37.3 to 39.6 | 40.3 to **42.6** |
| Back, 30 % | 38.1 to 40.3 | 41.0 to **43.1** |
| Side, 30 % | 38.5 to **42.2** | 41.1 to **44.8** |
| Back, 50 % | 39.6 to **42.1** | **42.1 to 44.5** |
| Side, 70 % | 42.0 to **45.9** | **43.9 to 47.8** |
| 70 % under 3 mm of cloth, side | 38.3 to 41.2 | 41.1 to **43.9** |

A pillow is taken as 1 m²K/W, about 40 mm of foam. The older 70 % case used thin cloth, which is much kinder.

## 7. What meets 42 °C

| Condition at 1.3 W a tile, clear shell, graphite fitted | 25 °C room | 30 °C | 35 °C |
|---|---|---|---|
| Lit tiles, any choice, with 2.5 °C margin | **6**, by 0.3 °C | **2** | **0** |
| Lit tiles, best choice, with margin | 10 | 5 | 0 |
| Lit tiles, any choice, no margin | 10, by 0.3 °C | 5 | 2 |
| Lit tiles, best choice, no margin | 14 | 9 | 4 |
| All 20 lit: total watts with margin | **15.3** | **10.4** | **5.5** |
| All 20 lit: total watts, no margin | 19.4 | 14.4 | 9.5 |

| Condition | Meets 42 °C? |
|---|---|
| Six spread tiles, 25 °C | Yes, by 5.2 °C |
| Six neighbours, 25 °C | Yes, by 2.8 °C, just past the margin |
| Six spread tiles, 30 °C | Yes, by 2.2 °C, short of the margin |
| Six neighbours, 30 °C | **No, by 0.3 °C** |
| Six tiles, any choice, 35 °C | **No** |
| Six tiles, lying on one side, 30 % covered, 25 °C | **Not for every choice** |
| Graphite missing | **No, not even one tile at 1.3 W** |
| All 20 tiles at 1.3 W | **No, in any room** |

**Six at once is therefore not a safe rule by itself.** It depends on which six, the room and the watts.

## 8. Where firmware would act

- **Refusal before a session.** The power check, `np_pbm_power_admit`, now refuses all scalp light until it is written (`OI-FWHUB-09`). Its interim 28 W heat figure is above what 20 tiles can shed even at 25 °C (19.4 W). It should weigh which tiles are lit, their watts and the room (`OI-PWRSRC-12`).
- **Room temperature.** `NP-ENV-OPRANGE-001` allows full dose to 30 °C, then derates to a block above 35 °C. Six neighbours already miss at 30 °C, so that ramp alone does not protect them.
- **During a session.** The derate on the face sensor (`SR-FAN-01` to `-04`) is the only control that sees a pillow or a torn film. No part or contact is chosen for that sensor, and a text search of the safety and hub firmware found no code for it.
- **The sensor must allow for the plate.** At 1.3 W the tile's corners run about 0.2 °C above its average, and more in proportion at higher power.

## 9. What `THERM-1b` must measure

Use a warm head form with controlled surface flow (`THERM-1c`) at 25, 30 and 35 °C, and run each case until it settles, noting the time.

| # | Measure | Settles |
|---|---|---|
| 1 | Shell temperature map, one lit tile, with and without graphite. My figure for the hottest face is 34.6 °C at most at 25 °C with graphite | Whether the graphite spreads heat as assumed |
| 2 | Six spread, then the six by one ear. Predicted 36.8 and 39.2 °C at 25 °C | Which grid was right, and the neighbour effect |
| 3 | Total heat lost against shell temperature, clear, then under a real pillow at the back and side | Cooling and covering |
| 4 | Light board to shell on three real posts, at the board's middle and corners | 3.93 K/W and the plate step |
| 5 | Skin-side temperature under light, not heaters, through dark and light hair | The largest unknown, skin above the face |
| 6 | Controllers and head electronics on, light off | Unbudgeted heat |
| 7 | Face sensor against the true hottest point | Whether the derate acts in time |

**Heaters alone cannot settle it,** because they put no light into hair. Test 2 separates the two grids: for six spread tiles the old rule and mine differ by 9 °C.

## 10. Corrections needed in other files

The first version listed eight files. The design files are corrected or carry a note. These remain:

| File | Correction |
|---|---|
| `scripts/check-thermal-multitile.ts` line 230 and `check-thermal-sink.ts` | The join rule of section 3. The owner of `NP-THERM-SINK-001` should recheck §3a, §7 and §8 |

## 11. How sure I am

- **That 46.2 is a grid fault: near certain.** One change to the joins removes it, and exact cases confirm my solver.
- **The temperatures: within about 2.5 °C,** if light in hair and the unbudgeted electronics are no worse than I assumed.
- **Not modelled:** time, air movement, heat from ear cups and goggles, uneven light over a tile, and a post that loses contact.
- Churchill's formula is general knowledge and is the one the project already uses. I did not open the paper.

**Assumed here, for the register:** pillow 1 m²K/W; 35 % of light absorbed in hair; 2 W of electronics; cooling ±25 %; hair adding 4 mm of still air; the spread of heat in a wider cap; no heat across the shell's edge.

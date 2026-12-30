# The helmet structure for 31 modules of 45 mm

**Status:** Working draft, 2026-12-30. Calculated, not built, weighed or worn. Not a controlled document.

**Basis:** One flat 45 mm hexagon, 14 mm deep, for every socket, lit as a whole, without pie slices ([PROGRAM_PLAN.md](../../PROGRAM_PLAN.md)). The places come from [two-shapes](../../two-shapes/two-shapes.md), case "new rim: hex45". The rim with lowered temples is that of [brain-cover.md](../../brain-cover/brain-cover.md). Pocket, key, contacts and post come from [interface.json](../module/interface.json), version 3, and [module.md](../module/module.md). The build of the shell follows [structure.md](../../structure/structure.md) with the lighter parts of [lighter-2.md](../../lighter-2/lighter-2.md), set (a).

**Files:** six generators, each with `--check`, each under 30 s. Run them in this order, because each reads the ones before it. [boards.ts](boards.ts) with [routes.ts](routes.ts) makes [boards45.json](boards45.json). [layout.ts](layout.ts) with [plan.ts](plan.ts) makes [layout45.json](layout45.json). [verify.ts](verify.ts) makes [layout45-check.json](layout45-check.json), the second method. [structure.ts](structure.ts) makes [structure45.json](structure45.json). [shell.ts](shell.ts) makes [trial-shell45.json](trial-shell45.json) and three STL files. [drawings.ts](drawings.ts) makes the five drawings.

**(J)** marks a judgement: a value I chose, with no source.

## 1. Results

- **31 modules fit.** They light 59.2 / 56.7 / 52.9 % of the brain area within reach, on the small, median and large head. A second method gives 59.7 / 57.1 / 53.4 %.
- **16 modules make the standard fit.** They serve the same ten protocols as today's 20.
- **Two checks fail. The first is the gap between modules.** It is 1.0 mm only if the module's corners are rounded by 2 mm. The module allows 1 mm at most, and then it is 0.9 mm at the tightest (§2).
- **The second is room for a fingertip at the catches.** At the face it is under the wanted 2.5 mm at 12 of 31 sockets, and 1.3 mm at the worst, even with the best turn for every socket. Moving the centres by up to 1 mm would nearly cure it. That is not applied (§2).
- **Seven controller boards on seven frame pieces.** The longest sensitive trace is 48.8 mm against the 50 mm rule. Every board needs two analogue areas (§3).
- **The frame weighs 188 g**, against 240 g before, and is stiff enough on paper (§4).
- **The outside is 266 × 220 × 171 mm.** It was 270 × 224 × 173 with the 16 mm deep module.
- **The helmet weighs about 1,960 g worn** in the standard fit. That is under the 2,000 g ceiling and 260 g over the 1,700 g target.
- **The heat limit of 42 °C still refuses most protocols at full output.** The new layout does not change that (§5).
- **The lowered temples are easy to put on for 96 % of modelled heads** with a soft edge, and 93 % without (§6).

## 2. The 31 sockets

![Socket map](sockets.svg)

**Frame of reference.** Millimetres. The origin is midway between the shell's ear canals. **x forward, y to the wearer's right, z down.** This is right-handed. Heights in the text are −z. The centre lies on the inner face of the shell and the normal points out of the head.

**Key.** contacts = cut corner × normal. Seen from the head, the contacts are a quarter turn anticlockwise from the cut corner. For CAD, use (x, −y, −z), which is forward, **left**, up. Never (x, y, −z): that is a mirror image.

**Numbers are stable.** They run from front to back, left before right. Twins have mirrored places and mirrored contact sides. Their cut corners are *not* mirrored, so one module and one key fit both sides.

| No. | x, y, height | Twin | Board | Zone | Standard fit | Neighbours | Catch room, face | Catch room, hook |
|---|---|---|---|---|---|---|---|---|
| 1 | 102, -23, 72 | 2 | A | Frontal | yes | 2, 3, 7 | 5.7 | 7.1 |
| 2 | 102, 23, 72 | 1 | B | Frontal | yes | 1, 4, 8 | 5.7 | 7.1 |
| 3 | 78, -62, 71 | 4 | A | Frontal | yes | 1, 5, 7, 9 | 3.1 | 5.4 |
| 4 | 78, 62, 71 | 3 | B | Frontal | yes | 2, 6, 8, 10 | 3.1 | 5.4 |
| 5 | 39, -81, 54 | 6 | A | Frontal | yes | 3, 9, 15 | 8.3 | 9.6 |
| 6 | 39, 81, 54 | 5 | B | Frontal | yes | 4, 10, 16 | 8.3 | 9.6 |
| 7 | 75, -34, 110 | 8 | A | Frontal | yes | 1, 3, 9, 11, 12 | 4.6 | 7.4 |
| 8 | 75, 34, 110 | 7 | B | Frontal | yes | 2, 4, 10, 11, 13 | 4.6 | 7.4 |
| 9 | 42, -68, 98 | 10 | A | Frontal | yes | 3, 5, 7, 12, 15 | 4.3 | 5.9 |
| 10 | 42, 68, 98 | 9 | B | Frontal | yes | 4, 6, 8, 13, 16 | 4.3 | 5.9 |
| 11 | 54, 0, 133 | middle | C | Frontal, Motor / SMA | yes | 7, 8, 12, 13, 14 | **1.6** | 3.4 |
| 12 | 28, -41, 132 | 13 | C | Frontal, Motor / SMA | yes | 7, 9, 11, 14, 17 | 4.9 | 7.5 |
| 13 | 28, 41, 132 | 12 | C | Frontal, Motor / SMA | yes | 8, 10, 11, 14, 18 | 4.9 | 7.5 |
| 14 | 10, 0, 146 | middle | C | Frontal | yes | 11, 12, 13, 17, 18, 19 | **1.6** | 4 |
| 15 | -6, -78, 84 | 16 | D | Temporal | yes | 5, 9, 20 | 13.3 | 14.4 |
| 16 | -6, 78, 84 | 15 | E | Temporal | yes | 6, 10, 21 | 13.3 | 14.4 |
| 17 | -21, -43, 132 | 18 | F | Parietal | – | 12, 14, 19, 20, 22 | 4.6 | 6.5 |
| 18 | -21, 43, 132 | 17 | F | Parietal | – | 13, 14, 19, 21, 23 | 4.6 | 6.5 |
| 19 | -38, 0, 140 | middle | F | Parietal | – | 14, 17, 18, 22, 23 | **1.7** | 3.5 |
| 20 | -55, -63, 98 | 21 | D | Parietal | – | 15, 17, 22, 25, 27 | **1.4** | 3.3 |
| 21 | -55, 63, 98 | 20 | E | Parietal | – | 16, 18, 23, 26, 28 | **1.4** | 3.3 |
| 22 | -71, -25, 118 | 23 | G | Parietal | – | 17, 19, 20, 23, 24, 25 | **1.7** | 3.7 |
| 23 | -71, 25, 118 | 22 | G | Parietal | – | 18, 19, 21, 22, 24, 26 | **1.7** | 3.7 |
| 24 | -97, 0, 90 | middle | G | Occipital | – | 22, 23, 25, 26, 29 | **1.8** | 2.8 |
| 25 | -91, -44, 78 | 26 | D | Occipital | – | 20, 22, 24, 27, 30 | **1.3** | 3.6 |
| 26 | -91, 44, 78 | 25 | E | Occipital | – | 21, 23, 24, 28, 31 | **1.3** | 3.6 |
| 27 | -65, -73, 54 | 28 | D | Occipital | – | 20, 25, 30 | **2.2** | 4 |
| 28 | -65, 73, 54 | 27 | E | Occipital | – | 21, 26, 31 | **2.2** | 4 |
| 29 | -108, 0, 43 | middle | G | Occipital | – | 24, 30, 31 | 5.2 | 6.6 |
| 30 | -96, -47, 32 | 31 | D | Occipital | – | 25, 27, 29 | 4.3 | 6.8 |
| 31 | -96, 47, 32 | 30 | E | Occipital | – | 26, 28, 29 | 4.3 | 6.8 |

The exact vectors, and every zone name the protocols use, are in [layout45.json](layout45.json). Socket counts per zone: Frontal 14, Motor / SMA 3, Temporal 1 each side, Parietal 4 each side, Occipital 5 each side. Middle sockets count for both sides.

**Catch room** is the space for a fingertip beside the worse of the two catches, over 14 mm of flat. The module wants 2.5 mm. Neighbours lean together, so the room at the face, where the finger goes in, is smaller than at the hook, 3.5 mm behind the window. The first issue of this layout gave only the hook figure. Bold: under 2.5.

**The turns are chosen for room at the face.** Each socket has three catch axes, and each now uses its best one, or one that gives 2.5 mm, or one within 0.1 mm of its best that also keeps 2.5 at the hook. Centres and normals did not move.

| | First issue | Now |
|---|---|---|
| Sockets under 2.5 mm at the face | 14 | 12: 11, 14 and 19 to 28 |
| Least at the face | 1.0 (sockets 22, 23) | 1.3 (sockets 25, 26) |
| Least at the hook | 2.6 | 2.8 |
| Longest trace, seven boards | 48.0 | 48.8, with the sockets grouped anew |

- **No turn gains more than 0.1 mm** at those 12 sockets. All 12 lie behind the standard fit except 11 and 14.
- **A small shift would nearly clear the rest. Not applied.** A search moved centres by at most 1.0 mm and turned modules by at most 4.5°. Then only 14 (2.4) and 24 (2.3) stay clearly under. Cover does not fall, the longest trace is 47.9 mm, and the rim and rear strip hold. **The price:** two pairs of modules come to 0.9 mm by the finer check, even with 2 mm corners, and every figure, board outline and the trial shell must be made again. The search was not exhaustive.
- **With at most 0.7 mm,** nine sockets stay under, at 2.1 to 2.4 mm. With 1.5 mm only socket 14 does, at 2.4.
- **One trade was made at sockets 20 and 21.** Their very best turn gives 0.06 mm more at the face and a trace of 47.8 mm, but only 2.3 mm at the hook, where the module wants 2.5.
- **For the test piece use sockets 21, 26 and 28.** Each has a catch that looks at another of the three: 26 toward 21 (1.3 mm), 21 toward 28 (1.4) and 28 toward 26 (2.4). They lean 24 to 35° to each other. Sockets 23, 24 and 29 are no longer the tightest set.

**The independent check** reads only the written file and measures the bodies again.

| Check | Wanted | Found | Result |
|---|---|---|---|
| Gap between modules, corners rounded 2 mm | 1.0 | 1.0 | passes, nothing to spare |
| Gap, corners rounded 1 mm, as the module allows | 1.0 | 0.9; six pairs are under 1.0 | **fails** |
| Gap, sharp corners | 1.0 | 0.7; eleven pairs are under 1.0 | fails |
| Room at the catches, at the face | 2.5 | 1.3; twelve sockets are under 2.5 | **fails** |
| Room at the catches, at the hook | 2.5 | 2.8 | passes |
| Room for a shared pocket wall, 2 mm deep and more | 1.3 | 1.9 to 2.2 | passes |
| Module to rim | 5.0 | 5.7 | passes |
| Empty strip at the rear | 0 | touches, 0.1 mm over | passes by rounding only |
| Farthest pocket corner to the shield | 0 | 0.9 mm left, socket 30 | passes |
| Cover under light, against the study | same | 0.5 points higher | agrees |
| Twins and key | exact | exact | passes |

- **The gap needs a decision.** Rounding the five whole corners to 2 mm in the module cures it. The other way is to accept 0.9 mm. At the worst sizes about 0.1 mm more is lost.
- **A flat window on a curved head** leaves its corners up to 4.8 mm from the inner face (socket 7). A wider flat module makes this larger than before.
- **The largest dark gap between lights is 32 mm.**

## 3. Frame pieces and controller boards

![Frame pieces and boards](boards.svg)

**Each board sits on its own frame piece**, so a board can be tested and replaced with its sockets. The seven pieces join at the ribs and screw to the shell at the rim.

| Board | Sockets | Longest trace, mm | Analogue areas on sockets | Outline laid flat, mm | Tail, mm |
|---|---|---|---|---|---|
| A | 1, 3, 5, 7, 9 | 43.9 | 1, 9 | 155 × 105 | 225 |
| B | 2, 4, 6, 8, 10 | 43.9 | 2, 10 | as A, mirrored | 225 |
| C | 11, 12, 13, 14 | 43.5 | 12, 13 | 93 × 149 | 246 |
| D | 15, 20, 25, 27, 30 | 48.8 | 20, 30 | 169 × 107 | 64 |
| E | 16, 21, 26, 28, 31 | 48.8 | 21, 31 | as D, mirrored | 64 |
| F | 17, 18, 19 | 45.3 | 17, 18 | 65 × 151 | 191 |
| G | 22, 23, 24, 29 | 43.8 | 24, 29 | 143 × 101 | 43 |

- **The grouping changed with the turns.** The first grouping still meets the rule with the new turns, but at 49.5 mm.
- **The rule** is `SH2-DRC-03`: the photodiode, temperature and analogue ground lines run at most 50 mm from the contacts to the amplifier. The path measured follows the plates and flex bridges, and keeps 1 mm clear of each post hole (J).
- **Two analogue areas per board are necessary.** With one, boards C, F and G would reach 81, 71 and 70 mm. Each area serves at most four sockets, because a multiplexer takes eight photodiodes.
- **The margin is 1.2 mm,** on boards D and E. These are planned paths, not a laid-out board.
- **Room on the plates.** Parts fill 33 % of the free area; the limit used is 55 %. Parts may be 2.8 mm tall near the middle and 1.4 mm at the corners. At the worst sizes about 0.9 mm less is left, so tall parts belong near the middle.
- **Supply.** A five-socket board drives 69 cm² of light. A six-socket board of the 40 mm design drove 64. The 24 V switch must carry about 9 % more current.
- **Spare positions.** The wiring node has eight places and seven are used. The eighth is also the way out: eight boards bring the longest trace to 43.8 mm. Six boards would reach 52.0 and fail.
- **Not a spare:** the safety processor's pins allow about eight boards. A ninth would need a new pin plan.

## 4. Shell, frame and rim

![Section](section.svg)

![Rim from the side](rim-side.svg)

**The stack is 25.0 mm** from the light face to the outside. It was 27.0 with the deeper module. Order, from the head: module, frame floor at 14.85 to 16.35, controller board, cap and pad of the post, shield, carbon skins on foam, heat film. The shield and shell layers are unchanged. The module touches the shell only through its heat post. The floor starts 0.1 mm behind the module's back, because the module hangs on its hooks with that much play.

**The rim.**
- The front edge is 42.3 mm above the ear canals. The temples are lowered to 18 mm, between x = 22 and 62. The ear notch is 57 mm high, as before.
- The rim is solid carbon about 10 mm wide. The mu-metal stops about 9 mm short of the edge, so no screw goes through it.
- **12 titanium M3 screws**, six on each side, sit under the rubber edge trim. At (x, height): 104, 47 · 61, 40 · 25, 26 · −20, 62 · −60, 23 · −96, 6. Eighteen screws gain nothing.
- The lowered temple is a flap 24 mm deep and 44 mm wide. In solid carbon 2.5 mm thick, 45 N on its edge moves it 0.08 mm.

**The frame**, in nylon with 30 % glass:

| Load | Moves | Stress |
|---|---|---|
| Springs of all heat posts | 0.02 mm | 4 MPa |
| One module pushed with 45 N | 0.39 mm | 19 MPa |
| The same, joints between pieces at 30 % stiffness | 0.52 mm | 51 MPa |
| Whole helmet, 200 g shock | 0.29 mm | 42 MPa |

The larger sockets leave fewer walls: 31 instead of 34. That is where the 52 g are saved, together with the lighter nylon.

**Places at the rear.**
- **On the head, always:** the main processor, the safety processor, the power cut-off and every enable line. They sit on the head board: outside the shield, at the back, in two halves of 48 × 62 mm. Nothing here moves them to the clothing or the hub.
- The head board covers the outside of sockets 29 to 31. None is in the standard fit. With all 31 filled, their heat has to pass beside the board. **This is not calculated.**
- **The wiring node and the EEG board must change shape.** The middle rear pocket ends 19.5 mm above the ear canals. The boards must be 60 × 18 mm, not 60 × 20, and sit 10 mm high. The parts need 1,956 mm²; two sides of 60 × 18 give 2,160.
- The dial is outside on the rear rim. The net plug is inside, right of the middle. The cable enters in the middle, below the mu-metal.
- The reserved hang point moves 10 mm forward, to x = −21, so that it clears every heat insert by its own size.
- The forehead pad and the ear cup mounts stay where they were.

## 5. What 45 mm changes in heat and mass

- **Heat path:** 3.26 K/W from light board to shell, against a target of 3.28. If the three least certain layers are half as bad again, it is 3.57 and misses.
- **The whole helmet can shed about 16.5 W** at 25 °C and 12.4 W at 30 °C with every face at the 42 °C limit. Fewer, larger modules do not raise that: the shell's area sets it.
- **At 25 °C, 5 of 19 protocols stay under 42 °C** as written: one for Alzheimer's, one for depression, one for anxiety, brain injury and Parkinson's. At 30 °C three do: the depression and Alzheimer's ones drop out.
- **The others are refused, not reduced.** The limit is copied, not changed.

| State | Modules | Mass, g |
|---|---|---|
| Standard fit, with goggles and ear cups | 16 | 1,960 |
| Standard fit, without them | 16 | 1,760 |
| Every socket filled, with goggles and ear cups | 31 | 2,240 |

These masses assume the lighter set (a). Two of its parts are conditional: the plated foil at the landings needs the EMC review, and the cable plug at the clothing clip needs the Safety review.

## 6. The first trial shell

**Nothing is to be printed or ordered before the principal releases purchases.**

![Trial shell](trial-shell.svg)

- **Three files:** the [hard shell](trial-shell45.stl), the [two soft edges](trial-shell45-soft-edge.stl) and the [socket outlines](trial-shell45-outlines.stl). Their frame is x forward, y left, z up, so left and right come out true. All three are closed bodies.
- **Hard shell:** one 3 mm wall, 222 × 175.6 × 150.5 mm, about 225 g in nylon.
- **Soft temple edge:** the hard edge stops 6 mm above the finished one. A strip of soft rubber laps 8 mm over it on the outside, in a step 1.5 mm deep.
- **Forehead pad seat:** a recess 1 mm deep and 194 mm round. **Only the top 4.7 mm of the 12 mm pad lies on the shell.** The rest hangs below the front edge on a thin strip.
- **Socket outlines** stand 0.5 mm proud on the *outside*, so the inside stays smooth for the head. A large dot marks the cut corner, three small dots the contact side.
- **It answers:** size, putting on and taking off, spectacles, the pad and the reach of the temples. It carries no module and no light.

**Putting it on.** The method is that of [headfit](../../checks/headfit-report.md): 240 modelled people, hair 1.3 mm, helmet tilted back as it goes on.

| Temples at 18 mm | Easy | Up to 2 mm of press | Up to 4 mm |
|---|---|---|---|
| Hard all round | 93 % | 98 % | 100 % |
| Soft temple edge that gives 2 mm (J) | 96 % | 98 % | 100 % |

- **"Easy"** means that the hard rim presses 0.5 mm or less. The soft edge may press 2 mm more.
- The small and median heads never touch. The large head is pressed 1.6 mm by a hard edge.
- **Not in the model:** spectacle arms, goggles arms, hair worn up, and ears pushed forward. All of them pass the lowered temple. The trial shell has to show them.

## 7. If the lowered temples fail

Today's rim takes 30 modules of the same kind ([two-shapes](../../two-shapes/two-shapes.md), case "today rim: hex45"). The module and pocket stay. The socket map, frame pieces and boards must be drawn again. So **no board should be laid out before the trial shell has been worn.**

## 8. Why three older checks fail

| Check | What differs | Is this work affected? |
|---|---|---|
| `cad/skeleton/surface.ts --check` | one shape factor, 1.058377 against 1.058376, and last digits in a drawing | no: 0.000001 of a radius |
| `checks/packing/packing.ts --check` | 20 zone counts, by one, for modules lying exactly on the middle line | no: the 40 mm layouts are not used here |
| `checks/packing/two-size.ts --check` | one label position, in the 14th digit | no: its data are the same |

- **Cause:** the scripts compare every digit, and the last digits of the arithmetic differ between machines or program versions. Ties on the middle line then fall to the other side. The inputs have not changed since the files were made. That makes this the likely cause; I could not run the old machine to prove it.
- **What I rely on reproduces exactly:** `headfit.ts`, `cover.ts`, `structure.ts`, `export-notched.ts` and `second-brain.ts`.
- **Proposed fix, not made:** compare numbers with a tolerance of 0.000002, round drawing positions before writing them, and break ties with a fixed margin of 1e-9. Then regenerate the three once.

## 9. Decisions needed

1. **Module corners:** round them to 2 mm, or accept a 0.9 mm gap.
2. **Finger room:** adopt the shift of up to 1 mm, or accept 1.3 mm and a catch that is dragged from the front.
3. **Lowered temples:** keep them after a trial shell has been worn, or go back to today's rim with 30 modules.
4. **Release of purchases** for the trial shell.
5. **Seven boards or eight.** Seven leaves 1.2 mm on the 50 mm rule and one spare place. Eight leaves 6 mm and none.
6. **Wiring node and EEG board** at 60 × 18 mm. The wiring review must agree.
7. **The two conditional parts** in the lighter set: EMC and Safety.

## 10. Weakest points

- **The gap and the rear strip have nothing to spare.** Any growth of the module breaks the layout.
- **A fingertip does not fit** beside 12 sockets' catches at the face.
- **The 1.2 mm margin on the traces** is on a planned path. A real layout may use it up.
- **The post springs' and frame's stiffness** come from a beam model with a judged modulus and judged joints.
- **Heat at the rear** under the head board is not calculated.
- **The people are modelled**, from published sizes. Nobody has worn anything.

## 11. Values without a source

For the unjustified-choices register, if this design is adopted.

- **Boards:** plate 39 mm across, tongue to 20.9 mm, 1 mm trace clearance, 55 % fill limit.
- **Layout, taken over from the study:** 5 mm from module to rim, 1 mm between modules.
- **Frame:** walls, skin and ribs 0.7 mm; ribs 12 mm; floor half open; 12 screws; joints at 30 % as the bad case.
- **Stiffness and loads:** nylon 5,500 MPa, carbon 50,000 MPa; 45 N push and 200 g shock, both from the 40 mm design.
- **Trial shell:** wall 3 mm, pad seat 1 mm, outlines 0.5 mm; soft edge 6 mm high, 8 mm lap, 1.5 mm step, 40 Shore A, gives 2 mm.
- **Entry and places:** "easy" at 0.5 mm of press, from headfit; the places of the dial and the ear cup mounts.

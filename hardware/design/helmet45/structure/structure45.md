# The helmet structure for 31 modules of 45 mm

**Status:** Working draft, 2026-12-30. Calculated, not built, weighed or worn. Not a controlled document.

**Basis:** One flat 45 mm hexagon, 14 mm deep, for every socket, lit as a whole, without pie slices ([PROGRAM_PLAN.md](../../PROGRAM_PLAN.md)). The places come from [two-shapes](../../two-shapes/two-shapes.md), case "new rim: hex45". The rim with lowered temples is that of [brain-cover.md](../../brain-cover/brain-cover.md). Pocket, key, contacts and post come from [interface.json](../module/interface.json), version 2, and [module.md](../module/module.md). The build of the shell follows [structure.md](../../structure/structure.md) with the lighter parts of [lighter-2.md](../../lighter-2/lighter-2.md), set (a).

**Files:** six generators, each with `--check`, each under 30 s. Run them in this order, because each reads the ones before it. [boards.ts](boards.ts) with [routes.ts](routes.ts) makes [boards45.json](boards45.json). [layout.ts](layout.ts) with [plan.ts](plan.ts) makes [layout45.json](layout45.json). [verify.ts](verify.ts) makes [layout45-check.json](layout45-check.json), the second method. [structure.ts](structure.ts) makes [structure45.json](structure45.json). [shell.ts](shell.ts) makes [trial-shell45.json](trial-shell45.json) and three STL files. [drawings.ts](drawings.ts) makes the five drawings.

**(J)** marks a judgement: a value I chose, with no source.

## 1. Results

- **31 modules fit.** They light 59.2 / 56.7 / 52.9 % of the brain area within reach, on the small, median and large head. A second method gives 59.7 / 57.1 / 53.4 %.
- **16 modules make the standard fit.** They serve the same ten protocols as today's 20.
- **One check fails: the gap between modules.** It is 1.0 mm only if the module's corners are rounded by 2 mm. The module allows 1 mm at most, and then it is 0.9 mm at the tightest (§2).
- **Seven controller boards on seven frame pieces.** The longest sensitive trace is 48.0 mm against the 50 mm rule. Every board needs two analogue areas (§3).
- **The frame weighs 187 g**, against 240 g before, and is stiff enough on paper (§4).
- **The outside is 266 × 220 × 171 mm.** It was 270 × 224 × 173 with the 16 mm deep module.
- **The helmet weighs about 1,960 g worn** in the standard fit. That is under the 2,000 g ceiling and 260 g over the 1,700 g target.
- **The heat limit of 42 °C still refuses most protocols at full output.** The new layout does not change that (§5).
- **The lowered temples are easy to put on for 96 % of modelled heads** with a soft edge, and 93 % without (§6).

## 2. The 31 sockets

![Socket map](sockets.svg)

**Frame of reference.** Millimetres. The origin is midway between the shell's ear canals. **x forward, y to the wearer's right, z down.** This is right-handed. Heights in the text are −z. The centre lies on the inner face of the shell and the normal points out of the head.

**Key.** contacts = cut corner × normal. Seen from the head, the contacts are a quarter turn anticlockwise from the cut corner. For CAD, use (x, −y, −z), which is forward, **left**, up. Never (x, y, −z): that is a mirror image.

**Numbers are stable.** They run from front to back, left before right. Twins have mirrored places and mirrored contact sides. Their cut corners are *not* mirrored, so one module and one key fit both sides.

| No. | x, y, height | Twin | Board | Zone | Standard fit | Neighbours | Catch room |
|---|---|---|---|---|---|---|---|
| 1 | 102, -23, 72 | 2 | A | Frontal | yes | 2, 3, 7 | 7.1 |
| 2 | 102, 23, 72 | 1 | B | Frontal | yes | 1, 4, 8 | 7.1 |
| 3 | 78, -62, 71 | 4 | A | Frontal | yes | 1, 5, 7, 9 | 4.1 |
| 4 | 78, 62, 71 | 3 | B | Frontal | yes | 2, 6, 8, 10 | 4.1 |
| 5 | 39, -81, 54 | 6 | C | Frontal | yes | 3, 9, 15 | 9.6 |
| 6 | 39, 81, 54 | 5 | D | Frontal | yes | 4, 10, 16 | 9.6 |
| 7 | 75, -34, 110 | 8 | A | Frontal | yes | 1, 3, 9, 11, 12 | 7.4 |
| 8 | 75, 34, 110 | 7 | B | Frontal | yes | 2, 4, 10, 11, 13 | 7.4 |
| 9 | 42, -68, 98 | 10 | C | Frontal | yes | 3, 5, 7, 12, 15 | 5.9 |
| 10 | 42, 68, 98 | 9 | D | Frontal | yes | 4, 6, 8, 13, 16 | 5.9 |
| 11 | 54, 0, 133 | middle | E | Frontal, Motor / SMA | yes | 7, 8, 12, 13, 14 | 2.6 |
| 12 | 28, -41, 132 | 13 | A | Frontal, Motor / SMA | yes | 7, 9, 11, 14, 17 | 7.5 |
| 13 | 28, 41, 132 | 12 | B | Frontal, Motor / SMA | yes | 8, 10, 11, 14, 18 | 7.5 |
| 14 | 10, 0, 146 | middle | E | Frontal | yes | 11, 12, 13, 17, 18, 19 | 4 |
| 15 | -6, -78, 84 | 16 | C | Temporal | yes | 5, 9, 20 | 7.3 |
| 16 | -6, 78, 84 | 15 | D | Temporal | yes | 6, 10, 21 | 7.3 |
| 17 | -21, -43, 132 | 18 | A | Parietal | – | 12, 14, 19, 20, 22 | 6.5 |
| 18 | -21, 43, 132 | 17 | B | Parietal | – | 13, 14, 19, 21, 23 | 6.5 |
| 19 | -38, 0, 140 | middle | E | Parietal | – | 14, 17, 18, 22, 23 | 3.8 |
| 20 | -55, -63, 98 | 21 | C | Parietal | – | 15, 17, 22, 25, 27 | 3.8 |
| 21 | -55, 63, 98 | 20 | D | Parietal | – | 16, 18, 23, 26, 28 | 3.8 |
| 22 | -71, -25, 118 | 23 | E | Parietal | – | 17, 19, 20, 23, 24, 25 | 3.7 |
| 23 | -71, 25, 118 | 22 | E | Parietal | – | 18, 19, 21, 22, 24, 26 | 3.7 |
| 24 | -97, 0, 90 | middle | F | Occipital | – | 22, 23, 25, 26, 29 | 2.6 |
| 25 | -91, -44, 78 | 26 | F | Occipital | – | 20, 22, 24, 27, 30 | 3.6 |
| 26 | -91, 44, 78 | 25 | F | Occipital | – | 21, 23, 24, 28, 31 | 3.6 |
| 27 | -65, -73, 54 | 28 | C | Occipital | – | 20, 25, 30 | 4 |
| 28 | -65, 73, 54 | 27 | D | Occipital | – | 21, 26, 31 | 4 |
| 29 | -108, 0, 43 | middle | G | Occipital | – | 24, 30, 31 | 6.6 |
| 30 | -96, -47, 32 | 31 | G | Occipital | – | 25, 27, 29 | 6.8 |
| 31 | -96, 47, 32 | 30 | G | Occipital | – | 26, 28, 29 | 6.8 |

The exact vectors, and every zone name the protocols use, are in [layout45.json](layout45.json). Socket counts per zone: Frontal 14, Motor / SMA 3, Temporal 1 each side, Parietal 4 each side, Occipital 5 each side. Middle sockets count for both sides.

**Catch room** is the space for a fingertip beside the two catches. The module wants 2.5 mm. The least is 2.6, at sockets 11 and 24.

**The independent check** reads only the written file and measures the bodies again.

| Check | Wanted | Found | Result |
|---|---|---|---|
| Gap between modules, corners rounded 2 mm | 1.0 | 1.0 | passes, nothing to spare |
| Gap, corners rounded 1 mm, as the module allows | 1.0 | 0.9; six pairs are under 1.0 | **fails** |
| Gap, sharp corners | 1.0 | 0.7; twelve pairs are under 1.0 | fails |
| Room for a shared pocket wall, 2 mm deep and more | 1.3 | 1.9 to 2.2 | passes |
| Module to rim | 5.0 | 5.7 | passes |
| Empty strip at the rear | 0 | touches, 0.1 mm over | passes by rounding only |
| Farthest pocket corner to the shield | 0 | 1.0 mm left, socket 30 | passes |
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
| A | 1, 3, 7, 12, 17 | 48.0 | 7, 12 | 191 × 148 | 207 |
| B | 2, 4, 8, 13, 18 | 48.0 | 8, 13 | as A, mirrored | 207 |
| C | 5, 9, 15, 20, 27 | 47.5 | 9, 20 | 173 × 142 | 120 |
| D | 6, 10, 16, 21, 28 | 47.5 | 10, 21 | as C, mirrored | 120 |
| E | 11, 14, 19, 22, 23 | 43.9 | 11, 19 | 196 × 104 | 146 |
| F | 24, 25, 26 | 40.1 | 24, 25 | 55 × 148 | 99 |
| G | 29, 30, 31 | 46.5 | 30, 31 | 56 × 163 | 43 |

- **The rule** is `SH2-DRC-03`: the photodiode, temperature and analogue ground lines run at most 50 mm from the contacts to the amplifier. The path measured follows the plates and flex bridges, and keeps 1 mm clear of each post hole (J).
- **Two analogue areas per board are necessary.** With one, board F would reach 60 mm and G 84 mm. Each area serves at most four sockets, because a multiplexer takes eight photodiodes.
- **The margin is 2 mm.** These are planned paths, not a laid-out board.
- **Room on the plates.** Parts fill 33 % of the free area; the limit used is 55 %. Parts may be 2.9 mm tall near the middle and 1.5 mm at the corners. At the worst sizes about 0.9 mm less is left, so tall parts belong near the middle.
- **Supply.** A five-socket board drives 69 cm² of light. A six-socket board of the 40 mm design drove 64. The 24 V switch must carry about 9 % more current.
- **Spare positions.** The wiring node has eight places and seven are used. The eighth is also the way out: eight boards bring the longest trace to 43.7 mm. Six boards also stay at 48.0, but with six sockets each.
- **Not a spare:** the safety processor's pins allow about eight boards. A ninth would need a new pin plan.

## 4. Shell, frame and rim

![Section](section.svg)

![Rim from the side](rim-side.svg)

**The stack is 25.0 mm** from the light face to the outside. It was 27.0 with the deeper module. Order, from the head: module, frame floor at 14.75 to 16.25, controller board, cap and pad of the post, shield, carbon skins on foam, heat film. The shield and shell layers are unchanged. The module touches the shell only through its heat post.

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
| The same, joints between pieces at 30 % stiffness | 0.49 mm | 52 MPa |
| Whole helmet, 200 g shock | 0.26 mm | 41 MPa |

The larger sockets leave fewer walls: 31 instead of 34. That is where the 53 g are saved, together with the lighter nylon.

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
2. **Lowered temples:** keep them after a trial shell has been worn, or go back to today's rim with 30 modules.
3. **Release of purchases** for the trial shell.
4. **Seven boards or eight.** Seven leaves 2 mm on the 50 mm rule and one spare place. Eight leaves 6 mm and none.
5. **Wiring node and EEG board** at 60 × 18 mm. The wiring review must agree.
6. **The two conditional parts** in the lighter set: EMC and Safety.

## 10. Weakest points

- **The gap and the rear strip have nothing to spare.** Any growth of the module breaks the layout.
- **The 2 mm margin on the traces** is on a planned path. A real layout may use it up.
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

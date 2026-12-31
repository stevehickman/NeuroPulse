# The helmet structure for 31 modules of 45 mm

**Status:** Working draft, 2026-12-30. Calculated, not built, weighed or worn. Not a controlled document.

**Basis:** One flat 45 mm hexagon, 14 mm deep, for every socket, lit as a whole, without pie slices, held by catches that a tool releases ([PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8, "Tool catch"; [tool-catch.md](../tool-catch/tool-catch.md)). The places come from [two-shapes](../../two-shapes/two-shapes.md), case "new rim: hex45", with six sockets moved a little (§2). The rim with lowered temples is that of [brain-cover.md](../../brain-cover/brain-cover.md). Pocket, key, contacts and post come from [interface.json](../module/interface.json), version 4.2, and [module.md](../module/module.md). The build of the shell follows [structure.md](../../structure/structure.md) with the lighter parts of [lighter-2.md](../../lighter-2/lighter-2.md), set (a).

**Files:** six generators, each with `--check`, each under 30 s. Run them in this order, because each reads the ones before it. [boards.ts](boards.ts) with [routes.ts](routes.ts) makes [boards45.json](boards45.json). [layout.ts](layout.ts) with [plan.ts](plan.ts) makes [layout45.json](layout45.json). [verify.ts](verify.ts) with [way.ts](way.ts) makes [layout45-check.json](layout45-check.json), the second method. [structure.ts](structure.ts) makes [structure45.json](structure45.json). [shell.ts](shell.ts) makes [trial-shell45.json](trial-shell45.json) and three STL files. [drawings.ts](drawings.ts) makes the five drawings.

**(J)** marks a judgement: a value I chose, with no source.

## 1. Results

- **31 modules fit.** They light 59.2 / 56.7 / 52.9 % of the brain area within reach, on the small, median and large head. A second method gives 59.7 / 57.0 / 53.4 %.
- **16 modules make the standard fit.** They serve the same ten protocols as today's 20.
- **Every check passes.** The least gap between modules is 0.9 mm, which is accepted (plan §8).
- **The release tool fits at every socket.** Its blade clears the neighbours by 1.3 mm or more.
- **Any module comes straight out in any order,** past seated neighbours, with 0.3 mm to spare (§2).
- **Seven controller boards on seven frame pieces.** The longest sensitive trace is 47.6 mm against the 50 mm rule. Every board has two analogue areas (§3).
- **The frame weighs 187 g**, against 240 g before, and is stiff enough on paper (§4).
- **The outside is 266 × 220 × 171 mm.**
- **The helmet weighs about 1,960 g worn** in the standard fit. That is under the 2,000 g ceiling and 260 g over the 1,700 g target.
- **The heat limit of 42 °C still refuses most protocols at full output.** The new layout does not change that (§5).
- **The lowered temples are easy to put on for 96 % of modelled heads** with a soft edge, and 93 % without (§6).

## 2. The 31 sockets

![Socket map](sockets.svg)

**Frame of reference.** Millimetres. The origin is midway between the shell's ear canals. **x forward, y to the wearer's right, z down.** This is right-handed. Heights in the text are −z. The centre lies on the inner face of the shell and the normal points out of the head.

**Key.** contacts = cut corner × normal. Seen from the head, the contacts are a quarter turn anticlockwise from the cut corner. For CAD, use (x, −y, −z), which is forward, **left**, up. Never (x, y, −z): that is a mirror image.

**Numbers are stable.** They run from front to back, left before right. Twins have mirrored places and mirrored contact sides. Their cut corners are *not* mirrored, so one module and one key fit both sides.

| No. | x, y, height | Twin | Board | Zone | Standard fit | Neighbours | Tool clear by, mm | Room at hook, mm |
|---|---|---|---|---|---|---|---|---|
| 1 | 102, -23, 72 | 2 | A | Frontal | yes | 2, 3, 7 | 3.8 | 5.8 |
| 2 | 102, 23, 72 | 1 | B | Frontal | yes | 1, 4, 8 | 3.8 | 5.8 |
| 3 | 78, -62, 71 | 4 | A | Frontal | yes | 1, 5, 7, 9 | 4.1 | 6.5 |
| 4 | 78, 62, 71 | 3 | B | Frontal | yes | 2, 6, 8, 10 | 4.1 | 6.5 |
| 5 | 39, -81, 54 | 6 | A | Frontal | yes | 3, 9, 15 | 8.2 | 10.2 |
| 6 | 39, 81, 54 | 5 | B | Frontal | yes | 4, 10, 16 | 8.2 | 10.2 |
| 7 | 75, -34, 110 | 8 | C | Frontal | yes | 1, 3, 9, 11, 12 | 4.4 | 8.6 |
| 8 | 75, 34, 110 | 7 | C | Frontal | yes | 2, 4, 10, 11, 13 | 4.4 | 8.6 |
| 9 | 42, -68, 98 | 10 | A | Frontal | yes | 3, 5, 7, 12, 15 | 4.5 | 6.6 |
| 10 | 42, 68, 98 | 9 | B | Frontal | yes | 4, 6, 8, 13, 16 | 4.5 | 6.6 |
| 11 | 54, 0, 133 | middle | C | Frontal, Motor / SMA | yes | 7, 8, 12, 13, 14 | 1.3 | 4.2 |
| 12 | 28, -41, 132 | 13 | D | Frontal, Motor / SMA | yes | 7, 9, 11, 14, 17 | 3.9 | 8.6 |
| 13 | 28, 41, 132 | 12 | E | Frontal, Motor / SMA | yes | 8, 10, 11, 14, 18 | 3.9 | 8.6 |
| 14 | 10, 0, 146 | middle | F | Frontal | yes | 11, 12, 13, 17, 18, 19 | 2.1 | 5.1 |
| 15 | -6, -78, 84 | 16 | A | Temporal | yes | 5, 9, 20 | 6 | 7.9 |
| 16 | -6, 78, 84 | 15 | B | Temporal | yes | 6, 10, 21 | 6 | 7.9 |
| 17 | -21, -43, 132 | 18 | D | Parietal | – | 12, 14, 19, 20, 22 | 4.7 | 7.1 |
| 18 | -21, 43, 132 | 17 | E | Parietal | – | 13, 14, 19, 21, 23 | 4.7 | 7.1 |
| 19 | -38, 0, 140 | middle | F | Parietal | – | 14, 17, 18, 22, 23 | 2.1 | 4.9 |
| 20 | -55, -63, 98 | 21 | D | Parietal | – | 15, 17, 22, 25, 27 | 1.4 | 5.1 |
| 21 | -55, 63, 98 | 20 | E | Parietal | – | 16, 18, 23, 26, 28 | 1.4 | 5.1 |
| 22 | -71, -25, 118 | 23 | F | Parietal | – | 17, 19, 20, 23, 24, 25 | 2 | 4.6 |
| 23 | -71, 25, 118 | 22 | F | Parietal | – | 18, 19, 21, 22, 24, 26 | 2 | 4.6 |
| 24 | -97, 0, 90 | middle | F | Occipital | – | 22, 23, 25, 26, 29 | 1.8 | 3.8 |
| 25 | -91, -44, 78 | 26 | D | Occipital | – | 20, 22, 24, 27, 30 | 1.5 | 4.2 |
| 26 | -91, 44, 78 | 25 | E | Occipital | – | 21, 23, 24, 28, 31 | 1.5 | 4.2 |
| 27 | -65, -73, 54 | 28 | D | Occipital | – | 20, 25, 30 | 2 | 5.1 |
| 28 | -65, 73, 54 | 27 | E | Occipital | – | 21, 26, 31 | 2 | 5.1 |
| 29 | -108, 0, 43 | middle | G | Occipital | – | 24, 30, 31 | 5.3 | 7.4 |
| 30 | -96, -47, 32 | 31 | G | Occipital | – | 25, 27, 29 | 1.6 | 5.6 |
| 31 | -96, 47, 32 | 30 | G | Occipital | – | 26, 28, 29 | 1.6 | 5.6 |

The exact vectors, and every zone name the protocols use, are in [layout45.json](layout45.json). Socket counts per zone: Frontal 14, Motor / SMA 3, Temporal 1 each side, Parietal 4 each side, Occipital 5 each side. Middle sockets count for both sides.

**Tool clearance** is the least distance from the tool's blade to a neighbour while it goes in, at the worse of the socket's two slots. About 1 mm is wanted. **Room at the hook** is measured 5.5 mm behind the window. With 2.6 mm two facing hooks can share a wall.

**How the turns were chosen.** Only turns with 1.15 mm or more at the blade and 2.6 mm at the hook were allowed. Every socket has at least one. Among them the search took short traces.

- **The least clearance is 1.3 mm,** at socket 11.
- **All twins have mirrored contact sides,** which the independent check tests.

**The way out.** Neighbours lean toward each other at the head side, so a module gets closer to them as it is drawn out. In the last issue 30 met 27, and 31 met 28, by 0.3 mm; 26 just touched 21. Three pairs of twins were moved:

| Sockets | Moved by, mm | Turned by |
|---|---|---|
| 20, 21 | 0.22 | 0.3° |
| 25, 26 | 0.06 | 0.2° |
| 30, 31 | 0.18 | 3.1° |

- **Every way out now has 0.3 mm or more** with both modules in the middle of their play. The play itself, 0.3 mm each side, comes on top.
- **At the worst sizes it still passes.** If the neighbour sits 0.3 mm nearer and both are 0.1 mm too large, the module must use its own play, and 0.1 mm is left.
- **Under 0.6 mm,** so they can touch if the module is drawn out leaning on its neighbour: 4 past 2, 26 past 21 (0.31) · 25 and 26 past 24, 31 past 28 (0.32) · 30 past 27 (0.33) · 14 past 12 (0.38) · 8 past 11, 24 past 29 (0.49) · 23 past 24 (0.50) · 9 past 5, 10 past 6 (0.52) · 7 past 11 (0.58). To give these 0.6 too, nearly every socket would have to move, by up to 0.5 mm. Not done.
- **The tool passes with more room:** 1.4 mm at its blades. The handle, post, cap and open leaves stay inside the module's outline.
- **Tilting is not in the check.** The module must come out straight.

**For the test piece use sockets 25, 27 and 30,** or their twins 26, 28 and 31. Each has a slot that faces another of the three: 25 toward 30 with 1.5 mm, 30 toward 27 with 1.6, 27 toward 25 with 2.0. The gap between 25 and 30 is 0.91 mm, now the least on the helmet, and 30 past 27 is one of the tightest ways out. Socket 27 has not moved; 25 and 30 have.

**The independent check** reads only the written file and measures the bodies again.

| Check | Wanted | Found | Result |
|---|---|---|---|
| Gap between modules, corners rounded 1 mm | 0.9 | 0.91 | passes |
| Tool blade to the nearest neighbour | about 1 | 1.3 | passes |
| Way out, past every seated neighbour | 0.3 | 0.31 | passes |
| Room at the hook | 2.6 | 3.8 | passes |
| Room for a shared pocket wall, 2 mm deep and more | 1.3 | 2.1 | passes |
| Module to rim | 5.0 | 5.7 | passes |
| Empty strip at the rear | 0 | touches | passes, nothing to spare |
| Farthest pocket corner to the shield | 0 | 0.9 mm left, socket 30 | passes |
| Cover under light, against the study | same | up to 0.5 points higher | agrees |
| Twins, contact sides and key | exact | exact | passes |

- **A flat window on a curved head** leaves its corners up to 4.8 mm from the inner face (socket 7). A wider flat module makes this larger than before.

**No two modules overlap.** Asked again by the principal, 2026-12-31, and checked by a third, separate method: [overlap.py](overlap.py) builds all 31 as solid bodies from the stored places and measures every pair ([overlap.json](overlap.json)). The least gap is 0.82 mm with sharp corners, between 24 and 29; with corners rounded as drawn it is 0.9. The pockets stay 1.3 mm or more apart, and one shared wall needs 0.7. If two neighbours are both 0.1 mm oversize and pushed together through all their 0.3 mm of play, about 0.1 mm is left.

## 3. Frame pieces and controller boards

![Frame pieces and boards](boards.svg)

**Each board sits on its own frame piece**, so a board can be tested and replaced with its sockets. The seven pieces join at the ribs and screw to the shell at the rim.

| Board | Sockets | Longest trace, mm | Analogue areas on sockets | Outline laid flat, mm | Tail, mm |
|---|---|---|---|---|---|
| A | 1, 3, 5, 9, 15 | 47.6 | 1, 9 | 188 × 94 | 195 |
| B | 2, 4, 6, 10, 16 | 47.6 | 2, 10 | as A, mirrored | 195 |
| C | 7, 8, 11 | 39.7 | 7, 8 | 75 × 129 | 299 |
| D | 12, 17, 20, 25, 27 | 45.5 | 12, 20 | 201 × 106 | 102 |
| E | 13, 18, 21, 26, 28 | 45.5 | 13, 21 | as D, mirrored | 102 |
| F | 14, 19, 22, 23, 24 | 43.9 | 14, 24 | 189 × 102 | 100 |
| G | 29, 30, 31 | 46.8 | 30, 31 | 55 × 163 | 43 |

- **Why this grouping.** It has the shortest worst trace found. Two others were weighed. One, at 48.1 mm, has more compact boards, but its two front boards carry six sockets each, which is a fifth more current. The last issue's grouping, at 48.8 mm, has a longest board of 169 mm in place of 201 and little else to gain. Neither is clearly simpler.
- **The rule** is `SH2-DRC-03`: the photodiode, temperature and analogue ground lines run at most 50 mm from the contacts to the amplifier. The path measured follows the plates and flex bridges, and keeps 1 mm clear of each post hole (J).
- **Two analogue areas per board are necessary.** With one, board C would reach 78 mm and board G 73. Each area serves at most four sockets, because a multiplexer takes eight photodiodes.
- **The margin is 2.4 mm,** on boards A and B. These are planned paths, not a laid-out board.
- **Room on the plates.** Parts fill 33 % of the free area; the limit used is 55 %. Parts may be 2.8 mm tall near the middle and 1.4 mm at the corners. At the worst sizes about 0.9 mm less is left, so tall parts belong near the middle.
- **Supply.** A five-socket board drives 69 cm² of light. A six-socket board of the 40 mm design drove 64. The 24 V switch must carry about 9 % more current.
- **Spare positions.** The wiring node has eight places and seven are used. The eighth is also the way out if a real layout needs it: eight boards bring the longest trace to 43.8 mm. Six boards fail: 56.7 mm in this search.

## 4. Shell, frame and rim

![Section](section.svg)

![Rim from the side](rim-side.svg)

**The stack is 25.0 mm** from the light face to the outside. It was 27.0 with the deeper module. Order, from the head: module, frame floor at 14.85 to 16.35, controller board, cap and pad of the post, shield, carbon skins on foam, heat film. The shield and shell layers are unchanged. The module touches the shell only through its heat post. The floor starts 0.1 mm behind the module's back, because the module hangs on its hooks with that much play.

**The pocket for the tool catch.** On each catch flat two ledges stand 0.15 mm in from the wall, from 1.9 to 5.5 mm deep. The middle 6.6 mm between them is open for the tool. Behind the ledges the wall is 1.5 mm thick, with a recess for the hooks, and is 0.7 again from 8.1 mm. The module's two slots are 6 mm wide. The same pocket takes a later module with a 1.5 mm border.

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
| The same, joints between pieces at 30 % stiffness | 0.50 mm | 36 MPa |
| Whole helmet, 200 g shock | 0.29 mm | 42 MPa |
| Wall at the hook recess, the same shock, 38 N a leaf | – | 44 MPa |

The new ledges leave the frame as stiff as before. The model leaves out the thicker wall, which only helps. At the recess the wall is 0.85 mm; the hooks press on the ledges with 22 MPa at the worst sizes.

**Places at the rear.**
- **On the head, always:** the main processor, the safety processor, the power cut-off and every enable line. They sit on the head board: outside the shield, at the back, in two halves of 48 × 62 mm. Nothing here moves them to the clothing or the hub.
- The head board covers the outside of sockets 29 to 31. None is in the standard fit. With all 31 filled, their heat has to pass beside the board. **This is not calculated.**
- **The wiring node and the EEG board must change shape.** The middle rear pocket ends 19.5 mm above the ear canals. The boards must be 60 × 18 mm, not 60 × 20, and sit 10 mm high. The parts need 1,956 mm²; two sides of 60 × 18 give 2,160.
- The dial is outside on the rear rim. The net plug is inside, right of the middle. The cable enters in the middle, below the mu-metal.
- The reserved hang point moves 10 mm forward, to x = −21, so that it clears every heat insert by its own size.

**Four air openings, 40 mm across,** two at the front and two at the upper rear ([vents45.md](../vents/vents45.md)), from 2026-12-31. The first shell has solid patches there and no holes. They add about 15 g, not in the masses below.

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

**Putting it on.** The method is that of [headfit](../../checks/headfit-report.md): 240 modelled people, hair 1.3 mm, helmet tilted back as it goes on.

| Temples at 18 mm | Easy | Up to 2 mm of press | Up to 4 mm |
|---|---|---|---|
| Hard all round | 93 % | 98 % | 100 % |
| Soft temple edge that gives 2 mm (J) | 96 % | 98 % | 100 % |

- **"Easy"** means that the hard rim presses 0.5 mm or less. The soft edge may press 2 mm more.
- **Not in the model:** spectacle arms, goggles arms, hair worn up, and ears pushed forward. All of them pass the lowered temple. The trial shell has to show them.

## 7. If the lowered temples fail

Today's rim takes 30 modules of the same kind ([two-shapes](../../two-shapes/two-shapes.md), case "today rim: hex45"). The module and pocket stay. The socket map, frame pieces and boards must be drawn again. So **no board should be laid out before the trial shell has been worn.**

## 8. Why three older checks fail

`surface.ts`, `packing.ts` and `two-size.ts` fail their `--check` by last-digit differences only: a shape factor off by 0.000001, 20 zone counts off by one for modules exactly on the middle line, and one label position. Nothing here depends on them. The likely cause is a different machine or program version. **Proposed fix, not made:** compare with a tolerance of 0.000002, round drawing positions, and break ties with a fixed margin.

## 9. Decisions needed

1. **Lowered temples:** keep them after a trial shell has been worn, or go back to today's rim with 30 modules.
2. **Release of purchases** for the trial shell.
3. **The two conditional parts** in the lighter set: EMC and Safety.

The wiring review still has to agree to the wiring node and EEG board at 60 × 18 mm.

## 10. Weakest points

- **The gap and the rear strip have nothing to spare.** Any growth of the module breaks the layout.
- **The ways out have 0.3 mm to spare,** on paper. The test piece has to show it.
- **The hook recess leaves 0.85 mm of wall.** A print or a mould has to show that it fills and holds.
- **The 2.4 mm margin on the traces** is on a planned path. A real layout may use it up.
- **The post springs' and frame's stiffness** come from a beam model with a judged modulus and judged joints.
- **Heat at the rear** under the head board is not calculated.
- **The people are modelled**, from published sizes. Nobody has worn anything.

## 11. Values without a source

For the unjustified-choices register, if this design is adopted.

- **Boards:** plate 39 mm across, tongue to 20.9 mm, 1 mm trace clearance, 55 % fill limit; 1.15 mm wanted at the tool's blade.
- **Layout, taken over from the study:** 5 mm from module to rim. The 0.9 mm gap is the principal's decision. 0.3 mm to spare on the way out is the coordinator's figure.
- **Frame:** walls, skin and ribs 0.7 mm; ribs 12 mm; floor half open; 12 screws; joints at 30 % as the bad case.
- **Stiffness and loads:** nylon 5,500 MPa, carbon 50,000 MPa; 45 N push and 200 g shock, both from the 40 mm design.
- **Trial shell:** wall 3 mm, pad seat 1 mm, outlines 0.5 mm; soft edge 6 mm high, 8 mm lap, 1.5 mm step, 40 Shore A, gives 2 mm.
- **Entry and places:** "easy" at 0.5 mm of press, from headfit; the places of the dial and the ear cup mounts.

# Test piece for the 45 mm module with the tool catch

**Status:** Working draft, 2026-12-30. Calculated from the solids. Nothing has been printed or measured. Not a controlled document.

**Nothing here is printed or ordered before the principal releases purchases.**

**Basis:** [interface.json](../module/interface.json) version 4.1, [module.md](../module/module.md) §7, [layout45.json](../structure/layout45.json), [easy-swap.md](../easy-swap/easy-swap.md). The finger piece uses the frozen files in `finger-catch/`. **(J)** marks a judgement: a value I chose, with no source.

**Files:** [drawing](test-piece45-drawing.svg), [results.json](results.json), [list for later](test-piece45-list.csv), `stl/`, `step/`. `make.py` writes them. `checks.py --check` rebuilds and compares, in about 85 seconds.

## 1. In short

- **Two test pieces and one tool.** One frame with three real sockets for the tool catch. One small frame with the old finger catch, to compare by hand.
- **The first job is to measure two forces:** pushing the tool in, and pressing a module home. Both rest on a friction of 0.2, which is a guess.
- **All automatic checks pass,** with the leaf changed at one place (section 7).
- **Four faults in the inputs need an answer** before the module is drawn again. They are in section 7.
- **Do it in two rounds.** Round 1 is all printed, tool included. Buy milled leaves and steel blades only if round 1 passes.

![Assembled](views/assembled.png)

**Why sockets 25, 27 and 30:** the tool has the least room on the whole helmet at 25. All three are neighbours of each other.

| Socket | Tool to the nearest neighbour, mm | Used for |
|---|---|---|
| 25 | 1.2 | Full dummy: post, cap, contacts, 21.9 g |
| 30 | 1.6 | Light dummy |
| 27 | 2.0 | Blank |

Gaps between modules: 0.98 at 27 and 30, 1.02 at 25 and 30, 2.05 at 25 and 27.

## 2. The pieces

![Exploded](views/exploded.png)

| Piece | Number | What it is for |
|---|---|---|
| Frame | 1 | Three pockets, true inside. **At the catches the wall is the real one:** 0.7, and 0.85 behind the hooks. Elsewhere it is 1.6 |
| Module body and face plate | 2 each | Real outline, border, slots, back, and the space for dirt. The plate stands for the window |
| Blank | 1 | Neighbour, also tried in every socket |
| Leaf, printed / acetal | 8 / 12 | Two screws hold each leaf, so it can be changed. Six printed are used; four acetal, the rest are for breaking |
| Trial tool, printed in one piece | 2 | Round 1 |
| Tool handle and two steel blades | 1 set | Round 2. A 0.9 mm hex key is the backup |
| Pull plate, block for one leaf | 2, 4 | The stuck-module trial |
| Post, cap, landing bridge | 1 each | The bridge is the inside of the shell |
| Contact carrier, pad plate, shims, witness block | 1, 1, 10, 1 | 20 real contacts; ink block for the wrong turns |
| Finger frame, body, face, leaves | 1, 1, 1, 4 | A copy of socket 25 as it was turned for fingers, with its tight neighbour fixed beside it |
| Pocket gauge, old 40 mm outline | 1 each | Pocket size; mix-up test |

## 3. The tool, in ones and twos

1. **Printed trial tool:** one piece, smooth tough resin. The tip is 1.1 mm shorter than the steel one, because a printer cannot make the last 0.3 mm. Good for fit. Its forces do not count: resin rubs differently.
2. **Best real blades:** two pieces cut by wire (wire erosion) from 316 plate, **5.0 mm thick**. The plate's thickness becomes the blade's width. So shank, step, tip and slope come from one cut, and no thin strip has to be bent or built up. Send `step/tool-blade.step`. If the maker cuts the nib 5 wide, file it to 3.
3. **By hand:** 0.65 mm stainless strip, 5 wide. Solder on shims until the tip is 0.92 and the nib 0.15 higher. File the 10° slope. Solder a 1.2 mm step on. Feeler-gauge strip has the right thickness but is often another steel: fine on the bench, not in the helmet.
4. **Handle:** glue each blade in its groove and add one M2 screw. The blade's end rests on the groove's end, so the push does not load the glue.
5. **Then:** break all sharp edges and hold a magnet to both blades. They must not stick.

## 4. Printing and putting together

- **Nylon powder print** for the frames, bodies, leaves and handle. Least wall 0.70, at the maker's usual limit: ask first. **Smooth resin** for the carrier, gauge, trial tool and finger leaves.
- **Prints vary by about 0.2 mm (J).** The tool has 0.13 to spare in its slot and the catch flat 0.15 at the ledge. Expect to file. File the print, not the design.
- **The acetal leaf has a nose only 0.2 thick** (0.3 measured straight across), as in the design. Ask the maker. If it is refused, leave the nose out: the hook does not need it, the tool's lead-in does.

1. Clear all powder. Drop the gauge into each socket. Screw the leaves in with M1.6 × 3. They must spring freely.
2. Full dummy: post into the ring, spring, cap, two pins through the slots, soft pad on the cap. Knead 8.6 g of clay round the post, 8 mm behind the face. Check 21.9 g. Knot a cord through the two holes. Glue the face plate in with epoxy.
3. Glue the pad plate in, copper outward, 0.25 proud, and the seat disc 0.15 lower. Glue 20 contacts into the carrier. Screw it behind socket 25 with **five** shims, then the bridge.

## 5. The tests

All pass criteria marked (J) are mine or module.md's. Stop and report if test 2, 4 or 8 fails.

### Fit and safety

| # | Do this | Pass |
|---|---|---|
| 1 | **Right turn.** Cut corner to the dot. Dummies and blank, every socket | Both catches click. A 0.1 feeler shows the play |
| 2 | **Wrong turns.** Witness block on, inked. All five wrong turns, pressed with 45 N (J), then leant and twisted hard | Never latches. No ink up to 20° of lean. Above that, **record the angle**: plastic is expected to touch from about 24° |
| 3 | **Hold.** Pull the cord with 34 N for a minute | Stays in. That puts 26 N on one hook: 16 at worst and 10 for hair |
| 4 | **Thin wall.** Before any load, hold a lamp behind each of the 12 hook recesses and measure the wall. After tests 5 to 8, look again | No hole or gap. 0.85 ± 0.15 (J). Ledge edge sharp, no crack, no white line. This shows that the shape prints and holds here, **not** that the real plastic will |

### The two forces: the main purpose

Set the frame on a kitchen scale and zero it. Push straight down, slowly. Film the scale and read the highest value. Ten times each. Do it dry, then with one drop of skin oil on each hook and blade. Use the light dummy without post or contacts for row 6.

| # | Force | Printed leaf | Acetal leaf and steel blades | Friction 0.1 / 0.3 (acetal) |
|---|---|---|---|---|
| 5 | **Push on the U tool** to let go | 23 N | **29 N (3.0 kg)** | 19 / 40 N |
| 6 | **Press past the hooks,** no springs behind | 11 N | 14 N (1.4 kg) | 11 / 17 N |
| 7 | **Press home, full dummy** | about 17 N | **17 N (1.7 kg), 25 at worst** | not worked out |

- **Read the friction from rows 5 and 6.** Write down both, dry and oiled. They replace the guess of 0.2.
- **Pass (J):** row 5 at most 40 N and row 7 at most 25 N, dry and oiled.
- The first blade, with 20° and a square nib, needed 40 N. The new 10° blade brings that to 29. Zero the kitchen scale with the frame on it; use a luggage or bathroom scale above 5 kg.
- Also pull with a luggage scale on the tool's cord: how much does it take to lift the freed module?

### Hands, hair and dirt

| # | Do this | Pass |
|---|---|---|
| 8 | **Take out with the tool.** All sockets full. Ten people, dry and damp hands, each socket. Then the hex key | All ten within 10 s with the tool (J). Key, about 45 N a side: record |
| 9 | **Socket 30 beside 27.** Pull the module at 30 straight out while 27 is in | Comes out without catching. **Expected to be tight:** see section 7, point 3 |
| 10 | **Finger catch.** The same people, by nail. Ask which they prefer and why | Record only. The fixed neighbour is 1.4 mm from the tight cap |
| 11 | **Hair and dirt.** Five hairs across each hook and ledge, artificial skin oil, fine dust. Dry one day. Three times | Ten of ten come out with the U tool at 50 N or less, and with the key after wetting. No leaf cracks. Contacts still touch (module.md §7, J) |
| 12 | **Stuck module.** Slide a block behind one leaf from its open side. Wet, scrape, push the tool with up to 100 N | Record whether it opens. It is not expected to |
| 13 | **Bench step,** on that module. Glue the pull plate to the face, cord through the bar, frame clamped. Pull straight with a scale to 25 kg. **Wear goggles** | Lets go. Expected 160 to 170 N with free leaves, more with the blocked one. Only leaves break; ledge and wall stay whole. Stop at 250 N (J) |
| 14 | **100 swaps** of one dummy with the tool, then tests 3, 5 and 7 again | Test 3 passes. Forces within a quarter of before (J). No white line on a leaf |

### Contacts, cap and mix-up

| # | Do this | Pass |
|---|---|---|
| 15 | Meter from contact 6 to each other one, with five shims, then ten, then one | Five: all 20 close. Ten: all but the seat contact, 19, must. One: the dummy still latches |
| 16 | Press in slowly, watch 1 and 19 | 19 closes last, ten of ten |
| 17 | Push the cap by hand, then latch the dummy | Slides 1.4 in and 1.5 out. Touches the bridge all round |
| 18 | Old 40 mm outline, all six turns, frame turned over | Goes in, falls out. Nothing holds it |

**If something fails.** Tool jams in the slot: file the slot, then measure it. Force too high: polish the blades, then try a slippery coating. Hook drags on the ledge: see section 7, point 2. Ink below 20°: tell Safety.

## 6. What the checks found

| Check | Result |
|---|---|
| All parts together, right turn, leaves shut and open | No overlap |
| Blades and hex key on their way in and out, three sockets | Free of frame, module and neighbours: 1.19, 1.57 and 1.98 mm |
| Blade end to the seal lip, the leaf's foot, the pins | 1.6, 1.5 and 5.6 mm. Pins with the module pressed home, moved 0.3 and leant 2.6°: 4.8 |
| Handle, tool fully in | 5.4 mm or more from any neighbour |
| Hook on its ledge; clear of it with the tool | Holds 0.50. Front edge clears by 0.45, **back edge by 0.32** |
| Free behind the open leaf | 0.55 acetal, 0.30 printed |
| Frame floor | 14.85 to 16.35, as interface.json |
| Wall behind all 12 hook recesses, and beside them | 0.85, 0.70 |
| Five wrong turns pressed square, three sockets | All 15 stop at the mouth |
| Leant by 20, 22, 24, 26°: plastic to a pin | 1.6, 0.5, 0, 0 |
| The same for the gold pads | 3.9, 2.6, 2.2, 1.8. Interface.json: 2.1 at any lean |
| Finger piece | No overlap; room 1.4 at the face, layout 1.3 |
| Every part one closed solid, walls as its process needs | Pass. Walls are sampled |
| Leaf force, strain and folding load against module.json | Within 1 % |

## 7. Clashes in the inputs, not changed there

1. **The hooks hit the wall.** interface.json lets each hook start 3.0 mm from the middle, but the recess starts at 3.3. The hook would cut 0.3 mm into the plain wall, before the module's side play of 0.3. **My leaves start at 3.6,** which leaves 3.4 of each hook. The ledge then carries about 8 % less width.
2. **The hook's back edge clears by 0.32, not 0.45.** The open leaf leans, and module.md counts only the front edge. At the worst sizes 0.12 is left, and 0.02 with one hair. The hex key has 0.28 and 0.08: with a hair, nothing. **Suggested:** slope the hook's tip back by 0.15 over its 0.5 mm. The piece keeps the design's shape, so test 11 will show it.
3. **Module 30 cannot come straight out past 27,** nor 31 past 28. The sockets lean together. After 3 mm it needs 0.27 mm more room; its side play is 0.3 as drawn and less at the worst sizes. Next worst is 26 past 21, which just touches. **Way round:** take 27 or 28 out first. Here the rim-inward order helps.
4. **The new blade touches the leaf behind the ridge** by 0.03 mm once it is fully in. geometry.ts tests only the way in. Harmless, but its rule says "the ridge only".

## 8. What it cannot show

- **Splash.** The seal lip is not in this set, so module.md's splash test after the dirt test cannot be run here. It needs the moulded lips (T9).
- **Strength and life of the real frame and module.** Their plastics are not these. The heat path, light, drops and the contact travel at worst sizes are not covered either.
- **Whether weak hands can do it.** At 17 N and more a hand tool cannot reach the 1 N of [easy-swap.md](../easy-swap/easy-swap.md). The lever tool is not drawn here.
- **A fair force contest of the two catches.** The finger piece has printed leaves, 5.1 N a side against 6.3 in the design, and a thicker cap. Compare the grip, not the newtons.

## 9. My own choices (J), for the register

Hook start 3.6 · printed leaf 1.0 and 0.72 thick · walls 1.6 away from the catches · witness gap 1.0 · print spread 0.2 and 0.1 · pads as 2.0 discs · 45 N, 40 N, 250 N, 10 s, 10 people, 100 swaps · wall ± 0.15 · balance depth 8.3 · resin stiffness 2000 MPa · trial tool 1.1 shorter · the price ranges in the list.

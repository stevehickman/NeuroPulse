# 45 mm home light module: near-infrared and red, one flat hexagon

**Status:** working draft of 2026-12-30, interface version 4.2. Calculated, not measured. Not a controlled document. It changes no limit, no protocol and no controlled part list.

**Basis:** decisions of 2026-12-29 and 2026-12-30 in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8. One hexagon, 45.0 mm across flats, 14 mm deep, one cut corner, 2.5 mm border, the whole module lights together, catches that a tool releases.

**Files:** [interface.json](interface.json) for whoever draws the socket, [module.json](module.json), [module-parts.csv](module-parts.csv), six drawings below. `bun hardware/design/helmet45/module/module.ts --check` reproduces all of them in about 50 seconds. "Rated" is all the light divided by the 13.86 cm² light field.

## 1. In short

| Question | Answer |
|---|---|
| Does it fit in 45 × 14 mm? | Yes, with 71 LEDs on 75 places and 54 parts on the driver board |
| Heat path | 3.26 K/W against a target of 3.28. **There is almost no margin.** 3.57 if the three uncertain layers are half as bad again |
| Protocols that stay under 42 °C, typical LEDs | 5 at 25 °C, 3 at 30 °C. With the 2.5 °C design margin: 3 and **none** |
| Same, worst LEDs the maker may ship | **None**, at 25 or 30 °C. Two miss by 0.1 °C at 25 °C |
| Six worst neighbours, 1.7 W electrical each | 41.7 °C at 25 °C. **44.7 °C at 30 °C, over the limit** |
| Contacts | 20 are enough. 0.29 A each at both peaks, 0.43 A with one lost |
| Contact travel | 0.31 to 1.26 mm at worst, limits 0.30 and 1.27. It passes by 0.01 |
| Key | At a wrong turn no gold pad comes within 2.1 mm of a pin, at any lean. **Plastic can touch a pin** once the module is leant by about 24° |
| Taking it out | With a U-shaped tool, or a 0.9 mm hex key. No finger room needed. The hooks clear their ledge by 0.48 mm, 0.28 at worst |
| Bright spot | Over 400 mW/cm² for 9 protocols **if the border touches skin**. None from 3.7 mm away |
| Weight | 22 g a module, 18 to 29. 350 g for 16, 678 g for 31 |

## 2. Outline, key and turn

![Key, contacts and catches](key-and-catch.svg)

**Sizes, mm, module and pocket:** across flats 45.0 ± 0.1 and 45.6 · cut corner 23.5 ± 0.1 and 23.8 ± 0.1 from the middle, 8.6 wide · other corners sharp at 25.98, rounded by 1.0 at most, and 26.33 · depth 14, plus a 1.0 mm raised border toward the head.

**The turn, stated once.** Look from the head at the module's light side. Put the cut corner to the right. The contacts are at the top. That is a quarter turn **anticlockwise** from the cut corner. The catches are on the top and bottom flats.

- **As vectors:** n points out of the head, k to the cut corner, c to the contacts. In a right-handed frame, such as the layout files (x forward, y right, z **down**), **c = k × n**.
- **The trap:** x forward, y right, z **up** is left-handed. There it is **c = n × k**. The 40 mm `structure.ts` mixes the two; do not copy its line. **To test with:** at the crown, cut corner to the front, the contacts are toward the wearer's right.

**Wrong turns.** Pressed square, only turns within 1.5° of the right one go in. At any other the full corner overlaps the pocket by 2.0 mm, 1.4 at the worst sizes, and the module stops at the mouth. A module can also be leant and twisted so that one corner dips in. The search covers every lean up to 75°. It samples; it is not a proof. It leaves out the heat post, which can only stop the module sooner. Millimetres to the pin tips, least of all poses found:

| Turned by | 60° | 120° | 180° | 240° | 300° |
|---|---|---|---|---|---|
| Gold pad, at any lean | 2.1 | 4.5 | 6.2 | 3.6 | 3.0 |
| Plastic, up to 20° | 2.1 | 2.2 | 2.1 | 1.9 | 2.2 |
| Plastic, up to 24° | 0.1 | 0.1 | **−0.3** | 0.0 | 0.0 |

- **So the key does not keep plastic off the pins.** From about 24° a corner of the module can go through the opening in the floor and press a pin. It does keep gold off, by 2.1 mm at least. **A pin is not crushed.** The plastic stops on the 1.0 mm spacer after pushing the pin in by 1.26 mm at worst. The pin's stroke is 1.27, so 0.01 is left. A sideways push has not been worked out.

**No small guard restores a clear gap.** A wall round the contacts, 1.2 or 5 mm high, does not help: the corner goes in between. Nor did a taller ledge at the key in a first trial. The tool catch changes nothing here. Bars between the rows of pins should work, but need a new contact board and are not calculated.

**Open choice for Safety:** accept plastic on the pins, which I recommend, or ask for the bars. A pen or a fingertip can reach the same pins in an empty socket, so the power rule has to protect the user in either case.

**What protects the user electrically:**

- **24 V is off until every socket of the group reads "seated".** That is `REQ-SKT-02` in [NP-DRV-SHELL-002](../../../../docs/np_drv_shell_002.md) §6.1. It is formed in hardware and no software can override it. In no pose found can a wrongly turned module give the seated signal, because its pads do not reach the pins.
- **It is written, not built,** and unverified ([NP-FMEA-GEOM-001](../../../../docs/np_fmea_geom_001.md), FMEA-G03-02).
- **No controlled document holds 24 V back until the module is identified.** The same row says light modules are never authenticated. **3.3 V stays live on an open socket.** That question is with Safety (NP-DRV-SHELL-002 §6.1).

**An old 40 mm module drops into this pocket** at most turns, because the 45 mm pocket is almost as wide as the old module is from corner to corner. Never mix the two sizes in one helmet.

## 3. Inside

![Section](section.svg)

**The frame floor is at 14.85 to 16.35 mm.** The module hangs 0.1 mm in front of it. The boards behind it have 5.15 mm. Other sizes in depth are those of the 14 mm design at commit 6a8f15fa.

**Sizes, mm:** window 0.5 · light board 0.4, its front face 3.23 behind the window's face · heat plate 1.7 at the post, 0.4 at the rim · heat post 12 and sliding cap 18 across, 13.3 long, cap spring 3 N · driver board 0.5, at 8.5 to 9.0 deep · hole in the frame floor and controller board 19.4, and the largest cap that could ever fit is 20.9 · contact field 15.0 from the module's middle.

**A later 1064 module keeps its fit:** same outline, key, post, contacts, catches and depth. Its inside is not drawn.

## 4. Light

![Light board](light-board.svg)

- **35 near-infrared LEDs in 5 strings of 7, and 36 red in 3 strings of 12.** The parts are those of [tile.md](../../tile/tile.md).
- **75 places, not 80.** The rows are 3.80 mm apart and the largest LED body is 3.58. Closer rows would touch. 91 places do not fit. The other four places hold the two light sensors, the temperature sensor, the 70 °C cutoff and, since 2026-12-31, **the sensor on the window that reads the face** ([face-sensor.md](face-sensor/face-sensor.md)). It uses contact 20.
- **Room left:** 0.22 mm between the largest bodies, 0.38 mm of board at the catches, 1.1 mm at the cut corner.

Evenness is the least light over the most, 3.5 mm or more inside the edge of the field, one module alone.

| Window to skin, mm | Average, of rated | Near-infrared even | Red even | Brightest spot, of rated: near-infrared, red |
|---|---|---|---|---|
| 1.0, border touching | 0.84 to 0.86 | 39 % | 42 % | 1.32, **1.44** |
| 3.7, closest in the fit model | 0.72 to 0.75 | 60 % | 58 % | 0.98, 1.04 |
| 7.9, average | 0.58 to 0.61 | 62 % | 60 % | 0.76, 0.78 |

- **The 40 mm module gave** 38 and 28 %, 66 and 63 %, 66 and 73 % at the same gaps. The larger field loses more light at its corners. Even with one colour on every place it would reach only 60 % at 3.7 mm. So a better pattern cannot help much. Neighbours will lift the edges; that is not counted. Other LED counts tried are in module.json.

**Limits, copied and not changed**

- **Average:** 18 of the 19 protocols that use these two colours stay at or below 1 on the weighted sum. **Vascular Baseline stands at 2.59 and is refused.** The other 3 of the 22 use 1064 or 850 nm, which this module does not have.
- **Peak, as an average over the field:** the strongest protocol asks 322 mW/cm² against 400.
- **Peak, in the brightest 3.5 mm circle:** with the border on the skin, 426 near-infrared and **466 red**. Nine protocols pass 400 there. The rated level that keeps the spot at 400 is 303 and 277. At 3.7 mm nothing passes 400 (315 and 334).
- A person must decide where the peak is judged (`OI-HEXTILE-04`). Until then this is a report, not a verdict. Hair and reflections are left out.

## 5. Circuit and current

![Circuit](circuit.svg)

- **Current at 400 mW/cm²,** near-infrared and red: a string 105 and 113 mA; loss in each regulator 0.54 and 0.49 W. String volts, cold, 20.5 and 21.3, so 2.0 and 1.2 V of room under the lowest 24 V rail.
- **The highest-voltage LEDs the maker may ship** need 21.9 V, which fits, and 24.8 V, which **does not fit**. Then bridge two red LEDs, or order a voltage group.
- **Feed:** 0.86 A with both colours at the peak, against 0.66 A for 40 mm. That is 0.29 A in each of three contacts and 0.43 A with one lost. The interface list allows 0.35 and 0.52, and the pin is rated far above both. **45 mm needs no more contacts.** With the worst LEDs it would be 0.55 A with one contact lost, just over that list.
- **One string open** leaves 80 % of the near-infrared or 67 % of the red, and evenness falls to 31 to 48 %. The module must stop and report. The others must not be raised to make up for it.
- **Eight sense voltages, two more than before.** The processor's pin map is not closed (`OI-FWTILE-01`). Both amplifier chips are full. Averaging limiter: `OI-HEXTILE-30`. Emitter choice: `OI-HEXTILE-02`.

![Driver board](driver-board.svg)

**There is plenty of room:** the parts need about 204 mm² and 915 are free. The tallest part is 2.5 mm and has 3.2. Only a placement was made. No tracks are routed, and the way the pads join the driver board is not drawn.

## 6. Heat

**The path adds up to 3.26 K/W** from the light board to the graphite. The largest parts: post 0.60, plate 0.44, crowding round the insert 0.39, sliding cap 0.33, soft pad 0.33, insert 0.26. The three uncertain layers add 0.61. All layers, and the posts compared, are in module.json.

**A heavier post buys very little.** 3.3 g more a module (post 15, plate 2.0) lowers the face by 0.2 °C. No post tried brings Cassano back at 30 °C. The adopted 11 mm post unchanged would lose Maiello. **All of it needs the plated foil** under the cap, which the shielding review has not accepted yet, and a 23 mm insert in place of 20.

Faces in °C on the 31-socket trial layout (search 6 in `two-shapes`), long session, limit 42. Protocols lost at both temperatures are in module.json.

| Protocol | Modules lit | Heat each, W | 25 °C | 30 °C | 30 °C, uncertain layers worse | 25 °C, worst LEDs |
|---|---|---|---|---|---|---|
| Naeser | 23 | 0.42 | 38.4 | 41.1 | 41.2 | 42.1 |
| Parkinson's | 3 | 1.25 | 37.9 | 40.9 | 41.1 | 42.1 |
| Maiello | 14 | 0.56 | 38.8 | **41.8** | 41.9 | 43.1 |
| Cassano | 14 | 0.67 | 40.5 | **43.5, refused** | 43.6 | 45.6 |
| Woźniak-Mitał | 23 | 0.55 | 40.8 | **43.6, refused** | 43.7 | 45.8 |

**Six worst neighbours,** at the same light as the old case of 1.3 W electrical on 40 mm, now 1.7 W: 41.7 °C at 25 °C, 44.7 °C at 30 °C. At 30 °C they may take 1.31 W each. **The LEDs decide more than the post.** The worst parts the maker may ship add 4 to 5 °C. The LED bench test comes first (`OI-HEXTILE-02`, `OI-HEXTILE-29`).

## 7. Contacts, catches and tolerances

| Millimetres | Nominal | Likely range (root sum of squares) | Worst | Limit |
|---|---|---|---|---|
| Contact travel | 0.81 | 0.55 to 1.02 | 0.31 to 1.26 | 0.30 to 1.27 |
| Seat contact travel | 0.66 | from 0.39 | from 0.11 | above 0 |
| Seat contact closes later than the rest by | 0.15 | 0.00 | **−0.10** | above 0 |
| Hook holds on | 0.50 | 0.32 | 0.25 | above 0 |

- **At the worst sizes the seat contact closes first.** This is carried over from the 40 mm design. It says "seated" 0.10 mm early. I recommend that 24 V also waits for the module's identity. No controlled document asks for that yet (§2). **Force on the module:** 9.7 N from 20 contacts, 17.4 N at worst. The hook beside the contacts carries 16.4 N at worst, since the contacts moved out.

### The catch

![The catch and its tool](tool.svg)

Two leaves, wholly behind the light board. Press the module in until both sides click. To take it out, put the tool in the two slots, push, then pull. The study ([tool-catch.md](../tool-catch/tool-catch.md)) found the principle; these are the redrawn sizes.

| | Study | Now |
|---|---|---|
| Whole hook clears the ledge with the tool, nominal and worst, mm | 0.25, 0.05 (face only) | **0.48, 0.28** |
| The same with the hex key | 0.23, 0.03 (face only) | **0.43, 0.23** |
| Module wall left behind the nib's groove, mm | 0.55 | **1.05**, and 0.60 if the border becomes 1.5 |
| Strain in the leaf, open | 2.0 % | **2.0 %** |
| Push on the U tool; on the key, each side | 17, 9 N | **33, 44 N** (corrected, see below) |

- **What gave the room:** the leaf is 0.4 mm longer and tapers from 1.07 to 0.4 mm. A ridge 0.6 mm behind the hook face takes the push, so the hooks move 1.19 times as far as the tool pushes. The tool's tip is 0.92 mm thick instead of 0.85. The module wall behind the leaf moved in by 0.6 mm.
- **What it cost:** more push. The key now needs 44 N a side, too much for many thumbs. If its end is ground to the slope of the blade, over about 3 mm, it needs about 13 N. **What did not improve is strain.** It rises to 2.4 % for a moment as the nib passes the ridge, and to 2.7 % if the module also sits to one side. The study's figure leaves both out. There is no life figure for the plastic. Try 100 swaps.
- **The hold is as before:** 0.50 mm on the ledge, 0.25 at worst. Pressing home takes **17 N, 25 at worst**. The leaf folds at 59 N. That is 2.2 times the load with a hair pull of 10 N, and 1.6 times a drop at 200 g.

**Catch corrected in version 4.2.** The 3D test piece found three faults.

- **The hooks cut the wall between the recesses.** They now begin 3.6 mm from the middle, not 3.0. Each is 3.4 wide, not 4. The module can slide 0.3 mm to either side, and then nothing is left over. In a straight pull that folds the leaves, the ledge sees 25 MPa, not 23.
- **An open hook leans.** Versions 4 and 4.1 counted only its front edge, 0.45 mm. The back edge cleared by 0.32, 0.12 at worst. Now the tip slopes back by 0.15 mm over its 0.5, and the ridge stands 0.1 mm further from the hook. The whole hook clears by 0.48, 0.28 at worst. The hold on the ledge is the same.
- **The seated blade touched the leaf** by 0.03 mm. Its slope is now 12°, not 10°. That leaves 0.02 mm. A touch at the worst sizes is possible and harmless.
- **The price:** 33 N to release, not 29, and strain up by 0.1 %.

**Forces corrected in version 4.1.** Version 4 gave wrong figures.

| | Version 4 said | Corrected, same tool | Now, version 4.2 |
|---|---|---|---|
| Release with the U tool | 25 N | 34 N until the nib, 40 N if the nib had the same slope, about 110 N with the square nib that was drawn | **33 N**, 28 before the nib (4.1: 29 N) |
| Release with the hex key, each side | 27 N | 45 N | 44 N |
| Press home, usual and worst sizes | 27, 35 N | **17, 25 N** | 17, 25 N |

- **Release:** version 4 left out that the back of the blade rubs on the pocket wall, that the nib has to pass the ridge, and that the open leaf leans.
- **Press home:** version 4 added two peaks that come one after the other. The hooks climb first (10 N). The contacts and the post press later.
- **The new blade:** one slope of 12° from the tip to the nib, not 20° and a square nib. It reaches 1.9 mm deeper, to 10.1.
- All of this uses friction 0.2 (J). With 0.1 the new blade needs 22 N, with 0.3 it needs 45 N.

**The tool.** One U: two blades of 316 stainless steel, 5 mm wide, in a plastic handle 45 × 16 × 19 mm. About 12 g. Check each batch with a magnet, since cold-formed steel can turn slightly magnetic and the helmet has field sensors. It lives in a clip in the lid of the case, on a short cord, with the hex key beside it; the clip covers the blade ends.

**Stops:** a step on each blade rests on the module's border. The ends then stand 4.0 mm short of the depth of the pins, with the module's wall and the seal lip between. The leaf's foot stops a longer key. **An empty socket has no such stop.** Unplug the helmet before any swap. This is a working rule, not an existing control; see §2 for the electrical ones.

### Hair and dirt

**Yes, with the study's sizes dirt could have stopped the release:** one hair of 0.1 mm took more than the 0.05 mm that was left at worst. The table counts the whole leaned hook, with a hair of 0.1 mm or a dried layer of 0.2 mm (J) on the ledge.

| Left, nominal and worst, mm | Clean | Hair | Dried layer |
|---|---|---|---|
| U tool, versions 4 and 4.1 as drawn | 0.32, 0.12 | 0.22, 0.02 | 0.12, **none** |
| **U tool now** | 0.48, 0.28 | **0.38, 0.18** | 0.28, 0.08 |
| Hex key, as drawn before | 0.28, 0.08 | 0.18, **none** | 0.08, **none** |
| **Hex key now** | 0.43, 0.23 | **0.33, 0.13** | 0.23, 0.03 |

**The earlier issues gave better figures than they had.** They said 0.15 at worst with a hair, and the truth was 0.02. The aim of 0.15 is now met with the U tool, not with the hex key (0.13).


- **Behind the leaf** a hair or a 0.2 mm layer now takes nothing: at least 0.31 mm is free with the catch open. A packed plug of dirt could still block it.
- **On the pocket wall or the ridge** dirt pushes the leaf further in, which helps. **In the slot** the tool has only 0.13 mm to spare on each side, so a dried crust must be scraped or wetted first.
- **At the seal lip and in the 0.3 mm gap** dried sweat and hair product act as glue. The springs give 13 N and the nibs can pull about 40 N more (J). How strong such glue is, nobody has measured.
- **Drawn against it:** the space behind the leaf is open at both ends, 1.5 mm wide there, so dirt can be brushed out when the module is in the hand. The ridge has a smooth slope and no hole. The tool's slanted end, now thinner and longer, slides along the pocket wall and pushes dirt past the ridge into free space. The hook's edge is rounded by 0.1 mm. No flap or plug over the slots: it would take up the slot, hold sweat in, and add 62 small parts to lose.

**If a module is stuck:**

1. Unplug the helmet. Wet the slots with a damp brush, wait, scrape with the tool, try again.
2. Push the U tool hard. At 100 N each leaf gets 79 N sideways, three and a half times the normal force. The step on the blades still stops it.
3. **Bench step:** glue a flat pull plate to the old window and pull straight out. Each leaf folds at about 85 N, so both let go at about 160 N. **What breaks is two plastic leaves, about 0.1 g each,** made to be replaced. The window may be spoiled. The ledge sees about 25 MPa, the pins only slide off and the seal lip leaves with the module. A leaf that leans outward, or one with dirt packed behind it, folds later than that. So this needs a trial before anyone relies on it.

**An opening in the wall from the next pocket? No.** It would give the leaf the same push as the tool, but only where a neighbour faces the catch, never at the rim. It would sit in front of the seal lip, so the boards stay sealed, but it weakens the 0.7 mm wall beside the loaded ledge, and hands would work next to the bare pins of the empty socket. The walls belong to the structure design. Taking modules out from the rim inward does no harm and needs no change.

**Cleaning:** at a swap, brush both slots, the pocket wall and the space behind the leaves with a damp brush, and let them dry. No calendar rule.

**Friction decides the push.** Dirt can raise it. At 0.3 in place of 0.2 the release takes 45 N in place of 33. The test limit of 50 N below still covers that, with little to spare.

**Test on the test piece** (all criteria J): lay five hairs across each hook and ledge; add artificial skin oil and fine dust; let it dry for a day; do this three times. **Pass:** ten of ten modules come out with the U tool at 50 N or less, and with the key after wetting; no leaf cracks; the contacts still touch; a splash test on the lip gives the same result as before. Then block one leaf on purpose and try the bench step.

## 8. A border of 1.5 mm later

The border stays 2.5 mm until the LED bench test. The pocket drawn here takes both. A later module needs a new window, light board and edge, and the wall at the nib's groove falls to 0.60 mm. Light, cover and heat are in tool-catch.md §4.

## 9. Weight

22 g a module: post and cap 5.8, plate 4.1, LEDs 2.8, back 2.5, walls 1.8, driver board 1.6, window 1.2, seal and glue 1.0, light board 0.9, leaves and their shelf 0.3. The insert, foil, frame and controller are not in it. Nothing has been weighed.

## 10. For a person to decide

1. Where the 400 mW/cm² peak is judged, and whether the module needs a diffuser or a stand-off. Optics and Safety, `OI-HEXTILE-04`.
2. Whether a protocol at 41.8 °C at 30 °C may run, when the design margin is 2.5 °C. With that margin none runs at 30 °C. Safety and Clinical.
3. Whether the plated foil is accepted. Without it this post misses the heat target. EMC.
4. Whether 0.1 mm of early "seated" at the worst sizes is accepted, whether plastic may touch a pin when a module is forced in leant and wrongly turned (§2), and whether 24 V must also wait for the module's identity. Safety and EE.
5. Which pads carry the seat signal and its return: I put 19 at the right end and 6 at the left end of the outer row, seen from the head. EE.

## 11. Weakest points

- The heat margin: 0.2 °C for Maiello, 0.02 K/W on the path. The contact travel at worst case: 0.01 mm at each end, on tolerances nobody has quoted.
- The LED curves start at 100 mA. The protocols that run need about 6 to 57 mA a string, so their efficiency is held flat below the data.
- The catch: 2.4 to 2.7 % strain for a moment, 0.08 mm left at worst with a dried layer, and nobody has tried to free a glued-in module.

## 12. Values with no source, for the unjustified-choices register

I have not edited the register. **New:** contact field at 15.0 mm · post 12, cap 18, insert 23, plate 1.7 · post joint 0.1 K/W and cap end 0.1 K/W at the new sizes · pitch 4.39 mm and at least 0.2 mm between bodies · 36 red and 35 near-infrared LEDs · weights of the pattern search (0.4, 1.0, 0.8) · mean weight 0.04 g an LED · weight ranges in the parts list · 8 extra and 3 a string small parts · 0.25 mm between parts · 18 ways in the flexible link · screw bosses at 20.5 mm · finger dot at 25.4 mm · all sizes of the catch, slot and tool (`catchSizes` in module.json) · 0.2 mm for the sum of tolerances at the ledge · hair 0.1 and layer 0.2 mm · friction 0.2 · handle 10 g · 40 N on the nibs · the test numbers in §7 · pad 1.8 and pin tip 1.0 mm across in the key search.

**Carried over:** all tolerances (0.10, 0.05) · clearance 0.3 and 0.15 · seat step 0.15 · hook 0.65 out · hair pull 10 N · drop 200 g · window passes 90 %, 82 % at worst · 60 °C at the LED · 5 % and 0.3 V on the 24 V rail · 2.5 °C margin · 1.3 W electrical in the six-neighbour case · 1.0 mm rounding of corners · 24 V capacitor height 2.5 mm.

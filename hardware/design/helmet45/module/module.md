# 45 mm home light module: near-infrared and red, one flat hexagon

**Status:** working draft of 2026-12-30, interface version 3. Calculated, not measured. Not a controlled document. It changes no limit, no protocol and no controlled part list.

**Basis:** decisions of 2026-12-29 and 2026-12-30 in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8. One hexagon, 45.0 mm across flats, 14 mm deep, one cut corner, 2.5 mm border, the whole module lights together.

**Files:** [interface.json](interface.json) for whoever draws the socket, [module.json](module.json), [module-parts.csv](module-parts.csv), five drawings below. `bun hardware/design/helmet45/module/module.ts --check` reproduces all of them in about 50 seconds.

**Terms:** "rated" is all the light divided by the 13.86 cm² light field.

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
| Bright spot | Over 400 mW/cm² for 9 protocols **if the border touches skin**. None from 3.7 mm away |
| Weight | 22 g a module, 18 to 29. 353 g for 16, 683 g for 31 |

## 2. Outline, key and turn

![Key, contacts and catches](key-and-catch.svg)

| Size, mm | Module | Pocket |
|---|---|---|
| Across flats | 45.0 ± 0.1 | 45.6 |
| Cut corner, from the middle | 23.5 ± 0.1, 8.6 wide | 23.8 ± 0.1 |
| Other corners | sharp corner at 25.98, rounded by 1.0 at most | 26.33 |
| Depth | 14, plus a 1.0 mm raised border toward the head | floor 1.5 thick at the back |

**The turn, stated once.** Look from the head at the module's light side. Put the cut corner to the right. The contacts are at the top. That is a quarter turn **anticlockwise** from the cut corner. The catches are on the top and bottom flats.

- **As vectors:** n points out of the head, k to the cut corner, c to the contacts. In a right-handed frame, **c = k × n**. The layout files are right-handed: x forward, y right, z **down**.
- **The trap:** x forward, y right, z **up** is a left-handed frame. There the same turn is **c = n × k**. The 40 mm `structure.ts` works in that frame and uses the other order, so its sockets are mirror images of its own key drawing. Do not copy that line.
- **An example to test with:** at the crown, with the cut corner to the front, the contacts are toward the wearer's right.
- The generator checks the first rule on every socket of [recommended-layout.json](../../two-shapes/recommended-layout.json).

**Wrong turns.** Pressed square, only turns within 1.5° of the right one go in. At any other the full corner overlaps the pocket by 2.0 mm, 1.4 at the worst sizes, and the module stops at the mouth. A module can also be leant and twisted so that one corner dips in. Version 2 checked this up to 20° of lean only, a judgement of the 40 mm design. The search now covers every lean up to 75°. It samples; it is not a proof. It leaves out the heat post, which can only stop the module sooner. Millimetres to the pin tips, least of all poses found:

| Turned by | 60° | 120° | 180° | 240° | 300° |
|---|---|---|---|---|---|
| Gold pad, at any lean | 2.1 | 4.5 | 6.2 | 3.6 | 3.0 |
| Plastic, up to 20° | 2.1 | 2.2 | 2.1 | 1.9 | 2.2 |
| Plastic, up to 24° | 0.1 | 0.1 | **−0.3** | 0.0 | 0.0 |

- **So the key does not keep plastic off the pins.** From about 24° a corner of the module can go through the opening in the floor and press a pin. The test piece found the same angle.
- **It does keep gold off.** The test piece reports gold within 0.5 mm at 26°, but that is depth only. The pads there lie beside the pins, not over them. In true distance the least is 2.1 mm.
- **A pin is not crushed.** The plastic stops on the 1.0 mm spacer after pushing the pin in by 1.26 mm at worst. The pin's stroke is 1.27, so 0.01 is left. A sideways push has not been worked out.

**No small guard restores a clear gap:**

- **A wall on three sides of the contacts,** 1.2 or 5 mm high: plastic still presses a pin fully, because the corner goes in between the walls. It costs about 0.2 or 1 g, and a groove in every module, blank and later 1064 module (J).
- **A taller ledge at the key:** a first trial gave no gain. The module tips over it.
- **Bars between the rows of pins,** about 0.5 mm above the tips: should work, but I have not calculated it. It needs narrower pads and slots in every contact board, so it is a new contact design.

**Nothing is adopted. A person must choose:** accept plastic on the pins, which I recommend, or ask for the bars. A pen or a fingertip can reach the same pins in an empty socket, so the power rule has to protect the user in either case.

**What protects the user electrically:**

- **24 V is off until every socket of the group reads "seated".** That is `REQ-SKT-02` in [NP-DRV-SHELL-002](../../../../docs/np_drv_shell_002.md) §6.1. It is formed in hardware and no software can override it. In no pose found can a wrongly turned module give the seated signal, because its pads do not reach the pins.
- **It is written, not built.** The risk file calls it unverified ([NP-FMEA-GEOM-001](../../../../docs/np_fmea_geom_001.md), FMEA-G03-02).
- **No controlled document holds 24 V back until the module is identified.** The same FMEA row says light modules are never authenticated. [structure.md](../../structure/structure.md) §3 asks for that wait, as a design wish only.
- **3.3 V stays live on an open socket.** That question is with Safety (NP-DRV-SHELL-002 §6.1).

**An old 40 mm module drops into this pocket** at most turns, because the 45 mm pocket is almost as wide as the old module is from corner to corner. Never mix the two sizes in one helmet. None has been built, so this costs nothing today.

## 3. Inside

![Section](section.svg)

**The frame floor is at 14.85 to 16.35 mm.** Version 2 of the interface file said 14.75 to 16.25, and that was wrong: it left out the 0.1 mm by which the module hangs in front of the floor. The contact travel of 0.81 was always worked out from the right floor. The boards behind it have 5.15 mm; the shell does not move.

Every size in depth is that of the 14 mm design at commit 6a8f15fa. Everything beside a flat moved out by 2.5 mm. So the catch, seal, window skirt and contact stack keep their sizes and their proof.

| Part | Size, mm |
|---|---|
| Window, with a skirt at each catch | 0.5 |
| Light board, front face 3.23 behind the window's face | 0.4 |
| Heat plate | 1.7 at the post, 0.4 at the rim |
| Heat post and sliding cap | 12 and 18 across, 13.3 long, cap spring 3 N |
| Driver board | 0.5, at 8.5 to 9.0 deep |
| Hole in the frame floor and controller board | 19.4. The largest cap that could ever fit is 20.9 |
| Contact field | middle 15.0 from the module's middle, 2.5 further out than before |

**The later 1064 module keeps its fit.** It gets the same outline, key, post, contacts, catches and depth. Its inside at 45 mm has not been drawn.

## 4. Light

![Light board](light-board.svg)

- **35 near-infrared LEDs in 5 strings of 7, and 36 red in 3 strings of 12.** The parts are those of [tile.md](../../tile/tile.md).
- **75 places, not 80.** The rows are 3.80 mm apart and the largest LED body is 3.58. Closer rows would touch. 91 places do not fit.
- The other four places hold the two light sensors, the temperature sensor, the 70 °C cutoff and one spare.
- **Room left:** 0.22 mm between the largest bodies, 0.38 mm of board at the catches, 1.1 mm at the cut corner.

Evenness is the least light over the most, 3.5 mm or more inside the edge of the field, one module alone.

| Window to skin, mm | Average, of rated | Near-infrared even | Red even | Brightest spot, of rated: near-infrared, red |
|---|---|---|---|---|
| 1.0, border touching | 0.84 to 0.86 | 39 % | 42 % | 1.32, **1.44** |
| 3.7, closest in the fit model | 0.72 to 0.75 | 60 % | 58 % | 0.98, 1.04 |
| 7.9, average | 0.58 to 0.61 | 62 % | 60 % | 0.76, 0.78 |

- **The 40 mm module gave** 38 and 28 %, 66 and 63 %, 66 and 73 % at the same gaps. The larger field loses more light at its corners. Even with one colour on every place it would reach only 60 % at 3.7 mm. So a better pattern cannot help much. Neighbours will lift the edges; that is not counted.
- Other counts tried are in module.json. 28 near-infrared LEDs gave 65 and 58 % at 3.7 mm, with fewer strings to share a fault. 42 and 24 gave 59 and 51 %.

**Limits, copied and not changed**

- **Average:** 18 of the 19 protocols that use these two colours stay at or below 1 on the weighted sum. **Vascular Baseline stands at 2.59 and is refused.** The other 3 of the 22 use 1064 or 850 nm, which this module does not have.
- **Peak, as an average over the field:** the strongest protocol asks 322 mW/cm² against 400.
- **Peak, in the brightest 3.5 mm circle:** with the border on the skin, 426 near-infrared and **466 red**. Nine protocols pass 400 there. The rated level that keeps the spot at 400 is 303 and 277. At 3.7 mm nothing passes 400 (315 and 334).
- A person must decide where the peak is judged (`OI-HEXTILE-04`). Until then this is a report, not a verdict. Hair and reflections are left out.

## 5. Circuit and current

![Circuit](circuit.svg)

| At 400 mW/cm² | Near-infrared | Red |
|---|---|---|
| Strings | 5 of 7 | 3 of 12 |
| Current a string | 105 mA | 113 mA |
| String volts, cold | 20.5 | 21.3 |
| Room under the lowest 24 V rail | 2.0 V | 1.2 V |
| Loss in each regulator at the pulse peak | 0.54 W | 0.49 W |
| Highest-voltage LEDs the maker may ship | 21.9 V, still fits | 24.8 V, **does not fit**. Bridge two LEDs, or order a voltage group |

- **Feed:** 0.86 A with both colours at the peak, against 0.66 A for 40 mm. That is 0.29 A in each of three contacts and 0.43 A with one lost. The interface list allows 0.35 and 0.52, and the pin is rated far above both. **45 mm needs no more contacts.** With the worst LEDs it would be 0.55 A with one contact lost, just over that list.
- **One string open** leaves 80 % of the near-infrared or 67 % of the red, and evenness falls to 31 to 48 %. The module must stop and report. The others must not be raised to make up for it.
- **Eight sense voltages, two more than before.** The processor's pin map is not closed (`OI-FWTILE-01`).
- Both amplifier chips are full. Averaging limiter: `OI-HEXTILE-30`. Emitter choice: `OI-HEXTILE-02`.

![Driver board](driver-board.svg)

**There is plenty of room:** the parts need about 204 mm² and 926 are free. The tallest part is 2.5 mm and has 3.2. Only a placement was made. No tracks are routed, and the way the pads join the driver board is not drawn.

## 6. Heat

The path adds up to 3.26 K/W from the light board to the graphite.

| Layer | K/W | | Layer | K/W |
|---|---|---|---|---|
| Glue under the light board | 0.16 | | Glue under the foil, uncertain | 0.13 |
| Plate, sideways | 0.44 | | Mu-metal | 0.04 |
| Joint to the post | 0.10 | | Filler, uncertain | 0.24 |
| Post | 0.60 | | Insert in the shell | 0.26 |
| Sliding cap and its end | 0.33 | | Glue to the graphite, uncertain | 0.24 |
| Soft pad | 0.33 | | Crowding round the insert | 0.39 |

| Post / cap / insert, mm | K/W | Post, cap and plate, g | Maiello, Cassano at 30 °C |
|---|---|---|---|
| 11 / 15 / 20, the adopted post unchanged | 4.05 | 8.3 | 42.1, 43.8: Maiello is lost |
| **12 / 18 / 23, chosen** | **3.26** | **9.9** | **41.8, 43.5** |
| 15 / 20 / 23, plate 2.0 | 2.72 | 13.2 | 41.6, 43.2 |

- **A heavier post buys very little.** Another 3.3 g a module lowers the face by 0.2 °C. No post here brings Cassano back at 30 °C.
- **All of it needs the plated foil** under the cap, which the shielding review has not accepted yet, and a 23 mm insert in place of 20.

Faces in °C on the 31-socket trial layout (search 6 in `two-shapes`), long session, limit 42. Protocols lost at both temperatures are in module.json.

| Protocol | Modules lit | Heat each, W | 25 °C | 30 °C | 30 °C, uncertain layers worse | 25 °C, worst LEDs |
|---|---|---|---|---|---|---|
| Naeser | 23 | 0.42 | 38.4 | 41.1 | 41.2 | 42.1 |
| Parkinson's | 3 | 1.25 | 37.9 | 40.9 | 41.1 | 42.1 |
| Maiello | 14 | 0.56 | 38.8 | **41.8** | 41.9 | 43.1 |
| Cassano | 14 | 0.67 | 40.5 | **43.5, refused** | 43.6 | 45.6 |
| Woźniak-Mitał | 23 | 0.55 | 40.8 | **43.6, refused** | 43.7 | 45.8 |

- **Six worst neighbours,** at the same light as the old case of 1.3 W electrical on 40 mm, now 1.7 W: 41.7 °C at 25 °C, 44.7 °C at 30 °C. At 30 °C they may take 1.31 W each.
- **Whole helmet:** 16.7 W of heat at 25 °C and 12.5 W at 30 °C with every module lit alike.
- **The LEDs decide more than the post.** The worst parts the maker may ship add 4 to 5 °C. The LED bench test comes first (`OI-HEXTILE-02`, `OI-HEXTILE-29`).

## 7. Contacts, catches and tolerances

| Millimetres | Nominal | Likely range (root sum of squares) | Worst | Limit |
|---|---|---|---|---|
| Contact travel | 0.81 | 0.55 to 1.02 | 0.31 to 1.26 | 0.30 to 1.27 |
| Seat contact travel | 0.66 | from 0.39 | from 0.11 | above 0 |
| Seat contact closes later than the rest by | 0.15 | 0.00 | **−0.10** | above 0 |
| Hook holds on | 0.50 | 0.32 | 0.25 | above 0 |

- **At the worst sizes the seat contact closes first.** This is carried over from the 40 mm design. It says "seated" 0.10 mm early. I recommend that 24 V also waits for the module's identity. No controlled document asks for that yet (§2).
- **Force on the module:** 9.7 N from 20 contacts, 17.4 N at worst. The hook beside the contacts carries 16.4 N at worst, since the contacts moved out.
- **Leaf buckling at 57.7 N:** margin 2.2 with a hair pull of 10 N, and 1.5 for a drop at 200 g. A 14 mm wide leaf would add a sixth, if a test asks for it.
- **By hand:** 30 N to press home, 38 at worst. Squeeze 6.3 N a side; each cap moves 1.6 mm.

**Finger room counts at the face, not at the hook.** The sockets lean together, so 2.6 mm at the hook can be 1.0 at the face.

- **The hand never needs to get beside the catch.** The cap is squeezed toward the middle of its own module, and it can be drawn there from the head side. No fingertip fits into 2.5 mm either (J).
- **The old flat cap needed friction:** 6.3 N drawn sideways asks for 8 to 13 N of press. Much of that press would land on the border and the neighbour. I do not trust it.
- **Changed cap, now drawn:** a groove for the nail, 10 long, 1.0 wide and 0.4 deep, with an upright inner wall. Thumb and one finger set a nail in each groove and draw together. The pull is then on an edge, not on friction.
- **With it, 1.0 to 1.4 mm at the face should be enough** (J). The nail works inside the module's own outline, and the finger slants over its own window. The gap only has to clear the back of the nail, about 0.5 mm. Below 1.0 I make no claim.
- **What it costs:** the cap reaches 0.5 mm further in, to the edge of the light, and stands 0.9 proud of the window, still 0.1 behind the border. Its weight barely changes. The grip is thin: 0.2 mm of plastic is left under the groove.
- **Only hands can settle it.** Very short nails and stiff fingers are the hard cases. Wider gaps still help.

## 8. Could the border be 1.5 mm?

Not with this catch. It would raise the light field from 13.86 to 15.28 cm² and the lit share by 5 to 7 points. At the catches the 2.5 mm hold the squeezed leaf (1.55), its running gap (0.65) and part of the window skirt. That is already full. On the other four flats 1.5 mm must hold a 0.8 mm wall and the glue step for the window, with the seal lip further back. That might be possible, but the LEDs could not follow: their reach is set by the board, plate and wall behind them. A 1.5 mm border needs a catch that lies wholly behind the light board, and that is a new design. Worth a study only if cover matters more than time.

## 9. Weight

22 g a module: post and cap 5.8, plate 4.1, LEDs 2.8, back 2.5, walls 1.8, driver board 1.6, window 1.2, seal and glue 1.0, light board 0.9, leaves 0.4. The insert, foil, frame and controller are not in it. Nothing has been weighed.

## 10. For a person to decide

1. Where the 400 mW/cm² peak is judged, and whether the module needs a diffuser or a stand-off. Optics and Safety, `OI-HEXTILE-04`.
2. Whether a protocol at 41.8 °C at 30 °C may run, when the design margin is 2.5 °C. With that margin none runs at 30 °C. Safety and Clinical.
3. Whether the plated foil is accepted. Without it this post misses the heat target. EMC.
4. Whether 0.1 mm of early "seated" at the worst sizes is accepted. Safety.
5. Whether plastic may touch a pin when a module is forced in leant and wrongly turned (§2), and whether 24 V must also wait for the module's identity. Safety and EE.
6. Which pads carry the seat signal and its return: I put 19 at the right end and 6 at the left end of the outer row, seen from the head. EE.

## 11. Weakest points

- The heat margin: 0.2 °C for Maiello, 0.02 K/W on the path, all calculated.
- The contact travel at worst case: 0.01 mm at each end, on tolerances nobody has quoted.
- The LED curves start at 100 mA. The protocols that run need about 6 to 57 mA a string, so their efficiency is held flat below the data.
- The key does not keep plastic off the pins past about 24° of lean, and the pins then have 0.01 mm of stroke left.
- The nail groove is untried. Try it on the test piece, with the module at all six turns too.

## 12. Values with no source, for the unjustified-choices register

I have not edited the register. The first group is new here; the second is carried over from the 40 mm design.

**New:** contact field at 15.0 mm · post 12, cap 18, insert 23, plate 1.7 · post joint 0.1 K/W and cap end 0.1 K/W at the new sizes · pitch 4.39 mm and at least 0.2 mm between bodies · 36 red and 35 near-infrared LEDs · weights of the pattern search (0.4, 1.0, 0.8) · mean weight 0.04 g an LED · weight ranges in the parts list · 8 extra and 3 a string small parts · 0.25 mm between parts · 18 ways in the flexible link · screw bosses at 20.5 mm · finger dot at 25.4 mm · nail groove 10 × 1.0 × 0.4 mm, cap 0.9 proud, 1.0 mm wanted at the face · pad 1.8 and pin tip 1.0 mm across in the key search.

**Carried over:** all tolerances (0.10, 0.05) · clearance 0.3 and 0.15 · seat step 0.15 · hook 0.65 out · leaf 0.5 to 1.2 thick and 12 wide · hair pull 10 N · drop 200 g · 2.5 mm finger room · window passes 90 %, 82 % at worst · 60 °C at the LED · 5 % and 0.3 V on the 24 V rail · 2.5 °C margin · 1.3 W electrical in the six-neighbour case · 1.0 mm rounding of corners · 24 V capacitor height 2.5 mm.

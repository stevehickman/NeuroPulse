# A module catch that a tool releases

**Status:** Study, 2026-12-30, for the principal to choose from. Calculated, not built or measured. Not a controlled document. It changes no limit, no protocol, no layout and no interface.

**Chosen 2026-12-30, and since redrawn.** The sizes that count are in [module.md](../module/module.md) §7 and `interface.json` version 4. This study is kept as it was: its scripts read the module and layout before the redraw and no longer run against today's files. **It missed hair and dirt:** with the sizes below, one hair could have stopped the release.

**Asked:** "Why do you need a fingertip? Can't there be a tool?" And later: a custom tool is acceptable if nothing else works, a standard one is preferred; and what happened to the clusters with the lever.

**Basis:** [interface.json](../module/interface.json) version 3, [module.md](../module/module.md), [layout45.json](../structure/layout45.json) with the new turns, and the principles in [OI-SVC-07](../../../../docs/human-input/oi-svc-07-module-replacement.md) §6. **(J)** marks a judgement.

**Files:** [tool-catch.json](tool-catch.json), [any-turn.json](any-turn.json), three drawings. `bun tool-catch.ts --check` takes about 40 seconds, `bun any-turn.ts --check` about 30.

## 1. In short

- **You do not need a fingertip.** Two slots in the edge of the module let a **0.9 mm hex key**, a standard size, open the catch from the front, one side at a time.
- **I would also supply a small U-shaped tool.** It opens both sides in one push and lifts the module out. The key alone may not lift it: only a test can say.
- **It makes every socket equally easy.** No finger room is needed, so all 31 sockets work, in any turn. Today 12 have less room than wanted.
- **It allows a border of 1.5 mm** in place of 2.5. That lights 6 points more of the brain area.
- **But the thinner border costs a protocol.** More light area is more heat at the same dose. At 30 °C Maiello rises from 41.8 to 42.7 °C and is refused.
- **My advice: take the tool catch now, keep 2.5 mm for now,** and decide the border after the LED bench test. The same socket takes both.

## 2. The concepts

![Nine concepts](concepts.svg)

| Concept | Verdict and main reason |
|---|---|
| A. Finger catch, as drawn | Kept for comparison. No tool, but it hangs on a nail in a 0.4 mm groove |
| B. Pins through holes in the face | Rejected. A 1.5 mm key needs a 2.2 mm hole; 0.8 mm is free between LEDs near the middle. Beside a catch it costs one LED a hole. It opens the sealed inside, where there is 24 V |
| **C. Slots in the edge** | **Recommended.** No hole in window, wall or seal. No light place lost |
| D. Cams at the corners, turned by a key | Rejected. No click without the key, two or three turns a module, and a half-turned cam looks closed |
| E. Thin blade in the present gap | Rejected. The gap is 0.3 mm and can be 0 on one side |
| F. Suction cup or magnet with a detent | Rejected as the lock. It must hold 38 N in a drop, so the pull would be higher still. A magnet upsets the field sensors |
| G. Screw through the middle | Rejected. The heat post is there |
| H, I. Cluster clamp, or a carrier of several modules | Rejected in this shell, see §7 |

Release from outside is not possible: the shell is closed.

## 3. The recommended catch

![Section, locked and open](section.svg)

- **Two leaves, as today, but wholly behind the light board.** The hooks sit 5.5 mm behind the window instead of 3.5.
- **A slot 6 wide and 1.05 deep in the middle of each catch flat.** The key or tool goes in there, wedges the leaf inward and the hooks leave their ledge.
- **Putting a module in needs no tool.** Press until both sides click. On the way out the tool's nib drops into the leaf, which you can feel.
- **The principle is old.** The U-shaped keys for car radios work in this way ([one description](https://www.42draftdesigns.com/double-din-radio-removal-tips/)).

| | Finger catch | Tool catch |
|---|---|---|
| Hook holds on, nominal and worst, mm | 0.50, 0.25 | 0.50, 0.25 |
| Margin against buckling: 10 N hair pull; 200 g drop | 2.2; 1.5 | 2.1; 1.5 |
| To open | 6.3 N on each side, with the nails | 17 N push on the U tool, or 9 N on the key for each side |
| To press home, and at worst | 30, 38 N | 27, 35 N |
| Leaf strain when open | 1.1 % (figure of the 40 mm design) | **2.0 %** |
| Hook clears its ledge when open, and at worst | not worked out | 0.25, **0.05**. With the key 0.23, **0.03** |

- **It holds by itself.** The springs pull the flat hooks onto their ledges. A push on the face cannot open it.
- **It is hard to open by accident.** Something 0.9 thick must go 7 mm deep into both slots. Hair, a nail or a sleeve cannot.
- **One broken leaf:** the other side still holds. If the leaf at the contacts goes, the module tips, the seat contact opens and the power goes off, as today.
- **Electricity:** the tool stops 7.8 mm deep, about 6 mm before the pins. The module's wall and the seal lip lie between. A longer key is stopped by the leaf's foot at 11.8 mm.
- **Seal:** the lip at 13 mm is not touched, so the splash claim neither gains nor loses. It is still untested.
- **Dirt and hair:** the slots replace a larger opening round the finger caps and nail grooves. Sweat can dry in them. A damp brush cleans them (J). The key and tool work beside the window, not on it.
- **Wear:** 2 % strain on each release is more than today. Try 100 swaps. Better plastic data may ask for a thinner leaf.

## 4. How narrow can the border be?

![Face with both borders](face.svg)

**What sets it.** At the slot, 0.75 mm of the edge is gone. The rest must hold a 0.8 mm wall and the edge of the window.

| | 2.5 mm, today | 2.0 mm | 1.5 mm |
|---|---|---|---|
| Edge left to bond the window at the slot, mm | 1.75 | 1.25 | **0.75** |
| Light field, cm² | 13.9 | 14.6 | 15.3 |
| LED places, all used as now | 75 | 75 | 75 |
| Evenness at 3.7 mm: near-infrared, red | 60, 58 % | 55, 61 % | 52, 51 % |
| **Brain area under light: small, median, large head, %** | 59.2, 56.7, 52.9 | 62.5, 59.8, 55.8 | **65.5, 62.9, 58.7** |
| Protocols under 42 °C in a 25 °C room | 5 | 5 | 5, closest 41.8 |
| Protocols under 42 °C in a 30 °C room | 3 | **2** | **2**, closest 41.9 |
| With the 2.5 °C design margin, 25 and 30 °C | 3, none | 3, none | 2, none |
| Six worst neighbours at 25 °C | 41.7 | **42.3** | **42.9** |
| Heat path wanted, K/W; it is 3.26 | 3.28 | 3.13 | 2.98 |
| Amps in a contact with one lost; the list allows 0.52 | 0.43 | 0.45 | 0.48 |

- **How much of the 5 to 7 points survives:** all of it on paper, 5.8 to 6.3, by the study's method on the same 31 places. That method counts ground under the window. It does not see that the edge is dimmer.
- **The outer LEDs fit, but do not follow all the way.** The window grows by 1.0 mm on each side and the LEDs move only 0.6, because the cut corner stops them. That is why evenness falls. The LED pattern was not tuned again, which might win back a little.
- **78 places would fit at the tightest pitch,** but a new string needs a ninth sense line and both amplifier chips are full.
- **2.0 mm is a poor middle way:** half the gain, and the same protocol lost.
- **A heavier post does not save Maiello:** 42.45 °C at 1.5 mm with the heaviest one tried. **1.5 mm also needs a window moulded in one with its border.** A glued window has too little land at the slots (J).
- **With the worst LEDs the maker may ship, nothing runs at any border.** The LED bench test decides more than the border does (`OI-HEXTILE-02`).

## 5. Gap, turns and the pins

- **The finger room of 2.5 mm is no longer needed.** The blade reaches 0.25 mm beyond the module's edge. With the best turn it clears the neighbours by 1.1 mm or more. In the worst turn anywhere it clears by 0.13; only 2 of the 93 catch axes have less than 0.3.
- **The hooks have room in every turn:** 2.8 mm at least, where 2.6 lets two facing hooks share a wall.
- **Modules cannot stand closer than now.** The least gap is already 0.9 mm, and the blade would touch at some places. I claim no cover from this.
- **Free turns help the board rule a little.** With the finger room kept, the longest trace on seven boards is 48.8 mm. With any turn allowed it is **47.6**, against the limit of 50. Six boards then become possible at 48.1; today they reach 52. Eight stay at 43.8.
- **Neither catch nor key ends the "plastic on a pin" problem.** I tried ribs in the frame that fit the slots, 0.55 and 1.5 mm high (a quick trial, not kept in the scripts). A module forced in at a wrong turn and a lean of 24 to 50° still presses a pin. The gold still stays away. That choice stays with Safety (module.md §2).

## 6. The tool and the time

- **Standard:** a 0.9 mm hex key ([sizes](https://www.jandesupply.com/reference-hex-key-sizes.php): 0.88 to 0.89 across). It is small and easy to lose, but anyone can buy another.
- **Supplied:** one U-shaped tool. Two blunt steel blades 5 mm wide on a plastic handle as wide as the module, about 12 g. Non-magnetic steel, because of the field sensors. No small loose part.
- **Where it lives:** in a clip in the lid of the case, on a short cord (J). Not in the helmet: it would add weight and steel there.
- **Is the custom tool the only way?** Not to open the catch. It may be the only clean way to lift the module. Once free, the springs push it out with about 13 N, but only for about a millimetre, and the seal lip rubs. If a test shows that it then comes out with the key or a strip of tape, the U tool becomes a comfort.
- **A thicker, more common 1.5 mm key** needs a slot about 2 mm deep. That rules out the thin border for good. Not worked out.

| To swap 16 modules (J) | Minutes |
|---|---|
| Finger catch | 4 to 10 |
| U tool | 3 to 5 |
| Hex key | 5 to 10 |

- **Weak or stiff hands:** the U tool needs a push of 17 N with the palm in place of a pinch with two nails. Pressing a module home still takes 27 N, and no tool changes that. The back of the tool's handle can spread that push.

## 7. What happened to the clusters with the lever?

**They needed the two-bowl shell.** In [NP-HEX-ZM-001](../../../../docs/np_hex_zm_001.md) §5.4a a plate behind three to seven modules presses them in, and one lever works it. Plate and lever sit between the two bowls. You reach them by opening the bowls. On 2026-12-26 you chose the lighter layout with one closed shell ([weight report](../../checks/weight/weight-report.md), option D). With that, the space between the bowls went, and the clamps and latches with it. The weight report had 203 g for the clamps and 68 g for the catches of 20 modules. I found no other reason written down.

**Could it work here, from the head side?**

| Form | Finding |
|---|---|
| A bar with a lever in front of the modules | Five modules push with up to 106 N. The bar must overlap their borders, so it stops the thin border. It stands proud toward the scalp, and a lever there can catch hair |
| A lever between modules that works bars deeper down | There is 1 mm between modules at the face. A shaft needs about 5 (J). Seven lever places of 12 × 30 mm (J) would take 25 cm², up to 3 points of cover |
| A carrier of three to five modules with one catch | Each module points up to 36° away from the carrier's line. The cap of a heat post jams in its hole past 6.5°. So floor and controller board must come out too: plugs for the owner, open boards, and each module still needs its own hold |

| | Cluster lever compared with the tool catch |
|---|---|
| Swap time, 16 modules (J) | 3 to 4 minutes, no better than the U tool. One swap frees the whole cluster |
| Weight | About 60 to 130 g more (J, scaled from the 203 g) |
| Part-filled cluster | Works only with blanks in the empty places, which the seal asks for anyway |
| One fault | Can free five modules, not one |

**So I would not bring it back** in the one-shell helmet. Its real merit, a large easy handle, returns in the U tool. With two bowls it would be the right catch again, at about 2.85 kg.

## 8. Side by side

| | Finger catch, first turns | Finger catch, better turns (now) | **Tool catch, 2.5 mm** | Tool catch, 1.5 mm |
|---|---|---|---|---|
| Sockets with less room than the catch wants | 14 | 12 (none if 1.0 mm is enough) | none | none |
| Brain area under light, median head | 56.7 % | 56.7 % | 56.7 % | 62.9 % |
| Protocols at 25, 30 °C | 5, 3 | 5, 3 | 5, 3 | 5, 2 |
| Helmet weight, standard fit | – | reference | about the same | about 4 g more |
| Parts | 2 leaves | 2 leaves | 2 leaves, 1 tool | the same, and a two-colour window |
| 16 swaps, minutes (J) | 4 to 10 | 4 to 10 | 3 to 5 | 3 to 5 |
| Seal | lip | lip | lip | lip, and a narrow window joint |
| Main risk | nails do not grip | nails do not grip | thin clearance; tool lost | heat; window joint; uneven light |
| To redo | – | – | pocket, leaves, module wall, blank, test piece | also window, light board, plate, light pattern |
| Test needed | hands | hands | hands, clearance, 100 swaps | also splash, light, heat |

## 9. Recommendation

1. **Adopt the tool catch with today's 2.5 mm border.** Confidence: fairly high that it beats the finger catch for most hands; moderate that these sizes work at first try.
2. **Draw the socket now so that the 1.5 mm border can follow.** It needs no change to the frame.
3. **Decide the border after the LED bench test.** If the LEDs are better than typical, take the 6 points. If not, they cost Maiello in a warm room.
4. **Print one socket with both catches** and let the same hands try them, before anything else is redrawn.

**If adopted, interface.json would change:** `catches` (hook face 5.5, leaf 14 wide with a middle gap of 6.6, slots, no cap, no finger room), `pocket` (ledge from 1.9 to 5.5, open in the middle), and later `outline.border`. Outline, key, contacts, post, floor and seal stay.

## 10. For the principal

1. Tool catch or finger catch?
2. Is the small hex key enough, or shall a U tool be supplied too? I would supply it.
3. Is 6 points more cover worth losing Maiello in a 30 °C room? It can wait for the bench test.

## 11. Weakest points

- **The hooks clear their ledge by 0.03 to 0.05 mm at the worst sizes.** Too little for a first print; expect to file.
- **The final lift with only a key is unproven.** The rub of the seal lip has never been given a figure.
- **All times are judgement.** No hand has tried either catch.
- **2 % strain** in acetal, again and again, with no life figure. And the nib's groove leaves only 0.55 mm of module wall.
- **The heat margins are tenths of a degree** in a model that has not been checked by measurement.

## 12. Values with no source, for the unjustified-choices register

I have not edited the register. Slot 6 × 1.05 mm · leaf 14 wide, 0.87 to 0.62 thick · hook at 5.5 · boss 0.25 · ledge gap 6.6 · blade 5 × 0.65, tip 0.85, ramp 20° · nib 0.35 · lead 25° · friction 0.2 · 0.2 mm for the sum of tolerances at the ledge · shelf 0.8 · bond land and moulded window · 2.6 mm for two facing hooks · handle 16 × 45 mm, 10 g · swap seconds · lever places 12 × 30, shaft 5 mm · 60 to 130 g for cluster levers.

# Test piece for the 45 mm module

**Status:** Working draft, 2026-12-30. Calculated from the solids. Nothing has been printed or measured. Not a controlled document.

**Nothing here is printed or ordered before the principal releases purchases.**

**Basis:** [interface.json](../module/interface.json) version 2, [module.md](../module/module.md) and [layout45.json](../structure/layout45.json). It replaces the 40 mm set in [cad/test-piece](../../cad/test-piece/test-piece.md), which is history. **(J)** marks a judgement: a value I chose, with no source.

**Files:** [drawing](test-piece45-drawing.svg), [results.json](results.json), [what to order later](test-piece45-list.csv), `stl/`, `step/`. `make.py` writes them. `checks.py --check` rebuilds all solids, runs every check and compares, in about a minute.

## 1. In short

- **One frame with three real sockets, two dummy modules and one blank.** Nylon needed: about 77 cm³, against 178 before.
- **All automatic checks pass.** The module goes in and out at the right turn. All five wrong turns stop at the mouth in all three sockets.
- **The key's reserve depends on how far a module is leant.** At 20° the plastic stays 1.6 mm from a pin. At 24° it touches one. Module.md stops at 20°, so test 2 matters most.
- **A fingertip does not fit beside every catch.** Next to socket 23 the opening at the face is 1.4 mm, not 2.6. The finger must drag the catch from the front.
- **Do it in two rounds.** Round 1 is all printed. Buy milled leaves for round 2 only if round 1 passes.

![Assembled](views/assembly.png)

**Why sockets 23, 24 and 29:** 24 has the least catch room on the helmet, and both its catches face one of the other two. The axes stand 27° apart. The gaps are 1.07 and 0.96 mm. The tightest pair on the helmet, 14 and 19, has 0.9.

## 2. The pieces

![Parts](views/parts.png)

| Piece | Number | What it is for |
|---|---|---|
| Frame | 1 | Three pockets, true inside. Walls are 1.6 thick, not 0.7, so it says nothing about the real frame's strength |
| Module body and face plate | 2 each | Real outline, border, catches and back. One gets the post and weighs 22 g; the other stays light |
| Blank | 1 | Neighbour in socket 23; also tried in every socket |
| Leaf, printed / acetal | 8 / 8 | Six used. Squeeze 4.3 N a side printed, 6.3 N in acetal |
| Post, sliding cap, landing bridge | 1 each | The bridge is the inside of the shell, 21.5 behind the window |
| Contact carrier, pad plate, shims | 1, 1, 10 | 20 real contacts. Shims of 0.1 mm change their travel |
| Witness block | 1 | Takes the carrier's place. Its inked face stands 1.0 in front of the pin tips |
| Pocket gauge, room gauge | 1 each | 45.2 across for the pockets; a strip 2.5 and 0.9 thick |
| Old 40 mm outline | 1 | For the mix-up test |

## 3. Printing

- **Nylon powder print (SLS, PA12)** for frame, bodies, blank, printed leaves, post and caps. Least wall 0.70, at the maker's usual limit. Ask first. Multi-jet fusion works too.
- **Smooth resin** for the carrier and gauges, because they set tenths of a millimetre.
- **At home with a filament printer:** the frame needs supports, and 0.7 walls are too thin. Use it only for a first look. Lay the leaves on their sides.
- **Prints vary by about 0.2 mm (J).** Side gap 0.30 may shrink to 0.10, and the 0.15 at the catches to nothing. Printed leaf to module wall is only about 0.1. File the print, not the design.

## 4. Putting it together

1. Clear all powder. Drop the pocket gauge into each socket. It must reach the floor by its own weight. File the pocket if not. Measure both bodies: 45.0 across flats.
2. Screw two leaves into each body and the blank with M1.6 × 3 screws.
3. First dummy: glue the post into the ring. Put the spring in its bore, then the cap, then the two pins through the slots. Glue the 0.5 pad on the cap.
4. Knead 8.5 g of clay round the post, its middle about 8 mm behind the face. Check 22 g on a scale. Pass a cord through the two holes and knot it, then glue the face plate in.
5. Glue the pad plate into its shallow bed, copper outward. Put the 0.25 disc in the hole and join it to the copper with foil. Check that the pads stand 0.25 proud and the disc 0.15 lower.
6. Glue 20 contacts into the carrier. Screw the carrier behind socket 24 with **five** shims. Screw the bridge on.

## 5. The tests

Do them in this order. Stop and report if test 2 or 5 fails.

| # | Do this | Pass | From |
|---|---|---|---|
| 1 | **Right turn.** Cut corner to the dot. Press each dummy and the blank into every socket, nine tries | Both catches click. Border 2.3 above the ledge's edge, and a 0.1 feeler shows the play. No rocking | Interface: mouth 1.3, border −1, play 0.1 |
| 2 | **Wrong turns.** Witness block on, inked. Offer the dummy at all five wrong turns. Press square with 4.6 kg, then lean and twist it as hard as you can, by its face | Never latches. No ink on the module. Note the lean angle with a phone | module.md §2: 1.9 least. Ink shows less than 1.0. 45 N and 1.0 are (J) |
| 3 | The same, but standing the module on its edge | **Record only.** The angle at which ink appears | Expected from about 21° |
| 4 | **Press home.** Frame on a scale set to zero. Press slowly, ten times | 30 N (3.1 kg), at most 38 N (3.9 kg). With printed leaves about 24 N | module.md §7 |
| 5 | **Hold.** Pull the cord straight out with a luggage scale at 34 N (3.5 kg) for one minute | Stays in, no leaf bent | 26.4 N on the hook beside the contacts: 16.4 at worst and 10 for hair |
| 6 | **Let go, by hand.** All three sockets full. Take out 24. Ten people, dry and damp fingers, no tool | All ten within 10 s | 40 mm piece, test 10 (J) |
| 7 | **Squeeze force.** Dummy on its side on a scale. Push the leaf's cap with the room gauge until it has moved 1.6 | Acetal 6.3 N (0.64 kg), within a quarter (J) | module.md §7 |
| 8 | **Contacts.** Dummy latched. Meter between the tail of contact 6 and each other tail | All 20 closed with five shims | Travel 0.81 |
| 9 | Repeat with ten shims, then with one | At ten, all but the seat contact close; that one may not. At one, the dummy still latches | Limits 0.30 and 1.27. Ten give 0.31. One gives 1.21, and 1.31 while pressed home; the pin's full stroke is 1.40 |
| 10 | **Seat contact.** Press in slowly and watch contacts 1 and 19 | 19 closes last, ten times out of ten | 0.15 later. At the worst sizes it closes 0.10 early |
| 11 | **Cap.** Push it by hand, then with the dummy latched. Look behind | Slides 1.4 in and 1.5 out without sticking. Touches the bridge all round, about 3 N. No ink from the cap on a contact | Interface: heatPost |
| 12 | **Gap.** Feeler gauges between seated modules, then the 0.9 end of the room gauge | 0.96 drawn at 24 and 29. No touching. Taking one out does not lift the other | 0.9 accepted in the program plan |
| 13 | **Finger room.** Room gauge, 2.5 end, beside each catch of 24 | Goes in toward 29. **Will not go in toward 23**: 1.4 at the face | module.md §7 wants 2.5 |
| 14 | **Old 40 mm outline** in all six turns, then turn the frame over | It goes in and falls out. The catches do not hold it | module.md §2 |
| 15 | **Wear.** 100 swaps of one dummy, then tests 4 and 5 again | Test 5 still passes | 40 mm piece, test 4 (J) |

**After the tests**

- **Ink in test 2:** the key needs more depth or a guard round the pins. Tell Safety.
- **Test 6 fails:** try acetal leaves. If it fails again, cut a finger hollow into the frame beside the catch.
- **Test 8 or 9 fails:** measure first. Subtract the errors of the print from the travel.
- **The 40 mm mix-up can be ignored only because no 40 mm module exists.** The key does not keep one out. It lies 2.8 mm loose, and its pad rows miss the pins by 2.5, which is almost one whole row. So old pads could meet the wrong pins. Never build one.

## 6. What the checks found

| Check | Result |
|---|---|
| Overlap, all parts at the right turn; leaves at rest and squeezed; way in and out past both neighbours | None over 0.05 mm³ |
| Five wrong turns pressed square, three sockets | All 15 stop |
| Leant by 20° and twisted: gold pads to pin tips, in depth | 2.0 mm, as interface.json |
| The same for the plastic back, true distance on the solids | 1.6 mm. Module.md says 1.9 |
| Leant by 22, 24 and 26°: plastic; gold | 0.5, 0 and 0; 1.9, 1.0 and 0.5 |
| 17 parts: one closed solid each, walls as the process needs | Pass. Walls are sampled |
| Sizes and forces against interface.json | Agree, but for the points in section 7 |

## 7. Clashes in the inputs, not changed

1. **Floor depth.** interface.json gives the floor as 14.75 to 16.25. The contact travel of 0.81 and the section in module.md need 14.85 to 16.35, because the module hangs 0.1 short of the floor. At 14.75 there is no play left: a module slightly too deep could not latch. Whoever draws the frame needs the second pair of numbers. This piece uses it.
2. **Catch room in layout45.json is measured at the hook, 3.5 behind the window.** The sockets lean together, so the opening at the face is smaller: 1.4 at socket 24 against 2.6 stated. At 14 of the 31 sockets it is under 2.5 (3, 4, 11, 14 and 19 to 28). The least is 1.0, at 22 and 23.
3. **The key's proof ends at 20° of lean,** a judgement of the 40 mm design that module.md does not repeat. On the shallower module, 24° brings plastic to a pin and about 26° nearly brings gold.

## 8. What printing cannot prove

- **Contact travel at the worst sizes.** The design has 0.01 mm to spare; a print varies by twenty times that.
- **Strength, stiffness and life** of the frame and module. The real plastics and walls differ. Do not judge a break.
- **The heat path, light, seal lip, hair, sweat and drops.** They are not in this set. The heat test needs a metal set of its own.
- **All 31 places.** Only three are here.
- **Forces with printed leaves.** They are for fit and feel. Only acetal leaves give the numbers of tests 4, 5 and 7.

## 9. Weakest points

- Printed gaps of 0.1 to 0.3 mm. Expect filing.
- The wrong-turn check is a search for the worst pose, not a proof.
- The contact's shape is taken from the 40 mm drawing, not from the maker's drawing. Measure one before the carrier is printed.
- My own choices (J), for the register: 1.6 walls, 1.0 witness gap, spread of 0.2 and 0.1, tolerances of 0.05 and 0.1 in the clearance table, 8.3 balance depth, leaf sizes in nylon, 45 N, 10 people, 100 swaps.

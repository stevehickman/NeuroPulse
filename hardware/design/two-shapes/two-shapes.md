# One module shape or two?

**Status:** Working draft, 2026-12-30. Not a controlled document.

**Basis:** The brain target of [brain-cover.md](../brain-cover/brain-cover.md): 698, 757 and 810 cm² on a small, a median and a large head. Sockets 14 mm deep, flat modules, 2.5 mm border, 1 mm gap, bodies at least 5 mm from the rim by true distance. The rear fit strip is kept. The front one is freed, because the forehead pad may replace the bridge. The main case is the new rim with lowered temples, **which is a trial**.

**Files:** [mix.ts](mix.ts) holds the shapes and the packer, [goal.ts](goal.ts) the target and the slice rule. [brain.ts](brain.ts) searches and makes [brain.json](brain.json), in about two hours. [measure.ts](measure.ts) makes [measures.json](measures.json). [recommend.ts](recommend.ts), with the heat model in [brain-heat.ts](brain-heat.ts), makes [candidates.json](candidates.json) and **[recommended-layout.json](recommended-layout.json), the file for the redraw**. [second-brain.ts](second-brain.ts) makes [second-brain.json](second-brain.json), the independent check. [figures-brain.ts](figures-brain.ts) draws. The files of the older study are listed in section 10. Each takes `--check`.

**Everything here is calculated. Nothing has been measured.** (J) marks my judgement. "Lit" means that a lit slice lies over brain. It does not mean that light arrives in useful strength: in the one intact head measured, 0.9 % of 830 nm light passed the temple ([brain-cover.md](../brain-cover/brain-cover.md)).

## 1. Answer

- **Keep one shape, the 40 mm hexagon, and place 39 of them afresh.** On a median head the share under lit slices goes from 47.9 to 54.2 %, and the share under a module body from 62.8 to 71.5 %.
- **A second shape is not worth it.** The best pair beats its large module alone by 0 to 2.4 points, and by 1.1 for the best pair of all, 45 with 25 mm. The bar was 5 (J).
- **45 mm alone is the real rival.** It covers 2.5 points more with 31 modules, keeps the same protocols and is 55 g lighter in a part fit. It needs a new tile, slice, key and heat design, and its heat margin is thinner. That is why I stay with 40 mm (J).
- **The lowered temples add only 1 to 2 points at 40 mm.** Most of the gain comes from placing the sockets again and freeing the front strip.
- **It costs weight.** A part fit with goggles and ear cups is 2,176 g, 86 g more than today's 34 sockets, and over the 2.0 kg ceiling. So is today's.
- **At 30 °C one protocol is lost** (Depression, Cassano), because its zone now holds more light. It is refused, not dimmed.

![Share of the brain target covered](brain-chart.svg)

## 2. Results

Small / median / large head. Best of three searches, or of nine where marked †. "1.5 mm" is the lit share with the border cut from 2.5 to 1.5 mm. **Whether a wall, window, catch and seal fit in 1.5 mm is unchecked.**

| Layout | Modules | Under a body, % | **Under lit slices, %** | Lit, 1.5 mm border, unchecked | Largest dark gap over brain, mm | Slices off on each head, of all |
|---|---|---|---|---|---|---|
| **Today's design** | 34 | 66.6 / 62.8 / 58.5 | **50.6 / 47.9 / 44.5** |  | 39.2 | 4 / 0 / 0 of 204 |
| **New rim, lowered temples** | | | | | | |
| **Hexagon 40 alone †, recommended** | 39 | 75.2 / 71.5 / 66.8 | **56.9 / 54.2 / 50.4** | 63.4 / 60.3 / 56.1 | 27.9 | 8 / 4 / 4 of 234 |
| Hexagon 42 alone † | 35 | 74.7 / 70.9 / 66.2 | **57.8 / 54.9 / 51.2** | 64.1 / 61 / 56.8 | 31 | 3 / 0 / 0 of 210 |
| Hexagon 45 alone † | 31 | 75.1 / 71.9 / 67.2 | **59.2 / 56.7 / 52.9** | 65.5 / 62.9 / 58.7 | 32.1 | 4 / 0 / 0 of 186 |
| Hexagon 40 + pentagon 23 | 28 + 18 | 75.9 / 72.5 / 67.7 | **56.9 / 54.2 / 50.4** | 64.5 / 61.4 / 57.2 | 18.7 / 23.7 / 23.7 | 10 / 4 / 4 of 258 |
| Hexagon 40 + hexagon 25 | 28 + 25 | 73.1 / 69.1 / 64.2 | **54.1 / 50.8 / 47.2** | 61.7 / 58 / 54 | 19 | 4 / 4 / 4 of 318 |
| Hexagon 40 + half-hexagon | 30 + 18 | 74.8 / 71.2 / 66.2 | **55.1 / 52.6 / 48.9** | 62.6 / 59.9 / 55.7 | 21 | 8 / 2 / 2 of 252 |
| Hexagon 45 + hexagon 25 | 28 + 14 | 78.6 / 75.1 / 70.1 | **60.3 / 57.8 / 53.9** | 67.1 / 64.4 / 60.1 | 20.9 | 4 / 0 / 0 of 252 |
| Hexagon 45 + pentagon 26 | 29 + 4 | 77 / 73.6 / 68.6 | **60 / 57.2 / 53.3** | 66.5 / 63.4 / 59 | 25.6 | 8 / 4 / 4 of 194 |
| Hexagon 45 + hexagon 30 | 29 + 4 | 75.5 / 71.8 / 66.8 | **58.9 / 56.2 / 52.3** | 65.3 / 62.4 / 58.1 | 21 | 4 / 0 / 0 of 198 |
| **Today's edge, front strip freed** | | | | | | |
| Hexagon 40 alone † | 37 | 71.8 / 68.3 / 63.6 | **55.1 / 52.3 / 48.7** | 61.6 / 58.7 / 54.6 | 30.4 | 4 / 0 / 0 of 222 |
| Hexagon 42 alone | 34 | 73.4 / 69.5 / 64.7 | **56.9 / 53.9 / 50.2** | 63.2 / 59.9 / 55.8 | 25.6 | 4 / 0 / 0 of 204 |
| Hexagon 45 alone | 30 | 73.9 / 70.4 / 65.6 | **58.5 / 55.7 / 51.8** | 64.5 / 61.5 / 57.3 | 24 | 4 / 0 / 0 of 180 |
| Hexagon 40 + pentagon 23 | 33 + 9 | 75.6 / 71.8 / 66.8 | **57.7 / 54.7 / 50.9** | 65 / 61.7 / 57.4 | 29.3 | 4 / 0 / 0 of 243 |
| Hexagon 45 + hexagon 25 | 29 + 6 | 75.8 / 72.4 / 67.5 | **59.2 / 56.5 / 52.6** | 65.3 / 62.4 / 58.1 | 23.1 | 4 / 0 / 0 of 210 |

Every layout has a module in all 15 zones and, with every socket filled, the sockets for all 22 fixed-zone light protocols. Heat then decides which can run (section 5).

- **The error of one search is about ± 2 points.** Nine searches of 40 mm on the new rim gave 37 to 39 modules. On the average of nine, 45 mm leads 40 mm by about 2 points.
- **Small shapes shorten the dark gaps,** from 28 to 32 mm down to 19 to 26, more than they add area.
- **The rim matters little.** With nine searches each, 40 mm averages 1.2 points more on the new rim than on today's edge. With three each, 45 mm did no better on the new rim.
- **A thinner border gains 5 to 7 points,** more than any second shape.
- **Why not more?** A body can cover at most 93, 90 and 85 % of the target inside the new rim. The rest goes to borders, the wedges between flat plates, and the 5 mm at the rim.

The two old best pairs with a pentagon and with the small hexagon are in the table. The soccer-ball pattern was not run again: it fails for a reason that does not depend on the target (section 10).

## 3. Recommended layout

![Today's sockets and the recommended layout](brain-map.svg)

**39 hexagons of 40 mm, 17 pairs left and right and 5 on the middle line.** [recommended-layout.json](recommended-layout.json) gives for each: centre, normal, cut corner, contact side, mirror twin, zones, whether it is in the part fit, room at the catch, and slices lit by head size.

- **Slices:** 8 of 234 are off on a small head and 4 on a median or large one. Sockets 4 and 5, at the lowered temples, use the small-head list on every head and light four of six. Sockets 38 and 39, at the lower back, light four on a small head and six on the others.
- **Turn, seen from the head:** the contacts are a quarter turn anticlockwise from the cut corner, as [tile-slices](../tile-slices/) draws them. Slices are numbered anticlockwise from the cut corner.
- **Mirror twins are not turned copies.** The cut corner is mirrored but the contacts are not, so the slice list is worked out for each socket.

**An independent check** measured the bodies point by point and the cover with the head model itself. Bodies are at least 1.0 mm apart and 5.5 mm from the rim. Lit share is 56.6 / 53.8 / 50.2 %, within 0.4 of the table. A second search engine found 38 modules and a slightly lower score, so 39 is not a fluke, but nothing proves it is the most possible.

### Smallest changes to the structure rules

| Rule in [structure.md](../structure/structure.md) today | Change |
|---|---|
| One pocket moulded 34 times | The same pocket, 39 times. **No change to pocket, tile, key, catch or heat post** |
| Rim follows today's edge | Steps down to 18 mm at the temples. +24 g. Only sockets 4 and 5 need it |
| Front fit strip kept clear | Freed. Needs the forehead pad to take over from the bridge |
| Rear strip kept clear | Kept |
| Seven carriers and controller boards for 34 sockets | Must be grouped again. Seven boards of at most six sockets hold 42. **The 50 mm rule `SH2-DRC-03` is not checked** |
| 12 rim screws | Place again. The solid 10 mm rim stays |
| Finger room at the catch, least 2.5 mm | 2.6 mm here, at socket 10 |
| Six pockets 2.4 mm from the ear notch | None below 5 mm |
| Socket map and zones | New. Zones here are by module centre, a draft. Gate `REG-1` stays open |

**A mismatch to settle first:** [key.svg](../structure/key.svg) and [tile-slices](../tile-slices/) put the contacts anticlockwise from the cut corner, seen from the head. The 3D sums in `structure.ts` and `board-envelopes.ts` turn the other way, because their frame has z up. The JSON follows the drawing.

If the lowered temples fail on the printed shell, the best layout on today's edge has 37 modules and 52.3 % lit on a median head. Its positions are in brain.json under "today rim: hex40".

## 4. Weight

| 14 mm modules | Today, 34 | **Recommended, 39** | 45 mm, 31 |
|---|---|---|---|
| Modules in a part fit that serves the same ten protocols | 20 | **22** | 16 |
| Part fit, goggles and ear cups, g | 2,090 | **2,176** | 2,121 |
| Part fit, without them, g | 1,893 | 1,979 | 1,924 |
| Every socket filled, goggles and cups, g | 2,310 | 2,442 | 2,421 |
| Extra turning load on the neck at 40° forward, part fit, N·m | 1.37 | 1.51 | 1.46 |

- **Why 22.** Those protocols name the front and motor zones, which now hold 22 sockets, and every named socket must be filled (`REQ-FWHUB-32`). Another 40 mm search, with 38 modules, needs only 19 and weighs 2,122 g. It lights 0.8 points less, and its largest dark gap is 34 mm. **If 54 g matters more, take that one** (the third search in brain.json).
- The target is 1.7 kg for a session and the ceiling 2.0 kg. No layout here meets either with goggles and cups on.

## 5. Heat and power

The thermal method of [thermal.md](../checks/thermal/thermal.md), 14 mm module, typical LEDs, all slices lit. The face limit of 42 °C and every dose are unchanged. "Runs" means the face stays at or below 42 °C.

| Recommended layout | Modules | Lit area, cm² | Heat, W | Electrical, W | Face at 25 °C | Face at 30 °C |
|---|---|---|---|---|---|---|
| Alzheimer's, Woźniak-Mitał | 30 | 318 | 12.6 | 19.9 | 40.7, runs | 43.5, **refused** |
| Depression, Cassano | 18 | 191 | 9.3 | 14.7 | 40.2, runs | 43.1, **refused** |
| Anxiety, Maiello | 18 | 191 | 7.7 | 12.3 | 38.6, runs | 41.5, runs |
| Brain injury, Naeser | 30 | 318 | 9.5 | 15.1 | 38.3, runs | 41.1, runs |
| Parkinson's | 5 | 53 | 4.8 | 7.1 | 38.2, runs | 41.2, runs |

- **The other fixed-zone light protocols modelled are refused at both temperatures,** as they are on today's layout.
- **Today's layout** runs the same five at 25 °C and four at 30 °C: it keeps Cassano, at 41.6 °C.
- **The part fit runs three of these five:** Cassano, Maiello and Parkinson's. The other two need 30 modules, or 27 today.
- The whole helmet can shed 16.5 W of heat at 25 °C and 12.4 W at 30 °C, against 15.6 and 11.7 today.
- **Margins are thin:** 0.5 to 0.9 °C at 30 °C. The forehead pad, which closes an opening that lets warm air out, is not in the model.

### Why 45 mm lost protocols at 30 °C

**Dose per cm² is fixed, so heat grows with the lit area inside the protocol's zone.** It is not a fault of 45 mm. Any layout that covers the zone better meets it.

- The front zone holds 149 cm² of light today, 191 in the recommended layout and 194 at 45 mm. Cassano reaches 42 °C at about 165 to 170 cm² there.
- Parkinson's depends on how many module centres fall in the small motor zone. Five of 45 mm put it at 42.5 °C, three at 40.9.
- **In this pass the best 45 mm layout keeps the same three protocols at 30 °C as 40 mm.** Four of the five 45 mm searches within 2 % of the best kept only two.

| Would it bring Cassano back at 30 °C? | 40 mm | 45 mm |
|---|---|---|
| Light only the small-head slices | No: 42.9 °C | No: 43.5 °C. All front slices face brain |
| Count the two low temple sockets as temple, not front | No: 42.4 °C | No: 42.6 °C |
| Light about nine tenths of the zone's area | Yes | Yes |

**The last row is not open to us as engineers.** Leaving out a named socket is running a protocol in part, which `REQ-FWHUB-32` refuses. A smaller front zone is a new zone map, and that is a Clinical decision. The choice stays: refuse Cassano above about 28 °C (J, read between the two temperatures), or shed more heat.

## 6. Would all light types need both shapes?

**In practice, yes.** This was worked out on the old face and carries over, because it depends on zones and not on the edge.

**What goes in a socket now**

| Module | In a socket? | Used by |
|---|---|---|
| T1-A, 660 and 808 nm | Yes | 20 of the 22 fixed-zone light protocols, one of which asks for an 850 nm channel it lacks |
| T1-C, adds 1064 nm | Yes, planned | 2: Memory Boost, and Alzheimer's 1064 nm. Neither reaches its dose today (`OI-HEXTILE-21`) |
| Blank | Yes, every empty socket | Seal |
| Brain signals (EEG) | No: soft net | |
| Electrical stimulation (tDCS, tACS) | No: pads | |
| 1170 nm laser, magnetic coil, neck stimulator | No: separate applicators | |

Sound, visual and nerve stimulation were never in the sockets. **So "modalities" here means two kinds of light and a blank.**

**Which shape each protocol needs.** Large + small sockets in its zone.

| Protocols | Hexagon 45 + 25 | Hexagon 45 + pentagon | Hexagon 50 + pentagon |
|---|---|---|---|
| Whole head (4) | 29 + 4 | 24 + 9 | 21 + 6 |
| Front and back (2) | 29 + 2 | 24 + 7 | 19 + 6 |
| Whole top (5, one of them 1064 nm) | 22 + 4 | 17 + 9 | 16 + 6 |
| Deep Sleep, back | 16 + 2 | 11 + 6 | 10 + 5 |
| Front (6) | 13 + 0 | 13 + 1 | 9 + 1 |
| Parkinson's, motor strip | 5 + 0 | 5 + 1 | 3 + 1 |
| One side of the front (2, one of them 1064 nm) | 6 + 0 | 6 + 0 | 4 + 0 |
| Autism, temples | 0 + 2 | 0 + 2 | 2 + 0 |
| **Protocols that need the small shape** | **13 of 22** | **20 of 22** | **19 of 22** |

A protocol runs with every named socket filled with the right type, or not at all (`REQ-FWHUB-32`). It is never run on part of its zone. So:

| Module type | Both shapes? | If the small shape lacks it |
|---|---|---|
| **T1-A, 660 and 808 nm** | **Yes** | Every protocol in the last row but the 1064 nm one is refused: 12, 19 or 18 of them. The small sockets would then hold only blanks, and the gain is gone |
| **T1-C, 1064 nm** | Can start in the large shape only | Alzheimer's 1064 nm is refused. Memory Boost is not touched in these three layouts. Neither can run today in any shape |
| **Blank** | Yes | An empty socket has no seal |

- **Could the zones simply leave out the small sockets?** Yes, if Clinical redraws them. Those protocols would then run on the large modules alone, and the second shape would add nothing to them.

**Other costs of a second shape,** from the old face at 45 mm:

| | One shape | Two shapes |
|---|---|---|
| Modules and sockets, all filled, 14 mm | 908 g at 45 mm | 951 to 958 g, about 45 g more |
| Module types to stock: T1-A, T1-C, blank | 3 | 6, or 5 without a small T1-C |
| Moulds: body, window, seal lip, blank, pocket | 5 | 10 |
| Boards: light board for each light type, driver board | 3 | 6, or 5 |
| Heat post, catch, key | 1 each | 2 each. The pentagon needs a new kind of catch |
| Spares an owner keeps | Any module fits any socket | One set of each shape |


A smaller module can also be laid loose in a larger socket, so the key would have to stop it before the contacts meet.

## 7. Confidence

| Claim | Confidence (J) |
|---|---|
| A second shape gains less than 5 points on the brain target | About 90 % |
| 45 mm covers 1 to 4 points more than 40 mm | About 85 % |
| The recommended layout can be built with today's pocket | About 75 %. Boards and carriers are not drawn |
| Cassano is refused at 30 °C on it | About 80 % |

## 8. What is judgement here

The 5-point bar. The rule that a slice lights at half its area. Counting ground near a lit slice as worth up to half, falling to nothing at 13 mm, in the search. Averaging the three heads evenly. Taking, among searches within 2 % of the best, the one that keeps most protocols. Three or nine searches. 25 and 30 °C as the two rooms.

## 9. Limits

- Three heads, from models and not scans. "Faces the brain" is geometry.
- Layouts are left-right even. An uneven one might hold a little more.
- Two planned pairs were dropped to save time: hexagon 40 with a triangle, and hexagon 45 with a half-hexagon. On the old face neither did better than the pairs kept.
- The two-shape cases had three searches, one shape nine. More searches might add about a point to a pair. That does not reach the bar.
- Weight scales the parts of [weight.ts](../module-shape/weight.ts). Heat scales one module's path to other sizes.
- The boards, carriers, screws and cable routes of the new layout are not designed.

## 10. History: the old face

**These figures are for the 656 cm² usable inner face, before the target became the brain.** They are not to be compared with sections 1 to 5. Files: [pack.ts](pack.ts), [layouts.json](layouts.json), [ball.ts](ball.ts), [ball.json](ball.json), [analyse.ts](analyse.ts), [results.json](results.json), [second.ts](second.ts), [second.json](second.json), [figures.ts](figures.ts).

**Result then:** the best second shape added about 2 points of emitting area, with an error of about ± 3 between two layouts. One shape stayed best. The upper bound with no ground left over was 74 % at 40 mm and 77.5 % at 45 mm, so the loss is thin wedges in which a rigid module does not fit.

![Emitting share, old face](chart.svg)

| Large + small | Count | Emitting share, three searches | Gain over one shape, best / mean | Largest dark gap, mm | Mean gap to scalp, mm | Small module can hold today's post, contacts and catch |
|---|---|---|---|---|---|---|
| **Hexagon 40 alone** | 36 | 58.3 / 56.6 / 58.3 | | 25.3 | 8.0 | Yes |
| + pentagon, equal sides (23 mm) | 36 + 2 | 60.3 / 59.6 / 58.9 | 2.0 / 1.9 | 26.3 | 8.0 | No: catch |
| + hexagon 25 | 36 + 3 | 59.8 / 57.7 / 58.8 | 1.6 / 1.1 | 26.3 | 8.0 | No: sides too short |
| + half-hexagon | 36 + 2 | 59.6 / 58.0 / 58.9 | 1.3 / 1.1 | 26.1 | 8.0 | No: too narrow |
| + triangle, 40 a side | 34 + 6 | 58.9 / 57.9 / 58.3 | 0.7 / 0.7 | 25 | 8.1 | No: too narrow, catch |
| **Hexagon 45 alone** | 29 | 61.3 / 61.3 / 61.3 | | 26.3 | 8.1 | Yes |
| + hexagon 25 | 29 + 4 | 60.8 / 63.4 / 63.4 | 2.1 / 1.2 | 21.2 | 8.2 | No: sides too short |
| + strip, 45 by 20 | 29 + 2 | 61.0 / 61.9 / 63.1 | 1.8 / 0.7 | 20.3 | 8.2 | No: too narrow |
| + half-hexagon | 29 + 2 | 61.0 / 63.1 / 61.3 | 1.8 / 0.5 | 22.4 | 8.1 | Only with a smaller post |
| + hexagon 30 | 29 + 2 | 60.8 / 62.0 / 63.0 | 1.7 / 0.6 | 26.5 | 8.1 | Only with a smaller post |
| + rhombus, 30 a side | 25 + 13 | 60.7 / 62.9 / 62.9 | 1.6 / 0.9 | 21.2 | 8.0 | Only with a smaller post |
| + pentagon, equal sides (26 mm) | 24 + 9 | 62.5 / 61.3 / 62.3 | 1.2 / 0.8 | 22.8 | 8.2 | No: catch |
| **Hexagon 50 alone** (misses the heat target) | 24 | 64.2 / 64.2 / 64.2 | | 24.6 | 8.8 | Yes |
| + pentagon, equal sides (29 mm) | 21 + 6 | 64.2 / 66.2 / 62.9 | 2.0 / 0.2 | 27.4 | 8.6 | No: catch |
| + hexagon 35 | 24 + 1 | 65.4 / 64.2 / 64.5 | 1.2 / 0.5 | 24.9 | 8.7 | Tight |
| + hexagon 25 | 24 + 2 | 64.7 / 65.3 / 65.2 | 1.1 / 0.9 | 25.2 | 8.6 | No: sides too short |
| + hexagon 30 | 24 + 1 | 65.0 / 64.2 / 64.8 | 0.8 / 0.5 | 25.4 | 8.8 | Only with a smaller post |
| + half-hexagon | 23 + 3 | 64.2 / 64.2 / 65.0 | 0.8 / 0.3 | 23.6 | 8.6 | Only with a smaller post |
| Square 37 + triangle, equal sides | 35 + 10 | 60.7 / 59.1 / 59.1 | | 22.3 | 7.8 | No |
| Octagon 45 + square 19 | 27 + 18 | 57.5 / 59.7 / 59.6 | | 20.5 | 8.1 | No |
| Square 37 + square 22 | 36 + 4 | 58.0 / 58.7 / 58.7 | | 24.2 | 7.9 | Only with a smaller post |


![Socket maps, old face](maps.svg)

### The soccer ball itself

The ball's 12 pentagons and 20 hexagons were laid on the head in 30 positions, then allowed to settle. The finer patterns of the same family also have 12 pentagons, with more hexagons.

| Pattern on a whole ball | Best hexagon size tried, mm | On the head | Emitting share, best / typical position |
|---|---|---|---|
| 12 + 20, the soccer ball | 82 (largest tried) | 6 hexagons + 4 pentagons | 67.0 / 59.2 % |
| 12 + 30 | 70 | 8 + 5 | 62.4 / 49.7 % |
| 12 + 80 | 45 | 27 + 3 | 61.0 / 52.6 % |
| 12 + 110 | 39 | 37 + 3 | 59.3 / 53.2 % |

- **The size is fixed by the count.** With 32 pieces round a head, each must be huge. An 82 mm hexagon would make about 6.3 W of heat at today's brightness and need a heat path of 0.9 K/W, against 4.29 today. It is not buildable here, and one 60 mm hexagon alone already reaches 67.9 %.
- **With modules of 40 to 45 mm the pentagons almost vanish:** three among 30 or 40. They are the places where a hexagon grid must bend.
- **A head is longer than it is wide and is cut off at the rim,** so equal rigid pieces do not close on it. Seams open in some places and the pieces at the rim are lost.

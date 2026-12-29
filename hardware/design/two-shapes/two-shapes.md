# One module shape or two?

**Status:** Working draft, 2026-12-29. Not a controlled document.

**This compares shapes on the old target, the 656 cm² usable inner face.** The principal has since changed the target to the part of the face from which light can reach the brain, with modules lit in slices ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8). **The recommendation below is given for the old face and has to be tested on the new one.** The answer on light types (section 5) should carry over.

**Basis:** The same face, margins, flat modules and search method as [module-shape.md](../module-shape/module-shape.md): 2.5 mm border, 1 mm gap, 5 mm to the edge. Sockets are 14 mm deep. The 1170 nm laser is a separate applicator.

**Files:** [mix.ts](mix.ts) holds the shapes and the packer. [pack.ts](pack.ts) makes [layouts.json](layouts.json), [ball.ts](ball.ts) makes [ball.json](ball.json), [analyse.ts](analyse.ts) makes [results.json](results.json), [second.ts](second.ts) makes [second.json](second.json), [figures.ts](figures.ts) draws the figures. Each takes `--check`. The full search takes about 15 minutes.

**Everything here is calculated. Nothing has been measured.**

## 1. Answer

- **One shape is still best on the old face.** The best second shape adds about 2 points of emitting area. The search error is about ± 2 on each layout, so about ± 3 between two.
- **A soccer ball does not help a head.** Its two shapes close only on a whole sphere, and with modules near 80 mm. At 45 mm the ball pattern gives 61.0 %, one hexagon 61.3 %.
- **Would every light type need both shapes? In practice, yes.** With the second shape spread over the head, 19 or 20 of the 22 light protocols need it in the two pentagon pairs of section 5. A light type missing from it means those protocols are refused. Only the 1064 nm type could wait.
- **Heat takes the gain away.** The helmet can shed a fixed amount of heat. More lit area at the same dose needs more of it.
- **If more area is wanted, thin the border.** From 2.5 to 1.5 mm it adds about 6 points with one shape and today's sockets.

![Emitting share](chart.svg)

## 2. Where the area goes, and the most two shapes could reach

Seen straight on, as shares of the 656 cm². These read about 1 point higher than module area divided by face area, because a flat plate hides slightly less of a dome than its own area.

| Layout | Emits light | Borders inside modules | Between modules | Rim and keep-outs |
|---|---|---|---|---|
| Today, 34 hexagons of 40 mm | 55.6 % | 17.3 % | 18.2 % | 8.9 % |
| 40 mm packed again, 36 | 58.9 % | 18.1 % | 16.8 % | 6.2 % |
| 45 mm, 29 | 62.1 % | 16.3 % | 15.7 % | 5.8 % |
| 50 mm, 24 | 65.3 % | 15.1 % | 15.9 % | 3.7 % |
| Best pair at 45: hexagons 45 and 25 | 64.3 % | 17.6 % | 13.4 % | 4.8 % |
| Best pair at 50: hexagon 50 and pentagon | 67.2 % | 16.3 % | 12.4 % | 4.1 % |

**A second shape can only win back ground between modules and at the rim.** It cannot touch the borders, and each small module brings more border of its own.

| Upper bound | Largest module 40 mm | 45 mm | 50 mm |
|---|---|---|---|
| Any mix of shapes, no ground left over at all | 74 % | 77.5 % | 80.6 % |
| Best one-shape layout, every scrap left over then filled with 25 mm hexagons | 71 % | 74 % | 76 % |
| One shape, found | 58.3 % | 61.3 % | 64.2 % |
| Two shapes, found | 60.3 % | 63.4 % | 66.2 % |

- The first row is the emitting field over the module with half the gap added, for the largest module, corrected for the dome. Smaller modules only lower it: 58.8 % for a 25 mm hexagon.
- So there is room on paper, about 12 points. **The searches recover about 2 of them.** The scraps are thin wedges, and a rigid module does not fit in a wedge.

## 3. The sweep

Best of three searches, with the spread. The one-shape rows were run through the same search, so they compare fairly.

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

- **Small modules earn little.** Two to four 25 mm hexagons add 1.1 to 2.1 points. Each emits 3.5 cm², a third of today's module, and weighs 12 g with its socket, almost half.
- **Zones and protocols:** every pair but one has a module in all 15 zones and serves all 22 fixed-zone protocols when full. The exception, hexagon 50 and half-hexagon, misses two zones and one protocol. One 45 mm layout here also misses two zones, but another one-shape 45 mm layout has all 15 ([module-shape.md](../module-shape/module-shape.md) §5).
- **Scalp gap** follows the large module. The second shape does not change it.
- **Depth does not matter here.** Modules lean apart, so the inner corners decide. The best two pairs keep 1.0 mm at 14 or at 16 mm deep.
- **What a small module would leave out:** today's 13 mm post, or two of its three light strings, or the two-leaf catch. A pentagon has no opposite sides, so it needs a new catch.

![Socket maps](maps.svg)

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

### How sure these figures are

- **Search spread:** up to 3.4 points between the three searches of one pair, up to 1.6 for one shape. Longer searches of the 40 and 45 mm hexagon alone, about three times the moves, found nothing better.
- **No overlap, by another test:** thousands of points spread through each body were tested against every neighbour in the pairs 45 + 25 and 50 + pentagon. None is closer than 1.01 mm.
- **A second search that shares only the face and the outlines** took large hexagons from the engine of [checks/packing](../checks/packing/) and dropped small ones where they fit, without nudging. It found 59.7 % at 45 + 25 (28 + 1) and 61.5 % at 50 + pentagon (23 + 0). It is a weaker search, so it does not prove the best. It does show that a good hexagon layout leaves almost no hole for a small module.
- **None of this proves the most possible.**

## 4. Cheaper ways to gain with one shape

| Change | Today, 34 | 40 mm again, 36 | 45 mm, 29 | Cost |
|---|---|---|---|---|
| Border 2.5 mm, now | 55.0 % | 58.3 % | 61.3 % | |
| **Border 2.0 mm** | 58.2 % | 61.6 % | 64.4 % | New light board and window |
| **Border 1.5 mm** | **61.5 %** | **65.1 %** | **67.6 %** | The same. Whether wall, window skirt, catch and seal fit in 1.5 mm is not checked |
| Light strips fixed in the frame, wherever bare ground is at least 10 mm wide | up to +6.7 | up to +3.7 | up to +4.2 | Every strip cut to its place, not swappable, own wiring and no heat post |
| A second module shape at that size | | +2.0 | +2.1 | Section 6 |

- **Every row beats or equals a second shape.** Thinner borders gain three times as much.
- The frame strips are a ceiling, not a design. They would light ground that the user cannot replace.

## 5. Would all light types need both shapes?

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
- **Could the small sockets be kept to one region,** say the temples and rim? Then only the protocols there need both shapes. I did not search for that. **This is the case to look at again on the new target,** where the lower rim may want a different piece.
- **Dose:** per square centimetre it is the same in both shapes. Each shape needs its own current setting and light calibration to hold that.

## 6. Heat, weight, parts and the user

**Heat.** The helmet sheds about 24.6 W of electrical input at 25 °C with every socket lit, and 18.4 W at 30 °C ([thermal.md](../checks/thermal/thermal.md)). A second shape does not change that. A protocol's dose is per square centimetre, so more lit area asks for more heat.

| | Today | 45 mm alone | 45 + 25 | 45 + pentagon | 50 + pentagon |
|---|---|---|---|---|---|
| Input allowed with every socket lit, mW/cm², 25 / 30 °C | 68 / 51 | 61 / 46 | 59 / 44 | 60 / 45 | 57 / 42 |
| Protocols that fit, 25 °C, typical LEDs | 5 | 5 | 5 | 5 | 5 |
| The same, 30 °C | 4 | 2 | 2 | 1 | 2 |

- **Heat caps the light before area does.** With every socket filled, more area spreads the same light thinner. It helps only protocols well under the heat limit.
- The 30 °C counts fall for one larger shape too. They come from zones that now hold more lit area. A protocol over the limit is refused, not dimmed. I held each zone's heat allowance at today's figure, which is a little harsh when the zone grows.
- **In one module** the heat per square centimetre is the same. A smaller module needs a smaller post, but its fixed parts take the same room, so its heat path gets harder to fit, not easier.

| | One shape | Two shapes |
|---|---|---|
| Modules and sockets, all filled, 14 mm | 908 g at 45 mm | 951 to 958 g, about 45 g more |
| Module types to stock: T1-A, T1-C, blank | 3 | 6, or 5 without a small T1-C |
| Moulds: body, window, seal lip, blank, pocket | 5 | 10 |
| Boards: light board for each light type, driver board | 3 | 6, or 5 |
| Heat post, catch, key | 1 each | 2 each. The pentagon needs a new kind of catch |
| Spares an owner keeps | Any module fits any socket | One set of each shape |

The counts of moulds and boards are mine, from the parts in [structure.md](../structure/structure.md) and [tile.md](../tile/tile.md). No price is worked out.

**The user.** Two shapes that look different answer "which goes where" by sight, so part of the principal's first aim holds. Three things are lost:

- **A module can no longer move to any socket.** An owner who moves modules between protocols, or replaces one, must have the right shape.
- **A smaller module can be laid loose in a larger socket.** Both the 25 mm hexagon and the pentagon would drop in. The key must stop that before the contacts meet.
- **Buying is harder:** how many of each shape do I need?

## 7. Recommendation

**For the old 656 cm² face: keep one shape.**

- **What would count as "significantly better":** at least 5 points over the best single shape no wider than the larger of the two. That is judgement: clear of the ± 3 error between two searches, and near what a 1.5 mm border gives with far less work.
- **Found: 2.1 points at best, 0.2 to 1.9 on average.** That does not clear the error, let alone the bar.

| Claim | Confidence (judgement) |
|---|---|
| Two shapes gain less than 5 points on the old face | About 90 % |
| The soccer-ball pattern gives nothing at 40 to 50 mm | About 95 % |
| Both shapes would need the 660 and 808 nm module | About 95 % |
| One shape is best on the new target | **Not known.** A lower, uneven rim and part-lit modules change where the loss is |

**Next:** run the same comparison on the new target. [mix.ts](mix.ts) already takes another target region, a separate region where module centres may stand, another rim line, and modules lit in slices (the `AIM` settings). They were tried on one module only.

## 8. What is judgement here

The 5-point bar; corner rounding of 2 mm; 28 to 35 mm as the size below which today's inside parts get tight; the list of small sizes tried; the heat allowance of a zone held at today's value; the mean dome radius of 96 mm in the upper bound; the head's proportions used to lay the ball pattern. Weights scale the parts of [weight.ts](../module-shape/weight.ts).

## 9. Limits

- Six planned pairs were dropped when the target changed, among them hexagon 40 with a 20 or 30 mm hexagon. Other sizes might gain a point more.
- Layouts are left-right even. An uneven one might hold a little more.
- Heat limits come from a model of the 16 mm module. The 14 mm one sheds about 2 % less.

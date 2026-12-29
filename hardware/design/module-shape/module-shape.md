# One module shape for every socket

**Status:** Working draft, 2026-12-29. Not a controlled document.

**Basis:** The design priorities in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8. Today's design is the one in [structure.md](../structure/structure.md), [tile.md](../tile/tile.md) and [layout34.md](../layout34/layout34.md): 34 sockets, a flat hexagon 40 mm across its flats, 20 modules as standard. The head models are those of [two-size](../checks/two-size/). Weights are those of structure.md and [weight-report.md](../checks/weight/weight-report.md).

**Files:** [geom.ts](geom.ts) holds the geometry and margins. [pack.ts](pack.ts) makes [layouts.json](layouts.json), [analyse.ts](analyse.ts) makes [sweep.json](sweep.json), [curvature.ts](curvature.ts) makes [curvature.json](curvature.json), [weight.ts](weight.ts) makes [neck.json](neck.json), [second.ts](second.ts) makes [second.json](second.json), [figures.ts](figures.ts) draws the figures. Each takes `--check`. The full packing run takes about 30 minutes; its check takes under a minute.

**Everything here is calculated. Nothing has been measured.** Head shapes are models, not scans.

## 1. Results

- **Keep the 40 mm hexagon and give it a flat face.** At one size, eight shapes differ by 3.9 points of emitting area, and the error is about ± 2 on each.
- **Size matters more than shape.** Emitting share runs from 47.6 % with 90 small hexagons to 61.3 % with 29 at 45 mm and 64.2 % with 24 at 50 mm. Today's 34 give 55 %.
- **Heat sets the upper size.** By my scaling, 45 mm just meets the heat target and 50 mm just misses it.
- **The fallback is a 45 mm hexagon:** 29 sockets, 15 modules for the light of today's 20.
- **One module does not yet fit every socket on paper.** The documents disagree on a flat or domed face, Pro modules are 2 mm deeper than the socket, and the key that sets the turn is not drawn.
- **A flat face beats any fixed curve.** A curve breaks into the fixed inner space and has to move out by more than it gains.
- **The neck load does not depend on the module shape.** Upright the helmet is nearly balanced, 0.16 N·m. At 40° forward it adds 1.34 N·m, half as much as the head itself. Only less weight or outside support helps.
- **All 22 light protocols still run** with every socket filled, and ten with a part fit, for hexagons of 40 and 45 mm.

## 2. Does every module go in every socket today?

**In intent, yes. In the drawings, not yet.** One pocket is moulded 34 times, and all 34 mating faces are the same. Three things are not settled.

| Item | Same in all 34? | What differs or is missing |
|---|---|---|
| Outline | Yes | 40 mm across flats, one pocket |
| Skin-side face | **Documents disagree** | `NP-HEX-ZM-001` §3 and `NP-HW-HEXTILE-001` give the module and its seat a dome of 87 mm radius. structure.md and tile.md draw both flat. A domed module does not seat in a flat socket |
| Depth | **Not for Pro** | Sockets are 14 mm deep. The Pro tiles need 16 mm. Rule `REQ-UPG-03` wants one socket for both tiers |
| Keying | **Not drawn** | One key, the same on every tile type, sets which of six turns is right. It has no size or place yet ([mechanical.md](../interfaces/mechanical.md)) |
| Turning position | Yes for the module, no for the socket | A module goes in one way round. The pocket itself is turned on the head, socket by socket, for finger room. So the correct turn looks different from place to place, and the key must be easy to feel |
| Plug | Yes | 20 contacts, same place in the pocket |
| Catch | Yes, but finger room differs | Two leaves on opposite sides. Least room 2.5 to 4 mm, tightest at sockets 9, 12 and 19 |
| Cooling | Same insert, not the same temperature | Sockets 2, 5, 7, 9, 12 and 19 run hottest. No module is refused for it |
| Behind the socket | No, and it does not matter to the module | Seven controller boards of different outline; nine narrow gaps between pockets filled; six pockets only 2.4 mm from the ear notch |
| Blanks | Fit everywhere | A blank has no heat post |

**What to settle:** flat face on both parts (section 3), one depth of 16 mm if Pro modules must fit, and a sized key.

Going to 16 mm makes the shell 2 mm larger all round, 270 × 224 × 173 mm, and adds about 55 g (section 7).

## 3. How the socket takes up the curve

![Flat modules on a curved face](fig3-section.svg)

The curve is judged over 20 mm, about half a module. Each cell gives the 5, 50 and 95 % points of the area.

| Face | Radius the tight way, mm | Radius the flat way, mm |
|---|---|---|
| Inner face, fixed | 68 / 81 / 119 | 99 / 113 / 225 |
| Scalp, small, 5th percentile | 57 / 67 / 102 | 73 / 90 / 183 |
| Scalp, median | 61 / 73 / 114 | 83 / 100 / 209 |
| Scalp, large, 95th percentile | 65 / 79 / 126 | 91 / 109 / 234 |

- **The tight direction runs side to side** over 88 % of the inner face, and front to back over 11 %. The tight curve is about 1.4 times the flat one.
- **So no single module curve matches.** It would have to change with place and direction, and the same module would no longer fit any socket either way round.

**The answer: a flat module, and a socket that leans.** Each pocket stands square to the inner face at its own centre. The curve appears only as the angle between neighbours, and the frame fills the wedge.

| Between neighbours, 40 mm module | Value |
|---|---|
| Angle, median and largest | 25° and 36° |
| Least gap at the inner corners | 1.0 mm, set by rule |
| Gap at the outer backs, least and median | 5.3 and 10.1 mm |

They fan apart. The inner corners meet first, everywhere, because the head is domed everywhere.

### Flat, curved or soft

Gaps are from the module face to the scalp, for a small, a median and a large head.

| Face, 40 mm hexagon | Mean gap, mm | Mean angle to the scalp | Pokes inside the fixed inner face by | Median gap once moved out |
|---|---|---|---|---|
| **Flat** | 12 / 8 / 4.1 | 11.5 / 9.2 / 8° | 0.4 mm | 8.4 mm |
| Curve of 200 mm radius | 11.5 / 7.6 / 3.6 | 9.7 / 6.4 / 4.5° | 1.4 mm | 9 mm |
| Curve of 150 mm radius | 11.4 / 7.4 / 3.5 | 9.3 / 5.9 / 3.4° | 1.7 mm | 9.1 mm |
| Curve of 120 mm radius | 11.2 / 7.2 / 3.3 | 9.1 / 5.4 / 2.7° | 2.2 mm | 9.4 mm |
| Curve of 100 mm radius | 11.1 / 7 / 3.1 | 8.9 / 5.2 / 2.3° | 2.6 mm | 9.6 mm |
| Curve of 87 mm radius | 10.9 / 6.9 / 3 | 8.9 / 5.2 / 2.4° | 3 mm | 9.9 mm |
| Curve of 75 mm radius | 10.7 / 6.7 / 2.8 | 9 / 5.4 / 3.1° | 3.5 mm | 10.2 mm |

- **A curve saves up to 1 mm of gap and then loses more.** Its rim comes towards the head and breaks into the fixed inner space. The module must then move out by that amount, and the median gap ends larger than with a flat face.
- **Best fixed curve: none worth having.** A radius of 200 mm is the least bad. It cuts the angle from 9° to 6.5° and costs 0.5 mm of gap.
- **Pressure points.** A flat face puts its middle nearest the head. The nearest a face comes to the scalp is 1.6, 1.7, 1.4 mm on the small, median and large head. A domed face puts six rim corners nearest instead.
- **A soft clear face fills the gap but presses.** To cover the uneven gap under one module it must be about 6.6 mm thick, which adds about 7.2 g a module. Squeezed by half, 20 modules would press on the head with about 200 N in all. That is far too much. It also traps hair and adds heat resistance. (The gel stiffness of 20 kPa is judgement.)
- **Light in the seams.** On the median head the scalp under a module gets 55 % of the light leaving the face, under a seam 31 %, and in the larger gaps 9 %. Light spreads into the seams, but little reaches scalp more than 4 mm outside a module.

## 4. Margins used in the comparison

| Margin | Value | From |
|---|---|---|
| Module edge to emitting field | 2.5 mm all round | tile.md: 35 mm field in a 40 mm module |
| Between two modules at the face | 1.0 mm | The rule behind today's layout |
| Between two modules from 2.5 mm deep outward | 1.3 mm | One 0.7 mm wall and 0.3 mm each side, structure.md. Checked after packing |
| Module to the shell's edge | 5 mm, measured up | The rule behind today's layout |
| Front and rear fit parts | 60 × 20 mm kept clear at each end | Same |
| Corner rounding | 2 mm | Judgement |

**Usable inner face: 656 cm²,** at least 5 mm above the edge and outside the two fit strips. All shares below are of this area. The whole inner face is 711 cm².

## 5. Shape and size

![Emitting share by size and shape](fig1-share.svg)

Shapes are compared at one module area. "40" means the area of a hexagon 40 mm across flats. Modules may turn freely.

### Eight shapes at the 40 mm area

| | Size, mm | Sockets, three searches | Emitting share (best) | Largest dark gap, mm | Mean gap to scalp, mm | Zones with a module | Face to outside, mm | Today's post, contacts and catch fit |
|---|---|---|---|---|---|---|---|---|
| **Today** | 40 across flats | 34 | **55 %** | 26.7 | 7.9 | 15 of 15 | 25 | Yes |
| Hexagon | 40 across flats | 36 / 35 / 36 | **58.3 %** | 24.4 | 8 | 15 of 15 | 24.9 | Yes |
| Long hexagon | 35.1 by 52.7 | 37 / 37 / 36 | **59.6 %** | 22.5 | 8 | 15 of 15 | 25.8 | Yes |
| Circle | 42 across | 35 / 35 / 35 | **57.4 %** | 25.1 | 7.7 | 15 of 15 | 24.5 | No |
| Square | 37.2 by 37.2 | 35 / 36 / 36 | **57 %** | 20.9 | 8 | 15 of 15 | 25.7 | Yes |
| Rectangle | 44 by 31.5 | 35 / 36 / 36 | **56.7 %** | 23.7 | 8.1 | 15 of 15 | 25.8 | Yes |
| Long rectangle | 52.6 by 26.3 | 36 / 37 / 36 | **57.3 %** | 22.7 | 8 | 15 of 15 | 26.6 | Yes |
| Rhombus | 40 a side, 60° | 36 / 36 / 36 | **55.7 %** | 24.6 | 8.1 | 15 of 15 | 28 | Yes |
| Triangle | 56.6 a side | 37 / 38 / 36 | **57.6 %** | 29.9 | 7.9 | 15 of 15 | 27.3 | No |

### The hexagon by size

| Across flats, mm | Sockets, three searches | Emitting share (best) | Largest dark gap, mm | Mean gap to scalp, mm | Zones | Protocols with every socket filled | Modules for today's light | Protocols then | Contacts, every socket |
|---|---|---|---|---|---|---|---|---|---|
| 25 | 89 / 90 / 88 | **47.6 %** | 24.1 | 7.3 | 15 of 15 | 22 of 22 | 61 | 10 | 1800 |
| 30 | 62 / 63 / 62 | **52 %** | 18.2 | 7.6 | 15 of 15 | 22 of 22 | 39 | 10 | 1260 |
| 35 | 46 / 45 / 46 | **54.7 %** | 23.3 | 7.8 | 15 of 15 | 22 of 22 | 27 | 10 | 920 |
| 40 | 36 / 35 / 36 | **58.3 %** | 24.4 | 8 | 15 of 15 | 22 of 22 | 20 | 10 | 720 |
| 45 | 28 / 29 / 29 | **61.3 %** | 25.6 | 8.1 | 15 of 15 | 22 of 22 | 15 | 10 | 580 |
| 50 | 24 / 24 / 23 | **64.2 %** | 24.7 | 8.8 | 15 of 15 | 22 of 22 | 12 | 10 | 480 |
| 55 | 20 / 19 / 19 | **66.1 %** | 27.6 | 8.8 | 13 of 15 | 21 of 22 | 10 | 9 | 400 |
| 60 | 15 / 16 / 17 | **67.9 %** | 46.2 | 9 | 15 of 15 | 22 of 22 | 8 | 10 | 340 |

*Modules for today's light* is how many give the light area of today's 20. *Protocols then* is how many of the 22 fixed-zone light protocols they can serve without moving a module.

- **Small modules lose to their margins.** At 25 mm less than half the face emits, with about 90 sockets. Every 5 mm of width adds about 3 points.
- **The hexagon has no peak up to 60 mm.** The circle, square, triangle and rhombus stop gaining at about 55 mm. Something else must set the upper size, and heat does it first (next table). Zones come second: from 45 mm up, some of the three layouts leave two of the 15 zones empty.
- **At one size, shape hardly matters.** The eight shapes lie within 3.9 points at the 40 mm area. One socket is worth about 1.6 points.
- **Fixing every module's turn costs one to three sockets** at 40 to 50 mm and buys only a tidier look. The table is in sweep.json.

| Shape | What decides against it |
|---|---|
| Circle | No flat for the catch, needs a separate key, triangular gaps the frame must fill |
| Square, rectangle | Two or four turns, good handling, but corners reach further out: 1 to 2 mm more shell thickness for no more light |
| Rounded triangle | No opposite sides for the two-leaf catch, long corners, about 2 mm thicker shell |
| Rhombus | Sharp corners stand furthest off the curve: about 3 mm thicker shell |
| Long rectangle, long hexagon | Only two turns, which helps keying. No more light |
| Hexagon under about 28 mm | Sides too short for today's catch. Under about 35 mm the post and contacts get tight |

### Heat, cost and handling

| | Hexagon 40, today | Hexagon 45 | Hexagon 50 |
|---|---|---|---|
| Emitting field each, cm² | 10.61 | 13.86 | 17.54 |
| Heat each at today's brightness, W | 1.3 | 1.7 | 2.15 |
| Heat path needed, K/W | 4.29 | 3.28 | 2.6 |
| Heat allowed per cm² with every socket filled, 25 / 30 °C room, mW | 67 / 50 | 60 / 45 | 57 / 43 |
| Modules, part fit / every socket | 20 / 34 | 15 / 29 | 12 / 24 |
| Contacts, every socket | 680 | 580 | 480 |
| Median modules a protocol uses, every socket filled | 27 | 22 | 19 |
| Longest way across, mm | 46.2 | 51.3 | 57.1 |

- **Dose limits do not move with size.** They are per square centimetre, and brightness is the same.
- **The whole-helmet heat limit does not move either.** It is 24 W at 25 °C with every socket filled. It is shared over the light area.
- **Each larger module needs a better heat path,** in step with its area. A wider post gives most of that. The sideways flow in the plate behind the LEDs does not improve with size (0.53 K/W, structure.md), and the hot spot over the insert improves only with width.
- **By that sum the margin on the 42 °C limit goes from 8 % at 40 mm to about 3 % at 45 mm, and at 50 mm it is missed by about 3 %.** This is my scaling of the structure.md figures, not a heat model.
- **Cost direction:** parts that repeat in each module (driver, contacts, catch, post) fall with the count. Board area hardly changes. No price is worked out here.

### How far the packing can be trusted

- **Search spread:** three searches with different starts differ by up to 2 sockets at 40 to 50 mm. Take ± 1 socket, or ± 2 points of share.
- **Another program:** the engine of [checks/packing](../checks/packing/) finds 35 for hexagon 40 (here 36), 28 for hexagon 45 (here 29), 35 for circle 40 (here 35).
- **Another collision test:** thousands of points spread through each body were tested against every neighbour in five layouts. None lies inside a neighbour; the least sideways distance is 1.01 mm.
- **None of these proves the most possible.** They show the layouts are real, and that a second search does no better.

## 6. Where the sockets would fall

![Socket maps](fig2-maps.svg)

The re-packed 40 mm layout has two more sockets than today's. A flat face leaves more room at the inner corners than the domed one today's layout was packed for. The rest is within the search error. These are trial layouts, not socket maps.

## 7. Outer size and mass, with the inner shape fixed

The inner shape stays 216 × 170 × 146 mm. The shell must clear the pocket's farthest corner, so a wider flat module pushes the outer face out.

| Design | Face to outside, mm | Outside, mm | Part fit, g | Every socket filled, g |
|---|---|---|---|---|
| Today, 14 mm deep | 25.0 | 266 × 220 × 171 | 2,040 | 2,260 |
| Today, 16 mm deep for Pro | 27.0 | 270 × 224 × 173 | about 2,095 | about 2,330 |
| Hexagon 45 | 25.7 | 267 × 221 × 172 | 2,010 | 2,290 |
| Hexagon 50 | 26.6 | 269 × 223 × 173 | 2,000 | 2,300 |

- Goggles and ear cups are included. Without them, take off 197 g.
- Small modules would save at most 1 mm, because the boards and pins behind the frame keep their height (judgement).
- The 16 mm line is today's part fit plus about 19 g of shell and 36 g of longer walls and posts.

## 8. Weight, balance and the neck

![Neck moment](fig4-neck.svg)

The moment is the turning force the neck muscles must hold, sitting still. Positive means forward. Positions are on the median head.

| Design and fit | Mass, g | Balance point from the ear canals, mm | From the head's own balance point, mm | Moment at the skull joint, N·m, upright / 20° / 40° | At the base of the neck |
|---|---|---|---|---|---|
| Today: part fit, 20 modules, goggles and ear cups on | 2,040 | 10 behind, 63 above | 19 behind, 35 above | 0.16 / 0.80 / 1.34 | -0.05 / 1.38 / 2.64 |
| Today: part fit, 20 modules, goggles and ear cups off | 1,840 | 15 behind, 71 above | 23 behind, 43 above | 0.06 / 0.69 / 1.23 | -0.13 / 1.22 / 2.41 |
| Today: every socket filled, goggles and ear cups on | 2,260 | 16 behind, 64 above | 25 behind, 36 above | 0.05 / 0.77 / 1.39 | -0.18 / 1.41 / 2.84 |
| Today: every socket filled, goggles and ear cups off | 2,060 | 21 behind, 71 above | 29 behind, 43 above | -0.05 / 0.66 / 1.29 | -0.27 / 1.25 / 2.61 |
| Hexagon 45: part fit, 15 modules, goggles and ear cups on | 2,010 | 9 behind, 62 above | 17 behind, 34 above | 0.18 / 0.80 / 1.33 | -0.02 / 1.38 / 2.62 |
| Hexagon 45: part fit, 15 modules, goggles and ear cups off | 1,820 | 14 behind, 70 above | 22 behind, 42 above | 0.08 / 0.70 / 1.22 | -0.10 / 1.22 / 2.39 |
| Hexagon 45: every socket filled, goggles and ear cups on | 2,290 | 16 behind, 64 above | 24 behind, 36 above | 0.05 / 0.78 / 1.41 | -0.18 / 1.44 / 2.88 |
| Hexagon 45: every socket filled, goggles and ear cups off | 2,100 | 21 behind, 71 above | 29 behind, 43 above | -0.05 / 0.67 / 1.31 | -0.26 / 1.27 / 2.65 |
| Hexagon 50: part fit, 12 modules, goggles and ear cups on | 2,000 | 7 behind, 62 above | 15 behind, 34 above | 0.23 / 0.84 / 1.35 | 0.03 / 1.41 / 2.63 |
| Hexagon 50: part fit, 12 modules, goggles and ear cups off | 1,800 | 11 behind, 70 above | 19 behind, 42 above | 0.13 / 0.73 / 1.25 | -0.05 / 1.25 / 2.40 |
| Hexagon 50: every socket filled, goggles and ear cups on | 2,300 | 15 behind, 63 above | 23 behind, 35 above | 0.07 / 0.79 / 1.42 | -0.16 / 1.45 / 2.89 |
| Hexagon 50: every socket filled, goggles and ear cups off | 2,100 | 20 behind, 70 above | 28 behind, 42 above | -0.03 / 0.69 / 1.32 | -0.24 / 1.29 / 2.66 |

The head alone, taken as 4.5 kg (judgement), puts on 1.2, 2.0 and 2.6 N·m at the same joint.

- **Upright, the helmet is nearly balanced.** Its balance point is about 10 mm behind the ear canals and 60 mm above them. The head's own is about 8 mm in front and 28 mm above.
- **Leaning forward, height does the harm.** At 40° today's helmet adds half as much again as the head alone. No design here changes the 40° figure by more than about 5 %.
- **The three designs cannot be told apart.** The differences come from which sockets are filled.

### What would help

| Change to today's part fit | Mass, g | Moment at the skull joint, N·m, upright / 20° / 40° |
|---|---|---|
| None | 2,040 | 0.16 / 0.80 / 1.34 |
| 150 g of ballast at the rear rim | 2,190 | 0.00 / 0.67 / 1.26 |
| Goggles off only | 1,980 | 0.08 / 0.71 / 1.26 |
| Head end of the cable moved to the off-head unit (Safety forbids: it holds the cut-off) | 1,950 | 0.24 / 0.86 / 1.38 |
| Fit parts behind the ears (20 mm further back) | 2,040 | 0.12 / 0.76 / 1.31 |
| An arm taking 60 % of the weight at the balance point | 820 | 0.06 / 0.32 / 0.53 |

- **Counterweight: no.** It removes the last 0.16 N·m upright, adds 150 g, and helps little at 40°.
- **Moving the cable's head end off the head makes the balance worse,** though it saves 87 g. It is a useful weight at the rear, and it holds the safety cut-off.
- **An arm or stand that carries part of the weight is the only change that matters** when leaning. Sitting back against a headrest may do the same, if the rear sockets can bear it.

### Published limits

None was made for a person sitting still at home for 20 to 60 minutes.

| Source | What it says | Made for |
|---|---|---|
| [Whole-head brain scanner helmet](https://pmc.ncbi.nlm.nih.gov/articles/PMC8274815/) | 1.7 kg "too heavy for effective use"; 0.7 to 1.0 kg tolerated in related work | Seated people under a rigid measuring helmet. **The nearest use to ours** |
| [Review of head-worn displays, 2021](https://mdpi.com/2076-3417/11/15/6802) | About 1.0 kg as the most that is acceptable | Virtual-reality headsets, front-heavy |
| [US Army health hazard page](https://ph.health.mil/topics/workplacehealth/hha/Pages/Hazard-Category---Musculoskeletal-Trauma.aspx) | Balance point no more than 2 cm behind and 9.5 cm in front of the ear notch. The mass limit was cut off in the extract | Soldiers on foot. Ours, at 1 cm behind, is inside |
| US Army aviation curves, [McEntire and Shanahan 1998](https://apps.dtic.mil/sti/pdfs/ADA329484.pdf) | A mass and position curve exists. **Its figures could not be read** | Helicopter crews: vibration and crashes |
| US Army flight helmet note (search extract) | Under 4.4 lb, 2.0 kg | Flight helmets with displays |
| [Counterweight study](https://content.iospress.com/articles/occupational-ergonomics/oer245) | A 600 g counterweight did not lower neck muscle work; posture mattered more than helmet set-up | Helicopter crews with night goggles |

All are read as search extracts. The project's own 2.0 kg ceiling and 1.7 kg target are judgement. **Today's 2.04 kg with goggles and ear cups is over both of the first two figures.** Changing the module shape does not fix that.

Joint positions: [Chancey 2007](https://scholars.duke.edu/publication/710858) for the skull joint, and [a head model paper](https://pmc.ncbi.nlm.nih.gov/articles/PMC2605616/) for the head's balance and the neck base. That the second paper measures from the ear canal is my reading.

## 9. Recommendation

**Keep the hexagon, 40 mm across flats, with a flat face. Keep the 34 sockets.** At the same size, no other shape beats it by more than the error.

**A larger size does beat it.** The 50 mm hexagon emits from 64.2 % of the face, 5.9 points over the 40 mm module packed the same way, against an error of about ± 3 between the two. I do not recommend it yet: by my sum it misses the heat target, and more of its light falls across zone borders (16 % against 11 %). With 12 to 20 modules fitted, the light area is the same either way; the gain shows only when every socket is filled, and there the whole-helmet heat limit caps the light.

**Fallback: the same hexagon at 45 mm.** It gives 29 sockets and 61.3 % emitting, against 34 and 55 % today and 36 and 58.3 % for the 40 mm module packed the same way. The gain over the re-packed 40 mm is 3.0 points, about the size of the error, though the rise with size appears in all eight shapes. Its real merit is count: 15 modules in place of 20 for the same light and the same protocols, so a quarter fewer drivers, catches and contacts.

**If more emitting area is wanted, thin the border first.** Taking the module's own border from 2.5 to 1.5 mm would raise today's share from 55 % to about 61 % with the same sockets, frame and numbering. Only the light board and window change. Whether the wall and seal can be that thin has not been checked.

### What a change to 45 mm would cost

| Work | Redone? |
|---|---|
| Light board and driver board | Yes: about 80 LED sites for 61, new strings |
| LED coupon on order | Mostly still valid: it tests LEDs and heat, not the outline |
| Frame, pockets, catch, heat post | Yes, all drawings and the three-socket sample |
| Shell | Yes, about 1 mm larger all round |
| Socket map, zones, standard fit | Yes, new numbering |
| Controller boards | Yes, seven new outlines |
| Firmware and app | Socket count and map tables; protocol files if zones are renamed |

Re-packing the 40 mm module to 36 sockets costs the same list except the first two rows. It is worth doing only if the frame is redrawn anyway, for example for 16 mm depth.

### A cheap printed test

Print three pieces of the inner shell, at a tight, a typical and a flat place, each with three sockets. Print one flat module and one with the 87 mm dome, in 40 and 45 mm.

| Question | Pass |
|---|---|
| Does one module seat in all nine sockets of its size? | Yes, by hand, no rocking |
| Can ten people find the right turn by feel? | All ten within 10 s (structure.md uses the same time) |
| Can they release one next to two others? | All ten, no tool |
| Is the 45 mm module easier or harder to hold than the 40? | A preference, recorded |
| Do inner corners stay apart? | At least 0.5 mm by feeler gauge (judgement) |

It cannot decide the light, the heat or the neck load. Those need the LED bench test and a weighted dummy on people.

## 10. What is judgement here

Corner rounding 2 mm; 4.5 kg head; gel stiffness; 1 mm as the most a small module can save; half of the driver's mass fixed and half with area; pass marks in section 9 where no source is given; equal brightness in every design; even light over the emitting field; curve judged over 20 mm.

## 11. Limits

- Zones follow the written borders on the median head. A new map needs a clinical check.
- The large head is 95 % in length, breadth and height with a median outline. Not everyone fits (at least 75 % of adults, [two-size](../checks/two-size/)).
- Hair is not modelled.
- Several web sites were blocked, so sources marked as extracts were not opened.

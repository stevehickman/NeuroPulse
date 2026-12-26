# One shell with a socket frame screwed inside

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** The one-shell layout, the ear notch and 20 tiles as standard, as recorded in [weight-report.md](../checks/weight/weight-report.md). The 34 socket positions are taken from [weight.json](../checks/weight/weight.json) and are not changed here. Contact and heat inputs come from [radial-stack.md](../interfaces/radial-stack.md) and [mechanical-candidates.md](../parts/mechanical-candidates.md).

**Files:** [structure.ts](structure.ts) and [drawings.ts](drawings.ts) make [structure.json](structure.json) and the four drawings. `bun hardware/design/structure/structure.ts --check` reproduces them in about 20 s.

**Everything here is calculated. Nothing has been measured.** Shielding figures are design targets. Depths are distances outward from the face of the tile that emits light. "Nominal" is every size at its drawn value, "RSS" the usual statistical spread, "worst" every size at its limit at once.

![Section through the shell](frame-section.svg)

## 1. Results

- **One shell works on paper.** A plastic socket frame of 225 g screws inside the shell at its rim. Nothing goes through the mu-metal.
- **The catch is two plastic leaves on each tile.** Squeeze both and the tile lets go. No tool and no loose part.
- **Contacts pass at nominal and RSS. At worst case they miss** the wanted 0.30 mm of travel by 0.05 mm.
- **The heat post meets its target with 10 % to spare** (3.87 against 4.29 K/W). If my three least certain layers are half as bad again, it misses at 4.47.
- **Face temperature is not settled.** The existing method, used as written, gives 46.2 °C for six lit tiles in a 25 °C room. That is over the 42 °C limit. Two better-joined versions give 37.0 and 37.6 °C. Section 5 explains why I think the first figure is a fault in the method, but only `THERM-1b` can show it.
- **Weight:** 1.94 kg with 20 tiles and no goggles or ear cups, likely 1.80 to 2.25. With goggles and cups it is 2.25 kg, which misses the 2.0 kg ceiling. With 34 tiles it is 2.14 kg before goggles and cups, which also misses.

## 2. The socket frame

![Map of sockets, segments and screws](frame-map.svg)

| Item | Value |
|---|---|
| Material | PBT plastic with 30 % glass, 1.53 g/cm³ |
| Pocket | Six walls 0.7 mm thick, 2.5 to 16.3 mm deep, thicker by 0.8 mm where the catch hooks |
| Floor | 1.5 mm, half of it open. The tile's back stops on it, and the controller board screws to it |
| Between pockets | A 0.7 mm skin on the head side and 0.7 × 12 mm ribs behind it |
| Rim | A closed ring, 17 mm deep |
| Room between tiles | 1.8 mm at the face, 3.0 mm at 5 mm deep, 4.6 mm at 13 mm deep, at the tightest pair |
| Fixing | 12 titanium M3 screws into inserts bonded in the shell's rim |
| Mass | 225 g: pockets 69, floors 54, skin 25, ribs and rim 68, thick parts at the catches 9 |

**Load path.** The contacts push the tile toward the head, and its hooks carry that force to the same pocket the contacts are screwed to. The force closes inside one socket and never reaches the shell. Only the post springs (3.7 N each at most), weight, pushes and knocks reach the rim screws.

| Load | Greatest movement, mm | Stress, MPa |
|---|---|---|
| All 34 post springs, 126 N | 0.02, or 0.04 after long use | 4 |
| Floor under one tile's contacts, 17 N | 0.05 clamped, 0.25 if its edge only rests | Not calculated |
| One tile pushed with 45 N (more than the 38 N that latches it) | 0.16 | 15 |
| The same, if the joints between segments keep 30 % of their stiffness | 0.19 | 38 |
| Whole helmet dropped, taken as 200 g | 0.24 | 62, and 118 N on one screw |

The material's strength is about 130 MPa. The project has no drop specification, so 200 g is my assumption.

**Why the screws are at the rim.** The outer 10 mm of the shell is solid carbon with no mu-metal in it. All 12 screws go there. They are hidden under the rubber edge trim, so an owner does not find them by accident.

**How it splits.** One pocket shape is moulded 34 times. The pockets are bonded into seven carrier pieces that follow the seven controller boards (3, 3, 6, 5, 5, 6 and 6 sockets) and join with lap joints. Prototypes can be printed in glass-filled nylon.

**Moisture seal.** Each tile carries a silicone lip that wipes the pocket wall 13 mm deep. It presses sideways, so it adds nothing to the catch load.

| Gap round the tile | Lip pressure, kPa | Splash at 4 m/s, kPa |
|---|---|---|
| Nominal | 30 | 8 |
| Widest | 11 | 8 |

That is a margin of 1.4 at the widest gap. The frame's skin closes the space between pockets. The mu-metal and boards stay behind both. The rating is not proven, and it must hold after repeated swaps.

**Blank tile.** 4.0 g: a hollow 0.8 mm face with the same lip and leaves, no post, and a small insert that only the two seat contacts touch. A blank always goes in an empty socket, because it is the seal.

**20 or 34 tiles.** The frame, the shell and the 34 heat inserts are the same. A full helmet swaps 14 blanks for 14 tiles, each with its own post.

## 3. The tile catch

![The catch in three steps](catch.svg)

| Concept | How it works | Verdict |
|---|---|---|
| A. Centre stud, quarter turn | One screw through the tile's middle | Rejected: needs a tool and puts a hole in the window and the light area |
| B. Push to lock, push to release | As on a cupboard door | Rejected: pressing the head against the tile could open it |
| C. Hook one edge, swing in the other | One fixed toe and one catch | Rejected: needs 2.4 mm of side room against 0.3, and drags the contacts sideways |
| **D. Two leaves, squeezed together** | **A hook on each of two opposite sides** | **Chosen** |
| E. Magnets | Pull the tile home | Rejected: they would upset the magnetic field sensors |

**Size of the chosen catch.** Each leaf is acetal, 12 mm wide and 12.1 mm long, 1.2 mm thick at its root and 0.5 mm at its tip. The hook stands out 0.65 mm and holds on 0.50 mm, or 0.25 at worst.

| Check | Result |
|---|---|
| Contacts and post spring, worst, on the heavier side | 16 N |
| With a 20 N hair pull | 26 N against 57 N to buckle: margin 2.2 |
| With a 200 g drop | 34 N: margin 1.7 |
| Pressing the tile home | About 29 N, 38 at worst |
| Letting go | 6.4 N inward and 1.5 mm on each cap, while pressing the tile in with about 12 N |
| Leaf strain | 1.1 % |

- **It cannot open by accident easily.** The springs pull the square hooks tighter on their ledges. Both caps must move inward at once while the tile is pressed in. A head pressing the caps moves neither one inward.
- **If one side does come free,** the tile tilts, the seat contact opens and the power goes off.
- **Nothing sharp.** The caps have round edges and sit 0.4 mm below the line that touches the scalp. The frame's skin closes the gaps where hair could reach the leaves.
- **Owner access.** It meets the principles in `OI-SVC-15`: closed by default, no lost part, no lever to snag a sleeve, no tool.

**What is weak about it**

- **The finger grip.** The next tile is too close for a fingertip to get beside the cap. The finger must drag the cap by friction, pressing 8 to 13 N on each side. Dry fingers may slip. The test piece decides.
- **The light board needs a notch 0.5 mm deep and about 13 mm wide on two sides,** and the tile's side wall a slot. When squeezed, the leaf passes only 0.18 mm from the outer light sources. Moving those sources in by about 0.3 mm would help. The slot lets damp reach the light board edge, so that edge needs a coating.
- **A worn or broken leaf** means replacing the tile's body.

**The back face is not a true seat.** The springs always push the tile toward the head, so it rests on its hooks with 0.1 mm of play and touches the floor only when pressed. Holding it firmly on its back face would need about 14.5 N on each hook and 48 N to push it in, which is too stiff for a hand. Tile depth still drops out of the contact stack, because the hook and the back face are moulded in one part.

**Mating order with one contact height**

All 20 contacts are the same part, so the seat contact's pad on the tile is set back 0.30 mm to touch last.

| Seat contact | Travel, mm |
|---|---|
| Nominal | 0.45 |
| RSS least | 0.23 |
| Worst | −0.05: may not touch, and the socket then stays off |
| Lead over the others, worst | 0.10 |

A tile can tilt 2.9° going in, which lifts one side by 0.75 mm. **Depth alone therefore cannot guarantee that the seat contact makes last or breaks first.** The equivalent I propose:

- On insertion, power stays off until the seat contact has been steady and the tile's ID has been read.
- On removal, the socket's power switch opens within 0.1 ms of the seat contact opening. The nominal gap is 0.34 ms and the least is 0.10.

**This is for Safety to accept or refuse** (`REQ-SKT-02`, `REQ-SKT-04`, `OI-HEXTILE-28`, `OI-SHELL2-15`).

## 4. The heat post

![The heat post](heat-post.svg)

The post belongs to the tile. It is solid aluminium, 11.5 mm across. A greased cap 15 mm across slides on it and is pushed outward by a 3 N spring. The cap carries a 0.5 mm pad that presses on the shell's inside. An aluminium insert, 20 mm across and shaped like a spool, carries the heat through the carbon sandwich. The mu-metal is not cut.

| Case | K/W, target 4.29 | Margin |
|---|---|---|
| 14 mm tile | 3.87 | 10 % |
| 14 mm tile, cap at its shortest overlap | 3.99 | 7 % |
| 16 mm tile | 3.98 | 7 % |
| 14 mm tile, three uncertain layers 50 % worse | **4.47** | **Misses by 4 %** |
| Heavier choice: 12 mm post, solid 16 mm insert, 27 g more | 4.08 | 5 % |

The three uncertain layers are the palladium cloth, the filler beside the mu-metal and the bond to the graphite film. All figures include 0.40 K/W for the hot spot over each insert.

A spring and a pad were chosen, not a pad alone, because the distance changes by up to 1.14 mm each way (0.63 RSS). The cap has 3.0 mm of stroke and needs 2.28.

## 5. Face temperature

I used the thermal check's own method and solved it on three grids. The first follows the check exactly. It decides which cells touch by a distance rule. On this shell the rule gives fewer joins than on the old one, 2.8 per cell against 3.2 in my copy, and several lit tiles keep only one. Those tiles read hot. The second gives each cell 4.65 joins, the average in the original check. The third is a fine mesh.

Limit 42 °C. "Board" means every tile on one controller board is lit. My copy matches the published two-bowl figures (38.5, 41.4, 42.5, 45.4).

| Case | Method | Six tiles, 25 °C | Six tiles, 30 °C | Board, 25 °C | Board, 30 °C |
|---|---|---|---|---|---|
| Two bowls, 35 tiles | As written | 38.5 | 41.4 | **42.5** | **45.4** |
| Two bowls, 35 tiles | 4.65 joins | 37.6 | 40.5 | 40.6 | **43.5** |
| Two bowls, 35 tiles | Fine mesh | 36.9 | 39.8 | 38.7 | 41.7 |
| One shell, 34 tiles | As written | **46.2** | **49.0** | **47.6** | **50.7** |
| One shell, 34 tiles | 4.65 joins | 37.6 | 40.5 | 41.4 | **44.3** |
| One shell, 34 tiles | Fine mesh | 37.0 | 39.9 | 39.0 | 41.9 |
| One shell, 20 tiles | As written | **46.1** | **49.0** | 39.9 | **42.9** |
| One shell, 20 tiles | 4.65 joins | 37.3 | 40.4 | 36.6 | 39.8 |
| One shell, 20 tiles | Fine mesh | 36.7 | 39.8 | 35.6 | 38.8 |

- **Bold is over the limit.** By the method as written, one shell fails.
- **Why I doubt that result.** Moving the same sockets out by 1 mm changes it from 46.1 to 41.2 °C. Real metal would not do that. On equal joins, one shell runs at the same temperature as two bowls for six tiles, and up to 0.8 °C hotter for a full board.
- **It is still a miss until measured.** The rule in [radial-stack.md](../interfaces/radial-stack.md) is to keep designing to the check's method until `THERM-1b` runs. Until then the time-out and current limits stay in charge, and nothing here loosens them.

## 6. The shell

| Part | Design |
|---|---|
| Outer layer (L1) | 0.75 mm carbon, 1.0 mm foam, 0.75 mm carbon |
| Mu-metal (L2) | 0.2 mm between plastic films, 0.5 mm in all. Formed and annealed with the ear notches already cut, so no slits. Stops about 9 mm short of the edge |
| Palladium cloth (L3) | 0.1 mm, inside. Lapped and bonded to the carbon all round the rim |
| Filter plate (L5) | One, at the cable entry |
| Layer 4 | Stays deleted |
| Heat spreader | Graphite film, 0.4 mm with its cover, outside |
| Rim | Solid carbon, about 10 mm wide |

- **Shield continuity.** One shell has no seam between bowls, so the clamped seam and its gasket go away. The notch is part of the helmet's open mouth, not a slot in the shield. An EMC engineer must confirm that (`OI-EMCCAV-18`). No layer is thinner than before.
- **Ear notch edge.** The solid rim follows the notch, with corner radii so the carbon can be laid without cuts. The rubber trim covers it.
- **Cable entry.** At the rear, through the solid rim and below the mu-metal's edge, at one filtered plate. No hole in the mu-metal.
- **Fit system.** The rear dial and lace fix to rear rim inserts and the forehead bridge to the front ones. The side pads, about 7 mm a side, snap onto the frame's rim.
- **Electrode net.** It plugs in at the rear rim only. The shell never pushes on an electrode (`OI-EEGNET-01`).

**Hang point, reserved only**

| Item | Value |
|---|---|
| Position | On the centre line, 31 mm behind the shell's centre and 168 mm up |
| Against the balance point | 18 mm behind it. Hung freely, the helmet tips about 11° |
| Design load | 100 N, about four times the helmet's weight |
| Insert | One threaded aluminium insert in the sandwich, outside the mu-metal, 23 mm from the nearest heat insert |
| Mass | About 3 g |
| Can it be left out? | Yes. It must be chosen when the shell is laid up and cannot be added later |

If a later arm is wanted without this, it could pull on the rim screws beside the notches. That adds no mass but needs a yoke.

## 7. The new stack

| Layer, mm | 14 mm tile | 16 mm tile |
|---|---|---|
| Window | 0.75 | 0.75 |
| Tile | 14.0 | 16.0 |
| Frame floor | 1.5 | 1.5 |
| Boards, pin tails and post cap | 5.25 | 5.25 |
| L3 | 0.1 | 0.1 |
| L2 | 0.5 | 0.5 |
| L1 | 2.5 | 2.5 |
| Spreader | 0.4 | 0.4 |
| **Total** | **25.0** | **27.0** |

| Tolerance check | Nominal | RSS | Worst | Limit |
|---|---|---|---|---|
| Contact travel, mm | 0.75 | 0.53 to 0.97 | **0.25** to 1.25 | 0.30 to 1.27 |
| Contact force, N | 0.46 | 0.37 to 0.56 | 0.25 to 0.67 | The maker adds ±0.2 |
| Lip squeeze, mm | 0.70 | Not calculated | 0.25 to 1.00 | More than 0.19 for 8 kPa |
| Post cap travel each way, mm | 0 | 0.63 | 1.14 | 1.50 |
| Pin tails to the shell, mm | 2.2 | Not calculated | 1.26 | More than 0 |

If the maker measures the pin tail from the board's far face, the last row is 0.46 mm. Insulating film covers the shell there either way.

| Outside size, mm | Length | Breadth | Crown height | Area, cm² |
|---|---|---|---|---|
| 14 mm tile | 266 | 220 | 171 | 1,109 |
| 14 mm tile, moved out 1 mm | 268 | 222 | 172 | 1,127 |
| 16 mm tile | 270 | 224 | 173 | 1,145 |
| 16 mm tile, moved out 1 mm | 272 | 226 | 174 | 1,163 |

Contacts, seal and catch are the same for both tile depths, because every size is taken from the tile's back and the leaf keeps its length.

## 8. Weight

Ceiling 2,000 g.

| Fit | Without goggles and cups, g | Likely range | With both, g | Likely range |
|---|---|---|---|---|
| 20 tiles, 14 mm | 1,940 | 1,800 to 2,250 | **2,250** | 2,090 to 2,590 |
| 34 tiles, 14 mm | **2,140** | 1,990 to 2,530 | **2,450** | 2,270 to 2,860 |
| 20 tiles, 16 mm | 1,990 | 1,850 to 2,300 | **2,300** | 2,130 to 2,650 |
| 34 tiles, 16 mm | **2,200** | 2,050 to 2,590 | **2,510** | 2,330 to 2,930 |

**Savings already in these figures, 254 g.** Each is measured against a plainer version of the same part.

| Saving | Grams | What it costs |
|---|---|---|
| Floors half open | 54 | The tile's lip becomes the only seal |
| Leaves on the tile, no separate catch part | 53 | The leaf must fit beside the light board |
| Pocket walls 0.7 mm, not 1.2 | 50 | Hard to mould that deep. A pushed tile moves 0.16 mm, not 0.11. The plastic's fire rating may not hold this thin |
| Skin and ribs 0.7 mm, not 1.0 | 34 | Easier to dent |
| Spool-shaped heat inserts | 34 | 0.22 K/W, inside the target, and a harder part to make |
| Shell cured in one step, less glue | 13 | Needs a lay-up trial |
| 11.5 mm post with a 20 mm insert, not 12 with 16 | 9 | None in heat |
| Hollow blanks | 7 | Easier to dent |

**Not taken, small.** Eight rim screws would do for stiffness (0.17 mm) and save a few grams, but each would carry more in a drop. Walls of 0.5 mm move only 0.19 mm, but I do not believe they can be moulded. Fit parts stay at 180 g: snapping the pads to the frame saves their separate carrier, and I have no figure for it until the fit system is drawn.

**Not mine to take.** Each would cut a margin or a shield layer.

| Idea | About, g | Who decides |
|---|---|---|
| Mu-metal at half thickness | 90 | The principal and EMC (`OI-SHELL2-12`) |
| Carbon skins 0.5 mm, not 0.75 | 85 | The principal and EMC |
| Thinner plastic films on the mu-metal | 20 | EMC |
| Fewer cancellation coils | Up to 95 | The principal and EMC (`OI-BIBEMF-04`) |
| 10 mm posts, 4.17 K/W, 3 % margin and a miss with 16 mm tiles | 23 | Safety |

## 9. Three-socket test piece

Use sockets 10, 12 and 27. They have the least room for their catches (2.4 mm between tiles at 2.5 mm deep) and stand at 15°, 22° and 29° to each other.

**Print and make:** the three pockets with skin and ribs in glass-filled nylon; three tile bodies, one with a real aluminium post, cap and heater; three blanks; acetal leaves cut from sheet; moulded or cut silicone lips; a small carbon and foam plate with palladium cloth, mu-metal and three inserts; one contact board with 60 real contacts.

| Measure | Pass | If it fails |
|---|---|---|
| Contact travel, all 60 | 0.30 to 1.27 mm | Move the floor; retest |
| Contact force | 0.25 N or more on each | Change the spring |
| Hold against a pull | 26 N for 1 minute, no movement | **Back to two bowls** if 1.5 mm root leaves also fail |
| One-handed release, dry and damp fingers, 10 people | All 10 within 10 s, no tool | Add a finger relief; **back to two bowls** if that fails |
| Pressing and rubbing a wig-covered head form, 45 N | No release in 1,000 cycles | **Back to two bowls** if a deeper hook also fails |
| Hair caught | None in 20 swaps on a wig | Close the gap at the cap |
| 100 swaps | Hold force at least 90 % of the first | Thicker leaf root |
| Splash test after 10 swaps | No water behind the lip | Second lip; **back to two bowls** if that fails |
| Post, light board to outside of the plate | 4.29 K/W or less on all three | 12 mm post; **back to two bowls** if still over |
| Seat contact order, 100 swaps with tilt | Power off before any power contact opens | Safety decides |
| Mass of three empty sockets | 20 g or less (about 17 expected by share of the frame less its rim) | Redo section 8 |

The heat result needs all three posts, so make two more if the first passes. Hair, splash and swap limits are my proposals; no document sets them.

**What two bowls would mean.** About 2.85 kg with 20 tiles, goggles and cups, about 600 g more than here, and the arm would stop being a fallback.

## 10. What does not work

1. The 2.0 kg ceiling is missed with goggles and cups on, and with 34 tiles.
2. Face temperature by the check's method as written is over 42 °C. With better joins, a full board of six tiles in a 30 °C room is still over, at 44.3 °C. Two bowls are over there too, at 43.5 °C.
3. Contact travel misses by 0.05 mm at worst case.
4. Contact depth alone cannot guarantee the seat contact's order.
5. The heat post misses if my three uncertain layers are 50 % worse than assumed.
6. The leaf needs notches in the light board and comes within 0.18 mm of the outer light sources.
7. The wanted 0.3 to 0.5 N on each contact cannot be promised by any part found, because the maker's own spread is ±0.2 N.

## 11. Questions

**For the principal**

1. Is 2.25 kg with goggles and cups acceptable, or must one of the "not mine to take" ideas in section 8 be opened?
2. Should every shell be made with the 3 g hang point, or only shells ordered with it? I suggest every shell, because it cannot be added later.
3. May the three-socket test piece be made before the tile design is frozen? I suggest yes, because it decides between one shell and two bowls.

**For Safety**

1. Is the hold-off, ID read and 0.1 ms power cut an acceptable equivalent to a seat contact that makes last and breaks first?
2. Which thermal method decides until `THERM-1b` runs, given that the one as written fails this shell for reasons I believe are in its grid?
3. Is a catch that an owner opens with two fingers acceptable on a part that delivers stimulation?
4. What drop must a helmet and a tile survive? None is specified.

**For the tile designer:** can the light board take two 0.5 mm notches, and the outer light sources move in 0.3 mm?

**For EMC:** is the notch part of the mouth for shielding, and do 34 inserts and 34 cap springs near the coils matter?

## 12. Assumed values, for the register

These have no measurement or maker's figure behind them. I have not added rows to the register.

| Value | Used for |
|---|---|
| Side clearance 0.30 mm at the tile, 0.15 at the catch; play 0.1 ± 0.1 mm | Contacts, catch, seal |
| Frame stiffness 9,000 MPa, 4,500 over time | Section 2 |
| Joints between segments keep at least 30 % stiffness | Section 2 |
| Drop of 200 g; hair pull of 20 N; push of 45 N | Sections 2 and 3 |
| Friction 0.2 for plastic, 0.5 to 0.8 for a fingertip | Section 3 |
| Splash speed of 4 m/s | Section 2 |
| Grease 0.1 mm; pad, cloth, filler and bond values | Section 4 |
| Post spring 3 N; seat pad set back 0.30 mm | Sections 3 and 4 |
| Glue saving of 0.10 mm | Section 8 |
| Hang load of 100 N | Section 6 |

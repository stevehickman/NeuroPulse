# One shell with a socket frame screwed inside

**Status:** Working draft, 2026-12-29: one module for every socket. Not a controlled document.

**Basis:** The one-shell layout, the ear notch and 20 tiles as standard, as recorded in [weight-report.md](../checks/weight/weight-report.md). The 34 socket positions are taken from [weight.json](../checks/weight/weight.json) and are not changed here; their numbers and the standard 20 are those of [layout34.md](../layout34/layout34.md). Temperatures follow [thermal.md](../checks/thermal/thermal.md). Tiles and the other head parts are the recommended ones in [lighter.md](../checks/lighter/lighter.md). The LEDs are those of [tile.md](../tile/tile.md). The ten differences that [test-piece.md](../cad/test-piece/test-piece.md) found are settled here. Contact and heat inputs come from [radial-stack.md](../interfaces/radial-stack.md) and [mechanical-candidates.md](../parts/mechanical-candidates.md).

**The 2026-12-29 change:** every module is a flat 40 mm hexagon, 16 mm deep, with one key, by the decision "One module for every socket" in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8. What changed, and which controlled clauses it touches, is in [flat-face-change.md](flat-face-change.md).

**Files:** [structure.ts](structure.ts), [key.ts](key.ts) and [drawings.ts](drawings.ts) make [structure.json](structure.json) and the five drawings. `bun hardware/design/structure/structure.ts --check` reproduces them in about 25 s.

**Everything here is calculated. Nothing has been measured.** Shielding figures are design targets. Depths are distances outward from the face of the tile that emits light. "Nominal" is every size at its drawn value, "RSS" the usual statistical spread, "worst" every size at its limit at once.

![Section through the shell](frame-section.svg)

## 1. Results

- **One shell works on paper.** A plastic socket frame of 240 g screws inside the shell at its rim. Nothing goes through the mu-metal.
- **The catch is two plastic leaves on each tile.** Squeeze both and the tile lets go. No tool and no loose part.
- **One module fits every socket.** All are flat hexagons 16 mm deep, with one corner cut as the key. A home module needs no spacer. Whether a Pro laser module fits in 16 mm cannot be shown, because it has no design yet (§7).
- **A module at a wrong turn cannot reach the contacts.** It stops at the mouth of the socket. Leant and twisted the worst way, its pads stay 5.1 mm from the pins (§3).
- **Contacts now pass on paper even at worst case:** 0.31 mm of travel against the wanted 0.30. That leaves 0.01 mm, on assumed tolerances. A printed test piece cannot prove it; moulded or machined parts can (§9).
- **The seat contact now closes with 0.11 mm to spare at worst case.** Before, with a tolerance on its step, it could miss by 0.04. The price is that contact depth no longer sets the order at worst case. **Safety must agree** (`OI-HEXTILE-28`).
- **The tall LEDs fit.** The light board sits 3.2 mm behind the tile's face. The stack is 27.0 mm; it was 25.0 with 14 mm tiles.
- **The heat post meets its target with 8 % to spare** (3.93 against 4.29 K/W). If my three least certain layers are half as bad again, it misses at 4.53.
- **The wider 18 mm cap does not fit.** It meets the contacts. The post is 13 mm with the 15 mm cap instead.
- **Face temperature misses at 30 °C.** The design case is the six worst neighbouring tiles: 39.2 °C in a 25 °C room and **42.3 °C at 30 °C**, over the 42 °C limit. With the first post in a 14 mm tile they were 39.7 and 42.7. The earlier 46.2 °C was a grid fault, now fixed.
- **Weight:** about 2.15 kg with 20 tiles, goggles and ear cups, likely 2.03 to 2.36. That misses the 2.0 kg ceiling. It is 2.10 kg of listed parts, plus 59 g of small parts the list left out, less 6 g listed twice (§8). Without goggles and cups it is 1.96 kg. With 34 tiles it misses both ways: 2.39 and 2.19 kg. The deeper sockets add about 60 g.

## 2. The socket frame

![Map of sockets, segments and screws](frame-map.svg)

| Item | Value |
|---|---|
| Material | PBT plastic with 30 % glass, 1.53 g/cm³ |
| Pocket | Six walls 0.7 mm thick, from the skin at 2.0 mm to 18.3 mm deep. One corner is filled in, for the key. The walls are, thicker by 0.8 mm where the catch hooks |
| Floor | 1.5 mm, half of it open. The opening over the contacts, 9.2 × 18.8 mm, joins the 16.4 mm post hole. The tile's back stops on the floor, and the controller board screws to it |
| Narrow gaps | Where two pocket walls stand less than 1.0 mm apart, 9 sides in all, the gap is filled up to where it is 1.6 mm wide. It adds 0.8 g |
| Between pockets | A 0.7 mm skin on the head side and 0.7 × 12 mm ribs behind it |
| Rim | A closed ring, 19 mm deep |
| Room between tiles | 1.8 mm at the face, 3.0 mm at 5 mm deep, 4.6 mm at 13 mm deep, at the tightest pair |
| Fixing | 12 titanium M3 screws into inserts bonded in the shell's rim |
| Mass | 240 g: pockets 80, floors 54, skin 25, ribs and rim 70, thick parts at the catches 9, filled gaps 1 |

**Load path.** The contacts push the tile toward the head, and its hooks carry that force to the same pocket the contacts are screwed to. The force closes inside one socket and never reaches the shell. Only the post springs (3.7 N each at most), weight, pushes and knocks reach the rim screws.

| Load | Greatest movement, mm | Stress, MPa |
|---|---|---|
| All 34 post springs, 126 N | 0.01, or 0.02 after long use | 4 |
| Contact board under one tile's springs, 17 N | 0.01 clamped, 0.05 if it only rests, with its spacer. Without it: 0.11 and 0.54 | Not calculated |
| One tile pushed with 45 N (more than the 38 N that latches it) | 0.14 | 15 |
| The same, if the joints between segments keep 30 % of their stiffness | 0.18 | 41 |
| Whole helmet dropped, taken as 200 g | 0.25 | 64, and 131 N on one screw |

The material's strength is about 130 MPa. The project has no drop specification, so 200 g is my assumption.

**Why the screws are at the rim.** The outer 10 mm of the shell is solid carbon with no mu-metal in it. All 12 screws go there. They are hidden under the rubber edge trim, so an owner does not find them by accident.

**How it splits.** One pocket shape is moulded 34 times. The pockets are bonded into seven carrier pieces that follow the seven controller boards (3, 3, 6, 5, 5, 6 and 6 sockets) and join with lap joints. Prototypes can be printed in glass-filled nylon.

**Moisture seal.** Each tile carries a silicone lip that wipes the pocket wall 13 mm deep. It presses sideways, so it adds nothing to the catch load. It folds into a relief 0.5 deep and 1.1 high on the head side of its groove.

| Gap round the tile | Lip pressure, kPa | Splash at 4 m/s, kPa |
|---|---|---|
| Nominal | 30 | 8 |
| Widest | 11 | 8 |

That is a margin of 1.4 at the widest gap. The frame's skin closes the space between pockets. The mu-metal and boards stay behind both. The rating is not proven, and it must hold after repeated swaps.

**Blank tile.** 4.2 g: a hollow 0.8 mm face with the same lip and leaves, no post, and a small insert that only the two seat contacts touch. Its outer ring ends at 16.75 mm, like a tile's, so a pushed blank stops on the floor and not on its contacts. A blank always goes in an empty socket, because it is the seal.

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

**Size of the chosen catch.** Each leaf is acetal, 12 mm wide and 12.3 mm long, 1.2 mm thick at its root and 0.5 mm at its tip. The hook stands out 0.65 mm, with a lead of 35° and a flat tip of 1.1 mm, and holds on 0.50 mm, or 0.25 at worst.

| Check | Result |
|---|---|
| Contacts and post spring, worst, on the heavier side | 16 N |
| With a 20 N hair pull | 26 N against 58 N to buckle: margin 2.2 |
| With a 200 g drop, tile of 21 g | 37 N: margin 1.6 |
| Pressing the tile home | About 30 N, 38 at worst |
| Letting go | 6.3 N inward and 1.6 mm on each cap, while pressing the tile in with about 13 N |
| Leaf strain | 1.1 % |

- **It cannot open by accident easily.** The springs pull the square hooks tighter on their ledges. Both caps must move inward at once while the tile is pressed in. A head pressing the caps moves neither one inward.
- **If one side does come free,** the tile tilts, the seat contact opens and the power goes off.
- **Nothing sharp.** The caps have round edges and sit 0.2 mm below the line that touches the scalp. It was 0.4; the difference went to the gap over the window. The frame's skin closes the gaps where hair could reach the leaves.
- **Owner access.** It meets the principles in `OI-SVC-15`: closed by default, no lost part, no lever to snag a sleeve, no tool.

**What is weak about it**

- **The finger grip.** The next tile is too close for a fingertip to get beside the cap. The finger must drag the cap by friction, pressing 8 to 13 N on each side. Dry fingers may slip. The test piece decides.
- **The light board is cut back to 17.35 mm from the middle over 14.9 mm on two sides,** and the tile's side wall has a slot. The window's skirt covers the board edge and closes the slot, so the edge no longer stands open to damp.
- **A worn or broken leaf** means replacing the tile's body.

**Does it work with the lighter tile body** of 0.8 mm walls, a 1.0 mm back and a 0.5 mm window? Yes, on two conditions.

| Check | Result |
|---|---|
| Wall beside the leaf | Fits. Outside it runs from 18.2 mm from the middle at its foot to 18.3. Inside it is at 17.45 to 17.5, and the driver board there stops at 17.3. At the plate it is 17.45 against 16.5 |
| Wall at the LEDs | The wall starts 3.2 mm deep. In front of it the window's 0.5 mm skirt, 17.2 to 17.7 from the middle, does its work |
| Back plate where the leaf is rooted | 33 MPa flat, too near the plastic's 50. **Two ribs, 0.8 wide and 2.5 high, at each leaf** bring it to 16. They add well under 0.1 g |
| Back plate under the contacts | Bends 0.007 mm, because the same ribs stand beside the contact field. This is in the contact sum |
| Squeezed leaf, 1.2 root | Passes the skirt by 0.20, the wall's foot by 0.23, the wall at the driver board by 0.48 and the LEDs by 1.38 mm |
| Finger lip in front of the window | 0.30 mm. It was 0.10 and could rub. The lip now stands 0.8 mm proud of the window, still 0.2 behind the border that meets the head |
| Squeezed leaf, 1.5 root | 0.11, 0.14, 0.24 and 1.29 mm. **It fits on paper,** but a printed part can vary by more. Measure these gaps on each part first |
| Drop | Unchanged for the catch. The body's own strength in a drop is not checked, because no drop is specified |
| Window | Pressing its middle to push the tile home would bend it onto the light sources. **The owner must press the border,** and the instructions must say so |

**The back face is not a true seat.** The springs always push the tile toward the head, so it rests on its hooks with 0.1 mm of play and touches the floor only when pressed. Holding it firmly on its back face would need about 14.5 N on each hook and 48 N to push it in, which is too stiff for a hand. Tile depth still drops out of the contact stack, if the hook and the back face hold ±0.10 mm to each other. In one moulding they should. If the leaf is a separate part, its joint is inside that ±0.10. **The deeper module makes this harder:** the hook is measured from the face and the contacts from the back, so the two now stand 13.25 mm apart, not 11.25. If the allowance grew with that length it would be ±0.12, and the worst contact travel 0.29 mm, just under the wanted 0.30. Only measured parts can settle it.

**Which contacts, and which way they face.** The spring contacts are on the frame's board and the pads on the tile's back. The field faces the catch flat that [board-envelopes.json](../interfaces/board-envelopes.json) names for each socket.

| Contact | Role |
|---|---|
| 19, SEAT#, last in the row of six | Seat contact. Its pad is set back 0.15 ± 0.05 mm |
| 6, PGND, first in the row of six | The seat contact's return. Its pad is not set back |

The mating depths in the controlled documents stay open: `OI-HEXTILE-28`, `OI-SHELL2-12`, `OI-SHELL2-15`.

**Mating order with one contact height**

All 20 contacts are the same part, so the seat contact's pad on the tile is set back to touch last. The step was 0.30 mm with no tolerance in the sum. It is now 0.15 ± 0.05.

| Seat contact, mm | Step 0.30, before | Step 0.15, now |
|---|---|---|
| Travel, nominal | 0.51 | 0.66 |
| Travel, RSS least | 0.24 | 0.39 |
| Travel, worst | **−0.04: never touches** | **0.11, at 0.19 N** |
| Lead over one other contact, nominal | 0.30 | 0.15 |
| Lead, RSS least | 0.15 | 0.00 |
| Lead, worst | 0.05 | **−0.10: may touch before it, and open after it** |

- **Why not keep 0.30 with a longer pin?** The pin's 1.27 mm of travel is already used up: 1.26 at most. Keeping 0.30 and closing by 0.10 at worst needs **1.40 mm of usable travel in a pin no longer than about 6.3 mm, tip to tail**. I found none in the maker's catalogue; the next longer stroke is too tall. Ask the makers. If one exists, it is better than the smaller step.
- **Why not a sprung pad on the tile?** It must still sit behind the others to touch last, so it does not add travel to the sum.

**A failed seat contact must read as "not seated".**

| Fault | What the reader sees | Reads as |
|---|---|---|
| Contact 19 or its return, contact 6, does not touch | Open line | Not seated |
| Broken track or wire | Open line | Not seated |
| SEAT# shorted to ground in the socket | Far below 1 kΩ | Not seated |
| Contact flickers | Changing value | Not seated |
| Tile's 1 kΩ present and steady | 1 kΩ | Seated; power still waits for the ID |

This holds only if the reader checks for **a band round 1 kΩ**, not just "low". A plain logic input would take a short as seated. That is a demand on the controller board (`OI-HEXTILE-28`).

A tile can tilt 2.5° going in, which lifts one side by 0.64 mm. **Depth alone never guaranteed the order, with either step.** The equivalent I propose:

- On insertion, power stays off until the seat contact has been steady and the tile's ID has been read.
- On removal, the socket's power switch opens within 0.1 ms of the seat contact opening. The nominal gap is now 0.16 ms; it was 0.33. **At worst case a power contact opens 0.10 ms before the seat contact, so the cut comes too late for that one.** Each supply runs through several contacts, and all of them must open early before the current is broken there.
- If Safety wants a certain warning, sense the catch instead: a squeezed leaf moves well before the tile does. That is not drawn.

**This is for Safety to accept or refuse** (`REQ-SKT-02`, `REQ-SKT-04`, `OI-HEXTILE-28`, `OI-SHELL2-15`).

### The key: one cut corner

![The key](key.svg)

One corner of the hexagon is cut flat over the module's whole depth. The same corner of every socket is filled in. It is the same on every module, blank and socket. This is the asymmetric feature that F-TH-01 of [NP-TOOL-HEXTILE-001](../../../docs/np_tool_hextile_001.md) asks for (`THEX-MDR-02`, `OI-THEX-05`).

| Item | Value |
|---|---|
| Which corner | The one midway between the two catches, a quarter turn from the contacts |
| Cut on the module | Flat, 20.6 ± 0.1 mm from the middle, 8.6 mm wide. A full corner is at 23.1 |
| Filled corner in the socket | Flat, 20.9 ± 0.1 mm from the middle, so 0.3 mm clear, like the sides |
| The other five corners | Rounded by 1.0 mm at most, or the key grips less |
| Mark for the finger | A raised dot, 2 mm across and 0.3 mm high, on the frame's skin beside the filled corner |
| Light field | No LED moves. The light board and the window end 19.7 mm out at that corner. The nearest LED reaches 19.3. The driver board ends at 19.5 |
| Catch, contacts, post | None is within 9 mm of it. The seal lip follows the cut in one plane |

**A module at a wrong turn.** A full corner then meets the filled one. They overlap by 2.0 mm, or 1.4 with every play against us.

| Check | Result |
|---|---|
| Pressed in square | Stops at the socket's mouth, before the first hook reaches its ledge |
| Leant up to 20°, twisted and shifted to go as deep as it can, over all five wrong turns | Its pads stay at least **5.1 mm** from the pins. No contact can be made |
| Turned half way round, where the catches would line up | Same: the pads stay 6.3 mm away and no hook can latch |
| Forced with 45 N | 18 MPa on the filled corner and 15 in the frame. No damage |
| Forced with 100 N | 39 MPa and about 33. No damage |
| What gives first | The module's corner, at about 130 N. The frame's wall holds to about 330 N, and pressing a module home needs 38 N at most |

- **By feel.** A corner 8.6 mm wide and flat is unlike the other five. The rule for the user is "flat corner to the dot". Whether people find it within 10 s is for the printed test ([module-shape.md](../module-shape/module-shape.md) §9).
- **No socket looks different from another.** The dot does point different ways round the head, because the contacts face different ways for the boards' sake.
- The user cannot stand a module on its edge inside a socket by pressing on its face. The 20° limit rests on that.

| Other keys looked at | Why not |
|---|---|
| A peg on the socket floor in a hole in the back | Stops a wrong turn only near the end, and cannot be felt from outside |
| A short key behind the seal | Only 2.9 mm deep, so a tilted module could touch the contacts first |
| A rib on the side near the face | No room between the closest tiles |

## 4. The heat post

![The heat post](heat-post.svg)

The post belongs to the tile. It is solid aluminium, 13 mm across. A greased cap 15 mm across slides on it and is pushed outward by a 3 N spring. The spring sits on a collar on the post, 12.8 to 13.6 mm deep. A 1.2 mm pin through the post runs in two slots in the cap and stops it from coming off. The cap carries a 0.5 mm pad that presses on the shell's inside. An aluminium insert, 20 mm across and shaped like a spool, carries the heat through the carbon sandwich. The mu-metal is not cut. The tile's plate thins from 1.7 mm at the post to 0.4 mm at its edge.

**Correction.** Heat must cross that plate sideways to reach the post. My first version left this step out: 0.53 K/W for a flat 1 mm plate, by my own sum and by thermal.md's. The first post was therefore 4.40 K/W, not 3.87, and missed.

**What 16 mm costs.** The post is 15.3 mm long; it was 13.7. That alone adds 0.09 K/W. The plate at the post is now 1.7 mm thick, not 1.3, which takes 0.10 off again and adds 0.6 g a tile, 12 g a helmet. So the total stays where it was: 3.93, before 3.94. Without the thicker plate it would be 4.03, which also passes.

| Post and cap, mm | K/W, target 4.29 | With the plate at 1.3 mm | If three uncertain layers are 50 % worse | Post and cap, g a tile |
|---|---|---|---|---|
| 11.5 and 15 | 4.19 | **4.32** | **4.79** | 5.9 |
| 12 and 15 | 4.10 | 4.22 | **4.70** | 6.3 |
| 12.5 and 15 | 4.01 | 4.12 | **4.61** | 6.7 |
| **13 and 15, chosen** | **3.93: meets it by 8 %** | 4.03 | **4.53: misses** | 7.1 |
| 12.5 and 18, preferred by thermal.md | 3.68 | 3.79 | 4.19 | 6.9 |
| 13 and 18 | 3.60 | 3.70 | 4.11 | 7.3 |

All rows have the tapered plate and 0.40 K/W for the hot spot over each insert. Bold figures over 4.29 miss. The three uncertain layers are the palladium cloth, the filler beside the mu-metal and the bond to the graphite film.

**Why the 18 mm cap does not fit**

| Check | 15 mm cap | 16 mm | 18 mm |
|---|---|---|---|
| Cap edge to the nearest contact's collar, 8.97 mm from the middle | 1.47 | 0.97 | **−0.03: touches** |
| Floor opening it needs, with 0.6 mm of movement each side | 16.2 | 17.2 | 19.2 |
| Plastic left beside the contact holes; I want 0.5 | 0.97 | **0.47** | **None** |

- The cap must pass through the frame floor and the controller board each time a tile goes in, so it cannot overlap the contacts.
- Pressed fully in, an 18 mm cap would also drop 0.5 mm below the tops of the pin tails, or 1.3 mm if the maker measures them from the board's far face.
- **The largest round cap that fits is 15.9 mm.** To use 18 mm, the contact field must move out by about 1.6 mm, or the cap must be cut flat on the contact side. Both belong to the contact and controller board design.
- **The controller board's hole is 16.4 mm,** the same as the frame's, and [board-envelopes.md](../interfaces/board-envelopes.md) has it.
- The 13 mm post passes the driver board's 14 mm hole with 0.5 mm each side.

At its shortest overlap the total is 4.04 K/W, which still passes.

A spring and a pad were chosen, not a pad alone, because the distance changes by up to 1.12 mm each way (0.62 RSS). The cap moves 1.40 mm in and 1.50 mm out, so the worst case leaves 0.28.

## 5. Face temperature

The limit is 42 °C and is not changed.

**The 46.2 °C was a fault in my grid.** I checked thermal.md's finding, and it is right. The old rule joined two cells only when they were closer than 1.35 times the usual spacing. It dropped real neighbours and made nothing up for them. The grid now joins cells by the border they share and the distance between them.

| Six spread tiles of 34, inputs as in the first version | 25 °C room | 30 °C room |
|---|---|---|
| Old rule, sockets in weight.json's order | 46.2 | 49.0 |
| Old rule, the same sockets in layout34.md's order | 53.6 | 56.4 |
| Same cells, joined by border and distance | 37.3 | 40.2 |
| My fine mesh | 37.0 | 39.9 |
| Independent solver, thermal.md | 37.0 | 39.8 |

Only the order of the list changed between the first two rows. No real helmet would do that.

**The design case is not six spread tiles.** It is the hottest six of the standard 20: sockets 2, 5, 7, 9, 12 and 19, side by side near one ear.

| Worst six neighbours, 1.3 W each | 25 °C room | 30 °C room |
|---|---|---|
| **Design figures: independent solver, chosen post, 16 mm tile, now** | **39.2** | **42.3: misses** |
| *Before:* the same solver, chosen post, 14 mm tile | 39.4 | **42.5** |
| *Before:* the same solver, first post, 14 mm tile | 39.7 | **42.7** |
| My fine mesh, first post | 39.4 | **42.5** |
| My fine mesh, chosen 13 mm post, 14 mm tile, before | 39.1 | **42.2** |
| My fine mesh, chosen 13 mm post, 16 mm tile, now | 39.0 | **42.1** |
| Same, all 34 sockets fitted | 39.3 | **42.2** |

- **30 °C misses, with either post and by either method.** A better post is worth 0.3 °C. Room temperature is worth 3 °C.
- **My figures read about 0.3 °C low,** mainly because they leave out the tile's hotter corners. Use thermal.md's, now rerun for the 16 mm tile. It moved by 0.2 °C where my mesh said 0.1.
- **What meets it:** by thermal.md §5, any five of the 20 tiles stay under 42 °C in a 30 °C room, and any ten in a 25 °C room. Its 2.5 °C allowance for doubt is met by six tiles at 25 °C, by 0.3 °C, and by two at 30.
- The power check before a session and the face sensor must hold the limit. Neither is built.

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
| Position | On the centre line, 31 mm behind the shell's centre and 170 mm up |
| Against the balance point | 18 mm behind it. Hung freely, the helmet tips about 11° |
| Design load | 168 N in any direction up to 45° off vertical, as [support-arm.md](../accessories/support-arm/support-arm.md) §6 asks. It was 100 N |
| Insert | Titanium, M4 thread, 24 mm flange bonded under the outer skin, outside the mu-metal, 23 mm from the nearest heat insert |
| Solid patch | **Needed.** Solid carbon in place of foam, 21 mm in radius |
| Mass | 3.2 g: insert 1.2, patch 2.0 |
| Can it be left out? | Yes. It must be chosen when the shell is laid up and cannot be added later |

The shell slopes by 12° at this point, so a pull 45° off vertical can be 57° off the shell's own direction. I take the pull as acting 15 mm above the shell (assumed).

| Check at 168 N | Straight up | 45° off vertical, worst way | Strength taken |
|---|---|---|---|
| Pull out of the shell, and sideways, N | 164 and 35 | 92 and 141 | |
| Turning effect on the insert, N·mm | 521 | 2,112 | |
| Shear through the outer skin, MPa | 4.4 | 7.8 | About 50 |
| Bending in the carbon skins, MPa | 21 | 27 | About 300 |
| Glue under the flange, MPa | 0.3 | 1.1 | About 10 |
| Thread, MPa | 21 | 39 | Over 300 |
| Foam shear with no patch, MPa | **1.9** | **3.4** | 1.3 |

- **The foam alone fails, even straight up.** The solid patch fixes it for 2.0 g. The first version missed this, so its 100 N figure was not safe either.
- The stud must have a shoulder at least 12 mm across that sits on the insert. The M4 thread alone must not take the turning effect.
- The patch runs up to the nearest heat inserts and replaces foam round them.
- The strengths are general figures for these materials, not a supplier's. The 168 N already holds a factor of four on the coupler.

If a later arm is wanted without this, it could pull on the rim screws beside the notches. That adds no mass but needs a yoke, and I have not checked it at 168 N.

## 7. The new stack

| Layer, mm | Before, 14 mm tile | Now, 16 mm tile |
|---|---|---|
| Window | 0.75 | 0.75 |
| Tile | 14.0 | **16.0** |
| Frame floor | 1.5 | 1.5 |
| Boards, pin tails and post cap | 5.25 | 5.25 |
| L3 | 0.1 | 0.1 |
| L2 | 0.5 | 0.5 |
| L1 | 2.5 | 2.5 |
| Spreader | 0.4 | 0.4 |
| **Total** | **25.0** | **27.0** |

The post cap has 5.15 mm of the boards space, because the 0.1 mm of play comes out of it.

| Inside the tile, depth in mm | From | To |
|---|---|---|
| Window; its skirt reaches 3.1 | 0 | 0.5 |
| Air | 0.5 | 0.75 |
| LEDs, 2.48 high at most | 0.75 | 3.23 |
| Light board | 3.23 | 3.63 |
| Heat plate, at the post | 3.63 | 5.33 |
| Free for driver parts, over the plate's thickest part | 5.33 | 9.2 |
| Driver board | 9.2 | 10.0 |
| Contact ribs, back plate and pads | 13 | 17.0 |

### One depth for every module

**Where 16 mm comes from.** From one line only: the module depth of "12–16" in the layer table of [NP-HELMET-GEOM-001](../../../docs/np_helmet_geom_001.md) §2, with 16 for the driver-on-module and laser types. It is the top of a design-stage range. I found no sum behind it.

In 16 mm, the window, the driver board and the contact side take 8.0 mm. That leaves 8.75 mm for light source, plate and cooler; 14 mm would leave 6.75.

| Module type | Fits 16 mm? |
|---|---|
| T1-A, home light module | **Yes.** It uses 4.6 of the 8.75 mm. It would also fit 14 |
| T1-B, with electrodes | The light half, yes. The sprung electrode pods do not: a 25 mm spring cannot fold into 16 mm. The electrodes are in the soft net instead (§6) |
| T1-C, 1064 nm on the module | **Likely.** It has 4.2 mm more than T1-A uses, but no board layout exists |
| T2-D, 1170 nm laser | **Cannot be shown.** It has no laser, cooler, driver or thickness on record. Its heat is the greater doubt: about 19 to 21 W through a 3.93 K/W path is over 70 °C of rise (`OI-PWR-05`, `OI-SINK-08`) |

So 16 mm is a fair reserve, not a proven need. If the laser module later needs more, every socket and the shell grow with it.

**How a home module fills a 16 mm socket.** The face stays where it was. Everything measured from the face stays too: window, LEDs, light board, catch and seal lip. The back, the pads and the post's end move out by 2 mm. The room gained lies round the driver board.

| Way | Outside the same? | Mass, 20 tiles | Heat, K/W | Verdict |
|---|---|---|---|---|
| **A. Every module moulded 16 mm deep, thicker plate** | **Yes** | **+17 g on the tiles, plate and tile depth** | **3.93** | **Chosen** |
| A, with the plate left at 1.3 mm | Yes | +5 g | 4.03 | Good second choice, if weight matters more than heat |
| B. 14 mm module with a 2 mm spacer fixed on its back | Yes, with a joint line | About as A | 4.03 | Rejected: one more joint of ±0.10 mm makes the worst contact travel 0.21, below 0.30 |
| C. 14 mm module on small feet, pads raised | No | About 5 g less than A | 4.03 | Rejected: a second mould and a second outside shape |
| D. Shallow sockets for home, deep for Pro | No | 60 g less | 3.94 | Rejected by the decision: sockets must be alike |

The hexagon ledge that carries the light board is at 3.63 mm. The other three ways to fit the tall LEDs are compared in [tile.md](../tile/tile.md) §3.

| Tolerance check | Nominal | RSS | Worst | Limit |
|---|---|---|---|---|
| Contact travel, mm | 0.81 | 0.55 to 1.02 | 0.31 to 1.26 | 0.30 to 1.27 |
| Seat contact travel, mm | 0.66 | 0.39 at least | 0.11 at least | More than 0 |
| Contact force, N | 0.49 | 0.38 to 0.57 | 0.28 to 0.68 | The maker adds ±0.2 |
| Lip squeeze, mm | 0.70 | Not calculated | 0.25 to 1.00 | More than 0.19 for 8 kPa |
| Post cap travel, mm | 0 | 0.62 | 1.12 | 1.40 in, 1.50 out |
| Pin tails to the shell, mm | 2.1 | Not calculated | 1.18 | More than 0 |

If the maker measures the pin tail from the board's far face, the last row is 0.38 mm. Insulating film covers the shell there either way.

**How the contacts came to pass.** Travel was 0.25 mm at worst, and that sum left out the bending of the board. Two changes fix it:

- The pads stand 0.25 mm proud of the tile's back, not 0.19.
- **A spacer, 1.0 mm of circuit-board material 8.6 × 18.2 mm, is bonded to the board's head side inside the floor opening.** The springs push the board away from the floor. A bare 0.8 mm board would bend by 0.11 mm if clamped and 0.54 if it only rests, and lose the contacts. With the spacer it is 0.05 at most. The flat board also halves the allowance for a curved seat.

| Allowance in the sum | ± mm |
|---|---|
| Tile back to pads | 0.10 |
| Floor to the base of the contact pins | 0.10 |
| Contact height | 0.10 |
| Flatness of the board with its spacer | 0.05 |
| Hook to tile back, leaf joint included | 0.10 |
| Seat pad's step of 0.15, seat contact only | 0.05 |

Bending of the board and the tile's back, 0.055 mm, comes off the low side of both RSS and worst. All six allowances are assumed. If the leaf joint alone is worse than ±0.10 mm, the worst case misses again.

### How flat the module and the socket must be

Both are flat in every drawing here. The 87 mm curve of the controlled documents is not in them.

| Surface | Needed | Why |
|---|---|---|
| Socket floor and board under the contacts, over 18.8 × 9.2 mm | **Flat within 0.05 mm** | It is one line of the contact sum. The worst case allows 0.056, so nothing is spare. By RSS it would be 0.41 |
| Module's back under the pads | Inside the ±0.10 mm of tile back to pads | Same sum |
| Socket walls where the lip runs, 13 mm deep | Straight within 0.15 mm | Already in the lip sum. At the widest gap 0.06 mm is spare for 8 kPa |
| Rest of the socket floor | No figure needed | The module rests on its hooks, and the lip presses sideways, so neither feels the floor |

**Why both sides must change together.** A module with the 87 mm curve on a flat socket floor would stand off by 0.47 mm across the contacts and 2.33 mm across its flats. The worst contact sum has 0.01 mm to give.

| Outside size, mm | Length | Breadth | Crown height | Area, cm² |
|---|---|---|---|---|
| Before, 14 mm tile | 266 | 220 | 171 | 1,109 |
| **Now, 16 mm tile** | **270** | **224** | **173** | **1,145** |
| 16 mm tile, moved out 1 mm | 272 | 226 | 174 | 1,163 |

## 8. Weight

Ceiling 2,000 g.

**The helmet is about 2,150 g with 20 tiles, goggles and ear cups, likely 2,030 to 2,360.** The table below is the listed parts only, 2,100 g. [lighter-2.md](../lighter-2/lighter-2.md) §2 found 59 g of small parts that no list holds: full controller plates, copper, board screws, frame joints, insulating film, glue, finish, the Layer 5 plate, and the run control and lights. It also found 6 g listed twice. 2,100 + 59 − 6 is about 2,150. All of those are estimates.

**Listed parts only:** add 53 g for the real total.

| Fit | Without goggles and cups, g | Likely range | With both, g | Likely range |
|---|---|---|---|---|
| **20 tiles** | 1,910 | 1,800 to 2,100 | **2,100** | 1,990 to 2,320 |
| 34 tiles | **2,140** | 2,020 to 2,370 | **2,340** | 2,210 to 2,590 |
| Before: 20 tiles, 14 mm | 1,840 | 1,740 to 2,040 | **2,040** | 1,930 to 2,260 |
| Before: 34 tiles, 14 mm | **2,060** | 1,940 to 2,290 | **2,260** | 2,130 to 2,500 |

**What the 16 mm depth adds, for 20 tiles.** About 60 g.

| Change | Grams |
|---|---|
| Larger shell, spreader and shield | +18 |
| Deeper pockets, ribs and rim | +11 |
| Longer posts | +11 |
| Thicker heat plate at the post | +12 |
| Deeper tiles and blanks | +8 |

The key's mass is not counted; it is well under 0.2 g a socket either way. The lighter parts of lighter.md take off about 260 g. All the rows above are listed parts. A plate of 1.3 mm would save 12 g, and a 12.5 mm post 9 g; with both, the heat path is 4.12 and passes by 4 %.

**Savings already in these figures, 254 g.** Each is measured against a plainer version of the same part.

| Saving | Grams | What it costs |
|---|---|---|
| Floors half open | 54 | The tile's lip becomes the only seal |
| Leaves on the tile, no separate catch part | 53 | The leaf must fit beside the light board |
| Pocket walls 0.7 mm, not 1.2 | 57 | Hard to mould that deep. A pushed tile moves 0.14 mm, not 0.10. The plastic's fire rating may not hold this thin |
| Skin and ribs 0.7 mm, not 1.0 | 35 | Easier to dent |
| Spool-shaped heat inserts | 34 | 0.22 K/W, inside the target, and a harder part to make |
| Shell cured in one step, less glue | 14 | Needs a lay-up trial |
| Hollow blanks | 7 | Easier to dent |

**Not taken, small.** Eight rim screws would do for stiffness (0.16 mm) and save a few grams, but each would carry more in a drop. Walls of 0.5 mm move only 0.18 mm, but I do not believe they can be moulded. Fit parts stay at 180 g: snapping the pads to the frame saves their separate carrier, and I have no figure for it until the fit system is drawn.

**Not mine to take.** Each would cut a margin or a shield layer.

| Idea | About, g | Who decides |
|---|---|---|
| Mu-metal at half thickness | 90 | The principal and EMC (`OI-SHELL2-12`) |
| Carbon skins 0.5 mm, not 0.75 | 85 | The principal and EMC |
| Thinner plastic films on the mu-metal | 20 | EMC |
| Fewer cancellation coils | Up to 95 | The principal and EMC (`OI-BIBEMF-04`) |

## 9. Three-socket test piece

Use sockets 9, 12 and 19. They have the least room for their catches (2.5 mm between tiles at 2.5 mm deep), stand at 12°, 17° and 22° to each other, and are among the six hottest.

The drawings and files are in [test-piece.md](../cad/test-piece/test-piece.md).

**Two more places for the fit test.** [module-shape.md](../module-shape/module-shape.md) §9 asks for a tight, a typical and a flat place. By the mean angle between three touching sockets they are:

| Place | Sockets | Angles between them | Radius of the head side, mm |
|---|---|---|---|
| Flat, and the full test piece | 9, 12, 19 | 12°, 17°, 22° | 145 |
| Typical | 15, 20, 21 | 23°, 23°, 29° | 100 |
| Tight | 1, 4, 6 | 27°, 31°, 35° | 82 |

The flat place has the least room for the catches, so it is the hard one for hands. The tight place is the hard one for corners. The same module must seat in all nine sockets.

**Print and make:** the three pockets with skin and ribs in nylon; four tile bodies with the lighter walls and ribs, three of them with a tapered plate, aluminium post, cap and heater; one blank; acetal leaves cut from sheet; moulded or cut silicone lips; a small carbon and foam plate with palladium cloth, mu-metal and three inserts; three contact boards with 60 real contacts; **three light board blanks alike, in aluminium, each with a heater**. A plain 0.4 mm board would add about 1.4 K/W by itself and fail the heat test.

| Measure | Pass | If it fails |
|---|---|---|
| Contact travel, all 60 | Recorded, not judged: see below | Nothing, on a print |
| Contact force | 0.25 N or more on each | Change the spring |
| Hold against a pull | 26 N for 1 minute, no movement | **Back to two bowls** if 1.5 mm root leaves also fail |
| One-handed release, dry and damp fingers, 10 people | All 10 within 10 s, no tool | Add a finger relief; **back to two bowls** if that fails |
| Pressing and rubbing a wig-covered head form, 45 N | No release in 1,000 cycles | **Back to two bowls** if a deeper hook also fails |
| Hair caught | None in 20 swaps on a wig | Close the gap at the cap |
| 100 swaps | Hold force at least 90 % of the first | Thicker leaf root |
| Splash test after 10 swaps | No water behind the lip | Second lip; **back to two bowls** if that fails |
| Post, light board to outside of the disc | **3.89 K/W** or less on all three | See "If the heat test fails". **Not** two bowls |
| Cap past the contacts, 100 swaps | Never touches a contact, its collar or a pin tail | 14.5 mm cap |
| Seat contact order, 100 swaps with tilt | Power off before any power contact opens | Safety decides |
| Wrong turn, all five, 45 N by hand | Stops at the mouth. No contact, no latch, no mark on the socket | Fill the corner by 0.5 mm more |
| Right turn found by feel, 10 people | All within 10 s | Larger dot, or a mark on the module's rim |
| Mass of three empty sockets | 20 g or less (about 18 expected by share of the frame less its rim) | Redo section 8 |

**Why 3.89 and not 4.29.** The full shell's target is 4.29. That includes 0.40 for heat crowding round each insert, which a 34 mm disc cannot show. The expected figure on the disc is 3.53.

**If the heat test fails.** Two bowls would not cure it. They need a longer post, and [weight-report.md](../checks/weight/weight-report.md) gives them 4.3 K/W against 4.1 for one shell. Try in this order:

1. Find the bad layer from the thermocouples. Redo its bond, grease or filler, and retest.
2. Move the contacts out by 1.6 mm and fit an 18 mm cap. By my sum that takes off 0.33 K/W (3.93 to 3.60).
3. Lower each tile's heat, or the number of tiles run together, until the 42 °C limit holds. The limit does not move.

**What a printed piece can settle, and what it cannot**

| Question | Printed piece | Needs |
|---|---|---|
| Does the catch hold, let go, or rub loose? | Can **reject** it. The leaves are real milled acetal | |
| Does the lip keep out a splash? | Can **reject** it. The lip is real silicone | |
| Does hair catch? Can people work it with one hand? | Yes | |
| Heat path through the layers | Yes: these parts are metal and real layers | |
| Do the contacts close at worst case? | **No.** At ±0.2 mm on three printed sizes the sum gives 0.01 for power contacts and −0.19 for the seat contact. A miss blames the print, and a pass on three sockets proves nothing | Machined PBT or first mouldings, and more than three |
| Can 0.7 mm walls be moulded 16 mm deep? | **No** | A moulder's trial |
| Do rim screws, the whole shell and its bonds hold? | **No.** They are not in the piece | A full shell |
| Is one shell better than two bowls? | **No.** There is no two-bowl sample | |

A clean run therefore reads **"no reason found to leave one shell"**, not "one shell is proven".

For the contacts, measure these five sizes on each part and set each beside its share in §7: tile back to pads, floor to pin base, contact height, board flatness, hook to tile back. Add the seat pad's step. Those figures are the useful result. Measure the leaf's gaps to the window, skirt and wall the same way, and do not count a rub on a part that is out of size.

Hair, splash and swap limits are my proposals; no document sets them.

**What two bowls would mean.** About 2.85 kg with 20 tiles, goggles and cups, against 2.34 kg for one shell with the same parts, and the arm would stop being a fallback.

## 10. What does not work

1. The 2.0 kg ceiling is missed by about 150 g with goggles and cups on, and by more with 34 tiles.
2. **Six neighbouring tiles at 1.3 W pass 42 °C in a 30 °C room, at 42.3 °C.** Nothing in this structure fixes that. Fewer tiles, less power or a cooler room does.
3. Contact travel meets 0.30 mm at worst case by only 0.01 mm, on assumed tolerances. The seat contact closes by 0.11 mm. The longest travel leaves 0.01 mm before the pin bottoms out.
4. Contact depth alone cannot guarantee the seat contact's order. With the 0.15 mm step it does not even when the tile goes in straight, at worst case.
5. The heat post misses if my three uncertain layers are 50 % worse than assumed. The 18 mm cap that would cure it does not fit.
6. The squeezed 1.5 mm leaf passes the window's skirt by only 0.11 mm. Moulding spread could make it rub.
7. No one can yet say that 16 mm is enough for the laser module, or that its heat can leave.
8. The lighter tile's flat back is too thin at the leaf roots without ribs.
9. The wanted 0.3 to 0.5 N on each contact cannot be promised by any part found, because the maker's own spread is ±0.2 N.

## 11. Questions

**For the principal**

1. Is 2.15 kg with goggles and cups, likely 2.03 to 2.36, close enough to the 2.0 kg ceiling to go on to the test piece? I suggest yes.
2. Should every shell be made with the 3.2 g hang point and patch, or only shells ordered with it? I suggest every shell, because it cannot be added later.
3. May the three-socket test piece be made before the tile design is frozen? I suggest yes, because it can show a reason to leave one shell, before moulds are paid for.

**For Safety**

1. Is the hold-off, ID read and 0.1 ms power cut an acceptable equivalent to a seat contact that makes last and breaks first? The step is now 0.15 mm, so at worst case one power contact can open 0.10 ms before the seat contact.
2. Six neighbouring tiles miss 42 °C in a 30 °C room. Which rule holds the limit there: fewer tiles, less power or no session?
3. Is a catch that an owner opens with two fingers acceptable on a part that delivers stimulation?
4. What drop must a helmet and a tile survive? None is specified.

**For the tile designer:** does the light board's copper still route with the corner cut at 19.7 mm? The notch, the LED move and the ribs are settled ([tile.md](../tile/tile.md) §3).

**For the contact and controller board designers:** can the contact field move out by about 1.6 mm for an 18 mm cap? Can the board carry the 1.0 mm spacer? Can the driver board, 35 mm across flats, be cut to 17.3 mm from the middle at the two catches?

**For EMC:** is the notch part of the mouth for shielding, and do 34 inserts and 34 cap springs near the coils matter?

## 12. Assumed values, for the register

These have no measurement or maker's figure behind them. I have not added rows to the register.

| Value | Used for |
|---|---|
| Side clearance 0.30 mm at the tile, 0.15 at the catch; play 0.1 ± 0.1 mm | Contacts, catch, seal |
| Six contact tolerances of section 7; board stiffness of the spacer | Section 7 |
| 0.25 mm of air over the tallest LED; leaf gaps of 0.11 mm or more; 0.30 mm at the finger lip | Section 7 |
| LED mass 0.04 g each | Section 8 |
| Key: cut 20.6 mm from the middle, 0.3 clear, ± 0.1; other corners rounded 1.0 at most; dot 2 × 0.3 mm; lean of 20° at most | Section 3 |
| Plate 1.7 mm thick at the post | Section 4 |
| Collar 0.8 mm, stop pin 1.2 mm, spring height 3.0 mm | Section 4 |
| Narrow gap of 1.0 mm that cannot be moulded; filled to 1.6 | Section 2 |
| Frame stiffness 9,000 MPa, 4,500 over time | Section 2 |
| Joints between segments keep at least 30 % stiffness | Section 2 |
| Drop of 200 g; hair pull of 20 N; push of 45 N | Sections 2 and 3 |
| Friction 0.2 for plastic, 0.5 to 0.8 for a fingertip | Section 3 |
| Splash speed of 4 m/s | Section 2 |
| Grease 0.1 mm; pad, cloth, filler and bond values | Section 4 |
| Post spring 3 N; seat pad set back 0.15 ± 0.05 mm, chosen to close by 0.10 mm or more at worst case | Sections 3 and 4 |
| Glue saving of 0.10 mm | Section 8 |
| Hang pull acting 15 mm above the shell; foam shear strength 1.3 MPa; other strengths there | Section 6 |
| Least plastic of 0.5 mm beside a contact hole; cap movement of 0.6 mm | Section 4 |
| Plastic strength 50 MPa for the tile body | Section 3 |

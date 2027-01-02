# Mechanical interfaces of the large helmet

**Status:** Working draft, brought to the one-shell helmet on 2026-12-26 and to 16 mm sockets with one key on 2026-12-29. Not a controlled document.

**Basis:** [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, [structure.md](../structure/structure.md), [split-architecture.md](split-architecture.md), [electrical.md](electrical.md) and the review notes in `../review/`.

**Files:** [mechanical-checks.ts](mechanical-checks.ts) makes [mechanical-checks.json](mechanical-checks.json) and the first heat-post drawing, both for the two-bowl study. `bun hardware/design/interfaces/mechanical-checks.ts --check` reproduces them in about 30 s. The live post, frame and catch are calculated in [structure.ts](../structure/structure.ts). Board outlines are in [board-envelopes.md](board-envelopes.md).

**Everything here is calculated on modelled adults or proposed. Nothing has been measured.** Shielding figures are design targets.

## 1. Results

- **One shell and a light socket frame** replace the two bowls, the clamp plates and the four latches. Twelve screws at the rim hold the frame.
- **Each tile has its own catch,** two plastic leaves that a hand can squeeze (§3).
- **One module for every socket:** a flat hexagon, 16 mm deep, with one corner cut as the key ([flat-face-change.md](../structure/flat-face-change.md)).
- **The heat post is designed:** 3.93 K/W against a target of 4.29, with no cut in the mu-metal (§4). It misses, at 4.53, if three thin layers are 50 % worse than assumed.
- **The ears clear on about 95 % of modelled adults** with the flared notch to 57 mm. Ear cups must sit on the ear, or be bone conduction.
- **The brow clears.** A goggle lens 50 mm tall just fits under the front edge, but not with a frame above the lens.
- **Mass: about 2,150 g** worn with 20 tiles, goggles and ear cups, and 1,960 g without them. That is 2,100 g of listed parts, plus 59 g of small parts the list left out, less 6 g listed twice. The ceiling is 2,000 g and the target 1,700 g, so **it misses both** as worn in full (§6).
- **New faces with no part:** the head cable's break-away, the detachable goggle and cup joints, and the side pads.

## 2. Every mating face

Status words: **decided** is in a controlled document or is the principal's; **proposed** is a design file's; **missing** means no document designs it. "Position" is what sets where the parts sit.

| # | Interface | Position (datum) | Envelope, mm | Tolerance | Force | Owner | Status |
|---|---|---|---|---|---|---|---|
| 1 | Tile to socket | Depth: two hooks and the back face, moulded in one part. Sideways: pocket walls. Turn: the key, one corner cut flat 20.6 from the middle (`F-TH-01`) | 40 across flats, flat, 16 deep, every type | 0.30 clearance each side and at the key, cut ±0.1; 0.1 play in depth | About 30 N to press home, 38 worst; 6.3 N on each leaf to let go, while pressing in with about 13 N | NP-TOOL-HEXTILE-001 | Shape and depth decided in PROGRAM_PLAN.md §8, not yet in a controlled document; catch and key proposed |
| 2 | Tile seal | Silicone lip that wipes the pocket wall 13 deep | Lip in [structure.md](../structure/structure.md) §2 | | Sideways only; adds nothing to the catch | NP-TOOL-HEXTILE-001 | Proposed; the gasket groove is superseded |
| 3 | Contacts to tile | Contact field 12.5 off the middle, three rows. A 1.0 spacer sits under the pins | 18 × 7.5; travel 0.81 nominal, stroke 1.27 | 0.55 to 1.02 RSS; 0.31 to 1.26 worst, against 0.30 to 1.27. Floor flat within 0.05 under the contacts | 0.49 N each, 9.7 N a tile | `OI-SHELL2-12` | Proposed; **passes with only 0.01 to spare at both ends,** on assumed tolerances (§3) |
| 4 | Controller board to frame | Heat-post hole sets position, contact field sets the turn | Stiff plate 34 across flats a socket, hole 16.4 | ±0.2, assumed | Screws into each pocket floor | `OI-SHELL2-05` | Proposed ([board-envelopes.md](board-envelopes.md) §2) |
| 5 | Heat post to shell | Tile sets the post; insert is bonded in the shell | 13 post, 15 cap, 20 insert | ±1.12 worst, taken by a sliding cap that moves 1.40 in and 1.50 out | 3 N a post, 3.7 at most; 126 N for 34 | None | Proposed ([structure.md](../structure/structure.md) §4) |
| 6 | Socket frame to shell | Rim ring, 12 titanium M3 screws into bonded inserts | Ring 19 deep; gap for boards 5.25 | In the stack tolerances | 131 N on the worst screw in a 200 g drop | `MECH-1` | Proposed |
| 7 | Bowl to bowl, latches, conductive bead | **Superseded:** one shell has no parting seam | | | | `OI-TSHELL2-02` | Falls away; Safety and EMC to confirm |
| 8 | Wiring node to head board | One filtered opening at the rear rim | Flex, 68 ways | None | None: never opened by an owner | `OI-SHELL2-02` | Proposed; **parts missing** |
| 9 | Head board to shell | Screws at the rear, outside the shield | Two halves of 48 × 62 on the curve; corners stand off 6 | None | Board, cover and cable pull | `OI-HTOOL-01` | **Missing** |
| 10 | Head cable to helmet | Break-away connector at the rear, above the collar | 14 contacts and shield, body about 14 across | None | Must part before it loads the neck. **The force is for Safety** | None | Proposed; **connector not chosen** |
| 11 | Off-head unit to belt, desk or pouch | Clip or foot | 110 × 70 × 28 | None | 130 g | None | Concept only |
| 12 | Dial and lace | Dial on the rear rim inserts | Channel at least 12 × lace size | 0.5 a click | No figure | `OI-HTOOL-02` | Type decided; **part missing** |
| 13 | Forehead bridge | Front rim inserts | Five steps of 5 | None | Dial tension | `OI-TSHELL2-03` | Steps decided; **part missing** |
| 14 | Side pads | Snap onto the frame's rim | About 7 a side | None | None | None | Proposed; **not drawn** |
| 15 | Goggles to shell, detachable | None | Lens slot 2.5 wide, 3.0 deep, about 38 long | Arm twist 0.5° at most at 5 N | Lens catch 3 to 5 N | NP-TOOL-LENS-001 (lens only) | **Arm-to-shell joint and its connector missing** |
| 16 | Ear cup to arm, arm to rim, detachable | Quarter-turn mount on the rim | None | None | No figure | `OI-AUDIOHW-05` | Type decided; **sizes missing** |
| 17 | Temple mount for the vibration unit | Boss `S2-F01`, 34 × 34 × 5, opening 30 | Unit 14 to 20 across, 27 to 35 tall | ±0.3 and ±0.5 | Release 3 to 6 N; holds 15 N and 10 N | NP-TOOL-SHELL2-001 | Decided for the two-bowl shell; open points `OI-TSHELL2-06`, `-08`, `-09`; **not placed on the one shell** |
| 18 | Hang point for the optional support arm | Centre line, 31 behind the middle, 170 up | Insert, M4, 24 flange, solid patch 21 in radius | None | **168 N** in any direction up to 45° | [support-arm.md](../accessories/support-arm/support-arm.md) | Reserved; the arm is a fallback and not part of the product |
| 19 | Chin strap | None | None | None | None | None | **Missing.** No document mentions one |
| 20 | EEG net to shell | The net registers on the head, not the shell | Electrodes 4 tall; one keyed plug at the rear rim | No figure | **Must be zero:** the shell may not push an electrode | `NET-CAD-01`, `OI-EEGNET-01` | Net is a working assumption; **plug missing** |
| 21 | Pads and their cables | Placed on the head by hand | 25 cm² each; no thickness | None | None | `OI-MMSOCK-11`, `OI-ART-11` | **Path under the shell missing** |
| 22 | Ear clip and nasal probe cables | Plug at the head board | None | None | Must unplug before it pulls the wearer | `OI-VNSCLIP-03`, `OI-NASAL-07` | **Strain relief missing** |
| 23 | T2 focal coil | Window at one site | Coil 130 × 65 | 16 ± 0.3 depth | None | `OI-UPG-05` | Space kept only |

### What holds position, and what lets the head in

| Job | Part | Works today? |
|---|---|---|
| Lets the head in | The shell is one fixed size, open below, with two ear notches. 99 % of modelled adults get in | Yes |
| Takes up front-to-back slack | Dial and forehead bridge | On 85 %, if the parts are built |
| Takes up sideways slack | Nothing | **Missing.** Side pads are needed; about 7 mm a side is usual. They snap onto the frame's rim |
| Sets height | The crown resting on the head, or on net spacers | Not designed |
| Allows tilt | The fit parts must let the helmet tilt a few degrees and hold it there | **No document asks for it** |
| Stops rotation | Dial tension alone | Doubtful at 2 kg; a chin or rear neck strap needs study |
| Holds EEG electrodes in place | The net alone | Yes, by design |

**One place is claimed several times.** The free 60 × 20 mm strip at the back must hold the wiring node, the EEG board and the dial. The head board, its cable and the net plug sit beside or outside it. My proposal: node and EEG board stack inside the shell, the head board lies outside in two halves, and the dial sits below it. It is not drawn.

## 3. Holding a tile in

Tiles are changed from the head side. The spring contacts are behind the tile, so they push it towards the head. **Each tile now has its own catch:** an acetal leaf with a hook on each of two opposite sides. Squeezing both leaves lets the tile go. The force stays inside one socket and never reaches the shell. Sizes, loads and weak points are in [structure.md](../structure/structure.md) §2 and §3.

### Contacts and the spacer

Figures are from [structure.md](../structure/structure.md) §3 and §7. All 20 contacts touch at one height, except the seat contact.

| Contact | Role | Pad | Travel, mm: nominal, RSS least, worst |
|---|---|---|---|
| **19, `SEAT#`**, last in the row of six | Seat contact | Set back 0.15 ± 0.05 | 0.66, 0.39, **0.11** |
| **6, `PGND`**, first in the row of six | Return of the seat contact | Not set back | 0.81, 0.55, 0.31 |
| The other 18 | Power and signals | Not set back | 0.81, 0.55, 0.31 |

- **The seat contact makes last and breaks first at nominal sizes,** by 0.15 mm. Pulling a tile out then opens it 0.16 ms before the power contacts. At the worst case one power contact can open first, so depth alone does not guarantee the order. Safety must accept the reader and power cut proposed in structure.md §3 (D13, D33).
- **It always touches on paper,** with 0.11 mm at the worst case.
- **A tile at a wrong turn never touches a contact.** Its pads stay at least 5.1 mm away ([structure.md](../structure/structure.md) §3, The key).
- **The spacer** is 1.0 mm of FR4, 8.6 × 18.2 mm, with 2.1 mm holes. It is bonded to the head side of the controller board in every one of the 34 sockets, and sits inside the 9.2 × 18.8 mm floor opening. With it the board bends 0.01 mm under the springs when clamped, or 0.05 when it only rests. Without it: 0.11 and 0.54.
- **The driver board** is 35 mm across flats, cut to 17.3 mm from the middle at the two catches so that the squeezed leaves pass, and to 19.5 mm at the key corner.

**Superseded:** the clamp that pulls each tile by a stud, proposed here for two bowls (git history before 2026-12-26). `F-TH-03` in the tile tooling document still describes a plunger that presses from behind, so that document needs the change either way.

## 4. Heat post

The post belongs to the tile: solid aluminium, 13 mm across and 15.3 mm long, with a sliding cap 15 mm across that a 3 N spring presses against the closed inside of the shell. An insert 20 mm across carries the heat through the carbon sandwich. **The mu-metal is not cut.** Full table: [structure.md](../structure/structure.md) §4.

| Case | K/W, target 4.29 |
|---|---|
| **13 mm post, 15 mm cap, plate 1.7 mm at the post, 16 mm tile** | **3.93** |
| Same, plate 1.3 mm at the post | 4.03 |
| Before, 14 mm tile, plate 1.3 mm | 3.94 |
| As chosen, three uncertain layers 50 % worse | **4.53: misses** |
| First concept here, 12 mm post, as published | 3.9, **wrong:** it left out the plate |
| First concept with the plate step (0.53 K/W, flat 1 mm plate) | About 4.4: misses |

**Correction to the first concept.** Heat must cross the aluminium plate behind the lights sideways to reach the post. The step table published here left that out. [mechanical-heat-post.svg](mechanical-heat-post.svg) shows the first concept and is kept as history.

What is unproven:

- **Three thin layers** are guesses: the shield fabric, the filler beside the mu-metal and the bond to the spreader. Test one post before tooling.
- **The post is a safety part, and so is the graphite film.** Without the film the hottest face rises by about 11.7 °C ([thermal.md](../checks/thermal/thermal.md)).
- **The cap spring has no part.** It must give 3.0 N at 3.0 mm high, with an outside of at most 14.8 mm and an inside of at least 13.4, about 0.6 N/mm, and at most 1.5 mm when closed.
- **An 18 mm cap does not fit.** It meets the contacts. The largest round cap is 15.9 mm.
- **Shielding.** 34 metal inserts near the cancellation coils carry eddy currents. EMC must review them before `EMF-1`.

## 5. Ears, brow, goggles and ear cups

480 modelled adults in six groups wear the large shape, seated as in the fit study. "Raised" is lifted until the net's 4 mm electrodes have room.

| Clearance, mm | 5 % of people below | Median | 5 % above | Share that clears |
|---|---|---|---|---|
| Shell edge above the top of the ear, sitting down | −26 | −15 | −4 | 2 % |
| Same, raised for the net | −25 | −14 | 0 | 5 % |
| Room beside the ear inside the bowl (an ear needs about 20) | 4 | 9 | 15 | 0 % |
| Front edge above the bridge of the nose | 20 | 22 | 29 | All |
| Front edge above a 50 mm tall lens | 0 | 2 | 9 | 91 % |
| Same, with 10 mm of frame above the lens | | | | 2 % |
| Front of the shell past the lens | 31 | 42 | 55 | |
| Upward view before the shell blocks it, degrees | 21 | 25 | 30 | |

### Ears

**Decided 2026-12-26:** a notch to 57 mm, flared, on both sides. The 34-socket layout already allows for it: ears clear on about 95 % of modelled adults, against 5 % ([layout34.md](../layout34/layout34.md), [weight-report.md](../checks/weight/weight-report.md)). The table and tile numbers below are the study that led to it, in the old 35-tile numbering.

Without a notch the edge over the ear is 30 mm above the ear canal in the shell. The shell is taller than most heads, so it sinks until the crown touches, and the edge drops with it.

| Edge height over the ear, in the shell | People whose ears clear | Tiles lost |
|---|---|---|
| 30 (now) | 5 % | None |
| 35 | 14 % | None |
| 40 | 31 % | 16, 17 |
| 45 | 58 % | 16, 17 |
| 50 | 81 % | 16, 17 |
| **57** | **97 %** | **16, 17** |

The notch also opens the shield at the side. EMC must review it (`OI-EMCCAV-18`). The other route, a crown spacer that lifts the helmet about 15 mm, would undo the tile closeness that chose this size.

### Ear cups

A cup that surrounds an ear needs to reach about 47 mm above the ear canal. On the median person the edge is 16 mm above the canal, so the two overlap by 34 mm with a 3 mm gap. The shell's outside is 114 mm from the midline there, so a cup cannot sit outside it and still touch the head.

With the notch at 57 mm, the edge sits about 43 mm above the canal on the median person and 32 mm on the lowest 5 %. **Recommend an on-ear cup no more than 28 mm from its middle to its top.** Check it against the ear clip, which uses the same ear. **Decided 2026-12-26:** on-ear cups or bone conduction, and both cups and goggles detach when a protocol does not use them (D27, still to be confirmed).

### Goggles

- The lens tucks under the front of the shell, which reaches 42 mm past it. Arms cannot come straight down from the outside.
- **Recommend** arms that leave the shell's edge at the temples, in front of the ear, and a lens with no top frame. Keep the lens top at or below 20 mm above the eye.
- The arms compete with the temple mount for the vibration unit. Neither has a position (`OI-BENCH-12` covers the seat sensor).
- The 25° upward view is worth a user trial. No document sets a limit.

## 6. Mass

Standard fit: 20 tiles and 14 blanks, all 16 mm deep. From [structure.md](../structure/structure.md) §8 and its JSON file. **Ceiling 2,000 g, target 1,700 g.**

| Part | Grams |
|---|---|
| Carbon sandwich shell (L1) | 298 |
| 20 tiles, without posts and catches | 271 |
| Socket frame | 240 |
| Mu-metal and PETG (L2) | 232 |
| Fit parts and side pads (no design) | 180 |
| 20 heat posts with caps | 142 |
| Ear cups and arms | 131 |
| Controller boards, tails, contacts | 122 |
| Head end of the cable, with the head board | 87 |
| Heat spreader, bonds, overwrap | 71 |
| Goggles and arms | 66 |
| Cancellation coils, fluxgates | 61 |
| 14 blanks | 59 |
| EEG net | 42 |
| Frame screws, inserts, edge trim, cable seal | 33 |
| EEG board and cables | 30 |
| 34 heat inserts | 11 |
| Tile catches | 9 |
| Palladium fabric (L3) | 8 |
| 34 contact spacers | 6 |
| Reserved hang point | 3 |
| *Listed parts* | *2,102* |
| Small parts missing from the list: full controller plates 12, copper 8, board screws 8, frame joints and glue 8, insulating film 7, glue 5, finish and labels 5, Layer 5 plate 3, run control and lights 3 | 59 |
| Listed twice: tail plugs and cable seal | −6 |
| **Worn total** | **about 2,150** |

- **Likely range 2,030 to 2,360 g.** Without goggles and cups about 1,960 g. With all 34 tiles about 2,390 g. The 59 and 6 g are estimates from [lighter-2.md](../lighter-2/lighter-2.md) §2, which works from slightly different rounding and gives 2,150 and 1,950.
- **History:** with the earlier 14 mm sockets the listed parts came to 2,040 g. That figure leaves out the same 53 g.
- **One figure here may be low.** [split-architecture.md](split-architecture.md) §6 itemises the head end at 95 g, not 87. The larger controller boards ([board-envelopes.md](board-envelopes.md) §2) are now counted, at 12 g.
- **Off the head:** about 130 g for the off-head unit, and its cable.
- On the median head the balance point is about 10 mm behind the ear canals and 65 mm above them ([neck.json](../module-shape/neck.json)).
- **Superseded:** the two-bowl total of about 3.59 kg and its list of reductions. Most were taken: sandwich shell, half-open floors, thinner tile walls, and the hub off the head.
- **Do not cut** the mu-metal or the cancellation coils for mass without the principal and EMC: both are shielding decisions.

### Is it too heavy?

I cannot cite published guidance. The US Army page on head-supported mass and two research papers could not be opened: this session's network settings block `ph.health.mil`, `secwww.jhuapl.edu` and `www.mdpi.com`. A limit should come from an opened source, session length and posture. Sessions seated with a headrest are far easier than walking. The 2.0 kg ceiling is the principal's judgement (D5), not a published limit.

## 7. What needs the principal

| Question | Recommendation |
|---|---|
| Accept about 100 g over the ceiling, up to 130 g with the two low figures above, when goggles and cups are worn? | Accept for the test piece, and make them detachable (D27, D31) |
| Is a headrest part of normal use? | Settle before detailed design |
| Break-away force of the head cable | Safety first. No risk row was found for a cable at the neck |
| Build the three-socket test piece first? | Yes, before any shell tooling ([structure.md](../structure/structure.md) §9) |
| 1 mm move outward, `OI-SINK-10` | Still open (D7, D9). 16 mm sockets are now decided, at about 60 g (D8) |

**Decided since the first version:** the ear notch, the mass ceiling, on-ear cups or bone conduction, one shell, and electronics off the head.

## 8. Assumed values, for the register

None has an opened source.

| Value | Assumed |
|---|---|
| Top of the ear above the canal | 30 mm, already in the fit study |
| Ear width front to back; how far it stands out | −28 to +8 mm; 20 mm |
| Eye below and behind the bridge of the nose | 5 mm; 8 mm |
| Lens in front of the eye; lens half-height; frame above | 18, 25 and 10 mm |
| Ear cup half-height, depth, gap to the shell | 47, 35 and 3 mm |
| Board placement on the frame | ±0.2 mm |
| Off-head unit housing | 110 × 70 × 28 mm |
| Post, frame, catch and mass assumptions | Listed in [structure.md](../structure/structure.md), last section |
| Cable and head-end assumptions | Listed in [split-architecture.md](split-architecture.md) §13 |

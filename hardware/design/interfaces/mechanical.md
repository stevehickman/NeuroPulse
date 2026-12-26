# Mechanical interfaces of the large helmet

**Status:** Working draft, sub-session P5 and P8, 2026-12-26. Not a controlled document.

**Basis:** Gate 1 and the early Gate 2 decisions in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, [radial-stack.md](radial-stack.md), [electrical.md](electrical.md) and the review notes in `../review/`.

**Files:** [mechanical-checks.ts](mechanical-checks.ts) makes [mechanical-checks.json](mechanical-checks.json) and the heat post drawing. `bun hardware/design/interfaces/mechanical-checks.ts --check` reproduces them in about 30 s. Board outlines are in [board-envelopes.md](board-envelopes.md).

**Everything here is calculated on modelled adults or proposed. Nothing has been measured.** Shielding figures are design targets.

## 1. Results

- **The ears do not clear.** On the median person the shell's edge comes 15 mm below the top of the ear, and only 9 mm is free beside it. Raising the edge over the ear to 57 mm clears 97 % of people. It removes tiles 16 and 17.
- **Ear cups that surround the ear do not fit** under the edge. A smaller on-ear cup can, once the ear notch is cut.
- **The brow clears.** The front edge sits 22 mm above the bridge of the nose. A goggle lens 50 mm tall just fits under it, but not with a frame above the lens.
- **Nothing holds a tile against its contacts today.** The contacts push the tile towards the head, and so does the documented clamp. I propose a clamp that pulls (§3).
- **A heat post may be possible:** 3.9 K/W against a target of 4.3 on paper, without cutting the mu-metal (§4). The margin is thin.
- **Mass:** 2.33 kg for the helmet alone and about 3.6 kg with every worn part. The cuts I can list bring that to about 3.2 kg (§6).

## 2. Every mating face

Status words: **decided** is in a controlled document; **proposed** is mine; **missing** means no document designs it. "Position" is what sets where the parts sit.

| # | Interface | Position (datum) | Envelope, mm | Tolerance | Force | Owner | Status |
|---|---|---|---|---|---|---|---|
| 1 | Tile to socket | Depth: tile's back face. Sideways: pocket walls. Turn: key `F-TH-01` | 40 across flats, 14 deep; 16 for T2 | ±0.4 sideways, ±0.5 depth at the contacts; back seat gives ±0.40 | Gasket and contact springs, no figure | NP-TOOL-HEXTILE-001 | Size decided; back-face seat proposed; **key has no dimensions** |
| 2 | Tile seal | Gasket in a groove, 20 % squeeze | Section not set | None given | Holds the tile while the clamp is open; no figure | NP-TOOL-HEXTILE-001 | Material decided, **section missing** |
| 3 | Socket to inner bowl | Moulded in one with the bowl floor | Floor 2.25, walls 1.2 | Bowl moulding, not set | Carries the clamp load | NP-TOOL-SHELL2-001 | Proposed |
| 4 | Clamp to cluster | Boss at the board's middle | 3.5 deep, one lever each | Plate shape to ±1.0 on its own board | 6 to 10 N a tile; **42 to 70 N for seven** | `MECH-1`, `MECH-2` | Lever type decided; **load direction unresolved**, see §3 |
| 5 | Controller to inner bowl | Clamp boss, then one contact field | [board-envelopes.md](board-envelopes.md) §2 | ±0.2, assumed | None; bonded and two screws | `OI-SHELL2-05` | Proposed |
| 6 | Heat post to spreader | Tile sets the post; insert is bonded in the shell | 12 post, 14.5 cap, 16 insert | ±1.58 closing error, taken by a sliding cap | 3 N a post, 105 N in all | None | **Missing**; concept in §4 |
| 7 | Inner to outer bowl | Forehead edge bridge and four latches | Gap 6.0 | ±1.58 worst, 2.17 left of 3.75 | Bead and posts; **no figure** | `MECH-1`, `EMF-2` | Four latches decided, **not designed** |
| 8 | Rim seal and conductive bead | Overlapping lip, at least 2 : 1 | Slot 2.5 at most; 2.1 proposed (`OI-EMCCAV-16`) | Ra 1.6 µm at most | No figure | NP-EMC-CAV-001 | Bead decided; **the surface it presses on is missing** |
| 9 | Rear boss to hub | Boss sets the hub's position | 68 contacts ([list](safety-circuits.md)), about 38 × 12; 78 pins fitted in the recommended blocks | ±0.4 and ±0.5, borrowed from the tile | About 1 N a contact, assumed: 68 N. The recommended pins give up to 76 N | `BOSS-1`, `OI-SHELL2-02` | Outward bump decided; **outline missing** |
| 10 | Hub to shell | The boss, then two screws or hooks | Board 100 × 64; housing about 115 × 75 × 30 | None | Hub weight and cable pull | `OI-HTOOL-01` | **Missing** |
| 11 | Dial and lace | Dial on the rear arch | Channel at least 12 × lace size | 0.5 a click | No figure | `OI-HTOOL-02` | Type decided; **part missing** |
| 12 | Forehead bridge | Rib on the front edge | Five steps of 5 | None | Dial tension | `OI-TSHELL2-03` | Steps decided; **part missing** |
| 13 | Goggles to shell | None | Lens slot 2.5 wide, 3.0 deep, about 38 long | Arm twist 0.5° at most at 5 N | Lens catch 3 to 5 N | NP-TOOL-LENS-001 (lens only) | **Arm-to-shell joint missing** |
| 14 | Audio cup to arm, arm to rim | Quarter-turn mount on the outer rim | None | None | No figure | `OI-AUDIOHW-05` | Type decided; **sizes missing** |
| 15 | Temple mount for the vibration unit | Boss `S2-F01`, 34 × 34 × 5, opening 30 | Unit 14 to 20 across, 27 to 35 tall | ±0.3 and ±0.5 | Release 3 to 6 N; holds 15 N and 10 N | NP-TOOL-SHELL2-001 | Decided; open points `OI-TSHELL2-06`, `-08`, `-09` |
| 16 | Chin strap | None | None | None | None | None | **Missing.** No document mentions one |
| 17 | EEG net to shell | The net registers on the head, not the shell | Electrodes 4 tall; one keyed plug at the back | No figure | **Must be zero:** the shell may not push an electrode | `NET-CAD-01`, `OI-EEGNET-01` | Net is a working assumption; **plug missing** |
| 18 | Pads and their cables | Placed on the head by hand | 25 cm² each; no thickness | None | None | `OI-MMSOCK-11`, `OI-ART-11` | **Path under the shell missing** |
| 19 | Ear clip and nasal probe cables | Plug at the hub | None | None | Must unplug before it pulls the wearer | `OI-VNSCLIP-03`, `OI-NASAL-07` | **Strain relief missing** |
| 20 | T2 focal coil | Window at one site | Coil 130 × 65 | 16 ± 0.3 depth | None | `OI-UPG-05` | Space kept only |

### What holds position, and what lets the head in

| Job | Part | Works today? |
|---|---|---|
| Lets the head in | The shell is one fixed size, open below. 99 % of modelled adults get in | Yes |
| Takes up front-to-back slack | Dial and forehead bridge | On 85 %, if the parts are built |
| Takes up sideways slack | Nothing | **Missing.** Side pads are needed; about 7 mm a side is usual |
| Sets height | The crown resting on the head, or on net spacers | Not designed |
| Allows tilt | The fit parts must let the helmet tilt a few degrees and hold it there | **No document asks for it** |
| Stops rotation | Dial tension alone | Doubtful at 3 kg; a chin or rear neck strap needs study |
| Holds EEG electrodes in place | The net alone | Yes, by design |

**One place is claimed four times.** The free 60 × 20 mm strip at the back must hold the wiring node, the EEG board, the dial's arch and the rear boss. The two rear latches and the hub sit beside or outside it. My proposal: node and EEG board stack inside, the boss passes through on the midline, and the dial moves onto the hub housing below the boss.

## 3. Holding a tile in

Tiles are changed from the head side. The spring contacts are behind the tile, so they push it towards the head. The controlled documents have the clamp's plunger press the tile from behind as well (`F-TH-03`). Both forces then eject the tile, and only gasket friction resists them.

**Proposal:** the clamp pulls. Each tile carries a stud through the bowl floor. A sprung hook on the clamp plate catches a groove in the stud and draws the tile's back face onto its seat.

| Point | Value |
|---|---|
| Pull on each tile | The documented 6 to 10 N, plus 3 N to balance the post cap |
| Lever work on the seven-tile board | 42 to 70 N, plus 21 N for the caps |
| Contact travel left | ±0.40 with a back seat, against ±0.80 seated at the front |
| If a hook fails | That tile loses contact and the seat check shows it. It is not free to press on the head, because the gasket still holds it |
| Changing a tile | Open the bowls, open that clamp, push the tile out by its stud |

This changes the meaning of `F-TH-03`, so the owners of the tile and shell tooling must agree. It does not touch the safety interlocks.

## 4. Heat post: a concept

**Marked as a concept.** No document designs this part. [radial-stack.md](radial-stack.md) needs 4.3 K/W or better from the light board to the shell.

![Heat post concept](mechanical-heat-post.svg)

The post belongs to the tile and is also the stud of §3. A sprung cap slides on it and presses a thin pad against the closed outer bowl. An aluminium insert carries heat through the carbon. **The mu-metal is not cut:** heat crosses 0.2 mm of it easily, and 35 holes would each need a collar that cannot fit.

| Step (12 mm post) | K/W |
|---|---|
| Light board insulation | 0.21 |
| Joint to the post | 0.10 |
| Aluminium post, 22 mm | 1.16 |
| Sliding cap, greased | 0.29 |
| Pad, 0.5 mm | 0.50 |
| Shield fabric (L3), 0.1 mm | 0.50 |
| Mu-metal (L2), uncut | 0.05 |
| Filler in place of the PETG | 0.50 |
| Insert through the carbon (L1) | 0.07 |
| Bond to the spreader | 0.50 |
| **Total** | **3.9, against 4.3** |

| Alternative | K/W | Verdict |
|---|---|---|
| 8 mm post with sliding cap | 5.5 | Misses |
| 12 mm post, 4 mm soft pad to absorb the closing error | 7.1 | Misses |
| 12 mm post, 1 mm pad | 4.1 | Meets it only if the bowls close within about ±0.3 mm |

What it costs, and what is unproven:

- **Force.** 35 caps at 3 N push the bowls apart with 105 N, about 26 N a latch. The latches have no design load yet.
- **Mass.** About 308 g of aluminium and 40 g for caps and pads.
- **Shell.** Inserts replace 70 cm² of carbon. Each needs a glass sleeve against corrosion, and a strength check.
- **Shielding.** Removing PETG at 35 spots and adding inserts needs EMC's review before `EMF-1`. Metal inserts near the cancellation coils carry eddy currents.
- **Grease** is within reach when the bowls are open. A dry sleeve would add heat resistance.
- **Margin** is 9 %. Three of the 0.5 K/W steps are guesses about thin layers; test one post before tooling.
- **16 mm tiles** make the post 2 mm longer: +0.1 K/W.
- **The hot spot:** the spreader must carry the heat sideways from a 16 mm landing. The radial stack found about 0.9 °C more per watt for an 8 mm landing; a 16 mm one adds less, and is not yet calculated. **The 3.9 leaves it out.**

If no post is built, [radial-stack.md](radial-stack.md) §7 gives what each tile can do without one.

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

The edge over the ear is 30 mm above the ear canal in the shell. The shell is taller than most heads, so it sinks until the crown touches, and the edge drops with it.

| Edge height over the ear, in the shell | People whose ears clear | Tiles lost |
|---|---|---|
| 30 (now) | 5 % | None |
| 35 | 14 % | None |
| 40 | 31 % | 16, 17 |
| 45 | 58 % | 16, 17 |
| 50 | 81 % | 16, 17 |
| **57** | **97 %** | **16, 17** |

**Recommend** a notch to 57 mm, about 40 mm wide, on each side. Tiles 16 and 17 go, leaving 33. Boards 6 and 7 are touched: 17 is on board 6 and 16 on board 7, so each drops to four tiles. The next tiles (5, 6, 27 and 28) leave only 43 mm between them. An ear takes about 36 mm, and the helmet shifts a few millimetres from person to person, so the fit is tight. The other route is a crown spacer that lifts the helmet about 15 mm. It would undo the tile closeness that chose this size.

The notch also opens the shield and the seal line at the side. EMC must review it.

### Ear cups

A cup that surrounds an ear needs to reach about 47 mm above the ear canal. On the median person the edge is 16 mm above the canal, so the two overlap by 34 mm with a 3 mm gap. The shell's outside is 114 mm from the midline there, so a cup cannot sit outside it and still touch the head.

With the notch at 57 mm, the edge sits about 43 mm above the canal on the median person and 32 mm on the lowest 5 %. **Recommend an on-ear cup no more than 28 mm from its middle to its top.** Check it against the ear clip, which uses the same ear.

### Goggles

- The lens tucks under the front of the shell, which reaches 42 mm past it. Arms cannot come straight down from the outside.
- **Recommend** arms that leave the shell's edge at the temples, in front of the ear, and a lens with no top frame. Keep the lens top at or below 20 mm above the eye.
- The arms compete with the temple mount for the vibration unit. Neither has a position (`OI-BENCH-12` covers the seat sensor).
- The 25° upward view is worth a user trial. No document sets a limit.

## 6. Mass

The helmet alone is 2,330 g (1,830 to 3,350) from [radial-stack.md](radial-stack.md). **No document sets a limit.**

| Part | Grams | Share |
|---|---|---|
| Inner bowl | 505 | 22 % |
| Carbon shell (L1) | 468 | 20 % |
| 35 tiles | 465 | 20 % |
| Mu-metal and PETG (L2) | 250 | 11 % |
| Clamp plates, levers, plungers | 203 | 9 % |
| Latches, rim, coils, fluxgates | 200 | 9 % |
| Controller boards, tails, contacts, node | 153 | 7 % |
| Spreader and bonds | 77 | 3 % |
| Shield fabric (L3) | 9 | under 1 % |

Three parts make up 62 %: inner bowl, carbon shell and tiles.

### Parts not in that figure

All assumed, because none is designed.

| Part | Grams |
|---|---|
| Heat posts with caps, aluminium, 12 mm | 350 |
| Hub with housing | 300 |
| Fit parts | 180 |
| Two ear cups and arms | 180 |
| Goggles and arms | 130 |
| EEG net and cable | 60 |
| EEG board, node extras, cables | 60 |
| **Worn total** | **about 3,590** |

The balance point is about 20 mm behind the ear canals and 80 mm above them. The rear hub offsets the goggles.

### Reductions

| # | Change | Saves, g | Cost in heat, stiffness or shielding |
|---|---|---|---|
| M1 | Carbon shell as a sandwich: two 0.75 mm skins on 1 mm foam, solid at posts and latches | 153 | Bending stiffness 94 % of solid. Carbon for radio shielding falls from 2.5 to 1.5 mm. The shell spreads and passes less heat |
| M2 | Or: solid shell at 2.0 mm | 94 | Bending stiffness 51 %. Less radio shielding |
| M3 | Inner bowl in PC/ABS, not glass-filled PBT | 116 | Much less stiff, and creeps more under the clamps |
| M4 | Windows in 30 % of the floor behind each tile | 50 | Each is a leak path, against IPX4 at the socket |
| M5 | Clamp plates as ribs and arms | 41 | More bend at 42 to 70 N, to be kept inside the spring travel |
| M6 | Tile wall 1.2 mm and back 1.5 mm | 49 | Weaker drop strength and removal groove; heat slightly better |
| M7 | Face between tiles 1.0 mm, not 1.5 | 20 | Easier to dent |
| | **All except M2** | **429** | Helmet 1,901 g; worn about **3,160 g** |

- **M3 and M4 together** weaken the same part, so expect less than their sum in practice.
- **Do not cut** the mu-metal (206 g of L2) or drop the cancellation coils (about 80 g assumed) for mass. Both are shielding decisions. The 2.5 mm shell figure has its own reason in the radial stack, so M1 and M2 need EMC's agreement.
- **Avoid adding:** 8 mm copper posts would weigh 318 g more than aluminium ones. 16 mm tiles add about 62 g.
- **The largest single step is the hub.** Off the head, it would take up to 300 g away. **Corrected 2026-12-26:** an earlier version said the 20 mm tether limit prevents this. That limit is for the loops that hold port covers, so that a cover cannot reach the fan. It does not limit a hub cable ([weight-report.md](../checks/weight/weight-report.md) §2). No document fixes the hub's place (`OI-HTOOL-01`). A split needs Safety's review ([safety-circuits.md](safety-circuits.md) §12) and the principal's decision.
- **The ear notch** saves about 60 g with two tiles, sockets and shell.
- **Fewer or smaller tiles** changes coverage, not only mass.

### Is it too heavy?

I cannot cite published guidance. The US Army page on head-supported mass and two research papers could not be opened: this session's network settings block `ph.health.mil`, `secwww.jhuapl.edu` and `www.mdpi.com`. A limit should come from an opened source, session length and posture. Sessions seated with a headrest are far easier than walking. Until then, treat 3 kg or more as a problem, on judgement alone.

## 7. What needs the principal

| Question | Recommendation |
|---|---|
| Cut an ear notch and drop to 33 tiles? | Yes; ears do not fit without it. Rerun coverage first |
| Set a head-mass limit, and is a headrest part of normal use? | Set both before detailed design |
| Clamp pulls the tile instead of pushing it? | Yes, once the tooling owners agree |
| Build one heat post for test? | Yes, before any bowl tooling |
| Ear cups become on-ear? | Yes, or audio leaves the shell |
| 16 mm sockets, 1 mm move, `OI-SINK-10` | Still open. None of the clearances above changes, since the inner face does not move with socket depth; the 1 mm move gives the ear 1 mm |

## 8. Assumed values, for the register

None has an opened source.

| Value | Assumed |
|---|---|
| Top of the ear above the canal | 30 mm, already in the fit study |
| Ear width front to back; how far it stands out | −28 to +8 mm; 20 mm |
| Eye below and behind the bridge of the nose | 5 mm; 8 mm |
| Lens in front of the eye; lens half-height; frame above | 18, 25 and 10 mm |
| Ear cup half-height, depth, gap to the shell | 47, 35 and 3 mm |
| Post, cap and insert sizes | 12, 14.5 and 16 mm |
| Post joint, bond, fabric and filler heat figures | As in §4 |
| Cap spring | 3 N |
| Rear boss contact force | 1 N each |
| Board placement on the bowl | ±0.2 mm |
| Hub housing | 115 × 75 × 30 mm |
| Masses of undesigned parts | As in §6 |
| Foam core for M1 | 0.1 g/cm³, with 12 % of the shell kept solid |
| Ear notch saving; coil mass | 60 g; 80 g |

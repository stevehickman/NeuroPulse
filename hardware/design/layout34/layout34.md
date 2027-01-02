# Socket map and standard fit for the 34-socket helmet

**Status:** Working draft, 2026-12-26. Not a controlled document, and not in use by any app, compiler or firmware.

**Basis:** The one-shell large helmet with the ear notch, 34 sockets and 20 standard tiles, in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8. Positions are from [weight.json](../checks/weight/weight.json).

**Files:** [layout34.ts](layout34.ts) makes [layout34.json](layout34.json), the draft map [np_socket_map_layout34.draft.json](np_socket_map_layout34.draft.json) and [layout34-map.svg](layout34-map.svg). `bun hardware/design/layout34/layout34.ts --check` reproduces all three in about 35 s.

**Superseded in part, 2026-12-26.** Which protocols the heat allows is in [tile.md](../tile/tile.md) §5. The board grouping in use is that of [structure.md](../structure/structure.md) and [board-envelopes.md](../interfaces/board-envelopes.md): 3, 3, 5, 5, 6, 6 and 6 sockets, with one or two amplifier areas a board, which meets the 50 mm rule at 48 mm. §6 here is history. Socket numbers, zones and the standard fit are live.

**Everything here is calculated on modelled adults. Nothing has been measured.** "Has its tiles" means only that every socket a protocol names holds a tile. Power, heat, dose and signature checks are separate, and [energy.md](../checks/two-size/energy.md) finds that they refuse 22 of the 23 light protocols today.

![The 34 sockets by number, zone, board and standard fit](layout34-map.svg)

## 1. Results

- **The 34 positions are confirmed**, with one correction: six sockets beside the ear notch come within 2.4 mm of its sloping edge, not 5 mm.
- **The standard 20 should fill sockets 1 to 15, 18, 19, 26, 27 and 28.** That is all of the front, both sides, the crown and one back midline socket.
- **At 20, ten of the 22 light protocols with fixed zones have their tiles.** One more (Deep Sleep) can if the owner moves 14 tiles. Eleven are refused, and so are all four composites.
- **Seven extra tiles bring back five of those; ten bring back two more; 14 bring back the rest.**
- **At 34, all 22 have a tile in every socket.** Two of them also need 1064 nm tiles, and one needs an 850 nm channel that no tile has.
- **Fit standard T1-A tiles only.** No T1 configuration should include a 1064 nm smart tile yet.
- **Seven boards with one amplifier area each cannot meet the 50 mm rule.** The best grouping still reaches 56 mm. **Solved since:** two areas on five of the boards bring it to 48 mm.
- **Pads and light collide.** Four protocols and one composite use both, and the pads cover 5 to 13 of the tiles they need.

## 2. The map

### Check of the positions

This check uses its own geometry code, not the packing program's.

| Check | Result |
|---|---|
| Sockets | 34: 15 mirror pairs and 4 on the midline (3, 10, 15, 28) |
| Smallest gap between two tile bodies | 1.0 mm (25 and 28), as designed |
| Centres on the inner face of the shell, facing square to it | Yes, within 0.05 |
| Tile rim to shell edge, straight up | 5.0 mm or more, as designed |
| Tile rim to the nearest point of the edge | **2.4 mm at sockets 8, 9, 26, 27, 33 and 34** |
| Tiles inside the front and back fit strips | None |
| Scalp under a tile | 72 % small, 70 % median, 66.7 % large head |

The packing measured the edge distance straight up. Beside a sloping notch the shortest distance is sideways, and is less. The frame needs a decision there: a narrower rim, or a slightly steeper notch.

### Numbering

Sockets are numbered front to back, by how far each lies along the line from the bridge of the nose to the bump at the back of the skull on the median head. A mirror pair is one step, and the left socket comes first. These numbers do **not** match those of `hardware/np_socket_map_v1.json`.

### Zones

The names are the 15 in [00-zones.npps](../../../protocols/predefined/00-zones.npps). The borders are that file's own, applied to each tile's centre: frontal up to 50 % of the front-to-back line, parietal to 80 %, occipital beyond. Temporal is the outermost tile from 35 to 78 %. Each socket has one lobe.

| Zone | Sockets | Count |
|---|---|---|
| Frontal | 1 to 14 | 14 |
| Frontal Left | 1, 3, 4, 6, 8, 10, 11, 13 | 8 |
| Frontal Right | 2, 3, 5, 7, 9, 10, 12, 14 | 8 |
| Frontal Left (excl. midline) | 1, 4, 6, 8, 11, 13 | 6 |
| Frontal Right (excl. midline) | 2, 5, 7, 9, 12, 14 | 6 |
| Temporal Left | 18, 26 | 2 |
| Temporal Right | 19, 27 | 2 |
| Parietal Left | 15, 16, 20, 22, 24 | 5 |
| Parietal Right | 15, 17, 21, 23, 25 | 5 |
| Occipital Left | 28, 29, 31, 33 | 4 |
| Occipital Right | 28, 30, 32, 34 | 4 |
| Posterior | 15, 16, 17, 20 to 25, 28 to 34 | 16 |
| Motor / SMA | 10 to 14 | 5 |
| Vault (excl. Occipital) | 1 to 27 | 27 |
| All | 1 to 34 | 34 |

### How sure the zones are

Each lobe was tested four ways: by the old zone borders carried to the new tiles, by the nearest site of the 10-20 system (the standard scalp positions), and on a small and a large head.

- **26 sockets agree on all four.**
- **15 and 28 sit on a border.** Socket 15 is at the crown, on the frontal-parietal line. Socket 28 is on the parietal-occipital line.
- **33 and 34 are occipital in three of four.** The site method reads them as temporal.
- **The four temporal sockets are the weakest.** For 18, 19, 26 and 27 only one test in four agrees; the others read mostly parietal. The ear notch removed the tiles that sat lower. The true temporal sites T7 and T8 have no tile over them.
- **Motor / SMA** takes tiles with 40 % or more of their scalp in today's motor zone, plus midline socket 10 (38 %), because the zone asks for a midline site. The 40 % and the temporal width are choices, not measurements.

Two limits apply to every zone:

- **Heads vary.** Published scalp-to-brain studies report typical spreads of about 5 to 8 mm between people: [Okamoto 2004](https://neurosynth.org/studies/14741647/) and [Koessler 2009](https://pmc.ncbi.nlm.nih.gov/articles/PMC4071772). I read both as search extracts, not in full.
- **Light spreads.** [NP-OPT-PSF-001](../../../docs/np_opt_psf_001.md) puts the finest spot at the brain surface at about 26 mm, two thirds of a tile. A midline tile lights both sides equally. A zone names tiles, not a brain region with a sharp edge.

## 3. Protocols

### The nine-file claim

**Correct as worded, but it understates the problem.** Nine files name a whole-head zone: four use All (Alpha Calm, Vascular Baseline, Focus Prime, Full T1 Immersive) and five use Vault (Gamma Focus, both 40 Hz Alzheimer's files, Alzheimer's 1064 nm, TBI). Two more, Flow State and Gamma + Theta Coupled, name Frontal and Posterior together, which is 30 sockets. **So eleven files need more than 20 tiles**, and so do all four composites.

The project's rule is that a protocol runs with every named socket filled, or not at all (`REQ-FWHUB-32`). `REQ-NPPS-19` still describes offering partial cover; that conflict is already open as `OI-HWFIT-01`. This page follows the stricter rule.

### Protocols that have their tiles at 20

| Protocol | Zone | Sockets | Other tile limit |
|---|---|---|---|
| Memory Boost (04) | Frontal Right (excl. midline) | 6 | Needs 1064 nm tiles |
| Anxiety Relief (05) | Frontal | 14 | |
| ADHD Focus (08) | Frontal | 14 | Pads cover five of its tiles (§7) |
| Mild cognitive impairment (clinical-02) | Frontal Left and Right | 14 | |
| Depression, Cassano (clinical-04) | Frontal Left and Right | 14 | |
| Depression, Schiffer (clinical-04) | Frontal Left, then Right | 14 | |
| Anxiety, Maiello (clinical-05) | Frontal Left and Right | 14 | |
| Anxiety, Wang (clinical-05) | Frontal Left (excl. midline) | 6 | |
| Autism (clinical-07) | Temporal Left and Right | 4 | Needs an 850 nm channel that no tile has |
| Parkinson's (clinical-08) | Motor / SMA | 5 | |

Stroke (clinical-09) is the 23rd light protocol. The clinician picks its sites, so its answer depends on that choice.

### Protocols refused at the standard 20

"Extra, none moved" keeps the standard 20 where they are. "Extra, tiles moved" is the fewest that could ever work, with the owner refitting tiles.

| Protocol | Sockets needed | Extra, none moved | Extra, tiles moved |
|---|---|---|---|
| Deep Sleep (03) | 16 | 14 | **0** (move 14 tiles) |
| Gamma Focus (01) | 27 | 8 | 7 |
| Alzheimer's, Chun (clinical-01) | 27 | 8 | 7 |
| Alzheimer's 40 Hz, Woźniak-Mitał (clinical-01) | 27 | 8 | 7 |
| Alzheimer's 1064 nm (clinical-03) | 27, all 1064 nm | 8, and 1064 nm tiles throughout | 7, and 1064 nm tiles throughout |
| TBI (clinical-06) | 27 | 8 | 7 |
| Flow State (06) | 30 | 14 | 10 |
| Gamma + Theta Coupled (14) | 30 | 14 | 10 |
| Alpha Calm (02) | 34 | 14 | 14 |
| Vascular Baseline (07) | 34 | 14 | 14 |
| Focus Prime (13) | 34 | 14 | 14 |
| Full T1 Immersive (15) | 34 | 14 | 14 |
| All four composites | 34 | 14 | 14 |

**Two practical steps follow:**

- **Eight extra tiles** in 16, 17 and 20 to 25 make 28 tiles, and give the five Vault protocols their tiles with nothing moved.
- **Fourteen extra** fill the helmet and give all of them their tiles.

Nothing between those two steps helps unless the owner moves tiles.

## 4. The standard 20

**Fill 1 to 15, 18, 19, 26, 27 and 28. Leave 16, 17, 20 to 25 and 29 to 34 blank.**

All 39,468 left-right even ways to fill 20 sockets were tried. They were ranked by protocols that have their tiles without a move, then by midline sockets filled, then by how many tiles can be lit with no two side by side. One fit came first alone.

| Fit | Have their tiles | After moving tiles | Refused files | Midline filled | Can be lit apart |
|---|---|---|---|---|---|
| **Recommended: front, sides, crown, back midline** | **10** | 1 | 15 | 4 of 4 | 10 |
| Back: posterior and sides | 2 | 9 | 15 | 2 of 4 | 8 |
| Even: spread over the whole head | 1 | 10 | 15 | 2 of 4 | 10 |

Refused files are the same 11 protocols and 4 composites in each row, because each needs more than 20 tiles wherever they sit.

- **Heat:** ten tiles can be lit with no two side by side: 3, 4, 5, 13, 14, 18, 19, 26, 27 and 28. This is a layout property, not a heat limit. By heat, any six tiles may be lit at full design power in a 25 °C room and any two at 30 °C, with the 2.5 °C margin. Six keeps that margin by only 0.3 °C ([thermal.md](../checks/thermal/thermal.md) §5). Also, a Frontal protocol still names neighbouring tiles.
- **Eighteen of the 20 do the work.** Sockets 15 and 28 serve no protocol alone. They complete the midline and save two moves for Deep Sleep.
- **It tolerates the doubtful borders.** If 15 is later called frontal, Frontal still has its tiles. If the temporal four are called parietal, only Autism changes.
- **The cost is an uneven helmet.** Most of the back is blank, so weight and light sit forward.

**Sensitivity:** 18 tiles (without 15 and 28) run the same ten protocols. So do 24, because the next step is 27.

## 5. Tile mix

No document sets the mix of T1-A (660 and 808 nm) and T1-C (adds 1064 nm).

- **Only two protocols use 1064 nm:** Memory Boost on 6 sockets and Alzheimer's 1064 nm on 27.
- **Neither could run on T1-C today.** They ask for 250 and 100 mW/cm². The design target for T1-C is 28 (`OI-HEXTILE-21`). Both also run continuously, which the duty limit refuses (`OI-HEXTILE-31`).
- **T1-C would take protocols away.** It has fewer 660 and 808 nm emitters, so it reaches 269 mW/cm² against 403 on T1-A. Eleven built-in protocols ask for more than 269.

| T1 configuration | T1-A | T1-C |
|---|---|---|
| Core — EEG only | 0 | 0 |
| Home Lite | 20 | 0 |
| Home Standard | 20 | 0 |
| Home Premium | 20 | 0 |

If the 1064 nm channel is redesigned to reach its dose, the natural accessory set is **six T1-C** for sockets 2, 5, 7, 9, 12 and 14. While they are fitted, the eleven brighter protocols that use those sockets would be refused, so the owner would swap them. The app and signing tools must also learn the lower ceiling: today they assume 403 for every tile.

## 6. Controller boards

`SH2-DRC-03` allows 50 mm at most from a board's controller to its farthest socket. Three readings are given, because the rule does not say which point on the socket counts. All are straight lines on the board laid flat, so real tracks are longer.

| Board | Sockets | Best spot to farthest socket centre | Main parts area to farthest contact | Small analogue area to farthest contact |
|---|---|---|---|---|
| A | 1, 2, 3, 6, 7, 10 | 52 mm | 56 mm | 51 mm |
| B | 4, 8, 11, 13, 16, 18 | 50 mm | 56 mm | 52 mm |
| C | 5, 9, 12, 14, 17, 19 | 50 mm | 56 mm | 52 mm |
| D | 15, 20, 21, 24, 25 | 51 mm | 55 mm | 53 mm |
| E | 22, 26, 29, 33 | 45 mm | 44 mm | 44 mm |
| F | 23, 27, 30, 34 | 45 mm | 44 mm | 44 mm |
| G | 28, 31, 32 | 31 mm | 46 mm | 37 mm |

- **This is much better than the 72 to 106 mm of the old layout, but four boards still miss.** The grouping already in `weight.json` has the same worst reach, with five boards over.
- **Regrouping alone will not fix it.** Seven boards bottom out at 56 mm even if left and right may differ. Left-right even groupings of up to ten boards bottom out at 57 mm in the search, which held groups to seven sockets and a 56 mm radius.
- **What would fix it:** keep only the sensitive analogue parts near the sockets. In a 14 × 10 mm area they come within 51 mm on seven boards, and within 47 mm on nine.
- **Heat:** the 14 frontal tiles fall on three boards, as 6, 4 and 4. Six on one board is the limit [radial-stack.md](../interfaces/radial-stack.md) gives for a warm room, so board A has no margin.

The rule is not relaxed here. The electrical and EMC owner should choose between smaller analogue areas and more boards.

## 7. Electrodes and stimulation pads

### The nine EEG sites

| Site | Nearest tile | Position on the median head |
|---|---|---|
| Fp1, Fp2 | 1, 2 | 10 mm outside the tile |
| F3, F4 | 4, 5 | 1 mm outside: in the gap |
| C3, C4 | 16, 17 | **6 mm inside the tile** |
| P3, P4 | 22, 23 | On the edge |
| Oz | 31 | 4 mm outside |

The C3 and C4 electrodes sit under tiles 16 and 17, which are blank in the standard 20. The electrode net must pass between the light face and the scalp there when all 34 are fitted.

### Tiles each pad covers

Pads are 25 cm² and lie between scalp and tile. No document gives their outline, so a round pad 56 mm across is assumed. The figure is the share of that tile's scalp covered, at worst over three head sizes.

| Pad site | Tiles covered |
|---|---|
| Fp1 | 1 (51 %) |
| Fp2 | 2 (51 %) |
| F3 | 4 (77 %), 6 (73 %), 1 (36 %), 11 (16 %) |
| F4 | 5 (79 %), 7 (74 %), 2 (33 %), 12 (17 %) |
| F7 | 8 (33 %), 4 (32 %) |
| C3 | 16 (86 %), 11 (52 %), 18 (40 %), 13 (17 %), 22 (4 %) |
| C4 | 17 (87 %), 12 (51 %), 19 (40 %), 14 (17 %), 23 (5 %) |
| Cz | 15 (100 %), 13 and 14 (15 % each), 20 and 21 (7 % each) |
| P3 | 22 (80 %), 24 (56 %), 29 (52 %), 26 (11 %), 20 (7 %) |
| T3 | 8 (30 %), 18 (28 %) |
| T4 | 9 (30 %), 19 (29 %) |

TP3, named by clinical-34, is not a site the project allows (`OI-NPPS-TES-02`), so it is left out.

### Protocols that use pads and light together

| Protocol | Pads | Tiles it needs that a pad covers |
|---|---|---|
| ADHD Focus (08) | F3, Fp2 | 1, 2, 4, 6, 11 |
| Focus Prime (13) | F3, F4 | 1, 2, 4, 5, 6, 7, 11, 12 |
| Gamma + Theta Coupled (14) | F3, F4 | 1, 2, 4, 5, 6, 7, 11, 12 |
| Full T1 Immersive (15) | F3, F4, Fp1, P3 | 1, 2, 4, 5, 6, 7, 11, 12, 20, 22, 24, 26, 29 |
| Calm to Focus (composite) | F3, F4 | 1, 2, 4, 5, 6, 7, 11, 12 |

**An opaque pad stops the light and may trap heat, and nothing detects it:** the socket still reports a tile. Only ADHD Focus has its tiles at 20, so it is the first case to settle. Pads have no specification (`OI-MMSOCK-11`, `OI-ART-11`). The options are clear pads of proven light transmission, smaller pads that fit the gaps (the charge ceiling per area still applies and must not be raised), or protocols re-authored with light and pads apart. Until one is chosen, these protocols should not be shown as deliverable.

## 8. Assumed values

| Value | Used for | Why this value |
|---|---|---|
| Three modelled heads (15th, 50th, 85th percentile) | Coverage, zones, pads | Same as the earlier checks |
| Temporal: within 22 % of the ear-to-ear line | Four temporal sockets | Picks the outermost tile of each row; no measurement |
| Motor: 40 % of the tile's scalp | Motor / SMA | Same as the two-size study |
| Round pad, 25 cm² | §7 | Area from `hw-v1.json`; outline not set anywhere |
| Main parts area 30 × 18 mm | §6 | The smallest in [board-envelopes.md](../interfaces/board-envelopes.md). Five-tile boards there use 32 × 20 mm, so A to D may reach slightly farther |
| Analogue area 14 × 10 mm | §6 | A guess at the photodiode amplifiers alone; no layout behind it |

## 9. Questions for the principal

1. **Do you accept sockets 1 to 15, 18, 19, 26, 27 and 28 as the standard 20?** It serves the most built-in protocols, but leaves most of the back of the head blank. I recommend yes.
2. **Should the shop offer an eight-tile add-on as well as the full 14?** Eight gives five more protocols their tiles with nothing moved. I recommend offering both.
3. **What should the app do with the built-in protocols a 20-tile owner cannot run?** Gamma Focus, Alpha Calm and Flow State are among them. I recommend showing them greyed, with the number of extra tiles needed, and saying so before purchase.
4. **Should ADHD Focus be held back until its pads are designed?** Its pads cover five of its 14 tiles. I recommend yes.

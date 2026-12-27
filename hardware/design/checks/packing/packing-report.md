# How many tiles really fit? (G2)

**About 42 tiles of 40 mm fit, not 80, and about 36 once ordinary clearances are allowed.** That holds for the present shell and for every shell near its size. Holding 80 takes a shell about 35 % larger in every direction, which would sit 32 mm off the head on average. Smaller tiles raise the count but not the scalp covered.

| At 40 mm | Upper bound by area | **Best found** | With ordinary allowances | Straight rows | Lost against 80 tiles (tile area) |
|---|---:|---:|---:|---:|---:|
| Present shell | 54 | **43** | 36 | 35 | 46 % |
| Longer, narrower shell | 54 | **42** | 36 | 35 | 48 % |
| Head-shaped, large | 52 | **41** | 35 | 35 | 49 % |
| Head-shaped, small | 44 | **35** | 30 | 30 | 56 % |
| Present shape, 35 % larger | 99 | **80** | not run | 64 | 0 % |

**My recommendation, for the principal to decide:** keep 40 mm tiles and one shell, 4 % longer and 6 % narrower, and plan on about 36 sockets, with 42 as the ceiling. Read EEG with something other than the tiles.
**Its main cost** is about half the tile area that the documents assume: 582 cm² at best against 1,109. That may break the active-area floor in `NP-HEX-ZM-001` §3.4 (§11), and it reopens the socket map, the zones and the controller layout.

2026-12-25. Program plan session G2, T1 scope. **Provisional:** a calculation on one scan, with nothing built. Numbers come from [packing.json](packing.json), written by [packing.ts](packing.ts).

## 1. What this means

- **The 80 was never possible.** Eighty tiles need 1,109 cm² and the inner face has 759 cm². In `np_socket_map_v1.json` the closest centres are 19.3 mm apart. The older estimate in `NP-HEX-ZM-001` §3.1 (30 tiles at 40 mm, 42 at 34 mm) was nearer the truth.
- **About a fifth of the scalp under the helmet is always left between tiles**, whatever the tile size or shell. No whole region goes dark.
- **Tiles cannot carry the EEG for all heads.** A layout built round the electrode sites of a median head reaches 7 of 9 sites on that head, and only 2 to 4 on a small or a large one.
- **A free layout is no better than a mirror-symmetric one** (within one or two tiles). Straight rows cost 5 to 8 tiles at 40 mm on these four shells.

## 2. Rules used

The frame is that of [surface.ts](../../cad/skeleton/surface.ts): +x forward, +y right, +z down.

| Rule | Value used | Source | Stated or assumed |
|---|---|---|---|
| Tile shape | Rigid regular hexagon, 40 mm across flats, 46.19 mm across corners, 13.86 cm² | `NP-HEX-ZM-001` §3.1; `NP-HW-HEXTILE-001` | Stated |
| Sizes tried | 34, 36, 38, 40 mm (34 to 46 mm workable, 38 to 42 mm preferred) | `NP-HEX-ZM-001` §3.1 | Stated |
| Centre spacing | At least one tile width, measured **along the scalp face** | `PACK-1` (`NP-EMC-CAV-001` §8.8, `NP-HELMET-GEOM-001` §2 and §3) | The 40 mm is stated. **The plane is an interpretation**: the documents say "on the surface" and name no plane |
| Tile body | Straight prism, square to the shell, from 4.12 mm on the scalp side of the seating point (3.12 mm dome on an 87 mm radius plus the 1.0 mm rim) to 17 mm behind it (at 40 mm width) | Dome radius: `CURV-1`; rim: `NP-HW-HEXTILE-001`; depth: [B-tile-socket.md](../../review/B-tile-socket.md) §4 | Depth is the worst case of a range |
| Space between bodies | 0 mm | No document gives one | **Assumed**, and favourable. §7 shows what 0.5 to 2 mm costs |
| Shell edge | The whole tile rim lies inside the edge of the inner face | No document gives an edge margin | **Assumed** at 0 mm, and favourable. §7 shows 5 and 10 mm |
| Ears | Already cut out of the scanned edge. On the head-shaped shells, the edge is the top of the ear | G1 and G3 | The head-shaped edge is **assumed** |
| Forehead bridge, rear cradle and dial | Not kept out in the main results | CLAUDE.md §4.4 names them; no document gives a size | §7 tries an **assumed** strip 60 mm wide and 20 mm high at front and back |
| Mirror symmetry | Tiles left and right are mirror images; tiles on the midline are their own image | `SYM-1` (`NP-HEX-ZM-001` §5.4a) states it for the controller groups; I apply it to the tiles too | Partly **assumed** |
| Controller groups | One centre tile and up to 6 touching neighbours, which must sit in an unbroken arc | `CLUSTER-1`, `CONTIG-1` (`NP-HEX-ZM-001` §5.4a) | Stated |
| "Touching" | Centres within 1.25 tile widths | A free layout has no exact lattice | **Assumed** |
| Working area of a tile | 35 mm across flats, 10.61 cm² (2.5 mm rim) | `OI-HEXTILE-01`: the rim width has no derivation | **Assumed** in the source |
| Electrode pod | 5.7 mm radius, wholly inside the working area | Smallest candidate in `NP-HW-EEGNET-001` §1.4 | Candidate, not chosen |

The assumed values are study inputs, listed together as `UC-463` in `docs/status/unjustified-choices.md`. One taken into a controlled document needs its own row (CLAUDE.md §19).

**Shells packed**

| Name here | What it is | Inner face |
|---|---|---:|
| Present | The scanned shell | 759 cm² |
| Longer, narrower | 4 % longer, 6 % narrower | 752 cm² |
| Head-shaped large | 99th percentile length, 97th breadth and height | 731 cm² |
| Head-shaped small | 60th percentile | 617 cm² |
| Holds 80 | The present shape, enlarged evenly until 80 tiles go in | 1,384 cm² |

These areas agree with G1 and G3 to within 1 %. "Small", "median" and "large" heads are the 5th, 50th and 85th percentiles of the pooled adult population in G3. I use the 85th because the 90th and 95th do not go into the present shell.

## 3. Is the packer any good?

The upper bound is the face area divided by the tile area. It ignores the edge, the curvature and the gaps, so no layout can reach it.

| Test | Known answer | Packer |
|---|---|---|
| Flat rectangle cut for 6 rows of 5, 1 mm spare | 30 | 30 |
| The same, 0.1 mm spare | 30 | **27** |
| Sphere on which the 20 hexagons of a football fit | at least 20; at most 24 are known by spacing alone | 22 |
| Sphere, spacing only, 63.43° | 12 (proven) | 12 |
| Sphere, spacing only, 43.69° | 24 (the densest known) | 24 |
| Collision test against brute-force points, 260 random tilted pairs | none missed | 0 missed |
| Controller grouping on the documented 80-tile lattice | 18 (`NP-HEX-ZM-001` §5.4a) | 18, proven least |

- **The packer is weak where the fit is perfect to a tenth of a millimetre** (27 of 30). The helmet is not such a case, but read every count as "this many go in, and one or two more may be possible".
- The longer searches added one or two tiles at most on the four shells near today's size. On the 35 % larger shell they added five, so I used the long search there for the 40 mm result.
- Every stored layout is audited after the search: bodies clear, spacing kept, 48 points of each rim inside the edge.

## 4. Tile counts

"Symmetric" and "free" are irregular layouts, with and without left-right mirroring. "Rows" is the documented style of straight, alternating rows. "Sites first" puts tiles on the electrode sites of a median head, then fills in.

| Shell | Tile (mm) | Bound by area | Rows | Symmetric | Free | Sites first |
|---|---:|---:|---:|---:|---:|---:|
| Present, 759 cm² | 34 | 75 | 48 | 60 | 60 | 58 |
| | 36 | 67 | 43 | 54 | 53 | 53 |
| | 38 | 60 | 39 | 48 | 47 | 47 |
| | **40** | 54 | 35 | **43** | 42 | 42 |
| Longer, narrower, 752 cm² | 34 | 75 | 48 | 59 | 60 | 60 |
| | 36 | 66 | 43 | 54 | 52 | 53 |
| | 38 | 60 | 39 | 47 | 47 | 46 |
| | **40** | 54 | 35 | **42** | 43 | 41 |
| Head-shaped large, 731 cm² | 34 | 73 | 48 | 57 | 56 | 56 |
| | 36 | 65 | 43 | 51 | 51 | 48 |
| | 38 | 58 | 39 | 46 | 45 | 44 |
| | **40** | 52 | 35 | **41** | 41 | 40 |
| Head-shaped small, 617 cm² | 34 | 61 | 41 | 49 | 48 | 46 |
| | 36 | 55 | 37 | 43 | 43 | 41 |
| | 38 | 49 | 32 | 38 | 38 | 37 |
| | **40** | 44 | 30 | **35** | 35 | 34 |
| Present, 35 % larger, 1,384 cm² | 34 | 138 | 87 | 103 | not run | not run |
| | 36 | 123 | 77 | 92 | not run | not run |
| | 38 | 110 | 71 | 82 | not run | not run |
| | **40** | 99 | 64 | **80** | not run | not run |

The symmetric search had the most effort, so a free layout that is one lower shows search noise, not a real limit. On the enlarged shell only the 40 mm layout had the long search; its other counts are probably a few low.

### The smallest shell that holds 80

Enlarging the present shape evenly: 1.31 gave 75 tiles, 1.32 gave 77, 1.33 and 1.34 gave 78, and **1.35 gave 80**. The search is good to one or two tiles, so read it as 33 to 36 % larger.

Everyone's head goes in, and nothing else works. The mean gap is 32 mm (11 mm in the present shell). No head passes any closer test in G3, and none has the eight T1 sites in reach. The face area within 12 mm of the scalp falls from 418 to 112 cm². More tiles, held that far away, would reach less scalp at close range.

## 5. Do the tiles collide?

**No, at any depth, in any stored layout.** The check uses each tile's real tilt and full body.

- The shell is hollow, so neighbouring tiles lean together on the scalp side. **They touch first at the rim nearest the head.** At the median tilt of 25° they are about 9 mm apart at the back.
- Centre spacing alone is not enough. Counting only the 40 mm between centres gives 48 tiles on the present shell, 48 on the longer one, 46 and 39 on the head-shaped ones. **The real bodies cost 4 to 6 of those.** The closest centres in the final 40 mm layouts are 40.6 to 41.2 mm apart along the face.
- Most neighbours tilt by 25° to one another, 1 in 20 by more than 33 to 40°, and the worst pair by 39 to 52°. Over 41 mm, 52° is a radius of about 45 mm, against the single 87 mm dome radius of `CURV-1`. How a tile seats there needs a check in CAD.
- Bevelling the rim, so that bodies meet at the seating plane, would win back about 2 tiles.

## 6. Coverage and gaps

Best symmetric layout for each shell. "Under a tile" is the share of the scalp facing the shell that has a tile straight outwards from it, at any distance. Gaps are places where a circle half a tile wide fits between tiles.

| Shell | Tile (mm) | Tiles | Face covered | Working area (cm²) | Under a tile: small / median head | Of that, within 12 mm: small / median | Gaps over half a tile | Largest gap (mm) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Present | 34 | 60 | 80 % | 437 | 80 / 81 % | 38 / 52 % | 8 | 22 |
| | 36 | 54 | 81 % | 449 | 82 / 82 % | 41 / 53 % | 6 | 26 |
| | 38 | 48 | 80 % | 453 | 83 / 82 % | 41 / 54 % | 5 | 25 |
| | **40** | 43 | 80 % | 456 | 82 / 82 % | 39 / 53 % | 2 | 21 |
| Longer, narrower | 34 | 59 | 80 % | 430 | 82 / 81 % | 44 / 63 % | 2 | 20 |
| | 36 | 54 | 82 % | 449 | 84 / 83 % | 45 / 65 % | 6 | 25 |
| | 38 | 47 | 79 % | 443 | 81 / 81 % | 45 / 64 % | 4 | 21 |
| | **40** | 42 | 79 % | 446 | 81 / 79 % | 46 / 61 % | 4 | 24 |
| Head-shaped large | 34 | 57 | 79 % | 415 | – / 81 % | – / 74 % | 2 | 20 |
| | 36 | 51 | 79 % | 424 | – / 82 % | – / 73 % | 0 | 17 |
| | 38 | 46 | 80 % | 434 | – / 81 % | – / 73 % | 4 | 25 |
| | **40** | 41 | 79 % | 435 | – / 82 % | – / 73 % | 3 | 21 |
| Head-shaped small | 34 | 49 | 81 % | 357 | 82 / 81 % | 69 / 81 % | 2 | 25 |
| | 36 | 43 | 79 % | 358 | 81 / 78 % | 68 / 78 % | 1 | 22 |
| | 38 | 38 | 78 % | 358 | 81 / 78 % | 68 / 78 % | 2 | 26 |
| | **40** | 35 | 80 % | 371 | 82 / 80 % | 68 / 80 % | 4 | 21 |
| Present, 35 % larger | 34 | 103 | 75 % | 750 | 78 / 77 % | 0 / 14 % | 2 | 20 |
| | 36 | 92 | 75 % | 766 | 74 / 74 % | 0 / 12 % | 2 | 22 |
| | 38 | 82 | 75 % | 773 | 75 / 75 % | 0 / 13 % | 2 | 20 |
| | **40** | 80 | 81 % | 849 | 82 / 82 % | 0 / 16 % | 1 | 21 |

The last two scalp columns are both shares of the whole facing scalp. A dash means I did not pair that head with that shell.

- **Smaller tiles do not cover more.** Going from 40 to 34 mm adds 14 to 17 tiles on these four shells and loses 14 to 20 cm² of working area, because each tile keeps its 2.5 mm rim.
- **Shell shape matters more than tile size** for closeness: 53 % of a median scalp is within 12 mm of a tile in the present shell, 61 % in the longer one and 80 % in the small head-shaped one.
- With straight rows at 40 mm, face covered falls to about 65 to 68 %, with 8 to 17 gaps on these four shells.
- Tiles in the scan's unreliable patch, whose positions are **uncertain**: 7 of 43 on the present shell and 5 of 42 on the longer one. They are dashed in the drawings and flagged in the map. The head-shaped shells do not use the scan.

## 7. How far the count depends on my assumptions

Short searches at 40 mm, so the base is one lower than in §4. Compare differences, not totals.

| Change | Present | Longer, narrower |
|---|---:|---:|
| Base case | 42 | 41 |
| Rims bevelled | 44 | 43 |
| 0.5 mm or 1 mm of air between tiles | 40 | 40 |
| 2 mm between tiles (a thin wall between sockets) | 39 | 39 |
| Whole tile 5 mm inside the edge | 39 | 39 |
| 10 mm inside the edge | 37 | 37 |
| Edge really 5 mm lower than traced | 44 | 44 |
| Assumed strips for forehead bridge and rear cradle | 41 | 40 |
| **1 mm of air, 5 mm at the edge, and the strips together** | **36** | **36** |
| Face 6 % smaller or larger than measured | 39 or 44 | not run |

**The 36 is the figure to plan with**, because a real helmet needs some of each. It is a count only: I stored no layout for it.

## 8. Zones and protocols

I divided the scalp among the old sockets by the documented meaning of their rows and offsets. Each new tile takes the zones of the nearest old socket. The table gives new tiles, and the share of that zone's scalp that lies under some tile, for the symmetric 40 mm layouts on a median head.

| Zone | Old sockets | Present | Longer, narrower | Head-shaped large | Head-shaped small |
|---|---:|---:|---:|---:|---:|
| All | 80 | 43 · 81 % | 42 · 80 % | 41 · 82 % | 35 · 80 % |
| Frontal | 37 | 20 · 80 % | 18 · 79 % | 19 · 80 % | 15 · 77 % |
| Frontal Left | 20 | 11 · 80 % | 10 · 79 % | 10 · 78 % | 9 · 76 % |
| Frontal Right | 20 | 11 · 81 % | 8 · 78 % | 10 · 79 % | 7 · 76 % |
| Frontal Left (excl. midline) | 17 | 9 · 79 % | 10 · 81 % | 9 · 82 % | 8 · 78 % |
| Frontal Right (excl. midline) | 17 | 9 · 80 % | 8 · 80 % | 9 · 83 % | 6 · 77 % |
| Motor / SMA | 7 | 3 · 80 % | **0** · 78 % | 3 · 68 % | 4 · 82 % |
| Parietal Left | 13 | 7 · 83 % | 7 · 82 % | 6 · 82 % | 5 · 81 % |
| Parietal Right | 13 | 7 · 82 % | 7 · 81 % | 6 · 82 % | 4 · 81 % |
| Temporal Left | 5 | 2 · 87 % | 1 · 78 % | 2 · 78 % | 2 · 86 % |
| Temporal Right | 5 | 2 · 83 % | 1 · 78 % | 2 · 79 % | 2 · 82 % |
| Occipital Left | 5 | 3 · 79 % | 4 · 78 % | 4 · 89 % | 4 · 87 % |
| Occipital Right | 5 | 4 · 82 % | 5 · 83 % | 5 · 88 % | 4 · 85 % |
| Posterior | 33 | 19 · 82 % | 22 · 81 % | 18 · 83 % | 16 · 82 % |
| Vault (excl. Occipital) | 71 | 37 · 82 % | 33 · 80 % | 33 · 81 % | 28 · 79 % |

- **Every zone loses coverage, by 11 to 32 %, against the full cover the old map assumes.** So every predefined PBM protocol that names zones is affected. No zone goes dark.
- **The zone lists must be written again, not copied across.** On the longer shell, no new tile is nearest to an old Motor / SMA socket, although 78 % of that scalp is under tiles. Left and right counts also differ on symmetric layouts because the old map is not symmetric.
- A protocol sets light per area, which does not change. The total delivered falls with the working area: 446 cm² against 849 for 80 tiles.

Protocols that lose most in choice of tile, because their zones are small:

| Protocol | Zones | Effect |
|---|---|---|
| `clinical-08` (Parkinson's) | Motor / SMA | 7 sockets become 0 to 4 until the zone is redrawn |
| `clinical-07` | Temporal Left and Right | 5 a side become 1 or 2 |
| `clinical-05-wang` | Frontal Left (excl. midline) | 17 become 8 to 10 |
| `04-memory-boost` | Frontal, Frontal Right (excl. midline) | 17 on the right become 6 to 9 |

The others use Frontal, Posterior, Vault or All, and keep 76 to 83 % cover: `01` to `03`, `05` to `08`, `13` to `15`, `clinical-01` to `clinical-06`. Coarser tiles cost little sharpness: light spreads to about 26 mm in the cortex whatever the tile (`NP-OPT-PSF-001`).

## 9. Can a tile sit over each electrode site?

A site counts only if a whole 5.7 mm electrode pod fits in a tile's working area. Sites are Fp1, Fp2, F3, F4, C3, C4, P3, P4 and Oz, at 40 mm. This is position along the shell only.

| Shell | Layout | Small head | Median head | Large head |
|---|---|---:|---:|---:|
| Present | Symmetric, 43 | 4 of 9 | 2 of 9 | 5 of 9 |
| | Sites first, 42 | 2 of 9 | **7 of 9** | 2 of 9 |
| Longer, narrower | Symmetric, 42 | 2 of 9 | 3 of 9 | 4 of 9 |
| | Sites first, 41 | 3 of 9 | **7 of 9** | 4 of 9 |
| Head-shaped large | Symmetric, 41 | – | 3 of 9 | 3 of 9 |
| | Sites first, 40 | – | **9 of 9** | 5 of 9 |
| Head-shaped small | Symmetric, 35 | 3 of 9 | 5 of 9 | – |
| | Sites first, 34 | 5 of 9 | **7 of 9** | – |

- **Fp1 and Fp2 are out of reach of any whole tile** on the present, longer and small head-shaped shells. For a median head they land 5, 1 and 5 mm inside the edge, and a pod in a tile needs at least 8.2 mm.
- **One set of fixed tiles cannot serve small, median and large heads**, because the sites move more between heads than a pod can move inside a tile.
- **Oz:** the sites-first layouts put a tile over it on a median head. The scalp there is about 17 mm away in the present shell, 24 mm in the longer one, 13 and 4 mm in the head-shaped ones, against 12 mm of pod travel. So only the small head-shaped shell reaches it.
- Oz is needed for the photoparoxysmal halt (CLAUDE.md §4.2; the detector is not built, `OI-FWHUB-29`). Nothing here relaxes that. If tiles do not reach Oz, something else must.
- This supports session G4's proposal to read EEG through a soft net. With that, the symmetric layout is the one to use and no tile needs to hold an electrode.

## 10. Cluster controllers

Best symmetric layout; every group obeys `CLUSTER-1`, `CONTIG-1` and `SYM-1`. Each count is proven the least for that layout. The documents have 18 controllers for 80 tiles.

| Shell | 34 mm | 36 mm | 38 mm | 40 mm | Group sizes at 40 mm |
|---|---:|---:|---:|---:|---|
| Present | 15 | 14 | 14 | **10** | 6 6 6 5 5 3 3 3 3 3 |
| Longer, narrower | 16 | 10 | 14 | **10** | 7 6 6 5 5 3 3 3 2 2 |
| Head-shaped large | 18 | 15 | 12 | **11** | 7 6 5 5 4 4 3 3 2 1 1 |
| Head-shaped small | 12 | 14 | 10 | **10** | 6 6 5 5 3 3 3 2 1 1 |
| Present, 35 % larger | 30 | 35 | 24 | **19** | 7 to 2 |

- All fit the 20 connector positions already provisioned, except the enlarged shell at 34 to 38 mm. No group exceeds the 8 a board can take.
- The sites-first layouts need 11, 16, 14 and 9 in the order above. The count swings by several between layouts of equal size, so a later search could choose for it.
- **Two things differ from the documents.** Some groups have only 1 or 2 tiles, where the documents use 3 to 6. The longest group spans 125 to 129 mm against the documented 122.2, so the clamp and board outlines would need a check.

## 11. Options

Costs are directions only. No figure may be taken from here; cost goes through `NP-COST-001`.

| Option | Tiles, best / with allowances | Scalp under a tile (median) | Head fit (G3) | EEG sites from tiles | Controllers | Cost moves | What it reopens |
|---|---|---|---|---|---|---|---|
| **A. Fewer tiles, present shell** | 43 / 36 | 82 %, 53 % within 12 mm | 98 % go in; 26 % when the sides must be taken up; mean gap 11.1 mm | 7 of 9 at best, one head size | 10 | Down: sockets and controllers | The common list below |
| **B. Smaller tiles** (34 to 38 mm) | 48 to 60 / not run | 81 to 82 %: no gain | As the shell | 7 of 9 at best | 14 or 15 | Up against A: more tiles, sockets and boards | Common list, plus every tile dimension: `NP-HW-HEXTILE-001`, `NP-TOOL-HEXTILE-001`, the 91-site emitter layout |
| **C. Longer, narrower shell, 40 mm tiles** (recommended) | 42 / 36 | 79 %, 61 % within 12 mm | 100 % go in; 46 % when the sides must be taken up; mean gap 10.3 mm | 7 of 9 at best | 10 | Down, as A | Common list, plus the shell shape: `NP-HELMET-GEOM-001`, `NP-TOOL-SHELL-002`, the scan as reference |
| **D. Two head-shaped sizes** | 35 and 41 / 30 and 35 (§15) | 80 and 82 %, 80 and 73 % within 12 mm | 96 % go in; 91 % when the sides must be taken up; mean gap 6.5 mm | 7 and 9 of 9 on a median head | 10 and 11 | Down per helmet; up for tooling and stock | Everything in C, plus **the one-size decision** (CLAUDE.md §4.4) and one socket map per size |
| **E. A shell that holds 80** | 80 / fewer | 82 %, 16 % within 12 mm | 100 % go in; none passes a closer test; mean gap 32 mm | 4 of 9, and too far away | 19 | Up: shell, and one more board than today | Shell shape, §4.4 fit, and in practice G3's fit requirement. **Not workable** |

**The common list**, reopened by options A to D. E keeps the count of 80, but still needs a new map, because its layout is not the documented one:

- `NP-HEX-ZM-001` §3 to §5.4a: the 80-tile lattice, the straight rows, the 18 groups, and **§3.4's floor**, which says the active surface may not go below the Neuronic vault (about 500 to 650 cm², with 1,040 claimed). A gives 596 cm² of tile and 456 of working area; C gives 582 and 446. Whether that breaks the floor depends on which area it means.
- `hardware/np_socket_map_v1.json`, `protocols/predefined/00-zones.npps`, and a new hardware version. The hub already takes its socket count from the hardware version (`REQ-FWHUB-64`).
- `NP-DRV-SHELL-002` and `NP-HW-HUB-001`: controller count, harness and connector positions.
- `NP-HW-EEGNET-001`: electrode sites. Its ±14.5 mm of pod reach holds only towards a tile's corners; towards the flats it is 11.8 mm.
- `NP-COST-001`: §2 assumption A-2 with `OI-COST-04` (every unit carries every socket and controller), §3's shell-carrier row, and `OI-COST-01` (tiles per configuration). The assumed fills of 20, 30 and 42 tiles exceed the 36 sockets of the "with allowances" case for Pro only.
- Any claim built on 80 tiles or 1,040 cm² should be held until this is settled.

No option relaxes a safety limit. The PBM, charge and temperature ceilings are per tile or per area and stay as they are.

## 12. Recommendation

I recommend **C**: it costs one tile against the present shell, lets every modelled head in, and brings more tile close to the scalp. Within C:

1. Plan on 36 sockets and treat 42 as the ceiling until the CAD gives real clearances and a real edge.
2. Stay at 40 mm.
3. Use the symmetric layout and read EEG without the tiles. If tiles must carry EEG, use the sites-first layout and accept that Fp1, Fp2 and Oz need another answer.
4. Give up straight rows. They cost 7 tiles here.

**D is the better helmet if the principal will reopen one size.** It brings by far the most tile close to the scalp. **The choice is the principal's.**

First check, before any of this is drawn: measure the helmet's inside length and breadth with calipers (G3), because the whole surface rests on one scan.

## 13. Limits

- One scan, with front and back possibly swapped. Tiles in the front patch are marked uncertain.
- The search finds good layouts and does not prove them best. The upper bound by area leaves room for 11 or 12 more on the first two shells, but the collision rule and the edge take most of that.
- Tile depth is the worst case in the documents. Wiring, clamps, bosses and airflow behind the tiles were not checked.
- "Under a tile" assumes a bare head shape, with no hair.
- The head-shaped shells are drawn from averages, so their edges and areas are less certain.

## 14. Files and how to rerun

| File | What it is |
|---|---|
| [packing.ts](packing.ts), [pack-core.ts](pack-core.ts), [pack-study.ts](pack-study.ts) | Commands, packer, and coverage study |
| [packing.json](packing.json) | Every layout and every number here |
| [proposed-socket-map.json](proposed-socket-map.json) | **Proposal only.** Both 40 mm layouts for each of the four shells |
| [two-size.ts](two-size.ts), [proposed-two-size-map.json](proposed-two-size-map.json) | §15. **Proposal only:** socket lists for the two sizes |
| Drawings | Two sizes, §15: [small](layout-two-small60.svg), [small with allowances](layout-two-small60-allowances.svg), [large](layout-two-one99.svg), [large with allowances](layout-two-one99-allowances.svg). Present: [symmetric](layout-present-40mm.svg), [sites first](layout-present-40mm-sites-first.svg). Longer, narrower: [**symmetric, recommended**](layout-L104B94-40mm.svg), [sites first](layout-L104B94-40mm-sites-first.svg). Head-shaped large: [symmetric](layout-one99-40mm.svg), [sites first](layout-one99-40mm-sites-first.svg). Head-shaped small: [symmetric](layout-small60-40mm.svg), [sites first](layout-small60-40mm-sites-first.svg) |

`bun hardware/design/checks/packing/packing.ts --check` audits every stored layout and repeats the study in about 30 s. The head of `packing.ts` lists the steps that rebuild everything, each about a minute, to be run one after another.

## 15. The two head-shaped sizes in detail

Added because the principal asked for a full study of two sizes. Both sizes take the same 40 mm tile. **All layouts here are proposals.** Results are in the `twoSize` part of [packing.json](packing.json); the socket lists are in [proposed-two-size-map.json](proposed-two-size-map.json).

**In short:** plan on about 28 to 30 sockets in the small size and 34 to 35 in the large one, with 35 and 41 as the ceilings. One controller board serves both. Number the two sizes separately.

### 15.1 Counts

| | Small | Large |
|---|---:|---:|
| Inner face | 617 cm² | 731 cm² |
| **40 mm: bound by area** | 44 | 52 |
| 40 mm: fullest layout | **35** | **41** |
| 40 mm: fullest with allowances | **30** | **35** |
| 40 mm: groups of 3, 5, 6 or 7 only | 34 | 40 |
| 40 mm: the same, with allowances | 28 | 34 |
| **36 mm fallback: bound by area** | 55 | 65 |
| 36 mm: fullest layout | 43 | 51 |
| 36 mm: fullest with allowances | 37 | 44 |

"Allowances" are the assumed ones of §7: 1 mm of air, 5 mm at the edge, and strips for the forehead bridge and rear cradle. The 36 mm tile adds sockets, not cover (§6). This does not test whether one tile curvature seats well on both shells; the `two-size/curvature.ts` check covers that.

### 15.2 Controller boards

Groups of 3, 5, 6 or 7 sockets, under the same three rules as §10. Each count is proven the least for its layout.

| Layout | Sockets | Boards | 3 | 5 | 6 | 7 | Longest group (mm) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Small | 34 | **7** | 2 | 2 | 3 | 0 | 125 |
| Large | 40 | **8** | 1 | 5 | 2 | 0 | 128 |
| Small, with allowances | 28 | **8** | 6 | 2 | 0 | 0 | 125 |
| Large, with allowances | 34 | **8** | 3 | 5 | 0 | 0 | 133 |

- **One board set can serve both.** The documented board takes up to 8 sockets, so eight of one board cover either size, with one spare in the small size's 34-socket layout.
- **The clamp plates are a separate question.** Both sizes need only 3-, 5- and 6-socket groups, but the angles between tiles differ from place to place. Groups span up to 133 mm against the documented 122.2.
- **Tidy groups cost sockets:** one in each size, or two and one with allowances. The fullest layouts leave stray sockets, so the small one with 35 needs 10 boards, three of them for one or two sockets. The large one can keep all 41 in groups of 3, 5 and 6, but needs 11 boards.
- **The dropped socket leaves a real hole in the small size:** a tile-sized gap (39 mm) on the front midline near Fz. If that spot matters, keep 35 sockets and accept the extra boards.

### 15.3 Can the small layout be the large one with sockets left out?

**Nearly, but I advise against it.** I carried each large layout onto the small shell and left out sockets until the rest fitted. Every survivor kept its number.

| | Large | Small, its own layout | Small, carried over | Average (largest) shift |
|---|---:|---:|---:|---:|
| Without allowances | 40 | 34 | **32** | 4 mm (13 mm) |
| With allowances | 34 | 28 | **28** | 7 mm (16 mm) |

- Neither carried layout can be grouped into boards of 3, 5, 6 or 7, so its groups would differ from the large size's.
- **Number each size separately.** A layout is already tied to the helmet's hardware version (`SWR-HV-05`), so shared numbers are not needed. The proposed lists run from 1, front to back, in each size.
- **One risk to settle:** with separate lists, socket 26 is a different place on each size. `two-size/software.md` reports that a list made for the wrong size is not caught by the hub. Whoever owns that fix should know the numbers do overlap.

### 15.4 Socket lists

Each entry has the position, the outward normal, the flat direction, the mirror partner, the nearest 10-20 site with its distance, the zones and the board. There are four lists: each size with and without allowances.

- **Heads used:** the middle wearer of each size. G3 finds that 32 % of people go into the small shell, so I use the 16th percentile for the small size and the 66th for the large one.
- **Sites:** all 21 sites of the 10-20 system. "Nearest" can still be 20 to 30 mm away, so read the distance as well.
- **Lobe zones:** a socket takes the lobe with most of the scalp under it, counted together with its mirror partner. Midline sockets belong to both sides, as in the zone file.
- **Motor / SMA:** a socket is listed if at least 40 % of the scalp under it lies in the old strip. **The 40 % is my assumption.** The strip is narrower than a tile, so its sockets also light 38 to 49 % outside it.
- The zone file has 15 zones, not 14, because "All" is one of them.

### 15.5 How each zone changes

Layouts without allowances. "Change" is the scalp area under tiles compared with the best present-shell layout (43 tiles) on the same head. "Within 12 mm" is the share of the zone under a tile and close to it, present shell first. Against the full cover that the old 80-socket map assumes, the loss is the scalp area minus the area under tiles.

| Zone | Old sockets | Small: sockets | Scalp (cm²) | Under tiles (cm²) | Change | Within 12 mm | Large: sockets | Scalp (cm²) | Under tiles (cm²) | Change | Within 12 mm |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Frontal Left | 20 | 9 | 129 | 93 | −11 | 50 → 72 % | 9 | 153 | 116 | −6 | 65 → 76 % |
| Frontal Right | 20 | 9 | 129 | 92 | −10 | 49 → 72 % | 9 | 153 | 116 | −8 | 66 → 76 % |
| Temporal Left | 5 | 1 | 21 | 19 | +1 | 2 → 89 % | 2 | 27 | 22 | 0 | 16 → 83 % |
| Temporal Right | 5 | 1 | 21 | 19 | +1 | 2 → 92 % | 2 | 27 | 23 | 0 | 15 → 85 % |
| Parietal Left | 13 | 6 | 89 | 76 | +4 | 69 → 85 % | 7 | 105 | 80 | −7 | 79 → 76 % |
| Parietal Right | 13 | 6 | 90 | 75 | +2 | 70 → 84 % | 7 | 106 | 81 | −7 | 79 → 77 % |
| Occipital Left | 5 | 4 | 37 | 31 | +1 | 0 → 79 % | 4 | 45 | 39 | +4 | 18 → 80 % |
| Occipital Right | 5 | 4 | 36 | 30 | +1 | 0 → 79 % | 4 | 45 | 39 | +4 | 20 → 80 % |
| All | 80 | 34 | 508 | 404 | −11 | 45 → 79 % | 40 | 609 | 481 | −12 | 59 → 78 % |
| Frontal | 37 | 15 | 237 | 172 | −15 | 47 → 73 % | 17 | 281 | 219 | −6 | 63 → 78 % |
| Vault (excl. Occipital) | 71 | 27 | 442 | 349 | −10 | 51 → 79 % | 33 | 527 | 411 | −20 | 64 → 78 % |
| Frontal Right (excl. midline) | 17 | 6 | 108 | 80 | −4 | 43 → 74 % | 8 | 128 | 103 | 0 | 62 → 81 % |
| Frontal Left (excl. midline) | 17 | 6 | 108 | 80 | −6 | 44 → 74 % | 8 | 128 | 104 | +3 | 61 → 81 % |
| Motor / SMA | 7 | 2 | 46 | 27 | −9 | 63 → 59 % | 2 | 53 | 43 | +2 | 62 → 81 % |
| Posterior | 33 | 17 | 229 | 193 | +3 | 50 → 83 % | 19 | 275 | 217 | −6 | 62 → 77 % |

- **Total area under tiles hardly changes** (11 or 12 cm² less), **but far more of it is close:** 79 % against 45 % on the small head, and 78 % against 59 % on the large one.
- The temples and the back of the head gain most in closeness.
- **The small size loses at the front** (Frontal −15 cm²) and in Motor / SMA (−9 cm², 59 % covered), because of the hole near Fz.

With allowances, sockets and share of the zone's scalp under tiles:

| Zone | Small, 28 sockets | Large, 34 sockets |
|---|---:|---:|
| Frontal Left | 7 · 67 % | 9 · 67 % |
| Frontal Right | 7 · 66 % | 9 · 67 % |
| Temporal Left | 1 · 33 % | 2 · 81 % |
| Temporal Right | 1 · 35 % | 2 · 82 % |
| Parietal Left | 5 · 74 % | 6 · 72 % |
| Parietal Right | 5 · 73 % | 6 · 72 % |
| Occipital Left | 2 · 70 % | 2 · 63 % |
| Occipital Right | 2 · 69 % | 2 · 63 % |
| All | 28 · 67 % | 34 · 69 % |
| Frontal | 13 · 67 % | 16 · 67 % |
| Vault (excl. Occipital) | 24 · 67 % | 30 · 70 % |
| Frontal Right (excl. midline) | 6 · 68 % | 7 · 66 % |
| Frontal Left (excl. midline) | 6 · 68 % | 7 · 67 % |
| Motor / SMA | 2 · 73 % | 5 · 86 % |
| Posterior | 13 · 73 % | 14 · 69 % |

- **Allowances cost about 10 points of cover in the large size and 12 in the small.** The small size's temples fall to about a third. A design must look at that first, for `clinical-07` (Temporal Left and Right).
- Counts per zone move by one or two between layouts of equal quality, so energy work should allow for that.

### 15.6 Limits of this part

- Both shells are study shapes from averages, not designs, and neither has been scanned or tried on.
- Each zone area is for one head per size. People at the ends of each size's range will differ.
- The search ran 14 seeds per case for 40 mm and 7 for 36 mm. Counts could be one or two low.
- To rerun: `bun hardware/design/checks/packing/two-size.ts --check` (about 5 s). The full steps are at the head of that file.

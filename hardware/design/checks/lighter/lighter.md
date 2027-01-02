# Lighter head parts: goggles, ear cups, tiles, coils, EEG and electronics

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** One shell, 34 sockets, 20 standard tiles and most of the hub off the head, as decided in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8.

**Files:** [lighter.ts](lighter.ts) makes [lighter.json](lighter.json), which lists every line of every part, and [lighter.svg](lighter.svg). `bun hardware/design/checks/lighter/lighter.ts --check` reproduces both in under a second.

**Not covered here:** frame, catches, posts, shell, blanks, fit parts and pads. Another session owns them. Their figures are copied from its `structure.json` as it stood on 2026-12-26 and may still move.

**Superseded in part, 2026-12-26.** The live mass is in [structure.md](../../structure/structure.md) §8: **2.04 kg** worn with everything and 20 tiles (likely 1.93 to 2.26), **1.84 kg** without goggles and ear cups. The totals below (1.99 and 1.79 kg) left out the domed LEDs, the window skirt, the contact spacers and the final frame. The masses of single parts here are still the live ones.

**Everything here is calculated from assumed geometry. Nothing has been weighed.** Shielding figures are design targets.

![Weight before and after](lighter.svg)

## 1. Results

- **The 2.0 kg ceiling is only just met, and not safely.** With everything on and 20 tiles, the recommended set is **1.99 kg, likely 1.88 to 2.21**. Treat it as about an even chance.
- **With 34 tiles it is not met:** 2.18 kg, likely 2.05 to 2.42. With 16 mm sockets for later T2 tiles, 20 tiles come to 2.04 kg.
- **The 1.7 kg target cannot be met with everything on.** Leaving goggles and ear cups off gives 1.79 kg.
- **Where the change comes from:** 2.34 kg in the weight report, 2.25 with the other session's lighter frame, 2.21 once my parts are added up piece by piece, and 1.99 with the design changes here. So these changes save about 220 g; 40 g is only better counting.
- **Biggest savings:** ear cups 69 g, tiles 39 g, goggles 34 g, coils 34 g, against plain builds of the same parts.
- **Balance is good in every option:** 10 to 16 mm behind the ear canals, inside the proposed 20 mm.

| Part, g | Weight report | Plain build, added up | Recommended | Low to high |
|---|---|---|---|---|
| Goggles and arms | 130 | 100 | 66 | 44 to 109 |
| Ear cups and arms | 180 | 200 | 131 | 90 to 214 |
| 20 light tiles | 238 | 268 | 229 | 184 to 306 |
| Cancellation coils, fluxgates | 95 | 95 | 61 | 41 to 99 |
| EEG net | 60 | 59 | 42 | 29 to 71 |
| EEG board and cables | 60 | 43 | 30 | 20 to 52 |
| Controller boards, tails, contacts | 151 | 131 | 122 | 90 to 186 |
| Head electronics and cable end | 110 | 95 | 87 | 72 to 115 |
| **These parts** | **1,024** | **991** | **768** | |
| Palladium and mu-metal, unchanged | 233 | 233 | 233 | 217 to 252 |

## 2. Method

Each part is a list of pieces: geometry times density, a real part's weight, or an assumption. Each kind carries its own band.

| Source | Low | High |
|---|---|---|
| Repository document | −10 % | +20 % |
| Geometry I assumed, or a weight seen in a search extract | −20 % | +35 % |
| Pure assumption | −40 % | +70 % |

Parts without a drawing also get a growth allowance of 12 % (0 to 30 %), because such parts gain weight later. Tiles and head electronics do not, as they are itemised already. "Likely" combines the parts as [weight.ts](../weight/weight.ts) does, as if they vary separately. **If the estimates are all too low together, the result is nearer the high end.** Paint, labels and glue outside the listed pieces are not counted.

## 3. Part by part

"Saves" is against the plain build. The range compares both builds at their low, then at their high. **Bold** options are in the recommended set.

### Goggles and arms

No drawing exists. The heaviest pieces are the arms and hinges (24 g), rims (16 g), a solid silicone light seal (12 g) and the lenses (10 g). Real light-therapy glasses weigh about 50 to 54 g [1], so 66 g is possible but not generous.

| Option | Mass, g | Saves, g (range) | What it costs |
|---|---|---|---|
| **1.5 mm lenses, rims cored between the magnet pockets, foam seal, slim arms** | 66 | 34 (23 to 57) | Foam seals wear and must be a replaceable, wipeable part. Slim arms must still hold the 0.5° twist limit. The 1 mm wall round each magnet stays. `NP-TOOL-LENS-001` |
| The same on spectacle temples | 65 | 35 | About 57 g on the nose, close to the 60 g where one study saw discomfort climb [2]. Temples pass under the ear cup and break its seal (`REQ-AUDIO-16`) |
| The same on its own strap | 68 | 32 | About 29 g on the nose. The strap runs under the helmet and over the EEG net |
| Left off when a protocol does not use light to the eyes | 0 | 100 | The owner must add them when needed. Nothing else is lost |

- **A separate mount does not unload the neck.** The neck carries the goggles either way. It moves force from the shell's edge to the nose and ears.
- **It also breaks a safety signal.** The seat sensor cuts the light when the goggles lift off the shell. On their own mount they need another way to know they are seated (`OI-BENCH-12`), which Safety must review. Keep the arms.
- The opaque shade adds about 11 g when fitted.

### Ear cups and arms

Drivers are a third of the weight: magnets and steel on both sides of a planar film come to 33 g a cup. No bare planar driver with a published weight was found.

| Option, both ears | Mass, g | Saves, g (range) | What it costs |
|---|---|---|---|
| **Planar driver with magnets on one side, 1 mm cups, carbon arms, lighter bayonet (still aluminium)** | 131 | 69 (48 to 109) | Less sensitive, so more drive current, and probably more distortion. More stray field near the EEG and fluxgates (`SEL-P09`). `OI-AUDIOHW-04`, `-05` |
| The same with one bone element | 117 | 83 | Breaks `REQ-AUDIO-03`, one a side. No bone sound on the other ear |
| The same with a moving-coil driver | 105 | 95 | Breaks `REQ-AUDIO-02` (planar). Easy to buy; whole on-ear headphones weigh 34 to 109 g [3] |
| Bone conduction only | 63 | 137 | No cup, seal check or in-cup microphone (`REQ-AUDIO-14`). Protocols needing a separate tone in each ear cannot run |

- The bone elements are taken as small ones of 9 to 9.6 g [4]. The 20 g RadioEar B-81 would add 23 g a pair to the plain build.
- An on-ear cup seals less well than one round the ear. `REQ-AUDIO-02` says over-ear, so Audio must confirm.
- Pads and mesh stay replaceable. Thin cups dent more easily; carbon arms splinter if crushed and need a sleeve.

### Light tiles

A tile adds up to **13.4 g, not 11.9**: the weight report's 6 g for electronics leaves too little for the aluminium plate behind the lights (3.2 g).

| Option, 20 tiles | Mass, g | Saves, g (range) | What it costs |
|---|---|---|---|
| **0.8 mm walls, 1.0 mm ribbed back, 0.5 mm window, plate tapering from 1.3 to 0.4 mm** | 229 | 39 (32 to 52) | Less strength when dropped; the seal must be tested again over at least 10 swaps. A 0.5 mm window is the thinnest allowed and spreads light less (`OI-HEXTILE-04`) |
| The same at 16 mm deep, for later T2 tiles | 234 | 34 | Posts, frame and shell grow too: about 50 g in all |
| The same with a flat 0.5 mm plate | 208 | 60 | **Not acceptable:** doubles the plate's heat resistance |

**A gap in the heat path, for the structure session.** Heat must cross the plate sideways to reach the post. A flat 1 mm plate adds about 0.53 K/W on average and 0.73 at the edge. The tapered plate gives 0.50 and 0.73 for less metal. I do not find this step in the post's list, which stands at 3.87 K/W against a target of 4.3. With it, the total is about 4.4 K/W and **misses the target**. Do not thin the plate for weight until that is settled.

### Cancellation coils and fluxgates

**No document states the field to be cancelled or the power allowed, and these set the weight.** Wire weight rises with the square of the field. Six coils, all axes at once, 0.3 W in total (assumed):

| Field on each axis | Copper, g | Aluminium, g |
|---|---|---|
| ±10 µT | 16 | 8 |
| ±20 µT | 63 | 31 |
| ±50 µT, about the Earth's field | 395 | 195 |

| Option | Mass, g | Saves, g | What it costs |
|---|---|---|---|
| Wound copper coils on formers | 95 | | |
| **Printed aluminium bands glued to the shell, ±20 µT** | 61 | 34 (16 to 63) | Aluminium needs plated or welded ends, or the joints corrode. Cannot be replaced without the shell. Glued bands hold their shape, which calibration depends on |

- Sensors weigh almost nothing: the DRV425 is a 4 × 4 × 0.8 mm chip with a range of ±2 mT [5].
- The spreader film's effect on the coils is an open test (`EMF-1-SINK-1`). Moving to bands must come before that test and before calibration (`OI-SVC-05`).
- This makes the same subsystem lighter. Dropping it is a separate question (§6).

### EEG net, board and cables

| Option | Mass, g | Saves, g (range) | What it costs |
|---|---|---|---|
| **Finer guarded leads (1.4 g/m), more open net, lighter edge band** | 42 | 17 (10 to 27) | Finer leads break sooner; set a flex-life and wash-cycle test. The guard round each lead stays |
| **Board under the rear cover, short flex link, thin can** | 30 | 13 (7 to 24) | Amplifier sits nearer the processor and converters. Test noise before accepting; restore the 4 mm spacing and can if it fails |
| Amplifier on the main head board | About 22 | About 21 | µV signals beside the converters and power feed. Not recommended |

The damp inserts are about 0.5 g each and must be changed or washed for each person. The net still washes separately.

### Controller boards, tails and contacts

Boards are light (39 g with their parts). The 680 spring contacts are the largest item, about 51 g.

| Option | Mass, g | Saves, g (range) | What it costs |
|---|---|---|---|
| **Tails plug straight into the rear board** | 122 | 9 (5 to 18) | Seven plugs to undo at a depot. One shell no longer needs a connector that mates blind |
| Springs on the tile, flat pads in the socket | 112 | 19 | **Reverses a recorded choice:** `NP-HW-HEXTILE-001` keeps springs in the socket so that the owner handles only flat pads. Pins on a tile can bend or collect dirt, but wear leaves with the tile and sockets wipe clean. 34 tiles save almost nothing |
| Contacts only in 20 sockets | About 98 | About 33 | The owner could no longer add tiles. Conflicts with the 34-socket decision |

Thinner boards would save about 6 g, but 0.80 mm is decided (`PCB-1`).

### Head electronics

[split-architecture.md](../../interfaces/split-architecture.md) §6 itemises 95 g.

| Option | Mass, g | Saves, g | What it costs |
|---|---|---|---|
| **Cover made from the shell's rear edge** | 87 | 8 | A shell feature; the depot opens it |
| Fixed leads for goggles and cups | 84 | 11 | A broken lead means a depot visit. The cups and goggles can no longer be left at home, which would cost far more than it saves |
| Patient isolation moved off the head | About 82 | About 5 more | Only if `OI-PWRSRC-10` is answered that way |

Do not thin the feed wires, use one feed pair or drop the isolators. Each weakens a fault case in that document.

### Palladium and mu-metal

Reported only: 8 g and 225 g. About 206 g is metal and the rest plastic. No change is proposed.

## 4. Everything together

| Build | Nominal, kg | Likely | Lowest to highest | Balance: behind ear canals, mm |
|---|---|---|---|---|
| Weight report, 20 tiles | 2.34 | 2.16 to 2.71 | 1.67 to 3.68 | 13 |
| With the lighter frame only | 2.25 | 2.09 to 2.60 | 1.69 to 3.45 | 10 |
| **Recommended, 20 tiles** | **1.99** | **1.88 to 2.21** | **1.61 to 2.76** | **11** |
| Recommended, 34 tiles | 2.18 | 2.05 to 2.42 | 1.77 to 2.99 | 16 |
| 16 mm sockets, 20 tiles | 2.04 | 1.93 to 2.26 | 1.65 to 2.82 | 11 |
| 16 mm sockets, 34 tiles | 2.24 | 2.11 to 2.48 | 1.82 to 3.06 | 16 |
| Recommended, goggles off | 1.93 | 1.82 to 2.14 | 1.56 to 2.65 | 15 |
| Recommended, ear cups off | 1.86 | 1.76 to 2.06 | 1.52 to 2.54 | 11 |
| Recommended, both off | 1.79 | 1.69 to 1.99 | 1.47 to 2.43 | 15 |
| Bone sound only, springs on tiles, fixed leads | 1.91 | 1.81 to 2.11 | 1.55 to 2.63 | 12 |

### Neck load

The turning force about the neck joint, which I place 10 mm behind and 25 mm below the ear canals (assumed). It covers the helmet only, not the head.

| Build | Head upright, N·m | Head bent 20° forward, N·m |
|---|---|---|
| Lighter frame only | 0.0 | 0.73 |
| Recommended, 20 tiles | 0.0 | 0.66 |
| Recommended, 34 tiles | 0.1, backward | 0.63 |
| Recommended, both accessories off | 0.1, backward | 0.58 |

- **Balance is not the problem.** The standard 20 tiles sit forward (centre 25 mm ahead) and offset the electronics at the back.
- **Height matters when the head bends.** The balance point is about 77 mm above the ear canals, so looking down makes most of the load. Do not add a counterweight.
- Lightening the goggles moves the balance back by a few millimetres. If more weight leaves the front, move the rear electronics lower and forward, not the tiles.

## 5. What 1.7 kg would take

From 1.99 kg, about 290 g more must go.

| Step | Saves, g | Price |
|---|---|---|
| Goggles only in sessions that use them | 66 | None to function; the owner fits them |
| Bone sound only | 68 | Loses planar sound, separate tones and the seal check |
| Springs on the tiles, fixed leads | 13 | §3 |
| **All of these: 1.85 kg** | **About 145** | |
| Still to find in frame, shell, posts and fit parts | About 150 | 15 % of about 990 g, beyond the other session's present figures. The fit parts (180 g) have no design and are the first place to look |

Without that, 1.7 kg needs fewer tiles, a cut in shielding, or something other than the neck carrying weight. **I do not recommend cutting shielding.**

## 6. For the principal or Safety only

**None of these is recommended.** They are listed so that nobody finds them later and takes them as free.

| Idea | Would save, g | Why not |
|---|---|---|
| Leave out the mu-metal | 225 | The coils are designed with it as one circuit. Gated by `OI-BIBEMF-04` |
| Halve the mu-metal | About 100 | Weaker magnetic shield, and the active cancellation is designed again |
| Leave out active cancellation | About 67 | `OI-BIBEMF-05`; a shielding decision |
| Halve the plastic round the mu-metal | About 20 | Metal unchanged, but the plastic protects it. Needs EMC and a corrosion test |
| Leave out the palladium layer | 8 | Loses a shield for almost nothing |

Layer 4 stays deleted. No light, current, temperature or charge limit is changed here.

## 7. Decisions needed

| # | Question | Who | Recommendation |
|---|---|---|---|
| 1 | Accept 2.0 kg for the 20-tile build only, with 34 tiles above it? | The principal | Yes, or offer the support arm above 20 tiles |
| 2 | Keep room for 16 mm T2 tiles, at about 50 g? | The principal | Decide knowing that it takes the nominal build over 2.0 kg |
| 3 | Goggles and cups detachable, and worn only when a protocol uses them? | The principal | Yes. This is the largest saving that loses no function |
| 4 | What field must the coils cancel, and at what power? | EMC | Set before any coil design. Above about ±20 µT the coils get heavy fast |
| 5 | Is a one-sided planar driver, on the ear, good enough? | Audio | Measure a sample (`OI-AUDIOHW-04`) |
| 6 | Springs on the tile, not in the socket? | Tile and Electrical | Not for 10 g alone |
| 7 | Add the plate's sideways heat step to the post calculation | Thermal, structure session | Yes, before `MECH-1` |

**Cheapest tests first:** weigh a bought pair of light on-ear headphones, a small bone element and a pair of light-therapy glasses. Then mould or print one tile body with a real plate and weigh it. These four weighings would settle most of the range above.

## 8. Assumed values, for the register

| Value | Assumed |
|---|---|
| Lens, rim | 2,170 mm² each; 168 mm round |
| Goggle seal, bridge, cable, hinges | 3 g foam or 12 g silicone; 4 g; 7 to 11 g; 5 to 8 g |
| Planar motor | Seven magnet bars, 3 × 1.5 mm, over a 40 mm face; one 1 mm steel plate, half open |
| Cup | 56 mm across, 18 mm deep |
| Tile plate; walls | 1.0 mm flat today; 0.8 mm light |
| Coils | 115 mm radius, two an axis, ±20 µT, 0.3 W; four sensor stations |
| EEG electrode; leads | 1.5 to 1.7 g; 0.35 m each |
| Spring contact | 0.045 g a pin, 0.6 g a carrier |
| Growth allowance and bands | §2 |
| Neck joint | 10 mm behind, 25 mm below the ear canals |

## 9. Sources

Four maker or shop pages, and the paper behind [2], could not be opened: the network settings block those hosts.

| # | Source | Read as |
|---|---|---|
| 1 | Luminette 3: 51 g ([Galaxus](https://www.galaxus.ch/en/s6/product/lucimed-luminette-3-1500-lx-light-therapy-lamps-17438232), [Wareable](https://www.wareable.com/health-tech/ayo-vs-luminette)), 54 g ([Medicus](https://catalogue.medicus.ca/luminette-3-130904)) | Search extract |
| 2 | [Du et al., load and clamping force of AR glasses](https://openaccess.cms-conferences.org/publications/book/978-1-958651-23-0/article/978-1-958651-23-0_14): nose loads of 30 to 75 g tested; discomfort turned up at 60 g, and another passage names 45 g | Search extract |
| 3 | On-ear headphones: [Koss KPH7](https://www.hifireport.com/koss-kph7-review-2/) 34 g, [Porta Pro](https://proxy.ifixit.com/Device/Koss_Porta_Pro) 60 g, [KPH40](https://turntablelab.com/products/koss-kph40-utility-headphones) 109 g | Search extract |
| 4 | Bone elements: [Adafruit 1674](https://www.adafruit.com/product/1674) 9.6 g, [SPK-I-81368](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/5340/SPK-I-81368.pdf) 9 g | Search extract |
| 5 | [TI DRV425 datasheet](https://www.ti.com/lit/ds/symlink/drv425.pdf) | Opened |
| 6 | RadioEar B-81, 20 g, in [NP-HW-AUDIO-001](../../../../docs/np_hw_audio_001.md) §8.2.7 H | Repository |

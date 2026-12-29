# Can the helmet reach 1.7 kg?

**Status:** Working draft, 2026-12-29. Not a controlled document.

**Basis:** One shell, 34 sockets 16 mm deep, a flat 40 mm hexagon, 20 light tiles, inner shape 216 × 170 × 146 mm, as in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8. Masses are copied from [structure.json](../structure/structure.json) and [lighter.json](../checks/lighter/lighter.json) as they stood on 2026-12-29. Other sessions are changing those files, so the copies may fall behind.

**Files:** [lighter-2.ts](lighter-2.ts) makes [lighter-2.json](lighter-2.json), [steps.svg](steps.svg) and [builds.svg](builds.svg). `bun hardware/design/lighter-2/lighter-2.ts --check` reproduces them in about a second. Balance and neck load use [weight.ts](../module-shape/weight.ts).

**Everything here is calculated. Nothing has been weighed.** Shielding figures are design targets. "(A)" marks a judgement of mine with no source.

![Where the grams can come from](steps.svg)

## 1. Results

- **The true present mass is about 2.15 kg,** likely 2.03 to 2.36, with goggles and ear cups. Without them it is 1.95 kg. The lists said 2.09; they leave out about 59 g of small parts and count about 6 g twice.
- **1.7 kg with everything on is not reachable without losing something.** With no loss of function I reach **1.97 kg**, just under the 2.0 kg ceiling and no safer than an even chance.
- **1.7 kg is reachable for a session that uses neither goggles nor ear cups,** if the principal accepts thinner mu-metal and thinner carbon skins: **1.59 kg**, likely 1.50 to 1.77. With goggles only it is 1.66 and with ear cups only 1.72.
- **Everything on, the lowest I can defend is about 1.70 kg.** It needs every saving here, in-ear phones and contacts in only 20 sockets. It is less than an even chance, because parts tend to grow.
- **Almost no session needs everything on.** Of 68 single protocol files, two use the goggles, 13 use sound, and one uses both (the EMDR one). So "1.7 kg for what the session needs" is the more useful target.
- **Neck load falls with mass, and hardly any other way.** At 40° forward it goes from 1.42 N·m to 1.33 with set (a) and 1.19 with set (b), everything on. The head alone puts on about 2.6.

## 2. The present mass, line by line

Low and high are each part's own limits. All in grams.

| Part, already listed | Low | Nominal | High | Source |
|---|---|---|---|---|
| Shield Layer 1 and structure, carbon sandwich | 274 | 298 | 360 | structure.json, scaled to the 16 mm shell |
| Socket frame | 204 | 239 | 319 | structure.json, walls 2 mm deeper |
| 20 light tiles, 16 mm deep | 188 | 234 | 313 | lighter.json, option T2 |
| Shield Layer 2: mu-metal 191, plastic 42 | 218 | 232 | 247 | structure.json, scaled |
| Fit parts and side pads | 120 | 180 | 280 | **An allowance; no design** |
| Heat posts and caps, 20 | 130 | 145 | 174 | structure.json, 7.26 g each |
| Ear cups and arms | 90 | 131 | 214 | lighter.json, option C1; no drawing |
| Controller boards, tails, contacts | 90 | 122 | 186 | lighter.json, option B1 |
| Head electronics and cable end | 72 | 87 | 115 | lighter.json, option H1 |
| Heat spreader, bonds, cover film | 57 | 71 | 106 | structure.json, scaled |
| Goggles and arms | 44 | 66 | 109 | lighter.json, option G1; no drawing |
| Cancellation coils, field sensors | 41 | 61 | 99 | lighter.json, option K1, for ±20 µT (assumed there) |
| Blanks, 14 | 48 | 59 | 87 | structure.json, plus 3 g for the deeper skirt |
| EEG net | 29 | 42 | 71 | lighter.json, option N1 |
| Frame screws, edge trim, cable seal | 20 | 33 | 60 | structure.json |
| EEG board, wiring node, cables | 20 | 30 | 52 | lighter.json, option E1 |
| Tile changes: domed LEDs, ledge, window skirt | 14 | 25 | 40 | structure.json |
| Heat inserts, 34 | 9 | 11 | 16 | structure.json |
| Tile catches | 7 | 9 | 14 | structure.json |
| Shield Layer 3, palladium cloth | 6 | 8 | 13 | structure.json, scaled |
| Contact spacers, 34 | 4 | 6 | 9 | structure.json |
| Hang point and patch | 3 | 3 | 4 | structure.json |
| **Listed** | | **2,093** | | |

| Missing from the lists | Low | Nominal | High | Source |
|---|---|---|---|---|
| Full controller plates, not only the stiff areas | 6 | 12 | 18 | [board-envelopes.md](../interfaces/board-envelopes.md) §2 |
| Copper in those boards | 2 | 8 | 14 | Four layers, 35 µm, 40 % left (A) |
| 68 screws and inserts, boards to frame | 4 | 8 | 16 | 0.12 g each (A) |
| Lap joints and glue between the seven frame pieces | 3 | 8 | 18 | (A) |
| Insulating film inside the shell | 0 | 7 | 11 | Named in structure.md §7; 50 µm (A) |
| Glue for the palladium cloth, rim bond | 2 | 5 | 10 | (A) |
| Outside finish and labels | 0 | 5 | 12 | (A) |
| Layer 5 filter plate | 1 | 3 | 8 | (A) |
| Run control and lights | 1 | 3 | 6 | (A) |
| **Missing** | | **59** | | |
| Counted twice: tail plugs with node connectors; cable seal with strain relief | −12 | −6 | 0 | (A) |
| **True present mass** | **1,690** | **2,150** | **3,000** | Likely 2,030 to 2,360 |

- **"Likely" takes the parts as varying separately,** as the earlier reports do. If the estimates are all too low together, the result is nearer the high end.
- **Not in any total:** two stimulation pads with leads, the ear clip and the nasal probe. They are worn only by protocols that use them. I guess 25 to 35 g for a wet pad pair with leads, and about 10 g for the clip (A). The pads have no design (`OI-MMSOCK-11`).

## 3. Savings

Each saving is after the ones above it, so none is counted twice.

### Set (a): no loss of function

| Change | Saves, g | What gets worse | Cost | Confidence | What it touches |
|---|---|---|---|---|---|
| **Design the fit parts to 125 g.** Complete four-point ratchet suspensions for hard hats, sold as spares, weigh 99 to 119 g [1]. The 180 g here was only an allowance | 55 | Nothing known. A 2 kg helmet needs a firmer grip than a hat of about 400 g | Same or lower | Medium | `CLAUDE.md` §4.4 dial, bridge and range all kept |
| **Mould the frame in PA12 with 30 % glass,** 1.24 g/cm³ [2], not PBT at 1.53 | 45 | Less stiff when damp: a tile pushed with 45 N moves 0.26 mm, not 0.16; a 200 g drop bends the frame 0.34 mm, not 0.26. Strength about 105 to 120 MPa [3] against 65 MPa in that drop. PBT holds its size better | Material dearer, a few tens of grams of it | Medium | PBT is the lead choice in `NP-HELMET-GEOM-001` §3.2, for socket position. The field sensors sit on it |
| **11 mm heat posts, with a plated copper foil in place of the cloth under each cap** | 29 | One more bonded joint at each of 34 landings | Slightly higher | Low to medium | Layer 3 stays whole and palladium-faced, but EMC must review the joint |
| **Form the blanks from 0.4 mm sheet,** not moulded 0.7 to 0.8 mm. The lip, leaves and seat insert stay | 18 | Easier to dent. They need a drop and wipe test | Lower | Medium | `NP-ART-001` A26; no design exists |
| **Move the cable's break-away plug from the nape to the clothing clip,** 0.3 m down | 13 | The helmet keeps a short tail. A worn tail is a Depot repair. Unclipped, the plug hangs from the head | Same | Medium | [split-architecture.md](../interfaces/split-architecture.md) §4.4. **Safety must review it.** The safety processor, the cut-off and every enable stay on the head |
| **Tile driver boards 0.5 mm thick, not 0.8** | 12 | They bend more; parts near the contacts must be checked | Same | Medium | Tile design. The controller boards stay at 0.80 mm (`PCB-1`) |
| **Set (a)** | **172** | | | | |

**Heat check for the posts.** I copied the layer sum of structure.md §4 and it gives 4.03 K/W for the present post in a 16 mm tile, against 4.04 there. The target is 4.29.

| Post, mm | Cloth under the cap | Plated foil under the cap | The foil version if the uncertain layers are half as bad again |
|---|---|---|---|
| 13, present | **4.03** (4.63 in that bad case) | | |
| 12 | 4.21 | 3.84 | 4.25 |
| **11, proposed** | **4.44: misses** | **4.06** | **4.47: misses, by less than today** |
| 10 | | 4.34: misses | 4.75: misses |

- The cloth is the largest single uncertain layer, at 0.57 K/W. The foil and 0.05 mm of glue come to 0.19 (glue at 1.5 W/m·K, A).
- **So the post gets thinner and the face is no hotter.** Without the foil, do not thin the post. The 42 °C limit does not move, and the present miss at 30 °C with six neighbouring tiles stays.

### Set (b): only if the principal agrees

These three keep every shield layer and its number. Each thins one.

| Change | Saves, g | What gets worse | Cost | Confidence | What it touches |
|---|---|---|---|---|---|
| **Mu-metal 0.1 mm, not 0.2** | 95 | Up to about 6 dB of the low-frequency magnetic target, if thickness sets it. The open mouth may set it instead, and then the loss is smaller. Thin foil also creases more easily when formed | About the same | High for the mass, low for the dB | `CLAUDE.md` §4.3; `NP-HELMET-GEOM-001` §2. **The coils and mu-metal are one magnetic circuit,** and no coil is designed yet, so changing it now wastes nothing. `OI-BIBEMF-04` gates removal; the same immunity question applies here |
| **Carbon skins 0.5 mm on 1.5 mm of foam,** not 0.75 on 1.0. Same 2.5 mm outside | 72 | Bending stiffness 84 % of today's, in-plane stiffness 67 %. One skin has 44 % of the strength against a local knock. Radio shielding of the bare sheet falls by about 3 dB, from 69 to 66 (sheet formula, 10⁴ S/m, A); seams and openings still set the real figure | Slightly lower | Medium for mass, **low for knocks** | `CLAUDE.md` §4.3. **No drop test is specified for the helmet,** so nobody can yet say this passes |
| **Plastic round the mu-metal 0.15 mm, not 0.3** | 21 | Less protection from scratches and damp | Lower | Medium | `NP-HELMET-GEOM-001` §2. Needs a corrosion test, as lighter.md §6 says |
| **Set (b), with (a)** | **360** | | | | |

### Set (b+): sound and sockets cut too

| Change | Saves, g | What gets worse | Cost | Confidence | What it touches |
|---|---|---|---|---|---|
| **Planar in-ear phones, with the bone elements on short arms behind the ear.** Planar in-ear phones on sale weigh 5 to 5.5 g each [4] | 62 | No over-ear cup, and no mesh or in-cup microphone as specified. Ear tips are personal items. Sound levels must be set again. Separate tones in each ear still work, unlike bone sound alone | Lower | Medium | `REQ-AUDIO-02` (over-ear), `-05`, `-14`, `-16`; `OI-AUDIOHW-05` |
| **Contacts only in the 20 used sockets,** the rest fitted at a Depot | 21 | The owner can no longer move or add tiles | Lower | High | The 34-socket and "fill 20" decisions |
| **Set (b+), with (a) and (b)** | **443** | | | | |

I do not recommend set (b+). It gives up things the owner would notice, to gain 83 g in a build that almost no session uses.

### Goggles and ear cups worn only when used

| Left off | Saves, g | Protocol files that still run, of 68 |
|---|---|---|
| Goggles | 66 | 66 |
| Ear cups | 131 | 55 |
| Both | 197 | 54 |

- **This costs no function,** and lighter.md already recommends it. The owner adds the part the session calls for, and the app must say which.
- **Limit:** four more files left the goggles out only until seizure detection is built. When it is, more sessions will use goggles and sound together.
- The four composite files are not counted. They are built from the others, use sound, and use no goggles.

### Looked at and not used

| Idea | About, g | Why not |
|---|---|---|
| Use the mu-metal as the sandwich's inner skin, in place of carbon | 100 | The largest untested idea. Mu-metal is about as stiff as the skin it would replace, but bending and knocks spoil its shielding, and it cannot be annealed again once bonded |
| Nanocrystalline or cobalt foil in place of mu-metal | Up to 130 | Maker claims and one patent's test disagree [5]. It must also cover a dome without gaps. Ask for a sample; do not count on it |
| Flat spring contacts in place of pins | 30 | No part found with the travel needed; travel already passes by only 0.01 mm |
| Surface-mounted pins, so that the shell moves in 2 mm | 30 | Same doubt about travel |
| Windows in the pocket walls | 30 | The seal sits deep in the pocket, so water would reach the boards |
| Thinner graphite or fewer post layers | Under 15 | Graphite is a safety part |
| Thinner feed wires, no isolators, safety parts off the head | 5 to 90 | Refused: each weakens a safety path |
| 0.5 mm pocket walls, a flat 0.5 mm heat plate, spectacle temples, bone sound only, fixed leads, a counterweight | | Already tried and rejected in [lighter.md](../checks/lighter/lighter.md), [structure.md](../structure/structure.md) and [module-shape.md](../module-shape/module-shape.md) |

## 4. The sets together

![Mass and neck load of each build](builds.svg)

Turning force is for the helmet alone, sitting still, upright / 20° / 40° forward.

| Build | Nominal, kg | Likely | Lowest to highest | Balance point from the ear canals, mm | At the skull joint, N·m | At the base of the neck, N·m |
|---|---|---|---|---|---|---|
| Present design, everything on | 2.15 | 2.03 to 2.36 | 1.69 to 3.00 | 10 behind, 64 above | 0.17 / 0.85 / 1.42 | −0.05 / 1.46 / 2.80 |
| Present design, no goggles or cups | 1.95 | 1.85 to 2.15 | 1.56 to 2.68 | 15 behind, 72 above | 0.07 / 0.74 / 1.32 | −0.13 / 1.30 / 2.57 |
| **Set (a), everything on** | **1.97** | 1.87 to 2.17 | 1.56 to 2.77 | 9 behind, 65 above | 0.18 / 0.81 / 1.33 | −0.02 / 1.37 / 2.60 |
| Set (a), ear cups only | 1.91 | 1.81 to 2.10 | 1.52 to 2.67 | 13 behind, 67 above | 0.10 / 0.72 / 1.26 | −0.10 / 1.27 / 2.48 |
| **Set (a), no goggles or cups** | **1.78** | 1.69 to 1.95 | 1.43 to 2.45 | 14 behind, 74 above | 0.08 / 0.70 / 1.23 | −0.10 / 1.21 / 2.37 |
| **Set (b), everything on** | **1.79** | 1.69 to 1.99 | 1.37 to 2.59 | 9 behind, 63 above | 0.17 / 0.72 / 1.19 | −0.01 / 1.24 / 2.34 |
| Set (b), ear cups only | 1.72 | 1.62 to 1.92 | 1.33 to 2.48 | 13 behind, 65 above | 0.09 / 0.64 / 1.11 | −0.09 / 1.13 / 2.22 |
| Set (b), goggles only | 1.66 | 1.56 to 1.84 | 1.28 to 2.37 | 9 behind, 70 above | 0.15 / 0.70 / 1.17 | −0.02 / 1.17 / 2.23 |
| **Set (b), no goggles or cups** | **1.59** | 1.50 to 1.77 | 1.24 to 2.26 | 14 behind, 72 above | 0.07 / 0.62 / 1.09 | −0.09 / 1.07 / 2.11 |
| Set (b+), everything on | 1.70 | 1.61 to 1.89 | 1.31 to 2.46 | 9 behind, 66 above | 0.15 / 0.70 / 1.16 | −0.02 / 1.19 / 2.25 |
| Set (b+), no goggles or phones | 1.57 | 1.48 to 1.75 | 1.22 to 2.24 | 14 behind, 72 above | 0.07 / 0.61 / 1.07 | −0.09 / 1.06 / 2.08 |
| Set (b+), no mu-metal or coils: **not advised** | 1.53 | 1.44 to 1.71 | 1.17 to 2.23 | 9 behind, 64 above | 0.14 / 0.62 / 1.03 | −0.01 / 1.06 / 2.00 |

- **Balance stays inside the proposed 20 mm** in every build.
- **Set (b) with neither accessory cuts the 40° load by 23 %,** from 1.42 to 1.09 N·m. For comparison, a support arm taking 60 % of the weight cuts it by about 60 %. The arm stays a fallback.
- **The last row is a floor, not an option.** `OI-BIBEMF-04` gates taking out the mu-metal and `OI-BIBEMF-05` the coils.
- Every socket filled adds about 220 g to the present design (structure.md §8). No set then reaches 1.7 kg with everything on.
- Part positions are those of the 14 mm design. For 16 mm they move out by up to 2 mm, which I left out.

## 5. What to test, cheapest first

| # | Test | What it settles |
|---|---|---|
| 1 | The home weight test, as written in [weight-test-plan.md](../checks/weight/weight-test-plan.md) | **Whether 1.7 kg matters.** If 2.0 kg is easy for 30 minutes, set (a) is enough and no shield needs thinning. If only 1.7 passes, set (b) and session-only accessories are needed. It cannot tell 1.6 from 1.7 |
| 2 | Weigh a bought hard-hat suspension with its dial | The fit parts, the least certain large line |
| 3 | Add one foil landing and one 11 mm post to the three-socket sample | The post saving, and the most doubtful heat layer |
| 4 | Print one frame piece in PA12 with glass and weigh it, with its joints and screws | The frame and about 16 g of the missing parts |
| 5 | Two flat plates, 0.75 and 0.5 mm skins: weigh, press, and drop a small ball on each | The carbon skins, once someone sets a drop |
| 6 | One formed mu-metal dish in 0.1 and 0.2 mm, open side down, in a known field | The real dB lost. Do it before any coil design |

**The weight test plan does not need changing.** Its loads of 1.0, 1.4, 1.7 and 2.0 kg bracket every build I would propose, and its balance point is within a few millimetres of them. Two limits to remember: it is done sitting upright, so it says nothing about leaning forward, and its remark that goggles and cups bring the helmet to 2.3 kg is out of date.

## 6. Decisions for the principal

| # | Question | Recommendation |
|---|---|---|
| 1 | Set the 1.7 kg target for **what a session needs,** and keep the 2.0 kg ceiling for everything on? | Yes. Otherwise 1.7 kg costs sound quality and the owner's freedom to add tiles |
| 2 | Adopt set (a) as the design basis? | Yes, each once its owner agrees: Safety for the plug, EMC for the foil |
| 3 | Thin the mu-metal to 0.1 mm and its plastic to 0.15 mm? | Wait for tests 1 and 6. **Hold the coil design until then** |
| 4 | Thin the carbon skins to 0.5 mm? | Only after a drop is specified and test 5 passes |
| 5 | In-ear phones, or contacts in 20 sockets only? | No |

## 7. How sure I am

- **Present mass:** fair. The shell, frame and tiles come from geometry. The accessories, fit parts and coils, about 440 g together, have no design.
- **Set (a):** about even that at least 130 of the 172 g survives design (A).
- **Set (b):** the shell figures are plain geometry, so the grams are firm. What they cost in shielding and toughness is not known.
- **1.7 kg with nothing worn but the helmet, in set (b):** likely. **With everything on:** unlikely.

### Judgements used, for the register

Every "(A)" in §2 and §3; 125 g of fit parts, with 90 to 200 as limits; PA12 at 5,500 MPa when damp; 0.4 mm blanks; plug and halves moved, less 3 g for a clamp; 0.5 mm driver boards; in-ear set of 69 g, with 48 to 110; carbon at 10⁴ S/m; the low and high of every new line.

## 8. Sources

All were read as search extracts. The sites I tried to open are blocked by this session's network settings.

| # | Source | Read as |
|---|---|---|
| 1 | Hard-hat suspensions: [MSA Fas-Trac III](https://www.airgas.com/product/Safety-Products/Head%2C-Eye-%26-Face-Protection/Hardhat-Suspensions%2C-Parts-%26-Accessories/p/MSA816654) 103 g, [Klein Tools](https://www.kleintools.com/product/KHHSPN) 118 g, [Pyramex](https://www.pyramex.com/cdn/shop/files/HPT2R561_ProductSheet.pdf) 99 g | Search extract |
| 2 | PA12 with 30 % glass, [Vestamid L-GF30](https://materialdatacenter.com/ms/en/Vestamid/Evonik+Operations+GmbH/VESTAMID®+L-GF30+BK+E70285/da8c314c/656): 1.24 g/cm³, 6,800 MPa. No damp figure seen; 5,500 is mine | Search extract |
| 3 | [Grilamid LV-3H black](https://www.totalmateria.com/en-us/material/5000415): 105 to 120 MPa | Search extract |
| 4 | [Planar in-ear comparison](https://www.headphoneer.com/7hz-timeless-ii-vs-letshuoer-s12-ultra-comparison-reviews/): 5 g each; an earlier model is listed at 5.5 g | Search extract |
| 5 | [WE-FNCS nanocrystalline sheet](https://www.we-online.com/en/components/products/WE-FNCS), and [a patent's comparison](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9326432) that favours mu-metal | Search extract |

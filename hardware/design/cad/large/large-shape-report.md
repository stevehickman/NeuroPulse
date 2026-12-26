# The idealized large helmet

**Result: 216 mm long, 170 mm wide and 146 mm from ear canal to crown, all inside.** By calculation 99 % of the modelled adults get it on, and at least 97 % of
every main survey group. It holds 35 tiles of 40 mm with sensible spare room, on seven controller boards, or 41 with none. The fit and tile results use no helmet scan.

**Provisional:** a calculation from published head surveys. Nobody has tried it on.

![Dimensioned drawing](large-drawing.svg)

## 1. The shape

| Feature | Value |
|---|---:|
| Inside length, at the widest level | 216 mm |
| Inside breadth, at the widest level | 170 mm |
| Crown above the ear canal | 146 mm |
| Widest level above the ear canal | 42.3 mm |
| Edge above the ear canal: brow, over the ear, back | 42.3, 30 and 0 mm |
| Inner face | about 740 cm² |
| Outside, with a 29.5 mm stack (`hardware.md` §8) | about 275 × 229 mm |

The outline is a rounded oval, |x/108|^2.4 + |y/85|^2.4 = 1, with a dome above it. That is the head model of the fit study, so the inside is simply a large head with a little room.
The edge follows the brow, passes over the ears and drops to the back of the skull.

## 2. Why this size

I tried 24 sizes, then 25 more round the best, against modelled adults from six surveys (US Army, US civilian and Chinese men and women). The rule was the smallest size
that lets in at least 97 % of every group with flattened hair, and 95 % overall with 3 mm of hair.

- **Shorter than 216 mm** shuts out long-headed men: at 215 mm, 94 % of US Army men get in.
- **Narrower than 170 mm** costs people with thicker hair: at 169 mm, 93 % get in with 3 mm of hair, against 95 %.
- **Larger** only loosens it. At 224 × 174 mm everyone gets it on, but tiles sit close on 34 % of people, against 69 % here.
- **Outline 2.4** is the shape of a median head. A squarer outline (2.7) lets in 1 point more, but tiles sit close on only 49 %.

Against the "large" of the earlier two-size study (214 × 167 mm), 99 % get in instead of 96 %, and tiles sit as close.

## 3. Fit

| Percent of adults | All | Lowest main group |
|---|---:|---:|
| Goes on | 99 | 97 (US Army men) |
| Goes on, and the dial, bridge and padding take up the slack | 85 | 43 (Chinese women) |
| Tiles close (three quarters of the tile face within 12 mm) | 69 | 33 (Chinese women) |
| All nine EEG sites, with today's 12 mm electrodes | 43 | 2.5 (Chinese women) |

The average tile gap is 7.9 mm: 11.2 at the front, 3.7 at the crown, 6.9 at the sides and 8.7 at the back.

- **It meets the 75 % target for going on and for taking up slack. It does not for close tiles** (69 %), and small heads are served poorly. Only a second, smaller size fixes that.
- **Hair matters more than any other input:**

| Hair or liner | Goes on | Lowest main group |
|---|---:|---:|
| 1.3 mm (flattened) | 99 % | 97 % |
| 3 mm | 95 % | 88 % |
| 5 mm | 83 % | 68 % |
| 10 mm (thick or braided) | 27 % | 7 % |

- **Check groups, not used for sizing:** US Black men 95 %, Black women 98 %, Hispanic men and women 100 %, SizeChina men 94 % and women 100 %. The Korean scan sample is the
  exception, at 61 % of men and 84 % of women. It was measured over hair or a cap and includes children, so I treat it as a stress case, not a target.
- **Changing the head model** (height, widest level, crown shape, how the dimensions vary together) moves "goes on" by 1 point at most.
- **Tilt matters.** If the helmet could not tilt on the head, "tiles close" would fall from 70 to 24 %. The fit system must allow it.

## 4. The EEG net

The soft net sits between scalp and shell, so it needs room at each electrode.

| Electrode thickness | Net has room, and the helmet still reaches the forehead and the back of the head | Average tile gap |
|---|---:|---:|
| 4 mm | 94 % | 8.5 mm |
| 7 mm (`NET-CAD-01` today) | 47 % | 10.2 mm |

**A close-fitting shell needs electrodes about 4 mm thick.** The earlier net figures (94 to 98 %) did not ask whether the helmet still reached the forehead and back once raised.
The other way out is a pocket in the shell at each site, but the sites move between heads. I have not tested pockets.

## 5. Tiles

| | With spare room | No spare room |
|---|---:|---:|
| Fullest layout found | 36 | 41 |
| **Layout proposed, in tidy boards** | **35** | 40 |
| Controller boards | 7 | 8 |
| Scalp under a tile, median head | 70 % | 78 % |
| Largest hole between tiles | 29 mm | 24 mm |

- "Spare room" is 1 mm between tiles, 5 mm at the edge, and a 60 × 20 mm strip front and back for the fit parts. All three are my assumptions.
- **The present tile curve (87 mm) still works:** at a tile's corners it is 0.9 mm off the shell typically and 2.3 mm at worst.
- The longest board group is 130 mm, against 122.2 in the documents.
- Tiles cover F3 and F4 on a median head and no EEG site on a large one, so EEG should come from the net.
- Drawings: [35 tiles](layout-allowances.svg), [40 tiles](layout-none.svg). Zones have not been assigned.

## 6. How far to trust this

| Point | Status |
|---|---|
| "Goes on" | Agrees with a hand check: 216 mm less hair admits heads up to 213.4 mm, which is 97.7 % of US Army men; the model gives 97.5 % |
| Head surveys | Working adults and soldiers from the US and China. Older adults, Africa, South Asia, Latin America and Europe are missing |
| Head shape | A smooth, symmetric oval. Real heads are often wider behind the ears and can be flat at the back, which would lower the figures |
| Edge line | Assumed ear and skull-back positions. Goggles, ear cups and glasses were not checked |
| Outside size | Uses the existing stack thickness, not a design |

Values with no source: ear-top height, skull-back position, side taper, the 97 % and 95 % targets, the 75 %-within-12 mm test, and the three spare-room figures.
They need rows in `docs/status/unjustified-choices.md` before they enter a controlled document.

**Best next check:** print [large-trial-shell.stl](large-trial-shell.stl) and try it on people. Its inside is the designed face; the 3 mm wall is only for the trial. It measures 222 × 176 × 150 mm.

## 7. Files

| File | What it is |
|---|---|
| [shape.ts](shape.ts) | The shape, the edge and the size sweep |
| [large-shape.json](large-shape.json) | Dimensions, edge and section curves for CAD |
| [large-trial-shell.stl](large-trial-shell.stl), [export.ts](export.ts) | Printable trial shell, and the script that makes and checks it |
| [fit.ts](fit.ts), [fit.json](fit.json) | Fit results |
| [tiles.ts](tiles.ts), [tiles.json](tiles.json) | Tile layouts and socket positions (proposal only) |

Run each script with `--check` to confirm it reproduces. A STEP file is not made yet; it needs the CAD tool to be chosen (plan Phase 4).

# Does the helmet fit 75 % of adult heads? (G3)

**The present shell meets the 75 % requirement in every main group only if "fits" means that the head goes in.** By my model 98 % of adults get their head in far enough, and
the worst main group is US Army men at 92 %. If the shell must also stay within the fit system's stated front-to-back adjustment, the figure is
83 % overall but only 40 % of Chinese women. It is **not** met when the sides must be taken up too (26 %), when all nine EEG sites must be
in reach (20 %; 88 % for the eight T1 sites without Oz), or when most tiles must sit within 12 mm of the scalp (4 %). The shell is **slightly short for long
heads and too wide for nearly everyone**, so a uniform enlargement makes the fit worse, not better.

**The "goes in" result for men is not secure.** It depends on an inside length of about 218 mm from one scan. If the helmet is as short as its published size or the
earlier scan suggests, only 50 to 53 % of US Army men get in (83 to 84 % of all adults). Measuring the inside length and breadth with calipers settles this and is the first thing to do.

2026-12-25. Program plan session G3, T1 scope. **Provisional:** a calculation from published averages and one scan, with no head tried in a helmet.
Figures come from [headfit.json](headfit.json), written by `bun hardware/design/checks/headfit.ts` in about 50 s; add `--check` to confirm they reproduce.
Shell surface: `cad/skeleton/surface.json`, sha256 starting `b2eaa439ef7d`.

## 1. What "fits" means here

Each test is reported alone. A person counts once, on their own length, breadth, height and circumference together. All figures assume the best possible seating, so they are upper limits.

| Test | Passes when | Where the limit comes from |
|---|---|---|
| T1 goes in | The shell comes down past Fpz in front and Oz behind by one pod radius (5.7 mm) before it touches the head | Needed for a whole pod to sit on the shell at those sites; pod size from `NP-HW-EEGNET-001` §1.4 |
| T2a stated range | T1, circumference 52 to 62 cm, and front plus rear gap no more than 35.9 mm | `hardware-detail.md` §4.4: 5-position bridge in 5 mm steps (20 mm), and a dial with 10 cm of range (15.9 mm of radius) |
| T2b and sides | T2a, and side gap no more than 15.9 mm each side | **My reading.** No document says what takes up slack at the sides |
| T3 nine EEG sites | T1, and Fp1, Fp2, F3, F4, C3, C4, P3, P4 and Oz all covered and within 12 mm | Pod travel ±12 mm, §4.4. I give the pod all 12 mm inward |
| T4 tiles close | T1, and at least 75 % of the scalp-facing tile face within 12 mm | 12 mm borrowed from pod travel. **The 75 % share is my choice** |

T1, T2 and T4 use the seating with the smallest average gap. T3 uses the seating that reaches the most EEG sites. **They are different seatings.** Seated for the tiles,
the present shell reaches 7.5 of 9 sites on average, against 8.0 when seated for EEG.

## 2. Results for the present shell

Percent of each group that passes:

| Group | T1 goes in | T2a stated range | T2b and sides | T3 nine EEG sites | Eight T1 sites | T4 tiles close |
|---|---:|---:|---:|---:|---:|---:|
| US Army men | 92 | 92 | 42 | 52 | 82 | 5 |
| US Army women | 100 | 94 | 8 | 9 | 83 | 1 |
| US civilian men | 93 | 93 | 33 | 43 | 83 | 6 |
| US civilian women | 100 | 91 | 6 | 8 | 88 | 0 |
| Chinese men | 100 | 87 | 58 | 8 | 100 | 12 |
| Chinese women | 100 | 40 | 12 | 0 | 90 | 3 |
| Korean men (scan) | 88 | 80 | 70 | 33 | 85 | 32 |
| Korean women (scan) | 99 | 83 | 61 | 17 | 90 | 16 |
| US Black men | 88 | 88 | 33 | 36 | 66 | 4 |
| US Black women | 98 | 93 | 7 | 7 | 75 | 2 |
| US Hispanic men | 98 | 95 | 42 | 35 | 93 | 6 |
| US Hispanic women | 100 | 86 | 6 | 2 | 90 | 0 |
| SizeChina men | 100 | 87 | 59 | 17 | 98 | 16 |
| SizeChina women | 100 | 60 | 17 | 1 | 97 | 3 |
| **Pooled, six main groups** | **98** | **83** | **26** | **20** | **88** | **4** |

The pool counts the six main groups equally, and is not a world population. The rows below them are cross-checks and are not in the pool. The Korean scan sample includes
children and was scanned over hair or a cap, so treat it as a stress case. With 120 calculated people per group, sampling adds about ±3 points
to a group. The scan and model errors in section 6 are much larger.

- **Worst served for getting in:** men with long heads. US Army men are lowest in the pool (92 %). US Black men and the Korean scan men are at 88 %.
- **Worst served for closeness:** women. Chinese women are worst on front-to-back slack (40 %) and on nine EEG sites (0 %). US civilian women are worst at the sides (6 %) and on tiles (0 %).
- **Eight T1 sites without Oz:** every main group passes 75 %, the lowest being US Army men (82 %). US Black men do not (66 %), and US Black women are on the line (75 %).

## 3. Where the gap is

### 3.1 EEG sites

Gap in mm from the scalp to the shell, in the seating that reaches the most sites. The limit is 12 mm.

| Head | Goes in | Sites in reach, best for EEG | Same, best for tiles | Fp1/2 | F3/4 | C3/4 | P3/4 | Oz | Cz |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| small: US Army women, 5th percentile | yes | 8 of 9 | 6 of 9 | 11.8 | 10.7 | 11 | 4.8 | 19.2 | 5.3 |
| small: Chinese women, 5th percentile | yes | 8 of 9 | 6 of 9 | 11.5 | 6.5 | 9.6 | 6.4 | 31.5 | 1.8 |
| median: US Army women | yes | 8 of 9 | 8 of 9 | 11.3 | 9.4 | 9.5 | 2.4 | 15.6 | 5.8 |
| median: US Army men | yes | 9 of 9 | 8 of 9 | 9.3 | 9.4 | 8.1 | 2.8 | 11.8 | 5.6 |
| median: Chinese men | yes | 8 of 9 | 8 of 9 | 12 | 9.6 | 7.3 | 2.6 | 18.1 | 4.8 |
| large: US Army men, 90th percentile | yes | 5 of 9 | 3 of 9 | 11.7 | 16.3 | 14.7 | 7.3 | 1.5 | 16.2 |
| large: US Army men, 95th percentile | **no** | 2 of 9 | 2 of 9 | off the edge | 20.5 | 18.7 | 9.7 | off the edge | 23.4 |

Percentile heads take every dimension at that percentile together, which is rarer than the percentile itself.

Percent of people for whom each site is in reach:

| Group | Fp1/2 | F3/4 | C3/4 | P3/4 | Oz |
|---|---:|---:|---:|---:|---:|
| US Army men | 92 | 82 | 84 | 92 | 61 |
| US Army women | 98 | 96 | 85 | 100 | 21 |
| US civilian men | 93 | 86 | 83 | 93 | 52 |
| US civilian women | 99 | 99 | 89 | 100 | 13 |
| Chinese men | 100 | 100 | 100 | 100 | 8 |
| Chinese women | 94 | 100 | 96 | 100 | 0 |
| **Pooled** | **96** | **94** | **90** | **98** | **26** |

- **Oz is the site that fails.** It is within 12 mm for only 26 %, because a head that is short for this shell leaves its spare length at the back. Oz is the electrode the light-flash seizure cut-off relies on
  (CLAUDE.md §4.2), so this matters beyond EEG quality.
- **Fp1 and Fp2 pass with almost nothing in hand** (median 11.5 mm). Moving the head 5 mm from the best position drops the average from 8.0 sites to 5.6.
- This assumes a pod can be put exactly at each site. Whether one shell can place all sites correctly is a separate question in `NP-HW-EEGNET-001`.

### 3.2 Regions and sockets

Average gap in mm, in the seating closest for the tiles:

| Head | Front | Crown | Sides | Rear | Mapped sockets within 12 mm | Largest socket gap |
|---|---:|---:|---:|---:|---:|---:|
| small: US Army women, 5th percentile | 15.9 | 5.9 | 15.5 | 12.3 | 25 of 54 | 28.7 |
| small: Chinese women, 5th percentile | 16.5 | 4.7 | 15.5 | 15.2 | 24 of 55 | 36.2 |
| median: US Army women | 10.8 | 4.5 | 13.5 | 11.4 | 36 of 63 | 24.6 |
| median: US Army men | 13.1 | 5.9 | 12.5 | 8 | 39 of 66 | 23.8 |
| median: Chinese men | 9.5 | 2.9 | 10.3 | 14.2 | 39 of 66 | 27.1 |
| large: US Army men, 90th percentile | 17 | 14.8 | 14.6 | 6.5 | 28 of 67 | 23.4 |

- **The worst sockets are along the sides and low at the back.** Socket 24, low on the right side, averages 23 mm off, and 74, low at the back, 22 mm (36 mm on the small Chinese woman).
  Next come the side sockets 26, 18, 41 and 34 at 18 to 19 mm. The best, 46, 47 and 45 at the rear of the crown, are at 4 to 5 mm.
- On an average person 35 of the 63 mapped sockets facing the scalp are within 12 mm.
- 13 of the 80 mapped sockets are below the real edge of the bowl, so they are not counted (`surface-report.md` §6.3). The appendix lists the rest.
- Region averages for all adults: front 12.4, crown 5.3, sides 12.9, rear 11.8 mm.

## 4. Other shell sizes and shapes

One table for closeness against tile count. All columns are the pooled percentage unless they say otherwise.

| Shell | Inside length × breadth (mm) | T1 worst group | T1 | T2a | T2b | T3 | Eight T1 sites | T4 | Mean gap (mm) | Scalp face (cm²) | Tiles, no gaps | Tiles at 80 % cover | Tile face within 12 mm (cm²) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Present inner face | 218 × 186 | 92 (Army men) | 98 | 83 | 26 | 20 | 88 | 4 | 11.1 | 765 | 55 | 44 | 419 |
| 4 % smaller all round | 209 × 178 | 52 (Army men) | 79 | 73 | 51 | 36 | 73 | 23 | 9.7 | 705 | 50 | 40 | 461 |
| 4 % larger all round | 226 × 193 | 100 (Army men) | 100 | 66 | 4 | 4 | 84 | 0 | 12.8 | 828 | 59 | 47 | 380 |
| 8 % larger all round | 235 × 201 | 100 (Army men) | 100 | 49 | 0 | 0 | 66 | 0 | 14.6 | 892 | 64 | 51 | 342 |
| 4 % longer only | 226 × 186 | 100 (Army men) | 100 | 55 | 19 | 6 | 92 | 2 | 12 | 783 | 56 | 45 | 398 |
| 8 % narrower only | 218 × 171 | 82 (civilian men) | 94 | 74 | 71 | 22 | 91 | 49 | 9.2 | 723 | 52 | 41 | 508 |
| 6 % lower only | 218 × 186 | 89 (Army men) | 97 | 76 | 24 | 19 | 86 | 4 | 11.5 | 726 | 52 | 41 | 395 |
| 4 % longer, 6 % narrower | 226 × 175 | 100 (Army men) | 100 | 52 | 46 | 7 | 97 | 23 | 10.3 | 751 | 54 | 43 | 472 |
| The same, if the earlier scan has the true size | 216 × 179 | 87 (civilian men) | 95 | 83 | 59 | 25 | 90 | 24 | 9.9 | 740 | 53 | 42 | 467 |
| The same, if the published size is true | 217 × 172 | 82 (civilian men) | 94 | 77 | 72 | 24 | 91 | 46 | 9.3 | 725 | 52 | 41 | 503 |
| Head-shaped, one size, around the 97th percentile | 211 × 167 | 84 (Army men) | 94 | 88 | 88 | 54 | 79 | 73 | 7.5 | 725 | 52 | 41 | 568 |
| Head-shaped, one size, 99th percentile length, 97th breadth and height | 214 × 167 | 91 (Army men) | 96 | 85 | 85 | 44 | 74 | 67 | 8 | 735 | 53 | 42 | 552 |
| Head-shaped, one size, around the 90th percentile | 205 × 163 | 59 (Army men) | 80 | 77 | 77 | 59 | 72 | 73 | 6.4 | 686 | 49 | 39 | 592 |
| Head-shaped, two sizes (60th percentile, and 99th length with 97th breadth) | 195 × 156 and 214 × 167 | 91 (Army men) | 96 | 91 | 91 | 71 | 85 | 87 | 6.5 | 620 and 735 | 44 and 53 | 35 and 42 | 591 |
| Present inner face, front and back swapped | 218 × 186 | 97 (Army men) | 99 | 73 | 23 | 30 | 70 | 15 | 10.4 | 745 | 53 | 43 | 436 |

Tile counts are area only, at 13.86 cm² per 40 mm tile. Real packing gives fewer; that is session G2's job. "Head-shaped" shells follow an average large head with room for flattened hair only, and end at the
brow, the top of the ears and the back of the skull. Their areas are therefore less certain than those of the stretched shells. Inside sizes are at the widest level. For two sizes, each person gets the small shell if it goes on
(32 % do), otherwise the large one.

- **Uniformly larger is the wrong direction.** 4 % larger gets everyone in and adds about 4 tiles by area, but the area that is actually within 12 mm falls from 419 to 380 cm².
- **Closeness and tile count pull against each other only weakly.** The best option for closeness has about 4 % less face than today in its large size, yet about 40 % more face within 12 mm.
- **No shell here holds 80 tiles.** They need 1,108.5 cm²; the largest tested has 892.
- **4 % longer and 6 % narrower** is the one change that gets everyone in while also bringing the shell closer. It reaches the eight T1 sites for 97 %. It needs more front-to-back take-up than §4.4 states: 52 % are inside the stated range, 85 % with 10 mm more and 94 % with 15 mm more.
  If the scan is wrong and the helmet is really shorter, at least 82 % of every main group still gets in, against 50 to 53 % of US Army men for the present shell.
  Its cost is Oz: the extra length makes that gap larger on short heads, and T3 falls from 20 % to 7 %.
- **Two head-shaped sizes** give the closest fit: T2b 91 %, T4 87 %. T3 reaches 71 %, still short of 75 %, held down by Chinese men (35 %) and women (49 %). Their large size fits 91 % of US Army men, so it would need to be a little longer.

## 5. What size and shape do to each modality

Direction only; session G4 puts numbers on what a gap costs.

| Modality | Effect of a looser or differently shaped shell |
|---|---|
| Scalp light (PBM) | Light spreads and reflects across a gap, so dose at the scalp falls and varies between people. Sides, front and rear are worst here |
| EEG | Decided by pod travel. Oz fails first, then C3/C4 and F3/F4 on large heads. A longer shell makes Oz worse on short heads |
| tACS and tDCS | Need contact like EEG, and the current goes where the electrode is, so a shift in seating moves the target |
| Visual | Front-edge height and tilt set where the goggles sit. Not modelled |
| Audio, ear clip | Depend on the ear cut-outs. Ear position was not checked against them |
| Shielding, field-cancelling coils | A larger shell moves coils and openings further from the head. Not modelled |

## 6. How far to trust this

### 6.1 Checks against known answers

| Check | Known | Model |
|---|---:|---:|
| sphere in sphere, 0 deg from the contact (exact formula) | 0 | 0 |
| sphere in sphere, 30 deg from the contact (exact formula) | 3.3 | 3.3 |
| sphere in sphere, 60 deg from the contact (exact formula) | 11.7 | 11.7 |
| nearest-point routine on a head (brute force) | 35.3 | 35.3 |
| ear-to-ear arc, US civilian men (measured with a tape, NIOSH survey) | 350.7 | 349.6 |
| ear-to-ear arc, US civilian women (measured with a tape, NIOSH survey) | 339.3 | 336.9 |
| glabella-inion arc, Korean men 2004 (published mean) | 305.7 | 354.8 |
| the same, but to the rearmost point of the head (if the survey ended there) | 305.7 | 312 |
| ear-to-ear arc, Korean men (scan) (published mean) | 376.9 | 367.7 |
| ear-to-ear arc, Korean women (scan) (published mean) | 367.4 | 359.6 |

The gap calculation is exact on spheres, and the ear-to-ear arcs agree within 1 % for US civilians and 2 to 3 % for the Korean scans. **One check disagrees by 49 mm.** The front-to-back arc the Korean 2004 survey
reports from glabella to inion is 305.7 mm, against 354.8 in the model. Measured to the *rearmost point* of the head instead, the model gives 312 mm, so the survey may have stopped there, but the paper does not let me confirm it.
If the survey is right as labelled, the inion and Oz sit higher than I assume, and the Oz and T1 results would change.

### 6.2 What moves the answer

Present shell, 40 people per group. Percent, pooled unless marked.

| Change | T1, US Army men | T1 | T2a | T2b | T3 | T4 | Mean gap (mm) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Base case | 93 | 98 | 82 | 25 | 21 | 5 | 11.1 |
| Scan 2 % too large (shell really smaller) | 78 | 92 | 83 | 42 | 29 | 14 | 10.4 |
| Scan 2 % too small (shell really larger) | 100 | 100 | 78 | 13 | 8 | 0 | 11.9 |
| Shell as the earlier scan measured it (272 x 234 outside) | 50 | 83 | 81 | 10 | 25 | 5 | 11.2 |
| Shell at the published size (273 x 226 outside) | 53 | 84 | 82 | 35 | 36 | 10 | 10.3 |
| Scan 4 % too large (shell really smaller) | 53 | 80 | 75 | 50 | 36 | 22 | 9.8 |
| Scan 4 % too small (shell really larger) | 100 | 100 | 65 | 3 | 4 | 0 | 12.8 |
| 3 mm of hair or liner instead of 1.3 | 80 | 94 | 78 | 23 | 7 | 1 | 12.2 |
| 5 mm | 58 | 84 | 66 | 17 | 0 | 0 | 13.7 |
| 10 mm (thick hair, braids or a pad) | 8 | 32 | 10 | 1 | 0 | 0 | 17.7 |
| Every head 6 mm lower | 93 | 98 | 87 | 28 | 22 | 9 | 10.8 |
| Every head 6 mm taller | 88 | 97 | 80 | 25 | 20 | 5 | 11.4 |
| Widest plane lower on the head (0.24) | 95 | 98 | 73 | 23 | 18 | 3 | 11.5 |
| Widest plane higher (0.34) | 93 | 98 | 90 | 29 | 15 | 5 | 11 |
| Squarer crown (exponent 2.3) | 85 | 95 | 77 | 22 | 20 | 5 | 10.9 |
| No correlation between dimensions | 95 | 98 | 82 | 26 | 18 | 5 | 11.2 |
| Correlation 0.5 between dimensions | 90 | 97 | 83 | 25 | 21 | 5 | 10.9 |
| Head seated 10 mm lower | 93 | 98 | 88 | 26 | 0 | 0 | 15.3 |
| Head seated 5 mm forward of best | 93 | 98 | 84 | 28 | 0 | 3 | 12.7 |
| Front edge allowed below the brow | 93 | 98 | 68 | 22 | 19 | 13 | 10.6 |
| No tilt allowed | 88 | 97 | 65 | 20 | 11 | 2 | 13.2 |
| Tilt fixed at 10 degrees, front up | 13 | 28 | 24 | 5 | 1 | 2 | 11.2 |

- **Shell size matters most.** The rows "earlier scan" and "published size" scale this shell by the ratio of the outside sizes. That treats the outside difference as an inside one, which is an assumption.
- **A liner or thick hair matters next.** At 5 mm only 58 % of US Army men get in, and nobody has all nine sites in reach. No liner thickness is in the documents I read.
- **Head height, head shape and correlation matter little** for getting in. The share changes by 8 points at most for US Army men.
- **Seating matters a great deal for EEG.** 10 mm too low leaves 2 of 9 sites. A 10° front-up tilt leaves the forehead bare and only 28 % pass T1.
- **Front and back may be swapped in the scan** (`surface-report.md` §2.4). Swapped, T1 is 99 % and T2a 73 %, but only 70 % reach the eight T1 sites. The main conclusions hold.

### 6.3 What the model leaves out

- Heads are smooth and symmetric. Flat backs, brow ridges and asymmetry are missing, and they would lower every figure.
- Survey sizes are treated as normally distributed. I found no table of how head length, breadth and height vary together, so I assumed a correlation of 0.2 between length and breadth and 0.15 with height, and tested 0 and 0.5.
- Head height was measured only for the US Army and Korean groups. For US civilians and Chinese it is solved from the ear-to-ear arc. For the Black and Hispanic subgroups it is borrowed from the US Army.
- Ears, jaw, glasses, neck and comfort pressure are not tested.
- The populations are working adults and soldiers in three countries. Older adults, and Africa, South Asia, Latin America and Europe, are not covered.

Assumed values with no source are the inion position, the side taper, the ear-top height, the two correlations, and the T2b and T4 limits. They need rows in `docs/status/unjustified-choices.md` if this work is merged (CLAUDE.md §19).

## 7. Sources

Mean / standard deviation in mm, as used:

| Group | n | Length | Breadth | Circumference | Height above the ear | Height from |
|---|---:|---:|---:|---:|---:|---:|
| US Army men | 4082 | 199.5 / 7 | 154.3 / 5.5 | 574.4 / 16 | 131.1 / 6.2 | measured |
| US Army women | 1986 | 189.8 / 7.4 | 147.8 / 5.2 | 561.1 / 19.4 | 126.5 / 6.5 | measured |
| US civilian men | 2544 | 197.3 / 7.4 | 153 / 6 | 575.7 / 17.1 | 131.7 / 6.2 | solved from the ear-to-ear arc |
| US civilian women | 1453 | 187.5 / 7.2 | 146.8 / 5.6 | 554.9 / 17.8 | 127.9 / 6.5 | solved from the ear-to-ear arc |
| Chinese men | 2026 | 185.7 / 5.8 | 157.2 / 5.3 | 567 / 13.6 | 134.5 / 6.2 | solved from the ear-to-ear arc |
| Chinese women | 974 | 176.7 / 7.5 | 150.5 / 7.1 | 546.2 / 17.2 | 129.3 / 6.5 | solved from the ear-to-ear arc |
| Korean men (scan) | 1605 | 194.6 / 9.2 | 165.4 / 8.8 | 586 / 21.5 | 136 / 9.8 | measured |
| Korean women (scan) | 1463 | 188.1 / 9.4 | 159.6 / 8.9 | 563.6 / 18.9 | 133.9 / 7.9 | measured |
| US Black men | 634 | 199.1 / 7.18 | 153.34 / 6.07 | 580.2 / 18.93 | 131.1 / 6.2 | borrowed from the US Army survey |
| US Black women | 589 | 189.97 / 6.93 | 146.69 / 5.68 | 567.88 / 22.15 | 126.5 / 6.5 | borrowed from the US Army survey |
| US Hispanic men | 412 | 193.23 / 7.52 | 153.56 / 5.98 | 569.51 / 16.4 | 131.1 / 6.2 | borrowed from the US Army survey |
| US Hispanic women | 126 | 184.72 / 7.01 | 146.76 / 5.49 | 554.04 / 18.81 | 126.5 / 6.5 | borrowed from the US Army survey |
| SizeChina men | 783 | 188 / 7 | 158 / 7 | 565 / 16 | 134.1 / 6.2 | solved from the arc of the China 2006 survey |
| SizeChina women | 780 | 180 / 7 | 151 / 6 | 546 / 14 | 129 / 6.5 | solved from the arc of the China 2006 survey |

| Source | Used for |
|---|---|
| [ANSUR II, NATICK/TR-15/007](https://tools.openlab.psu.edu/publicData/ANSURII-TR15-007.pdf), tables 45–47 and 82 | US Army. Women's braids are included where worn |
| [NIOSH survey, Anthrotech report](https://nap.nationalacademies.org/resource/11815/Anthrotech_report.pdf), tables 8 and 11; [Zhuang & Bradtmiller 2005](https://stacks.cdc.gov/view/cdc/190020) | US civilians and subgroups |
| [Du et al. 2008](https://stacks.cdc.gov/view/cdc/189638), table 5 | Chinese workers |
| [Ball et al. 2012, SizeChina](https://proc.3dbody.tech/papers/A2012/a12101_07ball.pdf), tables 1–2 | Second Chinese sample |
| [Park et al. 2021](https://koreascience.kr/article/JAKO202107749947394.pdf), tables 4–5 | Korean 3D scans; also the height of the widest level |
| [Ahn & Suh 2004](https://www.koreascience.or.kr/article/CFKO200436036090484.pdf) | Front-to-back arc check |
| [Verwulgen 2016](https://proc.3dbody.tech/papers/2016/16182verwulgen.pdf) | Flattened hair, 1.3 mm. A pilot on a manikin with wigs, not people |
| [Shah 2018](https://proc.3dbody.tech/papers/2018/18114shah.pdf) | Length and breadth nearly uncorrelated, but only 30 people per sex |

Not reachable: the Japanese AIST tables, the 1988 US Army report, and RAF report R&M 3773.

### Raw data worth approving

I downloaded nothing. **ANSUR II, `ANSUR II MALE Public.csv` and `ANSUR II FEMALE Public.csv`**, from [the Penn State OPEN Design Lab](https://www.openlab.psu.edu/ansur2/), about 3 MB together, hold each person's own
combination of sizes. They would replace the assumed correlations for the US Army groups. They would not settle the shell's true size, which matters more. The
[NIOSH digital headforms](https://www.cdc.gov/niosh/data/datasets/rd-10130-2020-0/default.html) would replace my smooth head shape; I did not find their size.

## 8. What a physical fitting trial must settle

Do these in order. The first two need only the reference helmet.

1. **Inside size with calipers.** Expected 213 × 187 mm at 45 mm above the table and 218 × 186 mm at 60 mm, crown 146 mm up. At about 208 mm long instead of 218, only half of US Army men get in.
2. **Which end is the front.**
3. **Liner and hair.** The real thickness of everything between shell and scalp, and hair from shaved to thick curls and braids.
4. **What takes up the sides.** Nothing documented does, and the gap averages 18 mm a side at the widest level.
5. **Seating repeatability.** Whether people put it on within 5 mm and a few degrees each time.
6. **Oz and Fp1/Fp2 contact**, measured with pods at real travel.
7. **Who to include:** at least men with heads over 205 mm long, women with heads under 175 mm long, wide round heads, and people with thick or braided hair. Record length, breadth, height, circumference and gap at each site.

## 9. Recommendations (the principal decides)

- **Recommendation: measure the inside of the helmet before choosing a size.** A few minutes with calipers removes the largest uncertainty in this report.
- **Recommendation: do not simply enlarge the shell.** If one size is kept, start from about 4 % longer and 6 % narrower (about 226 × 175 mm inside). It passes everyone on T1 and still does well if the scan is wrong. Give it about
  15 mm more front-to-back take-up, some take-up at the sides, and more pod travel at Oz.
- **Recommendation: if tiles must sit close, plan two head-shaped sizes**, near 195 × 156 and a little over 214 × 167 mm. Only this option meets 75 % on T4. It would reopen the one-size decision in CLAUDE.md §4.4 and add tooling and stock.
- **Recommendation: size the tile array to about 750 cm² of face at most**, whichever is chosen. 80 tiles of 40 mm do not fit any shell here.
- **Decide which "fits" the 75 % applies to.** I suggest T1, T2b and the eight T1 sites plus Oz. No option here passes all of those yet; Oz is what fails.

## Appendix: gap at every mapped socket, present shell

In mm, seated for the tiles. A dash means the socket faces no scalp on that head. Sockets missing from the list are below the bowl edge.

| Socket | Small Army woman | Small Chinese woman | Median Army woman | Median Army man | Median Chinese man | Large Army man (90th) |
|---|---:|---:|---:|---:|---:|---:|
| 2 | 12.2 | 17.3 | 5.2 | 3.8 | 4.4 | 4.4 |
| 5 | 16 | 19.1 | 9.4 | 9.9 | 8.1 | 10.9 |
| 6 | 13.6 | 18.2 | 6.8 | 6.2 | 6 | 7.2 |
| 7 | 16.2 | 20.5 | 10 | 9.8 | 9.2 | 11.9 |
| 8 | 17 | 19.9 | 10.7 | 11.5 | 9.4 | 12.9 |
| 11 | 21.2 | 22.4 | 15 | 16.3 | 12.8 | 17 |
| 12 | 18 | 20.1 | 12.8 | 14.6 | 11.7 | 18.8 |
| 13 | 11.4 | 14.5 | 6.9 | 7.7 | 6 | 13.9 |
| 14 | 16.8 | 18.7 | 12 | 13.9 | 10.9 | 18.9 |
| 15 | 21.5 | 22.3 | 15.7 | 17.4 | 13.5 | 18.8 |
| 18 | 21.6 | 20.6 | 17.1 | 18.9 | 13.9 | 21.3 |
| 19 | 10.8 | 9.7 | 7.2 | 10.2 | 4.9 | 16.8 |
| 20 | 8 | 7.8 | 4.9 | 7.4 | 3 | 16.5 |
| 21 | 8 | 8 | 4.9 | 7.3 | 3.1 | 16.5 |
| 22 | 9.9 | 8.7 | 6.4 | 9.4 | 4.2 | 16.5 |
| 23 | 20.2 | 19 | 15.9 | 17.7 | 12.6 | 20.6 |
| 24 | – | 27.2 | – | 23.8 | 19.1 | 23.4 |
| 26 | 22.4 | 21.5 | 18.3 | 18.2 | 14.1 | 19.4 |
| 27 | 12.2 | 11 | 9.1 | 10.4 | 5.8 | 16 |
| 28 | 7.3 | 5.5 | 4.9 | 7.6 | 2.3 | 17 |
| 29 | 6.5 | 4.8 | 4.6 | 7 | 2.1 | 17.9 |
| 30 | 7.1 | 5.2 | 4.8 | 7.5 | 2.2 | 17.5 |
| 31 | 10.9 | 9.7 | 8 | 9.5 | 4.8 | 15.7 |
| 32 | 21.3 | 20.4 | 17.4 | 17.3 | 13.2 | 19 |
| 34 | 22.7 | 22.8 | 18.7 | 16.2 | 14.2 | 15.8 |
| 35 | 18.2 | 18.1 | 15.4 | 14.2 | 11.7 | 17.9 |
| 36 | 10.8 | 9.9 | 9.2 | 9.5 | 6.3 | 17.7 |
| 37 | 6.8 | 4.9 | 5.9 | 7.7 | 3.7 | 19.1 |
| 38 | 6.2 | 4.1 | 5.3 | 7.2 | 3.1 | 18.9 |
| 39 | 10 | 8.9 | 8.6 | 9.2 | 5.9 | 18.2 |
| 40 | 16.3 | 16.2 | 13.9 | 12.9 | 10.3 | 17.4 |
| 41 | 22.7 | 22.8 | 18.7 | 16.3 | 14.2 | 16.1 |
| 42 | – | – | – | – | – | 12.1 |
| 43 | 21 | 21 | 17.5 | 15.1 | 13.7 | 15.5 |
| 44 | 9.7 | 9.1 | 8.2 | 7.5 | 5.7 | 13.4 |
| 45 | 3.4 | 2.2 | 3.3 | 4.2 | 2 | 14.7 |
| 46 | 1.9 | 2 | 1.9 | 2.7 | 1.4 | 15.2 |
| 47 | 2.6 | 1.5 | 2.7 | 3.7 | 1.7 | 15 |
| 48 | 7.9 | 7.2 | 6.8 | 6.4 | 4.5 | 13.3 |
| 49 | 19.1 | 19 | 16 | 13.9 | 12.5 | 15.3 |
| 50 | – | – | 19.6 | 16.3 | 15.2 | 13.7 |
| 51 | – | – | – | 14.5 | 14.6 | 10.5 |
| 52 | 14.3 | 14.2 | 11.1 | 9.5 | 9.6 | 10.8 |
| 53 | 5.8 | 6.2 | 4.7 | 4.6 | 5.2 | 11.4 |
| 54 | 2.8 | 5.7 | 2.6 | 2.1 | 4.7 | 12.7 |
| 55 | 2.8 | 6.1 | 2.5 | 1.7 | 4.7 | 12.5 |
| 56 | 5 | 5.7 | 4.2 | 4.2 | 5.2 | 11.9 |
| 57 | 12.5 | 12.3 | 9.6 | 8.3 | 8.4 | 10.4 |
| 58 | – | – | – | 14.5 | 14.5 | 10.9 |
| 59 | – | – | 18.2 | 14.2 | 17.3 | 7.9 |
| 60 | 14.4 | 16 | 9.8 | 7.6 | 11.2 | 7.1 |
| 61 | 6.7 | 11.3 | 4.4 | 2.2 | 8.4 | 7.3 |
| 62 | 7.6 | 14.4 | 5.8 | 1.8 | 10.4 | 8.9 |
| 63 | 6.7 | 11.8 | 4.5 | 2.1 | 8.8 | 7.6 |
| 64 | 12.6 | 14.5 | 8.5 | 6.4 | 10.2 | 6.7 |
| 65 | – | – | 17.8 | 14 | 16.8 | 8.2 |
| 66 | – | – | 21.5 | 15.5 | 22.4 | 6 |
| 67 | 22.9 | 27.2 | 15.6 | 10.6 | 18.6 | 6.6 |
| 68 | 17 | 24.4 | 12.8 | 7 | 18.2 | 7.5 |
| 69 | 17.1 | 24.7 | 13 | 7 | 18.4 | 7.7 |
| 70 | 21.7 | 26.2 | 14.8 | 9.9 | 18.1 | 6.5 |
| 71 | – | – | 20.6 | 14.8 | 21.7 | 6.3 |
| 73 | – | – | 22.2 | 14.1 | 24.9 | 4.3 |
| 74 | 28.7 | 36.2 | 20.9 | 12.4 | 25.4 | 6.6 |
| 75 | – | – | 21.7 | 13.8 | 24.6 | 4.5 |
| 78 | – | – | 24.6 | 15.1 | 27.1 | 2.6 |
| 79 | – | – | 24.5 | 15 | 27 | 2.7 |

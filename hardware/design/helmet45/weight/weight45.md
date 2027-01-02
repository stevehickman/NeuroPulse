# Weight and balance of the 45 mm helmet

**Status:** Working draft, 2026-12-30. Not a controlled document. Everything here is calculated; nothing has been weighed. (J) marks judgement.

**Files:** `weight45.ts` writes `weight45.json`, `weight45-items.csv`, `balance.svg` and `old-and-new.svg`. `heat45.ts` writes `heat45.json`. Both take `--check`.

**Later change:** new module turns and the tool catch moved the board outlines after this text was written. After the tool catch was drawn the files give 1,948 g for the standard fit with everything on, 2 g less than here. The text keeps the earlier figures.

## 1. Result

- **The standard fit with goggles and ear cups comes to 1,950 g. Likely 1,930 to 2,200 g, most likely near 2,060.** The list adds up to the low side of its own range, because most parts can grow more than they can shrink.
- **The chance of staying under the 2.0 kg ceiling with everything on is about 1 in 4 (J).** For the old design it was about 1 in 100.
- **Without goggles and ear cups it is 1,750 g, likely 1,730 to 1,980.** That is under the ceiling in almost every case, but **it misses the 1.7 kg target**: the chance is about 2 %.
- **With all 31 sockets filled the ceiling is out of reach** with goggles and cups on, and unlikely without.
- Balance is good. It sits 4 mm behind the ear canals and 60 mm above them, 7 mm further forward and 5 mm lower than before.
- **The head board's own heat matters more than its cover.** See §6.

**Planned from 2026-12-31 without mu-metal and coils: about 276 g less.** Everything on, likely 1,650 to 1,900 g; without goggles and cups, 1,450 to 1,690 g ([weight-without.json](../../checks/shield-value/weight-without.json)). The figures below still include them, until bench test B38.

## 2. Totals

| Fit | Sum, g | Likely range, g | Chance under 2.0 kg (J) | Every part low or high, g |
|---|---|---|---|---|
| 16 modules, goggles and ear cups | **1,950** | 1,930 to 2,200 | 22 % | 1,560 to 2,650 |
| 16 modules, nothing on it | **1,750** | 1,730 to 1,980 | 97 % | 1,420 to 2,350 |
| 31 modules, goggles and ear cups | **2,240** | 2,210 to 2,520 | under 1 % | 1,800 to 3,020 |
| 31 modules, nothing on it | **2,040** | 2,010 to 2,300 | 4 % | 1,660 to 2,710 |
| Old design, 20 modules, everything on | 2,150 | 2,090 to 2,500 | 1 % | 1,690 to 3,000 |

**How the range is made.** Each line has its own low and high, read as its 5 % and 95 % points (J). On top comes one error shared by the whole list: 2 % heavier on average, give or take 3 % (J). Early lists miss parts; the last one missed 59 g of 2,092. Without that shared error the first chance is 35 %, not 22 %. Combined the way the earlier studies did it, the first range is 1,890 to 2,070 g.

## 3. What each kind of session weighs

Blanks fill the sockets a protocol does not use. "Under 1.7" is the target for what a session needs.

| Protocols | Modules | Goggles, cups | Sum, g | Likely, g | Chance under 1.7 / 2.0 kg (J) |
|---|---|---|---|---|---|
| HRV and stimulation only | 0 | none | 1,450 | 1,420 to 1,650 | 99 / 100 % |
| Retinal Health | 0 | goggles | 1,510 | 1,490 to 1,720 | 91 / 100 % |
| PTSD support | 0 | both | 1,640 | 1,620 to 1,870 | 30 / 100 % |
| Depression, Anxiety, Mild impairment, Parkinson's | 16 | none | 1,750 | 1,730 to 1,980 | 2 / 97 % |
| Deep Sleep | 15, rear | cups | 1,860 | 1,840 to 2,110 | 0 / 64 % |
| Anxiety Relief, ADHD Focus | 16 | cups | 1,880 | 1,860 to 2,130 | 0 / 54 % |
| Alzheimer's, Brain injury | 23 | none | 1,890 | 1,860 to 2,130 | 0 / 54 % |
| Gamma Focus | 23 | cups | 2,020 | 1,990 to 2,280 | 0 / 6 % |
| Vascular Baseline | 31 | none | 2,040 | 2,010 to 2,300 | 0 / 4 % |
| Alpha Calm, Focus Prime, Full T1 Immersive | 31 | cups | 2,170 | 2,150 to 2,450 | 0 / 0 % |

Not counted anywhere, because the wearer adds them only for some protocols: wet pad pair 25 to 35 g, ear clip about 10 g (J), nasal probe (no figure). Several of these protocols are also refused for heat today, whatever they weigh (`../module/module.md`).

## 4. Where the grams are, and what changed

![Old and new, by group](old-and-new.svg)

| Group | Old, g | Structure study, g | Here, g | Why this list differs from the study |
|---|---|---|---|---|
| Shell layers, inserts, film, finish | 640 | 627 | 625 | Lowered temples counted once; the mu-metal stops 9 mm short of the edge (16 g less); 18 g of film, glue and finish moved here |
| Light modules | 413 | 352 | 355 | Flat link inside each module added (J) |
| Socket frame | 247 | 187 | 193 | Joints between the seven pieces moved here |
| Controllers and contacts | 156 | 130 | 158 | Boards weighed over their full area; copper, screws and spacers in their own lines |
| Ear cups / goggles | 131 / 66 | 131 / 66 | 131 / 66 | Same |
| Fit parts | 180 | 125 | 125 | Forehead pad of 15 to 20 g is inside the 125 |
| Head board and cable end | 87 | 74 | 80 | Filter plate and lights moved here |
| EEG net, board and node | 72 | 72 | 72 | Board 1 mm narrower each side |
| Coils and field sensors | 61 | 61 | 61 | Not redrawn |
| Blanks | 59 | 47 | 47 | Same |
| Edge and screws | 33 | 33 | 38 | 750 mm of edge, not 686; two soft temple edges |
| Small parts in one lump | in the groups | 53 | 0 | Each has its own line now |
| **Total** | **2,145** | **1,958** | **1,949** | |

- **Against the study's 1,960 g the sum moves by only about 10 g**, but the lines beneath it moved more: 53 g of lumped small parts found a home, and 16 g of mu-metal that is not there came out.
- **The old total gives 2,090 g at 14 mm depth and 2,150 at 16 mm.** The drop of about 200 g comes from set (a) and from fewer, larger modules: modules and posts 58, fit parts 55, frame 54, blanks 12, head end 7, shell 15.
- The widest guesses, in order: fit parts, shell layers, modules, frame, ear cups.

## 5. Balance

![Where the weight sits](balance.svg)

Everything on and standard fit, except the last three rows (plain: no goggles, no cups). Moments are what the neck must hold for the helmet alone, in N·m, at 0 / 20 / 40° forward. The pivots are scaled with head length (J).

| Head | | From ear canals, mm | From skull joint, mm | From neck base, mm | Skull joint, N·m | Neck base, N·m |
|---|---|---|---|---|---|---|
| Small | new | 5 behind, 48 up | 11 front, 76 up | 2 front, 180 up | 0.22 / 0.70 / 1.11 | 0.04 / 1.21 / 2.24 |
| | old | 12 behind, 53 up | 4 front, 81 up | 5 behind, 184 up | 0.09 / 0.67 / 1.16 | -0.11 / 1.23 / 2.42 |
| Median | new | 4 behind, 60 up | 14 front, 91 up | 4 front, 205 up | 0.27 / 0.85 / 1.33 | 0.07 / 1.41 / 2.58 |
| | old | 11 behind, 65 up | 8 front, 96 up | 3 behind, 210 up | 0.16 / 0.84 / 1.43 | -0.06 / 1.46 / 2.80 |
| Large | new | 5 behind, 71 up | 15 front, 105 up | 4 front, 229 up | 0.29 / 0.96 / 1.51 | 0.07 / 1.57 / 2.87 |
| | old | 11 behind, 76 up | 9 front, 110 up | 2 behind, 234 up | 0.19 / 0.97 / 1.64 | -0.05 / 1.64 / 3.14 |
| Median, plain | 16 modules | 8 behind, 68 up | 10 front, 99 up | 0 front, 213 up | 0.17 / 0.74 / 1.23 | -0.01 / 1.25 / 2.35 |
| Median, worn | 31 modules | 13 behind, 61 up | 5 front, 92 up | 5 behind, 206 up | 0.12 / 0.80 / 1.39 | -0.11 / 1.44 / 2.82 |
| Median, plain | 31 modules | 18 behind, 68 up | 1 front, 99 up | 10 behind, 213 up | 0.02 / 0.69 / 1.29 | -0.19 / 1.28 / 2.59 |

For comparison, the median head alone puts 1.17 / 2.00 / 2.58 N·m on the skull joint. **Upright, the new helmet pulls the head forward a little more than the old one**, because the 16 modules are all at the front and the empty sockets at the back. At 40° forward it asks less, because it is lighter and sits lower.

## 6. Heat beside the head board

Sockets 29 to 31 sit under or beside the head board. Earlier runs spread the covered area over the whole shell and gave the board no heat. Here it covers its own 60 cm², behind 3 mm of air and a 1 mm cover (J). The board's heat is not known: `OI-PWR-14` and `OI-HUB-C11` are open. The 42 °C limit and the protocols are unchanged.

| Case, 31 modules lit alike | Whole helmet, W, at 25 / 30 °C | 29 to 31 alone, W each | Face of 29 with 12 W in all, 30 °C |
|---|---|---|---|
| As the earlier runs | 16.7 / 12.5 | 1.63 / 1.23 | 41.4 °C |
| Board in its place, no heat of its own | 17.0 / 12.7 | 1.61 / 1.22 | 41.5 °C |
| Board gives off 2 W (J) | **14.5 / 10.3** | 1.37 / 0.98 | 43.2 °C |
| Board gives off 4 W (J) | **11.9 / 7.7** | 1.12 / 0.74 | 44.8 °C |
| 4 W, and none leaves through the cover | 6.4 / 2.5 | 0.62 / 0.25 | 48.5 °C |

- **The cover alone costs these sockets almost nothing.** The graphite carries their heat sideways to open shell.
- **Every watt the board gives off costs the whole helmet about 1.3 W of light heat.** Socket 29 becomes the hottest place and sets the limit for all 31.
- The board must shed its heat outward, through its cover. That deserves a place in its design before its parts are fixed.

## 7. The cheapest next grams

Nothing here reopens a decided point.

| Step | Saves, g | What it costs |
|---|---|---|
| Leave off ear cups when a session has no sound | 131 | Nothing |
| Leave off goggles when no light goes to the eyes | 66 | Nothing |
| Put a blank in each socket the session does not use | 19 each | A swap by hand |
| Buy a helmet suspension and weigh it before designing one | about 35 (J) | One bought part. It also narrows the widest guess, 90 to 195 g |
| Cut the controller plates to what the parts need | about 10 (J) | Layout work |
| Thinner first 0.3 m of cable with a foil shield | 4 | EMC must agree |
| Eight rim screws, not twelve | 4 | One more drop calculation |

**The open steps give about 50 g. Reaching 1,700 g for the plain standard fit takes 50, with no room for growth.** Weighing one flat driver and one bone element saves nothing by itself, but settles most of the 90 to 214 g range of the ear cups.

## 8. Home weight test: a proposal only

[weight-test-plan.md](../../checks/weight/weight-test-plan.md) stays as it is until someone accepts this. **Its list of who must not take part, the stop signs, the 2.0 kg limit and the 30 minutes do not change.** Printing waits until purchases are released.

- **Shell:** `trial-shell45.stl`, 225 g in nylon or 283 g in PETG, with the two soft temple edges. Foam 40 g as before.
- **Balance to copy:** 5 mm behind and 75 mm above the ear canals in the shell's own frame. The old plan had 13 and 75.
- **The eight patches stay where they are.** Weights move from the back to the front.
- **Scale check:** 45 % of the total on the front edge, 42 to 48 % is good. It was 41 %.

Pieces of 7.09 g in each patch, for the nylon shell:

| Total | Front middle | Each front corner | Each over the ear | Each back corner | Back middle | In all |
|---|---|---|---|---|---|---|
| 1.0 kg | 13 | 13 | 11 | 14 | 14 | 103 |
| 1.4 kg | 19 | 19 | 21 | 20 | 20 | 159 |
| 1.7 kg | 23 | 23 | 29 | 25 | 25 | 202 |
| 2.0 kg | 28 | 28 | 37 | 29 | 29 | 245 |

For the PETG shell see `weight45.json`. At 2.0 kg this moves 18 pieces, 128 g, to the front and changes the ears and back by less. Goggles worn alone would be a truer front load than patches.

## 9. Values without a source, for the unjustified-choices register

Item ranges read as 5 % and 95 % points; shared error of 2 % and 3 %; tails at 12 g/m and plugs at 1.0 g; copper left at 30 to 40 %; board screws 0.12 g; flat link 0.15 g; fixed cable end 8 g; film 0.05 mm; fit parts 125 g and their place; pivots scaled with head length; head board 2 and 4 W, its 3 mm air gap and 1 mm cover.

## 10. Weakest points

- Nothing has been weighed. The fit parts, ear cups and goggles, 322 g, have no drawing. The coils, head board and cable end are copied from the old design.
- The chances rest on judged errors: read "one in four", not "22 %". The board's heat is a guess too, and the limit is sensitive to it.

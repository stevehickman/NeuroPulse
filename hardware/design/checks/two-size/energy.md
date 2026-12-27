# Is there enough energy in each helmet size?

**Yes for dose per square centimetre (except 1064 nm, whose emitters are too weak), no for lighting the big zones the protocols name, and that is as true today as it would be with two sizes.** A tile delivers the same light in either size.
The helmet has about 40 W for emitters whatever its size, and probably only about 20 W that it can get rid of as heat. Of 21 light protocols with a known zone, 19 are over the power budget on today's
80-socket map. On sizes that can really be built, 15 (small) and 16 (large) are still over. Two sizes cause none of these failures.

- **What fixes it is smaller zones and lower-power presets, not helmet size.** Most of the trials we follow lit a few square centimetres. Our files light up to the whole head.
- **Two sizes help the dose arrive.** The tiles sit closer and at a more even distance, so more of the light lands and people differ less.
- **Two sizes make one thing worse: heat.** The small helmet has less outside surface, so it can run about 21 W in total against about 24 W for the large and 26 W for the present shell.
- **The 80-socket map is the real source of the socket problem.** The present shell packs only 35 to 43 tiles.

2026-12-25. T1 first. **Provisional:** no emitter is selected (`OI-HEXTILE-02`), so every light, voltage and watt figure is a design target, and nothing here is measured. Figures come from
`bun hardware/design/checks/two-size/energy.ts`. It takes the socket counts from `../packing/packing.json`, or from `--small` and `--large`.

**Check:** all 21 rows with a socket count in the `NP-SES-PWR-001` §2 table are reproduced at 80 sockets (sockets, watts per tile, total watts, tiles at once), for example Vascular Baseline 1,600 W, Chun 165 W, Parkinson's 22 W.

## 1. Tile counts used

| Shell | In rows | Best left-right symmetric | Best free layout | Area bound |
|---|---:|---:|---:|---:|
| Present | 35 | 42 | 43 | 54 |
| Small (`small60`) | 30 | **35** | 34 | 44 |
| Large (`one99`) | 35 | **40** | 40 | 52 |

40 mm tiles, from `packing.json`, 25 December. **I use 35 and 40 below.** They cover about the same share of the scalp: 81 % of 600 cm² and 81 % of 686 cm².
**My assumption:** a zone keeps its share of the sockets, so Frontal is 37 of 80, 16 of 35 and 19 of 40. The real lists cannot be written until a layout is chosen and `REG-1` ties sockets to head sites.

## 2. Every light protocol

"Over" is times the 40 W budget. **Heat** is for the whole zone, both sizes, in steady state at 25 °C (section 6). **In turns** means lighting the zone a part at a time so that each site keeps its dose.
Lengths in that column allow for power only; heat would make them longer.

| Protocol | W per tile | Map 80: sockets, W | Small 35 | Large 40 | Power verdict | Heat | In turns: small / large | What size really costs it | Already fails today |
|---|---:|---:|---:|---:|---|---|---|---|---|
| Vascular Baseline | 20.0 | 80, 1600 (40×) | 35, 700 (17.5×) | 40, 800 (20×) | over in both | no | allowed: 9.0 h / 10.0 h | nothing | power, average rule (2.59), continuous light |
| Alzheimer's 1064 nm | 6.3 | 71, 447 (11×) | 31, 195 (4.9×) | 36, 227 (5.7×) | over in both | no | allowed: 36 / 36 min | nothing | irradiance (28 of 100), power, continuous light |
| Focus Prime | 5.0 | 80, 400 (10×) | 35, 175 (4.4×) | 40, 200 (5×) | over in both | no | degrades: 1.7 / 1.7 h | nothing | power |
| Alpha Calm | 4.7 | 80, 375 (9.4×) | 35, 164 (4.1×) | 40, 187 (4.7×) | over in both | no | degrades: 1.7 / 1.7 h | nothing | power |
| Full T1 Immersive | 4.7 | 80, 375 (9.4×) | 35, 164 (4.1×) | 40, 187 (4.7×) | over in both | no | **not allowed** (40 Hz) | nothing | power |
| Gamma Focus | 5.0 | 71, 355 (8.9×) | 31, 155 (3.9×) | 36, 180 (4.5×) | over in both | no | **not allowed** (40 Hz) | nothing | power |
| Flow State | 5.0 | 70, 340 (8.5×) | 30, 146 (3.6×) | 36, 175 (4.4×) | over in both | no | **not allowed** (40 Hz front; my reading) | nothing | power |
| Gamma + Theta Coupled | 4.7 | 70, 318 (7.9×) | 30, 136 (3.4×) | 36, 163 (4.1×) | over in both | no | **not allowed** (40 Hz) | nothing | power |
| Alzheimer's (Chun) | 2.3 | 71, 165 (4.1×) | 31, 72 (1.8×) | 36, 84 (2.1×) | over in both | no | **not allowed** (40 Hz) | nothing: the trial gave 4.4 kJ, 9 tiles' worth | power |
| Anxiety (Wang) | 9.6 | 17, 163 (4.1×) | 7, 67 (1.7×) | 9, 87 (2.2×) | over in both | no | allowed: 62 min / 1.6 h | one site, F5: needs a tile over it | power, continuous light |
| ADHD Focus | 4.4 | 37, 162 (4.0×) | 16, 70 (1.8×) | 19, 83 (2.1×) | over in both | no | degrades: 80 min / 2.0 h | nothing | power |
| Depression (Schiffer) | 7.8 | 20, 155 (3.9×) | 9, 70 (1.7×) | 10, 78 (1.9×) | over in both | no | allowed: 16 / 16 min | F3 and F4: needs a matching pair | power, continuous light |
| Anxiety Relief | 4.1 | 37, 150 (3.8×) | 16, 65 (1.6×) | 19, 77 (1.9×) | over in both | no | degrades: 40 / 60 min | nothing | power |
| Deep Sleep | 3.8 | 33, 124 (3.1×) | 14, 53 (1.3×) | 17, 64 (1.6×) | over in both | no | degrades: 1.5 / 1.5 h | nothing | power |
| Memory Boost (1064 nm) | 6.3 | 17, 107 (2.7×) | 7, 44 (1.1×) | 9, 57 (1.4×) | over in both | no | allowed: 60 / 60 min | one site, F4 | irradiance (28 of 250), power, continuous light |
| Mild cognitive impairment (Papi) | 2.2 | 37, 82 (2.0×) | 16, 35 (0.9×) | 19, 42 (1.05×) | **fits small, not large** | no | disputed: not needed / 20 min | nothing | power |
| Alzheimer's 40 Hz (Woźniak-Mitał) | 0.9 | 71, 67 (1.7×) | 31, 29 | 36, 34 | fits both | no | **not allowed**, not needed | nothing | power |
| Brain injury (Naeser) | 0.7 | 71, 48 (1.2×) | 31, 21 | 36, 25 | fits both | just fails | not needed | nothing | power, continuous light |
| Depression (Cassano) | 1.1 | 37, 41 (1.03×) | 16, 18 | 19, 21 | fits both | small: needs a heat spreader. Large: just fails | not needed | F3 and F4 pair | power, continuous light |
| Anxiety (Maiello) | 0.9 | 37, 34 | 16, 15 | 19, 18 | fits both | needs a heat spreader | not needed | nothing | continuous light |
| Parkinson's | 3.1 | 7, 22 | 5, 16 | 5, 16 | fits both | no | not needed | a strip of 4 to 5 tiles, not 7 | none of these; heat only |
| Stroke | 0.6 | operator chooses | – | – | up to 64 tiles at once | – | – | the sites offered differ by size | continuous light |
| Autism (pediatric) | – | 10 | 4 | 5 | not deliverable | – | **not allowed** (40 Hz) | two or so tiles each side | no channel gives 850 nm |

- **Today 22 of 23 already fail for at least one reason other than heat:** 19 on power, 9 because continuous light is refused by the interim 25 % duty cap (`NP-SES-PWR-001` §2.4, `OI-HEXTILE-31`), 2 because 1064 nm
  emitters are too weak, 1 because no channel gives its wavelength, 1 on the average rule. Parkinson's is the only one with none of these.
- **The firmware refuses all of them anyway** until its power check is written (`np_pbm_power_gov.c`, `OI-FWHUB-09`). When written it is to use the lower of 40 W and an interim 28 W for heat (`NP-PWRSRC-001` §11).
  Within 28 W, four fit in each size: brain injury, Cassano, Maiello and Parkinson's.
- **Fewer sockets does help, but only by lighting less.** Power is the limit on area times brightness. Most of the gain from 80 to 35 or 40 is simply that the map was too big: the present shell at 43 already lets 5 of 21 fit, the same five as the large.
- **"In turns"** follows `NP-SES-PWR-001` §4.2 to §4.3 and defaults to not allowed (`OI-SESPWR-04`). The file format cannot do it at scale today (§4.4).

## 3. Reason 1: light from one tile

- **Size does not change what a tile can emit.** 403 mW/cm² at 660 and 808 nm and 28 at 1064 nm, at full drive (`NP-HW-HEXTILE-001` §4.3, `hw-v1.json`).
- **Protocols state light at the scalp** (`NP-NPPS-REF-001` §4.1b), **but the conversion uses light at the tile face.** The 403 is emitter output divided by the tile's active area, with no allowance for a gap. The design gap is 1 mm (`NP-THERM-BEZEL-001` §4.5).
  So the same number in a file means a different dose on a different shell, and this is wrong today, in one size.

| Average over people who fit | Mean gap | Front | Crown | Sides | Rear |
|---|---:|---:|---:|---:|---:|
| Present shell | 11.1 mm | 56 / 76 % | 85 / 94 % | 54 / 75 % | 58 / 77 % |
| Small | 5.2 mm | 78 / 90 % | 97 / 102 % | 90 / 97 % | 83 / 93 % |
| Large, people who do not fit the small | 7.2 mm | 64 / 81 % | 92 / 99 % | 83 / 93 % | 72 / 86 % |

Percent of the tile-face light that reaches the lit scalp: one tile alone / seven tiles together. Gaps from `headfit.json`; light from table T1 of `../coupling-report.md`, a **draft** ray trace for a bald scalp. Hair can take half or more (its T4).

- **Two sizes narrow the error but do not remove it.** The front of the large size is still the weak spot, at a 10 mm average gap.
- **Turning up the drive cannot fix it.** If a 322 mW/cm² preset were raised until the farthest region got its dose, a spot 1 mm away would get 414 in the small and 457 in the large, over the 400 peak limit.
- **The dose meter cannot be relied on to correct it.** `NP-THERM-BEZEL-001` §2 says it does. The draft coupling study finds that it reads too high as the gap grows (T5), and `OI-HEXTILE-26` doubts that the sensor sees 660 or 808 nm at all.

## 4. Reason 2: power

40 W of electricity makes about 13.7 W of light (34 %; `NP-PWR-BUDGET-001` §3.7 says 13 to 14 W). That is about 16 kJ in 20 minutes in any helmet. Fewer tiles do have one real benefit:

| All tiles lit at 40 W | Average light | Dose in 20 min | The same at 28 W |
|---|---:|---:|---:|
| 80-socket map | 16 mW/cm² | 19 J/cm² | 14 J/cm² |
| Small, 35 | 37 mW/cm² | 44 J/cm² | 31 J/cm² |
| Large, 40 | 32 mW/cm² | 39 J/cm² | 27 J/cm² |

`NP-PWR-BUDGET-001` §3.4 puts useful treatment at 20 to 300 mW/cm² and at least 10 J/cm². So at a real tile count **the whole head can be lit at once near the bottom of that band**, at a dose above the floor.
The table is for one colour, or for two colours added together. With two colours each gets half: 18 (small) and 16 (large) mW/cm², just under the band. §3.6 of that document counts per colour at 80 tiles and concludes that whole-head light is affordable at 6 mW/cm², below a useful dose.

## 5. Reason 3: coverage and total energy

- **Dose per cm² does not depend on size.** Total joules fall with tile count, but the head is smaller by about the same proportion.
- **No trial total recorded in the repository is lost.** Per session: Chun 4,400 J (8.4 tiles' worth), Papi 240 J (0.5), Woźniak-Mitał 180 J (0.5), Schiffer about 300 J (0.5, area from a second-hand source), Wang 234 J (0.1). Lit over the whole zone, our files give about 4 times Chun's
  total and 30 to 120 times the others', because they light far more scalp. The exception is 1064 nm: Memory Boost asks for 120 J/cm² (250 mW/cm² for 8 minutes) and the emitters can give 13, in any size.
- **What can really be lost is position, not energy.** A single-site or paired protocol (Wang at F5, Schiffer and Cassano at F3 and F4, Memory Boost at F4) needs a tile over that site in both sizes, and a mirror-image pair. About a fifth of the face has no tile. The best symmetric layouts keep pairs. Whether each site is covered is for the packing study and `REG-1`.
- **Coarser steps on a small head.** One 40 mm tile stays one 40 mm patch at the cortex (`NP-OPT-PSF-001` §3.2), so Temporal and Occipital become about 2 tiles a side.
- **EEG tiles take a bigger share.** Home Standard carries 9 (`NP-HW-EEGNET-001` §1.6), and EEG needs the same number of sites on any head: 11 % of 80, 26 % of 35, 23 % of 40. They have about half the emitters (`NP-HW-HEXTILE-001` §4.5). By my arithmetic they reach about 242 mW/cm² per colour, below the 262 to 322 of most presets.

## 6. Reason 4: heat and safety limits

- **The limits are the same in both sizes and none may be relaxed.** 42 °C, 400 mW/cm² peak, and the weighted average rule all apply per tile.
- **Total heat does depend on size.** I re-solved the `NP-THERM-SINK-001` §8.1 network, which gives its published 30.5 W (25 °C) and 17.5 W (35 °C) at 80 sockets. With every tile lit equally:

| | Present, 43 | Small, 35 | Large, 40 |
|---|---:|---:|---:|
| Watts at 25 °C room | 25.9 | 20.8 | 23.6 |
| Watts at 35 °C room | 13.4 | 10.8 | 12.2 |

- **Inference:** the outside area is scaled from outside length × breadth (small 80 %, large 90 % of today). If both sizes shared one outer shell, the small would do better than this.
- **Heat is a tighter limit than power in both sizes, and it fails most protocols already.** At today's 80 sockets no whole zone passes. 15 of 21 need more per tile than the 2.4 W one tile can shed even with the best heat spreader studied (`NP-THERM-SINK-001` §8.1).
  These are steady-state figures. A 6 to 30 minute session reaches 25 to 91 % of the final rise (`NP-THERM-CFD-N1-001` §7), so some short sessions would do better.
- **The interim 28 W heat figure is too high for both sizes** by this model.
- **The average rule can bind in a close-fitting shell.** Light bouncing between scalp and tile raises the scalp figure to about 115 % of the face figure at 1 mm (T1). That takes Wang from 0.89 to 1.03, over the limit. Wang is refused today for other reasons. Vascular Baseline is over in any helmet (2.59).

## 7. Electrical stimulation and Pro

- **Charge limits do not change with size.** They divide by pad area: one 25 cm² pad, held per hardware version (`NP-NPPS-REF-001` §4.5). The highest shipped tDCS session is 120 of 150 mC/cm².
  **If a small helmet got a smaller pad**, that protocol (`clinical-30`) would need at least 20 cm² and most 2 mA protocols at least 16 cm².
- **Pads sit at named head sites**, so spacing follows the head, not the helmet. On a small head they are closer together and more current runs through the scalp between them, in any helmet. I did not put a number on this.
- **VNS** uses the ear clip. No effect.
- **1064 nm** is limited by the emitter (28 mW/cm²), not by size.
- **Pro:** no shipped file uses 1170 nm light or HD-tDCS. The 21-channel cap is a separate part whose sizing is open (`OI-TCAP-05`). Pro protocols have not been worked out here.

## 8. Problems and solutions

| # | Problem | Caused by two sizes? | Options | Preferred | What does not exist yet |
|---|---|---|---|---|---|
| 1 | Zones list sockets, and socket 26 is a different place on each size | **Yes** | One list per size; one file per size; a shared numbering | **One zone list per size**, using the `hardware_version` blocks zones already have (`NP-NPPS-REF-001` §8). The same protocol file then works on both | Two chosen layouts, `REG-1` for each, second layout table and hardware profile |
| 2 | 15 to 16 protocols need more power than there is | No | Light in turns; smaller zones; lower brightness; a bigger supply | **Trial files: small zones at the trial's sites.** Cassano falls to 4.5 W, Papi 8.8, Maiello 3.7, on both sizes. **Wellness presets: a person re-authors them dimmer** (below). In turns only as a last resort | 10-20 site zones (`OI-SESPWR-01`), blocked on `REG-1` |
| 3 | The same file can fit one size and not the other (Papi: 35 W and 42 W) | **Yes** | A variant per size; a stated minimum layout; refuse | **Check watts for the connected size before signing, and refuse with a plain message** ("needs 42 W on this helmet, 40 W available"). Fix 2 removes the known case. A minimum-layout field is not needed: a zone with no list for a size is already refused | Any power check at all (`OI-HEXTILE-09`); the audit script only knows version 1 |
| 4 | The same number gives different light at the scalp | Exists today; two sizes reduce it | One light figure per size; one per region; trust the meter | **A bench-measured light figure per size, set at the closest gap** so no limit is crossed, with the shortfall elsewhere stated. Add a figure per region later if the bench shows it is needed | The coupling bench (`GATE-2`) in both sizes; a table per region; a proven meter |
| 5 | A close fit can push the scalp figure over a limit | Partly | Ignore; add the bounce factor to the check; lower the author's figure | **Put the measured factor into the pre-signing check and refuse.** Never dim to fit | The check (`OI-HEXTILE-31`); a measured factor |
| 6 | Heat allows about 21 W (small) and 24 W (large), under the 28 W interim figure | Small is worse | One low figure for both; a figure per size; a heat spreader | **A figure per size, plus the graphite spreader.** Until derived, use the small helmet's figure for both | A derived heat budget (`OI-PWRSRC-12`); the model file holds one value for all helmets; a bench test |
| 7 | EEG tiles displace light tiles, more so on a small helmet | Partly | Keep tiles; a separate EEG net; leave those sockets out of light zones | **Decide with the EEG fit work.** Until then, count those sockets at half output | A rule for a zone that contains an EEG tile |

**On dimming the presets.** This is a new authored version, never something the app does. The wellness figures are old percentages restated, with no trial behind them (`UC-064`), so there is no dose to be faithful to.
Gamma Focus dimmed to 40 W gives 50 J/cm² on the small and 43 on the large. At the heat limit it gives about 23 to 25. These add both colours. All are above the 10 J/cm² floor.

**On trial-sized zones and heat.** Cassano, Maiello and Papi pass only if the shell spreads heat. Chun on 9 tiles (21 W), Schiffer on 2 (16 W) and Wang on 1 (10 W) fit the power budget but not the steady heat limit, in either size.

## 9. Where sources disagree

| Subject | One source | Another |
|---|---|---|
| Socket count | 80 (`00-zones.npps`, `NP-SES-PWR-001`) | 30 (`NP-NPPS-REF-001` §8, `NP-HW-EEGNET-001` §1.6); 35 to 43 packed |
| Lighting the MCI protocol in turns | Allowed (`NP-SES-PWR-001` §4.2) | "Every 40 Hz protocol" is ruled out (§4.3), and MCI is written at 40 Hz |
| Where irradiance is stated | At the scalp (`NP-NPPS-REF-001` §4.1b) | Calculated at the tile face (`NP-HW-HEXTILE-001` §4.3.1) |
| Whether total heat can bind | It cannot (`NP-HW-HEXTILE-001` §9.3) | It does, for most protocols (`NP-THERM-CFD-N1-001` §6a, `NP-THERM-SINK-001` §8) |
| 1064 nm trial dose | 60 J/cm² per site (`pbm_neuro_protocols.md`, summary table and §3) | 0.25 W/cm² for 8 min, in the same row, is 120 J/cm² |
| Whether the meter corrects for the gap | Yes (`NP-THERM-BEZEL-001` §2) | No, it errs the wrong way (`../coupling-report.md` T5, draft) |

## 10. What I could not establish

- **Which sites each layout covers**, so whether F3, F4, F5 and the motor strip have a tile over them in each size.
- **The true light loss across the gap.** It depends on emitter beam angle, tile reflectance and hair, none of them fixed.
- **The true heat limit.** No bench test exists, the spreader is not adopted, and the outside shape of either size is not drawn.
- **Trial areas for Cassano, Maiello and Naeser.** The repository does not record them, so I could not compare total joules.
- **Pro protocols and the T2 cap in two sizes.**

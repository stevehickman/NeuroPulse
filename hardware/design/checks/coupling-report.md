# Hard shell, soft net, or both: what has to touch the scalp

2026-12-25. Working notes for program plan decision 7, not a controlled document. **Everything here is calculated on modelled heads and shells. Nothing has been measured.**
Rerun with `bun hardware/design/checks/coupling.ts` (about a minute); `--check` confirms the stored tables. Tables T1 to T17 are at the end. *(inf.)* marks my own inference.

## 1. Answers

1. **Can one hard shell work if some parts need a snug fit?** Yes, for everything except the EEG electrodes as they are now. Only the electrodes must touch. With today's 12 mm of travel, all nine sites touch on 20 % of adults.
2. **Do we need a flexible inner mesh?** Not strictly. Electrodes with 25 mm of travel would reach all nine sites on about 95 % of adults. But that falls to about 30 % if the helmet is worn 5 mm too high. A net does not depend on how the helmet sits, so I recommend one.
3. **Would the net work with the modular design?** Yes, if it carries only the recording electrodes. Tiles, sockets and tile swapping stay as they are. The electrode tile (T1-B) is no longer needed in T1, and the net brings its own connector, sizes and safety checks.
4. **With a net inside, can the outer shell still be hard?** Yes, for every layer. Several layers must be hard: the magnetic shield, its sensors and coils, and the sockets.
5. **Recommended: build c.** One hard shell, about 4 % longer and 6 % narrower than the present one, with a soft net inside for EEG only. Stimulation current stays on the separate pads already decided (P-1), never in the wet net.
6. **Biggest drawback:** the net needs room that a close helmet does not have. The 7 mm clearance (`NET-CAD-01`) fails on 96 % of the adults who fit that shell, unless the shell is held about 6 mm off the crown. That moves the tiles from 10.3 to 12.8 mm away on average. Flatter electrodes that need only 4 mm would remove most of that cost.

`OI-EEGNET-01` is still the principal's decision. Its options (a), (b) and (c) were written before P-1 moved T1 stimulation to pads, and none of them is quite this one: a net for EEG only, **with** T1-B retired from T1.

| Build | Head goes in (%) | All nine sites touch (%) | Same, worn 5 mm high (%) | Mean tile gap (mm) | Drawing |
|---|---:|---:|---:|---:|---|
| Today: present shell, 12 mm travel | 98 | 20 | 1 | 11.1 | – |
| a. One hard shell, 25 mm travel (present / longer-narrower) | 98 / 100 | 96 / 94 | 30 / 27 | 11.1 / 10.3 | [a](coupling-a-long-travel.svg) |
| b. Two hard shell sizes, 12 mm travel | 96 | 71 | 28 | 6.5 | [b](coupling-b-two-sizes.svg) |
| **c. One hard shell with an EEG net**, 7 mm / 4 mm kept clear | 100 | 98 | no change | 12.8 / 10.9 | [c](coupling-c-net.svg) |
| d. Every tile sprung 12 mm, electrodes 12 mm more | 98 | 67 | not calculated | 2.8 | [d](coupling-d-sprung-tiles.svg) |
| e. One hard shell, forehead and Oz electrodes on the fit band | 100 | 97 | 38 | 10.3 | [e](coupling-e-fit-band.svg) |

Builds c and e use the longer, narrower shell. "All nine touch" for c, and for the three band electrodes of e, assumes that the soft part itself keeps contact; no test has shown that. Build e is my addition.

## 2. What each modality needs

| Modality | Needs | What a gap does | Evidence |
|---|---|---|---|
| EEG, including Oz | **Contact** | No contact, no signal. Poor contact means high impedance and more noise | In 12 people, impedance fell with force; 2 to 3 N per dry multi-pin electrode was best ([Fiedler 2018](https://www.ebi.ac.uk/europepmc/webservices/rest/search?query=ext_id:29641379&resultType=core&format=json), abstract). Failures clustered where force was low ([Vasconcelos 2021](https://pmc.ncbi.nlm.nih.gov/articles/PMC8558300)) |
| tDCS | **Even, wet contact** over the whole pad | Partial contact concentrates current and can burn | Burns at 2 mA for 20 min with a dried sponge or uneven contact ([Palm, Cutis](https://cdn.mdedge.com/files/s3fs-public/CT105003014_e.PDF)). A device may not notice reduced area ([Kortteenniemi 2018](https://kar.kent.ac.uk/id/document/3141873)) |
| BES / tACS | **Even contact** | The same, by the charge in each phase | As tDCS *(inf.)*; limit 40 µC/cm² per phase, CLAUDE.md §3 |
| Scalp light (PBM) | **Closeness**; hair matters more | Dimmer and wider, not zero (section 3) | T1 to T6. Hair takes 20 to 50 % ([Kwasa 2023](https://www.frontiersin.org/journals/neuroscience/articles/10.3389/fnins.2023.1086208/full), citing Koizumi 1999). No study found compares an LED helmet touching and not touching |
| Ear-clip VNS, pulse sensor | **Contact**, at the ear | No stimulation or no pulse signal; shell not involved | Contact interlock, CLAUDE.md §4.2. No source found on contact loss at the ear clip |
| Audio | Ear cushion seal; bone conductor needs **contact** | Weak bass; weak bone conduction | Bone-conduction reference force 5.4 ± 0.5 N ([PMC9953386](https://pmc.ncbi.nlm.nih.gov/articles/PMC9953386), search excerpt only). Cushion seal: unsupported here |
| Visual | Neither; needs fixed eye distance | Light level changes, so the sensor and current limit must stay as they are | IEC 62471 limit, CLAUDE.md §4.2 |
| Intranasal light | Its own probe; shell not involved | – | CLAUDE.md §3 |
| *T2:* TMS | **Closeness** | About 2.8 % more output needed per mm | [PMC3545458](https://pmc.ncbi.nlm.nih.gov/articles/PMC3545458), search excerpt only |
| *T2:* deep PBM, 1170 nm | **Closeness** | As scalp light | *(inf.)* |
| *T2:* 21-channel EEG | **Contact** at 21 sites | As EEG | A net with more electrodes *(inf.)* |
| *T2:* clinical tACS, HD-tDCS | **Even contact** at the scalp site | As tDCS, at up to 4 mA | The hard case for a wet net; see section 7 |

So the shell only has to be **close** for light and TMS. Contact is a job for something soft.

## 3. Scalp light against gap

For the whole array, using a flat calculation with bounces between scalp and tile, plus a ray trace of the real shell and head.

- **A lit zone of seven tiles** delivers 115 % of face output at 1 mm, 81 % at 10 mm, 71 % at 15 mm and 63 % at 20 mm. **One tile alone** loses more: 64 % at 10 mm, 37 % at 20 mm (T1).
- **With every tile lit** the average hardly depends on the gap, because light lost by one tile lands under its neighbour. In the real shell 77 to 105 % arrives, and 6 to 15 % leaves at the rim (T3).
- **Net cost for light:** moving from 10.3 to 12.8 mm costs a seven-tile zone about 6 % of its light, and a single tile about 13 % (read from T1).
- **Spread:** a zone edge at the scalp widens from 5 mm at a 1 mm gap to 25 mm at 10 mm and 46 mm at 20 mm. At the cortex, where the project's floor is 26 mm (`NP-OPT-PSF-001` §2.2), that becomes about 27, 36 and 53 mm (T6). So beyond about 10 mm, the gap starts to decide how local a "targeted" zone is.
- **Hair outweighs the gap.** At 10 mm, hair that takes 35 % per pass cuts delivery from 81 to 47 %; 50 % cuts it to 35 % (T4). Pressing a tile against thick hair does not remove the hair. One test found 2.4 % of an 810 nm laser getting through about 2 mm of matted hair ([Henderson 2024](https://www.frontiersin.org/journals/neurology/articles/10.3389/fneur.2024.1398894/full); its author founded a light-therapy company).
- **Bounces add light at small gaps.** They can lift scalp irradiance above what leaves the face: by 15 % in the base case, and by more with paler skin and a more reflective tile (T2). I found no document that counts this against the 200 mW/cm² ceiling, which has no margin. **The ceiling must be checked at the scalp, bounces included.**

### 3.1 Dose metering (PD1 and PD2)

The meter is not a control loop on power. It adds up an estimated dose and stops at the limit. Written out, `firmware/pbm/src/np_pbm_dose.c` makes the reported rate proportional to PD1² ÷ PD2 (`NP-FW-PBM1064-001` §6.2). PD2 sees light coming back from the scalp. **When less comes back, the meter reports more dose, although less arrived** (T5):

| Situation | Reported ÷ true | Effect |
|---|---:|---|
| Seven tiles, bald, 5 mm | 1.1 | Slight under-dose |
| Seven tiles, bald, 10 mm | 1.3 to 1.5 | Stops early |
| Seven tiles, hair takes 50 %, 10 mm | 14 to 16 | Severe under-dose |
| One tile, bald, 20 mm | 6 to 13 | Severe under-dose |
| Paler scalp, 1 mm | 0.7 | **Runs long: true dose about 1.45 × the record** |

- The first four err towards too little light. The last errs towards **too much**, and passes the dose limit unseen. It is a skin-reflection effect at small gaps, so a snug helmet does not cure it.
- A steadier gap makes the meter more predictable. No build fixes the formula; hair and skin tone spoil it at any gap.
- `NP-THERM-BEZEL-001` §2 says that gap loss is corrected in firmware. For the shipped formula it is not: the error goes the wrong way.
- Nothing here loosens a limit. A protocol outside a ceiling is refused, never reshaped.

### 3.2 Scalp temperature

- **Bald scalp:** a larger gap is cooler. At 100 mW/cm² average and a 42 °C face, the scalp goes from 40.5 °C at 1 mm to 39.5 °C at 10 mm (T7). A gap over 1 mm does no thermal harm here.
- **Hair is the problem, and it is not in the thermal budget.** Light that hair absorbs becomes heat next to the skin. If hair absorbs 35 %, my simple model gives 44.6 °C at 1 mm and 47.7 °C at 10 mm, **above the 42 °C limit**. Even 50 mW/cm² gives 42.8 °C at 10 mm. This is probably on the high side, because some of the light "taken" by hair is scattered, not absorbed. `NP-THERM-BEZEL-001` §4.2 counts no hair.
- **The sensor would not see it.** It sits on the tile side, so the larger the gap, the less it knows about the scalp *(inf.)*. The 42 °C limit stands; this needs a bench test with hair before any build is chosen for its heat.

## 4. Electrodes: travel, force and comfort

- **Which sites are the problem.** In the tile-closest seating the typical gap is 4 to 9 mm at F, C and P, 9 to 12 mm at the forehead, and **20 to 26 mm at Oz** (T12). Oz sets the travel.
- **Travel needed.** In the present shell nine-site contact is 20 % at 12 mm, 63 % at 16, 88 % at 20 and 96 % at 25 (T11). In the longer, narrower shell it needs 25 mm or more. These figures let the helmet sit wherever the electrodes like best. With the tiles as close as possible, 25 mm gives 71 % and 46 %.
- **Room for it.** The tile is 12 to 16 mm deep (`NP-HELMET-GEOM-001` §2). A 25 mm single-stage spring cannot retract into that, so the electrode would have to telescope *(inf.)*.
- **Force per electrode.** 80 to 120 g is 0.8 to 1.2 N. Holding that range over 25 mm needs a spring half as stiff as today's. Keeping today's spring would leave 37 g at full reach (T9).
- **Is it enough?** The best force in the dry-electrode study was 2 to 3 N. These electrodes are semi-dry, so that figure may not carry over. If it does, nine electrodes would press with 18 to 27 N in total.
- **Comfort.** Over a 10 mm contact (my assumption) 80 to 120 g is 10 to 15 kPa. One study held 10 to 30 kPa on 14 head sites for 30 minutes ([Verwulgen](https://repository.tudelft.nl/record/uuid:802bc076-12f0-4477-9384-9401b1cee9b9), abstract; it gives no per-site limit). A smaller tip raises the pressure quickly.
- **Total and reaction.** Nine electrodes at 25 mm travel press with about 9 N. Of that, about 3 to 3.5 N lifts the helmet, and less than 1 N pushes it forward (T8). Weight or the fit band must hold that down. The helmet's weight is in no document, so I cannot say which.
- **Small and large heads.** At 12 mm travel a small head misses one site (Oz). The large 90th-percentile man touches at only five of nine, because long heads ride high in the present shell.
- **Position, not only contact.** An electrode fixed in the shell lands within 10 mm of all nine true sites on 70 to 75 % of adults, or 58 to 62 % if the helmet sits 5 mm high (T16). The 40 mm socket steps make that worse. A net scales with the head; its own budget is 8.7 mm (`NP-HW-EEGNET-001` §3.4), also untested.
- **With a net,** the force closes around the head through the net, not through the helmet. The electrodes must not carry the helmet's weight, so the helmet needs its own resting points.

## 5. The builds compared

| | a. Longer travel | b. Two hard sizes | **c. EEG net** | d. Sprung tiles | e. Fit-band electrodes |
|---|---|---|---|---|---|
| Nine sites touch: all / worst group (%) | 94–96 / 68–92 | 71 / 35 | 98 / 91 | 67 / 19 | 97 / 91 |
| Depends on how the helmet sits | Strongly | Strongly | **No** | Yes | Yes, for six sites |
| Mean tile gap (mm) | 10.3–11.1 | 6.5 | 12.8, or 10.9 with flatter electrodes | **2.8** | 10.3 |
| Mean gap on the large man, 90th percentile (mm, T3) | 13.3 present; 7.4 longer | 4.6 | More: the shell needs a 13 mm lift | Not calculated | 7.4 |
| Swapping a tile | As now | As now, but fewer tiles on the small size | As now; the net comes out first *(inf.)* | Harder: moving mount | As now |
| Sealing and cleaning | A long sliding seal at each electrode | As now | Net washes separately; tile seals unchanged | A moving seal at every tile | Pads wipe clean |
| Putting it on alone | Easy, but must sit right | The right size must be chosen first | **An extra step**; the net must line up | Easy | Easy |
| EEG noise from the tiles | Electrode inside a tile, next to its driver | The same | Tile switching right above; needs a guard (below) | The same, plus movement | Better at Fp and Oz; as now elsewhere |
| tDCS / tACS burn risk | Pads as decided; T1-B tACS as now | The same | **No stimulation in the net**, so no path through it | As a, with a moving contact | As a |
| Heat path | Unchanged | Unchanged per size; more space behind the small bowl | Unchanged | **Broken**: each tile needs a sliding thermal joint | Unchanged |
| Shielding | Unchanged | Second set of shield parts | Shell unchanged; rim opening slightly larger if lifted | Unchanged shell; moving cables add loops | Unchanged |
| Parts that change | T1-B tile and electrode | Both bowls, shield, coils, spreader | Net, connector, crown rests; T1-B leaves T1 | Every tile mount, seal, cable, heat joint | Fit band, its cable, three electrodes |
| Which way cost moves | Up a little | Up | Up for the net, down for T1-B | Up a lot | Up a little |

No cost figure is given here; `docs/np_cost_001.md` owns cost.

- **Noise under a net.** Without a guard, a 1 cm² electrode back 2 mm from a 24 V, 40 Hz switching face could pick up about 50 µV (T10). `SH2-DRC-16` allows less than 5 µV peak to peak. So a guard layer is needed, and `SH2-DRC-16` must be tested again with a net. `NP-HW-EEGNET-001` §5 already raises this.
- **Wet net and stimulation.** A thin film of salt water between two electrodes 25 mm apart could carry about a third of the current past the head (T10). In a 128-channel sponge net, spreading liquid measurably reduced EEG power ([Greischar 2004](https://depressioninstitute.uci.edu/wp-content/uploads/sites/37/greischar_cn04.pdf)). That is why I keep stimulation out of the net.
- **Partial contact hides from the charge limit.** The limit uses the area in the signed descriptor. If a quarter of the pad touches, the real density is four times higher and the commanded figure does not change *(inf.)*. This applies to pads in every build.
- **Sprung tiles collide.** Tiles 12 mm further in need 45.5 mm of spacing at the shell, which leaves about 77 % of them (T17).
- **What c gives up.** T1-B could give tACS at scalp sites above about 8 to 10 Hz. With T1-B gone, all T1 tACS uses the pads. Those pads are not yet specified (`OI-MMSOCK-11`).

## 6. Layer by layer

Layers from `NP-HELMET-GEOM-001` §2.

| Layer | Hard or flexible | Why |
|---|---|---|
| Optical window and 1 mm bezel | Stay hard, on the tile | The bezel sets the thermal gap; the window seals the tile |
| Electrode contact | **Should be flexible** | The only surface that must follow the scalp |
| Tile body, 12–16 mm | Stay hard | Board, emitters and heat path in one block |
| Socket wall and cable channel | **Must not flex** | Contacts, seals and keys need position; the field sensors sit here |
| Clamps and levers | Stay hard | They provide the clamping force |
| Service gap, 5–7 mm | Empty space | Bowls may move slightly apart here; the heat joint may not |
| Layer 4 absorber | Deleted | Not to come back (`REQ-CAV-04`) |
| Palladium-polyester fabric, 0.1 mm | Could be flexible | It is a fabric, but it must stay bonded and continuous |
| Mu-metal on PETG, 0.5 mm | **Must not flex** | Bending or denting mu-metal degrades its shielding |
| Carbon-fibre shell, 2.5 mm | Stay hard | Carries load and holds the shield's shape |
| Helmholtz coils | **Must not flex** | Cancellation relies on fixed coil-to-sensor geometry |
| Graphite heat spreader | Could bend once, at assembly | Repeated flexing would break the heat joint *(inf.)* |

**So a soft net inside does not soften anything outside it.** The hard shell works for all its layers. That document treats the tile face as the scalp contact surface (L0). On real heads the two are about 11 mm apart on average, so L0 is the tile face, not the scalp.

## 7. What the net does to the modular design

| Item | Effect of build c |
|---|---|
| Tile types | T1-B leaves T1. The nine places it took can hold light tiles, except where the electrode shades them |
| Socket contacts | Keep all 20. `ELEC`, `ELEC_SHLD` and `ELEC_REC` would sit unused in T1, but they keep builds a and e open, and the count is permanent once tooled |
| Connector | One new connector for the net: ten conductors and a guard (`NP-HW-EEGNET-001`) |
| Addressing | The net has no place in the module identity model today (`OI-EEGNET-11`) |
| Sizes | One shell, three net sizes as a starting point (`NP-HW-EEGNET-001` §3.3) |
| T2 | The same shell with a 21-site net for EEG. Clinical tACS and HD-tDCS need their own contact design; this work does not support putting them in a wet net |

### 7.1 Safety functions that rely on a tile in a keyed socket

The safety processor keeps every enable line in every build. The net carries signals only and enables nothing.

| Function | Today | With the net | What must be shown first |
|---|---|---|---|
| **Seizure halt at Oz** | Detector built, not armed (`REQ-FWHUB-67`). Placement check looks for an electrode type at socket 74 | Oz arrives on a fixed pin of the net connector. The net must identify itself. With no valid Oz signal, the goggles must not start or must halt, as `REQ-FWHUB-69` already says | That a missing, wrong-size, loose or **back-to-front** net is refused. Contact alone cannot show this: a reversed net has good contact and the wrong site |
| **Contact before stimulation** | Impedance check before and during a session | T1 stimulation is on the pads, so the check moves to the pads. The net's own contact check protects the signal, not the skin | That the safety processor measures the pads itself, and that uneven contact is caught, not only lost contact |
| Placement check by socket | Element type at each socket | Unchanged for light tiles; needs a new presence check for the net (`OI-EEGNET-06`) | A Class C presence check that fails closed |
| Tile temperature, current and light limits | In the tile and the safety processor | Unchanged | Scalp temperature with hair (section 3.2) |

- **At least as dependable as now?** It can be, but it is not shown. Today's key proves only that an electrode tile is at Oz, not that it touches: with today's travel, Oz touches on 26 % of adults ([headfit-report.md](headfit-report.md)).
- **The flicker block stays.** Until the detector is armed and proven, the goggles refuse 1 to 65 Hz (`REQ-FWHUB-65`). No build changes that, and the net is no reason to relax it.
- **Build e needs the same work** for Oz, because Oz leaves socket 74 there too.
- **Existing gaps the net inherits:** the impedance check has no excitation source (`OI-SWCI-34`), and its inputs are double-booked (`OI-SWCI-58`).

## 8. The net's 7 mm clearance (`NET-CAD-01`)

**It fails on both shells.** Neither shell passes with the tiles as close as they will go:

| Head | Present shell | 4 % longer, 6 % narrower |
|---|---|---|
| 62 cm circumference (three shapes) | The head does not go in | The head does not go in |
| US Army man, 95th percentile throughout | Does not go in | Goes in; 1.2 mm at P3/P4, 4.2 mm at C3/C4. Passes only if lifted 13 mm |
| US Army man, 90th percentile throughout | 1.5 mm at Oz, 6.4 mm at P3/P4. Passes only if lifted 4 mm | 1.2 mm at P3/P4, 3.7 mm at C3/C4. Passes only if lifted 13 mm |

- **It is not only a large-head problem.** Across all adults who go in, 12 % have 7 mm everywhere in the present shell and 4 % in the longer one. P3 and P4 are usually the tightest (T14).
- **Lifting the shell always fixes it.** The average lift is 5 to 6 mm for 7 mm of clearance, and 1.1 to 1.4 mm for 4 mm.
- **Two ways out:** flatter electrodes, or a shell with more room over P3/P4. The shell is not tooled yet, so the second is still open.
- The 62 cm heads here have the 90th-percentile height. The documents call the range 52 to 62 cm, but the modelled 62 cm head does not enter either shell. The head-fit study owns that question.

## 9. Recommendation

**Build c: one hard shell, a soft net for EEG only, stimulation on separate pads, and light tiles fixed in the shell.** It is the only build where contact does not depend on how the helmet sits, and it leaves every hard layer alone. The early view (hard shell outside, soft net inside) holds, with three changes: no stimulation in the net, the shell held off the crown, and flatter electrodes.

**Build e is the fallback.** It is simpler, needs no wet net and no lift, and calculates at 97 %. It loses to c because six sites still depend on seating: worn 5 mm high, it falls to 38 %.

**What would change my mind**

- Flat enough electrodes prove impossible *and* the shell cannot give more room at P3/P4: choose e.
- Noise under the tiles stays above 5 µV with a guard: choose e.
- People cannot put the net on correctly alone, or a reversed or loose net cannot be reliably refused: choose e.
- The fit system is shown to seat the helmet within about 2 mm every time: a and e become as good as c, and simpler *(inf.)*.
- The principal wants tACS at chosen scalp sites in T1: T1-B stays, and c loses much of its simplicity.
- Tile closeness matters more than one shell: use two head-shaped sizes. The net works in those too, at 7.4 to 9.8 mm.

## 10. What only a bench or fitting trial can settle

1. Whether a net holds all nine sites, and lands them within 10 mm, on small, large, long and round heads with straight, curly and thick hair.
2. How often people put it on correctly by themselves, and whether a reversed, loose or wrong-size net is always refused.
3. EEG noise under live tiles, with and without a guard.
4. Scalp temperature under a lit tile **with hair**, at several gaps.
5. Light reaching the scalp, and what PD1 and PD2 report, by gap, hair and skin tone, including bounced light against the ceiling.
6. How far the helmet really moves between and during wears. Every shell-fixed electrode result depends on this.
7. Force, pressure and comfort over a full session, and the helmet's weight.
8. Uneven contact on the stimulation pads, and whether the impedance check notices.
9. The inside size of the real shell, and real heads near 62 cm.

## 11. Limits of this work

- **Heads and seating.** Six modelled groups, 720 calculated heads, best possible seating, from [headfit.ts](headfit.ts). My base case returns its 20 % (nine sites) and 88 % (eight).
- **"Worn 5 mm high" is a harsh test.** The best seating for the electrodes is often at the edge of their reach, so a small shift loses a site.
- **The net is counted as working** on any head from 52 to 62 cm that goes in. That is an assumption, not a result.
- **Light.** Scalp reflectance (52 %) is a model value for 1064 nm (`NP-OPT-PSF-001` §4.2). Tile-face reflectance (40 %), beam width and PD2's field of view are not specified anywhere. T2 and T5 show how much they matter.
- **Values without a source** are listed under `ASSUMED` in [coupling.ts](coupling.ts). They are listed together as `UC-463` in the unjustified-choices register; any that enters a controlled document needs its own row.
- **Sources marked "search excerpt only"** were not opened; "abstract" means only the abstract was read. The Vasconcelos and Henderson figures come from a page summary.

## Appendix. Calculated tables

<!-- coupling.ts tables: begin -->

### T1. Light reaching the lit area of scalp, against gap
Average over the lit fields, as a percentage of what leaves the tile face (per unit area). Bald scalp. Bounces included unless the column says so.

| Gap (mm) | One tile | Two tiles | Seven tiles | Seven, no bounces | Seven, narrow emitters | One tile, narrow emitters | Edge of a seven-tile zone, 10–90 % (mm) | Light landing outside one tile (%) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 114 | 114 | 115 | 94 | 119 | 118 | 5 | 3 |
| 2 | 105 | 106 | 108 | 88 | 114 | 113 | 6 | 7 |
| 3 | 98 | 99 | 103 | 84 | 110 | 108 | 8 | 11 |
| 5 | 86 | 89 | 95 | 78 | 103 | 99 | 13 | 21 |
| 8 | 72 | 76 | 86 | 71 | 96 | 89 | 20 | 33 |
| 10 | 64 | 68 | 81 | 68 | 92 | 83 | 25 | 40 |
| 12 | 57 | 62 | 77 | 65 | 89 | 77 | 29 | 46 |
| 15 | 48 | 54 | 71 | 61 | 84 | 70 | 36 | 54 |
| 20 | 37 | 44 | 63 | 55 | 78 | 59 | 46 | 64 |
| 25 | 29 | 36 | 57 | 50 | 73 | 50 | 55 | 71 |
| 30 | 24 | 31 | 52 | 46 | 68 | 43 | 65 | 77 |

### T2. Every tile lit: average over the scalp by bounce strength
Wide flat array. The average does not depend on the gap. Percentage of face output; 77 is what arrives with no bounces, because the dark seams are averaged in.

| Scalp sends back | Face sends back 20 % | Face sends back 40 % | Face sends back 80 % |
|---|---:|---:|---:|
| 30 % | 81 | 87 | 101 |
| 52 % | 85 | 96 | 130 |
| 65 % | 88 | 103 | 159 |

### T3. The same in the real gap, with curved shell and head
Ray trace, 24,000 rays, every tile lit, tile-closest seating, face sends back 40 %.

| Shell | Head | Mean gap (mm) | Lands on scalp first time (%) | With bounces (%) | Leaves at the rim (%) | Lands below the scalp edge (%) | By region: front / crown / sides / rear (%) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Present | small: Chinese women, 5th percentile | 13.7 | 61 | 77 | 15 | 17 | 77 / 113 / 65 / 62 |
| Present | median: US Army men | 9.9 | 75 | 95 | 9 | 8 | 96 / 109 / 84 / 93 |
| Present | large: US Army men, 90th percentile | 13.3 | 76 | 98 | 7 | 1 | 87 / 96 / 94 / 120 |
| 4 % longer, 6 % narrower | small: Chinese women, 5th percentile | 13.4 | 62 | 78 | 14 | 16 | 73 / 112 / 70 / 61 |
| 4 % longer, 6 % narrower | median: US Army men | 8.8 | 77 | 97 | 8 | 8 | 93 / 117 / 92 / 85 |
| 4 % longer, 6 % narrower | large: US Army men, 90th percentile | 7.4 | 83 | 105 | 6 | 3 | 96 / 116 / 101 / 100 |
| Head-shaped, one size | small: Chinese women, 5th percentile | 12.0 | 63 | 80 | 12 | 18 | 62 / 112 / 72 / 72 |
| Head-shaped, one size | median: US Army men | 6.3 | 79 | 100 | 6 | 10 | 91 / 119 / 95 / 90 |
| Head-shaped, one size | large: US Army men, 90th percentile | 4.6 | 87 | 110 | 4 | 4 | 108 / 123 / 105 / 103 |

### T4. Hair
Seven tiles lit at 10 mm. Loss is per pass; light returning from the scalp crosses the hair again.

| Hair takes per pass | Reaches scalp (% of face output) | Return to PD2, against bald |
|---|---:|---:|
| 0 % | 81 | 1.00 |
| 20 % | 61 | 0.59 |
| 35 % | 47 | 0.38 |
| 50 % | 35 | 0.21 |
| 98 % | 2 | 0.00 |

### T5. What the dose meter would report
The shipped formula works out to reported ∝ PD1² ÷ PD2. PD1 is held constant. The meter is taken as exactly right for a seven-tile zone at 1 mm on a bald scalp. "Reported ÷ true" above 1 means the person gets less than the record says.

| Case | Gap (mm) | True dose rate | Reported, PD2 sees widely | Reported ÷ true | Reported, PD2 sees 15° cone | Reported ÷ true |
|---|---:|---:|---:|---:|---:|---:|
| Seven tiles, bald | 1 | 1.00 | 1.00 | 1.00 | 1.00 | 1.00 |
| Seven tiles, bald | 3 | 0.89 | 0.92 | 1.03 | 0.91 | 1.02 |
| Seven tiles, bald | 5 | 0.83 | 0.94 | 1.14 | 0.90 | 1.08 |
| Seven tiles, bald | 10 | 0.71 | 1.08 | 1.52 | 0.95 | 1.34 |
| Seven tiles, bald | 15 | 0.62 | 1.24 | 2.00 | 1.05 | 1.68 |
| Seven tiles, bald | 20 | 0.55 | 1.45 | 2.61 | 1.15 | 2.08 |
| One tile, bald | 1 | 0.99 | 1.01 | 1.02 | 1.00 | 1.01 |
| One tile, bald | 5 | 0.75 | 1.08 | 1.44 | 0.97 | 1.29 |
| One tile, bald | 10 | 0.55 | 1.69 | 3.05 | 1.20 | 2.17 |
| One tile, bald | 20 | 0.32 | 4.09 | 12.58 | 2.08 | 6.41 |
| Seven tiles, hair takes 20 % | 10 | 0.53 | 1.81 | 3.43 | 1.60 | 3.03 |
| Seven tiles, hair takes 50 % | 10 | 0.31 | 5.01 | 16.22 | 4.41 | 14.29 |
| Seven tiles, darker scalp (30 % back) | 10 | 0.65 | 2.02 | 3.09 | 1.78 | 2.72 |
| Seven tiles, paler scalp (65 % back) | 1 | 1.06 | 0.73 | 0.69 | 0.73 | 0.69 |
| The same | 10 | 0.75 | 0.81 | 1.08 | 0.71 | 0.96 |

### T6. Blur at the cortex
Scalp edge combined with the 26.2 mm floor of `NP-OPT-PSF-001` as the root of the sum of squares (my approximation).

| Gap (mm) | Edge at scalp (mm) | Edge at cortex (mm) |
|---|---:|---:|
| 1 | 5 | 27 |
| 2 | 6 | 27 |
| 3 | 8 | 27 |
| 5 | 13 | 29 |
| 8 | 20 | 33 |
| 10 | 25 | 36 |
| 12 | 29 | 39 |
| 15 | 36 | 44 |
| 20 | 46 | 53 |
| 25 | 55 | 61 |
| 30 | 65 | 70 |

### T7. Scalp temperature against gap
Steady, °C. Core 37 °C, scalp resistance 0.035 m²K/W, 5 % of the light left in the scalp, all from `NP-THERM-BEZEL-001` §4.2; still air plus radiation across the gap; hair as a 1.3 mm layer (my model). The limit is 42 °C at the scalp.

| Gap (mm) | Hair none, 50 mW/cm², face 42 °C | Hair none, 100 mW/cm², face 42 °C | Hair none, 200 mW/cm², face 42 °C | Hair 35 %, 50 mW/cm², face 42 °C | Hair 35 %, 100 mW/cm², face 42 °C | Hair 35 %, 200 mW/cm², face 42 °C | Hair none, 100 mW/cm², face 50 °C |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | 40.0 | 40.5 | 41.3 | 41.8 | 44.6 | 50.1 | 44.7 |
| 3 | 39.3 | 39.8 | 41.0 | 42.3 | 46.1 | 53.7 | 42.5 |
| 5 | 39.0 | 39.7 | 40.9 | 42.6 | 47.0 | 55.8 | 41.9 |
| 10 | 38.8 | 39.5 | 40.8 | 42.8 | 47.7 | 57.4 | 41.3 |
| 15 | 38.7 | 39.4 | 40.8 | 42.9 | 47.9 | 57.9 | 41.1 |
| 20 | 38.7 | 39.4 | 40.8 | 42.9 | 48.0 | 58.2 | 41.0 |

### T8. Force on the head from nine sprung electrodes
Best seating for EEG in the present shell at each travel. Force falls evenly from 120 g flush to 80 g fully out. Vectors use the scalp normal at each site. "Lift" pushes the helmet up off the head.

| Head | Travel (mm) | Touching | Sum of forces (N) | Lift on the helmet (N) | Push along the head (N) |
|---|---:|---:|---:|---:|---:|
| small: Chinese women, 5th percentile | 12 | 8 of 9 | 7.2 | 3.1 | 1.3 forward |
| median: US Army women | 12 | 8 of 9 | 7.3 | 3.1 | 1.0 forward |
| median: US Army men | 12 | 9 of 9 | 8.3 | 3.0 | 0.3 forward |
| large: US Army men, 90th percentile | 12 | 5 of 9 | 4.6 | 0.8 | 0.8 back |
| small: Chinese women, 5th percentile | 25 | 9 of 9 | 8.7 | 3.4 | 0.4 forward |
| median: US Army women | 25 | 9 of 9 | 9.5 | 3.5 | 0.9 forward |
| median: US Army men | 25 | 9 of 9 | 9.5 | 3.4 | 0.5 forward |
| large: US Army men, 90th percentile | 25 | 9 of 9 | 9.1 | 3.1 | 0.2 forward |

### T9. Pressure and spring
Contact taken as 10 mm across (0.79 cm²); the documents give no contact size.

| Travel (mm) | Spring rate to stay within 80–120 g (N/mm) | Force if today's rate is kept, flush at 120 g (g at full reach) | Pressure at 80 g (kPa) | Pressure at 120 g (kPa) |
|---|---:|---:|---:|---:|
| 12 | 0.033 | 80 | 10.0 | 15.0 |
| 16 | 0.025 | 67 | 10.0 | 15.0 |
| 20 | 0.020 | 53 | 10.0 | 15.0 |
| 25 | 0.016 | 37 | 10.0 | 15.0 |
| 30 | 0.013 | 20 | 10.0 | 15.0 |

### T10. Two electrical estimates for a net under the tiles
First order, my arithmetic. (a) Pickup by an unshielded 1 cm² electrode back facing a switching conductor that swings 24 V at 40 Hz, into 20 kΩ of contact impedance. (b) Share of tACS or tDCS current that takes a 10 mm wide, 0.2 mm deep film of saline (1.4 S/m) between two electrodes 25 mm apart instead of a 5 kΩ path through the head.

| Distance to tile face (mm) | Pickup (µV) |
|---|---:|
| 1 | 106.8 |
| 2 | 53.4 |
| 5 | 21.4 |
| 10 | 10.7 |
| 15 | 7.1 |

| Path between electrodes | Resistance (kΩ) | Current that bypasses the head (%) |
|---|---:|---:|
| Wet film as described | 9 | 35.9 |
| The document's wet limit (REQ-NET-09) | 100 | 4.8 |
| The document's dry limit | 10000 | 0.0 |

### T11. Longer electrode travel (build a)
Percent of adults, six groups pooled, 720 calculated people. "Best for EEG" lets the helmet sit wherever most electrodes touch; "best for tiles" is the seating with the smallest average tile gap. Both assume perfect seating.

| Shell | Travel (mm) | Eight sites, best for EEG | Nine sites, best for EEG | Nine sites, best for tiles | Nine sites, best for EEG, worst group |
|---|---:|---:|---:|---:|---:|
| Present | 12 | 88 | 20 | 10 | 0 |
| Present | 16 | 97 | 63 | 29 | 16 |
| Present | 20 | 98 | 88 | 48 | 58 |
| Present | 25 | 98 | 96 | 71 | 92 |
| Present | 30 | 98 | 97 | 95 | 92 |
| 4 % longer, 6 % narrower | 12 | 97 | 7 | 3 | 0 |
| 4 % longer, 6 % narrower | 16 | 100 | 34 | 10 | 1 |
| 4 % longer, 6 % narrower | 20 | 100 | 69 | 20 | 19 |
| 4 % longer, 6 % narrower | 25 | 100 | 94 | 46 | 68 |
| 4 % longer, 6 % narrower | 30 | 100 | 99 | 82 | 97 |

### T12. Gap at each electrode site, tile-closest seating
mm, people who go in: 5th / 50th / 95th percentile. "Off" is the share for whom the site is past the shell's edge.

| Shell | Fp1/2 | F3/4 | C3/4 | P3/4 | Oz |
|---|---:|---:|---:|---:|---:|
| Present inner face | 5.9 / 9.3 / 16.8 | 3.8 / 7.4 / 11.9 | 5.1 / 8.5 / 12.7 | 1.6 / 4.5 / 9.0 | 7.4 / 20.3 / 28.7, off 0 % |
| 4 % longer, 6 % narrower | 7.7 / 12.0 / 21.3 | 2.7 / 5.3 / 9.5 | 2.9 / 5.1 / 8.9 | 1.5 / 4.3 / 8.2 | 13.6 / 25.9 / 33.3 |
| Head-shaped, one size, 99th percentile length, 97th breadth and height | 5.4 / 14.9 / 25.7 | 5.1 / 9.1 / 13.8 | 1.7 / 3.8 / 7.3 | 3.1 / 6.2 / 10.2 | 4.3 / 9.7 / 15.6 |

### T13. The builds side by side
Percent of adults, pooled. For the net, contact is counted when the head goes in and is within 52 to 62 cm, the range the net's sizes are planned for; it assumes the net itself keeps contact, which no test has shown. Build e is counted the same way for its three band electrodes. Tile gap is the average over the scalp-facing face among those who go in.

| Build | Head goes in | All nine sites in contact | Worst group, nine sites | All nine, helmet worn 5 mm high | Mean tile gap (mm) | Tile face within 12 mm (%) |
|---|---:|---:|---:|---:|---:|---:|
| Today: present shell, 12 mm | 98 | 20 | 0 | 1 | 11.1 | 58 |
| a. Present shell, 25 mm travel | 98 | 96 | 92 | 30 | 11.1 | 58 |
| a. 4 % longer, 6 % narrower, 25 mm travel | 100 | 94 | 68 | 27 | 10.3 | 66 |
| b. Two head-shaped sizes, 12 mm | 96 | 71 | 35 | 28 | 6.5 | 90 |
| b. The same, 16 mm | 96 | 88 | 76 | 34 | 6.5 | 90 |
| c. Present shell with net, 7 mm kept clear | 98 | 95 | 91 | not affected | 13.3 | 45 |
| c. Present shell with net, 4 mm kept clear | 98 | 95 | 91 | not affected | 11.6 | 56 |
| c. 4 % longer, 6 % narrower, with net, 7 mm kept clear | 100 | 98 | 91 | not affected | 12.8 | 53 |
| c. 4 % longer, 6 % narrower, with net, 4 mm kept clear | 100 | 98 | 91 | not affected | 10.9 | 64 |
| c. Two head-shaped sizes, with net, 7 mm kept clear | 96 | 94 | 89 | not affected | 9.8 | 79 |
| c. Two head-shaped sizes, with net, 4 mm kept clear | 96 | 94 | 89 | not affected | 7.4 | 89 |
| d. Present shell, tiles sprung 8 mm, pods 12 mm on them | 98 | 48 | 3 | not calculated | 4.7 | 90 |
| d. Present shell, tiles sprung 12 mm, pods 12 mm on them | 98 | 67 | 19 | not calculated | 2.8 | 97 |
| e. Present shell, Fp1, Fp2 and Oz on the fit band | 98 | 87 | 82 | 12 | 11.1 | 58 |
| e. 4 % longer, 6 % narrower, the same | 100 | 97 | 91 | 38 | 10.3 | 66 |

### T14. Room for the net under the shell, all adults
Share of people who go in with at least the stated clearance at every electrode site the shell covers.

| Shell | Clearance (mm) | Clear in the tile-closest seating (%) | Tightest site, typical | Clear once the shell is held off the crown (%) | Average lift needed (mm) |
|---|---:|---:|---:|---:|---:|
| Present inner face | 7 | 12 | P3/4 | 100 | 5.1 |
| Present inner face | 4 | 55 | P3/4 | 100 | 1.1 |
| 4 % longer, 6 % narrower | 7 | 4 | P3/4 | 100 | 5.8 |
| 4 % longer, 6 % narrower | 4 | 36 | P3/4 | 100 | 1.4 |

### T15. NET-CAD-01 on the largest heads
Gap in mm at each site, tile-closest seating. The 62 cm heads take the pooled 90th percentile height.

| Shell | Head | Length × breadth | Goes in | Fp1/2 | F3/4 | C3/4 | P3/4 | Oz | 7 mm clear |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Present | 62 cm, long (breadth 72 % of length) | 221 × 159 | **no** | off the edge | 28.1 | 33.4 | 14.8 | off the edge | head does not go in |
| Present | 62 cm, average (78 %) | 214 × 167 | **no** | off the edge | 25.0 | 29.7 | 14.6 | off the edge | head does not go in |
| Present | 62 cm, round (85 %) | 206 × 175 | **no** | off the edge | 20.2 | 23.3 | 12.5 | off the edge | head does not go in |
| Present | US Army men, 90th percentile throughout | 208 × 161 | yes | 13.4 | 15.2 | 13.4 | **6.4** | **1.5** | only if lifted 4 mm |
| Present | US Army men, 95th percentile throughout | 211 × 163 | **no** | off the edge | 20.5 | 18.7 | 9.7 | off the edge | head does not go in |
| 4 % longer, 6 % narrower | 62 cm, long (breadth 72 % of length) | 221 × 159 | **no** | off the edge | 21.9 | 24.5 | 11.3 | off the edge | head does not go in |
| 4 % longer, 6 % narrower | 62 cm, average (78 %) | 214 × 167 | **no** | off the edge | 18.7 | 20.7 | 10.9 | off the edge | head does not go in |
| 4 % longer, 6 % narrower | 62 cm, round (85 %) | 206 × 175 | **no** | off the edge | 17.5 | 20.0 | 14.1 | off the edge | head does not go in |
| 4 % longer, 6 % narrower | US Army men, 90th percentile throughout | 208 × 161 | yes | 8.8 | 8.0 | **3.7** | **1.2** | 11.6 | only if lifted 13 mm |
| 4 % longer, 6 % narrower | US Army men, 95th percentile throughout | 211 × 163 | yes | 8.5 | 8.9 | **4.2** | **1.2** | 9.2 | only if lifted 13 mm |

### T16. How far from the true site a shell-fixed electrode lands
mm along a straight line, people who go in: median / 95th percentile, and the share within the 10 mm tolerance of `NP-HW-EEGNET-001` §3.4. Each electrode is fixed at the place that is right for the median head. Sockets come in 40 mm steps, so the real figure is worse unless the electrode can be moved within its tile. The net's own budget is 8.7 mm, also untested.

| Shell and seating | Fp1/2 | F3/4 | C3/4 | P3/4 | Oz | All nine within 10 mm (%) |
|---|---:|---:|---:|---:|---:|---:|
| Present inner face, tile-closest | 3 / 7 | 3 / 6 | 4 / 12 | 5 / 17 | 4 / 15 | 70 |
| Present inner face, 5 mm high | 7 / 12 | 6 / 10 | 6 / 13 | 6 / 19 | 6 / 19 | 58 |
| 4 % longer, 6 % narrower, tile-closest | 1 / 6 | 3 / 6 | 4 / 12 | 6 / 17 | 5 / 15 | 75 |
| 4 % longer, 6 % narrower, 5 mm high | 5 / 10 | 5 / 8 | 6 / 14 | 8 / 21 | 7 / 20 | 62 |
| Head-shaped, one size, 99th percentile length, 97th breadth and height, tile-closest | 1 / 5 | 3 / 6 | 4 / 10 | 5 / 15 | 6 / 17 | 79 |
| Head-shaped, one size, 99th percentile length, 97th breadth and height, 5 mm high | 5 / 9 | 5 / 9 | 6 / 11 | 6 / 17 | 7 / 20 | 72 |

### T17. Sprung tiles run into each other (build d)
Tiles that move inward close up like the staves of a barrel. Shell radius 100 mm (typical inside radius here).

| Inward travel (mm) | Pitch needed at the shell so 40 mm tiles do not touch (mm) | Tiles left, against today's 40 mm pitch (%) |
|---|---:|---:|
| 5 | 42.1 | 90 |
| 8 | 43.5 | 85 |
| 12 | 45.5 | 77 |
| 15 | 47.1 | 72 |

<!-- coupling.ts tables: end -->

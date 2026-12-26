# Two helmet sizes: what changes physically, and what it does to safety, manufacture and approval

2026-12-25. Working notes for the two-size investigation, not a controlled document. All fit and shape figures are **calculated on modelled heads and shells; nothing has been measured**.
They come from [curvature.ts](curvature.ts) and [hardware-calc.ts](hardware-calc.ts) (`geom` 11 s, `fit` 55 s), which use [headfit.ts](../headfit.ts). Figures marked *(inf.)* are my inference.
Sizes compared: **small** 195 × 156 mm inside, 620 cm²; **large** 214 × 167 mm inside, 735 cm² ([headfit-report.md](../headfit-report.md) §4).

## 1. Answers

1. **Yes, the helmet can change size without changing the module.** One 40 mm tile, with the same contacts, clamp and bezel, serves both. What changes is how many sockets there are, not the socket.
2. **Yes, the 87 mm module curvature still works with two sizes.** It fits both head-shaped sizes better than it fits the present shell. Tile and socket share the curvature, so contacts and gasket never see the helmet size.
3. **The stated 1.04 mm worst case is too low, for one size or two.** At the tile corner the shell and tile differ by about 2 to 2.5 mm at the 95th percentile. This is a shell-design allowance, not a reason to change the tile.
4. **Two sizes mainly buy closer tiles.** They do not by themselves fix the electrodes. If EEG contact were the only goal, longer electrode travel in one shell does more.
5. **One outer shell with two inner bowls fits geometrically.** It leaves 5 to 10 mm of extra space behind the small bowl. Whether heat crosses that space depends on a heat path that has not been designed yet.
6. **The most important safety finding: a small head in the large helmet loses Oz.** Oz is in reach for 92 % of small-helmet users in the small size, and 13 % of the same people in the large.

## 2. The module

### 2.1 Tile face against the shell and the head

Height difference at the tile corner, in mm, for the 87 mm tile:

| Surface | `curvature.ts`, 95th percentile | `hardware-calc.ts`, worst corner of each tile: median / 95th percentile | Corner towards the head / away from it (95th / 5th percentile) |
|---|---:|---:|---:|
| Present shell | 3.45 | 1.73 / 4.70 | +2.45 / −1.45 |
| Small | 2.05 | 1.45 / 2.41 | +1.62 / −1.43 |
| Large | 2.18 | 1.27 / 2.51 | +1.77 / −1.09 |
| Scalp: 5th percentile / median / 95th percentile head | 1.25 / 1.76 / 2.32 | not run | not run |

`curvature.ts` uses the document's formula with the local curvature. `hardware-calc.ts` measures the real corners, so it also sees the shape change across a tile. On a 100 mm sphere it returns the exact answers (0.42 mm at the corner, no step).

**What the 1.04 mm really is.** `NP-HEX-ZM-001` §3 gives Δs = (W²/6) × |1/R_s − 1/87|. With W = 40 and R_s = 65 mm this is 1.04 mm; with 130 mm it is 1.01. So it is the corner error against **a perfect sphere of 65 or 130 mm, the assumed limits of the skull**. It was never computed on a shell.

- Head-shaped shells have flat areas: local radius runs from 60 to 201 mm on the small and 64 to 233 mm on the large. At 233 mm the same formula gives 1.92 mm.
- The document's "~0.25 mm" for most of the vault is also low. The median is 0.9 to 1.2 mm on the modelled scalps and 1.0 to 1.1 mm on the two shells.
- **Proposed correction:** state 1.04 mm as "for local radii of 65 to 130 mm", and add about 2.0 to 2.5 mm at the 95th percentile for the shell chosen. The same figure is repeated in `NP-HELMET-GEOM-001` §2.
- The allowance in §3.1, a window of 0.5 to 1.0 mm plus a gasket of up to 0.8 mm, adds up to 1.8 mm at most. It does not cover 2.4 mm. The shell has to.

### 2.2 Tile back against the socket floor: `CURV-1` confirmed

- Tile and socket share one curvature because any tile goes in any socket (`NP-HEX-ZM-001` §3.1, `CURV-1`). **Helmet size does not enter.** Contact wipe, gasket squeeze and the 20-contact array are the same on both sizes.
- The contact array spans 18 to 20 mm, over which an 87 mm curve is 0.467 to 0.577 mm deep, against 0.30 mm of wipe (`SH2-DRC-08`). That is why the pair must be curved together. It is unchanged by a second size.
- **One condition.** The pocket must be cut to the tile's curve and set tangent to the shell, not blended into the shell's own curve.

### 2.3 What the mismatch does

| Where | Effect | Size-dependent? |
|---|---|---|
| Gasket and bezel seal | None. The gasket seals tile to socket rim, and both are cut to 87 mm (`NP-TOOL-HEXTILE-001` F-TH-06) | No |
| Socket contacts | None | No |
| Step between neighbouring tiles | Median 1.30 mm small, 1.20 large; 95th percentile 2.16 and 1.98. Present shell: 1.75 and 4.08. **It comes from the shell twisting between tiles, so changing the module curvature does not remove it** (same result at 100 mm) | Slightly |
| Angle between neighbouring faces | About −9° to +14° | Slightly |
| Gap between tile backs, 14 mm deep | 3 to 8.5 mm extra, median 6.1 small, 5.6 large. Room for clamp bosses is about the same | Hardly |
| Inner-bowl wall | The 2.0 to 2.5 mm wall cannot absorb a 2.4 mm corner error, so the bowl must be faceted, tile by tile *(inf.)* | Both |
| Pressure on the head | A corner may stand 1.6 to 1.8 mm towards the head, plus the 1.0 mm bezel. Tight fits need a pressure check there *(inf.)* | Both |

### 2.4 Would a flatter tile be better?

| Module curvature | Small: `curvature.ts` best / worst corner 95 % | Large: the same | Wipe geometry, 20 mm span |
|---|---|---|---|
| 87 mm (decided) | 2.05 / 2.41 | 2.18 / 2.51 | 0.577 mm |
| 95 mm | **1.83** / 2.20 | not run / 2.24 | 0.528 mm |
| 100 mm | not run / 2.08 | not run / 2.10 | 0.501 mm |
| 103 mm | not run / 2.17 | **1.70** / 2.01 | 0.487 mm |

**A single value of 95 to 100 mm suits both sizes slightly better: about 0.2 to 0.4 mm at the corner.** That is small beside an average tile gap of 6.6 mm. It reopens `CURV-1`, `NP-HEX-ZM-001` §3, `NP-HELMET-GEOM-001` §2, the tile and socket moulds, the window and the contact test. It must never become two values, one per size, because tiles would stop being interchangeable.

**Recommendation: keep 87 mm now.** Check it once more when the final shell surface is frozen and before the tile mould is cut. That is the last cheap moment to change it.

## 3. Part by part

**Design rule that keeps parts common.** Both outer shells carry identical *interface patches*: the same local shape and hole pattern at the back (hub, wiring boss, dial), forehead (bridge, front latches), each temple (goggles, wing) and each ear (cup). Only the surface between patches changes size. Every tile socket and cluster footprint comes from one library. *(inf.; no document states this rule today)*

| Part | Common or per size | Why, and the condition |
|---|---|---|
| Tiles, all types; blanking plugs | **Common** | §2. `NP-ART-001` A1 is one universal mould |
| Socket cell and contact array | **Common design**, moulded into each bowl | Same cell, different count |
| Inner bowl | **Per size** | Shape, socket count, laminated wiring |
| Outer bowl (carbon fibre) | **Per size**, or common with a shared outer shell (§8) | Holds the shape |
| Mu-metal liner, palladium layer, graphite spreader, overwrap | **Same material and thickness, per-size cut pattern**; the mu-metal is one unbroken piece (`NP-HEX-ZM-001` §5.3(d)), so its forming tool is per size | Follows the outer bowl |
| Cluster clamp plates | **Common family is possible** | The neighbour tile sits 4.3 to 13.1 mm below the centre tile depending on place, but only 0.3 to 1.5 mm differently between sizes. A plate set midway is up to about 0.7 mm off, which uses most of the ±0.80 mm plunger allowance (`hardware-detail.md` §4.3). Give plungers more travel, or accept a few per-size plates |
| Cluster actuators, plungers, ejector springs | **Common** | |
| Cluster controller boards | **Common** | Already one board with capacity for 8 sockets (`NP-DRV-SHELL-002` §3.2). The number fitted changes with the layout |
| Controller tails | **Per size and per position**, unless one length with a slack loop fits | Laminated in, bend radius at least 12.5 mm (`REQ-BR2-01`), 300 mm at most for the data link. No tail length is on file |
| Posterior wiring board (PAN), boss contacts | **Common**, with contacts for the larger count | Unused positions tied off as already required |
| Hub, hub circuit board, fan, ports | **Common** | Needs the common back patch. No hub mounting exists yet (`OI-HTOOL-01`) |
| Helmholtz coils and formers | **Per size**, or common with a shared outer shell | §5.3 |
| Coil driver, fluxgate parts | **Common**; sensor positions and calibration per size | |
| Rim latches, bond fingers, latch sensors | **Common** | On the patches |
| Rim gasket (conductive bead) | **Same section, per-size length** | A wrong-length bead leaves a gap, and the seam decides radio shielding (`NP-EMC-CAV-001`, `OI-EMCCAV-16`) |
| Electrode pods and tile-mounted electrodes | **Common** | Which sockets hold them is per size |
| Electrode net, if chosen | **Per net size**, separate from shell size | `NP-HW-EEGNET-001` §3.3 plans 3 sizes |
| Dial, lace | **Common** dial; lace length probably per size | Same reel and cycle rating |
| Forehead bridge, temple wings | **Common** | |
| Goggles, shades, guards | **Common** | Needs the common temple patch. The arm must take up about 5.5 mm a side. No goggle mount is specified (`review/D-mechanical.md` §4.10) |
| Audio cups | **Common** | Arm needs the same extra adjustment |
| Nasal probe, ear clip, neck accessory, scalp pads, case accessories | **Common** | None touches the shell shape |
| TMS window (T2) | **Same patch, per-size position**; T1 bowls have none (`NP-REG-UPG-001` §7.4) | Aim point must be checked on each size |
| T2 wet-gel cap | **Own sizes** | Sizing is not set (`NP-HW-TCAP-001` §8) |
| Carry case | **Common**, sized for the large, with an insert | Outside about 273 × 226 mm large, 254 × 215 small |
| Box, label, serial, instructions | **Per size** label and identifier; common instructions | §7 |
| Chin or other strap | None is specified | |

## 4. Fit and choosing a size

### 4.1 Who each size serves

480 calculated adults, six groups counted equally:

| | Small | Large only | Neither |
|---|---:|---:|---:|
| Share of adults | 32 % | 65 % | 3 % |
| Head length, 5th to 95th percentile | 167–189 mm | 178–206 mm | |
| Head breadth | 137–153 mm | 143–163 mm | |
| Circumference | 516–561 mm | 549–594 mm | |
| US Army men / women | 6 / 43 % | 85 / 58 % | 9 / 0 % |
| US civilian men / women | 10 / 51 % | 85 / 49 % | 5 / 0 % |
| Chinese men / women | 18 / 65 % | 78 / 34 % | 5 / 1 % |

- **Nobody fits the small and not the large.** The overlap is therefore the whole small group. The large is the safe fallback for getting in, but not for performance.
- **Mixed zone:** circumferences of 534 to 566 mm occur in both groups, so circumference alone cannot decide there.
- **Neither size reaches a 62 cm head**, and nor does the present shell ([coupling-report.md](../coupling-report.md) table T15). The "52 to 62 cm" claim needs correcting either way. The large should be a little longer.

### 4.2 How to pick

| Rule | Told small, does not go in (exchange) | Told large, small would fit (looser) |
|---|---:|---:|
| Circumference up to 546 mm = small | 1.7 % | 12.9 % |
| Circumference up to 552 mm = small | 5.0 % | 7.7 % |
| Length up to 174 mm = small | 1.7 % | 26.0 % |
| **Length up to 188 mm and breadth up to 153 mm = small** | **1.7 %** | **5.0 %** |

**Recommendation: size by length and breadth, not by tape round the head.** Put a cheap card or strap gauge in front of the purchase, or a trial shell in clinics. These rates assume perfect measurement; home measurement will be worse.

**Between sizes:** choose the small if it seats fully, because everything works better in it. Hair can overrule this.

### 4.3 The wrong size

| | Average tile gap | Side gap | Tile face within 12 mm | Oz in reach | All nine sites |
|---|---:|---:|---:|---:|---:|
| Small head, small helmet | 5.2 mm | 4.8 mm | 97 % | 92 % | 89 % |
| The same heads, large helmet | 9.6 mm | 9.8 mm | 70 % | 13 % | 6 % |
| Large head, large helmet | 7.2 mm | 6.4 mm | 87 % | 76 % | 65 % |
| Large head, small helmet | Does not seat: the edge stops a median 23.6 mm short of a full pod | | | | |

Too small announces itself. **Too large is silent, and is the case to design against.**

### 4.4 Hair and children

- Both sizes assume 1.3 mm of flattened hair. At 3 mm, 15 % of adults move from small to large and 11 % fit neither. At 5 mm, 28 % fit neither. Thick or braided hair is an access problem two sizes do not solve.
- **Children.** The product is for adults of 18 and over (`NP-IFU-001`, IFU-33 and IFU-34). A small size will physically fit many children *(inf., general knowledge)*. Call it "Size 1" or "Small adult", never "youth", and print the age limit on it.

### 4.5 Does two sizes remove the need for longer electrode travel?

**No, it reduces it.** Percent of adults with all nine sites in contact:

| Build | 12 mm travel | 15–16 mm | 25 mm |
|---|---:|---:|---:|
| Present shell (T13, T11) | 20 | 63 | 96 |
| Two sizes (T13) | 71 | 88 | not run |
| Present shell, Fp1, Fp2 and Oz on the fit band (T13) | 89 | | |

Two sizes with 16 mm of travel passes 75 % in every group (worst 76 %). Two sizes with today's 12 mm does not (worst 35 %).

## 5. Safety and risk

**Unchanged by size:** the safety processor keeps every stimulation enable line; charge, light and 42 °C limits are per area, so they do not relax for either size. Nothing below replaces a control.

### 5.1 New or changed hazards

| Hazard | What happens | Control I would propose |
|---|---|---|
| **Large helmet on a small head** | Oz and other electrodes miss the scalp; the seizure stop would have no signal; light spreads | Confirm Oz contact by impedance before **any** flashing-light session and refuse without it, whatever the size label says. Today the detector is not built and the goggles refuse 1–65 Hz (CLAUDE.md §4.2); keep that until both exist |
| Wrong size recorded in the unit | Light lands on other sites; field cancellation uses the wrong table | The shell itself carries its size, read by hardware. Any disagreement with the hub's signed record refuses the session. **A hub-only record is not enough, because a hub can be moved in service** |
| Hub or harness from the other size | As above, or stressed wiring | Common hub; tails laminated in, so not swappable; mechanical key between inner and outer bowls |
| Unused controller positions left floating | A false reading of an absent socket | Already ruled: tie them asserted (`NP-DRV-SHELL-002` §6.1). Test per size |
| Wrong-length rim bead | Radio shielding fails by 18.6 dB with the bead missing or lifted (`OI-EMCCAV-16`) | Part marked by size; length makes misfit obvious |
| Tight fit | Bezel corners or pods press on the scalp | Pressure test at the largest head each size accepts. Pod force stays 80–120 g |
| Same tiles, smaller shell | The small shell has 12 % less outside area (1,089 against 1,239 cm²), so the same watts run about 1.14 times hotter above room | Set the whole-helmet heat budget per size. Per-tile temperature cut-offs stay |

### 5.2 Which size is worst case

| Test | Article(s) to test |
|---|---|
| Scalp and shell temperature (`THERM-1b`), covered helmet | **Small** for total heat; check the large at its higher tile count |
| Head pressure and comfort (`BEZEL-1a`) | Both, at the top of each range |
| Shield (`EMF-1`, `-1a` to `-1f`) | **Both.** Resonance depends on size; the test plan uses 52, 57 and 62 cm heads in one shell (`NP-HEX-ZM-001` §5.6.1). `REQ-CAV-00` itself says to re-derive on any change to the head-size range |
| Cancellation and fluxgate calibration | Both |
| Drop, latch, rim seal | Large for mass and seam length; small for tighter curves |
| Electrode registration (`REG-1`) and Oz | Both |
| Radio emissions and immunity | Both, or a written worst-case argument |
| Contact cycles, gasket, clamp cycles, tile FAI | One article: identical parts |

Risk files needing a size line: `NP-RISK-002`, `-003`, `-004`, `NP-FMEA-GEOM-001`, `NP-FMEA-001`. **No goggle hazard exists in the first four** (`review/G2-risk.md` §1), so the Oz case has no home today.

### 5.3 Field cancellation and shielding claims

- Coils of the same pattern are 5.0 to 7.8 % stronger per ampere on the small shell, before the mu-metal, which reshapes the field *(inf.)*. With the wrong table and no feedback, cancellation could not exceed about 22 to 26 dB.
- Each size needs its own characterisation, since coil and mu-metal are one magnetic circuit (`hardware-detail.md` §4.3, D1).
- All dB figures are design targets, never measured. A second size doubles what must be measured before any claim, and a figure from one size may not be printed for the other.

## 6. Manufacture and service

- **Tooling that roughly doubles:** inner-bowl mould; outer-bowl mould; mu-metal forming tool; coil formers and winding jig; lamination fixture; film cutting patterns; rim-bead tool; assembly and calibration fixtures. **Does not double:** tile, plug, clamp, hub, goggles, cups, wings, controller board. Cost is for `NP-COST-001`; no figure is given here.
- **First-article inspection:** one each for both bowls (`NP-ART-001` A5, A6). Both are still blocked on `MECH-1`, so a second size can be designed in now without rework.
- **Calibration:** per unit already. Two reference tables and two test head sets.
- **Spares:** two of each bowl and bead; everything else common. Tiles move freely between sizes, which also protects the T1-to-T2 carry-over rule (`REQ-UPG-03`).
- **Exchange:** swap the shell and keep hub, tiles, goggles and cups. The hub's signed record and calibration must then be redone at the service point. A user never does this.
- **Clinics** need both sizes, or one hub and accessory set with two shells if hot-swapping is ever allowed. I would not allow it at first.
- **Stock risk:** the split is about 1 to 2 overall, but nearer 1 to 1 among US women and 1 to 10 among US men *(from §4.1)*. It follows the customer base, so the first order will be wrong.

## 7. Approval and documents — **needs Regulatory's review**

What the official sources say:

- **US, one submission for several sizes is normal.** FDA's bundling guidance gives "catheters or single lumen hypodermic needles with various dimensions" as an example of devices that can share a 510(k) ([FDA, Bundling, PDF p. 8](https://www.fda.gov/media/73500/download)).
- **Prove the extremes first.** In FDA's stent example, a later size *inside* a range whose smallest and largest were shown to be worst case needed no new 510(k); one *outside* the range did ([FDA, When to submit a 510(k) for a change, PDF p. 51](https://www.fda.gov/media/99812/download)). So if a second size is likely, include both in the first T2 submission.
- **US identifiers:** size is part of the definition of "version or model" ([21 CFR 801.3](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-801/subpart-A/section-801.3)), and a new version or model needs a new device identifier ([21 CFR 830.50](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-830/subpart-B/section-830.50)). **Expect one identifier per size.** I read these two in search extracts, not in full.
- **EU:** one Basic UDI-DI groups devices with the same purpose, risk class and essential design; each version or model gets its own UDI-DI ([MDCG 2018-1](https://health.ec.europa.eu/system/files/2021-04/md_mdcg_2018-1_guidance_udi-di_en_0.pdf), pp. 2–3). Two sizes in one family looks normal *(inf.)*.
- **T1 wellness (US):** I found no size-specific rule. Safety testing still has to cover both sizes. Whether T1 qualifies at all is a separate open question.
- **Human factors:** FDA asks for at least 15 people per distinct user group ([FDA guidance](https://www.fda.gov/media/80481/download), search extract). Size is not itself a user group, but choosing a size and fitting each size are tasks to test, with both sizes represented.
- **Not established:** how IEC 60601-1 test houses choose a worst-case size. Ask the test house.

**Locked decision reopened:** "1 adult SKU covers 52–62 cm" (CLAUDE.md §4.4). It has no source: `docs/status/unjustified-choices.md` UC-048 records "NO-DERIVATION".

| Documents that repeat or depend on it | Where |
|---|---|
| Head range or single size | CLAUDE.md §4.4; `hardware-detail.md` §4.4; `NP-DT-001` DI-USE-01; `NP-HFE-001`; `NP-IFU-001` IFU-17 ("One size fits…"); `NP-HEX-ZM-001` §3.1; `NP-HELMET-GEOM-001` §1; `NP-HW-EEGNET-001` §1.1; `NP-EMC-CAV-001` §4.1; `NP-THERM-BEZEL-001` BEZEL-1a; `NP-HW-FITOVER-001` REQ-FITOVER-06; `NP-HW-TMS-001`; `NP-QMS-DC-001`; `NP-CLIN-VIBPAD-001`; `docs/GLOSSARY.md`; `SetupFlow.kt`; `check-cavity-q.ts` |
| About 80 sockets or 18 clusters | About 50 documents under `docs/`, plus `common/`, `firmware/` and `cad/`. List: `git grep -lE '80[- ]sockets?\|18 clusters'`. **80 must change even with one size**, since at most 55 tiles fit the present shell by area (`headfit-report.md` §4) |
| Decisions tied to the lattice | `REGEN-1`; `CLUSTER-1`, `SYM-1` and `CONTIG-1` still apply but give a different cluster count per size |

## 8. Alternatives

| Option | Percent of adults: nine sites at 12 mm / tiles close (T4) | Change needed | Verdict |
|---|---|---|---|
| Present shell | 20 / 4–5 | None | Fails on closeness |
| One head-shaped shell | 44 / 66 | New shape, one tool set | **Most benefit for least change** |
| One shell with a liner | Not run | Pads | A liner centres the head but **holds it further from the tiles**. Comfort only |
| One shell, tiles sprung 12 mm | 67 / not run; 97 % of tile face within 12 mm, but fewer tiles fit: 77 % of today's count (coupling T13, T16) | Every tile moves; moving seals and contacts | Strong on closeness, highest mechanical risk |
| One outer, two inner bowls | As two sizes | Inner bowl, wiring, clamp spacers | **Best way to get two sizes, if heat can cross** |
| Two full sizes | 71 / 86 | Both bowls, coils, shields | Best small helmet; most tooling |
| Three sizes (589, 648, 735 cm²) | 82 / 90 | A third set | Small gain over two |

### One outer shell, two inner bowls: the check

- **It fits.** With the small bowl centred in the large outer shell, the extra space is 5.4 mm at least, 7.7 on average and 9.9 at most. The stack grows from about 29.5 mm to 35–39 mm, on a nominal 27–32 (`NP-HELMET-GEOM-001` §2).
- **Size and weight for the small wearer.** The outside stays at about 273 × 226 mm instead of 254 × 215. Roughly 90 g more shell *(inf.: 150 cm² at 0.6 g/cm²)*, before spacers.
- **Heat.** If the extra space is still air, the outward path goes from 0.335 to about 0.63 m²K/W, nearly double (0.0385 per mm, `NP-EMC-CAV-001` §8.5). If a real heat post crosses it, the penalty is small, because about 90 % of that path's resistance is at its joints and not along its length (`review/G1-emf-thermal.md` §5.2). **That post is not a buildable part yet.** In return, the small keeps the large shell's bigger cooling surface.
- **Clamps** push against the outer shell (`hardware-detail.md` §4.3), so the small needs a spacer frame of 5 to 10 mm. **The rim** needs a flange of the same width to meet the common lip.
- **TMS (T2):** the coil would sit about 8 mm further from a small head. The field falls steeply with distance, so this may rule the option out for Pro.
- **Saves:** outer mould, mu-metal tool, coil design, film patterns, rim bead, and the goggle, cup and hub mounts. Shield tests still need both, because the air space differs.

**Preferred order.** First decide whether tile closeness for 75 % of adults is a requirement. If it is not, take one head-shaped shell with longer electrode travel. If it is, take two sizes, designed with common patches, and choose between shared and separate outer shells after one bench test of the heat post at 30 and 38 mm.

## 9. Problems and solutions

| # | Problem | Possible solutions | Preferred |
|---|---|---|---|
| 1 | A small head in the large helmet silently loses Oz and closeness | Better size guide; fit check in the app; hardware contact gate | Contact gate **and** length-and-breadth sizing |
| 2 | Size could be recorded wrongly or changed by a hub swap | Hub record; shell strap; both | Both, and refuse on disagreement |
| 3 | Shield, coil and heat work has to be done twice | Two outer shells; shared outer shell | Shared outer shell if the heat post works |
| 4 | Small shell sheds 12 % less heat | Per-size budget; fewer tiles lit; better film | Per-size budget |
| 5 | Largest heads and thick hair fit neither size | Longer large; third size; more hair room | Lengthen the large before freezing it |
| 6 | 1.04 mm is wrong for real shells | Correct text; new curvature; faceted bowl | Correct text and facet the bowl; keep 87 mm |
| 7 | One clamp plate barely covers both sizes | More plunger travel; per-size plates | More travel, decided with `MECH-2` |
| 8 | Tail lengths multiply | Per position and size; slack loop | Slack loop where the bend radius allows |
| 9 | "Two sizes" could be sold as solving EEG | Longer travel; electrodes on the band | Pair two sizes with at least 16 mm travel |

## 10. Limits

- Everything rests on modelled, smooth heads and shells; the correlations between head dimensions are assumed (`headfit-report.md` §6). My 480-person run and the report's 720-person run agree within 1 to 2 points.
- The small and large shells are test shapes, not designs. The packing study was still running, so no real tile or cluster counts per size are used here.
- Not established: mass, hub mounting, goggle and cup mounts, tail lengths, coil design, the heat post, tooling cost, and how thick hair should be allowed for.

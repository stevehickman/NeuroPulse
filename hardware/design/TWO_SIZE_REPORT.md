# Two helmet sizes: what it would take

2026-12-25. Report for the principal. It is a working document, not a controlled one, and it adds no requirement and no open item.

**Everything here is calculated on modelled heads and shells. Nothing has been measured.** Light and power figures are design targets, because no emitter has been chosen (`OI-HEXTILE-02`). Repository at commit `3c302b7dc`.

"Close" means that at least three quarters of the tile area sits within 12 mm of the scalp. That test is ours, not a project requirement. "Layout number" is what the project calls the helmet hardware version.

**Update, same day.** At the principal's direction the helmet scan is set aside and the large size has its own design: 216 × 170 mm inside, from head surveys only. See [large-shape-report.md](cad/large/large-shape-report.md). It replaces the 214 × 167 mm large used below, which it slightly improves on: 99 % of adults get it on instead of 96 %.

**Correction to the net figures below.** The 94 to 98 % with a soft net holds only if the electrodes are about 4 mm thick. At today's 7 mm, raising the helmet to make room leaves it still reaching the forehead and the back of the head on only 47 % of adults (checked on the 216 × 170 mm shape).

## 1. Answers

| Your question | Answer |
|---|---|
| Can the size change without changing the module? | **Yes.** The same 40 mm tile, contacts and clamp serve both sizes. Only the number and position of sockets change. |
| Does the chosen module curvature still work? | **Yes.** The 87 mm curve fits both head-shaped sizes better than it fits the present shell. Keep it. |
| Does the number of sockets change? | **Yes: plan on 28 to 30 in the small and 34 to 35 in the large.** The most that fit with no spare room are 35 and 41. The present shell holds 36 to 43, not 80. |
| Must the hub detect the size? | **It must know it, and that part is mostly built.** It is told by a signed record and cannot sense a mistake. It needs a check against the shell itself. |
| Must `.npps` files state a size? | **Not in the protocol.** Each zone holds a socket list per layout, which already does the job. Four gaps need closing (section 5). |
| Is there enough energy? | **Per square centimetre, yes in both sizes, except at 1064 nm. For lighting whole large zones, no, in any size.** That problem exists today and is not caused by size. |
| Are two sizes needed? | **Not for energy or for EEG contact. They are needed only if the light tiles must sit close on at least 75 % of adults.** |

### Recommendation

**Make the large size first, put a soft EEG net inside it, and build everything so that a small size can be added.**

The large of the pair is the same shell as the best single head-shaped size. Starting with it wastes nothing, and by calculation it already does this:

| Percent of adults | Present shell | Longer, narrower | Large only | Small and large |
|---|---:|---:|---:|---:|
| Helmet goes on | 98 | 100 | 96 | 96 |
| Goes on, and the dial, bridge and padding take up the slack | 26 | 46 | 85 | 91 |
| Tiles close | 4 | 23 | 67 | 87 |
| All nine EEG sites, today's 12 mm electrodes | 20 | 7 | 44 | 71 |
| All nine EEG sites, with a soft net | 95 | 98 | about 95 (my check, 480 modelled adults) | 94 |
| Average tile gap, no net | 11.1 mm | 10.3 mm | 8.0 mm | 6.5 mm |

"Longer, narrower" is the present shell made 4 % longer and 6 % narrower. **The packing study and the shell-versus-net study both recommend it as the single shell. I prefer the large**, because it brings tiles close for about three times as many people and is already half of a two-size range. Its cost is the 3 to 4 % of adults it does not go on.

- **What would change this:** if you want close tiles for at least 75 % of adults, one size does not reach it and both should be designed together now.
- **For Pro,** include both sizes in the first FDA submission if the second is likely. FDA's guidance makes a later size outside the cleared range harder to add (section 7).
- The net figures assume that the net itself keeps contact. No test has shown that.

## 2. The two sizes

| | Small | Large |
|---|---:|---:|
| Inside length × breadth | 195 × 156 mm | 214 × 167 mm |
| Inner face | 620 cm² | 735 cm² |
| Share of adults | 32 % | 65 % |
| Head circumference, 5th to 95th percentile | 516–561 mm | 549–594 mm |
| Average tile gap for its own users | 5.2 mm | 7.2 mm |

About 3 % of adults fit neither. That assumes hair pressed to 1.3 mm. **At 3 mm of hair, 11 % fit neither; at 5 mm, 28 %.** Two sizes do not solve thick or braided hair.

**Neither size takes a 62 cm head, and nor does the present shell.** Our "52 to 62 cm" statement (CLAUDE.md §4.4) has no source (`UC-048`) and needs correcting whatever you decide.

**Choosing a size:** measure head length and breadth, not circumference. Up to 188 mm long and 153 mm wide means small. By calculation, 1.7 % would then get a helmet that does not go on and 5 % one that is looser than it need be. By circumference alone, 13 % would get the looser one.

## 3. The module

- **Socket side:** nothing changes. Tile and socket share the 87 mm curve (`CURV-1`), so contacts and gasket never see the helmet size.
- **Scalp side:** at the 95th percentile the curve is off by 2.1 mm in the small and 2.2 mm in the large, against 3.5 mm in the present shell.
- **Our documents say 1.04 mm worst case. That is wrong for a real shell.** It is the error against a perfect sphere of 65 mm radius (`NP-HEX-ZM-001` §3). It needs correcting even with one size.
- A flatter tile of 95 to 100 mm would gain only 0.2 to 0.4 mm and would reopen the tile and socket moulds. Check once more when the shell shape is frozen. **Never use one curve per size,** or tiles stop being interchangeable.

**Smaller tiles** are the other way to get more sockets. At 36 mm the small holds 37 to 43 and the large 44 to 51. That adds sockets but no extra cover, and it reopens the module size and every board in it.

## 4. Energy and the protocols

A tile gives the same light in any helmet. The hub has about 40 W for emitters in any helmet. So size acts only through the number of tiles, the gap and the heat.

| | Today's map | Present shell, really | Small | Large |
|---|---:|---:|---:|---:|
| Sockets: planning figure / most that fit | 80 | 36 / 43 | 28 / 34 | 34 / 40 |
| Light protocols within 40 W, of 21 | 2 | 5 (at 43) | 7 | 6 |
| Total heat it can shed, 25 °C room | 30.5 W | 25.9 W (at 43) | 19.7 / 20.6 W | 22.7 / 23.6 W |

The small and large columns use the packing study's layouts that divide cleanly into controller boards. That costs one or two sockets against the fullest layout. Watts use that study's real zone lists. The protocol counts are the same at both socket figures.

**Already failing today, before any size change:** 22 of 23 light protocols, some for more than one reason. 19 need too much power, 9 use continuous light that is refused for now, 2 rely on weak 1064 nm emitters, 1 needs a wavelength we do not have, and 1 breaks the average light limit.

**By protocol, in two sizes:**

| Result on power | Protocols |
|---|---|
| Fits both | Alzheimer's 40 Hz (Woźniak-Mitał), brain injury (Naeser), depression (Cassano), anxiety (Maiello), mild cognitive impairment (Papi: 29 to 38 W, close to the limit), Parkinson's |
| Fits the small only | Memory Boost, at 38 W. It still fails, because its 1064 nm emitters are too weak |
| Fits neither | Vascular Baseline, Alzheimer's 1064 nm, Focus Prime, Alpha Calm, Full T1 Immersive, Gamma Focus, Flow State, Gamma + Theta, Alzheimer's (Chun), anxiety (Wang), ADHD Focus, depression (Schiffer), Anxiety Relief, Deep Sleep |

- **Heat is tighter than power, and worse in the small.** Lit steadily over the whole zone, only Maiello passes in both sizes, and only if the shell has a heat-spreading layer. Short sessions would do somewhat better. A bench test has to settle it.
- **No trial's total energy that we have on record is lost**, except at 1064 nm. Most trials lit a small area. Our files light whole lobes.
- **What can be lost is position.** F3, F4 and F5 need a tile over them in both sizes. A layout built round the sites covers 9 of our 9 EEG sites on a median head in the large and 7 of 9 in the small, but far fewer on other heads, because the sites move more than a tile allows. F5 was not checked.
- **The small size has two weak spots:** a tile-sized hole near Fz in the layout without spare room, and temples only about a third covered at the planning figure. The second matters for the autism protocol.
- **Lighting a zone in turns** would stretch sessions to between 16 minutes and 10 hours, and it is not valid for 40 Hz protocols.
- **Hair may be a heat hazard in any helmet, whatever its size.** Our scalp-heat budget ignores light absorbed by hair. A simple model gives 44.6 °C at a 1 mm gap and 100 mW/cm², above the 42 °C limit. It probably overstates the heat, but it needs a bench test before the tile design is trusted.
- **Electrical stimulation and the ear clip** are unaffected, provided both sizes keep the same 25 cm² pad.
- **Not worked out:** Pro protocols in two sizes.

## 5. How the system knows the size

**What exists.** The safety processor reads a signed record, written once at manufacture. The hub uses its layout number to pick the socket table and refuses a protocol compiled for another layout. I read this check in the code (`np_session_runner.c`).

**Recommended:** keep one number as the only thing any program compares. Give each size its own number at each design revision, and label it with its size in that number's profile file. Widen the number from 15 values to 255 now, while no record has ever been written.

**`.npps` files.** A second size means a second socket list in each of the 15 shipped zones, and no edits to protocols:

```
zone "Frontal Left" {
    hardware_version 1 { sockets: [1, 2, 4, 5, 6] }        # small (numbers made up)
    hardware_version 2 { sockets: [1, 2, 3, 5, 6, 7] }     # large (numbers made up)
}
```

You ruled on 2026-10-13 that a protocol must not state a layout. That still works. The four gaps are:

1. Sockets picked by a clinician carry no layout.
2. The apps keep only the first layout's list for a user's own zone.
3. A protocol can be limited to one size only by using a zone that has only that size's list.
4. A dose that differs by size cannot be tied to its size.

**How much changes:** 50 places as counted in the software notes. 13 are built and need only data, 28 are partly built and 9 are not built.

## 6. Problems and possible solutions

The first solution is the one I prefer. "New" means caused by having two sizes.

| # | Problem | New? | Possible solutions |
|---:|---|---|---|
| 1 | **A hub on the wrong-size shell passes every check and lights the wrong places.** Limits per tile still hold | Yes | An ID in the shell, read at every start; no match means no session. Or connectors that differ by size. Or a factory check alone, which misses service swaps |
| 2 | **A small head in the large helmet silently loses Oz.** In reach for 13 % of these people, against 92 % in the small. Oz is the site planned for the seizure stop | Present today; sizing helps | Confirm Oz contact before any flashing-light session, whatever the label says. Keep today's 1–65 Hz refusal until the detector exists. An EEG net also helps |
| 3 | **The apps would send the first layout's sockets marked as the second's.** The shared code accepts it, and the hub cannot tell | Yes | The shared code refuses a list with no layout, and the apps pass lists by layout, in one change |
| 4 | **14 or 15 protocols need too much power** | No | Trial protocols: small zones at the trial's own sites. Wellness presets: a person re-authors them dimmer or smaller. Never adjusted automatically |
| 5 | **Heat limits the small helmet most** | Partly | A heat figure per size plus the heat-spreading layer. Until then, use the small's figure for both |
| 6 | **A protocol may fit one size and not the other** | Yes | Check power for the connected size before signing, and refuse with a plain message. Or publish two versions |
| 7 | **The same number gives a different dose at the scalp**, because gaps differ | No; two sizes reduce it | A measured light figure per size, set at the closest gap so that no limit is passed. Turning the drive up instead would break the 400 mW/cm² limit |
| 8 | **Light bouncing at a close fit can pass the average limit** (Wang: 0.89 becomes 1.03) | Partly | Include the measured bounce in the check before signing, and refuse |
| 9 | **Size hints at head size, which is personal.** Socket numbers in the reports NeurOne receives would show it even with no size field | Yes | Keep it out: neutral model names, no layout number, report rows of the same shape for both. Or rule, with counsel, that it is a fact about a purchased part |
| 10 | **The "assume layout 1" default must go**, and the factory step that signs records does not exist | Yes | Build the signing step first, then remove the default. The other order stops every unit |
| 11 | **EEG tiles take up to a third of the sockets**: 9 of 28 to 34 in the small | Partly | Move EEG to the soft net, which frees those sockets for light |
| 12 | **Shield, coil and heat work is done twice** | Yes | A shared outer shell (section 7). Or two sets of tests and claims; one size's result cannot be used for the other |
| 13 | **Socket 12 is a different place on each size**, so a person's history across two helmets does not line up | Yes | Compare by zone name, using each session's own layout |

## 7. Hardware, manufacture and approval

- **One per size:** inner bowl with its wiring, outer bowl, magnetic shield tool, shield and heat-film cutting patterns, cancellation coils and their calibration, rim seal length, label.
- **Common:** tiles, plugs, clamp mechanisms, controller boards, hub and its boards, latches, dial, bridge, goggles, audio cups, nasal probe, ear clip, case. This needs one rule: **both shells carry identical mounting areas** at the back, forehead, temples and ears. No document says so today.
- **One controller board serves both sizes.** Eight boards cover either one.
- **Clamp plates may be common.** Some groups span up to 133 mm, against the 122 mm in our documents. The difference between sizes uses most of their ±0.80 mm allowance.

**One outer shell with two inner bowls** is the best way to get two sizes, if heat can cross the extra space.

| For | Against |
|---|---|
| Saves the outer mould, shield tool, coil design and all outside mounts | Adds 5 to 10 mm behind the small bowl. If that is still air, resistance to heat nearly doubles |
| Same outside area for both, which helps the small shed heat | The small wearer carries the larger outside and roughly 90 g more |
| | The Pro magnetic coil would sit about 8 mm further away |

**Approval (Regulatory must review).** Several sizes in one 510(k) is normal ([FDA bundling guidance](https://www.fda.gov/media/73500/download)). In FDA's example, a later size inside the proven range needed no new 510(k) and one outside it did ([FDA change guidance](https://www.fda.gov/media/99812/download)). Expect one device identifier per size. I did not read these sources myself; the hardware study did.

**Cost.** Two sizes raise tooling, test and stock effort. `NP-COST-001` owns the figures, so none is given here.

**Documents.** The locked one-size decision is repeated or relied on in about 17 places, and the 80-socket or 18-cluster figure in about 50. **The 80 must be corrected even with one size.** Our own shell shape would have to be about 38 % larger each way to hold 80 tiles.

## 8. Decisions for you

1. **Is "tiles close on at least 75 % of adults" part of your fit target?** If yes, design both sizes now. If no, start with the large.
2. **EEG: a soft net inside a hard shell?** (`OI-EEGNET-01`) The shell-versus-net study recommends it.
3. **How many tiles does the product need**, now that 80 is not possible?
4. **Widen the layout number to 255 now, and require a shell ID?** Both are cheap before any unit exists and hard afterwards. I recommend both, even with one size.
5. **Should the safety processor hold every stimulation line off when the helmet's identity does not verify?** It would add protection and remove none.
6. **May NeurOne hold helmet size** in fleet reports and the warranty register? This needs counsel.

If you choose the staged route, do these now so that the small size can be added without rework: items 4 and 5 above, the shared mounting areas, socket lists by layout in the apps, and the shared-outer-shell question settled before the first outer mould.

## 9. How far to trust this

| Finding | Checked how |
|---|---|
| Curvature, fit shares, size rules, coil and heat-area ratios | I reran the scripts; same numbers |
| Power by protocol | Rerun. It reproduces all 21 rows of our own audit at 80 sockets |
| Hub refusal, 15 zones, the apps' default layout | Read in the code |
| Tile counts | I reran the study's own check, and every layout passed. The planning figures rest on assumed spare room: 1 mm between tiles, 5 mm at the edge, and strips for the fit parts. Counts could be one or two low |
| Power by protocol in each size | My own script, `checks/two-size/zones-power.ts`, on the packing study's zone lists. The energy notes used assumed zone shares, so their per-protocol figures differ a little |
| Apps accepting the wrong list, 50 places changed, documents affected | From the software and hardware studies; not repeated by me |
| Heat limits | A model with an assumed outside shape. No bench test exists |

**Still unknown:** which head sites each layout covers, the light lost through hair, the real heat limit, whether a net keeps contact, and Pro protocols in two sizes.

**Detail:** [energy](checks/two-size/energy.md) · [software](checks/two-size/software.md) · [hardware](checks/two-size/hardware.md) · [head fit](checks/headfit-report.md) · [shell versus net](checks/coupling-report.md) · [tile packing](checks/packing/packing-report.md)

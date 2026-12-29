# Covering the brain: where modules should go, and the rim that lets them

**Status:** Working draft, 2026-12-29. Not a controlled document.

**Basis:** "Cover the brain, light only what faces it" in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8. The fixed inner face, today's edge and the worn heads are those of [geom.ts](../module-shape/geom.ts). Today's design is the one in [structure.md](../structure/structure.md).

**Files:** [atlas.ts](atlas.ts) makes [brain.json](brain.json) from two published head averages. [cover.ts](cover.ts) makes [target.json](target.json) and [results.json](results.json). [target.ts](target.ts) is what the packing imports. [views.ts](views.ts) draws the views. [core.ts](core.ts) holds the shared geometry. Each command takes `--check`; atlas.ts also needs the source files.

**Everything here is calculated. Nothing has been measured.** It is geometry: it says where light could meet brain, not that it does any good there. No safety limit is changed. "Height" is mm above the shell's ear canals. Areas are on the inner face, both sides together. Items marked (J) are my judgement.

![Side view](side.svg)

![Front view](front.svg)

![Back view](back.svg)

## 1. Results

- **The target is 698, 757 and 810 cm²** on a small, a median and a large head, and 815 cm² for all three together. The old measures were 656 cm² usable and 711 cm² whole.
- **All of the old usable face has brain behind it on some head.** So nothing in today's area is wrong. It is too small.
- **Today's 34 modules cover 67, 63 and 59 % of the target** with their bodies, and 51, 48 and 45 % with their light fields.
- **Almost no light misses the brain today:** 0 % on the median and large head, 2 % on the small one. Pie slices save nothing until modules reach lower.
- **New rim: only the temples go down,** from 42 to 18 mm on each side. It adds 9, 12 and 12 cm² for modules on the three heads, and about 24 g.
- **The back must not go lower on a fixed rim.** The share of people whose head passes in freely would fall from 97 to 73 %.
- **A removable back section would free 41 cm²** on a large head, 13 on a median one and 1 on a small one.
- **The ears hide the most brain:** 46 cm² beside the ear on a large head and a further 28 under it.
- **Seen from the main rim, 93, 90 and 85 % of the target can be reached** by a module body.

## 2. Where the brain is

**Method.** I took the average brain of 152 adults (ICBM 2009a) and the average skin of 40 adults (fsaverage), set them on the eye-ear plane, and stretched them to the three project heads. The heads are the 5th, 50th and 95th percentile in length, breadth and height together.

Heights in this table are above **the head's own** ear canals.

| Place, mm | Small, 172 × 140 × 119 | Median, 189 × 152 × 130 | Large, 206 × 163 × 141 |
|---|---|---|---|
| Root of the nose | 15 | 17 | 18 |
| Lowest point at the front of the frontal lobe | 23 | 25 | 27 |
| Underside of the frontal lobe, 60 mm forward | 15 | 17 | 18 |
| Lowest part of the temporal lobe, 20 mm forward | −5 | −6 | −6 |
| Temporal lobe above the ear | 10 | 11 | 12 |
| Cerebellum, lowest, 40 mm to the side | −18 | −19 | −21 |
| Cerebellum, lowest | −20 | −22 | −24 |
| Bump at the back of the skull (inion), EEG table | −7 | −7 | −8 |

So the temporal lobe ends level with the cheekbone arch, a little below the ear canal. The front ends at the brow, and the cerebellum runs under the back of the skull.

| Check against published figures | Published | This model |
|---|---|---|
| Scalp to motor cortex | 9.3 ± 1.6 mm [1] | 12.2 to 14.1 |
| Scalp to cerebellum, 3 cm to the side of the inion | 14.6 ± 2.6 mm [1] | 13.6 to 15.7 |
| Same, 4 cm | 13.7 ± 2.8 mm [1] | 13.3 to 17.9 |
| Floor of the temporal lobe's bone space | 5 mm below the root of the cheekbone arch, 2 mm below its middle [2, extract] | 5 to 6 mm below the ear canal |
| Upper edge of the cerebellum | The large vein along it lies 3 to 4 mm above the ridge of the skull, ± 6 [3, extract] | Agrees within that spread |

**Error: about ± 5 mm on any brain edge, and ± 10 mm at the inion.** The two EEG tables I found put the inion 23 mm apart once both are set on the same plane. The averages are smooth, so the cortex sits about 3 mm too deep. Real heads vary more than these three.

## 3. What the light can reach

| Site, 830 and 633 nm, one intact cadaver head [4] | Share through scalp and skull |
|---|---|
| Back of the head | 11.7 and 0.7 % |
| Forehead | 2.1 and 0.5 % |
| Temple | 0.9 % and under 0.002 % |

- **Red light hardly passes the temple.** That is one fixed head, measured once a site. Hair takes a further 20 to 50 % of the light [5, extract].
- **Depth.** In brain, 808 nm light falls by a factor of nine for each 10 mm (2.22 per cm) [6, extract]. The usual depth is 15 mm (`NP-OPT-PSF-001` §2.1).
- **Spread.** One edge of light blurs over 26.2 mm (`NP-OPT-PSF-001` §3). That is a model, worked out for one long wavelength. I found no figure for 660 or 808 nm.

| Class | Rule used | On the three heads together |
|---|---|---|
| **Faces the brain: the target** | A straight ray, square to the inner face, meets brain within 25 mm of tissue. That is 10 mm past the usual depth, where about a ninth of the light is left (J) | 815 cm² |
| Reached only sideways | Within 13 mm of the target, half the blur. Not target, not lit | 99 cm² |
| Blocked | Brain within 25 mm, but one of the things below is in the way | Section 4 |

| Blocked by | Rule |
|---|---|
| Eyes and frontal sinus | Less than 20 mm behind the outer rim of the eye socket and below the brow (J). The sinus is about 55 mm wide and 32 high [7, extract]. It can lower or raise the light that passes [8, extract], so it is no reason to leave the forehead above the brow |
| Jaw muscle | **Not blocked, but weak.** It is 8 mm thick [9, extract] at the widest place measured, and up to 22 mm by the arch [2, extract] |
| Cheekbone and jaw joint | Under 8 mm above the ear canal, in front of the ear (J) |
| Ear | From 35 mm behind to 7 mm in front of the head's middle on the average head, up to 30 mm above the canal |
| Neck muscle | More than 10 mm below the inion. That is the lowest row with a published depth, 14 mm [1]. I found no thickness for the muscle |

**How firm the areas are.** Moving the brain 5 mm any way, or tipping it 3°, changes the area by 24 cm² at most. Allowing 20 mm of tissue in place of 25 takes the large head from 810 to 718 cm² and removes the temple below 55 mm. So **the temple is target only by a thin margin.** Allowing 30 mm adds 9 cm².

## 4. The target, and what reaches it

| Area, cm² | Small | Median | Large | Any of the three |
|---|---|---|---|---|
| **Target** | **698** | **757** | **810** | **815** |
| Inside today's edge | 664 | 698 | 706 | 707 |
| Inside today's usable face | 631 | 654 | 655 | 656 |
| Inside the new rim | 670 | 710 | 719 | 721 |
| **A module body can cover it** (5 mm from the rim) | **648** | **681** | **686** | **687** |
| Of that, under today's front fit strip | 9 | 9 | 9 | 9 |
| Of that, under the rear strip | 0 | 6 | 8 | 8 |

693 cm² faces the brain on all three heads.

**What the main rim cannot reach, by reason**

| Reason | Small | Median | Large |
|---|---|---|---|
| **(i) Beside the ear,** in or next to the notch | 23 | 35 | 46 |
| (i) Under the outer ear itself, on top of the target | 19 | 25 | 28 |
| **(ii) Only the act of putting the helmet on:** a removable back section frees it | 1 | 13 | 41 |
| **(iii) Blocked for good:** next to the brow rim | 22 | 20 | 24 |
| (iii) Next to the temple rim | 4 | 7 | 14 |
| (iii) Neck muscle, on top of the target | 64 | 36 | 12 |
| (iii) Eyes and sinus, on top of the target | 64 | 65 | 46 |
| (iii) Cheekbone and jaw, on top of the target | 17 | 21 | 19 |

- The rows marked "on top" are brain within 25 mm that I left out of the target. The others add up with "a module body can cover it" to the target.
- **The eyes row is the least sure.** Below the brow the head model has no face, so its area is only a rough size.
- `target.json` marks each cell with its reason. `whyOut(point)` reads it.

**How low could the back go if putting it on were no limit?** The lowest target on the large head is at −9 mm, and at −15 just behind the ear. On the median head it is at +5 and on the small one at +22. So the lowest useful module edge is about −10 and the lowest useful rim **−15 mm**. That is 15 mm below today's edge at the middle of the back and up to 38 mm below it just behind the ear. Lower than that lies muscle.

## 5. The rim, stretch by stretch

| Stretch | Lowest rim, mm | Why no lower |
|---|---|---|
| Forehead, to 66 mm forward | 42, as today | The brow is at 35 to 39 on the shell. Goggles just fit under the present edge ([mechanical.md](../interfaces/mechanical.md) §5). There is only 7 mm more target below |
| Front of the temple, 66 to 54 mm forward | Slopes from 42 to 19 | Side view and the eyes. The outer rim of the eye socket is at 51, 60 and 69 mm forward on the three heads |
| Temple, 54 to 22 mm forward | **18, was 42 to 30** | Cheekbone arch at 27, 19 and 11 mm. On the large head only 2 to 4 mm of room is left there. A rim at 5 would press 6 mm into it on the way on |
| Ear notch, 19 to −45 mm | 57 to 30, as today | Ears, cups, the ear clip |
| Behind the ear to the back | 24 to 0, as today | Putting it on (below). Bone conduction also sits there |
| Middle of the back, 30 mm each side | 0, as today | Dial, net plug, cable |

**The rim is not smooth.** It steps down 24 mm at each temple between the brow and the notch.

| What each stretch must do | Temple step | Rest |
|---|---|---|
| Protect modules | Rim 5 mm past the lowest body, as today | Unchanged |
| Stiffness | A tab 45 mm wide and 24 deep, open on three sides. It needs a rounded, thicker rim. Not calculated | Closed ring, 19 mm deep |
| Light seal | Its front edge is the one that matters for the eyes (section 7) | Brow bumper |
| Fit parts | None. A side pad could rest there | Bridge, dial |
| Shield | Same solid rim and cloth bond, 9 % longer. The step lengthens the open edge, so EMC must look at it with `OI-EMCCAV-18` | Unchanged |
| Cable | None | Rear middle |

**Gain.** 9, 12 and 12 cm² more target for module bodies on the small, median and large head. For the three together it is 13: 10 at the temples and 4 beside them at the brow, before rounding. A whole 40 mm hexagon can sit with its middle 46 mm up and 40 mm forward. On it four of six slices face the brain on a small head and five on the others. With a 2 mm rim in place of 5, its middle could be 6 mm lower.

**Mass.** 20 g of shell at the temples and 4 g of longer rim. Each extra socket adds about 13 g with a blank and 29 g with a module, by the list in structure.md §8. The new area lies 44 mm forward and 30 mm up, so it turns the neck forward by 0.02 N·m. Today's helmet adds 1.43 N·m at 40° ([module-shape.md](../module-shape/module-shape.md) §1). That is not worth a design change.

### Putting it on

The model slides the helmet off along one straight line, at the best tilt, with 1.3 mm of hair.

| 240 modelled adults: head passes with | Today's edge | New rim | Back fixed at −15 mm |
|---|---|---|---|
| No more than 0.5 mm of squeeze | 97 % | 93 % | 73 % |
| No more than 2 mm | 99 % | 98 % | 89 % |
| No more than 4 mm | 100 % | 100 % | 98 % |

- **The temple step costs 4 points unless its lower 5 to 8 mm gives by 2 mm.** A soft edge trim would do. This is the first thing to try on the printed shell.
- **A fixed low back is out,** as it falls below the 75 % aim for heads that pass freely.

### Neck, view and other limits

| | Small | Median | Large |
|---|---|---|---|
| Tilt back until the rear rim is 40 mm above the base of the neck, today | 58° | 64° | 66° |
| Same, with the back at −15 mm | 46° | 56° | 60° |
| View to the side past the temple step | 90° | 104° | 118° |

- The 40 mm for flesh and collar is my judgement. A thick collar or a head rest takes more.
- **The step narrows the side view on small and median heads.** Motorcycle helmets must leave 105° (FMVSS 218 [10, extract]). That rule does not apply here; it is only a yardstick.
- **Spectacles.** The arms run under the temple step. The room there is 2 to 6 mm on a large head, so a module face can press on them. On a median head it is 10 to 15 mm.
- **Goggles.** Their arms and seal cross the front of the step. Neither has a design yet.
- **Jaw.** The step ends at or above the arch on the large head. On a small head it hangs 9 mm below the arch but 16 to 24 mm away from the skin.
- **Bone conduction** sits behind the ear below today's edge. A back section would need that place.

### Can the fit parts move off the target?

**Front: yes.** The strip covers 9 cm² of target that a module could use. Put the front support in the band from 35 to 47 mm high. No module can use that band anyway, because it lies next to the rim. Section 7 proposes the part. **Rear: not yet.** The dial, net plug and cable hold 6 to 8 cm² on median and large heads. If a back section is made, they would belong on it.

## 6. Today's 34 modules

| | Small | Median | Large | Any |
|---|---|---|---|---|
| Target under a module body | 67 % | 63 % | 59 % | 58 % |
| Target under a light field | 51 % | 48 % | 45 % | 44 % |
| Slices that face the brain, of 204 | 200 | 204 | 204 | 204 |
| Light that misses, all slices lit | 2 % | 0 % | 0 % | 0 % |

- **Every module has all six slices facing the brain,** except one pair on a small head. They are the two at the lower back, 85 mm behind and 60 mm to the side. They keep four of six.
- **"Facing" is not the same as "reaching".** Section 3 gives how little arrives.
- **Slices help the new low modules.** At the temple step, one or two of six would be dark.

**Rule for slices.** A slice lights if at least half its light area faces the brain (J). Which slices do depends on the head. At the temple the foremost light may be 36 mm forward on a small head, 42 on a median one and 50 on a large one. Lighting for "any head" would put light 14 mm closer to a small head's eye than my rule allows. **So choose slices by the wearer's head size, or use the small-head list at the temple for everyone.** Nothing on the helmet knows the head size today.

**Zones.** The zone file still lists the older 80-socket map. Any new layout needs its zones assigned again, and gate `REG-1` is still open.

## 7. A soft bumper at the brow

The principal's idea: a soft part at the forehead that closes the gap, stops light reaching the eyes and helps the fit.

**It is a second barrier only.** The eye limits (IEC 62471 at half the exempt level) and every interlock stay as they are. No light toward the eye is calculated here.

**The gap it must close,** from the shell's inner face at the brow to the skin:

| Place on the edge | Small | Median | Large |
|---|---|---|---|
| Middle of the forehead | 26 to 27 mm | 16 to 17 | 6 |
| 30° round | 24 to 25 | 15 to 16 | 5 |
| 55° round, near the temple | 19 to 20 | 12 | 4 |
| Front of the temple step | 20 to 24 | 11 to 15 | 2 to 6 |

**Size.** 194 mm round the brow by 12 mm high, between 35 and 47 mm. That band is lost to modules already, so **it covers no target that could be used**.

**Pressure.** I found one figure: 2.7 kPa, given as the blood pressure in the finest vessels of the forehead, with 0.5 to 2.7 kPa favoured for a sensor headband [11, extract, source not opened]. A welding headband patent sets 10 to 20 kPa as its ceiling [12, extract]. The forehead is a middling sensitive part of the head [13, extract]. I use 2.7 kPa.

At that pressure the bumper pushes with **6.3 N** over 23 cm². If the forehead alone held the forward tip at 40°, it would need about 12 N, taking a 120 mm arm (J). So the bumper could take about half of the front support while tipped, and nearly all of it upright. It cannot replace the dial.

| | Foam pad, removable, with a skin | Air bladder, bulb and valve | Self-inflating, foam inside | Silicone lip or skirt |
|---|---|---|---|---|
| Closes 4 to 27 mm | Not with one pad. Three pads, 10, 20 and 30 mm thick (J) | Yes | Yes, but thick on large heads | Yes, by bending, 35 mm long |
| Force | Set by foam and thickness | Set by the wearer; needs a relief valve at 2.7 kPa | As foam, trimmed by the valve | Almost none, so no support |
| Mass on the head (estimate) | 8 to 13 g | 11 to 15 g, and about 30 g for a bulb off the head | 12 to 17 g | 8 to 12 g |
| Light | Skin must be opaque; foam alone may not be | Opaque film | Opaque film | Opaque by its pigment |
| Sweat and cleaning | Open foam soaks up sweat and crumbles; skin or closed cells wipe clean | Wipes clean | Wipes clean; damp can get in at the valve | Best. Washes under a tap |
| Heat trapped | Most | Some | Most | Least |
| Life | Foam takes a set. No cycle figure found | Car seat bladders: 10,000 fills at 30 kPa [14, extract]. Two a day for five years is 3,650. **But football helmet liners often leak and are easily punctured** [15, extract] | As the bladder. The foam inside also takes a set | Tears at the edge. No figure found |
| When it fails | Slowly, and it can be seen | **Goes flat in a session: up to 27 mm opens on a small head** | Half open: the foam still holds some shape | Stays as a barrier |

I found no cycle figure for blood pressure cuffs that I could tie to a test; one maker lists counts from 10,000 up, but I could not open the file. I found only care advice for ski goggles: sweat, sun and long squeezing spoil the foam.

**Recommendation: a removable foam pad in three thicknesses, with a wipe-clean opaque skin, and a thin opaque silicone lip along its lower edge.** The pad carries load. The lip blocks light and needs neither air nor foam to do it. Estimated 15 to 20 g.

- **It should replace the pad of the forehead bridge, not add to it.** The bridge has no design or mass of its own yet, so I cannot show that the swap is even. Hold both inside the 125 g already set for fit parts.
- **It frees the front strip,** 9 cm², if the bridge moves into the bumper.
- **No air.** The only gain is that one size fits all. A bladder adds a pump, a valve and a sudden failure, and saves no mass. If air is wanted later, the lip must still be there.
- **The nose.** The bumper sits about 20 mm above the root of the nose, so it does not touch the nose. Light must first pass the bumper to get there.
- **Spectacles.** The front of the frame sits below the bumper. The arms cross its ends. A lip with a slit would close round them; a pad would lift off and leak. **This is the likeliest leak.**
- **Temples: carry on with the lip only,** down the front edge of the step. The lit slices are nearest the eye there. **Back: no.** Hair stops it sealing, no eye is near, and it would trap heat.
- **Heat.** It closes an opening that lets warm air out. The 42 °C sums in structure.md do not include that and must be run again.
- **Skin contact** needs the usual biological tests (ISO 10993). Silicone or TPU film are the usual choices.

**A cheap mock-up:** foam strips of 10, 20 and 30 mm in black film, and a 1 mm black silicone strip, taped into the printed trial shell. With people of small, middle and large head size, some in spectacles, it settles:

1. Whether three thicknesses are enough, and whether two would do.
2. Where visible light leaks, from a weak torch-grade light on the outside and a camera at the eye. No module light on people.
3. Pressure marks and comfort after 30 minutes.
4. Whether the lip closes round spectacle arms.
5. Whether the helmet can be put on without folding the lip under.

## 8. For the packing

```ts
import { coverSurface, facesBrain, insideTarget, whyOut, bodyMargin, centreAllowed, litSlices } from "../brain-cover/target";
const S = coverSurface();            // the inner face down to the new rim, for pack() and auditLayout()
facesBrain([x, y, z]);               // brain behind here on any head; or pass "small", "median", "large", "all"
insideTarget([x, y, z]);             // the area to cover: the same as facesBrain on any head
whyOut([x, y, z]);                   // "main rim", "ear", "back section", "blocked" or "no brain"
```

- **Same frame as geom.ts,** with z down.
- **Every point of a body needs `bodyMargin` of 5 or more.** This is the true distance along the face. geom.ts measures straight up, which is looser beside a steep edge.
- `centreAllowed` gives 548 cm² for the middle of a 40 mm module, or 516 with both fit strips kept clear.
- `coverSurface(true)` keeps the two fit strips clear. `coverSurface(false, true)` keeps only the samples that face the brain and lie inside the rim. Divide by the target in section 4, not by that surface's own area.
- **Rim outline and keep-outs** are lists in `target.json`, right side only. Mirror them.
- The back section is not in the rim. Use `whyOut` for its area.
- A short trial with this surface packed 35 modules of 40 mm. It was a test of the import, not a layout.

## 9. How far to trust this

| Point | Confidence |
|---|---|
| Target area by head size | Good to about ± 5 %, if 25 mm is the right depth |
| Forehead and back edge of the target | Good, ± 5 mm |
| Temple | **Low.** It hangs on the depth rule, and the one measured head let almost nothing through |
| Under and behind the ear | Fair. Real ears vary |
| Putting it on | Fair as a comparison, weak as a share of people. The heads are smooth ovals |
| Bumper gaps | Good, ± 3 mm. The masses are estimates |

**Conflicts found**

1. The temple step against spectacle arms, goggle arms and the side view.
2. The step costs 4 points of easy entry unless its edge gives.
3. A slice list that suits a large head puts light too near a small head's eye.
4. A back section against bone conduction, the dial, the net plug and the cable.
5. The spread figure behind the 13 mm band was worked out for one long wavelength only.

**Choices with no source,** for the register before any of this enters a controlled document: 25 mm of tissue, half a slice, the eye rule of 20 mm, the 8 mm arch, the 40 mm for collar and flesh, the ear box, the eye's place, the shape of the temple step, the bumper's height and thicknesses.

## 10. Decisions for the principal

| # | Decision | My recommendation |
|---|---|---|
| 1 | Lower the temples by 24 mm for 9 to 12 cm²? | Yes, in the printed trial shell first. The gain is small and the light there is weak |
| 2 | Keep the main rim at the back as it is, and leave the lower back to a removable section? | Yes |
| 3 | Choose lit slices by the wearer's head size, or use the small-head list at the temple for everyone? | The small-head list until eye light is measured |
| 4 | Foam pad with a lip, no air? | Yes, as a mock-up |
| 5 | Let the bumper take over the forehead bridge's place? | Yes, if the mock-up holds the helmet |

## 11. Sources

"Extract" means I read only a search extract or summary, not the paper. The others were read through a page summary.

1. Hardwick 2014, 100 adults, MRI: <https://pmc.ncbi.nlm.nih.gov/articles/PMC4180011/>
2. Cheekbone arch and skull floor, CT, 2010: <https://pubmed.ncbi.nlm.nih.gov/20489525/>
3. Vein along the cerebellum and skull marks: <https://link.springer.com/article/10.1007/s00276-011-0916-5>, among several in one search
4. Jagdeo 2012, one intact cadaver head: <https://pmc.ncbi.nlm.nih.gov/articles/PMC3471828/>. The shares are the readings divided by the reading in air
5. Hair and near-infrared light, 2023 review: <https://www.frontiersin.org/journals/neuroscience/articles/10.3389/fnins.2023.1086208/full>
6. Tedford 2015, eight cadaver heads, 808 nm: <https://cir.nii.ac.jp/crid/1363951794093537792>
7. Frontal sinus, 281 CT scans, 2023: <https://pmc.ncbi.nlm.nih.gov/articles/PMC10319489/>
8. Frontal sinus and light: Haeussinger 2011, <https://pmc.ncbi.nlm.nih.gov/articles/PMC3200329/>, and Kurihara 2012, <https://pubmed.ncbi.nlm.nih.gov/23024906/>
9. Jaw muscle by ultrasound, 96 patients, 2024: <https://pmc.ncbi.nlm.nih.gov/articles/PMC10960048/>
10. FMVSS 218: <https://www.govinfo.gov/content/pkg/CFR-2021-title49-vol6/pdf/CFR-2021-title49-vol6-sec571-218.pdf>
11. Forehead blood pressures and headband pressure: named in a search extract without a clear source. Find it before use
12. Welding headband patents, one family; the extract did not say which one: US 8,453,268, 8,627,517 and RE46,085
13. Pressure discomfort map of the head, 2022: <https://repository.tudelft.nl/record/uuid:b4e52a96-cdbb-446f-b26e-4c509d30d016>. The values could not be opened
14. Car lumbar bladder, 2010: <https://machinedesign.com/news/article/21818379/fabrico-and-alfmeier-team-for-more-reliable-automotive-lumbar-support>
15. Football helmet bladders, 261 players: <https://www.isu.edu/news/2015-spring/idaho-state-university-study-shows-prep-football-participants-often-dont-properly-inflate-helmet-bladders.html>

**Data.** ICBM 2009a average brain, taken from the package nilearn 0.14.1. The fsaverage head, from mne 1.13.2. brain.json carries a 3 mm copy and the notice. Its licence must be checked before anything ships.

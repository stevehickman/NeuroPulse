# Reference inner surface of the helmet (G1)

2026-12-25. Program plan Phase 2, session G1. **Provisional:** it rests on one consumer-LiDAR scan of a reference helmet, not on NeurOne CAD.

Tags: **[M]** measured from the scan, **[D]** derived by calculation, **[A]** assumed, **[S]** stated in a source document.
Results come from `surface.json`, which `bun hardware/design/cad/skeleton/surface.ts` regenerates in about 20 s. A few ratios here are simple arithmetic on them.

## 1. Result

| Quantity | Value |
|---|---|
| Area of the inner face above its real edge | **760 cm², ± 46** (as measured 763, mirror-symmetric 760) [D] |
| Same area on the socket plane, 14.75 mm out | **995 cm², ± 59**; 957 to 1,034 across the documented 12.5 to 17 mm range [D] |
| Area 80 tiles need | 1,108.5 cm² [S] |
| Tighter radius of curvature | median 73 mm; middle 90 % from 41 to 183 mm [D] |
| Flatter radius of curvature | median 160 mm; about 7 % of the area is slightly saddle-shaped [D] |
| Fit residual | 0.95 mm rms on accepted points, 0.72 mm median, 2.5 mm rms with the fit hardware included [D] |

**80 tiles of 40 mm do not fit on this surface.** They need 1.46 times the inner face. Even with no gaps, 760 cm² holds 54 tiles by area
alone (58 at the top of the range). At the socket plane the same sum gives 71. G2 will find a lower, real number.

**The earlier estimates of 1,170 to 1,190 cm² were too high, and the scan is better than it looked.** The inner face is almost fully covered.
The 5° grid in `hardware/np_helmet_surface.json` is what misled (§6.3).

**Biggest weakness:** all of this is one scan of another maker's helmet, and its scale is only known to about 2 % (§5). Within it, the
weakest region is the end labelled front, where fit hardware covers the bowl (§4.2).

## 2. Frame

### 2.1 Axes

+x forward, +y right, +z down, in mm. Directions are taken from a centre 55 mm above the origin, at (0, 0, −55).

| Plane | How it was set |
|---|---|
| z = 0, resting plane | Touches the lowest lip points at both ends: the helmet standing on a table [M] |
| y = 0, mirror plane | Best left/right match of the bowl and the lip together [D] |
| x = 0 | Midway between the two lowest lip points [D] |

Against the frame of `np_helmet_surface.json` this turns the helmet 2.4° in roll and 1.3° in pitch. Between trial runs the alignment moved by about
0.1° in roll and pitch, and up to 0.5° in yaw and 0.5 mm sideways. `surface.json` holds both transforms (`scanToBody`, `mapToBody`).

### 2.2 The rim is not a plane

This matters more than where the origin sits. Heights of the edge above the resting plane [M]:

| Place | Height |
|---|---|
| Back | 6 mm |
| Sides | 37 mm |
| Top of the ear cut-outs | 43 mm, 54 mm towards the labelled front |
| Labelled front, inner bowl | 44 mm, where the bowl ends at a ledge |
| Labelled front, outer lip | 0 mm: a separate panel, about 25 mm further out, continues below the ledge |

"Area above the rim plane" would therefore count places where there is no helmet. All areas here are above the **actual edge**. A least-squares plane through
the lip is tilted 3.3° and passes 22 mm above the origin, so it is a poor reference.

### 2.3 The old origin

The review was right that it is computed from a 12 mm slab, not from a plane (`scripts/extract-helmet-surface.ts`) [S]. The stored origin still happens to lie within
0.1 mm of the resting plane, 5.8 mm behind and 2.2 mm to the right of the new origin [D]. The extractor's 162 mm height is not a bowl height: the inner crown is 146 mm up,
and the table the helmet lay on is 156 mm up at the origin [M].

### 2.4 Is the front really the front? Please check on the physical helmet

I kept the principal's direction of 2026-07-31. The scan does not prove it, and the evidence is mixed.

- **Suggests the labels are reversed:** the labelled front holds a yoke, a pad and a band that look like a rear head cradle. It also has the long low panel, which
  looks like a neck guard. The ear cut-outs peak 54 mm towards the labelled front, but ears sit at or behind the middle of a head.
- **Suggests they are right:** the bowl is slightly widest towards the labelled back, as a head is.

Area and curvature do not depend on this. Socket sites and zones do: a reversal would swap front and back at every site.

## 3. Method

1. Read the raw mesh (98,003 points, 181,944 facets). Cast rays from the centre and keep the first inward-facing skin. The outer skin and the table drop out.
2. Trace the lip and the edge of the inner bowl at each degree, and smooth each with a Fourier curve of order 8. The rms misfit is 0.35° and 0.46°, under 1 mm.
3. Fit radius against direction to the 31,941 scan points on the inner bowl. No interpolated value is used. A point counts for at most 25 mm², so a large filled-in facet
   carries no extra weight.
4. Reject points that stand off the smooth surface (Tukey weights). This removed 4 % of the weight, nearly all of it fit hardware.
5. The symmetric version uses the same points with every left/right-odd term left out, and the average of the left and right edges.

| Choice | Value | Reason |
|---|---|---|
| Harmonic degree | 8 | Half a wavelength is about one 40 mm tile, so detail smaller than a tile is smoothed out [D] |
| Smoothing | 1e-6 | Steadies directions with no helmet. Ten times more or less moves the scalp-face area by 0.15 % [D] |
| Rejection limit | 4.685 scales, scale at least 1 mm | The usual textbook constant; the 1 mm floor is [A] |
| Ledge threshold | 8 mm in 2° | Separates the bowl from the front panel [A] |

Offsets move each point along its own normal. The stations are sums of the rows in `NP-HELMET-GEOM-001` §2. The middle value is only a midpoint, not a chosen design value.

## 4. The surface

### 4.1 Coverage

See `coverage.svg`. By area: measured 731 cm² (96 %), hidden by fit hardware 31 cm² (4 %), thinly measured 0.2 cm², extrapolated with no points none.
In the hidden part the surface is the fit's estimate, not a measurement.

### 4.2 The labelled-front region

The hardware sits in a patch of about 109 cm². Between the yoke's arms the scan sees a pad, and I cannot tell whether that pad is the bowl. Cutting the whole patch out moves the
fitted surface there by 7.5 mm rms and up to 18 mm, although the total area changes by only 1.6 %. The tightest curve on the surface (25 mm radius) is also here, so it is probably
the hardware and not the shell. **Treat tile positions in this patch as unreliable.**

### 4.3 Left against right

The as-measured version differs from its own mirror image by 1.2 mm rms and 10.7 mm at worst. The review found 4.6 mm rms on the old grid and in the old frame.

### 4.4 Area

| Plane | Offset (mm) | As measured (cm²) | Symmetric (cm²) |
|---|---|---|---|
| Scalp face | 0 | 763 | 760 |
| Back of tile, socket plane | 12.5 / 14.75 / 17 | 959 / 997 / 1,035 | 957 / 995 / 1,034 |
| Gap side of socket wall | 14.5 / 17 / 19.5 | 993 / 1,035 / 1,078 | 991 / 1,034 / 1,078 |
| Gap side of clamps | 17.5 / 20.5 / 23.5 | 1,044 / 1,096 / 1,149 | 1,043 / 1,096 / 1,150 |

- Area grows about 2 % per mm, which confirms `NP-HEX-ZM-001` §3.4.
- The raw facets of the bowl add to 794 cm² [M], 4 % more than the smooth surface. They include the dimples and the hardware.
- The front panel beyond the ledge adds 57 cm² [M]. It is a separate surface, not on the fit.
- Filling the ear cut-outs and the front down to the resting plane with a straight wall would add about 184 cm², giving about 943 cm² [D]. That is still short of 1,109.

### 4.5 Which plane the 40 mm rule applies on

`PACK-1` says centres are 40 mm apart "on the surface" and names no plane (`NP-HELMET-GEOM-001` §2, `NP-EMC-CAV-001` §8.8). `NP-HEX-ZM-001` §3.4 says rigid tiles in a concave bowl
meet at their **innermost** faces and that the inner surface sets the count. Read together, the rule applies on the **scalp face**. That is my reading of the sources; none
states it in one sentence.

### 4.6 Curvature and what it does to tiles

| Share of area below | 5 % | 25 % | 50 % | 75 % | 95 % |
|---|---|---|---|---|---|
| Tighter curvature (1/mm) | 0.0055 | 0.0106 | 0.0137 | 0.0159 | 0.0242 |
| Flatter curvature (1/mm) | −0.0009 | 0.0036 | 0.0062 | 0.0090 | 0.0125 |

For 40 mm tiles touching at the scalp face [D]:

- Neighbours tilt by about 31° along the tighter direction at the median and 55° at the 95 % point. Along the flatter direction the median is 14°.
- At 14.75 mm depth the median tilt opens a wedge of about 8 mm between neighbours.
- The documents give one tile curvature, R 87 mm, and a worst mismatch of 1.04 mm (`NP-EMC-CAV-001` §8.8). At a tile corner, along the tighter direction, I get 0.6 mm at the
  median but **3.9 mm at the 95 % point**, partly in the hardware patch. The 1.04 mm figure needs rechecking.

Curvature is the least certain output. The median tighter radius moves from 68 to 85 mm as the degree goes from 12 to 4, and the self-check shows a 6 % rms error under realistic noise.

### 4.7 Other shell sizes

`loadSurface("symmetric", { length: 1.1, breadth: 1.15, height: 1.05 })` returns the same surface stretched by those factors (each defaults to 1). All figures in this report are for
the unscaled surface.

- The scalp face and its edge stretch about the origin, so the lip still stands on z = 0. Offsets stay in real millimetres.
- The ear cut-outs, the front ledge and the unreliable patch (§4.2) stretch with it. A real larger shell need not follow them.
- Pass directions from `surface.centre`, not a fixed (0, 0, −55): the centre moves with the height factor.
- The ± 6 % range carries over for scan error only. It says nothing about how well a stretched shape matches real heads.

## 5. Uncertainty

| Source | Scalp face | Socket plane | Basis |
|---|---|---|---|
| Scan scale, 2 % in length | 4.0 % | 4.0 % | [A], informed by the comparison below |
| Where the edge is, ± 5 mm | 4.4 % | 4.1 % | The ± 5 mm is [A], because the lip is rounded; its effect is [D] |
| Fit choices (degree, smoothing, hardware) | 1.6 % | 1.4 % | [D], largest single change |
| Left against right | 0.4 % | 0.1 % | [D] |
| **Combined, root sum of squares** | **6.1 %** | **5.9 %** | A judgement-based range, not a statistical interval |

**Scale.** This scan's outside footprint is 285 × 229 mm [M]. An earlier scan gave 272 × 234 and the published size is 273 × 226 (`NP-HEX-ZM-001` §3.4) [S]. Length times breadth is
2 to 6 % larger here, so if the scale is wrong, the true area is more likely smaller than larger.

**Not in the budget.** The reference helmet has a clear inner window (`NP-HEX-ZM-001` §3.4). LiDAR may have seen the parts behind it. The true face would then be further in, and the area
smaller by about 2 % per mm.

## 6. Against the documents

### 6.1 Dimensions

| Quantity | Documents | This surface | Why they differ |
|---|---|---|---|
| Length × breadth | 267 × 229 mm | 218 × 187 mm at the widest | 267 × 229 is an outside footprint less a 2.5 mm wall (comment in `scripts/sync-socket-map.ts`), and the lip flares outward |
| Rim to crown | 157 mm | 146 mm | 157 was measured on the **exterior** scan (`NP-HEX-ZM-001` §3.4 item 1) |
| Arc over the crown, fore-aft | 465 mm | 372 mm to the bowl edge, 398 mm to the lip | Not reproduced |
| Arc over the crown, side to side | 419 mm | 322 mm | Crossing the ear openings to the resting plane would add about 73 mm (inference) |
| Area | about 1,370 cm² | 760 cm² | §6.2 |

The largest level section measured has a perimeter of 659 mm. Around a 620 mm head that leaves about 6 mm on average, not the 23 mm standoff in the socket map [D].
Fit for the largest heads needs its own check.

### 6.2 Where 1,370 cm² comes from

`NP-HEX-ZM-001` §3.4 gives it as "full mesh" from a scan called `HelmetInterior`. I found no file of that name in the repository or its history, and no source shows the calculation, so I cannot
confirm it. In this scan, every helmet facet added together (inner skin, outer skin and lip) comes to 1,437 cm² [M]. So 1,370 is plausibly a total of that kind, not the area tiles can use
(inference). The documented ellipsoid itself has only 1,141 cm² above its rim plane.

### 6.3 The ellipsoid, the 5° grid and the socket map

- **Ellipsoid (133.5 / 114.5 / 157 mm):** the fit lies inside it by 9.8 mm at the median, 12.5 mm rms and 43 mm at worst.
- **Grid:** I get 1,188 cm² for it. Of that, 170 cm² lies in directions with **no inner skin at all**, and 283 cm² sits more than 5 mm from the inner skin.
- Of its 452 "interpolated" cells, 303 do have scan facets. The "28 to 33 % unmeasured" figure mostly reflects how the grid was built, not gaps in the scan.
- **Socket map:** 13 of the 80 mapped positions are below the real edge (1–4, 9, 10, 16, 25, 33, 72, 76, 77, 80). Another 18 are more than 5 mm off the inner face.

## 7. Self-check on known shapes

| Test | Known | Got | Error |
|---|---|---|---|
| Sphere R 100, cap | 879.65 cm² | 879.64 cm² | under 0.01 % |
| Same, 14.75 mm offset | 1,158.28 cm² | 1,158.27 cm² | under 0.01 % |
| Documented ellipsoid, upper half | 1,141.21 cm² | 1,141.22 cm² | under 0.01 % |
| Helmet-sized ellipsoid at the scan's own points, with the scan's own residuals as noise | 799.24 cm² | 799.02 cm² | 0.03 % |
| Unit sphere stretched by the scale factors into the documented ellipsoid | 1,141.21 cm² | 1,141.21 cm² | under 0.01 % |
| Mean curvature under the same noise | exact formula | | 6 % rms |
| This surface, summed as triangles instead | 759.5 / 995.4 cm² | 759.4 / 995.3 cm² | about 0.01 % |

These test the fitting and area code. They do not test the ray casting, the edge tracing or the scan itself. `surface.ts --check` refits and confirms that the stored files reproduce exactly.

## 8. What would settle it

1. **Look at the physical helmet.** Which end is the front? Is the pad between the yoke arms part of the bowl?
2. **Measure it with a tape or calipers:** inside breadth and length 45 mm above the resting plane (expected 187 and 213 mm), and inner crown height (expected 146 mm). This removes most of the scale error.
3. **Rescan** with the fit hardware removed, the clear window made matt, and a scale bar in view.
4. **NeurOne's own shell CAD** replaces all of this.

## 9. Recommendations (the principal decides)

- **Recommendation:** G2 packs on the symmetric version at the scalp face, uses the real edge, and marks tiles in the labelled-front patch as uncertain.
- **Recommendation:** do not loft the shell from this surface. It is good enough to size the problem, but it describes another maker's helmet.
- **Recommendation:** treat Gate 1 as a choice between fewer tiles, smaller tiles and a larger shell, because the shortfall is far larger than the uncertainty. A bowl of this shape would have to be
  at least 21 % larger in every direction to hold 80 tiles, before any packing loss.
- **Recommendation:** stop quoting 1,370 cm², 267 × 229 mm and 157 mm as interior figures until they are corrected.

## 10. Not done

- No document, map or script outside this folder was changed.
- The [A] values above need rows in `docs/status/unjustified-choices.md` if this work is merged (CLAUDE.md §19).
- The fit does not cover the front panel below the ledge.

## 11. Files

| File | Holds |
|---|---|
| `surface.ts` | Library for G2 and the command to rerun: `loadSurface`, `at`, `inBounds`, `edgeMargin`, `locate`, `area`, `STATIONS`, and scale factors (§4.7) |
| `surface-fit.ts`, `surface-views.ts` | The fit and checks; the two drawings |
| `surface.json` | Both fits, the transforms and the results |
| `coverage.svg`, `sections.svg` | Coverage and residual maps; centre sections |

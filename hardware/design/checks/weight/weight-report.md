# Weight and ear fit of the large helmet

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** The accepted large shape, 216 × 170 × 146 mm inside, in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8, [mechanical.md](../../interfaces/mechanical.md) and [radial-stack.md](../../interfaces/radial-stack.md).

**Files:** [weight.ts](weight.ts) makes [weight.json](weight.json) and [weight-options.svg](weight-options.svg). `bun hardware/design/checks/weight/weight.ts --check` reproduces both in about 45 s.

**Superseded in part, 2026-12-26.** The live mass is **2.04 kg** worn with everything and 20 tiles, **1.84 kg** without goggles and ear cups ([structure.md](../../structure/structure.md) §8), not 2.3 and 2.0. Eleven of the 22 fixed-zone light protocols are refused with 20 tiles, not nine ([layout34.md](../../layout34/layout34.md)). The number of tiles lit at once is five at 25 °C and two at 30 °C with margin ([thermal.md](../thermal/thermal.md) §5), not 6 to 10. The shell areas, ear results and the choice of one shell stand.

**Everything here is calculated on modelled adults and assumed parts. Nothing has been measured.** Shielding figures are design targets.

![Weight by layout, and the ear notch](weight-options.svg)

## 1. Results

- **The weight finding holds.** I get 2.34 kg for the helmet (2.33 before) and 3.57 kg worn (3.59 before).
- **Trimming parts is not enough.** It reaches about 3.26 kg. Changing from two bowls to one saves the most, about 640 g.
- **The ear finding holds, but the proposed notch does not.** Ears sit 13 mm behind the shell's centre, and a 40 mm notch must follow them. Placed at −8 mm it clears 55 %, not 97 %. Moved to −13 mm with flared sides it clears 95 %.
- **The notch need not cost much coverage.** It removes four of today's tiles, not two. Packing the tiles again round it gives **34 tiles on seven boards**, still over 70 % of the median scalp.
- **Recommended:** one bowl, 20 fitted tiles, most of the hub off the head, and the flared notch. That is about **2.0 kg without goggles and ear cups, and 2.3 kg with them** (likely 2.2 to 2.7).
- **That is still heavy.** With everything on, it needs a support arm or a lighter accessory set.

## 2. Checking the two findings

### Weight

| Question | Answer |
|---|---|
| Are the shell areas right? | Yes. My own integration gives 1,248 cm² outside, against 1,240 |
| Is anything counted twice? | Little. The heat posts were weighed at 28.9 mm long but drawn at 22 mm: 319 g, not 350. The rear wiring node may be partly in two lines, 30 g at most |
| Is a 12 mm aluminium post needed on every tile? | No. Only a tile that emits light needs one. The post belongs to the tile, so an empty socket carries only its insert. In one bowl a 10 mm post works: 4.1 K/W against 4.3 |
| Is the hub on the head? | Yes, but as a working assumption. `NP-TOOL-HUB-001` §2 says no document fixes its place (`OI-HTOOL-01`). `CLAUDE.md` §4.1 says only that the antennas are in the hub, "not the headset" |
| Does a safety rule keep the hub there? | **No. [mechanical.md](../../interfaces/mechanical.md) §6 misreads one.** The 20 mm tether limit is for the loop that holds a port cover, so that the cover cannot reach the fan. It does not limit a hub cable |
| Are goggles and ear cups always worn? | No. Leaving both off saves 310 g |

### Ears

| Question | Answer |
|---|---|
| How far under the edge does the ear go? | 15 mm on the median person. The canal is 15 mm below the edge |
| Is "top of the ear 30 mm above the canal" sound? | Plausible, with no direct source. It is half of a 64 mm ear. A Korean survey gives ear lengths of 67 mm (men) and 65 mm (women) [1], but no height above the canal |
| Does the finding depend on it? | No. At 24 mm, 15 % clear today; at 36 mm, 3 % |
| Is "ears stick out 20 mm" sound? | Too much for the part under the edge. The same survey gives 8 to 10 mm at the top of the ear and 17 to 20 mm at canal height [1] |
| So can the ear tuck inside? | Sometimes. The median room is 9 mm. Many ears would slide in and be pressed, which is not acceptable for 20 to 40 minutes |

## 3. Weight, part by part

"Low" and "high" are each part's own limits. "Likely" in §5 combines them as if they vary separately.

| Part, g | Today: low | Nominal | High | Recommended: low | Nominal | High |
|---|---|---|---|---|---|---|
| Tiles (35, then 20) | 332 | 465 | 732 | 190 | 238 | 418 |
| Blank covers (14) | | | | 42 | 63 | 112 |
| Heat posts, caps, inserts | 188 | 319 | 420 | 58 | 128 | 174 |
| Inner bowl, or socket frame | 424 | 507 | 613 | 187 | 231 | 329 |
| Clamps, or tile catches | 120 | 203 | 363 | 34 | 68 | 136 |
| Controller boards, tails, contacts | 92 | 153 | 291 | 91 | 151 | 288 |
| Palladium fabric (L3) | 7 | 9 | 14 | 6 | 8 | 13 |
| Mu-metal and PETG (L2) | 237 | 252 | 268 | 211 | 225 | 239 |
| Carbon shell (L1) | 401 | 471 | 545 | 278 | 302 | 362 |
| Heat spreader and bonds | 61 | 77 | 115 | 55 | 69 | 103 |
| Cancellation coils, fluxgates | 50 | 95 | 230 | 50 | 95 | 230 |
| Latches, rim, bead | 65 | 105 | 180 | 25 | 45 | 80 |
| Hub, or the part left on the head | 200 | 300 | 450 | 60 | 110 | 190 |
| EEG board and cables | 30 | 60 | 100 | 30 | 60 | 100 |
| EEG net | 40 | 60 | 100 | 40 | 60 | 100 |
| Fit parts and side pads | 120 | 180 | 280 | 120 | 180 | 280 |
| Goggles and arms | 90 | 130 | 220 | 90 | 130 | 220 |
| Ear cups and arms | 100 | 180 | 300 | 100 | 180 | 300 |
| **Total** | **2,560** | **3,570** | **5,220** | **1,670** | **2,340** | **3,680** |

The coils, hub, goggles and ear cups have no design, so their figures are guesses. The weight sits about 20 mm behind the ear canals today and 13 mm behind in the recommended layout, 72 to 77 mm above them.

## 4. What limit is reasonable

**I found no published limit for a seated wellness device.** PubMed and most PMC pages answered with a browser check, and Springer returned errors. I opened two sources in part. The rest I saw only as search extracts, marked so.

| Evidence | How read | What it suggests |
|---|---|---|
| Brain-scanning helmet, 1.7 kg with sensors: its authors say this "remains too heavy for effective use" [2] | Extract | The closest match: seated, whole-head, sensors against the scalp |
| Later brain-scanning helmets, about 0.7 to 1.0 kg, reported as tolerated [3, 4] | Extract | A comfortable level |
| 2 kg added to the front of a helmet raised neck muscle activity by 46 % [5] | Extract | Weight in front costs most |
| 188 people: fatigue follows weight times distance from the balance point [6] | Extract | Balance matters as well as weight |
| Soldiers lying prone: 2 kg, about 3 % of body weight, suggested as a cautious upper bound [7] | Extract | Different posture; a caution only |
| Flight review: consider mass and centre of gravity; lighter helmets protect the neck; no figure in kg in the part read [8] | Opened, most of it | No limit to copy |

**Proposed, on judgement:**

| Rule | Value |
|---|---|
| Target, everything worn | 1.7 kg |
| Ceiling, everything worn and unsupported | 2.0 kg |
| Balance point | Within 20 mm of the ear canals, front to back |
| Above the ceiling | Seated, with an arm or stand carrying the excess |

**Sessions are long enough to matter.** In the predefined protocols 20 minutes is the commonest length, 30 is next, and a few reach 60. No document says that the helmet is used seated: only the held vibration-pad text does (`IFU-51`). The thermal documents expect some people to lie on a pillow. So "seated and supported" would be a new instruction.

## 5. Ways to make it lighter

Options B to G and all the R options start from A. "Neck" is what the neck carries, with goggles and ear cups.

| Option | Neck, nominal | Likely range | Lowest to highest | Without goggles and cups |
|---|---|---|---|---|
| Today | 3.57 kg | 3.28 to 4.04 | 2.56 to 5.22 | 3.26 |
| A. Trims and ear notch | 3.26 | 3.02 to 3.77 | 2.41 to 4.99 | 2.95 |
| B. A, 20 tiles and 14 blanks | 3.04 | 2.82 to 3.48 | 2.25 to 4.65 | 2.73 |
| C. A, hub off the head | 3.07 | 2.84 to 3.57 | 2.27 to 4.73 | 2.76 |
| D. A, one bowl | 2.71 | 2.49 to 3.18 | 1.94 to 4.22 | 2.40 |
| E. A, arm taking 60 % | 1.30 | 1.21 to 1.51 | 0.96 to 2.00 | 1.18 |
| F. A, mu-metal halved | 3.16 | 2.92 to 3.67 | 2.31 to 4.89 | 2.85 |
| G. Open frame, no shield | 2.71 | 2.46 to 3.21 | 1.89 to 4.30 | 2.40 |
| R1. B and C, two bowls | 2.85 | 2.65 to 3.27 | 2.11 to 4.39 | 2.54 |
| R2. C and D, all 34 tiles | 2.52 | 2.31 to 2.97 | 1.80 to 3.96 | 2.21 |
| **R. B, C and D** | **2.34** | **2.16 to 2.71** | **1.67 to 3.68** | **2.03** |

### What each option does

None changes the inside, so the calculated fit (99 % get it on, 85 % with slack taken up) stays. The 75 % target is still met.

| Option | Heat | Shielding | Stiffness and sealing | Tiles |
|---|---|---|---|---|
| A | Foam core spreads less heat; the graphite does most of that work | Carbon falls from 2.5 to 1.5 mm; the notch opens the side | Shell about 94 % as stiff; notch adds a corner to seal | 34 |
| B | Same for the lit tiles: the model already allows only 6 to 10 at once | None | Blanks must seal and latch like a tile | 20 fitted, any of 34 places |
| C | None on the tiles; the hub's own heat leaves the head | Switching parts move away from the EEG; one filtered cable enters | Rear boss replaced by a sealed cable entry | 34 |
| D | Shorter, smaller posts; outside area falls 8 %, which I expect to cost a few tenths of a degree | Rim joint goes; mu-metal stays whole | Frame must carry seals and contacts; no owner access to boards | 34 |
| E | A stand must not cover the shell: at 70 % covered only four tiles hold at 30 °C | None, if the arm is not magnetic | Hang point needs a solid insert | 34 |
| F | None | L2 may lose up to about half its effect (6 dB) | None | 34 |
| G | Loses the spreader and the heat path | Loses L1, L2 and L3 | Drips and hair reach the boards | 34 |

### What each option would change on paper

| Option | Decided or controlled documents touched |
|---|---|
| A | `NP-HELMET-GEOM-001`, `NP-HEX-ZM-001`, `NP-TOOL-SHELL-002`, `NP-EMC-CAV-001` (rim) |
| B | `NP-ART-001` A26 (the blank has no design), `NP-DRV-SHELL-002` (seat detection), commercial model, and which protocols a unit can run |
| C | `NP-TOOL-HUB-001` §2, `NP-HW-HUB-001`, `NP-DRV-SHELL-002`, `NP-PWRSRC-001` §8, risk file; `CLAUDE.md` §4.4 (wings stored in the hub dock) |
| D | `NP-HEX-ZM-001` §5 (two bowls, four latches, cluster clamps), `NP-HELMET-GEOM-001` §2, `NP-TOOL-SHELL-002`, `NP-DRV-SHELL-002`, `NP-EMC-CAV-001`, service documents |
| E | A new accessory, instructions for use, risk file (tipping, falling) |
| F, G | `CLAUDE.md` §4.3, `NP-BIB-EMF-001`, every shielding claim |

### Notes on the options

- **B has a real cost.** Nine predefined protocol files use a whole-head zone. A helmet with 20 tiles must refuse those, because a protocol is never run in part. The owner could move tiles or buy more. `NP-COST-001` already considers a 20-tile build. Full population adds about 180 g (R2).
- **C, safely.** Keep the safety processor, its power cut-off and every enable line on the head. Move the power input, supercapacitor, fan, radios and storage to a unit on the desk or belt. The 1.5 s watchdog and the decided stop on power loss (`OI-PWRSRC-11`) then cover a cut cable. The heartbeat must cross about 1 m of cable, which needs a new link. Safety must review the split and the cable's snag hazard. The helmet has no battery and already needs a power cable, so a cable is not new.
- **D in plain terms.** Sockets sit in a light frame screwed inside the shell. The owner changes tiles from the head side as now. Boards are reached only at a depot, by taking the frame out. The separate clamps and latches go, and so do the bowl-closing error and the rear connector.
- **F and G are the principal's decisions.** I do not recommend either. L2 is 0.2 mm of mu-metal, about 200 g. `NP-BIB-EMF-001` §7.2 finds its stated benefit unsupported, but keeps it for three other reasons, and `OI-BIBEMF-04` gates any removal. Halving it saves only 90 to 110 g and means designing the active cancellation again. The deleted absorber (L4) stays deleted in every option.
- **A headrest alone does little for someone sitting upright.** Lying back moves the weight to the headrest, which then covers the shell. A ring under the rim or an arm from above avoids that.
- **Heat spreader:** all the graphite weighs under 50 g. Thinning it saves nothing useful.

## 6. The ear notch

240 modelled adults, helmet raised for the 4 mm net. A notch counts as clear when the whole top of the ear is below the edge. "Tiles lost" needs 5 mm from tile to edge, as in the layout.

| Notch | Ears clear | Tiles lost from today's layout | Scalp under a tile: median, large head |
|---|---|---|---|
| None | 5 % | None (35 left) | 70, 69 % |
| 57 mm high, 40 wide, centred 8 mm behind | 55 % | 16, 17, 27, 28 | 63, 61 % |
| 45 mm, 40 wide, flared | 55 % | 16, 17, 27, 28 | 63, 61 % |
| 50 mm, 40 wide, flared | 78 % | 16, 17, 27, 28 | 63, 61 % |
| 57 mm, 40 wide, square sides | 83 % | 16, 17, 27, 28 | 63, 61 % |
| **57 mm, 40 wide, flared 12** | **95 %** | **16, 17, 27, 28** | **63, 61 %** |
| 57 mm, 50 wide, flared 20 | 96 % | 16, 17, 27, 28 | 63, 61 % |
| 72 mm, 96 wide, for a cup round the ear | 100 % | 12 tiles (23 left) | 48, 46 % |
| **57 mm flared, tiles packed again** | **95 %** | **One fewer: 34 on seven boards** | **70, 67 %** |

Every notch after the first is centred 13 mm behind the line between the shell's ear canals, where the ears actually sit.

- **A lower notch saves nothing.** Even 45 mm loses the same four tiles, so take the full 57 mm.
- **Only packing again recovers them.** The new layout passes the same spacing checks. Its largest hole is 30 mm (29 today) and its longest board group 125 mm (130 today). If the tiles stay where they are, 31 are left with a 45 mm hole beside each ear.
- **Ear height is the weak input.** With ears 36 mm above the canal, 84 % clear.
- **Raising the whole helmet is worse.** 10 mm higher clears 25 % of ears, and close tiles fall from 70 to 25 %.

### EEG sites and pads

| Place | Effect |
|---|---|
| The nine net sites (Fp1, Fp2, F3, F4, C3, C4, P3, P4, Oz) | All stay under the shell. C3 and C4 are the nearest to the notch, still 56 mm above its edge |
| T7 and T8, just above the ear (T2 only) | Now outside the shell: 9 to 15 mm below the new edge, against 12 to 18 mm inside today. T2 uses its own cap |
| F3 and F4 under a tile | No longer, after packing again. It does not matter while the net carries the EEG |
| Scalp just above the ear | Loses light. Zones must be assigned again for the new layout |
| Stimulation pads near the temple | Can route their cables out through the notch, which helps `OI-MMSOCK-11` |

### Sound and the ear clip

| Way to give sound | Fits the notch? | Effect |
|---|---|---|
| Cup round the ear | No. It needs the 72 mm opening and leaves 23 tiles | Not recommended |
| **Cup on the ear, up to 56 mm across** | Yes | Keeps the planar driver. `REQ-AUDIO-02` says "over-ear", so Audio must confirm. Sound levels must be measured again for this cup |
| Bone conduction behind the ear | Yes; it sits below the edge | Already required. It leaves the ear free |

**The ear clip and an on-ear cup cannot share an ear.** Use bone conduction on the clip's side. A protocol that needs both ears through the cups, such as one with different tones for each, cannot run with the clip. The clip has no size on file (`OI-VNSCLIP-03`), so this must be tried.

## 7. Recommendation

**Build one bowl with a screwed-in socket frame, 34 sockets and 20 fitted tiles. Keep only a small safety and power board on the head. Cut a 57 mm flared ear notch, and use an on-ear cup.** Keep all shielding layers, though the carbon becomes a foam sandwich.

| | Weight on the neck |
|---|---|
| Without goggles and ear cups | About 2.0 kg, at the proposed ceiling |
| With both | About 2.3 kg, above it: supply a support arm, or do not use both together |
| With both, on an arm taking 60 % | About 0.9 kg |
| With all 34 tiles, goggles and cups | About 2.5 kg |

If the principal wants to keep two bowls, the best I can reach is about 2.85 kg (2.54 without goggles and cups), and the arm becomes necessary for every session.

**What I am least sure of:** the one-bowl frame and the catches have no design, and the whole saving of 640 g rests on them.

### Cheapest tests first

| # | Test | Answers |
|---|---|---|
| 1 | Print the trial shell from its existing file, cut the notch to a paper template, and add weights at the right balance point: 1.7, 2.0, 2.3 and 2.8 kg. Staff volunteers sit for 30 minutes and rate their neck every 5. Agree consent and a stopping rule first | Is 2.0 kg the right ceiling? Do real ears clear? Does an arm help? |
| 2 | On the same shell, tape on 50 and 56 mm foam discs and a dummy ear clip | Cup size, and clip against cup |
| 3 | Print one frame segment with three sockets, a catch, a gasket and a post | Holding force, seal, heat path, true weight |
| 4 | Two flat plates: solid carbon and the foam sandwich | Stiffness, and shielding through each |
| 5 | A dummy safety board on a 1 m cable that is pulled out while running | Stop time after a cut cable |

Tests 1 and 2 need only a printed shell, ballast and foam. Do them before any more design work.

## 8. Decisions needed

| Question | Recommendation |
|---|---|
| Adopt 2.0 kg as a working ceiling and 1.7 kg as the target? | Yes, until test 1 |
| Go to one bowl? | Yes, as the design basis, once test 3 works |
| May the hub be split, with the safety processor on the head? | Ask Safety to review it |
| Sell with 20 tiles, and refuse whole-head protocols until more are fitted? | Product and Clinical to decide |
| Accept the flared notch and the new 34-tile layout? | Yes |
| Halve or remove the mu-metal? | No |

## 9. Assumed values, for the register

None has an opened source except where §2 cites one.

| Value | Assumed |
|---|---|
| Hub, goggles, cups, fit parts, net, cables, coils | As in §3 |
| Head end of the hub cable | 110 g |
| Blank cover; tile catch | 4.5 g; 2 g |
| Socket frame | 1.0 mm floors, 1.2 mm walls, 1.0 mm face |
| One-bowl stack | 25 mm, against 30 |
| Sandwich shell | Two 0.75 mm skins, 1 mm foam at 0.1 g/cm³, 12 % solid, 0.15 mm of glue |
| Share carried by an arm | 60 % |
| Ear outline | 8 mm ahead to 28 mm behind the canal; top 30 mm above it |
| Weight ceiling, target and balance band | §4, judgement |

## 10. Sources

| # | Source | Read as |
|---|---|---|
| 1 | [External ear in Korean adults, PMC12148551](https://pmc.ncbi.nlm.nih.gov/articles/PMC12148551/) | Opened |
| 2 | [Whole-head OPM-MEG helmet design, PMC8274815](https://pmc.ncbi.nlm.nih.gov/articles/PMC8274815/) | Search extract |
| 3 | [Modular flexible OPM-MEG helmet, PMC13866220](https://pmc.ncbi.nlm.nih.gov/articles/PMC13866220) | Search extract |
| 4 | [384-channel OPM-MEG, PMC12723407](https://pmc.ncbi.nlm.nih.gov/articles/PMC12723407/) | Search extract |
| 5 | [Knight and Baber 2004, PubMed 14960047](https://pubmed.ncbi.nlm.nih.gov/14960047/) | Search extract |
| 6 | [Ito et al. 2019, weight and balance of head-mounted displays](https://link.springer.com/chapter/10.1007/978-3-030-21607-8_35) | Search extract |
| 7 | [Neck load from ballistic helmets, 2020](https://link.springer.com/article/10.1186/s40691-020-00216-7) | Search extract |
| 8 | [Countermeasures in aviation and spaceflight, Frontiers 2020](https://www.frontiersin.org/articles/10.3389/fphys.2020.00837/full) | Opened, first 85 % |

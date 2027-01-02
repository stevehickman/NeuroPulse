# Socket depth: 14 mm, 16 mm, or a laser that is not a socket module

**Status:** Working draft, 2026-12-29. Not a controlled document. Nothing has been drawn in detail, built or measured.

**Basis:** The principal accepted 16 mm on 2026-12-29 so that home and Pro modules both fit ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8). This file tests that reason. It does not change the decision.

**Files:** [laser-module.ts](laser-module.ts) makes [laser-module.json](laser-module.json) and [stack.svg](stack.svg). `bun hardware/design/laser-module/laser-module.ts --check` reproduces both in under a second.

## 1. Answer

**Recommended: go back to 14 mm for every socket, and make the 1170 nm laser a separate applicator.** Draw the 1064 nm module's height first, before any mould.

- **16 mm does not buy the laser module.** It needs about 23 mm (16 to 30). Only the lowest estimate fits, with 0.2 mm to spare.
- **Heat stops the laser anyway.** At 1,000 mW/cm² steady over the whole face it makes about 26 W of heat. A socket can shed 2.1 W in a 25 °C room and 1.6 W at 30 °C. More depth does not help.
- **The home light module fits 14 mm** with 2.2 mm to spare. The 1064 nm module probably does too (11.8 mm likely, 15.4 at worst).
- **14 mm saves about 60 g,** 2,040 against 2,100 g, and 4 mm of length and breadth. It alone does not reach the 2.0 kg ceiling.

| Claim | Confidence (judgement) |
|---|---|
| A laser module at full strength over the whole face cannot work in an uncooled socket | About 95 % |
| 16 mm is not enough for a laser module with its cooler | About 85 % |
| 14 mm is enough for the 1064 nm module | About 70 % |
| The recommendation as a whole | About 70 % |

**What would overturn it: one height drawing of the 1064 nm module (T1-C),** with its real light source and any diffuser. If source, board and plate need more than 6.75 mm together, 14 mm is too shallow. 16 mm allows 8.75 mm.

## 2. Modules planned for the sockets

| Module | Tier | Parts known | Heat | What sets its height |
|---|---|---|---|---|
| T1-A, home light | Home, carries over to Pro | 28 near-infrared and 24 red LEDs, driver, two light sensors, temperature sensor | 1.3 W electrical is the design case; more is refused or too hot | Red LED, 2.48 mm. Needs 11.8 mm |
| T1-B, electrode and light | Home, carries over; also Pro's electrodes | Two electrodes and fewer LEDs | Not more than T1-A *(inference)* | Sprung pods on 25 mm springs fit neither 14 nor 16. This folder puts electrodes in the soft net instead |
| T1-C, 1064 nm | Home, carries over | 30 LEDs each at 660, 808 and 1064 nm, driver. **No board layout** | About 6 W for 28 mW/cm² with the documented LEDs | The same red LED, unless laser chips add a diffuser |
| T2-D, 1170 nm laser | Pro only | "Laser diode, cooler, driver". **No part, power, lit area or count** (`OI-COST-03`, `OI-PWR-05`) | Section 4 | Beam spreading, laser package, cooler |
| Blank | Both | Plastic | None | None |

**Not socket modules:** the magnetic coil and the neck stimulator are already separate applicators ([NP-HEX-ZM-001](../../../docs/np_hex_zm_001.md) §4a). Pro's 21-channel EEG, clinical tACS and 4×1 tDCS reuse T1-B or a cap. So **T2-D is the only Pro-only module.**

`REQ-UPG-03` still holds: at 14 mm every home module fits the same socket on the Pro helmet.

## 3. Height

![Height stacks](stack.svg)

Every module spends 7.25 mm of its depth on window, driver parts, driver board, ribs and contacts ([structure.md](../structure/structure.md) §7). The rest is below.

| Module | Source, optics, plates, cooler, mm | Depth needed, mm | Spare in 14 | Spare in 16 |
|---|---|---|---|---|
| T1-A as drawn | 4.6 | 11.8 | 2.2 | 4.2 |
| T1-C low / likely / high | 3.9 / 4.6 / 8.2 | 11.1 / **11.8** / 15.4 | 2.9 / 2.2 / **−1.4** | 4.9 / 4.2 / 0.6 |
| T2-D low / likely / high | 8.6 / 15.6 / 22.6 | 15.8 / **22.9** / 29.9 | **−1.8 / −8.9 / −15.9** | 0.2 / **−6.9 / −13.9** |
| A flat 1170 nm emitter, if one were sold | 9.1 | 16.3 | **−2.3** | **−0.3** |

**Laser stack, mm**

| Layer | Low | Likely | High | Source |
|---|---|---|---|---|
| Air to spread the beam | 1.0 | 3.0 | 6.0 | Judgement. An edge-emitting laser spreads 10° by 40° |
| Diffuser | 1.5 Thorlabs | 2.0 VIAVI EDC-5 | 2.0 | Extract. The 1.5 mm one is listed only to 1100 nm |
| Laser | 2.0 chip and turning prism | 4.0 Innolume BA-1160 on C-mount | 5.1 Innolume 300 mW, TO-9 can | **Judgement (low); from memory (others). No package drawing could be opened** |
| Cold plate | 0.5 | 1.0 | 1.5 | Judgement |
| Cooler | 2.36 Wakefield 9 × 11 | 3.2 Wakefield TEC-30-32-127 | 3.6 TEC-30-36-127 | Extract |
| Hot plate at the post | 1.0 | 1.7 | 2.5 | Judgement |
| Bond lines | 0.2 | 0.3 | 0.4 | Judgement |
| Driver parts over the 2.7 allowed | 0 | 0.4, a 3.1 mm Coilcraft XAL7030 choke | 1.5 | Extract; judgement |

- **The coolers do not fit sideways either.** The largest square inside the hexagon is 26 mm, before the catches and key. Both 30 mm coolers are out. The 9 × 11 mm one moves 3.6 W at most.
- **Thermistors and light sensors add no height.** They sit beside the source.
- **1064 nm, high case:** laser chips (VCSELs) under a full 2.0 mm diffuser with 1.0 mm of air, beside the tall red LED, on a thicker board. A thin diffusing film would avoid most of it.
- **No flat 1170 nm emitter was found on sale.** The nearest was a 1130 nm VCSEL in a study.

## 4. Heat

One module lit alone in the hottest socket, for a long session, no fan. Inputs are from [thermal.md](../checks/thermal/thermal.md) as committed for the 14 mm design. Another session is rerunning it for 16 mm; its draft allows about 2 % more heat, which changes no result here. The limit is 42 °C at the face. With neighbours lit, less is allowed.

| | 25 °C room | 30 °C room |
|---|---|---|
| Heat one module can shed | 2.1 W | 1.6 W |
| The same with thermal.md's 2.5 °C allowance for doubt | 1.7 W | 1.2 W |

| Case, steady, no cooler | Light out, W | Electrical, W | Heat, W | Face at 25 / 30 °C |
|---|---|---|---|---|
| 1064 nm LEDs as documented, 28 mW/cm² | 0.30 | 6.3 | 6.0 | **64 / 67** |
| 1064 nm VCSELs, 41 % efficient, 28 mW/cm² | 0.30 | 0.9 | 0.6 | 33 / 36 |
| 1064 nm VCSELs, 250 mW/cm² | 2.65 | 8.0 | 5.3 | **61 / 64** |
| 1170 nm, 1,000 mW/cm² over 10.6 cm² | 10.6 | 36.7 | 26.1 | **180 / 182**, so not possible |
| 1170 nm, the same at 50 % efficiency | 10.6 | 26.2 | 15.6 | **119 / 122** |
| 1170 nm, 1,000 mW/cm² on a 1 cm² spot | 1.0 | 3.5 | 2.5 | **44 / 47** |
| 1170 nm, the same spot at 50 % efficiency | 1.0 | 2.5 | 1.5 | 38 / 41 |

**Efficiency used.** 1170 nm: 36 %, from 7 W at 14 A and 1.4 V for Innolume's 1160 nm laser on submount (extract). 50 % is a research result at 1150 nm. NP-THERM-CFD-001 §4 uses 15 to 25 % with the cooler counted, which is worse. The driver is taken as 90 % efficient (judgement) and the window passes 90 % (tile.md, typical). The 1,000 mW/cm² is the ceiling in [modality-stack.md](../../../docs/reference/modality-stack.md), not a dose anyone has set. The lit area is not recorded, so both areas are shown.

**Can the laser work in a passive socket?**

- **At the ceiling over the whole face: no.** It also passes the 25 W the socket can feed, before a cooler is powered.
- **At low average power: yes, on paper.** About 81 mW/cm² average over the face in a 25 °C room and 61 at 30 °C. With the 2.5 °C allowance, 64 and 44. That would have to be its own protocol, written by Clinical. A stronger one is refused, never dimmed to fit.
- **On a 1 cm² spot: not with a laser on sale today.** With the research efficiency it just passes, inside the doubt.
- **A cooler hardly helps.** It keeps the face cool but adds its own heat to the same post. With its hot side at 50 °C, even a perfect single-stage cooler gives 85 mW/cm² average at 25 °C and 73 at 30. At 60 °C, 105 and 94.
- **Short bursts do not save it.** 60 J/cm² at the ceiling takes 60 s and makes about 1,560 J, enough to heat 10 g of aluminium by about 170 °C.
- **With outside cooling: probably.** About 0.12 litres of water a minute carries 26 W with a 3 °C rise. It needs a hose to the module, a pump and leak protection, and it does not cure the height.

**Not shown in any option:** the skin itself. Light absorbed in scalp and hair heats it even if the module is cold. That needs a study before any 1,000 mW/cm² applicator.

**The 1064 nm module has its own heat problem.** The documented LEDs overheat it at 28 mW/cm² (`OI-HEXTILE-21`). VCSELs would cure that but not reach 250 mW/cm²: 99 average at 25 °C and 74 at 30 is the most. They would also make a home product a laser product, which Regulatory must judge.

## 5. Options

Scores run from 1 (poor) to 5 (good). **They are judgement.** Mass is for 20 modules with goggles and cups.

| Option | Mass, g | Outside, mm | One shape | Weight | Heat | Outer size | Cost of being wrong | Sum |
|---|---|---|---|---|---|---|---|---|
| A. 14 mm, laser still promised as a module | 2,040 | 266 × 220 × 171 | 2 | 5 | 1 | 5 | 2 | 15 |
| B. 16 mm for all | 2,100 | 270 × 224 × 173 | 3 | 3 | 1 | 3 | 2 | 12 |
| C. 14 mm, taller Pro module | 2,040 | 266 × 220 × 171 plus lumps | 1 | 4 | 1 | 3 | 1 | 10 |
| **D. 14 mm, laser is a separate applicator** | **2,040** | **266 × 220 × 171** | 4 | 5 | 4 | 5 | 3 | **21** |

D is best or equal on every line, so weighting the lines does not change the order.

- **C fails on the shell.** A module 9 mm taller cannot stand out behind: it meets the frame floor, the controller board, the mu-metal and the closed carbon shell. In front it would press into the head.
- **D's price:** the user no longer plugs the laser in like a tile, and the planned session with 1064 and 1170 nm light together ([NP-SES-1064-001](../../../docs/np_ses_1064_001.md) §6) needs a new answer. A helmet on the head covers the same scalp. One idea to study: keep the laser off the head and bring its light by fibre to a normal-shaped module. Then little heat stays in the socket. Its height, its fibre route and its laser safety are unknown.
- **The documents already allow for D in part.** NP-PWR-THERM-001 §12 says a second 65 W charger could feed a separate 1170 nm applicator (`OI-PWRTH-03`).
- **Being wrong costs:** before a mould, a redraw. After it, new tools for module, blank and frame, new posts and a new shell for both tiers.

**Why not less than 14 mm?** The home module needs 11.8 mm, but the drawn seal sits 13 mm deep and the catch leaf is 12.3 mm long. Both would need a new design.

**Why not 15 mm?** It costs about 30 g and still misses the 1064 nm worst case by 0.4 mm.

## 6. What to do next

1. Ask the principal to choose: keep 16 mm, or go back to 14 mm with the laser as an applicator. **16 mm stands until then.**
2. Draw the 1064 nm module's height with its chosen source. This decides the depth.
3. If D is chosen, NP-HEX-ZM-001 §4a (T2-D as a socket module) and NP-HELMET-GEOM-001 §2 (12 to 16 mm) need a formal change. The key, flat face and seal stay as in [flat-face-change.md](../structure/flat-face-change.md); the depth goes back by 2 mm.

## 7. Sources

**Maker and distributor pages were read as search extracts only.** The hosts refused this session, so no datasheet was opened.

| Figure | Source |
|---|---|
| 1160 nm, 7 W, 14 A, 1.4 V; 10° × 40° | [Innolume, on submount](https://www.innolume.com/broad-area-lasers/broad-area-laser-diode-at-1160nm-with-7w-output-power-on-submount/). A dealer lists 1150 to 1170 nm |
| 1170 nm, 300 mW, 600 mA, 1.5 V, TO-9 | [Innolume](https://www.innolume.com/fabry-perot-laser-diodes/single-mode-laser-diode-at-1170nm-with-300mw-output-power-in-to-9-package/). That is 33 % |
| Just over 50 % at 1150 nm, about 5 W | [Ferdinand-Braun-Institut, conference paper](https://www.fbh-berlin.de/fileadmin/fbh-berlin/english/ver05/pdf/Bugge-EWMOVPW-XI-Lausanne.pdf) or a sister paper; the extract did not say which |
| 1064 nm VCSEL, 41 % at 25 °C, short pulses | [DE-RAY](https://deraysemi.com/wp-content/uploads/2025/03/1064nm-3W-VCSEL-Laser-Chip-Datasheet-D-V1064M-3000-0043.pdf). Another maker's extract says 19 % |
| Cooler 2.36 mm, 3.6 W | [Wakefield Thermal](https://wakefieldthermal.com/wakefield-thermal-9x11x2-4mm-32-couple-thermoelectric-cooler-tec-9x11x2-4-32/) |
| Coolers 30 × 30 mm, 3.2 and 3.6 mm, 33.4 and 25.7 W | [DigiKey, Wakefield range](https://www.digikey.com/en/ptm/w/wakefield-thermal-solutions/thermoelectric-device-and-assemblies-overview) |
| Diffuser 2 mm, 400 to 2000 nm | [VIAVI EDC-5](https://www.viavisolutions.com/ru-ru/literature/edc-5-brochures-en.pdf) |
| Diffuser 1.5 mm, 380 to 1100 nm | [Thorlabs](https://www.thorlabs.com/catalogPages/782.pdf) |
| Choke 3.1 mm high | [Coilcraft XAL7030, dealer page](https://uk.farnell.com/coilcraft/xal7030-102mec/inductor-1uh-21-8a-20-pwr-63mhz/dp/2289107) |

**First to check if anyone doubts this file:** the C-mount and TO-9 drawings. The result does not hang on them. Even with a laser of no height at all, the likely stack needs 18.9 mm.

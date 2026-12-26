# Options for the helmet's heat gap

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** One shell, 34 sockets and the standard 20 tiles, as in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8. The solver is the one checked in [thermal.md](../thermal/thermal.md).

**Files:** [heat-options.ts](heat-options.ts) makes [heat-options.json](heat-options.json) and [heat-options.svg](heat-options.svg). `bun hardware/design/checks/heat-options/heat-options.ts --check` reproduces both in about 35 s.

**This is the study that led to decision D23 (LEDs first, fan as fallback only). Its counts are history.** They use the first heat post and target or best-case LEDs. Live counts, with the chosen LEDs and post, are in [tile.md](../../tile/tile.md) §5: five protocols fit at 25 °C and four at 30 °C with typical LEDs; with the 2.5 °C margin, four and none.

**Everything here is calculated. Nothing has been measured.** No limit, shield layer or protocol is changed. "Passes" means only that the tile face stays at or below 42 °C. It does not mean that a protocol runs, or that it works.

![Heat asked and heat allowed](heat-options.svg)

## 1. Results

- **The gap is too big for cooling alone.** At 30 °C ten of the eleven wellness presets (all but the 1064 nm one) ask for 5 to 42 times the heat the helmet can shed. The best practical cooling, a water loop, about doubles what it can shed.
- **Today three of the 22 fixed-zone protocols pass at 25 °C, and none at 30 °C.**
- **Better emitters are the best single lever.** They cut heat by 38 to 49 %, add no moving part and almost no mass. But the best figures come from two parts whose datasheets were not opened for this project, and one does not fit the present light board.
- **Real parts that do fit would be worse than the design targets for near-infrared light,** and most trial-based protocols use near-infrared alone.
- **A fan buys 3 to 5 W and carries a trap.** If the fan stops, its cover makes the helmet run hotter than with no cover at all.
- **Recommended:** choose emitters by efficiency, take the better heat post, light smaller areas, and have Clinical write dimmer presets. Keep air cooling as the fallback.
- **Cheapest deciding test:** light output per electrical watt of a few candidate LEDs, warm, on a bench.

**A correction to carry.** The 18.7 and 13.9 W in thermal.md are **electrical** watts at 35 % efficiency. As heat they are **12.2 and 9.0 W**. With the settled post they are now 18.9 and 14.1 W electrical, 12.3 and 9.2 W of heat. This page uses heat throughout, because the heat is what must leave.

## 2. How big the gap is

### How the heat was worked out

Heat is the electrical power that does not leave as light. Light is the protocol's irradiance and duty over a tile's 10.61 cm² lit area.

| Emitter set | 660 nm | 808 to 830 nm | 1064 nm | Source |
|---|---|---|---|---|
| **Design targets**, used in the table below | 30 % | 40 % | 4.8 % | `NP-HW-HEXTILE-001` §4.3. No part is selected (`OI-HEXTILE-02`) |
| Best parts that fit today's light board | 48 % | 34 % | not improved | Cree JE2835AHR, Ushio SMT830: [electronic-candidates.md](../../parts/electronic-candidates.md) §4 |
| Best figures recorded | 53 % | 52 % | not improved | Luminus MP-2835-1100-DR, SST-10-IRD-810: same table, datasheets not opened |

- **The tile's own current regulator adds** 4 to 8 % of its power as heat, from the string voltages in `NP-HW-HEXTILE-001` §8.1. It is included.
- **This is finer than thermal.md,** which takes 65 % of all watts as heat. Near-infrared makes less heat than that and 1064 nm far more. That is why Cassano passes here at 25 °C and just misses there.
- **Allowed** is for a long session, with the protocol's own tiles lit. Protocols outside the standard 20 are run on a full helmet.
- **Margin** is thermal.md's 2.5 °C allowance for doubt.

### All 22 fixed-zone protocols

**Bold** is less than the protocol asks. The first ten have their tiles in the standard 20.

| Protocol | Tiles | Light, mW/cm² | Asked, W a tile | Asked, W in all | Allowed 25 °C | with margin | Allowed 30 °C | with margin | Times over, 25 / 30 °C |
|---|---|---|---|---|---|---|---|---|---|
| Autism (b) | 4 | 20 | 0.36 | 1.5 | 1.53 | 1.22 | 1.14 | 0.83 | 0.2 / 0.3 |
| Anxiety, Maiello | 14 | 30 | 0.54 | 7.6 | 0.71 | 0.56 | **0.53** | **0.38** | 0.8 / 1.0 |
| Depression, Cassano | 14 | 36 | 0.65 | 9.1 | 0.71 | **0.56** | **0.53** | **0.38** | 0.9 / 1.2 |
| Mild impairment, Papi | 14 | 71 | 1.29 | 18.1 | **0.71** | **0.56** | **0.53** | **0.38** | 1.8 / 2.4 |
| Parkinson's | 5 | 101 | 2.22 | 11.1 | **1.35** | **1.07** | **1.01** | **0.73** | 1.6 / 2.2 |
| Anxiety Relief | 14 | 131 | 2.88 | 40.4 | **0.71** | **0.56** | **0.53** | **0.38** | 4.1 / 5.4 |
| ADHD Focus | 14 | 141 | 3.11 | 43.5 | **0.71** | **0.56** | **0.53** | **0.38** | 4.4 / 5.9 |
| Depression, Schiffer | 8 | 250 | 4.53 | 36.2 | **0.93** | **0.74** | **0.70** | **0.50** | 4.9 / 6.5 |
| Anxiety, Wang | 6 | 310 | 5.61 | 33.7 | **1.06** | **0.84** | **0.79** | **0.57** | 5.3 / 7.1 |
| Memory Boost (a) | 6 | 28 | 5.99 | 36.0 | **1.06** | **0.84** | **0.79** | **0.57** | 5.7 / 7.5 |
| Brain injury, Naeser | 27 | 22 | 0.40 | 10.8 | 0.51 | 0.40 | **0.38** | **0.27** | 0.8 / 1.0 |
| Alzheimer's, Woźniak-Mitał | 27 | 30 | 0.55 | 14.8 | **0.51** | **0.40** | **0.38** | **0.27** | 1.1 / 1.4 |
| Alzheimer's, Chun | 27 | 75 | 1.36 | 36.7 | **0.51** | **0.40** | **0.38** | **0.27** | 2.6 / 3.5 |
| Deep Sleep | 16 | 121 | 2.66 | 42.6 | **0.67** | **0.52** | **0.50** | **0.36** | 4.0 / 5.3 |
| Alpha Calm | 34 | 151 | 3.33 | 113.2 | **0.46** | **0.35** | **0.34** | **0.24** | 7.3 / 9.7 |
| Gamma + Theta | 30 | 151 | 3.33 | 96.3 | **0.51** | **0.40** | **0.38** | **0.27** | 6.5 / 8.7 |
| Full T1 Immersive | 34 | 151 | 3.33 | 113.2 | **0.46** | **0.35** | **0.34** | **0.24** | 7.3 / 9.7 |
| Gamma Focus | 27 | 161 | 3.55 | 95.9 | **0.51** | **0.40** | **0.38** | **0.27** | 6.9 / 9.2 |
| Flow State | 30 | 161 | 3.55 | 103.0 | **0.51** | **0.40** | **0.38** | **0.27** | 7.0 / 9.3 |
| Focus Prime | 34 | 161 | 3.55 | 120.7 | **0.46** | **0.35** | **0.34** | **0.24** | 7.8 / 10.4 |
| Alzheimer's 1064 nm (a) | 27 | 28 | 5.99 | 161.8 | **0.51** | **0.40** | **0.38** | **0.27** | 11.7 / 15.6 |
| Vascular Baseline | 34 | 645 | 14.2 | 482.9 | **0.46** | **0.35** | **0.34** | **0.24** | 31.2 / 41.6 |

(a) The 1064 nm emitters reach only 28 mW/cm², not the 250 and 100 these files ask for (`OI-HEXTILE-21`). Heat is at 28.

(b) No tile gives 850 nm. Heat is as if 830 nm would do. Neither (a) nor (b) is ever counted as passing.

| Group | Protocols | Times over at 30 °C |
|---|---|---|
| Low light | Maiello, Cassano, Naeser, Woźniak-Mitał | 1.0 to 1.4 |
| Middle | Papi, Parkinson's, Chun | 2.2 to 3.5 |
| Pulsed wellness presets | Nine, from Deep Sleep to Focus Prime | 5 to 10 |
| Bright and continuous | Schiffer, Wang | 6.5 to 7 |
| 1064 nm | Memory Boost, Alzheimer's 1064 nm | 7.5 to 16, at a dose they do not even reach |
| Vascular Baseline | One | 42 |

**Heat is not the only refusal.** Every continuous-light protocol is also refused by the 25 % duty rule (`OI-HEXTILE-31`), and the power check refuses all scalp light until it is written (`OI-FWHUB-09`).

## 3. Even perfect cooling has a ceiling

If the whole shell were somehow held at room temperature, one tile could still pass on only **3.8 W at 25 °C and 2.7 W at 30 °C**, because the heat must first cross the tile and its post. So with design-target emitters:

- Schiffer, Wang, both 1064 nm files and Vascular Baseline fail **with any cooler**.
- At 30 °C so do ADHD Focus, Anxiety Relief and the six whole-head presets other than Deep Sleep and Vascular Baseline.

**There is a second wall that no cooler touches: the light itself.** Light that hair and skin absorb becomes heat on the scalp side.

- Bright summer sun is about 100 mW/cm². ADHD Focus lands 141, Wang 310 and Vascular Baseline 645.
- With 35 % of the light absorbed there and middling blood flow, the checked model puts skin above 42 °C for Papi (42.4 °C) and Parkinson's (42.9 °C), even with the best emitters, post and a front fan in a 25 °C room.
- That model is crude, and real trials used up to 310 mW/cm² on small areas. **Treat Papi and Parkinson's as unproven until light is measured through hair onto a warm phantom.** The face sensor would not see this heat.

## 4. Do time-limited sessions help?

**Some, but not enough, and the documents do not allow the credit to be spent.** The calculation starts from a helmet already worn and settled with its lights off, and follows each file's own on and off times.

| Heat store | Value | Basis |
|---|---|---|
| Each tile and post | 24 J/K | 9 g plastic and silicone, 9 g aluminium, 3 g boards |
| Shell with shield and graphite | 464 J/K | Masses in `structure.json` |
| Skin under each tile | 26 J/K | 5 mm deep, assumed |
| Frame, boards, blanks | Left out | The cautious side |

| Protocol | Session, min | Asked, W a tile | Allowed, long session, 25 / 30 °C | Allowed by session's end, 25 / 30 °C | Reaches 42 °C after, min, 25 / 30 °C |
|---|---|---|---|---|---|
| Autism | 6 | 0.36 | 1.53 / 1.14 | 2.56 / 1.92 | never / never |
| Anxiety, Maiello | 20 | 0.54 | 0.71 / 0.53 | 0.97 / 0.73 | never / never |
| Depression, Cassano | 30 | 0.65 | 0.71 / 0.53 | 0.84 / **0.63** | never / 27 |
| Mild impairment, Papi | 10 | 1.29 | 0.71 / 0.53 | 1.34 / **1.01** | never / 7 |
| Parkinson's | 20 | 2.22 | 1.35 / 1.01 | **1.66** / **1.25** | 8 / 4 |
| Anxiety Relief | 20 | 2.88 | 0.71 / 0.53 | **0.97** / **0.73** | 3 / 2 |
| ADHD Focus | 40 | 3.11 | 0.71 / 0.53 | **0.78** / **0.59** | 3 / 2 |
| Depression, Schiffer | 8 | 4.53 | 0.93 / 0.70 | **1.88** / **1.42** | 2 / 1.2 |
| Anxiety, Wang | 31 | 5.61 | 1.06 / 0.79 | **1.86** / **1.40** | 1.3 / 1.0 |
| Memory Boost | 30 | 5.99 | 1.06 / 0.79 | **1.81** / **1.36** | 1.2 / 0.9 |
| Brain injury, Naeser | 10 | 0.40 | 0.51 / 0.38 | 1.14 / 0.87 | never / never |
| Alzheimer's, Woźniak-Mitał | 20 | 0.55 | 0.51 / 0.38 | 0.78 / 0.59 | never / never |
| Alzheimer's, Chun | 11 | 1.36 | 0.51 / 0.38 | **1.08** / **0.82** | 8 / 5 |
| Deep Sleep | 45 | 2.66 | 0.67 / 0.50 | **0.74** / **0.56** | 3 / 2 |
| Alpha Calm | 20 | 3.33 | 0.46 / 0.34 | **0.72** / **0.54** | 2 / 2 |
| Gamma + Theta | 20 | 3.33 | 0.51 / 0.38 | **0.78** / **0.59** | 2 / 2 |
| Full T1 Immersive | 30 | 3.33 | 0.46 / 0.34 | **0.59** / **0.45** | 2 / 2 |
| Gamma Focus | 20 | 3.55 | 0.51 / 0.38 | **0.78** / **0.59** | 2 / 2 |
| Flow State | 25 | 3.55 | 0.51 / 0.38 | **0.71** / **0.53** | 2 / 2 |
| Focus Prime | 20 | 3.55 | 0.46 / 0.34 | **0.72** / **0.54** | 2 / 2 |
| Alzheimer's 1064 nm | 6 | 5.99 | 0.51 / 0.38 | **1.62** / **1.22** | 1.2 / 0.8 |
| Vascular Baseline | 30 | 14.2 | 0.46 / 0.34 | **0.59** / **0.45** | 0.5 / 0.3 |

**Bold** is less than the protocol asks.

- **At 25 °C a short session adds two passes,** Papi (by 4 %) and Woźniak-Mitał. At 30 °C it adds three: Maiello, Woźniak-Mitał and Naeser. These are all without the 2.5 °C margin.
- **The bright presets reach 42 °C in 2 to 3 minutes** and cannot be saved this way.
- **A second session straight after the first starts warm,** and gets little of this.
- **What the documents say.** `NP-THERM-CFD-N1-001` §7 refuses the same credit: it is real but small and "must not be spent on a power rung". If one is ever taken it must depend on tile count and session length. `SR-FAN-03` in `NP-REQ-FANHEALTH-001` defines the safe fallback power by its steady temperature. I found no sentence saying every session must be judged in steady state, so Safety should state it. **I count no time credit below.**

## 5. What each option buys

Counts are out of 22 protocols, 19 of which the emitters could deliver at all. "Added" is mass on the head; the helmet is now about 2.04 kg nominal ([structure.md](../../structure/structure.md) §8). The table's own totals start from the older 1.99 kg.

| Option | All 20 tiles, W of heat, 25 / 30 °C | Gain, W | Pass at 25 °C | Pass at 30 °C | Pass at 30 °C with margin | Added, g |
|---|---|---|---|---|---|---|
| As designed | 12.2 / 9.0 | 0 / 0 | 3 | 0 | 0 | 0 |
| Best emitters recorded, new lattice | 12.2 / 9.0 | 0 / 0 | 5 | 4 | 2 | 0 |
| Best emitters that fit now | 12.2 / 9.0 | 0 / 0 | 2 | 0 | 0 | 0 |
| Regulator loss off the head | 12.2 / 9.0 | 0 / 0 | 4 | 2 | 0 | 0 |
| Better post: 13 mm, 18 mm cap, tapered plate | 12.4 / 9.2 | +0.2 / +0.2 | 3 | 0 | 0 | 20 |
| Fins 8 mm high | 14.6 / 10.8 | +2.4 / +1.8 | 4 | 2 | 0 | 70 |
| Shell 10 mm larger all round | 13.2 / 9.8 | +1.0 / +0.8 | 4 | 2 | 0 | 100 |
| Vapour chamber over the shell | 13.9 / 10.3 | +1.7 / +1.3 | 4 | 3 | 0 | 250 |
| Cover over the front 60 % and fan, 3 L/s | 16.4 / 12.1 | +4.2 / +3.1 | 4 | 3 | 0 | 75 |
| Cover and fan on the shell, 4 L/s | 17.0 / 12.5 | +4.8 / +3.5 | 4 | 3 | 1 | 110 |
| Cover, air drawn down a hose, 2 L/s | 16.6 / 12.3 | +4.4 / +3.3 | 4 | 3 | 0 | 120 |
| Desk fan beside the user, 1.5 m/s, no cover | 18.4 / 13.5 | +6.2 / +4.5 | 4 | 4 | 2 | 0 |
| Water loop to the off-head unit | 26.6 / 19.3 | +14.4 / +10.3 | 5 | 4 | 4 | 115 |
| The front cover with its fan stopped | 8.9 / 6.8 | -3.3 / -2.2 | 0 | 0 | 0 | 75 |
| Shell held at room temperature (a bound, not a design) | 76.6 / 54.8 | +64.4 / +45.8 | 16 | 8 | 6 | - |
| Better post, best emitters, no fan | 12.4 / 9.2 | +0.2 / +0.2 | 5 | 4 | 2 | 20 |
| Front cover and fan, better post, best emitters | 16.8 / 12.4 | +4.6 / +3.4 | 6 | 5 | 4 | 95 |
| Fan, better post, best emitters | 17.4 / 12.8 | +5.2 / +3.8 | 6 | 5 | 4 | 130 |
| Desk fan, better post, best emitters | 18.9 / 13.9 | +6.7 / +4.9 | 6 | 5 | 4 | 20 |
| Water loop, better post, best emitters | 27.6 / 20.1 | +15.4 / +11.1 | 9 | 7 | 6 | 135 |

The emitter rows gain no watts of cooling. They pass more because each protocol makes less heat. "Best emitters that fit now" also cannot deliver 14 of the 19 as written: the near-infrared part stops at 229 mW/cm², and those files ask for more at the peak of each pulse or continuously.

### Notes on each

| Option | Noise and EEG | Complexity and risk | Documents touched | Who decides |
|---|---|---|---|---|
| **(a) Better emitters** | None | Wider light spacing (4.21 mm, about 73 sites, not 90), so a new light board. More sites at lower current give about 10 % less heat for each halving of current, from Cree's two voltage points | `NP-HW-HEXTILE-001` §4, `OI-HEXTILE-02`, `-20`, `-22` | Tile owner; the principal for the part |
| **(b) Cover and fan on the head** | Worst option for both. See below | Cover, grille, fan, speed sensor, dust. Must stop light if the fan stops | `NP-REQ-FANHEALTH-001`, `NP-TOOL-SHELL-002`, split-architecture.md | The principal; Safety |
| **(b) Cover and a hose to the off-head unit** | Motor is away from the ears and EEG. 2 L/s in a 22 mm bore runs at 5 m/s, which will be heard (`OI-THCOOL-02`) | Stiff second line on the head. Bigger off-head fan | As above, and the cable design | The principal |
| **(b) Desk fan by the user** | Room noise only | No mass at all, but the helmet cannot know it is there. A manual entry may never raise a power limit (`NP-THERM-COOL-001` §6.8), so airflow must be sensed | `NP-ENV-OPRANGE-001`, instructions | The principal; Safety |
| **(c) Melting pack on the head** | Silent | 27 g for Cassano, 57 g for Papi, but 0.35 to 1.6 kg for the wellness presets, and it must refreeze between sessions | `NP-THERM-COOL-001` §6.6 | Not recommended |
| **(c) Water loop** | Pump off the head | Strongest. Leaks near electrodes, two more tubes, a radiator and fan, fogging if chilled below about 32 °C | `NP-THERM-COOL-001` §6.5, §6.7; `NP-DT-001` VE-11 | The principal; Safety |
| **(c) Heat pipe or vapour chamber** | Silent; metal sheet near the cancellation coils | Little gain: the graphite already spreads the heat, and the air is what limits. A pipe to the off-head unit would be a conductor through the shield (`OI-SINK-03`) | `NP-THERM-SINK-001` §2.2 | Not recommended |
| **(d) Fins** | Silent | 70 g and catches hair, dust and pillows | `NP-TOOL-SHELL-002` | Not recommended |
| **(d) Larger or blacker shell** | None | 10 mm larger gives 1 W for 100 g. The outside already emits at 0.90; 0.95 would give about 3 % | `OI-SINK-10` | Not recommended for heat |
| **(d) Better heat post** | None | 13 mm post, 18 mm cap. Little gain alone, but it meets the 4.29 K/W target with bad layers | structure.md §4 | Structure owner |
| **(h) Regulator loss off the head** | None | 7 to 11 % less heat for the 660 and 808 nm files. But it needs a separate wire for every LED string, so it cannot go through 20 contacts. Matching the feed voltage to the strings gets part of it free | `NP-HW-HEXTILE-001` §8.1.1, `OI-HEXTILE-27` | Tile owner |

The 24 V converter, fan, radios and store have already left the head. The electronics that stay on the head still have no agreed heat figure; each watt there warms the hottest tile by about 0.7 °C.

### Has a head fan already been ruled out?

**Not for the outside of the shell. Yes for the inside.**

| Idea | Position | Source |
|---|---|---|
| Fan air over the outer shell | **Recommended** as step 4, but never designed | `NP-THERM-COOL-001` §6.4, §8 |
| Fan on the head | **Moved off the head** on 2026-12-26 with the power parts. Putting one back reverses that | PROGRAM_PLAN.md §8 |
| Outside air through the space between frame and shell | **Rejected.** It needs holes in the mu-metal or a slot at the rim | `NP-THERM-COOL-001` §6.4, §9 |
| Stirring sealed air inside | **Out of scope** by D-2. Here it would touch a path that carries little heat | `NP-THERM-COOL-001` §6.9 |
| Air between tiles and scalp | **Rejected:** hair, optics, hygiene, and it heats in a hot room | `NP-THERM-COOL-001` §9 |

**The figures for air.** The best air path is a 5 mm gap under a 0.6 mm cover, with 3 to 4 L/s at 1.5 to 2 m/s and only 6 to 9 Pa in the gap. That is within reach of one 50 to 60 mm fan. Going to 6 L/s adds only 0.8 W more.

- **Stopped fan.** With the full cover the shell's cooling falls from about 7.7 to 4.3 W/m²K. With the front cover the 20 tiles can shed 8.9 W, not 12.2. A cover therefore makes fan failure a real hazard, which it is not today. Light must stop on fan loss, and the face sensor must act.
- **EEG.** A small fan at 1,500 to 3,600 rpm turns at 25 to 60 times a second. That puts its magnetic and shaking signal inside the EEG and 40 Hz bands. Its speed would need to stay clear of 40 Hz, and it would need testing under `EMF-1`.
- **Noise.** I have no measured figure. No document sets a noise limit; `OI-THCOOL-02` is the open item. The fan would sit close to both ears, so expect it to be heard.
- **Mass.** The front cover and fan are about 75 g, which takes the helmet to about 2.07 kg, or 2.09 with the better post.

### (g) A lower room limit

Each 5 °C cooler adds about 3.1 W. The 20 tiles can shed 15.3 W at 20 °C, 12.2 at 25 and 9.0 at 30.

- Stopping full power at 25 °C, not 30, lifts today's count from 0 to 3, and from 4 to 5 with the better emitters and post.
- It costs nothing in mass, but many homes pass 25 °C in summer. The present rule is full dose to 30 °C (`NP-THERM-COOL-001` D-1, the principal).
- **I would not lower it for every protocol.** Better: the power check takes the measured room temperature and refuses what does not fit (`OI-N1-08`, `OI-PWRSRC-12`).

## 6. Changing the protocols

**A ceiling refuses a protocol and never reshapes one** (`CLAUDE.md` §3). So none of this is a firmware fix. Each is a new protocol that Clinical writes, reviews and signs.

### (e) Lighting tiles in turn

The number of turns needed equals the times over, rounded up. The session gets longer by the same factor.

- **As designed at 30 °C:** Anxiety Relief needs 6 turns (2 hours), ADHD Focus 6 (4 hours), Vascular Baseline 42 (21 hours).
- **With the best emitters and post:** 3 turns each for those two (1 and 2 hours).
- **Not allowed for 40 Hz protocols.** `NP-SES-PWR-001` §4.3 says turns would destroy the rhythm they claim. That rules out Gamma Focus, Gamma + Theta, Full T1 Immersive, both 40 Hz Alzheimer's files and Autism. Flow State, Parkinson's and Papi also run at 40 Hz; for Papi the document disagrees with itself (§4.2).
- The file format has no way to say it, and the default is no (`OI-SESPWR-04`).

### (f) Smaller zones

Most trials lit a few square centimetres. Our files light a whole lobe (`OI-SESPWR-01`). With tiles only at the trial's sites, W of heat a tile:

| Protocol | Tiles lit | Asked, design targets / best emitters | Allowed at 30 °C with margin: as designed | Best emitters, better post | With front fan |
|---|---|---|---|---|---|
| Depression, Cassano | 4, 6, 5, 7 | 0.65 / 0.40 | 0.80 | 0.85 | 1.07 |
| Anxiety, Maiello | 4, 6, 5, 7 | 0.54 / 0.33 | 0.80 | 0.85 | 1.07 |
| Mild impairment, Papi | 4, 6, 5, 7 | 1.29 / 0.79 | **0.80** | 0.85 | 1.07 |
| Depression, Schiffer | 4 | 4.53 / 2.77 | **1.12** | **1.22** | **1.43** |
| Anxiety, Wang | 8 | 5.61 / 3.44 | **1.09** | **1.18** | **1.37** |

**Three of the five then pass at 30 °C with margin,** with no fan. Schiffer and Wang still fail: they are simply bright. The tiles are my choice from [layout34.md](../../layout34/layout34.md) §7; `REG-1` must confirm them.

### (f) Dimmer presets

These ten presets carry old percentages with no trial behind them (`UC-064`), so there is no trial dose to keep. Below is the average light that would fit at 30 °C with margin, in the authored time and zones, both colours added. Dose is in J/cm².

| Preset | Authored | Design-target emitters, as designed | Best emitters, better post | The same with front fan |
|---|---|---|---|---|
| Gamma Focus | 161 | 12 (dose 15) | 25 (dose 29) | 34 (dose 41) |
| Alpha Calm | 151 | 11 (dose 13) | 22 (dose 26) | 27 (dose 32) |
| Deep Sleep | 121 | 16 (dose 44) | 33 (dose 88) | 38 (dose 101) |
| Anxiety Relief | 131 | 17 (dose 21) | 35 (dose 42) | 48 (dose 57) |
| Flow State | 161 | 12 (dose 18) | 24 (dose 37) | 31 (dose 47) |
| ADHD Focus | 141 | 17 (dose 42) | 35 (dose 83) | 48 (dose 115) |
| Focus Prime | 161 | 11 (dose 13) | 22 (dose 26) | 27 (dose 32) |
| Gamma + Theta | 151 | 12 (dose 15) | 24 (dose 29) | 31 (dose 37) |
| Full T1 Immersive | 151 | 11 (dose 20) | 22 (dose 39) | 27 (dose 48) |

- `NP-PWR-BUDGET-001` §3.4 records a useful range of 20 to 300 mW/cm² and at least 10 J/cm². **With design-target emitters all nine fall below 20. With the best emitters all nine are at 22 to 35.** This is why emitter efficiency matters most.
- Counted per colour, each is half of that, which is below the range. Clinical must say which way to count, or use one colour.
- Vascular Baseline, the tenth, would come down to 22 from 645. That is a different protocol, and it is over the average light limit anyway. I suggest withdrawing it.
- **No claim is made that a dimmer preset does anything.**

## 7. Recommendation

**Path: make less heat first.** All of it can start now, and none of it adds a moving part.

1. **Choose the tile LEDs by light per watt.** Ask for at least 50 % at 660 and 808 nm, measured warm, and let the light spacing change to suit. This is a proposed target, not a requirement.
2. **Take the 13 mm post with a 15 mm cap.** An 18 mm cap does not fit: the largest is 15.9 mm. **Done:** the settled post is 13.7 mm long and gives 3.95 K/W against the 4.29 target (calculated). It misses, at 4.55, if three layers are 50 % worse ([structure.md](../../structure/structure.md) §4).
3. **Give the trial-based protocols small zones** once `REG-1` fixes the sites.
4. **Ask Clinical to write dimmer presets,** and to withdraw Vascular Baseline and both 1064 nm files until they can be delivered.
5. **Build the refusal check on tiles, watts of heat and room temperature,** not a tile count.

| Path | Pass at 25 °C | Pass at 30 °C | At 30 °C with margin | Helmet, kg |
|---|---|---|---|---|
| As designed | 3 | 0 | 0 | 1.99 |
| **Steps 1 and 2** | 5 | 4 | 2 | 2.01 |
| **Steps 1 to 3** | 6 | 5 | 4 | 2.01 |
| **Steps 1 to 4** | 15 | 14 | 13 | 2.01 |
| Fallback: steps 1 and 2 with front cover and fan | 6 | 5 | 4 | 2.09 |
| Steps 1 and 2 with a water loop | 9 | 7 | 6 | 2.13 |

Steps 1 to 4 count the nine presets in their dimmer form, which are new protocols. Only four of the thirteen keep their authored light.

**Fallback: the front cover and fan,** if the LEDs come in under about 45 %, or if Clinical needs more light than step 4 allows. Before it is designed, try plain moving air: a desk fan at 1.5 m/s calculates as well as the full cover (18.4 against 17.0 W), with no mass and no stopped-fan trap. The water loop is worth keeping for a clinic base station only, where `NP-THERM-COOL-001` §6.7 already places it.

**This path does not deliver the presets as now written.** Nothing I found does within 2.0 kg.

## 8. The cheapest test that would settle it

**Ten each of three or four LED types, on a warm aluminium plate, in a borrowed light-measuring sphere.** Read light out and electrical power in at 5, 30, 75, 110 and 150 mA, at 25 and 60 °C.

| Result at 60 °C | Then |
|---|---|
| 50 % or more at both colours | Recommended path holds |
| 45 to 50 % | It holds for low-light files; dimmer presets drop by up to about a quarter |
| Under 45 % at 808 to 830 nm | Go to the fallback |

- It needs no helmet, and it also narrows `OI-HEXTILE-02`, `-22` and `-29`.
- **Check the ams-OSRAM red part too.** The project records 87 % for it, which looks too high, and it has no legal low-current setting (`OI-HEXTILE-29`).
- **Second test, only if needed:** a plain shell with graphite and 14 resistor heaters at the front posts, on a warm-water head form, as part of `THERM-1b`. At 0.7 W of heat a heater the face should reach 42 °C in a 25 °C room. With a desk fan at 1.5 m/s it should take 1.0 W, and under a front cover with the fan off only 0.5. That settles every air option in a day.
- **Neither test covers light in hair and skin.** That needs a lit tile on a warm phantom, before Papi or Parkinson's is called safe.

## 9. Decisions needed

| # | Question | Who | Recommendation |
|---|---|---|---|
| 1 | Make light per watt the first rule for choosing tile LEDs, even if the light board changes? | The principal, tile owner | Yes, after the bench test |
| 2 | Accept that the wellness presets as written cannot be delivered, and have new dimmer ones written? | The principal, Clinical | Yes |
| 3 | Is dose counted per colour or for both together? | Clinical | Must be answered before any preset is written |
| 4 | Withdraw Vascular Baseline and the two 1064 nm files for now? | The principal, Clinical | Yes |
| 5 | May a session ever be judged on its length and not steady state? | Safety | No, until a bench test shows the warm-up curve |
| 6 | If the LEDs fall short, may a fan go back on the head? | The principal, Safety | Only with a stop on fan loss, and after trying open moving air |
| 7 | Is 30 °C kept as the full-power limit? | The principal | Yes, with the room temperature in the refusal check |

## 10. How sure I am

- **That the presets as written cannot be cooled: near certain.** They miss by 5 to 10 times and the best cooler gives about 2.
- **Still-air figures:** as thermal.md, about 2.5 °C.
- **Air and water figures: within about 25 %.** They are textbook formulas for smooth ducts, a ball in a stream, and a tube on a sheet. Hair, straps and leaks are not in them.
- **Emitter efficiencies:** calculated from single data points, at 25 °C and not at the current the tile would use. Warm LEDs give less.
- **Not modelled:** fan heat (taken as leaving with the air), ear cups, a pillow, uneven light, and light lost to hair.

**Assumed here, for the register:** air spreading at 80 % of ideal; 5 mm gap and 0.6 mm cover; cover to room 7.5 W/m²K; 2.5 m of 4/6 mm tube and a 0.15 K/W radiator; fins 8 mm high and 12 mm apart at 80 %; vapour chamber at 2.5 W/K; skin 5 mm deep; pack mass 1.6 times its wax at 180 kJ/kg; all added masses in section 5; the 50 % efficiency goal.

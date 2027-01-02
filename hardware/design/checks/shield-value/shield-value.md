# Is the EMF shield worth having? Cost and benefit, layer by layer

**Working draft, 2026-12-31. Calculated, nothing measured. It changes no limit.** The principal has since decided to plan the home helmet without the magnetic part, if bench test B38 agrees (PROGRAM_PLAN.md §8).
Numbers come from [shield-value.ts](shield-value.ts) and [shield-value.json](shield-value.json). A p50 and p95 are my own estimates, not measurements.
The evidence review is [NP-BIB-EMF-001](../../../../docs/np_bib_emf_001.md).

## 1. Answer

The "shield" is two different things, and they deserve different answers.

| | Magnetic part: mu-metal and cancellation coils | Electric part: carbon shell, palladium cloth, port filters |
|---|---|---|
| **What it blocks** | Magnetic fields from house wiring, motors and transformers | Electric hum from house wiring, and radio signals |
| **Protects the brain or improves treatment?** | No evidence | No evidence |
| **Hum it keeps out of the EEG, µV peak to peak** | p50 0.06, p95 0.4 | p50 0.6, p95 11 |
| **Against the 5 µV limit and the EEG chip's own 1 µV noise** | Too small for the chip to show, 99 times in 100 | Above the chip's noise about 4 times in 10; above the limit without the shield about 1 in 8 |
| **Weight** | 276 g (244 to 326), about 14 % of the helmet | 9 g for the cloth. The carbon is the shell and stays anyway |
| **Heat at the module face** | 0.2 °C (p50), 0.7 °C (p95) | 0.04 to 0.13 °C for the cloth |
| **Money, two prototype helmets, from the budget** | About $4,600 ($1,500 to $14,800) | About $1,300 ($350 to $5,000) for the cloth |
| **Verdict** | **Not worth it in a typical home** | **Worth it** |

**Recommendation:** keep the electric part. Plan the home helmet without the mu-metal and coils, subject to one bench test (§6). Cheaper steps, most of them free, clean the EEG better (§5).

## 2. Protecting the brain

- Homes average 0.07 to 0.11 µT. The public safety limit is 100 µT, and the review found reported brain effects only at 2,000 or more times the home level.
- No trial compares shielded with unshielded treatment, for any of the helmet's treatments.
- So this is not a benefit that can be counted or advertised. The countable benefit is a cleaner EEG.
- Absence of evidence is not proof that fields do nothing.

## 3. A cleaner EEG

### Magnetic hum

Voltage picked up by a 10 cm² loop of EEG lead with **no** magnetic shield, 60 Hz:

| Place | Field, µT | Pickup, µV peak to peak |
|---|---|---|
| Typical home | 0.11 | 0.12 |
| Poor spot | 1 | 1.1 |
| Hair dryer 30 cm away, highest listed [1] | 7 | 7.5 |
| Immunity test field for medical devices | 37.7 | 40 |

- Without filtering, it takes about 4.7 µT to reach the 5 µV limit.
- **A bowl is a poor magnetic shield.** A closed ball of this mu-metal would give about 28 dB. The helmet is open below, so field enters there: I estimate 13 to 16 dB near the crown, 4 to 5 dB 30 mm above the rim, and nothing at the rim. The project's 15 to 25 dB is a target nobody has tested.
- **A correction to NP-BIB-EMF-001 §4.3.** It sets 0.031 µV (rms) against a limit stated peak to peak. Like for like, the gap is about 40 to 60 times, not 150. Its conclusion stands. This belongs with `OI-BIBEMF-02`.

### Electric hum

| Case | p50, µV | p95, µV | Over 5 µV |
|---|---|---|---|
| Guarded leads, no conductive shell | 0.6 | 12 | 13 % |
| **Guarded leads and conductive shell, as designed** | **0.06** | **1.5** | **1 %** |
| Unguarded leads, conductive shell | 1.1 | 22 | 20 % |

- **The guard round each lead matters at least as much as the shell.** Keep both.
- The spread is wide because contact quality and wiring near the chair vary so much.
- Mains hum is at 60 Hz, above the bands the sessions use, so a digital filter can remove most of what is left. Figures here are before any filter.
- No shield helps against the helmet's own LED drivers and data lines, which are inside it. Paired supply and return wires and quiet moments for sampling do that work.

## 4. Heat

Hottest module face, °C. Limit 42.

| Build | Maiello, 24.4 °C room | Cassano, 24.4 °C | Maiello, 30 °C | Parkinson's, 30 °C |
|---|---|---|---|---|
| Today, coils on (0.3 W assumed) | 38.67 | 40.34 | 41.99 | 41.06 |
| Coils out | 38.47 | 40.15 | 41.80 | 40.85 |
| **Mu-metal and coils out** | **38.44** | **40.11** | **41.77** | **40.63** |
| Cloth out too | 38.40 | 40.06 | 41.73 | 40.50 |
| Mu-metal and coils out, 20 cm² of vents added | 38.02 | 39.70 | 41.35 | 40.19 |

- **The shield traps very little heat.** Each module's metal post carries heat straight through to the graphite film outside. Metal shield layers conduct well and are thin. What holds the heat in is the air space behind the modules and the slow loss from the shell to the room.
- Most of the saving is the coils' own power, not the mu-metal.
- Vents become possible without mu-metal. They would gain about another 0.4 °C, but let in water, dust and light. This is a rough chimney estimate. Moving air does much more (§4a).
- **No protocol changes from "too hot" to "allowed".** Cassano is still over 42 °C in a 30 °C room.

**Could the freed weight buy cooling, and so more protocols?** Of the 19 light protocols, with typical LEDs and no 2.5 °C margin:

| Build | Heat the whole helmet can shed, 24.4 °C | Protocols that fit, 24.4 / 30 °C | Next one, at 24.4 °C |
|---|---|---|---|
| Today | 17.0 W | 5 / 3 | Papi, 49.2 |
| **Planned, without mu-metal and coils** | **17.2 W** | **5 / 3** | Papi, 48.9 |
| Planned, front cover and fan on the head, about 75 g | 20.1 W | 5 / 5 | Papi, 44.3 |
| Planned, full cover and fan on the head, about 110 g | 24.8 W | 5 / 5 | Papi, 44.1 |
| Planned, desk fan beside the user, 1.5 m/s | 27.4 W | 5 / 5 | Papi, 42.9 |

- Moving air brings back Cassano and Woźniak-Mitał in a warm room. It adds no sixth protocol, though Papi comes within 1 °C.
- The other 13 need light sources that waste less, or less light. They are far too hot for air alone.
- A desk fan costs no weight, but the helmet cannot tell that it is running. A head fan's cover makes the helmet hotter if the fan stops.

## 4a. Air channels, as in a bicycle helmet

**Without the mu-metal they become possible.** Outside air behind the modules was rejected before because it needs holes in the mu-metal. Carbon and cloth still block hum and radio through small or mesh-covered openings.

**Sitting still, holes alone do little.** A bicycle helmet works because riding pushes air through it. Three ways to get the effect in a chair, all calculated, planned helmet without mu-metal and coils:

| Build | Heat it can shed, 24.4 °C | Hottest face, Cassano, 24.4 / 30 °C | Fit, typical LEDs, 24.4 / 30 °C | Fit, worst LEDs, 24.4 / 30 °C | If a fan stops |
|---|---|---|---|---|---|
| No openings | 17.2 W | 40.1 / 43.4 | 5 / 3 | 2 / 0 | No fan |
| 20 cm² of openings | 17.8 W | 39.7 / 43.0 | 5 / 3 | 2 / 0 | No fan |
| **Ribs 8 mm high outside, no fan,** about 70 g | 21.3 W | 38.3 / 41.9 | 5 / 5 | 3 / 0 | No fan |
| **Openings and a little air drawn through, 1 L/s** | **26.4 W** | **36.7 / 40.5** | **5 / 5** | **5 / 1** | As with no fan |
| The same, 2 L/s | 28.1 W | 36.3 / 40.1 | 5 / 5 | 5 / 1 | As with no fan |
| 2 L/s and a desk fan | 36.3 W | 34.0 / 38.3 | 6 / 5 | 5 / 5 | Loses the gain |

- **1 L/s is a gentle flow,** about 0.7 m/s, and more adds little. It sheds about half as much heat again.
- **It beats the fan and cover studied before.** The outside goes on cooling, so a stopped fan leaves the helmet no hotter than today. The light must still stop, or drop to a protocol that fits, when the flow fails.
- **The gain is safety margin, not new protocols.** With the worst LEDs the maker may ship, five protocols fit at 24.4 °C in place of two. Papi, the sixth, needs a desk fan as well.
- **What it costs, not designed or weighed:** a small blower and its noise, filters or mesh to keep out dust, hair and splashes, light-tight bends ([vents.md](vents.md): one smooth bend does it), and holes in the carbon to check for strength. A blower on the head puts a motor near the EEG; a hose to the off-head unit adds a second line.
- **Assumed:** 3 mm of the 5.25 mm space is clear, the air spreads at 60 %, and heat crosses the shell's foam to reach it (J). Boards, contacts and posts crowd that space, so this is the figure to test.
- LEDs first and a fan only as fallback is still the decision (D23).

## 4b. Air from the room: a room fan or central air

**Counts changed, 2026-12-31:** protocols are now refused above a calculated 39.5 °C, not 42. The tables below count against 42. The new counts, in still air and with a breeze, are in [PROGRAM_PLAN.md](../../PROGRAM_PLAN.md) §8.

No weight on the head, and no motor near the EEG. Planned helmet, 24.4 °C (76 °F) unless marked. Air speeds are my typical values at the head (J), not measured.

| Air at the head | Heat it can shed | Fit, typical LEDs, 24.4 / 30 °C | Fit, worst LEDs, 24.4 / 30 °C | With openings in the shell: heat, and fit |
|---|---|---|---|---|
| Still | 17.2 W | 5 / 3 | 2 / 0 | 17.8 W, 5 / 3 |
| Central air, away from a vent, 0.15 m/s | 17.5 W | 5 / 3 | 2 / 0 | 17.6 W, 5 / 3 |
| Central air, near a vent, 0.3 m/s | 19.0 W | 5 / 3 | 3 / 0 | 19.2 W, 5 / 3 |
| **Ceiling fan, or a room fan across the room, 0.8 m/s** | **23.2 W** | **5 / 5** | **5 / 0** | 24.5 W, 5 / 5 |
| Room fan 1 to 2 m away, 1.5 m/s | 27.5 W | 5 / 5 | 5 / 2 | 31.4 W, 6 / 5 |
| Room fan close, on high, 2.5 m/s | 32.1 W | 6 / 5 | 5 / 3 | 38.4 W, 8 / 5 |

- **A gentle room fan gives most of the gain.** Even 0.8 m/s brings all five protocols back in a 30 °C room.
- **The last column is the ideal case.** As designed, with real slots and holes, the openings shed 29.0 W at 1.5 m/s and 35.6 W at 2.5 m/s, and the sixth protocol needs 1.6 m/s ([vents45.md](../../helmet45/vents/vents45.md)).
- **Openings and a room fan together work like a bicycle helmet.** The breeze pushes air through, with no blower. Closed shell and fan are enough for the five protocols; openings matter for more.
- **Central air helps mainly by cooling the room.** Each degree cooler adds about 0.8 W: 19.1 W at 22.2 °C (72 °F), 20.9 W at 20 °C (68 °F). With the worst LEDs, three protocols fit at 20 to 22 °C, not two.

**The helmet must know that the air is moving**

- The project's rule is that a person's entry may never raise a limit; only a measurement may (`NP-THERM-COOL-001` §6.8). So "my fan is on" cannot count.
- **Proposed:** a small heated temperature sensor on the outside of the shell. Moving air cools it, so it reads the airflow. It is a small, cheap part (J). The software limit then rests on it, so Safety must review it.
- **If the fan stops in a 30 °C room,** Cassano and Woźniak-Mitał would pass 42 °C about 3 minutes later. The light must stop well before that. The three protocols that fit in still air can carry on.

**Hum from the fan itself,** ordinary mains fan, µV peak to peak, before the filter. My estimates.

| Distance | p50 | p95 |
|---|---|---|
| 0.5 m | 0.3 | 3 |
| 1 m | 0.06 | 0.7 |
| **1.5 m (5 ft)** | **0.02** | **0.3** |
| 2.5 m | 0.01 | 0.1 |

- **Put the fan and its cord at least 5 ft away.** It is then well under the chip's own noise of 1 µV, and still gives a useful breeze.
- **A battery fan is not free of hum.** Its motor turns at rates that can fall inside the EEG's bands, where a mains filter does not help. Distance is the cure for both.
- **Shaking is the other risk.** A breeze that moves the leads or hair adds slow signals that no filter removes cleanly. The shell shelters the net, but openings would let some air in. Aim the fan at the outside of the helmet, steady and not swinging. Test it with B38.

## 5. Alternatives, from a free habit to a Faraday cage

Estimates from [alternatives.ts](alternatives.ts) and [alternatives.json](alternatives.json). Start point: the helmet **without** mu-metal and coils, with its carbon shell, cloth and guarded leads. Figures are the hum left, µV peak to peak; the limit is 5 and the EEG chip's own noise is about 1.

**First finding: the charger may matter more than the room.** A wall charger lets a tiny current leak through the wearer. I put its hum at p50 1.4 and p95 28 µV, against 0.11 and 0.7 for magnetic hum. No shield on the helmet stops it. This is my least certain figure: it falls sharply if the unit gets a patient isolation barrier, which is undecided (`OI-PWRSRC-10`). Measure it first.

| Option | Cost | On a wall charger, p50 / p95 | **On a power bank, p50 / p95** |
|---|---|---|---|
| Ordinary seat, nothing done | | 1.6 / 29 | **0.24 / 2.0** |
| *For comparison: mu-metal and coils* | *276 g, about $4,600 for two prototypes* | *1.6 / 29* | *0.15 / 1.8* |
| Sit 5 ft from walls and appliances | Free | 1.5 / 28 | **0.11 / 1.0** |
| Fluorescent, dimmed and nearby plug-in lamps unplugged | Free | 1.5 / 28 | 0.17 / 1.4 |
| Turn the chair to the quietest direction | Free | 1.6 / 29 | 0.18 / 1.9 |
| Damp the contacts well, part the hair | Free | 0.7 / 12 | 0.17 / 1.2 |
| Switch off that room's breaker | Free | Not possible | 0.08 / 0.6 |
| Parked car, engine off | Free | Not possible | 0.04 / 0.4 |
| Outdoors, away from power lines | Free | Not possible | 0.02 / 0.2 |
| **The free indoor habits together** (5 ft, lamps, damp contacts) | Free | Not possible | **0.06 / 0.4** |
| **Mains filter in the helmet** | Software | 0.04 / 0.9 | **0.01 / 0.07** |
| Conductive throw over the chair back | $60 to $200 (J) | 1.6 / 28 | 0.20 / 1.4 |
| Silver-mesh canopy round the chair | $275 to $930 [3] | 1.5 / 28 | 0.15 / 1.0 |
| Copper Faraday cage | $8,000 to $40,000 (J) | 0.2 / 2.5 | 0.11 / 0.7 |
| Magnetically shielded room | $150,000 to $1,000,000 [4] | 0.07 / 2.3 | Under 0.01 / 0.05 |

- **Sitting 5 ft away on a power bank beats the mu-metal and coils.** Both start from the same seat.
- **A copper cage does not stop 60 Hz magnetic fields.** It stops electric hum and radio only. The free habits do better in my estimate.
- **The filter is the best value and is not built.** The helmet accepts a filter setting, but no driver filters on it yet (`OI-FWHUB-52`). It removes steady hum, not clicks from motors or dimmers, and it cannot rescue a signal that has overloaded the chip.

**Low-cost ideas to build in**

1. **Hum meter in the app.** The EEG already measures hum. Show it live while the person moves or turns the chair, then remember the best spot. No new parts.
2. **Power bank as the normal way to run an EEG session.** A 65 W one costs about $40 to $90 (J). The app could say "unplug the charger" when hum is high.
3. **A listening wire.** One spare lead that touches nothing picks up the same hum, and software subtracts it. Pennies, if an input is free.
4. **Two-minute room check at first setup.** The app asks the person to switch off lamps, fridge or fan one at a time and names the worst.
5. **Contact check before starting.** Damp the contacts that read poorly. This helps every kind of electric hum.

**Cautions**

- Do not join the wearer directly to a wall outlet's earth. It makes a fault elsewhere more dangerous. A throw or canopy should be used only with its maker's lead and without skin contact.
- Before switching off a breaker, check for medical equipment, alarms and the fridge.
- Never run the car, and do not use the helmet while driving. A closed car can pass the 30 °C room limit quickly.
- The outdoor and car rows also depend on shade and weather.

## 6. What dropping the magnetic part would involve

- **One test could reverse this.** The medical electrical safety standard lists a 30 A/m magnetic field test. Whether the EEG passes without mu-metal is open (`OI-BIBEMF-04`, which gates removal). At that field I expect about 40 µV of hum. It is a steady tone that a filter should remove, but nobody has shown it. I found no exemption for this test.
- **Test it cheaply first (bench test B38):** EEG board, leads on a dummy head, a field coil, with and without a sheet of mu-metal. The coil, sensor and sheet are in the budget, about $450.
- **Take both or neither.** The coils are designed with the mu-metal as one magnetic circuit, and the mu-metal is the fallback when the coils fail. Together they can go; the coils alone would need a new design.
- **It reopens locked decisions:** `CLAUDE.md` §1 lists shielding with active cancellation as a founding principle, and §4.3 fixes the layers. The low-frequency magnetic target (35 to 45 dB) would go. The radio target would stay.
- **Pro is separate.** Its strong magnetic coil is a different case, not studied here. If both models must share one shell, keep the 0.5 mm of space.
- Production cost is unknown: `NP-COST-001` has no line for any shield layer.

## 7. How sure I am

| Finding | Confidence |
|---|---|
| Mu-metal and coils do little for the EEG at home | High. It would take a field and lead loop far worse than typical to change it |
| Removing the shield barely helps heat | High for the direction, medium for the tenths |
| The weight saved | Medium to high; nothing has been weighed |
| The electric shield is worth having | Medium. The physics is firm, the size is not |
| How well the open bowl shields | Low. A sketch for EMC to check |

**My lead loop is cautious.** The project already asks for at most 2 cm² (`REQ-NET-13`); I used 10. If the net meets that, magnetic hum is five times lower still.

Ranges assumed, p50 and p95: home field 0.1 and 0.5 µT; lead loop 10 and 25 cm²; electric field 5 and 50 V/m [2], raised 3 and 8 times at the head; contact 20 and 60 kΩ; coil power 0.3 and 1 W. Reductions, middle and spread: lead guard 25 ± 6 dB, shell and cloth 20 ± 6 dB, mu-metal and coils 9 ± 4 dB.

**Not reviewed by EMC, Safety or Regulatory.**

[1] German Federal Office for Radiation Protection, [household appliances](https://www.bfs.de/EN/topics/emf/lff/application/household-electrical/household-electrical.html): 0.01 to 7 µT at 30 cm.
[2] [IARC monograph](https://publications.iarc.who.int/_publications/media/download/2596/8a0090bad0dd0e251416d84a6f22b733f7c45d97.pdf), read as a search extract: 1 to 20 V/m in the middle of a room, a few hundred near appliances and cables.
[3] Listed prices: [Faraday Fiber](https://faradayfiber.com/collections/faraday-tent-1), [FaradayLabz](https://faradaylabz.com/products/canopy). Sellers' shielding claims were not checked.
[4] [QuSpin compact room](https://quspin.com/a-small-low-cost-magnetically-shielded-room/), about $150,000; larger rooms about $1 million.

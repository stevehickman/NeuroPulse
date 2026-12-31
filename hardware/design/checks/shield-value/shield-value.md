# Is the EMF shield worth having? Cost and benefit, layer by layer

**Working draft, 2026-12-31. Calculated, nothing measured. It changes no layer, limit or decision.**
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

**Recommendation:** keep the electric part. Plan the home helmet without the mu-metal and coils, subject to one bench test (§6).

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
- Vents become possible without mu-metal. They would gain about another 0.4 °C, but let in water, dust and light. This is a rough chimney estimate.
- **No protocol changes from "too hot" to "allowed".** Cassano is still over 42 °C in a 30 °C room.

## 5. Alternatives

You asked for alternatives if the benefit and the heat saving were both significant. They are not, for either part. These are still the better ways to spend effort on a clean EEG:

| Option | Heat | Weight | What it does |
|---|---|---|---|
| **Keep each lead beside its reference lead**, so the loop is small | None | About 0 | Halving the loop halves magnetic pickup, about what the mu-metal gives low on the head |
| **Keep the guard on every lead** | None | Already counted | The main defence against electric hum |
| **Digital filter at 60 or 50 Hz** | None | 0 | Removes steady mains hum of both kinds |
| **Hum check at the start of a session** | None | 0 | The app says "move away from the appliance". Covers the rare bad spot |
| Mu-metal at half thickness | About the same | Saves about 88 g | Up to 6 dB less shielding. A middle way with little point if the benefit is this small |

## 6. What dropping the magnetic part would involve

- **One test could reverse this.** The medical electrical safety standard lists a 30 A/m magnetic field test. Whether the EEG passes without mu-metal is open (`OI-BIBEMF-04`, which gates removal). At that field I expect about 40 µV of hum. It is a steady tone that a filter should remove, but nobody has shown it. I found no exemption for this test.
- **Test it cheaply first:** EEG board, leads on a dummy head, a field coil, with and without a sheet of mu-metal. The lab coil and sensor are already in the budget.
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

Ranges assumed, p50 and p95: home field 0.1 and 0.5 µT; lead loop 10 and 25 cm²; electric field 5 and 50 V/m [2], raised 3 and 8 times at the head; contact 20 and 60 kΩ; coil power 0.3 and 1 W. Reductions, middle and spread: lead guard 25 ± 6 dB, shell and cloth 20 ± 6 dB, mu-metal and coils 9 ± 4 dB.

**Not reviewed by EMC, Safety or Regulatory.**

[1] German Federal Office for Radiation Protection, [household appliances](https://www.bfs.de/EN/topics/emf/lff/application/household-electrical/household-electrical.html): 0.01 to 7 µT at 30 cm.
[2] [IARC monograph](https://publications.iarc.who.int/_publications/media/download/2596/8a0090bad0dd0e251416d84a6f22b733f7c45d97.pdf), read as a search extract: 1 to 20 V/m in the middle of a room, a few hundred near appliances and cables.

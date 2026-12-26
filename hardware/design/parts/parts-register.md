# Parts register: T1 helmet, accessories and module tester

**Status:** Working design input. Not a controlled document. A candidate is not a selection, and nothing here is approved or ordered.

**Date:** 2026-12-26

**Register:** [parts-register.csv](parts-register.csv)

**Check:** `bun hardware/design/parts/parts-register.ts --check`

**Basis:** 35 tiles on seven controller boards ([tiles.json](../cad/large/tiles.json)), nine EEG sites on two amplifiers, and the 64-pin safety processor ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8)

## 1. Counts

A row is one kind of part, not one piece. A few rows are sets, for example a board's small resistors and capacitors.

| Group | Decided | Candidate | No candidate | Undesigned | Rows |
|---|---|---|---|---|---|
| T1 helmet and box | 3 | 108 | 40 | 73 | 224 |
| T1 accessories and options | 0 | 1 | 3 | 5 | 9 |
| Not fitted on T1 | 0 | 2 | 0 | 1 | 3 |
| Module testers | 0 | 4 | 7 | 5 | 16 |
| T2 reserved | 0 | 3 | 6 | 6 | 15 |
| **All** | 3 | 118 | 56 | 90 | 267 |

Of the 118 rows with a candidate, the leading one is rated GOOD on 69, POSSIBLE on 41 and LEAD on 8.
19 of them have no alternative. 16 rows have no quantity, because no source sets one.

Ratings come from the two candidate files. Only 26 mechanical rows were read on a maker's page; the other mechanical ratings rest on search results.

## 2. How to read the register

| Status | Meaning |
|---|---|
| Decided | The part, or its dimensioned form, is settled in a document or by the principal |
| Candidate | A part or material was found and at least one row in the candidate files does not fail |
| No candidate | A bought part is needed and none has been found, or nobody has looked |
| Undesigned | Made to our own design, and no drawing or schematic exists. A material or maker may be listed |

- **Candidate rows** read as file and slot. `E T-U4` is slot T-U4 in [electronic-candidates.csv](electronic-candidates.csv); `M K-SKT` is slot K-SKT in [mechanical-candidates.csv](mechanical-candidates.csv). The part name picks the row, and the check fails if either changes.
- **Quantities** are per helmet, box contents included. Testers, accessories and T2 parts show 0, with their own count in the basis column.
- **Tile parts** use a reference build in which all 35 tiles are T1-A. No document sets how many are T1-A, T1-C or blanking plugs.
- **"Allowance"** in a quantity or package comes from the board outline study, not from a schematic.
- **Mass** stands on one row for each group of parts. The rows add up to the 3.6 kg worn total in [mechanical.md](../interfaces/mechanical.md) §6.
- **has_id** follows [module-id.md](../test/module-id.md) and decisions G2-6 to G2-11 in PROGRAM_PLAN.md §8. "Recommended" is left only on the controller boards and T2 parts. The EEG net and nasal probe IDs wait for a privacy ruling.

## 3. Parts with no candidate

| Where | Parts |
|---|---|
| Tile | 1064 nm LED; scalp-facing temperature sensor |
| Controller board | Over-temperature test pulls and tap buffer |
| Shell | Insulating overwrap for the heat spreader; status lights |
| Node and EEG board | Fluxgate converter; node-to-EEG connector; return-electrode and guard amplifier; low-noise regulator; clock |
| EEG net | Electrode gel tips |
| Hub, safety | Hub temperature sensor |
| Hub, other | Crystal; antenna; motion sensor; rear switch; vibration amplifier; nasal light driver; heart and nasal sensor amplifiers; status light driver; fan connector; air filter |
| Goggles | Red and near-infrared micro-LEDs (searched, none found); tint-changing lens; guard lanyard |
| Audio cups | Planar driver; bone-conduction element; microphone |
| Nasal probe | Both emitters; photodiode; reference light; sleeve reader |
| Ear clip | Heart sensor light and photodiode; gel pad |
| Accessories and box | Plug identity memory; vibration actuator; charger; brush; cloths and humidity card; dial grease kit |
| Module testers | Controller; limited supply and VLED clamp; lights and button; Bluetooth radio (G2-9); input protection; depot 24 V supply; depot light detector |
| T2 | Cap connector; neck gel pad, cable and current source; TMS energy store and driver; TMS cable |

Only the two goggle micro-LEDs were searched for and not found. The other parts have no slot in either candidate file.

**The safety circuits now have candidates** ([safety-circuits.md](../interfaces/safety-circuits.md)). A candidate part is not a reviewed circuit: Safety has seen none of them. The second supply cut and output senses also need the decision of 2026-09-25 reopened. The clamp on the 3.3 V safety rail and the goggle sensor supply have no candidate and no row yet. The scalp-facing temperature sensor and the hub temperature sensor are the safety parts still missing.

## 4. Undesigned parts

| Where | Parts |
|---|---|
| Tile | Body; heat post; carrier plate; light board; driver board; small parts; blanking plug and its insert |
| Inner bowl | Bowl; socket pocket; clamp plates; levers |
| Controllers | Boards; tails; small parts |
| Outer bowl | Shell; post inserts; latch wiring; fluxgate mount; coils and formers; coil wiring; temple light wiring |
| Rear | Node board; rear boss housing; EEG amplifier board; EEG input network; node capacitors |
| EEG net | Electrode holder; mesh or struts; plug board |
| Hub | Board; boost switches and coil; debug header; housing; shell mount; dock pads; fan door; heatsink; port covers |
| Fit | Lace channel; forehead bridge; wings; side pads; chin or neck strap |
| Goggles | Rim; arm; joint to the helmet; lens; shades; rim guard; board; cable |
| Audio cups | Body; mesh frame; mount; arm; isolator; cable |
| Nasal probe | Tip; tip board; Y-junction; depth stops; cable |
| Ear clip | Body; contacts; sensor board; cable |
| Pads and vibration | Stimulation lead; pad type mark; vibration pad body |
| Box and accessories | Case; spare covers; hydration caps; chiller; ice pack |
| Module testers | Board; sensor stage; housing; reference plug; depot light box |
| T1-B and T2 | T1-B tile; laser tile; tACS driver; 21-channel cap; neck module; TMS coil; TMS window |

## 5. Where documents and parts disagree

### In the design files, but in no NP-ART-001 row

| Part | Comment |
|---|---|
| EEG net with its electrodes, plug and leads | New with the soft net. NP-ART-001 covers electrodes only as tile parts |
| EEG amplifier board; goggle board; nasal, ear clip and plug boards | NP-ART-001 lists only the tile, controller, hub and node boards |
| Heat spreader, heat posts, inserts and pads | `OI-SINK-01`, `OI-SINK-12` |
| Module tester, owner and depot versions | New with G2-5 |
| Side pads, chin or neck strap, goggle joint, hub mount | [mechanical.md](../interfaces/mechanical.md) needs them; no controlled document designs them |

### In a document, but without a home in the design

| Part | Comment |
|---|---|
| T1-B tile, electrode pod, hydration caps, gel tips | Written for electrodes in the tiles, which the soft net replaces |
| Shell port cover anchors | The CAD list has three. [D-mechanical.md](../review/D-mechanical.md) §1.5 lists shell cover posts as retired |
| Motion sensor | One mention, in [electrical.md](../interfaces/electrical.md) §7 |
| Hub air filter | In the maintenance document, not in the hub tooling document |
| Chiller and ice pack | In NP-ART-001 only. Neither has an ID entry or a bench row |

### Counts and names that differ

| Item | One source | Another | Register uses |
|---|---|---|---|
| Controller boards | 18 in the documents | 7 in the layout | 7 |
| Tiles and sockets | About 80 | 35 | 35 |
| Socket contacts | 19 in NP-ART-001 A3 | 20 in the pinout | 20 |
| Tail conductors | 13 in the controlled documents (branch `main-9pbu0f`) | 14 in [nets.csv](../interfaces/nets.csv) and the board outlines, after G2-3 | 14 |
| Rear connector contacts | Earlier drafts said 58, 65 or 66 | 68, itemised in safety-circuits.md §11 | 68 |
| Ear clip body | 1 in the CAD list | 1 for each ear in the clip document | 2 |
| Nasal lines in nets.csv | One reference light, one temperature line | One of each in both tips in the outlines | 2 |

### Missing from the hub outline's parts list

These are in the electrical interfaces or candidate files, but were given no area. The hub board has nothing spare.

- Two differential I2C transceivers
- Stimulation output disconnect
- Goggle current limits, one per side, now proposed on the hub
- Auxiliary feed switch, the nasal and latch comparators, and the nasal light switch
- Stop latch, over-voltage cut, cable-present comparator, and the contact check switches, which are the largest (10.3 × 7.5 mm each)
- Status light driver
- Motion sensor, if it is wanted

### Parts with no bench row

32 T1 rows have none. The ones that matter most are the **eye-open sensor**, which is one of three eye-safety layers, the **scalp-facing temperature sensor**, and the **heat spreader, posts and pads**, which the 42 °C limit rests on. The forehead bridge, wings and goggle joint have none either.

## 6. Single-source and long-lead risks

Only risks that a source states, or that the candidate files show directly.

| Part | Risk | Source |
|---|---|---|
| EEG amplifier ADS1299 | Single source, and its supply life is in question | `OI-EEGNET-29` |
| 808 to 830 nm LED | One candidate left that does not fail, on paper only | [electronic-candidates.md](electronic-candidates.md) §2.1 |
| Optical window bonding | No supplier selected. Stated lead time is 8 weeks from selection, before a 200-cycle test | RISK-04 in `docs/status/pending-decisions.md` |
| Controller boards in the inner bowl | No supplier category exists for boards bonded into a moulded bowl | `OI-SHELL2-04` |
| Palladium-coated polyester | No seller found; only custom coating | [mechanical-candidates.md](mechanical-candidates.md) §2.4 |
| Mu-metal in one piece | Stock foil is too narrow; it needs a formed bowl | mechanical-candidates.md §3 |
| Tile socket contact | No contact read meets the whole requirement. The candidate needs one contact height and a wider pitch | `OI-SHELL2-12`, mechanical-candidates.md §2.1 |
| Heat spreader film | No maker gives an upper electrical figure, so its effect on shielding is not shown | `OI-SINK-11` |
| Outer bowl | No maker has confirmed the rim surface finish | RISK-20, NP-ART-001 §3.2 |
| Shell mould features | A feature added after the first cut costs a stated 6 to 8 weeks. The shell document says that this figure has no derivation | NP-TOOL-SHELL-002 |

The 1.8 V converter, the controller's AND gate, the goggle seat sensor, and several safety parts (enable buffer, supply switches, store charger, contact check amplifier and switch) have no second maker opened. The logic gates and the sensor look ordinary to replace. The contact check switch does not: it must block up to 200 V while unpowered.

## 7. What this register does not settle

- **The mix of tile types.** It changes the LED, regulator and blanking plug counts.
- **33 tiles instead of 35,** if the ear notch is cut.
- **The energy store's cell count,** until its voltage is stated (`OI-PWRSRC-11`).
- **Fluxgate stations and wires** (`OI-EMCCAV-11`).
- **Small parts.** Their values and counts follow the schematics.

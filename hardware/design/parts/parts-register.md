# Parts register: T1 helmet, accessories and module tester

**Status:** Working design input. Not a controlled document. A candidate is not a selection, and nothing here is approved or ordered.

**Date:** 2026-12-29

**Register:** [parts-register.csv](parts-register.csv)

**Check:** `bun hardware/design/parts/parts-register.ts --check`

**Basis:** one shell, 34 sockets on seven controller boards with 20 tiles and 14 blanks as standard ([board-envelopes.json](../interfaces/board-envelopes.json), [structure.md](../structure/structure.md)), electronics split into a head board and an off-head unit ([split-architecture.md](../interfaces/split-architecture.md)), nine EEG sites on two amplifiers, and the 64-pin safety processor ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8)

## 1. Counts

A row is one kind of part, not one piece. A few rows are sets, for example a board's small resistors and capacitors.

| Group | Decided | Candidate | No candidate | Undesigned | Rows |
|---|---|---|---|---|---|
| T1 helmet and box | 3 | 113 | 45 | 79 | 240 |
| T1 accessories and options | 0 | 1 | 3 | 7 | 11 |
| Not fitted on T1 | 0 | 12 | 1 | 10 | 23 |
| Module testers | 0 | 4 | 7 | 5 | 16 |
| T2 reserved | 0 | 3 | 6 | 6 | 15 |
| **All** | 3 | 133 | 62 | 107 | 305 |

Of the 133 rows with a candidate, the leading one is rated GOOD on 81, POSSIBLE on 42 and LEAD on 10.
30 of them have no alternative. 12 rows have no quantity, because no source sets one.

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
- **Tile parts** count 20 tiles, all T1-A as a reference build. No document sets how many are T1-C. **Socket parts** count all 34 sockets, because every socket is wired and can take a tile.
- **"Not fitted"** also holds the two-bowl parts that the one shell removed: inner bowl, clamps, latches, rim bead and blind connector. They return only with the fallback design.
- **"T1 option"** holds the support arm. It is a fallback and not part of the product.
- **"Allowance"** in a quantity or package comes from the board outline study, not from a schematic.
- **Mass** stands on one row for each group of parts. The rows add up to the 2.15 kg worn total in [mechanical.md](../interfaces/mechanical.md) §6. That is 2,100 g of listed parts, plus 59 g of small parts found missing by [lighter-2.md](../lighter-2/lighter-2.md) §2, less 6 g listed twice. The off-head unit, about 130 g, and its cable are not in it.
- **has_id** follows [module-id.md](../test/module-id.md) and decisions G2-6 to G2-11 in PROGRAM_PLAN.md §8. "Recommended" is left only on the controller boards and T2 parts. The EEG net and nasal probe IDs wait for a privacy ruling.

## 3. Parts with no candidate

| Where | Parts |
|---|---|
| Tile | 1064 nm LED; scalp-facing temperature sensor; cap spring of the heat post (specified, none in stock) |
| Controller board | Over-temperature test pulls and tap buffer |
| Shell | Insulating overwrap for the heat spreader; status lights |
| Node and EEG board | Fluxgate converter; node-to-EEG connector; return-electrode and guard amplifier; low-noise regulator; clock |
| EEG net | Electrode gel tips |
| Wiring node | Flex and connector to the head board |
| Head board | 5 V converter for the AUX feed; separate regulator for the safety rail; crystal; motion sensor; run control; vibration amplifier; nasal light driver; heart and nasal sensor amplifiers; status light driver |
| Off-head unit | Temperature sensor and comparator; antenna; fan connector; air filter |
| Goggles | Red and near-infrared micro-LEDs (searched, none found); tint-changing lens; guard lanyard |
| Audio cups | Planar driver; bone-conduction element; microphone |
| Nasal probe | Both emitters; photodiode; reference light; sleeve reader |
| Ear clip | Heart sensor light and photodiode; gel pad |
| Accessories and box | Plug identity memory; vibration actuator; charger; brush; cloths and humidity card; dial grease kit |
| Module testers | Controller; limited supply and VLED clamp; lights and button; Bluetooth radio (G2-9); input protection; depot 24 V supply; depot light detector |
| T2 | Cap connector; neck gel pad, cable and current source; TMS energy store and driver; TMS cable |

Only the two goggle micro-LEDs and the cap spring were searched for and not found. The other parts have no slot in either candidate file.

**The safety circuits now have candidates** ([safety-circuits.md](../interfaces/safety-circuits.md)). A candidate part is not a reviewed circuit: Safety has seen none of them. The second supply cut and output senses also need the decision of 2026-09-25 reopened. The clamp on the 3.3 V safety rail and the goggle sensor supply have no candidate and no row yet. **Safety parts still missing:** the scalp-facing temperature sensor, the off-head temperature sensor, the safety rail's own regulator and the AUX converter.

## 4. Undesigned parts

| Where | Parts |
|---|---|
| Tile | Body; heat post; catch leaf; carrier plate; light board; driver board; small parts; blank and its insert |
| Socket frame | Frame; socket pocket; contact spacer; edge trim |
| Controllers | Boards; tails; small parts |
| Shell | Shell; insulating film; finish and labels; post inserts; hang point; filter plate; fluxgate mount; coils and formers; coil wiring; temple light wiring |
| Rear | Node board; EEG amplifier board; EEG input network; node capacitors |
| EEG net | Electrode holder; mesh or struts; plug board |
| Head board | Board; debug header; cover and fixing; shield lid; AUX test supply and discharges; hold-up capacitor; dock pads; port covers |
| Head cable and off-head unit | Cable; board; boost switches and coil; 3.3 V supply and output switch; housing; belt clip; fan door; heat plate |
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
| Off-head unit and its board; head cable and connectors; socket frame; tile catch; hang point | New with the one-shell and split decisions of 2026-12-26 |
| Support arm | An option; no controlled document mentions it |
| Heat spreader, heat posts, inserts and pads | `OI-SINK-01`, `OI-SINK-12` |
| Module tester, owner and depot versions | New with G2-5 |
| Side pads, chin or neck strap, goggle joint, head-board fixing | [mechanical.md](../interfaces/mechanical.md) needs them; no controlled document designs them |

### In a document, but without a home in the design

| Part | Comment |
|---|---|
| T1-B tile, electrode pod, hydration caps, gel tips | Written for electrodes in the tiles, which the soft net replaces |
| Shell port cover anchors | The CAD list has three. [D-mechanical.md](../review/D-mechanical.md) §1.5 lists shell cover posts as retired |
| Motion sensor | One mention, in [electrical.md](../interfaces/electrical.md) §7 |
| Air filter of the off-head unit | In the maintenance document, not in the hub tooling document |
| Inner bowl, clamps, latches, rim bead, blind connector | In NP-TOOL-SHELL2-001 and NP-DRV-SHELL-002. The one shell has none of them |
| Chiller and ice pack | In NP-ART-001 only. Neither has an ID entry or a bench row |

### Counts and names that differ

| Item | One source | Another | Register uses |
|---|---|---|---|
| Controller boards | 18 in the documents | 7 in the layout | 7 |
| Sockets | About 80 | 34 ([layout34.md](../layout34/layout34.md)); 35 in the two-bowl layout | 34 |
| Tiles as standard | One in every socket | 20, with 14 blanks | 20 |
| Contact rows | Two at 2.00 mm in the documents | Three at 2.54 mm in [structure.json](../structure/structure.json) | Three |
| Socket contacts | 19 in NP-ART-001 A3 | 20 in the pinout | 20 |
| Tail conductors | 13 in the controlled documents | 14 in [nets.csv](../interfaces/nets.csv) and the board outlines, after G2-3 | 14 |
| Conductors from node to head board | Earlier drafts said 58, 65 or 66 | 68, itemised in safety-circuits.md §11, now a flex | 68 |
| Head end of the cable | 87 g in structure.md | About 95 g in split-architecture.md §6.1 | 87, so that the total matches structure.md |
| Ear clip body | 1 in the CAD list | 1 for each ear in the clip document | 2 |
| Nasal lines in nets.csv | One reference light, one temperature line | One of each in both tips in the outlines | 2 |

### Parts with no bench row

**Every T1 row but three now has a bench row.** Two are the insulating film inside the shell (PR-0302) and the outside finish and labels (PR-0303), added on 2026-12-29 because no list held them. The third is the room sensor (PR-0304), approved on 2026-11-29 and left out until 2026-12-31. The first version had 32 without one, among them the eye-open sensor. Rows were added to the [bench matrix](../test/bench-matrix.md) for them, and for the head cable, the off-head unit, the frame, the catch, the detachable goggles and ear cups, and the optional support arm.

- **A bench row is not a test that can pass.** The scalp-facing sensor (A19), the motion sensor (D17) and three of the fit parts (B35) are still not designed, and many rows have no limit.
- **Rows still without a test** are not T1 parts: spares of the two-bowl design, footprints not fitted, five accessories and three T2 parts.

## 6. Single-source and long-lead risks

Only risks that a source states, or that the candidate files show directly.

| Part | Risk | Source |
|---|---|---|
| EEG amplifier ADS1299 | Single source, and its supply life is in question | `OI-EEGNET-29` |
| 808 to 830 nm LED | One maker, Luminus. It sells one light group, and no voltage group can be ordered, so a lot may arrive at the worst figures | [tile.md](../tile/tile.md) §2; `OI-LED-06` |
| Cap spring of the heat post | No stock part; made to order | [structure.md](../structure/structure.md) §4 |
| Optical window bonding | No supplier selected. Stated lead time is 8 weeks from selection, before a 200-cycle test | RISK-04 in `docs/status/pending-decisions.md` |
| Head cable connector | One family found with enough contacts, and its maker's page was not opened | split-architecture.md §4.3 |
| Palladium-coated polyester | No seller found; only custom coating | [mechanical-candidates.md](mechanical-candidates.md) §2.4 |
| Mu-metal in one piece | Stock foil is too narrow; it needs a formed bowl | mechanical-candidates.md §3 |
| Tile socket contact | No contact read meets the whole requirement. The candidate needs one contact height and a wider pitch | `OI-SHELL2-12`, mechanical-candidates.md §2.1 |
| Heat spreader film | No maker gives an upper electrical figure, so its effect on shielding is not shown | `OI-SINK-11` |
| Shell mould features | A feature added after the first cut costs a stated 6 to 8 weeks. The shell document says that this figure has no derivation | NP-TOOL-SHELL-002 |

The 1.8 V converter, the controller's AND gate, the goggle seat sensor, and several safety parts (enable buffer, supply switches, store charger, contact check amplifier and switch) have no second maker opened. The logic gates and the sensor look ordinary to replace. The contact check switch does not: it must block up to 200 V while unpowered.

## 7. What this register does not settle

- **The mix of tile types.** It changes the LED and regulator counts. The register counts 20 T1-A tiles: 560 near-infrared and 480 red LEDs, spares not counted.
- **Which board carries the storage,** head or off-head. The register follows the recommendation: head.
- **Whether the goggles and ear cups detach** (D27): decided 2026-12-31, they do, as the register assumed.
- **How many head cables are in the box.**
- **The energy store's cell count,** until its voltage is stated (`OI-PWRSRC-11`).
- **Fluxgate stations and wires** (`OI-EMCCAV-11`).
- **Small parts.** Their values and counts follow the schematics.

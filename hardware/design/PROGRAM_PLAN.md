# NeurOne hardware design: program plan

**Status: approved by the principal on 2026-12-25, scope T1 first. Phases 1 and 2 are done; the independent check is `review/check.md`. Gate 1 passed on 2026-12-26; Phase 3 is running and stops at Gate 2.**

**One coordinating session since 2026-12-26.** The cloud and local sessions were merged into the cloud one. The cloud's separate plan is retired in favour of this one.

Written 2026-12-25 against `origin/main` at `b24d0dc0c`. This is a working file, not a controlled document.

## 1. What this plan produces

For each circuit board: a schematic, a parts list, a layout, a design-rule report and fabrication files.
For each mechanical part: a 3D model (STEP), a dimensioned drawing (PDF, DXF) and an entry in one helmet assembly.
Across everything: one parts list, one set of interface definitions, a fit report, and a list of what is still open.

**These will be engineering drafts, not release-for-tooling files.** Before money is spent on boards or
tooling they need a qualified electronics engineer and mechanical engineer, supplier data, and the bench
results in section 7. Nothing in this plan orders parts, contacts suppliers or commits to a price.

## 2. Where things stand

| Area | What exists | What is missing |
|---|---|---|
| Circuit boards | Interface contracts, block lists, some part numbers and values | Every schematic and layout. No EDA file was found in the repo |
| CAD | A head scan (`cad/HelmetScan.3dm`), a measured inner surface (`hardware/np_helmet_surface.json`), a parts inventory (`cad/CAD_PARTS_LIST.md`) | Every part model. No STEP, STL or DXF file was found |
| Parts list | Mechanical inventory; `NP-ART-001` lists 27 artifacts | Any line-item list of components |
| Baselined specs | The hub enclosure only (`NP-TOOL-HUB-001`) | Most other artifacts are drafts with no dimensions, or have no spec |
| Tools on this Mac | Docker (not running when checked), Python, Java | KiCad, a CAD kernel and a circuit simulator |

### The documentation review

All six review sessions have finished. Their notes are in `hardware/design/review/`, about 450 KB in all, each entry
cited to its source document, with contradictions, blocking open items and gaps listed at the end.

| Notes | Not covered |
|---|---|
| `A` hub, power, safety | Hub firmware document searched, not read in full; airflow studies not opened |
| `B` tiles and sockets | T2-D laser tile and T1-B emitter count are not defined in its sources |
| `C` cluster controllers, wiring | Documents that `NP-DRV-SHELL-002` §13 points to |
| `D` shell, enclosure, goggles | Drawings inside the lens Word file; the raw head scan |
| `E` EEG | No ADS1299 bench data exists to read |
| `F` accessories, T2 | 1170 nm laser |

"Finished" is each session's own report. The sessions spot-checked their figures; I have confirmed only the
items marked "confirmed" below. Phase 1 closes these gaps and checks the notes independently.

## 3. Problems already found that shape the plan

These come from the review notes. Unless marked "confirmed", I have not checked them against the source a second time.

### Could change the whole design

1. **The 80 tiles do not fit where the socket map puts them (confirmed).** Tiles are 40 mm wide and the rule is
   40 mm between centres (`PACK-1`). In `np_socket_map_v1.json` the closest centres are 19.3 mm apart (sockets 76
   and 80), the median nearest distance is 32.1 mm, and 77 of 80 are under 39 mm. The map marks its positions
   provisional, so this shows the map is unusable for placement, not that 80 tiles can never fit.
2. **80 tiles of 40 mm do not fit this helmet's inner face.** Session G1 measured 760 cm² ± 46 above the real edge, room for at most 54
   tiles by area and fewer once packed; 80 need 1,109 cm². My own rough recalculation from the older scan grid gives 871 cm², also too
   small. My earlier figure of 1,190 cm² was wrong: it counted places with no helmet. The documents' 1,370 cm² has no traceable source.
3. **There is no agreed helmet surface.** All of this rests on one scan of another maker's helmet, with a scale known to about 2 %.
   It is also not certain which end of the scan is the front. **Set aside 2026-12-25, at the principal's direction:** the design now starts from an
   idealized large shape made from head surveys only, 216 × 170 × 146 mm inside ([large-shape-report.md](cad/large/large-shape-report.md)). It holds 35 tiles with spare room.
4. **The dome needs a graphite heat spreader that no parts list or shell stack includes** (`OI-SINK-01`), and
   whether the outer shape moves inward by 3 mm is waiting on you (`OI-SINK-10`).

### Head fit (added 2026-12-25)

**Requirement from the principal:** the helmet fits at least 75 % of adult heads; it may be made larger if it does not.
Size and shape must also be judged by what they do to each modality.

Session G3's result, for the present shell (`checks/headfit-report.md`). Calculated from published head sizes; no head was measured.

| Meaning of "fits" | Adults, six groups pooled | 75 % met? | Worst group |
|---|---:|---|---|
| The head goes in | 98 % | Yes | US Army men, 92 % |
| Also inside the stated size range and front-to-back adjustment | 83 % | Pooled only | Chinese women, 40 % |
| Also with the gaps at the sides taken up | 26 % | No | US civilian women, 6 % |
| Eight T1 EEG sites within pod reach | 88 % | Yes | US Army men, 82 % |
| The same plus Oz, which the seizure cut-off needs | 20 % | No | Chinese women, 0 % |
| Most of the tile area within 12 mm | 4 % | No | US civilian women, 0 % |

- **The shell is slightly short and too wide.** Making it larger all round makes the fit looser.
- **Best single size tested:** about 4 % longer and 6 % narrower. Everyone gets in and the tiles sit closer, but Oz gets harder to reach.
- **Best fit tested:** two head-shaped sizes. That reopens the one-size decision (CLAUDE.md §4.4).
- **"Goes in" is not secure for men.** If the real helmet is about 10 mm shorter inside than the scan shows, only about half of US Army
  men get in. Measuring the inside with calipers settles it.

### Safety

5. **Safety-processor pins are double-booked (confirmed in the code; now `OI-SWCI-58`).** The four contact-impedance inputs are on PA4 to
   PA7, which are also the link to the main processor. They are marked provisional (`OI-SWCI-34`), with no record of the clash.
6. **The light-therapy permit signal had no wire: settled 2026-12-26 (the principal, `OI-HUB-C25`).** Each cluster switch needs
   `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`; the 12-pin cluster cable listed only `SAFE_EN[n]`. A 13th conductor now carries the permit
   (13 pins per cable, 234 at the hub, 260 at 20 positions), and the hub drives `SAFE_EN[n]`. The schematic is still owed (`OI-HUB-C22`).
7. **Patient isolation, leakage, electrode surge protection and loss of USB-C power are not designed.**
8. **The latch interlock** that blocks stimulation until all four latches close has no electrical owner.
9. **The T1 stimulation pad's safety note may be reversed** on whether a larger or smaller pad is the unsafe
   direction. Electrical and Safety should confirm before a pad tolerance is set.

### Parts and circuits not settled

10. **Light source:** no 660 or 808 nm emitter is selected (`OI-HEXTILE-02`). No 808 nm part examined both fits and is in band.
11. **Tile circuits:** the photodiode may not respond at 660 or 808 nm (`OI-HEXTILE-26`), the driver type has no ruling
    (`OI-HEXTILE-27`), and a scalp-facing temperature sensor has a mould pocket but no part or contact.
12. **EEG:** the ADS1299's supply life is in question (`OI-EEGNET-29`). T1 has eight channels but needs nine sites once Oz is
    counted. Pods have ±12 mm of travel and the head-size spread needs 15.9 mm.
13. **Main processor:** the package is provisional and the firmware is not ported (`OI-FWHUB-55`, `OI-FWHUB-56`).
14. **Heat:** a T1 peak of 45 to 50 W electrical, but 37.5 W thermally allowed when spread out and 15.8 W over six tiles
    (`OI-THCOOL-21`). Heat from the 18 controllers is not budgeted.
15. **No board has an outline or height limit:** hub, cluster controller and wiring node.
16. **No document owns the hub-side accessory circuits,** and most accessories have no connector or pinout.
17. **Missing specs:** temporal wing, cluster clamp, T1 pad, fit frame, goggles-to-helmet mounting, head-borne mass.
    The TMS coil (`OI-PWR-02`, `OI-PWRTH-01`) and 21-channel cap (`OI-TCAP-01`) are blocked, both T2.
18. **Documents disagree** on many points, including controller count, socket contacts (19 or 20), T2 peak power and the
    wire count at the rear connector. The notes list them all; Phase 3 turns them into one list with recommended answers.

## 4. How the work is split so sessions do not run out of room

- **One session, one deliverable, at most about 200 KB of source text.** The reviews stopped early at first because a setting made
  each session's memory too small. With that fixed, all six finished.
- **Read in slices** of at most 200 lines or 8 KB, and write notes to disk after every section.
- **Later sessions read the notes and interface files**, not the source documents. They open a source only to check one cited line.
- **At most three sessions at once.** Earlier large batches used up the shared 5-hour usage window.
- **Two sessions never edit the same file.** Every session can be restarted from what it saved.
- **I check each deliverable** (files open, checks rerun, figures traced to a source) before the next phase uses it.
- **Project rules apply throughout:** the safety processor owns every stimulation enable line; no invented
  requirement (§18); every unjustified value gets a register row (§19); cost figures go through `NP-COST-001`.

## 5. Phases and sub-sessions

Session counts are estimates and will move once the review is finished. "T2" marks sessions that drop out if you choose T1 first.

### Phase 1: close out the review (5 sessions, reading only)

| ID | Work | Output in `review/` |
|---|---|---|
| R1 | EMF shielding, cancellation coils, cavity, heat spreader | `G1` |
| R2 | Risk registers: hazards that constrain a board or part | `G2` |
| R3 | 1170 nm laser and the enclosure side of TMS (T2) | `G3` |
| R4 | Status logs: confirm every blocker in the notes is still open; list items missing from the logs | `G4` |
| R5 | Independent check: sample figures in all six notes against the sources, and reconcile the notes with each other | `check.md` |

### Phase 2: does the array fit, and does it fit heads? (4 sessions, can run alongside Phase 1)

This moved to the front because every tile, socket, controller and shell part depends on it. It uses data already in the
repo and needs nothing installed.

| ID | Work | Output |
|---|---|---|
| G1 | Fit a surface to the scan, state its uncertainty, and offset it to the tile and socket planes | `cad/skeleton/` |
| G3 | Heads: published size and shape data for several adult populations, both sexes. Gap at every tile and EEG site, for several shell sizes and shapes. Check the 75 % requirement | `checks/headfit-report.md` |
| G4 | Contact: what each modality needs (touching, near, or no contact), what the gap costs it, and four ways to build it, from one hard shell to a flexible inner layer inside a hard shell | `checks/coupling-report.md` |
| G2 | Pack 40 mm tiles on the surface, with real edges and keep-outs, for each shell size that G3 leaves open. Runs after G1 and G3 | Fit report, proposed socket map |

**Gate 1, your review:** if 80 do not fit, I bring options, such as fewer tiles, a smaller tile, a mixed size or a larger
shell, each with its effect on dose, EEG sites, head fit, cost documents and schedule. You also choose how the parts that must
touch the scalp are held there (decision 7).

### Phase 3: parts, interfaces and board envelopes (about 9 sessions)

| ID | Work | Output |
|---|---|---|
| P1 | One parts register: every board, component, mechanical part, cable and fastener, with quantity and source | `parts/parts-register.csv` |
| P2 | Electronic part candidates against current datasheets, two or more per slot where possible | `parts/electronic-candidates.md` |
| P3 | Connector, socket contact, magnet, spring, gasket and material candidates | `parts/mechanical-candidates.md` |
| P4 | Electrical interfaces: every connector, pinout, voltage, current, bus address, and who owns each accessory circuit | `interfaces/electrical.md` |
| P5 | Mechanical interfaces: every mating face, datum, envelope and tolerance | `interfaces/mechanical.md` |
| P6 | Contradictions and blockers, each with a recommended answer | `interfaces/decisions-needed.md` |
| P7 | Radial stack: tile, socket, controller, wiring, shielding, heat spreader and shell, with tolerances | Stack report |
| P8 | Outline and height limit for every board | `interfaces/board-envelopes.md` |
| P9 | Module ID for every part that needs one, the module tester, and a test-bench matrix covering every piece of hardware, with the test access each board must provide. Added 2026-12-26 at the principal's request; scope in [test/scope.md](test/scope.md) | `test/module-id.md`, `test/module-tester.md`, `test/bench-matrix.md` |

**Gate 2, your review:** settle the contradictions, and accept or change each provisional value.

### Phase 4: schematics (about 9 sessions for T1, 4 more for T2)

| ID | Board | Can it be finished? |
|---|---|---|
| S1 | Cluster controller (one design, 18 fitted) | Furthest along; the permit wire is settled (conductor 13, `OI-HUB-C25`) |
| S2 | Tile T1-A: light source board and driver | Provisional until an emitter is chosen |
| S3 | Tiles T1-B (EEG) and T1-C | Provisional; electrode position and pod diameter are open |
| S4 | Central wiring node in the shell, with the EEG amplifiers | After the EEG choice and converter part are settled |
| S5 | Hub board, power half: USB-C input, 24 V boost, supercapacitor, rails | `OI-HUB-C19` is open |
| S6 | Hub board, processor half: STM32N657, safety processor, eMMC, radio | Provisional until the package is locked and the safety pin map is corrected |
| S7 | Goggles electronics | After P4 and P5 |
| S8 | Audio cup, nasal probe, VNS clip | After P4 settles connectors and circuit ownership |
| S9 to S12 (T2) | T2-D laser tile, tACS driver, cervical VNS, 21-channel cap | TMS power stage stays out until its blockers close |
| S13 | Module tester, and the test bench's adapter boards | After P9 and the tile socket in P4 |

Each session delivers the schematic, parts list, electrical-rule report and simulations of critical circuits.
**Then two independent review sessions** check the schematics. One checks only the safety chain: every
stimulation enable line, fault cut-off, and behaviour on loss of power or reset.

**Gate 3, your review:** schematics and parts lists.

### Phase 5: board layouts (one session per board, about 9 for T1)

Order: cluster controller, tile, wiring node, hub, goggles, accessories, module tester. Each delivers the layout, a
design-rule report, fabrication files and a 3D model for the assembly.

The hub is the hardest: fine-pitch processor, high-speed USB and storage in one board. Expect a placed and
partly routed draft that an experienced layout engineer completes. The two-sided flex tile is similar.

### Phase 6: detailed CAD (about 10 sessions)

| ID | Parts |
|---|---|
| M1 | Inner shell with sockets and laminated controllers |
| M2 | Outer shell, rim latches, seals, TMS window |
| M3 | Tile housing family, optical window, blanking plug |
| M4 | Socket body, cluster clamp and carrier |
| M5 | Fit system: occipital dial, forehead bridge, temporal wing, electrode pods |
| M6 | Hub enclosure, heatsink, fan door, probe dock |
| M7 | Goggles: rim, arm, lens mount, shades |
| M8 | Audio cup, nasal probe, VNS clip |
| M9 | Wiring paths, cables, case |
| M10 | Module tester enclosure and test-bench fixtures |

Parts with no spec get a concept model, clearly marked as such. T2 parts add about three sessions.

### Phase 7: fit and analysis checks (about 7 sessions)

| ID | Check |
|---|---|
| F1 | Full assembly: collisions, clearances, and every connector pair actually mating |
| F2 | Tolerance stack at worst case, including tile to inner shell |
| F3 | Head sizes 52 to 62 cm: contact and pod travel |
| F4 | Assembly and service order: can each part be fitted and removed? |
| F5 | Heat and power, including the six-tile case |
| F6 | Mass, centre of gravity, sealing and cleaning access |
| F7 | Shielding continuity, coil placement, EEG noise paths |

Failures go back to the session that owns the part. **Gate 4, your review:** fit report and remaining failures.

### Phase 8: hand-over package (about 4 sessions)

Independent review of the whole set; the final parts list; a build guide for a first prototype; and updates to
the controlled documents, open items and design-history index through the project's normal revision process.
**Gate 5, your review:** decide what goes to outside engineers.

## 6. Extra work I added to your list

An early fit check before boards, interface definitions, circuit simulation, an independent safety-chain review,
power and heat analysis, tolerance stacks, mass and balance, cleaning and sealing, assembly order, and a prototype build guide.

## 7. What these sessions cannot settle

- **Supplier facts:** the emitter, rigid-flex laminated into a moulded shell, socket contacts, prices and lead times.
- **Bench and first-article results:** `GATE-1`, `GATE-2`, `MECH-1`, `MECH-2`, `EMF-1`, `EMF-3`, `REG-1`.
- **Regulated judgements:** electrical safety, laser and light safety, biocompatibility, and any change to a safety control.

I will design around these with marked provisional values where that is reasonable, and say where it is not.

## 8. Decisions I need from you

| # | Decision | My recommendation |
|---|---|---|
| 1 | **Scope** | **Decided 2026-12-25: T1 first**, keeping space and connectors for T2 (Pro) |
| 2 | **Python for design tools.** Your rules say never Python without your approval. KiCad and the main scripted CAD tools use it. Needed from Phase 4 | Approve it for `hardware/design/` only; TypeScript everywhere else |
| 3 | **Installing tools.** Needed from Phase 4 | I will ask separately with each exact file, source and size. Phases 1 to 3 need nothing installed |
| 4 | **Open choices** such as the emitter | Allow marked provisional values, each with a register row, so work continues |
| 5 | **EEG path** (`OI-EEGNET-01`) | **Working assumption since 2026-12-26: a soft net**, see decision 7. It replaces electrodes in the tiles, set the same day pending the fit analysis ([coupling-report.md](checks/coupling-report.md)) |
| 6 | **Outer shell shape** (`OI-SINK-10`, yours to decide): accept the 3 mm inward move, or keep the original exterior | Still open. P7 brings the numbers for the new shape |
| 7 | **What holds the electrodes on the scalp** | **Gate 1, 2026-12-26: a soft net inside the hard shell, for EEG only, with electrodes about 4 mm thick.** Stimulation stays on separate pads. A working assumption then; the decision since 2026-12-30 if Clinical agrees, see "Six document questions" below. The `OI-EEGNET-01` row is not closed yet |
| 8 | **Helmet size and tile count** | **Gate 1, 2026-12-26: the large shape, 216 × 170 × 146 mm inside, is the design basis** ([large-shape-report.md](cad/large/large-shape-report.md)). The 75 % target covers getting the helmet on and adjusted (85 % calculated), not tile closeness (69 %). **Plan on 35 tiles on seven controller boards.** Keep a small size possible, as the end of [TWO_SIZE_REPORT.md](TWO_SIZE_REPORT.md) §8 lists |

Decisions 1, 7 and 8 are made, and 5 is a working assumption. Decisions 2, 3, 4 and 6 are open; 2 and 3 are needed from Phase 4.
R3 covers T2 parts only, and is kept so that space can be reserved for them.

### Early Gate 2 decisions (the principal, 2026-12-26)

Accepted as recommended, before the rest of Gate 2. The design sessions follow these; the controlled documents and open items are not changed yet.

| # | Decision | Still to come |
|---|---|---|
| G2-1 | **Safety processor: the 64-pin STM32G071** (`OI-SWCI-58`, option B in [electrical.md](interfaces/electrical.md)). No enable line moves | Safety's review of the pin map; a current-sense input for the T2 neck stimulator |
| G2-2 | **Unplugging USB-C is a defined, immediate stop:** the hub senses the power loss and cuts the outputs (`OI-PWRSRC-11`) | Safety's review; the time limit and how it is measured |
| G2-3 | **Each controller board gives the safety processor its own over-temperature signal**, so the head cut-off no longer depends on sensors that have no wire | Safety's review; the circuit, and its conductor through the tail and rear connector, before `MECH-1` |
| G2-4 | **A second EEG amplifier chip**, so all nine electrode sites have a channel, Oz included | Clinical and electrical review (`OI-FWHUB-34`, `OI-EEGNET-29`) |
| G2-5 | **Owner's module tester:** a USB-C socket used with the app, with a good/replace light and no light-output test. Depot and factory versions test light inside a closed, interlocked cover ([scope.md](test/scope.md) §6) | The design, in P9 |
| G2-6 | **Which parts get an ID** ([module-id.md](test/module-id.md)): tiles as designed, plus nasal probe, each audio cup, goggles, ear clip, stimulation lead, EEG net, vibration pad and the helmet shell. Plugs, probe sleeves, gel pads, shades, prescription inserts, cables and chargers get none. The tester takes tiles and plugs first | **The EEG net and nasal probe IDs wait for a privacy ruling** |
| G2-7 | **A random printed code on each module, also stored in it.** The code and last place are kept only in the owner's app and never sent to NeurOne | Format; check against `NP-MOD-ID-001` `MODID-1` |
| G2-8 | **The tester shows wear as a word, never a count, and sends no data to NeurOne** | |
| G2-9 | **The tester also has Bluetooth**, because iPhone apps probably cannot use its USB link | Confirm the iPhone limit; encrypted link (`CLAUDE.md` §23) |
| G2-10 | **Each tile stores its own light calibration.** A module whose calibration is missing or damaged does not light, and a protocol that needs it is refused (the principal, 2026-12-31) | Change to `NP-FW-PBM1064-001` §6.6 and the tile memory map |
| G2-11 | **Test access to the safety lines is for the factory and Depot only** | Safety's review |

**The structure (the principal, 2026-12-26: "Use the lighter layout"), D1 to D6 of [decisions-needed.md](interfaces/decisions-needed.md).** This is the design basis from here on, and replaces the two-bowl layout wherever an earlier file in this folder uses it:

- One outer shell with a light socket frame screwed inside. Each tile has its own catch and comes out from the head side.
- Power input, supercapacitor, fan, radios and storage in a unit off the head, on a cable. The safety processor, its power cut-off and every enable line stay on the head. **Safety's review of the split is still to come.**
- 34 sockets, with 20 tiles as the standard fit and blanks elsewhere ("fill 20 as standard"). Confirmed ("Keep 20 as standard") after the count of refused protocols was corrected: 11 of the 22 fixed-zone light protocols and all four composites, not nine ([layout34.md](layout34/layout34.md)).
- A flared ear notch 57 mm high, and on-ear cups or bone conduction.
- A ceiling of 2.0 kg worn without support, with a target of 1.7 kg.

**The frame and catches have no design yet.** A printed three-socket sample tests them first. If it fails, the fallback is the two-bowl layout with 20 tiles and the hub off the head, about 2.85 kg.

**More decisions (the principal, 2026-12-26):**

- **Budget: plan the full amount, for two helmets.** This replaces the one-helmet reading of "plan the full amount" recorded earlier the same day. The budget must be as accurate as possible, and conservative when in doubt. **It is a plan, not a release of money:** every purchase stays on hold until the principal releases it.
- **Funding round 1 ends in an EEG-only demonstrator** (the principal, 2026-12-27): our own electrode net, EEG amplifier board and app, on the maker's processor kits. No stimulation and no light. It is not a helmet ([BUDGET.md](../purchasing/BUDGET.md) section 2).
- **Budget, funding and new design files are committed but not pushed** until the repository is private ("Hold until it is private", the principal, 2026-12-26). **Ended 2026-12-30:** the repository stays public and the work is pushed, without the campaign study and the retail price estimate ("Push without funding").
- **Purpose: a Kickstarter campaign** to fund everything that Claude cannot do, which also serves as a market test. The pitch must be accurate, and conservative when in doubt. It needs better estimates of retail price. An estimate is not a price decision: no price is set (`OI-COST-10`).
- **Claude does as much of the work as it can,** board layout, firmware and mechanical CAD included. The people budget is to be rebuilt on that basis. Independent safety review, hands-on work and measurement stay with people.
- **Python is approved for CAD**, in `hardware/design/` only. It answers decision 2 for CAD; everything else stays in TypeScript.
- **Look for ways to make the other parts lighter.** This is a standing aim for every part on the head.
- **The support arm is a fallback, not part of the product.** Design it far enough to know its cost and parts list. Do not build any until there is demand.

- **LEDs first, fan as fallback only** (D23). Close the heat gap with more efficient LEDs, even if the light board changes ([heat-options.md](checks/heat-options/heat-options.md)). No fan goes on the head unless that fails. (Added 2026-12-31: extra cooling now comes from a room fan, below.)

**Design priorities for the helmet (the principal, 2026-12-29).** They rank above any socket count, tile size or outer dimension written earlier in this folder:

1. **One module shape fits every socket.** All modules have the same outer size, outline and curvature, so a user never has to know which module goes where. The sockets take up the changing curvature of the head, not the modules.
2. **The number of sockets matters less than that.** 34 sockets and 20 tiles are results, not goals. There is an upper limit: past it, edges and bevels take so much area that the treatment is diluted.
3. **The module need not be a hexagon or 40 mm wide.** Another shape or size is welcome if it covers the surface better.
4. **Inside dimensions come before outside ones.** If a surface has to move, it moves outward.
5. **Weight and balance matter,** to avoid neck strain and fatigue.

**One module for every socket (the principal, 2026-12-29: "Accept hexagon & 16 mm").** From [module-shape.md](module-shape/module-shape.md):

1. **The module is a hexagon 40 mm across its flats with a flat skin-side face,** and so is its seat. 34 sockets stay. The fallback is a 45 mm hexagon with 29 sockets.
2. ~~All 34 sockets are 16 mm deep.~~ **All 34 sockets are 14 mm deep** (the principal, later on 2026-12-29: "Go back to 14 mm"). 16 mm rested on a need that had no calculation behind it and would not have fitted the clinical laser ([laser-module.md](laser-module/laser-module.md)). **The 1170 nm laser becomes a separate applicator,** not a socket module. The drawings in `structure/`, `interfaces/` and `cad/test-piece/` still show 16 mm until they are redrawn.
3. **One key, the same on every module type, sets the turn:** one corner cut flat ([flat-face-change.md](structure/flat-face-change.md)).
4. **Two module shapes would be acceptable** if they gave significantly better coverage (the principal, 2026-12-29). Under study; one shape stands until then.

**This replaces, for this folder, decision CURV-1 of 2026-09-21** in [np_hex_zm_001.md](../../docs/np_hex_zm_001.md) §3, which gave module and seat the same dome of 87 mm radius. Its reason, that both faces must match, is kept. The controlled documents still say 87 mm until a change to them is filed.

**Cover the brain, light only what faces it (the principal, 2026-12-29, later the same day).** This replaces "share of the usable inner face" as the measure of coverage:

1. **Any part of the brain that a module's light could reach should have a module location over it.** Some modules will therefore reach down past the brain.
2. **The rim may be extended downward** to protect those modules. **It need not be smooth;** it only has to do all its jobs.
3. **The part of a module that does not face the brain is not lit.** It would waste energy and add heat.
4. **So every module must be able to light in pie slices:** sections that start at the middle and run with straight edges to the outer edge.

**45 mm module, without slices (the principal, 2026-12-30: "45 mm without slices").** After [two-shapes.md](two-shapes/two-shapes.md):

- **One flat hexagon, 45 mm across flats, 14 mm deep, one cut corner as the key,** in 31 sockets placed for the brain target. It replaces the 40 mm module and the 34 sockets everywhere in this folder.
- **Every module lights as a whole.** Points 3 and 4 above are dropped: at 45 mm, 4 of 186 slices would be off on a small head and none on a median or large one.
- **Known costs, stated when it was chosen:** the heat margin at 30 °C is about 0.2 °C for the closest protocol that still runs, and the Cassano protocol is refused in a 30 °C room, as it would be with 40 mm modules in new places.
- The redraw is in `helmet45/`. Earlier 40 mm drawings are history and must not be printed or ordered from.
- Contacts stay in every socket, now 31.

**Tool catch (the principal, 2026-12-30: "Use the tool catch").** After [tool-catch.md](helmet45/tool-catch/tool-catch.md), on the terms of the question put:

- **Each module has two slots in its edge.** It is pressed in by hand until it clicks and comes out with a tool. No finger room is needed.
- **A supplied U-shaped tool** opens both sides and lifts the module. It lives in the lid of the case. A standard 0.9 mm hex key is the backup. The principal allows a custom tool where a standard one cannot do the job.
- **The border stays 2.5 mm for now.** The socket is drawn so that 1.5 mm can follow; that is decided after the LED bench test.
- The test piece carries one finger-catch socket as well, to compare by hand.
- The lever clusters of the two-bowl design do not return: they need the gap between two bowls.

**Six document questions (the principal, 2026-12-30: "Accept all six").** On the recommendations in [document-changes.md](document-changes/document-changes.md) §2, questions 2 to 7:

1. **The standard fit is 16 modules** of 45 mm. This replaces "Keep 20 as standard", which was said of the 40 mm modules. What Home Lite and the Pro models hold is still open.
2. **The soft EEG net is the decision,** not a working assumption, if Clinical agrees. Stimulation stays on separate pads.
3. **The main processor and the storage chip sit on the head** (D28), and all data on the cable to the off-head unit is encrypted (D29). This replaces "storage off the head" of 2026-12-26. Safety still reviews the split.
4. **The two 1064 nm protocols and Vascular Baseline leave the shipped library** (D26), if Clinical agrees. The files are kept. No protocol is dimmed or reshaped.
5. **"52 to 62 cm" is marked unproven,** and replaced only when people have worn the trial shell.
6. **The new socket map comes in as helmet version 2.** Version 1 is not edited.

**The repository stays public** (the principal, 2026-12-30), so the changes may be filed now, starting with packages 1 to 5.

**Details settled in the redraw (design choices, not decisions of the principal; each can be reopened):** a gap of 0.9 mm between modules at the tightest pairs is accepted in place of 1.0, which was itself a judgement; seven controller boards, which leaves 2 mm on the 50 mm trace rule and one spare place; the wiring node and EEG board at 60 × 18 mm, for the wiring review to confirm. No controller board is laid out before the trial shell has been worn, because the sockets change if the lowered temples fail.

**First trial shell (the principal, 2026-12-29: "Try both on the shell").** From [brain-cover.md](brain-cover/brain-cover.md), the first printed trial shell tries both:

- **Lower temples:** the rim drops from 42 to 18 mm there, with a soft lower edge. Check easy entry, spectacle arms and side view.
- **A forehead pad:** removable foam in three thicknesses with a thin opaque silicone lip, and no air. It is a second barrier only; the eye limits and interlocks do not change. If it holds, it takes the place of the forehead bridge.

The main rim at the back stays as it is. Both are trials, not yet the design. **The print itself waits: purchases are on hold.**

**1064 nm module (the principal, 2026-12-29: "Leave 1064 nm out").** It is left out of the home range for now: neither shipped 1064 nm protocol stays under 42 °C ([module-1064.md](module-1064/module-1064.md)). Its socket fit is kept, so it can return. The controlled documents and the configurations still list it as an upgrade until a change to them is filed.

**Reaching the sides and back (ideas from the principal, 2026-12-29, to be studied):**

- Optional modules over the ears, on the same mount as the earphones, to light the brain from the side.
- A detachable section at the back and neck, so that a helmet that reaches low can still be put on and taken off by any head size.
- Adjustable shoulder rests on that section, to help carry the helmet. The principal doubts these: they may add more weight than they take off.

**All three are set aside for now (the principal, 2026-12-30: "yes" to setting them aside),** after [sides-back.md](sides-back/sides-back.md). They add little cover for their weight: 3 / 8 / 11 cm² for modules over the ears, 1 / 1 / 13 behind them, 0 / 4 / 17 for a back section with two modules, on a small, a median and a large head, and none for the rests. A light measurement below the bump at the back of the skull would reopen the back section.

**Weight (the principal, 2026-12-29, accepting the recommendations of [lighter-2.md](lighter-2/lighter-2.md) §6):**

1. **The 1.7 kg target applies to what a session needs.** The 2.0 kg ceiling stays for everything on, goggles and ear cups included.
2. **Set (a) is adopted:** a 125 g fit system, a frame in glass-filled PA12, 11 mm heat posts with plated foil, formed blanks, 0.5 mm driver boards in the modules, and the cable's break-away plug at the clothing clip. **Two are conditional:** Safety must review the plug, EMC the foil. The safety processor, cut-off and every enable stay on the head.
3. **Thinner mu-metal waits** for the home weight test and a field test. **No coil is designed until then.** (Overtaken 2026-12-31: the home helmet is planned without either, below.) Thinner carbon skins wait for a specified and tested drop.
4. **No in-ear phones, and contacts stay in all 34 sockets.**

Set (a) alone reaches about 1.97 kg with everything on, and 1.78 kg without goggles and cups. It does not meet the target by itself.

**The EEG demonstrator (the principal, 2026-12-27: "accept all three"):**

- **Wet, salt-water electrodes** for the demonstrator's net.
- **A ready-made cap**, about $1,000, bought only when the board is ready. It shows whether a bad signal comes from our board or our net.
- **The TI ADS1299 for six demonstrator boards**, before TI answers on its future. `OI-EEGNET-29` stays open for the helmet.

- **The app may save recordings from this kit** ("Let the app save them", 2026-12-28). It applies to this kit only, because the kit makes no recording file. Recordings are encrypted and stay on the wearer's own device. The helmet still makes its own files (`REQ-SW03-27`).

- **ST's licence SLA0044 is accepted for the Bluetooth library of this kit** ("Accept ST licence", 2026-12-28, answering a question that named this demonstrator only). ST's files stay out of this repository. A lawyer reads the licence before anything that uses it is sold.

- **The kit uses our own encryption only, without Bluetooth's** ("Use only ours", 2026-12-28), on the condition in the question: an outside security reviewer checks our encryption before anyone's brain signals are sent. Until then the kit sends test signals only.

Nothing here releases a purchase. All purchases are still on hold.

**Three open decisions answered (the principal, 2026-12-31):**

- **D27, yes:** the goggles and ear cups come off, and are worn only when a session uses them.
- **D24: 30 °C (86 °F) is the hottest room the helmet is designed for.** The usual room is taken as 72 to 76 °F (22.2 to 24.4 °C), so everyday results are quoted at 76 °F and the design is still checked at 30 °C. The 42 °C limit is unchanged.
- **D38, yes:** every shell has the 3 g fixing point for the fallback support arm. The arm itself is still not built.

What the usual room means for light, all calculated with typical LEDs (`helmet45/module/heat.ts`, with its two rooms set to 22.22 and 24.44 °C). The face limit is 42 °C; the 2.5 °C design margin puts the target at 39.5 °C:

| Protocol | 72 °F | 76 °F | 30 °C (86 °F) |
|---|---|---|---|
| Naeser | 36.8 | 38.0 | 41.1 |
| Parkinson's | 36.2 | 37.5 | 40.9 |
| Maiello | 37.2 | 38.5 | 41.8 |
| Cassano | 38.9 | 40.2 | 43.5, refused |
| Woźniak-Mitał | 39.2 | 40.5 | 43.6, refused |

- The same five protocols run in the usual room as at 25 °C. All five keep the margin at 72 °F, three at 76 °F, none at 30 °C.
- The other 14 are too hot at any of these temperatures, by 7 °C or more at 76 °F.
- **With the worst LEDs the maker may ship, only Naeser and Parkinson's run at 76 °F, both at 41.8 °C.** The LED bench test still decides more than the room does.
- **Corrected later the same day:** a rule for rooms above 30 °C does exist. `NP-ENV-OPRANGE-001` §2 has full light up to 30 °C, light reduced from 30 to 35 °C, and none above 35 °C (the principal). It was worked out for the older design, and the 45 mm design has no heat to spare at 30 °C. The principal ended the 30 to 35 °C band the same day; see below.

**The app must know the room temperature (the principal, 2026-12-31).** Room temperature decides which protocols fit, so there must be a way to detect it or to enter it in the app. Detecting is safer, because people forget; entering it when the app starts "should be enough", because a helmet mostly stays in one place.

Found while recording this:

- **A room sensor is already approved** (the principal, 2026-11-29, `OI-NVRAM-24`): temperature and humidity, at the hub's air inlet, read by the main processor. **This design left it out of its parts list;** it is now PR-0304. The inlet is now on the off-head unit.
- **Nothing in the helmet reads the temperature at the skin.** The module's own cut-off acts on its hot side (62 °C). So a room entered too low is not caught: Cassano and Woźniak-Mitał in an 86 °F room reach 43.5 and 43.6 °C, over the 42 °C limit.

**Decided the same day (the principal, "Use sensor plus entry" and "no light above 30 deg C"):**

1. Fit the approved sensor, on the off-head unit's air inlet.
2. The app keeps the entered value, fills it in next time and asks only for a confirmation. **The warmer of the two counts,** so an entry can only make the check stricter.
3. With no reading from the sensor, assume 30 °C.
4. A protocol too hot for the room is refused before it starts, with the reason shown. It is never dimmed to fit.
5. **Above 30 °C no protocol that lights the modules or the nasal probe runs.** This replaces the 30 to 35 °C band of `NP-ENV-OPRANGE-001`. Safety still reviews it. The goggles were never in that band and keep their own limits.
6. This check is not the safety cut-off. The safety processor's own room input stays with `OI-ENV-05`, and a skin-side sensor with D21, both for Safety.
7. The room temperature stays on the wearer's device, as user health data, until the test already required by `OI-NVRAM-24` shows that it reveals nothing about the wearer.

**The home helmet is planned without the mu-metal and the cancellation coils (the principal, 2026-12-31, "Plan without them"), if a bench test agrees.** The study is [shield-value.md](checks/shield-value/shield-value.md).

1. **Left out:** the mu-metal, its plastic films, the coils, field sensors, converter and coil drivers. **Kept:** the carbon shell, the palladium cloth, the port filters and the guard on every EEG lead.
2. **Bench test B38 decides.** The EEG board, on a phantom head, must stay under 5 µV peak to peak after filtering, without mu-metal, in the field of the medical immunity test. If it fails, the layer returns. The test runs with the demonstrator, before any shell is ordered.
3. **Nothing is redrawn until then.** The shell keeps the layer's 0.5 mm.
4. **Weight falls by about 276 g.** The standard helmet with everything on is likely 1,650 to 1,900 g, under the 2.0 kg ceiling. Without goggles and ear cups it is 1,450 to 1,690 g, and the 1.7 kg target is met (about 97 in 100, judged).
5. **It adds no light protocol by itself:** five still fit at 76 °F and three at 30 °C.
6. **The locked documents are not changed yet.** `CLAUDE.md` §1 and §4.3 still list both parts, `OI-BIBEMF-04` still gates the removal, and `OI-BIBEMF-05` is the question answered here. They change when B38 passes and EMC and Regulatory have reviewed it.
7. **The mains filter becomes necessary.** No driver filters on the helmet's setting yet (`OI-FWHUB-52`). A hum meter in the app is recommended with it, not decided.
8. **The Pro model is not covered.** Its magnetic stimulator needs its own study.

**Extra cooling comes from a room fan, with an airflow sensor on the helmet (the principal, 2026-12-31, "Plan for a room fan").** Figures are in [shield-value.md](checks/shield-value/shield-value.md) §4b; all are calculated.

1. **The helmet works without a fan.** In still air it runs the protocols that fit still air: five at 76 °F, three at 30 °C, with typical LEDs. A fan at 0.8 m/s brings all five back at 30 °C, and five at 76 °F with the worst LEDs, where still air allows two.
2. **Only the sensor counts, never the person's word** (`NP-THERM-COOL-001` §6.8). Two heated sensors outside the shell, front and rear (PR-0305, no part chosen). Both must read moving air. No reading, a fault or a disagreement counts as still air.
3. **A protocol that needs the breeze does not start without it.** The app says so and asks for the fan. It is never dimmed to fit.
4. **If the air stops, that protocol's light stops.** Two protocols would pass 42 °C about 3 minutes later in a 30 °C room, so the light goes off well before. Protocols that fit still air carry on.
5. **No light above 30 °C still holds,** fan or no fan.
6. **Advice to the user:** fan and cord at least 5 ft (1.5 m) away, steady, not swinging, aimed at the outside of the helmet.
7. **This is not the safety cut-off.** The 42 °C limit and the modules' own cut-off do not change. Safety reviews all of it, above all what happens if a sensor wrongly reads moving air (D45).
8. **No fan or hose goes on the head. Four air openings are drawn in the shell (the principal, 2026-12-31, "Add the openings"):** two at the front, two at the upper rear, with one insert for all four, turned out with the module tool ([vents45.md](helmet45/vents/vents45.md)). One smooth bend stops the light. **The gain is small:** the sixth protocol fits at 76 °F from a breeze of 1.6 m/s, not 1.9, and the margin grows with a close fan. So the first shell gets solid patches there, and **the holes are cut only if bench test B40 shows a real gain** (the principal, 2026-12-31, "Test before cutting"). Safety reviews splashes, EMC the breaks in the shield. Cleaning, dust and splashes go in the user manual (`NP-IFU-001` §2.12), under maintenance and cleaning (the principal, 2026-12-31).
9. **LEDs first still stands.** Their bench test decides how much the fan is needed.

The app and firmware rules, and the text in eleven languages, are owed to the controlled documents after Safety's review.

**Every module gets a sensor that reads the face that skin touches (the principal, 2026-12-31, "Plan the skin sensor").** Study: [face-sensor.md](helmet45/module/face-sensor/face-sensor.md). All figures are calculated.

1. **The controlled documents already required it** (`SR-FAN-02`, "Path B1"); the 45 mm module had left it out. The 62 °C cut-off on the light board would let the face reach about 59 °C.
2. **It fits as drawn:** in the free LED place, on contact 20, with no new contact and no new safety-processor pin.
3. **It cuts the light at 40.9 °C,** so that the face stays at 42.0 °C or below with every error at its worst.
4. **Fewer protocols are sure to finish:** three at 76 °F, with two more that may be cut short, and none for certain at 86 °F in still air. Earlier counts in this section, five and three, left this cut-off out.
5. A protocol that is not calculated to finish does not start. Safety reviews the cut-off point and the choice to stop rather than dim.

**No protocol starts if its face is calculated above 39.5 °C (the principal, 2026-12-31, "Use the 39.5 limit"),** until real modules are tested. The limit for skin stays 42 °C; Safety reviews this one too. Protocols that may start, typical LEDs, no air openings:

| Air at the helmet | 72 °F (22.2 °C) | 76 °F (24.4 °C) | 81 °F (27 °C) | 86 °F (30 °C) |
|---|---|---|---|---|
| Still | 5 | **3** | 2 | **0** |
| 0.3 m/s, near a central-air vent | 5 | 5 | 3 | 0 |
| 0.8 m/s, ceiling fan or a fan across the room | 5 | 5 | 5 | 2 |
| 1.5 m/s, room fan 1 to 2 m away | 5 | 5 | 5 | 3 |
| 2.5 m/s, room fan close, on high | 6 | 5 | 5 | 5 |

1. **This replaces the counts given earlier in this section,** which were made against 42 °C.
2. **With the worst LEDs the maker may ship, nothing starts in still air at any of these temperatures.** In a breeze of 0.8 m/s three start at 76 °F. The LED bench test decides more than ever.
3. **The app has to know how good each module's LEDs are.** The module already stores its own calibration; how that enters the sum is not designed.
4. **A breeze counts only from the airflow sensors.** If the air stops and the still-air figure is above 39.5 °C, the light stops, as already decided.
5. Protocols are refused before they start, with the reason. None is dimmed to fit.
6. Of all 72 predefined protocols and composites, 36 can work on the home helmet at 76 °F in a light breeze: [protocol-count.md](checks/protocol-count/protocol-count.md).

**Protocols match what the research used, area included (the principal, 2026-12-31, "The protocols should match exactly what the research used").** Calculated in [trial-area.md](checks/trial-area/trial-area.md):

1. **With only the trials' areas lit, Cassano, Maiello and Naeser start even at 86 °F in still air** with typical LEDs. Naeser needs three modules beyond the standard 16.
2. Papi and Wang fit only if a small part of a module can be lit. Chun depends on whether its light was pulsed. **Schiffer stays too hot:** its lamp had its own fan.
3. **Two files do not describe their trial:** Chun lit both sides of the forehead, not the whole head, and Woźniak-Mitał put its light in the nose and used tDCS.
4. The ten presets have no trial to match, and stay too hot.
5. The protocol files change only through a PR, after Clinical agrees. **Six drafts and the questions are ready:** [protocol-corrections](review/protocol-corrections/README.md).
6. **A module may be designed for a significantly different wavelength** (the principal, 2026-12-31). Proposed meaning: more than 20 nm from our LED's peak, for Clinical to confirm. By that rule one extra module, 850 and 633 nm, would serve Papi, Naeser and the autism trial.
7. **That module is planned:** [module-850.md](helmet45/module-850/module-850.md). Same body and driver, seven patches that can be lit alone. Open: how bright Papi's light was at the skin.

**Not decided yet:** D7 to D20, D22, D25, D26, D28 to D37 and D39 to D44 in the same list, except where this section already settles them. The list is grouped by who decides. D15 is superseded by D1.

## 9. Where the files go

`review/second-reading/` holds the cloud sessions' separate notes on the hub, the controllers and the accessories. They were read independently of
notes A, C and F, so the independent check (R5) compares the two sets.

Everything goes in `hardware/design/`: `review/`, `parts/`, `interfaces/`, `cad/`, `boards/`, `checks/`.
After each gate I would put that phase on a branch and open a pull request for you.

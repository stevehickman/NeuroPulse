# Gate 2: decisions needed

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** The settled tile, structure and test piece ([tile.md](../tile/tile.md), [structure.md](../structure/structure.md), [test-piece.md](../cad/test-piece/test-piece.md)) and the files named in each row. Every figure is calculated or read from a datasheet; nothing is measured.

**How to read it:** D numbers never change. New decisions start at D28. A recommendation decides nothing. No safety limit is changed here.

## 1. Decided by the principal, 2026-12-26

| # | Decision | What it means now |
|---|---|---|
| D1 | One shell with a socket frame inside | The three-socket test piece checks it. If that fails, two bowls, about 2.85 kg |
| D2 | Power input, store, fan and radios off the head, on a cable. The safety processor and every enable line stay on the head | Safety has still to review the split. Storage is D28 |
| D3 | 20 tiles in 34 sockets as standard | 11 of the 22 fixed-zone light protocols and all four composites need more tiles ([layout34.md](../layout34/layout34.md)) |
| D4 | Ear notch 57 mm high, with flared sides | Ears clear on about 95 % of modelled adults |
| D5 | Ceiling of 2.0 kg worn without support, target 1.7 kg | Now missed by a little: D31 |
| D6 | On-ear cups or bone conduction | Audio has still to confirm it (section 5) |
| D23 | LEDs first; a head fan is the fallback only. **From 2026-12-31 extra cooling is planned from a room fan, not a head fan** (PROGRAM_PLAN.md §8) | LEDs are chosen for the bench test: 28 near-infrared and 24 red a tile |
| - | The support arm is a fallback, not part of the product | None is built until there is demand |
| - | Python is approved for CAD, in `hardware/design/` only | Everything else stays in TypeScript |
| - | Purchases are on hold until the principal releases them | [SHOPPING-LIST.md](../../purchasing/SHOPPING-LIST.md), [BUDGET.md](../../purchasing/BUDGET.md) |

## 2. For the principal

The first four hold up other work.

| # | Question | Recommendation | Source |
|---|---|---|---|
| D28 | May the storage chip sit on the head? The decision of 2026-12-26 put storage off the head | **Decided 2026-12-30: yes.** **Yes.** The main processor cannot run its storage over the cable. It adds about 1 g, and user data stays in the helmet if the cable unit is lost or lent | [split-architecture.md](split-architecture.md) §2 |
| D29 | Does the encryption rule, CLAUDE.md §23, cover the cable between the helmet and the off-head unit? | **Decided 2026-12-30: yes.** **Yes, treat it as covered:** encrypt all data on it. Confirm that power and the "USB is present" tone carry no data, so they need none | [split-architecture.md](split-architecture.md) §5 |
| D31 | The helmet is about 2.15 kg with everything on (likely 2.03 to 2.36), against the 2.0 kg ceiling. That is 2,100 g of listed parts, plus 59 g of small parts the list left out, less 6 g listed twice. It was put at 2.04 kg before the 16 mm sockets and before those parts were found. Go on? | **Yes, to the test piece.** It is about 1.96 kg without goggles and ear cups. Keep the ceiling, and do not thin the shield to meet it | [structure.md](../structure/structure.md) §8 |
| D37 | Release the money for the test piece? Its sizes are settled | **Yes, after the order is checked line by line against the drawing.** It decides between one shell and two bowls | [test-piece.md](../cad/test-piece/test-piece.md) §3 |
| D27 | Goggles and ear cups that detach, worn only when a protocol uses them | **Decided 2026-12-31: yes.** | [mechanical.md](mechanical.md) §5 |
| D8 | Sockets 16 mm deep, so that T2 tiles fit later | **Accepted, 2026-12-29.** It adds 2 mm to the outside all round and about 60 g. Whether 16 mm is enough for the laser tile is not shown, because that tile has no design | [structure.md](../structure/structure.md) §7, §8 |
| D9 | Move the tiles out 1 mm for the 4 mm net electrodes | Yes. In the fit study, electrodes then suit 90 % of adults, not 77 %. It adds 1 mm to the outside. Check the light lost first | [radial-stack.md](radial-stack.md) §6 |
| D7 | Outer shell 3 mm smaller (`OI-SINK-10`) | Accept in principle. The figure was worked out for two bowls, so recompute it for one shell. It uses up room at the board corners | [radial-stack.md](radial-stack.md) §8 |
| D10 | Near-infrared light source | Bench-test the Luminus SST-10-IRD-B130H-V810 (one lab visit). The Lumixtar and Ushio parts named before are dropped: too weak. It is the only maker found; look for a second before tooling | [tile.md](../tile/tile.md) §2 |
| D12 | How many standard and how many 1064 nm tiles? | All 20 standard, none 1064 nm. No protocol can use the 1064 nm tile as designed | [layout34.md](../layout34/layout34.md) §5 |
| D36 | Sell an eight-tile add-on as well as the full 14? | Yes. Eight tiles, in sockets 16, 17 and 20 to 25, give five more protocols their tiles with nothing moved. **Two of the five also pass on heat, Naeser at 25 and 30 °C, Woźniak-Mitał at 25 °C only.** Gamma Focus and Chun do not, and the fifth needs 1064 nm tiles. Say so to buyers | [layout34.md](../layout34/layout34.md) §4 |
| D24 | Keep the 30 °C room as the limit for full output? | **Decided 2026-12-31: 30 °C is the hottest room designed for.** The usual room is 72 to 76 °F (22.2 to 24.4 °C). D30 says what happens at the limit; above 30 °C no module or nasal-probe light runs (the principal, 2026-12-31), which ends the 30 to 35 °C band of `NP-ENV-OPRANGE-001` §2; Safety reviews it | [heat-options.md](../checks/heat-options/heat-options.md) |
| D38 | Fit the 3 g hang point in every shell? | **Decided 2026-12-31: yes.** It cannot be added later | [structure.md](../structure/structure.md) §6 |

## 3. For Safety

Safety must review [safety-circuits.md](safety-circuits.md) with the independent check, [H-safety-circuits.md](../review/H-safety-circuits.md). Its §7 is the question list. **To hand to a reviewer, use the [Safety question sheet](../review/safety-questions.md), 2026-12-31;** it carries the questions below, brought up to date for the 45 mm helmet. Where the last column says so, the principal decides after Safety.

| # | Question | Recommendation | Also decides |
|---|---|---|---|
| D30 | Six neighbouring tiles at full design power reach **42.3 °C** in a 30 °C room, over the 42 °C limit (42.5 °C with the 14 mm module). What holds the limit there? | Refuse the session, or light fewer tiles; **never raise the limit.** By heat, any six tiles are allowed at 25 °C, by 0.3 °C, and any two at 30 °C, with a 2.5 °C margin | The principal |
| D33 | The seat contact has 0.51 mm of travel, but only **0.01 mm at worst.** It may not touch | Accept: a contact that does not touch keeps the socket off. Measure it on the test piece. If tiles look dead too often, set the pad back less; that shortens its lead over the power contacts | EE |
| D13 | Tile contacts: one height for all, and the seat contact's pad set back so that it makes last and breaks first | Yes, if Safety accepts set-back, hold-off, ID read and a power cut within 0.1 ms as equal to a longer pin (`OI-SHELL2-12`) | EE |
| D32 | The missing 70 °C cutoff on the tile. A temperature switch that **resets itself** when it cools is proposed (TI TMP390), in place of a fuse | Accept, with every trip reported and the tile refused until checked (`OI-FMEA-06`). A resettable fuse cannot do this job | - |
| D34 | Is the 400 mW/cm² peak judged at the brightest spot or as an average over the tile? If the tile's rim touches skin, a red spot can reach 1.41 times the average | **At the spot, 3.5 mm across.** It is the stricter reading (`OI-HEXTILE-04`). It may need a diffuser or a lower red cap | Optics |
| D21 | A temperature sensor on the scalp side | **Planned 2026-12-31 (the principal, "Plan the skin sensor"); Safety reviews it.** Already required by `SR-FAN-02`. It uses contact 20, so no new contact is needed. It cuts off at 40.9 °C ([face-sensor.md](../helmet45/module/face-sensor/face-sensor.md)) | - |
| D18 | Over-temperature cutoff: documents say 62 and 65 °C | None made. Both stay below 70 °C | Clinical |
| D16 | Read-back on all ten enable lines. This reopens the decision of 2026-09-25, which covers the cranial line only | Reopen, once faults N1 to N3 of the review are fixed | The principal |
| D17 | Safety processor pins: version 1 leaves six, version 2 is one short | Retire the five temperature inputs that have no wire, once each board's own over-temperature line is accepted | EE |
| D39 | With one shell there are no latches. Does the latch interlock fall away, or does a "frame fitted" signal replace it? (`OI-TSHELL2-02`) | None made. The interlock stays required until Safety rules | - |
| D40 | Is a catch that an owner opens with two fingers acceptable on a part that delivers light? | Yes, if the test piece shows no release in 1,000 rubs at 45 N | - |
| D41 | What drop must a helmet and a tile survive? None is specified; 200 g was assumed | None made. Needed before tooling | - |
| D45 | May an airflow sensor allow a protocol that would be too hot in still air? | **Yes, with two sensors that must agree,** still air assumed on any doubt, and light off when the air stops. What air speed counts, how fast the light must stop, and whether the safety processor must read the sensors are for Safety | [shield-value.md](../checks/shield-value/shield-value.md) §4b; PROGRAM_PLAN.md §8 |

## 4. For Clinical

| # | Question | Recommendation | With |
|---|---|---|---|
| D25 | Wellness presets that ask for far more heat than the helmet can shed. **None fits as written.** The closest, Deep Sleep, would need 76 % of its light at 25 °C and 57 % at 30 °C | Write dimmer ones as new protocols. Never dim the present ones to fit | The principal |
| D26 | Vascular Baseline and the two 1064 nm files. Vascular Baseline stands at 2.59 against a limit of 1 | **Decided 2026-12-30, if Clinical agrees:** Withdraw for now | The principal |
| D35 | Stimulation pads cover 5 to 13 of the tiles that four protocols and one composite light, and nothing detects it | Hold those protocols back until the pads have a design (`OI-MMSOCK-11`, `OI-ART-11`). ADHD Focus is the first case. Never raise the charge limit to shrink a pad | Safety |
| D14 | Damp insert in the EEG electrodes | Yes, for a trial. No thin, gel-free electrode that works through hair was found | EE |
| D19 | Contact limit: 10 kΩ in firmware, 5 kΩ in two requirements | Use the stricter until ruled | Safety |
| D20 | Stopping tDCS at once on power loss, without its 30 s ramp | Confirm. A clean cut is better than a sagging supply (`OI-FMEA-15`) | Safety |
| D42 | Light one to four tiles at the trial's own site for trial-based protocols? | Consider it. Papi would then fit at both temperatures | Optics |

## 5. For Audio, EMC, Regulatory and engineering

| # | Question | Recommendation | Who |
|---|---|---|---|
| D6 | Do on-ear cups or bone conduction meet `REQ-AUDIO-02`? | Confirm. The principal has decided the type | Audio |
| D43 | **Waits on bench test B38:** the home helmet is planned without mu-metal and coils (2026-12-31). Is the ear notch part of the open mouth for shielding? Do 34 heat inserts and 34 cap springs near the coils matter? | Review before `EMF-1` (`OI-EMCCAV-18`) | EMC |
| D44 | The 50 mm rule for light-sensor traces: measured from the tile's contacts, with two amplifier areas on five boards? | Yes. The longest is 48 mm. Write a separate rule for the 27 mm inside the tile | EMC |
| D22 | Nasal temperature and light limits (`OI-NASAL-02`) | None made. It blocks the probe | Regulatory, Clinical |
| D11 | Light sensor for the standard tile | Vishay VEMD4080X02, in place of a part that cannot see 660 or 808 nm (`OI-HEXTILE-26`). Check its gain among the taller LEDs | Tile owner |
| D15 | Clamp that pulls each tile from behind | **Superseded by D1:** each tile has its own catch. It returns only with two bowls | None |

## 6. Known faults carried into schematics

These are not decisions. Each must be closed, with a simulation where it applies, before its circuit is drawn as final.

- **Safety review N1 to N12.** N5 and N7 are closed on paper. N4 is open, N8 is with Safety, N11 is half open. The rest have a proposed circuit or method ([split-architecture.md](split-architecture.md) §9).
- **Most light protocols still ask for more heat than the helmet can shed** ([tile.md](../tile/tile.md) §5). With typical LEDs and light lost in the window counted, five fit at 25 °C: Cassano, Maiello, Naeser, Parkinson's and Woźniak-Mitał. Four fit at 30 °C, without Woźniak-Mitał. With a 2.5 °C margin it is four and none. Before the window loss was counted it was five and five. Treat Parkinson's as unproven, because its light may warm the skin by itself.
- **Heat and tiles together leave fewer.** Naeser and Woźniak-Mitał need 27 tiles. So the standard 20 can run only Cassano, Maiello and, unproven, Parkinson's; with margin at 30 °C, none. The eight-tile add-on (D36) brings back Naeser, and Woźniak-Mitał at 25 °C only.
- **All 20 tiles together** can take 19.4 W of electrical input in a 25 °C room and 14.4 W at 30 °C, with no margin. As heat that is 12.6 and 9.4 W at the design-target efficiency.
- **Heat posts carry the whole thermal case** and have never been tested. The calculated 3.93 K/W has 8 % in hand, and misses if three thin layers are 50 % worse than assumed.
- **The LEDs may arrive at the worst datasheet figures.** Neither the voltage group nor a better light group can be ordered.
- **No full pin map exists for the board controller.** It has the analogue channels: 11, with 4 needed.
- **1064 nm dose figures** assume a sensor response of about 0.90 A/W; the maker's curve reads about 0.6.

## 7. Changes owed to controlled documents after Gate 2

The full list is in [reconcile-2.md](reconcile-2.md) §4. The ones that follow directly from a decision above:

- `NP-DRV-SHELL-002` and `NP-HW-HUB-001`: 14 tail conductors, seven boards.
- `NP-HW-HEXTILE-001`: the 61-site light board, six strings, the seat pad on contact 19 and the 70 °C cutoff.
- `NP-ART-001`: board count, 20 contacts, and rows for the EEG net, its amplifier board, goggle board, heat-spreader parts and module tester.
- `NP-MOD-ID-001` MODID-2: per-helmet key (`OI-PRIV-82` Q5 A).
- `NP-FW-HEXTILE-001` §5.2a and `NP-HW-HUB-001` §9.5: every tile has a processor (`NP-HW-HEXTILE-001` D-3).
- New open items and register rows for the assumed values listed in each design file.

# Gate 2: decisions needed

**Status:** working draft, 2026-12-26. Not a controlled document.

**Basis:** Phase 3 results. Every figure here is calculated or read from a datasheet; nothing is measured. Decisions already made are in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8.

## 1. The helmet's structure (decided)

**The principal accepted the lighter one-shell layout, D1 to D6, on 2026-12-26, with 20 tiles as the standard fit.** Source: [weight-report.md](../checks/weight/weight-report.md).

| # | Decision | Recommendation | If not |
|---|---|---|---|
| D1 | One shell with an inner socket frame, in place of two bowls | Yes. Largest single saving, about 550 g | Two bowls: about 2.85 kg worn at best |
| D2 | Power input, supercapacitor, fan, radios and storage off the head, on a cable. The safety processor and every enable line stay on the head | Yes, subject to Safety | About 190 g more on the head |
| D3 | Standard fit of 20 tiles in 34 sockets, with blanks elsewhere | Yes, with full population as an option | About 180 g more. With 20, 11 of the 22 fixed-zone light protocols and all four composites are refused ([layout34.md](../layout34/layout34.md)); this corrects the nine first reported |
| D4 | Ear notch, 57 mm high with flared sides | Yes. Ears clear on 95 % of modelled adults, against 5 % | The shell presses on the ears |
| D5 | Ceiling of 2.0 kg worn without support, target 1.7 kg | Yes, on judgement; no published limit was found | No basis for judging the design |
| D6 | On-ear cups or bone conduction, not around-ear cups | Yes. Audio to confirm `REQ-AUDIO-02` | Around-ear cups cost 12 tiles |

**Cheapest test before CAD:** the printed trial shell with the notch, ballasted from 1.7 to 2.8 kg, worn for 30 minutes.

## 2. Other decisions for the principal

| # | Decision | Recommendation | Source |
|---|---|---|---|
| D7 | Outer shell 3 mm smaller (`OI-SINK-10`) | Accept. A larger one is only 0.2 °C cooler. Recompute for one shell | [radial-stack.md](radial-stack.md) §8 |
| D8 | Socket depth 16 mm, so that T2 tiles fit later | Yes. About 2 mm on the outside | [radial-stack.md](radial-stack.md) §4 |
| D9 | Move the tiles out 1 mm, for the 4 mm net electrodes | Yes if D1 is accepted: electrodes fit 90 % of adults, not 77 %. Light loss to be checked | [radial-stack.md](radial-stack.md) §6 |
| D10 | Near-infrared light source | Measure samples of the Lumixtar 2835 and 3030, and Ushio SMT830D. Expect to lower the output or change the lattice: the only part that reaches the target makes about 15 W per tile, against 6.5 W designed | [electronic-candidates.md](../parts/electronic-candidates.md) |
| D11 | Light sensor for the standard tile | Vishay VEMD4080X02, in place of a part that cannot see 660 or 808 nm (`OI-HEXTILE-26`). For the 1064 nm tile, one type or two is still open | Same |
| D12 | Tile mix: how many standard and how many 1064 nm tiles | No recommendation yet; no document sets it | [parts-register.md](../parts/parts-register.md) |
| D13 | Tile contacts: seat tiles on their backs, one contact height, Mill-Max pins | Yes, if Safety accepts another way to set the connection order. The force band widens to about 0.3 to 0.6 N, and wipe is not assured (`OI-SHELL2-12`) | [mechanical-candidates.md](../parts/mechanical-candidates.md) |
| D14 | Damp insert in the EEG electrodes | Yes, for a trial. No thin, gel-free electrode that works through hair was found | Same |
| D15 | Clamp that pulls each tile from behind | Yes with two bowls. With D1 it is replaced by catches in the frame | [mechanical.md](mechanical.md) |
| D23 | **Decided 2026-12-26: LEDs first, fan as fallback only.** Closing the heat gap. Of the 22 fixed-zone light protocols, three pass at 25 °C and none at 30 °C | Efficient LEDs first (50 % or better), even if the light board changes. Fallback: a fan under a front cover, which puts a fan back on the head | [heat-options.md](../checks/heat-options/heat-options.md) |
| D24 | The 30 °C room limit for full output | Keep it | Same |
| D25 | Wellness presets that ask for 5 to 10 times the heat allowed at 30 °C | Ask Clinical to write dimmer ones as new protocols. Never clamp the present ones | Same |
| D26 | Vascular Baseline and the two 1064 nm files | Withdraw for now, with Clinical | Same |
| D27 | Goggles and ear cups detachable, worn only when a protocol uses them | Yes. The helmet is about 2.02 kg with both and 20 tiles | [lighter.md](../checks/lighter/lighter.md) |

## 3. For Safety first, then the principal

Safety must review [safety-circuits.md](safety-circuits.md) with the independent check, [H-safety-circuits.md](../review/H-safety-circuits.md), whose §7 is the question list.

| # | Decision | Recommendation |
|---|---|---|
| D16 | Read-back on all ten enable lines. Reopens the 2026-09-25 decision, which covers the cranial line only | Reopen, but only once faults N1 to N3 of the review are fixed. Version 1, which keeps the decision, leaves a stuck switch on five other outputs unseen |
| D17 | Safety processor pins. Version 1 leaves 6; version 2 is one short | Retire the five temperature inputs that have no wire, once the per-board over-temperature line is accepted |
| D18 | Over-temperature trip point: documents say 62 and 65 °C | Safety to rule. Not changed here |
| D19 | Contact limit: 10 kΩ in firmware, 5 kΩ in two requirements | Safety and Clinical to rule. Use the stricter until then |
| D20 | Stopping tDCS at once on power loss, without its 30 s ramp | Clinical to confirm |
| D21 | A temperature sensor on the scalp side | Yes, for Safety to weigh: one tile sensor reading falsely cool blinds both thermal layers |
| D22 | Nasal temperature and exposure limits (`OI-NASAL-02`) | Clinical and Regulatory. Blocks the probe |

## 4. Known faults carried into schematics

These are not decisions. Each must be closed, with a simulation where it applies, before its circuit is drawn as final.

- Safety review N1 to N7: output senses above the processor's pin rating, a test supply too weak for the switches, a normal stop read as a stuck switch, thin ground-diode margins, an over-voltage cut that does not latch, and a contact check with no detector.
- The tile's documented 70 °C fuse is in no tile circuit.
- Heat posts carry the whole thermal case and have never been tested.
- **The helmet cannot shed the heat most light protocols ask for** ([thermal.md](../checks/thermal/thermal.md)). All 20 tiles together can take about 18.7 W of electrical input in a 25 °C room and 13.9 W at 30 °C (12.2 and 9.0 W of heat), with no margin to the 42 °C limit. Of the eight light protocols checked that fit the standard 20, one passes, at 25 °C only.
- The hub outline has no room for the new safety parts. D2 changes it.
- 1064 nm dose figures assume a sensor response of about 0.90 A/W; the maker's curve reads about 0.6.

## 5. Changes owed to controlled documents after Gate 2

- `NP-DRV-SHELL-002` and `NP-HW-HUB-001`: 14 tail conductors, and the board count.
- `NP-ART-001`: board count, 20 contacts, and rows for the EEG net, its amplifier board, goggle board, heat-spreader parts and module tester.
- `NP-MOD-ID-001` MODID-2: per-helmet key (`OI-PRIV-82` Q5 A).
- `NP-FW-HEXTILE-001` §5.2a and `NP-HW-HUB-001` §9.5: every tile has a processor (`NP-HW-HEXTILE-001` D-3).
- New open items and register rows for the assumed values listed in each Phase 3 file.

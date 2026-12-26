# Module ID, module tester and test bench: scope

**Date:** 2026-12-26

**Status:** requirement from the principal, recorded before design. Nothing here is designed or built.

## 1. What the principal asked for (2026-12-26)

1. **Every module has a unique ID** that can be read, stored with [SHDR](../../../docs/GLOSSARY.md#shdr) (System Health Data Record), and used to find the module in a helmet when a prediction is made about it.
2. **A module that is not in a helmet can have a prediction too.** A module tester socket reads its ID, "among other things". The principal compares it to a battery tester.
3. **The module tester is available to warranty owners of several helmets**, who may keep spare modules and move them between helmets. It can also be part of the test bench.
4. **The test bench can test every piece of hardware directly.** The module tester is one piece of it.

## 2. What already exists

| Item | State | Source |
|---|---|---|
| 8-byte unique ID in every tile, read over I2C | Specified. The hub's code to read it is built; no tile exists | `NP-HEX-ZM-001` §4.1 |
| Which module is in which socket | Specified and built in hub firmware | `NP-HEX-ZM-001` §4 |
| Wear totals kept inside the tile: sessions, insertions, heat, throttling, last light reading, manufacture date | Specified. They travel with the module, so a tester could read them with no helmet present | `NP-MOD-ID-001` §5.2 |
| ID as stored in SHDR: a scrambled form (`module_ref`) made with a key that **one helmet** holds. It is stable within a helmet and cannot be matched across helmets, even one owner's. The raw ID never reaches the fleet database | Decided by the principal 2026-12-25 (`OI-PRIV-82` Q5 A); the fleet database uses it. `NP-MOD-ID-001` MODID-2 still says one key per owner's group and is out of date | `oi-priv-82-shdr-fields-linked-to-named-owner.md` §11.5; `ci/shdr/shdr_fleet_schema.sql` |
| Predictions go back to the helmet that sent the report, and show in the app | Decided (`OI-PRIV-82` Q8 A, Q10 A), not built | Same brief, §10.2 |
| Upload of any module ID | `OI-UPG-07` still reads open. The per-helmet key is one of the answers it lists | `NP-REG-UPG-001` §9 |

## 3. What is missing

| # | Gap | Proposed answer |
|---|---|---|
| G1 | Only tiles have an ID in the documents read so far. The nasal probe has no per-unit identity and the audio cups have no module ID. Goggles, ear clip, pads and EEG net are still to be checked | Decide per part: give it an ID, or write down why it needs none |
| G2 | Nothing turns a returned prediction into a place | The helmet that reported the module matches `module_ref` to its own socket map, so the app can say "helmet 2, socket 14" |
| G3 | **A module that has left the helmet that reported it.** The prediction names it by that helmet's key, so neither another helmet nor a tester can recognise it | Match on the owner's side, with no change to the fleet: each helmet gives the owner's app the pair (its `module_ref`, the module) for every module it has held, kept in the warranty owner's sealed store (`REQ-SHDR-10`). The tester or the next helmet reads the module, and the app looks it up. **To check:** `NP-MOD-ID-001` §4.1 says the raw ID never leaves the device, so the pair may need its own owner-only alias |
| G4 | No document names a module tester, a test bench or test access on any board | Design work, §4 and §5 |
| G5 | A person holding several spares cannot tell them apart by eye | A short printed code on each module, shown by the app and the tester. **To check:** that a printed code does not undo the scrambling in `MODID-1` |
| G6 | The fleet's history of a module restarts when it moves to another helmet, a cost accepted with Q5 | The wear totals inside the module travel with it. Check that they are enough for a prediction after a move, and for a spare that has never been in a helmet |

## 4. Module tester

- **Must do:** read the ID and check its CRC; read the wear totals; match the module to a prediction; say good, wear noted, or replace.
- **To consider, with the reason each check is worth having:** contact resistance, temperature sensor, light sensor, LED forward voltage at low current, light output against a built-in reference, seat detection.
- **Constraints:**
  - It uses the same 20-contact socket as the helmet, so a tester pass means the module works in a helmet socket.
  - Lighting a module outside a helmet is an eye hazard the helmet's interlocks do not cover. Any light test needs a closed, interlocked, light-tight cover and its own safety review. A version with no light test is the simplest one.
  - It cannot make a module stimulate a person.
  - Its reading is about the module only, so it holds no user health data. Encrypted transfer applies (`CLAUDE.md` §23).
  - Repeated testing wears the contacts, so an insertion in the tester counts toward the module's insertion total.

## 5. Test bench

One row per piece of hardware: board, tile type, hub, goggles, audio cup, nasal probe, ear clip, pads, EEG net, cables, wiring node, coils and fluxgates, latches, fan, shell sealing and shielding. For each: what is tested, how it is connected, the instrument, the pass limit and its source, and who runs it (factory, Depot, service partner or owner).

- **Every board needs test access**, so this feeds the schematics (Phase 4) and layouts (Phase 5). It cannot be left to the end.
- Existing first-article and bench checks (`NP-FAI-001`, the `SH2-DRC`, `HT-DRC` and `HUB-DRC` lists) are reused, not repeated.
- Safety cut-offs are tested on real hardware by forcing each fault. A test mode never bypasses the safety MCU.

## 6. Questions for the principal, at Gate 2

**All three were answered on 2026-12-26: the recommendations are accepted** ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, G2-5 to G2-11).

1. Is the owner's tester a stand-alone device with its own screen or light, or a socket that needs the app? **Recommended:** a USB-C socket that needs the app, with a simple light for good or replace.
2. Does it test light output? **Recommended:** not in the owner's version. The Depot and factory versions do, inside a closed cover.
3. Which parts beyond tiles get an ID? A list with a recommendation per part will come from the design session.

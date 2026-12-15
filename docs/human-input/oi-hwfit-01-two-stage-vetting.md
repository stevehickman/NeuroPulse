# Question for Software and Hardware Engineering, with Safety: OI-HWFIT-01, where a protocol is checked against the rules and against the modules fitted, and who lists the rules

**Status:** DRAFT, not sent. Drafted 2026-12-10 from `OI-HWFIT-01` (raised 2026-11-03), with every code claim of the item
traced again on `main` (`6a51e004c`) the same day. Recommends option A, with (a) to (e) as in §5; asks Safety for (f).
Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#823](https://github.com/stevehickman/NeuroPulse/issues/823) (the protocol admission path:
`OI-SW03-01`, `OI-HWFIT-01`, `OI-NPPS-COMP-01`).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-HWFIT-01` in `docs/status/pending-decisions.md`, on [the principal](../GLOSSARY.md#the-principal)'s
direction of 2026-11-03).

**To:**
- Software Engineering (the App Lead and the shared core's owner): options A, B and C, and questions (a) to (e);
- Hardware Engineering (the owner of the module designs): question (a), and what a design is for (e);
- Safety: question (f), the list of immutable rules and where each is enforced;
- Firmware, consulted on (a) and (d), which touch the hub's own tables and its load step.

**Response needed:** an option, an answer to each of (a) to (f), a short rationale for each (`CLAUDE.md` §18), anything
that would reopen it, and a name, role and date for each answer.

## 1. The question

The principal set the principle on 2026-11-03. A change to a module design can change which modalities one module
carries, and a protocol may need modules to share capabilities: [PBM](../GLOSSARY.md#pbm) on three wavelengths at every socket of a zone needs
a module that carries all three. So a protocol is vetted in two stages.
- **Stage 1, legality.** It parses, compiles and follows every immutable rule (the [irradiance](../GLOSSARY.md#irradiance) ceilings and the rest).
  This must cover all of them.
- **Stage 2, usability on this helmet.** (a) Which module designs exist, which can be decided statically. (b) Which
  modules are fitted in the sockets now, which only the helmet can say.

The two stages need not run in one place. The item asks whether the whole of it is done somewhere. **It is not** (§2).

Plain form: **before a person sends a protocol to a helmet, where is it checked that the protocol breaks no rule and
that the modules fitted can carry it, and who writes the rules down?**

## 2. What is known (read on `main`, 2026-12-10; read from the code, not run)

### 2.1 What changed since the item was written

- **The React web app is deleted** (2026-12-06, `oi-ui-kmp-05-swift-app-retirement-plan.md` §12). **The item's "the
  web keeps its manual tier control" refers to that deleted app** (its `App.tsx` tier dropdown). No Compose host has a
  manual tier control (searched `app/NeurOneUI`).
- **The [SwiftUI](../GLOSSARY.md#swiftui) app and the Windows project are deleted** (same file, §10 and §11). The apps are one Compose
  Multiplatform [UI](../GLOSSARY.md#ui) (`app/NeurOneUI/`: Android, the iOS host, desktop, and web as [WebAssembly](../GLOSSARY.md#webassembly)) on one Kotlin core
  (`common/core`). Where the item says "Kotlin and Swift" or "the Kotlin, Swift or Windows apps", read "the Compose
  app".
- **The web's fit check survives, with no caller.** `evaluateProtocol` and `MODALITY_REQUIREMENTS` moved to
  `common/lib/protocolEligibility.ts`. `MODULE_TYPES` and `NPSimulatedInventoryProvider` are still in
  `common/lib/helmetInventory.ts`, whose header still says no [GATT](../GLOSSARY.md#gatt) characteristic exposes the inventory
  (`helmetInventory.ts:5-8`). Only their own tests call them (`protocolEligibility.test.ts`,
  `protocolEligibilityWavelength.test.ts`); `wavelengthRules.ts` imports a type. The retirement lists "which module is
  fitted in each socket, and zone coverage by modality" as gap (2) it leaves.
- **The tier now has a source** (the item's question (0), built 2026-11-03): `DEVICE_TIER`, read by
  `NeurOneGattManager.deviceTier` (`NeurOneGattManager.kt:96`) and turned into the menu's tier by `deviceTierFor`
  (`common/core/.../protocol/NPProtocolLibrary.kt:122-126`), never [T2](../GLOSSARY.md#t2) on any doubt.
- **The menu has a socket presence check** (`NP-SW-001` `SWR-TC-05` (c), built 2026-12-03), described in §2.4.

### 2.2 Stage 1, legality

- The shared core parses, validates and compiles (`common/npps-core`). As the item records, the compiler refuses a dose
  the descriptor cannot carry rather than clamping it, applies the zone model's danger and caution gates, the one-tile
  PBM rule and the command limit, and stamps the hardware version. These were not re-checked one by one for this brief.
- The per-channel bound is still the channel's full-scale output, now read from the hardware profile: 403 mW/cm² at 660
  and 808 nm, 28 at 1064 nm (`hardware/profiles/hw-v1.json`; `compiler.rs:142-144`). The 400 mW/cm² peak of
  `CLAUDE.md` §3 is held by the drive stage (U3, `REQ-TDRV-01`).
- The weighted-sum average and the pre-signing check are not built (`CLAUDE.md` §3: `OI-HEXTILE-30`, `OI-HEXTILE-31`).
- **There is still no list of the immutable rules with the place that enforces each.** So stage 1 cannot be called
  complete from the repository. The nearest thing is `oi-sw03-01-refusal-independence-table.md` (DRAFT): a 31-row
  reading of what in the hub or the [safety MCU](../GLOSSARY.md#safety-mcu) also enforces each app and core refusal. It is evidence for such a list,
  not the list.

### 2.3 Stage 2 (a), which module designs exist

Four tables. None is generated from another, none is in the [Rust](../GLOSSARY.md#rust) core, and none is tied to a hardware version.

| Where | What it holds | Who reads it |
|-------|---------------|--------------|
| `common/lib/helmetInventory.ts` `MODULE_TYPES` (`:100-141`) | Eight part numbers (`ZM-PBM-DUAL` to `ZM-COMBO-TRI`) and the elements each carries | Nothing outside tests |
| `common/lib/protocolEligibility.ts` `MODALITY_REQUIREMENTS` (`:58` on) | The element types each modality needs | Nothing outside tests |
| Firmware `np_module_map.h` `np_elem_type_t` (`:233-250`) and the per-socket inventory | Element types, frozen append-only; each module streams its own elements at power-on when its [UID](../GLOSSARY.md#uid) changes (`:35-40`) | The hub's placement check |
| Firmware `np_zone_notify.h` `np_zn_module_type_t` (`:117-124`), mirrored by Kotlin `ZoneModuleType` (`ZoneModuleInfo.kt:33-45`) | Four tile types on the wire: [T1-A](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) base PBM, T1-B dual electrode with reduced PBM, T1-C 1064 nm, T2-D 1170 nm | The app's inventory, the setup wizard and the menu |

- **Nothing maps the wire's four tile types to the eight part numbers.** So the app cannot say which part a reported
  T1-B is, or which elements it carries.
- **The firmware has no part-number table.** It knows element names, and for a fitted module the elements that module
  reports. "The firmware table as the source" (question (a)) can therefore only mean those names and the wire types, not
  the designs.
- **A per-version hardware profile now exists** (`hardware/profiles/hw-v1.json`, `OI-HWPROF-01`) and carries other
  per-version constants. It holds no module designs.

### 2.4 Stage 2 (b), what is fitted now

- The hub reports a live socket-keyed inventory (`ZONE_MODULE_STATUS`; `NeurOneGattManager.zoneModules`,
  `NeurOneGattManager.kt:331`): per socket, one of the four tile types, present and fault. It carries a type, not the
  element list the hub's module map holds.
- `AppServices.kt:580-591` gives the protocol library three facts: the tier; whether any socket holds a 1064 nm tile;
  and the set of sockets holding a module, or null until the helmet reports.
- `NPProtocolLibrary.hardwareAvailability` (`NPProtocolLibrary.kt:444-486`) then decides:
  - no helmet connected: unavailable;
  - a protocol that needs 1064 nm passes if a 1064 nm tile is fitted anywhere (`:466`);
  - every socket of a named PBM zone must hold a module (`emptySocketsFor`, `:492-502`). **Any reported type passes,**
    so a socket holding a 1170 nm deep tile counts for a zone that needs 660 nm;
  - electrode modalities are not checked against sockets (only PBM blocks are read, `:497`), nor are
    clinician-selected targets (`:488-491`);
  - a composite is judged layer by layer (`:449-462`), not on the plan it would compile to (no composite compiler
    exists, `OI-NPPS-COMP-01`).

### 2.5 The hub, the last line

- **At load** the hub refuses a socket that is not wired on the bound layout (`np_layout_check_protocol_addresses`,
  `np_layout_bind.c:52-69`, `NP_HUB_ERR_BAD_ADDRESS`). That is geometry, not what is fitted.
- **At each socket command** `np_sock_disp_command` checks that every named socket holds every emitter the command
  lights (`np_socket_dispatch.c:203-224`, `np_module_map_check_placement`), and drives all named sockets or none. On a
  refusal the runner logs an [SHDR](../GLOSSARY.md#shdr) fault and aborts the session with `NP_ABORT_MOD_FAULT` (`np_session_runner.c:201-212`).
- Every transcranial drive is then refused at `np_pbm_power_admit`, which returns false until the governor is built
  (`np_pbm_power_gov.c:53-59`, `OI-FWHUB-09`).
- Socket dispatch admits only the two PBM tile types. Electrode modalities are not socket-dispatched until
  `OI-MMSOCK-02` closes (`np_socket_dispatch.h:21-25`).
- The session's fitting is recorded on the helmet as [UHDR](../GLOSSARY.md#uhdr) (`SWR-HV-02`, `np_session_fitting.h`).
- A refusal at load for a protocol the fitted modules cannot carry is not decided. The item cites `SWR-HV-04` and "H4
  (v)" here; those decide the refusal for another **hardware version** (`SWR-HV-04` in the app, `SWR-HV-08` in the hub),
  not the fit.

So an unfit protocol is stopped at the first command of the session, with no list of what to fit.

### 2.6 The item's eight gaps, as they stand today

| # | Gap, as the item states it | Today |
|---|----------------------------|-------|
| 1 | No statement of the immutable rules and where each is enforced | Unchanged |
| 2 | No single authority for module designs, no versioning | Unchanged, and wider: four tables (§2.3), two of them with no caller |
| 3 | No socket-level fit check in the Kotlin, Swift or Windows apps | Changed: the Swift and Windows apps are gone. The Compose app checks that a named PBM zone's sockets hold a module, not which elements (§2.4) |
| 4 | The one check (web) runs on a simulated inventory, off the upload path | Changed: the web app is gone. The check survives in `common/lib` with no caller |
| 5 | The availability gate is a tier and a boolean, and the tier had no source | The tier is built. The 1064 nm yes/no remains, with the presence set beside it |
| 6 | The web offers a partly covered zone while the hub drives all named sockets or none | Changed in the app: the Compose menu greys a named zone with any empty socket, which matches the hub. **Unchanged in the requirement:** `NP-NPPS-REF-001` `REQ-NPPS-19` still says partial coverage is "eligible but degraded", verified only by the tests of the uncalled TypeScript |
| 7 | The compiled descriptor says which element each socket needs, and no app derives it | Unchanged |
| 8 | A composite's stage 2 is checked layer by layer, not on its compiled plan | Unchanged; waits on `OI-NPPS-COMP-01` |

## 3. Who or what is affected

| Case | Today | Under the recommendation (§5) |
|------|-------|-------------------------------|
| A person whose helmet suits some protocols and not others | The menu greys a protocol for an empty socket in a named PBM zone, but offers one whose zone holds the wrong tile. That session aborts at its first command (once the power gate admits anything), and nothing says what to fit | The menu greys it before upload and names, per socket, the elements missing and the parts that would supply them |
| An owner or clinic buying modules | No app says which part makes a protocol runnable | The same list names the candidate parts |
| A change to a module design (the principal's three-wavelength example) | Up to four tables edited by hand, with nothing checking that they agree | One data file, versioned with the hardware, from which the rest are generated or checked |
| Safety and regulatory evidence | Nobody can show that every immutable rule is enforced somewhere before signing | Safety's table (f) names each rule's enforcement point and its test |

Nothing is live: no unit has shipped, and every transcranial drive is refused at the power gate. Every option can still
be taken.

## 4. Questions

### 4.1 The option

- **A. One function in the shared core over the compiled descriptor (recommended).**
  - Module designs as versioned data in `common/`; a function in `common/npps-core` that takes a compiled descriptor
    (or a composite's plan) and an inventory, and returns per socket the elements needed and missing, with the parts
    that would supply them; the inventory from `ZONE_MODULE_STATUS`; shown before upload on every platform; the hub's
    placement check unchanged as the last line.
  - *Costs:* the data file and its generators; the function and its tests; one call through the bindings that exist
    ([JNI](../GLOSSARY.md#jni), the C [ABI](../GLOSSARY.md#abi), WebAssembly). The inventory frame carries a tile type, not elements, so the data file must map each
    wire type to one element set. *Assumed, for Hardware to confirm:* a wire type always means one element set.
  - *Buys:* the least duplication, and the only option in which the app's answer and the hub's cannot drift, because
    both read the descriptor's bytes. Today's presence check becomes a special case of its answer.
- **B. Port the TypeScript check into the Kotlin core.**
  - As written, B kept the web's check and ported it to Kotlin and Swift. With the React and Swift apps gone, it means
    porting `evaluateProtocol` into `common/core`, which every Compose host reaches.
  - *Costs:* the rules stay in at least two places that nothing ties together (the Kotlin port and the hub's C), three if
    the TypeScript stays. It reasons from the `.npps` modalities, not from the descriptor the hub enforces, so it can
    disagree with the hub. The item weighed B against `CLAUDE.md` §20 and §22; with every app on one Kotlin core, §20 is
    met for the apps, but the check stays apart from the descriptor.
  - *Buys:* the quickest path, from code that already has tests.
- **C. Leave stage 2 to the hub's run-time refusal.**
  - *Costs:* the person learns at session start, with no list. The menu keeps only the presence check.
  - *Buys:* nothing to build.

### 4.2 The six questions, as the item lays them out

**(a) Authority for module designs** (Software and Hardware; Firmware consulted).
- (i) One data file in `common/`, read by the core, with the TypeScript, Kotlin and firmware tables generated from it or
  checked against it (**recommended**); or the firmware as the source, which (§2.3) can only supply element names and
  wire types, not designs.
- (ii) Versioned with the hardware version: yes, as part of the per-version hardware profile (`hardware/profiles/`)
  (**recommended**), or separately.
- (iii) One mapping from the wire's tile types to part numbers and element sets, owned by Hardware.

**(b) Where the fit check lives** (Software). A function in the shared core over a compiled descriptor (or a composite's
plan) and an inventory, returning per socket the elements needed and missing and the candidate parts (with A); or a
port in the app (with B). The item cites `CLAUDE.md` §22 for "written once, reached from every platform". *The drafter's
reading, to confirm:* a fit check is neither real-time nor cryptographic, so §22 does not by itself require Rust. The
reason for the core is that the descriptor is produced there.

**(c) Presentation at load** (Software). Whether the list of shortfalls and candidate parts is shown before upload
(**recommended: yes**). And whether a partly covered protocol is "usable" (the deleted web's policy, and `REQ-NPPS-19`'s
"eligible but degraded") or "not loadable, with the list" (**recommended**, because the hub drives all named sockets or
none, and the Compose menu already greys it). Either answer amends `REQ-NPPS-19` or `SWR-TC-05`, whichever disagrees.

**(d) Authority** (Software, Firmware consulted).
- The app's answer is advice. The hub's placement check stays the authority and fails closed when the inventory changes
  between the app's check and the session start (**recommended: confirm**).
- Whether the hub also refuses at load time, beside `np_layout_check_protocol_addresses`, so the person hears it at
  upload and not at session start. *Costs:* a Class B hub change, and a way for a refused upload to say why (that is
  `OI-FWHUB-35`'s question, not this one's). **Recommended: yes, as its own requirement, after A.**

**(e) Which modules count as available** (Software and Hardware). The sockets as fitted now, as the principal described
(**recommended**); or also modules the [warranty owner](../GLOSSARY.md#warranty-owner) holds but has not fitted. Nothing models the second, it would be
SHDR-class, and it would need a store and a consent path. Candidate parts are named from the design data, not from
anyone's stock.

**(f) The stage 1 list** (Safety).
- Who writes the table of immutable rules and their enforcement points. **Recommended: Safety, with Software tracing
  each row to the code.**
- Where it lives. Not proposed here: it is a controlled-document decision.
- Whether each missing rule is built into the compiler or into the pre-signing check (`OI-HEXTILE-31`).
- A starting shape, for Safety to change: rule; its source (`CLAUDE.md` §3, a standard, a hazard control); each place
  that enforces it (compiler, pre-signing check, hub load, hub dispatch, safety MCU, drive hardware); its test
  (`@verifies`); status. `oi-sw03-01-refusal-independence-table.md` supplies part of the enforcement column.

## 5. Recommendation

**Option A, with (a) one data file in `common/`, versioned in the hardware profile, its tile-type mapping owned by
Hardware; (b) a core function over the compiled descriptor; (c) the list before upload, and a partly covered protocol
not loadable, with the list; (d) the app advises and the hub's placement check decides, with a load-time hub refusal as
its own requirement after A; (e) fitted now only; (f) Safety writes the table before any stage 1 work is called
complete.**
- **A** is the only option in which the app and the hub judge the same bytes, so the app cannot offer what the hub will
  refuse.
- **(c)** follows from the hub's all-or-nothing drive. "Eligible but degraded" names a stimulus the hub cannot deliver.
- **(f)** first, because without it nobody can say stage 1 is complete.

## 6. What follows a ruling (not started)

1. **Requirement rows first** (`CLAUDE.md` §18, §21). *What fails without them:* a person is offered a protocol that
   aborts at its first command; a design change leaves two tables disagreeing; a rule has no enforcement point. Trace:
   `SWR-TC-05`, `REQ-NPPS-19`, `SWR-HV-02`, `SWR-HV-04`, `SWR-HV-08`, `REQ-FWHUB-64`, `OI-HEXTILE-31`.
2. **The design data file and its generators** (`common/`, `CLAUDE.md` §20), with the profile change under
   `OI-HWPROF-01`, and a gate that fails when a generated table disagrees with it.
3. **The core function and its bindings** in `common/npps-core`, and the menu reading it in place of the 1064 nm
   yes/no and the presence set. The shortfall text as keys in all eleven locales (`CLAUDE.md` §17).
4. **Retire or keep the uncalled TypeScript** (`evaluateProtocol`, `MODULE_TYPES`, `NPSimulatedInventoryProvider`), and
   move `REQ-NPPS-19`'s verification to the new tests.
5. **Safety's table** (f), and the missing rules built where it says.
6. **Records:** an entry in the decisions log through the fragment's `## LOG`.

## 7. What I need back

- An option: A, B or C.
- An answer to each of (a) to (f), or the parts you would change.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it. For example: a module whose elements cannot be read from its tile type, which would
  make A's mapping wrong and need a richer inventory frame.
- Your name, role and the date.

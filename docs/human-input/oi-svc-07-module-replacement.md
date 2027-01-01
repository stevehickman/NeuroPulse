# Question for the principal: OI-SVC-07, what the zone-module replacement procedure may say about release effort, the gasket and the parts

**Status:** ANSWERED 2026-12-10 by [the principal](../GLOSSARY.md#the-principal): **Q1 A, Q2 A, Q3 A** (the recommended options). Recorded in `docs/external-facing/service-procedure-repair.md` R1, `docs/external-facing/service-tier-b-electronics-repair.md`, `OI-SVC-07` and `docs/status/completed-decisions.md`. Asked by [NeurOne](../GLOSSARY.md#neurone) Hardware (the work on `OI-SVC-07`, 2026-12-09), to the principal as service owner, with Mechanical Engineering and Quality for Q2. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

> **Answer, 2026-12-10 (the principal):** accept the recommendation on each question. **Q1 A:** R1 states no release or extraction force; release the cluster clamp, lift the module on its spring, and stop without prying if it does not come free. **Q2 A:** a technician looks only and sends the helmet to the Depot on any tear, cut, embedded debris, flattening, lifted edge or contact-pad damage; no measurement, and a gasket is never cleared as good. **Q3 A:** a replacement module is supplied by NeurOne through the Depot only, in the same type as the one removed, and R1 names no part number until the tile tooling is committed. No figure was set, so no register row is added. **Reopens:** Q1 if `OI-SHELL2-03(b)` or the [HFE](../GLOSSARY.md#hfe) formative produces a stated clamp effort; Q2 if `FAI-IPX-02` is run and shows a field-measurable criterion predicts leakage; Q3 when the tile tooling is committed (part numbers) or the supply route changes.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326)

**What this is.** `OI-SVC-07` says the zone-module replacement (`docs/external-facing/service-procedure-repair.md` R1) has no extraction-force limit, gasket check or part numbers, "because the eject lever and the self-sealing gasket are designed and not committed to tooling". Reading the documents R1 cites showed the [open item](../GLOSSARY.md#open-item)'s premise is partly out of date: **the eject lever it names was retired**. This request records what the documents fix, what they do not, and three decisions only you can make. Nothing here is a decision until it is recorded in the owning file and the log.

## 1. What the documents already fix (each with its source)

| Item | What is fixed | Source |
|------|---------------|--------|
| Release mechanism | **One over-centre lever-throw clamp per cluster of 3 to 7 tiles**, with a spring plunger per module. Releasing it lifts the plate and the modules **pop on their own ejector springs**. Swapping one module therefore releases its whole cluster; the others stay in by gasket friction. The clamp is reached **only with the bowls open** (four corner latches), and no modality can run while they are open. | `NP-HEX-ZM-001` §5.4a, FLUSH-1; §5.5 |
| The per-module eject lever | **Retired.** Its figures (≤1 N at the tip, 3:1 advantage, 10–12 mm arm) belong to the retired design and are **not requirements of the current one**. `docs/reference/durability-maintenance.md` §7.1 still lists the lever, the Hirose FH34S [ZIF](../GLOSSARY.md#zif) connector and the 1,000-cycle [FPC](../GLOSSARY.md#fpc) rating as "locked"; that table pre-dates the hex-tile decision and is stale on those three rows. | `NP-TOOL-HEXTILE-001` §1.2 row F-08; `NP-HW-HEXTILE-001` §7.1 (FH34S "not usable here"); `docs/superseded/np_hw_fpc_001.md` banner |
| Extraction or release force | **No figure exists.** The retired ≤1 N has no equivalent; the clamp carries **34.2–57.0 N** plate load over 19 contacts (a computed load, not a limit), and whether that is one-handed-achievable at Parkinson's H&Y II–III is open. | `NP-DRV-SHELL-002` §5.1.5, §5.1.6, `OI-SHELL2-03(b)`; `NP-RISK-004` RISK-22, `OI-RISK4-03`; `OI-HFE-04`; MT-25 and MT-26 (`docs/status/manual-test-index.md`) |
| Module-to-socket connection | **Not a connector.** A 19-contact compression pad array (two staggered rows, 9 + 10 at 2.00 mm), seated by the clamp plunger. Contact force 0.3–0.5 N, **wipe ≥ 0.30 mm, ≥ 1,000 cycles** as a bench design-rule check that **has not been run**; the usable working deflection is unstated (`OI-SHELL2-12`). | `NP-DRV-SHELL-002` `SH2-DRC-08`, §9.1; `NP-HEX-ZM-001` §3 |
| Gasket | **Co-moulded on the tile body**, [Shore](../GLOSSARY.md#shore-hardness) 40–50 A medical silicone, D-section, continuous round the hex perimeter, about 20 % compressed when seated, no user re-sealing. **Section dimensions are TBD** (blocked on the bezel decision, `OI-HEXTILE-01`) and the feature is marked BLOCKED. The older 2.5 × 2.0 mm figure belongs to the retired module and is carried only as a starting point. The design has **no separately replaceable module gasket**; the only replaceable gasket in the record is the **conductive parting-plane gasket** between the bowls, a different part. | `NP-TOOL-HEXTILE-001` F-TH-06, F-TH-07, THEX-MDR-08; `NP-HEX-ZM-001` §5.6 |
| Gasket qualification | **FAI-IPX-02 [BLOCKING]:** every populated tile removed and re-inserted 10 times at user pace, no tools, no re-sealing, then the full [IPX4](../GLOSSARY.md#ip-code) spray, with zero ingress. About 300 swaps over about 30 independent seals. **Never run:** it needs production-intent modules, and `OI-FAI-03` asks whether the figure scales. `FAI-IPX-03` (10× inspection, compression set < 10 %) and `FAI-IPX-04` (damp-heat ageing, < 15 %) are factory sample checks. | `NP-FAI-001` §5; `NP-QMS-DC-001` |
| Seal budget | **No per-tile seam budget** (`OI-THEX-03`), so the claim that about 30 gaskets in series hold IPX4 is unbudgeted (`RISK-16`, raised to HIGH). | `NP-RISK-003` RISK-16; `NP-TOOL-HEXTILE-001` §7 |
| Part identification | **No module part numbers exist.** The tooling document says service inventory is "1 body, N element populations" and lists none; the tile types are [T1-A](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) (base), T1-B (electrode), T1-C (1064 nm) and a Pro 1170 nm type. The **raised type mark is designed, not built and not in tooling**, and which face carries it is unresolved (`OI-HFE2-06`). | `NP-TOOL-HEXTILE-001` §6; `docs/external-facing/zone-module-placement-guide.md`; `NP-HFE-002` |
| Source of modules | **Not stated.** `docs/reference/service-network.md` lists spares for plugs, port covers and rim guards, and none for modules. Supplier category for the co-moulded part is open (`OI-THEX-06`). | `docs/reference/service-network.md` §8.3 (the spares table; no module row) |
| Retired checklist | `NP-FAI-ZM-001` is retired; its accessibility items FAI-A09 to A15 (including the ≤ 1 N lever) were **not carried forward** into `NP-FAI-001`. | `docs/superseded/README.md`; `docs/status/manual-test-index.md` MT-25 |

## 2. What this changed in the draft procedure

R1 said "the eject lever frees it with light force", "look at the connector and the gasket" and "the type is the raised mark". All three describe the retired design or a feature not in tooling. R1 is corrected in the same change to describe the cluster clamp, the contact pads and the type marks as designed, **with no force, tolerance or part number added**. A corrected R1 still describes a design that is not built, and it stays a draft.

## 3. Questions

**Q1. What may R1 say about the effort to release or remove a module?**

- **A (recommended, and what R1 now does).** State no figure. R1 says: release the cluster clamp, lift the module on its spring, **stop if it does not come free and do not pry**. A qualitative stop needs no derivation and invents nothing.
- **B.** Hold R1's release step as "not issued" until `OI-SHELL2-03(b)` and the HFE formative give a clamp input force and a measured release behaviour, then write that.
- No option here sets a number. Any figure would need a derivation first (`CLAUDE.md` §18); the retired ≤ 1 N is not one for this mechanism.

**Q2. How may a technician judge a worn gasket?** *(with Mechanical Engineering and Quality)*

- **A (recommended).** Look only, and send to the Depot on any tear, cut, embedded debris, flattening, lifted edge or contact-pad damage. No measurement. This is the stop list R1 already has, and it clears nothing as good.
- **B.** Adopt `FAI-IPX-03` (10× inspection, compression set < 10 %) as the field check. It needs a magnifier and a calibrated comparator at tier B, and the figure is a factory criterion on cycled samples. `FAI-IPX-02` has never run, so nothing yet shows the figure predicts field leakage. If chosen, the criterion gets an open item and a register row (`CLAUDE.md` §19).
- **C.** Remove the judgement from tier B: any module a technician is unsure of goes to the Depot.

**Q3. How are replacement modules identified and supplied?**

- **A (recommended).** Decide the route now and the numbers later: a replacement module is supplied by NeurOne through the Depot only, in the same type as the one removed, and R1 names no part number until the tile tooling is committed (`OI-HEXTILE-01`, `OI-HEXTILE-02`; `OI-THEX-06` for the supplier category).
- **B.** Wait on both route and numbers until the tooling is committed.
- Either way, **no part number is assigned by this request.** The gasket is not a separate part under the current design, so a worn gasket means a new module.

## 4. What you need to send back

Per question: the option, a short rationale, conditions that would reopen it, and your name, role and date. Record it in `service-procedure-repair.md` R1 and in the log.

## 5. Not decided here

- **Whether tier B may open the bowls.** The clamp is reached only with the bowls open, so R1 now says to open them. Wearers do the same (the placement guide), and the scope of what a tier B shop may open is `OI-SVC-04`.
- **The corrected §7.1 table.** `docs/reference/durability-maintenance.md` §7.1 is a locked table; correcting its three stale rows is a locked-decision change for its owner, raised as `OI-SVC-11` (first numbered `OI-SVC-10`, a number #1340 also took for another item; renumbered 2026-12-10) and not edited here.
- **A register row.** No figure was chosen, so no row is added (`CLAUDE.md` §19). The missing release-force figure is carried by `OI-SHELL2-03(b)` and `OI-RISK4-03`, and the gasket section by `OI-HEXTILE-01`.

## 6. Principles recorded: what an owner opens, and what an owner does not (2026-12-23)

**[The principal](../GLOSSARY.md#the-principal) ruled these as design principles for every part of the helmet and its accessories.** They carry no figure. Which part falls on which side is not decided here (`OI-SVC-15`), and a part with no written reason to be owner-openable falls on the closed side.

0. **The default is closed.** Unless there is a specific reason for the owner to open something, it is not easy to open. The default is to minimise the owner's ability to do inadvertent damage to their equipment. A part is owner-openable only because a reason is written down for it (the module swap is one: owners change modules as they switch protocols).
1. **A part the owner should not open is not easy to open.** Otherwise someone eventually will.
2. **A part the owner should open is easy to open,** so the owner does not break it opening it.
3. **No tool that is easily lost.** Opening an owner-openable part does not depend on a loose, small or single-use tool.
4. **Latches latch.** A latch does not open by accident.
5. **No lever arm catches** on a sleeve or on another part of the helmet.
6. **If an owner needs a tool, it is a standard tool** (a screwdriver, a hex key) **or NeurOne supplies it.** A unique or uncommon tool is avoided wherever possible.

**What this settles in this brief.** **Owners swap modules (the principal, 2026-12-23, option A of the question put that day):** an owner must be able to, because they will change modules as they switch protocols. The module and its cluster clamp, and so the bowls that cover them, are owner-openable by decision, not by inference. The bowls are opened by the wearer for a module swap (the placement guide, `NP-HEX-ZM-001` §5.5), so by principle 2 they are an owner-openable part. R1's "open the bowls" step is therefore consistent with the design intent, and the corner latches and cluster clamp lever must meet principles 4 and 5. It does not settle whether a tier B shop is wider than an owner (section 5, first bullet), or whether the four corner latches are tool-free today: no document says.

**What it does not settle.** Which parts are owner-openable and which are not (the storage, the safety electronics and the shielding are the likely second group); what makes the second group hard to open; and whether the present latch and clamp designs meet principles 3 to 5. Those are `OI-SVC-15`, owned by Hardware and Mechanical Engineering. No design is changed by this ruling.

## 7. Amendment of 2026-12-24 (the principal): partner spares

**Partners may hold an inventory of spare modules if they choose to, for faster turnaround.** This amends Q3 A (replacement modules from NeurOne through the Depot only): a replacement module still comes from NeurOne, in the same type, **through the Depot or from the partner's own stock.** The warranty service has to send the partner a replacement for a spare it used (`docs/human-input/oi-svc-01-warranty-and-depot-terms.md` section 0f). R1 step 5 says so. Part numbers are still open until the tooling is committed.


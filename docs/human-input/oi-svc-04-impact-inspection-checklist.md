# OI-SVC-04: the tier B impact-inspection checklist, and what the design does not yet establish

**Status:** ANSWERED 2026-12-22 (Q1 to Q6, section 6; [the principal](../GLOSSARY.md#the-principal) accepted the recommendations with two amendments: send to [NeurOne](../GLOSSARY.md#neurone) only what is actually broken, and send a replaced field-replaceable part to NeurOne). One consequence of the amendments is not decided (section 6); what counts as a detachable part, the case of nothing visibly broken, and consumables were ruled 2026-12-22 (the case of nothing visibly broken leaves who runs the inspection undefined). Written as DRAFT, not sent, on 2026-12-09.

> **Corrected 2026-12-23 (the principal):** this request was drafted from `docs/reference/durability-maintenance.md` §7.1, which then still listed a per-module eject lever. The hex-tile design has none: a module is reached by opening the bowls at their four corner latches and releasing its cluster clamp (`NP-HEX-ZM-001` §5.4a, §5.5), and the §7.1 row is retired (`OI-SVC-11`). The three places that named the lever are struck and corrected in place. The ruling is unchanged: only what is tool-free by design may be opened. In C4, "a lever that does not close flush" now reads as the cluster clamp's lever, which closes flush (FLUSH-1).

**From:** a Claude Code session working for [the principal](../GLOSSARY.md#the-principal).

**To:** the principal (service owner) and Quality. No further addressee is named. Safety and Mechanical Engineering are
asked for input on Q2 and Q3 only.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326)

**Not a decision and not an issued procedure.** Nothing here is in `docs/external-facing/service-procedure-repair.md`
R4, which still says "Not defined yet: the checklist, any pass or fail limit, and what may be opened." The list in §2 is
a **draft for review**: every row names the document that establishes it, and a row the documents do not establish is
marked and listed again in §3. **It sets no limit and takes no measurement.** It keeps the rule that a tier B shop
routes the helmet and never says it is safe; removing that rule is an [ISO 14971](../GLOSSARY.md#iso-14971) decision (`CLAUDE.md` §18) and is not
proposed here.

## 1. The question

`OI-SVC-04` asks what the checklist is, which findings send a helmet to the Depot and which allow its return, whether any
measurement is taken, and what may be opened. The design documents answer part of the first and none of the rest. Six
questions follow (§4). **The one that matters most is Q1:** the documents say that some impact damage cannot be seen from
outside (§3, rows U1 to U3), so a look-only inspection cannot support a return, and Quality has to say whether the task
stays at tier B at all.

## 2. Draft checklist (what the documents establish)

**How to read the "Route" column.** *R4* means the routing already written in `service-procedure-repair.md` R4. *R1*
means the routing already written in R1 ([zone module](../GLOSSARY.md#zone-module)). *Proposed* means this draft applies the same conservative rule
(send it to the Depot) to a finding the drafts do not yet name; it is **not** a limit and it is Q2's to confirm. No row
lets a helmet return except the single wording in R4 step 5.

Opening anything: **none** beyond what R1 and the design already make tool-free (a module via ~~its eject lever~~ the bowls' corner latches and its cluster clamp, an
[accessory port](../GLOSSARY.md#accessory-port) cover, the [snap-on shade](../GLOSSARY.md#shade-system), the hub fan's quarter-turn fastener). See Q3.

| # | Look at | What the design says can be damaged, and why it matters | Finding that sends the helmet to the Depot | Route | Source |
|---|---------|--------------------------------------------------------|---------------------------------------------|-------|--------|
| C1 | The outer bowl (shell), all faces | It is the structural shell and "drop/impact protection", "the never-opened body", and it carries the [EMF](../GLOSSARY.md#emf) stack, which depends on staying one bowl. The [CFRP](../GLOSSARY.md#cfrp), [mu-metal](../GLOSSARY.md#mu-metal), Pd-polyester and foam stack has "impact delamination (rare)" as its failure mode. | A crack, a split, a dent that changes the outline, a lifted edge or a gap at a seam | R4 (cracked shell); Proposed for the rest | `np_helmet_geom_001.md` §3.3, §6; `CLAUDE.md` §4.3 |
| C2 | The visual lenses and rims, both eyes | The visual lens is COC/COP, which has a "brittle crack on point impact"; its [micro-LED](../GLOSSARY.md#micro-led) array is silicone-potted; the EC lens has a hard coat. The [ITO](../GLOSSARY.md#ito) coating was replaced by [AgNW](../GLOSSARY.md#agnw) because ITO cracks on point impact. These sit at the eye, and the retinal mode is held by the three-layer interlock ([IR proximity](../GLOSSARY.md#ir-proximity-sensor), [Hall sensor](../GLOSSARY.md#hall-sensor), hardware current limit). | A crack, a chip, a lifted or cracked coating, a lens that does not seat on the rail, or a lens that rattles | R4 (cracked lens); Proposed for the rest | `np_helmet_geom_001.md` §6; `durability-maintenance.md` §7.1, §7.2; `CLAUDE.md` §4.2 |
| C3 | The six magnet pockets in each lens rim | [N42](../GLOSSARY.md#neodymium-magnet) magnets were chosen because N52 is "brittle under corner drop"; the design requires a **≥1 mm polymer wall on all faces**. | A magnet visible, a pocket wall cracked or open, or a magnet missing or loose | Proposed | `durability-maintenance.md` §7.2; `np_hw_fitover_001.md` §4.5 (the wall is a BLOCKING [FAI](../GLOSSARY.md#fai) dimension) |
| C4 | Every zone module, seated: bezel, window, gasket, ~~eject lever,~~ cluster clamp | The sacrificial bezel land (+1.0 mm on optical modules) is meant to take a point impact so that the gasket and bezel are damaged before the window or electrode. A damaged bezel or gasket therefore shows that an impact reached the module. The gasket is the module's seal ([IPX4](../GLOSSARY.md#ip-code)). | A cracked or missing bezel, a torn or displaced gasket, a cracked window, a lever that does not close flush, a clamp that does not close | R1 (damaged gasket, cracked module or lens); Proposed for the rest | `np_helmet_geom_001.md` §5; `durability-maintenance.md` §7.1; `service-procedure-repair.md` R1 |
| C5 | Module seating (the app's Setup, Zone Modules count) | A seated module counts only when its cluster's clamp is closed. | A module that is loose, will not seat, or is listed as not identified after one re-seat | R4 (loose or unseatable) | `service-procedure-repair.md` R1 steps 3 to 4 |
| C6 | The hub: housing, every port ([USB-C](../GLOSSARY.md#usb-c), accessory ports, MagSafe contacts), the [Y-probe](../GLOSSARY.md#y-probe) dock, the fan and filter | The hub carries the ports and contacts; the dock exists because the Y-probe fractures at its junction when dropped. | A cracked housing, a damaged or bent port, a damaged or lifted contact, a cracked dock | R4 (damaged hub port); Proposed for the rest | `durability-maintenance.md` §7.1, §7.2; `np_tool_hub_001.md` (dock) |
| C7 | The cables, both ends | Braided aramid USB-C with dual silicone strain relief; "commodity cables fail at strain relief". | A cut, a kink, an exposed conductor, a strain relief that has split or pulled away | R4 (cables, at both ends, are looked at; the route for a finding is not named: Proposed) | `durability-maintenance.md` §7.2; `service-procedure-repair.md` R4 step 2 |
| C8 | The intranasal Y-probe, if it came in | "Y-probe dropped probe-first fractures junction." Silicone over-mold at the junction; minimum 20 mm bend radius marked on the shaft. | A crack, a tear or a kink at the junction or on the shaft, a sleeve or depth-stop ring that is torn | Proposed (R4 does not list the probe) | `durability-maintenance.md` §7.1, §7.2; `np_ifu_001.md` IFU-22 |
| C9 | The ear cups and [bone-conduction](../GLOSSARY.md#bone-conduction) pads, the [Boa](../GLOSSARY.md#boa) dial and the occipital fit parts | The bone-conduction piezo is brittle and sits in a silicone isolator; the audio cups use an aluminium bayonet. | A cracked cup or mesh frame, a bayonet that does not lock, a dial or lace that is broken or jams | Proposed (R4 does not list these) | `durability-maintenance.md` §7.2; `CLAUDE.md` §4.4 |
| C10 | The cases | The hard clamshell case doubles as the shipping container. | Record only | none | `durability-maintenance.md` §7.1 |
| C11 | Power-on: only if C1 to C9 show nothing cracked, loose or open. The app connects and reports no fault. **No session.** | Unchanged from R4 step 3. | Any reported fault; a helmet that will not start or will not connect | R4 | `service-procedure-repair.md` R4 steps 3 and 5 |
| C12 | The record: the serial number, what was seen in plain words, equipment only | Nothing about the person's health, sessions or data. | | | `service-procedure-repair.md` Records; `CLAUDE.md` §5 |

**Return wording, unchanged:** "no visible damage and no reported fault", never "safe" (`service-procedure-repair.md` R4
step 5). Q1 asks whether even that wording is supportable.

## 3. What the design does not establish

Each row is a gap. A figure, a limit or a method cannot be written into a controlled procedure until its row closes
(`CLAUDE.md` §18).

| # | Not established | What is known instead | Source |
|---|-----------------|----------------------|--------|
| U1 | **Whether damage to the EMF stack, the shell bond or the bonded mu-metal can be seen from outside.** | The stack's failure mode is "impact delamination (rare)", and its continuity "depends on staying one bowl". No document gives a visual sign, or a test, for either. The shielding figures are design targets, and `EMF-1` has never run. | `np_helmet_geom_001.md` §3.3, §6; `CLAUDE.md` §4.3 |
| U2 | **Whether an impact can leave the goggle interlock (Hall sensor, IR proximity) displaced or disabled, and how a shop would tell.** | The interlock is designed in three layers. The Hall element and its magnet are **unplaced** (`OI-BENCH-12`), so there is nothing to inspect or test. | `CLAUDE.md` §4.2; `np_fw_bench_001.md` `OI-BENCH-12`; `np_hw_fitover_001.md` §5.1 |
| U3 | **Whether an impact can disable a temperature sensor ([NTC](../GLOSSARY.md#ntc)), a reference [photodiode](../GLOSSARY.md#photodiode) or a window in a way the app reports.** | Each zone has an NTC with a hardware throttle, and PD1/PD2 behind the window meter the dose. No document says what an impacted sensor reports, so "reports no fault" (C11) is not shown to cover damage. | `CLAUDE.md` §4.2; `durability-maintenance.md` §7.1, §7.3 |
| U4 | **Any pass or fail limit**: crack length, scratch depth, chip size, gap width, gasket tear, port bend, strain-relief pull-out. | None is stated anywhere. This draft therefore treats any crack, chip, tear, gap, loose part or exposed part as a Depot finding and gives no cosmetic class. | search of `docs/` for drop, impact, IK rating and corner drop, 2026-12-09 |
| U5 | **Any drop test or impact rating of the helmet.** No height, surface, energy or IK rating is committed. | The only drop figures are the firmware's drop threshold of 15 g, which `np_fw_emmc_002.md` calls an **unvalidated placeholder** "not derived from a drop test" (`OI-EMMC2-09`), and the choice of N42 over N52 magnets. So "how hard a knock needs the inspection" has no figure either; the intake form asks "dropped or knocked?" and sends every yes. | `np_fw_emmc_002.md` §G.2 and its placeholder box; `durability-maintenance.md` §7.2; `service-procedure-intake.md` steps 5 to 6 |
| U6 | **Whether a shop may read the helmet's own impact record.** | The fleet record carries a boolean `drop_detected` per gap ([SHDR](../GLOSSARY.md#shdr)), and an enrolled [characterisation cohort](../GLOSSARY.md#characterisation-cohort) carries impact-g bins. No document gives a shop a path to either, the first rests on the placeholder in U5, and neither is a measurement of this helmet's damage. This draft does not use them. | `np_fw_emmc_002.md` §G.2, §H; `CLAUDE.md` §5.1 |
| U7 | **What may be opened.** | Only what is tool-free by design (~~eject lever~~ the bowls' corner latches and a module's cluster clamp, port covers, snap-on shade, hub fan's quarter-turn fastener). No document says a shop may remove the shell, a bezel, a lens or a gasket, or reseat a gasket. | `durability-maintenance.md` §7.1, §7.2; `service-network.md` §8.3; `service-procedure-repair.md` R1 |
| U8 | **Any measurement** ([contact impedance](../GLOSSARY.md#electrode-impedance), continuity, shield attenuation, optical output). | No document specifies one for tier B, the tools tier B is issued (an [ESD](../GLOSSARY.md#esd) station, an [eMMC](../GLOSSARY.md#emmc) adapter, [DFU](../GLOSSARY.md#dfu) software) include none, and the shielding and optical measurements have no committed method. | `service-network.md` §8.1 (the tier B tools); `CLAUDE.md` §4.3 |
| U9 | **Whether a hazard analysis covers an impacted helmet being powered on.** | R4 step 3 allows power-on once nothing is visibly cracked, loose or open. No risk file read for this draft states the hazard that step controls or the one it creates. | `service-procedure-repair.md` R4 step 3 |
| U10 | **How a Pro ([T2](../GLOSSARY.md#t2)) helmet differs.** | R1 sends any Pro unit that is not a plain re-seat to the Depot; R4 does not say. The T2 modules ([TMS](../GLOSSARY.md#tms) coil, [cervical VNS](../GLOSSARY.md#tcvns), 1170 nm) have accessory requirements drafts, none of which states an impact inspection. | `service-procedure-repair.md` R1; `docs/np_hw_tms_001.md`, `docs/np_hw_cvns_001.md` |
| U11 | **Where an impact finding is reported and whether it is a complaint.** | R4's Records say findings go to [NeurOne](../GLOSSARY.md#neurone) "on its regular cycle", and a safety-relevant finding on a Pro unit within two business days, a limit that is itself a working rule (`OI-SVC-08`). Nothing says what makes an impact finding safety-relevant. | `service-procedure-repair.md` Records; `OI-SVC-08` |

## 4. Questions

Each can be answered by picking an option. **Nothing in the repository acts as if any of them is answered.**

**Q1. (Quality, with the principal.) Does tier B do an impact inspection at all?** U1 to U3 say some damage that matters
cannot be seen from outside, and U5 says no knock is too small to exclude.

| Option | What it means | Cost |
|---|---|---|
| **A. Inspect and route, as drafted** | The tier B list in §2 is issued once Q2 to Q6 are answered. A helmet with no visible damage and no fault returns with the R4 wording, which says nothing about the stack or the interlock. | The return wording leaves U1 to U3 unaddressed. Quality must accept that, in writing, as an ISO 14971 matter. |
| **B. Any reported drop goes to the Depot** | Tier B and tier C only record and route. The tier B "Impact inspection" task is removed (as `OI-SVC-05` allows for calibration). | A mail-in for every knock; the Depot is the one place that can add measurements later. |
| **C. B now, A later** | B until U1 to U3 have a test or a visual sign, then A. | Nothing in tier B for impact until then. |

*Recommendation: C.* It is the only option that does not return a helmet on a look that the documents say cannot see
the damage. It does not remove the "never says safe" rule; it avoids having to defend a return.

**Q2. (Quality.) Is routing every crack, chip, tear, gap, loose part or exposed part to the Depot the rule, with no
cosmetic class?** Options: **A** yes, as §2 and U4 draft it; **B** Quality defines a recorded class of surface mark that
may be returned with the wording, and says what it is (a scratch on a hard coat, for example), with its derivation.
*Recommendation: A until a limit has a derivation (`CLAUDE.md` §18).*

**Q3. (The principal and Mechanical Engineering.) What may a shop open?** Options: **A** only what is tool-free by
design (§2), nothing else; **B** A plus a named list (for example the gasket) issued by the principal. *Recommendation: A.*
Mechanical Engineering to say whether a module's gasket may be re-seated by a shop at all (U7).

**Q4. (Safety, with Quality.) Does R4 step 3 stay?** It powers on a helmet that was knocked. Options: **A** keep it (U9
is open and the step is already in the draft); **B** remove it, so tier B only looks and the app check moves to the
Depot; **C** keep it but only for the helmet and hub, and not for a Pro unit. *Recommendation: B until a risk file
names the hazard it controls.*

**Q5. (Quality.) Is any measurement taken at tier B?** Options: **A** none (the §2 list is looks only); **B** Quality
names one measurement and its acceptance limit. *Recommendation: A.* No measurement is specified, and a limit with no
derivation is what `CLAUDE.md` §18 refuses.

**Q6. (The principal.) What is an impact finding a Pro (T2) shop reports within two business days, and does a Pro
unit go straight to the Depot after any impact?** Options: **A** any Pro unit with any reported impact goes to the
Depot, unseen (U10); **B** the same §2 list as Home, and the safety-relevant wording is whatever `OI-SVC-08` decides.
*Recommendation: A.*

## 5. What I need back

For each question: the option, a short rationale (a derivation, or the hazard it traces to, per `CLAUDE.md` §18),
conditions that would reopen it, and your name, role and date. If Q1 is A or C and the checklist is to be issued, say
which rows of §2 stay, and I will write the issued checklist into `service-procedure-repair.md` R4 in a separate
change. Until then R4 is unchanged and `OI-SVC-04` stays open.

**When answered.** If Quality and the principal answer, the entry is recorded in `docs/status/completed-decisions.md`
through a `## LOG` fragment, and the status line above is updated (`docs/human-input/README.md` rule 8).

## 6. Rulings recorded

**2026-12-22, [the principal](../GLOSSARY.md#the-principal):** accepted the recommendation on each of Q1 to Q6, **with one amendment:** *send to NeurOne only what is actually broken. If a module is damaged, send the module, not the helmet. The same for any detachable part: only the part that is damaged is sent.* **Second amendment, same day:** *if a part is field-replaceable, the replaced part is sent to NeurOne unless NeurOne instructs otherwise.* It follows the same rule as the first and applies to every field-replaceable part, not to impact cases alone (`service-procedure-repair.md` R1 step 6 used to say "keep it for NeurOne's findings report"). It does not change the `OI-SVC-03` rule that no one reads the old storage chip, which the Depot takes. Nothing is built, and the reasons recorded are the recommendations' own.

| Question | Ruling | Reopens when |
|---|---|---|
| **Q1** does tier B inspect | **C: tier B and tier C record and route; no impact inspection for clearance now.** Tier B inspects only once U1 to U3 have a test or a visual sign. The "never says safe" rule stays. **Amended:** what is routed is only what is broken, not the whole helmet | A test or a visual sign exists for the EMF stack, the shell bond, the goggle interlock and the sensors |
| **Q2** a cosmetic class | **A: no cosmetic class.** Any crack, chip, tear, gap, loose part or exposed part is recorded | A limit has a derivation (`CLAUDE.md` §18) |
| **Q3** what a shop may open | **A:** only what is tool-free by design | Mechanical Engineering says a shop may reseat a gasket |
| **Q4** R4 step 3 (power on) | **B: removed.** Tier B only looks | A risk file names the hazard the step controls |
| **Q5** measurement at tier B | **A: none** | Quality names one measurement and derives its limit |
| **Q6** a Pro (T2) unit | **A: any Pro unit with any reported impact goes to the Depot, unseen** | `OI-SVC-08` decides the safety-relevant wording |

**Not decided, and raised by the amendments (for the principal and Quality):**

1. ~~**What counts as a detachable part.**~~ **Ruled 2026-12-22 (the principal):** a detachable part is one that is **user-swappable (a module, for example), optional, or connected through an interface such as [USB](../GLOSSARY.md#usb).** Applying it to a particular part (the hub, the audio cups, the occipital dial and the other fit parts) is read against that sentence and is not listed; if a part's case is unclear, it is decided when it comes up and added here.
2. ~~**A knocked helmet with nothing visibly broken.**~~ **Ruled 2026-12-22 (the principal):** *if nothing is visibly broken, the rest of the inspection, including power-up and diagnostics, still needs to be run.* This is an exception to Q4 B and Q5 A for that case only, and it supersedes the reading above that such a helmet is never inspected. **Not defined, and not decided here:** who runs it (tier B does not inspect for clearance under Q1 C), the diagnostics and what passes. Until then tier B does not power the helmet on. Quality's written acceptance of the rest of the gap (U1 to U3, damage that cannot be seen from outside) is still owed.
3. **How a replaced part reaches NeurOne.** For a part a shop replaces, the shop sends it. **For a part an owner swaps alone (a zone module, a lens, the hub fan): ruled 2026-12-22 (the principal), the owner requests a warranty replacement; it ships with a return label for the defective part, after a charge hold for its value that is dropped if NeurOne receives the part within 3 weeks** (`oi-svc-01-warranty-and-depot-terms.md` section 0e, with its open points). **Consumables (sleeves, tips, pads, foam) are ruled 2026-12-22 (the principal): they count as detachable parts, but a replaced consumable is not returned to NeurOne unless a manufacturing defect is suspected.** How a suspected defect is reported and shipped is not defined.
4. **A Pro unit.** Q6 A sends the whole unit, unseen; the amendment sends only the broken part. Which governs a Pro unit whose only damage is a module is not stated.

**What changed:** `service-procedure-repair.md` R4 (record and route, no power-on, no measurement, send only the broken part), `service-procedure-intake.md` steps 5 and 8, `service-tier-c-retail-triage.md` and `service-tier-b-electronics-repair.md`. The intake and tier C routing tables also named "storage fault" as a tier B route, which the `OI-SVC-03` ruling (the Depot only provisions a chip) had not reached; both now send it to the Depot. `OI-SVC-04` stays open for the three points above and for the tests that would reopen Q1.

# Principal and product sign-off for review: NP-ACC-PRIORITY-001, the accessory priority set

**Status:** DRAFT, ready to send; not yet sent (no addressee named). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#344](https://github.com/stevehickman/NeuroPulse/issues/344)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`docs/np_acc_priority_001.md` Rev 17 at the correction of 2027-01-01, first written against Rev 6, GitHub #344; the row in `docs/status/pending-decisions.md` closes on this sign-off)

**To:** [The principal](../GLOSSARY.md#the-principal) and product (the document's Approved By line reads "pending principal + product review"). This item has no open-item ID of its own.

**Response needed:** a sign-off, a sign-off with changes, or a rejection of **`NP-ACC-PRIORITY-001` §3** (the criterion), plus an answer on the one flagged placement; name, role and date.

> **Section numbers.** Every `§N` below is a section of `NP-ACC-PRIORITY-001` (`docs/np_acc_priority_001.md`), not of this request, which has only sections 1 to 4. Each is written with the document's name so it cannot be misread.

**Why now:** nothing is blocked. The one output that did not wait on the ranking (`NP-ACC-PRIORITY-001` §7, the vibrotactile pad's anchor boss) has already been acted on: the boss is retained and marked inactive in `NP-TOOL-SHELL-002` (`OI-TSHELL2-08`, closed) after HOPE Phase 3 read out on 2026-11-16.

## 1. The question

Do you approve the **criterion** in `NP-ACC-PRIORITY-001` §3, by which accessories and companion software are ranked? The ranking in `NP-ACC-PRIORITY-001` §5 is an output of that criterion and is
correctable one row at a time. Sign-off on the criterion (`NP-ACC-PRIORITY-001` §3) makes the ranking (§5 of the same document) maintain itself. Sign-off on the ranking alone leaves the next accessory to reopen the list, which is what GitHub #344 was raised to end (`NP-ACC-PRIORITY-001` §9).

## 2. What is known

- `NP-ACC-PRIORITY-001` §3.1 states four tests applied **lexicographically, not weighted**: (1) capability class, one of C1 access, C2 binding relief, C3 continuity (split into blocking and degrading, §3.2), C4 envelope and C5 experience; then the tie-breaks (2) reach, (3) irreversibility of omission and (4) engineering cost to ship.
- **No cost, [COGS](../GLOSSARY.md#cogs), [BOM](../GLOSSARY.md#bom), margin or retail figure is an input** (`CLAUDE.md` §2.1: every figure is a floor; `OI-COST-10`).
- **Dependencies are recorded in a Gate column, never ranked** (`NP-ACC-PRIORITY-001` §3.3), so the set does not re-rank when a trial slips. `NP-ACC-PRIORITY-001` §6 gives the four triggers for re-running the ranking and says a calendar is not one.
- `NP-ACC-PRIORITY-001` §4 tests the criterion against its precedent (`NP-THERM-COOL-001` D-3, chiller above ice pack) and reproduces both its direction and its "low".
- The set holds 19 items in 18 ranks (rank 18, the Apple Watch app, is retired in place as of Rev 5). Rank 1 is the 40 Hz vibrotactile pad and rank 2 the S3 prescription clip. HOPE was never an evidence gate for the pad (no tactile arm). `OI-ACC-10` closed on 2026-12-07: the pad is released as a wellness accessory with no outcome claim once three internal gates pass (the bench, `OI-ACC-11`; limits and the risk entry, `OI-HLIM-15` and `OI-ACC-12`; a tolerability study, `OI-ACC-12`). The rank does not move on them.
- **One placement is flagged as judgement, not derivation: rank 16=, the EC lens, C4 versus C5.** The other flagged placement, rank 2, was settled on 2026-09-14 (`OI-ACC-01`).
- **`NP-ACC-PRIORITY-001` §7, the one output that does not wait:** provision the pad's anchor boss at first tooling cut whichever way HOPE Phase 3 (#30) reads out. HOPE missed its primary endpoint (2026-11-16); the boss is kept as an unused, inactive feature, as that section anticipated. Since 2026-12-08 the pad and its boss are at the temple, not on the mastoid (`OI-ACC-13`). The boss's coordinate waits on the temporal wing's geometry, and the cut it must precede is the wing's, a separate moulding, not the shell's (`NP-TOOL-SHELL-002` `OI-TSHELL2-09`).

**Not known:** whether product agrees that "value delivered" is the right axis, rather than, for example, expected demand. `NP-ACC-PRIORITY-001` §3 rules demand and revenue out as inputs.

## 3. Questions

**Q1. Sign off `NP-ACC-PRIORITY-001` §3 (the criterion)?** Options: yes; yes with changes (state them); no (state which test is wrong).
**Q2. Rank 16=, the EC lens: C4 (envelope) or C5 (experience)?** The document flags this placement as judgement rather than derivation; the sender offers no reading here.
**Q3. Confirm `NP-ACC-PRIORITY-001` §7?** Provision the vibrotactile pad's anchor boss, at the temple, before the temporal wing's first tooling cut, regardless of HOPE Phase 3. The provision has already been made (`OI-TSHELL2-08`, closed), so this asks you to ratify it, not to authorise it.
**Q4. Who owns re-running the ranking (`NP-ACC-PRIORITY-001` §5)** when one of that document's §6 triggers fires?

## 4. What the sender needs back

1. The answer to each question.
2. For any "no" or change, what fails under the current criterion (CLAUDE.md §18).
3. Name, role and date. The sender sets the document's Status and Approved By lines only after the answer is recorded in `docs/status/completed-decisions.md`.

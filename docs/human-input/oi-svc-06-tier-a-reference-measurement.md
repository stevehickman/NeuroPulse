# Decision brief: OI-SVC-06: what the tier A "calibration reference unit" measures, or whether tier A keeps the task

**Status:** ANSWERED 2026-12-09 by the principal: Q1 option A; Q2 yes (see §7). Not a
controlled document; see `docs/human-input/README.md`.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326) (the three draft service procedures,
which raised `OI-SVC-01` to `OI-SVC-09`). No new issue was opened.

**From:** NeurOne Design (the `OI-SVC-06` entry in the `## OPEN` fragment `docs/revisions/pending/claude-service-open-items.md`; decision owner there: Optics + Hardware + the principal as service owner).

**To:** the principal (service owner), with Optics and Hardware.

## 1. The question

`docs/reference/service-network.md` §8.1 lends every tier A optical center a "$400–600 calibration reference" and lists
"Calibration (secondary)" among its service tasks. **No design document says what that reference measures, how, or
what result passes.** Until it does, `service-procedure-calibration.md` C3 and `service-tier-a-optical-centers.md` take
no measurement and send the helmet to the Depot.

## 2. What the documents say (searched 2026-12-09, `docs/` only)

| Where | What it says |
|-------|--------------|
| `service-network.md` §8.1, tier A row | The task name and the "$400–600 calibration reference (loaned)". Nothing else. |
| `service-network.md` §8.1, residual service | "2–5 optician visits (Rx clip) + 0–1 fluxgate calibration + 0–2 damage-driven events." **No tier A calibration visit is counted.** |
| `service-network.md` §8.2 | "Reference photodiode → eliminates 3-year PBM calibration service visit." |
| `durability-maintenance.md` §7.3 | Every sensor is self-calibrating except the fluxgate magnetometers, whose scale factor needs a Helmholtz coil at **tier B** (`OI-SVC-05`). The PBM photodiode row says "None" for residual service. |
| `durability-maintenance.md` (sliding rail) | "Eliminates alignment jig." No alignment or calibration measurement remains for lenses. |
| `NP-FW-PBM1064-001` §6.6 | The only PBM calibration procedure: an integrating-sphere bench at the factory, per module, written at manufacture. Its write path is still open (`OI-HUB-C06`). Nothing there is a field procedure or mentions a loaned unit. |
| `np_cost_001.md` and the rest of `docs/` | The $400–600 figure has no source and no BOM or cost row. It is a bare entry in §8.1 (a `docs/`-only search; the S3 program issue #25 was not read). |

**Known:** the helmet already separates a fouled window from an ageing LED (dual photodiode), and the only residual
calibration the documents name is the magnetometer, at tier B and the Depot. **Not found:** any failure that a tier A
measurement would catch and the self-calibration would not (`CLAUDE.md` §18: what fails if it is not met?).
**Assumed here:** that the optical center's calibration task was written before the photodiode and sliding rail
removed the visits it was meant for. That is a reading of the history, not a statement any document makes.

## 3. Options

**A. Remove calibration from tier A (recommended).** Delete "Calibration (secondary)" and the loaned reference from
§8.1 and the tier A rows; C3 and the tier A document drop the task. *Consequences:* no equipment to specify, loan,
track or recover; tier A keeps the S3 Rx work and lens replacement; the $400–600 per center disappears. Optical centers
lose a secondary revenue line that was never specified. Magnetometer calibration is unaffected (`OI-SVC-05`). This
removes a service task, not a safety control: the helmet's own checks and the Depot remain. §8.1 is marked locked, so
this is yours to change.

**B. Define the measurement.** Someone names the quantity, the reference and its traceability, the steps, the
acceptance limits, what a fail does, and how a result reaches the helmet (a write path for module-keyed coefficients
does not exist yet, `OI-HUB-C06`). *Consequences:* needs a stated failure the self-calibration cannot catch; a reference
traceable to the factory sphere bench is design work on hardware with no emitter selected (`OI-HEXTILE-02`); a figure
cannot be validated until hardware exists; 4-hour training (§8.1) would have to teach it. **This brief proposes no
quantity or limit.** If you choose B, Optics and Hardware supply them with their derivation.

**C. Keep the interim routing and decide later.** Tier A keeps "not yet, send to the Depot", the loaned unit stays
unbudgeted and unspecified. *Consequences:* nothing blocks; the §8.1 row keeps promising a task nobody can perform,
and the question returns when the first partner is trained (`OI-SVC-09`).

## 4. Questions

**Q1.** Option A, B or C?

**Q2 (only if A).** Is the loaned reference unit also removed from the §8.1 equipment column and the cost model, so no
document still budgets $400–600 per center?

## 5. What to send back

The option, a short rationale, what would reopen it, and your name, role and date. If B: who supplies the measurement
and limits, and the date.

## 6. What changes when answered

A: `service-network.md` §8.1, `service-procedure-calibration.md` C3, `service-tier-a-optical-centers.md`,
`service-network-overview.md` and the `OI-SVC-06` entry (closed). B: those same files hold the measurement. C: the
entry stays open with this brief linked. Each is logged through a revision fragment's `## LOG`.

## 7. Ruling (the principal, 2026-12-09)

**Option A: remove calibration from tier A.** Rationale, in the principal's words: "If there is nothing that needs to be
calibrated, and there is no calibration device, there is no calibration work." **Q2: yes** (the principal, 2026-12-09: "also remove it from the equipment list and cost model"). The loaned unit and its
$400–600 are removed from the equipment column of `docs/reference/service-network.md` §8.1 and from the tier A document's
equipment list. A search of `docs/` found no cost-model row for it (`np_cost_001.md` and `commercial-model.md` carry no
service-partner equipment), so there was none to remove; the only places the figure stood were §8.1 and GitHub issue #25. **Reopens if** a failure appears that the helmet's self-calibration cannot catch at
an optical center: it would need that failure named first, then a measurement with limits and derivation.
Recorded in `service-network.md` §8.1 (note), `service-tier-a-optical-centers.md` and `service-procedure-calibration.md`
C3, and the decisions log.

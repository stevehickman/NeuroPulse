# Question for the principal: OI-HEXTILE-06 with OI-PWR-07, how many sockets are populated, with what photodiodes, and is a whole-vault low-irradiance mode a product feature?

**Status:** DRAFT, not sent. Drafted 2026-12-10. It recommends deciding Q3 with Q1 and states no figure of its own. Not a
[controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1413](https://github.com/stevehickman/NeuroPulse/issues/1413).

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-HEXTILE-06`, owning entry `NP-HW-HEXTILE-001` §11, which until this change had
no row on `docs/status/pending-decisions.md`; `OI-PWR-07`, owning entry `NP-PWR-BUDGET-001` §8). Drafted from the
2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- [the principal](../GLOSSARY.md#the-principal), on Q1 and Q3;
- Product and Clinical, on Q2 (`OI-PWR-07`'s owners), for the principal to decide whether the mode exists at all;
- Finance, copied: every cost in the record is a floor.

**Response needed:** an option for each question, a short rationale (`CLAUDE.md` §18), anything that would reopen it,
and a name, role and date for each answer.

> **No figure is set here.** This brief quotes no [BOM](../GLOSSARY.md#bom), [COGS](../GLOSSARY.md#cogs), margin or price. Every cost figure in the record excludes the
> uncosted emitter [term **U**](../GLOSSARY.md#term-u) and is a floor (`CLAUDE.md` §2.1; `NP-COST-001` §5). The comparisons below are in the owning
> sections, to be read there (`docs/np_cost_001.md` before any figure is quoted).

## 1. The question

`CLAUDE.md`'s first live constraint says no new retail price may be set before `OI-HEXTILE-06`, and `NP-COST-001`
`OI-COST-10` makes that the sequence. Yet the item has never had a row on the open-items page. This change adds one.
The question is a cost and scope choice the hex-tile document routed to you and deliberately did not take.
`NP-HW-HEXTILE-001` §6.4: "No option is selected here — this document's job is to make the number visible."

Plain form: **does every socket get a tile with two [InGaAs](../GLOSSARY.md#ingaas) [photodiodes](../GLOSSARY.md#photodiode), and does NeurOne offer a mode that lights the
whole vault at low [irradiance](../GLOSSARY.md#irradiance)?**

## 2. What is known (read on `main`, 2026-12-10)

- **The per-tile driver-and-metering line is dominated by two InGaAs photodiodes** (`NP-HW-HEXTILE-001` §6.4), so the cost
  scales with populated sockets.
- **Populated is not driven.** A populated socket costs its parts and a standby current, not [LED](../GLOSSARY.md#led) power. A fully populated
  helmet under the governor draws what a smaller build draws (`NP-PWR-BUDGET-001` §3.5; `NP-HW-HEXTILE-001` §11). The
  choice is parts against capability, and the record notes that the two are routinely conflated.
- **The three options** (`NP-HW-HEXTILE-001` §6.4):
  1. **Populate fewer sockets.** The lattice's value is placement freedom.
  2. **Silicon photodiodes on [T1-A](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d).** This reintroduces a per-type calibration distinction.
  3. **One photodiode pair per cluster.** Not recommended by the hex-tile document: it breaks the per-tile dose metering
     that `NP-HEX-ZM-001` §4a protects ("each tile meters itself").
- **Options 2 and 3 trade away dose metering.** The record treats that metering as the answer to a declared-versus-measured
  output gap found on a marketed helmet (`NP-HW-HEXTILE-001` §6.4, Rev 7 paragraph).
- **No option restores a positive [T1](../GLOSSARY.md#t1) margin, alone or combined** (`NP-COST-001` §6). They set how far retail would have to
  move (`NP-COST-001` §8.4).
- **Idle populated tiles conduct heat into the scalp** when ambient exceeds body temperature, and the effect scales with
  population (`OI-N1-04`; restated for both signs as `OI-SINK-06`). That is an argument for fewer sockets that the cost
  model also cannot see.
- **Per-configuration tile population is not defined anywhere** (`OI-COST-01`, decided "with OI-HEXTILE-06"). Electrode
  sites on T1-B tiles depend on it too (`NP-HW-EEGNET-001` `OI-EEGNET-21`).
- **The whole-vault mode** (`NP-PWR-BUDGET-001` §3.6, `OI-PWR-07`). Lighting every socket at very low drive is a mode six
  tiles cannot produce. But at that irradiance a session delivers below the record's ≥10 J/cm² threshold: **coverage, not a
  therapeutic dose, and never to be presented as one.**
- **The mode's power arithmetic is older than the thermal model.** §3.6 predates `NP-THERM-SINK-001`, whose whole-lattice
  thermal ceiling (`NP-PWRSRC-001` §18 note) is of the same order as the mode's emitter power. So the mode is not shown to
  be thermally admissible today; it needs a re-run against the current model. The governor must also permit its shape
  (`OI-HEXTILE-09`), and the wire format can express only one of the two choices (§3.6).

## 3. Questions

**Q1. Socket population and photodiodes (`OI-HEXTILE-06`).**
- **A. Populate every socket, InGaAs as specified.** Keeps placement freedom and per-tile metering at full parts cost.
- **B. Populate fewer sockets per configuration, InGaAs kept (option 1).** Keeps metering and the claim. Placement
  freedom becomes a per-configuration count, which `OI-COST-01` would then set.
- **C. Silicon photodiodes on T1-A (option 2), with A or B.** Lowest parts cost of the three. It reintroduces per-type
  calibration and narrows the metering the product is sold on.
- **D. One pair per cluster (option 3).** Not recommended: it breaks "each tile meters itself" (`NP-HEX-ZM-001` §4a).

**Q2. A whole-vault low-irradiance mode (`OI-PWR-07`, Product + Clinical for you to decide).**
- **A. Yes, as a named non-dose mode** (coverage, comfort or maintenance), described in the protocol library and never as
  a dose claim, once it is shown thermally admissible and the governor allows it.
- **B. No.** Then it is no argument for populating more sockets.

**Q3. Sequence.** Confirm that `OI-COST-01` (per-configuration population) is decided with Q1, and that no price is set
until both are (`OI-COST-10`).

## 4. Recommendation

**Decide Q2 before Q1.** A "yes" to Q2 is the one argument in the record for more populated sockets that the cost model
cannot see, so Q1 cannot be weighed without it. **Q3 confirmed.** On Q1 itself no option is recommended here, as the
owning document also declined. The choice trades a stated product claim against cost floors that the uncosted emitter
term will raise.

## 5. What follows a ruling (not started)

1. `NP-HW-HEXTILE-001` §6.4 and §11 record the choice, and `NP-COST-001` is re-run on it (still floors until
   `OI-HEXTILE-02` costs the emitters).
2. `OI-COST-01`'s per-configuration counts. Then the pricing decision, which this brief does not touch.
3. Under Q2 A: the mode's thermal check, the governor's shape (`OI-HEXTILE-09`), and the library wording, reviewed
   against `docs/reference/marketing-notes.md`.

## 6. What I need back

- An option for Q1 and Q2.
- Q3 confirmed.
- A sentence of rationale for each.
- Anything that would reopen it, for example an emitter price from `OI-HEXTILE-02`.
- Your name, role and the date.

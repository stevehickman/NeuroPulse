# Question for Clinical and Safety: OI-ACC-12, rating RISK-VIBPAD-02, the skin at the vibrotactile pad's contact

**Status:** SENT 2026-12-22 to Clinical and Safety, not named yet ([GitHub #31](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7933822361)), for the Quality Lead's approval. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-12` in `docs/status/pending-decisions.md`; the entry
`NP-RISK-002` §4.6, which says "The rating is Clinical and Safety's"). Drafted 2026-12-22.

**To:** Clinical and Safety (not named), who rate the entry together. The Quality Lead approves the rating
(`NP-RM-001` §8.2 item 3).

**Companion:** the rating of `RISK-VIBPAD-01`, the vestibular hazard, sent 2026-12-21
([oi-acc-12-risk-vibpad-01-rating.md](oi-acc-12-risk-vibpad-01-rating.md)). Its Q2 and Q4 are the same questions as
Q2 and Q4 here, and one answer can serve both.

**Response needed:** an answer to Q1 to Q4 (§4); for each harm row, a severity, a probability and the matrix result,
initial and residual, with the reasoning and its sources; for any [ALARP](../GLOSSARY.md#alarp) result, the justification `NP-RM-001` §4.4
requires; anything that would reopen it; and a name, role and date for each rater and for the Quality Lead's approval.

## 1. What is asked

`RISK-VIBPAD-02` was entered **unscored** on 2026-12-12 at [the principal](../GLOSSARY.md#the-principal)'s request (`NP-RISK-002` Rev 21, §4.6): the pad
rests on the skin of the temple for the session. The entry gives three sequences of events, each with its own harm:

1. **Vibration and pressure:** the pad vibrates against the skin at 0.6 to 1.2 G peak, continuously, for a 20-minute
   session target. The harm: irritation, redness or abrasion.
2. **The material:** a [Shore](../GLOSSARY.md#shore-hardness) 30A silicone face rests on the skin for the session. The harm: a contact reaction.
3. **Heat:** a voice-coil actuator dissipates power behind that face, and its draw is unmeasured (`OI-ACC-11` (d)). The
   harm: heating of the skin.

The entry records that "no source in the document set characterises" the harm. Entering a hazard and rating it are
separate acts (`NP-RISK-002` §4.1, `NP-RM-001` §8.2), and the rating is yours.

**The rating is not a release gate** (the principal, 2026-12-11): release gate (2) is met by the entry being in the
risk file. The rating still belongs in the file, and an ALARP or UNACCEPTABLE result changes what the design has to
do.

## 2. What is known

### 2.1 The scales (`NP-RM-001` §4)

Severity S1 to S5 (S2 "temporary, reversible discomfort or minor injury"; S3 "reversible injury requiring medical
attention"; S4 "irreversible injury or serious harm"). Probability P1 to P5, defined **per device**: P5 is more than
1 in 10 devices, P4 1 in 10 to 100, P3 1 in 100 to 1,000. The §4.3 matrix gives ACCEPTABLE, ALARP or UNACCEPTABLE.

### 2.2 The evidence

- **Bae et al. 2025** (*Front Aging Neurosci* 17:1526088), the only head-worn 40 Hz vibration trial found: pads at the
  forehead and temples, 15 minutes twice a day for 8 weeks, 30 older adults. **Discomfort at the temple in 2 of 30**,
  mild. The paper does not say whether that was skin, pressure or something else. The device is not this pad and its
  amplitude is not stated (read in full for `NP-CLIN-VIBPAD-001` §2).
- **Contact pressure.** `OI-HLIM-15` proposes a static force of at most 3.0 N on the 30 mm face, from a capillary
  closing pressure of 32 mmHg (Landis 1930). That figure is cited second-hand and not checked at source
  (`OI-HLIM-19`). Smulders et al. 2023 report medium pressure discomfort at the temple (abstract only).
- **Heat.** [IEC 60601-1](../GLOSSARY.md#iec-60601-1)'s limit for an applied part in contact with skin is 43 °C (Table 24, not read: the standard is
  paywalled). The repository holds 42 °C for the [PBM](../GLOSSARY.md#pbm) scalp (`CLAUDE.md` §3, `OI-BIBPBM-03`), and `OI-HLIM-15` L9 proposes
  the same 42 °C for the pad's face.
- **The material.** "Shore 30A silicone" is the whole description (`docs/reference/accessories-roadmap.md`,
  provisional). No grade, supplier or [ISO 10993-1](../GLOSSARY.md#iso-10993-1) evaluation exists.
- **No source measures any of the three at this pad**, at its site, at its drive. The study will (§2.3).

### 2.3 The controls and verifications, and their state

| Control or verification | Sequence | State |
|---|---|---|
| Contact force at most 3.0 N (`OI-HLIM-15` L4) | 1 | **Proposed, not adopted** (`OI-HLIM-15`, with you and Systems). Its 32 mmHg is unchecked at source (`OI-HLIM-19`). Whether the study fixes and records the force is `OI-ACC-14` Q2 (C13), sent to Clinical 2026-12-20 |
| Acceleration at most 1.2 G, and a session no longer than the study passes (`OI-HLIM-15` L1, L5) | 1 | **None set** (`OI-HLIM-15`). The validator already refuses above 1.2 G (`VIBROTACTILE_MAX_G`). A session past the limit is refused, not truncated (the principal, 2026-12-20, its Q4) |
| Tolerability study, skin included: erythema graded before, at removal and 30 minutes after; skin temperature at removal (`NP-CLIN-VIBPAD-001` §9.5) | 1, 3 | **Protocol drafted**, not run (C1 to C11 and C12 to C18 with you). One session per participant: repeated daily use is `OI-ACC-14` Q1 (C12), and the entry's sequence 1 depends on pressure and time |
| Biocompatibility of the contact face for skin contact (ISO 10993-1) | 2 | **Not evaluated.** No material is chosen beyond "Shore 30A silicone", and **no [open item](../GLOSSARY.md#open-item) owns the evaluation** |
| Contact face at most 42 °C, by design first: the bench shows it cannot be reached at the amplifier's maximum for the longest session, nor with DC stuck on the coil (`OI-HLIM-15` L9) | 3 | **Proposed, not adopted.** Not measured: the actuator is not chosen, and its draw is unmeasured (`OI-ACC-11` (d)) |

No safety-MCU enable line cuts the pad today ("VIBROTACTILE is not safety-MCU gated", `np_session_runner.c`); whether
it gets one is `OI-HLIM-15` Q3, with Systems, Firmware and EE.

## 3. What is assumed

- The pad is worn by [T1](../GLOSSARY.md#t1)'s intended users: adults 18 or over (`NP-RM-001` §6.1).
- The limits will be those `OI-HLIM-15` proposes. If they change, so may the rating.

## 4. The questions

### Q1. Which harms are rated?

| Option | What it means |
|---|---|
| **A. Three rows, one per sequence** | Row 1: irritation, redness or abrasion from vibration and pressure. Row 2: a contact reaction to the face's material. Row 3: a skin burn from heat, in normal use and in the single fault `OI-HLIM-15` L9 names (DC stuck on the coil). Each row has its own controls (the force and session limits and the study; ISO 10993-1; the 42 °C design and bench), so separate rows show what each does. |
| B. One row, at the worst credible harm | One rating, at the severity of a burn. Simpler, and it hides that the likeliest harm (redness) and the worst one (a burn) have different probabilities and different controls. |
| C. Rows 1 and 2 now, row 3 once the actuator is chosen | Leaves heat unrated until `OI-ACC-11` (d) measures the draw. |

**Recommendation: A.** Row 3's severity in a fault may be the highest of the three, and it is the row a design control
(L9, by design first) can bring down most.

### Q2. How is a per-device probability read for an event that happens to a wearer, in a session?

The same question as `RISK-VIBPAD-01`'s Q2. Read per device over a lifetime, Bae et al.'s 2 in 30 with discomfort at
the temple makes a mild skin event P5, and an S2 at P5 is ALARP. Read per wearer or per session, the same evidence gives
a lower level. This brief does not choose. **One answer for both entries is enough**; if you read them differently, say
why.

### Q3. The ratings

For each row of Q1, the severity, the probability and the matrix result, **initial** (before the controls of §2.3) and
**residual** (with the controls that will be in force when the pad is released). With them:
1. For row 3, whether you rate the fault case (DC stuck on the coil) as its own sequence, and what you count as its
   control.
2. For row 2, what residual you accept with no ISO 10993-1 evaluation, and whether you want an open item raised to own
   that evaluation (none does now).
3. For an ALARP result, `NP-RM-001` §4.4's five points: the options considered, why the chosen ones, why no further
   reduction, the residual, and that the benefit outweighs it. The pad makes no outcome claim (`OI-ACC-10`), so say what
   benefit you weigh.
4. Which controls you count, given that none is in force yet.

### Q4. Rate now, or after the study and the bench?

| Option | What it means | What it costs |
|---|---|---|
| **A. Rate now on what is known, and re-rate after the study, the bench and the material's evaluation** | A rating enters the file now; each result triggers a re-rating under `NP-RM-001` §8.2. | Up to three re-ratings and approvals. The first rests on one trial of a different device and on no measurement at all for heat or material. |
| B. Rate only after them | One rating, on data from this pad. | The file carries an unrated hazard until the last of three results arrives, and the design learns late if a row is ALARP or worse. |

**Recommendation: A**, the same as for `RISK-VIBPAD-01`, so that an ALARP or UNACCEPTABLE row reaches the design before
the face's material, the actuator and the drive are fixed.

## 5. What follows

The ratings are entered in `NP-RISK-002` §4.6 and in the §4 holding table ("Unscored" replaced), with the approval, in
a revision of that document; logged in `docs/status/completed-decisions.md`. An ALARP or UNACCEPTABLE result is raised
against the control it bears on (`OI-HLIM-15`, `OI-ACC-11`). If you ask for one, an open item is raised for the face's
ISO 10993-1 evaluation. Nothing is built from this request.

## 6. What would reopen it

The study's skin and temperature results; the bench's face temperature at maximum drive and with DC on the coil; the
face's material and its evaluation; limits adopted other than those proposed; a repeated-use arm added (`OI-ACC-14`
Q1); or a report of a skin injury from any wearer.

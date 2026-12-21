# Question for Clinical and Safety: OI-ACC-12, rating RISK-VIBPAD-01, the vibrotactile pad's vestibular hazard

**Status:** SENT 2026-12-21 to Clinical and Safety, not named yet ([GitHub #31](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7915567493)), for the Quality Lead's approval. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-12` in `docs/status/pending-decisions.md`; the entry
`NP-RISK-002` §4.5, which says "the rating stays Clinical and Safety's"). Drafted 2026-12-21.

**To:** Clinical and Safety (not named), who rate the entry together. The Quality Lead approves the rating
(`NP-RM-001` §8.2 item 3).

**Response needed:** an answer to Q1 to Q4 (§4); for each harm row, a severity, a probability and the matrix
result, initial and residual, with the reasoning and its sources; for any [ALARP](../GLOSSARY.md#alarp) result, the justification
`NP-RM-001` §4.4 requires; anything that would reopen it; and a name, role and date for each rater and for the
Quality Lead's approval.

## 1. What is asked

`RISK-VIBPAD-01` was entered **unscored** on 2026-12-11 (`NP-RISK-002` Rev 20, §4.5): the 40 Hz vibrotactile pad
drives vibration into the skull at the temple, the skull carries it to the labyrinth, and the harms reported are
dizziness, nystagmus and headache. Entering a hazard and rating it are separate acts (`NP-RISK-002` §4.1,
`NP-RM-001` §8.2), and the rating is yours. It is asked now because [the principal](../GLOSSARY.md#the-principal) has ruled on the controls (§2), and
ruled that **the rating must state the residual for people with an undiagnosed vestibular asymmetry** (2026-12-20).

**The rating is not a release gate** (the principal, 2026-12-11): release gate (2) is met by the entry being in the
risk file, with the pad's limits. The rating still belongs in the file, and an ALARP or UNACCEPTABLE result changes
what the design has to do.

`RISK-VIBPAD-02` (the skin at the contact, §4.6) is also unrated. It is not asked here.

## 2. What is known

### 2.1 The scales (`NP-RM-001` §4)

Severity S1 to S5 (S2 "temporary, reversible discomfort or minor injury"; S3 "reversible injury requiring medical
attention"; S4 "irreversible injury or serious harm"). Probability P1 to P5, defined **per device**: P5 is more than
1 in 10 devices, P4 1 in 10 to 100, P3 1 in 100 to 1,000. The §4.3 matrix gives ACCEPTABLE, ALARP or UNACCEPTABLE.
RISK-25 is the worked example of a rating in this file (S5 × P2 = ALARP, `NP-RISK-002` §4.3).

### 2.2 The evidence (read for `NP-CLIN-VIBPAD-001` §2, its full texts)

- **Bae et al. 2025** (*Front Aging Neurosci* 17:1526088), the only head-worn 40 Hz vibration trial found: healthy
  older adults, bone-conducted pads at the forehead and temples, 15 minutes twice a day for 8 weeks. Adverse events
  were mild, in 4 of 30: dizziness 1, headache 1, discomfort at the temple 2. The device is not this pad, its
  amplitude is not stated, and six authors are employees of the companies that make it.
- **Dumas et al. 2017** (*Front Neurol* 8:41), the review of skull vibration-induced nystagmus: rare in healthy people
  with symmetric vestibular function; induced at 40 to 150 Hz in total unilateral vestibular loss; in superior canal
  dehiscence the vertex is more efficient than the mastoid; the forehead is considerably less efficient where measured;
  the nystagmus is locked to the stimulus and stops when it stops.
- **No source measures the pad's site**, the temple region of the temporal wing (`OI-ACC-13`, `OI-TSHELL2-09`). The
  move off the mastoid is not counted as a control (`NP-RISK-002` §4.5).

### 2.3 The controls, and their state (`NP-RISK-002` §4.5)

| Control | State |
|---|---|
| Limits for the pad: acceleration, session length, per day | **None set** (`OI-HLIM-15`, open, with you and Systems). Proposed there: at most 1.2 G at the skin (the validator already refuses above it, `VIBROTACTILE_MAX_G`), and a session no longer than the study passes, 20 minutes recommended. A session past the limit is refused, not truncated (the principal, 2026-12-20, its Q4) |
| Tolerability study at the pad's site, at the limits' maximum | **Protocol drafted**, not run (`NP-CLIN-VIBPAD-001`, with you: C1 to C11, C12 to C18). The pad is released only within the exposure it tests |
| Information for safety: the instructions name diagnosed vestibular disorders as a reason not to use the pad, and tell the wearer to use it seated (`NP-IFU-001` IFU-51; the consent text, IFU-49) | **Decided** (the principal, 2026-12-20), drafted, held for your review (`OI-IFU-07`); not in force, since the pad is not released |
| People with an undiagnosed vestibular asymmetry | **No control reaches them.** The instructions name diagnosed disorders only, and the study excludes diagnosed ones (E5) and samples undiagnosed ones only by chance. The seated instruction addresses the fall |

No safety-MCU enable line cuts the pad today ("VIBROTACTILE is not safety-MCU gated", `np_session_runner.c`); whether
it gets one is `OI-HLIM-15` Q3, with Systems, Firmware and EE.

## 3. What is assumed

- The pad is worn by [T1](../GLOSSARY.md#t1)'s intended users: adults 18 or over (`NP-RM-001` §6.1).
- The limits will be those `OI-HLIM-15` proposes. If they change, so may the rating.

## 4. The questions

### Q1. Which harms are rated?

| Option | What it means |
|---|---|
| **A. Two rows: the symptoms, and a fall** | Row 1: dizziness, nystagmus, headache, nausea while or soon after wearing the pad (transient). Row 2: a fall while dizzy or unsteady, and an injury from it. The seated instruction is a control on row 2 only, so separate rows show what it does. |
| B. One row, at the worst credible harm | One rating, at the severity of a fall. Simpler, and it hides that the commonest harm and the worst one have different probabilities and different controls. |
| C. One row, at the symptoms only | Leaves the fall unrated. |

**Recommendation: A.** The undiagnosed residual the principal asked to be stated falls mainly on row 2.

### Q2. How is a per-device probability read for an event that happens to a wearer, in a session?

`NP-RM-001` §4.2 counts devices, over the device's lifetime. Read that way, a symptom that one wearer in 30 reports
over eight weeks (Bae et al.) happens on more than 1 device in 10 over a lifetime of use, which is P5, and an S2 at P5
is ALARP. Read per wearer or per session, the same evidence gives a lower level. This brief does not choose: say which
reading you use, and why. If neither fits, that is a finding for `NP-RM-001`, raised as its own item.

### Q3. The ratings

For each row of Q1, the severity, the probability and the matrix result, **initial** (before the controls of §2.3) and
**residual** (with the controls that will be in force when the pad is released). With them:
1. The residual for people with an undiagnosed vestibular asymmetry, stated as the principal ruled: who they are, what
   the evidence says happens to them (Dumas et al. 2017), and why no control reaches them.
2. For an ALARP result, `NP-RM-001` §4.4's five points: the options considered (for example a safety-MCU enable line,
   a lower acceleration limit, a screening question at first use), why the chosen ones, why no further reduction, the
   residual, and that the benefit outweighs it. The pad makes no outcome claim (`OI-ACC-10`), so say what benefit you
   weigh.
3. Which controls you count, given that none is in force yet.

### Q4. Rate now, or after the study?

| Option | What it means | What it costs |
|---|---|---|
| **A. Rate now on the literature, and re-rate after the study** | A rating enters the file now; the study's result triggers a re-rating under `NP-RM-001` §8.2 (a triggering event, pre- and post-change rating, approval). | Two ratings and two approvals. The first rests on one small trial of a different device. |
| B. Rate only after the study | One rating, on data from this pad at its site. | The file carries an unrated hazard until the study reports, and the design learns late if the rating is ALARP or worse. |

**Recommendation: A**, so that an ALARP or UNACCEPTABLE result reaches the design (`OI-HLIM-15` Q3, the enable line,
above all) before the pad's limits and drive are fixed.

## 5. What follows

The ratings are entered in `NP-RISK-002` §4.5 and in the §4 holding table ("Unscored" replaced), with the
approval, in a revision of that document; logged in `docs/status/completed-decisions.md`. An ALARP or UNACCEPTABLE
result is raised against the control it bears on (`OI-HLIM-15`, `OI-ACC-11`). Nothing is built from this request.

## 6. What would reopen it

The study's result (under Q4 A, by design); limits adopted other than those proposed; a safety-MCU enable line added
or refused; or a report of a fall, or of symptoms lasting beyond the session, from any wearer.

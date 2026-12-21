# Question for Clinical: OI-ACC-12, what Clinical sets in the vibrotactile pad study protocol (C1 to C11)

**Status:** SENT 2026-12-21 to Clinical, not named yet ([GitHub #31](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7900638654)); Safety on C7. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-12` (b) in `docs/status/pending-decisions.md`; the study protocol
`NP-CLIN-VIBPAD-001` §16, C1 to C11). Drafted 2026-12-21.

**To:** Clinical (the clinical reviewer or adviser; not named), with Safety on C7.

**Response needed:** for each of C1 to C11 (§3), the value or choice, a short rationale with its source (a standard, a
paper, a derivation; `CLAUDE.md` §18), anything that would reopen it, and a name, role and date. Where you accept the
draft's proposal, say so; it then stops being a proposal.

## 1. What this is

The 40 Hz vibrotactile pad is released only once a tolerability study at its site passes (release gate (3),
`NP-ACC-PRIORITY-001` §5 rank 1). The protocol, `NP-CLIN-VIBPAD-001` (DRAFT), was written for you to finalise: a
randomised two-period crossover in healthy adults, the pad on the skin of the temple (ACTIVE) against the same pad driven
off the skin (DECOUPLED), at the top of the limits `OI-HLIM-15` adopts, measuring tolerability, nystagmus, delivery and
the [EEG](../GLOSSARY.md#eeg) at 40 Hz.

**Every figure in it is a proposal** with its source or, where it has none, a row in
`docs/status/unjustified-choices.md` (`UC-408` to `UC-416`). The draft decides none of them. §16 lists what is yours:
C1 to C11 here. **C12 to C18**, what the study does not yet test that the proposed limits need, are a separate request
already with you (`oi-acc-14-vibpad-study-gaps.md`, `OI-ACC-14`, sent 2026-12-20).

## 2. Already decided, so not asked

- **What the gate means** ([the principal](../GLOSSARY.md#the-principal), 2026-12-15, `NP-CLIN-VIBPAD-001` §12.2): tolerability and delivery decide it;
  the EEG is reported only, never a pass criterion and never stated outside the design history (Q-P1). The pad is
  released only within the exposure the study tested, and the study runs after `OI-HLIM-15`, at the limits' maximum
  (Q-P2). Diagnosed vestibular disorders exclude (E5), the participant is seated throughout, and the instructions say
  the same (`NP-IFU-001` IFU-51) (Q-P3).
- **A session past the session limit is refused** (the principal, 2026-12-20, `OI-HLIM-15` Q4).

## 3. The items

| # | What you set | What the draft proposes | Where | Waits on, or bears on |
|---|---|---|---|---|
| C1 | n, and the drop-out allowance | About 30 completers, set by the tolerability bound, not the EEG: a 96 % chance of seeing an event whose true rate is 10 % [UC-409]. Options for other n and effect sizes in §11 [UC-408]. No allowance proposed | §11 | C2 (n follows from what the pass criteria must show) |
| C2 | The pass criteria | §12.1's table: no serious adverse device effect, no device-related withdrawal, nothing above mild; no nystagmus in ACTIVE absent in DECOUPLED; MISC ≤ 1 and site discomfort NRS ≤ 3 in at least 90 %; no erythema above "faint" at 30 minutes [UC-410]; frequency and acceleration within the pad's tolerance in every session [UC-411] | §12.1 | Q-P1 (the EEG is not a criterion) |
| C3 | The site or sites, the investigator, the medical monitor | One or more sites independent of NeurOne, with a medical monitor independent of NeurOne. No site named | §4.4, §13.4 | Regulatory's Q-R1 Q3 (which countries); the privacy request's Q-PRIV-1 Q2 (no NeurOne person sees participant data) |
| C4 | The cost | Not estimated. Its drivers: the site, [IRB](../GLOSSARY.md#irb) and registry fees, the video-oculography goggles, the phantom, participant payments | §16 | C1, C3; Q-R1 Q1 and Q2 (monitoring and documents) |
| C5 | The instruments | MISC or FMS for motion sickness; SSQ or not; the items of the adverse-effects checklist | §9.3 | C2 (the criteria are written in the instrument's terms) |
| C6 | The age range, any stratification, and the exclusion windows of E7, E10, E11 and E12 | Adults 18 or over (the [T1](../GLOSSARY.md#t1) intended users), no upper age; the windows proposed in §6.2 | §6 | — |
| C7 (with Safety) | The stopping thresholds and the pause rule | A session stops at MISC 4 or more, any nausea, site discomfort NRS 6 or more, nystagmus over threshold, among others; enrolment pauses on the §13.3 triggers [UC-413] | §13 | C5 |
| C8 | The schedule figures: washout, rating interval, follow-up, nystagmus and skin time points, the skin scale | A 48-hour washout, ratings every 5 minutes, and the rest in §5, §8 and §9 [UC-415]; a 20-minute session [UC-416] | §5, §8, §9 | `OI-HLIM-15` L5 (the session length the study tests becomes the limit) |
| C9 | The analysis parameters, fixed before the first participant | 3-minute OFF block, 10 s epochs, [SNR](../GLOSSARY.md#snr) against 39–41 Hz less two bins each side, C3/C4 as the primary channels, the §10.3 conditions [UC-414] | §10.1, §10.3 | Reported only (Q-P1); an EEG analyst with you |
| C10 | One side or both; a control-frequency period or not; a separate spoken-rating session or not | One side, randomised left or right (bilateral if the released product is) [UC-415]; no control-frequency period (one may be added as a third period); ratings every 5 minutes by pointing or keypad, not spoken, with no separate spoken-rating session | §7.1, §5, §8 | C1 and C4 (each addition lengthens the visit) |
| C11 | Masking: the earphones, the noise and the hearing-safety ceiling | Broadband noise through insert earphones (not the audio cup), not modulated near 40 Hz, set per participant to the lowest level at which the pad cannot be heard; no hearing-safety ceiling proposed, and no source on masking practice read | §7.4 | — |

**Owed by others before the study starts**, not asked here (`NP-CLIN-VIBPAD-001` §16): the pad and its drive
(`OI-ACC-11`); the boss coordinate (`OI-TSHELL2-09`); the pad's limits (`OI-HLIM-15`, part yours); the phantom
precondition (§4.3.1, EE); the decoupling spacer and goggle fit (ME); Q-R1 (Regulatory, sent 2026-12-20); Q-PRIV-1 (the
principal with the Privacy Lead, sent 2026-12-20).

## 4. What follows

Your answers replace the proposals in `NP-CLIN-VIBPAD-001`, which then goes from DRAFT to the version you sign. Each
`UC` row whose figure you derive, measure or cite moves to the register's justified table (`CLAUDE.md` §19); a figure you
set without a source keeps its row.

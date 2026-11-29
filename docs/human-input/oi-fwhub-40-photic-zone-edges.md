# Risk question for review: OI-FWHUB-40, should the photic refusal zone reach below 3 Hz or above 60 Hz?

**Status:** DRAFT, ready to send; not yet sent (no addressee named). Not a controlled document; see `docs/human-input/README.md`.
**GitHub issue:** [#848](https://github.com/stevehickman/NeuroPulse/issues/848) (the risk rulings on the photoparoxysmal detector, `OI-FWHUB-29`, whose interim refusal this zone is)
**From:** NeurOne Firmware Engineering (`OI-FWHUB-40` in `NP-FW-HUB-001` §13 and `docs/status/pending-decisions.md`)
**To:** the risk owner (`NP-RM-001`) and the principal, with a clinical reviewer. Names to be assigned.
**Response needed:** a choice of A, B, C or D below, with a short rationale (`CLAUDE.md` §18 wants a derivation), anything that would reopen it, and each reviewer's name, role and date.
**Sender's recommendation:** none. The evidence below is mixed and partly unread; the choice is a risk judgement, not an engineering one.

## 1. The question

Until the Oz photoparoxysmal detector is built and validated, the goggles refuse photic driving (visual modes 0 and 3) at
any whole-hertz frequency from 3 to 60 Hz inclusive (`REQ-FWHUB-65`, `-66`; `VISUAL_HIGH_RISK_MIN_HZ` and
`VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json`, generated into the firmware). Photic driving at **1 or 2 Hz**,
and from **61 Hz up to the 100 Hz hardware maximum**, is allowed. The protocol validator accepts photic frequencies from
0.5 Hz.

**Should either edge move?**

## 2. Why we are asking

`OI-FWHUB-37` set the upper edge at 60 Hz on 2026-11-25. `OI-FWHUB-39` (first numbered `OI-FWHUB-38`) then checked the
citations against the papers themselves, on 2026-11-29. The check confirmed the edges as a published hazard band. It also
found sources that put photosensitivity a little outside them, at both ends. `OI-FWHUB-38`, as first raised, already said
that moving the lower edge was a decision for the risk owner and the principal, not part of the check.

## 3. What is known

Read in full on 2026-11-29:

- **Fisher et al., "Visually sensitive seizures: An updated review by the Epilepsy Foundation", *Epilepsia*
  2022;63:739-68.** "Provocative flash frequencies vary from 3 to 60 per second, but 15–20 flashes per second are
  maximally provocative." It reports that the 2005 Epilepsy Foundation panel "concluded that a flash is a potential hazard
  if it is brighter than 20 candelas per square meter, occupies at least 10% of the visual field, flashes or changes color
  at a frequency between 3 and 60 Hz, and endures for at least half a second" (the panel is Harding et al., *Epilepsia*
  2005;46:1423-5). **This is the source for the current edges.**
- **Kasteleijn-Nolst Trenité et al., "Methodology of photic stimulation revisited", *Epilepsia* 2012;53:16-24** (the
  European algorithm). The standard series is 1–2–8–10–15–18–20–25–40–50–60 Hz; after a generalized response it restarts
  at 60 Hz and descends to find the upper threshold. "The low frequencies of 1 and 2 Hz are for detection of progressive
  myoclonic epilepsies." "Most patients are sensitive between 10 and 30 Hz." The method stops at 60 Hz: it does not test
  above it.

Not read, and reported here only so the reviewer can weigh or discard it:

- **Fisher et al., *Epilepsia* 2005;46:1426-41** (the 2005 review). Its abstract is reported, in a search-engine
  excerpt, as saying "Frequencies of 15–25 Hz are most provocative, but the range is 1–65 Hz." The paper itself could not
  be reached (the publisher and every mirror tried were blocked). Its 49 % at 50 Hz and 15 % at 60 Hz figures, cited
  until 2026-11-29, were not confirmed and are withdrawn.
- The summaries that `OI-FWHUB-37` relied on said some untreated patients respond from 2 Hz. That was not traced to a
  source.

What the firmware and the library do:

- The zone is checked in whole hertz (`freq_hz` is one byte). Moving an edge is a change to one JSON value; the firmware,
  the validator and the apps follow it (generated since 2026-11-26).
- No shipped protocol drives photic stimulation at 1 or 2 Hz, or at 61 to 65 Hz. The 1 Hz visual block of
  `10-ptsd-emdr-support` is EMDR (mode 1), which does not drive at `freq_hz` and is outside the zone.
- The zone is an interim control with no clinician unlock. It ends when the detector is built and validated and a new
  ruling defines an unlock (`REQ-FWHUB-65`).

## 4. Options and what each costs

**A. Keep 3 to 60 Hz.** The edges stay on the 2005 panel's published band, which the 2022 review restates. Cost: photic
driving at 1–2 Hz and 61–65 Hz stays allowed, although the European method looks for responses at 1–2 Hz and the 2005
review (unread) may report responses up to 65 Hz.

**B. Lower the bottom edge to 1 Hz (or 2 Hz), keep 60 Hz.** Covers the low steps the European method tests. Cost: the
lower edge is no longer the published hazard band, and the reason recorded beside it is the test method's purpose (the
progressive myoclonic epilepsies), which the reviewer should confirm applies to a consumer device. Photic driving below
3 Hz is refused; nothing shipped uses it.

**C. Raise the top edge to 65 Hz, keep 3 Hz.** Covers the reported upper end of the 2005 review's range. Cost: that figure
is unread; choosing this asks for the paper to be read first, or for the reviewer to accept the excerpt. 61–65 Hz photic
driving is refused; nothing shipped uses it.

**D. Both: 1 (or 2) to 65 Hz.** The widest refusal, at both costs above.

Every widening is a stronger refusal, so none of them weakens a hazard control. Narrowing is not offered.

## 5. What to send back

- The option (and for B or D, whether the bottom edge is 1 Hz or 2 Hz).
- A short rationale and its source, so the edge's note in `common/npps/constants.json` can cite it.
- What would reopen it (for example, reading the 2005 review, or the detector being armed).
- Name, role and date of each reviewer.

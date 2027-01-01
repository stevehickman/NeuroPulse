# Question for the principal and the Privacy Lead: OI-ACC-12 (Q-PRIV-1), who may hold the vibrotactile pad study's participant data, and what NeurOne receives

**Status:** SENT 2026-12-20 to the Privacy Lead, not named yet ([GitHub #31](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7894630674)); [the principal](../GLOSSARY.md#the-principal) rules. Recommends Q1 A, Q2 A, Q3 B, Q4 A (§5). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-12` (b) in `docs/status/pending-decisions.md`; the study protocol
`NP-CLIN-VIBPAD-001` §14.2, where this is Q-PRIV-1). Drafted 2026-12-20.

**To:** [the principal](../GLOSSARY.md#the-principal), who rules, with the Privacy Lead on every question. Consulted:
- Clinical on Q2 and Q3 (the site, the medical monitor and the cost, its items C3 and C4 in `NP-CLIN-VIBPAD-001` §16);
- Regulatory on Q3 and Q4 (what a sponsor or manufacturer must receive and keep, which is Q-R1 in `NP-CLIN-VIBPAD-001` §4.4).

**Response needed:** an option for each of Q1 to Q4 (§4), a short rationale (`CLAUDE.md` §18), anything that would reopen
it, and a name, role and date.

## 1. The question in short

The 40 Hz vibrotactile pad cannot be released until a tolerability study at its site passes (release gate (3),
`NP-ACC-PRIORITY-001` §5 rank 1). The protocol is drafted (`NP-CLIN-VIBPAD-001`, DRAFT). The study records the
participants' [EEG](../GLOSSARY.md#eeg), symptoms, adverse events and a video of their eyes. By `CLAUDE.md` §5.1's test every one of those
is [UHDR](../GLOSSARY.md#uhdr), and NeurOne never accesses UHDR. Four things follow, and each is yours to rule:

- **Q1.** May the investigators at the study site hold and analyse each participant's data, or does §5.1's "researcher
  access: anonymized aggregate only" bind them too?
- **Q2.** Must every person who sees participant data (investigator, rater, monitor, data manager) be outside NeurOne?
- **Q3.** What does NeurOne, as the pad's manufacturer, receive about an adverse event: a coded per-event report, a
  per-event device finding with no participant code, or counts only?
- **Q4.** Is the eye video kept after it is scored?

## 2. What is known

### 2.1 What the study collects (`NP-CLIN-VIBPAD-001` §14.1)

| Data | Classification in the protocol |
|---|---|
| EEG, during every condition | UHDR: it tells us about the person |
| Symptom ratings, adverse events, skin grades and temperatures, demographics | UHDR ("when in doubt, UHDR") |
| Video of the eyes, scored for nystagmus | UHDR, and biometric |
| The pad's drive and accelerometer records | Device condition, but recorded per participant and per session, so held with the participant's data, not as [SHDR](../GLOSSARY.md#shdr) |
| The study helmets' own SHDR | Device condition only, under the [warranty owner](../GLOSSARY.md#warranty-owner)'s consent (`CLAUDE.md` §6.0); the site registers the helmets and so is that owner |

No photograph of the skin is taken, so the record holds no image of a face.

### 2.2 The rules that bear on it

- **`CLAUDE.md` §5.1:** UHDR's defining test is "does this record tell us something about the person?". NeurOne's
  access is "NEVER — not for support, engineering, research, or regulatory submission". Researcher access is
  "anonymized aggregate only, separate [IRB](../GLOSSARY.md#irb) + explicit research consent".
- **`CLAUDE.md` §5.1, "Protection only goes up":** a change that would lower any protection UHDR has is the
  principal's decision and is not made as a detail.
- **`CLAUDE.md` §5.3 and §6.2:** the research pipeline (on-device anonymisation, consent layers L1 to L4) governs
  extracts from a person's own device. The protocol keeps the study out of it: taking part neither reads nor sets a
  layer, and the study's data never enter that pipeline (`NP-CLIN-VIBPAD-001` §14.3).

### 2.3 The gap in `NP-IRB-001`

`NP-IRB-001` §2 knows two study types. **Type A** is a usability study of the device, with "no NeurOne device
UHDR/session data collected as research data"; its data are "not a NeurOne UHDR/SHDR data flow at all", held "by the
study site or a CEO-as-PI sponsor-investigator record" (§7). **Type B** uses only on-device anonymised extracts
(§5). **This study is neither.** It applies an intervention and records EEG from a NeurOne helmet as research data,
in person, outside the pipeline. So no controlled document yet says who may hold such data, and Type A's
"CEO-as-PI" route cannot carry over: the data here are UHDR, and a NeurOne officer holding them is NeurOne holding
them.

### 2.4 What the protocol proposes (`NP-CLIN-VIBPAD-001` §13.4, §14.2)

1. An investigator site independent of NeurOne runs the study under its IRB's data-security plan. The EEG leaves the
   helmet by the app's export path, encrypted (`CLAUDE.md` §23), into the site's record, and is then erased from the
   study helmet (an erase is not a weakening, `CLAUDE.md` §5.1).
2. A medical monitor independent of NeurOne, a physician the site names, reviews every adverse event.
3. NeurOne receives the site's report: group statistics, event counts, and safety reports coded by the site. No
   per-participant data, no EEG and no video. The analysis code is fixed before the first participant, so NeurOne
   need not see a participant's data to specify it.

The protocol takes the ordinary reading of §5.1 (Q1 A) and says it does not assume it is right. That is why it asks.

### 2.5 What this brief did not read

[ISO](../GLOSSARY.md#iso) 14155:2020, 21 [CFR](../GLOSSARY.md#cfr) 812 and the Canadian rules for investigational testing were **not read**. Two statements below
rest on general knowledge of device studies, not on those texts, and Regulatory should confirm them under Q-R1:
that a sponsor or manufacturer is expected to receive and assess adverse device effects during a study, and that
sponsors usually monitor a study by checking its records against the source data. Whether either applies at all
depends on Q-R1 (whether this is a clinical investigation of a device, given that the pad is a wellness accessory of
a [T1](../GLOSSARY.md#t1) general-wellness device).

## 3. What is assumed

- The participants give written informed consent to the study, under an IRB, as `NP-IRB-001` §6 provides for an
  in-person study, and that consent says who holds their data (`NP-CLIN-VIBPAD-001` §14.3).
- The site is a separate legal entity from NeurOne, with no NeurOne employee among its investigators, raters,
  monitors or data staff. Q2 asks you to make this a rule.
- NeurOne pays for the study. Paying does not give it access; the contract with the site would say so.

## 4. The questions

### Q1. Does §5.1's "anonymized aggregate only" bind the site's own investigators?

| Option | What it means | What it costs |
|---|---|---|
| **A. No: it binds NeurOne and outside researchers** (the protocol's reading) | The site holds each participant's data under the participant's written consent and its IRB, as any investigator holds the data of a study they run. §5.1's line governs what leaves the site: to NeurOne, nothing about a person (Q3); to anyone else, aggregates only. | Needs one sentence in `NP-IRB-001` (a third study type, or a note in §2) so the next in-person study does not reopen it. No change to any UHDR protection: no NeurOne person gains access. |
| **B. Yes: even the site's investigators see aggregates only** | The analysis runs where the data are, and only aggregates leave the analysis step, to the investigators as well. | **The study cannot run as designed.** A rater has to watch each eye video to score nystagmus (§9.4), each participant's EEG is cleaned and tested on its own (§10.1 steps 2 and 6), and the medical monitor has to read each adverse event. The EEG steps could run as code that returns only aggregates; the video and the monitor's review cannot. B would need a study with no video and no per-event review, which the stopping rules (§13.2) cannot do without, and so would hold release gate (3) open. |

**Recommendation: A.** §5.1's researcher line describes NeurOne's research programme, whose data come from people's own
devices through §5.3's pipeline, with NeurOne as the party never allowed to see them. A site investigator who
collects data in person, under consent that names them, is in the position of the person's own clinician, not of a
researcher receiving an extract. A keeps every NeurOne-side protection exactly as it is.

### Q2. Must everyone who sees participant data be outside NeurOne?

| Option | What it means | What it costs |
|---|---|---|
| **A. Yes: no NeurOne employee or officer is an investigator, rater, monitor or data manager, or sees source records** | The PI is at the site. Whoever checks the records against their source (if Q-R1 requires monitoring) is the site's staff or a contract research organisation, never NeurOne. `NP-IRB-001`'s "CEO-as-PI sponsor-investigator" route is closed for any study that collects UHDR. | A contract research organisation costs money if monitoring is required (Clinical's C4). NeurOne's engineers cannot look at a raw trace to debug the pad; the bench and the phantom precondition (`NP-CLIN-VIBPAD-001` §4.3) are where the pad's behaviour is checked instead. |
| **B. A named NeurOne person may see source records under a confidentiality agreement** | For example, a NeurOne monitor, or the CEO as sponsor-investigator. | **Lowers a UHDR protection:** §5.1 says NeurOne access is never, "not for … research". This would be the principal's decision under "Protection only goes up", and would need §5.1 itself to change. Listed so the choice is explicit, not recommended. |

**Recommendation: A.**

### Q3. What does NeurOne receive about an adverse event?

The pad's risk file (`RISK-VIBPAD-01` and `-02`, `NP-RISK-002` §4.5) needs to learn, in time, what the pad does to
people. The question is how much of each event may reach NeurOne.

| Option | What NeurOne receives | What it costs |
|---|---|---|
| **A. A coded per-event report** | Per event: the participant's study code, the event, onset, duration, severity, seriousness, relatedness, action and outcome. The site alone holds the key to the code. | Simplest. But each report is a record about one person, so it is UHDR by §5.1's test, and the code lets NeurOne link a person's events together. That the key is the site's does not change what the record says about the person. |
| **B. A per-event device finding, with no participant code, written by the independent medical monitor** | Per event: what the pad was doing (amplitude, frequency, side, minute into the session, condition), the symptom class, severity, seriousness, relatedness and outcome, and whether the pad was stopped. No code, no date of birth, no site visit date; the session's calendar date rounded to the week (`CLAUDE.md` §5.3's floor). | Uses the monitor the protocol already has (§13.4), so little extra cost. NeurOne cannot tell whether two events happened to the same person; the monitor's own review carries that, and the site's final report gives the per-person count as an aggregate. With about 30 participants a rare event could still be recognisable to someone who knew who took part; NeurOne does not know who took part, and the contract says it never asks. |
| **C. Counts only, at the end of the study, plus a notice when a stopping rule fires** | The final report's tables; during the study, only that a stopping rule (§13.2, §13.3) fired, with no detail. | Least information. The risk file learns what the pad did only when the study ends, and a serious event's detail never reaches the manufacturer. If Q-R1 finds that the manufacturer must assess device effects as they happen, C does not meet that. |

**Recommendation: B.** It gives the risk file what it needs (what the device did and what it did to a person, in time)
without a record that NeurOne can tie to one person. If Regulatory answers Q-R1 that the manufacturer must receive a
coded report, the question comes back to you as A against B, with that requirement named.

### Q4. Is the eye video kept after it is scored?

The video shows a participant's eyes and is biometric. It is scored by a rater blind to condition (§9.4).

| Option | What it means | What it costs |
|---|---|---|
| **A. Destroyed once scored** | Kept until the rater's scores are recorded (and, if two raters are used, any disagreement settled), then destroyed by the site; the scores are kept. | Nothing can be re-scored later. If a regulator treats the video as source data that must be kept, A does not meet that (Q-R1). |
| **B. Kept for the site's retention period** | The site keeps it as source data for as long as its IRB and the applicable rules require, then destroys it. | Biometric data held for years at the site. Never at NeurOne either way. |

**Recommendation: A, unless Q-R1 finds the video must be kept as source data**, in which case B, with the period
the rule sets and no longer.

## 5. Summary of the recommendations

| Q | Recommended | In one line |
|---|---|---|
| Q1 | A | The site holds what it collects; §5.1's aggregate rule governs what leaves it |
| Q2 | A | No NeurOne person sees participant data in any role; the CEO-as-PI route is closed for UHDR studies |
| Q3 | B | NeurOne gets per-event device findings from the independent medical monitor, with no participant code |
| Q4 | A | The eye video is destroyed once scored, unless Q-R1 says it must be kept |

## 6. What follows from each answer

- **`NP-CLIN-VIBPAD-001` §14.2** records the rulings in place of the question, and §13.4's sentence on safety reports
  changes to match Q3. That document is DRAFT, so Clinical folds this into the version it finalises.
- **`NP-IRB-001`** gains the third study type (in person, with device data collected as research data) and Q2's rule,
  if Q1 is A. That is a change to a controlled document, raised as its own [open item](../GLOSSARY.md#open-item) once you rule; it is not asked
  here.
- **The contract with the site** (Clinical, C3) carries Q2's rule, Q3's report content and Q4's retention.
- **Nothing is built.** No code changes: the study's data never enter the app's pipeline.

## 7. What would reopen it

For example: Q-R1 finding that a sponsor must see coded or source data; an IRB requiring something Q3 or Q4 does
not allow; or a later study that needs NeurOne engineers to see a participant's raw data, which would be a §5.1 change
and the principal's decision.

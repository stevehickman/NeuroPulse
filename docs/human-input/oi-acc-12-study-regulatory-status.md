# Question for Regulatory: OI-ACC-12 (Q-R1), what regulatory regime the vibrotactile pad study runs under

**Status:** SENT 2026-12-20 to Regulatory, not named yet ([GitHub #31](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7895321518)). Recommends Q1 A and Q2 B, and asks Q3 to Q6 as facts to confirm (§5). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-12` (b) in `docs/status/pending-decisions.md`; the study protocol
`NP-CLIN-VIBPAD-001` §4.4, where this is Q-R1). Drafted 2026-12-20.

**To:** Regulatory (the regulatory lead or reviewer; not named), with counsel where a question needs a legal reading.
Consulted: Clinical on Q3 (the site, its item C3 in `NP-CLIN-VIBPAD-001` §16) and on cost (C4).

**Response needed:** an answer to each of Q1 to Q6 (§4), per jurisdiction where it differs, with its source (a
regulation, a guidance document or a standard, cited to the clause), anything that would reopen it, and a name, role
and date.

## 1. The question in short

The 40 Hz vibrotactile pad is a wellness accessory of the [T1](../GLOSSARY.md#t1) helmet. It cannot be released until a tolerability study at
its site passes (release gate (3), `NP-ACC-PRIORITY-001` §5 rank 1). The protocol is drafted
(`NP-CLIN-VIBPAD-001`, DRAFT): a two-period crossover in healthy adults, about 30 of them, the pad on the skin of the
temple against the same pad held off it, measuring tolerability, nystagmus and the [EEG](../GLOSSARY.md#eeg)'s response at 40 Hz. It
supports a product-performance statement at most, never an outcome claim, and its EEG result is reported only, never
stated outside the design history ([the principal](../GLOSSARY.md#the-principal), 2026-12-15, `NP-CLIN-VIBPAD-001` §12.2 Q-P1).

The protocol follows [ISO](../GLOSSARY.md#iso) 14155:2020's structure as a conservative default without having read it, and leaves to you
whether the study is a clinical investigation of a device at all. Four other decisions wait on your answer:
`NP-CLIN-VIBPAD-001` §13.1 (what is reported, to whom, on what timeline), and three questions of the privacy request
sent the same day (`oi-acc-12-study-data-holder.md`, Q-PRIV-1: Q2 monitoring, Q3 what the manufacturer receives
about an adverse event, Q4 whether the eye video is source data that must be kept).

## 2. What is known

- **The product's status.** `docs/reference/regulatory-strategy.md` reads T1 as outside [FDA](../GLOSSARY.md#fda)'s device controls in the
  United States while it stays within the general wellness policy, as **probably a medical device in the EU/EEA**
  ([EU MDR](../GLOSSARY.md#eu-mdr) Annex XVI, brain stimulation), and as **not checked** in Great Britain and Canada; all four readings are
  engineering readings, unconfirmed, under `OI-REGSTRAT-02`. The pad is mechanical: it applies no current and no field.
  Whether it, or the helmet that drives it in the study, falls under Annex XVI is not checked.
- **What the study does to people.** 40 Hz vibration at the temple, at most the limits `OI-HLIM-15` adopts
  (proposed: 1.2 G at the skin, a session of the length the study tests, recommended 20 minutes). The expected
  effects are dizziness, nystagmus, headache, skin irritation and discomfort at the temple (`NP-RISK-002`
  `RISK-VIBPAD-01` and `-02`; Bae et al. 2025: mild events in 4 of 30). Exclusions include diagnosed vestibular
  disorders (E5), and the participant is seated throughout.
- **Who runs it.** An investigator site independent of NeurOne, under its [IRB](../GLOSSARY.md#irb) (`NP-CLIN-VIBPAD-001` §4.4, §14.2),
  with an independent medical monitor (§13.4). The site's country is not chosen (Clinical, C3).
- **What `NP-IRB-001` says.** The study is neither of its two types (`NP-CLIN-VIBPAD-001` §4.4) and needs full IRB
  review; no exemption is assumed.

## 3. What this brief did not read

ISO 14155:2020, 21 [CFR](../GLOSSARY.md#cfr) 812, 21 CFR 50 and 56, FDA's general wellness guidance, EU MDR Articles 62 to 82 and Annex XV,
the Canadian Medical Devices Regulations Part 3, and the ClinicalTrials.gov rules (42 CFR 11) were **not read** for
this brief. The options below name them as the places an answer would come from, not as readings of them. Where a
cost is stated, it is stated as the question's consequence for the study, not as what the text requires.

## 4. The questions

### Q1. In the United States, is the study a clinical investigation of a device?

| Option | What it means | What it costs |
|---|---|---|
| **A. Treat it as a device investigation, with the IRB asked for a non-significant-risk determination** (21 CFR 812, if it applies) | The site's IRB rules on significant risk. If non-significant, the study runs under the abbreviated requirements, as understood here (IRB approval, informed consent, labelling the pad as investigational, monitoring, records and reports) with no FDA submission. | Some monitoring and record-keeping on NeurOne's side as sponsor. It is the reading that cannot be wrong if FDA later regards the pad as a device. |
| **B. Not a device investigation** | The pad stays within the general wellness policy, so device investigation rules do not apply. The study runs as human-subjects research under the IRB alone. | The least burden. It rests on the wellness reading of `regulatory-strategy.md`, which is unconfirmed, and on the study's own purpose (tolerability and a physiological measure) not changing the product's intended use. |
| **C. A significant-risk device investigation** | An IDE application to FDA before the first participant. | Months and an FDA submission. Listed for completeness: nothing in the hazard analysis reads as a serious risk, but the IRB makes that call. |

**Recommendation: A**, unless you can confirm B with a source. Its extra cost is small at this size, and it does
not depend on a wellness reading no one has confirmed.

### Q2. Does the study claim conformance to ISO 14155:2020?

| Option | What it means | What it costs |
|---|---|---|
| A. Full conformance | A clinical investigation plan, an investigator's brochure, a monitoring plan and the other documents the standard calls for, in its form, and the site trained to it. | The most documents and the most monitoring; expected in a jurisdiction where the study is a device investigation that the standard governs. |
| **B. Its structure as a default, no conformance claimed** (the protocol's present reading) | The protocol keeps the standard's sections and definitions of adverse events, but claims nothing. | Less work. If Q1 or Q3 lands where conformance is expected, it changes to A. |

**Recommendation: B**, changing to A if Q1 or Q3 requires it.

### Q3. Which country may the site be in, and what does each need?

The site's country is Clinical's choice (C3), and this question comes before it. For each jurisdiction you would
accept, say what the study needs there: whether it is a clinical investigation of a device (for the EU, whether the
helmet driving the pad brings it under the MDR's rules for investigations of a device without [CE marking](../GLOSSARY.md#ce-marking), given
Annex XVI), what approval besides the ethics committee, and what that adds to the cost and the timeline. No
recommendation: this brief has nothing to rank them on. One consequence to weigh: running it in one country keeps
it to one regime.

### Q4. What must be reported about an adverse event, to whom, and on what timeline?

`NP-CLIN-VIBPAD-001` §13.1 records every adverse event and reports device effects "as ISO 14155:2020 defines them and
on the IRB's and the regulators' timelines", without naming either. Say, for the regime Q1 and Q3 settle:
1. What the investigator must report to the IRB and to any regulator, and how fast.
2. What the sponsor or manufacturer must **receive** about each event, and whether a report that names no participant
   and carries no participant code meets that. This decides Q-PRIV-1 Q3: its recommendation (B) is a per-event
   device finding from the independent medical monitor, with no participant code.
3. Whether any event in the study is also reportable outside it, under the post-market plan: `NP-PMS-001` §5 (US
   reporting under 21 CFR 803) or §8 (outside the US, not yet specified, `OI-PMS-05`).

### Q5. Must the study be monitored against its source data, and what must be kept?

1. Whether the regime requires source-data monitoring, and whether the monitor may be the site's own staff or a
   contract research organisation rather than the sponsor's employees. Q-PRIV-1 Q2 recommends that no NeurOne person
   sees participant data in any role.
2. Whether the video of the eyes, scored for nystagmus, is source data that must be kept, and for how long. Q-PRIV-1
   Q4 recommends destroying it once scored, unless you find it must be kept.
3. How long the site must keep the rest of the study record.

### Q6. Must the study be registered publicly?

The protocol proposes registration on a public trial registry before the first participant. Say whether registration is
required in the regime Q1 and Q3 settle, or voluntary; and, if voluntary, whether you see a reason against it (for
example, what a public record of a 40 Hz study implies for wellness positioning).

## 5. Summary

| Q | Recommended | Waiting on it |
|---|---|---|
| Q1 | A (a device investigation, with an NSR determination asked) | The protocol's approvals (§4.4) and the sponsor's duties |
| Q2 | B (ISO 14155 as structure), A if Q1 or Q3 requires | The documents Clinical prepares |
| Q3 | None | Clinical's choice of site (C3) and the cost (C4) |
| Q4 | A fact to confirm | `NP-CLIN-VIBPAD-001` §13.1; Q-PRIV-1 Q3 |
| Q5 | A fact to confirm | Q-PRIV-1 Q2 and Q4 |
| Q6 | A fact to confirm | The registration step (§4.4) |

## 6. What follows from each answer

- `NP-CLIN-VIBPAD-001` §4.4 and §13.1 record the answers in place of the question. That document is DRAFT, so
  Clinical folds them into the version it finalises.
- Q-PRIV-1 is answered with Q4 and Q5 in hand; if they contradict its recommendations, the question goes back to the
  principal and the Privacy Lead with the requirement named.
- Nothing is built.

## 7. What would reopen it

For example: the site moving to another country; `OI-REGSTRAT-02` finding that T1 is a device in the market where the
study runs; `OI-HLIM-15` adopting limits above what the IRB's risk determination assumed; or the principal deciding
that the study's results will support a claim.

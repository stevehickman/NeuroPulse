# OI-SVC-08 — what a service partner must report, how fast, and through which channel

**Status:** PARTLY ANSWERED 2026-12-10 by [the principal](../GLOSSARY.md#the-principal). **Q1, Q5, Q6 and Q8 are answered** (below). **Q4 and Q7 were answered 2026-12-24** (section 9). **Q2 and Q3 are still open, kept for counsel,** and so are the parts of Q7 that are counsel's. Where a question carries no recorded answer, nothing in the repository may act as if one has been made.

**From:** Software (Claude Code session, 2026-12-09), from the [open item](../GLOSSARY.md#open-item) `OI-SVC-08` (fragment `docs/revisions/pending/claude-service-open-items.md`, PR #1338).

**To:** the principal (service owner), with the Quality Lead (interim: the principal, `NP-QMS-001`), and **counsel** under the existing RISK-03 engagement (GitHub #5) for every question marked *Counsel*. The Regulatory Lead role is unfilled. The Privacy Lead (interim: the principal) is consulted on Q4.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326) (the three draft service procedures). No issue of its own yet.

**What is asked.** The partner guidance tells a service partner to pass a safety-relevant finding, or any report that a person was hurt, to [NeurOne](../GLOSSARY.md#neurone) support "within two business days". It says the contract wording that requires this "is still to be confirmed" and names no channel. This file says where the figure came from (nowhere checkable), what the regulatory documents already say, what a partner would use to report, and what the contract clause has to say. It asks eight questions. **The regulatory readings below are an engineering reading of the repository's own documents, not legal advice. No legal reporting deadline is stated as fact here: where a document in the repository does not cite a source for a clock, the clock is a question for counsel.**

## 1. Where "two business days" came from

| Finding | Evidence |
|---|---|
| **It has no cited source and no derivation.** No document gives a regulation, a standard, a hazard analysis or a measurement for it. | `grep` of `docs/` for "business day" finds it only in the partner guidance and in `NP-PMS-001`, each time as a bare figure |
| **It first appears in the repository on 2026-12-08, in the draft service guidance, for Pro ([T2](../GLOSSARY.md#t2)) units only.** The wording was "a safety-relevant report on a Pro (T2) unit goes to NeurOne within two business days, separately from the helmet", with "the contract wording … is still to be confirmed". | `git log -S"two business days"`: the first commit is `c2ef1f0c` (2026-12-08, #1306), which carried the external-facing service documents in with it |
| **On 2026-12-09 it was extended to Home ([T1](../GLOSSARY.md#t1)) and to any report that a person was hurt**, as finding F5 of `oi-priv-86-injury-report-route.md`, and written into `NP-PMS-001` §3.1, §3.3 and §10. The figure itself was never one of that request's questions (Q1 to Q4). It rode in on the §6 draft instruction, which the principal adopted whole. | `4108aead` (#1321); `oi-priv-86-injury-report-route.md` §1 row "Partner guidance", F5 and §6 |
| **`NP-PMS-001` already carries the contract item, as `OI-PMS-04`**: "confirm service-network contract language includes the 2-business-day safety-report obligation in §3.1, for T1 and T2 alike", due before the first partner contract is signed. `OI-SVC-08` and `OI-PMS-04` are the same gap raised twice. | `docs/np_pms_001.md` §11 |
| **It is not in `docs/status/unjustified-choices.md`**, though `CLAUDE.md` §19 says a figure with no derivation has a row there. A row is added with this file (`UC-272`). | `grep` of the register for "business day" and "partner" |
| **Three clocks in the repository sit near it and are different things.** Support escalates a true complaint to Quality within **1 business day** (`NP-PMS-001` §3.1). Support hands an injury report to the Quality Lead the **same business day** (§3.3 step 4). The intake procedure tells a counter to tell NeurOne **the same day** (`service-procedure-intake.md` §4), which no contract requires and which disagrees with the two business days of the overview. | `np_pms_001.md` §3.1, §3.3; `service-procedure-intake.md` §4; `service-network-overview.md` rule 5 |

**So the two business days is a working rule NeurOne chose.** The nearest figures in the repository, which it must not be mistaken for, are the US Part 803 clocks (30 days, or 5 days where remedial action is needed; `NP-PMS-001` §5, citing 21 [CFR](../GLOSSARY.md#cfr) §803.50 and §803.53) and the T2 internal clocks above. The repository does not say when any such clock starts or whether a partner's knowledge is NeurOne's (Q2).

## 2. What the regulatory documents already say

| Subject | What the documents say | Source in the repository |
|---|---|---|
| **Complaint intake from a partner** | A service-network partner report is a listed complaint channel for T1 and T2: partners are "contractually required to route safety-relevant reports, and every report that a person was hurt or felt unwell, to NeurOne within 2 business days … recording nothing about anyone's health". The "contractually required" is the unwritten part. | `NP-PMS-001` §3.1 (row "Service-network partner reports") |
| **What NeurOne does on receipt** | Support opens a complaint record, hands it to the Quality Lead the same business day, classified Critical until Quality says otherwise; Quality decides reportability and the Regulatory Lead files. | `NP-PMS-001` §3.3; `NP-QMS-CAPA-001` §5 |
| **Reporting clocks, T2, US** | Part 803 after [510(k)](../GLOSSARY.md#510k) clearance: 30 days, or 5 days where remedial action is needed. Before clearance, and always for T1, no MDR filing. | `NP-PMS-001` §5 and §2 |
| **Reporting clocks, T1, US** | **None under [FDA](../GLOSSARY.md#fda)'s general wellness policy while T1 stays within it.** [CPSA](../GLOSSARY.md#cpsa) §15(b) was never checked: whether it reaches T1 is open, and `oi-priv-86` §2 says that if it does, its clock "is far shorter than any complaint process here assumes". The repository states no figure for it. | `oi-priv-86-injury-report-route.md` §2 row "T1, US, consumer product law"; `OI-PMS-06` |
| **Reporting clocks, EU/EEA, UK, Canada** | **Not specified.** [EU MDR](../GLOSSARY.md#eu-mdr) Art. 87 to 92 (vigilance) bind T2 once placed on the market, and T1 if Annex XVI covers it; the [GPSR](../GLOSSARY.md#gpsr) (EU) 2023/988 Art. 20(1) says "without undue delay" in the repository's reading, with the article unconfirmed. UK and Canadian duties are named, not read. No clock is stated in any of them. | `NP-PMS-001` §8, `OI-PMS-05`; `regulatory-strategy.md` §8; `oi-priv-86` §2 |
| **Who is the manufacturer's agent** | **No document considers it.** `NP-PMS-001` §8 and `regulatory-strategy.md` name an EU authorised representative and a UK Responsible Person for the manufacturer, not partners; the service network is a separate structure (`docs/reference/service-network.md`). Nothing says whether a partner is NeurOne's agent, a distributor or an independent business for reporting purposes. | `np_pms_001.md` §8; `regulatory-strategy.md`; `service-network.md` |
| **The health statement itself** | Consumer health data and [GDPR](../GLOSSARY.md#gdpr) Art. 9 special-category data; counsel to confirm. This is why the guidance says a partner records nothing about anyone's health. | `oi-priv-86` §2; `REQ-WARR-02` |
| **Home (T1) specifically** | The rule applies to T1 by NeurOne's choice (`NP-PMS-001` §2), and because the EU may bind T1 anyway. For T1 there is **no figure from any regulation in the repository**. | `NP-PMS-001` §2, §8 |

## 3. What channel a partner has

**None is named.** The documents give three different pointers and no mechanism:

- `service-network-overview.md` rule 5 says "to NeurOne support" and nothing more.
- `service-procedure-intake.md` §4 says "by the channel it has given you", and no document gives one.
- `NP-PMS-001` §3.1 lists "Service-network partner reports" as a channel owned by the service-network partner tier, with no address, form or tool. The complaint store behind it is not chosen (`OI-PMS-02`), and no support tool exists.

A report needs a channel that can carry, with no health data, **a serial number and a flag that a report was passed on** (rule 5), and that gives the partner a **receipt**, so a late report can be told from a lost one. It must work for a counter with no NeurOne login, outside NeurOne's business hours, and it must not be the helmet or the partner app, which hold no health data and are not a NeurOne channel (`CLAUDE.md` §5).

## 4. The contract wording requirement (draft, not in force)

The partner agreement is to say, in plain words, at least this. The brackets are the questions below.

> **Safety reports.** The partner passes the following to NeurOne support through [the channel, Q5] **within [the limit, Q1 and Q3] of learning of it**, for a Home (T1) helmet and for a Pro (T2) helmet alike:
> (a) a finding that a helmet may be unsafe (a burn mark, heat, a cracked housing, a fault in a safety function, an exposed contact); and
> (b) any statement by anyone that a person was hurt or felt unwell while or after using the helmet, however slight, and including a statement made at the counter for another reason. If the partner is unsure whether it counts, it counts.
>
> The report gives **the helmet's serial number, the date the partner learned of it, and that a report was made**. The partner does not write down anything about anyone's health, on an intake form, a ticket, a label, an email or any other record, and does not ask the person for it. NeurOne takes the details from the person.
>
> The partner takes the helmet in and routes it to the Depot (not repaired, not cleared as safe). It keeps the helmet as received until NeurOne says otherwise [Q6]. It does not tell the person the helmet is safe. It does not decide whether a report is reportable to a regulator: NeurOne does.
>
> The partner keeps a record of each report it passed on (the serial number, the date and time, the receipt) for [period, Q7]. NeurOne audits this record. A partner that fails to report [consequence, Q7].
>
> [If counsel says a partner is NeurOne's agent for reporting, Q2: the clause says so, and says what notice the partner gives when it first learns of a report.]

Documents this changes if it is adopted: `service-network-overview.md` rule 5 (and its "to be confirmed" note), `service-procedure-intake.md` §4 (drop "the same day", name the channel and the limit), `service-tier-c-retail-triage.md`, `service-depot.md`, `service-tier-a-optical-centers.md` and `service-tier-b-electronics-repair.md` where they repeat it, `NP-PMS-001` §3.1, §10 and `OI-PMS-04`. The figure also gets its `UC-272` row moved to "Justified or retired" if Q1 gives it a source.

## 5. The questions

### Q1. What is the limit for a partner's report, and where does it come from? (principal, with Quality)

| | Option | Cost |
|---|---|---|
| **A** | **Keep two business days for both tiers, as a NeurOne choice**, written down as such with its cost of change (`CLAUDE.md` §18: an economic or operational bound has its reason beside it) | Simple, and already in every document. It is an unsupported figure; if counsel finds a clock that starts when the partner learns of it (Q2), two business days may already be too slow |
| **B** | **Shorten it to the same business day for both tiers**, matching §3.3 step 4 (support to Quality the same business day) and the intake procedure's "same day" | Partners carry a tighter duty, and a small partner may fail it. It leaves less room if counsel finds a clock that runs from the partner's knowledge |
| **C** | **A limit set by counsel**, per tier and market, once Q2 and Q3 are answered; until then, the same business day as a holding rule | Waits on counsel; a holding rule that is safe either way |
| **D** | **Two business days for T2 and a shorter or the same limit for T1** | No document supports a difference by tier: the hazard reaching the person is the same, and `NP-PMS-001` §3.3 deliberately treats the tiers alike |

**ANSWERED 2026-12-10, the principal: the recommendation is accepted** (C, with B, the same business day, as the holding rule until counsel sets a limit with a source). Recorded in `docs/status/completed-decisions.md`, and applied the same day to the partner documents and `NP-PMS-001` (#1354, `31537b856`; see the end of this file). **Recommendation (accepted): C, with B as the holding rule.** A report that a person was hurt is a Critical complaint the same business day once NeurOne has it (`NP-PMS-001` §3.3), so a slower partner leg is the only slack in the chain, and it has no source. Counsel can raise it later with a reason, and a limit that is loosened is cheaper than one that must be tightened after an incident.

### Q2. Does a partner's knowledge count as NeurOne's, and does any reporting clock run from the partner's knowledge? (counsel)

*Counsel.* For each of: **[21 CFR Part 803](../GLOSSARY.md#21-cfr-part-803)** (T2, US, after clearance), **EU MDR Art. 87 to 92** and the **GPSR Art. 20**, the **UK** regime and the **Canadian** regime, and **CPSA §15(b)** (T1, US): from what moment does a manufacturer's clock run, and does a service partner (an independent shop, a retail desk, the Depot, and a clinic) count as the manufacturer's agent or as someone whose knowledge the manufacturer has? Is the Depot different, as a NeurOne service unit? **The repository states no answer and this file does not assume one.** The answer decides whether two business days is a delay that causes a missed report.

### Q3. Does any regulation set a time for NeurOne to be told, for T1? (counsel)

*Counsel.* The repository says T1 has no US Part 803 duty while it stays within the general wellness policy, and that T1 may be inside the EU MDR through Annex XVI or the GPSR (`OI-PMS-05`, `OI-PMS-06`). Which clocks apply to **T1** in the US, the EU/EEA, the UK and Canada, and what are they, with their source? The `NP-PMS-001` answer to `OI-PMS-06` is the same question; it should be answered once, with this.

### Q4. Is passing a serial number and "a report was made" to NeurOne enough, and may a partner pass less than the person said? (principal, Privacy Lead, counsel)

The partner records no health data and passes the serial number only (rule 5). Is that enough for NeurOne to act, or must the partner pass the person's contact so NeurOne can take the details? Passing contact details is personal data of a person who is not the [warranty owner](../GLOSSARY.md#warranty-owner). *Counsel:* does a partner passing a name and contact to NeurOne, for the purpose of a safety follow-up, need a basis of its own (GDPR, the Washington [My Health My Data](../GLOSSARY.md#mhmd) Act and its peers)? Options: **A** serial number only, and NeurOne contacts the warranty owner through the registry (recommended: no health data and no new personal data travels); **B** serial number and the contact the person offers; **C** the person is given NeurOne's number and reports themselves, and the partner passes only the serial number.

### Q5. Which channel does a partner use? (principal, with Software)

**The principal asked (2026-12-10): what is the difference between the partner app and a web form, and can the form be in the partner app?** Answer: **none that matters, and yes.** The earlier option C ("the partner app records it") was rejected for a weak reason, and it is withdrawn. What the rejected option really described was a free-text report written in the app, and that is the thing to avoid. A fixed-field form in the app is option B in another place. Where it sits changes four things:

- **What it depends on.** The partner app is not built, and what it records and hands on is itself open (`OI-SVC-01`). A form in it waits on that build. A stand-alone web form waits on a partner login, which is not specified either. Neither is ready, so the phone line carries the duty until one is.
- **Who can reach it.** The guidance says tier C works "in the partner app only" (`service-tier-c-retail-triage.md`). No document says tiers A and B and the Depot use the same app. If they do, one form serves all four. If not, the others need the web form or the phone.
- **Whether it works with no signal or no login.** A phone line does. An app or a web form does not.
- **What it may hold.** In either place it has fixed fields only (serial number, date, which of (a) or (b)) and no free-text field, which is what keeps health data out (`CLAUDE.md` §5). The partner app is not a place a person's health record may be written, and it holds none of [UHDR](../GLOSSARY.md#uhdr).

| | Option | Cost |
|---|---|---|
| **A** | **A dedicated partner safety address and phone line**, answered in business hours, with an emailed or logged receipt | Cheapest; works for a counter with no login or signal. Needs a monitored inbox and a rule for out-of-hours, and an email carries free text, which invites health data |
| **B** | **A fixed-field report form in the partner app**, with no free-text field and a receipt number | Prevents health data by construction, and puts the report where the partner already records the intake. Waits on the partner app and its hand-off design (`OI-SVC-01`) |
| **B2** | **The same form as a stand-alone web page** behind a partner login | Needed only for a partner who does not use the app (tiers A, B, the Depot, if they do not). Another thing to build and keep |
| **D** | **B (or B2) with the phone line (A) as the fallback** | Two channels to keep alive; covers a counter with no network |

**Recommendation (revised): D with B**: the form in the partner app, and the phone line as the fallback, with the phone line alone until the app and the complaint store (`OI-PMS-02`) exist. B2 only if a tier does not use the app. The form opens a complaint record the same business day (`NP-PMS-001` §3.3), and the receipt carries the complaint number. **ANSWERED 2026-12-10, the principal: the form in the partner app (the app may be web based), with a phone line as the backup.** That is D with B. Tiers A and B and the Depot all use the partner app, so one form serves every tier and B2 is not needed. The phone line's number and hours are **to be determined later** (the principal, 2026-12-10); **there is a receipt** (the principal, 2026-12-10): a reference number, with nothing about the person or their health, that NeurOne assigns (the complaint number, `NP-PMS-001` §3.3) and that appears in the partner app **even when it was first given over the phone**. **How the number is made (the principal, 2026-12-10):** NeurOne attaches the reference number to the serial number when the report is registered in NeurOne's systems. A form submitted in the partner app is received by the system, which generates the number and adds it. For a phone report, the NeurOne employee fills in the same form at NeurOne, and the system adds the number. The partner never keys a number in: everything registered, the receipt included, is made available to the partner in the partner app or portal. The app's screens and the portal's design stay with `OI-SVC-01`. The app and its hand-off design are still open (`OI-SVC-01`), so until they exist the phone line carries the duty alone.

### Q6. What does a partner do with the helmet? (principal, Quality)

The intake procedure sends it to the Depot. Which of these does the contract require: **A** the helmet is held as received, not powered, until NeurOne says where to send it; **B** it is shipped to the Depot within a stated time; **C** the partner's tier decides. And does the contract forbid the partner from returning the helmet to the person once a report is made? (A hurt person's helmet, returned, may be used again. This is a question for Quality, because it is a risk-control step.)

**ANSWERED 2026-12-10, the principal, in two steps. First: B (shipped to the Depot within a stated time). Then changed to C: the partner's tier decides what is done with the helmet.** C replaces B. **And: the partner may not return the helmet to the person once a report is made (a safety rule).** The partner keeps the helmet and does what its tier's procedure says. Not yet stated: what each tier's procedure is (for tier C, the Depot is the only place the helmet can go), and any time limit. Both go to Quality and are written into the tier documents.

### Q7. What does the partner keep, and what is the consequence of not reporting? (principal, counsel)

The record of each report the partner passed on (serial number, time, receipt): kept for how long, with what source, and audited how? A period with no source is a row in `docs/status/unjustified-choices.md` (`CLAUDE.md` §19). What does the contract do about a partner that fails to report: a notice, a cure period, suspension from the network, or termination? *Counsel:* does a partner that fails to report create a liability for NeurOne, and is a contract term enough or is the duty to be a condition of training and certification (`service-network-overview.md` rule 6)?

### Q8. Is the training and the guidance changed with it? (principal, Quality)

Rule 5 appears in four tier documents and the Depot's. Whoever answers Q1 to Q7 also decides whether the partner **training** per tier teaches "if you are not sure, it counts", with an example of each kind of report, and whether a partner has a test. The guidance is not issued until the service owner reviews it (`OI-SVC-09`).

**ANSWERED 2026-12-10, the principal: yes.** Partner training and guidance teach "if you are not sure, it counts", with an example of each kind of report. **Partners are tested on it** (the principal, 2026-12-10). Not stated: the test, its pass mark and how often it is repeated.

## 6. What is assumed, and not checked

- That `NP-PMS-001` §3.3 (adopted 2026-12-09 by the principal) stands: a partner passes a report to NeurOne support, and NeurOne's own clock starts at Quality the same business day.
- That every partner (tiers A, B, C, the Depot) is bound by one clause. If the Depot, as a NeurOne unit, is not a partner but part of NeurOne, Q2 and Q7 differ for it.
- That no regulation was read for this file. Every regulatory statement is as `NP-PMS-001`, `regulatory-strategy.md` and `oi-priv-86-injury-report-route.md` have it, and where they cite no figure, none is given here.
- That a partner in the EU, UK or Canada is bound by the same clause until counsel says another is needed.

## 7. What to send back

- For each of Q1 to Q8, the option chosen (or another), with a short rationale (`CLAUDE.md` §18).
- Counsel's answers to Q2, Q3, Q4 (the basis) and Q7 (the liability), **per market and tier, each with its source**. A figure with no source stays a working rule and a row in the register.
- The channel, its address or form, and who answers it.
- Conditions that would reopen it (for example, T1 found outside the general wellness policy, or a partner found to be NeurOne's agent).
- Name, role and date.

**What the answer changes.** The partner contract clause of §4 is written and signed into the first partner agreement (`OI-PMS-04`). The partner guidance of §4's list is changed, `NP-PMS-001` §3.1 and §10 and `OI-PMS-04` are updated, `UC-272` moves to "Justified or retired" if a source is found, and the answer is logged in `docs/status/completed-decisions.md`. `OI-SVC-08` closes when the clause is written into the partner contract and the tier documents.

## 8. Recorded 2026-12-10, and what follows

- **Answered by the principal:** Q1 (counsel-set limit, the same business day meanwhile), Q5 (the form in the partner app, which may be web based, with a phone line as the backup; tiers A and B and the Depot use the app), Q6 (the tier decides what is done with the helmet, and a partner never returns it to the person), Q8 (taught, and partners are tested).
- **Open:** counsel's Q2, Q3, Q4 and Q7; and what Quality and Software still have to write: each tier's helmet handling and any time limit (Q6), the test (Q8), the phone line's number and hours (to be determined later, the principal, 2026-12-10) and the app and portal screens that show the receipt (Q5, `OI-SVC-01`), and the form's fields and receipt in the app design (`OI-SVC-01`).
- **Changed 2026-12-10 (#1354, `31537b856`):** the partner guidance (`service-network-overview.md` rule 5 and the four tier documents), `service-procedure-intake.md` §4 and `NP-PMS-001` §3.1, §3.3, §10 and §11 now say the same business day, the holding rule, and the tier documents say a partner does not give the helmet back. *Was:* they said two business days, and the edit, with `OI-PMS-04`, was to follow as its own change.

## 9. Rulings of 2026-12-24 (the principal)

| Question | Ruling |
|---|---|
| **Q2, Q3** | **Kept for counsel.** Nothing is decided; the same-business-day holding rule of Q1 stands meanwhile |
| **Q4** what the partner passes, and how NeurOne reaches the person | **A service request or report is the same process as a warranty claim; the only difference is who pays for it.** A safety report therefore follows the claim route (`OI-SVC-01`; and the proposal in the `OI-PRIV-82` brief section 10, PR #1583, which is not ruled). The partner passes the serial number and that a report was made, as rule 5 already says, and NeurOne follows up through the claim process |
| **Q7** the partner's record, and the consequence of not reporting | **The recommendation is accepted:** the partner keeps the serial number, the time and the receipt number of each report it passed on; NeurOne audits that record against its own complaint records; the consequence escalates from a notice, to a cure period, to suspension from the network |

**Not decided, and not assumed:**
- **Who pays for a safety report.** "The only difference is who pays" does not say who, for a report of harm or an unsafe finding. It is not assumed to be the owner.
- **How NeurOne reaches the person if the registry holds no serial.** The `OI-PRIV-82` proposal (section 10) has an owner's claim carry the [helmet ID](../GLOSSARY.md#helmet-id) and a secret from the owner's app, so NeurOne cannot look an owner up from a serial. A report made by a partner for a person who has not made a claim is then not reachable that way. It depends on `OI-PRIV-82` Q10 and Q11.
- **The person who is not the owner,** or a helmet that is unregistered, for a report of harm.
- **Counsel's parts of Q7:** the retention period and its source (no figure is chosen, so no register row is added, `CLAUDE.md` §19), whether a failed report creates a liability for NeurOne, and whether the duty is also a condition of training and certification.
- **The Q6 helmet handling per tier, the partner test and its pass mark, the phone line's number and hours:** unchanged, still to be written.

`OI-SVC-08` stays open for the contract wording, which waits on counsel.


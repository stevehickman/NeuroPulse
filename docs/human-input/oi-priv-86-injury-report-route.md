# OI-PRIV-86 — where a warranty claim that reports an injury or a symptom goes

**Status:** ANSWERED 2026-12-09 by [the principal](../GLOSSARY.md#the-principal): **every recommendation accepted** (Q1 A, Q2 B, Q3 A with B and D, Q4 B). Under Q2 B, every warranty claim opens a complaint record. Recorded in `NP-PMS-001` §3.1, §3.2 and §3.3 (the route, the complaint record's access, retention and erasure, and the support instruction of §6, in force from [T1](../GLOSSARY.md#t1)'s first shipment), `docs/reference/data-architecture-detail.md` §5.7 (`REQ-WARR-11`), built in `ci/warranty/warranty_registration_schema.sql` (`complaint_ref` on every claim; `np_warranty_note_withdraw()` and its own role), tested by `ci/test_warranty_schema.py` and `ci/test_warranty_lifecycle.py`, and logged in `docs/status/completed-decisions.md`. Finding F5 is corrected in the partner documents of `docs/external-facing/`. Carried on: counsel's answers on §2 and on Q4's per-market duties and periods, and F3 (`OI-PMS-06`); Clinical's wording for step 6 (`OI-PMS-07`); the complaint store and its support-tool step (`OI-PMS-02`, F6). Originally: DRAFT, not sent.

**From:** Software (Claude Code session, 2026-12-06).

**To:** the principal, with the Quality Lead (interim: the principal, `NP-QMS-001`) and the Regulatory Lead (unfilled; the
regulatory questions go to counsel under the existing RISK-03 engagement, GitHub #5, as `NP-REG-PBM1064-001` §1 requires).
The Privacy Lead (interim: the principal) is consulted on Q3 and Q4.

**GitHub issue:** [#1244](https://github.com/stevehickman/NeuroPulse/issues/1244)

**What is asked.** The warranty registry (`ci/warranty/warranty_registration_schema.sql`) has no claim kind for an injury
or a symptom, on purpose (`REQ-WARR-02`): health statements are not to be collected beside an owner's name, email and
address. An owner who reports a burn or a reaction while making a claim must still be heard, and today nothing says where
that report goes; the only place left to write it is a claim note, which is what `REQ-WARR-02` exists to prevent. Four
decisions close `OI-PRIV-86`: which process receives the report (Q1), what the registry records of it (Q2), what stops it
reaching a note (Q3), and how long the complaint record keeps it and what an erasure reaches (Q4). Each question has
options, costs and a recommendation, and §6 drafts the instruction to support staff. **Nothing here is a decision, and
nothing in the repository acts as if one has been made.** The regulatory readings in §2 are an engineering reading of
the sources named, not legal advice; each one marked *Regulatory to confirm* needs counsel's answer before it is relied on.

## 1. What already exists

The route is mostly there. It has not been joined to the warranty registry.

| What | Where | Tier | What it says |
|---|---|---|---|
| Complaint definition and intake | `NP-PMS-001` §3, §3.1 | T1 and [T2](../GLOSSARY.md#t2) | A complaint is any communication alleging a deficiency in identity, quality, durability, reliability, safety or performance after the device leaves [NeurOne](../GLOSSARY.md#neurone)'s control. It is applied to both tiers. Support triages every channel (in-app form, website form, phone, chatbot) and escalates a true complaint within 1 business day. **Warranty and repair intake is a listed channel:** a returned unit with a safety-relevant fault is a complaint whether or not the customer used the word |
| Complaint record | `NP-PMS-001` §3.2 | T1 and T2 | Device identification (the [warranty token](../GLOSSARY.md#warranty-token)), date received, nature of the complaint, investigation, corrective action, reply. It holds no [UHDR](../GLOSSARY.md#uhdr), and an investigation that needs session data goes through the same per-element consent gate as any other UHDR access (`CLAUDE.md` §6.1): "it cannot bypass consent because it's a complaint" |
| Complaint store | `NP-PMS-001` §11, `OI-PMS-02` | T1 and T2 | **Not chosen.** The complaint-handling tool is open, possibly part of the [eQMS](../GLOSSARY.md#eqms) selection |
| Reporting decision tree | `NP-PMS-001` §5 | T2, after [510(k)](../GLOSSARY.md#510k) clearance | Death or serious injury: an MDR report within 30 days (21 [CFR](../GLOSSARY.md#cfr) §803.50), 5 days where remedial action is needed (§803.53); a malfunction likely to cause one: an MDR report; a [field safety corrective action](../GLOSSARY.md#fsca) where needed. Before clearance, and always for T1, complaints are handled in the quality system with no MDR filing |
| Severity and [CAPA](../GLOSSARY.md#capa) | `NP-QMS-CAPA-001` §4, §5; `NP-PMS-001` §6 | T1 and T2 | Post-market complaints and adverse events are CAPA triggers. **Critical** is "actual or potential patient harm", and opens a CAPA the same business day. A Major or Critical complaint always opens one |
| Risk feedback | `NP-RM-001` §12 | T1 and T2 | A post-market complaint or adverse event triggers a risk review; complaint data re-estimates severity and probability |
| Who | `NP-PMS-001` §10 | T1 and T2 | Quality Lead owns the plan and the MDR filing decision (interim: the CEO); Support triages; Regulatory Lead files; service partners report T2 safety-relevant field reports within 2 business days (`OI-PMS-04`) |
| The token in the complaint record | `oi-priv-55-warranty-token-keyed-hash.md` §7 row 10; `OI-PRIV-55` close | T1 and T2 | The complaint record holds the raw warranty token. The principal's ruling of 2026-11-29 made it an allowed store; a joining query between the registry and the [fleet database](../GLOSSARY.md#fleet-database) is for a stated purpose (complaint investigation is one) with Privacy Lead sign-off (`NP-FW-EMMC-002` §A, the note before §A.6) |
| Privacy incidents | `NP-SEC-BR-001`; `NP-PMS-001` §7 | T1 and T2 | A separate plan with a separate scope. A single incident with both a privacy and a device-safety side runs both in parallel. It does not cover an injury report and is not the route |
| Partner guidance | `docs/external-facing/service-network-overview.md` rule 5; `service-tier-c-retail-triage.md` step 5 and *Records*; `service-depot.md` | T2 only (as written) | A partner passes a safety-relevant report on a **Pro (T2)** unit to NeurOne within 2 business days, separately from the helmet, and records nothing about the person's health. **Nothing is said for a T1 unit** (finding F5) |

**What does not exist.** No document links a warranty claim to a complaint record. No warranty registry service, support
tool or in-app support form is built: the registry is a schema and its tests. No support instruction exists.

## 2. What the obligations are, by tier and market

The markets are not fixed (`OI-PRIV-85`, `UC-243`). The two named in the record are the US and the EU (the EU charger
note in `commercial-model.md` §2.2). Any other market Regulatory adds gets its own row.

| Tier, market | Obligation the report falls under | Reading | Checked against |
|---|---|---|---|
| **T2, US** (after clearance) | **Complaint files:** 21 CFR §820.35(a), with [ISO 13485:2016](../GLOSSARY.md#iso-13485) §8.2.2, which the [QMSR](../GLOSSARY.md#qmsr) incorporates by reference since 2026-02-02. §820.198, which `NP-PMS-001` §2 and §3.2 cite, no longer exists (finding F1). **Medical device reporting:** [21 CFR Part 803](../GLOSSARY.md#21-cfr-part-803) (§803.50, §803.53), as `NP-PMS-001` §5 has it | Binding. §820.35(a)(4) asks for the **complainant's name, address and phone number** in the complaint record, so the complaint record holds identity whatever the registry does | §820.35 from the eCFR listing (search result, 2026-12-06); Part 803 as `NP-PMS-001` cites it. *Regulatory to confirm the full §820.35(a) list* |
| **T2, US** (before clearance, investigational units) | Not covered by the decision tree. *Regulatory to confirm* what applies to seeded research units (Part 812 adverse-effect reporting if they are under an IDE) | Open | Not checked |
| **T1, US** | [FDA](../GLOSSARY.md#fda)'s general wellness policy (updated January 2026): [CDRH](../GLOSSARY.md#cdrh) does not intend to examine low-risk general wellness products for whether they are devices or meet the premarket and post-market requirements, **which include the quality system regulation and medical device reporting**, provided the product is intended only for general wellness use **and** is low risk. So, under the policy, there is no complaint-file or MDR duty for T1. **`NP-PMS-001` applies its complaint process to T1 anyway, by choice**, and §2 of it says §820.198 applies to T1, which overstates the legal position (F1) | Voluntary, as long as the policy covers T1. Whether it does (low risk, with electrical stimulation, a 1064 nm source and photic driving) is already counsel's question (`OI-UPG-02` Q1, RISK-03). *Corrected 2027-01-01: those two ask about the shared chassis and the [LED](../GLOSSARY.md#led) array, not about electrical stimulation or photic driving, which `OI-REGSTRAT-07` now asks* | FDA general wellness guidance, January 2026 version, via secondary summaries (search, 2026-12-06). *Regulatory to confirm* |
| **T1, US** — consumer product law | The Consumer Product Safety Act's §15(b) duty to report a defect that could create a substantial product hazard. The [CPSA](../GLOSSARY.md#cpsa)'s definition of a consumer product (15 U.S.C. §2052(a)(5)) excludes devices as defined in [FDCA](../GLOSSARY.md#fdca) §201(h). Whether a general-wellness helmet is a device that FDA chooses not to regulate (so outside the CPSA) or not a device (so possibly inside it) is not settled here | **Unknown.** If the CPSA reaches T1, its reporting clock is far shorter than any complaint process here assumes | 15 U.S.C. §2052 (search, 2026-12-06). *Regulatory to confirm* |
| **T1 and T2, US** — the health statement itself | The report is consumer health data under state laws such as Washington's [My Health My Data](../GLOSSARY.md#mhmd) Act, which `NP-SEC-BR-001` §6.5 already names. Collecting it may need a consent or a necessity basis of its own | Open | Not checked. *Counsel to confirm* |
| **T1, EU** | **[EU MDR](../GLOSSARY.md#eu-mdr) Annex XVI** (brain-stimulation equipment that applies electrical currents or magnetic fields through the cranium; common specifications in Implementing [Regulation (EU) 2022/2346](../GLOSSARY.md#regulation-eu-20222346), Annex VII, applicable from 22 June 2023). If T1 is in scope, the MDR applies to it, **its vigilance duties (MDR Art. 87, serious incidents and field safety corrective actions) included**, and T1 needs an MDR complaint and vigilance process in the EU like a medical device. `NP-REG-UPG-001` §6.5 raised this for counsel (`OI-UPG-02`); `NP-PMS-001` §2 and §8 do not reflect it (finding F2) | **Possibly binding.** Annex XVI scope is the engineering reading of `NP-REG-UPG-001` §6.5; whether Art. 87 applies to Annex XVI products in the same way was not found in the sources checked | Implementing Regulation 2022/2346 and the Commission's Annex XVI Q&A (search, 2026-12-06). *Regulatory to confirm, including Art. 87* |
| **T1, EU** — if not in MDR scope | **[General Product Safety Regulation](../GLOSSARY.md#gpsr) (EU) 2023/988.** A manufacturer reports an accident caused by its product through the Safety Business Gateway without undue delay (Art. 20(1)) and keeps an internal register of complaints (Art. 9; the paragraph number was not confirmed) | Binding if the GPSR, not the MDR, governs T1 | The Commission's Safety Business Gateway guidelines and EUR-Lex summary (search, 2026-12-06). *Regulatory to confirm the article and the interplay with the MDR* |
| **T2, EU** | MDR Art. 83 to 92 (post-market surveillance, vigilance). Since 2026-12-08 T2 is an EU/EEA market (the principal; `docs/reference/regulatory-strategy.md`, `OI-REGSTRAT-01`); `NP-PMS-001` §8 lists the duties as required and not yet specified (`OI-PMS-05`). The UK and Canada are T2 markets too | Binding once T2 is placed on the market there | `NP-PMS-001` §8. *Regulatory to confirm* |
| **Both tiers, EU** — the health statement itself | [GDPR](../GLOSSARY.md#gdpr) Art. 9(1) special-category data. The lawful basis for a complaint record differs: Art. 9(2)(i) (public health, quality and safety of medical devices, on the basis of Union or Member State law) fits where the MDR applies; outside it, explicit consent (Art. 9(2)(a)) or legal claims (Art. 9(2)(f)) | Open | GDPR text as cited in `REQ-WARR-02`. *Counsel to confirm* |

**Two consequences, whatever counsel says.** (1) Every warranty claim that alleges a fault already meets `NP-PMS-001`'s
complaint definition, injury or not. A claim is a complaint, and an injury report is one more fact about it. So the route
is not a new process: it is the complaint process, reached from the warranty claim. (2) The complaint record will hold
identity beside the health statement (§820.35(a)(4) asks for it for T2, and the complainant must be answered for T1 too).
`REQ-WARR-02` does not stop that; it decides **which store** holds the two together, under which access and which
retention. The registry is the wrong one: it is the support database, read by everyone who handles a warranty, kept for
the warranty's term.

## 3. What is assumed, and not checked

- That `NP-PMS-001`'s choice to apply its complaint process to T1 stands. If the principal withdraws it, Q1's answer for
  T1 changes, and the EU row above may make it binding anyway.
- That the person reporting is the [warranty owner](../GLOSSARY.md#warranty-owner) and may not be the person hurt (`CLAUDE.md` §6.0: the owner is not
  assumed to be the wearer). The person hurt may be a member of the owner's household, or a clinic's patient.
- That the complaint tool (`OI-PMS-02`) will be a separate store with its own roles, not a table in the registry
  database. If it were the registry database, Q3's separation would rest on roles alone.
- That no other product feature collects an injury report (no in-app adverse-event form is planned in any document found).

## 4. The questions

### Q1. Which process receives an injury or symptom report, and who?

| | Option | Cost | What stays open |
|---|---|---|---|
| **A** | **The complaint process of `NP-PMS-001` §3, for both tiers.** Support opens a complaint record and hands it to the **Quality Lead** (the role, interim the CEO), who classifies it (Critical for any actual or potential harm, `NP-QMS-CAPA-001` §5), opens a CAPA the same business day, and decides reportability: Part 803 for cleared T2 units, and for T1 whatever Regulatory finds under §2 (MDR vigilance or GPSR Art. 20 in the EU; possibly CPSA §15(b) in the US). The **Regulatory Lead** files | None new: it is the existing plan, plus a link from the warranty claim. It needs `OI-PMS-02` (a complaint store) before the first unit ships | The per-market reportability answers of §2 |
| **B** | **A separate adverse-event intake**, distinct from complaints, for reports that name an effect on a body | A second process, store and training for one class of complaint. The same report is still a complaint under `NP-PMS-001` §3, so both run | Why two processes for one report |
| **C** | **A, with intake contracted out** to a vigilance or safety-reporting service | A data-processing agreement for health data, a contract and a cost per case. Useful at volume, or where NeurOne has no EU presence | Vendor selection; whether the vendor is a processor or an authorised representative |

**Recommendation: A.** It is the plan the [QMS](../GLOSSARY.md#qms) already has; the gap is only that the warranty claim was never connected to
it. C can follow if volume or an EU authorised representative calls for it.

### Q2. What does the warranty registry record of it?

| | Option | Cost |
|---|---|---|
| **A** | **Nothing.** The complaint record holds the warranty token (an allowed store, `OI-PRIV-55`); the registry holds no trace | Simplest. Nothing on the claim tells support that a complaint exists, so a claim could be resolved, and later deleted with its registration (`REQ-WARR-05`), while its complaint is still being investigated. A legal hold set only on those claims would mark them (see C) |
| **B** | **A complaint reference on every claim, unconditionally.** Every warranty claim alleging a fault is a complaint anyway (§2, consequence 1), so every claim gets a complaint record and its number, `complaint_ref`, is `NOT NULL` | The reference says nothing about an injury, because every claim has one. Support can see that a complaint exists and ask Quality before closing the claim. A schema change (`warranty_claims.complaint_ref`, its test, a `REQ-WARR-02` part) and a complaint record per claim, which `NP-PMS-001` §3 already implies |
| **C** | **A flag or a claim kind set only when an injury or symptom is reported** (`safety_referral`, `INJURY`) | Rejected, listed for completeness. A field set only on a sensitive condition reveals the condition (`CLAUDE.md` §5.1 rule 2; `scripts/check-redaction-shape.ts`): beside a name and address it says "this person reported being hurt", which is the health statement `REQ-WARR-02` keeps out |

**Recommendation: B**, if the principal confirms that every warranty claim opens a complaint record. Otherwise **A**.
Under either, the holding of a claim while its complaint is open must not be visible only on the injured: if a hold is
needed, Quality sets it on the complaint record's side, or every claim with an open complaint is held, which under B is
every claim until Quality closes its complaint.

### Q3. What keeps the report out of the notes?

| | Option | Cost | Strength |
|---|---|---|---|
| **A** | **The support instruction alone** (§6), with training and the annual PMS review | A document and training | Depends on every agent, every time |
| **B** | **A, plus a step in the support tool:** the claim screen asks "does the report mention anything that happened to someone's body?" and, on yes, opens the complaint record for the text instead of the note field, writing nothing to the registry | A design requirement on the support tool, which is not built. Cheap if written before it is | Puts the right place one click away at the moment of writing |
| **C** | **A, plus a keyword filter on notes** (a trigger refusing words such as *burn*, *rash*, *headache*, *seizure*) | Eleven languages, false positives ("burned the firmware"), misses paraphrase. The refusal itself would have to be logged without the text | Weak, and gives false assurance. Not recommended as a control |
| **D** | **A, plus a correction path and a sample review.** The notes role today has `SELECT` and `INSERT` only (`warranty_registration_schema.sql`), so a note written by mistake cannot be removed before its retention ends (finding F4). Add a function that moves a note's text to its complaint record and deletes the note, under a recorded reason, and have Quality sample notes at the annual PMS review (`NP-PMS-001` §9) | A function, its role and test; a sampling step | Detects and repairs what A misses |

**Recommendation: A, B and D together.** B prevents most misfiling at the point of writing, D repairs what gets through,
and neither is costly if specified before the support tool exists. C is not recommended.

### Q4. Where does the complaint record sit against UHDR and SHDR, and what does an erasure reach?

- **It is not [SHDR](../GLOSSARY.md#shdr).** It tells NeurOne about a person's body, not about the device's condition (`CLAUDE.md` §5.1, SHDR's
  defining test). It never enters the fleet database, and no complaint content is attached to a fleet record.
  *(2026-12-08: an owner's erasure request does not reach the fleet record either: SHDR sent while reports were on is
  NeurOne's, with no erasure on request (the principal's ruling on `OI-PRIV-101`; counsel's limits, `OI-PRIV-102`). It
  removes the registration, so the token the complaint record holds no longer resolves to the owner through it. Ending a
  registration does the same at once (`REQ-WARR-08`). A complaint record that names its complainant beside that token
  still ties the helmet's SHDR to a person, so it is one of the records counsel is asked about in
  `oi-priv-85-warranty-retention-periods.md` §3a, S2.)*
- **It is not UHDR either, and must not draw on it.** UHDR is the person's record on their device and their backups,
  which NeurOne never reads. A complaint record holds only what the complainant chose to tell NeurOne. Session data enters
  an investigation only through the person's own consent (`NP-PMS-001` §3.2, `CLAUDE.md` §6.1): support never asks for a
  recovery code, a backup or session data.
- **It is a third store: personal data, special category, held under the QMS.** Its own access (complaint handlers and
  Quality, not general support), its own retention, and inside `NP-SEC-BR-001`'s scope as a store of health data.

| | Option for retention and erasure | Cost |
|---|---|---|
| **A** | **QMS retention.** The complaint record is kept for the period the QMS sets for complaint records (ISO 13485 §4.2.5: at least the device's lifetime as the organisation defines it, or as regulation requires; *Regulatory to confirm the figure and the §820 rule*), and an owner's erasure request removes the registration (`REQ-WARR-06`) but **not** the complaint record, which is kept under GDPR Art. 17(3)(b) or (c) where a duty applies. The owner is told so when they report | A notice at intake and in the privacy notice. Where no duty applies (T1 outside every regime of §2), Art. 17(3) may not cover it, which is Q4's open limb |
| **B** | **As A where a duty applies; elsewhere, the complaint record is minimised at closure:** identity removed, the [de-identified](../GLOSSARY.md#de-identification) record kept for trending | A per-market rule, and a closure step. Keeps T1 trending data without holding identity where nothing requires it |
| **C** | **The complaint record follows the registration** and is erased with it | Conflicts with the T2 complaint-file duty, and with MDR or GPSR duties if they reach T1. Not viable where they apply |

**Recommendation: B**, with counsel naming, per market, where a duty applies (that is A's rows). The periods are counsel's,
like `OI-PRIV-85`'s; any figure with no source becomes a row in `docs/status/unjustified-choices.md` (`CLAUDE.md` §19).

## 5. Findings made while writing this, not raised as items

- **F1.** `NP-PMS-001` §2 and §3.2 cite 21 CFR §820.198 and §820.3(b), which the QMSR replaced on 2026-02-02 (complaint
  records are now §820.35(a) with ISO 13485 §8.2.2), and §2 says the complaint-file rule applies to T1, which under the
  general wellness policy it does not as law. §3.2's record lists the warranty token as the only identification, while
  §820.35(a)(4) asks for the complainant's name, address and phone number. `NP-REG-UPG-001` §6 already uses the QMSR form. *(2026-12-06: the §820.198 citations in `NP-PMS-001` References, §2 and §3.2 are corrected to §820.35(a) with ISO 13485 §8.2.2. The §820.3(b) definition citation, the T1 applicability and the §3.2 field list are not, and stay with this item.)* *(2026-12-08: the rest of F1 is corrected too: §3's definition is ISO 13485:2016 §3.4 as the QMSR applies it through §820.3, §2 states the rule binds T2 and is applied to T1 by NeurOne's choice, and §3.2 lists the complainant's name, address and phone number. F1 is closed; the complaint record's access, retention and erasure stay with Q4.)*
- **F2.** `NP-PMS-001` §2 and §8 treat EU MDR as not active, because T2 has no CE-marking plan. If Annex XVI reaches T1
  (`NP-REG-UPG-001` §6.5, `OI-UPG-02`), EU post-market duties start with T1's EU launch, not with T2. *(2026-12-08: corrected in `NP-PMS-001` §2, §8, §10 and the front matter, which now state the possibility for T1, with the GPSR as the alternative, and add `OI-PMS-05`: counsel's answer before T1 is first placed on the EU market. Nothing is specified for T1 in the EU until then.)*
- **F3.** No document considers US consumer product law (CPSA §15(b)) for T1 (§2). *(2026-12-09: put to counsel as part of `OI-PMS-06`.)*
- **F4.** The notes role (`warranty_claim_notes_access`) can read and insert but not delete or correct, so a health
  statement written in a note by mistake stays until the retention job deletes it (Q3 D). *(2026-12-09: corrected by Q3 D: `np_warranty_note_withdraw()`, granted only to `warranty_claim_notes_correction`, `REQ-WARR-11` (b). The notes role still cannot delete.)*
- **F5.** The partner guidance (`service-network-overview.md` rule 5, `service-tier-c-retail-triage.md` step 5,
  `service-depot.md`) routes safety-relevant reports to NeurOne for T2 units only; `NP-PMS-001` §3.1 makes a
  safety-relevant return a complaint for both tiers. *(2026-12-09: corrected; each of the three now routes a safety-relevant report, and any report that a person was hurt or felt unwell, to NeurOne support within two business days for either tier, recording nothing about anyone's health. `NP-PMS-001` §3.1, §10 and `OI-PMS-04` say the same.)*
- **F6.** The complaint store does not exist (`OI-PMS-02`, target Month 9), and no T1 unit can ship with an instruction
  that points at nothing. *(2026-12-09: `NP-PMS-001` §3.3 says no unit ships before the store exists, and `OI-PMS-02` now blocks T1 launch and carries the store's requirements.)*

Each becomes an edit or an [open item](../GLOSSARY.md#open-item) once the principal answers: F1, F2 and F5 are `NP-PMS-001` and external-facing
edits, F4 is a schema change, F3 joins counsel's questions under `OI-UPG-02`.

## 6. Draft support instruction (not in force)

*(2026-12-09: adopted, with its brackets resolved, as the instruction of `NP-PMS-001` §3.3, which is the controlled text; this draft is kept as the trail.)*

This is a draft for the principal and Quality to approve. It goes into a controlled procedure (a support work instruction
under `NP-PMS-001` §3.1) only once Q1 to Q3 are answered, and it is written for options 1A, 2B and 3 A+B+D; the bracketed
parts change with other answers. Wording that tells a person what to do about their own health is Clinical's to approve.

> **When someone reports that a person was hurt or felt unwell**
>
> This applies to every report, whichever tier the helmet is, however it reaches you (a warranty claim, a phone call, a
> chat, a form, a returned helmet), and whoever is reporting: the owner, a user, a clinic or a partner. It covers a burn,
> heat, a rash or skin reaction, pain, a headache, dizziness, a seizure or anything like one, a change in vision or
> hearing, a nosebleed, a shock or tingling, or anything else the person says happened to them or to someone else while
> or after using the helmet. If you are not sure whether it counts, it counts.
>
> 1. **Never write it in the warranty claim or its notes.** The claim gets the part that failed, in its fixed list, and
>    nothing about what happened to anyone. Do not write it in a ticket, an email to colleagues or a chat either.
> 2. **Open a complaint record and write it there** [the complaint tool, `OI-PMS-02`], in the person's own words: what
>    happened, when, which part of the helmet and which session type if they know, and what they did about it. Ask only
>    what you need. Do not ask for their diagnosis, their medical history, their sessions, their backup or their recovery
>    code, and do not ask them to send data from the app. If an investigation needs session data, Quality asks the person
>    for it through the consent the app provides.
> 3. **Record the helmet, not more people than needed.** Record the serial number and the warranty token, and the name and
>    contact details of the person reporting so Quality can reply. If the person hurt is someone else, do not record their
>    name unless Quality asks for it.
> 4. **Hand it to Quality the same business day.** [Notify the Quality Lead through the complaint tool.] Any report of a
>    person being hurt is classified Critical until Quality says otherwise.
> 5. **Link the claim and the complaint only by the reference.** [The claim's complaint reference, which every claim
>    carries.] Do not mark the claim in any other way.
> 6. **Tell the person what happens next:** that Quality will contact them, that what they told you is kept in a separate
>    safety record with restricted access and not with their warranty, and that it may be kept after their warranty ends
>    where the law requires [Q4's notice]. [Clinical to approve:] Ask them not to use the helmet until Quality has been in
>    touch, and if they need medical help, to get it; you cannot give medical advice.
> 7. **If you wrote it in a note by mistake,** tell Quality the claim number the same day. Quality moves the text to the
>    complaint record and deletes the note [the correction path, Q3 D]. Do not try to edit the note yourself.
>
> **Partners** (tiers A, B and C, and the Depot) follow steps 1 and 3: record nothing about anyone's health, and pass the
> report to NeurOne support within two business days, separately from the helmet, **for any tier**.

## 7. What to send back

- For each of Q1 to Q4, the option chosen (or another), with a short rationale (`CLAUDE.md` §18 wants a derivation).
- Under Q2 B, whether every warranty claim opens a complaint record.
- Regulatory's answers on each *Regulatory to confirm* row of §2, per market, and the complaint-record retention period
  under Q4 with its source.
- Approval, changes or rejection of the §6 instruction, and Clinical's wording for its step 6.
- Conditions that would reopen it (for example, T1 found outside the general wellness policy, or Annex XVI confirmed).
- Name, role and date.

**What the answer changes.** `NP-PMS-001` §2, §3.1 and §3.2 gain the warranty-claim route and the corrections of F1 and
F2; the support instruction is issued as a controlled work instruction; under Q2 B and Q3 D the registry schema gains
`complaint_ref` and the correction function, with `REQ-WARR-02` parts and tests in `ci/test_warranty_schema.py`; the
partner guidance is aligned (F5); and the answer is logged in `docs/status/completed-decisions.md`. `OI-PRIV-86` closes
when the route is named and the instruction exists; the regulatory answers and the schema work can follow as their own
items.

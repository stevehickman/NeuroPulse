# Post-Market Surveillance Plan

**Project:** NeurOne

**Document:** NP-PMS-001

**Revision:** 10

**Date:** 2026-12-15

**Status:** ACTIVE

**Effective Date:** 2026-07-27

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [21 CFR Part 803](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-803) (Medical Device Reporting); [21 CFR Part 820](https://www.ecfr.gov/current/title-21/chapter-I/subchapter-H/part-820) (the Quality Management System Regulation, QMSR, in effect since 2026-02-02; it replaced the QSR and incorporates [ISO 13485:2016](https://www.iso.org/standard/59752.html) by reference); [ISO 13485:2016](https://www.iso.org/standard/59752.html) §8.2 (feedback), §8.5 (improvement); [ISO 14971:2019](https://www.iso.org/standard/72704.html) §10 (post-market information); [NP-QMS-CAPA-001](np_qms_capa_001.md) Rev 1; [NP-RM-001](np_rm_001.md) Rev 1 §12; [NP-SEC-BR-001](np_sec_br_001.md) Rev 1 (privacy/security incident — distinct scope, cross-referenced not duplicated); [NP-DP-001](np_dp_001.md) Rev 1

**Related Issues:** —

**Gate:** T1 launch prerequisite (NP-DP-001 §6.4 gate schedule, Month 17 target)

**IEC 62304 Class:** N/A

**Applicable Standard:** 21 CFR Part 803; ISO 13485:2016 §8.2; ISO 14971:2019 §10; for T1 and T2 in their non-US markets (§8): EU MDR 2017/745 Art. 83–86 (post-market surveillance) and Art. 87–92 (vigilance), for T1 where MDR Annex XVI covers it; the UK Medical Devices Regulations 2002; and the Canadian Medical Devices Regulations (SOR/98-282) ss. 52–65

**Next Review:** Annual, and after any CAPA classified Critical or any regulatory reporting event

**Supersedes:** NP-PMS-001 Rev 1. Referenced as "planned Month 12" / "planned Year 2" in NP-DHF-001, NP-DP-001, NP-QMS-001, NP-RM-001 prior to Rev 1.

---

**Rev B (2026-07-27):** §3.1 Intake channels expanded with three channels omitted from Rev 1: a website contact form (distinct from the in-app form — reaches prospective buyers and anyone without a working app install), a phone support line for customers with an active priority-support benefit (Home Premium, T2 service contract), and a website chatbot for first-contact capture and response. No other content changed from Rev 1.

---

## 1. Purpose and Scope

This plan defines how [NeurOne](GLOSSARY.md#neurone) systematically collects, analyzes, and acts on post-market information about device safety and performance, per [ISO 13485:2016](GLOSSARY.md#iso-13485) §8.2 and, for the eventual [T2](GLOSSARY.md#t2) [510(k)](GLOSSARY.md#510k) product, [21 CFR Part 803](GLOSSARY.md#21-cfr-part-803). It closes the "(NP-PMS-001, planned Year 2)" placeholder in the [QMS](GLOSSARY.md#qms) process map (`docs/np_qms_001.md`) and the NP-RM-001 §12 post-market risk feedback loop reference.

**Scope:** All shipped NeurOne hardware ([T1](GLOSSARY.md#t1) and T2), firmware, and companion apps, across their service life. Distinguishes three post-market information streams that must not be conflated:

1. **Device safety/performance signals** — this document's primary subject: complaints, adverse events, [SHDR](GLOSSARY.md#shdr) fleet telemetry trends, service/repair data.
2. **Privacy/security incidents** (data breach, unauthorized access) — governed by NP-SEC-BR-001, not this document. A privacy incident that also indicates a device safety hazard (rare, but e.g. a security flaw enabling unauthorized stimulation control) triggers both plans in parallel; §7 defines the handoff.
3. **General product feedback** (feature requests, comfort preferences) — routed to product management, not a quality-system input unless it rises to the complaint definition in §3.

---

## 2. Regulatory Basis and Applicability

| Requirement | Applies to | Notes |
|---|---|---|
| ISO 13485:2016 §8.2.1 (feedback) | T1 + T2 | QMS-wide requirement regardless of regulatory tier |
| 21 [CFR](GLOSSARY.md#cfr) §820.35(a) (records of complaints), with ISO 13485:2016 §8.2.2 (complaint handling) | T2 (binding); T1 by NeurOne's choice | US [QMSR](GLOSSARY.md#qmsr) complaint handling requirement. Until 2026-02-02 this was §820.198 (complaint files), which the QMSR removed. **For T2 it binds** once T2 is a marketed device. **For T1 it is not binding in the US as long as T1 stays within [FDA](GLOSSARY.md#fda)'s general wellness policy** (January 2026 version): for a product intended only for general wellness use and of low risk, [CDRH](GLOSSARY.md#cdrh) does not intend to enforce the device post-market requirements, the quality management system regulation and medical device reporting included. NeurOne applies this plan's complaint process to T1 anyway (§3). Whether T1 is within that policy is counsel's question (`OI-UPG-02` Q1, RISK-03); in the EU, MDR Annex XVI may make complaint and vigilance duties binding on T1 (`NP-REG-UPG-001` §6.5). Both are set out in `docs/human-input/oi-priv-86-injury-report-route.md` §2 |
| 21 CFR Part 803 (MDR) | T2 only, post-510(k) clearance | Death/serious injury reports within 30 days (5 days if remedial action needed to prevent unreasonable risk); malfunction reports per schedule. T1 wellness-exempt devices are not subject to MDR, but any T1 complaint is still evaluated against the same severity criteria in case it reveals a hazard shared with T2 hardware (shared chassis, shared [zone modules](GLOSSARY.md#zone-module)) |
| [EU MDR](GLOSSARY.md#eu-mdr) 2017/745 Art. 83–86 (post-market surveillance) and Art. 87–92 (vigilance); UK [Medical Devices Regulations 2002](GLOSSARY.md#uk-mdr-2002) (Great Britain; Northern Ireland under the EU MDR); Canadian Medical Devices Regulations ss. 52–65 (distribution records, mandatory problem reporting, recall) | **T1:** possibly from T1's EU launch, if MDR Annex XVI covers it (counsel's question, `OI-UPG-02`, `OI-REGSTRAT-02`; §8); in the UK and Canada wherever T1 is a device. **T2:** in the EU/EEA, the UK and Canada once marketed there | T1 and T2 both launch in the US, the EU/EEA, the UK and Canada ([the principal](GLOSSARY.md#the-principal), 2026-12-08; `docs/reference/regulatory-strategy.md`). **T1.** MDR Annex XVI brings some products with no medical purpose into the MDR, among them equipment for brain stimulation that applies electrical currents or magnetic or electromagnetic fields that penetrate the cranium to modify neuronal activity. Implementing [Regulation (EU) 2022/2346](GLOSSARY.md#regulation-eu-20222346) (Annex VII) sets their common specifications, applicable from 22 June 2023. A T1 configuration with [BES](GLOSSARY.md#bes)/tACS or [tDCS](GLOSSARY.md#tdcs) (CLAUDE.md §3) looks like that equipment, so on an engineering reading T1 would be under the MDR in the EU, and its EU post-market duties would start when T1 is first placed on the EU market, not with any T2 [CE marking](GLOSSARY.md#ce-marking) (`NP-REG-UPG-001` §6.5). Whether that reading holds, and how far the MDR's vigilance articles reach Annex XVI products, are counsel's to confirm. If T1 is outside the MDR, the [General Product Safety Regulation](GLOSSARY.md#gpsr) (EU) 2023/988 would govern it instead, with its own accident reporting through the Safety Business Gateway (Art. 20) and complaints register (Art. 9), also to be confirmed. Either way, the EU has a post-market regime for T1. Whether T1 is a device in Great Britain or Canada is not checked (`OI-REGSTRAT-02`). **T2.** The routes are named, not planned (`OI-REGSTRAT-01`). For both tiers the specific duties, deadlines and report formats are not yet set out here (§8, `OI-PMS-05`); the PMS architecture (SHDR trending, complaint database, annual review) was built so that these can be added without a structural rework |
| electroCore gammaCore predicate vigilance obligations | T2 [cervical VNS](GLOSSARY.md#tcvns) only, post-clearance | Any post-market signal materially different from the predicate's known profile is evaluated for FDA notification per NP-REG-CVNS-001 |

---

## 3. Complaint Definition and Intake

A **complaint** is any written, electronic, or oral communication alleging deficiencies related to the identity, quality, durability, reliability, usability, safety, or performance of a NeurOne device after it has left NeurOne's control, or related to a service that affects its performance. This is the ISO 13485:2016 §3.4 definition, paraphrased here (the standard's own text governs), which the QMSR applies through 21 CFR §820.3: since 2026-02-02 the clause 3 definitions of ISO 13485 apply except for the terms §820.3 defines itself, and "complaint" is not one of them. Until then the definition was the QSR's §820.3(b). It is applied uniformly to T1 and T2, for T1 by NeurOne's choice (§2).

### 3.1 Intake channels

| Channel | Owner | Routing |
|---|---|---|
| In-app support / feedback form | Support | Triaged against complaint definition; true complaints escalated within 1 business day |
| Website contact form (neurone.life support page) | Support | Same triage and 1-business-day escalation as the in-app form. Distinct channel because it doesn't require a working app install or even device ownership — reaches prospective buyers, users mid-onboarding, and anyone whose app can't reach the internet |
| Phone support line | Support | Reserved for customers with an active priority-support benefit — [Home Premium](GLOSSARY.md#home-premium) (CLAUDE.md §2.1) or T2 service contract (CLAUDE.md §2.3) — not a general-public number. Same triage as other Support-owned channels; true complaints escalated within 1 business day |
| Website chatbot | Support (bot-assisted, first-line) | Captures and responds to initial contact on neurone.life; any exchange matching the complaint definition (§3 above) is escalated to a human agent under the same 1-business-day rule — the bot itself does not close out a complaint |
| Service-network partner reports (T1 and T2: clinics, retail partners and the Depot) | Service network partner tier (`docs/reference/service-network.md`) | Contractually required to route safety-relevant reports, and every report that a person was hurt or felt unwell, to NeurOne on the same business day they learn of it (the holding rule of 2026-12-10 until counsel sets a limit with its source, `OI-SVC-08`), whatever the tier, recording nothing about anyone's health (§3.3). Until 2026-12-09 this row covered T2 only, while the warranty/repair row below made a safety-relevant return a complaint for both tiers (`OI-PRIV-86` finding F5) |
| Warranty/repair intake | Support/Repair | **Every warranty claim opens a complaint record**, whatever it reports, and carries that record's reference (`complaint_ref`, §3.3; the principal, 2026-12-09, `OI-PRIV-86` Q2 B): a claim alleging a fault meets the §3 definition, and opening one for every claim means the registry never shows which claims concern a body. Any returned unit with a safety-relevant fault (thermal, stimulation, EMF-shielding-related) is a complaint regardless of whether the customer used the word. A report that someone was hurt or felt unwell follows §3.3 and is never written in the warranty claim |
| Social media / public review monitoring | Marketing (informational only) | Only escalated to complaint status if it describes a specific safety/performance deficiency traceable to a specific user — not general sentiment monitoring |
| Regulatory authority inquiry | Quality Lead | Always a complaint; highest-priority triage |

### 3.2 Complaint record (per 21 CFR §820.35(a) and ISO 13485:2016 §8.2.2)

Each complaint record captures: device identification ([warranty token](GLOSSARY.md#warranty-token) — never the SHDR-linked identity resolved beyond what's needed for the specific investigation, per the [UHDR](GLOSSARY.md#uhdr)/SHDR consent boundary in CLAUDE.md §5–§6), date received, the complainant's name, address and phone number (§820.35(a)(4); the details the complainant gives, never looked up from the warranty registry through the token, and only the complainant's, not those of another person the complaint concerns unless the investigation needs them), nature of complaint, investigation performed (or documented rationale if no investigation), corrective action taken, and reply to complainant if applicable. The complaint record is a store of its own: it is not SHDR and not the warranty registry. Its access, retention and erasure were decided by the principal on 2026-12-09 (`OI-PRIV-86` Q4 B):

- **Access.** Complaint handlers and Quality only, not general support. It holds special-category personal data (what happened to a person's body), so it is within `NP-SEC-BR-001`'s scope as a store of health data.
- **Retention where a duty applies.** Where a law keeps complaint records (the QMSR for T2 in the US; the EU, UK or Canadian regime that applies to the tier, §8), the record is kept, identity included, for the period that law sets. Counsel names, per market and tier, whether a duty applies and its period, with its source (`OI-PMS-06`); a period with no source is a row in `docs/status/unjustified-choices.md` (`CLAUDE.md` §19).
- **Retention where none applies.** At closure the record is [de-identified](GLOSSARY.md#de-identification): the complainant's name, address and phone number, any other person's details, the warranty token, the serial number and the claim's `complaint_ref` are removed, with any name or contact detail in its text, and the rest (device model and hardware revision, the nature of the complaint, the investigation and the corrective action) is kept for trending.
- **Erasure.** An owner's erasure request removes their [warranty registration](GLOSSARY.md#warranty-registration) (`REQ-WARR-06`) but does not reach a complaint record a duty keeps ([GDPR](GLOSSARY.md#gdpr) Art. 17(3)(b) or (c), counsel to confirm); the owner is told so when they report (§3.3 step 6). Where no duty applies, the request de-identifies the record at once, as closure would.
- **Until counsel answers.** Until `OI-PMS-06` names the duties, no complaint record is de-identified or deleted: a record destroyed under a duty cannot be restored, and one kept can still be de-identified once the answer comes. The intake notice says the record may be kept.

Complaint records do not require or store UHDR — a complaint investigation that needs session-level data must go through the same per-element clinician consent gate as any other UHDR access (CLAUDE.md §6.1); it cannot bypass consent because "it's a complaint."

### 3.3 Reports that a person was hurt or felt unwell

*(The principal, 2026-12-09: every recommendation of `docs/human-input/oi-priv-86-injury-report-route.md` accepted, `OI-PRIV-86`.)* The warranty registry has no claim kind for an injury or a symptom, on purpose: a health statement beside an owner's name, email and address is special-category data NeurOne has no need to hold there (`REQ-WARR-02`). Such a report is a complaint, and this section is its route, for every channel of §3.1 and both tiers.

**The process (Q1 A).** The §3 complaint process, for T1 and T2. Support opens a complaint record and hands it to the **Quality Lead** the same business day; any report of a person being hurt is classified **Critical** until Quality says otherwise (actual or potential harm, `NP-QMS-CAPA-001` §5), which opens a [CAPA](GLOSSARY.md#capa) the same business day (§6). The Quality Lead decides reportability: Part 803 for T2 in the US (§5); in the EU/EEA, the UK and Canada, whatever §8 specifies once `OI-PMS-05` is answered; for T1 in the US, no Part 803 duty while T1 stays within FDA's general wellness policy (§2), and whatever counsel finds under the Consumer Product Safety Act §15(b) (`OI-PMS-06`). Every such report is still evaluated against the T2 criteria, for a hazard the tiers share (§2). The **Regulatory Lead** files.

**What the registry records (Q2 B).** Every warranty claim opens a complaint record, whatever it reports (§3.1), and carries its key: `warranty_claims.complaint_ref`, a random [UUID](GLOSSARY.md#uuid) the database gives every claim, never empty and never shared (`REQ-WARR-11` (a)). The complaint record of a warranty claim is keyed by that UUID; one opened from another channel gets its own. Nothing else in the registry says a claim concerns a body, and nothing may: a field set only when someone is hurt would say so beside their name (`CLAUDE.md` §5.1 rule 2). The complaint record holds what it needs itself (§3.2), so resolving a claim does not close its complaint, and a claim or registration deleted under `REQ-WARR-05` or `REQ-WARR-06` leaves its complaint record as it was.

**What keeps it out of the notes (Q3 A, B and D; a keyword filter was rejected).**

- **The instruction** below, with training and the annual review (§9).
- **A step in the support tool** (`OI-PMS-02`; not built): the claim screen asks *"Does the report mention anything that happened to someone's body?"* On yes, it opens the complaint record for the text in place of the note field and writes nothing to the registry. The tool is chosen with this step as a requirement.
- **A correction path.** A note that should have gone to the complaint record is copied there, then withdrawn from the registry with `np_warranty_note_withdraw()`, by a role that may do that and nothing else (`warranty_claim_notes_correction`, held by Quality; `REQ-WARR-11` (b)). The reason is written in the complaint record, never in the registry, where a reason beside a claim would say what the note was. A note on a claim under legal hold is not withdrawn until the hold ends (`REQ-WARR-06` (b)); the complaint record says so.
- **A sample review.** At each annual review Quality samples the registry's notes for statements about anyone's body and withdraws any it finds (§9).

**The support instruction.** In force for every support agent and complaint handler from T1's first shipment; no unit ships before the complaint store it points at exists (`OI-PMS-02`). Step 6's last two sentences tell a person what to do about their own health and are pending Clinical's wording (`OI-PMS-07`); until Clinical approves them they are not said.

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
> 2. **Write it in the claim's complaint record**, in the complaint tool. When the claim screen asks whether the report
>    mentions anything that happened to someone's body, answer yes, and it opens the complaint record for you. Write it in
>    the person's own words: what happened, when, which part of the helmet and which session type if they know, and what
>    they did about it. Ask only what you need. Do not ask for their diagnosis, their medical history, their sessions,
>    their backup or their recovery code, and do not ask them to send data from the app. If an investigation needs session
>    data, Quality asks the person for it through the consent the app provides.
> 3. **Record the helmet, not more people than needed.** Record the serial number and the warranty token, and the name and
>    contact details of the person reporting so Quality can reply. If the person hurt is someone else, do not record their
>    name unless Quality asks for it.
> 4. **Hand it to Quality the same business day,** through the complaint tool. Any report of a person being hurt is
>    classified Critical until Quality says otherwise.
> 5. **Link the claim and the complaint only by the claim's complaint reference,** which every claim carries. Do not mark
>    the claim in any other way.
> 6. **Tell the person what happens next:** that Quality will contact them, that what they told you is kept in a separate
>    safety record with restricted access and not with their warranty, and that it may be kept after their warranty ends,
>    and after they ask for their warranty data to be erased, where the law requires. [Pending Clinical, `OI-PMS-07`:] Ask
>    them not to use the helmet until Quality has been in touch, and if they need medical help, to get it; you cannot give
>    medical advice.
> 7. **If you wrote it in a note by mistake,** tell Quality the claim number the same day. Quality copies the text to the
>    complaint record and withdraws the note. Do not try to edit the note yourself.
>
> **Partners** (tiers A, B and C, and the Depot) follow steps 1 and 3: record nothing about anyone's health, and pass the
> report to NeurOne support on the same business day, separately from the helmet, **for any tier**, and never give the helmet back to the person.

---

## 4. Post-Market Data Sources and Analysis Cadence

| Source | Data | Analysis cadence | Feeds into |
|---|---|---|---|
| SHDR [fleet database](GLOSSARY.md#fleet-database) | [LED](GLOSSARY.md#led) output ratio drift, [NTC](GLOSSARY.md#ntc) thermal profiles, [EMF](GLOSSARY.md#emf) shielding attenuation, impact events, consumable session counts, [fault latch](GLOSSARY.md#fault-latch) counts | Continuous automated trending (Phase 1 population-average → Phase 2 fleet [LSTM](GLOSSARY.md#lstm) → Phase 3 Bayesian personalization, per CLAUDE.md §5.2); monthly summary report to Quality Lead | NP-RM-001 §12 probability re-estimation; CAPA trigger if trend crosses threshold |
| Complaint database | Per §3 | Monthly trend review; immediate review for any Critical-severity complaint | CAPA (NP-QMS-CAPA-001) |
| Service/repair data | Failure modes observed at Tier B/C service visits | Quarterly | [FMEA](GLOSSARY.md#fmea) updates (NP-FMEA-001); supplier corrective action if failure traces to a component |
| Literature / competitor field safety notices | Recalls, safety communications for comparable neuromodulation devices (industry-wide, not NeurOne-specific) | Quarterly scan | NP-RM-001 §12 hazard identification — evaluate applicability |
| Clinical evidence updates (post-launch [RCTs](GLOSSARY.md#rct), published literature on NeurOne's own modalities) | New efficacy/safety findings for [PBM](GLOSSARY.md#pbm), [tACS](GLOSSARY.md#tacs), [VNS](GLOSSARY.md#vns), [TMS](GLOSSARY.md#tms), [HD-tDCS](GLOSSARY.md#hd-tdcs) | Quarterly (owned by whoever holds the [SAB](GLOSSARY.md#sab) / clinical liaison role once formed) | Marketing claims gate re-evaluation; NP-RM-001 hazard re-evaluation |
| Adverse event reports (T2, post-510(k)) | Per Part 803 | Per regulatory deadline (see §5) | MDR filing; CAPA |

### 4.1 SHDR trending thresholds

Concrete alert thresholds (e.g., "X% of fleet units show EMF attenuation degradation beyond Y [dB](GLOSSARY.md#db)") are defined and maintained in the predictive-maintenance model configuration (CLAUDE.md §5.2 reminder-engine rules), not duplicated here as static numbers — this document specifies the *process* by which a threshold breach becomes a quality-system event: any Phase 1/2/3 model output flagged as "safety-critical" (per the CLAUDE.md §5.2 reminder-engine severity classes) is automatically logged as a PMS signal and routed to the Quality Lead within 1 business day, without requiring a human to have first noticed a trend manually.

---

## 5. Regulatory Reporting Decision Tree (T2, post-510(k))

Applies once T2 receives 510(k) clearance. Until then, T2 (and T1, always) complaints are handled under §3–§4 quality-system process without MDR filing obligations.

1. **Is there a death or serious injury reasonably suggested to be device-associated?**
   - Yes → File MDR within 30 days (21 CFR §803.50); assess whether remedial action is needed to prevent unreasonable risk (if yes, 5-day report per §803.53); notify CEO and Quality Lead immediately; open CAPA as Critical.
   - No → continue.
2. **Is there a malfunction that would be likely to cause or contribute to death/serious injury if it recurred?**
   - Yes → File MDR per §803.50 malfunction reporting; open CAPA.
   - No → continue.
3. **Does the event indicate a need for a Field Safety Corrective Action ([FSCA](GLOSSARY.md#fsca))** (correction or removal to reduce a health risk)?
   - Yes → FSCA process (parallel track: customer notification, corrective action plan, effectiveness check — modeled on NP-SEC-BR-001's severity/escalation structure for the notification mechanics, but this is a device-safety FSCA, not a data breach, and uses this document's CAPA linkage, not NP-SEC-BR-001's breach-notification content).
   - No → log as standard complaint/CAPA per §3–§4, no external reporting required.

This decision tree deliberately mirrors the structure already established in NP-SEC-BR-001 for privacy incidents, using the same escalation-chain discipline, so that staff who know one process can navigate the other without learning an unrelated framework — while keeping the two document scopes (privacy breach vs. device safety) legally and procedurally distinct, since they trigger different regulators ([HHS](GLOSSARY.md#hhs) OCR / state AGs vs. FDA).

---

## 6. Linkage to CAPA and Risk Management

- Every complaint classified Major or Critical (per NP-QMS-CAPA-001 severity table) automatically opens a CAPA.
- Every PMS-sourced CAPA feeds back into NP-RM-001 as a post-market risk review trigger (NP-RM-001 §12.2): a Critical CAPA triggers an unscheduled risk management file review.
- Aggregate PMS trends (not just individual events) are reviewed at the **annual PMS review** (§9) and compared against the residual risk conclusions in the Risk Management Report (NP-RM-001 §13, due Month 18) to confirm the pre-market residual risk estimate still holds in the field.

---

## 7. Handoff Between PMS and Breach Response (NP-SEC-BR-001)

If a single incident has both a privacy/security dimension and a device-safety dimension (e.g., a firmware vulnerability that could both expose UHDR and allow unauthorized stimulation parameter changes):

1. Both this plan's decision tree (§5) and NP-SEC-BR-001's severity classification run in parallel — they are not sequential gates.
2. A single incident commander is assigned (per whichever plan's escalation chain reaches the CEO/Quality Lead first — the plans share the same top-level escalation contact by design).
3. Regulatory notifications are filed under both frameworks independently where both apply (e.g., an MDR under Part 803 *and* a breach notification under state law/GDPR, if the incident qualifies under both definitions) — one does not substitute for the other.

---

## 8. Post-Market Surveillance outside the US: EU/EEA, UK and Canada (T1 and T2; required, not yet specified)

T1 and T2 both launch in the United States, the EU/EEA, the United Kingdom and Canada (the principal, 2026-12-08; `docs/reference/regulatory-strategy.md`). Until then this section covered the EU alone, as a forward reference for T2 and a possibility for T1. The architecture defined here (SHDR trending, complaint database, annual review cadence) carries over; what each market adds is set out below and is **not yet specified** in this plan, because the routes inside each market (classification, notified or approved body, representatives) are still open (`OI-REGSTRAT-01` for T2, `OI-REGSTRAT-02` for T1). The list is an engineering reading for regulatory counsel to confirm:

- **EU/EEA (EU MDR 2017/745):** a post-market surveillance system and plan per device (Art. 83–84), a report on it (Art. 85, or a [PSUR](GLOSSARY.md#psur) under Art. 86, by risk class), a [PMCF](GLOSSARY.md#pmcf) plan (Annex XIV Part B), serious-incident and field-safety-corrective-action reporting through [EUDAMED](GLOSSARY.md#eudamed) with field safety notices (Art. 87–92), and, for a manufacturer outside the EU, an EU authorised representative.
- **United Kingdom:** in Great Britain, the UK Medical Devices Regulations 2002 as amended for post-market surveillance, with vigilance reports to the [MHRA](GLOSSARY.md#mhra) through the UK Responsible Person; in Northern Ireland, the EU MDR as above.
- **Canada (Medical Devices Regulations, SOR/98-282):** mandatory problem reporting to Health Canada (ss. 59 to 61.1), distribution records (ss. 52 to 56) and recall (ss. 63 to 65).

**T1.** The EU may not wait for T2. If T1 is placed on the EU market and MDR Annex XVI covers it (§2), the EU duties above apply to T1 from its first EU sale. If T1 is outside the MDR, the GPSR's accident reporting and complaints register apply instead (§2). Which regime applies, and which of these duties reach an Annex XVI product and in what form, are counsel's (`OI-UPG-02`, `OI-REGSTRAT-02`), and it must be answered before T1 is first placed on the EU market. In Great Britain and Canada the same question is open: where T1 is a device, the duties above apply to it as to T2; where it is not, consumer product-safety law applies instead (in Great Britain general product safety law; in Canada the Canada Consumer Product Safety Act, with incident reporting within two days, s.14, and document keeping, s.13).

**T2.** The duties above apply once T2 is marketed in that market under the route `OI-REGSTRAT-01` settles.

Until each is specified, §5's decision tree is US reporting under 21 CFR Part 803 and covers neither tier outside the US: a T1 or T2 complaint from outside the US is handled in the quality system as any complaint is, with no non-US report filed by this plan. Placing T1 or T2 on the market in one of these before its duties are specified here would leave them unmet, so specifying them is a launch prerequisite for that tier in that market (`OI-PMS-05`).

---

## 9. Annual PMS Review

Once per year (and after any Critical CAPA), the Quality Lead compiles a PMS Review Report covering: complaint volume and trend by category, SHDR fleet trend summary, CAPA opened/closed in the period, any regulatory reports filed, comparison against the Risk Management Report's residual risk conclusions, and a recommendation on whether the risk management file (NP-RM-001) requires update. Filed in the [DHF](GLOSSARY.md#dhf).

The review includes a **sample of the warranty registry's claim notes** (§3.3, `OI-PRIV-86` Q3 D): Quality reads a sample for statements about anyone's body, copies any it finds to the claim's complaint record and withdraws the note (`REQ-WARR-11` (b)), and the report gives the number found. A note found is a training finding, and a rising number is a reason to revisit the support-tool step. The sample size is set by the Quality Lead with the first review and recorded in the report with its rationale.

---

## 10. Responsibilities

| Role | Responsibility |
|---|---|
| Quality Lead (open req., interim CEO per NP-QMS-001) | Owns this plan; chairs annual PMS review; decision-tree owner for MDR filing determination; receives §3.3 reports the same business day; holds the note-correction role and runs the notes sample review (§9) |
| Support | Complaint intake triage (§3.1); the §3.3 instruction for any report that a person was hurt or felt unwell |
| Service network partners | Contractual reporting obligation for safety-relevant field reports and reports of harm, T1 and T2 (the same business day, §3.3) |
| Engineering | SHDR trend model maintenance (CLAUDE.md §5.2 phases); root-cause support for CAPA |
| Regulatory Lead | MDR filing (§5); non-US post-market surveillance, vigilance, PMCF and product-safety reporting for T1 and T2 (§8), once specified (`OI-PMS-05`) |

---

## 11. Open Items

| ID | Description | Blocking | Target |
|---|---|---|---|
| OI-PMS-01 | Hire or contract Quality Lead (currently interim CEO) — same [open item](GLOSSARY.md#open-item) as NP-QMS-001/NP-RM-001 | Full PMS operation | Month 6 |
| OI-PMS-02 | Select complaint-handling database/tool (may be part of [eQMS](GLOSSARY.md#eqms) platform selection, NP-QMS-001 Month 9 item). Requirements from `OI-PRIV-86` (2026-12-09): it keys a warranty claim's complaint record by the claim's `complaint_ref`; it is a store of its own with the §3.2 access, retention and de-identification; and the support tool's claim screen carries the §3.3 step that opens the complaint record in place of the note field | §3.2 record-keeping; the §3.3 instruction, so T1 launch | Month 9 |
| OI-PMS-03 | Define concrete SHDR alert thresholds per predictive-maintenance model phase (currently governed by CLAUDE.md §5.2 reminder-engine rules at a policy level; needs numeric thresholds per fleet size phase) | §4.1 | Concurrent with Phase 1 fleet data (Year 1) |
| OI-PMS-04 | Confirm service-network contract language includes the safety-report obligation in §3.1 (the same business day as the holding rule, until counsel sets a limit with its source; the helmet is not returned to the person; the report goes through the partner app form with a phone backup, and every report gets a receipt), for T1 and T2 alike (§3.3; `OI-SVC-08`) | T1 and T2 launch | Before the first service partner contract is signed |
| OI-PMS-05 | Before T1 or T2 is first placed on the market in the EU/EEA, the UK or Canada: have counsel confirm, for T1, whether it is a device there (in the EU, whether MDR Annex XVI brings it into the MDR: `OI-UPG-02`, `NP-REG-UPG-001` §6.5; in all three: `OI-REGSTRAT-02`) and which post-market, vigilance or product-safety duties then apply, and for T2 the route (`OI-REGSTRAT-01`). Then specify that market's additions in §8 (report types, deadlines, channels, PSUR and PMCF schedule where a device) and give the Regulatory Lead the reporting route | T1 or T2 launch in that market | Before that tier is first placed on the market there |
| OI-PMS-06 | Counsel's answers for the §3.2 and §3.3 rules (`OI-PRIV-86`, 2026-12-09): per market and tier, whether a law keeps complaint records and for how long, with its source; whether GDPR Art. 17(3)(b) or (c) covers keeping a complaint record after an owner's erasure request, and the basis for holding the health data in it (GDPR Art. 9(2), the Washington [My Health My Data](GLOSSARY.md#mhmd) Act and its peers); whether the Consumer Product Safety Act §15(b) reaches T1 in the US (`OI-PRIV-86` finding F3); and, with `docs/human-input/oi-priv-85-warranty-retention-periods.md` §3a S2 (`OI-PRIV-102`), how long a complaint record that names its complainant beside the warranty token may keep tying the helmet's SHDR to that person. Until answered, no complaint record is de-identified or deleted (§3.2) | §3.2 retention and de-identification | Before T1's first shipment |
| OI-PMS-07 | Clinical's wording for §3.3 step 6: what support tells a person about using the helmet after they report being hurt, and about seeking medical help. Until approved, those sentences are not said | §3.3 step 6 in full | Before T1's first shipment |

---

## 12. Change Control

Any change to the complaint severity classification, MDR decision tree, SHDR alert-threshold policy, or the §3.3 route and its instruction is a significant change under NP-QMS-DC-001 and requires Quality Lead sign-off (or CEO, while the role is interim).

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 3 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 4 | 2026-12-06 | NeurOne Quality | **References, §2 and §3.2: the complaint-record rule is cited as 21 CFR §820.35(a) with ISO 13485:2016 §8.2.2, not §820.198, which the QMSR removed on 2026-02-02, and Part 820 is named as the QMSR rather than the QSR (`docs/human-input/oi-priv-86-injury-report-route.md` finding F1). Citations only. Not changed here, and still open under OI-PRIV-86: the §3 definition's §820.3(b) citation, §2's statement that the rule applies to T1, and §3.2's field list against §820.35(a)(4).** |
| 5 | 2026-12-08 | NeurOne Quality | **§3: the complaint definition is ISO 13485:2016 §3.4 (adds usability and services), which the QMSR applies through 21 CFR §820.3 since 2026-02-02, not the QSR's §820.3(b). §2: the §820.35(a) row applies to T2 as binding and to T1 by NeurOne's choice, since FDA's general wellness policy (January 2026) does not enforce device post-market requirements on low-risk wellness products; whether T1 is within it, and EU MDR Annex XVI, are counsel's (OI-UPG-02). §3.2: the record lists the complainant's name, address and phone number (§820.35(a)(4)), as the complainant gives them and never looked up through the warranty token, and states that the complaint record is its own store, whose access, retention and erasure are OI-PRIV-86's. No process, severity or reporting rule changes. Finding F1 of `docs/human-input/oi-priv-86-injury-report-route.md`.** |
| 6 | 2026-12-09 | NeurOne Quality | **Front matter, §2, §8, §10, §11: the EU MDR row and §8 cover T1 as well as T2. If T1 is placed on the EU market and MDR Annex XVI covers it (brain-stimulation equipment; Implementing Regulation (EU) 2022/2346 Annex VII, applicable from 22 June 2023), its post-market surveillance (Art. 83–86) and vigilance (Art. 87–92) duties start at T1's first EU sale; if not, the GPSR's accident reporting (Art. 20) and complaints register (Art. 9) apply. Both readings are counsel's to confirm (OI-UPG-02, NP-REG-UPG-001 §6.5). §8 notes that the §5 decision tree is US Part 803 reporting only. New OI-PMS-05: counsel's answer, and the EU route for T1, before T1 is first placed on the EU market. Finding F2 of `docs/human-input/oi-priv-86-injury-report-route.md`.** |
| 7 | 2026-12-09 | NeurOne Quality | **Applicable Standard, §2, §8, §10, §11: T1 and T2 launch in the EU/EEA, the UK and Canada as well as the US (the principal, 2026-12-08). §8 covered the EU alone (a forward reference for T2, and from Rev 6 a possible duty for T1 under MDR Annex XVI); it now lists, as an engineering reading for counsel to confirm, the post-market duties each of the three markets adds (EU MDR Art. 83 to 92; the UK Medical Devices Regulations 2002, with Northern Ireland under the EU MDR; the Canadian Medical Devices Regulations ss. 52 to 65), for T2 once marketed and for T1 wherever it is a device, and for T1 where it is not, consumer product-safety reporting instead (the EU GPSR 2023/988 and its UK and Canadian counterparts). Required and not yet specified. OI-PMS-05 widens from T1's EU launch to either tier's launch in any of the three markets. §5's decision tree still covers the US only. No US process, severity or reporting rule changes.** |
| 8 | 2026-12-09 | NeurOne Quality | **§3.1, §3.2, new §3.3, §9, §10, §11, §12: the principal's ruling of 2026-12-09 on OI-PRIV-86 (every recommendation of `docs/human-input/oi-priv-86-injury-report-route.md` accepted). §3.3: a report that a person was hurt or felt unwell goes to the §3 complaint process for T1 and T2; the Quality Lead receives it the same business day and classifies it Critical for any harm (NP-QMS-CAPA-001 §5), and the Regulatory Lead files. Every warranty claim opens a complaint record and carries its key (`complaint_ref`, REQ-WARR-11 (a)); nothing marks a claim as concerning a body. The support instruction is adopted, in force from T1's first shipment, with step 6's medical wording pending Clinical (OI-PMS-07); the support tool must carry a step that opens the complaint record in place of the note field; a misfiled note is withdrawn by its own role (REQ-WARR-11 (b)) and the notes are sampled at the annual review (§9). §3.2: the complaint record is accessed only by complaint handlers and Quality; kept for a law's period where one applies, an owner's erasure of the registration not reaching it; de-identified at closure where none applies; nothing de-identified or deleted until counsel names the duties (new OI-PMS-06, which also takes CPSA §15(b) for T1). §3.1, §10 and OI-PMS-04: partners route safety-relevant reports and reports of harm within 2 business days for both tiers, not T2 only. OI-PMS-02 carries the complaint store's requirements and now blocks T1 launch. §12: the §3.3 route is under change control.** |
| 9 | 2026-12-10 | NeurOne Quality | **§3.1, §3.3, §10, §11: the service-network partner report is due on the same business day the partner learns of it (the holding rule until counsel sets a limit per tier and market with its source; the figure two business days had none), and a partner never gives the helmet back to the person once a report is made (the principal, 2026-12-10, `OI-SVC-08` Q1 and Q6; `docs/human-input/oi-svc-08-partner-safety-report.md`). `OI-PMS-04` now states the same wording, the partner app form with a phone backup and a receipt for every report. The partner guidance in `docs/external-facing/` says the same.** |
| 10 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

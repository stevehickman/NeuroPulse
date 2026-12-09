# Post-Market Surveillance Plan

**Project:** NeurOne

**Document:** NP-PMS-001

**Revision:** 7

**Date:** 2026-12-09

**Status:** ACTIVE

**Effective Date:** 2026-07-27

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** 21 CFR Part 803 (Medical Device Reporting); 21 CFR Part 820 (the Quality Management System Regulation, QMSR, in effect since 2026-02-02; it replaced the QSR and incorporates ISO 13485:2016 by reference); ISO 13485:2016 §8.2 (feedback), §8.5 (improvement); ISO 14971:2019 §10 (post-market information); NP-QMS-CAPA-001 Rev 1; NP-RM-001 Rev 1 §12; NP-SEC-BR-001 Rev 1 (privacy/security incident — distinct scope, cross-referenced not duplicated); NP-DP-001 Rev 1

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

This plan defines how NeurOne systematically collects, analyzes, and acts on post-market information about device safety and performance, per ISO 13485:2016 §8.2 and, for the eventual T2 510(k) product, 21 CFR Part 803. It closes the "(NP-PMS-001, planned Year 2)" placeholder in the QMS process map (`docs/np_qms_001.md`) and the NP-RM-001 §12 post-market risk feedback loop reference.

**Scope:** All shipped NeurOne hardware (T1 and T2), firmware, and companion apps, across their service life. Distinguishes three post-market information streams that must not be conflated:

1. **Device safety/performance signals** — this document's primary subject: complaints, adverse events, SHDR fleet telemetry trends, service/repair data.
2. **Privacy/security incidents** (data breach, unauthorized access) — governed by NP-SEC-BR-001, not this document. A privacy incident that also indicates a device safety hazard (rare, but e.g. a security flaw enabling unauthorized stimulation control) triggers both plans in parallel; §7 defines the handoff.
3. **General product feedback** (feature requests, comfort preferences) — routed to product management, not a quality-system input unless it rises to the complaint definition in §3.

---

## 2. Regulatory Basis and Applicability

| Requirement | Applies to | Notes |
|---|---|---|
| ISO 13485:2016 §8.2.1 (feedback) | T1 + T2 | QMS-wide requirement regardless of regulatory tier |
| 21 CFR §820.35(a) (records of complaints), with ISO 13485:2016 §8.2.2 (complaint handling) | T2 (binding); T1 by NeurOne's choice | US QMSR complaint handling requirement. Until 2026-02-02 this was §820.198 (complaint files), which the QMSR removed. **For T2 it binds** once T2 is a marketed device. **For T1 it is not binding in the US as long as T1 stays within FDA's general wellness policy** (January 2026 version): for a product intended only for general wellness use and of low risk, CDRH does not intend to enforce the device post-market requirements, the quality management system regulation and medical device reporting included. NeurOne applies this plan's complaint process to T1 anyway (§3). Whether T1 is within that policy is counsel's question (`OI-UPG-02` Q1, RISK-03); in the EU, MDR Annex XVI may make complaint and vigilance duties binding on T1 (`NP-REG-UPG-001` §6.5). Both are set out in `docs/human-input/oi-priv-86-injury-report-route.md` §2 |
| 21 CFR Part 803 (MDR) | T2 only, post-510(k) clearance | Death/serious injury reports within 30 days (5 days if remedial action needed to prevent unreasonable risk); malfunction reports per schedule. T1 wellness-exempt devices are not subject to MDR, but any T1 complaint is still evaluated against the same severity criteria in case it reveals a hazard shared with T2 hardware (shared chassis, shared zone modules) |
| EU MDR 2017/745 Art. 83–86 (post-market surveillance) and Art. 87–92 (vigilance); UK Medical Devices Regulations 2002 (Great Britain; Northern Ireland under the EU MDR); Canadian Medical Devices Regulations ss. 52–65 (distribution records, mandatory problem reporting, recall) | **T1:** possibly from T1's EU launch, if MDR Annex XVI covers it (counsel's question, `OI-UPG-02`, `OI-REGSTRAT-02`; §8); in the UK and Canada wherever T1 is a device. **T2:** in the EU/EEA, the UK and Canada once marketed there | T1 and T2 both launch in the US, the EU/EEA, the UK and Canada (the principal, 2026-12-08; `docs/reference/regulatory-strategy.md`). **T1.** MDR Annex XVI brings some products with no medical purpose into the MDR, among them equipment for brain stimulation that applies electrical currents or magnetic or electromagnetic fields that penetrate the cranium to modify neuronal activity. Implementing Regulation (EU) 2022/2346 (Annex VII) sets their common specifications, applicable from 22 June 2023. A T1 configuration with BES/tACS or tDCS (CLAUDE.md §3) looks like that equipment, so on an engineering reading T1 would be under the MDR in the EU, and its EU post-market duties would start when T1 is first placed on the EU market, not with any T2 CE marking (`NP-REG-UPG-001` §6.5). Whether that reading holds, and how far the MDR's vigilance articles reach Annex XVI products, are counsel's to confirm. If T1 is outside the MDR, the General Product Safety Regulation (EU) 2023/988 would govern it instead, with its own accident reporting through the Safety Business Gateway (Art. 20) and complaints register (Art. 9), also to be confirmed. Either way, the EU has a post-market regime for T1. Whether T1 is a device in Great Britain or Canada is not checked (`OI-REGSTRAT-02`). **T2.** The routes are named, not planned (`OI-REGSTRAT-01`). For both tiers the specific duties, deadlines and report formats are not yet set out here (§8, `OI-PMS-05`); the PMS architecture (SHDR trending, complaint database, annual review) was built so that these can be added without a structural rework |
| electroCore gammaCore predicate vigilance obligations | T2 cervical VNS only, post-clearance | Any post-market signal materially different from the predicate's known profile is evaluated for FDA notification per NP-REG-CVNS-001 |

---

## 3. Complaint Definition and Intake

A **complaint** is any written, electronic, or oral communication alleging deficiencies related to the identity, quality, durability, reliability, usability, safety, or performance of a NeurOne device after it has left NeurOne's control, or related to a service that affects its performance. This is the ISO 13485:2016 §3.4 definition, paraphrased here (the standard's own text governs), which the QMSR applies through 21 CFR §820.3: since 2026-02-02 the clause 3 definitions of ISO 13485 apply except for the terms §820.3 defines itself, and "complaint" is not one of them. Until then the definition was the QSR's §820.3(b). It is applied uniformly to T1 and T2, for T1 by NeurOne's choice (§2).

### 3.1 Intake channels

| Channel | Owner | Routing |
|---|---|---|
| In-app support / feedback form | Support | Triaged against complaint definition; true complaints escalated within 1 business day |
| Website contact form (neurone.life support page) | Support | Same triage and 1-business-day escalation as the in-app form. Distinct channel because it doesn't require a working app install or even device ownership — reaches prospective buyers, users mid-onboarding, and anyone whose app can't reach the internet |
| Phone support line | Support | Reserved for customers with an active priority-support benefit — Home Premium (CLAUDE.md §2.1) or T2 service contract (CLAUDE.md §2.3) — not a general-public number. Same triage as other Support-owned channels; true complaints escalated within 1 business day |
| Website chatbot | Support (bot-assisted, first-line) | Captures and responds to initial contact on neurone.life; any exchange matching the complaint definition (§3 above) is escalated to a human agent under the same 1-business-day rule — the bot itself does not close out a complaint |
| Clinician/clinic reports (T2, via service network) | Service network partner tier (`docs/reference/service-network.md`) | Contractually required to route safety-relevant reports to NeurOne within 2 business days |
| Warranty/repair intake | Support/Repair | Any returned unit with a safety-relevant fault (thermal, stimulation, EMF-shielding-related) is flagged as a complaint regardless of whether the customer used the word |
| Social media / public review monitoring | Marketing (informational only) | Only escalated to complaint status if it describes a specific safety/performance deficiency traceable to a specific user — not general sentiment monitoring |
| Regulatory authority inquiry | Quality Lead | Always a complaint; highest-priority triage |

### 3.2 Complaint record (per 21 CFR §820.35(a) and ISO 13485:2016 §8.2.2)

Each complaint record captures: device identification (warranty token — never the SHDR-linked identity resolved beyond what's needed for the specific investigation, per the UHDR/SHDR consent boundary in CLAUDE.md §5–§6), date received, the complainant's name, address and phone number (§820.35(a)(4); the details the complainant gives, never looked up from the warranty registry through the token, and only the complainant's, not those of another person the complaint concerns unless the investigation needs them), nature of complaint, investigation performed (or documented rationale if no investigation), corrective action taken, and reply to complainant if applicable. The complaint record is a store of its own: it is not SHDR and not the warranty registry, and its access, retention and what an owner's erasure reaches are `OI-PRIV-86`'s decision. Complaint records do not require or store UHDR — a complaint investigation that needs session-level data must go through the same per-element clinician consent gate as any other UHDR access (CLAUDE.md §6.1); it cannot bypass consent because "it's a complaint."

---

## 4. Post-Market Data Sources and Analysis Cadence

| Source | Data | Analysis cadence | Feeds into |
|---|---|---|---|
| SHDR fleet database | LED output ratio drift, NTC thermal profiles, EMF shielding attenuation, impact events, consumable session counts, fault latch counts | Continuous automated trending (Phase 1 population-average → Phase 2 fleet LSTM → Phase 3 Bayesian personalization, per CLAUDE.md §5.2); monthly summary report to Quality Lead | NP-RM-001 §12 probability re-estimation; CAPA trigger if trend crosses threshold |
| Complaint database | Per §3 | Monthly trend review; immediate review for any Critical-severity complaint | CAPA (NP-QMS-CAPA-001) |
| Service/repair data | Failure modes observed at Tier B/C service visits | Quarterly | FMEA updates (NP-FMEA-001); supplier corrective action if failure traces to a component |
| Literature / competitor field safety notices | Recalls, safety communications for comparable neuromodulation devices (industry-wide, not NeurOne-specific) | Quarterly scan | NP-RM-001 §12 hazard identification — evaluate applicability |
| Clinical evidence updates (post-launch RCTs, published literature on NeurOne's own modalities) | New efficacy/safety findings for PBM, tACS, VNS, TMS, HD-tDCS | Quarterly (owned by whoever holds the SAB / clinical liaison role once formed) | Marketing claims gate re-evaluation; NP-RM-001 hazard re-evaluation |
| Adverse event reports (T2, post-510(k)) | Per Part 803 | Per regulatory deadline (see §5) | MDR filing; CAPA |

### 4.1 SHDR trending thresholds

Concrete alert thresholds (e.g., "X% of fleet units show EMF attenuation degradation beyond Y dB") are defined and maintained in the predictive-maintenance model configuration (CLAUDE.md §5.2 reminder-engine rules), not duplicated here as static numbers — this document specifies the *process* by which a threshold breach becomes a quality-system event: any Phase 1/2/3 model output flagged as "safety-critical" (per the CLAUDE.md §5.2 reminder-engine severity classes) is automatically logged as a PMS signal and routed to the Quality Lead within 1 business day, without requiring a human to have first noticed a trend manually.

---

## 5. Regulatory Reporting Decision Tree (T2, post-510(k))

Applies once T2 receives 510(k) clearance. Until then, T2 (and T1, always) complaints are handled under §3–§4 quality-system process without MDR filing obligations.

1. **Is there a death or serious injury reasonably suggested to be device-associated?**
   - Yes → File MDR within 30 days (21 CFR §803.50); assess whether remedial action is needed to prevent unreasonable risk (if yes, 5-day report per §803.53); notify CEO and Quality Lead immediately; open CAPA as Critical.
   - No → continue.
2. **Is there a malfunction that would be likely to cause or contribute to death/serious injury if it recurred?**
   - Yes → File MDR per §803.50 malfunction reporting; open CAPA.
   - No → continue.
3. **Does the event indicate a need for a Field Safety Corrective Action (FSCA)** (correction or removal to reduce a health risk)?
   - Yes → FSCA process (parallel track: customer notification, corrective action plan, effectiveness check — modeled on NP-SEC-BR-001's severity/escalation structure for the notification mechanics, but this is a device-safety FSCA, not a data breach, and uses this document's CAPA linkage, not NP-SEC-BR-001's breach-notification content).
   - No → log as standard complaint/CAPA per §3–§4, no external reporting required.

This decision tree deliberately mirrors the structure already established in NP-SEC-BR-001 for privacy incidents, using the same escalation-chain discipline, so that staff who know one process can navigate the other without learning an unrelated framework — while keeping the two document scopes (privacy breach vs. device safety) legally and procedurally distinct, since they trigger different regulators (HHS OCR / state AGs vs. FDA).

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

- **EU/EEA (EU MDR 2017/745):** a post-market surveillance system and plan per device (Art. 83–84), a report on it (Art. 85, or a PSUR under Art. 86, by risk class), a PMCF plan (Annex XIV Part B), serious-incident and field-safety-corrective-action reporting through EUDAMED with field safety notices (Art. 87–92), and, for a manufacturer outside the EU, an EU authorised representative.
- **United Kingdom:** in Great Britain, the UK Medical Devices Regulations 2002 as amended for post-market surveillance, with vigilance reports to the MHRA through the UK Responsible Person; in Northern Ireland, the EU MDR as above.
- **Canada (Medical Devices Regulations, SOR/98-282):** mandatory problem reporting to Health Canada (ss. 59 to 61.1), distribution records (ss. 52 to 56) and recall (ss. 63 to 65).

**T1.** The EU may not wait for T2. If T1 is placed on the EU market and MDR Annex XVI covers it (§2), the EU duties above apply to T1 from its first EU sale. If T1 is outside the MDR, the GPSR's accident reporting and complaints register apply instead (§2). Which regime applies, and which of these duties reach an Annex XVI product and in what form, are counsel's (`OI-UPG-02`, `OI-REGSTRAT-02`), and it must be answered before T1 is first placed on the EU market. In Great Britain and Canada the same question is open: where T1 is a device, the duties above apply to it as to T2; where it is not, consumer product-safety law applies instead (in Great Britain general product safety law; in Canada the Canada Consumer Product Safety Act, with incident reporting within two days, s.14, and document keeping, s.13).

**T2.** The duties above apply once T2 is marketed in that market under the route `OI-REGSTRAT-01` settles.

Until each is specified, §5's decision tree is US reporting under 21 CFR Part 803 and covers neither tier outside the US: a T1 or T2 complaint from outside the US is handled in the quality system as any complaint is, with no non-US report filed by this plan. Placing T1 or T2 on the market in one of these before its duties are specified here would leave them unmet, so specifying them is a launch prerequisite for that tier in that market (`OI-PMS-05`).

---

## 9. Annual PMS Review

Once per year (and after any Critical CAPA), the Quality Lead compiles a PMS Review Report covering: complaint volume and trend by category, SHDR fleet trend summary, CAPA opened/closed in the period, any regulatory reports filed, comparison against the Risk Management Report's residual risk conclusions, and a recommendation on whether the risk management file (NP-RM-001) requires update. Filed in the DHF.

---

## 10. Responsibilities

| Role | Responsibility |
|---|---|
| Quality Lead (open req., interim CEO per NP-QMS-001) | Owns this plan; chairs annual PMS review; decision-tree owner for MDR filing determination |
| Support | Complaint intake triage (§3.1) |
| Service network partners | Contractual reporting obligation for T2 safety-relevant field reports (2 business days) |
| Engineering | SHDR trend model maintenance (CLAUDE.md §5.2 phases); root-cause support for CAPA |
| Regulatory Lead | MDR filing (§5); non-US post-market surveillance, vigilance, PMCF and product-safety reporting for T1 and T2 (§8), once specified (`OI-PMS-05`) |

---

## 11. Open Items

| ID | Description | Blocking | Target |
|---|---|---|---|
| OI-PMS-01 | Hire or contract Quality Lead (currently interim CEO) — same open item as NP-QMS-001/NP-RM-001 | Full PMS operation | Month 6 |
| OI-PMS-02 | Select complaint-handling database/tool (may be part of eQMS platform selection, NP-QMS-001 Month 9 item) | §3.2 record-keeping at scale | Month 9 |
| OI-PMS-03 | Define concrete SHDR alert thresholds per predictive-maintenance model phase (currently governed by CLAUDE.md §5.2 reminder-engine rules at a policy level; needs numeric thresholds per fleet size phase) | §4.1 | Concurrent with Phase 1 fleet data (Year 1) |
| OI-PMS-04 | Confirm service-network contract language includes the 2-business-day safety-report obligation in §3.1 | T2 launch | Before first T2 service partner contract signed |
| OI-PMS-05 | Before T1 or T2 is first placed on the market in the EU/EEA, the UK or Canada: have counsel confirm, for T1, whether it is a device there (in the EU, whether MDR Annex XVI brings it into the MDR: `OI-UPG-02`, `NP-REG-UPG-001` §6.5; in all three: `OI-REGSTRAT-02`) and which post-market, vigilance or product-safety duties then apply, and for T2 the route (`OI-REGSTRAT-01`). Then specify that market's additions in §8 (report types, deadlines, channels, PSUR and PMCF schedule where a device) and give the Regulatory Lead the reporting route | T1 or T2 launch in that market | Before that tier is first placed on the market there |

---

## 12. Change Control

Any change to the complaint severity classification, MDR decision tree, or SHDR alert-threshold policy is a significant change under NP-QMS-DC-001 and requires Quality Lead sign-off (or CEO, while the role is interim).

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 3 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 4 | 2026-12-06 | NeurOne Quality | **References, §2 and §3.2: the complaint-record rule is cited as 21 CFR §820.35(a) with ISO 13485:2016 §8.2.2, not §820.198, which the QMSR removed on 2026-02-02, and Part 820 is named as the QMSR rather than the QSR (`docs/human-input/oi-priv-86-injury-report-route.md` finding F1). Citations only. Not changed here, and still open under OI-PRIV-86: the §3 definition's §820.3(b) citation, §2's statement that the rule applies to T1, and §3.2's field list against §820.35(a)(4).** |
| 5 | 2026-12-08 | NeurOne Quality | **§3: the complaint definition is ISO 13485:2016 §3.4 (adds usability and services), which the QMSR applies through 21 CFR §820.3 since 2026-02-02, not the QSR's §820.3(b). §2: the §820.35(a) row applies to T2 as binding and to T1 by NeurOne's choice, since FDA's general wellness policy (January 2026) does not enforce device post-market requirements on low-risk wellness products; whether T1 is within it, and EU MDR Annex XVI, are counsel's (OI-UPG-02). §3.2: the record lists the complainant's name, address and phone number (§820.35(a)(4)), as the complainant gives them and never looked up through the warranty token, and states that the complaint record is its own store, whose access, retention and erasure are OI-PRIV-86's. No process, severity or reporting rule changes. Finding F1 of `docs/human-input/oi-priv-86-injury-report-route.md`.** |
| 6 | 2026-12-09 | NeurOne Quality | **Front matter, §2, §8, §10, §11: the EU MDR row and §8 cover T1 as well as T2. If T1 is placed on the EU market and MDR Annex XVI covers it (brain-stimulation equipment; Implementing Regulation (EU) 2022/2346 Annex VII, applicable from 22 June 2023), its post-market surveillance (Art. 83–86) and vigilance (Art. 87–92) duties start at T1's first EU sale; if not, the GPSR's accident reporting (Art. 20) and complaints register (Art. 9) apply. Both readings are counsel's to confirm (OI-UPG-02, NP-REG-UPG-001 §6.5). §8 notes that the §5 decision tree is US Part 803 reporting only. New OI-PMS-05: counsel's answer, and the EU route for T1, before T1 is first placed on the EU market. Finding F2 of `docs/human-input/oi-priv-86-injury-report-route.md`.** |
| 7 | 2026-12-09 | NeurOne Quality | **Applicable Standard, §2, §8, §10, §11: T1 and T2 launch in the EU/EEA, the UK and Canada as well as the US (the principal, 2026-12-08). §8 covered the EU alone (a forward reference for T2, and from Rev 6 a possible duty for T1 under MDR Annex XVI); it now lists, as an engineering reading for counsel to confirm, the post-market duties each of the three markets adds (EU MDR Art. 83 to 92; the UK Medical Devices Regulations 2002, with Northern Ireland under the EU MDR; the Canadian Medical Devices Regulations ss. 52 to 65), for T2 once marketed and for T1 wherever it is a device, and for T1 where it is not, consumer product-safety reporting instead (the EU GPSR 2023/988 and its UK and Canadian counterparts). Required and not yet specified. OI-PMS-05 widens from T1's EU launch to either tier's launch in any of the three markets. §5's decision tree still covers the US only. No US process, severity or reporting rule changes.** |

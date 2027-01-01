# IRB Protocol for Research Consent Architecture Validation

**Project:** NeurOne

**Document:** NP-IRB-001

**Revision:** 7

**Date:** 2026-12-15

**Status:** DRAFT

**Effective Date:** N/A (effective on IRB/REB approval or exemption determination)

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Pending — requires PI co-signature and IRB/REB approval before ACTIVE status

**References:** [NP-PRIV-REM-001](np_priv_rem_001.md) Rev 1 STEP-20; [NP-FW-ANON-001](np_fw_anon_001.md) Rev 1; [NP-FW-EMMC-001](np_fw_emmc_001.docx) Rev 1 §15; [CLAUDE.md](../CLAUDE.md) §6.2 (a priori research consent), §5.3 (research data anonymization architecture); [NP-PRIV-NOTICE-001](np_priv_notice_001.md) Rev 4 §5; [NP-HFE-001](np_hfe_001.md) Rev 1 §7.2 (eject-lever accessibility study — the first study anticipated to run under this protocol's exemption/expedited pathway)

**Related Issues:** —

**Gate:** Prerequisite for NP-HFE-001 §7.2 eject-lever study and for any research study descriptor sent to a device (NP-FW-ANON-001)

**IEC 62304 Class:** N/A

**Applicable Standard:** 45 CFR Part 46 (Common Rule); 21 CFR Part 50/56 (if FDA-regulated research); Tri-Council Policy Statement (Canada, if Unity Health REB path is used)

**Next Review:** Annual re-approval per IRB/REB continuing-review requirement, or per protocol amendment

**Supersedes:** None (first issue). Referenced as an open item (NP-PRIV-REM-001 STEP-20) prior to this document.

**Revision history:** Rev 2 (2026-08-16) — §6 clarified that the four consent layers are presented on two screens (CLAUDE.md Rev 37 §6.2); no consent mechanism, scope or withdrawal right changed. Rev 1 (2026-07-27) — first issue.

---

## 1. Purpose and Scope

This document is the [IRB](GLOSSARY.md#irb)/REB protocol template and submission-readiness package for any human-subjects research [NeurOne](GLOSSARY.md#neurone) facilitates, whether (a) a formal clinical/observational study using NeurOne devices as the data-collection platform, or (b) a usability/accessibility study of NeurOne's own device (e.g., the NP-HFE-001 §7.2 eject-lever study with Parkinson's/post-stroke subjects). It formalizes the procedure described in `docs/np_priv_rem_001.md` STEP-20.

**This is a template plus a decision procedure, not a per-study protocol.** Each actual study gets its own signed protocol instance derived from this template, its own IRB/REB submission, and — where research anonymization firmware is involved — its own Expert Determination certification (NP-ANON-CERT-[study_id], per §13.4 STEP-32/STEP-31 in NP-PRIV-REM-001). This document is what makes those per-study submissions fast to produce, by fixing the boilerplate (anonymization architecture, consent mechanism, data security) once.

---

## 2. Two Distinct Study Types Under This Protocol

| Type | Example | Regulatory posture | Data source |
|---|---|---|---|
| **A — Usability/accessibility study of the device itself** | NP-HFE-001 §7.2 eject-lever study (n=5, Parkinson's/post-stroke) | May qualify for exempt or expedited IRB review as minimal-risk usability observation of a commercial product, but eligibility is determined per-study by IRB/REB counsel, not assumed here, because the subject population is selected by diagnosis (Parkinson's, post-stroke), which some IRBs treat as inherently non-exempt regardless of task risk | Observational (force, time, verbal feedback) — no NeurOne device [UHDR](GLOSSARY.md#uhdr)/session data collected as research data |
| **B — Clinical/observational research using NeurOne as a data platform** | e.g., a [PBM](GLOSSARY.md#pbm)/EEG/HRV combination-therapy study per `docs/np_clin_001.md` (`NP-CLIN-001`) | Full IRB/REB review; may also qualify for 45 [CFR](GLOSSARY.md#cfr) §46.104(d)(4) exemption if data is [de-identified](GLOSSARY.md#de-identification) at the point of collection (see §5) | On-device anonymized UHDR extracts per NP-FW-ANON-001 |

Both types share the recruitment, consent-withdrawal, and data-security sections below; Type A does not need §5 (anonymization architecture) if no device UHDR is collected as research data, but must still address consent and withdrawal for the observational data actually collected (video/audio recording of the task, if used).

---

## 3. Primary Pathway: University Collaborator IRB/REB

**Preferred over a central commercial IRB** because it avoids the "principal investigator affiliation" requirement at university IRBs and is materially cheaper.

### 3.1 Candidate PI and institution

- **Candidate:** Neda Rashidi-Ranjbar, Unity Health Toronto (contact: neda.rashidi-ranjbar@unityhealth.to)
- **Rationale:** Existing funded research program (2025 [MCI](GLOSSARY.md#mci) PBM [RCT](GLOSSARY.md#rct)); an established [REB](GLOSSARY.md#reb) relationship at Unity Health Toronto avoids standing up a new IRB relationship from zero.
- **Outreach status:** Not yet initiated as of this document's issue date (§9 [open items](GLOSSARY.md#open-item)).
- **REB, not IRB:** Unity Health Toronto's Research Ethics Board (REB) is the Canadian-institution equivalent; this protocol's content is designed to satisfy both REB and US IRB review with the same document, since the underlying human-subjects protections (informed consent, minimal risk, data security) are materially the same.

### 3.2 Outreach sequence

1. Initial email to Rashidi-Ranjbar: brief NeurOne description, reference to her 2025 MCI PBM RCT, proposed pilot using NeurOne as the study platform, offer of device loan + data access + co-authorship. Attach the 2-page executive summary of `docs/np_clin_001.md`.
2. If interested: confirm whether she can serve as PI or co-PI on a NeurOne-facilitated protocol, and discuss the Unity Health REB submission process.
3. If she agrees to PI: proceed to §4 (protocol content) using the REB's submission format, with NP-FW-ANON-001 attached as the primary technical appendix describing the anonymization architecture.
4. File for a US exemption determination under **45 CFR §46.104(d)(4)** (secondary research with de-identified data) in parallel with REB review, using the same protocol document — applicable to Type B studies where on-device anonymization means no identifiable data leaves the device (see §5).

---

## 4. Fallback Pathway: Sponsor-Investigator with Commercial IRB

If the university-collaborator path is unavailable (Rashidi-Ranjbar unavailable and no alternative university PI identified):

1. **Alternative academic contact:** Mayank Jog, UCLA (mjog@mednet.ucla.edu) — [NIH](GLOSSARY.md#nih) K99/R00 grant aligned to [HD-tDCS](GLOSSARY.md#hd-tdcs) protocols.
2. **Commercial IRB fallback:** WCG IRB (wcgirb.com) or Advarra IRB (advarra.com), single-site sponsor-investigator study with CEO as PI. Estimated cost $3,000–8,000 for initial review.
3. **Prerequisite for CEO-as-PI:** Current human-subjects research training — CITI Program certification (citiprogram.org, ~4 hours, free).
4. **Federalwide Assurance (FWA):** Required if NeurOne is sponsor-investigator (not routing through a university's existing FWA). Filed with [OHRP](GLOSSARY.md#ohrp) at ohrp.cit.nih.gov/efile. Free; 2–4 week processing; annual renewal required.

---

## 5. Anonymization Architecture (Type B studies — reference, not restated)

Full technical detail lives in NP-FW-ANON-001 and CLAUDE.md §5.3; this section states only what an IRB/REB reviewer needs to evaluate exemption eligibility:

- All anonymization occurs **on-device**, in the person's own app (NP-FW-ANON-001 §1; the user, 2026-12-11), before any data leaves the device. NeurOne infrastructure never holds the biometric-derived UHDR decryption key and cannot access raw UHDR at any point, including for research.
- Each study receives a signed [study descriptor](GLOSSARY.md#study-descriptor) (approved element list, k≥10, l≥3 l-diversity, ε≤1.0 differential privacy per NP-FW-ANON-001) before any device processes it.
- Extracts are transmitted keyed to study ID only — no device identifier, no linkage table (CLAUDE.md §5.3 step 4; `OI-PRIV-67`). **Exception, under review (`OI-PRIV-70`):** a study that declares tracking over time in its signed descriptor sends an identifier unique to the person and the study, so that study's extracts are coded and not de-identified. The exemption argument below does not yet cover such a study; the IRB adviser is asked (`docs/human-input/oi-priv-70-tracking-declaration.md`).
- This architecture is the basis for the 45 CFR §46.104(d)(4) exemption application in Type B studies: the data is de-identified *before* the researcher (or NeurOne) ever receives it, not de-identified afterward by a party who once held identifiable data.

---

## 6. Consent Mechanism

- **Type B (device data):** The a priori research consent flow (CLAUDE.md §6.2, four layers L1–L4) is the standing consent mechanism for any NeurOne user whose anonymized data may be included in an IRB-approved study. This protocol does not create a separate consent flow — it is the IRB-facing description of the consent flow that already exists in the app, per NP-PRIV-NOTICE-001 §5.
  - **Layers are not screens.** The four layers are the units of consent and of withdrawal, and every citation in this protocol (including the L3 references below) resolves to a layer, not to a position in the flow. Since CLAUDE.md Rev 37 the four layers are *presented* on **two** screens — S1 carries L4 and L1, S2 carries L2 and L3 — with the reciprocity question shown first. **No consent axis was merged.** In particular L2 (which research areas — scope) and L3 (pre-approval versus per-study consent — posture) remain two independent controls on S2, and selecting all nine L2 categories does not set L3. A subject who wants breadth of interest while retaining a per-study decision can express exactly that, which is the property this protocol relies on when it describes Type B consent as a standing mechanism that still admits per-study refusal.
- **Type A (in-person usability study, e.g. NP-HFE-001 §7.2):** A separate written informed-consent form is required — the app's a priori consent layers do not cover in-person observational studies with video/audio recording. This form is drafted at protocol-instance time using standard REB/IRB informed-consent templates and is not pre-specified here.
- **Both types:** Subjects may withdraw at any time without penalty; withdrawal from a Type A study stops further observation/use of that subject's data prospectively (standard human-subjects consent withdrawal — no special anonymization consideration since Type A doesn't use the anonymization pipeline). Withdrawal from Type B (device-data) research consent follows the forward-effectiveness rule in CLAUDE.md §5.3: withdrawal permanently blocks future study descriptors from being processed, for any data period including sessions predating withdrawal; already-published extracts cannot be individually removed (irreversibility notice given at consent time, CLAUDE.md §6.2 L3).

---

## 7. Data Security

- **Type B:** Anonymisation runs in the person's app, in memory, with the person present (NP-FW-ANON-001 §2): nothing decrypted is written to storage, every buffer that held UHDR is zeroed when the run ends, and a run emits a whole extract or nothing. The extract is encrypted to the study's own key, so NeurOne cannot read it, and is sent through an [Oblivious HTTP](GLOSSARY.md#ohttp) relay, so NeurOne does not see the sender's network address (`docs/reference/data-architecture-detail.md` §5.3 step 3). NeurOne research infrastructure stores extracts keyed to study ID only. *Until 2026-12-11 this item described the hub's Scratch workspace (NP-FW-EMMC-001 §15, NP-FW-EMMC-002 §D) and a TLS-encrypted transmission; the engine no longer runs on the hub.*
- **Type A:** Any video/audio recording or force-gauge data from the eject-lever study is stored per the study site's own IRB-approved data security plan (not a NeurOne UHDR/SHDR data flow at all — it's traditional human-subjects research data, held by the study site or a CEO-as-PI sponsor-investigator record, per the standard investigator data-security obligations under [45 CFR Part 46](GLOSSARY.md#45-cfr-46)).

---

## 8. Risks and Benefits (template — completed per study instance)

| Category | Type A (usability) | Type B (clinical/observational) |
|---|---|---|
| Physical risk | Minimal — task is normal device use (module extraction), no stimulation applied during the observed task | Depends on modality under study; existing NeurOne hardware safety interlocks (CLAUDE.md §4.2) apply regardless of research context — a study does not disable any safety interlock |
| Privacy risk | Minimal — video/audio per site's standard consent; no NeurOne UHDR involved | Mitigated by on-device anonymization (§5); residual risk is the general re-identification risk of any k-anonymized dataset, disclosed to subjects per the standard irreversibility notice (CLAUDE.md §6.2 L3) |
| Benefit to subject | Direct: informs whether NeurOne's accessibility design actually works for their population | Indirect: contributes to evidence base; direct benefit only if study includes therapeutic protocol arms, assessed per study |
| Benefit to society | Informs [FDA HFE Guidance](GLOSSARY.md#fda-hfe-guidance) compliance for a device intended to serve this population | Clinical evidence contribution, addresses CLAUDE.md "zero published clinical trials" gap (`docs/status/pending-decisions.md` §13.1) |

---

## 9. Open Items

| ID | Description | Blocking | Target |
|---|---|---|---|
| OI-IRB-01 | Initiate outreach to Rashidi-Ranjbar (§3.2 step 1) | All downstream steps | Month 9 |
| OI-IRB-02 | CEO CITI human-subjects training certification (needed regardless of which pathway is used, since CEO may serve as co-PI or sponsor-investigator) | §4.3 fallback readiness | Month 9 |
| OI-IRB-03 | File OHRP FWA if sponsor-investigator path is used | §4.4 | Concurrent with fallback-path activation |
| OI-IRB-04 | Draft Type A informed-consent form for the eject-lever study once a study site/PI is confirmed | NP-HFE-001 §7.2 start | Concurrent with §3.2/§4 resolution |
| OI-IRB-05 | Confirm with IRB/REB counsel whether the eject-lever study qualifies for exempt/expedited review given diagnosis-based subject selection (§2 Type A caveat) | NP-HFE-001 §7.2 start | Concurrent with protocol submission |
| OI-IRB-06 | First Type B study descriptor requires its own NP-ANON-CERT-[study_id] Expert Determination certification (NP-PRIV-REM-001 STEP-31/STEP-32) — separate from this protocol's IRB approval | Any Type B study deployment | Per-study, before descriptor signing |

---

## 10. Change Control

Each per-study protocol instance derived from this template is version-controlled separately (e.g., as an IRB/REB submission artifact, not necessarily in this repository). This template document is updated when the underlying consent mechanism, anonymization architecture, or pathway selection changes — each such change is a significant change under NP-QMS-DC-001.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 3 | 2026-11-21 | NeurOne Software Engineering | **§5 and the Type B row: NeurOne research infrastructure stores extracts keyed to study ID only, with no device identifier (OI-PRIV-67); a study that declares tracking sends an identifier unique to the person and the study, so its extracts are coded and the exemption argument does not yet cover it, under review by the IRB adviser (OI-PRIV-70).** |
| 4 | 2026-11-25 | Steve Hickman (CEO, interim Quality authority) | **§3 table and §5 step 1: NP-CLIN-001 cited at docs/np_clin_001.md, its Markdown issue, in place of the Word file now in docs/superseded/.** |
| 5 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 6 | 2026-12-12 | NeurOne Software Engineering | **§5 and §7 (Type B): anonymisation runs in the person's app, in memory, with the person present; the extract is encrypted to the study's key and sent through the Oblivious HTTP relay. §7 described the hub's Scratch workspace and a TLS transmission until now (the user, 2026-12-11; `NP-FW-ANON-001` §1, §2).** |
| 7 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

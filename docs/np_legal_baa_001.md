# Business Associate Agreement Template

**Project:** NeurOne

**Document:** NP-LEGAL-BAA-001

**Revision:** 4

**Date:** 2026-12-15

**Status:** DRAFT

**Effective Date:** 2026-06-03

**Author:** Quality Lead (interim: Steve Hickman, CEO)

**Approved By:** Steve Hickman, CEO

**References:** [NP-PRIV-REM-001](np_priv_rem_001.md) STEP-13; 45 CFR §164.504(e); 45 CFR §§164.308(b), 164.502(e); [NP-PRIV-001](np_priv_001.pdf) Rev 1 HIGH-05, MEDIUM-07

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** —

**Applicable Standard:** HIPAA 45 CFR §164.504(e)

**Next Review:** Before first BAA execution (requires legal counsel review)

**Jurisdiction Scope:** US federal (HIPAA); Illinois (BIPA)

---

## Instructions for Use

> **Do not execute this template for the [T2](GLOSSARY.md#t2) [API](GLOSSARY.md#api) until `OI-PRIV-99` is answered (2026-12-08, `OI-PRIV-96`).** Under
> NP-API-001 §3 the T2 cloud holds health data only as ciphertext, sealed by the patient's app to the clinician, and
> [NeurOne](GLOSSARY.md#neurone) holds no key. This template casts NeurOne as the covered entity that holds [PHI](GLOSSARY.md#phi) and discloses it to the
> counterparty. [HHS](GLOSSARY.md#hhs) guidance treats a cloud provider that keeps only encrypted [ePHI](GLOSSARY.md#ephi) without the key as a business
> associate of the party it serves. On that reading the roles here would be reversed: the clinic the covered entity,
> NeurOne its business associate. Which is right, and what a business associate with no key can undertake (§3.5 to §3.7
> assume NeurOne can produce, amend and account for PHI it cannot read), is asked of counsel in
> `docs/human-input/oi-priv-99-baa-role-ciphertext-cloud.md`. Nothing in this template has been changed pending that answer.

This document is a master template. Before executing with any counterparty:

1. **Legal counsel review required.** Outside counsel with [HIPAA](GLOSSARY.md#hipaa) [BAA](GLOSSARY.md#baa) experience must review the complete agreement before execution. This template uses HHS model BAA language (HHS guidance, June 2013) as a base with NeurOne-specific additions. Jurisdiction-specific requirements may apply.

2. **Complete all bracketed fields** `[like this]` for the specific counterparty.

3. **Identify the tier.** The "Permitted Uses and Disclosures" section (§4) must be scoped to the specific clinical access tier purchased by the counterparty. Delete inapplicable tier rows from §4.2.

4. **Store executed copies** in the NeurOne document management system with the counterparty name, execution date, and renewal date indexed.

5. **Annual review.** Review each BAA annually and confirm it covers the current scope of the relationship.

---

# BUSINESS ASSOCIATE AGREEMENT

**This Business Associate Agreement ("Agreement")** is entered into as of **[DATE]** ("Effective Date") by and between:

**NeurOne Inc.**, a [Delaware/other] corporation with its principal place of business at [ADDRESS] ("Covered Entity" or "NeurOne"); and

**[COUNTERPARTY LEGAL NAME]**, a [entity type] with its principal place of business at [ADDRESS] ("Business Associate").

---

## §1. Background

NeurOne offers a neuromodulation device platform and clinical data access services (the "Services"). Business Associate provides [describe services — e.g., "[electronic health record](GLOSSARY.md#ehr) hosting services / clinical practice management services"] to NeurOne and, in the course of providing those services, may create, receive, maintain, or transmit Protected Health Information ("PHI") on behalf of NeurOne.

This Agreement governs the use and disclosure of PHI by Business Associate in connection with the Services and is required by the Health Insurance Portability and Accountability Act of 1996 ("HIPAA"), as amended by the Health Information Technology for Economic and Clinical Health ("[HITECH](GLOSSARY.md#hitech)") Act of 2009, and implementing regulations at 45 [CFR](GLOSSARY.md#cfr) Parts 160 and 164.

---

## §2. Definitions

Terms used but not otherwise defined in this Agreement shall have the meanings ascribed to them in 45 CFR Parts 160 and 164. The following definitions apply:

**"Agreement"** means this Business Associate Agreement together with any Exhibit attached hereto.

**"Breach"** has the meaning given in 45 CFR §164.402.

**"Business Associate"** has the meaning given in 45 CFR §160.103 and refers to [COUNTERPARTY LEGAL NAME] as described in §1.

**"Covered Entity"** refers to NeurOne Inc. in its capacity as a HIPAA-covered entity for T2 NeurOne Pro clinical services.

**"Designated Record Set"** has the meaning given in 45 CFR §164.501.

**"Electronic Protected Health Information" ("EPHI")** has the meaning given in 45 CFR §160.103.

**"Patient Consent Record"** means any NeurOne-sourced record — including [EEG](GLOSSARY.md#eeg) data, [HRV](GLOSSARY.md#hrv) data, session logs, and protocol parameters — associated with a patient who has granted the Business Associate access through the NeurOne clinical consent engine.

**"Protected Health Information" ("PHI")** has the meaning given in 45 CFR §160.103, limited to the PHI created, received, maintained, or transmitted by Business Associate in connection with the Services.

**"Required By Law"** has the meaning given in 45 CFR §164.103.

**"Secretary"** means the Secretary of the U.S. Department of Health and Human Services or his/her designee.

---

## §3. Obligations of Business Associate

### 3.1 Use and Disclosure Limitations

Business Associate shall not use or disclose PHI other than as permitted or required by this Agreement, Required By Law, or as otherwise permitted in writing by NeurOne.

### 3.2 Safeguards

Business Associate shall use appropriate administrative, physical, and technical safeguards, and shall comply with Subpart C of [45 CFR Part 164](GLOSSARY.md#45-cfr-part-164) with respect to EPHI, to prevent use or disclosure of PHI other than as provided by this Agreement.

### 3.3 Reporting Obligations

Business Associate shall report to NeurOne:

(a) **Security incident:** Any security incident of which it becomes aware, without unreasonable delay. Report method: email to [privacy@neurone.life], subject line "NeurOne BAA Security Incident — [DATE]."

(b) **Breach of Unsecured PHI:** Any breach of unsecured PHI of which it becomes aware within **five (5) business days** of discovery. Report must include the elements specified at 45 CFR §164.410(c). NeurOne requires this timeline to meet its own regulatory notification obligations (HIPAA 60-day individual notification, [GDPR](GLOSSARY.md#gdpr) 72-hour [supervisory authority](GLOSSARY.md#supervisory-authority) notification).

(c) **Unsuccessful security incidents:** Patterns or practices of unsuccessful security incidents, reported in quarterly security review meetings.

### 3.4 Subcontractors

Business Associate shall ensure that any subcontractor or agent to whom Business Associate provides PHI agrees to the same restrictions, conditions, and requirements that apply to Business Associate under this Agreement. Business Associate shall notify NeurOne of any subcontractors who receive PHI within thirty (30) days of engaging such subcontractor.

### 3.5 Access to PHI

Business Associate shall provide access to PHI in a Designated Record Set to NeurOne within fifteen (15) days of a written request, to allow NeurOne to comply with its obligations under 45 CFR §164.524.

### 3.6 Amendment of PHI

Business Associate shall make PHI available for amendment within fifteen (15) days of a written request, and shall incorporate any such amendment, to allow NeurOne to comply with 45 CFR §164.526.

### 3.7 Accounting of Disclosures

Business Associate shall make available to NeurOne, within fifteen (15) days of a written request, information required to provide an accounting of disclosures in accordance with 45 CFR §164.528.

### 3.8 Government Access

Business Associate shall make its internal practices, books, and records relating to the use and disclosure of PHI available to the Secretary for purposes of determining NeurOne's compliance with HIPAA, as required by 45 CFR §164.504(e)(2)(ii)(I).

### 3.9 Minimum Necessary

Business Associate shall limit its access to PHI to the minimum necessary to accomplish the purposes of the Services, consistent with the Minimum Necessary Rule at 45 CFR §164.502(b).

---

## §4. Permitted Uses and Disclosures by Business Associate

### 4.1 General

Except as otherwise limited in this Agreement, Business Associate may:

(a) Use or disclose PHI to perform the Services, provided that such use or disclosure would not violate Subpart E of 45 CFR Part 164 if done by NeurOne.

(b) Use PHI for the proper management and administration of Business Associate's operations, provided the use is necessary for those purposes and the information is not further disclosed except as permitted by this Agreement.

(c) Use PHI to provide data aggregation services to NeurOne relating to the health care operations of NeurOne.

### 4.2 NeurOne Clinical Access Tier

Business Associate is authorised to access Patient Consent Records under the following tier only. Access to data elements not listed for the applicable tier is prohibited.

**[Select the applicable tier and delete the others]**

| Tier | Monthly fee | Permitted data elements |
|---|---|---|
| **Monitor** | $49/patient/month | Session timestamps (rounded to day), session duration, protocol parameters used (category name only) |
| **Assess** | $149/patient/month | All Monitor + EEG band power ratios (weekly averages), [neurofeedback](GLOSSARY.md#neurofeedback) performance scores, session dose (J/cm², weekly aggregate) |
| **Full Clinical** | $299/patient/month | All Assess + HRV [RMSSD](GLOSSARY.md#rmssd) (weekly aggregate), coherence score trend, closed-loop adaptation event count per session |

**Not permitted under any tier:** Raw EEG waveforms, raw HRV time series, [PPG](GLOSSARY.md#ppg) optical signal, session-level timestamps with precision finer than one day, patient name, date of birth, address, contact information.

---

## §5. NeurOne-Specific Additional Provisions

### 5.1 Patient Consent Revocation — Deletion Cascade

**This provision is a material term of this Agreement and its omission would render the Agreement unacceptable to NeurOne.**

Upon receipt of written notification from NeurOne that a patient has withdrawn their consent for Business Associate's access to their Patient Consent Records:

(a) Business Associate shall **immediately** cease accessing the patient's NeurOne data through the NeurOne clinical platform. NeurOne will technically enforce this by revoking the access token within seconds of consent withdrawal.

(b) Business Associate shall **within thirty (30) days** of NeurOne's notification: (i) delete all copies of NeurOne-sourced Patient Consent Records for that patient from its electronic health record, any downstream systems, and all derivative records; and (ii) provide written confirmation of deletion to NeurOne at [privacy@neurone.life].

(c) This deletion obligation extends to backup copies on a schedule consistent with the Business Associate's ordinary backup deletion cycle, not to exceed ninety (90) days from notification.

(d) Nothing in this section requires Business Associate to delete documentation of the existence of the treatment relationship, which the Business Associate may be required to retain under applicable law. This section requires deletion of NeurOne-sourced clinical data specifically.

### 5.2 No Onward Sharing

Business Associate shall not share, sell, license, or otherwise disclose NeurOne-sourced PHI to any third party without NeurOne's prior written consent. This prohibition includes disclosure to the Business Associate's own parent, subsidiary, or affiliate entities not party to this Agreement. This provision is in addition to the Subcontractor requirements at §3.4.

### 5.3 NeurOne Data Classification

Business Associate acknowledges that PHI received from NeurOne may include data derived from brain-wave (EEG) recordings, physiological signals (HRV, PPG), and neuromodulation session parameters. Business Associate acknowledges that this data constitutes sensitive health information and agrees to apply additional physical and access controls appropriate to this sensitivity, including:

(a) Role-based access controls limiting PHI access to clinicians directly treating the relevant patient;  
(b) Audit logging of all accesses to NeurOne-sourced PHI with retention of logs for six (6) years;  
(c) No use of NeurOne-sourced PHI for any marketing, advertising, user profiling, or secondary analysis not directly related to treatment of the specific patient.

### 5.4 EEG Biometric Data (BIPA — Illinois Users)

If any patient whose PHI is provided to Business Associate is located in Illinois, Business Associate acknowledges that EEG data may constitute biometric information under the Illinois [Biometric Information Privacy Act](GLOSSARY.md#bipa) (BIPA, 740 [ILCS](GLOSSARY.md#ilcs) 14). Business Associate represents and warrants that it will:

(a) Not sell, lease, trade, or otherwise profit from EEG data;  
(b) Not disclose EEG data to any third party without the relevant patient's written consent, unless required by law;  
(c) Destroy or permanently de-identify EEG data when the initial treatment purpose is satisfied or within three (3) years of the patient's last treatment interaction, whichever comes first.

---

## §6. Obligations of NeurOne (Covered Entity)

NeurOne shall:

(a) Notify Business Associate of any limitation in its Notice of Privacy Practices that may affect Business Associate's use or disclosure of PHI.

(b) Notify Business Associate of any changes in, or revocation of, permission by an individual to use or disclose PHI, if such changes affect Business Associate's permitted or required uses and disclosures, including patient consent revocations (§5.1).

(c) Notify Business Associate of any restriction to the use or disclosure of PHI that NeurOne has agreed to or is required to abide by.

(d) Not request Business Associate to use or disclose PHI in any manner that would not be permissible under Subpart E of 45 CFR Part 164 if done by NeurOne.

---

## §7. Term and Termination

### 7.1 Term

This Agreement shall be effective as of the Effective Date and shall remain in effect until the earlier of: (i) termination of the underlying services agreement between the parties; or (ii) written termination notice by either party with sixty (60) days' advance notice.

### 7.2 Termination for Cause

NeurOne may terminate this Agreement immediately upon written notice if it determines that Business Associate has violated a material term of this Agreement and Business Associate has failed to cure such violation within fifteen (15) days of written notice. Material violations include: breach of §5.1 (deletion cascade), breach of §5.2 (no onward sharing), failure to report a Breach within five (5) business days.

### 7.3 Effect of Termination

Upon termination of this Agreement for any reason, Business Associate shall:

(a) Retain no copies of PHI if it is feasible to return or destroy all PHI received from, or created or received by Business Associate on behalf of, NeurOne;

(b) If return or destruction is not feasible, extend the protections of this Agreement to the PHI and limit further uses and disclosures to those purposes that make the return or destruction infeasible, for so long as Business Associate maintains such PHI; and

(c) Within thirty (30) days of termination, certify in writing to NeurOne that all PHI has been returned, destroyed, or that return/destruction is not feasible with explanation.

---

## §8. General Provisions

### 8.1 Amendment

The parties agree to take such action as is necessary to amend this Agreement to comply with the requirements of HIPAA, HITECH, and any other applicable law or regulation that may be enacted, effective, or amended from time to time.

### 8.2 Survival

The obligations of Business Associate under §§5.1, 5.2, 7.3, and §3.2 shall survive termination or expiration of this Agreement.

### 8.3 No Third-Party Beneficiaries

Nothing in this Agreement shall confer any rights or remedies upon any person or entity other than the parties hereto.

### 8.4 Interpretation

Any ambiguity in this Agreement shall be resolved in favour of a meaning that permits NeurOne to comply with HIPAA.

### 8.5 Governing Law

This Agreement shall be governed by the laws of the State of [Delaware/other] without regard to its conflict of laws provisions.

---

## §9. Signatures

This Agreement is entered into as of the Effective Date written above.

**NeurOne Inc.**

Signature: ___________________________  
Name: Steve Hickman  
Title: Chief Executive Officer  
Date: ___________________________  

**[COUNTERPARTY LEGAL NAME]**

Signature: ___________________________  
Name: ___________________________  
Title: ___________________________  
Date: ___________________________  

---

## Exhibit A — Scope of Services

*[To be completed for each counterparty — describe the specific services provided by Business Associate and the categories of PHI involved.]*

**Services provided by Business Associate:**
[e.g., "Electronic health record hosting, patient data integration, and clinical dashboard services for NeurOne T2 NeurOne Pro clinical customers."]

**Categories of PHI involved:**
[e.g., "EEG band power ratios, HRV aggregates, session timestamps, protocol parameters, as specified in §4.2 for the [Monitor/Assess/Full Clinical] tier."]

**Purpose of Business Associate's use/disclosure:**
[e.g., "To provide the Business Associate's EHR platform with NeurOne clinical data for integration into the treating clinician's patient record."]

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 2 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 3 | 2026-12-08 | NeurOne Software Engineering | **Instructions for Use: a note that the template is not to be executed for the T2 API until `OI-PRIV-99` is answered. Under NP-API-001 §3 NeurOne holds T2 health data only as ciphertext with no key, and HHS's cloud guidance would make NeurOne the clinic's business associate, reversing the template's roles. The question is put to counsel in `docs/human-input/oi-priv-99-baa-role-ciphertext-cloud.md`. No clause is changed.** |
| 4 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

# FHIR R4 ImplementationGuide: NeurOne T2 Clinical Profile

**Project:** NeurOne

**Document:** NP-INT-FHIR-001

**Revision:** 4

**Date:** 2026-12-15

**Status:** ACTIVE

**Effective Date:** 2026-06-03

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [NP-PRIV-REM-001](np_priv_rem_001.md) STEP-14; [NP-PRIV-001](np_priv_001.pdf) Rev 1 MEDIUM-01; HL7 FHIR R4 (4.0.1); 45 CFR §164.502(b) (HIPAA Minimum Necessary); [NP-FW-ANON-001](np_fw_anon_001.md) Rev 1

**Related Issues:** —

**Gate:** NP-COORD-001 G3-09

**IEC 62304 Class:** —

**Supersedes:** —

**Parent Document:** NP-PRIV-REM-001  

---

## 1. Purpose and Scope

This document defines the [NeurOne](GLOSSARY.md#neurone) [FHIR](GLOSSARY.md#fhir) R4 ImplementationGuide (IG) — the machine-validatable specification governing all FHIR resources created, transmitted, or stored by the NeurOne [T2](GLOSSARY.md#t2) clinical platform. All T2 [EHR](GLOSSARY.md#ehr) integration code must conform to this IG before any data is transmitted to a Business Associate.

**Design principle:** NeurOne FHIR resources use the **minimum necessary** patient demographic data consistent with [HIPAA](GLOSSARY.md#hipaa) §164.502(b). Patient resources contain only an opaque clinic-assigned identifier — no name, date of birth, address, or contact information. All clinical observations use FHIR-standard [LOINC](GLOSSARY.md#loinc) coding where codes exist; NeurOne-defined codes are used for device-specific observations without established LOINC equivalents.

**Scope:** T2 NeurOne Pro clinical operations only. [T1](GLOSSARY.md#t1) NeurOne Home wellness operations do not use FHIR.

---

## 2. IG Metadata

| Field | Value |
|---|---|
| Canonical [URL](GLOSSARY.md#url) | `https://fhir.neurone.life/ig/NeurOne-T2-Clinical` |
| FHIR version | 4.0.1 |
| IG version | 1.0.0 |
| Status | Active |
| Jurisdiction | US (urn:iso:std:iso:3166#US) |
| Copyright | NeurOne Inc. — All rights reserved |
| Publisher | NeurOne Inc. |
| Contact | fhir@neurone.life |

---

## 3. Permitted Resource Types

Only the following FHIR resource types may appear in NeurOne T2 clinical data exchanges. Any FHIR resource not listed below must not be created, transmitted, or stored by NeurOne systems.

| Resource type | Profile URL | Purpose | Status |
|---|---|---|---|
| `Patient` | `https://fhir.neurone.life/StructureDefinition/NP-Patient` | Patient identity (opaque identifier only) | Required |
| `Observation` | `https://fhir.neurone.life/StructureDefinition/NP-Observation` | Clinical measurements ([EEG](GLOSSARY.md#eeg), [HRV](GLOSSARY.md#hrv), dose) | Required |
| `DiagnosticReport` | `https://fhir.neurone.life/StructureDefinition/NP-DiagnosticReport` | Session summary report | Required |
| `Procedure` | `https://fhir.neurone.life/StructureDefinition/NP-Procedure` | Neuromodulation session record | Conditional (Full Clinical tier only) |

**Explicitly prohibited resource types:** `RelatedPerson`, `Coverage`, `Claim`, `ClaimResponse`, `ExplanationOfBenefit`, `MedicationRequest`, `AllergyIntolerance`, `Condition` (NeurOne is not a diagnostic system), `CarePlan`, `ImagingStudy`.

---

## 4. Patient Profile (NP-Patient)

### 4.1 Profile constraints

| Element | Cardinality | Constraint | Rationale |
|---|---|---|---|
| `Patient.id` | 1..1 | System-generated FHIR logical ID | Required by FHIR |
| `Patient.identifier` | 1..1 | Clinic-assigned MRN (opaque) — see §4.2 | Minimum necessary identifier |
| `Patient.identifier.system` | 1..1 | Clinic's own identifier system [URI](GLOSSARY.md#uri) | e.g. `https://clinic.example.com/patients` |
| `Patient.identifier.value` | 1..1 | Opaque MRN assigned by the clinic | Must not be NeurOne account ID, email, or [UHDR](GLOSSARY.md#uhdr) token |
| `Patient.name` | 0..0 | **PROHIBITED** | Privacy — minimum necessary |
| `Patient.telecom` | 0..0 | **PROHIBITED** | Privacy — minimum necessary |
| `Patient.birthDate` | 0..1 | Year only (`YYYY`) if required by clinic's EHR. Day and month **PROHIBITED**. | Minimum necessary — year provides age context for clinical interpretation |
| `Patient.gender` | 0..1 | Permitted if required by EHR system | Acceptable clinical context |
| `Patient.address` | 0..0 | **PROHIBITED** | Privacy — not needed for neuromodulation data |
| `Patient.contact` | 0..0 | **PROHIBITED** | Privacy |
| `Patient.photo` | 0..0 | **PROHIBITED** | Privacy |
| `Patient.communication` | 0..0 | **PROHIBITED** | Not relevant |

### 4.2 Patient identifier policy

The Patient identifier is the clinic's own MRN for the patient. NeurOne does not assign, know, or store the mapping between the MRN and the patient's identity. The clinic holds this mapping in their EHR.

**Prohibited identifier systems:** `mailto:` (email address), `urn:oid:2.16.840.1.113883.4.1` (US SSN), any system that encodes a real-world identifier.

**Validation rule:** The FHIR validator shall reject any Patient resource where `identifier.value` matches the pattern of an email address (`.*@.*`), a US SSN (`\d{3}-\d{2}-\d{4}`), a NeurOne account token, or a UHDR token.

---

## 5. Observation Profile (NP-Observation)

### 5.1 Base constraints

| Element | Cardinality | Constraint |
|---|---|---|
| `Observation.status` | 1..1 | Must be `final` |
| `Observation.subject` | 1..1 | Reference to NP-Patient — no display name permitted in the reference |
| `Observation.effective[x]` | 1..1 | `effectivePeriod` (start/end of session week) — **not** `effectiveDateTime` at precision finer than 1 day |
| `Observation.performer` | 0..0 | **PROHIBITED** — NeurOne observations are device-generated, not clinician-authored |
| `Observation.note` | 0..0 | **PROHIBITED** — free text could contain [PII](GLOSSARY.md#pii) |
| `Observation.value[x]` | 1..1 | Must be `valueQuantity` for numeric observations |

### 5.2 NeurOne Observation types

**EEG observations** — no established LOINC codes for [quantitative EEG](GLOSSARY.md#qeeg) spectral features. NeurOne local coding system used:

| Observation type | Code | System | Unit | Notes |
|---|---|---|---|---|
| Alpha band power ratio | `NP-EEG-ALPHA` | `https://terminology.neurone.life/observations` | `{ratio}` (dimensionless, [0,1]) | Weekly session average |
| Theta band power ratio | `NP-EEG-THETA` | `https://terminology.neurone.life/observations` | `{ratio}` | Weekly session average |
| Delta band power ratio | `NP-EEG-DELTA` | `https://terminology.neurone.life/observations` | `{ratio}` | Weekly session average |
| Gamma band power ratio | `NP-EEG-GAMMA` | `https://terminology.neurone.life/observations` | `{ratio}` | Weekly session average |
| [Neurofeedback](GLOSSARY.md#neurofeedback) performance score | `NP-NFB-SCORE` | `https://terminology.neurone.life/observations` | `{score}` (0–100) | Per-session; weekly average |

**HRV observations** — LOINC codes used where available:

| Observation type | Code | System | Unit | Notes |
|---|---|---|---|---|
| HRV [RMSSD](GLOSSARY.md#rmssd) | `80404-7` | `http://loinc.org` | `ms` | Weekly session average |
| HRV coherence score | `NP-HRV-COHERENCE` | `https://terminology.neurone.life/observations` | `{score}` (0–10) | NeurOne-defined coherence metric |
| [Heart rate](GLOSSARY.md#heart-rate) | `8867-4` | `http://loinc.org` | `/min` | Session average |

**Session observations:**

| Observation type | Code | System | Unit | Notes |
|---|---|---|---|---|
| [PBM](GLOSSARY.md#pbm) session dose | `NP-PBM-DOSE` | `https://terminology.neurone.life/observations` | `J/cm2` | Per zone; weekly aggregate |
| [BES](GLOSSARY.md#bes) session dose | `NP-BES-DOSE` | `https://terminology.neurone.life/observations` | `mC` (millicoulombs) | Weekly aggregate |
| Session count | `NP-SESSION-COUNT` | `https://terminology.neurone.life/observations` | `{count}` | Count of completed sessions in period |

### 5.3 Observation prohibited content

- Raw EEG waveform data: **PROHIBITED** — use band power ratios only
- Raw [PPG](GLOSSARY.md#ppg) optical signal: **PROHIBITED**
- Impedance raw values: **PROHIBITED** — impedance trend direction is permitted as a coded observation
- Any `Observation.note` free text: **PROHIBITED**
- Session timestamps with precision finer than one day in `effectivePeriod`

---

## 6. DiagnosticReport Profile (NP-DiagnosticReport)

### 6.1 Session summary report

A `DiagnosticReport` provides a weekly session summary for a patient. It aggregates multiple Observations for the period.

| Element | Cardinality | Constraint |
|---|---|---|
| `DiagnosticReport.status` | 1..1 | `final` |
| `DiagnosticReport.code` | 1..1 | `NP-SESSION-REPORT` from `https://terminology.neurone.life/reports` |
| `DiagnosticReport.subject` | 1..1 | Reference to NP-Patient |
| `DiagnosticReport.effectivePeriod` | 1..1 | [ISO](GLOSSARY.md#iso) week (Monday 00:00 — Sunday 23:59 UTC) |
| `DiagnosticReport.result` | 1..* | References to NP-Observation instances for this period |
| `DiagnosticReport.conclusion` | 0..0 | **PROHIBITED** — free text |
| `DiagnosticReport.presentedForm` | 0..0 | **PROHIBITED** — no document attachments |

---

## 7. Procedure Profile (NP-Procedure)

Available on Full Clinical tier only. Records the neuromodulation session as a clinical procedure for EHR audit purposes.

| Element | Cardinality | Constraint |
|---|---|---|
| `Procedure.status` | 1..1 | `completed` |
| `Procedure.code` | 1..1 | [SNOMED CT](GLOSSARY.md#snomed-ct) `229070002` ([Biofeedback](GLOSSARY.md#biofeedback) therapy) or NeurOne code `NP-NEUROMOD-SESSION` |
| `Procedure.subject` | 1..1 | Reference to NP-Patient |
| `Procedure.performedPeriod` | 1..1 | Session start/end, precision to minute (not second) |
| `Procedure.performer` | 0..0 | **PROHIBITED** — device-performed |
| `Procedure.note` | 0..0 | **PROHIBITED** |
| `Procedure.outcome` | 0..1 | Coded only: `{satisfactory}`, `{unsatisfactory}`, `{session-terminated-early}` |

---

## 8. LSL (Lab Streaming Layer) Security Requirement

If the Business Associate implements real-time [LSL](GLOSSARY.md#lsl) streaming for research or clinical monitoring purposes, the following security requirements apply. The stream is published by the NeurOne app on the device the helmet is connected to, in the room, carries only the elements of the person's clinician grant, and stops when the grant ends (`docs/reference/consent-engine.md` §6.5, `REQ-CONSENT-29`, [the principal](GLOSSARY.md#the-principal), 2026-12-07); NeurOne does not publish it and no NeurOne server carries it.

(a) **Encrypted transport required.** All LSL streams carrying NeurOne data must be tunnelled through [TLS](GLOSSARY.md#tls) 1.2 or higher. Acceptable implementations: `stunnel` with TLS [certificate pinning](GLOSSARY.md#certificate-pinning), WireGuard [VPN](GLOSSARY.md#vpn) with certificate-based authentication, or OpenVPN with TLS mutual authentication.

(b) **Network isolation.** The LSL stream must not traverse any network segment accessible to unauthorised users. Unsecured WiFi, guest networks, and shared office networks are prohibited.

(c) **NeurOne warranty.** NeurOne warrants the integrity of data exported from the hub via [USB-C](GLOSSARY.md#usb-c) or [BLE](GLOSSARY.md#ble). NeurOne does not warrant the security of LSL deployments that do not use encrypted transport per (a).

(d) **[BAA](GLOSSARY.md#baa) coverage.** The LSL transport infrastructure is subject to this BAA if the Business Associate operates it. If a third-party LSL infrastructure vendor is used, that vendor must be added as a subcontractor under §3.4.

---

## 9. FHIR Validator Integration

The NeurOne T2 clinical platform must include a FHIR validator integration that runs against all resources before they are transmitted to a Business Associate or accepted from a Business Associate. The validator must:

(a) Validate all resources against the NeurOne IG profile versions published at the canonical URL (§2).

(b) Reject any resource that fails profile validation. Failed resources must not be stored, transmitted, or accepted.

(c) The validation result (PASS/FAIL, validation timestamp, IG version used) is logged to [SHDR](GLOSSARY.md#shdr): `fhir_validation_result: enum`. No [PHI](GLOSSARY.md#phi) appears in the SHDR log.

**Recommended validator:** [HL7](GLOSSARY.md#hl7) FHIR Java Validator (org.hl7.fhir.validation) or HAPI FHIR Validator. Both support custom IG packages.

---

## 10. Open Items

| OI-ID | Description | Blocking for |
|---|---|---|
| OI-FHIR-01 | LOINC mapping review by clinical informatics specialist — confirm NP-EEG-* codes are appropriate (no established LOINC) or identify standard codes | G3 gate |
| OI-FHIR-02 | FHIR IG package publication at canonical URL (requires web infrastructure) | First T2 EHR integration pilot |
| OI-FHIR-03 | FHIR validator CI integration — IG package added to T2 backend build pipeline | T2 EHR integration development start |
| OI-FHIR-04 | `effectivePeriod` precision policy — confirm 1-day precision is sufficient for clinical utility; no finer than 1-day permitted | First T2 data exchange |
| OI-FHIR-05 | `Procedure.code` SNOMED CT mapping review — `229070002` (Biofeedback therapy) may not be the most precise code for [TMS](GLOSSARY.md#tms) or [tDCS](GLOSSARY.md#tdcs); clinical informatics review required | T2 clinical mapping |

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 2 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 3 | 2026-12-07 | NeurOne Software Engineering | **§8: the LSL stream is published by the NeurOne app in the room, carries only the elements of the person's clinician grant and stops when the grant ends; NeurOne does not publish it and no NeurOne server carries it (`REQ-CONSENT-29`, `OI-PRIV-91`).** |
| 4 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

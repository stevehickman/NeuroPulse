# Research Anonymisation Engine Firmware Specification

**Project:** NeurOne

**Document:** NP-FW-ANON-001

**Revision:** 5

**Date:** 2026-12-06

**Status:** ACTIVE

**Effective Date:** 2026-06-03

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** NP-PRIV-REM-001 STEP-11; NP-FW-EMMC-002 §A §D §E; NP-FW-EMMC-001 Rev 1 §6 §15; 45 CFR §164.514(b)(1) (HIPAA Expert Determination); NP-PRIV-001 Rev 1 HIGH-02

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** SW-02 Class B (main processor — anonymisation does not control stimulation)

**Supersedes:** —

**Parent Document:** NP-FW-EMMC-001  

---

## 1. Purpose

This specification governs the firmware research anonymisation engine that runs on the i.MX RT1062 main processor. The engine transforms UHDR data into study-specific anonymised extracts for researcher delivery, entirely on-device, before any data leaves the NeurOne hub. NeurOne cannot access raw UHDR at any point — the UHDR partition key (UKMD) is derived from the user's biometric/PIN and never held by NeurOne infrastructure.

The engine satisfies the anonymisation standard required by NP-PRIV-001 Rev 1 HIGH-02:
- **k-anonymity:** k ≥ 10 (minimum group size; groups smaller than k are suppressed)
- **l-diversity:** l ≥ 3 (minimum distinct sensitive-attribute values per k-group)
- **Differential privacy:** ε ≤ 1.0 (total privacy loss budget), δ ≤ 10⁻⁵ (failure probability)

The engine also satisfies the HIPAA Expert Determination method (45 CFR §164.514(b)(1)) when combined with a signed NP-ANON-CERT expert certification (see STEP-31/32).

---

## 2. Architecture Overview

```
Study descriptor (signed Ed25519)
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│  np_anon_session — main pipeline (FreeRTOS task, 16 KB stack) │
│                                                               │
│  1. Verify study descriptor signature                         │
│  2. Unlock UHDR partition (UKMD from biometric gate)          │
│  3. Read approved UHDR elements → Scratch (AES-256-CTR)       │
│  4. Apply date rounding                                       │
│  5. np_anon_kgroup: k-anonymity grouping + l-diversity check  │
│  6. np_anon_dp: Laplace noise on numeric features             │
│  7. np_anon_output: format extract, sign with study pub key   │
│  8. Write signed extract to output queue                      │
│  9. np_anon_scratch_complete: zero key, SANITIZE Scratch      │
└─────────────────────────────────────────────────────────────┘
         │
         ▼
  Signed anonymised extract → BLE/USB-C to app → researcher
```

All working data lives in the Scratch partition (AES-256-CTR encrypted, per NP-FW-EMMC-002 §D). The UKMD is held in SRAM only during the unlock window and zeroed immediately after the UHDR read completes. The Scratch session key (K_scratch) is also SRAM-only and is zeroed after the extract is written and Scratch is sanitised.

---

## 3. Study Descriptor

The study descriptor is a JSON-encoded document, cryptographically signed by NeurOne (Ed25519), that authorises a specific research extract. The device verifies the signature before any UHDR data is accessed.

### 3.1 Descriptor schema

```json
{
  "study_id":            "NP-STUDY-001",
  "version":             1,
  "issued_at":           "2027-03-01T00:00:00Z",
  "expires_at":          "2027-06-01T00:00:00Z",
  "k_min":               10,
  "l_min":               3,
  "epsilon_total":       1.0,
  "delta":               0.00001,
  "date_rounding_days":  7,
  "elements": [
    { "id": "Session Duration",           "type": "FLOAT", "sensitivity": null },
    { "id": "PBM Dose (J/cm²) Per Zone",  "type": "FLOAT", "sensitivity": 60.0 },
    { "id": "Protocol Parameters",        "type": "ENUM",  "sensitivity": null }
  ],
  "quasi_identifiers":  ["session_count_tier"],
  "sensitive_attributes": ["Protocol Parameters"],
  "study_public_key":    "[Base64-encoded Ed25519 public key for output encryption]",
  "neurone_signature": "[Base64-encoded Ed25519 signature over all fields above]"
}
```

> **Rev 4: an element is named as the signed descriptor names it.** `elements[].id` is the element's
> `wireName` in `app/NeurOneShared/Resources/uhdr-elements.json`, the one vocabulary the app signs and admits a descriptor by
> (`NP-SW-PORTAL-API-001` §4a, `NP-STUDY-DESCRIPTOR-V2`). This section used to name derived features instead
> (`eeg_alpha_ratio`, `age_decile` and the rest, retired in §3.2), which no signed descriptor could express. The other fields
> above (`l_min`, `epsilon_total`, `delta`, `quasi_identifiers`, `sensitive_attributes`, per-element `sensitivity`) are not in
> `NP-STUDY-DESCRIPTOR-V2`, so a descriptor the app signs carries none of them today; bringing the two schemas together is
> `OI-ANON-06`.

### 3.2 Element types and permitted IDs

> **Rev 4: the elements are the shared ones, and the engine refuses what the app refuses.** The app and
> this engine named different things: the app's signed descriptor names the eleven UHDR elements of
> `uhdr-elements.json`, and this section named eleven derived features none of which a descriptor could carry. They also
> disagreed on what is allowed: the app admitted the eye-state log and the closed-loop adaptation events, which this
> section prohibits. The table below is the one list, keyed by `wireName`. The app's refusal set
> (`ConsentEngine.ELEMENTS_NO_EXTRACT_MAY_CARRY`, `REQ-CONSENT-09` (h)) now holds exactly the five elements prohibited here,
> so no person is asked about a study this engine would refuse. Nothing in the firmware parses a descriptor yet, so no code
> changed here.

| Element (`wireName`) | In a research extract | Form it takes in the extract | Why |
|---|---|---|---|
| `EEG Waveforms` | **Prohibited** | — | A recorded signal is one the person alone has, so no group of `k` shares it and no declared `k` makes it anonymous (`REQ-CONSENT-09` (h); the principal, 2026-11-18, EEG, PPG and HRV handled alike) |
| `PPG Optical Signal` | **Prohibited** | — | As above |
| `HRV Time Series` | **Prohibited** | — | As above |
| `Eye Open/Closed State` | **Prohibited** | — | A per-session series derived from the person's EEG; the same argument holds, and this section prohibited it before the app did |
| `Closed-Loop Adaptation Events` | **Prohibited** | — | A per-session series of when the loop changed the stimulus and why, derived from the person's EEG; as above |
| `Session Timestamps` | Permitted | Rounded to the study's window, at least 7 days (§4); never finer | `CLAUDE.md` §5.3. Whether a study may receive the sequence of rounded periods, or only aggregates of it, is `OI-CONSENT-07` (a) (`NP-PRIV-ANALYSIS-007` M7) |
| `Session Duration` | Permitted | A number per session, with the noise of §6 | Not tied to a person on its own; it is grouped with `k` others (§5) |
| `Protocol Parameters` | Permitted | Coarsened to `protocol_category` (the 8 categories of §7.1); the parameters themselves never leave the device | A parameter set can be as distinctive as the person who tuned it; a category is shared by many |
| `PBM Dose (J/cm²) Per Zone` | Permitted | A number per zone, bounded [0, 60], with the noise of §6 | Bounded and noised. Whether the per-zone pattern implies the indication (the montage) is `OI-CONSENT-07` (a) (M7) |
| `Neurofeedback Performance Scores` | Permitted | A number per session, with the noise of §6; its bound and sensitivity are `OI-ANON-06` | As for session duration |
| `User-Entered Outcome Logs` | Permitted | Not defined yet: outcome logs are not built and have no format; `OI-ANON-06` sets the form before any study can receive them | — |

**Retired feature IDs (the table this section held until Rev 4, kept for the record):**

| Retired ID | What it was | What replaces it |
|---|---|---|
| ~~`eeg_alpha_ratio`~~, ~~`eeg_theta_ratio`~~, ~~`eeg_delta_ratio`~~, ~~`eeg_gamma_ratio`~~ | Band power / total power, derived from the EEG | Nothing yet: they derive from `EEG Waveforms`, which is prohibited, and no shared element names a derived EEG feature. Whether one should is `OI-ANON-06` |
| ~~`hrv_rmssd_ms`~~, ~~`hrv_coherence`~~ | Per-session HRV summaries | Nothing yet, for the same reason (`HRV Time Series`); `OI-ANON-06` |
| ~~`session_count`~~, ~~`session_count_tier`~~ | Sessions to date, and its tier (§5.2) | Derived from `Session Timestamps`; the tier stays a quasi-identifier |
| ~~`protocol_category`~~ | Protocol type, coarsened | The form `Protocol Parameters` takes (above) |
| ~~`pbm_dose_j_cm2`~~ | Per-zone PBM dose | `PBM Dose (J/cm²) Per Zone` |
| ~~`age_decile`~~ | A voluntary age bracket from onboarding | **Retired with no replacement.** The app collects no age: date of birth was removed from the profile because nothing read it (`data-architecture-detail.md` §5.1), and the bracket `OI-ANON-04` asked for was never built |

The original table follows, struck through in place.


| Element ID | Type | UHDR source field | Max sensitivity (Δ) |
|---|---|---|---|
| ~~`eeg_alpha_ratio`~~ | FLOAT [0,1] | Alpha band power / total power | 1.0 |
| ~~`eeg_theta_ratio`~~ | FLOAT [0,1] | Theta band power / total power | 1.0 |
| ~~`eeg_delta_ratio`~~ | FLOAT [0,1] | Delta band power / total power | 1.0 |
| ~~`eeg_gamma_ratio`~~ | FLOAT [0,1] | Gamma band power / total power | 1.0 |
| ~~`hrv_rmssd_ms`~~ | FLOAT [0,300] | HRV RMSSD per session | 200.0 |
| ~~`hrv_coherence`~~ | FLOAT [0,10] | HRV coherence score | 10.0 |
| ~~`session_count`~~ | INT | Total sessions to date | 1.0 |
| ~~`session_count_tier`~~ | ENUM | See §5.2 | — (quasi-identifier) |
| ~~`protocol_category`~~ | ENUM | Protocol type coarsened | — (sensitive attribute) |
| ~~`pbm_dose_j_cm2`~~ | FLOAT [0,60] | Per-zone PBM dose | 60.0 |
| ~~`age_decile`~~ | ENUM | User-entered age bucket | — (quasi-identifier) |

**Hard limit:** A study descriptor may include at most 12 elements. The firmware rejects descriptors exceeding this limit.

**Prohibited elements:** The following UHDR fields must never appear in any study descriptor. The firmware rejects any descriptor containing them (since Rev 4 these are the five **Prohibited** rows of the table above, named by `wireName`; session timestamps are permitted only at the study's rounding, §4; raw impedance values have no shared element, so no descriptor can name them):
- Raw EEG waveforms (any channel)
- Session timestamps (resolved finer than 1-week intervals)
- PPG optical signal
- Closed-loop adaptation event details
- Impedance raw values
- Eye-open/closed state

---

## 4. Date Rounding

Applied as the first transformation, before all other processing.

```c
/* Rounds timestamp to the nearest multiple of rounding_interval_s */
time_t np_anon_round_date(time_t ts, uint32_t rounding_interval_s) {
    return (ts / rounding_interval_s) * rounding_interval_s;
}
```

The `date_rounding_days` field in the descriptor is converted to seconds at parse time. Minimum enforced by firmware: 7 days (604800 seconds). Descriptors specifying finer rounding are rejected.

Rounded dates appear in the output extract only. The original UHDR timestamps are never modified and never leave the device.

---

## 5. k-Anonymity and l-Diversity (np_anon_kgroup)

### 5.1 Quasi-identifier grouping

Records are grouped by the combination of quasi-identifier values. The quasi-identifiers are specified in the descriptor's `quasi_identifiers` array and must be drawn from the permitted element list (§3.2).

```c
/* np_anon_kgroup.h */

/* Maximum records in a study cohort (Scratch partition budget) */
#define NP_ANON_MAX_RECORDS     2000

typedef struct {
    uint8_t  qi_hash[16];       /* MD5 of concatenated QI values — grouping key */
    uint16_t record_idx;        /* index into the working record array */
} np_anon_qi_entry_t;

/* Sort by qi_hash, then scan for groups < k_min and mark suppressed */
np_status_t np_anon_kgroup_apply(
    np_anon_record_t *records,
    uint16_t          n_records,
    uint8_t           k_min,
    uint8_t           l_min,
    const char **     sensitive_attr_ids,
    uint8_t           n_sensitive_attrs
);
```

### 5.2 Coarsened quasi-identifier values

Before grouping, continuous QI values are coarsened to reduce the number of unique groups:

| Element | Coarsening rule |
|---|---|
| ~~`age_decile`~~ | ~~User-entered age bracket: 18–29, 30–39, 40–49, 50–59, 60–69, 70+~~ **Retired (Rev 4): the app collects no age (§3.2)** |
| `session_count_tier` | 1–10 sessions, 11–50 sessions, 51–200 sessions, 201+ sessions |

~~Age decile is collected from the user during onboarding as a voluntary bracket (not DOB). It is stored in UHDR as a categorical value and never as a precise date of birth.~~ *Retired (Rev 4): no bracket is collected, and the profile keeps no date of birth (§3.2).*

### 5.3 l-Diversity check

For each k-group, the engine verifies that each sensitive attribute has at least `l_min` distinct values:

```c
/* Returns NP_OK if group passes l-diversity; NP_ERR_LDIVERSITY if not */
np_status_t np_anon_ldiversity_check(
    const np_anon_record_t *group_records,
    uint16_t                group_size,
    uint8_t                 l_min,
    const char *            sensitive_attr_id
);
```

Groups failing l-diversity are suppressed (all records excluded from the extract). Suppression is logged to SHDR: `anon_groups_suppressed: uint16` (count only — no group content). If more than 50% of records are suppressed, the entire extract is aborted and the task returns `NP_ERR_ANON_SUPPRESSION_EXCESSIVE`.

---

## 6. Differential Privacy — Laplace Mechanism (np_anon_dp)

### 6.1 Privacy budget allocation

The total ε budget (from descriptor `epsilon_total`, maximum 1.0) is divided equally among all numeric elements in the descriptor. If the descriptor contains N numeric elements:

```c
float epsilon_per_feature = epsilon_total / n_numeric_elements;
```

**Example:** 5 numeric elements, ε_total = 1.0 → ε_per_feature = 0.2

The budget is allocated at parse time. Adding more elements to a descriptor automatically reduces the per-feature budget — there is no way to exceed the total budget.

### 6.2 Laplace noise generation

For each numeric element with sensitivity Δ and per-feature budget ε_f, a Laplace-distributed noise value is added:

```
noise = (Δ / ε_f) × sgn(u) × ln(1 − 2|u|)
```

where `u` is a uniform random variable in (−0.5, 0.5) exclusive, generated from the i.MX RT1062 TRNG peripheral (SNVS TRNG block).

```c
/* np_anon_dp.h */

/* Generates Laplace(0, scale) noise using TRNG.
   scale = sensitivity / epsilon_per_feature
   Returns noise value; caller adds to the feature value and clamps to [min, max]. */
float np_anon_dp_laplace_noise(float scale);

/* Apply DP noise to a record's numeric element, clamping to valid range */
np_status_t np_anon_dp_apply(
    float *value,           /* in/out: feature value, modified in place */
    float  sensitivity,     /* L1 sensitivity Δ of this feature */
    float  epsilon_feature, /* per-feature privacy budget */
    float  value_min,       /* minimum valid value for clamping */
    float  value_max        /* maximum valid value for clamping */
);
```

Post-noise values are clamped to the valid range of the feature (e.g., ratios to [0, 1], RMSSD to [0, 300]). Clamping after noise addition does not meaningfully reduce privacy guarantees at the sensitivity values specified.

### 6.3 Categorical/ENUM elements

ENUM elements (protocol_category, session_count_tier, age_decile) are not subject to Laplace noise. They contribute to the quasi-identifier grouping (k-anonymity) and l-diversity check, which together provide their privacy protection. No additional randomisation is applied to enum values.

### 6.4 Nonce and TRNG requirements

Each call to `np_anon_dp_laplace_noise` draws fresh bytes from the TRNG. The TRNG is seeded from the SNVS entropy source at system boot. If the TRNG health test fails, `np_anon_dp_laplace_noise` returns `NP_ERR_TRNG_HEALTH` and the anonymisation task is aborted.

---

## 7. Output Format

### 7.1 Extract record schema

```c
typedef struct {
    /* All numeric values have already had DP noise applied */
    float    eeg_alpha_ratio;       /* [0,1] or NAN if not in descriptor */
    float    eeg_theta_ratio;       /* [0,1] or NAN if not in descriptor */
    float    eeg_delta_ratio;       /* [0,1] or NAN if not in descriptor */
    float    eeg_gamma_ratio;       /* [0,1] or NAN if not in descriptor */
    float    hrv_rmssd_ms;          /* [0,300] or NAN if not in descriptor */
    float    hrv_coherence;         /* [0,10] or NAN if not in descriptor */
    uint16_t session_count;         /* integer; DP noise applied (rounded to int) */
    uint8_t  session_count_tier;    /* enum 0-3: 1-10/11-50/51-200/201+ */
    uint8_t  protocol_category;     /* enum 0-7: see §3.2 */
    float    pbm_dose_j_cm2;        /* [0,60] or NAN */
    uint8_t  age_decile;            /* enum 0-5: 18-29/.../70+ */
    uint32_t week_ordinal;          /* session week, date-rounded (not a timestamp) */
    uint8_t  suppressed;            /* 1 if this record was suppressed; included as padding */
} np_anon_extract_record_t;
```

Suppressed records are included in the transmission as zeroed dummy records to prevent record count itself from revealing suppression patterns (traffic analysis protection). The `suppressed` flag is set to 1 for suppressed records and the researcher's analysis pipeline must filter them.

### 7.2 Extract envelope

> **Rev 3 (2026-11-23, `OI-PRIV-74`, GitHub #1025): the envelope carries nothing that identifies the device.** (1) `device_warranty_token` is removed. The token keys the device's SHDR record and, through the warranty database, leads to its registrant, and it was the same in every study, so it joined every extract a device sent; the principal ruled on `OI-PRIV-67` (2026-11-20) that no device identifier, token or serial travels with an extract, which is stored by study ID only (`CLAUDE.md` §5.3; `docs/reference/data-architecture-detail.md` §5.3 step 4). (2) `device_signature`, made with a per-device key, linked a device's extracts across studies in the same way and is replaced by `extract_token`, an anonymous token (§7.3). **The principal ruled on `OI-PRIV-74` (2026-11-23): the research store must refuse an extract that did not come from a genuine NeurOne device (Q1 yes), and the proof is an anonymous token (Q2 A)** (`docs/human-input/oi-priv-74-extract-authenticity.md`).

The extract is wrapped in an envelope that carries one anonymous token (§7.3):

```json
{
  "study_id": "NP-STUDY-001",
  "extract_timestamp_week": "2027-W11",
  "n_records_total": 150,
  "n_records_suppressed": 8,
  "k_applied": 10,
  "l_applied": 3,
  "epsilon_applied": 1.0,
  "records_b64": "[Base64-encoded AES-256-GCM ciphertext of records array]",
  "records_nonce": "[Base64-encoded 12-byte GCM nonce]",
  "records_tag": "[Base64-encoded 16-byte GCM tag]",
  "extract_token": "[one unspent anonymous token (§7.3); it names no device and no study]"
}
```

The `records_b64` field is encrypted with the study public key from the descriptor (NaCl box or AES-256-GCM with ECDH-derived key). Only the researcher with the corresponding private key can decrypt the records. NeurOne cannot read the extract content even in transit.

### 7.3 Extract token: proof of origin that names no device (added Rev 3, 2026-11-23, `OI-PRIV-74`)

**Ruled by the principal (2026-11-23, `OI-PRIV-74` Q1 yes, Q2 A):** the research store refuses an extract that did not come from a genuine NeurOne device, and the proof is an anonymous token, not a signature by a device key. The study's encryption key cannot serve: it is in the descriptor every subscribed device receives (`OI-PRIV-68`), so it keeps outsiders from reading an extract and not from writing one.

- **The token.** A Privacy Pass token (IETF RFC 9576 architecture, RFC 9578 issuance) blind-signed by NeurOne's token issuer with RSA blind signatures (RFC 9474). Blinding means the issuer cannot match a token it later sees spent to the device it issued it to, even though NeurOne runs both the issuer and the research store.
- **Redemption.** Each extract carries exactly one unspent token in `extract_token`. The store accepts the extract only if the token verifies under a current issuer key and is not on its spent list, then adds it to the list. An extract with no token, a bad token or a spent one is refused. The store learns nothing else from the token.
- **Issuance.** A device proves it is genuine to the issuer only when it collects tokens, never with an extract. **Every subscribed device collects the same number of tokens on the same schedule, whether or not it takes part in any study, and the request names no study**, so issuance does not reveal who is active in research or in which study. A device holds its batch and spends tokens later, so the time a token is spent does not point back to its issuance.
- **Transport.** Issuance and redemption both go through the Oblivious HTTP relay (`NP-INFRA-001` §3.3b; `OI-PRIV-69`: every device-to-NeurOne research call takes it).
- **What it limits.** A party without a genuine device gets no tokens, and the batch size caps how many extracts one device can send per period. Duplicate prevention for an honest device stays on the device (`OI-PRIV-68`, `OI-PRIV-70`); the token adds none and needs none.
- **What it links.** Nothing: no two extracts can be joined through their tokens, within a study or across studies. A study that declared tracking (`OI-PRIV-70`) links a person's releases through its own per-study identifier, never through the token.
- **Code.** Blind-signature code is cryptographic: it is written once in `common/npps-core` (`CLAUDE.md` §22), and any crate it uses is checked for its licence and joins `NP-SOUP-RUST-001`.

**Not yet decided or built (`OI-PRIV-74`):** the batch size and period, the issuer's key rotation and how a device learns the current key, whether a token is bound to the extract it travels with, what the device presents to the issuer to show it is genuine (the hub's own key, or the phone platform's app attestation, which depends on whether the extract is made in the hub, as §2 says, or in the app, as `CLAUDE.md` §5.3 says), the issuer and spent-list service in `NP-INFRA-001`, and the requirement rows and tests. Nothing in this section is built.

---

## 8. Privacy Budget Governance

### 8.1 Per-device budget tracking

The engine tracks cumulative privacy budget spent per study across all sessions. **Class (`OI-PRIV-07`, the principal, 2026-11-20): the budget record names a study and is therefore UHDR. It is never copied to SHDR.**

```c
/* Config partition — per-study budget record */
typedef struct {
    char     study_id[32];
    float    epsilon_spent;   /* cumulative ε spent across all extracts for this study */
    uint32_t extract_count;   /* number of extracts generated */
} np_anon_budget_record_t;
```

If `epsilon_spent` would exceed 1.0 for a given study after a new extract, the engine refuses to generate the extract and returns `NP_ERR_BUDGET_EXHAUSTED`. The user is notified; they can re-consent to a fresh study (which starts a new budget record) or withdraw consent entirely.

### 8.2 Consent withdrawal

When the user withdraws research consent, the engine:
1. Immediately stops processing any pending study descriptors
2. Zeroes all study budget records in the Config partition for that study
3. ~~Issues `NP_ANON_CONSENT_WITHDRAWN` SHDR event (no study content — flag only)~~ **Retired 2026-11-20 (`OI-PRIV-07`, the principal):** under the device-linked token the flag still says the wearer had consented to research and then withdrew, so no SHDR event is issued. The withdrawal is recorded in the UHDR audit trail only (`REQ-CONSENT-24`).

Per the research architecture, this makes future data flows impossible. Already-transmitted extracts cannot be recalled (disclosed at L3 consent and per-project invitation).

---

## 9. FAI Requirements

| FAI ID | Test | Requirement | Method |
|---|---|---|---|
| FAI-ANON-01 | k-anonymity enforcement | All output groups have ≥ k_min records | Generate 500 synthetic UHDR records; run engine with k_min=10; verify no group <10 in output |
| FAI-ANON-02 | l-diversity enforcement | All groups have ≥ l_min distinct values per sensitive attribute | Construct test dataset with known diversity distribution; verify suppression of non-diverse groups |
| FAI-ANON-03 | Differential privacy budget | ε_spent ≤ ε_total after extraction | Run extraction with 10 numeric elements at ε=1.0; verify budget record shows ε_spent ≤ 1.0 |
| FAI-ANON-04 | DP noise calibration | Empirical sensitivity matches theoretical | Run 10,000 trials; measure empirical L1 sensitivity; verify within 5% of Δ/ε_f |
| FAI-ANON-05 | Raw waveform prohibition | No raw EEG waveform bytes in output | Descriptor requesting raw EEG field is rejected; firmware returns NP_ERR_ELEMENT_PROHIBITED |
| FAI-ANON-06 | Date rounding enforcement | No timestamp finer than 1-week resolution in output | All week_ordinal values align to ISO week boundaries; no day/hour/minute granularity |
| FAI-ANON-07 | Output encryption | Researcher private key required to read records | Attempt decrypt without private key; verify failure |
| FAI-ANON-08 | Consent withdrawal | No extract generated after withdrawal | Withdraw consent; attempt extraction; verify NP_ANON_CONSENT_WITHDRAWN and no extract |
| FAI-ANON-09 | Adversarial re-identification | Attempt to re-identify known synthetic individual | Apply known-background-knowledge attack; verify failure with ≥95% confidence |

FAI-ANON-09 uses synthetic test data with known ground truth. The adversarial attack combines the extract with a synthetic "public dataset" containing 1,000 records with overlapping quasi-identifiers. The test passes if the target individual cannot be identified with probability > 0.05 (i.e., at most 1 in 20 re-identification attempts succeeds). This test requires the external DP reviewer (STEP-11/31).

---

## 10. Open Items

| OI-ID | Description | Blocking for |
|---|---|---|
| OI-ANON-01 | External DP reviewer sign-off on ε=1.0 and Δ values (per element) | FAI-ANON-04, FAI-ANON-09; STEP-11 completion |
| OI-ANON-02 | TRNG health test integration with SNVS entropy source on i.MX RT1062 | FAI-ANON-03; first firmware build |
| OI-ANON-03 | study_public_key scheme selection — NaCl box vs AES-256-GCM+ECDH | Output format finalisation |
| ~~OI-ANON-04~~ | ~~age_decile collection in app onboarding — voluntary bracket, no DOB~~ **Retired (Rev 4):** `age_decile` is retired (§3.2); the app collects no age, and none is asked for | — |
| OI-ANON-05 | Expert Determination certification template (NP-ANON-CERT) finalised | STEP-32; IRB protocol approval |
| OI-ANON-06 | **The extract's form per shared element, and the descriptor schema** (raised Rev 4, from aligning §3.2 with the app). (1) The extract record (§7.1) still holds the retired derived features; it is rewritten to the shared elements of §3.2, with the bound and sensitivity of each permitted numeric element (session duration and neurofeedback scores have none yet) and a defined form for outcome logs, which are not built. (2) No shared element names a derived EEG or HRV feature (the band-power ratios, per-session RMSSD and coherence), so no study can ask for one; whether to add research elements to `uhdr-elements.json` is a decision, because that table is also the clinician element table and the consent screens' list (`CLAUDE.md` §6.1, §17). (3) `NP-STUDY-DESCRIPTOR-V2` (`NP-SW-PORTAL-API-001` §4a) carries no `l_min`, `epsilon_total`, `delta`, quasi-identifiers, sensitive attributes or sensitivities, which §3.1, §5 and §6 rely on; the two schemas are brought together, or this engine takes its own fixed values (as suppression is the device's own rule, `CLAUDE.md` §5.3). (4) §5.2's quasi-identifiers lose `age_decile`; `session_count_tier` remains | First firmware build of the engine; any extract |

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 2 | 2026-11-21 | NeurOne Firmware Engineering | **§8.1: the per-study budget record is UHDR and never copied to SHDR; §8.2: the `NP_ANON_CONSENT_WITHDRAWN` SHDR event is retired (`OI-PRIV-07`, the principal, 2026-11-20).** |
| 3 | 2026-11-23 | NeurOne Firmware Engineering | **§7.2: `device_warranty_token` and `device_signature` removed from the extract envelope, which now carries one `extract_token`; §7.3 added: the anonymous-token rules for proof of origin (the principal, 2026-11-23, `OI-PRIV-74` Q1 yes, Q2 A; GitHub #1025).** |
| 4 | 2026-12-01 | NeurOne Software Engineering | **§3.1, §3.2, §5.2, §10: an element is named by its `wireName` in `uhdr-elements.json`, the signed descriptor's vocabulary; §3.2 is one table of the eleven shared elements (five prohibited: EEG waveforms, PPG optical signal, HRV time series, eye-state log, closed-loop adaptation events), the derived feature IDs retired in place, `age_decile` retired (the app collects no age, `OI-ANON-04` retired); new `OI-ANON-06` for the extract's form per element, derived EEG and HRV features, and the descriptor schema.** |
| 5 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |

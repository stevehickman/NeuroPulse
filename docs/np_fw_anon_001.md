# Research Anonymisation Engine Specification

**Project:** NeurOne

**Document:** NP-FW-ANON-001

**Revision:** 9

**Date:** 2026-12-15

**Status:** ACTIVE

**Effective Date:** 2026-06-03

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [NP-PRIV-REM-001](np_priv_rem_001.md) STEP-11; [NP-SW-001](np_sw_001.md) §5.3 (SW03-M03); [NP-APP-PRESENCE-001](np_app_presence_001.md); [NP-FW-EMMC-002](np_fw_emmc_002.md) §A §C.8 §D §E; [NP-FW-EMMC-001](np_fw_emmc_001.docx) Rev 1 §6 §15; 45 CFR §164.514(b)(1) (HIPAA Expert Determination); [NP-PRIV-001](np_priv_001.pdf) Rev 1 HIGH-02; [`docs/human-input/np-fw-anon-001-engine-placement.md`](human-input/np-fw-anon-001-engine-placement.md)

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** SW-03 Class B (the app — anonymisation does not control stimulation; SW-02, the main processor, until Rev 6)

**Supersedes:** —

**Parent Document:** NP-SW-001 (NP-FW-EMMC-001 until Rev 6)  

---

## 1. Purpose

> **Rev 6 (2026-12-12) — the engine runs in the app, not on the hub (the user, 2026-12-11; brief
> `docs/human-input/np-fw-anon-001-engine-placement.md`).** Until this revision §1 and §2 put the engine on the i.MX
> RT1062 main processor, against locked `CLAUDE.md` §5.3 ("in the app"). The `NP-DHF-001` note also said this document
> superseded §5.3 for firmware purposes, which a locked section does not allow. The hub cannot open a person's User
> Health Data Record (UHDR) without the person's phone (`NP-FW-EMMC-002` §C.4, §C.8). It holds only the sessions recorded
> on it and has no path to NeurOne. The app holds all of a person's sessions, from every helmet, and their outcome logs,
> and it already does everything else a study needs: admission, consent, current-device catch-up, the relay and the
> token. **What changes:** §1, §2, the hub specifics in §3 to §6 and §8, §7.3 (what a device shows the token issuer), §9
> and §10. **What does not:** the element table (§3.2), date rounding (§4), the k, l and ε rules (§5, §6), the extract and
> its envelope (§7.1, §7.2) and the budget rule (§8). The serial keeps its `FW`, since a revision that inherits the
> decisions keeps its number (`NP-CONV-001` §4). The hub's built research module is retired under `OI-ANON-07` (§10).

> **Rev 8 (2026-12-12) — the hub's research module is removed (`OI-ANON-07` closed, §10).** `firmware/anon/`
> (the Scratch encryption, the atomic orchestrator and their 13 host tests) is deleted with its build and CI wiring, and so
> is the bootloader's anonymisation recovery step, which only that module's flag reached. `REQ-SW02-01` is retired in
> place, `NP-FW-EMMC-002` §D is retired, and `ECR-EMMC-003` (raised there) retires `NP-FW-EMMC-001` §15. The Scratch
> partition stays, as OTA staging, and the bootloader still erases it on every boot (`EMMC-SCR-01`).

This specification governs the research anonymisation engine. **The engine runs in the app** (the user, 2026-12-11;
`CLAUDE.md` §5.3). It is written once, in [Rust](GLOSSARY.md#rust), in `common/npps-core`, and every app reaches it (`CLAUDE.md` §22), as
module `SW03-M03` of `NP-SW-001`. It turns the person's [UHDR](GLOSSARY.md#uhdr) into a study-specific anonymised extract on the person's own
device, with the person present (`NP-APP-PRESENCE-001`), before anything leaves the device. [NeurOne](GLOSSARY.md#neurone) cannot access raw
UHDR at any point: it holds no key that opens it (`CLAUDE.md` §5.1). **The hub runs no anonymisation.** Its part in
research is to record sessions into UHDR as it does for every session, and to show the token issuer that it is a genuine
helmet when tokens are collected (§7.3).

The engine satisfies the anonymisation standard required by NP-PRIV-001 Rev 1 HIGH-02:
- **[k-anonymity](GLOSSARY.md#k-anonymity):** k ≥ 10 (minimum group size; groups smaller than k are suppressed)
- **l-diversity:** l ≥ 3 (minimum distinct sensitive-attribute values per k-group)
- **Differential privacy:** ε ≤ 1.0 (total privacy loss budget), δ ≤ 10⁻⁵ (failure probability)

The engine also satisfies the [HIPAA](GLOSSARY.md#hipaa) Expert Determination method (45 [CFR](GLOSSARY.md#cfr) §164.514(b)(1)) when combined with a signed NP-ANON-CERT expert certification (see STEP-31/32).

---

## 2. Architecture Overview

```
Study descriptor (signed Ed25519), admitted by ConsentEngine.admit() (REQ-CONSENT-09)
   │
   ▼
The app, with the person present (NP-APP-PRESENCE-001); the engine is Rust, in common/npps-core
   1. Catch up on superseded notices; go on only if this device is current for the person (SWR-MG-35)
   2. Read the descriptor's elements from the person's UHDR, sessions from every helmet the app holds included
   3. Apply date rounding (§4)
   4. k-anonymity grouping and l-diversity check (§5)
   5. Laplace noise on numeric elements (§6)
   6. Format the extract and encrypt it to the study key (§7.1, §7.2)
   7. Attach one unspent token (§7.3)
   8. Zero every buffer that held UHDR or a working value
   │
   ▼
Extract → Oblivious HTTP relay → research store, keyed by study ID only
```

**Working data stays in memory.** Nothing decrypted is written to storage. Every buffer that held UHDR or a working
value is zeroed when the run ends, on success and on failure alike, by a clear the compiler cannot remove (`zeroize`, as
`common/npps-core` already does for keys). A run emits a whole extract or nothing. These are the two invariants the hub
design kept with the Scratch partition (`NP-FW-EMMC-002` §D.5: no partial extract; always tear down), carried into an
app that has no Scratch partition.

**What the engine takes from the app, and what the app does with the result.** The app supplies the admitted descriptor,
the person's UHDR read through the [presence gate](GLOSSARY.md#presence-gate), and random bytes from the platform's cryptographic source (§6.4); the
core asks the platform for nothing itself. The app sends the extract (`docs/reference/data-architecture-detail.md` §5.3
step 3) and records the study in the person's audit trail, which is UHDR (`OI-PRIV-07`). Building it is `OI-CONSENT-07`
(the extractor) and `OI-ANON-06` (the form of each element).

**The hub pipeline this revision retires, kept for the record:**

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

~~All working data lives in the Scratch partition (AES-256-CTR encrypted, per NP-FW-EMMC-002 §D). The UKMD is held in [SRAM](GLOSSARY.md#sram) only during the unlock window and zeroed immediately after the UHDR read completes. The Scratch session key (K_scratch) is also SRAM-only and is zeroed after the extract is written and Scratch is sanitised.~~ *Retired at Rev 6 with the hub pipeline above.*

---

## 3. Study Descriptor

The [study descriptor](GLOSSARY.md#study-descriptor) is a JSON-encoded document, cryptographically signed by NeurOne ([Ed25519](GLOSSARY.md#ed25519)), that authorises a specific research extract. The device verifies the signature before any UHDR data is accessed.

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
| `EEG Waveforms` | **Prohibited** | — | A recorded signal is one the person alone has, so no group of `k` shares it and no declared `k` makes it anonymous (`REQ-CONSENT-09` (h); [the principal](GLOSSARY.md#the-principal), 2026-11-18, [EEG](GLOSSARY.md#eeg), [PPG](GLOSSARY.md#ppg) and [HRV](GLOSSARY.md#hrv) handled alike) |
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
| ~~`pbm_dose_j_cm2`~~ | Per-zone [PBM](GLOSSARY.md#pbm) dose | `PBM Dose (J/cm²) Per Zone` |
| ~~`age_decile`~~ | A voluntary age bracket from onboarding | **Retired with no replacement.** The app collects no age: date of birth was removed from the profile because nothing read it (`data-architecture-detail.md` §5.1), and the bracket `OI-ANON-04` asked for was never built |

The original table follows, struck through in place.


| Element ID | Type | UHDR source field | Max sensitivity (Δ) |
|---|---|---|---|
| ~~`eeg_alpha_ratio`~~ | FLOAT [0,1] | Alpha band power / total power | 1.0 |
| ~~`eeg_theta_ratio`~~ | FLOAT [0,1] | Theta band power / total power | 1.0 |
| ~~`eeg_delta_ratio`~~ | FLOAT [0,1] | Delta band power / total power | 1.0 |
| ~~`eeg_gamma_ratio`~~ | FLOAT [0,1] | Gamma band power / total power | 1.0 |
| ~~`hrv_rmssd_ms`~~ | FLOAT [0,300] | HRV [RMSSD](GLOSSARY.md#rmssd) per session | 200.0 |
| ~~`hrv_coherence`~~ | FLOAT [0,10] | HRV coherence score | 10.0 |
| ~~`session_count`~~ | INT | Total sessions to date | 1.0 |
| ~~`session_count_tier`~~ | ENUM | See §5.2 | — (quasi-identifier) |
| ~~`protocol_category`~~ | ENUM | Protocol type coarsened | — (sensitive attribute) |
| ~~`pbm_dose_j_cm2`~~ | FLOAT [0,60] | Per-zone PBM dose | 60.0 |
| ~~`age_decile`~~ | ENUM | User-entered age bucket | — (quasi-identifier) |

**Hard limit:** A study descriptor may include at most 12 elements. The engine rejects descriptors exceeding this limit (the firmware, until Rev 6).

**Prohibited elements:** The following UHDR fields must never appear in any study descriptor. The engine rejects any descriptor containing them (since Rev 4 these are the five **Prohibited** rows of the table above, named by `wireName`; session timestamps are permitted only at the study's rounding, §4; raw impedance values have no shared element, so no descriptor can name them):
- Raw EEG waveforms (any channel)
- Session timestamps (resolved finer than 1-week intervals)
- PPG optical signal
- Closed-loop adaptation event details
- Impedance raw values
- Eye-open/closed state

---

## 4. Date Rounding

> **The C in §4 to §6 is the hub design's, kept as a statement of each rule** (Rev 6). The engine is
> written in Rust in `common/npps-core` (§1); each rule binds it as written, and the names and types are its own.

Applied as the first transformation, before all other processing.

```c
/* Rounds timestamp to the nearest multiple of rounding_interval_s */
time_t np_anon_round_date(time_t ts, uint32_t rounding_interval_s) {
    return (ts / rounding_interval_s) * rounding_interval_s;
}
```

The `date_rounding_days` field in the descriptor is converted to seconds at parse time. Minimum enforced by the engine: 7 days (604800 seconds). Descriptors specifying finer rounding are rejected.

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

> **Rev 6: `NP_ANON_MAX_RECORDS` is retired with the Scratch partition.** The 2,000-record bound was
> the hub's Scratch budget, not something a study or a person needs, so the engine in the app has no record bound until
> one is shown to be needed (`CLAUDE.md` §18). What a group counts, records or people, is `OI-PRIV-115`.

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

Groups failing l-diversity are suppressed (all records excluded from the extract). ~~Suppression is logged to [SHDR](GLOSSARY.md#shdr): `anon_groups_suppressed: uint16` (count only — no group content).~~ **Suppression is written to no System Health Data Record (SHDR)** (Rev 6): the app writes no SHDR (its uploader sends the hub's record as delivered, `REQ-SHDR-03` (c)), and the principal's ruling on `OI-PRIV-07` (2026-11-20) allows no count of research activity there. The count stays with the run, as `failed_step` does (`docs/reference/data-architecture-detail.md` §5.1), and is 32 bits wherever it is kept (the principal, 2026-12-11; it was `uint16` as the SHDR field; Rev 7). If more than 50% of records are suppressed, the entire extract is aborted and the task returns `NP_ERR_ANON_SUPPRESSION_EXCESSIVE`.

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

where `u` is a uniform random variable in (−0.5, 0.5) exclusive, drawn from the random bytes the app supplies (§6.4; the [i.MX RT1062](GLOSSARY.md#imx-rt1062) [TRNG](GLOSSARY.md#trng) until Rev 6).

**The formula defines the distribution, not how to sample it** (Rev 6, `OI-ANON-08`). Evaluated in
floating point, this textbook inverse-CDF sampler leaves gaps in its output that tell neighbouring inputs apart, which
breaks differential privacy within a few queries (I. Mironov, "On Significance of the Least Significant Bits for Differential Privacy", ACM CCS 2012). The engine uses a
sampler without that flaw (Mironov's snapping mechanism, or a discrete Laplace or Gaussian mechanism, as in the OpenDP
library), chosen with the reviewer of `OI-ANON-01`.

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

### 6.4 Nonce and random-source requirements

Each noise draw takes fresh random bytes from the platform's cryptographic random source, supplied by the app: the core
never asks for entropy itself (`common/npps-core`, as for every other random byte it uses). If the app cannot supply
them, the run is aborted and nothing is emitted. ~~Each call to `np_anon_dp_laplace_noise` draws fresh bytes from the TRNG. The TRNG is seeded from the [SNVS](GLOSSARY.md#snvs) entropy source at system boot. If the TRNG health test fails, `np_anon_dp_laplace_noise` returns `NP_ERR_TRNG_HEALTH` and the anonymisation task is aborted.~~ *Retired at Rev 6: the hub's TRNG, with the hub engine (`OI-ANON-02`).*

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
    uint32_t session_count;         /* integer; DP noise applied (rounded to int); 32-bit (the principal, 2026-12-11) */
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

- **The token.** A Privacy Pass token ([IETF](GLOSSARY.md#ietf) [RFC 9576](GLOSSARY.md#rfc-9576) architecture, [RFC 9578](GLOSSARY.md#rfc-9578) issuance) blind-signed by NeurOne's token issuer with RSA blind signatures ([RFC 9474](GLOSSARY.md#rfc-9474)). Blinding means the issuer cannot match a token it later sees spent to the device it issued it to, even though NeurOne runs both the issuer and the research store.
- **Redemption.** Each extract carries exactly one unspent token in `extract_token`. The store accepts the extract only if the token verifies under a current issuer key and is not on its spent list, then adds it to the list. An extract with no token, a bad token or a spent one is refused. The store learns nothing else from the token.
- **Issuance.** A device proves it is genuine to the issuer only when it collects tokens, never with an extract. **Every subscribed device collects the same number of tokens on the same schedule, whether or not it takes part in any study, and the request names no study**, so issuance does not reveal who is active in research or in which study. A device holds its batch and spends tokens later, so the time a token is spent does not point back to its issuance.
- **What a device shows the issuer: the helmet's own attestation key, relayed by the app** (the user, 2026-12-11,
  `OI-PRIV-74`; brief `docs/human-input/np-fw-anon-001-engine-placement.md`). The app passes the issuer's challenge to a
  connected helmet over the encrypted link (`CLAUDE.md` §23). The helmet signs it with a key it holds for this purpose
  alone, and the app sends that signature with its blinded request. **It is never the helmet's key of `OI-PRIV-106`
  (4)**, which signs the recall record and the helmet's SHDR records and whose public key the factory lists against the
  serial, so issuance cannot be joined to the serial or the [warranty registration](GLOSSARY.md#warranty-registration). Platform app attestation was not
  chosen: Windows and the browser have none, and an install on either can be current for research
  (`docs/reference/data-architecture-detail.md` §5.3 step 1a).
- **Transport.** Issuance and redemption both go through the [Oblivious HTTP](GLOSSARY.md#ohttp) relay (`NP-INFRA-001` §3.3b; `OI-PRIV-69`: every device-to-NeurOne research call takes it).
- **What it limits.** A party without a genuine device gets no tokens, and the batch size caps how many extracts one device can send per period. Duplicate prevention for an honest device stays on the device (`OI-PRIV-68`, `OI-PRIV-70`); the token adds none and needs none.
- **What it links.** Nothing: no two extracts can be joined through their tokens, within a study or across studies. A study that declared tracking (`OI-PRIV-70`) links a person's releases through its own per-study identifier, never through the token.
- **Code.** Blind-signature code is cryptographic: it is written once in `common/npps-core` (`CLAUDE.md` §22), and any crate it uses is checked for its licence and joins `NP-SOUP-RUST-001`.

**Not yet decided or built (`OI-PRIV-74`):** the batch size and period, the issuer's key rotation and how a device learns the current key, whether a token is bound to the extract it travels with, ~~what the device presents to the issuer to show it is genuine (the hub's own key, or the phone platform's app attestation, which depends on whether the extract is made in the hub, as §2 says, or in the app, as `CLAUDE.md` §5.3 says)~~ **the helmet attestation key** (ruled above at Rev 6; still open: its provisioning at manufacture, the certificate the issuer trusts, its revocation, whether the issuer can recognise one helmet from one request to the next, what the issuer learns when one helmet collects for several apps, as a clinic's does, how the per-period cap counts then, and how the fixed schedule works when an app can collect only while a helmet is connected), the issuer and spent-list service in `NP-INFRA-001`, and the requirement rows and tests. Nothing in this section is built.

---

## 8. Privacy Budget Governance

### 8.1 Per-person budget tracking

The engine tracks cumulative privacy budget spent per study across all sessions. **Class (`OI-PRIV-07`, the principal, 2026-11-20): the budget record names a study and is therefore UHDR. It is never copied to SHDR.** It is kept with the person's UHDR in the app, under the presence gate; until Rev 6 it was a per-device record in the hub's Config partition.

```c
/* Per-study budget record, kept with the person's UHDR in the app */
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
2. Zeroes the person's budget record for that study (in the hub's Config partition until Rev 6)
3. ~~Issues `NP_ANON_CONSENT_WITHDRAWN` SHDR event (no study content — flag only)~~ **Retired 2026-11-20 (`OI-PRIV-07`, the principal):** under the device-linked token the flag still says the wearer had consented to research and then withdrew, so no SHDR event is issued. The withdrawal is recorded in the UHDR audit trail only (`REQ-CONSENT-24`).

Per the research architecture, this makes future data flows impossible. Already-transmitted extracts cannot be recalled (disclosed at L3 consent and per-project invitation).

---

## 9. FAI Requirements

| [FAI](GLOSSARY.md#fai) ID | Test | Requirement | Method |
|---|---|---|---|
| FAI-ANON-01 | k-anonymity enforcement | All output groups have ≥ k_min records | Generate 500 synthetic UHDR records; run engine with k_min=10; verify no group <10 in output |
| FAI-ANON-02 | l-diversity enforcement | All groups have ≥ l_min distinct values per sensitive attribute | Construct test dataset with known diversity distribution; verify suppression of non-diverse groups |
| FAI-ANON-03 | Differential privacy budget | ε_spent ≤ ε_total after extraction | Run extraction with 10 numeric elements at ε=1.0; verify budget record shows ε_spent ≤ 1.0 |
| FAI-ANON-04 | DP noise calibration | Empirical sensitivity matches theoretical | Run 10,000 trials; measure empirical L1 sensitivity; verify within 5% of Δ/ε_f |
| FAI-ANON-05 | Raw waveform prohibition | No raw EEG waveform bytes in output | Descriptor requesting raw EEG field is rejected; the engine returns NP_ERR_ELEMENT_PROHIBITED |
| FAI-ANON-06 | Date rounding enforcement | No timestamp finer than 1-week resolution in output | All week_ordinal values align to [ISO](GLOSSARY.md#iso) week boundaries; no day/hour/minute granularity |
| FAI-ANON-07 | Output encryption | Researcher private key required to read records | Attempt decrypt without private key; verify failure |
| FAI-ANON-08 | Consent withdrawal | No extract generated after withdrawal | Withdraw consent; attempt extraction; verify NP_ANON_CONSENT_WITHDRAWN and no extract |
| FAI-ANON-09 | Adversarial re-identification | Attempt to re-identify known synthetic individual | Apply known-background-knowledge attack; verify failure with ≥95% confidence |

FAI-ANON-09 uses synthetic test data with known ground truth. The adversarial attack combines the extract with a synthetic "public dataset" containing 1,000 records with overlapping quasi-identifiers. The test passes if the target individual cannot be identified with probability > 0.05 (i.e., at most 1 in 20 re-identification attempts succeeds). This test requires the external DP reviewer (STEP-11/31).

Since Rev 6 these are tests of the engine in `common/npps-core`, under `NP-SW-001` ([SW-03](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04)) and [IEC](GLOSSARY.md#iec)
62304, not firmware tests.

---

## 10. Open Items

| OI-ID | Description | Blocking for |
|---|---|---|
| OI-ANON-01 | External DP reviewer sign-off on ε=1.0 and Δ values (per element) | FAI-ANON-04, FAI-ANON-09; STEP-11 completion |
| ~~OI-ANON-02~~ | ~~TRNG health test integration with SNVS entropy source on i.MX RT1062~~ **Retired (Rev 6):** the engine runs in the app and takes its random bytes from the platform (§6.4), so the hub's TRNG has no part in research | — |
| OI-ANON-03 | study_public_key scheme selection — NaCl box vs AES-256-GCM+[ECDH](GLOSSARY.md#ecdh) | Output format finalisation |
| ~~OI-ANON-04~~ | ~~age_decile collection in app onboarding — voluntary bracket, no DOB~~ **Retired (Rev 4):** `age_decile` is retired (§3.2); the app collects no age, and none is asked for | — |
| OI-ANON-05 | Expert Determination certification template (NP-ANON-CERT) finalised | STEP-32; [IRB](GLOSSARY.md#irb) protocol approval |
| OI-ANON-06 | **The extract's form per shared element, and the descriptor schema** (raised Rev 4, from aligning §3.2 with the app). (1) The extract record (§7.1) still holds the retired derived features; it is rewritten to the shared elements of §3.2, with the bound and sensitivity of each permitted numeric element (session duration and [neurofeedback](GLOSSARY.md#neurofeedback) scores have none yet) and a defined form for outcome logs, which are not built. (2) No shared element names a derived EEG or HRV feature (the band-power ratios, per-session RMSSD and coherence), so no study can ask for one; whether to add research elements to `uhdr-elements.json` is a decision, because that table is also the clinician element table and the consent screens' list (`CLAUDE.md` §6.1, §17). (3) `NP-STUDY-DESCRIPTOR-V2` (`NP-SW-PORTAL-API-001` §4a) carries no `l_min`, `epsilon_total`, `delta`, quasi-identifiers, sensitive attributes or sensitivities, which §3.1, §5 and §6 rely on; the two schemas are brought together, or this engine takes its own fixed values (as suppression is the device's own rule, `CLAUDE.md` §5.3). (4) §5.2's quasi-identifiers lose `age_decile`; `session_count_tier` remains | First build of the engine (a firmware build until Rev 6); any extract |
| ~~OI-ANON-07~~ | ✅ **CLOSED Rev 8 (2026-12-12): the hub's research module is removed.** `firmware/anon/` is deleted, with its host tests (`np_anon_tests`), its build and CI wiring (`firmware/CMakeLists.txt`, the application's link list, the platform's include path, the Class B relevance list, the host-test counts, partition and floors) and its five platform seams: the four trapped ones (`NP_SW02_PLATFORM_SYMBOL_COUNT` 124 → 120; their simulator route rows) and the driven TRNG seam. **The other Scratch user:** [OTA](GLOSSARY.md#ota) staging (`np_ota_verify_scratch()`, the path [USB DFU](GLOSSARY.md#dfu) shares) uses the Scratch partition and none of the module. The bootloader's every-boot erase (`EMMC-SCR-01`, `zero_scratch_partition()`) serves it and stays. **The bootloader:** its `NP_SNVS_ANON_IN_PROGRESS` check (`NP-FW-EMMC-002` §D.6) was reached only by the module's flag, so it is removed with the two macros, and nothing writes or reads `SNVS_LPGPR2` now. `REQ-SW02-01` is retired in place (`NP-SW-001` §5.2.2). `NP-FW-EMMC-002` §D is retired, and `ECR-EMMC-003`, raised there, retires `NP-FW-EMMC-001` §15 and the §10 and §16 lines that rest on it. The citation of `np_anon_pipeline.h` in `docs/reference/data-architecture-detail.md` §5.1 now names the engine (§2). Original text: ~~**Retire the hub's research module** (raised Rev 6, from the user's ruling of 2026-12-11 that the engine runs in the app). `firmware/anon/` (the Scratch encryption and the atomic orchestrator; `REQ-SW02-01`; `NP-FW-EMMC-002` §D) was built for the hub engine. It is linked into the application and called by nothing. Remove it, or keep only what another Scratch user needs, and with it: retire `REQ-SW02-01` in place (`CLAUDE.md` §18); retire `NP-FW-EMMC-002` §D's research use; raise an [ECR](GLOSSARY.md#ecr) for `NP-FW-EMMC-001` §15, a `.docx` (`OI-CONV-04`); and move the citation of `np_anon_pipeline.h` in `docs/reference/data-architecture-detail.md` §5.1 to the engine. Check first what the bootloader's Scratch handling relies on (`NP_SNVS_ANON_IN_PROGRESS`, `EMMC-SCR-01`)~~ | — |
| OI-ANON-08 | **The Laplace sampler** (raised Rev 6). §6.2's inverse-CDF formula, sampled in floating point, breaks differential privacy (I. Mironov, ACM CCS 2012). Choose a sampler without the flaw with the reviewer of `OI-ANON-01` (the snapping mechanism, or a discrete Laplace or Gaussian mechanism; the OpenDP library, Rust under the [MIT licence](GLOSSARY.md#mit-licence), has them, and would join `NP-SOUP-RUST-001` under `CLAUDE.md` §22), and state it in §6.2 | FAI-ANON-04; any extract |
| ~~OI-ANON-AES-01..05~~ | ✅ **CLOSED Rev 8 (2026-12-12) with `OI-ANON-07`. This row is written at their closure, because only the removed code defined them.** They were the target platform seams of the Scratch encryption (`NP-FW-EMMC-002` §D), labelled in comments in `firmware/anon/`: 01 the TRNG (`np_anon_hal_trng_generate`; its label went when the seam was driven, 2026-12-03, `OI-RESET-04`), 02 the AES-256-CTR transform (`np_anon_hal_aes_ctr_crypt`), 03 to 05 the Scratch write, read and SANITIZE (`np_anon_hal_emmc_write_scratch`, `_read_scratch`, `_sanitize_scratch`). All five left the platform contract with the module (`NP-SW-CI-001` §4.8.11), so none will be built, and the CTR keystream reuse on a rewrite that `OI-PRIV-41` point (8) filed under 02 went with them. The IDs stay cited by `NP-PRIV-ANALYSIS-004` and the open-items page, so they keep this row (`NP-CONV-001` §6). | — |

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 2 | 2026-11-21 | NeurOne Firmware Engineering | **§8.1: the per-study budget record is UHDR and never copied to SHDR; §8.2: the `NP_ANON_CONSENT_WITHDRAWN` SHDR event is retired (`OI-PRIV-07`, the principal, 2026-11-20).** |
| 3 | 2026-11-23 | NeurOne Firmware Engineering | **§7.2: `device_warranty_token` and `device_signature` removed from the extract envelope, which now carries one `extract_token`; §7.3 added: the anonymous-token rules for proof of origin (the principal, 2026-11-23, `OI-PRIV-74` Q1 yes, Q2 A; GitHub #1025).** |
| 4 | 2026-12-01 | NeurOne Software Engineering | **§3.1, §3.2, §5.2, §10: an element is named by its `wireName` in `uhdr-elements.json`, the signed descriptor's vocabulary; §3.2 is one table of the eleven shared elements (five prohibited: EEG waveforms, PPG optical signal, HRV time series, eye-state log, closed-loop adaptation events), the derived feature IDs retired in place, `age_decile` retired (the app collects no age, `OI-ANON-04` retired); new `OI-ANON-06` for the extract's form per element, derived EEG and HRV features, and the descriptor schema.** |
| 5 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 6 | 2026-12-12 | NeurOne Software Engineering | **§1, §2: the engine runs in the app, written once in Rust in `common/npps-core` (`NP-SW-001` `SW03-M03`), in memory and with the person present, not on the i.MX RT1062 (the user, 2026-12-11; brief `docs/human-input/np-fw-anon-001-engine-placement.md`); the title, class (SW-03 Class B) and parent (`NP-SW-001`) follow, and the hub pipeline is kept struck for the record. §5.1: the 2,000-record Scratch bound is retired. §5.3: suppression is written to no SHDR (`OI-PRIV-07`; `REQ-SHDR-03` (c)). §6.2: the formula defines the distribution, and the sampler is `OI-ANON-08`; §6.4: the random bytes come from the app. §7.3: a device shows the token issuer the helmet's own attestation key, relayed by the app, never the `OI-PRIV-106` (4) key (`OI-PRIV-74`). §8: the budget record is kept with the person's UHDR in the app. §9: the FAI tests are tests of the engine. §10: `OI-ANON-02` retired; `OI-ANON-07` (retire the hub's research module) and `OI-ANON-08` (the Laplace sampler) raised. The element table, date rounding, k, l, ε, the extract and its envelope are unchanged.** |
| 7 | 2026-12-12 | NeurOne Software Engineering | **§5.3 and §7.1: the suppressed-group count is 32 bits wherever the run keeps it, and the extract record's `session_count` is `uint32_t` (the principal, 2026-12-11; both were 16-bit).** |
| 8 | 2026-12-12 | NeurOne Software Engineering | **§1, §10: OI-ANON-07 closed. firmware/anon/ is removed with its tests, its build and CI wiring and its five platform seams, and so is the bootloader's anonymisation recovery step; the Scratch partition stays for OTA staging. OI-ANON-AES-01..05, the removed seams, get a closed row, since only the removed code defined them and records still cite them.** |
| 9 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |

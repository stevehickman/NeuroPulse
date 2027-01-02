# sLORETA-Guided HD-tDCS Firmware Specification

**Project:** NeurOne

**Document:** NP-FW-HD-001

**Revision:** 17

**Date:** 2027-01-02

**Status:** BASELINED

**Effective Date:** 2026-05-11

**Author:** Steve Hickman (CEO, interim Quality authority)

**Approved By:** Steve Hickman, CEO

**References:** [CLAUDE.md](../CLAUDE.md) §3 T2 additions (sLORETA-guided HD-tDCS)

**Related Issues:** GitHub Issue #23; GitHub Issue #343 (§12 FAI serial disposition)

**Gate:** NP-COORD-001 G3-07

**IEC 62304 Class:** SW-02 Class B (main processor)

**Supersedes:** —

**Change Summary:** Rev 6 (2026-09-14) — **§12 no longer claims to be a document that does not exist.** Rev 5 and earlier opened §12 with *"Test specification: NP-FAI-HD-001 Rev 1"*; that serial had never been written, and `tests/np_hd_fai_tests.c` printed it as its own header. GitHub #343 / `NP-FAI-001` §2.1 retire it — §12 **is** the test specification — and the test binary now names `NP-FW-HD-001` §12.1/§12.3/§12.4 instead. Records that the bench limbs still have **no** nameable artifact checklist, because the T2 electrode cap has no artifact-register row (`OI-ART-08`, `OI-FAI-06`). **No algorithm, constant, montage, safety limit, criterion or item number changed.** Rev 5 (2026-09-09) — **§6.4's map has a controlled hardware source of truth.** `NP-HW-TCAP-001` Rev 1 §3 now specifies the electrode-to-driver-channel map (`REQ-TCAP-02`), closing `OI-TACS-02` half (i); `k_driver_channel[]` implements it rather than being it, and CI diffs the two (`scripts/check-tcap-map.ts`). §6.4 also now carries a pointer to `NP-HW-TCAP-001` §4.2, which found the 2 mA / 6.0 A/m² / 40 µC/cm² limits mutually unsatisfiable on a 3.5 mm electrode (`OI-TCAP-01`). **No algorithm, constant, montage or safety limit changed in this document.** Rev 4 (2026-09-08) — **the sLORETA buffers are on-chip; there is no external SDRAM.** NP-SW-CI-001 §4.13 closed OI-SWCI-46 by measuring that this document's entire ≈215 KB "LPSDR4" budget fits on-chip (312,716 B free in the staging region alone, plus ~439 KB of unallocated established DTCM) and that no SDRAM part exists in any BOM. §11's LPSDR4 rows become `.bss` rows and §3.2/§5.1 stop naming LPSDR4. No algorithm, constant or safety limit changed. **Numbered 4, not 3:** the header read `Revision: 2` while §15 already carried a Rev 3 row (the FAI-HD01-F coverage fix, added by #270, which bumped the history and not the header). §15 is the record that was right; the header was one behind and is corrected here rather than absorbed.

**Parent Document:** NP-SW-001

---

## 1. Scope

This document specifies the firmware implementation of sLORETA-guided [HD-tDCS](GLOSSARY.md#hd-tdcs) for the [NeurOne Pro](GLOSSARY.md#t2) (T2) platform. The feature encompasses:

- Real-time [sLORETA](GLOSSARY.md#sloreta) cortical source localization from 21-ch [qEEG](GLOSSARY.md#qeeg) resting-state data
- Automatic [MNI](GLOSSARY.md#mni) target → T2 cap electrode mapping
- 4×1 ring montage configuration with independent per-channel current control
- HD-tDCS stimulation delivery via the 21-ch [tACS](GLOSSARY.md#tacs) driver
- Concurrent [EEG](GLOSSARY.md#eeg) recording during stimulation with artifact suppression
- Safety limit enforcement by the [STM32G071](GLOSSARY.md#stm32g071) [safety MCU](GLOSSARY.md#safety-mcu)

**Not in scope:** sLORETA weight matrix computation (precomputed offline by app/PC using standard sLORETA toolbox); tACS driver IC firmware (platform [HAL](GLOSSARY.md#hal) layer).

---

## 2. Clinical Context

### 2.1 sLORETA-guided HD-tDCS workflow

| Step | Location | Description |
|------|----------|-------------|
| 1 | Device | 21-ch qEEG resting-state acquisition (2 min, eyes closed) |
| 2 | Device | sLORETA computes cortical source power map (real-time or post-session) |
| 3 | App | Identifies target region (e.g., [DLPFC](GLOSSARY.md#dlpfc) hypoactivity, ACC hyperactivation) |
| 4 | Firmware | Maps MNI target to nearest T2 cap electrode; configures 4×1 ring |
| 5 | Device | Delivers personalised HD-tDCS session with concurrent EEG |

### 2.2 Clinical evidence base

| Study | Relevance |
|-------|-----------|
| Jog/UCLA 2025 (n=71, JAMA Network Open) | MRI-guided HD-tDCS: significant depression improvement + gray matter changes |
| BRIGhTMIND 2024 (n=255, [RCT](GLOSSARY.md#rct)): [Morriss et al., Nat Med 2024;30:403-413](https://doi.org/10.1038/s41591-023-02764-z), PubMed 38228914 | Magnetic stimulation, not HD-tDCS, in treatment-resistant depression. Connectivity-guided [iTBS](GLOSSARY.md#itbs) against [rTMS](GLOSSARY.md#rtms) at F3, both guided by [MRI](GLOSSARY.md#mri): **no difference between the arms over 26 weeks** (adjusted mean −0.31, 95 % CI −1.87 to 1.24, P = 0.689) |
| Bikson lab 2016 (J Neural Eng) | 4×1 ring safety analysis: Ag/AgCl 3.5 mm electrodes, 2 mA, no adverse events |

**BRIGhTMIND is no reason for a personalised target.** This table used to give it as showing that personalised targeting outperforms a fixed F3 montage. It did not show that, so this reason for §2.1 falls away. Whether other evidence supports a target found for each person, and what follows for the feature, is open for Clinical (`OI-CLIN-04`).

### 2.3 Spatial focality claim

4×1 ring montage provides ~3–5× spatial focality improvement vs standard 2-electrode [tDCS](GLOSSARY.md#tdcs), quantified as [FWHM](GLOSSARY.md#fwhm) of cortical electric field. Typical 4×1 FWHM: ~1.5 cm at 10 mm depth in MRI-derived head models (Datta et al. 2009, Edwards et al. 2013). Hardware FAI-HD03 measures this in saline phantom (see §12).

**Depth limit of this claim.** The figure above is quoted at 10 mm depth and is a claim about *cortical surface* targets, which sit 11–29 mm from their nearest cap electrode (§4.3). It does not extend to structures on the medial wall. ACC at (0, 28, 28) is **47.1 mm** from Fz, its nearest electrode on the 21-ch cap, and ~37.9 mm from Fpz — the closest any 10-10 scalp position reaches. No electrode placement makes ACC focally reachable, so this is a property of head geometry, not of the cap or the selection algorithm.

Targets are therefore classified `NP_HD_TARGET_DEPTH_SURFACE` or `NP_HD_TARGET_DEPTH_DEEP` (`np_hd_clinical_target_depth()`). A 4×1 over a DEEP target delivers **indirect network modulation, not focal stimulation of the structure**, and must not be presented to a clinician as the latter. Deep targets remain fully valid *sLORETA source-localization* targets — sLORETA resolves deep sources — and the two roles must not be conflated: locating an abnormality at ACC does not imply the anode can be placed to reach it.

---

## 3. Configuration Constants (`np_hd_config.h`)

### 3.1 EEG acquisition

| Constant | Value | Description |
|----------|-------|-------------|
| `NP_HD_EEG_CHANNELS` | 21 | T2 qEEG cap channels |
| `NP_EEG_SAMPLE_RATE_HZ` | 500 | ADS1299 sample rate |
| `NP_HD_RESTING_DURATION_S` | 120 | 2-min resting-state window |

### 3.2 sLORETA source model

| Constant | Value | Description |
|----------|-------|-------------|
| `NP_HD_SLORETA_N_VOXELS` | 2447 | Cortical mesh voxels, 7 mm MNI grid |
| `NP_HD_WEIGHT_MATRIX_BYTES` | 205,548 B | Precomputed W, on-chip `.bss` (NP-SW-CI-001 §4.13) |
| `NP_HD_SLORETA_FFT_SIZE` | 1024 | Welch window (2.048 s at 500 Hz) |
| `NP_HD_SLORETA_EPOCHS` | 64 | Epochs for covariance accumulation |

### 3.3 Safety limits (CLAUDE.md §3 T2 / Bikson lab 2016)

| Constant | Value | Description |
|----------|-------|-------------|
| `NP_HD_MAX_CURRENT_UA` | 2000 µA | Per-electrode limit; safety MCU HW |
| `NP_HD_MAX_CHARGE_DENSITY_UC_CM2` | 40 µC/cm² | Per-phase [charge density](GLOSSARY.md#charge-density), for the [charge-balanced](GLOSSARY.md#charge-balanced-biphasic) waveforms the cap also carries (clinical tACS). **Not the HD-tDCS ceiling**: HD-tDCS is DC |
| `NP_HD_MAX_ELECTRODE_DENSITY_A_M2` | 6 A/m² | Tissue current density limit |
| `NP_HD_RAMP_DURATION_S` | 30 s | Current ramp up and down |
| `NP_HD_MAX_IMPEDANCE_KOHM` | 10 kΩ | Pre-stimulation check threshold |
| `NP_HD_MAX_CHARGE_PER_PHASE_UC` | 3.85 µC | `NP_HD_MAX_CHARGE_DENSITY_UC_CM2` × `NP_HD_ELECTRODE_AREA_CM2`, computed (Rev 11; it was the literal 3.85). Charge-balanced waveforms only |
| `NP_CHARGE_DC_LIMIT_MC_CM2` | 150 mC/cm² | **The HD-tDCS ceiling**: DC, per session, per electrode (`CLAUDE.md` §3). `TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2` in `common/npps/constants.json`, generated into `np_safety_mcu_constants.h`, the header the safety MCU compiles too, so both processors compile one figure. Until Rev 14 the safety MCU wrote its own copy under this name, and this module read the generated figure as `NP_TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2` |
| `NP_HD_SESSION_CHARGE_LIMIT_NC` | 14,400,000 nC | `NP_CHARGE_DC_LIMIT_MC_CM2` × 1000 × `NP_HD_ELECTRODE_AREA_MCM2`, computed (§7.4) |
| `NP_HD_CHARGE_TRIP_PERCENT` | 95 % | The software check's trip point (§7.4). No derivation (`UC-381`); whether any margin is kept is `OI-FMEA-08` |

### 3.4 Electrode geometry

Ag/AgCl sintered 3.5 mm diameter dual-rated electrodes (simultaneous EEG + tDCS):

| Constant | Value |
|----------|-------|
| `NP_HD_ELECTRODE_DIAM_MM` | 3.5 mm |
| `NP_HD_ELECTRODE_AREA_CM2` | 0.0962 cm² |
| `NP_HD_ELECTRODE_AREA_M2` | 9.621 × 10⁻⁶ m² |
| `NP_HD_ELECTRODE_AREA_MCM2` | 96 milli-cm², floored, as the hub declares it to the safety MCU |

---

## 4. Type Definitions (`np_hd_types.h`)

### 4.1 `np_hd_electrode_t`

21-channel enum matching T2 qEEG cap physical wiring:

```
Fp1(0) Fp2(1) F7(2) F3(3) Fz(4) F4(5) F8(6) FC3(7) FC4(8) T7(9)
C3(10) Cz(11) C4(12) T8(13) P7(14) P3(15) Pz(16) P4(17) P8(18) O1(19) O2(20)
```

### 4.2 `np_hd_montage_type_t`

| Value | Description |
|-------|-------------|
| `NP_HD_MONTAGE_RING_4X1` | 4×1 ring (primary, most focal, ~1.5 cm FWHM) |
| `NP_HD_MONTAGE_BILATERAL_4X1` | Dual hemisphere simultaneous |
| `NP_HD_MONTAGE_STANDARD_2E` | Standard 2-electrode T1-compatible fallback |

### 4.3 `np_hd_clinical_target_t`

| Target | MNI (x, y, z) | Clinical use |
|--------|---------------|--------------|
| `DLPFC_L` | (-46, 36, 20) | Depression, executive function |
| `DLPFC_R` | (46, 36, 20) | Depression bilateral, working memory |
| `VLPFC_L` | (-51, 15, 0) | Language, mood |
| `ACC` | (0, 28, 28) | Anxiety, anterior cingulate — **DEEP** (47.1 mm from Fz; indirect modulation only, see §2.3) |
| `MPFC` | (0, 52, 6) | Default mode network |
| `M1_L` | (-37, -21, 58) | Motor rehabilitation ([TMS](GLOSSARY.md#tms) targeting, FC3) |
| `M1_R` | (37, -21, 58) | Motor rehabilitation (TMS targeting, FC4) |
| `CUSTOM` | App-supplied | Arbitrary MNI from sLORETA peak |

### 4.4 Session workflow stages (`np_hd_stage_t`)

```
IDLE → EEG_ACQUIRE → SLORETA → MONTAGE → STIMULATION → COMPLETE
                                         ↓
                                       ABORTED
```

---

## 5. sLORETA Source Imaging (`np_sloreta.c`)

### 5.1 Algorithm

**Offline (app/PC — not on device):**

Precompute scalar weight matrix W (N_voxels × 21) from the sLORETA inverse solution:

```
T = (K K^T + λ² H)^{-1} K · W_norm^{-1}
```

Where:
- `K` = lead field matrix (21 × N_voxels), computed from BEM forward model on MNI152 head
- `H` = graph Laplacian regularizer of cortical surface mesh
- `λ²` = regularization parameter (standard sLORETA: λ² = 0.05 × trace(K K^T)/N_ch)
- `W_norm` = diagonal normalization matrix ensuring zero localization bias

Dominant dipole orientation per voxel pre-selected; result is a scalar W row per voxel.  
Stored in Config partition as a 205,548 B binary blob; loaded into on-chip RAM at session start.
This said "LPSDR4" until Rev 4: there is no external [SDRAM](GLOSSARY.md#sdram) on this device and the matrix does not
need one (NP-SW-CI-001 §4.13, closes OI-SWCI-46). Nothing allocates it yet — the loader does not
exist — and when it does it is an ordinary static in `.bss` unless a bench measurement earns it [DTCM](GLOSSARY.md#tcm)
under NP-SW-CI-001 §4.12.3.

**On-device runtime:**

```
Step 1: Accumulate 64 epochs of mean-subtracted EEG covariance
        C = (1/N) Σ x_i x_i^T   [21×21 symmetric matrix, SRAM: 1.8 KB]

Step 2: For each voxel v:
        P[v] = W_v^T · C · W_v  [scalar quadratic form]
        W_v = row v of weight matrix (21-vector)
        [2447 voxels × 441 mults ≈ 1.1M flops → <20 ms on Cortex-M7 @ 600 MHz]

Step 3: Peak detection: argmax(P[v]) → peak voxel → MNI lookup
        Exact ties resolve to the LOWEST voxel index (see §5.2)

Step 4: Band power at the peak voxel from the per-band cross-spectral
        covariances accumulated in parallel with C (§5.3).  Independent of
        steps 1-3: a band-power failure leaves the peak result intact.
```

### 5.2 Covariance accumulation

Welford-style running mean across epochs. Each epoch is a 1024-sample block at 500 Hz (2.048 s), with the per-channel epoch mean subtracted. Covariance updated as:

```
C_n = (1 - 1/n) × C_{n-1} + (1/n) × x_epoch x_epoch^T / n_samples
```

The blend is applied **once per epoch**, not once per sample. Applying it inside the sample loop turns it into a geometric decay of rate (1 − 1/n) per sample, which annihilates all but the last few samples of a 1024-sample epoch and reports the whole map low by ~1/N. FAI-HD01's absolute-magnitude assertion and FAI-HD01-D's estimator-variance floor exist to pin this.

**Peak tie-breaking (step 3) is specified, not incidental.** The argmax uses a strict `>` against a `peak_val` seeded from `P[0]`, so on an exact tie the **lowest voxel index** wins. Two tied voxels are two different scalp targets and the peak drives montage selection, so the outcome cannot be left to whichever candidate the comparison happens to visit last. Lowest index is chosen because it makes the result depend only on voxel ordering in the weight matrix, which is fixed at build time and reproducible across runs and revisions. FAI-HD01-F4 (§12.1) pins this, so a refactor to `>=` — which would silently select the highest tied index — fails in CI.

**This broadband covariance is deliberately unwindowed.** A window would scale the variance estimate by the window power factor U (0.375 for Hann) and bias every source-power value low by that factor for no benefit — windowing is a spectral-leakage control, and this accumulator produces no spectrum. Hann windowing applies only to the band-power path in §5.3, which does produce one. The two accumulators run over the same epochs and the same mean-subtracted samples, but are otherwise independent; neither can perturb the other.

### 5.3 Band power decomposition

`np_sloreta_band_power()` returns source power in each of delta / theta / alpha / beta at a specified voxel, computed from a **per-band cross-spectral covariance** accumulated alongside the broadband one.

**Per epoch** (`sloreta_accumulate_spectra()`), for each of the 21 channels:

1. Subtract the epoch mean, apply a **periodic Hann window** (denominator N, not N−1 — the periodic form places a bin-centred tone in exactly three bins with no sidelobe leakage).
2. Run a 1024-point radix-2 DIT [FFT](GLOSSARY.md#fft) (precomputed twiddle table; the per-butterfly complex recurrence used elsewhere in the codebase compounds float32 rotation error across 512 steps in the final stage).
3. Retain only bins `NP_HD_BAND_BIN_LO … NP_HD_BAND_BIN_HI` (1…61, i.e. 0.49–29.8 Hz) — 10 KB of scratch rather than the 168 KB a full 21 × 1024 complex spectrum would need.

Then, for each band *b* and each channel pair (i, j):

```
C_b[i][j] = (2 / (N² · U)) · Σ_{k ∈ band b} Re( X_i[k] · conj(X_j[k]) )
```

where `U = (1/N)·Σ w[n]²` is the window power (computed numerically at init, not hardcoded) and the factor 2 accounts for summing positive frequencies only. `C_b` is folded into a running across-epoch mean with the same once-per-epoch blend as §5.2.

Band power at a voxel is then the same scalar quadratic form evaluated against the band's matrix:

```
P_b[v] = W_v^T · C_b · W_v
```

Each band is an independent measurement over a disjoint bin set. Nothing in this path reads the broadband source-power map from §5.1.

**Properties.** Each `P_b[v]` equals `|W_v · X[k]|²` summed over the band's bins, so it is non-negative by construction. For a coherent tone of amplitude A lying inside one band, that band evaluates to exactly A²/2 — the tone's variance — so the four bands sum to the in-band portion of the time-domain variance from §5.2. FAI-HD01-E asserts both identities.

**Bin extents are declared once**, in `np_hd_config.h`. `np_sloreta.c` iterates each band over its own `[lo, hi]` range, so bands may be re-cut with gaps or overlaps with no code change; `_Static_assert`s enforce that every band lies inside the retained span, above DC and below Nyquist.

#### 5.3.1 Limitations — what this output is and is not

Stated explicitly because §2.1 step 3 uses band output to characterise hypo-/hyperactivation (e.g. high frontal theta → DLPFC_L), and that is a clinical reading.

| | |
|---|---|
| **Units** | Source-space, **not** absolute cortical µV²/Hz. The value carries the scalp signal's µV² scale through the weight matrix W, so its absolute magnitude depends on how W was normalised offline (§5.1). **Ratios** — between bands at one voxel, and between voxels within one band — are the defensible readings. A raw magnitude must not be compared across devices, cap montages, or W revisions. |
| **Band edges** | A Hann-windowed tone occupies three bins, so a component within one bin (0.49 Hz) of a band edge contributes to the neighbouring band. Band boundaries are soft at that scale; a "theta vs alpha" distinction at 7.8–8.3 Hz is not resolvable by this method. |
| **Frequency span** | 0.49–29.8 Hz only. No gamma band is defined for this module. Activity above 29.8 Hz is not represented in any returned value and is **not** folded into beta. |
| **Spectral resolution** | 0.4883 Hz/bin, fixed by 1024 points at 500 Hz. Delta spans only 8 bins, so delta estimates carry the fewest degrees of freedom of the four. |
| **Availability** | Requires at least one full 1024-sample epoch. A short epoch still feeds the broadband covariance but is **skipped** here rather than zero-padded, because padding would rescale the spectrum and bias every band low. Until then the call returns `NP_HD_ERR_NOT_READY` with `valid == false` and all values zeroed. |
| **Validity** | Consumers **must** check `np_hd_band_power_t.valid`. A zeroed struct means "not measured", never "no activity in this band". |
| **Not localisation** | Peak voxel selection (§5.1) uses the broadband covariance only. Band power is a descriptor of the peak once found; it does not participate in choosing it. |

> **Superseded implementation (Rev A).** Rev 1 computed the broadband quadratic form once and multiplied it by four compile-time constants derived from the bin counts of each band. Because those multipliers were constants, the four returned values were always in fixed proportion, and beta was always largest purely because it spans 35 of the 61 bins. Every possible EEG input produced the same decomposition. No FFT existed in the module. Any Rev 1 band figure appearing in an analysis, report, or submission is **not a spectral measurement** and must not be relied upon. FAI-HD01-E's cross-stimulus assertion (§12.1) is the regression guard: it cannot be satisfied by any fixed-ratio implementation, under any choice of weights.

### 5.4 API

| Function | Description |
|----------|-------------|
| `np_sloreta_init(ctx, W, mni_lut, n_voxels)` | Bind weight matrix + MNI LUT |
| `np_sloreta_reset(ctx)` | Clear covariance; prepare for new session |
| `np_sloreta_push_epoch(ctx, samples, n_samples)` | Accumulate one EEG epoch into both the broadband and per-band accumulators |
| `np_sloreta_compute_map(ctx, source_power, n)` | Compute full voxel power map |
| `np_sloreta_find_peak(ctx, power, n, result)` | Peak detection + MNI lookup (also fills `result.peak_bands`) |
| `np_sloreta_band_power(ctx, voxel, bands)` | Per-band source power at voxel (§5.3) |

`np_sloreta_band_power()` takes no source-power argument. It reads the per-band cross-spectral covariances directly; it does not partition the broadband map, and a signature implying otherwise would misrepresent the computation.

`np_sloreta_push_epoch()` is **not reentrant and not ISR-safe** — the spectral path drives 21 transforms through ~26 KB of module-static scratch. Call it from one task. At one epoch per 2.048 s the ~1.3 Mflop cost is ≈0.1 % of one core.
| `np_sloreta_epoch_count(ctx)` | Query accumulated epoch count |
| `np_sloreta_covariance_norm(ctx)` | Frobenius norm (quality indicator) |

---

## 6. Electrode Montage Selection (`np_hd_montage.c`)

### 6.1 MNI scalp coordinate table

Standard [10-20](GLOSSARY.md#10-20-system) electrode MNI scalp positions from Jurcak et al. (2007) NeuroImage:

| Electrode | MNI (x, y, z) | Electrode | MNI (x, y, z) |
|-----------|---------------|-----------|---------------|
| Fp1 | (-21, 66, 5) | Fp2 | (21, 66, 5) |
| F7 | (-51, 26, -2) | F3 | (-35, 36, 64) |
| Fz | (0, 31, 75) | F4 | (35, 36, 64) |
| F8 | (51, 26, -2) | FC3 | (-40, 14, 67) |
| FC4 | (40, 14, 67) | T7 | (-70, -17, -2) |
| C3 | (-55, 0, 67) | Cz | (0, -10, 83) |
| C4 | (55, 0, 67) | T8 | (70, -17, -2) |
| P7 | (-51, -55, -2) | P3 | (-35, -55, 64) |
| Pz | (0, -65, 75) | P4 | (35, -55, 64) |
| P8 | (51, -55, -2) | O1 | (-21, -85, 5) |
| O2 | (21, -85, 5) | | |

### 6.2 4×1 ring montage algorithm

```
1. E_center = argmin_e ||MNI_electrode[e] - MNI_target||₂   (Euclidean nearest)

2. Candidates = {all electrodes} \ {E_center}
   Sort by distance to E_center (20 candidates remain)

3. Cathodes = 4 nearest candidates to E_center
   Validate angular spread: cathodes must cover ≥ 2 quadrants
   (quadrant defined by sign of Δx, Δy relative to E_center)

4. Validate: no cathode is closer to target than E_center

5. Verify all electrodes map to distinct tACS driver channels
```

Angular spread requirement prevents pathological "all-anterior" cathode selections on boundary electrodes, ensuring the ring provides 2D focality rather than a dipole-like pattern.

### 6.3 Bilateral 4×1

Mirrors left hemisphere ring to right hemisphere by negating x-coordinate. Both hemispheres driven simultaneously from separate driver channel pairs. Independent impedance check per hemisphere.

**The mirror ring is not driven today.** `np_hd_stim_init()` builds the stimulation context from `center` and
`cathodes[]` only, into five electrode slots. `center_r` and `cathodes_r[]` are selected and validated as below and
then ignored, so a bilateral session stimulates one hemisphere. Driving both needs what this document does not yet
state: each ring's currents (the session has one prescribed `stim_current_ua`, and §7.1 gives the currents of one ring),
the session charge count over ten electrodes (§7.4), and how the safety MCU enables ten channels and checks each
hemisphere's impedance (§7.3). `OI-HD-10` (`docs/status/pending-decisions.md`) asks for them; nothing here chooses.

Because both rings are energised **simultaneously**, "separate" is an invariant over all ten electrodes together, not over each ring in isolation:

1. No electrode may appear in both rings. One Ag/AgCl pellet carries one net current; it cannot serve two independently driven rings.
2. All ten electrodes must map to distinct tACS driver channels (§6.4), across hemispheres as well as within one.

Both rings are selected against a single shared claim set (`ring_select_cathodes()` in `np_hd_montage.c`), so the invariant holds by construction; `np_hd_montage_validate()` re-checks it independently across all ten electrodes as a post-condition.

**Contention.** Where the two rings want the same electrode — in practice a midline one such as Cz, which both M1_L and M1_R rings select as a cathode — the **primary** ring keeps it and the **mirror** ring falls through to its next-nearest candidate. Primary is the ring built at the caller's target; mirror is the one built from the reflected coordinate. Priority follows provenance, not laterality. The rings are consequently not required to be geometrically symmetric; only distinct. With 21 driver channels for 10 simultaneously active electrodes, the only remaining contention is for the electrodes themselves, so the mirror ring yields only where the two rings genuinely overlap — on this cap, the midline. A target whose mirror ring still cannot be completed returns `NP_HD_ERR_MONTAGE_INVALID` rather than a ring that `np_hd_montage_validate()` would reject.

**Midline targets.** A target on x = 0 mirrors onto itself, so it has no contralateral homologue and bilateral is undefined for it — not merely contended. `np_hd_montage_select_bilateral()` returns `NP_HD_ERR_MONTAGE_INVALID`. This covers the predefined targets ACC (0, 28, 28) and [MPFC](GLOSSARY.md#mpfc) (0, 52, 6), and also near-midline targets whose mirrored coordinate resolves to the same nearest electrode. Use `NP_HD_MONTAGE_RING_4X1` for these.

### 6.4 tACS driver channel assignment

**21 driver channels, one per cap electrode, no sharing.** `k_driver_channel[]` is the identity map: electrode *i* is driven by channel *i*. Maximum 5 of 21 channels active per ring, 10 for bilateral. Distinctness is validated by `np_hd_montage_validate()`.

This supersedes a 16-channel placeholder that wrapped electrodes 16–20 back onto channels 11–15. **16 was never the binding number** — a bilateral 4×1 energises 10 electrodes, so 16 channels were always sufficient. Every observed collision came from the *mapping*, which aliased geometric neighbours (Cz↔Pz, C4↔P4, T8↔P8, P7↔O1, P3↔O2). Because a 4×1 ring draws its cathodes from the electrodes nearest its anode, aliasing neighbours guarantees collisions: C4↔P4 made the M1_R ring undeliverable, since P4 is one of C4's four nearest electrodes.

The T2 cap already carries 21 conductors — its Ag/AgCl electrodes are dual-rated for EEG recording and stimulation current (CLAUDE.md §3 T2) — so only the driver was ever 16-channel, not the harness.

**Constraint of record if sharing is ever reintroduced:** never alias two electrodes within one ring radius (~60 mm) of each other.

**`NP-HW-TCAP-001` §3 is now the controlled hardware source of truth for this map** (Rev 1, 2026-09-09, closing `OI-TACS-02` half (i)). `k_driver_channel[]` implements it and is no longer the authority: on a disagreement the firmware is wrong. `scripts/check-tcap-map.ts` diffs the two in CI — names, MNI coordinates, channels and both channel-count constants — per `NP-CONV-001` §8.

> **Read `NP-HW-TCAP-001` §4.2 before treating §7.1's current figures as permissible.** Specifying what the cap conductor must carry surfaced that `NP_HD_MAX_CURRENT_UA` (2 mA), `NP_HD_MAX_ELECTRODE_DENSITY_A_M2` (6.0 A/m²) and the 40 µC/cm² per-phase limit are mutually unsatisfiable on a 0.0962 cm² electrode — 2 mA is **34.6×** the density limit. Not a live hazard (the T2 drivers are stubs, no cap exists, the Class C interlock is independent), and not resolved there: it is `OI-TCAP-01`, an EE + Clinical decision.

---

## 7. Stimulation Delivery (`np_hd_stim.c`)

### 7.1 Current distribution

For 4×1 ring at anode current I_a:

```
I_center    = +I_a         (anode)
I_cathode_k = −I_a / 4     (each of 4 cathodes, k = 0..3)
Sum         = I_a − 4 × (I_a/4) = 0   (charge balanced at each instant)
```

The 2-electrode montage (`NP_HD_MONTAGE_STANDARD_2E`, §4.2) has one return electrode, and this section does not say what
it carries. `np_hd_stim.c` applies the ring's split to every montage, so that electrode is commanded −I_a/4 and the
commanded currents sum to +3I_a/4, not zero. What it should carry is an open question, `OI-HD-09`
(`docs/status/pending-decisions.md`); nothing here chooses an answer.

### 7.2 Ramp state machine

```
IDLE
  │  safety MCU grant received
  ▼
RAMP_UP (30 s linear: 0 → I_target)
  │  30 s elapsed
  ▼
STEADY (duration_s − 60 s)
  │  steady_end_ms reached
  ▼
RAMP_DOWN (30 s linear: I_target → 0)
  │  0 reached
  ▼
DONE

RAMP_UP, STEADY or RAMP_DOWN
  │  session charge reaches the trip point (§7.4), or the safety MCU refuses the enable
  ▼
FAULT (every channel off; held until the session aborts)
```

Tick interval: 100 ms ([FreeRTOS](GLOSSARY.md#freertos) task). Current resolution: 100 ms × (I_target / 30,000 ms) per step.

`DONE` is a completed session and `FAULT` an aborted one: `np_hd_session` records the first as complete and aborts on
the second with the stim module's reason, `NP_HD_ERR_CHARGE_LIMIT` for a charge trip and `NP_HD_ERR_SAFETY_REJECTED`
for a refused enable (`REQ-FWHD-03`, §8.2). Until Rev 15 every fault was recorded as a refusal. Until Rev 11, the fault path called `np_hd_stim_stop()`, which
set `DONE` over the `FAULT`, so both a charge trip and a refused enable reached the session as a normal end.

### 7.3 Safety MCU interaction

All stimulation [GPIO](GLOSSARY.md#gpio) are owned by the STM32G071 safety MCU (CLAUDE.md §4.2). [Main processor](GLOSSARY.md#main-processor) requests enable via [SPI](GLOSSARY.md#spi); safety MCU independently:
1. Checks [electrode impedance](GLOSSARY.md#electrode-impedance) via AC injection at 1 kHz
2. Counts the [commanded charge](GLOSSARY.md#commanded-dose) on each electrode against the DC ceiling, 150 mC/cm² per session (`np_charge_monitor.c`; HD-tDCS is DC, `CLAUDE.md` §3). The 40 µC/cm² per-phase ceiling applies when the same channel carries clinical tACS, a charge-balanced waveform
3. Monitors 200 ms heartbeat — [watchdog](GLOSSARY.md#watchdog) cutoff at 1.5 s

Safety MCU response is asynchronous; delivered to firmware via `np_hd_stim_safety_mcu_response()`. A session's replies
reach it through `np_hd_session_safety_mcu_response()`, which hands each one to `np_hd_stim_safety_mcu_response()` once;
the stim module applies it and calls the callback the session installed, which records the session's part (the mean
impedance) and returns. Until Rev 12 that callback handed the reply back to
`np_hd_session_safety_mcu_response()`, so the two called each other without end and the first reply to a session
overflowed the stack (`OI-HD-08`, closed, §10).

### 7.4 Session charge monitoring (software layer)

> **Rev 11 (2026-12-12) — the check measures the right quantity against the right ceiling.** Until this
> revision it ran in the steady phase only and took µA × ms ÷ 10⁹, which is coulombs, as µC. It then compared the
> result with the 40 µC/cm² per-phase ceiling, the class `CLAUDE.md` §3 forbids for a DC session total. The two errors
> nearly cancelled: at 1 mA the check tripped after about 61 minutes of steady phase, at about 250 times the DC
> ceiling, and its trip reached the session as a normal end (§7.2).

| ID | Requirement | Fails if not met | Traces to |
|---|---|---|---|
| `REQ-FWHD-01` | `np_hd_stim_tick()` holds each HD-tDCS session's charge under the DC ceiling of `CLAUDE.md` §3, 150 mC/cm² per session per electrode, on the area the hub declares to the safety MCU: (a) it counts the charge each electrode carries in every phase that carries current, ramps included, as current × time in nC; (b) it compares that total with the per-session DC ceiling, `NP_CHARGE_DC_LIMIT_MC_CM2` × `NP_HD_ELECTRODE_AREA_MCM2`, never with the 40 µC/cm² per-phase ceiling; (c) on reaching the trip point it turns every driver channel off at once and leaves the phase `NP_HD_STIM_FAULT`; (d) `np_hd_session` reads that phase as an abort, so the session is not recorded as complete | The Class B layer of the DC charge control is missing or measures the wrong quantity, and a session rests on the Class C interlock alone | `CLAUDE.md` §3 and §4.2 (the ceiling and its [waveform class](GLOSSARY.md#waveform-class)); `NP-DT-001` §3.2.1 and DI-SAFE-01 (its derivation); this section (the software layer). The trip point, 95 % of the ceiling, has no derivation (`UC-381`), and whether any margin is kept is `OI-FMEA-08` |

In addition to the safety MCU's enforcement (`np_charge_monitor.c`, Class C), `np_hd_stim_tick()` counts the charge
each electrode has carried this session and stops the session before it reaches the DC ceiling. HD-tDCS is DC, so its
ceiling is **per session** (`CLAUDE.md` §3), never the 40 µC/cm² per-phase ceiling of §3.3, which belongs to the
charge-balanced waveforms the cap also carries (clinical tACS).

```
charge_nc[i] += |I_i| (µA) × (now_ms − last_ms)     every tick of RAMP_UP, STEADY and RAMP_DOWN
limit_nc      = NP_CHARGE_DC_LIMIT_MC_CM2 × 1000 × NP_HD_ELECTRODE_AREA_MCM2     14,400,000 nC on 96 milli-cm²
trip_nc       = limit_nc × NP_HD_CHARGE_TRIP_PERCENT / 100                       13,680,000 nC at 95 %
density_mc_cm2 = charge_nc[0] / (1000 × NP_HD_ELECTRODE_AREA_MCM2)               np_hd_stim_charge_density_mc_cm2()
```

The driver holds the current a tick sets until the next tick, so the charge over an interval is that current times the
interval: the count is exact in integers, as the safety MCU's is. When any electrode's count reaches `trip_nc`, every
driver channel is turned off at once and the phase is left `NP_HD_STIM_FAULT` (§7.2). The ceiling is
`TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2` in `common/npps/constants.json`, generated into `np_safety_mcu_constants.h` as
`NP_CHARGE_DC_LIMIT_MC_CM2`, the header the safety MCU's charge monitor compiles too (Rev 14; it kept a
hand-written copy until then), so the two layers compare against one figure. The area is the one the hub declares to
the safety MCU, floored to whole milli-cm², so the two layers
divide by one number. This is a software belt-and-suspenders;
the safety MCU provides the primary hardware enforcement. The anode's count is the [UHDR](GLOSSARY.md#uhdr) record's `total_charge_ua_s`
(§8.2), in µC.

Parts (a) to (c) are tested on the stim module, and part (d) on a whole session whose impedance reply and enable grant
are delivered to it (`tests/np_hd_fai_tests.c`). Part (d) went untested until Rev 12, because no reply
could reach a session (`OI-HD-08`, §7.3).

**What it does to a session today.** The trip point is 13.68 mC on the 3.5 mm electrode. A 30 s ramp up carries the
charge of 15 s at the target current, so any target above 912 µA trips during the ramp up: the default 1 mA session
faults about 28.7 s in, before it reaches its current. Below that, a session completes only if I × (length − 30 s)
stays under 13.68 mC: up to about 167 s at 0.1 mA, and no length at all above about 456 µA, because the shortest
session (two ramps, 60 s) carries I × 30 s. This is the conflict `OI-CHARGE-06` records for this electrode, and the `OI-FMEA-08` brief
(§2.5) works through; it follows from the ceiling and the area, not from this check.

---

## 8. Session Orchestration (`np_hd_session.c`)

### 8.1 Stage transitions

```
Stage              Duration          Trigger to advance
─────────────────────────────────────────────────────────────────────
EEG_ACQUIRE        120 s             NP_HD_SLORETA_EPOCHS reached
SLORETA            <20 ms (compute)  np_sloreta_compute_map() returns OK
MONTAGE            User/auto select  np_hd_session_start_stim() called
STIMULATION        config.duration_s Ramp-down complete (DONE phase)
COMPLETE           —                 end_cb() called
```

### 8.2 UHDR / SHDR data routing

#### UHDR (user biology — NeurOne never holds key)

Written to UHDR partition at session end via `end_cb`. Caller commits to [eMMC](GLOSSARY.md#emmc) via AES-256-XTS write (biometric key — NP-FW-EMMC-001 Rev 1 §6).

| Field | Content | Classification rationale |
|-------|---------|--------------------------|
| `session_start_unix` | UTC epoch | Session timestamp → UHDR |
| `eeg_duration_s` | EEG window length | Derived from session → UHDR |
| `stim_duration_s` | Actual stim time | Stim behaviour → UHDR |
| `montage_type` | Ring/bilateral/standard | Electrode choice → UHDR |
| `center_electrode` | Anode electrode | Clinical target → UHDR |
| `cathode_electrodes[4]` | Cathode positions | Clinical montage → UHDR |
| `target_mni_{x,y,z}` | MNI target coordinate | Brain target → UHDR |
| `anode_current_ua` | Stimulation current | Clinical parameter → UHDR |
| `peak_source_power` | sLORETA peak value | EEG-derived → UHDR |
| `mean_impedance_kohm` | Electrode impedance | Contact quality → UHDR |
| `total_charge_ua_s` | Total delivered charge | Dose metric → UHDR |
| `abort_reason` | 0 = normal | Safety event → UHDR |

> **Rev 12 (2026-12-12) — an aborted session's record carries its charge.** Until this revision
> `np_hd_session_abort()` left `total_charge_ua_s` as `np_hd_session_create()` zeroed it, so a session that ended in a
> fault, a charge trip included, was recorded as having delivered nothing.

| ID | Requirement | Fails if not met | Traces to |
|---|---|---|---|
| `REQ-FWHD-02` | The UHDR record `np_hd_session` passes to `end_cb` carries in `total_charge_ua_s` the charge the session delivered, the anode's count of §7.4 in µC: (a) when the session completes; (b) when it aborts, the count as it stood at the abort | A session that ends in a fault leaves a record of the person's session that says no charge was delivered, when up to the trip point's 13.68 mC was | This table (`total_charge_ua_s` is the total delivered charge, and the record is written at every session's end, an abort included: `end_cb`, `np_hd_session.h`); §7.4 (the count) |

The count is the one the charge check keeps, brought up to date at each tick: an abort between ticks leaves out at
most one tick period (100 ms) of the current the last tick set. A session that ends before stimulation records zero.

> **Rev 15 (2026-12-13) — the record says what the session measured and why it ended.** Until this revision
> the session averaged all five impedance entries whatever the montage, recorded every fault as
> `NP_HD_ERR_SAFETY_REJECTED`, and on an abort counted `stim_duration_s` from the start of whichever stage it was in.

| ID | Requirement | Fails if not met | Traces to |
|---|---|---|---|
| `REQ-FWHD-03` | The UHDR record `np_hd_session` passes to `end_cb` says what the session measured and why it ended: (a) `mean_impedance_kohm` is the mean of the impedances the safety MCU reported for the montage's electrodes, and of no other entry of its reply; (b) `abort_reason` is 7 (`NP_HD_ERR_CHARGE_LIMIT`) when the §7.4 charge check stopped the session, and 4 (`NP_HD_ERR_SAFETY_REJECTED`) when the safety MCU refused the enable; (c) `stim_duration_s` is the time since the stimulation stage began when the session ends in that stage with its enable granted, as a completed session records it, and zero otherwise | A 2-electrode session's record averages three entries its montage does not use; a session stopped at the [charge ceiling](GLOSSARY.md#charge-ceiling) is recorded as one the safety MCU refused, two safety events under one code; a session that never stimulated is recorded as having stimulated | This table (`mean_impedance_kohm` is the electrode impedance, `abort_reason` the safety event, `stim_duration_s` the actual stimulation time); §7.2 and §7.4 (the two faults); `NP_HD_ERR_CHARGE_LIMIT` in `np_hd_types.h` |

The stim module keeps the reason for its `FAULT` (`fault` in `np_hd_stim_ctx_t`), and the session aborts with it. A
fault with no reason recorded still aborts, as a refusal, never with `NP_HD_OK`, which the record would read as a
normal end. The session's own 5 s stall timeout, when no enable reply arrives, is recorded as a refusal. Current flows
only once the enable is granted (§7.2), so a session refused or timed out records no stimulation time.

#### SHDR: none (Rev 7, `OI-PRIV-75` (NP-PRIV-ANALYSIS-004))

The session writes no [SHDR](GLOSSARY.md#shdr) record. It used to keep `np_hd_shdr_summary_t` "for the caller to write to SHDR", with `montage_type`, `center_electrode`, `stim_duration_s`, `anode_current_ua`, `mean_impedance_kohm`, `impedance_check_pass` and `abort_reason`. Every one of those is UHDR. The UHDR table above lists all but the pass flag, and the pass flag is the in-session impedance check's result, which [the principal](GLOSSARY.md#the-principal) ruled UHDR on 2026-11-23 (`data-architecture-detail.md` §5.1, "In-session electrode impedance check"). None of them describes the device's condition, so the struct was removed rather than reshaped. Nothing read it and no SHDR write used it, so no byte had reached SHDR.

*Retired with it:* the boundary resolution that ruled the anode electrode index SHDR ("device cap wiring position, not user brain anatomy"). The UHDR table above already classed the same field as the clinical target, and when in doubt the field is UHDR (`CLAUDE.md` §5.1).

Device faults from an HD-tDCS session reach SHDR through the hub's fault log (`NP-FW-HUB-001` §6.3), which carries the fault kind and no session data.

**What HD-tDCS does contribute to SHDR (Rev 8; the principal, 2026-11-24):** cumulative device information, as every modality does, through the hub's per-module running totals (`NP-FW-HUB-001` §6.11, `REQ-FWHUB-93`): sessions the HD-tDCS accessory was present for and the time present, sessions it was used in and the time used, and its faults per code. They are totals with no session-level detail, upserted on the helmet and seen by the fleet only in the upload's snapshot. The accessory reports no identity, so its row follows the port (`OI-FWHUB-39`).

---

## 9. Concurrent EEG During Stimulation

### 9.1 Artifact suppression

ADS1299 input MUX shorted for `NP_HD_EEG_BLANK_WINDOW_US` (200 µs) around each current ramp step to suppress the fast DC transient. Ramp steps are infrequent (one per 100 ms tick), so [duty-cycle](GLOSSARY.md#duty-cycle) loss is < 0.1%.

For tDCS DC offset: ADS1299 offset cancellation via internal [DAC](GLOSSARY.md#dac) (`CONFIG3[PDREF_BUFP]` mode). Remaining DC offset < 50 µV after settling.

### 9.2 EEG SNR specification

Target: ≥ 20 [dB](GLOSSARY.md#db) [SNR](GLOSSARY.md#snr) in alpha band (8–13 Hz) during 1 mA anode stimulation. Verified in hardware FAI-HD04 (§12.4).

---

## 10. Platform HAL Open Items

| OI | Function | Peripheral | Blocking |
|----|----------|------------|---------|
| OI-HD-01 | `platform_ads1299_start/stop()` | ADS1299 + LPSPI + [DMA](GLOSSARY.md#dma) | Integration test |
| OI-HD-02 | `platform_now_ms()` | FreeRTOS tick | Integration test |
| OI-HD-03 | `platform_driver_set_current(ch, ua)` | 21-ch tACS driver SPI | Stimulation |
| OI-HD-04 | `platform_driver_all_off()` | 21-ch tACS driver | Safety |
| OI-HD-05 | `platform_safety_mcu_request_impedance()` | STM32G071 SPI | Impedance check |
| OI-HD-06 | `platform_safety_mcu_request_enable()` | STM32G071 SPI | Stimulation start |
| OI-HD-07 | `platform_safety_mcu_disable()` | STM32G071 SPI | Stim abort |
| ~~OI-HD-08~~ | ~~`np_hd_session_safety_mcu_response()` and `stim_safety_cb()` (`np_hd_session.c`) call each other without end: the first forwards a safety MCU reply to `np_hd_stim_safety_mcu_response()`, which calls the callback the session installed, which forwards the reply to the first again. Any impedance or enable reply to a session overflows the stack. Found 2026-12-12 writing the `REQ-FWHD-01` tests, which is why part (d) is untested. Not a live hazard while the T2 drivers are stubs~~ **CLOSED 2026-12-12 (Rev 12).** `stim_safety_cb()` records the session's part of a reply and returns, and `np_hd_session_safety_mcu_response()` hands each reply to the stim module once (§7.3). The tests of `REQ-FWHD-01` (d) and `REQ-FWHD-02` deliver both replies to a whole session; on the old code they overflow the stack | None (firmware defect) | ~~Every session reply; the session test of `REQ-FWHD-01` (d)~~ Nothing |

---

## 11. Memory Budget

| Item | Size | Location |
|------|------|----------|
| Weight matrix W | 205,548 B | `.bss` when allocated — loader not written yet |
| Source power array | 9,788 B | `.bss` (`np_hd_session.c`, `s_source_power`) |
| `np_sloreta_ctx_t` — broadband covariance 21×21 | 1.8 KB | [SRAM](GLOSSARY.md#sram) (inside session pool) |
| `np_sloreta_ctx_t` — per-band covariances 4×21×21 | 7.1 KB | SRAM (inside session pool) |
| `np_sloreta_ctx_t` — pointers, counters, channel means | ≈110 B | SRAM (inside session pool) |
| `np_hd_stim_ctx_t` | ≤256 B | SRAM |
| `np_hd_montage_t` | ≈32 B | SRAM |
| `np_hd_session_t` (static pool, includes the sLORETA ctx above) | ≈9.5 KB | SRAM |
| Spectral module statics — Hann 4 KB + twiddles 4 KB + FFT workspace 8 KB + retained spectra 10 KB | ≈26 KB | SRAM (`np_sloreta.c` file-scope) |
| **Total SRAM** | **≈36 KB** | of 1 MB on-chip |
| **Total, the two large buffers** | **215,336 B** | `.bss`, in the 440 KiB OCRAM2 staging region |

The Rev 1 figure of "≤48 B" for `np_sloreta_ctx_t` counted only the pointers and counters and omitted the 21×21 covariance matrix the struct has always contained; the ≈1.5 KB session-pool line inherited the same omission. Both are corrected above alongside the Rev 2 additions.

The spectral statics are shared across contexts and hold no per-session state — they are live only between entry and return of `np_sloreta_push_epoch()`, which is what makes that function non-reentrant (§5.4).

**Rev 4: the two large buffers are on-chip, and the budget they were measured against is real.** Rev 3's last two rows said LPSDR4, "of 32 MB". There is no external SDRAM on this device — nothing configures the SEMC controller, no linker script declares a region, and no SDRAM part appears in any BOM — and `s_source_power` carried a `.lpsdr4` section attribute that ld would have orphan-placed inside DTCM, unzeroed, the moment this module became reachable (NP-SW-CI-001 §4.12.2). OI-SWCI-46 closed by measuring that the memory was never needed: 215,336 B against **312,716 B free in the OCRAM2 staging region** on the phase-10 image, plus ~439 KB of unallocated established DTCM. A 32 MB part would have carried 0.64 % of itself.

So the binding resource is the 440 KiB staging region rather than "1 MB on-chip", and the two buffers are 47.8 % of it. That is comfortable but no longer negligible: with every object in the tree kept, the region measures 79.06 % used, so the weight matrix is the largest single object [SW-02](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) will contain and its allocation is the point at which the region's headroom stops being an afterthought. A region overflow fails the link (`ld` errors rather than truncating), so the budget is enforced rather than tracked here.

---

## 12. First Article Inspection (FAI)

**This section is the test specification.** It is implemented by
`firmware/sloreta_hdtdcs/tests/np_hd_fai_tests.c` for the software-verifiable limbs; the bench
limbs are procedures, not results.

> **There is no separate [FAI](GLOSSARY.md#fai) checklist document for this modality, and Rev 5 and earlier said
> there was.** This section was cited as an `NP-FAI-*` serial that had never been written, and the
> test binary printed that serial as its own document header — which, per GitHub #343, reads to a
> reviewer and to `NP-DHF-001` exactly like a [controlled document](GLOSSARY.md#controlled-document) that has been executed. The
> serial is retired (`NP-FAI-001` §2.1) and this section is the record of file. **An artifact FAI
> checklist cannot be named for the bench limbs yet**: FAI-HD01's phantom limb, FAI-HD03 and
> FAI-HD04 inspect the T2 clinical electrode cap, whose only specification (`NP-HW-TCAP-001`
> Rev 1) is DRAFT and which has no row in `NP-ART-001` §2 — so `NP-FAI-001` §2 F1 and F4 both
> fail (`OI-ART-08`, `OI-FAI-06`). **No criterion, limit or item number in this section changed.**

### 12.1 FAI-HD01 — sLORETA source localisation accuracy

**Category:** Hardware bench (phantom required)

**Setup:**
- 21-electrode saline skull phantom ([IEC 60601-1](GLOSSARY.md#iec-60601-1) electrical reference model)
- Inject known current dipole at 6 standard clinical MNI targets (±5 µA, bilateral current sources)
- Record 2 min EEG at 500 Hz; run firmware sLORETA pipeline

**Pass criteria:**

| ID | Criterion | Limit |
|----|-----------|-------|
| HD01-A | Peak localisation error | ≤ 15 mm from known dipole location |
| HD01-B | Peak-to-median source power ratio | ≥ 3× |
| HD01-C | HD01-A satisfied for | 5 of 6 clinical targets |

**Software plumbing check (CI):** Synthetic weight matrix with known dominant channel; verify peak voxel correct, absolute source-power magnitude correct, epoch accumulation clears on reset. See `fai_hd01_sloreta_plumbing()`.

#### HD01-D — covariance estimator variance (CI, stochastic input)

Zero-mean uniform white noise of known variance A²/12, repeated over 24 independent runs. A deterministic stimulus cannot separate "used all the samples" from "used a few of them" — a discard shows up only as a constant factor, which ordering and ratio assertions are blind to and which cancels in the argmax. See `fai_hd01d_estimator_variance()`.

| ID | Criterion | Limit |
|----|-----------|-------|
| HD01-D1 | Mean estimate vs true variance | within 2 % |
| HD01-D2 | Coefficient of variation across runs | ≤ 3× the derived floor √(0.8/n_eff) |

#### HD01-E — band power is spectral, not a fixed ratio (CI)

**Category:** Software-only (full CI coverage). See `fai_hd01e_band_power_spectral()`.

A bin-centred tone is placed inside each band in turn: delta bin 5 (2.44 Hz), theta bin 12 (5.86 Hz), alpha bin 20 (9.77 Hz), beta bin 40 (19.53 Hz). Each sits ≥3 bins clear of its band edges, so the periodic-Hann 3-bin mainlobe falls entirely inside the intended band and the expected magnitude is derivable in closed form rather than tuned.

| ID | Criterion | Limit |
|----|-----------|-------|
| HD01-E1 | Stimulus band vs each other band | > 20× |
| HD01-E2 | Stimulus band absolute magnitude vs A²/2 | within 2 % |
| HD01-E3 | Stimulus band share of four-band total | ≥ 95 % |
| HD01-E4 | Any band value negative | never |
| HD01-E5 | alpha:delta ratio under alpha stimulus vs under delta stimulus | > 100× (ratio must **invert**) |
| HD01-E6 | Two-tone: band sum vs independently accumulated time-domain variance | within 2 % |
| HD01-E7 | Two voxels reading different channels | different decompositions |
| HD01-E8 | `NOT_READY` when empty / short-epoch / post-reset; `INVALID_ARG` and `NO_WEIGHT_MATRIX` on bad arguments | exact status codes |

**HD01-E5 is the load-bearing criterion.** E1's dominance could in principle be satisfied by a per-band fudge factor; E5 cannot. For any implementation that scales one broadband scalar by fixed per-band weights, both sides of the comparison reduce to `w_alpha · w_delta · P_a · P_d` and the assertion becomes 1 > 100 — false for every possible choice of weights. Measured against the Rev 1 implementation the HD01-E suite produces 25 failures, E5 among them; the upgraded HD01 band assertion adds a 26th.

#### HD01-F — peak selection is a real argmax (CI)

**Category:** Software-only (full CI coverage). See `fai_hd01f_peak_argmax()`.

Every other HD01 case builds its synthetic weight matrix so that **voxel 0** is the driven one. `np_sloreta_find_peak()` seeds `peak_val` from `source_power[0]` and updates only inside the comparison, so under those stimuli the update body never executed — gcov reported both of its lines as `#####` with the whole suite passing. This matters because `np_hd_session_compute_sloreta()` feeds `peak_mni` directly into `np_hd_montage_select_*()`: the argmax picks the electrode ring current is delivered through, so a silent defect is a wrong-target stimulation path, not a cosmetic one.

The property is probed twice. `find_peak()` takes the source-power array as an argument, so hand-built arrays isolate the comparison from the covariance and weight-matrix path entirely; the covariance path is then exercised separately with a `W` in which a **later** voxel reads the largest-amplitude channel, which proves the two halves are wired together.

| ID | Criterion | Limit |
|----|-----------|-------|
| HD01-F1 | Peak found at index 0, 1, mid-array, and last | exact index, all four positions |
| HD01-F2 | A larger value one past `n_voxels` is ignored; `n_voxels == 1` returns voxel 0 | `n_voxels` is a hard bound |
| HD01-F3 | All-negative map peaks at its least-negative entry | exact index (pins the `source_power[0]` seed) |
| HD01-F4 | Exact tie | **lowest** index wins |
| HD01-F5 | `peak_mni` / `peak_source_power` correspond to the reported `peak_voxel` | exact (verbatim copy, no tolerance) |
| HD01-F6 | NULL `ctx` / `source_power` / `out`, and `n_voxels == 0` | `INVALID_ARG` |
| HD01-F7 | Through `compute_map()`, a later driven voxel is the reported peak | mid-array and last |

**HD01-F4 pins a deliberate choice, not an accident.** Tie-breaking was previously unspecified. The strict `>` comparison retains the lowest index, which is chosen because it makes the result depend only on voxel ordering in the weight matrix — fixed at build time and reproducible across runs and revisions. Two tied voxels are two different scalp targets, so "whichever the compiler felt like" is not an acceptable answer for a stimulation target. A refactor to `>=` would silently switch to the highest tied index and must fail here.

Verified by mutation rather than by coverage alone. Seven defective `find_peak()` variants were built and run: argmin (`<`), update body deleted, `>=` tie-break, short loop bound, over-reading loop bound, `peak_val` seeded from `0.0f`, and a loop starting at `v == 2`. **Five of the seven survived the pre-existing suite with zero failures**; all seven are killed by HD01-F, each by the criterion aimed at it.

### 12.2 FAI-HD02 — MNI→10-20 electrode mapping accuracy

**Category:** Software-only (full CI coverage)

| ID | Criterion | Limit |
|----|-----------|-------|
| HD02-A | Nearest electrode distance | ≤ 35 mm for SURFACE targets; > 35 mm for DEEP targets (checked both ways so neither class can be silently misclassified) |
| HD02-B | Centre electrode closest to target | Always: no cathode closer |
| HD02-C | Cathode angular spread | ≥ 2 quadrants around centre |
| HD02-D | Driver channel conflicts | Zero: `np_hd_montage_validate()` returns OK |
| HD02-E | Standard 2-electrode | Anode ≠ cathode always |
| HD02-F | Bilateral hemisphere laterality | L anode x < 0, R anode x > 0 |

All sub-criteria (HD02-A through HD02-K) pass in `fai_hd02_electrode_mapping()` (see test file).

### 12.3 FAI-HD03 — 4×1 ring focality measurement

**Category:** Hardware bench (saline phantom)

**Setup:**
- Spherical 0.25 S/m saline phantom, 21-ch wet gel cap
- [NeurOne](GLOSSARY.md#neurone) T2 HD-tDCS: 4×1 ring on C3 at 1 mA anode
- Reference micro-electrodes on 5 mm grid inside phantom
- Repeat with standard 2-electrode (C3–P4) at same current

**Pass criteria:**

| ID | Criterion | Limit |
|----|-----------|-------|
| HD03-A | 4×1 ring FWHM at 10 mm depth | ≤ 25 mm |
| HD03-B | Standard 2-electrode FWHM at 10 mm depth | ≥ 60 mm |
| HD03-C | 4×1 peak field ≥ standard peak × | 0.5 (no unacceptable field loss) |
| HD03-D | Channel current accuracy | ±5% of programmed value |

**Software check:** Charge balance (anode + Σ cathodes = 0), electrode area formula. See `fai_hd03_focality_algorithm()`.

### 12.4 FAI-HD04 — EEG SNR during concurrent tDCS

**Category:** Hardware bench

**Setup:**
- T2 21-ch cap on calibrated EEG phantom (known 10 µV alpha dipole source at F3)
- Enable 4×1 HD-tDCS at DLPFC_L montage, 1 mA
- ADS1299 recording with 200 µs blanking on current step edges

**Pass criteria:**

| ID | Criterion | Limit |
|----|-----------|-------|
| HD04-A | EEG SNR in alpha band during tDCS | ≥ 20 dB |
| HD04-B | DC artifact after blanking recovery | < 50 µV peak |
| HD04-C | tDCS-locked artifact in spectrum | < 1 µV² at ramp harmonics |
| HD04-D | EEG return to pre-stim baseline after ramp-down | ≤ 500 ms |

---

## 13. Gate Closure: NP-COORD-001 G3-07

| Requirement | Status |
|-------------|--------|
| sLORETA pipeline spec written (§5) | ✅ Baselined |
| 4×1 montage auto-configuration algorithm specified (§6) | ✅ Baselined |
| Safety limit enforcement confirmed in safety MCU spec (§7.3) | ✅ Baselined |
| FAI-HD01 software plumbing | ✅ PASS (bench pending) |
| FAI-HD02 electrode mapping accuracy | ✅ PASS (software, all 6 criteria) |
| FAI-HD03 focality algorithm check | ✅ PASS (bench pending) |
| FAI-HD04 SNR constants | ✅ PASS (bench pending) |
| UHDR/SHDR data routing (§8.2) | ✅ Consistent with NP-FW-EMMC-001 Rev 1 §12 |
| [BOM](GLOSSARY.md#bom) delta confirmed | ✅ $0 (Ag/AgCl dual-rated in T2 cap; tACS driver existing hardware) |

**Hardware bench tests (FAI-HD01, HD03, HD04):** BLOCKING for G3 gate sign-off. Must be completed with T2 prototype hardware before G3-07 can be fully closed.

**G3-07 SOFTWARE BASELINED — 2026-05-11**  
**G3-07 HARDWARE PENDING — requires T2 prototype bench verification**

---

## 14. Module File Inventory

| File | Contents |
|------|---------|
| `include/np_hd_config.h` | All configuration constants and safety limits |
| `include/np_hd_types.h` | All shared type definitions |
| `include/np_sloreta.h` | sLORETA source imaging [API](GLOSSARY.md#api) |
| `include/np_hd_montage.h` | Electrode montage selection API |
| `include/np_hd_stim.h` | Stimulation delivery API |
| `include/np_hd_session.h` | Session orchestration API |
| `src/np_sloreta.c` | Covariance accumulation + source power computation |
| `src/np_hd_montage.c` | MNI LUT + nearest-electrode + ring/bilateral/standard selection |
| `src/np_hd_stim.c` | Ramp state machine, safety MCU SPI, charge density monitor |
| `src/np_hd_session.c` | 5-stage workflow, UHDR/SHDR data routing |
| `tests/np_hd_fai_tests.c` | FAI-HD01–HD04 test stubs + software checks |
| `CMakeLists.txt` | Static library build + host test build |

---

## 15. Revision History

| Rev | Date | Changes |
|-----|------|---------|
| 1 | 2026-05-11 | Initial release — Issue #23, G3-07 software baselined |
| 2 | 2026-08-05 | §5.3 band power reimplemented as a real spectral measurement. Rev 1 computed one broadband quadratic form and scaled it by four compile-time bin-count constants, so the four band values were always in fixed proportion and every EEG input produced the same decomposition; no FFT existed in the module. Rev 2 accumulates a per-band cross-spectral covariance from a Hann-windowed 1024-point FFT per channel per epoch and evaluates `W_v^T C_b W_v` per band. Adds §5.3.1 stating units, band-edge softness, frequency span, and validity semantics, and a superseded-implementation notice for any Rev 1 band figure. `np_sloreta_band_power()` loses its unused `source_power` argument (§5.4); `np_hd_band_power_t` gains `valid`. §5.2 clarifies that the broadband covariance is deliberately unwindowed and that Hann applies to the spectral path only. §11 memory budget corrected — the Rev 1 `np_sloreta_ctx_t` figure omitted the covariance matrix — and extended with the per-band matrices and spectral statics. §12.1 adds FAI-HD01-E (single-band dominance, cross-stimulus ratio inversion, Parseval reconciliation) and documents the existing HD01-D criteria. No safety limit, montage, stimulation, or data-routing behaviour changed. |
| 3 | 2026-08-05 | §12.1 adds FAI-HD01-F — `np_sloreta_find_peak()`'s argmax update body had zero test executions, because every existing case drove voxel 0 and the peak is seeded from `P[0]`. Mutation testing confirms five of seven defective `find_peak()` variants survived the pre-existing suite with zero failures. §5.1/§5.2 now specify peak tie-breaking (lowest voxel index on an exact tie), which was previously unspecified; HD01-F4 pins it. **Test and documentation only — no firmware source changed.** |
| 4 | 2026-09-08 | **The sLORETA buffers are on-chip; there is no external SDRAM.** NP-SW-CI-001 §4.13 closed OI-SWCI-46 by measuring that this document's entire ≈215 KB "LPSDR4" budget (weight matrix 205,548 B + source-power array 9,788 B = 215,336 B) fits on-chip — 312,716 B free in the 440 KiB OCRAM2 staging region alone, plus ~439 KB of unallocated established DTCM — and that no SDRAM part exists in any BOM, no linker script declares a region, and nothing configures the SEMC controller. `s_source_power` loses its `.lpsdr4` section attribute and becomes an ordinary static in `.bss`, which also puts it inside the one span the vendored startup zeroes; as an orphaned `.lpsdr4` it would have been placed inside DTCM with nothing copying to or clearing it. §3.2, §5.1 and §11 stop naming LPSDR4, and §11 records the OCRAM2 staging region as the binding resource rather than "1 MB on-chip". Header revision corrected 2→4: #270 added a Rev 3 history row without bumping the header. No algorithm, constant, interface or safety limit changed |
| 5 | 2026-09-09 | **§6.4's map has a controlled hardware source of truth, and the firmware table stops being one.** `NP-HW-TCAP-001` Rev 1 §3 (`REQ-TCAP-02`) specifies the electrode-to-driver-channel map, closing `OI-TACS-02` half (i) — the gap `OI-TACS-01`'s widening of the hub wire format to 21 channels had made load-bearing, since the wire format committed to a channel count no controlled hardware document had ever specified. `k_driver_channel[]` now IMPLEMENTS §3; on a disagreement the firmware is wrong, and `scripts/check-tcap-map.ts` diffs the two in CI over names, MNI coordinates, driver channels and both `NP_HD_DRIVER_CHANNELS`/`NP_CLIN_TACS_CHANNELS` — falsified against ten injected perturbations first, per `NP-CONV-001` §8. It also re-derives the ~60 mm non-aliasing rule (`REQ-TCAP-03`) from the coordinates rather than trusting the map to be an identity, so the rule still bites if sharing is ever reintroduced. §6.4 gains a pointer to `NP-HW-TCAP-001` §4.2: specifying the conductor's rating surfaced that `NP_HD_MAX_CURRENT_UA` (2 mA), `NP_HD_MAX_ELECTRODE_DENSITY_A_M2` (6.0 A/m²) and the 40 µC/cm² per-phase limit cannot all hold on a 0.0962 cm² electrode — 2 mA is 34.6× the density limit, and the second constant has no production consumer at all (`OI-TCAP-01`, `OI-TCAP-02`). Both are recorded in `np_hd_config.h` at the constants themselves. **Not a live hazard** — T2 drivers are stubs, no cap exists, the Class C interlock is independent. **No algorithm, constant, montage, interface or safety limit changed by this revision** |
| 7 | 2026-11-24 | **§8.2: the session writes no SHDR record; np_hd_shdr_summary_t (montage, anode electrode, current, duration, mean impedance, impedance pass flag, abort reason) is removed, and the ruling that the anode electrode index is SHDR is retired (OI-PRIV-75 (NP-PRIV-ANALYSIS-004)).** |
| 8 | 2026-11-25 | **§8.2: HD-tDCS contributes to SHDR through the hub's per-module running totals (sessions present and used, their time, faults), with no session-level detail (the principal, 2026-11-24).** |
| 9 | 2026-11-30 | **§8.2: the reference to NP-FW-HUB-001's accessory-identity item now reads OI-FWHUB-39 (renumbered from OI-FWHUB-38, a duplicate ID). No requirement or decision changed.** |
| 10 | 2026-12-06 | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 11 | 2026-12-12 | **§3.3, §3.4, §7.2, §7.3, §7.4, §10: REQ-FWHD-01 (new) states the session charge check: (a) the charge each electrode carries in every phase, ramps included, in nC; (b) compared with the DC session ceiling, NP_TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2 × NP_HD_ELECTRODE_AREA_MCM2, never the per-phase one; (c) every channel off at once and the phase held at FAULT; (d) the session aborts on it. The check had taken coulombs for µC, used the per-phase ceiling and the steady phase only, and a trip set DONE over the FAULT. §7.4 states what the corrected check does to a session today (a 1 mA session faults about 28.7 s into its ramp up, OI-CHARGE-06). NP_HD_MAX_CHARGE_PER_PHASE_UC is computed, not stated. OI-HD-08 raised: the session's safety reply path recurses without end.** |
| 12 | 2026-12-12 | **§7.3, §7.4, §8.2, §10: a session hands each safety MCU reply to the stim module once, and the callback the session installs records the session's part and returns (OI-HD-08 closed: the callback had handed each reply back, and the first reply overflowed the stack). REQ-FWHD-01 (d), the session aborting on a charge trip, is tested on a whole session whose replies are delivered to it. REQ-FWHD-02 (new): the UHDR record carries the anode's charge (a) when the session completes and (b) when it aborts, where it had recorded zero.** |
| 13 | 2026-12-12 | **§7.1: the 2-electrode montage's return current is not specified. The code applies the 4×1 ring's quarter split to its one return electrode, so the commanded currents do not sum to zero (OI-HD-09 raised).** |
| 14 | 2026-12-13 | **§3.3, §7.4: the DC ceiling is NP_CHARGE_DC_LIMIT_MC_CM2, generated into np_safety_mcu_constants.h, which the safety MCU's charge monitor and this module both compile. This module read it as NP_TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2 from np_app_wire_constants.h, and the safety MCU kept a hand-written copy under the name it now generates.** |
| 15 | 2026-12-13 | **§7.2, §8.2 (REQ-FWHD-03): the record's mean impedance, abort reason and stimulation time. §6.3: the bilateral montage's mirror ring is selected but not driven, and what would drive it is not specified (OI-HD-10 raised).** |
| 16 | 2026-12-15 | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 17 | 2027-01-02 | **§2.2: BRIGhTMIND is stated as published (Morriss et al. 2024, PubMed 38228914): magnetic stimulation at a target found for each person did no better than at F3. The table had said that personalised targeting outperforms F3, so that reason for the workflow of §2.1 falls away; what follows is open for Clinical (`OI-CLIN-04`). No algorithm, constant, montage or limit changed.** |

# Vibrotactile Pad Tolerability and 40 Hz Steady-State Response Study Protocol

**Project:** NeurOne

**Document:** NP-CLIN-VIBPAD-001

**Revision:** 2

**Date:** 2026-12-20

**Status:** DRAFT — for Clinical to finalise. Not submitted to any IRB or REB. Every figure in it is a proposal (§0).

**Effective Date:** N/A (effective on IRB/REB approval of the protocol Clinical finalises)

**Author:** NeurOne Systems Engineering (draft); Clinical owns the protocol from this revision on

**Approved By:** — (pending: Clinical sets n, the pass criteria, the sites and the cost; the principal answered Q-P1 to Q-P3 on 2026-12-15, §12.2)

**References:** [`NP-ACC-PRIORITY-001`](np_acc_priority_001.md) §5 (rank 1, release gate (3)) and §8 (`OI-ACC-10` closed, `OI-ACC-11`, `OI-ACC-12`, `OI-ACC-13` closed); [`NP-RISK-002`](np_risk_002.md) §4.5 (`RISK-VIBPAD-01`), §4.6 (`RISK-VIBPAD-02`); [`NP-RM-001`](np_rm_001.md) §6.1, §8.2; [`NP-IRB-001`](np_irb_001.md) §2, §6, §7; [`NP-HW-EEGNET-001`](np_hw_eegnet_001.md) (`REQ-NET-19`); [`NP-IFU-001`](np_ifu_001.md) (IFU-49); [`NP-TOOL-SHELL-002`](np_tool_shell_002.md) (S2-F01, `OI-TSHELL2-09`); [`docs/reference/accessories-roadmap.md`](reference/accessories-roadmap.md) (the vibrotactile pad); [`docs/reference/health-limits.md`](reference/health-limits.md) (row 16, `OI-HLIM-15`); [CLAUDE.md](../CLAUDE.md) §4.4, §5, §6.2, §6.4, §23; ISO 14155:2020 (not read)

**Related Issues:** `OI-ACC-12` (b); GitHub [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad)

**Gate:** Release gate (3) of the 40 Hz vibrotactile pad (`NP-ACC-PRIORITY-001` §5 rank 1, `OI-ACC-10`)

**IEC 62304 Class:** N/A

**Supersedes:** None (first issue)

---

## 0. How to read this draft

**This is a draft for Clinical to finalise, not a protocol in force.** It was written so that Clinical has a complete
structure to edit, with every choice that is still Clinical's or [the principal](GLOSSARY.md#the-principal)'s marked as such. Who decides what
(`OI-ACC-12`; the principal, 2026-12-14, in the request that produced this draft):

| Decides | What |
|---|---|
| **Clinical** (with Safety for §13) | n, the pass criteria, the sites, the cost, the instruments, the age range, the exclusion list, the stopping thresholds, the schedule, the analysis parameters |
| **The principal** | Anything that changes a release gate: the three questions of §12.2 |
| **Regulatory** | Whether the study is a clinical investigation of a device, and under which rules (§4.4) |
| **The Privacy Lead, with the principal** | Who may hold the participants' study data (§14.2) |

**Every figure this draft proposes carries one of three tags**, and nothing tagged is decided:

- **[cited]** — taken from a source named beside it, with what was read of it (§17).
- **[derived]** — computed here from inputs named beside it (the sample-size arithmetic of §11).
- **[UC-nnn]** — no derivation, no measurement and no source: a row in `docs/status/unjustified-choices.md`
  (CLAUDE.md §19). These are proposals only, put down so that Clinical has a starting value to replace.

A figure that belongs to another document (the pad's 40 Hz, its acceleration range, its session target) is quoted
with that document's own register row, and this draft does not change it.

## 1. Purpose and scope

**Purpose.** The pad is released as a wellness accessory that makes no outcome claim once three internal gates
pass (`NP-ACC-PRIORITY-001` §5 rank 1; `OI-ACC-10`, closed 2026-12-07). This study is gate (3): "a [NeurOne](GLOSSARY.md#neurone)
tolerability and 40 Hz [entrainment](GLOSSARY.md#entrainment) study at the pad's site passes" (`OI-ACC-12` (b)). It is also the verification
that `NP-RISK-002` §4.5 and §4.6 list as missing for `RISK-VIBPAD-01` (the vestibular hazard) and `RISK-VIBPAD-02`
(the skin at the contact).

**What it measures, in healthy adults, with the pad at its site (the temple region of the temporal wing):**

1. **Tolerability** at the top of the pad's acceleration range and over its full session: dizziness and other
   motion-sickness symptoms, vibration-induced nystagmus, headache, discomfort, and the skin at the contact.
2. **Whether a 40 Hz steady-state response appears in the helmet's own [EEG](GLOSSARY.md#eeg)** (8 channels, ADS1299) with the pad on
   the skin, against a sham in which the pad runs but does not touch the skin, and against the pad off.
3. **What the pad delivers at the skin:** frequency and acceleration, measured during each session.

**What it supports: a product-performance statement at most, never an outcome claim** (`OI-ACC-12` (b)). The
statements this study can support, if it passes, are of the form "delivers 40 Hz vibration at the skin at its rated
level" and "was tolerated by healthy adults over a full session at its maximum level". **The EEG result is
reported and does not gate the release, and it is stated nowhere outside the design history** (the principal,
2026-12-15, §12.2 Q-P1). No objective, endpoint or
analysis below concerns cognition, memory, attention, mood, sleep or any disease, and none may be added (the pad's
copy rule, `docs/reference/marketing-notes.md`).

**Out of scope.** The pad with the 40 Hz audio channel or any other modality running (§15); repeated or long-term
use; any population but healthy adults; any site but the tested one; any pad revision but the tested one.

## 2. Background and what the literature gives the design

The evidence review behind `OI-ACC-10` and `OI-ACC-13` is recorded in `NP-ACC-PRIORITY-001` §8 and is not repeated.
What follows is only what bears on the design of this study. What was read of each source is in §17.

### 2.1 A 40 Hz response to touch on the head has not been measured

| Source | What it did | What it gives this design |
|---|---|---|
| Bae et al. 2025 (*Front Aging Neurosci* 17:1526088), the one randomised trial of head-worn 40 Hz vibration | Pads at the forehead and both temples, 40 Hz against an active 20 Hz arm, 15 min twice daily for 8 weeks, older adults (55–85), 30 randomised. EEG at Fp1 and Fp2 only, referenced to the right earlobe, **recorded before and after the 8 weeks, not during stimulation**, low-pass filtered at 43 Hz. The device also delivered "20 and 40 Hz sound sources … at approximately 30 [dB](GLOSSARY.md#db) through [bone conduction](GLOSSARY.md#bone-conduction)" | **No steady-state measurement exists from it**: it recorded no EEG during vibration. Its adverse events are the only head-site tolerability data: 4 of 30 reported mild events, none leading to discontinuation; headache (1), dizziness (1), each about twice in the study, and discomfort around the temples (2). Its stimulus was deliberately audible, so any 40 Hz brain effect it saw cannot be assigned to touch |
| Kim et al. 2026 (*Sci Rep*, doi:10.1038/s41598-026-60911-1; preprint bioRxiv 10.1101/2025.03.14.639935) | A vibrotactile glove, 15 healthy adults, compared with combined 40 Hz light and sound | 40 Hz EEG responses "in the central, frontal and, to a lesser extent, occipital cortices" from vibration **of the hand**. Abstract only: its amplitudes, effect sizes and artefact controls are not known here |
| Fuchs, Schubert and Heed 2026 (*NeuroImage Reports*, doi:10.1016/j.ynirp.2026.100378) | Transient 100 Hz vibrotactile pulses at finger, hand, **cheek** and foot, 15 adults, 56-channel EEG | Face stimulation gives SEPs with a **bilateral** topography and earlier latencies. **The cheek stimulus put an artefact in the EEG** that a classifier picked up ("probably resulting from small twitches"), so the authors restricted the analysis to central electrodes. It is the closest measured precedent for a face-site stimulus, and its warning is the reason for §4.3 and §10.3 |
| Ahn et al. 2016 (*Front Hum Neurosci* 9:716), a review of steady-state somatosensory evoked potentials (SSSEP) | Summarises SSSEP studies, all at the hand, wrist, thumb or foot | **The hand's SSSEP is largest near 20–30 Hz, not at 40 Hz**: about 26 Hz (Snyder 1992), 21 Hz (Tobimatsu et al. 1999, palm, 0.05 N), person-specific peaks at 19–29 Hz (Breitwieser et al. 2012), as the review reports them. A reliable steady-state response at 41.2 Hz was recorded with electrical median-nerve stimulation (Noss et al. 1996, as reported). So a 40 Hz response from the temple may be smaller than any figure the hand literature would suggest, and no published amplitude or effect size at a head site was found |

**Terminology.** A stimulus-locked response at the stimulation frequency is a steady-state evoked response.
"Entrainment" in the sense of endogenous oscillations aligning to the stimulus is a further claim that a scalp
steady-state measurement alone does not establish (Kvašňák et al. 2026, *Brain Sci* 16:808, §1.1, which defines the
two separately). This protocol measures the steady-state response and calls it that. `OI-ACC-12` and the gate
call the study an "entrainment study"; the name is kept for the gate, and the measure is the response (§15).

### 2.2 What can put 40 Hz into the EEG that is not a response to touch

| Source of 40 Hz | Why it matters at the temple | Control in this protocol |
|---|---|---|
| **The pad's coil and magnet** (electrical and magnetic pickup) | A coil carrying 40 Hz current sits on the head beside the electrodes (`OI-ACC-11` (e)) | Phantom precondition (§4.3); the decoupled sham carries the same current at the same place (§7.3) |
| **Mechanical movement of the electrodes or their cables** | The pad's reaction force moves the wing, and the wing is part of the shell that carries the electrode pods | Phantom precondition with the pad touching the phantom (§4.3); an accelerometer on the nearest pods (§9.2) |
| **Sound** (airborne, and bone-conducted through the skull) | 40 Hz is the frequency of the largest and best-known auditory steady-state response (Galambos et al. 1981, *PNAS* 78:2643, abstract). Bae's device was audible by design | Masking noise through insert earphones in every condition (§7.4); the decoupled sham makes the airborne sound without the touch (§7.3) |
| **Muscle** (temporalis, under the temple, and the face) | Fuchs et al. 2026 found a stimulation artefact at the cheek attributed to twitches; the temple overlies the temporalis | Broadband [EMG](GLOSSARY.md#emg) check (§10.3); speech kept out of the recorded segments (§8) |
| **The reference electrode** | The A1/A2 ear reference sits close to the temple when the [VNS](GLOSSARY.md#vns) clip is worn (`REQ-NET-19`) | The FCz reference (the `REQ-NET-19` baseline), with the VNS clip not worn (§9.1) |

### 2.3 Vestibular effects of skull vibration

From Dumas et al. 2017 (*Front Neurol* 8:41, full text), the review behind `RISK-VIBPAD-01`:

- **In healthy people with symmetric vestibular function, skull vibration-induced nystagmus (SVIN) is rare or
  absent**, because both labyrinths are driven and their effects cancel. The test's specificity in normal subjects is
  94 %, and "in 10 % of cases, false-positive nystagmus is observed at 60 Hz" with inconsistent directions.
- SVIN is the sign of **asymmetric** function (a unilateral vestibular loss, a dehiscence). **So the people the hazard
  falls on are those with an asymmetry, often undiagnosed, and a study of healthy adults with vestibular disorders
  excluded will under-sample them** (§15, and Q-P3 in §12.2).
- The forehead is "considerably less efficient" than the mastoid; slow-phase velocity was higher at 100 and 60 Hz
  than at 30 Hz in patients. No 40 Hz data and no temple data were found.
- **Method:** the test is read under video-oculography or Frenzel goggles "in complete absence of any visual
  fixation", and a slow-phase velocity (SPV) **greater than 2°/s** is required to call it positive.
- Lackner and Graybiel 1974 (as Dumas 2017 tabulates it: 6 normal subjects, face, mastoids and neck, 40–280 Hz)
  reported postural and visual illusions and rare nystagmus in normal subjects.

## 3. Objectives and endpoints

**The objectives are stated so that they support a performance statement only. O1 and O2 decide gate (3); O3 and
O4 are measured and reported, and decide nothing** (the principal, 2026-12-15, §12.2 Q-P1).

| # | Objective | Endpoint | Kind |
|---|---|---|---|
| O1 | Show that the pad is tolerated at the top of its acceleration range over a full session | Adverse events and device effects (§13.1); motion-sickness ratings during and after the session (§9.3); vibration-induced nystagmus at onset and at the end of stimulation (§9.4); headache and site discomfort; the skin at the contact (§9.5) | **Primary** (safety) |
| O2 | Show what the pad delivers at the skin during use | Frequency and acceleration at the pad, from the in-session accelerometer and the bench calibration (§9.2) | Primary (performance) |
| O3 | Show whether a 40 Hz steady-state response appears in the helmet's EEG with the pad on the skin, beyond what the pad puts into the EEG without touching the skin | 40 Hz [signal-to-noise ratio](GLOSSARY.md#snr) (SNR), ACTIVE against DECOUPLED (§10.1) | **Reported, not a pass criterion** (Q-P1); read only if the §4.3 precondition passed |
| O4 | Characterise the response | ACTIVE against OFF; the proportion of participants with a detectable response; each channel | Secondary |

## 4. Preconditions

§4.1, §4.2 and §4.4 come before the first participant. §4.3 comes before the EEG is read, and, since the EEG
does not gate the release (§12.2 Q-P1), it does not stop the study.

### 4.1 The pad exists and is fixed

The study tests one pad: the actuator `OI-ACC-11`'s bench selects, in the housing, mounting orientation and drive
that will be released, at the anchor boss's coordinate (`NP-TOOL-SHELL-002` `OI-TSHELL2-09`). **A later change to
any of those is a change to the tested device**, and whether it needs the study repeated is Clinical's call with
Safety. Today none of them exists: the actuator is a shortlist, its height against the receiver is unresolved, and
the coordinate is not set (`OI-ACC-11`).

### 4.2 The pad has limits

The study's exposure is set from the pad's limits: the session length and the acceleration it runs at (§7.2). The
pad has none in force (`OI-HLIM-15`); a full set is proposed, pending Clinical and Systems
([request](human-input/oi-hlim-15-vibrotactile-pad-limits.md)), and C12 to C18 of §16 are what this draft does not yet test against them. **The study must test the envelope the limits
allow, at its worst case.** If the limits are set after the study, or later raised above what was tested, the study
does not cover the difference. **Ruled by the principal on 2026-12-15 (§12.2 Q-P2): the pad is released only at or
below the acceleration and session length the study tested, and raising either above them reopens gate (3).** **The
study waits for `OI-HLIM-15` and runs at the limits' maximum** (the principal, 2026-12-15, Q-P2 option A).

### 4.3 The pad's own 40 Hz in the EEG is smaller than the effect sought

`OI-ACC-12` (b), since 2026-12-08: the pad's own pickup at 40 Hz must be shown smaller than the effect sought before
any 40 Hz power in the EEG is read as a response. This protocol makes that a precondition with two parts.

**4.3.1 On a phantom, before any participant.** This is `OI-ACC-11` (e), done to this protocol's analysis. The
helmet, with its EEG electrodes, is fitted on a conductive head phantom; the pad is mounted at its coordinate, cabled
as it will be in the study, and driven at 40 Hz at the study's level (§7.2) in three states:

| State | Pad | What it isolates |
|---|---|---|
| Phantom-CONTACT | Touching the phantom's surface | Electrical, magnetic and mechanical pickup, electrode movement included |
| Phantom-DECOUPLED | Driven, held off the surface as in the sham (§7.3) | Electrical and magnetic pickup, and movement through the shell alone |
| Phantom-OFF | Not driven | The phantom's noise floor |

Each state is recorded for the length of one study condition and analysed exactly as §10 analyses participants.
An accelerometer on the electrode pods nearest the pad records their movement in each state.

**Proposed criterion [UC-412]:** on every channel the study analyses, in Phantom-CONTACT and in Phantom-DECOUPLED,
the 40 Hz amplitude is (a) not distinguishable from the neighbouring-bin floor by the §10.1 test and (b) less than
one tenth of the smallest response amplitude the study is sized to detect (fixed when Clinical fixes n, §11).
Part (b) gives "smaller than the effect sought" a number; one tenth is a proposal with no derivation.

**4.3.2 Why a phantom and not a person.** `OI-ACC-11` (e) reads "with the pad running on the head". EEG recorded on
a person tells us something about the person, so it is [UHDR](GLOSSARY.md#uhdr), which NeurOne never accesses (CLAUDE.md §5.1), and a
recording on an engineer's head is no exception. The person-side part of the artefact control is therefore inside
this study, under consent: the DECOUPLED condition (§7.3) and the EMG check (§10.3).

**If the phantom fails.** The pickup is reduced where it can be (shielding, cable routing, where the amplifier
sits, which `OI-ACC-11` leaves open) and the phantom is run again. If it still fails, the study runs: tolerability and
delivery decide the gate, and O3 and O4 are reported as not readable because of the pickup, with the phantom's
figures (the principal, 2026-12-15, §12.2 Q-P1).

### 4.4 Approvals

- **[IRB](GLOSSARY.md#irb)/REB approval** of the protocol Clinical finalises, through the pathway of `NP-IRB-001` §3 or §4. The study is
  neither of `NP-IRB-001` §2's types: it applies an intervention and records EEG as research data, so it is not a
  usability observation (Type A), and its data do not come from the on-device research pipeline (Type B). It needs
  full review; no exemption is assumed.
- **Regulatory (Q-R1):** whether the study is a clinical investigation of a medical device for this purpose, and so
  whether [ISO](GLOSSARY.md#iso) 14155:2020, 21 [CFR](GLOSSARY.md#cfr) 812 (a non-significant-risk determination by the IRB) and the Canadian rules for
  investigational testing apply, given that the pad is a wellness accessory of a [T1](GLOSSARY.md#t1) general-wellness device.
  **This draft follows ISO 14155's structure as a conservative default**, without having read the standard.
- **Registration** on a public trial registry before the first participant (proposed; Clinical and Regulatory).

## 5. Design

**Randomised, two-period crossover in healthy adults, with an OFF baseline in each period.**

| Period | Condition | What the participant receives |
|---|---|---|
| A | **ACTIVE** | The pad on the skin at its site, 40 Hz sine at the study's level (§7.2), for the full session |
| B | **DECOUPLED** (sham) | The same pad at the same place, cabled the same way, driven identically, held off the skin (§7.3) |
| Both, first | **OFF** | The pad in place on the skin, not driven, before the drive starts (§8) |

- **Order** is randomised and balanced (AB or BA), concealed until the participant is enrolled.
- **Washout** between periods: proposed at least 48 hours [UC-415], so that a delayed headache or skin effect from the
  first period is not carried into the second.
- **Why the decoupled sham.** It keeps everything the pad does to the EEG apart from touch: the coil's current, the
  magnet, the cable, the airborne sound and the movement transmitted through the helmet. ACTIVE minus DECOUPLED is
  then the effect of contact with the skin. It also gives the tolerability comparison a control with the same
  setting, sound, duration and expectation.
- **Why no other sham.** A sub-threshold sham would still be felt as something by some participants and would put a
  different current in the coil; an off-site sham moves the pickup. An active control frequency (Bae et al. 2025 used
  20 Hz) tests frequency specificity, which the steady-state method already gives by reading the response at 40 Hz
  against its neighbouring frequencies. Clinical may add a control frequency as a third period (§16).

**Blinding.** A felt vibration cannot be hidden from the person feeling it, so the participant is not blinded to
ACTIVE against DECOUPLED, and the protocol does not pretend otherwise. Proposed instead:

- The participant is told truthfully that one session has the pad touching the skin and one does not, and is not told
  which result is expected.
- **The nystagmus video is scored by a rater blind to condition** (the recording shows the eyes only).
- **The EEG analysis runs on coded condition labels**, with the code broken after the analysis is locked.
- At the end of each period the participant guesses which condition it was; the blinding indices of Bang et al. 2004
  (*Control Clin Trials* 25:143) are reported, as a record of what the participant could tell, not as a pass criterion.
- Symptom ratings in ACTIVE are compared with DECOUPLED, which has the same sound and procedure, to separate the
  pad's effect from what the setting and expectation produce.

## 6. Population

**Healthy adults, 18 or over** (the T1 intended users, `NP-RM-001` §6.1). No upper age is proposed: Clinical sets the
range, and whether to stratify by age (vibrotactile sensitivity and vestibular responses both change with age;
Blanco-Pareja et al. 2026, *Audiol Res*, abstract only, report SVIN velocity rising with age in a clinical population).

### 6.1 Inclusion

1. Age 18 or over, able to give informed consent in the language of the site.
2. Head circumference within the helmet's single adult [SKU](GLOSSARY.md#sku) (52–62 cm, CLAUDE.md §4.4), so that the pad and the
   electrodes sit where they are designed to.
3. Intact skin at both temples.

### 6.2 Exclusion

| # | Exclusion | Source |
|---|---|---|
| E1 | Under 18 | `NP-RM-001` §6.1 |
| E2 | An active implanted electronic device: pacemaker, ICD, cochlear implant, neurostimulator (DBS, VNS), implanted pump | `NP-RM-001` §6.1 |
| E3 | Known seizure disorder | `NP-RM-001` §6.1 |
| E4 | Pregnancy | `NP-RM-001` §6.1 |
| E5 | **A diagnosed vestibular disorder, or current vertigo or recurrent dizziness**: vestibular neuritis, labyrinthitis, Ménière's disease, benign positional vertigo (current), superior canal dehiscence or another third-window condition, vestibular migraine, unilateral vestibular loss | Study-specific (`RISK-VIBPAD-01`). Not an intended-use exclusion (`NP-RM-001` §6.1), but **since 2026-12-15 the pad's instructions name diagnosed vestibular disorders as a reason not to use it** (§12.2 Q-P3; `NP-IFU-001` IFU-51) |
| E6 | Spontaneous nystagmus at screening (no stimulus, no fixation) | Study-specific: it would make the SVIN reading meaningless (Dumas 2017) |
| E7 | A skin condition at either temple: dermatitis, eczema, psoriasis, broken skin, infection, scarring; a cosmetic procedure at the temple within a recent window Clinical sets | Study-specific (`RISK-VIBPAD-02`) |
| E8 | Known allergy or sensitivity to silicone | Study-specific: the contact face is [Shore](GLOSSARY.md#shore-hardness) 30A silicone (`docs/reference/accessories-roadmap.md`) |
| E9 | Metal in the skull near the site (plates, clips, shunt valves), a skull defect, or head surgery | Study-specific: vibration coupling and the phantom precondition assume an intact skull |
| E10 | Head injury or concussion within a recent window Clinical sets | Study-specific: post-concussion dizziness and headache would confound O1 |
| E11 | Frequent migraine or chronic headache (definition Clinical sets) | Study-specific: headache is an endpoint |
| E12 | Vestibular suppressants, sedatives, antihistamines or other drugs that alter vestibular or EEG responses, within a washout Clinical sets | Study-specific: they suppress nystagmus and change the EEG |
| E13 | Hearing that does not allow masking noise to be set (§7.4), or an ear condition that rules out insert earphones | Study-specific |
| E14 | Employees of NeurOne, and their household members | Study-specific: independence and freedom from pressure to take part |
| E15 | Taking part in another interventional study | Study-specific |

**E5 is the exclusion that limits what the study can show most**, because the hazard falls on people with a
vestibular asymmetry (§2.3). The principal's answer (2026-12-15, §12.2 Q-P3, option A): the pad's instructions
name diagnosed vestibular disorders as a reason not to use it and tell the wearer to use the pad seated
(`NP-IFU-001` IFU-51), so the tested population matches the labelled one; the residual for people with an
undiagnosed asymmetry, whom no label reaches, is stated in the rating of `RISK-VIBPAD-01` (`NP-RISK-002` §4.5).

## 7. Intervention, sham and masking

### 7.1 The pad

The released pad, as fixed under §4.1, at the anchor boss's coordinate in the temple region of the temporal wing
(off the mastoid, `OI-ACC-13`). **One side or both** is open: the roadmap prices a pair as an option. Proposed: one
side, randomised left or right [UC-415], so that the response can be read against the other hemisphere and the
exposure is the single pad; if the released product is bilateral, the study tests bilateral (Clinical).

### 7.2 The exposure: worst case within the pad's envelope

| Parameter | Study value | Its source |
|---|---|---|
| Frequency | 40 Hz sine, crystal-derived | `docs/reference/accessories-roadmap.md` (drive); the ± 0.5 Hz tolerance is underived (UC-068) |
| Acceleration at the skin | **The top of the pad's range**, today 1.2 g peak | The range is underived (UC-258); the study takes its maximum because tolerability is tested at the worst case **[derived]**. The study runs after `OI-HLIM-15` sets the limits, at their maximum acceleration (§4.2, Q-P2) |
| Duty | 100 %, continuous | `docs/reference/accessories-roadmap.md` (output spec) |
| Session length | **The full session target**, today 20 minutes | Underived (UC-416); the study runs at the session length `OI-HLIM-15` allows at most (§4.2, Q-P2) |
| Ramps | 2 s up and down | `docs/reference/accessories-roadmap.md` (firmware) |

**Which drive.** The hub driver is a stub (`NP_HUB_SLOT_VIBROTACTILE`). If the study runs before the helmet can
drive the pad, it uses a bench driver delivering the same waveform, and the study then does not test the hub's
drive path (§15). If the helmet drives it, the app's treatment consent covers the pad (CLAUDE.md §6.4; `NP-IFU-001`
IFU-49), and the study's written consent is in addition to it (§14.3).

### 7.3 The decoupled sham

The pad is mounted at the same coordinate, with the same cable routing, driven with the same waveform, level and
duration, and held off the skin by a non-conductive spacer so that it does not touch the skin at any point.
**The gap is set by ME** to the smallest that keeps contact from occurring with head movement; no figure is
proposed. The pad's own accelerometer (§9.2) confirms the drive, and a check before each DECOUPLED period confirms
no contact. What the spacer and the free-running pad transmit into the wing and the electrode pods is measured on
the phantom (§4.3.1).

### 7.4 Masking noise

In every condition, OFF included, the participant hears broadband noise through **insert earphones** (not the audio
cup, whose bone element is on the mastoid, `OI-ACC-13`). The noise is not modulated at or near 40 Hz. Its level is
set for each participant, with the pad running in the DECOUPLED position before the first period, to the lowest
level at which the participant reports that they cannot hear the pad, and never above the hearing-safety level
Clinical sets. **A participant who can still hear the pad at that level cannot have O3 read**, and is reported. No
source for masking practice in vibrotactile steady-state studies was read (§17); this is a method proposal.

## 8. Procedures and schedule

| Visit | What happens |
|---|---|
| **V1 — screening and consent** | Written informed consent (§14.3). Eligibility (§6). Vestibular and headache history. Head circumference. Skin of both temples inspected and graded. Spontaneous nystagmus checked without fixation (E6). Instruments explained and practised |
| **V2 — period 1** | Helmet fitted, [electrode impedances](GLOSSARY.md#electrode-impedance) checked, FCz reference. Insert earphones, masking level set (§7.4). Pad mounted (ACTIVE or DECOUPLED by randomisation). **OFF block** (pad in place, not driven), then the **drive for the full session** (§7.2), EEG recorded throughout. The participant is seated throughout, as the pad's instructions require (`NP-IFU-001` IFU-51). Nystagmus video at drive onset and in the last minute. Ratings during the session (below). After: ratings, adverse-event questionnaire, skin inspection and skin temperature at the contact, condition guess, fitness-to-leave check |
| **Follow-up 1** | A call 24 hours after V2 [UC-415]: delayed headache, dizziness, skin |
| **V3 — period 2** | As V2, in the other condition, after the washout (§5) |
| **Follow-up 2** | As follow-up 1, after V3. Any adverse event still unresolved is followed to resolution |

**Ratings during the session without spoiling the EEG.** A rating spoken every minute (as the Fast Motion Sickness
Scale was validated, Keshavarz and Hecht 2011) puts speech and jaw-muscle activity into the EEG, at the temple. The
proposal is a rating every 5 minutes [UC-415] given by pointing or keypad, with the segment around each rating
marked and left out of the EEG analysis (§10.1). Clinical may prefer spoken ratings in a separate,
EEG-free tolerability session; the draft keeps one session per condition to keep the visit count low.

**OFF block length:** proposed 3 minutes [UC-414], eyes open, fixating a mark, so that it gives a clean baseline
spectrum.

## 9. Outcome measures

### 9.1 EEG

The helmet's own EEG: 8 channels at Fp1/2, F3/4, C3/4 and P3/4, 500 Hz, ADS1299 (`docs/reference/modality-stack.md`
modality 3), **with the FCz reference and [DRL](GLOSSARY.md#drl) that `REQ-NET-19` makes the baseline. The VNS clip is not worn**, so
the A1/A2 ear reference, which sits near the temple, is not used. Impedances are recorded at the start of each period.
Whether the helmet's [semi-dry electrodes](GLOSSARY.md#semi-dry-electrode) give a noise floor low enough for a 40 Hz somatosensory response is itself
unknown, and the OFF block measures it.

### 9.2 Delivered stimulus

A small accelerometer on the pad's housing, calibrated on the bench against acceleration at a skin-loaded fixture
(`OI-ACC-11` (a), (b)), records frequency and acceleration through each session. A second accelerometer on the
electrode pod nearest the pad records pod movement. **This, not the EEG, is the evidence for "delivers 40 Hz at the
skin".**

### 9.3 Symptoms

| Instrument | When | What it is (and what was read, §17) |
|---|---|---|
| **Misery Scale (MISC)** | Before the drive, every 5 minutes during it, at the end | A single 0–10 rating running from no problems through vague and specific symptoms (dizziness, warmth, headache, stomach awareness) to nausea and vomiting (Bos et al. 2005). Chosen because it can be given quickly and repeatedly during exposure. Abstract only: the anchors are not checked against the source |
| **Fast Motion Sickness Scale (FMS)** | Alternative to MISC, Clinical's choice | A verbal 0–20 rating validated for once-a-minute use during exposure (Keshavarz and Hecht 2011, abstract) |
| **Simulator Sickness Questionnaire (SSQ)** | Before the drive and after | A symptom checklist with nausea, oculomotor and disorientation subscales (Kennedy et al. 1993). **Not read**; its use in brief non-visual vibration exposure is Clinical's call |
| **Headache NRS** | Before, after, follow-up | 0–10 numerical rating |
| **Site discomfort NRS** | Every 5 minutes, after | 0–10 numerical rating of discomfort or pain at the pad |
| **Adverse-effects questionnaire** | After, follow-up | A structured checklist of expected effects with severity and the participant's view of relatedness, adapted from the [tDCS](GLOSSARY.md#tdcs) questionnaire proposed by Brunoni et al. 2011 (abstract read; the questionnaire itself not read): dizziness, headache, skin itching, tingling, burning, redness, discomfort, sleepiness, trouble concentrating, ear or hearing symptoms, other |

### 9.4 Vibration-induced nystagmus

Video-oculography goggles that exclude visual fixation, for the first 30 seconds of the drive and the last minute
[UC-415], scored blind to condition for slow-phase velocity and direction. **Positive: SPV greater than 2°/s**
(Dumas et al. 2017) **[cited]**, reported with its direction and whether it was sustained. **Feasibility to confirm
(ME + Clinical): the goggles must be worn with the helmet and the pad in place**, and the pad's boss must not cross
the goggle arm (`docs/reference/accessories-roadmap.md`, placement).

### 9.5 Skin

Inspection of the contact site before the drive, immediately after removal, and 30 minutes after [UC-415], graded on
a four-point visual scale (none, faint, clear, marked erythema, with oedema or broken skin recorded separately)
[UC-415]. Skin temperature at the contact immediately after removal, by contact thermometer. **No temperature limit
is set here**: the applied-part limits of [IEC 60601-1](GLOSSARY.md#iec-60601-1) and the pad's own limits (`OI-HLIM-15`) govern, and the study
records the value against them. No photograph is proposed (§14.1).

## 10. Analysis

### 10.1 The 40 Hz response (O3, O4)

**Proposed method [UC-414]**, to be fixed by Clinical with an EEG analyst before the first participant and not
changed after:

1. Band-pass and line-noise filtering that leave 40 Hz untouched (no low-pass below 45 Hz; Bae et al. 2025 low-passed
   at 43 Hz, which is why its data could not be used for this question).
2. Segments around ratings, movements and amplitude outliers removed by pre-specified rules, blind to condition.
3. The remaining data cut into epochs of 10 s (0.1 Hz resolution) and averaged in the frequency domain.
4. **SNR at 40 Hz** = the amplitude at 40.0 Hz divided by the mean amplitude of the neighbouring bins from 39 to 41 Hz,
   leaving out the two bins on each side of 40 Hz.
5. **Primary channel set:** the mean SNR of C3 and C4. Face stimulation gives a bilateral central response (Fuchs et
   al. 2026), and C3/C4 are the helmet's channels nearest the sensorimotor face area. Every channel is reported.
6. **Detection in one participant:** a spectral F-test of the 40 Hz bin against its neighbours, p < 0.05.

**Primary comparison:** SNR in ACTIVE against DECOUPLED, within participant, paired (a paired t-test, or a Wilcoxon
signed-rank test if the differences are not normal). **Secondary:** ACTIVE against OFF; the proportion of
participants with a detected response in ACTIVE, with its Clopper-Pearson interval; the same for DECOUPLED, which
estimates what the pad's sound and pickup produce on their own.

### 10.2 Tolerability (O1)

Descriptive: every adverse event and device effect by severity, relatedness and condition (§13.1); the maximum MISC
per participant and condition; the change in SSQ, headache and site discomfort from before to after; nystagmus by
participant, time and condition; skin grades and temperatures. ACTIVE is compared with DECOUPLED within participant.
**No test of significance is the pass criterion for tolerability** (§12.1): with a small n a non-significant
difference shows nothing about a rare event, and §11 says what n can.

### 10.3 What licenses reading the 40 Hz response as a response to touch

All of the following, stated before unblinding:

1. The phantom precondition passed (§4.3.1) for the channels analysed.
2. ACTIVE exceeds DECOUPLED (§10.1), so what the pad puts into the EEG without touching the skin does not explain it.
3. The participant could not hear the pad under masking (§7.4).
4. **No broadband muscle increase:** power from 20 to 150 Hz excluding 40 Hz and its harmonics, at the channels
   nearest the pad, is not higher in ACTIVE than in DECOUPLED by more than Clinical's pre-set margin [UC-414]. A
   stimulus-locked twitch of the temporalis would raise it (the artefact Fuchs et al. 2026 met at the cheek).
5. The accelerometer on the nearest pod shows no more movement in ACTIVE than the phantom's CONTACT state.

**Even then, the reading is "a 40 Hz steady-state response to the touch", not "cortical entrainment"**: 8 channels
cannot localise a source, and a steady-state response is not entrainment of endogenous oscillations (§2.1).

## 11. Sample size: options for Clinical

**Clinical picks n.** Three things can set it, and they pull to different numbers. The arithmetic below is exact for
its inputs **[derived]** (a paired t-test with the noncentral t distribution; exact binomial bounds); **the inputs
are assumptions [UC-408, UC-409]**, because no effect size for a 40 Hz response at a head site, and no rate for any
tolerability event at the temple, was found (§2).

### 11.1 To detect the EEG difference (O3)

Participants needed for a paired comparison at α = 0.05, by the assumed standardised effect dz (the mean ACTIVE −
DECOUPLED difference in SNR divided by its standard deviation):

| Assumed dz | Two-sided, 80 % power | Two-sided, 90 % power | One-sided, 80 % power |
|---|---|---|---|
| 0.5 (moderate) | 34 | 44 | 27 |
| 0.8 (large) | 15 | 19 | 12 |
| 1.0 | 10 | 13 | 8 |
| 1.2 | 8 | 10 | 6 |

The hand literature's steady-state responses are large (they are used to drive brain-computer interfaces), but they
are measured near 20–30 Hz with dense montages in shielded rooms (Ahn et al. 2016); at 40 Hz, at the temple, with 8
semi-dry channels, the effect may be much smaller. **dz = 0.5 is the cautious planning value.**

### 11.2 To bound a tolerability event (O1)

If no participant has a given event (for example, nystagmus or a moderate adverse event), the true rate is bounded
above, with 95 % confidence, by:

| n | Exact one-sided 95 % upper bound with zero events | Rule of three (3/n) | Chance of seeing at least one event if its true rate is 10 % | … if 5 % |
|---|---|---|---|---|
| 12 | 22 % | 25 % | 72 % | 46 % |
| 15 | 18 % | 20 % | 79 % | 54 % |
| 20 | 14 % | 15 % | 88 % | 64 % |
| 30 | 9.5 % | 10 % | 96 % | 79 % |
| 40 | 7.2 % | 7.5 % | 99 % | 87 % |
| 60 | 4.9 % | 5 % | > 99 % | 95 % |

**A small study cannot show that a rare event does not happen.** Twenty participants with no events leave a rate
up to 14 % compatible with the data. Bae et al. 2025 saw 4 of 30 with mild events over 8 weeks of use; one session
each is far less exposure.

### 11.3 To estimate the responder proportion (O4)

With the Clopper-Pearson two-sided 95 % interval, 16 responders of 20 give a lower bound of 56 %; 24 of 30, 61 %;
27 of 30, 74 %.

### 11.4 What the draft proposes

**n set by the tolerability bound, not by the EEG**, because tolerability is the gate's safety half: about 30
completers [UC-409] give a 96 % chance of seeing an event whose true rate is 10 %, and 30 is enough for the EEG
comparison at dz = 0.5 one-sided, or close to it two-sided. Enrolment would allow for drop-out (Clinical sets the
allowance; Bae et al. 2025 analysed 23 of 30, but over 8 weeks).

## 12. Pass criteria and the questions that change the gate

### 12.1 Proposed pass criteria, for Clinical to replace

**Every value in this table is a proposal with no derivation [UC-410, UC-411].** Clinical writes the criteria; the
principal ruled that tolerability and delivery gate the release and the EEG does not (§12.2 Q-P1).

| Part | Proposed criterion |
|---|---|
| Precondition | §4.3.1 passed before the first participant [UC-412] |
| Tolerability, safety (O1) | No serious adverse device effect. No participant withdrawn for a device-related adverse event. No device-related adverse event of more than mild severity [UC-410] |
| Tolerability, vestibular (O1) | No participant with sustained nystagmus (SPV > 2°/s, Dumas 2017, consistent in direction) in ACTIVE that is absent in DECOUPLED [UC-410] |
| Tolerability, symptoms (O1) | MISC at most 1 ("some discomfort, no specific symptoms") at every time point in at least 90 % of participants in ACTIVE; site discomfort NRS at most 3 in at least 90 % [UC-410] |
| Tolerability, skin (O1) | No erythema above "faint" 30 minutes after removal; no broken skin [UC-410] |
| Delivery (O2) | Frequency at the pad within the pad's tolerance (today ± 0.5 Hz, UC-068) throughout every session; acceleration within the pad's range at the set level (UC-258) [UC-411] |

**The EEG is not a pass criterion** (the principal, 2026-12-15, Q-P1). The comparison of §10.1 (ACTIVE SNR against
DECOUPLED at the primary channel set, p < 0.05 [UC-411]), the responder proportion, every §10.3 condition and the
phantom's figures are reported with the result, whichever way it reads, and are stated nowhere outside the design
history.

### 12.2 The principal's questions on what the gate means (all answered 2026-12-15)

| Q | Question | Options (the draft recommends the first) |
|---|---|---|
| **Q-P1** | **Is the EEG result a pass criterion of gate (3), or a characterisation reported beside it?** The gate names a "tolerability and 40 Hz entrainment study". The performance statement rests on the accelerometer (§9.2), not on the EEG, and a wellness accessory with no outcome claim does not need a brain response to be what it says it is. If the EEG gates release, a pad that is tolerated and delivers 40 Hz at the skin but shows no EEG response, or whose pickup cannot be brought under §4.3, is not released | (A) Tolerability and delivery gate the release; the EEG is reported and does not gate, and no EEG result is stated outside the design history. (B) The EEG gates too. (C) The EEG gates, and the study may run for tolerability first if §4.3 fails. **Answered 2026-12-15 by the principal: A** |
| **Q-P2** | **Does the study's tested envelope bound the released one?** The pad would be released only at or below the acceleration and session length the study tested, and a later change to its limits above them would reopen gate (3) | (A) Yes, and the study runs after `OI-HLIM-15` sets the limits, at their maximum. (B) Yes, and the study runs first, at the top of the provisional range, with the limits set no higher. (C) No coupling. **Answered 2026-12-15 by the principal: A.** The tested envelope bounds the released one, and the study waits for `OI-HLIM-15` |
| **Q-P3** | **What follows from excluding vestibular disorders (E5)?** Today the intended use excludes no vestibular condition (`NP-RM-001` §6.1), and the people the hazard falls on are those with a vestibular asymmetry (§2.3). The study cannot show the pad is tolerated by them | (A) The pad's instructions name diagnosed vestibular disorders as a reason not to use it (an [IFU](GLOSSARY.md#ifu) change, `OI-IFU-07`), and the study keeps E5. (B) The study includes a separate group with diagnosed vestibular disorders, under its own risk assessment. (C) Neither, with the residual risk accepted in `NP-RISK-002`. **Answered 2026-12-15 by the principal: A, with two additions:** the instructions also tell the wearer to use the pad seated, which reaches undiagnosed people too because it addresses the fall; and the rating of `RISK-VIBPAD-01` states the residual for people with an undiagnosed asymmetry. Drafted as `NP-IFU-001` IFU-51, held. B stays open as a later study if anyone seeks to lift the warning, and does not gate release |

## 13. Safety monitoring and stopping rules

### 13.1 What is recorded

Every adverse event, whether or not it seems related, from consent to the last follow-up, with onset, duration,
severity (mild, moderate, severe), seriousness, the investigator's judgement of relatedness to the pad, the action
taken and the outcome. **Adverse device effects, serious ones, unanticipated serious ones and device deficiencies are
recorded and reported as ISO 14155:2020 defines them and on the IRB's and the regulators' timelines** (Q-R1; the
standard's definitions are not restated here because they were not read). Device deficiencies include a pad that
loosens, overheats, changes frequency, or touches the skin in DECOUPLED.

**Expected effects**, from the risk file and Bae et al. 2025: dizziness, nystagmus, headache (`RISK-VIBPAD-01`);
irritation, redness, a contact reaction, warmth at the site (`RISK-VIBPAD-02`); discomfort at the temple.

### 13.2 Stopping one participant's session

The drive is stopped, and the participant observed until symptoms settle, on any of these [UC-413]:

- the participant asks (always, without giving a reason);
- MISC of 4 or more (a "medium" symptom of any kind), or any nausea;
- site discomfort NRS of 6 or more;
- nystagmus seen on the live video with SPV > 2°/s (the threshold is Dumas 2017; stopping on it is the proposal);
- pain, burning or broken skin at the site, or a device deficiency.

A participant stopped for a device-related effect does not start their second period until the medical monitor has
reviewed the event.

### 13.3 Pausing the study

Enrolment pauses, pending review by the medical monitor, Safety and the IRB, on [UC-413]: any serious adverse device
effect; any unanticipated adverse device effect; or two participants stopped for the same kind of device-related
effect.

### 13.4 Who monitors

A **medical monitor independent of NeurOne** (a physician named by the site) reviews every adverse event within one
working day [UC-413]. NeurOne receives safety reports as the device's manufacturer, coded by the site, with no
identifying information (§14.2). **No interlock is relaxed for the study:** the safety architecture of CLAUDE.md
§4.2 applies in a study as in use (`NP-IRB-001` §8).

## 14. Data handling

### 14.1 What is collected, and what it is

| Data | Classification |
|---|---|
| EEG, during every condition | **UHDR**: it tells us about the person (CLAUDE.md §5.1) |
| Symptom ratings, adverse events, nystagmus video, skin grades and temperatures, demographics | **UHDR** (when in doubt, UHDR, CLAUDE.md §5.1). The nystagmus video shows the eyes and is biometric |
| The pad's drive and accelerometer records | Device condition, but recorded per participant and per session, so tied to a person in the study record: held with the participant's data, not as [SHDR](GLOSSARY.md#shdr) |
| The study helmets' own SHDR | Device condition only, under the [warranty owner](GLOSSARY.md#warranty-owner)'s consent (CLAUDE.md §6.0). The site registers the study helmets, so it is the warranty owner and decides whether their SHDR uploads; SHDR names no study (`OI-PRIV-07`) |

No photograph is taken of the skin, so that the record holds no image of a face.

### 14.2 Who holds it: the question for the principal and the Privacy Lead (Q-PRIV-1)

**NeurOne never accesses UHDR**, for research or anything else (CLAUDE.md §5.1). This draft therefore proposes:

1. **The study is run by an investigator site independent of NeurOne** (the number of sites is Clinical's, C3), under its IRB's data-security plan, as
   `NP-IRB-001` §7 provides for an in-person study. The EEG leaves the helmet by the app's export path, encrypted
   (CLAUDE.md §23), into the site's research record, and is then erased from the study helmet (an erase is not a
   weakening, CLAUDE.md §5.1).
2. **NeurOne receives only the site's report**: group statistics, counts of events, and coded safety reports. No
   per-participant data, no EEG and no video reach NeurOne. The analysis code is written and fixed before the
   first participant, so NeurOne's engineering need not see a participant's data to specify it.

**The question.** CLAUDE.md §5.1 gives researchers "anonymized aggregate only". Read strictly, that would deny the
site's own investigators the per-participant EEG they must inspect for artefact and analyse. The ordinary research
reading is that a participant's written consent, under an IRB, lets the site hold the data the study collects, and
that §5.1's line governs what NeurOne and outside researchers get. **This draft takes the ordinary reading and does
not assume it is right.** If the strict reading holds, the per-participant analysis has to run where the data are,
with only aggregates leaving, and the artefact review of §10.3 changes accordingly. Also for the same ruling:
whether a coded per-event safety report to NeurOne, which vigilance requires, is consistent with §5.1.

### 14.3 Consent

- **The study has its own written informed consent**, as `NP-IRB-001` §6 provides for an in-person study: what the
  pad does, what is measured, the expected effects (§13.1), that the participant can feel which session is which,
  that no benefit is expected, how the data are held (§14.2), and the right to withdraw at any time without giving a
  reason. Whether data collected before a withdrawal are kept or destroyed is the participant's choice at withdrawal,
  unless the IRB rules otherwise.
- **The research consent layers L1–L4 (CLAUDE.md §6.2) are not this study's consent and are not touched by it.** They
  govern anonymised extracts from a person's own device (§5.3). Taking part neither reads nor sets any layer, the
  study's data never enter that pipeline, and withdrawing from the study does not change a participant's layers, nor
  the other way round. A participant's own NeurOne app, if they have one, never receives study data.
- **Treatment consent (CLAUDE.md §6.4).** If the helmet drives the pad, the app refuses the protocol without consent
  for the pad's modality (`NP-IFU-001` IFU-49, which names the vestibular hazard and seated use). The participant gives it in the
  app as well; the written study consent says more than IFU-49 and does not replace it. This study's results are
  what IFU-49's text would then cite (Clinical).

## 15. What the study cannot show

- **Any outcome.** Nothing about cognition, memory, attention, mood, sleep or disease, and no claim may cite it.
- **Entrainment of endogenous gamma.** It measures a steady-state response (§2.1, §10.3).
- **Where a response comes from.** Eight channels cannot localise a source.
- **Rare events.** With about 30 participants, an event with a true rate under roughly 10 % can be missed (§11.2).
- **Tolerability in the people the vestibular hazard falls on.** People with a vestibular asymmetry, diagnosed ones
  excluded (E5) and undiagnosed ones present only by chance; in healthy people with symmetric function, skull
  vibration rarely causes nystagmus at all (§2.3). A clean result here does not show that the pad is safe for them.
  The instructions name diagnosed disorders and require seated use (`NP-IFU-001` IFU-51), and the residual for
  undiagnosed people is stated in the rating of `RISK-VIBPAD-01` (§12.2 Q-P3).
- **Repeated or long-term use.** Two sessions per person, not daily use over weeks (Bae et al. 2025's exposure).
- **Other populations**: older adults beyond the enrolled range, people with headache disorders, children.
- **The pad with other modalities.** The product pairs the pad with 40 Hz audio (`docs/reference/accessories-roadmap.md`,
  firmware); the study masks sound on purpose. Tolerability of the combination is untested.
- **Other sites, pads or drives.** A different coordinate, actuator, housing, orientation or driver, or the hub's
  driver if a bench driver was used (§7.2).
- **That the pad's limits are right.** It shows tolerability inside the envelope tested, not where the envelope's
  edge should be (`OI-HLIM-15`).

## 16. What Clinical still owes

| # | Item | Where |
|---|---|---|
| C1 | n, and the drop-out allowance | §11 |
| C2 | The pass criteria | §12.1 |
| C3 | The site or sites, the investigator, the medical monitor | §4.4, §13.4 |
| C4 | The cost | Not estimated here: drivers are the site, IRB and registry fees, the video-oculography goggles, the phantom, and participant payments |
| C5 | The instruments: MISC or FMS; whether SSQ; the adverse-effects checklist's items | §9.3 |
| C6 | The age range, any stratification, and the exclusion windows of E7, E10, E11 and E12 | §6 |
| C7 | The stopping thresholds and the pause rule | §13 |
| C8 | The schedule figures: washout, rating interval, follow-up, nystagmus and skin time points, the skin scale | §5, §8, §9 |
| C9 | The analysis parameters, fixed before the first participant | §10.1, §10.3 |
| C10 | One side or both; a control-frequency period or not; a separate spoken-rating session or not | §7.1, §5, §8 |
| C11 | Masking: the earphones, the noise and the hearing-safety ceiling | §7.4 |
| C12 | **Repeated use.** The proposals' per-day limit is advice in the instructions, set to the daily schedule the study tests (L6), and the cumulative limit reaches only as far as the study runs (L7). This draft tests two sessions per person and no daily schedule (§15). Either a repeated-use arm, daily for the weeks the evidence is to cover, reporting whether symptoms rise with daily exposure, or L6's advice rests on Bae et al. 2025's schedule, at an amplitude that paper does not state, and says so | §5, §8, §15; `OI-HLIM-15` L6, L7 |
| C13 | **Contact force.** The static force of the pad on the skin is neither set nor recorded, so the skin and discomfort results have no force to be read against. The proposals set it at most 3.0 N on the 30 mm face (L4); the study runs at the released mount's preload and records it | §7.1, §9.3, §9.5; `OI-HLIM-15` L4 |
| C14 | **The bottom of the range.** The study runs only at the maximum acceleration, so nothing checks that 0.6 G is felt at the temple (L2, a performance bound). A short perception check at the lowest level, or the floor's question left to the bench | §7.2; `OI-HLIM-15` L2 |
| C15 | **Acceleration at the skin on a head.** The housing accelerometer is calibrated on a skin-loaded fixture (§9.2), and a fixture's load is not a head's. How the delivered acceleration at the skin is shown on participants' heads, or the fixture's transfer shown to hold on a head | §9.2; `OI-HLIM-15` L1 |
| C16 | **Onset.** The 2 s ramp (L8, no source, `UC-403`) is run but not rated: whether onset is comfortable is asked at the start of the drive, or the ramp stays a comfort choice with no evidence | §7.2, §9.3; `OI-HLIM-15` L8 |
| C17 | **Balance after the session.** Nystagmus is looked for, postural sway is not. Whether a sway measure after the drive is added, so that L1 rests on more than the absence of nystagmus over minutes | §9.4; `OI-HLIM-15` L1 |
| C18 | **How the drive is stopped (with EE).** §13.2 stops the drive but says neither how nor how fast. With a bench driver no [safety MCU](GLOSSARY.md#safety-mcu) cuts it, so the stop is the investigator's: a hardware stop within reach, and the time it takes, stated (L10 proposes that a fault cuts the pad's drive at once) | §7.2, §13.2; `OI-HLIM-15` L10 |

**Owed by others before the study can start:** the pad and its drive fixed (`OI-ACC-11`, EE + ME); the boss
coordinate (`OI-TSHELL2-09`, ME); the pad's limits (`OI-HLIM-15`, Clinical + Systems); the phantom precondition
(§4.3.1, EE); the decoupling spacer and goggle fit (§7.3, §9.4, ME); Q-R1 (Regulatory); Q-PRIV-1 (the principal with
the Privacy Lead).

## 17. References, and what was read of each

Read in this draft's preparation on 2026-12-13 and 2026-12-14, through Europe PMC. "Full text" means the article's
full text was read for the passages used; "abstract" means only the abstract was read.

| Source | Read |
|---|---|
| Bae S, Ha J, Choung RS, et al. Improvement of neuropsychological and cognitive functions in older adults through transcranial vibroacoustic stimulation: a double blind, randomized, comparative trial. *Front Aging Neurosci* 2025;17:1526088. doi:10.3389/fnagi.2025.1526088 | Full text: Methods §2.2, §2.3, Results (adverse events) |
| Dumas G, Curthoys IS, Lion A, Perrin P, Schmerber S. The skull vibration-induced nystagmus test of vestibular function: a review. *Front Neurol* 2017;8:41. doi:10.3389/fneur.2017.00041 | Full text: healthy subjects, frequency, site, method, the 2°/s criterion, its table of studies (Lackner and Graybiel 1974 from it) |
| Fuchs X, Schubert J, Heed T. From head to toe: efficient somatosensory mapping with fast stimulation and multivariate pattern analysis. *NeuroImage Rep* 2026. doi:10.1016/j.ynirp.2026.100378 | Full text: stimulus, montage, cheek topography and artefact |
| Ahn S, Kim K, Jun SC. Steady-state somatosensory evoked potential for brain-computer interface: present and future. *Front Hum Neurosci* 2016;9:716. doi:10.3389/fnhum.2015.00716 | Full text. Snyder 1992, Noss et al. 1996, Tobimatsu et al. 1999 and Breitwieser et al. 2012 only as it reports them |
| Kvašňák E, et al. Effects of 40 Hz brain stimulation across modalities: a comparative narrative review. *Brain Sci* 2026;16:808. doi:10.3390/brainsci16080808 | Full text: §1.1 terminology only |
| Kim Y, Choudhary A, Kim H, Teale P, McConnell B, Al Borno M. Comparing vibrotactile stimulation to combined visual and auditory stimulation for 40 Hz gamma entrainment. *Sci Rep* 2026. doi:10.1038/s41598-026-60911-1 | Abstract only |
| Galambos R, Makeig S, Talmachoff PJ. A 40-Hz auditory potential recorded from the human scalp. *PNAS* 1981;78:2643–7. doi:10.1073/pnas.78.4.2643 | Abstract only |
| Blanco-Pareja M, Escudero-Medina R, Pérez-Fernández N. Age-related increase in skull vibration-induced nystagmus slow-phase velocity … *Audiol Res* 2026. doi:10.3390/audiolres16050128 | Abstract only |
| Bos JE, MacKinnon SN, Patterson A. Motion sickness symptoms in a ship motion simulator: effects of inside, outside, and no view. *Aviat Space Environ Med* 2005;76:1111–8 | Abstract only; the MISC anchors not checked |
| Keshavarz B, Hecht H. Validating an efficient method to quantify motion sickness. *Hum Factors* 2011;53:415–26. doi:10.1177/0018720811403736 | Abstract only |
| Kennedy RS, Lane NE, Berbaum KS, Lilienthal MG. Simulator Sickness Questionnaire. *Int J Aviat Psychol* 1993;3:203–20 | **Not read** |
| Brunoni AR, Amadera J, Berbel B, et al. A systematic review on reporting and assessment of adverse effects associated with transcranial direct current stimulation. *Int J Neuropsychopharmacol* 2011;14:1133–45. doi:10.1017/S1461145710001690 | Abstract only; its questionnaire not read |
| Bang H, Ni L, Davis CE. Assessment of blinding in clinical trials. *Control Clin Trials* 2004;25:143–56. doi:10.1016/j.cct.2003.10.016 | Abstract only |
| ISO 14155:2020, Clinical investigation of medical devices for human subjects — Good clinical practice | **Not read** (not reachable) |

**Not found, and looked for:** any steady-state EEG response to vibration of the face or head at any frequency; any
40 Hz vestibular data in healthy people; any rate of any tolerability event at the temple from a single session; a
read source for masking practice in vibrotactile steady-state studies. Two research passes for this draft stopped
before reporting; the sources above were read directly.

## Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| 1 | 2026-12-14 | NeurOne Systems Engineering | **First issue, DRAFT, for Clinical to finalise (`OI-ACC-12` (b)).** Objectives stated for a performance statement only; a two-period crossover of the pad on the skin against the same pad driven off the skin, with an OFF baseline and masking noise; the pad's own 40 Hz pickup bounded on a phantom before any participant; tolerability by MISC, SSQ, nystagmus under video-oculography (SPV > 2°/s, Dumas 2017), headache, discomfort and skin; sample-size options; proposed pass criteria and stopping rules, every figure a proposal (UC-408 to UC-416); data held by an independent site, NeurOne receiving aggregates only (Q-PRIV-1); three questions for the principal on what gate (3) means (§12.2), all answered on 2026-12-15 before the first issue merged: the EEG is reported and does not gate the release (Q-P1, A), and the pad is released only within the envelope the study tested, with the study waiting for `OI-HLIM-15` (Q-P2, A); and the pad's instructions name diagnosed vestibular disorders and require seated use, with the undiagnosed residual stated in the rating of `RISK-VIBPAD-01` (Q-P3, A, `NP-IFU-001` IFU-51). |
| 2 | 2026-12-20 | NeurOne Systems Engineering | **§16: new C12 to C18 for Clinical, from checking this draft against the `OI-HLIM-15` proposals: repeated daily use (L6, L7), contact force (L4), whether 0.6 G is felt (L2), acceleration at the skin on a head (L1), a rating of onset with the 2 s ramp (L8), postural sway after the drive (L1), and how and how fast the drive is stopped, with a bench driver having no safety-MCU cutoff (L10); raised as `OI-ACC-14`. §4.2: the limits are proposed, not being drafted, and the request is linked. Still DRAFT; no figure adopted.** |

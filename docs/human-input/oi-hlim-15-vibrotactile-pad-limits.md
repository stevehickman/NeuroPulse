# Request for Clinical and Systems: OI-HLIM-15, the limits proposed for the 40 Hz vibrotactile pad

**Status:** Q1, Q2 and Q5 SENT 2026-12-20 to Clinical on GitHub [#563](https://github.com/stevehickman/NeuroPulse/issues/563#issuecomment-7889474617); the reviewer is not named yet. Q2's Systems half and Q3 SENT 2026-12-20 to Systems on GitHub [#563](https://github.com/stevehickman/NeuroPulse/issues/563#issuecomment-7889493132), with Firmware and EE on Q3's cost; the Systems owner is not named yet. **Q4 ANSWERED 2026-12-20 by [the principal](../GLOSSARY.md#the-principal): A, refused** (§4). Q1, Q2, Q3 and Q5 not answered. Drafted 2026-12-15 for `OI-HLIM-15`. **Every limit below is a proposal.** None is adopted,
none is in force, and nothing in the repository may act as if one were: no constant, validator rule or hub refusal is
built from this file ([the principal](../GLOSSARY.md#the-principal), 2026-12-15: record as proposals pending Clinical approval, without code changes).
Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#563](https://github.com/stevehickman/NeuroPulse/issues/563) (named by `OI-HLIM-15`) and
[#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad).

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-HLIM-15` in `docs/status/pending-decisions.md`;
`docs/reference/health-limits.md` row 16 and §9).

**To:** Clinical (a clinical reviewer; none is named) and Systems, who own `OI-HLIM-15`; the limits are a safety
control, so adopting them is Clinical and Systems' with the principal's decision (`CLAUDE.md` §18). Q4 is the
principal's. Firmware and EE on what Q3 costs.

**Response needed:** for each of Q1 to Q5, the option chosen, a short rationale (`CLAUDE.md` §18 wants a derivation),
anything that would reopen it, and a name, role and date for each answer.

## 1. Why this is asked now

The pad is released as a wellness accessory with no outcome claim once three gates pass (`NP-ACC-PRIORITY-001` §8,
`OI-ACC-10`, closed 2026-12-07). Gate (2) needs limits for the pad, and until this file it had one figure: an
acceleration range of 0.6–1.2 G at the skin with no derivation (`UC-258`). It had no session, per-day or cumulative
limit, no contact force, no temperature limit and no fault behaviour. Its hub driver is a stub (`np_mod_t2_stubs.c`), and
its slot has no safety-MCU enable line ("VIBROTACTILE is not safety-MCU gated", `np_session_runner.c`).

The pad as it stands (`docs/reference/accessories-roadmap.md`): a 30 mm [Shore](../GLOSSARY.md#shore-hardness) 30A silicone pad at the temple, over the
temporal fossa (`OI-TSHELL2-09`; off the mastoid since `OI-ACC-13`). It runs a 40 Hz sine from a crystal clock,
continuously, with a 20-minute session target and a 2 s ramp up and down. The actuator is a passive voice coil from a
bench shortlist (`OI-ACC-11`), and nothing is selected. The hazards entered are `RISK-VIBPAD-01` (vestibular) and
`RISK-VIBPAD-02` (skin), in `NP-RISK-002` §4.5 and §4.6. Both are unrated.

## 2. What the sources say (read 2026-12-15)

"Full text" means the text was read in full from Europe PMC (`www.ebi.ac.uk/europepmc`). Nothing below comes from memory.

| Source | Read how | What it says that bears on the pad |
|---|---|---|
| Dumas G, Curthoys IS, Lion A, Perrin P, Schmerber S. The skull vibration-induced nystagmus test of vestibular function: a review. *Front Neurol* 2017;8:41. PMC5343042 | Full text | Healthy subjects: "The same stimulus in healthy asymptomatic subjects has little or no effect"; "the specificity 94% in normal subjects" (Sinno 2021: "100 normal subjects were explored"). The clinical stimulus is 100 Hz, about 1 mm in Table 1, applied "with a pressure of about 10 N or 1 kg", for "about 5–10 s". Frequency: "a large range of frequencies (40–150 Hz) have been shown to induce SVIN" in total unilateral loss; "Stimulation at 20 Hz is not effective, and progressively stronger responses are obtained for stimuli between 60 to 120 Hz … around 100 Hz being optimal"; "SVIN SPV were significantly higher at 100 Hz and 60 Hz than at 30 Hz". Site: "mastoid stimulation elicits higher SVIN SPV than vertex or cervical stimulation", but "in cases of SCD or other pathologies associated with a third window, vertex stimulation is more efficient than mastoid stimulation". Frontal (Fz), vertex and occipital sites did not differ at 60 and 100 Hz in 15 patients. "Stimulation applied on the tip of the mastoid process must be avoided" (neck proprioceptors) |
| Sinno S, Schmerber S, Perrin P, Dumas G. Fifty years of development of the skull vibration-induced nystagmus test. *Audiol Res* 2021;12(1):2. PMC8788279 | Full text | "A minimum vibration amplitude of 0.2 mm was suggested and a frequency of 100 Hz was reported as preferable for effective testing. Vibratory stimulation of amplitude <0.1 mm and frequency <20 Hz were reported as poorly efficient or ineffective." It reports Dumas, Michel, Lavieille, Ouedraogo, *Ann Otolaryngol Chir Cervicofac* 2000;117:299–312, **which was not read**. Neither text says whether 0.2 mm is peak or peak-to-peak. "No significant nystagmus is generally observed in healthy subjects" |
| Todd NPM, Rosengren SM, Colebatch JG. Tuning and sensitivity of the human vestibular system to low-frequency vibration. *Neurosci Lett* 2008;444:36–41. DOI 10.1016/j.neulet.2008.08.011 | Abstract only | Whole-head vibration in the transmastoid plane gives a vestibulo-ocular response "highly tuned … with a best frequency of about 100 Hz", at "intensities of less than −70 [dB](../GLOSSARY.md#db) re 1g", "15 dB lower than the threshold of hearing for bone-conducted sound". The response at 40 Hz is not in the abstract |
| Bae JH et al. Improvement of neuropsychological and cognitive functions in older adults through transcranial vibroacoustic stimulation: a double blind, randomized trial. *Front Aging Neurosci* 2025;17:1526088. PMC12371538 | Full text | The only head-worn 40 Hz exposure found. Silicone pads "positioned to touch the forehead … and both sides of the head". Used "twice daily (excluding weekends) for 15 min per session" for 8 weeks, at 40 Hz against 20 Hz, with no sham. Amplitude is given only as sound sources "delivered at approximately 30 dB through [bone conduction](../GLOSSARY.md#bone-conduction)"; no acceleration or displacement. "Of the 30 participants enrolled … 4 (13.3 %) reported mild adverse events, none of which required trial discontinuation. The most common events were intermittent headaches (n = 1) and dizziness (n = 1), each reported approximately twice during the study period. Additionally, 2 participants reported discomfort around the temples associated with device use." The arm of each event is not given |
| Corral-López I et al. Comparative analysis of sitting pressures in individuals with spinal cord injury. *Front Public Health* 2025. PMC12745250 | Full text | "a pressure approximately double the capillary closing pressure, applied for 2 h, causes irreversible ischaemic damage to tissue, and pressures lower than this threshold or of shorter duration are unlikely to cause necrosis", citing Ricci, Bayer and Orgill, *Plast Reconstr Surg* 2017;139:275e (not read) |
| Landis EM, 1930: capillary pressure of about 32 mmHg | **Not read.** Seen cited in secondary texts only (PMC9356806, full text: "less than 32 mmHg for the standard") | The 32 mmHg figure used in §3 L4. Checking it at source is `OI-HLIM-19` |
| Smulders M et al. Dense 3D pressure discomfort threshold map of the human head, face and neck. *Appl Ergon* 2023;107:103919 | Abstract only | "Medium pressure discomfort was found in the neck back, forehead and temple regions". No figure in the abstract; the data set (4TU.ResearchData, DOI 10.4121/21482328) was not opened |
| [ISO](../GLOSSARY.md#iso) 2631-1:1997 (whole-body vibration) | Scope seen in a search snippet only ([ANSI](../GLOSSARY.md#ansi) blog) | "applicable to motions transmitted to the human body as a whole through the supporting surfaces". **Does not apply** to a small contact on the head |
| ISO 5349-1 (hand-transmitted vibration) | Title only | Hand-transmitted vibration. **Does not apply** |
| Directive 2002/44/EC (workers, vibration) | Not read | Sets exposure values for hand-arm and whole-body vibration at work. **Not adopted**: neither class covers the head through a small contact |
| [IEC 60601-1](../GLOSSARY.md#iec-60601-1) Table 24 (applied parts in contact with skin) | Not read (paywalled); a forum post only | The repository already holds 42 °C against the standard's 43 °C (`CLAUDE.md` §3; `OI-BIBPBM-03`) |
| Head vibrotactile perception thresholds at about 40 Hz | Not found | No study giving a felt threshold at the temple was read. The 0.6 G minimum stays unsourced (`UC-258`) |
| [IEC](../GLOSSARY.md#iec) 60335-2-32 (household massage appliances); [FDA](../GLOSSARY.md#fda) 21 [CFR](../GLOSSARY.md#cfr) 890.5975 and 890.5660 | Not read | Unknown whether either sets a vibration exposure limit |

**What the sources settle and what they do not.** No standard sets a limit for vibration applied to the head through a
small contact, so none is adopted to have a number. The vestibular system responds to head vibration at far below the
pad's level (Todd 2008). No acceleration in the pad's range can therefore be argued vestibularly inert, and the
vestibular limit has to rest on whether a stimulus provokes nystagmus or symptoms, not on whether it reaches the
labyrinth. The nystagmus literature gives one such figure, the amplitude below which the clinical test stops working in
patients. It gives none for healthy people at 40 Hz at the temple for 20 minutes. Bae 2025 is the only head-worn 40 Hz
exposure found, and its amplitude is not stated, so it bounds the schedule and not the level.

## 3. The proposed limits

The pad's acceleration and displacement at 40 Hz are related by a = (2πf)²·d: (2π·40)² ≈ 63,165 s⁻², so 1.2 G peak
(11.77 m/s²) is 0.186 mm peak and 0.6 G is 0.093 mm.

| # | Limit proposed | Source or derivation (`CLAUDE.md` §18 rank) | Where it would be enforced |
|---|---|---|---|
| L1 | **Peak acceleration at the skin ≤ 1.2 G at 40 Hz.** The foundational value is a displacement, d_max = 0.2 mm, and the ceiling in G is computed from it: a_max(f) = (2πf)²·d_max, which is 1.29 G at 40 Hz. 1.2 G sits 0.6 dB below it. **1.2 G holds only if 0.2 mm is a peak amplitude.** If it is peak-to-peak, d_max is 0.1 mm and a_max is 0.64 G (Q1). | **Research:** the smallest amplitude suggested for an effective vibration-induced nystagmus test (Sinno 2021, reporting Dumas 2000). It is conservative on frequency (40 Hz is less effective than the test's 100 Hz) and on site (the temple is not the mastoid), and it was measured in patients, not healthy users. It does not cover 20 minutes: the test lasts 5–10 s. | The validator and compiler refuse above 1.2 G (built: `VIBROTACTILE_MAX_G`). The hub driver refuses a gain above its limit at load and at dispatch when built (`REQ-FWHUB-78`). **Hardware:** the amplifier's full-scale output into the selected actuator on the skin-loaded fixture cannot exceed 1.2 G, the only layer a Class B fault cannot defeat (`OI-ACC-11` bench). |
| L2 | 0.6 G minimum, kept as a **performance bound, not a health limit**: the stimulus must be felt | None found (`UC-258` stays) | Validator and compiler (built) |
| L3 | **Frequency: 40 Hz, and a drive outside 40 ± 0.5 Hz is refused, never locked to 40.** No health limit on harmonics. | **Direction from research:** the vestibular response grows from 40 Hz toward 100 Hz (Dumas 2017), so the hazard is a drive above 40 Hz, and a fixed 40 Hz meets it. **Implementation:** a crystal-derived sine holds ppm. The ± 0.5 Hz is still unsourced (`UC-068`). On harmonics, by the L1 criterion, a 0.1 mm displacement at 120 Hz would take 5.8 G, so they are not a vestibular term; their audibility and heating are bench items (`OI-ACC-11`). | Hub refusal (the struct's "firmware locks to 40000 ± 500", `np_hub_types.h`, describes a clamp; the driver must refuse when built) |
| L4 | **Static contact force ≤ 3.0 N** on the 30 mm face. The foundational value is a pressure, P = 32 mmHg (4.27 kPa), and the force is F = P·A, with A = π(15 mm)² = 7.07 cm². It moves if the face's area moves. | **Research, unverified at source:** capillary closing pressure (Landis 1930, cited second-hand; `OI-HLIM-19`). It has twice the margin in pressure, and the session is far below 2 h, against the pressure-time rule (Corral-López 2025, citing Ricci 2017). Bae 2025's two reports of temple discomfort show that the site is sensitive. The 10 N of the nystagmus test is for seconds, not minutes. | **Mechanical:** a spring-loaded mount with a fixed preload and a stroke stop, so the headset's fit (the [Boa](../GLOSSARY.md#boa) dial, `CLAUDE.md` §4.4) cannot add force. Verified on the bench fixture. |
| L5 | **Session length ≤ T_tested**, the longest session the tolerability study tests and passes at 1.2 G. Recommended: the study tests the 20-minute product target. | **Research (NeurOne's own study).** Bae's 15 minutes is the only head-worn figure, at an unknown amplitude. | Validator and compiler: a refusal (Q4) of a `vibrotactile_40hz` block whose run time exceeds it. The hub refuses the same at load (`np_runner_load()`, as `REQ-FWHUB-78` (g)). Nothing truncates a block. |
| L6 | **Per day: no enforced limit.** The [IFU](../GLOSSARY.md#ifu) advises the daily schedule the study tests (recommended: Bae's two sessions a day). A per-day limit is adopted only if the study finds symptoms that rise with daily exposure. | The principal's rule of 2026-11-13 (`health-limits.md` §8.3: no limit where research states none; Bae gives a schedule, not a limit). The headset has no clock, and a per-day count would be kept in the app from session history and would not hold in [Autonomous operation](../GLOSSARY.md#autonomous) (`OI-HLIM-01` Q3 A). | IFU |
| L7 | **Cumulative: none.** The evidence reaches only as far as the study runs (Bae: 8 weeks). | None found | None |
| L8 | **Ramp of 2 s up and 2 s down** at a session's start and end, as a comfort control | **None** (`UC-403`) | Hub driver |
| L9 | **Contact face ≤ 42 °C** | `CLAUDE.md` §3's figure for the [PBM](../GLOSSARY.md#pbm) scalp limit (IEC 60601-1 states 43 °C, `OI-BIBPBM-03`) | **By design first.** The bench shows the face cannot reach 42 °C at the amplifier's maximum output for the longest session, nor with DC stuck on the coil (a DC-blocking capacitor or a fuse makes that fault safe). An [NTC](../GLOSSARY.md#ntc) read by the [safety MCU](../GLOSSARY.md#safety-mcu) is added only if the bench cannot show it. |
| L10 | **A fault stops the drive at once, with no ramp down.** Faults: loss of the heartbeat or [watchdog](../GLOSSARY.md#watchdog), a hub fault, the pad disconnected, a refused command, a session stop. | **Mechanical:** a voice coil rings down within a few cycles, and a sudden stop has no hazard of its own (unlike [tDCS](../GLOSSARY.md#tdcs), `OI-FMEA-08`). | **A safety-MCU enable line in series with the pad's amplifier** (Q3), so the 1.5 s watchdog cutoff covers the pad as it covers every other stimulation output (`CLAUDE.md` §4.2) |

**Exclusions for the instructions for use, proposed for Clinical (not limits):**
- a known vestibular disorder: unilateral or bilateral loss, Ménière's disease, superior canal dehiscence or another third-window condition, where the vertex is a more efficient site than the mastoid (Dumas 2017);
- recent ear or skull surgery;
- broken or irritated skin at the site.

## 4. Questions

**Q1 (Clinical): how is Sinno 2021's 0.2 mm, the foundational value of L1, to be read?**
- **A: peak amplitude.** The ceiling is 1.29 G at 40 Hz, and 1.2 G holds.
- **B: peak-to-peak.** The ceiling is 0.64 G, and the pad's range shrinks to 0.6–0.64 G, close to a single level. The
  study then tests 0.64 G.
- **C: the figure does not transfer**, because it was found in patients with vestibular loss at the mastoid for seconds,
  and the ceiling is set by the study alone at the level it tests.
- *Recommended: C for what is adopted, with A as the working figure that the study tests at 1.2 G.* Reading the original
  (Dumas 2000) decides between A and B (`OI-HLIM-19`).

**Q2 (Clinical and Systems): do you accept L1 to L10 as proposed?** Answer yes or no for each limit; for a no, give the
change.

**Q3 (Systems, with Firmware and EE; the principal decides): does the pad get a safety-MCU enable line?**
- **A: yes, a new enable bit.** Bit 14, `NP_SAFETY_EN_*`, in series with the amplifier's shutdown pin. **Cost:** a Class C
  wire change. `NP_SAFETY_MAX_CHANNELS` goes from 14 to 15, which widens the [SPI](../GLOSSARY.md#spi) frame's per-channel arrays
  (`current_ua`, `area_mcm2`, `wave_class`, `phase_us`), and `NP_SAFETY_EN_ALL_MASK` (`0x3FE1`) gains the bit.
  The pad carries no charge, so its charge-channel slot is unused.
- **B: no.** Follow the audio precedent (`NP-HW-AUDIO-001` §5: no current, light or field), and rely on L1's hardware
  full-scale bound plus Class B refusals.
- *Recommended: A.* The pad delivers mechanical energy into the head and carries a vestibular hazard of its own
  (`RISK-VIBPAD-01`), so it is a stimulation output under `CLAUDE.md` §4.2. Under B a hung [main processor](../GLOSSARY.md#main-processor) leaves it
  running.

**Q4 (the principal): a session longer than L5: refused, or acknowledged?**
- **A: refused, with no acknowledgement.** The pad is released only inside the exposure the study tested, as a session
  past a limits-block limit is on a [T1](../GLOSSARY.md#t1) helmet (`NP-NPPS-REF-001` `REQ-NPPS-64`).
- **B: acknowledged** under `SWR-SS-02`, as a health limit is today.
- *Recommended: A.*

> **Answer (the principal, 2026-12-20): A.** A pad session longer than L5 is refused, and no acknowledgement clears it,
> from any app and on any helmet. **What it binds, and what it does not:** it decides how L5 is enforced, not L5 itself.
> L5 is still a proposal (Q2, with Clinical and Systems), so nothing is refused today and nothing is built from this
> answer. Once L5 is adopted, the validator and compiler refuse such a session before signing, and the hub refuses it at
> load (§3). **Rationale:** the pad is released only inside the exposure the tolerability study tested, as a session
> past a limits-block limit is on a T1 helmet (`REQ-NPPS-64`). **Reopens if** Clinical classes L5 as a health limit a
> user may knowingly exceed, or the study finds no effect of session length.

**Q5 (Clinical): the IFU exclusions in §3.** Accept, change or add to them.

## 5. What the tolerability study must confirm (`OI-ACC-12` (b))

These limits are what the study tests. To support them it must:
1. run the pad at the **top of the range** it will ship with (1.2 G, or Q1's figure), at the temple, for the **full
   session (L5)**, on the selected actuator and mount;
2. look for nystagmus during and after stimulation, without visual fixation (video-oculography or Frenzel lenses), and
   for postural sway after the session, so that L1 rests on more than seconds of a clinical test;
3. record dizziness, headache and discomfort at the temple (Bae 2025 found all three) and redness at the contact, at the
   L4 preload (`RISK-VIBPAD-02`);
4. measure skin temperature at the contact (L9);
5. run the **daily schedule** the IFU will advise (L6), for as many weeks as the evidence is to cover (L7), and report
   whether symptoms rise with daily exposure;
6. confirm that 0.6 G is felt at the temple (L2) and that onset with the 2 s ramp is comfortable (L8);
7. measure acceleration at the skin on the head, not only on the fixture, because a fixture's load is not a head's;
8. exclude the people §3 excludes, and record anyone who would have been excluded but was not.

**Against the draft protocol (checked 2026-12-20):** [`NP-CLIN-VIBPAD-001`](../np_clin_vibpad_001.md) Rev 1 covers 1, 4
and 8. It covers 2 without postural sway, 3 without a contact force, 6 without the floor or a rating of onset, and 7 on
a fixture only, and it does not cover 5 (two sessions per person). Those gaps are its §16 C12 to C18 and `OI-ACC-14`.

## 6. What happens after the answers

Each answer is recorded in `docs/reference/health-limits.md` §9 and in `OI-HLIM-15`, and logged. Adopted limits are then
built: the constants in `common/npps/constants.json`, the validator and compiler refusals, and the hub refusals. They are
not built before then.

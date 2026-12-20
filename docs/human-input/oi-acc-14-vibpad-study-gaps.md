# Request for Clinical: OI-ACC-14, what the draft vibrotactile pad study does not yet test against the pad's proposed limits

**Status:** SENT 2026-12-20 to Clinical (GitHub #31, [comment 7895336393](https://github.com/stevehickman/NeuroPulse/issues/31#issuecomment-7895336393)); the reviewer is not named. Q1 to Q7 not answered. Recommends Q1 B,
Q2 A, Q3 A, Q4 B, Q5 A, Q6 A, Q7 A (§3). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#31](https://github.com/stevehickman/NeuroPulse/issues/31) (the pad's issue, which groups `OI-ACC-11`,
`OI-ACC-12`, `OI-ACC-14` and `OI-HLIM-15`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-ACC-14` in `docs/status/pending-decisions.md`; owning entry
[`NP-CLIN-VIBPAD-001`](../np_clin_vibpad_001.md) §16, items C12 to C18). Drafted 2026-12-20.

**To:** Clinical, who owns the protocol and rules on every question. Q7 is asked with EE (Electrical Engineering).

**Response needed:** an option for each of Q1 to Q7 (§3), a short rationale (`CLAUDE.md` §18), anything that would reopen
it, and a name, role and date.

## 1. Why this is asked now

The 40 Hz vibrotactile pad is released only within the envelope its tolerability study tested ([the principal](../GLOSSARY.md#the-principal),
2026-12-15, `NP-CLIN-VIBPAD-001` §12.2 Q-P2). The study waits for the pad's limits (`OI-HLIM-15`) and runs at their
maximum. The limits are now proposed, L1 to L10, pending Clinical and Systems
([request](oi-hlim-15-vibrotactile-pad-limits.md), §3), and that request's §5 lists eight things the study must
confirm for the limits to rest on it.

The draft protocol (`NP-CLIN-VIBPAD-001` Rev 2, DRAFT) was checked against them on 2026-12-20. **It agrees** on
acceleration (the top of the range), frequency, session length (the full 20 minutes), contact temperature and the
exclusions. Seven items are missing or covered only in part. They are its §16 items C12 to C18, and each is a question
below. **Nothing here is decided:** no limit is adopted, and the protocol's figures are all proposals.

## 2. What is known

- **Repeated use.** The draft gives each participant two sessions, 48 hours apart (§5, §8). The only head-worn 40 Hz
  vibration trial, Bae et al. 2025 (*Front Aging Neurosci* 17:1526088), ran 15 minutes twice a day on weekdays for 8
  weeks. It saw 4 mild events in 30 participants (headache 1, dizziness 1, temple discomfort 2), at an amplitude it
  gives only as "~30 [dB](../GLOSSARY.md#db) [bone conduction](../GLOSSARY.md#bone-conduction)".
- **The vestibular hazard is acute.** It shows as nystagmus and dizziness during and shortly after stimulation (Dumas
  et al. 2017). The skin hazard at the contact (`RISK-VIBPAD-02`) depends on pressure and time, and could build with
  repeated use.
- **Contact force.** The proposed L4 is a static force ≤ 3.0 N on the 30 mm face (32 mmHg capillary closing pressure ×
  7.07 cm²; Landis 1930, not yet checked at source, `OI-HLIM-19`).
- **The instructions require seated use** (`NP-IFU-001` IFU-51, held). The fall the vestibular hazard leads to happens
  when the wearer stands up.
- **The study may use a bench driver** if the helmet cannot yet drive the pad (§7.2). A bench driver has no
  [safety MCU](../GLOSSARY.md#safety-mcu) and no [watchdog](../GLOSSARY.md#watchdog), so stopping it is up to the investigator.

## 3. Questions

| Q | Gap (`NP-CLIN-VIBPAD-001` §16) | Options | Cost | Recommended |
|---|---|---|---|---|
| **Q1** | **C12, repeated use** (L6, L7). The proposals' per-day advice is "the daily schedule the study tests", and the draft tests none | **A.** Add a repeated-use arm: daily sessions at the schedule the instructions will advise, for the weeks the evidence is to cover, reporting whether symptoms or skin findings rise with exposure. **B.** Keep two sessions. The instructions advise Bae et al. 2025's schedule and say it was tested at an unknown amplitude, and the cumulative reach is stated as untested. **C.** Keep two sessions and advise one session a day, with no source | A: weeks of visits, a larger budget, likely a second protocol. B: no new cost; the advice rests on an outside trial. C: an unsourced figure, which needs a `UC` row (`CLAUDE.md` §19) | **B**, because the vestibular hazard is acute and two sessions test it. Re-ask if the skin findings at two sessions are not clean |
| **Q2** | **C13, contact force** (L4). Neither set nor recorded | **A.** The study runs at the released mount's fixed preload, measured with a force gauge before each session and recorded. **B.** Record it but do not fix it. **C.** Leave it out | A: a force gauge and one step per session. B: the skin results cannot be read against one figure. C: L4 rests on no study | **A** |
| **Q3** | **C14, the 0.6 G floor** (L2, a performance bound) | **A.** A short perception check at the bottom of the range before the drive (does the participant feel it: yes or no). **B.** Leave it to the bench or a usability test. **C.** Drop the floor | A: under a minute per participant. B: no study cost; the bench cannot say whether a person feels it. C: no check that the stimulus is felt | **A** |
| **Q4** | **C15, acceleration at the skin on a head** (L1). The housing accelerometer is calibrated on a skin-loaded fixture | **A.** A second accelerometer at the skin beside the pad on every participant. **B.** Show, on a head phantom or a few heads before the study, that the fixture's calibration holds on a head, and use it. **C.** Accept the fixture | A: a sensor near the [EEG](../GLOSSARY.md#eeg) electrodes, which may add pickup (§4.3). B: one bench step before enrolment. C: L1's figure at the skin is not shown on a head | **B** |
| **Q5** | **C16, onset** (L8, the 2 s ramp; no source, `UC-403`) | **A.** A discomfort rating 10 s after the drive starts, as well as every 5 minutes. **B.** No onset rating; the ramp stays a comfort choice with no evidence | A: one rating. B: `UC-403` stays without evidence | **A** |
| **Q6** | **C17, balance after the session** (L1) | **A.** A standing balance test before and after the drive (method Clinical's), so that the moment of standing up after seated use is tested. **B.** No balance measure; L1 rests on the absence of nystagmus | A: a few minutes per visit, plus a method. B: the hazard the seated-use instruction exists for is not measured | **A** |
| **Q7** (with EE) | **C18, stopping the drive** (L10). §13.2 says the drive is stopped, but neither how nor how fast | **A.** A hardware stop that cuts the drive, within the investigator's reach, with its stop time measured on the bench and stated in the protocol. **B.** The study waits for the helmet's drive path, with the pad's safety-MCU enable line (`OI-HLIM-15` Q3). **C.** Software stop only | A: a switch and one bench measurement. B: the study waits on the hub driver and a Class C wire change. C: no stop independent of the driver's software | **A**, and B too if the helmet drives the pad |

## 4. What happens after the answers

Each answer is written into `NP-CLIN-VIBPAD-001` (its §5, §7, §8, §9, §13 and §16) as a protocol change, or recorded as
ruled out with its reason. `OI-ACC-14` closes when all seven are one or the other. Q1's answer also settles how
`OI-HLIM-15` L6 and L7 are worded. Nothing is built or adopted on the strength of this request.

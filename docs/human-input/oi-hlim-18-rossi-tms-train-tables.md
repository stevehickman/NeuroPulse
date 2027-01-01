# Question for Clinical, Regulatory and Safety: OI-HLIM-18, should Rossi 2009's train tables become a check on T2 TMS protocols before they are signed?

**Status:** DRAFT, not sent. Drafted 2026-12-10 from `OI-HLIM-18` (raised 2026-11-13); Safety was added to the recipients
2026-12-26, on the user's answer of 2026-12-11 to a question in #1382. Recommends no option on adoption,
which is a clinical and regulatory judgement; records what any encoding would need, and recommends that a [TMS](../GLOSSARY.md#tms) protocol state
its trains whatever the answer. Changes no limit. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#563](https://github.com/stevehickman/NeuroPulse/issues/563),
[#569](https://github.com/stevehickman/NeuroPulse/issues/569) (both named by the [open item](../GLOSSARY.md#open-item)).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-HLIM-18` in `docs/status/pending-decisions.md`; `docs/reference/health-limits.md`
§8.3 row B9; `NP-HW-TMS-001` §6.2, `OI-TMS-03`).

**To:**
- Clinical (a clinical reviewer; none is named) on Q1, Q2 and Q3;
- Regulatory (the Regulatory Lead post is unfilled) on Q1, because naming the guidance that binds TMS has [510(k)](../GLOSSARY.md#510k) surface
  (`NP-HW-TMS-001` §6.2);
- Safety (the safety lead; no name is assigned) on Q1, because the tables would be part of the patient-facing control that
  `OI-TMS-03` says TMS does not have;
- [the principal](../GLOSSARY.md#the-principal), who rules on Q1 once all three have answered.

**Response needed:** an option for Q1, answers to Q2 (a) to (d) if Q1 is A, B or C, a yes or no on Q3, a short rationale
(`CLAUDE.md` §18), anything that would reopen it, and a name, role and date for each answer.

## 1. The question

Rossi et al. 2009, the TMS safety guidelines (PMC3260536), has two tables, 4 and 5. By stimulation frequency and intensity
they give the longest train of pulses and the shortest pause between trains, for the motor cortex. The 2021 update (Rossi
2021, PMC9094636) "decided not to provide a formal update of the previous safety tables". Nothing in NeurOne checks a TMS
protocol against them, and the hub's TMS driver is a stub.

Plain form: **before a [T2](../GLOSSARY.md#t2) TMS protocol is signed, should the app refuse, ask for an acknowledgement of, or only warn
about a train longer, or a pause shorter, than the 2009 tables allow?**

## 2. What is known (read in the repository on `main`, 2026-12-10)

### 2.1 The tables, as the repository records them

The papers were not re-read for this brief. What follows is the repository's reading (`docs/reference/health-limits.md:159`,
row B9; `OI-HLIM-18`), made from the full texts on 2026-11-13.

- **They bound one train**: its duration, by frequency and intensity, and the interval before the next. They do not bound a
  session's length, its total pulses or a day's total.
- **Endpoints**: seizure, spread of excitation and [EMG](../GLOSSARY.md#emg) afterdischarge, measured at the motor cortex.
- **For session and day totals** the 2021 guidelines name the parameters (pulses per session, sessions per day) and cap
  none.
- **No cell is usable yet.** The text extraction flattened both tables, so no cell was read reliably and none is encoded.
  This brief reproduces none.
- **What "not updated" means** for the tables' standing (still endorsed, or no longer) is not settled by the repository's
  reading, and is Clinical's to say.

### 2.2 What a TMS protocol carries today

- **Fields** (`NP-NPPS-REF-001` §4.10): `tms_protocol` (`rTMS`, `TBS`, `iTBS`), `frequency`, `intensity_percent_mt`,
  `target` (`DLPFC_L` by default; also `DLPFC_R`, `VLPFC_L`, `ACC`, `MPFC`, `M1_L`, `M1_R`) and `pulse_count`, the total
  pulses in the session.
- **Trains can be written, and none is.** A block's interval cycle (`interval_on`, `interval_off`, `repeat`;
  `NP-NPPS-REF-001` §5) could state a train and a pause, and the compiler places each on-period on the session timeline
  (`common/npps-core/src/compiler.rs:915-920`). The TMS descriptor itself has no train field: for `rTMS` the field the
  compiler calls the inter-train interval holds one period, 1000/frequency ms; for `TBS` and `iTBS` it holds a fixed
  200 ms with a 50 Hz burst (`compiler.rs`, `encode_tms`, lines 1409-1453).
- **The nine predefined TMS protocols state no train or pause** (`protocols/predefined/clinical-10-tms-depression.npps` to
  `clinical-18-tms-addiction.npps`; none has an interval). Read from their authored values:
  - the six at 10 Hz put their pulses into part of the session only (for example `clinical-12-tms-pain`: 2,000 pulses at
    10 Hz is 200 s of pulses in a 20-minute session), so trains and pauses are implied and nowhere stated. How a hub would
    place them is undefined while the driver is a stub;
  - `clinical-15-tms-stroke-motor` authors 1,200 pulses at 1 Hz, which is 1,200 s, the whole of its 20-minute session, so it
    leaves no room for a pause between trains. (Its session was 15 minutes, too short for the pulses, until 2026-12-20:
    `OI-NPPS-TMS-01`.)
- **Intensity is relative to the wearer.** `intensity_percent_mt` is a percentage of "a measured per-patient motor
  threshold" (`NP-NPPS-REF-001` §4.1b). Nothing in the repository measures or records a
  wearer's motor threshold, so the percentage is what the author writes. The coil may not reach motor threshold at all: at
  its 0.5 T design point it is put at 4.1 times short of 120 % of resting motor threshold (`NP-HW-TMS-001`, the opening
  note; `OI-PWR-02`, BLOCKING).
- **What the shared core checks** (`common/npps-core/src/validate.rs:529-552`): a warning above 120 % of motor threshold
  (`TMS_HIGH_INTENSITY_PERCENT_MT`, `UC-067`, no source), and an owner's `max_intensity_pct_mt` and `max_pulses_per_session`
  only when the owner's limits set gives them. Since 2026-12-13 an `rTMS` block whose pulses do not fit the time it runs is
  refused (`REQ-NPPS-70`). No train or pause check exists.

### 2.3 What would enforce anything at run time

- **The hub's driver is a stub** (`firmware/hub_control/modules/np_mod_t2_stubs.c`, `np_mod_tms_control`).
- **The [safety MCU](../GLOSSARY.md#safety-mcu)** owns the TMS enable line (`firmware/safety_mcu/src/np_gpio_mgr.c`) and the coil-protection gating of
  `CLAUDE.md` §4.2. It reads no intensity or motor-threshold value: no such name appears under `firmware/safety_mcu/`.
- **No patient-facing control exists for TMS**: no train limit, inter-train floor, cumulative-pulse bound or
  contraindication interlock (`NP-HW-TMS-001` §6.2, `OI-TMS-03`, which blocks T2 release and the 510(k)). The coil's
  516-pulse adiabatic budget is a thermal bound and must not be presented as the clinical control (the same section).
- **No unit can run TMS today.** It is a T2 modality (`REQ-UPG-01`), the tier gate is not in force and every unit is [T1](../GLOSSARY.md#t1)
  until `OI-UPG-08` (`CLAUDE.md` §1). TMS also cannot run in a guest or app-less session (`OI-PRIV-83` Q2, the user,
  2026-12-03).
- **"Before signing"** means a refusal or acknowledgement in the shared core's validator or compiler, which run in the app
  before the protocol is signed (`SWR-SS-02`'s acknowledgement is made in that path, `docs/np_sw_001.md:476`). The [PBM](../GLOSSARY.md#pbm)
  pre-signing check of `OI-HEXTILE-31` is the one such check named and not built; a TMS check would be another.

## 3. Who or what is affected

- **T2 release and the 510(k)**: `OI-TMS-03` must name a patient-facing train control or say why none binds. This question
  answers part of it.
- **The nine predefined TMS protocols**: none could be checked against any table as written (§2.2), and each would be
  re-read under whatever is adopted.
- **Clinics running T2 protocols**: under A or B a protocol outside a table row would be refused or acknowledged at
  signing, before any pulse.
- **Nobody today**: no unit delivers TMS, so every option can still be taken before anyone relies on one.

## 4. Questions

**Q1. Are Rossi 2009 Tables 4 and 5 the control on a TMS train, and in what form?** (Clinical, Regulatory and Safety; the
principal rules.)

- **A. Yes, as a refusal before signing.** A protocol whose train is longer, or whose pause is shorter, than the table
  allows at its frequency and intensity is refused, never reshaped (`REQ-NPPS-33`: no silent clamping).
  - *Cost:* everything in Q2; a rule for values between the table's rows and for values outside it (each such rule is a
    choice that needs a derivation or a row in `docs/status/unjustified-choices.md`, `CLAUDE.md` §18, §19).
  - *Note:* the principal's rule is that a health limit is acknowledged and only a hardware or system limit is refused
    (`SWR-SS-02`, `SWR-SS-03`). A refusal would class the tables as a hazard control, as the photic refusal of
    `REQ-FWHUB-65` is, which Clinical and the risk owner would have to say.
- **B. Yes, as a health limit acknowledged before signing** (`SWR-SS-02` as written). *Cost:* as A, and a person could
  acknowledge past a seizure-risk table, which Clinical may judge wrong for this hazard.
- **C. Yes, as a warning only**, like the existing 120 % advisory. *Cost:* the least work, and it binds nothing; if the
  tables are a defined health limit, `SWR-SS-02` asks for more than a warning.
- **D. Not adopted, with the reason recorded** (for example: the 2021 update declined to carry them forward; they describe
  the motor cortex only; another guideline named under `OI-TMS-03` binds instead). *Cost:* nothing to build here, and the
  train control `OI-TMS-03` needs before T2 release is still owed, from another source.

Asked of Safety, with the option: is a check in the app before signing enough by itself as the patient-facing control on
the train? Nothing below the app reads a train today: the hub's driver is a stub, and the safety MCU owns the enable line
but reads no train, intensity or motor threshold (§2.3).

**Q2. Only if Q1 is A, B or C: what must the check read?**

- **(a) The train and the pause.** Must a TMS block state its trains (an on-period and a pause), with a block that states
  none read as one unbroken train of `pulse_count ÷ frequency` seconds? Read that way, six of the nine predefined protocols
  are one train of 60 s to 300 s, which their session lengths suggest was not meant (§2.2). Stating trains through the
  interval cycle has a cost of its own: each on-period becomes a command carrying the whole block's parameters
  (`compiler.rs:915-935`), `pulse_count` included, which §4.10 defines as the session's total, so its meaning per train
  or per session would have to be settled too.
- **(b) The intensity.** May the check rest on an authored percentage of a motor threshold that nothing measures, on a coil
  that may not reach the threshold (`OI-PWR-02`)? Or does it wait for a measured threshold?
- **(c) The target.** The tables describe the motor cortex. Do they apply to the other six targets (`DLPFC_L` is the
  default, and four predefined protocols use a prefrontal target)?
- **(d) The pattern.** Do they apply to `TBS` and `iTBS` (one predefined protocol is `iTBS`), and to frequencies and
  intensities the tables do not cover?

**Q3. Session, pulse and daily totals: is nothing added?** The tables bound none of them and, as the repository reads it,
the 2021 guidelines cap none. Under the principal's rule no limit is then added. Yes, or name the source that states one.

## 5. Recommendation

**Q1 is for Clinical, Regulatory and Safety, and this brief recommends no option.** Two engineering points stand whatever the
answer:
- **No cell may be encoded before a cell-level transcription** from the published tables, checked by a second reader. The
  repository's extraction is unusable for this.
- **A TMS protocol should state its trains.** Today the library implies pauses it does not write, so the hub driver, once
  written, would have to invent a train structure or run the pulses as one train. Either would deliver something the
  author did not state, which the rule against reshaping a stimulus is meant to prevent. This holds under D as well, and
  it is the precondition for A, B or C.

## 6. What follows a ruling (not started)

1. **Under A, B or C:**
   - the transcription and its second reading;
   - a requirement row first, with what fails without it and where it traces (`CLAUDE.md` §18), in `NP-NPPS-REF-001` §14 or
     `NP-HW-TMS-001`, and the patient-facing row `OI-TMS-03` asks for in `CLAUDE.md` §4.2;
   - the check in `common/npps-core` (`CLAUDE.md` §22), its messages as keys in all eleven locales (§17), tests with
     `@verifies` tags (§21);
   - the nine predefined protocols re-authored with their trains (Q2 (a)) and re-checked.
2. **Under D:** `docs/reference/health-limits.md` row B9 records the reason, and `OI-TMS-03` stays open for the train
   control from another source.
3. **In every case:** `OI-HLIM-18` closes with an entry in the decisions log through the fragment's `## LOG`.

## 7. What I need back

- An option for Q1, from Clinical, from Regulatory and from Safety, and the principal's ruling.
- From Safety, whether a check before signing is enough by itself.
- Answers to Q2 (a) to (d), if Q1 is A, B or C.
- A yes or no on Q3, or the source that states a total.
- A sentence of rationale for each, for the requirement row if one follows.
- Anything that would reopen it: for example a later guideline that restates or replaces the tables.
- A name, role and date for each answer.

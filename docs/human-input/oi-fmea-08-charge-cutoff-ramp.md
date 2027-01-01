# Question for the safety MCU owner and the Quality Lead: OI-FMEA-08, does the charge cutoff ramp tDCS down, or stop it at once?

**Status:** DRAFT, not sent. SAFETY-SENSITIVE: the answer decides what the Class C charge cutoff does to the person when
it acts, and how far the [tDCS](../GLOSSARY.md#tdcs) ramp requirement reaches. Drafted 2026-12-10, recommending Q1 yes, Q2 B and Q3 (b) (§5).
Nothing is built or changed by this file. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#386](https://github.com/stevehickman/NeuroPulse/issues/386), shared with `OI-CHARGE-06` and the
other electrical-stimulation ceiling items its title names.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-FMEA-08` in `docs/status/pending-decisions.md`, decision owner Safety SW +
Quality; `NP-FMEA-001` §3.3 open-items table, needed before G2 firmware release). Drafted 2026-12-10 from the code and
documents on `main`.

**To:**
- the [safety MCU](../GLOSSARY.md#safety-mcu) owner (`SW-01`, [IEC 62304](../GLOSSARY.md#iec-62304) Class C), lead on Q1, Q2 and Q4;
- the Quality Lead, on Q2 and Q3, and on what the documents must then say (§6);
- Risk, consulted on Q5 only. Why: the question is what a risk control (the charge cutoff) does to the person when it
  acts. [ISO 14971](../GLOSSARY.md#iso-14971) has risk management evaluate the risks a risk control introduces, and no row in `NP-RM-001` or
  `NP-RISK-002` to `-004` names either effect asked about here.

**Response needed:** an answer to each of Q1 to Q5 (§4), a short rationale (`CLAUDE.md` §18), anything that would
reopen it, and a name, role and date for each answer.

## 1. The question

**SAFETY-SENSITIVE.** `NP-SW-001` SW01-M03 and `NP-FMEA-001` §3.3 once specified an abort at 95 % of the [charge ceiling](../GLOSSARY.md#charge-ceiling),
the margin being for "the abort ramp-down period". Neither the margin nor the ramp-down was ever built. The safety MCU's
charge monitor trips at 100 % and clears the enable line at once. Both documents now say the margin is absent
(`NP-SW-001` §5.1, the note under the SW01-M03 row; `NP-FMEA-001` §3.3), and `OI-FMEA-08` asks which of two answers
stands:
- **A.** A margin in Class C. On reaching it, tDCS ramps to zero; then the channel latches off.
- **B.** A charge cutoff is abrupt by design, and the tDCS ramp requirement does not bind the safety path.

No 95 % figure is proposed here. If A is chosen, the margin is a function of the channel's commanded current, its ramp,
its declared electrode area and the ceiling (§2.5), never a fixed fraction.

Plain form: **when a tDCS session reaches its charge ceiling, should the current fade out over the ramp, or stop at
once, as every other safety cutoff does?**

## 2. What is known (read on `main`, 2026-12-10; the code was read, not run)

### 2.1 What the charge cutoff does today

| Where | What it does |
|-------|--------------|
| `np_safety_main.c:556-578` | Each 200 ms heartbeat, for each granted DC channel (tDCS, [HD-tDCS](../GLOSSARY.md#hd-tdcs)), adds the commanded current × 200 ms to that channel's count. The count is of [commanded charge](../GLOSSARY.md#commanded-dose), never measured charge (signature independence: `np_charge_monitor.c` header; `NP-FMEA-001` §3.3). |
| `np_charge_monitor.c:483-494` | Trips a DC channel when its count is `>=` 150 mC/cm² × the declared electrode area (`:490`). The ceiling is provisional pending Regulatory (`OI-CHARGE-06`). |
| `np_charge_monitor.c:164-170` | The trip clears that channel's enable bit and sets `CHARGE` and `CUTOFF`. The lines are applied in the same loop pass (`np_safety_main.c:600-603`). Detection is up to one heartbeat late, so the count can pass the ceiling by less than one heartbeat's charge (current × 200 ms) before the line drops. |
| `np_spi_watchdog.c:116-142` | `CHARGE` is an all-channel refusal: the next valid heartbeat sets every line off. **A charge trip on tDCS stops every modality in the session**, until the next session start clears it (`np_charge_monitor.c:212-220`). The hub counts `CHARGE` as not recoverable in the session (`np_hub_config.h:455-463`). |
| `np_charge_monitor_phase_tick` (`np_charge_monitor.c:581-607`) | Charge-balanced channels ([BES](../GLOSSARY.md#bes)/tACS, [VNS](../GLOSSARY.md#vns), [cervical VNS](../GLOSSARY.md#tcvns), clinical [tACS](../GLOSSARY.md#tacs)) are not counted over the session. Each beat checks the charge per phase at the commanded amplitude against 40 µC/cm² × the area, and latches the channel off for the session on a trip. Its comment calls an amplitude over the ceiling a defective descriptor, not a transient. |

**The safety MCU cannot ramp.** It gates enable lines only. The interruption policy says so in its own words: it
"detects and cuts, it cannot shape a ramp" (`oi-simfw-27-interruption-policy.md` PR-4).

### 2.2 Every other cutoff is abrupt

- **Heartbeat [watchdog](../GLOSSARY.md#watchdog):** 1.5 s without a heartbeat cuts all stimulation, with a [GPIO](../GLOSSARY.md#gpio) response of 50 ms or less
  (`CLAUDE.md` §4.2; `NP-SW-001` §6.2).
- **Thermal, fault and cardiac** cutoffs clear lines; the cardiac cutoff clears only the cervical VNS lines
  (`np_spi_watchdog.c:116-142`).
- **Abort and panic** cut tDCS at once, and so does a person's stop, which is an abort (`np_session_stop.c`): the
  driver's stop asks the hardware for a 30 s ramp to zero but withdraws the enable request in the same call
  (`np_mod_stim_control`), so the line goes at the next heartbeat. Only a pause ramps tDCS down. `SWR-SS-05`: a stop
  or abort during a pause's ramp-down "cuts it at once".
  `SWR-SS-09` ([the principal](../GLOSSARY.md#the-principal), 2026-11-05): the panic control cuts all stimulation "with no ramp-down". The hub's driver
  says the same (`np_mod_stim.c:153-154`).

None of them ramps.

### 2.3 The ramp requirement, and what it rests on

- **Where it is written.** `CLAUDE.md` §3: tDCS has a "30 s ramp". The hub refuses an authored ramp shorter than
  `NP_TDCS_MIN_RAMP_S` (30 s; `np_shared_constants.h:36-43`, `np_cmd_limits.h:207`, `REQ-FWHUB-78` (b)).
- **What `DI-SAFE-07` claims.** "30 s ramp up / 30 s ramp down hardware-enforced by safety MCU; not overridable"
  (`docs/np_dt_001.md:177`; since 2027-01-01 the row says that this enforcement is required and not built, `OI-FMEA-18`). As read, the safety MCU has no ramp or slope code (`firmware/safety_mcu/src/`). The slope
  check the principal chose on 2026-11-10 (`OI-SIMFW-27` Q6 B) is not built. Its trace row reads "Partial"
  (`docs/np_dt_001.md:414`). As worded it also conflicts with every abrupt cut in §2.2.
- **What the ramp is for.** The one stated purpose is to prevent "a step from zero to the commanded current"
  (`OI-SIMFW-27` PR-4, its "Fails without it" line). No document read names a hazard for a step down: `NP-RM-001`,
  `NP-RISK-002` to `-004`, `docs/reference/health-limits.md`, `docs/reference/modality-stack.md` and `NP-DT-001` were
  searched for "ramp" and "abrupt".
- **The 30 s has no source.** `UC-057` (`NO-DERIVATION`) notes that `NP-SW-001` §5.1 built the ramp-down margin on it.
- **What `OI-SIMFW-27` already decides.** PR-4, with the principal's Q5 A and Q6 B (2026-11-10), governs what follows an
  interruption: a resume starts from the level the delivery actually has, never as a step, and a withdrawn grant is a
  hard cut followed by a full ramp. It lists "an abort or panic (cuts at once)" without objection. **It does not decide
  this item:** a charge trip latches for the session, so no resume follows it. **It does constrain A:** since the [MCU](../GLOSSARY.md#mcu)
  cannot shape a ramp, the hub would have to do the ramping.
- **Entered in the [FMEA](../GLOSSARY.md#fmea) after this brief was drafted, unscored.** `NP-FMEA-001` FMEA-M01-06 analyses a tDCS current
  that reaches the electrodes as a step, in either direction: every cutoff, this one included, every stop and a loss of
  power cut by design. Its rating is `OI-FMEA-15`, whose question (2) asks of every cutoff what this item asks of the
  charge cutoff, so a ruling here answers that question for the charge cutoff.

### 2.4 What the 95 % rests on

- **No derivation was found** in `NP-SW-001` (its Rev 8 note records the figure's removal from SW01-M03), in
  `NP-FMEA-001` or in the code.
- **The one place the figure lives** is [T2](../GLOSSARY.md#t2) HD-tDCS, Class B: `np_hd_stim.c:268-276`. The T2 module drivers are stubs
  (`np_hd_config.h:101`). That check does not reserve room for a ramp: on reaching it, `np_hd_stim_stop` turns every
  driver channel off at once (`np_hd_stim.c:208-219`). It also compares a session total with the per-phase 40 µC/cm²
  ceiling, which `CLAUDE.md` §3 forbids. Its charge expression (µA × ms ÷ 10⁹) gives coulombs, while the variable and
  the comparison are in µC. These are reported as a follow-up, not asked here.
- **Update, 2026-12-12: the follow-up is done, and the 95 % kept.** The check now counts the session charge in nC on
  every electrode, ramps included, and compares it with the 150 mC/cm² per-session ceiling on the area the hub declares
  to the safety MCU (`NP_HD_CHARGE_TRIP_PERCENT` in `np_hd_config.h`; `NP-FW-HD-001` §7.4, `REQ-FWHD-01`). On reaching
  95 % it still turns every channel off at once, and its fault now reaches the session as an abort. Nothing in §1 or §4
  changes. With the units and the class right, the HD-tDCS row of §2.5 is now what the check does: the default 1 mA
  session faults about 28.7 s into its ramp up.

### 2.5 The reserve a ramp to zero would need (derived; illustrations, not proposed values)

Under A, the trip point must leave room, inside the ceiling, for the charge the safety MCU will count while the hub
ramps to zero, plus one heartbeat of detection. For one DC channel:

- **Reserve** `R = I × (k × T_ramp + t_hb)`
- **Trip point** `Q_trip = q × A − R`, or as a share of the ceiling, `f = 1 − I × (k × T_ramp + t_hb) / (q × A)`

The terms:
- `I` is the channel's commanded target current, from the signed descriptor.
- `T_ramp` is the authored ramp, at least 30 s.
- `t_hb` is the heartbeat period, 200 ms (`NP_SAFETY_HEARTBEAT_MS`).
- `q` is the 150 mC/cm² ceiling, and `A` the declared electrode area.
- `k = 1` while the hub publishes the ramp's target to the MCU during a ramp, as it does today (§2.6); `k = 1/2` if it
  published the falling level.

Illustrations at `T_ramp` = 30 s and `k` = 1:

| Channel and electrode | `I` | Ceiling `q × A` | Reserve `R` | `R` as a share of the ceiling |
|-----------------------|-----|-----------------|-------------|-------------------------------|
| [T1](../GLOSSARY.md#t1) tDCS, 25 cm² pad (`hw-v1.json` `TES_PAD_AREA_CM2`) | 2 mA (`CLAUDE.md` §3 ceiling) | 3,750 mC | 60.4 mC | 1.6 % |
| T1 tDCS, 25 cm² pad | 0.1 mA (`CLAUDE.md` §3 floor) | 3,750 mC | 3.02 mC | 0.08 % |
| T2 HD-tDCS, 0.0962 cm² electrode (`hw-v1.json` `HD_TDCS_ELECTRODE_AREA_CM2`) | 1 mA (`NP_HD_DEFAULT_CURRENT_UA`) | 14.4 mC | 30.2 mC | about 210 % |

**No fixed fraction can be right.** A 95 % trip reserves 5 %. That is about three times what the T1 pad needs at 2 mA
and about sixty times what it needs at 0.1 mA, so it would cut sessions that fit. It is about a fortieth of what
HD-tDCS would need. For HD-tDCS the ramp alone exceeds the whole session ceiling, as `OI-CHARGE-06` already found for
that electrode. Any margin also inherits a 30 s ramp with no source (`UC-057`) and a provisional ceiling
(`OI-CHARGE-06`).

### 2.6 When the cutoff fires on a protocol the validator passed (read, not run)

This is the case in which the answer reaches people in normal use, and not only after a fault.

- **What the validator counts.** It refuses a tDCS protocol when `I × D / A ≥ q`, where `D` is the authored session
  duration at full current (`common/npps-core/src/validate.rs:785-801`).
- **What the safety MCU counts.** At the session start and at every resume, the protocol clock stands still while tDCS
  ramps up (`np_ramp_plan.h:10`). The hub publishes the ramp's target, not its level, throughout that ramp-up
  (`np_mod_stim.c:347-352`, a deliberate choice of the strict direction). A pause's ramp-down leaves the published
  current at the target until the ramp-down ends (`np_mod_stim.c:131-134`, `:151-167`). So for a session with `n`
  pauses, each ramped fully down and back up, the MCU counts `I × (D + T_ramp × (1 + 2n))`. A pause reversed part way
  adds less.
- **The result.** Every protocol authored within `T_ramp × (1 + 2n)` seconds of its own limit passes the validator and
  is cut before its end, at once and with every other modality (§2.1). It is cut while the charge actually delivered is
  still under the ceiling, because the ramps deliver half of what is counted.
- **Example.** At 2 mA on the 25 cm² pad, the validator passes up to 1,875 s. An uninterrupted session authored from
  1,845 s up to that limit is cut at 1,845 s. Each full pause and resume widens that band by 60 s.
- **Not checked:** whether any shipped protocol lies in such a band. A host scenario would confirm or refute this
  reading.

## 3. Who or what is affected

| Case | Under A | Under B |
|------|---------|---------|
| A protocol well inside its ceiling, few pauses | Never trips | Never trips |
| A protocol near its ceiling, or paused often (§2.6) | tDCS ramps out over `T_ramp` under the hub's control. What the other modalities do meanwhile is Q4 (c) | Every modality stops at once, before the protocol's end. Q3 (b) would stop it reaching the cut |
| A fault: the descriptor or the hub commands more than was authored | The hub, the faulty party, is asked to ramp; the 100 % cut remains the backstop | Cut at once, like every other fault response |
| T2 HD-tDCS at the declared electrode | The ramp alone exceeds the ceiling, so no margin fits until `OI-CHARGE-06` is answered | As today |
| Charge-balanced channels | Unaffected (Q1) | Unaffected (Q1) |

## 4. Questions

**Q1. Is the question confined to the DC class (tDCS, HD-tDCS)? Recommended: yes.**
A [charge-balanced](../GLOSSARY.md#charge-balanced-biphasic) channel has no budget that runs out. It trips when the amplitude commanded in that beat already
exceeds its per-phase ceiling, which the validator should have refused before signing. A "margin" there would trip at a
lower amplitude, which is a lower ceiling needing its own derivation (`CLAUDE.md` §18). A ramp down from an over-limit
amplitude would deliver over-limit phases for part of the ramp.

**Q2. For the DC class, A or B?**

- **A. A Class C margin, a ramp to zero, then a latch.**
  - Gentler for the person when the cut comes in normal use (§2.6).
  - Because the MCU cannot ramp, A means the MCU asks and the hub ramps (Q4). Between the margin and zero, current
    stays on for up to `T_ramp` under the control of the hub, which a Class C cutoff exists not to depend on.
  - The 100 % cut must stay as the backstop, so A carries B's abrupt cut as its own fallback.
  - Costs new Class C code, a Class C wire change, new FMEA rows and Class C change control (§6).
- **B. Abrupt by design. The ramp requirement binds a person's stop and pause, never a safety cutoff.**
  - The same as every other cutoff, and as an abort or panic already is (§2.2).
  - No firmware change. Documents only (§6).
  - The person's session stops at once, every modality with it, when the cut comes. In normal use that happens only in
    the §2.6 band, which Q3 can close.

**Q3. The gap between what the validator counts and what the safety MCU counts (§2.6). Recommended: (b).**

- **(a) Record it as a limit.** The cut stays reachable in normal use near the ceiling.
- **(b) Close it without touching Class C.** The validator counts the opening ramp as the MCU counts it, and the hub
  refuses a resume whose ramps the remaining charge cannot hold, with a reason the app can show. The ceiling is already
  in `common/npps/constants.json`. Costs a shared-core change, a Class B hub change, requirement rows and tests, and no
  Class C or wire change. The Class C cut then fires only on a fault.
- **(c) Lower what the MCU counts:** publish the falling level instead of the target. **Not recommended.** It gives up
  the strict direction chosen on purpose (`np_mod_stim.c:347-351`) and still leaves pauses unbounded.

**Q4. Only if Q2 is A: four parts.**

- **(a) The margin's derivation.** Confirm that it is computed per channel from `I`, `T_ramp`, `A`, `q` and `t_hb`
  (§2.5), never stated as a fraction.
- **(b) How the request travels.** The MCU asks and the hub ramps. The reply's status byte has no free bit
  (`np_spi_wire_types.h:195-206`), so the request needs a new report in the reply's spare bytes. That is a Class C wire
  change, which needs [SW-01](../GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) review (`NP-FW-HUB-001` header).
- **(c) The rest of the session during the ramp.** `CHARGE` stops every line today. Raised at the margin, it would cut
  tDCS at once and defeat the ramp. So either a new state lets tDCS ramp while the other modalities stop at once, or
  everything continues until tDCS reaches zero.
- **(d) What bounds the ramp.** A hub that does not ramp, or ramps too slowly, is still cut at 100 %, abruptly. Is that
  backstop enough, or must the MCU also check the fall, as Q6 B checks a rise?

**Q5 (Risk). Does the effect chosen need a hazard row?**

- **Under B:** tDCS, and every other modality, stops at once mid-protocol.
- **Under A:** current continues for up to `T_ramp` after the margin, under the hub's control.

Answer yes, with severity and probability left to Risk, or no, with the reason. If Risk wants a clinical reading of an
abrupt stop of DC up to 2 mA, that is the question to send: the 30 s ramp itself has no source (`UC-057`).

## 5. Recommendation (the drafter's, engineering)

**Q1 yes, Q2 B, Q3 (b); Q4 does not arise; Q5 is Risk's.**

1. **B is what every other cutoff does**, and what the principal's own rulings already make a panic and an abort do to
   tDCS (§2.2).
2. **The safety MCU cannot shape a ramp.** Under A, the Class C cutoff depends on the Class B hub to ramp, and still
   needs B's abrupt cut at 100 % as its fallback.
3. **No fixed margin fits.** The reserve runs from under 0.1 % to over 200 % of the ceiling across today's declared
   currents and electrodes (§2.5), on a ramp with no source.
4. **The ramp's only stated purpose is to prevent a step up from zero.** No document names a hazard for a step down.
   That reading is Risk's to confirm (Q5).
5. **The abrupt cut reaches people in normal use only through the §2.6 gap.** Q3 (b) closes it in Class B and the
   shared core, with no Class C change, so the Class C cut then fires only on a fault, where an abrupt stop is what every
   other fault response does.

**What would change it:** a source showing that an abrupt stop of DC at these currents harms a person, rather than only
being felt, or a ruling that the ramp-down is a hazard control. Then A, with the margin derived per §2.5.

## 6. What follows a ruling (not started)

- **Under B:**
  - `NP-SW-001`: the §5.1 note under SW01-M03 becomes the decision. The 95 % claims still at §6.2 ("[Charge density](../GLOSSARY.md#charge-density) ≥95%
    of limit → stimulation abort … within one [PWM](../GLOSSARY.md#pwm) period") and §8.2 item 3 ("SW-01 aborts at 95% threshold") are
    corrected; today they contradict the §5.1 note.
  - `NP-DT-001` `DI-SAFE-07`: says what the 30 s ramp-down binds (a person's stop and pause) and what it does not (every
    safety cutoff, an abort, a panic), and states the enforcement that exists (the hub refuses a shorter ramp; the MCU
    slope check of `OI-SIMFW-27` Q6 B is not built).
  - `NP-FMEA-001` §3.3: records the abrupt cut as designed and closes its `OI-FMEA-08` row.
  - A hazard row, if Risk answers Q5 yes. No firmware change.
- **Under A:**
  - Requirement rows first (`CLAUDE.md` §18): SW01-M03 with the margin function, and `DI-SAFE-07`.
  - `NP-FMEA-001` rows for the new failure modes: the request lost or ignored; a ramp too slow; a margin computed from a
    wrong area or current, which `OI-SIMFW-34` also asks about.
  - The Class C wire change with SW-01 review; safety MCU host tests with `@verifies` tags; the safety MCU CI leg.
  - Class C change control, as for `OI-FWHUB-35` (d), whose safety owner's review is itself still owed.
- **Under Q3 (b):**
  - First, a host scenario that confirms §2.6, which was read and not run.
  - A requirement row for the validator and one for the hub, tests with `@verifies` tags, and the refusal's text as a
    locale key in all eleven locales (`CLAUDE.md` §17).
- **Records:** an entry in the decisions log through the fragment's `## LOG`; `OI-FMEA-08` closed through `## OPEN`.
  `UC-057` stays open whatever is chosen.

## 7. What I need back

- Q1 yes or no; Q2 A or B; Q3 (a), (b) or (c); Q4 only if Q2 is A; Q5 from Risk.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it. For example: a source on the effect of an abrupt stop of DC; a ceiling changed under
  `OI-CHARGE-06`; or a delivered-current read from `OI-FMEA-09`, which would change what the monitor counts.
- Your name, role and the date.

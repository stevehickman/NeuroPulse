# Question for the principal: OI-PRIV-83 (1), per-person safety controls in guest and app-less sessions

**Status:** PARTLY ANSWERED 2026-12-04 (the user; §8), replacing the answers of 2026-12-03: Q1 to Q5 are answered. Still open (§8): the risk owner's view on Q1 and Q2, the re-scoring of hazard 25-c, and the `NP-RISK-002` risk control for the residual app-less [cervical VNS](../GLOSSARY.md#tcvns) risk (Q2). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.


**GitHub issue:** [#1184](https://github.com/stevehickman/NeuroPulse/issues/1184), a sub-issue of [#1113](https://github.com/stevehickman/NeuroPulse/issues/1113), which raised `OI-PRIV-83`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-83` "Still to decide" (1) in `docs/status/pending-decisions.md`)

**To:** [the principal](../GLOSSARY.md#the-principal), with the embedded safety team and the Quality Lead (Q1 and Q2 change the analysis of `NP-RISK-002`
hazard 25-c), Clinical (Q2, Q3) and counsel (Q5). No names are assigned.

**Response needed:** an option for each of Q1 to Q5, a short rationale, anything that would reopen it, and a name, role
and date for each answer. Q1 and Q2 need the risk owner's view as well as yours.

## 1. The question

Your ruling of 2026-11-29 (`OI-PRIV-83` (a) to (f)) puts every guest session, and every session started with no app
connected, in a generic log under the user `guest`. **Several safety controls are keyed to a person.** In a guest or
app-less session the device does not know who that person is, so each such control either applies to the wrong person
or to nobody.

Plain form: **in a session that belongs to nobody yet, whose safety controls apply?**

- **Q1.** Which user does the [safety MCU](../GLOSSARY.md#safety-mcu) hold during a guest or app-less session, for the [cervical VNS](../GLOSSARY.md#tcvns) cardiac hold?
- **Q2.** May a guest or app-less session run the modalities whose eligibility or dose is set for one person: cervical
  [VNS](../GLOSSARY.md#vns) (contraindications) and [TMS](../GLOSSARY.md#tms) (a percentage of that person's motor threshold)?
- **Q3.** A repeated protocol was checked against the previous wearer's individual limits. What must a protocol pass
  before it may be repeated by someone else?
- **Q4.** The long-session acknowledgement was given by the previous wearer. Does it carry over?
- **Q5.** The contraindication acknowledgement, the age declaration and the biometric ([EEG](../GLOSSARY.md#eeg)) release are given once, by
  whoever set up the app. A guest gives none of them. What may a guest log record?

## 2. What is known (checked on `main`, 2026-11-30)

### 2.1 Controls that are keyed to a person

| Control | What keys it to a person | Where it is enforced | What a guest or app-less session does today |
|---|---|---|---|
| **Cervical VNS cardiac hold** ([T2](../GLOSSARY.md#t2); `REQ-CVNS-09`, hazard 25-c) | The active-user tag. A cutoff is held for the tag that was active when it happened, and for nobody else (the principal, 2026-09-22) | Safety MCU, Class C: `np_nv_cardiac_blocked()` in `firmware/safety_mcu/src/np_nv_state.c` | **Runs under the last named user.** "The same user is assumed until it names another, across sessions and power cycles" (`np_nv_state.c` header), and the hub persists the tag "so a fault in a Mode 3 session after a power cycle is still attributed to someone" (`np_cvns_fault_summary.h`). The [MCU](../GLOSSARY.md#mcu) refuses `NP_SAFETY_USER_UNSPECIFIED` as a command (`np_safety_main.c`, the active-user block), so once anyone has been named it never returns to "no user". A guest therefore inherits the previous wearer's hold, escapes their own, and a cutoff during the guest's session is held against the previous wearer |
| **Offline fault summary** (`CVNS_FAULT_STATUS` 0x0014) | The same tag | Hub, shown by the app (`REQ-SW03-03`) | The next app to name the previous wearer tells them "your [heart rate](../GLOSSARY.md#heart-rate) changed" about a session someone else wore |
| **Individual limits** | `NPLimitsSet` at level `individual`, keyed by the profile's `individualId` | The app, before signing (`NPLimitsStore`, `resolveLimits`) | Resolution is **individual ?? helmet ?? global, field by field** (`NPLimitsStore.kt`; `NP-NPPS-REF-001` §7), so an individual set can be **looser or tighter** than the helmet's. A repeated protocol was checked against the previous wearer's set, and the guest's own set, if they have one, is never consulted |
| **Long-session acknowledgement** (`SWR-SS-02`) | Given by the user who signs the protocol, bound to the protocol's hash | The signing path | It travels with the protocol. The guest never sees it. Per `OI-HLIM-01` (the principal, 2026-11-13) it is not a health limit: no research-established limit on session length or dose was found for any modality, and the acknowledgement exists to catch a mistyped duration |
| **Contraindication acknowledgement** at setup ("I have read the contraindications and it is safe for me to use NeurOne") | Whoever completes setup; deliberately never persisted (`SetupFlow.kt`) | The app, once | A guest has made none. The cervical VNS contraindications (`NP-IFU-001` IFU-03: implanted electronic device, carotid disease, vagotomy, pregnancy, under 18) are serious, and nothing on the helmet can check them |
| **Age declaration and biometric release** (`REQ-ONBOARD-01`, `REQ-ONBOARD-04`) | Per install today (`OI-PRIV-59`) | The app. A declined release keeps EEG-dependent protocols off | A guest has given neither. A guest session that uses EEG records the EEG of a person who gave no written release |
| **TMS intensity** (T2) | `intensity_percent_mt` is a percentage of a **measured per-patient motor threshold** (`NP-NPPS-REF-001` §4.1b) | The protocol | A repeated TMS protocol applies the previous wearer's threshold to the guest |
| **Per-day totals** | None is kept. If one is ever adopted, it is kept in the app from the person's session history (`OI-HLIM-01` Q3 A) | — | A guest session sits in no one's history until it is claimed, so it would count against nobody |

### 2.2 Controls that are not keyed to a person (unaffected)

The [charge ceilings](../GLOSSARY.md#charge-ceiling) (per session and per phase, per electrode, in the safety MCU), the [PBM](../GLOSSARY.md#pbm) [irradiance](../GLOSSARY.md#irradiance) and thermal
limits, the photic refusal (1 to 65 Hz, unconditional, `REQ-FWHUB-65`), the visual [MPE](../GLOSSARY.md#mpe) ceiling, impedance and contact
confirmation, the mandatory cervical baseline at each session start (`REQ-FWHUB-23`), the tier gate, and the global and
helmet limit sets all apply to whoever wears the helmet. **The EEG-adaptive loop is not a per-person control:** it adapts
from live EEG within the session (`eeg_adaptive`, `closed_loop_enabled`), and no stored per-person baseline was found.
`OI-PRIV-83` (1) listed it as a concern; this brief proposes removing it from the list.

### 2.3 What the device can and cannot tell

**What a guest runs.** A run control on the helmet starts the last loaded protocol, with no device involved (the
principal, 2026-11-23, `OI-PRIV-31` §1a; `CLAUDE.md` §4.6, Autonomous). It is **not built** (`OI-FWHUB-42`): there is no run
control, and no protocol is kept after a session. So an app-less session cannot
start on today's helmet, and guest logging is not built either (`OI-PRIV-83`); the questions below arrive with them.

The helmet has no data entry and cannot identify a wearer. It can tell whether an app is connected and named someone
before a session starts. It cannot tell a guest from the owner in an app-less session. **So "guest" and "app-less" are
the same case to the helmet.** Any rule for guests that the helmet enforces also applies to the owner's own Autonomous
sessions.

## 3. Options

### Q1. Which user does the safety MCU hold during a guest or app-less session?

| | Option | Effect | Cost |
|---|---|---|---|
| **A** | **No user.** The hub tells the MCU "no user" (`NP_SAFETY_USER_UNSPECIFIED`) at power-on and when the app link drops, applied between sessions only, as user changes are now. An app that connects names its user again | Uses semantics the MCU already has, fail-closed: an unnamed wearer is **blocked whenever anyone on the helmet has an outstanding cutoff**, and a cutoff in an unnamed session is **withheld from everyone** until a named person confirms the re-enable (`np_nv_cardiac_blocked()`). On a helmet one patient uses, nothing changes. The offline fault summary shows such a cutoff as unattributed, to whoever is named next, as it already does | A Class C change: the MCU must accept "no user" from the hub (it refuses it today), and the hub must send it at boot and at link loss. On a shared T2 helmet, one person's outstanding cutoff stops everyone's app-less cervical sessions until it is acknowledged. 25-c's analysis changes (it is scored on the app's two warnings, control C6, which an app-less session never shows) |
| **B** | **A fixed `guest` tag** | A cutoff in a guest session holds `guest` only | The guest then signs in under their own profile and is not held: hazard 25-c exactly ("the blocked person selects another profile and is not blocked"). **Not recommended** |
| **C** | **The last named user (today)** | Unchanged | Contradicts your ruling that app-less sessions belong to `guest`. A guest escapes their own hold and inherits someone else's, and a cutoff is attributed to the wrong person |

### Q2. May a guest or app-less session run cervical VNS or TMS?

Both are T2 and prescribed. Your ruling assumes clinicians never use guest mode (`UC-227`). The cervical contraindications
are serious and per person. A TMS dose is a fraction of one person's measured threshold.

| | Option | Effect | Cost |
|---|---|---|---|
| **A** | **Yes (today)** | Unchanged | An unscreened second wearer can repeat a cervical protocol, and a TMS dose meant for someone else |
| **B** | **Not in a session an app starts as guest; app-less sessions keep cervical VNS under Q1 A; TMS never app-less** | The cheap case, a guest chosen in the app, is closed. Autonomous cervical VNS, which is designed (its fault path is built, `np_cvns_fault_summary.h`; the run control is not, `OI-FWHUB-42`), keeps working for the patient | **The helmet cannot tell a second wearer from the patient in an app-less session (§2.3).** The residual risk, an unscreened person attaching the cervical accessory and running the stored protocol with no app, is left to the [IFU](../GLOSSARY.md#ifu) (only the prescribed patient wears the accessory) and must be recorded as a risk control in `NP-RISK-002`. That is the risk owner's call |
| **C** | **Never in a guest or app-less session** | No unscreened cervical or TMS session can start from the helmet | **Removes Autonomous cervical VNS and Autonomous TMS for the patient too.** A T2 patient must connect an app and be named before each such session |

### Q3. What must a protocol pass before someone else may repeat it?

| | Option | Effect | Cost |
|---|---|---|---|
| **A** | **Nothing more (today)** | The guest runs within the previous wearer's limits | An individual set may be looser than the helmet's, so a guest can run above the helmet's limits |
| **B** | **A protocol stored for repeat or Autonomous use must also pass the global and helmet limits alone, without any individual set** | No guest runs above what the helmet allows for anyone | One extra resolution and check in the app when a protocol is stored for Autonomous use (the flag already exists, `NP_PROTO_FLAG_AUTONOMOUS`). A protocol that relies on an individual loosening cannot be repeated or run app-less. A guest who has a tighter individual set of their own is still not protected, because the device does not know who they are |
| **C** | **No protocol signed under an individual set may be stored for repeat or Autonomous use** | As B, and stricter | Excludes protocols whose individual set only tightens |

### Q4. Does the long-session acknowledgement carry over?

| | Option | Effect | Cost |
|---|---|---|---|
| **A** | **Yes.** It confirms the protocol's length, which belongs to the protocol, not to the person | Unchanged | If a research-established health limit is ever defined (`OI-HLIM-01`), a protocol beyond it should not be repeatable; that would be Q3 B extended to that limit |
| **B** | **No.** A protocol carrying an acknowledged caution cannot be repeated or run app-less | Long protocols cannot be run app-less | Restricts Autonomous use, with no health limit behind the restriction |

### Q5. What may a guest log record?

| | Option | Effect | Cost |
|---|---|---|---|
| **A** | **Everything, as a named session would.** The release and the contraindication acknowledgement are given when someone claims the log into a profile that has them | A claimed log is complete | The EEG of a person who gave no written release is collected and kept for up to a year (`UC-226`). Whether that is lawful under biometric privacy statutes is a question for counsel |
| **B** | **No raw EEG.** The closed loop may use live EEG during the session, but the guest log keeps only the start time, protocol name, duration and the stimulation actually delivered | No biometric identifier of an unreleased person is kept | A claimed log has no EEG record. EEG [neurofeedback](../GLOSSARY.md#neurofeedback) in a guest session leaves no trace of its signal |
| **C** | **No EEG-dependent protocol in a guest or app-less session** | Nothing is collected | Removes EEG-adaptive [Autonomous operation](../GLOSSARY.md#autonomous), the "primary competitive moat" (`CLAUDE.md` §1), because app-less equals guest (§2.3) |

## 4. Recommendation

- **Q1: A.** It reuses fail-closed behaviour the MCU already has, matches your ruling, and changes nothing on a helmet one
  patient uses. It needs Class C change control and a fresh look at 25-c by the risk owner.
- **Q2: B,** with the residual app-less cervical risk taken to the risk owner. C is the safer device rule, but it removes a
  designed T2 feature. That trade-off is yours and the risk owner's, not engineering's.
- **Q3: B.** It costs one check at the moment a protocol is stored for Autonomous use, and it stops a guest running above the
  helmet's own limits.
- **Q4: A.** Your `OI-HLIM-01` ruling already says the acknowledgement is not a health limit.
- **Q5: B until counsel answers,** then A if counsel says the release given at claim is enough. C costs the product's
  main feature.

## 5. What is assumed and not checked

- **[assumed]** TMS is not used outside a clinic. If it is, Q2 B's "TMS never app-less" restricts a real use.
- **[not checked]** Whether a biometric privacy statute treats an EEG recording held on the user's own device, under no
  name, as a biometric identifier "collected" by NeurOne. Q5 is counsel's question.
- **[not checked]** How `NP-RISK-002` scores 25-c after Q1 A. The scoring is the risk owner's.

## 6. Found while writing this, recorded here and not raised as items

1. **The hub and the MCU are designed to attribute an app-less session to the last named user** (`np_cvns_fault_summary.h`,
   `np_nv_state.c`). Your ruling makes app-less sessions `guest`'s, so this design is now in conflict with it. That is Q1.
2. **The safety MCU never returns to "no user" once anyone has been named:** it refuses `NP_SAFETY_USER_UNSPECIFIED` as
   a command. Q1 A needs that changed.
3. **The EEG-adaptive loop holds no per-person baseline** (§2.2), so `OI-PRIV-83` (1)'s concern about a loop tuned to the
   previous wearer does not arise as the design stands.
4. **Nothing records that a particular person acknowledged the contraindications.** The acknowledgement is deliberately
   not persisted, because it is inferred health data (`SetupFlow.kt`), so it is per setup, never per person.

## 7. What to send back

For each of Q1 to Q5: the option, a short rationale (`CLAUDE.md` §18 wants what fails without it and where that traces),
anything that would reopen it, and the name, role and date of whoever answered. For Q1 and Q2, the risk owner's view on
25-c as well. The answers are recorded in `OI-PRIV-83`, and in `NP-FW-CVNS-001` and `NP-SW-001` where they change a
requirement.

## 8. Answers (the user, 2026-12-04)

Recorded in `OI-PRIV-83` (`docs/status/pending-decisions.md`) and the decisions log. The user chose options from §3 on
2026-12-04 and confirmed that they **replace** the answers of 2026-12-03 for Q2 to Q5 (§8.1). No name or role was given
beyond "the user"; the risk owner's view on 25-c (Q1, Q2) has not been given.

| | Answer | What it means |
|---|---|---|
| **Q1** | **A** (unchanged) | The hub tells the safety MCU "no user" at power-on and when the app link drops, between sessions only. An unnamed wearer is blocked from cervical VNS while anyone on the helmet has an unconfirmed cardiac cutoff, and a cutoff in an unnamed session blocks everyone until a named person confirms it. A Class C change; the risk owner re-scores 25-c |
| **Q2** | **B** | Cervical VNS and TMS do not run in a session an app starts as guest. App-less sessions keep cervical VNS, under Q1 A; TMS never runs app-less. The residual risk, an unscreened person attaching the cervical accessory and running the stored protocol with no app, is left to the IFU and must be recorded as a risk control in `NP-RISK-002` (the risk owner's call) |
| **Q3** | **C** | No protocol signed under an individual limit set may be stored for repeat or Autonomous use, whether the set loosens or only tightens the helmet's limits |
| **Q4** | **A** | The long-session acknowledgement carries over: it confirms the protocol's length, which belongs to the protocol. If a research-established health limit is ever defined (`OI-HLIM-01`), a protocol beyond it should not be repeatable |
| **Q5** | **B** | No raw EEG in a guest log. The closed loop may use live EEG during the session, but the guest log keeps only the start time, the protocol name, the duration and the stimulation actually delivered; a claimed log has no EEG record |

**Open after these answers:** the risk owner's view on Q1 and Q2, asked for beside the user's; the risk owner's record of
the residual app-less cervical VNS risk in `NP-RISK-002` (Q2); and the re-scoring of 25-c (Q1). Counsel's question on
raw EEG (Q5) and Clinical's screening list (Q2), owed under the answers of 2026-12-03, are no longer needed.

### 8.1 Superseded: the answers of 2026-12-03

Kept for the record; replaced on 2026-12-04 for Q2 to Q5. Q2: no modality that needs eligibility screening and no dose
measured against one person's threshold in a guest session. Q3: absolute dose limits checked against the last known
user's totals plus every guest session. Q4: B. Q5: the per-person attestations recorded as unknown until the session is
claimed, with counsel's question on keeping a guest's raw EEG open. Q1 was A then too.

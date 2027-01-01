# What a clinician can see

**For:** clinicians whose patients use a [NeurOne](../GLOSSARY.md#neurone) headset, and clinics that own headsets their patients use.
**Not a [controlled document](../GLOSSARY.md#controlled-document).** The binding rules are in the documents named in each row; where this guide and one of them
disagree, the named document is right and this guide is out of date.

**Last checked against the design:** 2026-12-01.

## Read this first: what exists today

The patient's side is built: in the app, a patient can grant you access, choose how far back it reaches and when it
ends, see exactly what you can and cannot learn, and revoke it. **The channel that carries your requests and the data to
you is not built yet** (`NP-SW-PORTAL-API-001`). Until it is, the app refuses every request from a clinician, because there
is not yet a way to prove a request comes from you. This guide describes the rules that will apply.

## The rules that apply to every grant

1. **Your patient decides, not the clinic and not NeurOne.** Access is granted by the person who wears the headset, on
   their own device. A clinic that registered a headset for its warranty has not been given any patient's data: each
   patient has their own consent, even on a shared clinic headset.
2. **You choose what you want to do, not which data you get.** You select one or more *use cases* (below). The app works
   out the smallest set of data those use cases need and grants that, never more. Your patient sees a plain-language
   statement of what you will be able to learn and what you will not.
3. **History and the future are separate questions.** Your patient decides separately whether you may see sessions from
   before the grant and whether you may see sessions after it. If they were not asked about the past, you see nothing
   from before the grant.
4. **Every grant ends.** A grant must have an end date, which your patient chooses. After that day you see nothing, and
   the grant cannot be widened.
5. **Your patient can revoke a grant at any time.** It then reaches nothing. The record of the grant (who it was for, at
   what level, for which data, and when it ended) stays on your patient's device, so they keep a history of who had
   access.
6. **Wanting more is a new request.** To widen a grant you ask for further use cases; your patient approves or declines,
   and approval adds only what the new use cases need.
7. **NeurOne never sees it.** A person's health data is encrypted under a key NeurOne does not hold, and NeurOne has no
   access to it for any purpose. What you receive comes from your patient's own device.

## Levels and use cases

There are three clinical levels. The level of a grant is the highest level among the use cases you select. (A fourth
level, *Research*, is for studies and gives no individual's data: see the separate research guide.)

| Use case | Level | What you can see | What you cannot see |
|---|---|---|---|
| **Adherence Monitoring** | Monitor | When each session started and ended, how long it lasted, and which protocols were used at which settings | Brainwave recordings, heart and pulse signals, light doses, scores, outcome logs, eye state |
| **[EEG](../GLOSSARY.md#eeg) Review** | Assess | Everything in Adherence Monitoring, plus raw brainwave recordings, [neurofeedback](../GLOSSARY.md#neurofeedback) scores and the light dose delivered per zone | Heart and pulse signals, closed-loop adjustments, outcome logs, eye state |
| **[HRV](../GLOSSARY.md#hrv) + Outcome Tracking** | Full Clinical | Everything in EEG Review, plus beat-by-beat heart-rate variability, the pulse signal from the ear clip, the moments the headset adjusted stimulation in response to brainwaves, and the outcomes your patient chose to log | Eye state |

**Two things under review** (`OI-CONSENT-08`, a decision for NeurOne's principal with clinical advice):
- **HRV + Outcome Tracking includes the brainwave recordings and the raw pulse signal** as well as heart-rate variability.
  Whether each use case should carry only what it needs is being reviewed, so this use case may become narrower.
- **No use case includes eye state.** It is assigned to the Full Clinical level, but none of the three use cases needs
  it, so no grant reaches it today.

## The data elements

Every piece of a patient's data that a grant can reach is one of these eleven elements. They are the same elements your
patient sees on the consent screens.

| Element | What it is | Lowest level | In which use cases | Why it sits at that level |
|---|---|---|---|---|
| Session Timestamps | When each session started and finished | Monitor | All three | Needed to see whether the patient is following the plan; reveals routine, not physiology |
| Session Duration | How long each session lasted | Monitor | All three | As above |
| Protocol Parameters | Which protocols were used and at what settings | Monitor | All three | As above |
| EEG Waveforms | Raw brainwave recordings from all electrodes | Assess | EEG Review, HRV + Outcome Tracking | Direct recordings of brain activity |
| Neurofeedback Performance Scores | Scores across neurofeedback sessions | Assess | EEG Review, HRV + Outcome Tracking | Derived from brain activity |
| [PBM](../GLOSSARY.md#pbm) Dose (J/cm²) Per Zone | Light dose delivered to each zone in each session | Assess | EEG Review, HRV + Outcome Tracking | Which zones were treated can suggest what is being treated |
| HRV Time Series | Beat-by-beat heart-rate variability | Full Clinical | HRV + Outcome Tracking | A physiological signal |
| [PPG](../GLOSSARY.md#ppg) Optical Signal | The optical pulse signal from the ear clip | Full Clinical | HRV + Outcome Tracking | A physiological signal |
| Closed-Loop Adaptation Events | When the headset adjusted stimulation in response to brainwaves | Full Clinical | HRV + Outcome Tracking | Derived from brain activity, session by session |
| User-Entered Outcome Logs | Symptoms or outcomes the patient chose to log | Full Clinical | HRV + Outcome Tracking | The patient's own account of their health (outcome logging is not built yet) |
| Eye Open/Closed State | Whether the eyes were open or closed during visual stimulation | Full Clinical | None (under review) | Derived from the headset's sensors, close to a physiological measure |

## By protocol: what each kind of session records, and what you need to see it

A protocol drives one or more of the headset's modalities. Every session records its timestamps, its duration and its
protocol parameters, so **Adherence Monitoring shows every kind of session**. What else a session records depends on the
modalities it used:

| Modality in the protocol | What the session records beyond the basics | Use case needed to see it |
|---|---|---|
| **Light therapy (PBM), transcranial or intranasal** | The light dose delivered (the PBM dose element) | EEG Review |
| **EEG neurofeedback** | Raw brainwave recordings; neurofeedback scores | EEG Review |
| **Any closed-loop (EEG-adaptive) protocol** | Raw brainwave recordings; the moments the headset adjusted stimulation | Recordings: EEG Review. Adjustments: HRV + Outcome Tracking |
| **[Brainwave Entrainment Stimulation](../GLOSSARY.md#bes) ([tACS](../GLOSSARY.md#tacs))** | Nothing beyond the basics, unless the protocol also records EEG or is closed-loop (rows above) | Adherence Monitoring |
| **[Cortical Priming Stimulation](../GLOSSARY.md#cortical-priming-stimulation) ([tDCS](../GLOSSARY.md#tdcs))** | As for tACS | Adherence Monitoring |
| **Ear-clip [vagus nerve stimulation](../GLOSSARY.md#vns) and HRV [biofeedback](../GLOSSARY.md#biofeedback)** | Beat-by-beat heart-rate variability; the optical pulse signal | HRV + Outcome Tracking |
| **Neural audio [entrainment](../GLOSSARY.md#entrainment)** | Nothing beyond the basics, unless EEG-adaptive (closed-loop row) | Adherence Monitoring |
| **Visual stimulation (goggles)** | Eye open/closed state | None today (under review) |
| **Any protocol: outcomes the patient logs** | The patient's own outcome entries | HRV + Outcome Tracking |

**[NeurOne Pro](../GLOSSARY.md#t2) (the clinical tier) will add** 21-channel [qEEG](../GLOSSARY.md#qeeg), focal [TMS](../GLOSSARY.md#tms), deep 1170 nm light therapy, clinical tACS,
targeted [HD-tDCS](../GLOSSARY.md#hd-tdcs) and a neck-worn vagus nerve stimulation accessory, together with clinical integrations ([HIPAA](../GLOSSARY.md#hipaa) cloud,
[FHIR](../GLOSSARY.md#fhir) R4, [Lab Streaming Layer](../GLOSSARY.md#lsl) and a scripting [API](../GLOSSARY.md#api)). Pro is not built, and how these map onto use cases is not yet
specified; the rules above will still apply.

## What a clinician never gets

| Never available to a clinician | Why |
|---|---|
| The headset's maintenance data | It belongs to the headset's [warranty owner](../GLOSSARY.md#warranty-owner), who may be a clinic, and is kept apart from every patient's data. |
| Another person's data on a shared headset | Each person has their own consent and their own grants. |
| Sessions logged to no one | Sessions run in guest mode, or with no app connected, will go to a shared guest log, and a log nobody has claimed reaches no clinician (decided, not yet built). Clinicians are expected always to assign sessions to a named patient. |
| Whether, or in which studies, your patient takes part in research | That record stays on your patient's device and is never shared. |
| Recordings the headset keeps but no element names ([electrode impedance](../GLOSSARY.md#electrode-impedance), the hardware fitted, each command it carried out, pauses) | A grant reaches only the eleven elements, so these are not offered. |
| Anything after the grant's end date, after revocation, or (unless your patient said yes) from before the grant | Rules 3 to 5 above. |

**One caution about interpreting the data.** A patient's records show the sessions logged to their profile. Someone else
may have used the headset under that profile, and sessions run in guest mode or without the app connected are not in the
profile unless the patient claims them. Signing in is not proof of who wore the headset (`OI-PRIV-83`).

## Where the rules are written

| Topic | Document |
|---|---|
| Clinician access: use cases, the derived minimum, time scope | `CLAUDE.md` §6.1; `docs/reference/consent-engine.md`, `REQ-CONSENT-15`, `-16`, `-18`, `-26` |
| The levels, use cases and elements (one table each, shared by every app) | `app/NeurOneShared/Resources/clinician-tiers.json`, `clinician-use-cases.json`, `uhdr-elements.json` |
| The review of what each level and use case contains | `OI-CONSENT-08` (`docs/status/pending-decisions.md`) |
| The channel to clinicians (not built) | `NP-SW-PORTAL-API-001` |
| Who owns which data | `CLAUDE.md` §5.1, §6.0 |
| What each modality is | `CLAUDE.md` §3; `docs/reference/modality-stack.md` |
| Guest mode and sessions without the app | `OI-PRIV-83` |

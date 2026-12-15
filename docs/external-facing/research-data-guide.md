# What a research study can receive from NeurOne

**For:** researchers planning a study that would use data from people who wear a [NeurOne](../GLOSSARY.md#neurone) headset.
**Not a [controlled document](../GLOSSARY.md#controlled-document).** The binding rules are in the documents named in each row; where this guide and one of them
disagree, the named document is right and this guide is out of date.

**Last checked against the design:** 2026-12-01.

## Read this first: nothing can be delivered yet

No study can receive data today. The app checks every study request against NeurOne's signing key, and that key does not
exist yet, so the app refuses every request (`OI-CONSENT-07`). The anonymisation engine, which runs in the person's
app, is specified but not built. This guide describes the rules that will apply once both exist. They are design
decisions already taken, so a study can be planned around them now.

## How data reaches a study

1. **You describe the study; NeurOne signs it.** A study is a signed *[study descriptor](../GLOSSARY.md#study-descriptor)*: its ID and title, the research
   areas it belongs to, the data elements it asks for (from the table below), its anonymity level `k`, its date rounding,
   the day it is issued and the day it expires. The person's app checks the signature and refuses anything unsigned or
   altered.
2. **Only people who said yes can be asked, and they decide.** A request reaches a person only if they agreed in advance
   to be contacted about research and to the research area (or to all research). They then accept or decline your study
   individually. NeurOne does not choose who receives a request: it publishes it to every subscribed device, and each
   device compares it with its own users' choices, on the device.
3. **Anonymisation happens on the person's own device, before anything leaves it.** NeurOne never holds the key to a
   person's health data, so it could not anonymise centrally even if it wanted to. The device:
   - applies **[k-anonymity](../GLOSSARY.md#k-anonymity) with k of at least 10**: every released record shares its identifying values with at least
     nine others, and a record whose group is smaller than `k` is **dropped, not sent**. That rule is the device's own and
     is the same for every study; a descriptor cannot change it;
   - **rounds every date to at least one week** (your descriptor can ask for coarser, never finer). No time of day is
     ever released;
   - removes every direct identifier.
4. **The extract is encrypted to your study's key.** NeurOne passes it on but cannot read it.
5. **Nothing identifies the device or the person.** An extract carries no device identifier, serial or token. It carries
   an anonymous token that proves it came from a genuine NeurOne device without saying which one. NeurOne's research store
   keeps extracts by study ID only, and no table links them to a person, a device or a warranty record.

## Can a study get it? Element by element

A descriptor can name only these eleven elements. They are the same elements a person sees on the consent screens, so the
person knows exactly what they are agreeing to.

| Element | Can a study get it? | In what form | Why |
|---|---|---|---|
| **[EEG](../GLOSSARY.md#eeg) Waveforms** (raw brainwave recordings) | **No** | — | A recorded signal belongs to one person: no group of ten people shares the same trace, so no `k` makes it anonymous. A study that asks for it is refused before anyone sees it. |
| **[PPG](../GLOSSARY.md#ppg) Optical Signal** (the pulse signal from the ear clip) | **No** | — | The same reason. NeurOne treats EEG, PPG and [HRV](../GLOSSARY.md#hrv) signals alike, because that is what people expect. |
| **HRV Time Series** (beat-by-beat heart-rate variability) | **No** | — | The same reason. |
| **Eye Open/Closed State** | **No** | — | A per-session series derived from the person's EEG, as distinctive as the signal it comes from. |
| **Closed-Loop Adaptation Events** (when the headset changed the stimulation in response to the person's brainwaves) | **No** | — | Also a per-session series derived from the person's EEG. |
| **Session Timestamps** | Yes, coarsened | Rounded to your study's window, at least one week; never a time of day | Exact times identify people through their routine. Whether a study may receive the *sequence* of rounded weeks, or only totals, is still to be decided (`OI-CONSENT-07` (a)). |
| **Session Duration** | Yes | A number per session, with statistical noise added | Not identifying on its own once grouped with at least nine others. |
| **Protocol Parameters** | Yes, coarsened | A protocol category (one of eight); the settings themselves never leave the device | A set of settings can be as distinctive as the person who tuned it; a category is shared by many. |
| **[PBM](../GLOSSARY.md#pbm) Dose (J/cm²) Per Zone** | Yes | A number per zone, bounded at 60 J/cm², with noise added | Whether the pattern across zones could reveal the condition being treated is still to be decided (`OI-CONSENT-07` (a)). |
| **[Neurofeedback](../GLOSSARY.md#neurofeedback) Performance Scores** | Yes | A number per session, with noise added; its exact bounds are not set yet (`OI-ANON-06`) | As for session duration. |
| **User-Entered Outcome Logs** | Not yet | Outcome logging is not built and has no format, so no form for research is defined (`OI-ANON-06`) | — |

**What is not in the list cannot be requested at all.** Derived measures such as EEG band-power ratios or per-session HRV
summaries ([RMSSD](../GLOSSARY.md#rmssd), coherence) have no element of their own. They are computed from signals a study may not receive, so no
study can ask for them today. Whether to add them as research elements is an open question (`OI-ANON-06`).

## What a study never gets

| Never released | Why |
|---|---|
| A person's name, contact details, date of birth or age | Direct identifiers are removed on the device. The app does not keep a date of birth at all. |
| Any device identifier, serial, [warranty token](../GLOSSARY.md#warranty-token) or network address | No device identifier reaches the research store, and research traffic reaches NeurOne through a relay so that NeurOne never sees the device's address. |
| Raw recordings, including [EDF+](../GLOSSARY.md#edf) files | An EDF+ file is a recording of the person's signals, which no study may receive (above). |
| Anything about the headset's own condition (its maintenance data) | That data belongs to the device's [warranty owner](../GLOSSARY.md#warranty-owner) and is never mixed with a person's research data. |
| Which other studies a person takes part in | Each person's record of their studies is kept on their own device, under their own key, and is never shared. |
| Data a person's clinician can see | Clinician access is a separate permission that research never inherits. |
| Data from someone who has withdrawn | Withdrawing stops every future extract, for every period, including sessions recorded before the withdrawal. |
| Data from more than one of a person's devices | A person's data is extracted only from the device that is current for them, so nothing is counted twice and no device identifier is needed to prevent it. |

**Two things a study cannot undo.** An extract that has already been released cannot be withdrawn from a dataset, and
people are told this before they agree. And unless your descriptor declares that the study tracks people over time, an
extract carries no identifier at all, so two extracts from the same person cannot be joined. A study that does declare
it gets an identifier that is unique to that person *within that study only*; people are told in plain words that their
releases can be linked, and `k` applies to the linked series. That declaration is decided but not yet part of the
descriptor format (`OI-PRIV-70`).

## What your descriptor must state

| Field | Rule |
|---|---|
| Research areas | One or more of the nine areas people can agree to: Alzheimer's / dementia, depression, [PTSD](../GLOSSARY.md#ptsd), [traumatic brain injury](../GLOSSARY.md#tbi), sleep disorders, attention / [ADHD](../GLOSSARY.md#adhd), Parkinson's disease, healthy ageing, visual health. |
| Elements | From the table above; asking for any element marked **No** gets the whole study refused. |
| `k` | At least 10. |
| Date rounding | At least 7 days. |
| Expiry day | Required. The device refuses the study after that day, and nobody can join it then. |

## Still open, and what it could change for you

| Item | What it decides |
|---|---|
| `OI-CONSENT-07` | The signed delivery channel. Until it exists, no study can be delivered. Part (a) also decides whether studies may receive per-zone PBM doses and sequences of rounded session dates, or only totals. |
| `OI-ANON-06` | The exact form of each element in an extract, bounds for scores, a format for outcome logs, whether derived EEG and HRV measures become requestable, and whether the extra privacy parameters of the anonymisation engine (l-diversity, a differential-privacy budget) join the descriptor. |
| `OI-PRIV-70` | How a study that tracks people over time asks for later rounds without receiving the same data twice. |

## Where the rules are written

| Topic | Document |
|---|---|
| The research data rules | `CLAUDE.md` §5.3; `docs/reference/data-architecture-detail.md` §5.3 |
| What the app refuses, and in what order | `docs/reference/consent-engine.md`, `REQ-CONSENT-09` |
| The anonymisation engine (in the person's app) and its element table | `NP-FW-ANON-001` §3.2 |
| The signed descriptor format | `NP-SW-PORTAL-API-001` §4a |
| How research consent is asked for | `CLAUDE.md` §6.2, §6.3; `docs/reference/consent-engine.md` |
| The [IRB](../GLOSSARY.md#irb) protocol for validating the consent design | `NP-IRB-001` |

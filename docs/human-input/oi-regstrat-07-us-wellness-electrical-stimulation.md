# Question for regulatory counsel: OI-REGSTRAT-07, does FDA's general wellness policy cover T1's electrical stimulation in the US

**Status:** F1 and F2 ANSWERED 2027-01-01 by [the principal](../GLOSSARY.md#the-principal) (F1 A, F2 A; §4.1); W1 to W5 DRAFT, not sent. Drafted 2027-01-01.
It goes to counsel when the RISK-03 engagement is commissioned (`OI-RISK2-04`), ahead of the rest. Every legal statement in it is an
engineering reading for counsel to confirm. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1650](https://github.com/stevehickman/NeuroPulse/issues/1650). Related: [#5](https://github.com/stevehickman/NeuroPulse/issues/5)
(the RISK-03 engagement) and [#1598](https://github.com/stevehickman/NeuroPulse/issues/1598) (`OI-REGSTRAT-02`, [T1](../GLOSSARY.md#t1)'s status outside the US).

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-REGSTRAT-07` in `docs/status/pending-decisions.md`; `docs/reference/regulatory-strategy.md`, T1 United States)

**To:** regulatory counsel (no name assigned), through the principal, for W1 to W5, with:
- the principal, after counsel, on the product question in §6 (F1 and F2 are answered);
- the CEO, who commissions the RISK-03 engagement that this joins (`docs/human-input/oi-risk2-04-counsel-engagement.md`);
- the Regulatory Lead (post unfilled), who records the answers.

**Response needed:** from counsel, an answer to each of W1 to W5 with the provision or [FDA](../GLOSSARY.md#fda) document it rests on,
what it assumes about the product, and what would change it. A name, role and date for each answer.

## 1. The question

T1 (NeurOne Home) is planned for sale in the US under FDA's general wellness policy, without clearance. The policy applies only to a product
that is intended only for general wellness use **and** presents a low risk. FDA's guidance of 6 January 2026 gives a neurostimulation product
as an example of a product that is **not** low risk, because of the electrical stimulation. T1 stimulates electrically in three ways.

Plain form: **may the Home helmet be sold in the US as a wellness product while it passes electrical current through the scalp or the ear, and if
not, what has to happen first?**

## 2. What is known (read on `main` and in FDA's documents, 2027-01-01)

### 2.1 What FDA's guidance says

*[General Wellness: Policy for Low Risk Devices](../GLOSSARY.md#general-wellness-policy-for-low-risk-devices)*, issued 6 January 2026 ([FDA](https://www.fda.gov/media/90652/download)). It is marked as
containing nonbinding recommendations.

- **Section IV, the test.** A product is not low risk, and is not covered, if it is invasive, if it is implanted, or if it involves "an
  intervention or technology that may pose a risk to the safety of users and other persons if specific regulatory controls are not applied, such
  as risks from lasers or radiation exposure".
- **Section IV, the example.** Among products that "would not be considered 'low risk'": "A neurostimulation product that claims to improve
  memory, due to the risks to a user's safety from electrical stimulation."
- **Section IV, the comparison.** FDA recommends that a maker also consider whether FDA "actively regulates products of the same type".
- **Section III, the claims.** Relaxation, stress management, sleep management and mental acuity (concentration is one of its examples) are
  general wellness claims. So an allowed claim does not by itself make a product low risk.
- **FDA's town hall on the guidance** ([transcript](https://www.fda.gov/media/99809/download)) repeats the example and says of it: "Although the
  claims to improve memory are general wellness claims, the technology itself poses a risk to the user's safety from electrical stimulation."

**What the text leaves open.** The example names one claim, memory. It does not say whether the same product with another wellness claim, or with
a lower current, would be low risk. The reason it gives is the technology, not the claim.

### 2.2 Products of the same type that FDA regulates

- **Cranial electrotherapy stimulators, [21 CFR 882.5800](../GLOSSARY.md#21-cfr-8825800):** a prescription device that applies current to the head "to treat psychiatric
  conditions". Class II for insomnia or anxiety, Class III for depression
  ([2025 edition](https://www.govinfo.gov/content/pkg/CFR-2025-title21-vol8/pdf/CFR-2025-title21-vol8-sec882-5800.pdf)).
- **[tDCS](../GLOSSARY.md#tdcs):** FDA approved a headset for treating depression at home by premarket approval in December 2025 (P230024, as `OI-REGSTRAT-05` records).

Both are defined by a medical use, which T1 does not claim. Whether they are "of the same type" is part of W1.

### 2.3 What T1 does

| T1 modality | Electrical stimulation? | Limits (`CLAUDE.md` §3) |
|---|---|---|
| [BES](../GLOSSARY.md#bes) / [tACS](../GLOSSARY.md#tacs) ("Brainwave Entrainment Stimulation") | **Yes**, alternating current through scalp electrodes | 0.5–40 Hz, at most 1 mA, 40 µC/cm² per phase |
| tDCS ("[Cortical Priming Stimulation](../GLOSSARY.md#cortical-priming-stimulation)") | **Yes**, direct current through scalp electrodes | 0.1–2 mA, 150 mC/cm² per session (provisional, `OI-CHARGE-06`), 30 s ramps |
| [VNS](../GLOSSARY.md#vns), in the ear clip that also senses [heart rate](../GLOSSARY.md#heart-rate) | **Yes**, pulses through the skin of the ear | at most 40 mA (a stop-gap, `OI-VNSCLIP-09`), 40 µC/cm² per phase |
| [PBM](../GLOSSARY.md#pbm), scalp and nose | No, red and [near-infrared](../GLOSSARY.md#nir) [LED](../GLOSSARY.md#led) light | The low-risk test for the scalp array is already Q14 of `NP-REG-PBM1064-001` §6A. No question covers the nose probe |
| Visual stimulation | No, light from LEDs close to the eye | Flashing at 1–65 Hz is refused today (`REQ-FWHUB-65`). No question asks about the low-risk test |
| Audio | No, sound and [bone conduction](../GLOSSARY.md#bone-conduction) | — |
| [EEG](../GLOSSARY.md#eeg) [neurofeedback](../GLOSSARY.md#neurofeedback), heart-rate sensing | No, they only measure | — |

**By configuration** (`docs/reference/commercial-model.md` §2.1): Core has no stimulation. [Home Lite](../GLOSSARY.md#home-lite) has light and the ear clip. [Home Standard](../GLOSSARY.md#home-standard) and
[Home Premium](../GLOSSARY.md#home-premium) have all of them.

**The controls.** A separate safety processor owns every stimulation enable line, checks the [charge ceilings](../GLOSSARY.md#charge-ceiling) and cuts stimulation if the main
processor stops (`CLAUDE.md` §4.2). Not every control is built, and no hardware exists yet. "Specific regulatory controls" in FDA's text may mean
controls set by regulation and not the maker's own; that is for counsel.

### 2.4 What NeurOne's own material says

- **Intended use** (`NP-RM-001` §6.1): a "general wellness device intended to support user wellbeing through multi-modal neurostimulation and
  neurofeedback", for "focus, relaxation, sleep, and general cognitive function". It names neurostimulation itself.
- **The apps** show: "NeurOne is a general wellness device. It is not a medical device" (`REGULATORY_FOOTER`).
- **The protocol library** (`protocols/predefined/`, counted 2027-01-01): 56 of its 68 single protocols use only T1 modalities, and 41 of those 56
  stimulate electrically. Four of the 41 have memory in their name, which comes close to FDA's example word for word: "Memory Boost" (light,
  sound, EEG and the ear clip), "tDCS — Working Memory (anodal F3)", "tACS — Working Memory (theta 6Hz)" and "tACS — Sleep / Memory Consolidation
  (SO 0.75Hz)". A fifth, "tDCS — Alzheimer's (bilateral temporal)", is described as "for recognition memory". Some of the library is refused
  today for other reasons (Memory Boost is one).
- **Disease names** under protocols on Home are a separate [open item](../GLOSSARY.md#open-item), `OI-NPPS-HOME-02`. They bear on the intended-use half of the policy.

### 2.5 What has already been put to counsel, and what has not

| Where | What it asks | Does it ask this? |
|---|---|---|
| `NP-REG-PBM1064-001` §6A Q14 (RISK-03) | Whether the 2026 exclusion for lasers or radiation reaches the scalp LED array | No, light only |
| `NP-REG-UPG-001` §6.6 Q1 (`OI-UPG-02`) | Whether a chassis and a platform shared with [T2](../GLOSSARY.md#t2) put T1's wellness position at risk | No |
| `docs/human-input/oi-regstrat-01-02-device-status-and-class.md` D1 to D4 (`OI-REGSTRAT-02`) | Whether T1 is a device in the EU/EEA, Great Britain and Canada | No, outside the US only |
| `OI-REGSTRAT-02` (4) | The US-specific parts: wellness naming, [FTC](../GLOSSARY.md#ftc) substantiation, US standards | No |

`docs/human-input/oi-priv-86-injury-report-route.md` §4 noticed the doubt on 2026-12-06 ("low risk, with electrical stimulation, a 1064 nm source
and photic driving") and recorded it as already asked under the first two rows. It is not. None of the four has been sent.

## 3. What the answer changes

| Counsel says | Effect |
|---|---|
| The policy covers T1 with its electrical stimulation | The US route stands, with the conditions counsel gives (claims, limits, controls) |
| It depends on the claims | The names, descriptions and intended use change to the allowed wording, and the memory protocols are renamed, reworded or withheld on T1 |
| It does not cover the electrical modalities | They need an FDA route before they are sold in the US, or T1 is sold there without them. Until then the US plan has no launch route for Home Lite, Home Standard or Home Premium as they are specified. Core is not touched by this question |

T1's plan of 12 to 18 months (`CLAUDE.md` §1) assumes the first or second row. Nothing is stopped or let through today: no product exists and nothing
is on sale.

## 4. Questions

### 4.1 For the principal, before sending (F1 and F2): ANSWERED 2027-01-01

**Ruling (the principal, 2027-01-01): F1 A and F2 A.** The question joins the RISK-03 engagement, and W1, W3 and W4 are answered before the rest
of it. The options are kept below as they were put.

**F1. Which engagement asks this?**
- **A. Join the RISK-03 engagement (GitHub #5) as one instruction (recommended).** Q14 already asks about the same section of the same guidance, and
  `NP-REG-PBM1064-001` §1 says not to start a parallel one. *Cost:* it waits until that engagement is commissioned (`OI-RISK2-04`, not sent).
- **B. A separate, short engagement on this question alone.** *Cost:* two counsel may read section IV differently.
- **C. Another choice you name.**

**F2. Does it go first?**
- **A. Yes: W1, W3 and W4 are answered before the rest of the engagement (recommended).** The first market's launch route rests on them.
- **B. No: it goes with the rest.** *Cost:* work that assumes T1 is a wellness product goes on for longer without an answer.

### 4.2 For counsel (W1 to W5)

**W1. Does the general wellness policy cover T1 with its electrical stimulation at all, whatever is claimed?** Please answer for each modality:

| Modality | Low risk under section IV? | What the answer rests on | What would change it |
|---|---|---|---|
| BES / tACS, at most 1 mA | | | |
| tDCS, at most 2 mA | | | |
| VNS through the ear clip | | | |
| Visual stimulation (flashing light and retinal near-infrared light) | | | |
| PBM through the nose probe | | | |

Do the current limits, or the safety processor of §2.3, bear on it? If one modality is not low risk, is the whole helmet outside the policy, or only
that function?

**W2. If the claims decide it, which wording is allowed?** Is FDA's example limited to memory, or does it stand for any claim made for electrical
stimulation? What do the protocols of §2.4 do to T1's position if they stay in the library, even if no advertising mentions them? Does the
intended-use statement of `NP-RM-001` §6.1 need to change?

**W3. If the policy does not cover it, what is the US route?** For each electrical modality with a wellness claim only: is there a classification or
predicate to use, or is it De Novo or premarket approval? Does Home Lite stay covered without the ear clip's stimulation, and do Home Standard and Home
Premium stay covered without BES, tDCS and VNS? Is it enough that software withholds the electrical modalities, or must the hardware be absent?

**W4. Until this is settled, what may NeurOne say and do?** In particular:
- (a) may it describe T1 in public as a general wellness product that is not a medical device;
- (b) may it offer T1 for sale, or take orders or deposits, before the answer or before any clearance;
- (c) if units go to people in wear studies or to researchers, is T1 an investigational device under 21 [CFR](../GLOSSARY.md#cfr) Part 812? If it is, the prohibitions of
  [§812.7](https://www.govinfo.gov/content/pkg/CFR-2025-title21-vol8/pdf/CFR-2025-title21-vol8-sec812-7.pdf) read as applying: no promotion or
  test marketing, and no price above what recovers manufacture, research, development and handling.

**W5. Should FDA be asked, and how?** Would you ask FDA directly (a Pre-Submission or another route), and what does asking risk? The strategy plans
one Pre-Submission meeting, for T2.

### 4.3 Not asked here, and where each stays open

- T1's status outside the US: `OI-REGSTRAT-02`.
- The scalp LED array and its limits: Q14 to Q18 of `NP-REG-PBM1064-001`, `OI-RISK2-04`.
- Disease names in the protocol menu: `OI-NPPS-HOME-02`; epilepsy protocols on Home: `OI-NPPS-HOME-01`.
- The FTC's rules on advertising claims, and US standards: `OI-REGSTRAT-02` (4), `OI-REGSTRAT-06`.
- T2's US route for each part: `OI-REGSTRAT-05`.

## 5. Recommendation

**F1 A and F2 A, taken by the principal on 2027-01-01.** One counsel then reads section IV once, for light and for current, and the answer that
decides the first market's route comes first. Nothing here recommends an answer to W1 to W5. Those are counsel's.

## 6. What follows an answer (not started)

1. **The record:** the T1 rows of `docs/reference/regulatory-strategy.md`, with the provision and the date, and the decisions log.
2. **If W1 or W2 says no:** the principal's product question: seek an FDA route for the electrical modalities, sell T1 in the US without them, or
   change the order of launch.
3. **Names, descriptions and the intended use** (`NP-RM-001` §6.1, `NP-IFU-001`, the protocol library, `REGULATORY_FOOTER`, any public website), as
   W2 and W4 say.
4. **Post-market duties:** `NP-PMS-001` §2 and `oi-priv-86-injury-report-route.md` §4 read T1's US duties from the policy, so they follow W1.

## 7. What I need back

- From the CEO: the RISK-03 engagement commissioned (`OI-RISK2-04`), with this question first.
- From counsel: W1 to W5, with the table of W1 filled in.
- For each answer: the provision or FDA document it rests on, what it assumes, and what would change it.
- A name, role and date for each answer.

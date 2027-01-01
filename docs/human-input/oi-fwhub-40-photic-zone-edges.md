# Question for the principal: OI-FWHUB-40, should the goggles' photic refusal reach 65 Hz rather than 60?

**Status:** ANSWERED 2026-12-07 by [the principal](../GLOSSARY.md#the-principal): **B, the upper edge is 65 Hz** (§8). The lower edge, asked here first as Q1, was ANSWERED 2026-11-29 by the principal (1 Hz; `OI-FWHUB-38` part 2, [#1125](https://github.com/stevehickman/NeuroPulse/pull/1125)). No risk owner or clinical reviewer is recorded as taking part. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#848](https://github.com/stevehickman/NeuroPulse/issues/848) (the risk rulings on the [photoparoxysmal](../GLOSSARY.md#photoparoxysmal-response) detector, `OI-FWHUB-29`, whose interim refusal this zone is)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (a Claude Code session). `OI-FWHUB-40` in `NP-FW-HUB-001` §13 and `docs/status/pending-decisions.md`, raised when `OI-FWHUB-38` checked the zone's citations. Drafted 2026-11-29, narrowed to the upper edge 2026-11-30; evidence read in the code on those days.

**To:** the principal, with the risk owner (`NP-RM-001`) and a clinical reviewer. Names to be assigned.

**Response needed:** an option below; a short rationale (`CLAUDE.md` §18); anything that would reopen it; your name, role and the date.

**How to read it.** **[E]** is established, with the file or source that shows it. **[A]** is assumed and not checked.
**[P]** is proposed here.

## 1. The question

Until the [Oz](../GLOSSARY.md#oz) seizure detector is built and validated, the goggles refuse to flash (photic driving, visual modes 0 and
3) at any whole-hertz rate from **1 to 60 Hz**. You set the 60 Hz edge on 2026-11-25 (`OI-FWHUB-37`) and the 1 Hz edge
on 2026-11-29 (`OI-FWHUB-38` part 2). The 60 Hz edge has since been checked against the papers that were read: it is
where the laboratory test stops and the top of a published hazard band. One source not yet read puts responses up to
**65 Hz**.

Plain form: **should the goggles also refuse to flash at 61–65 Hz until the detector exists, or should that wait until
the paper that reports it is read?**

Nothing changes until you answer. Today the goggles flash at 61–100 Hz if a protocol asks.

## 2. What is known

### 2.1 What the device does today

| Where | What it shows |
|-------|---------------|
| `common/npps/constants.json` (`VISUAL_HIGH_RISK_MIN_HZ`, `VISUAL_HIGH_RISK_MAX_HZ`) | **[E]** The edges are 1 and 60. One source: `scripts/sync-constants.ts` writes them into the apps and into the firmware (`firmware/common/include/np_app_wire_constants.h`). |
| `firmware/hub_control/include/np_hub_config.h` (`NP_VISUAL_PPX_ZONE`) | **[E]** Modes 0 (photic) and 3 (combined) at a rate from the low edge to the high edge, inclusive, are in the zone. [EMDR](../GLOSSARY.md#emdr) (1) and retinal [PBM](../GLOSSARY.md#pbm) (2) do not flash at that rate and are outside it. |
| `firmware/hub_control/src/np_protocol.c:331`; `REQ-FWHUB-66` | **[E]** At upload the hub refuses the **whole protocol** if any visual block is in the zone, not only that block (`NP-FW-HUB-001` Rev 97). |
| `firmware/hub_control/modules/np_mod_visual.c:186`; `REQ-FWHUB-65` | **[E]** At the drive the goggles refuse the same commands again, before any other check. |
| `common/npps-core/src/validate.rs:443` onward | **[E]** The protocol editor warns inside the zone, and refuses only if a clinician limit, `blockHighRiskRange`, is set. The hub is the control. |
| `common/npps-core/src/compiler.rs:1139`, `:170`; `firmware/hub_control/include/np_hub_types.h:419` | **[E]** The rate travels as a whole number of hertz, rounded half up, up to the 100 Hz hardware maximum (`VISUAL_MAX_HZ`). So the goggles can flash photically today only at 61–100 Hz, besides continuous light (0 Hz). |

### 2.2 What the sources say about the top of the range

Read in full on 2026-11-29:

| Source | What it says |
|--------|--------------|
| Fisher et al., "Visually sensitive seizures: An updated review by the Epilepsy Foundation", *Epilepsia* 2022;63:739-68 | **[E]** "Provocative flash frequencies vary from 3 to 60 per second, but 15–20 flashes per second are maximally provocative." The 2005 Epilepsy Foundation panel (Harding et al., *Epilepsia* 2005;46:1423-5) "concluded that a flash is a potential hazard if it is brighter than 20 candelas per square meter, occupies at least 10% of the visual field, flashes or changes color at a frequency between 3 and 60 Hz, and endures for at least half a second". |
| Kasteleijn-Nolst Trenité et al., "Methodology of photic stimulation revisited", *Epilepsia* 2012;53:16-24 (the European method for the [EEG](../GLOSSARY.md#eeg) laboratory) | **[E]** The standard series ends at 60 Hz; after a generalized response it restarts at 60 Hz and descends to find the upper threshold. The method does not test above 60 Hz, so it cannot show whether responses continue there. |

Not read:

| Source | What is reported |
|--------|------------------|
| Fisher et al., *Epilepsia* 2005;46:1426-41 (the 2005 review) | Its abstract gives "the range is 1–65 Hz", most provocative at 15–25 Hz (cited from the abstract in the 1 Hz ruling, `OI-FWHUB-38` part 2). The paper itself, which would say how many responded above 60 Hz and under what stimulus, has not been read: the publisher and every mirror tried are blocked from this environment. Its 49 % at 50 Hz and 15 % at 60 Hz figures, cited until 2026-11-29, were not confirmed and are withdrawn. |

### 2.3 What the shipped library and the rest of the system use

| Where | What it shows |
|-------|---------------|
| `protocols/predefined/*.npps`, `npps/fixtures/*.npps` | **[E]** No shipped protocol flashes the goggles at 61–65 Hz. The visual blocks left are `09-retinal-health` (0 Hz, steady) and `10-ptsd-emdr-support` (1 Hz in EMDR mode, outside the zone). Two test fixtures flash at 40 Hz. |
| `locales/*.json` | **[E]** Ten user-facing strings name "1 to 60 Hz" (or "1–60 Hz") in each of the 11 locales, including the detector's described watch window. |
| `CLAUDE.md` §4.2 | **[E]** "Until then the goggles refuse photic driving at 1–60 Hz outright." |

### 2.4 Your earlier rulings

- **[E]** `OI-FWHUB-37` (2026-11-25): 60 Hz chosen over keeping 30 Hz with screening, because "most photosensitive
  epilepsy is undiagnosed until a first seizure, so screening misses it".
- **[E]** `OI-FWHUB-38` part 2 (2026-11-29): 1 Hz chosen over 2 Hz and over 3 Hz, because the data has no break at the
  broadcast rule's 3 Hz and the goggles are a full-field flash, not flashes on part of a screen.

### 2.5 Assumed, not established

- **[A]** That a protocol a person might want before the detector is armed does not need photic flashing at 61–65 Hz.
  None is in the library or on the roadmap this brief checked.
- **[A]** That the 2005 review's 65 Hz describes responses to a stimulus like the goggles' (near-eye, full-field,
  660 nm red), not to some other source. Reading the paper would settle it.

## 3. Who is affected

- **A wearer with undiagnosed photosensitivity** at the top of the range, if 61–65 Hz stays allowed.
- **Protocol authors.** A protocol with a visual block at a refused rate is refused whole at upload. Nothing shipped is.
- **The risk file and the text.** `NP-RM-001`'s hazard input, `CLAUDE.md` §4.2, `REQ-FWHUB-65`, `-66`, and ten strings
  in each of the 11 locales name the band.

## 4. The question and the options

**A. Keep 60 Hz.** Both read sources stop at 60 Hz.
*Cost:* if the 2005 review does report responses to 65 Hz in a relevant stimulus, 61–65 Hz flashing stays allowed.

**B. Raise it to 65 Hz now.** Covers the abstract's range. Photic driving would then remain only at 66–100 Hz.
*Cost:* rests on an abstract nobody here has read past; the strings, `CLAUDE.md` §4.2, `REQ-FWHUB-65`, `-66` and
`NP-RM-001` change. No shipped protocol changes.

**C. Keep 60 Hz until the 2005 review is read, then decide.** Reading it needs `onlinelibrary.wiley.com` allowed for this
environment, or the paper supplied.
*Cost:* a second, short decision later.

Raising the edge is a stronger refusal and weakens no hazard control. Lowering it is not offered.

## 5. Recommendation

**[P] C: keep 60 Hz until the 2005 review is read.** The only source for 65 Hz is an abstract. The method that tests to
60 Hz stops there because it is a test protocol, not because responses stop, so it neither supports nor rules out 65 Hz.
Reading one paper settles it; raising the edge now would put an unread figure into a hazard control. If you would rather
not wait, B follows the reasoning of both earlier rulings (refuse rather than screen) and costs nothing shipped.

This is a recommendation, not a ruling. Nothing in the repository acts on it until you answer.

## 6. What follows a ruling (not started)

- For B: `VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json` with its reason and source beside it (`CLAUDE.md`
  §18), then `bun scripts/sync-constants.ts` and the simulator bundle (`bun scripts/build-simulator-runtime.ts`);
  `REQ-FWHUB-65`, `REQ-FWHUB-66`, `CLAUDE.md` §4.2 (through a [revision fragment](../GLOSSARY.md#revision-fragment)), `NP-RM-001`'s hazard input and
  `UC-121`; the ten strings in all 11 locales; firmware and validator tests at the new edge (the simulator's photic
  tests drive at 61 Hz and would move).
- For C: allow the publisher's host or supply the paper; then this brief returns as A or B.
- An engineering point, not for you: the editor tests the authored rate and the hub the rounded one, so at an edge they
  can disagree (an authored 60.5 Hz draws no warning in the editor and is sent as 61 Hz). That is fixed either way.

## 7. What I need back

- A, B or C.
- A sentence of rationale, and the source you want cited beside the edge.
- What would reopen it (for example the 2005 review read, the goggles' luminance measured, or the detector armed).
- Your name, role and the date, and the risk owner's and clinical reviewer's if they took part.

## 8. The ruling (2026-12-07)

**B: the upper edge is 65 Hz.** The principal, 2026-12-07, choosing it over keeping 60 Hz (A) and over waiting for the 2005
review (C, which this brief recommended before the reading below). Recorded in `NP-FW-HUB-001` `OI-FWHUB-40` (closed),
`REQ-FWHUB-65`, `-66`, and `VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json`.

**What was read before the choice was put (2026-12-07).**

| Source | How read | What it says |
|--------|----------|--------------|
| Jordan and Vanderheiden, "International Guidelines for [Photosensitive Epilepsy](../GLOSSARY.md#photosensitive-epilepsy): Gap Analysis and Recommendations", *ACM TACCESS* 2024;17(3):1-35, PMC11872230 | **[E]** In full (Europe PMC full text), with Fig. 3 viewed | Fig. 3 replots Harding and Jeavons, *Photosensitive Epilepsy*, 1994 (n = 170): 2 % respond at 1 Hz, about 89 % at 16 Hz, **49 % at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz**, the last point plotted. §6.4.3: "The risk of PPR is low with fast flashing over 65 Hz"; "Only the [ISO](../GLOSSARY.md#iso) standard specifies 65 flashes or more in a second as safe" ([ISO 9241-391](../GLOSSARY.md#iso-9241-391)). Critical flicker fusion "with typical rates of 50 Hz–90 Hz". |
| Kasteleijn-Nolst Trenité et al. 2025 (PMC12371629, PMC12530017); Strzelecka et al. 2022 (PMC9267825); Tychsen and Thio 2020 (PMC7023866); Gasparini et al. 2026 (PMC13160388); Schwartzman et al. 2026 (PMC13667818) | **[E]** In full (Europe PMC) | Laboratory photic stimulation runs to 60 Hz and stops there; Schwartzman et al.: the review evidence identifies risk across about 3–60 Hz "rather than establishing a single universally safe upper-frequency threshold". None reports a test above 60 Hz. |
| Fisher et al., *Epilepsia* 2005;46:1426-41 | **Not read.** Only its reference list (156 entries, Europe PMC) | The publisher's site served a challenge page; the paper is not in PubMed Central; mirror copies (ResearchGate, Academia) were not fetched. Its reference list includes Harding and Jeavons 1994, so its "1–65 Hz" plausibly rests on the same data, **[A]** not confirmed. |
| Harding and Jeavons 1994; ISO 9241-391 | **Not read** in their own text | Known only as Jordan and Vanderheiden report them. |

**What the reading changed.** The 49 % at 50 Hz and 15 % at 60 Hz that `OI-FWHUB-38` part 1 withdrew were real figures:
Harding and Jeavons', cited through the 2005 review. At 65 Hz, 4 % still respond, more than the 2 % at 1 Hz that set the
lower edge (§2.4), so A's cost in §4 was shown to be real. The data stops at 65 Hz, so the new edge is the end of the
evidence, not a measured safe rate.

**Reopens if:** the 2005 review or the 1994 book is read and shows responses above 65 Hz, or a stimulus unlike the goggles
behind the 65 Hz point; the goggles' luminance is measured; or the detector is built and validated, which ends the interim
refusal by a new ruling.

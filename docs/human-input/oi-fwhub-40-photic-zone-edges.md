# Question for the principal: OI-FWHUB-40, should the goggles' photic refusal reach below 3 Hz or above 60 Hz?

**Status:** DRAFT, not sent. Not a controlled document; see `docs/human-input/README.md`.
**GitHub issue:** [#848](https://github.com/stevehickman/NeuroPulse/issues/848) (the risk rulings on the photoparoxysmal detector, `OI-FWHUB-29`, whose interim refusal this zone is)
**From:** NeurOne Firmware Engineering (a Claude Code session). `OI-FWHUB-40` in `NP-FW-HUB-001` §13 and `docs/status/pending-decisions.md`, raised 2026-11-29 when `OI-FWHUB-39` (first numbered `OI-FWHUB-38`) checked the zone's citations. Drafted 2026-11-29; evidence read in the code on that day.
**To:** the principal, with the risk owner (`NP-RM-001`) and a clinical reviewer. Names to be assigned.
**Response needed:** an option for Q1 and for Q2; a short rationale (`CLAUDE.md` §18); anything that would reopen it; your name, role and the date.

**How to read it.** **[E]** is established, with the file or source that shows it. **[A]** is assumed and not checked.
**[P]** is proposed here.

## 1. The question

Until the Oz seizure detector is built and validated, the goggles refuse to flash (photic driving, visual modes 0 and
3) at any whole-hertz rate from **3 to 60 Hz**. You set the 60 Hz edge on 2026-11-25 (`OI-FWHUB-37`). The edges have
since been checked against the papers: both are a published hazard band. But the clinical test that looks for
photosensitivity flashes at **1 and 2 Hz** as well, and one unread source puts responses up to **65 Hz**.

Plain form: **should the goggles also refuse to flash at 1–2 Hz, and at 61–65 Hz, until the detector exists?**

Nothing changes until you answer. Today the goggles flash at 1–2 Hz and at 61–100 Hz if a protocol asks.

## 2. What is known

### 2.1 What the device does today

| Where | What it shows |
|-------|---------------|
| `common/npps/constants.json:181`, `:188` | **[E]** The two edges, `VISUAL_HIGH_RISK_MIN_HZ` = 3 and `VISUAL_HIGH_RISK_MAX_HZ` = 60. One source: `scripts/sync-constants.ts` writes them into the apps and into the firmware (`firmware/common/include/np_app_wire_constants.h:307`, `:317`). |
| `firmware/hub_control/include/np_hub_config.h:351` | **[E]** `NP_VISUAL_PPX_ZONE`: modes 0 (photic) and 3 (combined) at a rate from the low edge to the high edge, inclusive, are in the zone. EMDR (1) and retinal PBM (2) do not flash at that rate and are outside it. |
| `firmware/hub_control/src/np_protocol.c:331`; `REQ-FWHUB-66` | **[E]** At upload the hub refuses the **whole protocol** if any visual block is in the zone, not only that block (`NP-FW-HUB-001` Rev 97). |
| `firmware/hub_control/modules/np_mod_visual.c:186`; `REQ-FWHUB-65` | **[E]** At the drive the goggles refuse the same commands again, before any other check. |
| `common/npps-core/src/validate.rs:443` to `:455` | **[E]** The protocol editor warns inside the zone. It refuses only if a clinician limit, `blockHighRiskRange`, is set. The hub is the control. |
| `common/npps/bounds.json:287` | **[E]** An author can set a photic rate from 0.5 Hz (basis "unestablished") up to the 100 Hz hardware maximum (`VISUAL_MAX_HZ`, `constants.json:176`). |
| `common/npps-core/src/compiler.rs:1139`, `:170`; `firmware/hub_control/include/np_hub_types.h:419` | **[E]** The rate travels as a whole number of hertz, rounded half up, so an authored 0.5 Hz is sent as 1 Hz and 2.5 Hz as 3 Hz. 0 Hz is a steady light, not flashing. |

So the rates the goggles can flash at are 1 to 100 Hz. Today 1–2 Hz and 61–100 Hz are allowed.

### 2.2 What the sources say

Read in full on 2026-11-29:

| Source | What it says |
|--------|--------------|
| Fisher et al., "Visually sensitive seizures: An updated review by the Epilepsy Foundation", *Epilepsia* 2022;63:739-68 | **[E]** "Provocative flash frequencies vary from 3 to 60 per second, but 15–20 flashes per second are maximally provocative." The 2005 Epilepsy Foundation panel (Harding et al., *Epilepsia* 2005;46:1423-5) "concluded that a flash is a potential hazard if it is brighter than 20 candelas per square meter, occupies at least 10% of the visual field, flashes or changes color at a frequency between 3 and 60 Hz, and endures for at least half a second". **This is the current edges' source.** |
| Kasteleijn-Nolst Trenité et al., "Methodology of photic stimulation revisited", *Epilepsia* 2012;53:16-24 (the European method for the EEG laboratory) | **[E]** The standard series is 1–2–8–10–15–18–20–25–40–50–60 Hz; after a generalized response it restarts at 60 Hz and descends to find the upper threshold. "The low frequencies of 1 and 2 Hz are for detection of progressive myoclonic epilepsies." "Most patients are sensitive between 10 and 30 Hz." The method does not test above 60 Hz. |

Not read (the publisher and every mirror tried are blocked from this environment):

| Source | What is reported |
|--------|------------------|
| Fisher et al., *Epilepsia* 2005;46:1426-41 (the 2005 review) | A search-engine excerpt of its abstract reads "Frequencies of 15–25 Hz are most provocative, but the range is 1–65 Hz." Not confirmed. Its 49 % at 50 Hz and 15 % at 60 Hz figures, cited until 2026-11-29, were not confirmed and are withdrawn. |
| The summaries `OI-FWHUB-37` relied on | Some untreated patients respond from 2 Hz. Not traced to a source. |

### 2.3 What the shipped library and the rest of the system use

| Where | What it shows |
|-------|---------------|
| `protocols/predefined/*.npps`, `npps/fixtures/*.npps` | **[E]** No shipped protocol flashes the goggles at 1–2 Hz or at 61–65 Hz. The visual blocks left are `09-retinal-health` (0 Hz, steady) and `10-ptsd-emdr-support` (1 Hz in EMDR mode, outside the zone); the 40 Hz blocks were removed on 2026-11-26 (`OI-NPPS-LIMITS-01`). Two test fixtures flash at 40 Hz. |
| `locales/en.json:425`, `:504`, `:813`, `:815`, `:818`, `:820`, `:825`, `:932`, `:1323`, `:1413` | **[E]** Ten user-facing strings name "3 to 60 Hz" (or "3–60 Hz"), in each of the 11 locales. |
| `locales/en.json:813` | **[E]** The detector's settings describe it as watching the EEG "during flashing light at 3 to 60 Hz". The detector is not armed (`OI-FWHUB-29`, `OI-FWHUB-32`). |
| `CLAUDE.md` §4.2 | **[E]** "Until then the goggles refuse photic driving at 3–60 Hz outright." |

### 2.4 Your earlier ruling

`NP-FW-HUB-001` `OI-FWHUB-37` **[E]**: you chose the 60 Hz edge "over keeping 30 Hz with a screening question and warning
(most photosensitive epilepsy is undiagnosed until a first seizure, so screening misses it) and over recording the input
alone". `NP-RM-001` §6.1 excludes users with known seizure disorders, and that ruling records that the exclusion does not
by itself control the hazard.

### 2.5 Assumed, not established

- **[A]** That the goggles are a stimulus of the kind the laboratory method uses (a near-eye flash filling most of
  both visual fields: 108 LEDs per lens in 6 zones per eye, `docs/reference/modality-stack.md:90`) rather than of the
  kind the 2005 panel wrote its band for (flashes on a screen or in a broadcast). If so, the laboratory method's range is
  the closer reference. Nobody has measured the goggles' luminance or field.
- **[A]** That the progressive myoclonic epilepsies, which the 1–2 Hz steps exist to find, are a hazard for a consumer
  wearer at all. They are rare and usually diagnosed; a clinical reviewer should say whether they matter here.
- **[A]** That no protocol a person might want before the detector is armed needs flashing at 1–2 Hz. Slow flashing for
  relaxation or sleep is conceivable; none is in the library or on the roadmap that this brief checked.

## 3. Who is affected

- **A wearer with undiagnosed photosensitivity.** Widening refuses flashing they could otherwise be shown.
- **Protocol authors.** A protocol with a visual block at a refused rate is refused whole at upload. Nothing shipped is.
- **Clinicians.** No unlock exists until the detector is armed; that is unchanged by either answer.
- **The risk file.** `NP-RM-001`'s photosensitive-seizure hazard input names the band.

## 4. Questions

### Q1. The lower edge

**A. Keep 3 Hz.** The edge stays on the published band.
*Cost:* the goggles may flash at 1–2 Hz, which the laboratory method tests for one group of patients.

**B. Lower it to 1 Hz.** Because the wire carries whole hertz, this refuses every flashing rate the goggles can produce
from 1 to the upper edge; steady light (0 Hz) stays allowed.
*Cost:* the edge no longer rests on the published hazard band but on the laboratory method, and its reason is one group
of patients ([A] above). Ten strings in 11 locales, `CLAUDE.md` §4.2, `REQ-FWHUB-65`, `-66` and `NP-RM-001` change. No
shipped protocol changes. A future slow-flash protocol waits for the detector.

**C. Lower it to 2 Hz.** As B, but 1 Hz flashing stays allowed (an authored 0.5 or 1 Hz; 1.5 Hz rounds to 2 and is
refused).
*Cost:* as B, and the remaining 1 Hz gap has no source of its own.

### Q2. The upper edge

**A. Keep 60 Hz.** Both read sources stop at 60 Hz.
*Cost:* if the unread 2005 review does report responses to 65 Hz, 61–65 Hz flashing stays allowed meanwhile.

**B. Raise it to 65 Hz now.** Covers the excerpt's range.
*Cost:* rests on a source nobody has read. The same strings and documents as Q1 B change.

**C. Keep 60 Hz until the 2005 review is read, then decide.** Reading it needs `onlinelibrary.wiley.com` allowed for
this environment, or the paper supplied.
*Cost:* a second, short decision later.

Every answer other than "keep" is a stronger refusal, so none weakens a hazard control. Narrowing the zone is not offered.

## 5. Recommendation

**[P] Q1 B (lower the edge to 1 Hz), and Q2 C (keep 60 Hz until the 2005 review is read).**

- Q1: the goggles are closer to the laboratory flash than to a screen ([A], §2.5), the laboratory method looks for
  responses at 1 and 2 Hz, and the refusal costs nothing shipped today. It follows the reasoning of your 2026-11-25
  ruling: the people at risk mostly do not know they are, so the device refuses rather than screens. It is an interim
  control and ends with the detector.
- Q2: the only source for 65 Hz is unread, and the method that tests to 60 Hz stops there because it is a test protocol,
  not because responses stop. Reading one paper settles it; raising the edge on an excerpt would put an unchecked figure
  into a hazard control.

This is a recommendation, not a ruling. Nothing in the repository acts on it until you answer.

## 6. What follows a ruling (not started)

- The edge value in `common/npps/constants.json`, with its reason and source beside it (`CLAUDE.md` §18), then
  `bun scripts/sync-constants.ts` and the simulator bundle (`bun scripts/build-simulator-runtime.ts`).
- `REQ-FWHUB-65`, `REQ-FWHUB-66`, `CLAUDE.md` §4.2 (through a revision fragment), `NP-RM-001`'s hazard input and
  `UC-121`.
- The ten strings in all 11 locales, including the detector's described watch window (`locales/en.json:813`), which the
  detector criterion (`docs/human-input/oi-fwhub-29-c-detection-criterion.md`) should match.
- Firmware and validator tests at the new edges.
- An engineering point, not for you: the editor tests the authored rate and the hub the rounded one, so at an edge they
  can disagree (today an authored 2.5 Hz draws no warning in the editor and is refused at the hub). That is fixed either
  way.

## 7. What I need back

- Q1: A, B or C. Q2: A, B or C.
- A sentence of rationale for each, and the source you want cited beside the edge.
- What would reopen it (for example the 2005 review read, the goggles' luminance measured, or the detector armed).
- Your name, role and the date, and the risk owner's and clinical reviewer's if they took part.

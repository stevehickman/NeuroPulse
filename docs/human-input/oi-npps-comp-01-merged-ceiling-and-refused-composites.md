# Question for Quality + Safety, and the principal: OI-NPPS-COMP-01, the merged-result ceiling review and the two refused composites

**Status:** DRAFT, not sent. Drafted 2026-12-10. Part 1 (Quality + Safety) recommends an order and no answer. Part 2
([the principal](../GLOSSARY.md#the-principal)) recommends Q6 C and Q7 B. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1412](https://github.com/stevehickman/NeuroPulse/issues/1412).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-NPPS-COMP-01` "Still open" in `docs/status/pending-decisions.md`). Drafted
from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- Quality + Safety, on Part 1 (Q1 to Q5), an [ISO 14971](../GLOSSARY.md#iso-14971) decision;
- the principal, on Part 2 (Q6, Q7), with Clinical copied on the claim in Q6.

**Response needed:** an answer to each question, a short rationale (`CLAUDE.md` §18), anything that would reopen it, and
a name, role and date for each answer.

## 1. Where the item stands

The principal chose option A on 2026-11-02, and composites now compile:
- `common/npps-core/src/composite.rs` holds the plan, and `compiler::compile_composite` compiles it;
- the composite's identity is the hash of its plan;
- **two layers driving one modality at once are refused**, except transcranial [PBM](../GLOSSARY.md#pbm) on sockets they do not share.

The rules are written in `NP-NPPS-REF-001` §6. Its Rev 34 callout (`NP-NPPS-REF-001` line 111) reads "§6 states what a
composite compiles to, and its rules". The item's "Still open" list says they are not, and that clause is struck in the
same change as this brief. Two things remain open, and each has a decision-maker who has not been asked in a document of
its own.

## Part 1. For Quality + Safety: the merged-result ceilings

**The gap.** `CLAUDE.md` §3 bounds scalp PBM by a time-averaged weighted sum over the channels on one tile,
Σ Ēᵢ / (200 × [C_A](../GLOSSARY.md#c_a)(λᵢ)) ≤ 1, at zero margin at every wavelength. Nothing computes that sum:
- the compiler checks each channel's peak only;
- the drive stage bounds each channel, not the sum (`REQ-TDRV-01`, `-02`);
- the pre-signing check is not built (`OI-HEXTILE-30`, `OI-HEXTILE-31`).

Two layers that each pass could break the sum when merged. Rev 34's refusal of any cross-layer PBM overlap on shared
sockets is in force (restored at Rev 36), so no composite does this today. The worked example, the arithmetic and the
reasoning are in the item's "Safety review" paragraph, written for you and concluding nothing.

**Q1. Interim.** Is a composite that merges PBM channels from two layers acceptable before `OI-HEXTILE-31` is built,
given that one protocol can already place 660 nm and 808 nm on one tile (`NP-NPPS-REF-001` Rev 18)? The refusal stays
until you answer, and relaxing it is a one-line change in `compile_composite`.

**Q2. Averaging window.** Ē is a time average. Over what: the layer, the composite, or a window a skin-exposure reference
states? The check cannot be specified without it.

**Q3. Where the check lives.** Confirm that the shared core computes the sum once, for protocols and composites, where
it builds the descriptor before signing, so every platform inherits it (`CLAUDE.md` §22). That is `OI-HEXTILE-31`, gated
by the C_A constants (`OI-BIBPBM-01`) and by `OI-BIBPBM-03` for the 400 mW/cm² peak.

**Q4. Hazard record.** Is this added to the PBM exposure risk (`RISK-03`) or recorded separately?

**Q5. Beyond PBM.** Confirm that the [charge ceilings](../GLOSSARY.md#charge-ceiling) and visual limits need no composite-specific check, because the
[safety MCU](../GLOSSARY.md#safety-mcu) and the hardware enforce them on the delivered output whatever built the descriptor. (Whether the [MCU](../GLOSSARY.md#mcu)'s check
binds what it enforces is a separate item, `OI-FWHUB-50`.)

**Recommended order, to take or leave:** Q1 before any relaxation; Q2 before `OI-HEXTILE-31` is specified.

## Part 2. For the principal: the two refused shipped composites

Two of the four predefined composites are refused by the overlap rule. You decided on 2026-11-03 to leave them refused
until a decision is made. Neither file says why it was authored as it was, and git history was squashed. Each was authored
as if overlapping layers blend, which no rule defines.

**Q6. "Full Multi-Modal [RCT](../GLOSSARY.md#rct)"** (`protocols/predefined/composite-01-full-rct.npps`, `merge`).
- **Why it is refused:** Gamma Focus (audio 75 [dB](../GLOSSARY.md#db), 40 Hz, with no on and off schedule) and [HRV](../GLOSSARY.md#hrv) Coherence Training (audio 60 dB)
  drive audio together from 300 s to 1500 s.
- **The claim:** its description says it replicates "the 2025 nationally-conducted RCT protocol". No author, journal,
  design or parameters appear anywhere in the repository, so the claim cannot be checked.
- **Options:**
  - **A. Allow it:** define how two audio streams combine (mixed, with the 85 dB SPL ceiling of `NP-NPPS-REF-001` §7
    applied to the mix, or one replacing the other).
  - **B. Re-author it** so no two layers share a modality at once.
  - **C. Withdraw it from the library until its source trial is identified (recommended).** A protocol named as a
    replication of a trial nobody can produce is a claims problem first. Re-authoring it would replicate nothing anyone
    can check.

**Q7. "Calm to Focus"** (`composite-03-calm-to-focus.npps`, `merge`).
- **Why it is refused:** Alpha Calm (0 to 600 s) and Focus Prime (480 to 1680 s) overlap from 480 s to 600 s on [EEG](../GLOSSARY.md#eeg)
  [neurofeedback](../GLOSSARY.md#neurofeedback), audio and transcranial PBM. Each overlap alone refuses it. For PBM, a tile takes one frequency and one
  duty, and the two layers drive the "All" zone at 10 Hz and 20 Hz.
- **The claim:** its description promises "smooth frequency transition from 10Hz to 20Hz" and cites no source.
- **Options:**
  - **A. Allow a crossfade:** needs a ramp primitive that no rule or descriptor field provides.
  - **B. Re-author it as two layers that do not overlap (recommended):** Alpha Calm, then Focus Prime, with the
    transition claim removed.
  - **C. Withdraw it.**

## 2. Recommendation

**Part 1: no answer proposed; the order above.** **Part 2: Q6 C, Q7 B.** Both keep the overlap rule as it is. Neither
asks the compiler to define a blend that no evidence describes.

## 3. What follows (not started)

1. Part 1's answers go into `NP-NPPS-REF-001` §6 and the `OI-HEXTILE-31` specification. Any hazard change goes to
   `RISK-03` or a new row.
2. Part 2: the library edit (withdrawn file or re-authored layers), with the composite tests and the shipped-protocol
   checks re-run, and a `## LOG` entry.

## 4. What I need back

- Quality + Safety: Q1 to Q5.
- The principal: an option for Q6 and Q7.
- A sentence of rationale for each.
- Anything that would reopen it, for example the trial behind "Full Multi-Modal RCT" being found.
- Your name, role and the date.

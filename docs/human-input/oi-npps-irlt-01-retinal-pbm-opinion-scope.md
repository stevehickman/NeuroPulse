# Question for Safety and Regulatory: OI-NPPS-IRLT-01 (2), must the RISK-03 opinion also cover retinal PBM, and does the compiler's fixed retinal level stand until then?

**Status:** DRAFT, not sent. Drafted 2026-12-10 from `OI-NPPS-IRLT-01` (2). It proposes no answer to Q1, which is
Regulatory's and Safety's, and recommends Q2 (a) A and Q2 (b) B on the engineering side (§5). **Nothing in this request
changes any behaviour.** Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#101](https://github.com/stevehickman/NeuroPulse/issues/101), the RISK-03 Q13 question, which this
request would widen. Related: [#5](https://github.com/stevehickman/NeuroPulse/issues/5), the RISK-03 opinion itself.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-NPPS-IRLT-01` (2) in `docs/status/pending-decisions.md`; `NP-NPPS-REF-001`
`REQ-NPPS-35`).

**To:**
- Regulatory (lead) on Q1: whether the opinion must cover retinal [PBM](../GLOSSARY.md#pbm), and how the question is put to counsel;
- Safety on Q1 and Q2: whether retinal PBM's exposure is the one the [IRLT](../GLOSSARY.md#irlt) gate exists for, and whether the compiler's
  level may stand as a default meanwhile;
- Clinical, consulted on Q1: what retinal PBM is for, and whether any protocol needs it before the opinion;
- [the principal](../GLOSSARY.md#the-principal), who shares ownership of the item, if a ruling withholds retinal PBM from [T1](../GLOSSARY.md#t1).

**Response needed:** an option for Q1, Q2 (a) and Q2 (b) (§4), a short rationale (`CLAUDE.md` §18), anything that would
reopen it, and a name, role and date for each answer.

## 1. The question

Two visual modes put invisible 808 nm light on the retina (`NP-NPPS-REF-001` §4.8):
- **Invisible Retinal Light Therapy (IRLT)** is the passive one, run during normal-looking wear;
- **retinal PBM** (`mode: retinal_pbm`) is the deliberate session, the retina as the point of it.

IRLT is refused at every layer until the RISK-03 opinion clears it (`REQ-NPPS-35` (a); `NP-FW-HUB-001` `REQ-FWHUB-22`;
`NP-FW-EMMC-002` §F.1 item 6). Retinal PBM is not. It runs behind the goggles' seated, eye-open and [MPE](../GLOSSARY.md#mpe) checks, at a
level the protocol does not author: the compiler writes a fixed duty of 50 % and a wavelength select of "both".

The counsel question for IRLT, Q13 of `NP-REG-PBM1064-001`, is reserved and unwritten, and as reserved it names IRLT
alone. Two things are undecided:
1. whether Q13, when written, must also cover retinal PBM;
2. whether the compiler's fixed level and wavelength select for retinal PBM stand until then.

Plain form: **the goggles can shine invisible [near-infrared](../GLOSSARY.md#nir) light into both eyes in two ways. We are waiting for counsel
on one of them. Must counsel also cover the other, and until then may it keep running at a level the compiler chose?**

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

Every code statement below was read from the code, not run.

### 2.1 The two modes side by side

| | IRLT | Retinal PBM |
|---|---|---|
| What it is | Passive: the same emission during normal-looking wear (§4.8 note; §12 glossary `irlt`) | Deliberate: "the 808–830 nm emitters driven at the retina as the point of the session" (§12 glossary `retinal_pbm`) |
| Wavelength the hub drives | 808 nm (`np_mod_visual.c:269`, inside the compiled-out branch) | 808 nm. The hub replaces the descriptor's select with `NP_VISUAL_WL_808` (`np_mod_visual.c:246`); the [HAL](../GLOSSARY.md#hal) contract says "retinal PBM is always 1" (`np_sw02_platform_hal.h:387`) |
| Level | Steady, at a duty of 10 % (`np_mod_visual.c:269`) | Steady, at the descriptor's duty (`np_mod_visual.c:248`), which the compiler writes as 50 (`compiler.rs:1371`) |
| Gate before it runs | Refused by the compiler (`REQ-NPPS-35` (a)), refused by the hub at load and at dispatch (`REQ-FWHUB-22` (b), (c)), and compiled out (`NP_IRLT_REGULATORY_CLEARED` = 0) | None of these. The goggles must be seated (Hall), the eye open ([IR proximity](../GLOSSARY.md#ir-proximity-sensor)) and the drive must pass the MPE check (`np_mod_visual.c:222`, `:226-235`, `:255`) |
| Written specification | `NP-FW-EMMC-002` §F.1: a daily cumulative dose counter (item 5; its limit is a 0.0 placeholder, `UC-174`), an indicator [stealth mode](../GLOSSARY.md#stealth-mode) cannot suppress (item 4), the regulatory gate (item 6) | None of §F.1's items is written for it. `np_mod_visual.c` counts no dose for any mode |
| In a shipped protocol | `09-retinal-health`, refused and shown red (`OI-NPPS-IRLT-01` (3)) | None: no file under `protocols/` uses `retinal_pbm` |

The compiler writes the full twelve-bit zone mask for every visual block (`compiler.rs:1371`), so a retinal PBM block
lights every zone of both lenses.

### 2.2 What the compiler writes for a visual block, and what the hub does with it

- **`encode_visual` writes, for every visual block,** the mode, the frequency, a duty of 50, the select `VISUAL_WL_BOTH`,
  all twelve zones (`0xFF`, `0x0F`), the [EMDR](../GLOSSARY.md#emdr) cadence, an IRLT byte of 0 and the shade (`compiler.rs:1371`).
- **None of the duty, the wavelength or the zones is authored.** §4.8 has no field for any of them, and it refuses an
  authored `intensity` because the language has "no percentage intensity and no absolute one yet" (§4.1b, Rev 18).
- **For retinal PBM the hub ignores the select and drives 808 nm alone** (`np_mod_visual.c:246`). The frequency is 0,
  so nothing switches. The duty is passed on (`np_mod_visual.c:248`).
- **A duty sets a steady level.** Under `REQ-FWHUB-105` (a) a duty "is realised as [LED](../GLOSSARY.md#led) current, never as switching"
  (`np_sw02_platform_hal.h:366`). For retinal PBM, which does not switch, the 50 therefore sets the steady 808 nm level:
  half the LED drive's full scale. The compiler's comment calls this "five times IRLT's 10 %" (`compiler.rs:1344`).
  That compares drive levels. How a drive level maps to [irradiance](../GLOSSARY.md#irradiance) at the retina is not computed anywhere.
- **No source derives the 50.** Until this request the register had no row for it. It is now `UC-380`, added with this
  request as `CLAUDE.md` §19 requires (`docs/status/unjustified-choices.md`; `UC-174` is IRLT's daily dose placeholder).
  The compiler's comment and `REQ-NPPS-35`'s rationale state it as a fact.
- **It is not the 50 % of `CLAUDE.md` §3.** The visual row there reads "[IEC 62471](../GLOSSARY.md#iec-62471) MPE at 50% of exempt-group
  threshold". That is a margin on an exposure limit. The compiler's 50 is a drive level. Nothing relates the two.

**How the drafter reads the 50 under the rules.** `CLAUDE.md` §3's "A PBM ceiling refuses a protocol. It never
reshapes one" governs a ceiling applied to an authored value. Here nothing is authored, so the compiler does not reshape
a value; it supplies one. Under §18 a value with no source is "a default, not an enforced limit". The 50 is a default.
This reading is the drafter's, for Safety to confirm.

### 2.3 What would judge the exposure

- **The MPE check has no device implementation.** The hub calls `np_mod_visual_hal_mpe_check(&drive)` on the whole drive
  before any LED call (`REQ-FWHUB-105` (d); `np_mod_visual.c:255`). On the device build that call, like every goggle
  call, is a stub that traps (`firmware/platform/src/np_platform_stub.c:599`, `:633`). The simulator answers what the
  test sets, since "the model has no optics" (`np_sim_visual.c:127`).
- **No IEC 62471 assessment exists for the 660 and 808 nm channels.** `NP-REG-PBM1064-001` §3.2's Rev 2 correction:
  "No such assessment exists in the document set." So no document computes the retinal irradiance at a duty of 50, or
  the exempt-group threshold the MPE check would be held to.
- **The eye-open check gates on presence, not dose** (`np_mod_visual.c:226-235`).
- **The [photoparoxysmal](../GLOSSARY.md#photoparoxysmal-response) refusal does not reach retinal PBM,** which does not flash (`np_mod_visual.c:202`;
  `common/npps-core/tests/photic_zone.rs:75`).

### 2.4 What Q13 says today

- **Reserved, unwritten, IRLT only.** `NP-REG-PBM1064-001` §6A.2: Q13 "is reserved for Invisible Retinal Light Therapy
  (IRLT) retinal PBM" and not written; §8 lists it as "Reserved". Retinal PBM as a deliberate session is named in no
  counsel question there.
- **The gate's own scope.** `NP-FW-EMMC-002` §F.1 item 6 holds IRLT until the opinion "explicitly covers 808-830nm
  bilateral retinal PBM in IRLT operating conditions". The emission is the one retinal PBM makes; the operating
  conditions are IRLT's.
- **The engagement is not sent.** `oi-risk2-04-counsel-engagement.md:56` lists Q13 as a known gap: write it before
  sending, or send without it and accept a second round. That request is DRAFT, and no engagement exists yet
  (`oi-risk2-04-counsel-engagement.md:50-52`).
- **GitHub #101 tracks Q13.** Its title names the cumulative retinal dose.

### 2.5 How much is live

- **A protocol author can write `mode: retinal_pbm` today.** The validator and compiler accept it (`REQ-NPPS-35` (b)),
  it compiles to mode byte 2 (`common/npps-core/tests/no_silent_clamp.rs:423`), and the app signs it.
- **No device can drive it yet,** because the goggle HAL on the device build is stubs that trap (§2.3).
- **No unit has shipped,** and no predefined protocol uses retinal PBM.

So every answer can still be taken before anyone is exposed.

## 3. Who or what is affected

| Case | Today | If Q13 must cover retinal PBM |
|------|-------|-------------------------------|
| An author writes `mode: retinal_pbm` | Compiles, signs and uploads. Once a device HAL exists, the hub drives 808 nm on both lenses at the fixed level | Refused until the opinion (Q1 A), or runs as today (Q1 B) |
| `09-retinal-health` (IRLT) | Refused, shown red | Unchanged |
| The counsel engagement (`OI-RISK2-04`, not sent) | Q13 unwritten, IRLT only | Q13, or a new question, names both modes. Written before sending, it saves the second round `OI-RISK2-04` §4 warns of |
| The IEC 62471 assessment (not done) | None for either mode | Unchanged in kind: one assessment of the goggles' 808 nm emission would serve both modes, since the wavelength, LEDs and tissue are the same |

## 4. Questions

**Q1. Must the RISK-03 opinion also cover retinal PBM?** Regulatory leads. Safety answers whether the exposure is the
one the gate exists for. Clinical is consulted.

What bears on it:
- **The same:** the wavelength (808 nm), the LEDs, the tissue, and both eyes (§2.1, §2.2).
- **Higher as compiled:** a drive level five times IRLT's (§2.2).
- **Different:** retinal PBM is a session the person chooses, eyes open, for an authored duration. IRLT runs during
  ordinary wear, and §F.1 item 5 assesses it as a cumulative daily dose. Nothing counts retinal PBM's dose.

Options:
- **A. Yes, and retinal PBM is refused as IRLT is until the opinion covers it.** Q13 is written to name both modes.
  - *Cost:* a second refusal in the compiler, the validator and the hub, like `REQ-NPPS-35` (a) and `REQ-FWHUB-22`,
    made by its own PR after the ruling. No shipped protocol is lost. The opinion's scope gains one operating
    condition.
- **B. Yes, but retinal PBM keeps running meanwhile,** behind the seated, eye-open and MPE checks.
  - *Cost:* the same counsel scope as A, and no code change now. Once a device HAL exists, an author can run a retinal
    exposure that counsel has not opined on and no IEC 62471 assessment covers.
- **C. No: retinal PBM needs no counsel opinion.** The IEC 62471 assessment, when made, and the MPE check suffice.
  - *Cost:* nothing now. Regulatory would need to say why the gate's reason does not reach a deliberate session at a
    higher drive level, and Safety would accept a check that has neither an assessment nor a device implementation yet.
- **D. Yes, as a separate question after Q18 rather than a wider Q13.** Combined with A or B on whether it runs
  meanwhile.
  - *Cost:* one more question in the letter. It keeps Q13's wording and #101's subject as they are.

**Q2. Until then, do the compiler's fixed level and wavelength select for retinal PBM stand?** Safety leads; Software
and Firmware carry it out. If Q1 is A, (a) matters only once the opinion arrives.

- **(a) The level.**
  - **A. It stands, recorded as a default.** The 50 % stays, as `UC-380` records it: a value with no derivation,
    naming what retires it (C below).
    - *Cost:* nothing. The row exists already, and nothing delivered changes.
  - **B. Retinal PBM is refused until a derived level exists.** In effect Q1 A, whatever Q1's answer.
    - *Cost:* as Q1 A.
  - **C. The protocol authors the level.** [NPPS](../GLOSSARY.md#npps) gains a retinal PBM level in absolute units (§4.1b: never a percentage),
    refused above a ceiling derived from the IEC 62471 assessment.
    - *Cost:* a grammar field in every runtime, a ceiling, its derivation and requirement rows. It cannot be built until
      the assessment exists.
- **(b) The wavelength select.**
  - **A. Leave "both".** The hub ignores it for retinal PBM.
    - *Cost:* none. The signed descriptor keeps saying "both" while the hub drives 808 nm alone.
  - **B. Write 808 nm for retinal PBM,** so the signed descriptor states what the hub drives.
    - *Cost:* a one-line compiler change and a test. The descriptor's bytes change; the light does not.

## 5. Recommendation (engineering only)

- **Q1 is Regulatory's and Safety's.** One engineering observation: the emission the IRLT gate exists for, 808 nm on
  both retinas, is the emission retinal PBM makes, at a higher drive level and with no dose count. The drafter sees no
  engineering reason for the opinion's scope to stop at IRLT. If the answer is yes, writing the question before the
  `OI-RISK2-04` engagement is sent saves a round. A or D on the wording are equally easy to carry out.
- **Q2 (a) A while Q1 is open,** and C once the IEC 62471 assessment exists. A records honestly what is there and
  changes nothing.
- **Q2 (b) B.** A descriptor the app signs should say what the helmet emits, and the change costs one line.

## 6. What follows a ruling (not started)

1. **Q1 A, B or D:** Regulatory writes the question into `NP-REG-PBM1064-001` (a controlled document, so a revision
   fragment) and into the `OI-RISK2-04` request, and #101 is updated.
2. **Q1 A:** a refusal of `retinal_pbm` in the compiler and the validator (a new part of `REQ-NPPS-35`), and a hub
   refusal like `REQ-FWHUB-22` (b) and (c) in the hub's [main processor](../GLOSSARY.md#main-processor). The validator's message gets a locale key in all
   eleven locales (`CLAUDE.md` §17). Tests carry `@verifies` (`CLAUDE.md` §21).
3. **Q2 (a) A:** nothing; `UC-380` stays until C retires it. **Q2 (a) C:** the grammar field, the derived ceiling and requirement
   rows (`CLAUDE.md` §18), after the assessment; the register row then moves to "Justified or retired".
4. **Q2 (b) B:** the compiler writes `VISUAL_WL_808` for retinal PBM, with a test.
5. **Records:** `OI-NPPS-IRLT-01` closes when (2) is decided and recorded; the decision is logged through the PR's
   fragment (`## LOG`).

Not asked here: the compiler writes the same fixed duty, select and zone mask for photic and EMDR blocks (§2.2). Whether
those should be authored is a separate question.

## 7. What I need back

- An option for Q1, and for Q2 (a) and Q2 (b).
- A sentence of rationale for each, for the records and any requirement row.
- Anything that would reopen it. For example: an IEC 62471 assessment that puts retinal PBM at a duty of 50 far inside
  the exempt group, or counsel saying an opinion cannot cover a deliberate retinal session.
- Your name, role and the date.

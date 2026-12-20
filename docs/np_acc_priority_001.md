# Accessory and Companion-Software Priority Set

**Project:** NeurOne

**Document:** NP-ACC-PRIORITY-001

**Revision:** 16

**Date:** 2026-12-20

**Status:** DRAFT — awaiting principal + product sign-off. Ranks nothing that is locked; sets no price.

**Effective Date:** —

**Author:** NeurOne Systems Engineering

**Approved By:** — (pending principal + product review)

**References:** [NP-THERM-COOL-001](np_therm_cool_001.md) Rev 11 (§6.7 the two thermal accessories, §6.7.1 the binding-term argument, §8 D-3 the two-item precedent this generalises, §8/§9 the rejected options); [NP-PWRSRC-001](np_pwrsrc_001.md) Rev 1 (§5.5 CEM43 and time-at-ceiling, §8 mains siting, §12 the honest-source prohibition); [NP-PWR-BUDGET-001](np_pwr_budget_001.md) Rev 3 §3.4 (the efficacy floor); [NP-APP-ROADMAP-001](np_app_roadmap_001.md) Rev 3 (§3 core-app prerequisite, §4.2 the four Watch phases, §6 the regulatory declaration that sets the Watch app's class, §7/§10 OI-WA-02); [NP-FMEA-GEOM-001](np_fmea_geom_001.md) FMEA-G02-01 (electrode impedance cutoff); [NP-FMEA-001](np_fmea_001.md) FMEA-M06 (pre-session and mid-session impedance); [NP-DP-001](np_dp_001.md) (partner optician network, Month 10); [NP-TOOL-LENS-001](np_tool_lens_001.docx) Rev 2 (lens and goggle-arm tooling); [NP-TOOL-HUB-001](np_tool_hub_001.md) Rev 1 F-02 (port-cover anchor posts, OI-ART-07); [NP-CONV-001](np_conv_001.md) §4.0 (document naming), §8 (falsify before trusting); [CLAUDE.md](../CLAUDE.md) §1 (tier timelines), §2 (configurations, the cost floor and `OI-COST-10`), §3 (modality roster and the accessory-bearing modalities), §5 (measurement-triggered reminders), §6; [`docs/reference/accessories-roadmap.md`](reference/accessories-roadmap.md); [`docs/reference/modality-stack.md`](reference/modality-stack.md); [`docs/reference/commercial-model.md`](reference/commercial-model.md) §2.1/§2.2/§2.3; [`docs/reference/service-network.md`](reference/service-network.md); [`docs/reference/hardware-detail.md`](reference/hardware-detail.md); [`docs/status/pending-decisions.md`](status/pending-decisions.md) §13.2, §13.4; [`docs/np_cost_001.md`](np_cost_001.md); [NP-HW-FITOVER-001](np_hw_fitover_001.md) Rev 1 (the deferred fit-over assembly ranked at 19, and the decision that closes `OI-ACC-01`); [NP-HFE-001](np_hfe_001.md) CT-03; [NP-FW-BENCH-001](np_fw_bench_001.md) (`OI-VIS-03`/`-04`, `OI-BENCH-08`)

**Related Issues:** GitHub Issue #344 (this document); #24 (cervical tcVNS), #25 (S3 Rx / optician network), #30 (HOPE Phase 3), #31 (mastoid pad), #32 (Watch app), #73 (T2 programme)

**Gate:** No gate. Not tooling-blocking — with one exception recorded in §7: the vibrotactile pad's anchor boss is a first-cut provision whose window closes with shell tooling, independently of the ranking.

**IEC 62304 Class:** — (planning document; no code changed, no requirement altered)

**Supersedes:** None — new document.

**Change Summary:** Rev 5 (2026-10-21) — **Rank 18, the Apple Watch sync app, is retired in place** (the principal, 2026-10-21; `NP-APP-ROADMAP-001` Rev 9). The row stays so the ranking's history is not lost (`CLAUDE.md` §18); it is no longer on the development plan, and the other ranks are unchanged (a retired item is not renumbered out). Rev 4 (2026-09-22) — **`OI-ACC-03` is closed: the cervical VNS gel pad has a row in `docs/reference/commercial-model.md` §2.3.** By principal decision, *"single-use"* is a performance guarantee, not a reuse prohibition: the pad is replaced **on failure**, detected by a **condition measurement** — the per-electrode ≤ 5.0 kΩ impedance check the safety MCU gates enable on (`NP-HW-CVNS-001` `REQ-CVNS-06`). Price and GM% **deliberately not set** (`OI-COST-10`; no COGS exists). Row 9's C3a placement is confirmed rather than moved: the blocking mechanism the row already named is the pad's trigger. **Raised: `OI-ACC-07`** — the refusal must reach the wearer naming the failing pad's location; the app half (message + neck diagram) is done, the hub half is open. No rank moved; §3 untouched. Rev 3 (2026-09-15) — **`OI-ACC-02` is closed by principal decision, and two claims this document made are falsified by it.** The foam's prompt was never a calendar in the product: the shipped app triggers it on a session count from the hub's SHDR-class `CONSUMABLE_STATUS`, and the headset has no `VBAT` rail, so a device-side calendar trigger is unimplementable. **This document's refusal to invent a trigger is upheld, not overturned — none was invented**; what was defective was the threshold's provenance, now relabelled an unvalidated placeholder (`OI-ACC-04`), and CLAUDE.md §2.3 gained a definition rather than an exception (Rev 48). **Falsified here:** §5 row 14's *"the one calendar-triggered consumable reminder in the document set"* (the mesh frame, interface covers and S3 Rx insert are all calendar-denominated in the Interval column) and §8's *"every other consumable in the table names a measurement"* (three rows name none, and the session counts live in the Interval column, not in Notes). The mesh frame is the worse case, its Notes naming a measurement that does not exist (`OI-ACC-05`). No rank moved; no item was added or removed; §3's criterion is untouched. Rev 2 (2026-09-14) — **`OI-ACC-01` is closed by principal decision, and the ranking gains its first cross-class falsification.** Corrective-eyewear users buy prescription lenses *for* the goggle assembly (the S3 Rx path); there is no intent to build a goggle that fits over the user's own glasses. Rank 2's class is therefore **confirmed C1 and derived rather than judged** (§5), and the deferred fit-over assembly is placed at **rank 19, bottom of the set** (`NP-HW-FITOVER-001`), by §3.5's procedure — reproducing the principal's "very low priority" without being told it (§4). 18 items → 19; 17 ranks → 18. No other row moved, which is §3.5's property working. Rev 1 (2026-09-13): first issue, closing the general TODO raised 2026-08-30 in `docs/status/pending-decisions.md` §13.2 by `NP-THERM-COOL-001` §8 D-3.

**Review Cadence:** Re-run on the triggers in §6 — not on a calendar. A ranking re-run on a schedule invites re-litigation; a ranking re-run on a trigger does not.

---

## 1. Why this document exists

`NP-THERM-COOL-001` §8 **D-3** ranked two accessories against each other — [TEC](GLOSSARY.md#tec) base-station chiller
above hip ice pack, on value delivered — and in doing so exposed a gap it could not itself fill:
`docs/reference/accessories-roadmap.md` lists accessories with **no relative ordering at all**, and
CLAUDE.md §2.3's consumables are priced but not sequenced. The gap was raised as a general TODO
(`docs/status/pending-decisions.md` §13.2, 2026-08-30, owner principal + product).

This document closes it, and deliberately delivers **two** things rather than one:

1. **§5 — the ordered set**, covering every accessory and companion-software item in the document set.
2. **§3 — the criterion**, written down first and applied second.

The criterion is the part that matters. A ranked list alone is a snapshot: the next accessory
raised has no place to go, and putting it somewhere re-opens every pair above and below it. A
criterion makes placement a lookup. §3 is therefore stated so that **an item added in 2027 can be
placed by someone who was not in the room in 2026**, and §6 says when the whole set is re-run rather
than extended.

**What this document does not do.** It sets no price, changes no locked decision, alters no
requirement, and commits no schedule. It is an ordering of value delivered, and it is input to
programme sequencing rather than the sequence itself.

---

## 2. Scope — what is and is not an item

**In scope:** anything a user can buy or install that is not the device, and any companion software
that is not the core app. That is: optional accessories, field-upgrade modules, consumables and
wear parts, shade and lens options, and companion applications.

**Out of scope, with the reason** — recorded so that "complete" in §5 is checkable rather than
asserted:

| Excluded | Why it is not an item |
|---|---|
| Core iOS / Android / web app | The platform, not a companion. Sequenced by `NP-APP-ROADMAP-001` §3, which the Watch app is downstream of. |
| [T2](GLOSSARY.md#t2) [HIPAA](GLOSSARY.md#hipaa) cloud · [FHIR](GLOSSARY.md#fhir) R4 · [LSL](GLOSSARY.md#lsl) · scripting [API](GLOSSARY.md#api) · multi-patient dashboard · [sLORETA](GLOSSARY.md#sloreta) | **Contents of the [Pro Full](GLOSSARY.md#pro-full) configuration** (CLAUDE.md §2.1), sold with the tier. Nothing to sequence separately. |
| [TMS](GLOSSARY.md#tms) hub · 21-ch [qEEG](GLOSSARY.md#qeeg) cap · 1170 nm deep [PBM](GLOSSARY.md#pbm) · clinical [tACS](GLOSSARY.md#tacs) | Same — configuration contents (CLAUDE.md §2.1/§3), not accessories. |
| T2 service contract ($1,800/yr) | A service attached to a configuration, not a roadmap item. |
| 45 / 65 / 100 W chargers | CLAUDE.md §2.2 is **LOCKED** and keyed to peak draw; the charger is auto-included at every upgrade and is never an optional purchase. The $19 at-cost 65 W upgrade is an intent signal, not an accessory. |
| S1 opaque shade (<0.5% VLT) | In the box (`docs/reference/modality-stack.md`). |
| On-head TEC · scalp-gap ventilation · vapour compression | **Not recommended** — `NP-THERM-COOL-001` §8 and §9. Rejected options are not low-priority items. |
| Sealed pneumatic loop | Out of scope by `NP-THERM-COOL-001` §8 **D-2**; `OI-THCOOL-06` closed with it. |

---

## 3. The criterion

### 3.0 Governing rule — rank the item for what it does, not for what it could be sold as

This is D-3's marketing constraint, promoted to the rule that governs how every other test is
scored. D-3 found that the hip ice pack extends the **ambient envelope** and does **not** shorten
sessions on a 45 W brick, and bound copy, packaging, the store page and the in-app upsell to say
only the former — the same prohibition `NP-PWRSRC-001` §12 states: do not sell a source that changes
nothing.

The ranking consequence is that an item is scored on its **demonstrated** effect. Where a document
states what an item does and what it does not do, the ranking takes both halves. An item cannot buy
rank with a claim its own specification withholds.

### 3.1 The four tests, applied lexicographically

**Lexicographic, not weighted.** Test 1 decides; Test 2 only separates items that tie on Test 1; and
so on. This is not a stylistic choice — it is what D-3 actually did. D-3 did **not** trade the ice
pack's lower draw (~1–2 W against 56–188 W), its preserved [Autonomous operation](GLOSSARY.md#autonomous), or its independence from
mains against the chiller's benefit. It asked *what does each one change*, found that one raises the
binding term and the other does not, and stopped. A weighted score would have let the ice pack's
real merits buy back rank and inverted a decision already taken. The criterion reproduces the
decision it generalises (§4).

---

#### Test 1 — Capability class (primary key)

*What does the item change about the therapy the platform delivers?*

| Class | Test | Reading |
|---|---|---|
| **C1 — Access** | Without the item, the therapy does not reach the user **at all** | Two forms, both C1: the platform has no other way to deliver the channel, **or** the user cannot physically receive a channel the platform does deliver |
| **C2 — Binding relief** | The item raises the term that is **currently** the binding `min()` | D-3's own test, stated generally |
| **C3 — Continuity** | Without the item, therapy already delivered **stops or degrades** | Split in §3.2 |
| **C4 — Envelope** | Same therapy, **wider conditions of use**. No change to dose, protocol or concurrency | The ice pack's honest description, stated generally |
| **C5 — Experience** | No change to delivered therapy, its dose, or its envelope | |

Three notes on applying Test 1, each of which decided a real placement below:

- **C1's second form is not a courtesy.** A channel the platform delivers but a given user cannot
  receive is, for that user, a channel the platform does not deliver. This is what puts the S3 Rx
  system in C1 — *conditionally*, because the document set does not currently answer whether it
  needs to (`OI-ACC-01`, §7).
- **C2 is a claim about the present, not about size.** An item is C2 only while the term it raises
  is the one that binds. `NP-THERM-COOL-001` §6.7.1 is the worked instance: on a 45 W brick the
  **electrical** term binds first at 6.4 tiles, so cooling alone — which raises only `thermal` —
  cannot be C2 no matter how much cooling it delivers. When the binding term changes, classes
  change; §6 makes that a re-run trigger.
- **A regulatory declaration can set a class.** Where the product's own filing position declares an
  item to be non-therapeutic, C1–C4 are foreclosed and the item is C5 by that declaration rather
  than by judgement. This is how the Watch app is placed, and it is the least arbitrary placement
  in §5.

#### Test 2 — Reach (first tie-break)

*Over how much of the shipped installed base is the item's function available?*

Counted over **configurations** (CLAUDE.md §2.1), because that is a fact the document set states,
not an estimate: an item usable in Core–through–Pro Full reaches more than one usable from Home
Standard up, which reaches more than one usable on T2 only.

**Boundary against §3.3, stated explicitly because it is the easiest place to cheat.** Reach counts
the **addressable population**, which follows from the locked tier definitions in CLAUDE.md §1–§2.
It does **not** count how soon a gate will lift. A T2-only item has narrow reach because T2 is a
smaller installed base for the whole horizon of this ranking (T2 is 18–36 months post-T1, CLAUDE.md
§1) — not because `#73` is unresolved. The first is a product fact; the second is an open question,
and §3.3 forbids open questions from setting order.

#### Test 3 — Irreversibility of omission (second tie-break)

*Does not shipping it now foreclose something, or merely defer it?*

An item that must be provisioned at a window that closes — a tooling first cut, a socket, a partner
contract — ranks above an equal-class, equal-reach item that can be added at any time. Deferral is
cheap; foreclosure is not.

This test carries one consequence that is **independent of rank**, recorded in §7: a foreclosing
provision should be made whether or not the item it serves is ever released, when the provision is
free and the retrofit is not.

#### Test 4 — Cost to ship (final tie-break)

*Engineering and qualification work to get it into a user's hands.*

> **⚠ No cost, [COGS](GLOSSARY.md#cogs), [BOM](GLOSSARY.md#bom), margin or retail figure is an input to this ranking, at any test.**
>
> This is a constraint, not a preference. CLAUDE.md §2.1: every configuration cost figure in the
> document set is a **floor**, not an estimate — each excludes the uncosted [term **U**](GLOSSARY.md#term-u), because
> `OI-HEXTILE-02` has selected no 660/808 nm emitter and `OI-HUB-C08` therefore cannot be closed.
> Retail is unlocked but **no new price is set, and none may be set before `OI-HEXTILE-06`**
> (`OI-COST-10`). A ranking that consumed those numbers would be asserting a cost comparison the
> document set cannot make, and would silently re-rank itself when term U lands.
>
> Test 4 is therefore *relative engineering effort against work already specified* — a BOM delta
> quoted in §5 is context for the reader, never an input. Where two items tie through Tests 1–3 and
> their effort is not distinguishable from the document set, §3.4 applies.

### 3.2 C3 is split, because "degrades" and "blocks" are not the same fact

Consumables and wear parts all sit in C3, and ordering nine of them on reach alone produced an
ordering that contradicts what the safety architecture actually does. The split is mechanical:

- **C3a — blocking.** Absence stops a session, because an authentication or an interlock says so.
  The evidence is a named mechanism: an [authenticated consumable](GLOSSARY.md#authenticated-consumable) (CLAUDE.md §2.3), an impedance
  interlock (CLAUDE.md §4.2; `NP-FMEA-001` FMEA-M06; `NP-FMEA-GEOM-001` FMEA-G02-01's >5× baseline
  cutoff).
- **C3b — degrading.** Absence reduces quality, comfort or service life, with no mechanism that
  refuses the session.

An item is C3a only if a document names the mechanism. "It would probably be bad" is C3b.

### 3.3 Dependencies are recorded, never ranked

Every row in §5 carries a **Gate** column naming what the item waits on and whether the gate is
**EXTERNAL** (the result is outside the project's control) or **INTERNAL**.

**No gate is an input to any of the four tests.** Two reasons, and the second is the operative one:

1. A gate's *lifting date* is not evidence about an item's value. HOPE Phase 3 reading out in
   mid-2026 or mid-2027 does not change what a 40 Hz tactile channel delivers if it reads out
   positive.
2. **A ranking that consumed gate dates would silently re-rank itself every time a trial slipped or
   a supplier moved** — which is precisely the re-litigation this document exists to prevent, arriving
   through the back door. Issue #344 asks for the dependencies to be *recorded* rather than left to
   set the order; §5's Gate column is that record.

The practical reading: **rank says what to build; the Gate column says what you can build now.**
They are read together and neither substitutes for the other.

### 3.4 Ties

If two items tie through all four tests, **they are recorded as peers and share a rank number.**
Inventing an order to avoid a tie is the failure mode this criterion exists to prevent — an
invented order carries no reasoning, so the next reader re-litigates it. §5 contains one such
peer pair, and it is a real one: the two lens options are mutually exclusive (S2 is standard-lens
only) and therefore serve disjoint populations.

### 3.5 Placement procedure for a new item

Four steps, no meeting required:

1. Read §2. If the item is out of scope, record it in §2's table with the reason and stop.
2. Apply Test 1. Cite the document that establishes the class. If the class is C3, apply §3.2 and
   cite the mechanism, or default to C3b.
3. Apply Tests 2, 3, 4 in order **only against the items already in that class**. The rest of §5
   does not move.
4. Record the gate and its EXTERNAL/INTERNAL kind. If the class cannot be settled from the document
   set, raise an `OI-ACC-nn` [open item](GLOSSARY.md#open-item) rather than guessing, place the item at its **lower** candidate
   class in the meantime, and say so in the row — as `OI-ACC-01` does for the S3 Rx system.

Step 3 is the property that makes the artifact durable: adding an item touches one class, not the
list.

---

## 4. Falsification — does the criterion reproduce D-3?

Per `NP-CONV-001` §8, a rule is not trusted until it has been run against the case it claims to
explain. D-3 is the only ranked pair the document set contains, so it is the only available test —
and it is a real one, because it was decided *before* this criterion existed.

| | TEC base-station chiller | Hip ice / PCM pack |
|---|---|---|
| **Test 1 — class** | **C2** — arrives with a mains base station, so it raises **both** the electrical and the thermal terms; `maxConcurrent` moves and cascades shorten | **C4** — raises only `thermal`; on a 45 W brick the **electrical** term binds first at 6.4 tiles, so nothing about delivered therapy changes |
| **Tests 2–4** | not reached — Test 1 separates them | not reached |
| **Criterion's result** | **above** | **below** |
| **D-3's result (2026-08-30)** | **above** | **below — "low"** |

Test 1 alone separates them, in the direction D-3 decided, for the reason D-3 gave
(`NP-THERM-COOL-001` §6.7.1). Tests 2–4 are never reached.

**Two checks that the reproduction is not circular:**

- **The criterion had to be able to get this wrong, and a weighted one would have.** The ice pack
  wins on three real axes — draw (~1–2 W vs 56–188 W), preserved Autonomous operation (the chiller has
  none), and no mains dependency — and it is the *only* one of the two that works away from a wall.
  Any additive rubric weighting autonomy or draw meaningfully inverts D-3. Lexicographic ordering is
  what holds the decision, and §3.1 says so rather than leaving it to be rediscovered.
- **The magnitude claim survives too.** D-3 called the ice pack **low** priority, not merely second.
  §5 places it **15th of 19** with only the two lens options, the Watch app and the deferred fit-over
  goggle below it. That was
  derived, not fitted: the ice pack's rank falls out of C4 sitting below C1–C3, and nothing in the
  criterion mentions the ice pack.

**The second test, and it is the one Rev 1 said was missing (added Rev 2).** Rev 1 recorded that D-3
compared two items *within* one class-pair, so the C1-over-C2-over-C3 ordering was argued rather than
falsified, and named that the part of §3 most open to challenge.

**A cross-class case has now arrived on its own.** On 2026-09-14 [the principal](GLOSSARY.md#the-principal) decided that
corrective-eyewear users buy prescription lenses for the goggle assembly, that no fit-over goggle is
intended, and — independently — that a fit-over assembly should be specified but held at **very low
priority**, unbuilt absent specific user requests. The criterion was applied to it afterwards, by
§3.5's four steps, with no reference to that judgement:

| | Fit-over goggle assembly |
|---|---|
| **Test 1 — class** | **C5.** Access is already delivered to this cohort by rank 2, so it unlocks nothing; dose, protocol, concurrency and envelope are unchanged |
| **Test 2 — reach** | Narrowest in the set — below rank 18 |
| **Tests 3–4** | Forecloses nothing by waiting; highest engineering cost in the table |
| **Criterion's result** | **rank 19 — bottom of the set** |
| **Principal's judgement (2026-09-14)** | **"very low priority"** |

Two things make this a real test rather than a restatement. **It crosses classes** — the placement
turns on C5 sitting below C1, which is exactly the ordering Rev 1 could not falsify. And **the
criterion had to be able to put it higher**: the naive reading is that a fit-over assembly serves the
*same* access need as rank 2, which would make it C1 and put it near the top. §3.1's C1 test is what
refuses that — access is about whether therapy reaches the user, and it already does.

**What is still not falsified:** the C2-to-C3 and C3-to-C4 boundaries have no decided case either
way. §6's triggers remain written so that challenging the class ordering is a re-run of §5 rather
than an argument about one item.

---

## 5. The ordered priority set

19 items, 18 ranks (one peer pair). **Rank is value delivered; the Gate column is what it waits on;
§3.3 governs how to read them together.** Figures are context, never inputs (§3.1 Test 4).

### C1 — Access · without the item the therapy does not reach the user

| # | Item | Class evidence | Reach | Gate |
|---|---|---|---|---|
| **1** | **40 Hz vibrotactile pad** (#31; was the mastoid [LRA](GLOSSARY.md#lra) pad) | The 40 Hz somatosensory channel exists nowhere else on the platform. `docs/reference/accessories-roadmap.md` states it directly and names what does *not* substitute: the Watch's Taptic output is uncharacterised, wrist-to-brain coupling is soft-tissue attenuated, and `NP-APP-ROADMAP-001` Rev 3 records that **watchOS has no continuous-waveform haptic API at all** (`CHHapticEngine` does not exist there). *(This cell once added "Mastoid placement couples to bone". Withdrawn 2026-12-08, `OI-ACC-13`: the pad leaves the mastoid, and a felt stimulus needs only skin contact. The class rests on the channel, not on the site.)* | [T1](GLOSSARY.md#t1) + T2, every 40 Hz / GENUS protocol | **INTERNAL, decided 2026-12-07 (`OI-ACC-10`, closed; the principal with Product and Clinical): released as a wellness accessory that makes no outcome claim, once three internal gates pass.** (1) The bench shows 40 Hz ± 0.5 Hz at the skin from the selected actuator (`OI-ACC-11`: the specified coin LRA and DRV2605L cannot; a voice-coil shortlist goes to the bench). (2) The pad has limits (`OI-HLIM-15`), and the vestibular hazard of low-frequency head vibration is in the risk file (`OI-ACC-12`; entered 2026-12-11, unscored, as `RISK-VIBPAD-01` in `NP-RISK-002` §4.5, which `NP-RM-001` §8.1 names as the file of record; **an entry meets this gate, rated or not**, the principal, 2026-12-11). (3) A [NeurOne](GLOSSARY.md#neurone) tolerability and 40 Hz [entrainment](GLOSSARY.md#entrainment) study at the pad's site passes (`OI-ACC-12`). **What (3) decides (2026-12-20, the principal; `NP-CLIN-VIBPAD-001` §12.2):** tolerability and delivery at the skin decide it; the 40 Hz [EEG](GLOSSARY.md#eeg) response is measured and reported, never a pass criterion, and is stated nowhere outside the design history (Q-P1); and the pad is released only at or below the acceleration and session length the study tested, so raising either above them reopens (3), and the study runs after `OI-HLIM-15` sets the limits (Q-P2); the pad's instructions name diagnosed vestibular disorders as a reason not to use it and require seated use (`NP-IFU-001` IFU-51), and the residual for people with an undiagnosed asymmetry is stated in the rating of `RISK-VIBPAD-01` (Q-P3). The pad does not sit on the mastoid, which the audio cup's bone element keeps (`OI-ACC-13`, closed 2026-12-08); its anchor boss moves to the temple region of the temporal wing, and the coordinate is set before the wing's first cut (`NP-TOOL-SHELL-002` `OI-TSHELL2-09`, region set 2026-12-08). No pad copy names gamma, GENUS, cognition, memory, attention or Alzheimer's disease, or implies a result (`docs/reference/marketing-notes.md`). No human outcome evidence gates it, because none could be claimed on a T1 wellness product. The former gate, HOPE Phase 3 (#30), missed its primary endpoint on 2026-11-16 and never tested a tactile channel. The rank does not move (§3.3). **See §7: the anchor-boss provision does not wait on this** |
| **2** | **S3 prescription clip + Rx insert** (#25) | **C1 confirmed — `OI-ACC-01` CLOSED 2026-09-14 (principal).** Corrective-eyewear users buy prescription lenses *for* the goggle assembly; there is **no intent to build a goggle that fits over the user's own glasses**, and `NP-HW-FITOVER-001` §1 records that as a positive design decision. So the platform provides **exactly one path** by which this cohort reaches the visual modality, which is §3.1's second form of C1 exactly — *a channel the platform delivers but a given user cannot receive*. Rev 1 held this rank on a flagged judgement; it is now **derived** | T1 + T2 ([Home Standard](GLOSSARY.md#home-standard) and up — goggles), the corrective-eyewear cohort | **INTERNAL** — partner optician network contract (`docs/status/pending-decisions.md` §13.4; `NP-DP-001` Month 10). `docs/reference/service-network.md` records Tier A opticians as **already engaged via the S3 programme**, so this gate is further along than its rank implies |
| **3** | **1064 nm snap-in [smart zone module](GLOSSARY.md#smart-module)** (field upgrade) | Adds the **cortical depth tier** of the three-tier penetration stack (660 surface → 1064 cortical → 1170 deep). No other part delivers it; base modules are unchanged | T1 + T2, opt-in per zone | **INTERNAL** — hub-side cluster fan-out unimplemented (`OI-HUB-C01…C19`); emitter selection (`OI-HEXTILE-02`). **Also regulatory:** 1064 nm [irradiance](GLOSSARY.md#irradiance) is inside the single RISK-03 counsel engagement (Issue #5, `NP-REG-PBM1064-001` Rev 1 §8) — do not open a parallel engagement |
| **4** | **Cervical [tcVNS](GLOSSARY.md#tcvns) accessory** (#24) | Cervical vagus trunk activation is higher than the auricular branch and is **not available on T1 at all** (T1 is auricular-only, deliberately: no carotid proximity) | **T2 only** — narrowest reach in C1 (§3.2's boundary note: this is the addressable population, not the gate) | **INTERNAL** — separate [510(k)](GLOSSARY.md#510k) required (predicate: electroCore gammaCore K163334 / K173323); T2 programme #73. [Safety MCU](GLOSSARY.md#safety-mcu) owns the cardiac interlock (CLAUDE.md §4.2) |

### C2 — Binding relief · raises the term that currently binds

| # | Item | Class evidence | Reach | Gate |
|---|---|---|---|---|
| **5** | **TEC base-station chiller** | Arrives with a mains base station, so it raises **both** terms of `min(electrical, thermal, dose)`; `maxConcurrent` moves and cascades shorten. Cascading is the only real thermal-injury exposure in the document set (`NP-PWRSRC-001` §5.5, 292 [CEM43](GLOSSARY.md#cem43) on Vascular Baseline), so the clinic argument is **dose, not time** | Clinic / high-concurrency sessions, both tiers. Autonomous operation **not** possible | **INTERNAL** — anti-fog is the binding constraint, not cooling: the scalp gap's dew point is ~31 °C, the module face must stay in a ~32–42 °C band, and a thermostatic tempering valve is mandatory. `OI-THCOOL-11` tests whether the dual-PD fouling discriminator already detects condensation onset. Mains siting per `NP-PWRSRC-001` §8; planner must **detect** cooling state, not be told it (`SR-FAN-06`) |

> **C2 has exactly one member, and that is informative.** Every other candidate either changes what
> the platform can deliver (C1) or changes nothing about the binding constraint (C3–C5). If a second
> C2 item ever appears, §6's **second** trigger — the binding term changed — has probably already fired, and §5 is due a re-run rather than an insertion.

### C3a — Continuity, blocking · a named mechanism refuses the session

| # | Item | Blocking mechanism | Reach | Gate |
|---|---|---|---|---|
| **6** | **Electrode [hydrogel](GLOSSARY.md#hydrogel) tips** | Impedance interlock: `NP-FMEA-GEOM-001` FMEA-G02-01 cuts off above 5× baseline; `NP-FMEA-001` FMEA-M06 checks pre-session and at 1 Hz mid-session. App impedance-trend prompt ([measurement-triggered](GLOSSARY.md#measurement-triggered), CLAUDE.md §5.2) | **Every configuration** — Core ($449) is EEG-only and still needs them. Widest reach of any item in §5 | Shipping |
| **7** | **[VNS](GLOSSARY.md#vns) clip pads** | Safety MCU holds if contacts are not impedance-confirmed (CLAUDE.md §4.2). Electrochemical degradation from VNS current is the wear mechanism | [Home Lite](GLOSSARY.md#home-lite) and up (VNS+[HRV](GLOSSARY.md#hrv) clip) | Shipping |
| **8** | **Intranasal [hygiene sleeves](GLOSSARY.md#hygiene-sleeve)** | **The only authenticated consumable** (CLAUDE.md §2.3) — no authenticated sleeve, no intranasal session | Home Standard and up (intranasal PBM is modality ②) | Shipping. *Its status as primary [MRR](GLOSSARY.md#mrr) driver is not a ranking input (§3.1 Test 4)* |
| **9** | **Cervical tcVNS gel pads** (5-pack) | Same interlock chain as the accessory it serves: impedance confirmation plus the cardiac-rhythm interlock | T2 only | T2 programme (#73). **`OI-ACC-03` CLOSED 2026-09-22** — row added to `docs/reference/commercial-model.md` §2.3. Replaced on failure: the impedance check in this row's mechanism column **is** its trigger (a condition measurement that refuses the session), which confirms C3a. Reuse permitted by decision. Price not set (`OI-COST-10`). The app now names the failing pad's side and lights it on a neck diagram; the hub side of that path is `OI-ACC-07` |

### C3b — Continuity, degrading · no mechanism refuses the session

| # | Item | What absence costs | Reach | Gate |
|---|---|---|---|---|
| **10** | **Interface protection covers** (complete kit) | Ingress protection across all interfaces. All tethered — loss prevention by design. Ranked above the port covers on coverage, not on kind; the two are near-peers | Every configuration | Shipping |
| **11** | **[Accessory port](GLOSSARY.md#accessory-port) covers** (3-pack) | Port ingress. Magnetic, tethered, 3 installed + 2 spare | Every configuration | Shipping — ownership of the anchor posts is settled (**`OI-ART-07`** closed 2026-09-23: `NP-TOOL-HUB-001` F-02), but **no tooling document yet anchors these covers**: HUB F-02 names [USB-C](GLOSSARY.md#usb-c) and a [DFU](GLOSSARY.md#dfu)/service port and omits the hub accessory ports (**`OI-HTOOL-08`**), and specifies compression-fit covers where this [SKU](GLOSSARY.md#sku) is magnetic |
| **12** | **[Boa](GLOSSARY.md#boa) regrease kit** ($4.99) | Fit-system service life — 50,000-cycle-rated dial, PTFE-lined channel. Ranked below the covers on Test 3: an unprotected port is an irreversible ingress event, a dry dial is wear | Every configuration | Shipping |
| **13** | **Audio cup mesh frame** (pair) | Driver fouling; app driver-impedance flags it (measurement-triggered). Snap-in, user-replaceable | Home Standard and up (audio is modality ⑦) | Shipping |
| **14** | **Audio cup foam** (set) | Seal and comfort | Home Standard and up | Shipping — **`OI-ACC-02` CLOSED 2026-09-15** (principal; disposition in `docs/reference/commercial-model.md` §2.3 and `docs/status/completed-decisions.md`). Neither side was wrong about the *product*: the shipped code already triggers on a session count, and the calendar lived only in the table's prose. **Two claims made in this row were wrong** and are corrected there: the foam is **not** "the one calendar-triggered consumable reminder in the document set" — the mesh frame, the interface covers and the S3 Rx insert are all calendar-denominated in the Interval column, and the mesh frame's claimed measurement is unimplemented (`OI-ACC-05`) |

### C4 — Envelope · same therapy, wider conditions of use

| # | Item | Class evidence | Reach | Gate |
|---|---|---|---|---|
| **15** | **Hip ice / PCM pack** | **Ambient envelope only** — the device runs in a hot room instead of derating or blocking, and on a 45 W brick it does **not** shorten sessions, because electrical binds first. Preserves **Autonomous operation**, which the chiller cannot (USB-C, ~1–2 W pump; runs off a power bank). Capacity is a depleting budget: 182 g ice per 30 min at 6 tiles | Every configuration | **INTERNAL** — same anti-fog band and tempering valve as rank 5; `OI-THCOOL-11`. **Binding marketing constraint (D-3):** the session-time claim belongs to the base station alone — copy, packaging, store page and in-app upsell alike |
| **16=** | **EC lens** (+$89 upgrade / $129 standalone) | Bistable 5–75 % VLT, 2 s transition, clears to 75 % on power restore. Widens the ambient light conditions in which a visual or [Invisible Retinal Light Therapy](GLOSSARY.md#irlt) (IRLT) wear session is tolerable. Secondary: the EC driver monitors transition time as a **contact-resistance proxy**, detecting rim corrosion. **Contestable at C5** — it is sold as a premium comfort upgrade; C4 is taken on the conditions-of-use test, and the C5 reading is recorded so it can be moved without re-running §5 | Home Standard and up, as an upgrade | Shipping |
| **16=** | **S2 polarising shade** (~12 % VLT) | Same envelope argument, fixed rather than variable. **Peer of the EC lens under §3.4, not below it:** S2 is *standard lens only*, so the two are mutually exclusive and serve disjoint populations. Neither is a rung of the other's ladder | Home Standard and up, standard lens only | Shipping |

### C5 — Experience · no change to therapy, dose or envelope

| # | Item | Class evidence | Reach | Gate |
|---|---|---|---|---|
| **18** | **RETIRED 2026-10-21 (Rev 5) — Apple Watch sync app** (#32) | **Class set by the product's own regulatory declaration**, not by judgement: `NP-APP-ROADMAP-001` §6 and `docs/reference/accessories-roadmap.md` declare every Watch-delivered function to be session monitoring / user-interface aid, **not therapeutic delivery** — therapeutic claims attach to NeurOne hardware only. That declaration forecloses C1–C4. Highest reach in its class and $0 hardware BOM, but Test 1 is the primary key | Every iPhone + Watch user, all configurations | **INTERNAL** — downstream of the core iOS app (`NP-APP-ROADMAP-001` §3). Four phases; **Phase 3 rescoped** to a low-rate rhythmic cue, honestly labelled, because watchOS cannot render 40 Hz; **Phase 4 blocked on `OI-WA-02`** (screen brightness ≥100 nits at 40 Hz) |
| **19** | **Fit-over goggle assembly** (deferred) | **C5, and capability-*negative* against the committed path.** `NP-HW-FITOVER-001` Rev 1. Not C1: access to the visual modality is **already delivered** to the corrective-eyewear cohort by rank 2, so a second route unlocks nothing. Not C2–C4: dose, protocol, concurrency and envelope unchanged — and §5.2 of that document recommends **withdrawing IRLT** on such an assembly, because [NIR](GLOSSARY.md#nir) transmission through an undisclosed, uncharacterised spectacle lens is a metered *emission*, not a metered dose. What it offers is that the user need not buy an Rx insert. Below rank 18 on **reach**; also the highest-engineering-cost item in this table on Test 4 (a second assembly, a second tooling family, and a new visual safety case) | Corrective-eyewear users who decline the S3 path — narrowest in the set | **EXTERNAL — demand.** Nothing starts without specific recorded user requests (`NP-HW-FITOVER-001` §2.2). **Forecloses nothing by waiting** (§3.1 Test 3): it is a separate assembly, so no first-cut provision keeps it possible |

---

## 6. When this set is re-run

Extending the list is §3.5 and touches one class. **Re-running §5 as a whole** is warranted on
exactly four triggers, and on nothing else — in particular, not on a calendar:

| Trigger | Why it re-ranks | Watch |
|---|---|---|
| **An item's class changes** | Class is the primary key, so a class change moves an item across bands, not within one | **Fired once and was absorbed, not re-run (Rev 2):** `OI-ACC-01` closed C1-confirming, so rank 2 did not move and no other row did either. A class change that *confirms* the held class costs nothing; one that flips it is the expensive case |
| **The binding term changes** | C2 is a claim about what binds *now* (§3.1). If the electrical term stops binding first, cooling-only items become C2 and rank 15 moves to rank 5's band | `NP-THERM-COOL-001` §6.7.1; `OI-PWR-11`; `OI-PWRSRC-22` |
| **A new capability class is needed** | An item that fits no class in §3.1 means the class set is incomplete, and the ordering argument in §4's last paragraph needs re-testing | — |
| **A locked configuration or tier definition moves** | Test 2 counts over configurations (CLAUDE.md §2.1) and tiers (§1). If those move, reach moves | `OI-COST-08` (the T1/T2 ladders collide) |

**Not triggers:** a gate lifting or slipping (§3.3); a price being set (§3.1 Test 4); term **U**
landing; a new BOM estimate.

---

## 7. Consequences that do not wait on the ranking

**One, and it is the reason §3.1 has a Test 3.**

The pad's hardware provision — the anchor boss in the temporal stability wing — is
**free at first tooling cut and expensive afterwards**, and `docs/reference/accessories-roadmap.md`
already records it as a zero-incremental-cost provision. Its window is the wing's first tooling cut (written as the shell's until 2026-12-08: the wing is a separate moulding, `NP-TOOL-SHELL-002` `OI-TSHELL2-09`).
Its gate, #30 / HOPE Phase 3, is **EXTERNAL** and will not lift on that schedule.

**Provision it regardless of where HOPE lands.** The provision is not the accessory: if HOPE reads
out negative the boss is an unused feature in a moulding, and if it reads out positive without the
boss the pad needs new shell tooling. The asymmetry is total, and it is independent of the pad being
ranked 1st, 10th or excluded — which is exactly why it is recorded here rather than inferred from
rank 1.

**HOPE read out on 2026-11-16, and this section's argument held.** The primary endpoint was missed, so
the boss is the unused feature described above: retained, and marked inactive in `NP-TOOL-SHELL-002`
(`OI-TSHELL2-08`, closed). Whether the pad is ever released no longer waits on HOPE. Spectris has no
tactile channel, so the trial never bore on this item. **`OI-ACC-10` closed on 2026-12-07:** the pad is
released as a wellness accessory once its three internal gates pass (§5 rank 1). The boss stays inactive
until then, and becomes the pad's anchor when they do. **The provision is free only in the right place.** On 2026-12-08 the pad left the mastoid (`OI-ACC-13`), so the boss's location was reset. The same day its region was set to the temple, and its coordinate waits on the wing's geometry (`NP-TOOL-SHELL-002` `OI-TSHELL2-09`, narrowed). **Two qualifications to "free".** The boss gates the wing's first cut, not the shell's, because the wing is a separate snap-on moulding. And the retrofit cost this section leans on ($15,000–40,000 plus 6–8 weeks) has no derivation (UC-265). This section's argument still holds: the boss is still provisioned, at the temple.

**This is the document's only tooling-relevant output**, and it changes no tooling specification; it
is an argument for a provision already described.

---

## 8. Open items raised

`OI-ACC-01…03` were found by building §5 — each is a place where the document set could not answer a
question the ranking had to ask. `OI-ACC-10` was found when rank 1's external gate read out (2026-11-23), and its closure (2026-12-07) raised `OI-ACC-11` and `OI-ACC-12`; `OI-ACC-11`'s actuator survey (2026-12-08) raised `OI-ACC-13`, whose closure the same day raised `NP-TOOL-SHELL-002` `OI-TSHELL2-09`. None is tooling-blocking; `OI-ACC-01` is tooling-*relevant*.

| ID | Item | Owner |
|---|---|---|
| **OI-ACC-01** | ~~Can the goggle assembly be worn over corrective eyewear?~~ **CLOSED 2026-09-14 (principal).** **No, and by design.** Corrective-eyewear users buy prescription lenses *for* the goggle assembly — the S3 Rx path, already supported by the Tier A optician network. A goggle sized to be worn over the user's own glasses is specified as a deferred concept in `NP-HW-FITOVER-001` and held at rank 19 behind a demand gate. **Effect on §5:** rank 2's C1 class is confirmed and is now derived rather than judged. **Effect beyond §5:** the decision is load-bearing for safety, not only for sizing — `NP-HW-FITOVER-001` §5.1 finds that `NP-HFE-001` CT-03's *"safety is not shade-dependent"* argument does **not** transfer to a user-supplied lens, because shades snap on outboard of the lens while the 940 nm [IR](GLOSSARY.md#ir) eye-open sensor looks inboard, so a spectacle lens would sit inside the interlock path and could read as a false eye-open — the permissive direction on a Class C interlock | **CLOSED** — was ME + Product |
| **OI-ACC-02** | **CLOSED 2026-09-15 (principal) — neither offered outcome; the framing had a false premise, and this row's refusal to invent a trigger was upheld rather than overturned (none was invented).** As raised: the foam's prompt is recorded "Calendar reminder" in `docs/reference/commercial-model.md` §2.3 while CLAUDE.md §2.3 forbids that, so either the foam needs a seal or compression proxy (design work) or the invariant needs an exception. **Reading the code found a third state already shipped:** `ConsumableInventory.swift` / `ConsumableModels.kt` trigger the foam on a **session count** from the hub's SHDR-class `CONSUMABLE_STATUS` — a measurement the device takes. The calendar existed only in this table's prose and could never have been anything else, the headset having no `VBAT` rail (`NP-FW-EMMC-002` §H.3.1). **The real defect was the threshold's provenance:** `150` was back-derived from "6–12 months" via an unvalidated daily-use assumption and did not match its own comment (`~180`) — the `NP-FW-EMMC-002` §G.2 class, taking that document's remedy (relabelled an unvalidated placeholder; value deliberately unchanged; carried by `OI-ACC-04`). **No seal measurement is obtainable** from the sensor set of `NP-FW-BENCH-001` §4.1 + `np_sw02_platform_hal.h` as of Rev 48: the foam is non-conductive and in no circuit, there is no microphone anywhere in the design, and the one audio impedance channel is an unimplemented stub measuring a conductive **mesh**. CLAUDE.md §2.3 gained a definition rather than an exception (Rev 48): condition measurement, or exposure count with its mechanism named. **Two claims in this document were falsified in the process** — see §5 row 14 and §8's sibling rows | Product + FW |
<<<<<<< HEAD
| **OI-ACC-03** | ~~The cervical tcVNS gel pad (5-pack) is a consumable with no consumables entry.~~ **CLOSED 2026-09-22 (principal).** `docs/reference/commercial-model.md` §2.3 now carries the row. *"Single-use"* (`NP-REG-CVNS-001` §2.4) is a **performance guarantee, not a reuse prohibition**: the pad is replaced when it fails, and single use is not enforced because failure is detected — per-electrode impedance ≤ 5.0 kΩ at 1 kHz before every session, enable refused by the safety MCU otherwise (`NP-HW-CVNS-001` `REQ-CVNS-06`, CLAUDE.md §4.2), a condition measurement under CLAUDE.md §2.3. **Price and [GM%](GLOSSARY.md#gm) not set** (`OI-COST-10`; no COGS). **One premise in the `OI-ACC-02` record is corrected, not inherited:** its *"20–40 sessions for the pads"* is the **auricular** clip's figure; the cervical pad has no interval to count. **Successor: `OI-ACC-07`** | **CLOSED** — was Product |
| **OI-ACC-07** | **The cervical gel pad's trigger refuses the session but tells the user nothing.** Raised 2026-09-22 closing `OI-ACC-03`. **App half done 2026-09-22 (principal direction: the message must say which pad location has failed, ideally on a graphic).** iOS and Android parse a new optional characteristic, `CVNS_PAD_STATUS` (`4E455550-0013-…`, NOTIFY 4 B: failed-electrode mask, which check, and the **side of the neck** of each electrode's pad), and show an alert that names the side — *"a gel pad on the left side of your neck failed its contact check"* — above a neck diagram that lights that side (`CervicalPadAlertView.swift`, `SessionScreen.kt`; ten `CVNS_PAD_*` keys in all eleven locales). **The side comes from the hub, never from the electrode number:** the hub knows the session's montage (`electrode_config`: bilateral = one pad each side, unilateral = both on one side) and its own wiring. **There is no helmet graphic to light:** the pads sit on the neck module, not in a helmet socket, and neither app draws the helmet (sockets are a text list) — so the graphic is of the neck, drawn as the wearer sees themself in a mirror and labelled Left/Right in words. **Remaining (FW + EE):** (1) the hub publishes `CVNS_PAD_STATUS` — no [GATT](GLOSSARY.md#gatt) server exists in firmware yet (`OI-WA-03`), and `NP_CVNS_FAULT_IMPEDANCE` is defined in `np_cvns_types.h` and raised nowhere; (2) the bilateral electrode-to-side mapping the hub reports depends on the cable conductor assignment (`NP-HW-CVNS-001` `OI-CVNSHW-01`); (3) in a unilateral montage both pads share one side and nothing yet distinguishes them (no neck-module geometry, `OI-CVNSHW-06`), so a single failure there is named by side only — the message reads *"a gel pad on the left side"*, which stays true; (4) Autonomous — **resolved in the user doc (principal, 2026-09-22):** `NP-REG-CVNS-001` §7.4 tells a wearer who sees the red light without the app to connect the phone and start again from the app, which re-runs the contact check and names the side. **Found while writing it:** the app is not told about a fault that happened while it was disconnected. For a pad this is harmless, because the check re-runs. For a **cardiac cutoff** it is not: §7.3 says not to restart without medical consultation, the Autonomous wearer cannot tell the red blink was cardiac, and the app confirmation that re-enable already requires (`REQ-CVNS-09`) has no screen saying a cutoff occurred; ~~(5) the matching [IFU](GLOSSARY.md#ifu) line~~ — proposed text added as `NP-REG-CVNS-001` §7.4, 2026-09-22. | FW + EE (app half done) |
| **OI-ACC-10** | ~~The mastoid pad has no evidence gate, because HOPE was never one.~~ **CLOSED 2026-12-07 (the principal, with Product and Clinical): the pad is released as a wellness accessory that makes no outcome claim, once three internal gates pass (§5 rank 1): the bench (`OI-ACC-11`), limits and the risk file (`OI-HLIM-15`, `OI-ACC-12`), and a NeurOne tolerability and entrainment study (`OI-ACC-12`).** Raised 2026-11-23 from the HOPE Phase 3 read-out (#30): Spectris delivers 40 Hz light and sound only, so no HOPE result could bear on a 40 Hz somatosensory channel. HOPE missed its primary endpoint (iADMARS at month 12, n = 663 analysed; Cognito at CTAD, 2026-11-16, as reported by NeurologyLive, Medscape and Fierce Biotech). **The evidence review (2026-12-07) found no sham-controlled human trial of 40 Hz tactile stimulation with a clinical endpoint, registered or published.** The one randomised trial is Bae et al., *Front Aging Neurosci* 2025;17:1526088 (KCT0010055). It enrolled healthy older adults, not a dementia population, and used head-worn bone-conducted pads at the forehead and temples. It compared 40 Hz against an active 20 Hz arm, with no sham, and randomised 30 people, of whom 23 were analysed. Of a battery of outcomes, one differed between arms: attention, p = .015, unadjusted. Adverse events were mild: dizziness, headache and temple discomfort in 4 of 30. Six authors are employees of AriBio or Jangsoo, the companies that make the device. (Methods, Results and Discussion read verbatim; the conflict and funding statements only in summary.) Cortical entrainment by touch at 40 Hz rests on one preprint (bioRxiv 10.1101/2025.03.14.639935: n = 15, an [ERM](GLOSSARY.md#erm) motor on the hand; read only through search summaries). Nothing has been measured at the mastoid. The preclinical anchor, Suk et al., *Front Aging Neurosci* 2023;15:1129510 (Tsai lab, mouse; full text), used whole-body vibration from speakers under the cages, not a local pad, and recorded no EEG. Two trials are candidates, neither verified at ClinicalTrials.gov (the host was unreachable from the session). NCT05196984 (MIT, Down syndrome) adds a tactile EEG condition in 10 participants, on an entrainment endpoint. AriBio has announced a 40 Hz vibrotactile trial with no registry number. Neither could serve as a named external gate. **Why the gate is internal:** an outcome result could never be claimed on a T1 general-wellness product (`docs/reference/regulatory-strategy.md`). What a wellness release needs is that the pad delivers what it says and is tolerated where it sits. The mastoid is the clinical site for provoking vestibular nystagmus with low-frequency vibration: one secondary source reports nystagmus in 16.7 % of 80 normal subjects at 30 Hz, and the review found no 40 Hz data. **Rejected:** a named external study (none exists to name); a NeurOne outcome [RCT](GLOSSARY.md#rct) (claimable on T2 only; HOPE is the scale reference, 673 people over 12 months); a wellness release without the study (it measures nothing at the site where the vestibular risk sits); no release. **The rank does not move** (§3.3). The anchor boss stays inactive until the gates pass (`NP-TOOL-SHELL-002` S2-F01). GitHub #31 now waits on these gates. Its retail price is a projection only (`OI-COST-10`) | **CLOSED** — was Principal + Product + Clinical |
| **OI-ACC-11** | **The pad's actuator: the specified parts cannot produce 40 Hz, and a voice-coil shortlist goes to the bench.** Raised 2026-12-07 by the `OI-ACC-10` evidence review; release gate (1). **Narrowed 2026-12-08 (the principal): the architecture and a bench shortlist are recorded, and the bench picks the part.** **Retired from the spec:** the 8–10 mm coin LRA (Jinlong JMC0834 class) and the DRV2605L. Coin LRAs resonate at about 150–240 Hz and respond only near resonance. The DRV2605L's open-loop period is `OL_LRA_PERIOD[6:0]` × 98.46 µs, at most 12.5 ms, so read as a full period its floor is about 80 Hz (no TI statement that the field is a half period was found). Its LRA output is a square wave, and continuous off-resonance drive is reported to overheat wideband actuators. **Architecture:** a 40 Hz sine derived from a crystal clock, which holds ± 0.5 Hz with orders of magnitude to spare, into a passive voice-coil actuator in the pad. The drive is a small class-D amplifier (the MAX98357A's DC blocker corner is 3.7 Hz, well below 40 Hz) or a wideband haptic driver with an open-loop sine (Renesas DA7280, stated 25 Hz–1 kHz). The DRV2625 is marginal: its 10-bit period field reaches 39.7 Hz, so 40 Hz sits at the edge of its range. Whether the amplifier sits in the hub (the pad is then a passive coil on two conductors) or in the pad is open, and it bears on the shared connector gap (`NP-HW-NASAL-001` `OI-NASAL-07`). **Why a voice coil:** a reaction-mass actuator's transmitted force falls roughly as (f/f0)² below resonance, so f0 must sit at or near 40 Hz. 1 g peak at 40 Hz is about 0.155 mm peak displacement. Moving a skin-loaded housing that far takes millimetre-scale internal stroke, which coin LRAs do not have. **Bench shortlist** (all figures from search snippets of datasheets and papers, none read in full; the proxy refused ti.com, digikey.com and the makers' sites): (1) **Actronika HapCoil-Plus HC171785P**, evaluated first: f0 45 Hz, rated 10–1000 Hz, 19.3 g pp on a 100 g load at maximum impulse voltage (no continuous figure found), about 20 mm diameter × 35 mm (one paper). (2) **Titan Haptics TacHammer Carlton C-151L337V5R2**: resonance range about 35–80 Hz, 5 g steady state (load not stated), 14 × 34 mm. (3) **Grewus HapForce 2**: "optimal at 50 Hz", 16.6 × 16.6 × 27 mm, no acceleration figure found. The Lofelt L5 (f0 65 Hz, ≥ 0.5 G at 35 Hz on a 30 g mass, 6.2 mm thick) is the benchmark only: it is probably out of production since Meta's acquisition, and its datasheet warns that a continuous sine at or below f0 overheats it. [Bone-conduction](GLOSSARY.md#bone-conduction) exciters and audio exciters resonate far above 40 Hz. **The bench measures, for each part, on a skin-loaded fixture rather than a free jig:** (a) frequency at the skin; (b) acceleration at the skin against drive, at 40 Hz; (c) 20 minutes continuous at 100 % duty, with the coil temperature; (d) the electrical power drawn; (e) **interference in the helmet's EEG at 40 Hz**, with the pad running on the head and the montage and A1/A2 ear reference in place. (e) matters because a magnet and coil carrying 40 Hz current sit on the head beside EEG electrodes wherever the pad goes (since 2026-12-08 off the mastoid, `OI-ACC-13`; the temple region of the wing is preferred, near T7/T8, and the A1/A2 ear reference is close when the VNS clip is worn, `NP-HW-EEGNET-001` `REQ-NET-19`), and any pickup lands at exactly the frequency `OI-ACC-12`'s entrainment study measures. **Found with it:** every shortlisted part stands 27–35 mm on its moving axis, against a receiver specified 5 mm proud of the wing (`NP-TOOL-SHELL-002` S2-F01). Their cross-sections (14–20 mm) fit the Ø 30 mm opening. A part mounted to vibrate into the skin therefore stands well clear of the wing, and one mounted sideways vibrates along the skin, not into it; the bench tries both. The original 80–120 mW draw is likely too low (the L5's rated drive into 8 Ω is about 245 mW, `UC-260`), and the port's "existing 500 mA capability" has no source (`UC-261`). `np_telem_vibrotactile_t.gain_reg` names the DRV2605L gain register and changes with the driver. The 0.6–1.2 G range and the ± 0.5 Hz tolerance remain underived (`UC-258`, `UC-068`), so the bench reports what each part can do, not whether it meets them. GitHub #31 task 1 | EE + ME |
| **OI-ACC-12** | **The pad's safety gate: the vestibular hazard, and a NeurOne tolerability and entrainment study at the pad's site.** Raised 2026-12-07 by the `OI-ACC-10` decision; release gates (2) and (3). (a) ~~Enter the hazard in `NP-RM-001`:~~ **Done 2026-12-11: entered (Rev 13) in the risk file of record, `NP-RISK-002` Rev 20 §4.5, as `RISK-VIBPAD-01`, unscored. The entry meets release gate (2), rated or not, and the skin at the pad's contact is entered beside it as `RISK-VIBPAD-02` (`NP-RISK-002` Rev 21 §4.6; the principal, 2026-12-11, both, Rev 14). The severity and probability stay Clinical + Safety's to set (`NP-RM-001` §8.2).** The hazard: low-frequency vibration at the mastoid is the clinical stimulus for vibration-induced nystagmus. *(2026-12-08, `OI-ACC-13`: the pad leaves the mastoid, the most effective vestibular site; the forehead is considerably less efficient where measured (Dumas et al., *Front Neurol* 2017;8:41), but skull vibration anywhere can reach the labyrinth, so the hazard entry stays, for the pad's actual site.)* and dizziness and headache were reported with head-worn 40 Hz vibration (Bae et al. 2025, 2 of 30). Limits for the pad are `OI-HLIM-15`. (b) A small IRB-approved study in healthy adults, using the helmet's own 8-channel EEG: 40 Hz steady-state power against a sham or off condition, and tolerability, meaning dizziness, nystagmus and skin, at the pad's acceleration range and session length. **Not set here:** n, pass criteria, sites and cost; Clinical writes them into the protocol before it is submitted. **Protocol drafted 2026-12-20: `NP-CLIN-VIBPAD-001` Rev 1, DRAFT, for Clinical to finalise** (a crossover of the pad on the skin against the same pad driven off it, with an OFF baseline and masking noise; tolerability by motion-sickness ratings, nystagmus under video-oculography, headache, discomfort and skin; the pickup bounded on a head phantom before any participant). Every figure in it is a proposal (UC-408 to UC-416), none decided. **Clinical still owes** (its §16): n, the pass criteria, the sites and investigator, the cost, the instruments, the population's range and exclusion windows, the stopping rules, the schedule and the analysis parameters. **The principal answered its gate questions on 2026-12-20** (its §12.2): the EEG result is reported and does not gate the release (Q-P1, A), and the pad is released only within the acceleration and session length the study tested (Q-P2). **The third followed the same day:** the study waits for `OI-HLIM-15` (the rest of Q-P2, option A); and since the study excludes diagnosed vestibular disorders, the pad's instructions name them as a reason not to use it and require seated use, drafted as `NP-IFU-001` IFU-51 and held, while the residual for people with an undiagnosed asymmetry is stated in the rating of `RISK-VIBPAD-01` (Q-P3, option A). Also open: Regulatory's view of the study's status (Q-R1), and, for the principal with the Privacy Lead, who may hold the participants' study data, which are [UHDR](GLOSSARY.md#uhdr) (Q-PRIV-1). The study supports a product-performance statement at most ("delivers 40 Hz at the skin"), never an outcome claim. **Its entrainment measure depends on `OI-ACC-11` (e):** the pad's own electrical or magnetic pickup at 40 Hz must be measured, and shown smaller than the effect sought, before any 40 Hz power in the EEG is read as cortical | Clinical + Safety |
| **OI-ACC-13** | ~~The mastoid is claimed twice: the pad and the audio cup's bone-conduction element.~~ **CLOSED 2026-12-08 (the principal): the audio cup's bone element keeps the mastoid, and the pad moves to a skin site off it.** Raised 2026-12-08 by `OI-ACC-11`'s actuator survey. `NP-HW-AUDIO-001` A11.2 puts a piezoelectric bone-conduction element at the mastoid in the cup body (`REQ-AUDIO-03`), and the pad's anchor boss sat at the mastoid contact point of the temporal wing (`NP-TOOL-SHELL-002` S2-F01). **Why the audio element keeps it.** Its mastoid placement is locked (`docs/reference/modality-stack.md` modality 7), and its output ceiling, `REQ-AUDIO-21`, is a force level on an [IEC 60318-6](GLOSSARY.md#iec-60318-6) artificial mastoid set against the [ISO 389-3](GLOSSARY.md#iso-389-3) reference thresholds, which are normative at the mastoid only; the forehead difference is an informative annex, and no standard covers the condyle or the temporal bone above the ear. Moving the element to the condyle would make the ceiling non-conservative, because studies find the condyle more sensitive than the mastoid: the same force is heard louder (Wang, Stenfelt et al., *Trends Hear* 2022;26, doi:10.1177/23312165221130185, full text; McBride, Letowski and Tran, *Ergonomics* 2008;51:702–718, abstract). **Why the pad can move.** A felt 40 Hz stimulus is carried by receptors in the skin, so contact is enough and bone coupling is not needed (Fleming and Luo, *Front Biol* 2013, PMID 24376457, full text; on hairy skin the rapidly adapting units are hair-follicle endings, not Meissner corpuscles). The mastoid is also the most effective site for vibration-induced nystagmus. The forehead is "considerably less efficient", and 40–150 Hz still provokes nystagmus in one-sided vestibular loss (Dumas, Curthoys et al., *Front Neurol* 2017;8:41, doi:10.3389/fneur.2017.00041, full text). The skin over the mastoid is cervical (great auricular and lesser occipital nerves, C2–C3); the forehead and temple are trigeminal (Kemp, Tubbs and Cohen-Gadol, *Surg Neurol Int* 2011, doi:10.4103/2152-7806.90699, full text). **Where the pad may go:** off the mastoid; off the mastoid tip and the neck muscles (sternocleidomastoid, suboccipital), whose vibration gives head-motion illusions and postural sway (Dumas 2017; Lackner and Levine 1979 and Pettorossi et al. 2015, secondary); not the crown, the least sensitive head site in head tactile mapping (Myles and Kalb, ARL-TR-4696, 2009, abstract only). **Preferred:** the temple region of the temporal wing; the occiput above the neck muscles is the alternative. Every candidate site lies near EEG electrodes, so `OI-ACC-11` (e) measures pickup wherever the pad goes. **Not read:** the ISO 389-3 tables (the forehead annex and the values below 250 Hz), the full Fredén Jansson 2017 paper, and any 40 Hz vestibular data in healthy subjects; whether 1 g at 40 Hz is audible through bone is open (its harmonics are the likelier audible part). **Rejected:** both parts side by side on the mastoid (20 minutes of 40 Hz on the most vestibularly active site, coupling into the cup's element and microphone); the pad keeping the mastoid (reopens modality 7 and `REQ-AUDIO-03`, and leaves `REQ-AUDIO-21` without a standard basis); never wearing them together (drops the pad's audio sync, and with the photic refusal leaves it no 40 Hz channel to pair with). **Successor:** the anchor boss's location, `NP-TOOL-SHELL-002` `OI-TSHELL2-09`, blocking first cut | **CLOSED** — was ME + Product |
=======
| **OI-ACC-03** | ~~The cervical tcVNS gel pad (5-pack) is a consumable with no consumables entry.~~ **CLOSED 2026-09-22 (principal).** `docs/reference/commercial-model.md` §2.3 now carries the row. *"Single-use"* (`NP-REG-CVNS-001` §2.4) is a **performance guarantee, not a reuse prohibition**: the pad is replaced when it fails, and single use is not enforced because failure is detected — per-electrode impedance ≤ 5.0 kΩ at 1 kHz before every session, enable refused by the safety MCU otherwise (`NP-HW-CVNS-001` `REQ-CVNS-06`, CLAUDE.md §4.2), a condition measurement under CLAUDE.md §2.3. **Price and [GM%](GLOSSARY.md#gm) not set** (`OI-COST-10`; no COGS). **One premise in the `OI-ACC-02` record is corrected, not inherited:** its *"20–40 sessions for the pads"* is the **auricular** clip's figure; the cervical pad has no interval to count. **Successor: `OI-ACC-07`** | **CLOSED** — was Product |
| **OI-ACC-07** | **The cervical gel pad's trigger refuses the session but tells the user nothing.** Raised 2026-09-22 closing `OI-ACC-03`. **App half done 2026-09-22 (principal direction: the message must say which pad location has failed, ideally on a graphic).** iOS and Android parse a new optional characteristic, `CVNS_PAD_STATUS` (`4E455550-0013-…`, NOTIFY 4 B: failed-electrode mask, which check, and the **side of the neck** of each electrode's pad), and show an alert that names the side — *"a gel pad on the left side of your neck failed its contact check"* — above a neck diagram that lights that side (`CervicalPadAlertView.swift`, `SessionScreen.kt`; ten `CVNS_PAD_*` keys in all eleven locales). **The side comes from the hub, never from the electrode number:** the hub knows the session's montage (`electrode_config`: bilateral = one pad each side, unilateral = both on one side) and its own wiring. **There is no helmet graphic to light:** the pads sit on the neck module, not in a helmet socket, and neither app draws the helmet (sockets are a text list) — so the graphic is of the neck, drawn as the wearer sees themself in a mirror and labelled Left/Right in words. **Remaining (FW + EE):** (1) the hub publishes `CVNS_PAD_STATUS` — no [GATT](GLOSSARY.md#gatt) server exists in firmware yet (`OI-WA-03`), and `NP_CVNS_FAULT_IMPEDANCE` is defined in `np_cvns_types.h` and raised nowhere; (2) the bilateral electrode-to-side mapping the hub reports depends on the cable conductor assignment (`NP-HW-CVNS-001` `OI-CVNSHW-01`); (3) in a unilateral montage both pads share one side and nothing yet distinguishes them (no neck-module geometry, `OI-CVNSHW-06`), so a single failure there is named by side only — the message reads *"a gel pad on the left side"*, which stays true; (4) Autonomous — **resolved in the user doc (principal, 2026-09-22):** `NP-REG-CVNS-001` §7.4 tells a wearer who sees the red light without the app to connect the phone and start again from the app, which re-runs the contact check and names the side. **Found while writing it:** the app is not told about a fault that happened while it was disconnected. For a pad this is harmless, because the check re-runs. For a **cardiac cutoff** it is not: §7.3 says not to restart without medical consultation, the Autonomous wearer cannot tell the red blink was cardiac, and the app confirmation that re-enable already requires (`REQ-CVNS-09`) has no screen saying a cutoff occurred; ~~(5) the matching [IFU](GLOSSARY.md#ifu) line~~ — proposed text added as `NP-REG-CVNS-001` §7.4, 2026-09-22. | FW + EE (app half done) |
| **OI-ACC-10** | ~~The mastoid pad has no evidence gate, because HOPE was never one.~~ **CLOSED 2026-12-07 (the principal, with Product and Clinical): the pad is released as a wellness accessory that makes no outcome claim, once three internal gates pass (§5 rank 1): the bench (`OI-ACC-11`), limits and the risk file (`OI-HLIM-15`, `OI-ACC-12`), and a NeurOne tolerability and entrainment study (`OI-ACC-12`).** Raised 2026-11-23 from the HOPE Phase 3 read-out (#30): Spectris delivers 40 Hz light and sound only, so no HOPE result could bear on a 40 Hz somatosensory channel. HOPE missed its primary endpoint (iADMARS at month 12, n = 663 analysed; Cognito at CTAD, 2026-11-16, as reported by NeurologyLive, Medscape and Fierce Biotech). **The evidence review (2026-12-07) found no sham-controlled human trial of 40 Hz tactile stimulation with a clinical endpoint, registered or published.** The one randomised trial is Bae et al., *Front Aging Neurosci* 2025;17:1526088 (KCT0010055). It enrolled healthy older adults, not a dementia population, and used head-worn bone-conducted pads at the forehead and temples. It compared 40 Hz against an active 20 Hz arm, with no sham, and randomised 30 people, of whom 23 were analysed. Of a battery of outcomes, one differed between arms: attention, p = .015, unadjusted. Adverse events were mild: dizziness, headache and temple discomfort in 4 of 30. Six authors are employees of AriBio or Jangsoo, the companies that make the device. (Methods, Results and Discussion read verbatim; the conflict and funding statements only in summary.) Cortical entrainment by touch at 40 Hz rests on one preprint (bioRxiv 10.1101/2025.03.14.639935: n = 15, an [ERM](GLOSSARY.md#erm) motor on the hand; read only through search summaries). Nothing has been measured at the mastoid. The preclinical anchor, Suk et al., *Front Aging Neurosci* 2023;15:1129510 (Tsai lab, mouse; full text), used whole-body vibration from speakers under the cages, not a local pad, and recorded no [EEG](GLOSSARY.md#eeg). Two trials are candidates, neither verified at ClinicalTrials.gov (the host was unreachable from the session). NCT05196984 (MIT, Down syndrome) adds a tactile EEG condition in 10 participants, on an entrainment endpoint. AriBio has announced a 40 Hz vibrotactile trial with no registry number. Neither could serve as a named external gate. **Why the gate is internal:** an outcome result could never be claimed on a T1 general-wellness product (`docs/reference/regulatory-strategy.md`). What a wellness release needs is that the pad delivers what it says and is tolerated where it sits. The mastoid is the clinical site for provoking vestibular nystagmus with low-frequency vibration: one secondary source reports nystagmus in 16.7 % of 80 normal subjects at 30 Hz, and the review found no 40 Hz data. **Rejected:** a named external study (none exists to name); a NeurOne outcome [RCT](GLOSSARY.md#rct) (claimable on T2 only; HOPE is the scale reference, 673 people over 12 months); a wellness release without the study (it measures nothing at the site where the vestibular risk sits); no release. **The rank does not move** (§3.3). The anchor boss stays inactive until the gates pass (`NP-TOOL-SHELL-002` S2-F01). GitHub #31 now waits on these gates. Its retail price is a projection only (`OI-COST-10`) | **CLOSED** — was Principal + Product + Clinical |
| **OI-ACC-11** | **The pad's actuator: the specified parts cannot produce 40 Hz, and a voice-coil shortlist goes to the bench.** Raised 2026-12-07 by the `OI-ACC-10` evidence review; release gate (1). **Narrowed 2026-12-08 (the principal): the architecture and a bench shortlist are recorded, and the bench picks the part.** **Retired from the spec:** the 8–10 mm coin LRA (Jinlong JMC0834 class) and the DRV2605L. Coin LRAs resonate at about 150–240 Hz and respond only near resonance. The DRV2605L's open-loop period is `OL_LRA_PERIOD[6:0]` × 98.46 µs, at most 12.5 ms, so read as a full period its floor is about 80 Hz (no TI statement that the field is a half period was found). Its LRA output is a square wave, and continuous off-resonance drive is reported to overheat wideband actuators. **Architecture:** a 40 Hz sine derived from a crystal clock, which holds ± 0.5 Hz with orders of magnitude to spare, into a passive voice-coil actuator in the pad. The drive is a small class-D amplifier (the MAX98357A's DC blocker corner is 3.7 Hz, well below 40 Hz) or a wideband haptic driver with an open-loop sine (Renesas DA7280, stated 25 Hz–1 kHz). The DRV2625 is marginal: its 10-bit period field reaches 39.7 Hz, so 40 Hz sits at the edge of its range. Whether the amplifier sits in the hub (the pad is then a passive coil on two conductors) or in the pad is open, and it bears on the shared connector gap (`NP-HW-NASAL-001` `OI-NASAL-07`). **Why a voice coil:** a reaction-mass actuator's transmitted force falls roughly as (f/f0)² below resonance, so f0 must sit at or near 40 Hz. 1 g peak at 40 Hz is about 0.155 mm peak displacement. Moving a skin-loaded housing that far takes millimetre-scale internal stroke, which coin LRAs do not have. **Bench shortlist** (all figures from search snippets of datasheets and papers, none read in full; the proxy refused ti.com, digikey.com and the makers' sites): (1) **Actronika HapCoil-Plus HC171785P**, evaluated first: f0 45 Hz, rated 10–1000 Hz, 19.3 g pp on a 100 g load at maximum impulse voltage (no continuous figure found), about 20 mm diameter × 35 mm (one paper). (2) **Titan Haptics TacHammer Carlton C-151L337V5R2**: resonance range about 35–80 Hz, 5 g steady state (load not stated), 14 × 34 mm. (3) **Grewus HapForce 2**: "optimal at 50 Hz", 16.6 × 16.6 × 27 mm, no acceleration figure found. The Lofelt L5 (f0 65 Hz, ≥ 0.5 G at 35 Hz on a 30 g mass, 6.2 mm thick) is the benchmark only: it is probably out of production since Meta's acquisition, and its datasheet warns that a continuous sine at or below f0 overheats it. [Bone-conduction](GLOSSARY.md#bone-conduction) exciters and audio exciters resonate far above 40 Hz. **The bench measures, for each part, on a skin-loaded fixture rather than a free jig:** (a) frequency at the skin; (b) acceleration at the skin against drive, at 40 Hz; (c) 20 minutes continuous at 100 % duty, with the coil temperature; (d) the electrical power drawn; (e) **interference in the helmet's EEG at 40 Hz**, with the pad running on the head and the montage and A1/A2 ear reference in place. (e) matters because a magnet and coil carrying 40 Hz current sit on the head beside EEG electrodes wherever the pad goes (since 2026-12-08 off the mastoid, `OI-ACC-13`; the temple region of the wing is preferred, near T7/T8, and the A1/A2 ear reference is close when the VNS clip is worn, `NP-HW-EEGNET-001` `REQ-NET-19`), and any pickup lands at exactly the frequency `OI-ACC-12`'s entrainment study measures. **Found with it:** every shortlisted part stands 27–35 mm on its moving axis, against a receiver specified 5 mm proud of the wing (`NP-TOOL-SHELL-002` S2-F01). Their cross-sections (14–20 mm) fit the Ø 30 mm opening. A part mounted to vibrate into the skin therefore stands well clear of the wing, and one mounted sideways vibrates along the skin, not into it; the bench tries both. The original 80–120 mW draw is likely too low (the L5's rated drive into 8 Ω is about 245 mW, `UC-260`), and the port's "existing 500 mA capability" has no source (`UC-261`). `np_telem_vibrotactile_t.gain_reg` names the DRV2605L gain register and changes with the driver. The 0.6–1.2 G range and the ± 0.5 Hz tolerance remain underived (`UC-258`, `UC-068`), so the bench reports what each part can do, not whether it meets them. GitHub #31 task 1 | EE + ME |
| **OI-ACC-12** | **The pad's safety gate: the vestibular hazard, and a NeurOne tolerability and entrainment study at the pad's site.** Raised 2026-12-07 by the `OI-ACC-10` decision; release gates (2) and (3). (a) ~~Enter the hazard in `NP-RM-001`:~~ **Done 2026-12-11: entered (Rev 13) in the risk file of record, `NP-RISK-002` Rev 20 §4.5, as `RISK-VIBPAD-01`, unscored. The entry meets release gate (2), rated or not, and the skin at the pad's contact is entered beside it as `RISK-VIBPAD-02` (`NP-RISK-002` Rev 21 §4.6; the principal, 2026-12-11, both, Rev 14). The severity and probability stay Clinical + Safety's to set (`NP-RM-001` §8.2).** The hazard: low-frequency vibration at the mastoid is the clinical stimulus for vibration-induced nystagmus. *(2026-12-08, `OI-ACC-13`: the pad leaves the mastoid, the most effective vestibular site; the forehead is considerably less efficient where measured (Dumas et al., *Front Neurol* 2017;8:41), but skull vibration anywhere can reach the labyrinth, so the hazard entry stays, for the pad's actual site.)* and dizziness and headache were reported with head-worn 40 Hz vibration (Bae et al. 2025, 2 of 30). Limits for the pad are `OI-HLIM-15`. (b) A small IRB-approved study in healthy adults, using the helmet's own 8-channel EEG: 40 Hz steady-state power against a sham or off condition, and tolerability, meaning dizziness, nystagmus and skin, at the pad's acceleration range and session length. **Not set here:** n, pass criteria, sites and cost; Clinical writes them into the protocol before it is submitted, and no figure exists in the document set. The study supports a product-performance statement at most ("delivers 40 Hz at the skin"), never an outcome claim. **Its entrainment measure depends on `OI-ACC-11` (e):** the pad's own electrical or magnetic pickup at 40 Hz must be measured, and shown smaller than the effect sought, before any 40 Hz power in the EEG is read as cortical | Clinical + Safety |
| **OI-ACC-13** | ~~The mastoid is claimed twice: the pad and the audio cup's bone-conduction element.~~ **CLOSED 2026-12-08 (the principal): the audio cup's bone element keeps the mastoid, and the pad moves to a skin site off it.** Raised 2026-12-08 by `OI-ACC-11`'s actuator survey. `NP-HW-AUDIO-001` A11.2 puts a piezoelectric bone-conduction element at the mastoid in the cup body (`REQ-AUDIO-03`), and the pad's anchor boss sat at the mastoid contact point of the temporal wing (`NP-TOOL-SHELL-002` S2-F01). **Why the audio element keeps it.** Its mastoid placement is locked (`docs/reference/modality-stack.md` modality 7), and its output ceiling, `REQ-AUDIO-21`, is a force level on an [IEC 60318-6](GLOSSARY.md#iec-60318-6) artificial mastoid set against the [ISO 389-3](GLOSSARY.md#iso-389-3) reference thresholds, which are normative at the mastoid only; the forehead difference is an informative annex, and no standard covers the condyle or the temporal bone above the ear. Moving the element to the condyle would make the ceiling non-conservative, because studies find the condyle more sensitive than the mastoid: the same force is heard louder (Wang, Stenfelt et al., *Trends Hear* 2022;26, doi:10.1177/23312165221130185, full text; McBride, Letowski and Tran, *Ergonomics* 2008;51:702–718, abstract). **Why the pad can move.** A felt 40 Hz stimulus is carried by receptors in the skin, so contact is enough and bone coupling is not needed (Fleming and Luo, *Front Biol* 2013, PMID 24376457, full text; on hairy skin the rapidly adapting units are hair-follicle endings, not Meissner corpuscles). The mastoid is also the most effective site for vibration-induced nystagmus. The forehead is "considerably less efficient", and 40–150 Hz still provokes nystagmus in one-sided vestibular loss (Dumas, Curthoys et al., *Front Neurol* 2017;8:41, doi:10.3389/fneur.2017.00041, full text). The skin over the mastoid is cervical (great auricular and lesser occipital nerves, C2–C3); the forehead and temple are trigeminal (Kemp, Tubbs and Cohen-Gadol, *Surg Neurol Int* 2011, doi:10.4103/2152-7806.90699, full text). **Where the pad may go:** off the mastoid; off the mastoid tip and the neck muscles (sternocleidomastoid, suboccipital), whose vibration gives head-motion illusions and postural sway (Dumas 2017; Lackner and Levine 1979 and Pettorossi et al. 2015, secondary); not the crown, the least sensitive head site in head tactile mapping (Myles and Kalb, ARL-TR-4696, 2009, abstract only). **Preferred:** the temple region of the temporal wing; the occiput above the neck muscles is the alternative. Every candidate site lies near EEG electrodes, so `OI-ACC-11` (e) measures pickup wherever the pad goes. **Not read:** the ISO 389-3 tables (the forehead annex and the values below 250 Hz), the full Fredén Jansson 2017 paper, and any 40 Hz vestibular data in healthy subjects; whether 1 g at 40 Hz is audible through bone is open (its harmonics are the likelier audible part). **Rejected:** both parts side by side on the mastoid (20 minutes of 40 Hz on the most vestibularly active site, coupling into the cup's element and microphone); the pad keeping the mastoid (reopens modality 7 and `REQ-AUDIO-03`, and leaves `REQ-AUDIO-21` without a standard basis); never wearing them together (drops the pad's audio sync, and with the photic refusal leaves it no 40 Hz channel to pair with). **Successor:** the anchor boss's location, `NP-TOOL-SHELL-002` `OI-TSHELL2-09`, blocking first cut | **CLOSED** — was ME + Product |
>>>>>>> origin/main

---

## 9. What this document asks for

**A sign-off on §3, not on §5.** §5 is an output — re-derivable by anyone with §3 and the document
set, and correctable one row at a time. §3 is the decision: it fixes what "value delivered" means,
that the tests are lexicographic rather than weighted, that no cost figure enters, and that
dependencies are recorded rather than ranked.

Sign off §3 and §5 maintains itself. Sign off only §5 and the next accessory re-opens the list —
which is the state Issue #344 was raised to end.

**One placement remains flagged** for the principal as judgement rather than derivation, and it is
the place to look first: **rank 16=**, the EC lens, C4 versus C5.

Rev 1 flagged two. The other — **rank 2**, the S3 Rx system — was resolved on 2026-09-14 by the
decision recorded in `NP-HW-FITOVER-001` §1, and resolved *in favour of the class the criterion was
already holding*. That is the outcome worth noting when weighing §3: the flagged judgement was
carrying the right answer, and closing the question changed nothing in §5 except the grounds it
stands on.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 6 | 2026-11-24 | NeurOne Systems Engineering | **§5 rank 1: Gate cell now reads UNRESOLVED (OI-ACC-10). HOPE missed its primary endpoint and never tested a tactile channel. Rank unchanged (§3.3). §7: records that the read-out went as the section foresaw, and the boss is retained. §8: OI-ACC-10 raised (what evidence releases the pad).** |
| 7 | 2026-12-01 | NeurOne Systems Engineering | **"Mode F" is renamed Invisible Retinal Light Therapy (IRLT) in the text; the operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 8 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 9 | 2026-12-07 | NeurOne Systems Engineering | **§5 rank 1: the Gate cell is INTERNAL and decided. The pad is released as a wellness accessory with no outcome claim once the bench, its limits and risk entry, and a tolerability study pass; its copy names no gamma, GENUS, cognition, memory, attention or Alzheimer's disease. Rank unchanged (§3.3). §7: the boss stays inactive until the gates pass. §8: OI-ACC-10 closed with the evidence review (no sham-controlled human trial of 40 Hz tactile stimulation with a clinical endpoint; Bae 2025 is the one randomised trial); OI-ACC-11 (actuator cannot reach 40 Hz as specified) and OI-ACC-12 (vestibular hazard and tolerability study) raised.** |
| 10 | 2026-12-08 | NeurOne Systems Engineering | **§5 rank 1: the Gate cell says the specified LRA and driver cannot reach 40 Hz and a voice-coil shortlist goes to the bench. §8: OI-ACC-11 narrowed (architecture, shortlist, the five bench measurements including the pad's pickup in the helmet's EEG at 40 Hz; the actuators' 27–35 mm height against S2-F01; UC-260, UC-261). OI-ACC-12 depends on that EEG measurement. OI-ACC-13 raised (the mastoid is claimed by the pad and the audio cup's bone element).** |
| 11 | 2026-12-08 | NeurOne Systems Engineering | **§5 rank 1: renamed the 40 Hz vibrotactile pad; the class cell's "mastoid placement couples to bone" withdrawn in place; the Gate cell's study runs at the pad's site. §7: the boss is free only in the right place and moves under OI-TSHELL2-09. §8: OI-ACC-13 closed with its sources (ISO 389-3 basis of REQ-AUDIO-21; skin receptors; the mastoid as the strongest vestibular site); OI-ACC-11 (e) and OI-ACC-12 follow the pad off the mastoid.** |
| 12 | 2026-12-08 | NeurOne Systems Engineering | **§5 rank 1 and §7: the anchor boss moves to the temple region and its window is the wing's first cut, not the shell's (OI-TSHELL2-09, narrowed); the retrofit cost §7 relies on has no derivation (UC-265). The ranking and its argument are unchanged.** |
| 13 | 2026-12-11 | NeurOne Systems Engineering | **§5 rank 1 gate (2) and §8 `OI-ACC-12` (a): the vestibular hazard is entered, unscored, as `RISK-VIBPAD-01` in `NP-RISK-002` §4.5, the risk file of record that `NP-RM-001` §8.1 names; its rating is what remains of (a).** |
| 14 | 2026-12-12 | NeurOne Systems Engineering | **§5 rank 1 gate (2) and §8 `OI-ACC-12` (a): an entry in the risk file meets the gate, rated or not, and (a) is done; the skin at the pad's contact is entered as `RISK-VIBPAD-02` (the principal, 2026-12-11).** |
| 15 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 16 | 2026-12-20 | NeurOne Systems Engineering | **§5 rank 1 gate (3) and §8 `OI-ACC-12` (b): the study protocol is drafted as `NP-CLIN-VIBPAD-001` Rev 1, DRAFT, every figure a proposal (UC-408 to UC-416); Clinical still owes n, the pass criteria, the sites, the cost and the rest of its §16; of its §12.2, the principal answered Q-P1 and Q-P2 on 2026-12-20 and §5 rank 1 gate (3) says what it decides: tolerability and delivery at the skin, never the EEG, which is reported only; and the pad is released only within the envelope the study tested. The study waits for `OI-HLIM-15`; the pad's instructions name diagnosed vestibular disorders and require seated use (`NP-IFU-001` IFU-51), and the undiagnosed residual is stated in the rating of `RISK-VIBPAD-01` (Q-P3).** |

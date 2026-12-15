# Question for Clinical, Regulatory and Firmware: OI-CVNS-16, which side of the neck may a cervical VNS block stimulate, and how does a protocol choose it?

**Status:** DRAFT, not sent. Drafted 2026-12-10 from `OI-CVNS-16`. It proposes no answer to Q1, which is Clinical's and
Regulatory's, and recommends Q2 A and Q3 A on the engineering side (§5). **Nothing in this request changes any
behaviour.** Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one; the session that wrote this did not open
one unasked. Related: [#847](https://github.com/stevehickman/NeuroPulse/issues/847), the open [vagus nerve](../GLOSSARY.md#cn-x) rulings
(the auricular side, the cervical cardiac cutoff and its detection).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering, with Software for the compiler (`OI-CVNS-16` in `NP-FW-CVNS-001` §14 and
`docs/status/pending-decisions.md`; `UC-269`).

**To:**
- Clinical (lead) on Q1: which sides a block may stimulate, and whether the right side alone may run at all;
- Regulatory on Q1, with Clinical, and on Q3: what the [510(k)](../GLOSSARY.md#510k) argument can carry, since the predicate is unilateral and
  bilateral is argued as a difference;
- Firmware, with Hardware for the drive, on Q2 and on what follows Q1: the grammar field, what an absent one means, and
  what refuses a side Q1 forbids.

**Response needed:** an option for each of Q1 to Q3 (§4), a short rationale (`CLAUDE.md` §18), anything that would
reopen it, and a name, role and date for each answer.

## 1. The question

A [cervical VNS](../GLOSSARY.md#tcvns) block has no field that chooses the side of the neck. The compiler writes the descriptor's side byte as
the right side alone (`common/npps-core/src/compiler.rs:1522-1523`), which is what the byte always meant when nothing
wrote it, and the hub maps that to unilateral right (`firmware/hub_control/modules/np_mod_cvns.c:256-261`). Nothing
chose it (`UC-269`). Three things are undecided:
1. which sides a block may run on, and whether the right side alone may run at all;
2. whether `.npps` gains a `side` field, and what an absent one means;
3. what the compiler writes until (1) is answered.

Plain form: **every cervical stimulation would today go to the right side of the neck, because a zero was never
written. Is that allowed, and who should choose the side?**

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

Every code statement below was read from the code, not run.

### 2.1 From protocol to electrode

- **The language.** `.npps` `cervical_vns` has two fields, `intensity` (≤ 2 mA) and `frequency` (1–25 Hz). "No field
  chooses the side" (`NP-NPPS-REF-001` §4.14, Rev 75).
- **The compiler** writes `CVNS_SIDE_RIGHT` (0) into byte 0 of the cervical descriptor (`compiler.rs:117`, `:1523`).
- **The field's encoding** is right 0, left 1, bilateral 2 (`NP_CVNS_SIDE_*`, `firmware/hub_control/include/np_hub_config.h:280-282`).
  The same number means other things on other fields: side 0 is bilateral on the intranasal probe and left on the
  auricular clip (`np_hub_config.h:205`; `NP-CONV-001` §6.1).
- **The hub** refuses a side outside the three (`np_cmd_limits_check`, `np_mod_cvns.c:249`) and maps each to the
  cervical library's `electrode_config`: bilateral, left or right (`np_mod_cvns.c:256-261`;
  `firmware/cervical_vns/include/np_cvns_types.h:80-82`).

So the hub already carries all three choices. Only the language and the compiler fix the right.

### 2.2 What the documents allow

- **`REQ-CVNS-02`:** "Two electrodes, bilateral or unilateral operation"; "Bilateral is a difference from the predicate
  and is argued as one" (`docs/np_hw_cvns_001.md:107`).
- **`NP-FW-CVNS-001` §2.1 placement:** "Bilateral or unilateral gel electrodes; left or right lateral neck"
  (`docs/np_fw_cvns_001.md:159`).
- **FAI-CV01** applies both electrodes, over the left and right carotid sheath (`docs/np_fw_cvns_001.md:721`).
- **`NP-REG-CVNS-001`** (Rev 6, baselined):
  - the predicate is gammaCore (K163334, K173323), which is unilateral; NeurOne offers both (`docs/np_reg_cvns_001.md:119`);
  - Q-Sub Q2 asks [FDA](../GLOSSARY.md#fda) whether the bilateral option needs its own clinical study (`:159-163`);
  - NeurOne's stated position cites clinical literature for bilateral stimulation at ≤ 2 mA, while its own evidence table
    lists that literature review as "Draft in progress" (`:195`);
  - it does not say which side the predicate's labelling names, or which side NeurOne's unilateral mode would use.
- **The shipped protocol** `protocols/predefined/clinical-26-tcvns-migraine.npps` (the gammaCore indication) has no side,
  so it runs on the right alone.

### 2.3 What the repository records about sides (none of it is a cervical ruling)

- **Implanted cervical VNS** is recorded as left-sided in every indication row that names a side
  (`docs/neuromod_neuro_protocols.md:121`, `:134-136`, `:146`, `:165-166`). No reason is given. The transcutaneous
  cervical rows name no side (`:122`, `:137`).
- **The auricular request** `oi-npps-vns-01-right-and-bilateral-side.md` records two cardiac remarks from its reading:
  - a stroke study stimulated the left ear only, for a stated cardiac reason (`:26`);
  - a 2022 [taVNS](../GLOSSARY.md#tavns) meta-analysis notes that right-sided stimulation more often caused bradycardia in animal studies, and
    that cervical bilateral stimulation shows cardiovascular side effects (`:73-74`).

  Those sources were read for the ear. Nobody has checked them for the neck.
- **The cardiac interlock acts on every side.** `REQ-CVNS-09` (`docs/np_hw_cvns_001.md:114`; `CLAUDE.md` §4.2): a heart
  rate change of more than 15 BPM within 5 s, ending at 40 BPM or above, is detected within 18 s of onset, and the
  enable line goes low within 100 ms of detection. Whether that is clinically adequate is asked separately (`OI-RISK2-09`,
  `oi-risk2-09-cvns-detection-adequacy.md`).
- **Why implanted [VNS](../GLOSSARY.md#vns) is left-sided is not recorded here.** It is put to Clinical as Q1 (c), not stated as a finding.

### 2.4 The drive and the enable line

- **One enable line.** The [safety MCU](../GLOSSARY.md#safety-mcu) has a single cervical enable (`NP_EN_CVNS`). Whether one is enough is `OI-CVNS-09`
  (`NP-FW-CVNS-001` §14.2).
- **The drive topology is undecided:** one current source with a side selector, or two independent sources
  (`OI-CVNSHW-02`, `docs/np_hw_cvns_001.md:162-170`, `:328`). That document names the safety consequence of the first:
  "one source means a side-select fault mis-routes current with the enable still legitimately asserted" (`:169-170`).
- **So forbidding a side has a hardware cost.** If Q1 forbids a side, the side selector becomes a part whose failure
  delivers a forbidden stimulus with the enable correctly on. `OI-CVNSHW-02` and `OI-CVNS-09` would then have to say
  what refuses it below the hub. That is a hazard-analysis question; it is not answered here.

### 2.5 How much is live

- **No cervical stimulation runs on any unit today.** Every unit is [T1](../GLOSSARY.md#t1) until `OI-UPG-08`: the tier key is an all-zero
  placeholder that fails closed, the safety MCU withholds the [T2](../GLOSSARY.md#t2) enable lines, and the hub refuses a T2 protocol at load
  (`OI-UPG-01` in `docs/status/pending-decisions.md`; `CLAUDE.md` §1, §4.2).
- **No unit has shipped.**

So the right-only default is latent. It decides what the first T2 unit would do, and every option can still be taken.

## 3. Who or what is affected

| Case | Today | After a ruling |
|------|-------|----------------|
| The shipped migraine protocol | Right alone | Its side is whatever Q2 makes of an absent field, unless it is re-authored |
| A clinician wants both electrodes, as FAI-CV01 applies them | Cannot be authored | As Q1 allows |
| A unilateral left protocol, as implanted VNS is | Cannot be authored | As Q1 allows |
| The 510(k) argument (`NP-REG-CVNS-001` Q2) | Argues a bilateral option the language cannot express | Matches the language once Q1 and Q2 are answered |
| The drive (`OI-CVNSHW-02`) | Side selection unspecified | Must drive the sides Q1 allows and refuse any other |

## 4. Questions

**Q1. Which sides may a cervical block stimulate, and may the right side alone run at all?** Clinical leads, with
Regulatory.

Options:
- **A. Left, right and bilateral, each authorable.**
  - *Cost:* three paths to verify. Bilateral stays a difference from the predicate, argued in `NP-REG-CVNS-001` Q2.
- **B. Left and bilateral; the right side alone is refused.**
  - *Cost:* a refusal in the compiler and the hub, and the side-selector question of §2.4.
- **C. The left side alone.**
  - *Cost:* as B, with bilateral refused too. `NP-REG-CVNS-001`'s bilateral argument falls away.
- **D. Both sides together only, as FAI-CV01 applies the electrodes.**
  - *Cost:* as B, with both unilateral sides refused. The configuration is the one that differs from the unilateral
    predicate.
- **E. The right side alone, as built, recorded as a decision.**
  - *Cost:* nothing to build. It needs a reason, which no document gives (`UC-269`).

Asked of Clinical:
- (a) Is there a clinical reason to prefer or to forbid a side for transcutaneous cervical stimulation at ≤ 2 mA?
- (b) Do the auricular sources' cardiac remarks (§2.3) bear on the neck?
- (c) Implanted VNS is commonly described as left-sided because the right vagus carries more of the heart's supply.
  Does that account hold, and does it reach transcutaneous stimulation?

Asked of Regulatory:
- (d) Which side or sides does the predicate's labelling name, and which options keep the 510(k) argument as it stands
  (`NP-REG-CVNS-001` §3.2 and Q2)?

**Q2. Does `.npps` gain a `side` field, and what does an absent one mean?** Firmware and Software, once Q1 is answered.

- **A. A `side` field with the values Q1 allows; an absent field is refused, with no default.**
  - *Precedent:* a visual block with no mode is refused, not given one (`REQ-NPPS-35` (b)).
  - *Cost:* the shipped migraine protocol is re-authored with its side, or shown red until it is. One more field in every
    runtime (`common/npps/fields.json`, `NP-NPPS-REF-001` §4.14), and the refusal's message gets a locale key in all
    eleven locales (`CLAUDE.md` §17).
- **B. A `side` field whose row names a default,** the side Q1 prefers ("a field the block leaves out takes the default
  its row names", `NP-NPPS-REF-001` §4, Rev 76).
  - *Precedent:* the auricular `vns_hrv` `side`, which is left when absent.
  - *Cost:* an absent side keeps working. The default needs a clinical reason (`CLAUDE.md` §18), or it is a default
    with a register row.
- **C. No field; the compiler writes the one side Q1 allows.** Open only if Q1 allows one side.
  - *Cost:* none beyond the constant.

**Q3. Until Q1 is answered, does the compiler keep writing the right side alone?** Regulatory and Clinical; Firmware
carries it out.

- **A. Yes, as built,** recorded by `UC-269`, on condition that no T2 unit ships before Q1 is answered.
  - *Cost:* nothing now, since nothing runs (§2.5). The condition has to be carried by the T2 release gate.
- **B. No: the compiler refuses every cervical block until Q1 is answered.**
  - *Cost:* the migraine protocol shows red. No unit could run it today anyway.
- **C. Write bilateral meanwhile,** as FAI-CV01 applies the electrodes.
  - *Cost:* a change of behaviour with no ruling behind it. Not recommended.

## 5. Recommendation (engineering only)

- **Q1 is Clinical's and Regulatory's.** The engineering facts are in §2.1 and §2.4: the hub carries all three choices,
  adding a side costs one field, and forbidding a side makes the side selector a safety-relevant part.
- **Q2 A.** The side is a clinical choice that nothing has made, and the language already refuses a missing visual mode
  rather than guess one. B is right only if Clinical names a side with a reason.
- **Q3 A,** with its condition. It changes nothing, nothing runs today, and B would only turn a latent default into a
  visible refusal.

## 6. What follows a ruling (not started)

1. **Records:** the sides go into `NP-REG-CVNS-001` and `NP-FW-CVNS-001` (both controlled documents, so a revision
   fragment), with `REQ-CVNS-02` amended or a new row saying what fails without it and where it traces
   (`CLAUDE.md` §18). `OI-CVNS-16` closes when this is recorded and the compiler writes what was decided.
2. **The language (Q2 A or B):** `NP-NPPS-REF-001` §4.14 and `common/npps/fields.json` gain `side`; the compiler writes
   it; the refusal's message gets its locale keys (`CLAUDE.md` §17); tests carry `@verifies` (`CLAUDE.md` §21).
3. **The hub** refuses a side Q1 forbids, in its command limits, and `OI-CVNSHW-02` and `OI-CVNS-09` decide what refuses
   it below the hub.
4. **The shipped protocol** `clinical-26-tcvns-migraine.npps` is re-authored with its side, or shown red.
5. **The register:** `UC-269` moves to "Justified or retired" with a link to the ruling (`CLAUDE.md` §19).
6. **The decision log** entry goes through the PR's fragment (`## LOG`).

## 7. What I need back

- An option for Q1, with answers to (a) to (d) as far as they go, and an option for Q2 and Q3.
- A sentence of rationale for each, for the requirement row.
- Anything that would reopen it. For example: the literature review `NP-REG-CVNS-001` lists as in progress finding a
  side effect on one side, or FDA's answer to Q-Sub Q2.
- Your name, role and the date.

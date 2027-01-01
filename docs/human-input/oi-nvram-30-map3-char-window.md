# OI-NVRAM-30 / OI-NVRAM-28: which opt-in and which window admit the per-channel totals

**Status:** ANSWERED 2026-12-01 by the principal (§5): one characterisation opt-in, for everything. Option A, widened; B not taken.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one. The session that wrote this did not open one unasked.

**Sender:** the session that built the helmet's content gate and the schema exemption for `OI-NVRAM-28` (1), (3) and `OI-NVRAM-30` (a Claude agent), drafted 2026-11-29.

**Addressee:** the Principal, with the Privacy Lead.

**Owning open items:** `OI-NVRAM-30`, `OI-NVRAM-28` (`docs/status/pending-decisions.md`; `NP-FW-NVRAM-001` §13, D-39, D-42).
**Not a controlled document and not a design input** (`docs/human-input/README.md`). It has no serial, is not in `NP-DHF-001`, and writes no requirement (`CLAUDE.md` §18).

**How to read it.** **[E]** marks what is established, with the file that shows it. **[P]** marks what is proposed here, or built as an interim default until you rule.

---

## 1. What I need from you

| # | Question | Interim behaviour, built | Recommendation |
|---|----------|--------------------------|----------------|
| Q1 | **Which opt-in, and which window, admit the extended content?** You ruled that the per-channel on-time and session totals, `throttle_count`, the temperature bands and `NP-MOD-ID-001` §7.2's per-socket fields flow only from helmets opted in to characterisation, within its window (D-39). The repository has two characterisation programmes and one enrolment. **A:** one programme. The accelerometer programme's enrolment and window (`NP-FW-EMMC-002` §H: one opt-in, one programme id, a budget of 512 accelerometer records) also admit the extended content, and its enrolment screen is rewritten to name both kinds of data. **B:** two programmes. `NP-MOD-ID-001` §7 gets its own opt-in (its Appendix A.3 screen, "Maintenance study"), its own programme id, its own window and its own build gate, and the extended content flows only under that one. | Nothing flows under either reading. The helmet's decision takes the window as an argument, and nothing calls it, because the hub builds no fleet record (`NP-FW-HUB-001` §2.5). The schema's exemption (`CHAN-01`) reads the only characterisation build gate the firmware has, the accelerometer programme's, and the table it would admit is not in the production schema. | **B.** An owner who agreed to share drop histograms has not agreed to share how long each emitter was driven. `NP-FW-EMMC-002` §H.3.3 asks for an opt-in that is separate, affirmative and granular, and `NP-MOD-ID-001` §7.5 argues that folding a duty map into another grant is bundled consent. Choose **A** if you want one screen that names both, and say so. |

What to send back: A or B, a short reason (`CLAUDE.md` §18), anything that would reopen it, and your name, role and date.

## 2. Why the documents do not already answer it

- **[E]** The app has one characterisation enrolment, and it is the accelerometer programme's: `CharacterisationEnrolmentGate` describes itself as the consent gate for `NP-FW-EMMC-002` §H, and `PersistedKeys.CURRENT_PROGRAMME_ID` is 1.
- **[E]** The `OI-NVRAM-26` row reads the `NP-MOD-ID-001` §7 window as that one: it closes when "its record budget is spent or the programme ends, `NP-FW-EMMC-002` §H.3.4". The brief for the prompts (`oi-nvram-26-28-general-consent-prompts.md` §3) does the same.
- **[E]** `NP-MOD-ID-001` §7.3 defines a different window: the earlier of N devices × M sessions or 24 months from first fleet upload, enforced by a build-time constant. `firmware/shdr/include/np_accel_shdr.h` explains why a calendar bound cannot be enforced on a helmet with no clock, and denominates the accelerometer window in its own records.
- **[E]** The two enrolment screens describe different data. `NP-MOD-ID-001` Appendix A.3 names emitter seconds, time above the warm threshold, heat-limiter engagements and peak temperature, per module per session. The accelerometer programme's copy is about drops (`OI-EMMC2-12`).
- **[E]** No document says the two programmes share an enrolment. Picking either reading in code would be deciding this.

## 3. What each answer changes

- **A:** the helmet's caller passes `np_accel_char_window_open()` on the helmet's enrolment record. `CHAN-01` stays as built. The enrolment copy (`OI-EMMC2-12`, `NP-MOD-ID-001` Appendix A) becomes one screen naming both kinds of data. Once the 512-record budget is spent, both kinds stop together.
- **B:** a second build gate and enrolment record on the helmet, its own window in a unit the helmet can count, a second opt-in in the app with its own `REQ-SHDR-09`-style rules, and `CHAN-01` reading that gate's constants. `OI-NVRAM-26`'s prompt 1 then has two windows to follow.

## 4. What is built meanwhile, and does not depend on the answer

- **[E]** The helmet's decision (`firmware/hub_control/src/np_shdr_content.c`, `NP-FW-HUB-001` §6.11.1, `REQ-FWHUB-98`) refuses every extended field outside the window, and every field above the owner's agreed content level. The window is an argument, so neither reading is built into it.
- **[E]** The schema's exemption (`ci/test_shdr_schema.py` `CHAN-01`, `REQ-SHDR-13`) admits the on-time column of one table only, only while that table carries the window's markers and the build gate is open. Its self-test shows that a closed window, a weak marker, the column in any other table, a renamed column and every dose pattern still fail.

## 5. Answer (the principal, 2026-12-01)

> oi-nvram-30-map3-char-window.md: There should be aingle [SHDR](../GLOSSARY.md#shdr) optin and it should be for everything (accelerometer and all the other fields). Anything else will be too complex for [warranty owners](../GLOSSARY.md#warranty-owner) (who likely aren't technically oriented).

**Q1. Option A, widened to everything. Option B is not taken.** The reason is [the principal](../GLOSSARY.md#the-principal)'s: anything more than one
opt-in is too complex for warranty owners, who are likely not technical (`CLAUDE.md` §18).

**How it is read** (a reading of the answer above, recorded as one). "A single SHDR opt-in" is read as a single
*characterisation* opt-in, because that is what Q1 asked. One enrolment, one window and one consent screen for the
warranty owner cover all the extended SHDR content:

- the accelerometer programme (`NP-FW-EMMC-002` §H);
- the Map 3 per-channel on-time and session totals (`NP-FW-HUB-001` `REQ-FWHUB-93` (j); `CHAN-01`, `REQ-SHDR-13`);
- the 5 °F temperature band totals (`NP-FW-NVRAM-001` §8.5.1, `NP-FW-HUB-001` `REQ-FWHUB-100`);
- `throttle_count`;
- `NP-MOD-ID-001` §7.2's per-socket fields.

**What does not change.** General SHDR consent, the warranty owner's per helmet (`REQ-SHDR-08`), stays a separate
consent. It has no time limit, and it covers the baseline until the `NP-MOD-ID-001` §7.4 review gate rules (D-39).
Characterisation enrolment is still refused for a helmet whose general consent is not open (`REQ-SHDR-09` (a)). The two
prompts stay: at the window's end, and at the app update that carries the gate's result (`REQ-SHDR-12`). Nothing in the
answer merges the two consents, and nothing in the documents needs them merged for the reading to hold.

**The one window.** The window is the accelerometer programme's (`NP-FW-EMMC-002` §H.3.2, §H.3.4), and every extended
field's collection opens and closes with it:

- **Programme bound:** the build gate `NP_ACCEL_CHAR_WINDOW_ENABLED` (1 in this build) and the programme generation
  `NP_ACCEL_CHAR_PROGRAMME_ID` (1). Setting the gate to 0 closes the window for every helmet.
- **Helmet bound:** `NP_ACCEL_CHAR_RECORD_BUDGET`, 512 extended records per helmet. The budget is spent one record per
  session gap, and only by the accelerometer record, so the window is about 512 sessions long whatever else flows in it.
- **Open:** `np_accel_char_window_open()`, true only for an intact enrolment record, enrolled, in the current
  programme, with a consent epoch of 1 or more and the budget not spent.
- **Ended:** `np_accel_char_window_ended()` (#1142), the end the hub reports to the app over `CHAR_WINDOW`
  (`NP-FW-HUB-001` `REQ-FWHUB-99`), which makes prompt (1) due.

`NP-MOD-ID-001` §7.3's own window (N devices × M sessions, or 24 months) is replaced by this one; `NP-FW-EMMC-002` §H.3.1
had already shown its calendar bound cannot be enforced on a helmet with no clock.

**What it changes, recorded in:**

- `NP-MOD-ID-001` §7.3, §7.5 (the argument for a separate, granular opt-in of its own, and the bundled-consent concern,
  superseded in part: the opt-in stays separate from general consent and from [warranty registration](../GLOSSARY.md#warranty-registration), and is no longer
  separate from the accelerometer programme's), Appendix A.3 and `OI-MODID-01`, `OI-MODID-05`;
- `NP-FW-EMMC-002` §H.3.2, §H.3.3 and `OI-EMMC2-12` (the one consent screen must name everything the opt-in covers, in
  plain words; the copy is not written);
- `NP-FW-NVRAM-001` D-43, with notes at D-39 and D-42, and `OI-NVRAM-28`, `OI-NVRAM-30`;
- `NP-FW-HUB-001` §6.11.1 and `REQ-FWHUB-98` (the content gate's "inside the characterisation window" is this window);
- `docs/reference/data-architecture-detail.md` `REQ-SHDR-13`; `ci/test_shdr_schema.py` `CHAN-01` (reading
  `NP_ACCEL_CHAR_*` is now the intended reading, not an interim one).

**Would reopen it:** the principal named nothing. Likely candidates, for the principal to confirm or strike: evidence that warranty owners can and want to choose between the two kinds of data; a §7.4 review
gate that needs more records per helmet for the module data than the accelerometer budget gives (UC-242); or a ruling
that the two consents themselves should merge, which this answer is not read as making.

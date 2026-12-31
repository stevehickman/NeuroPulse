# Questions for the principal: OI-PRIV-126, which predicted faults the app shows first

**Status:** ANSWERED 2026-12-31 by [the principal](../GLOSSARY.md#the-principal), in chat: Q1 **A**, Q2 **A**, Q3 **A**, each as recommended (§5). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-126` in `docs/status/pending-decisions.md`).

**To:** the principal.

**Response needed:** an option for each of Q1 to Q3, a short rationale, anything that would reopen it, and the date. The
answers are recorded in `NP-SW-001` §6.3.11, and the rows go into the catalogue.

Every factual claim below is marked **(checked: source)**, read on 2026-12-31, or **(assumed)**.

## 1. Where this stands

You ruled that the fleet returns a helmet's predicted faults with its upload's answer, and on 2026-12-29 that a predicted
fault is never safety-critical and is a reminder of one of two classes: performance (put off at most 3 times) or comfort
(at most 5) (checked: `NP-SW-001` §6.3.11). The path is built: the fleet's answer, the helmet's store, the reminder, the
owner's list and their words.

What decides whether anything appears is the **catalogue**: one row for each fault the app has words for, with its class
and the value measured on the helmet that the reminder shows beside it. A fault with no row is not shown. **The catalogue
is empty today, and an empty catalogue shows nothing.** Two things kept it empty:

- **Each row's class is a product choice.** It sets how often a person may put the reminder off.
- **No row can meet its own rule yet.** A reminder must show a value the helmet measured (`CLAUDE.md` §5.2). The hub sends
  the app none of the values below (checked: the table in `firmware/hub_control/src/np_gatt_server.c`), and most have no
  source in the hub either (checked: `NP-FW-HUB-001` §6.12, "no latest-state source in the hub yet").

Nothing waits on these answers but the first visible prediction. No model exists to predict a fault, and the fleet accepts
no uploads yet (`OI-PRIV-122`).

## 2. The faults the fleet's data could support

Each comes from a field the fleet's tables already have (checked: `ci/shdr/shdr_fleet_schema.sql`). The faults and the
classes are proposals.

| # | Part and fault | Measured value the reminder would show | Does the value say how much the helmet was used? | Proposed class |
|---|---|---|---|---|
| 1 | [Supercapacitor](../GLOSSARY.md#supercapacitor), capacitance low | Its capacitance, in farads | No | Performance |
| 2 | [PBM](../GLOSSARY.md#pbm) module, light output falling | Its light output against new, in percent | Only loosely: light falls with time lit | Performance |
| 3 | Socket, contact wearing | Its contact resistance, in milliohms | Only loosely | Performance |
| 4 | [EEG](../GLOSSARY.md#eeg) electrode, due for replacement | Its impedance | No. **But an impedance is a reading taken on a person** (assumed to be user health data; the fleet table keeps only a flag) | Performance |
| 5 | Shielding, attenuation falling | Its attenuation, in decibels | No | Comfort |
| 6 | Storage, wearing out | How much of its write life is spent | **Yes.** It is a use figure in other words | Performance |

## 3. The questions

### Q1. When does the catalogue get its rows?

- **A (recommended). Row by row, as the hub starts sending the app the value the row needs.** Rows 1, 2, 3 and 5 are the
  candidates. The words are translated once, when they will be seen.
- **B. All approved rows now, marked as waiting for their value.** The words and their translation could be reviewed
  earlier. Nothing would show until the value arrives, and the gate would need a list of excused rows, which can go stale.

*Why A:* either way a person sees nothing until the hub sends the value, so B brings only the review forward.

### Q2. What class does each of rows 1, 2, 3 and 5 take?

- **A (recommended). As the table proposes:** performance for 1, 2 and 3, which change what a session delivers; comfort for
  5, because shielding supports EEG signal quality and claims no treatment effect (checked: `CLAUDE.md` §4.3).
- **B. Performance for all four.** One rule, and a shielding reminder can be put off three times, not five.
- **C. Another split:** name it.

### Q3. What about rows 4 and 6, whose value is a problem in itself?

Nothing shown may say how much or when the helmet was used (your ruling on `OI-PRIV-82` Q8 A; `SWR-PF-04` (d)), and a
reminder at session start is seen by whoever starts the session, who may be one of several people.

- **A (recommended). Leave both out.** An electrode due for replacement is found by the impedance check before a session,
  which is about the person wearing the helmet and is shown to them. Storage wear is left to the hub's own storage fault.
- **B. Include them, showing a word in place of the figure** ("worn", "nearly worn"). The [reminder engine](../GLOSSARY.md#reminder-engine)'s rule then needs
  an exception: a reminder that carries no measured data.
- **C. Include them for the [warranty owner](../GLOSSARY.md#warranty-owner)'s page only**, which is a list and shows no measured value when there is none.

## 4. What would reopen this

A prediction model that predicts a fault not in the table; a hub value that turns out to say more about the person or their
use than §2 assumes; or the cryptography reviewer's answer on a signature (`OI-EMMC2-02`), if it changes who writes the list.

## 5. The answers (2026-12-31)

"Accept A on all three" (the principal, in chat). No rationale was given beyond accepting the recommendations.

- **Q1 A.** A row is added when the hub starts sending the app the value it needs, and not before. Rows 1, 2, 3 and 5 are
  the candidates.
- **Q2 A.** Performance for rows 1, 2 and 3 (put off at most 3 times); comfort for row 5 (at most 5).
- **Q3 A.** The electrode (row 4) and the storage (row 6) are left out.

Recorded in `NP-SW-001` §6.3.11. The catalogue stays empty until the first value arrives. §4 still says what would reopen
an answer.

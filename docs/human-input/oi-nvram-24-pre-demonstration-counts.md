# OI-NVRAM-24 (f): where are working-environment counts kept before the worn and not-worn demonstration passes?

**Status:** DRAFT, not sent. Not a controlled document; see `docs/human-input/README.md`.

**GitHub issue:** [#1086](https://github.com/stevehickman/NeuroPulse/issues/1086) (the working-environment sensor this record is fed by; no issue of its own yet).

**Sender:** the session that worked `OI-NVRAM-24` (d) to (f) (a Claude agent), drafted 2026-11-29.

**Addressee:** Firmware, with the Privacy Lead. Option B, if chosen, goes on to the principal (§4).

**Owning open item:** `OI-NVRAM-24` (f) (`docs/status/pending-decisions.md`; `NP-FW-NVRAM-001` §8.5.1, §13). Requirement `REQ-FWHUB-100` (f) (`NP-FW-HUB-001`).
**Not a controlled document and not a design input** (`docs/human-input/README.md`): no serial, not in `NP-DHF-001`, and it writes no requirement (`CLAUDE.md` §18).

**How to read it.** **[E]** is established, with the file that shows it. **[P]** is proposed here.

---

## 1. What I need from you

| # | Question | Recommendation |
|---|----------|----------------|
| Q1 | Where may the band totals counted before the demonstration passes be kept? **A:** nowhere: count in RAM only (as built) or not at all, and keep only what is counted once it has passed. **B:** in the [UHDR](../GLOSSARY.md#uhdr) partition, moved to Config once it passes. **C:** a new store, under a key [NeurOne](../GLOSSARY.md#neurone) cannot re-derive, tied to no person. | **A**, if the demonstration will pass before helmets ship |
| Q2 | Will any helmet reach a customer before the demonstration passes? | Needed to choose between A and B. If yes, B (or C) is the only way not to lose those helmets' first data, and B goes to [the principal](../GLOSSARY.md#the-principal) |

What to send back: the option, a short reason (`CLAUDE.md` §18 wants one), what would reopen it, and your name, role
and date.

## 2. Why this is asked

The principal ruled on 2026-11-29 that the working-environment record may start counting before the worn and not-worn
demonstration at the sensor's placement, and that nothing is uploaded until it passes
(`docs/human-input/oi-nvram-24-environment-sensing-cost.md` §7, condition 2). Until it passes, a reading is User Health
Data Record (UHDR) content, because the hub sits at the occipital arch and warm, moist air from the neck could reach its
inlet (`CLAUDE.md` §5.1 rule 1). **[E]**

The record's home is the Config partition (`NP-FW-NVRAM-001` §8.5.1). Config is encrypted under a key NeurOne can
re-derive, so **nothing of UHDR class may be written to it**: the write itself discloses the data to NeurOne, with no
upload in the path (`NP-FW-NVRAM-001` §3.2, D-3). **[E]** So the ruling lets counting start, and the place the counts
would go cannot hold them. The documents do not say where else they may go.

## 3. What is built today [E]

`firmware/hub_control/src/np_work_env.c` (`REQ-FWHUB-100`) counts every powered second into its band. Its release gate,
`NP_WENV_DEMONSTRATION_PASSED` in `np_work_env.h`, is a compile-time constant, set to 0. While it is 0:

- the seconds are counted in RAM only and are lost at power-off;
- nothing is read from Config and nothing is written to it, at the hourly mark or after a session end;
- `np_wenv_snapshot()` reports nothing, so no download or upload can carry a count.

It is not a runtime setting, so no command, stored value or fault can open it. `np_work_env_tests` fails if it is not
0. This is option A, held until this question is answered. It is fail-closed: whatever the answer, nothing of UHDR class
has reached Config.

## 4. Options and their costs

### A. Keep nothing before the demonstration [P, recommended on Q2 "no"]

- **Cost:** counts made before it passes are lost. The demonstration is a bench comparison at the placement, worn and
  not worn, at a controlled room temperature and humidity (cost brief §3). It is a test of the design, run once, not of
  each unit. If it passes before helmets ship, only prototype and lab units lose anything, and they are not the fleet
  the predictive-maintenance model learns from (`NP-MOD-ID-001` §7.4).
- **To release:** once the demonstration is on file, a firmware release sets the gate to 1. Counting toward the record
  starts then. Counts made under a build with the gate at 0 were never kept, so none needs reclassifying.
- **What changes in the code:** nothing now.

### B. Keep them in the UHDR partition, and move them to Config once it passes

- **The key is the person's, and the time is the helmet's.** The UHDR partition's key is wrapped under a credential
  the person holds and is released only while they are present (`np_uhdr_key.h`; `NP-FW-EMMC-002` §C;
  `CLAUDE.md` §5.1, the [presence gate](../GLOSSARY.md#presence-gate)). The record counts every powered second, in a session or not (the principal's
  Q2 A, 2026-11-29), so most seconds (idle, charging) pass with no key released and nowhere to write them.
- **Whose partition?** A helmet may have several users (a clinic, a family). The working environment belongs to the
  helmet, not to any one of them, and splitting it among them would make each person's share a record of when they
  were signed in.
- **The move lowers protection.** Moving data held as UHDR into a store NeurOne can read lowers the protection that
  data had. `CLAUDE.md` §5.1 makes that the principal's decision, never a detail (`REQ-PRES-09`), even when the
  demonstration shows the data carried no biology. And if the demonstration fails, the counts stay UHDR for good and
  must be erased, not moved.
- **What changes in the code:** a UHDR-side writer that runs only while a person is present, a move at release, and an
  erase if the demonstration fails. None of it is designed.

### C. A new store, under a key NeurOne cannot re-derive, tied to no person

- No such store exists. The [eMMC](../GLOSSARY.md#emmc) partitions are fixed (`NP-FW-EMMC-001` §4), and every key the helmet holds is either
  re-derivable by NeurOne (Config, the [System Health Data Record](../GLOSSARY.md#shdr) (SHDR) partition) or a person's (UHDR). A helmet-held
  key that NeurOne cannot re-derive and no person unlocks is a new key-management design, and moving its contents into
  Config at release would raise B's protection question again.

## 5. What happens on each answer

- **A:** `OI-NVRAM-24` (f) closes as built. The gate stays at 0 until (c) passes; `NP-FW-NVRAM-001` §8.5.1 records the
  decision. `REQ-FWHUB-100` (f) stands.
- **B:** the principal is asked whether the move may lower the counts' protection. If yes, Firmware designs the
  UHDR-side writer, the move and the erase, and `REQ-FWHUB-100` gains rows for them. The gate stays at 0 until then.
- **C:** a design item for the eMMC key layout (`NP-FW-EMMC-001`, `NP-FW-EMMC-002`), with the Privacy Lead; the gate
  stays at 0 until it is built.

**Would reopen it:** a decision to ship before the demonstration (Q2 changes); a failed demonstration (the record then
waits on a new placement, `OI-HTOOL-01`); or a change to Config's key (`NP-FW-NVRAM-001` §3.2).

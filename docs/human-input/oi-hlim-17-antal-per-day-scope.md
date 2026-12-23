# Question for the principal: OI-HLIM-17, is Antal 2017's "up to 60 min duration per day" a daily limit, or the scope of the review?

**Status:** DRAFT, not sent. Drafted 2026-12-10 from `OI-HLIM-17` (raised 2026-11-13). Offers the repository's reading
(Q1 A, scope only) for Clinical to confirm or overturn; proposes no limit and no figure. Not a [controlled document](../GLOSSARY.md#controlled-document); see
`docs/human-input/README.md`.

**GitHub issue:** [#563](https://github.com/stevehickman/NeuroPulse/issues/563),
[#569](https://github.com/stevehickman/NeuroPulse/issues/569) (both named by the [open item](../GLOSSARY.md#open-item)).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-HLIM-17` in `docs/status/pending-decisions.md`; `docs/reference/health-limits.md`
§8.3 rows B4, B5 and B11).

**To:** [the principal](../GLOSSARY.md#the-principal), who decides, with:
- Clinical (a clinical reviewer; none is named) on Q1, the reading of the paper, and on Q3;
- nobody else unless Q1 is B: Q2 is then the principal's, with Software and Firmware on what it costs.

**Response needed:** Clinical's reading for Q1, the principal's ruling on Q1, an option for Q2 only if Q1 is B, an answer to
Q3 only if Q1 is B or C, a short rationale (`CLAUDE.md` §18), anything that would reopen it, and a name, role and date for
each answer.

## 1. The question

Your rule of 2026-11-13 decides where a health limit exists: where the research states a limit, one is added; where it
states none, or the matter is unknown, there is none, and the reason given is that no research-established limit was found
(`docs/reference/health-limits.md` §8.3, line 147; `docs/human-input/oi-hlim-01-rule-where-no-limit-exists.md`, the
answer block).

The safety review read for [tDCS](../GLOSSARY.md#tdcs) and [tACS](../GLOSSARY.md#tacs) is Antal et al. 2017 (PMC5985830). It defines conventional low-intensity
[transcranial electrical stimulation](../GLOSSARY.md#tes) as "<4 mA, up to 60 min duration per day" and says safety is established for it. If
that sentence states a limit, your rule adds a per-day limit for tDCS and tACS. If it only marks out what the review
covered, your rule adds none. The survey read it the second way, so nothing was added (`health-limits.md:154`, row B4;
`:161`, row B11).

Plain form: **when the review says safety is established up to 60 minutes a day, does it mean "no more than 60 minutes
a day", or "we only looked at up to 60 minutes a day"?**

## 2. What is known (read in the repository on `main`, 2026-12-10)

### 2.1 What the sources say, as the repository records them

The papers were not re-read for this brief. Every quotation below is the repository's, from `docs/reference/health-limits.md`
§8.3 (read in full there on 2026-11-13) and from `OI-HLIM-17`.

- **Antal 2017** (row B4; `OI-HLIM-17`):
  - safety is established for conventional stimulation "defined as <4 mA, up to 60 min duration per day";
  - for extended protocols, with higher intensities or longer duration, "a rationale should be given";
  - the same paper finds "little to no evidence of stimulation consequences for extended long-term use";
  - no derivation of the 4 mA or the 60 min is recorded.
- **Bikson 2016** (PMC5007190, row B5): a tested range of at most 40 min, 4 mA and 7.2 C per session produced no serious
  adverse effect over more than 33,200 sessions; patients with over 1,000 sessions showed no cumulative effect. It sets no
  limit.
- **No source read states a per-day limit for any modality** (§8.3, rows B1 to B13). The "3-session tDCS daily limit" once
  named in `NP-RM-001` §6.3 had no source and is gone: that section now lists back-to-back tDCS sessions as foreseeable
  misuse, with no per-day limit to circumvent (`docs/np_rm_001.md:181`; `UC-171`; `OI-HLIM-08`).

### 2.2 Which modalities the sentence would reach

From `CLAUDE.md` §3:

| Modality | Tier | Current | Session length today |
|----------|------|---------|----------------------|
| [BES](../GLOSSARY.md#bes) / tACS | [T1](../GLOSSARY.md#t1) | ≤ 1 mA | Not bounded; only the per-phase [charge ceiling](../GLOSSARY.md#charge-ceiling), which does not integrate over a session (`health-limits.md` row 4) |
| tDCS | T1 | 0.1 to 2 mA | Bounded only by the 150 mC/cm² per-session charge ceiling, which at a given current and pad area fixes the longest session; the pad area is provisional (`OI-CHARGE-07`) |
| Clinical tACS | [T2](../GLOSSARY.md#t2) | ≤ 4 mA | Not bounded, as BES / tACS |
| [HD-tDCS](../GLOSSARY.md#hd-tdcs) (4×1) | T2 | 0.1 to 2 mA (`health-limits.md` §4) | Per-session charge ceiling, not consistent with the declared electrode (`OI-CHARGE-06` Q2) |

- The device's currents are inside "<4 mA" except T2 clinical tACS commanded at exactly 4 mA. The device's bound is
  "≤ 4 mA"; the review's, as quoted, is "<4 mA".
- Nothing counts sessions, charge or time across sessions, for any modality. The [safety MCU](../GLOSSARY.md#safety-mcu)'s charge accumulator restarts
  at each session start (`health-limits.md` §2 finding 1).

### 2.3 What is built that a limit would use

- **`SWR-SS-02`** (`docs/np_sw_001.md:476`): a session beyond a defined health limit does not run without the person's
  acknowledgement, made in the path that signs the protocol. A health limit is acknowledged; only a hardware or system
  limit is refused outright (`SWR-SS-03`; `health-limits.md` §1).
- **One general long-session acknowledgement** is built for every modality but audio: the `sessionDuration` axis in
  `common/npps-core/src/zones.rs`, at the 120-minute advisory level (`UC-067`). It has no health basis and is never
  presented as a health limit (`OI-HLIM-01` Q1 B). It is per session and has one level for every modality.
- **No per-day total is kept.** Your 2026-11-13 ruling places one, if ever adopted, in the app, from the person's session
  history, which is [UHDR](../GLOSSARY.md#uhdr) (`OI-HLIM-01` Q3 A). The `limits` block already has `max_sessions_per_day` and three other
  per-day fields; the validator parses them and checks none (`OI-HLIM-16`).

### 2.4 What a per-day total runs into

- **No clock on the helmet.** It has no [RTC](../GLOSSARY.md#rtc) backup (`CLAUDE.md` §2.3, §4.5), so it cannot tell that a day has passed
  across a power cycle.
- **[Autonomous operation](../GLOSSARY.md#autonomous).** The helmet runs a protocol with no phone connected (`CLAUDE.md` §4.6; its run control is not
  built, `OI-FWHUB-42`). The app hears of those sessions only at the next download.
- **The helmet would keep totals too.** The user's 2026-12-03 answer to `OI-PRIV-83` Q3 says that when an absolute dose
  limit over a session or a day is checked, the check starts from the last known user's totals and adds every guest
  session, and that the helmet keeps those running totals itself with no app present. Where, and under which key, is open
  (`docs/human-input/oi-priv-83-per-person-safety-controls.md` §8). A per-day limit would therefore need that store and a
  day the helmet cannot see.

## 3. Who or what is affected

| Case | Q1 A (scope, as read) | Q1 B (a per-day limit) | Q1 C (a per-session reading) |
|------|-----------------------|------------------------|------------------------------|
| One 90-minute tACS session | Runs; no acknowledgement until 120 minutes | Needs the acknowledgement | Needs the acknowledgement |
| Two 45-minute tDCS sessions in one day | Both run | The second needs the acknowledgement, if the app knows the first | Both run |
| Sessions run in Autonomous operation | No change | Not counted until downloaded, unless the helmet keeps a day (Q2) | Checked when the protocol is signed, as today |
| T2 clinical tACS commanded at 4 mA | No change | Q3 | Q3 |
| Documents | `health-limits.md` B4 and B11 stand; `OI-HLIM-17` closes | A requirement row, `SWR-SS-02` gains a defined limit, `NP-RM-001` §6.3's misuse line changes | A requirement row and a per-modality level on the session axis |

No unit has shipped, so every option can still be taken before anyone relies on one.

## 4. Questions

**Q1. Is "<4 mA, up to 60 min duration per day" a limit, or the boundary of what the review covered?** (Clinical reads; the
principal rules.)

- **A. The boundary of the review (the survey's reading).**
  - *For it, as the repository reads the text:* the sentence defines a category ("defined as") rather than forbidding
    anything beyond it; beyond it the review asks for a rationale rather than prohibiting; the same review says evidence on
    extended long-term use is thin, which your rule treats as no established limit; and Bikson 2016 reports patients with
    over 1,000 sessions and no cumulative effect.
  - *Cost:* nothing to build. A session or a day past 60 minutes runs with only the general acknowledgement above
    120 minutes per session. The review's call for a rationale is addressed to whoever designs an extended protocol, and
    nothing in the app asks for one.
- **B. A per-day limit for tDCS and tACS.**
  - *What it means:* under `SWR-SS-02` a health limit is acknowledged, not refused, so a day's total past 60 minutes would
    need the person's acknowledgement when the protocol is signed.
  - *Cost:* Q2 and Q3; a requirement row with its derivation (`CLAUDE.md` §18); the acknowledgement's wording in all eleven
    locales (`CLAUDE.md` §17).
- **C. A per-session limit of 60 minutes, not a per-day one.**
  - *What it means:* the 60 minutes is read as the session length the evidence covers, and a single tDCS or tACS session
    past it needs the acknowledgement.
  - *Cost:* the cheapest way to honour the figure: a per-modality level on the session axis that already exists, with no
    daily store and no clock. But it reads "per day" as "per session", which the text does not say, and two sessions in
    one day are not counted.

**Q2. Only if Q1 is B: where is the day counted, and what is a day?** Your `OI-HLIM-01` Q3 A ruling already puts the total
in the app; the open part is Autonomous operation and the helmet's missing clock.

- **A. In the app only, from session history.** A calendar day is available on the phone. *Cost:* Autonomous sessions are
  counted only once downloaded, and a second install does not see the first one's history. This is narrower than the
  `OI-PRIV-83` Q3 answer, which has the helmet keep totals for absolute dose limits.
- **B. In the app, and on the helmet as `OI-PRIV-83` Q3 requires.** The helmet keeps a per-person running total in a store
  whose place and key are open. *Cost:* the helmet has no day across a power cycle, so a day would have to be supplied by
  the app at each connection, or replaced by a window the helmet can measure itself, and the behaviour after a power cycle
  with no app (count on, or start afresh) is a design choice of its own. Firmware and Class B work; a record that is UHDR
  class (`CLAUDE.md` §5.1).
- **No recommendation yet.** Neither option has a design. If Q1 is B, a design brief for the helmet's day would follow
  before anything is built.

**Q3. Only if Q1 is B or C: does the "<4 mA" half bind too?** T2 clinical tACS may be commanded at 4 mA (`CLAUDE.md` §3);
the review's bound as quoted is strictly below it.

- **A. No:** the current half is the review's scope, whatever the duration half is.
- **B. Yes:** a commanded 4 mA needs the acknowledgement as well.

## 5. Recommendation

**The reading is Clinical's, and this brief recommends none.** The engineering points are these:
- Q1 A builds nothing. Q1 C builds one per-modality level on an existing axis. Q1 B needs Q2, the costliest part of which (a
  day on a helmet with no clock) has no design.
- Whatever Q1 is, nothing in the repository may act as if it had been answered (README rule 4).

## 6. What follows a ruling (not started)

1. **Q1 A:** `health-limits.md` rows B4 and B11 record the ruling (a process record, not controlled), and `OI-HLIM-17`
   closes with an entry in the decisions log through the fragment's `## LOG`.
2. **Q1 B or C:** a requirement row first, in `NP-SW-001` §6.3.6 beside `SWR-SS-02`, with what fails without it and where
   it traces (Antal 2017) (`CLAUDE.md` §18). Then the level in `common/npps-core` (`CLAUDE.md` §22), the acknowledgement
   text as keys in all eleven locales (§17), and tests with `@verifies` tags (§21). `OI-HLIM-07` is updated to match,
   and so is the tDCS row of `health-limits.md` (row 5; `OI-HLIM-08`, which asked only that the unsourced "3-session"
   line be corrected, closed 2026-12-12).
3. **Q1 B also:** the daily store of Q2, checked against `OI-HLIM-01` Q3 A and `OI-PRIV-83` Q3, and the per-day fields of
   the `limits` block (`OI-HLIM-16`); `NP-RM-001` §6.3's misuse line.

## 7. What I need back

- Clinical's reading of Q1 (A, B or C), with the passage of the paper it rests on.
- The principal's ruling on Q1, and on Q2 if Q1 is B.
- An answer to Q3 if Q1 is B or C.
- A sentence of rationale for each, for the requirement row if one follows.
- Anything that would reopen it: for example a later consensus statement that states a daily limit.
- A name, role and date for each answer.

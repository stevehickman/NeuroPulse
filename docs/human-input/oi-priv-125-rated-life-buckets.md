# Questions for the principal: OI-PRIV-125, the rated-life buckets for counts of use

**Status:** ANSWERED 2026-12-31 by the user, in chat: Q1 to Q4 each **A**, as recommended (§5). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-125` in `docs/status/pending-decisions.md`).

**To:** [the principal](../GLOSSARY.md#the-principal), who decides the edges (`OI-PRIV-125`).

**Response needed:** an option for each of Q1 to Q4, a short rationale, anything that would reopen it, and the date.
The answers are recorded in `docs/reference/data-architecture-detail.md` §5.1 (the fleet count rulings).

Every factual claim below is marked **(checked: source)**, read on `main` at `e9ebc83` on 2026-12-31, or **(assumed)**.

## 1. Where the ruling stands

You ruled on 2026-12-25 (`OI-PRIV-82` Q4 A) that the helmet coarsens each count of use into a few buckets of the part's
rated life before anything leaves it, that the bucket sizes are chosen after an initial set of data has been collected,
and (Q4a A) that until then exact counts come only from helmets in the characterisation window. Nothing here reopens
the coarsening. **No bucket can be chosen from data until the window collects some, and nothing collects it yet** (§2). No
edge, bucket count or rated life is set in the code or the schema, and this brief sets none.

Looking for what could be prepared before the data arrives showed that **the window cannot supply most of what the
ruling waits for.** That is the reason for Q1. Your ruling named it as a reason to reopen Q4a ("if the window's cohort
cannot supply data enough to choose the buckets", checked: `oi-priv-82-shdr-fields-linked-to-named-owner.md` §11.1).

## 2. What the window can and cannot show

A helmet's window ends after 512 records, one per gap between sessions, so it covers about 512 sessions: 43 days in a
clinic at 12 sessions a day, 17 months at home at one a day (checked: `NP-FW-EMMC-002` §H.3.2). Set against each part's
life:

| Count | Rated life, and its source | 512 sessions reaches | Can the window's data place the edges? |
|---|---|---|---|
| [USB-C](../GLOSSARY.md#usb-c) insertions | None in the documents; no receptacle is selected. Published parts state 10,000 to 20,000 (search summaries of TE, Amphenol and GCT datasheets, not opened: **assumed**) | about 5% of 10,000, at one insertion a session (assumed) | Only the first few percent |
| Supercapacitor cycles | None in the documents: only "50% ageing over 5 years", which is time, not cycles (checked: `docs/reference/hardware-detail.md` §4.5). Published parts state 200,000 to 500,000 full cycles (search summaries, not opened: **assumed**) | Not known: what counts as one cycle is not defined | No |
| Socket mating cycles | ≥500 (checked: `NP-HW-HEXTILE-001` §7.1) **and** ≥1,000 (checked: `NP-DRV-SHELL-002` `SH2-DRC-08`; `NP-DT-001` DI-PERF-24). Both are requirements on a contact nobody has tested; neither is a measurement | Few: a tile is mated at a service event, not daily (checked: `NP-HW-HEXTILE-001` §7.1) | No |
| Module mating cycles | The same contact pair | As above | No |
| Module time used | 80,000 h to 70% light output, a requirement on emitters not yet selected; neither shortlisted datasheet publishes the figure (checked: `OI-HEXTILE-02`; `docs/status/pending-decisions.md` §13.2e) | about 0.2%, at 20 minutes a session (assumed) | No |
| Module sessions present, sessions used, time present | "Several thousand sessions" (checked: `NP-MOD-ID-001` §6.3), with no source | perhaps a tenth | Only the low end |
| [IRLT](../GLOSSARY.md#irlt) sessions | None found | Not known | No |
| Intranasal sleeve | 1 session, single use by design (checked: `docs/reference/commercial-model.md` §2.3) | 512 lives | Yes, but a one-session life has nothing to divide |
| [Hydrogel](../GLOSSARY.md#hydrogel) tips | 45 sessions, a placeholder (checked: `UC-034`) | 11 lives | Yes |
| [VNS](../GLOSSARY.md#vns) clip pads | 30 sessions, a placeholder (checked: `UC-043`) | 17 lives | Yes |
| Audio cup foam | 150 sessions, a placeholder (checked: `UC-033`) | 3 lives | Yes |

A count is the part's total since new, so a helmet enrolled late shows more use than 512 sessions. That does not help the
first data set, which comes from new helmets.

**So for the three replaceable consumables the wait is worth it. For the parts that last, the data arrives and still
says nothing about the edges that matter,** which are the ones near and past the rating.

Two more facts bear on the questions:

- **Why nothing collects it yet.** The hub writes none of the three window tables, and USB-C insertions,
  [supercapacitor](../GLOSSARY.md#supercapacitor) cycles, IRLT sessions and mating cycles per socket have no counter in the firmware (checked:
  `NP-FW-HUB-001` §6.12; a search of `firmware/`). No helmet can enrol either: the enrolment wording is not finished
  (`OI-EMMC2-12`). The hub's writer and the four counters are not part of this item; the `OI-PRIV-123` work takes them or
  raises an item for them.
- **Buckets of a long life say almost nothing about use.** At one insertion a day, half of a 10,000-insertion life is
  13.7 years away. That is good for privacy, and it is also a reason to ask whether such a count is worth sending (Q3).

## 3. The questions

### Q1. For parts whose rated life the window cannot reach, where do the edges come from?

- **A. From the rated life alone, as fixed fractions (recommended).** Four buckets: up to half of the rated life, up to
  80%, up to 100%, and past it. The consumables still wait for the window's data, as you ruled. *Why:* the question a
  bucket answers is "is this part near or past its rating?", and the last bucket is where a wrong rating shows itself,
  as parts still working. *Costs:* the fractions have no derivation. They would be marked provisional, with a row in
  `docs/status/unjustified-choices.md`, and revisited when parts near their rating exist. It changes your
  ruling that sizes wait for data, for these parts only.
- **B. Wait for the window, as ruled.** *Costs:* the edges near the rating would still be chosen without data, only
  later, and no count of use leaves a helmet outside the window until then.
- **C. Lengthen the window for these counts.** *Costs:* years, not months, of exact counts from the enrolled helmets,
  a second window where you ruled for one (`NP-FW-NVRAM-001` D-43), and longer consent.

### Q2. What does a helmet send for a count whose part has no rated life yet?

- **A. Nothing, until the rating has a source (recommended):** a datasheet for the selected part, a test, or a
  derivation. *Costs:* no exposure figure for that part until then. Today that would be every lasting part, because
  none is selected or tested.
- **B. A bucket of an assumed life.** *Costs:* "past its rating" would be said about a rating nobody established, and
  changing it later changes what every stored bucket means.

### Q3. Is the supercapacitor cycle count still wanted?

Your Q4 ruling has two halves: remove a count whose wear is already measured as condition, and coarsen the rest. The
supercapacitor's capacitance, internal resistance and end-of-life flag already go to the fleet (checked:
`power_telemetry` in `ci/shdr/shdr_fleet_schema.sql`), so it fits the first half, yet §11.4 of the brief listed it under
the second.

- **A. Remove it from the bucket list (recommended).** *Costs:* the fleet cannot separate ageing by use from ageing by
  heat and time for this part. Exact cycles could still come from window helmets.
- **B. Keep it, coarsened.** *Costs:* a cycle must be defined and counted, and a rating sourced, for a part whose
  condition is measured directly.

### Q4. Do the window's exact-count tables close with the window?

- **A. Yes, and the edges are derived before the rows are deleted (recommended).** This is how your Q4a and Q7 rulings
  read: the rows are deleted at window close, meaning the end of the programme, not of one helmet's 512 records
  (checked: `NP-FW-EMMC-002` §H.5; `REQ-SHDR-25` (c)). *Costs:* a missed step loses the data set for good, so the edges
  become a condition of closing the programme.
- **B. Keep them until the buckets are proven.** *Costs:* exact counts outlive the programme their owners agreed to.

## 4. Settled without asking, unless you say otherwise

- **A module's bucket is its place in its own life, not in this helmet's use of it,** for the figures the module's own
  odometer keeps: sessions, mating cycles and emitter time (`NP-MOD-ID-001` §5.2). A worn module moved to another helmet
  then does not look new.
- **`OI-MODID-02` is folded into this item.** It asked how coarsely to round the use a module brings from another
  helmet, and proposed 250 sessions and 25 mating cycles, with no derivation. Your Q4 ruling covers it: a module's use
  leaves the helmet only as the bucket above, so no separate brought-in figure is sent.
- **Exact counts in the window are this helmet's own use of the module, never the odometer's total.** An exact total
  that appears in two helmets' rows would join them (`NP-MOD-ID-001` §6.3), which your Q5 ruling prevents.
- **The two mating-cycle figures (500 and 1,000) are for Hardware Engineering to reconcile.** Until then neither is
  used as a rated life.

## 5. Ruling (the user, 2026-12-31)

*Given in chat as "Accept all four", in answer to "Do you accept option A on all four questions?".* The §4 points were put
to the user in the same message and drew no objection.

- **Q1: A.** For a part whose rated life the window cannot reach, the buckets are up to half of the rated life, up to 80%,
  up to 100%, and past it. The fractions are provisional (`UC-469`). The hydrogel tips, clip pads and cup foam still wait
  for the window's data. This changes the 2026-12-25 ruling that bucket sizes wait for data, for the lasting parts only.
- **Q2: A.** A helmet sends nothing for a part whose rated life has no source (a datasheet for the selected part, a test
  or a derivation).
- **Q3: A.** The supercapacitor cycle count gets no bucket. Its exact count stays in the window's table.
- **Q4: A.** The window's exact-count tables close with the programme, and the consumables' edges are derived before the
  rows are deleted.

**Rationale:** as recommended (§3); no further reason stated. **Reopens:** Q1, when parts near their rating exist to
check the fractions against; Q3, if the supercapacitor's measured condition proves a poor predictor of its failure.

**What it changes now: nothing leaves a helmet.** No lasting part has a sourced rated life, so under Q2 none sends a
bucket, and the consumables have no edges. A bucket column added today would be empty in every row, so neither it nor the
helmet's coarsening is built; each is built with the first rated life that has a source.

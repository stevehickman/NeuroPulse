# Question for the principal: OI-PRIV-82, which fleet (SHDR) fields stay, now that a fleet record meets a name only at a claim

**Status:** PARTLY ANSWERED 2026-12-25: every question ruled by the user (Q10 A and Q11 B on 2026-12-24, §10.7; Q1 D, Q4 and Q4a A, then every other recommendation, on 2026-12-25, §11 and §11.5). Open: only the confirmation Q9 asks of Quality or Regulatory, that a recall or field safety notice stays outside the contact opt-in, DRAFT, not sent. §1 to §9 were revised 2026-12-25 for the ruling on Q10 and Q11 (they describe the design with no standing link, and the text each revision replaced is kept, struck), and Q1 D and Q4a were added from the user's messages of that day before the user ruled on them. §2a added 2026-12-08 (the `OI-PRIV-101` ruling) and revised the same day (ending a registration erases the owner's link); §10 added 2026-12-24 (a proposal that removes the standing link, Q10 and Q11). Title changed 2026-12-25 (it read *"which fleet ([SHDR](../GLOSSARY.md#shdr)) fields stay now that a fleet record is linked to a named owner"*). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1113](https://github.com/stevehickman/NeuroPulse/issues/1113) (`OI-PRIV-55`, whose ruling raised `OI-PRIV-82`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-82` in `docs/status/pending-decisions.md`). Drafted 2026-12-06; §1 to §9 revised 2026-12-25.

**To:** [the principal](../GLOSSARY.md#the-principal), with the Privacy Lead; Q9 also to Quality or Regulatory. Counsel is not asked anything here; §8 says where counsel's open questions
(`NP-PRIV-AUDIT-001`, Washington's [My Health My Data](../GLOSSARY.md#mhmd) Act; `OI-PRIV-102`) touch this.

**Response needed:** an answer to each of Q1 to Q9 (§4), a ruling per field where you depart from §5's recommendation,
a short rationale (`CLAUDE.md` §18), anything that would reopen it, and your name, role and the date. Q10 and Q11 are
answered (§10.7). The rulings are then recorded per field in `docs/reference/data-architecture-detail.md` §5.1, and the
schema and the hub's SHDR records are rebuilt to them (§7).

> *Replaced 2026-12-25; the earlier "Response needed" follows, struck.* ~~an answer to Q10 and Q11 first (§10.6), then to each of Q1 to Q9 (§4), a ruling per field where you depart from §5's recommendation,
> a short rationale (`CLAUDE.md` §18), anything that would reopen it, and your name, role and the date. The rulings are
> then recorded per field in `docs/reference/data-architecture-detail.md` §5.1, which closes the item with the alignment
> work already done (§7).~~

## 1. The question

*Revised 2026-12-25 for the ruling on Q10 and Q11; the text of 2026-12-06 follows, struck.*

**Where it stands.** On 2026-11-29 the principal allowed the [fleet database](../GLOSSARY.md#fleet-database) ([System
Health Data Record](../GLOSSARY.md#shdr), SHDR) to be joined to the warranty registry, so NeurOne could contact the
[warranty owner](../GLOSSARY.md#warranty-owner) about a fault the fleet predicts (`OI-PRIV-55`). This brief was drafted
on 2026-12-06 under that ruling. On 2026-12-24 the user removed the standing link (§10.7, Q10 A): the registry is to hold
a commitment to the helmet that only the owner's secret opens, at a claim; predicted faults go back to the helmet and
are shown in the app; and the fleet keys a helmet's history on an ID the helmet does not print (Q11 B). Nothing of it is
built (`OI-PRIV-118`).

So, once built, **no role reads a fleet record beside a name, except for a helmet whose owner has made a claim.** A
claim's handling is to read the fault and its prediction, never the usage history (Q8 A as applied to claims in §10.7;
Q8 below asks for that ruling).

**Why the fields still need ruling.** The fleet keeps each helmet's history for good (`OI-PRIV-101`), whether or not a
claim is ever made, and a claim joins **that whole history** to the claimant's name (§10.4 (1)). The history also
follows the helmet, so a claim on a resold helmet reaches what earlier owners' households did with it. And the record can
still be rejoined to a person outside a claim, through any NeurOne record that holds the helmet's ID beside a person or
through the timing of registration and first upload (§10.4 (2), (3)). The owner is not the user, nor the only user: a
household often shares one helmet, guest mode lets a second wearer repeat another's protocol, and the helmet runs with
no app at all (`OI-PRIV-83`). So **a fleet record may describe the owner, someone else, or several people**, and which is
unknown for any one helmet.

The principal's test still applies, to what the fleet holds and so to what a claim can expose: **a field passes only if
it says nothing about anyone's use.** Q10 A was ruled on the premise that Q2 A, Q4 and Q8 A are kept (§10.6, §10.7); each
is still asked below, and an answer that departs from it reopens what §10.4 (1) leaves to it.

Every SHDR field was accepted while SHDR was meant to be linked to no one, and the design is returning to that
position except at a claim. Plain form: **for each field, does it say anything about how, how much, when or with what
the helmet was used, and if so, is it kept, coarsened or removed?**

*The text of 2026-12-06, replaced:*

> ~~On 2026-11-29 you ruled that the [fleet database](../GLOSSARY.md#fleet-database) ([System Health Data Record](../GLOSSARY.md#shdr), SHDR) and the warranty registry both keep
> the raw [warranty token](../GLOSSARY.md#warranty-token), and that **linking SHDR to the [warranty owner](../GLOSSARY.md#warranty-owner) is allowed and wanted**, so NeurOne can contact
> the owner when the fleet predicts a warranty fault (`NP-FW-EMMC-002` §A, the note before §A.6;
> `oi-priv-55-warranty-token-keyed-hash.md` §9). The owner is not the user, nor the only user: a household often shares
> one helmet, guest mode lets a second wearer repeat another's protocol, and the helmet runs with no app at all
> (`OI-PRIV-83`). So **a fleet record may describe the owner, someone else, or several people**, and which is unknown
> for any one helmet. You set the test: **a field passes only if it says nothing about anyone's use.**~~
>
> ~~Every SHDR field was accepted while SHDR was meant to be linked to no one. Plain form: **for each field, does it say
> anything about how, how much, when or with what the helmet was used, and if so, is it kept, coarsened or removed?**~~

## 2. What changed, and why the test needs a reading first

*Revised 2026-12-25; the text of 2026-12-06 follows, struck.*

Before 2026-11-29, a reader of the fleet database learned about a device, and reaching a person needed a registry join
that `NP-FW-EMMC-002` §A.4 (3) prohibited. From 2026-11-29 to 2026-12-24 the join was allowed, for warranty contact. Under
Q10 A it is withdrawn again, but not back to where it was: **a claim makes the join for one helmet**, and keeps it in the
claim record (§10.2 step 4). At that point every usage figure the fleet holds for that helmet is a usage figure about a
named household or clinic, and in a one-person household about that person.

**The test cannot be read literally without ending [predictive maintenance](../GLOSSARY.md#predictive-maintenance).** Almost every wear figure exists because
the helmet was used: a remaining-life bucket falls faster on a helmet used daily, and a part's fault can occur only
while it runs. What can be separated is **condition** from **activity**:

- **Condition:** the state a part is in. A verdict, a flag, a trend per unit of wear, a remaining-life bucket, a fault
  that happened. It changes with use, but slowly and coarsely, and it is what a prediction returned to the helmet, and a
  claim, are about.
- **Activity:** how much, how often, when, or with which modality the helmet was used. A count of sessions, insertions,
  power-ups or seconds; a row written per session or per event; the month in which rows arrived.

§5 rules every field on that line (Q1), and gives the cost of each recommendation.

*The text of 2026-12-06, replaced:*

> ~~Before the ruling, a reader of the fleet database learned about a device; reaching a person needed the registry join
> that §A.4 (3) prohibited. Now a role that reads both, used for warranty contact with Privacy Lead sign-off and read
> auditing (§A.5 as reworded), reaches **a named person's helmet**. Every usage figure in SHDR is then a usage figure
> about a named household or clinic. In a one-person household it is that person's.~~
>
> ~~(The condition and activity paragraphs were the same, except that condition "is what a warranty contact is about".)~~

## 2a. Added 2026-12-08: what your ruling on `OI-PRIV-101` changes here

*Revised 2026-12-25 for Q10 A and Q11 B; the text of 2026-12-08 follows, struck.*

The principal ruled that SHDR sent while a helmet is registered is NeurOne's alone, kept as long as NeurOne chooses,
with no return or erasure when the registration ends, and that NeurOne may refuse the owner any other use of it; and
that ending the registration, the only way to stop reports, erases the owner (`docs/reference/data-architecture-detail.md`
§5.2; `REQ-WARR-08`). Under Q10 A the registry never holds the serial-to-owner record that erasure was about, so ending a
registration removes the owner and the commitment, and the fleet's history of the helmet stays, keyed on the unprinted
ID. **No question below changes because of it, and no recommendation changes.** What changes is the weight of each "keep":

- **A field kept is kept for good, and a claim reads it beside a name.** Nothing ends a fleet row (there is no expiry
  rule for SHDR). Because the history follows the helmet, a claim on a resold helmet joins the earlier owners'
  households' figures to the new claimant's name, and a usage history kept under Q2 B, Q3 B or Q4's keep options is
  exposed to whoever claims next. Q8 A is what keeps a claim's handling from reading it; Q2 and Q4 are what keep it
  from being there.
- **Q3 loses its contact reason.** With no expiry rule, "a child row can no longer expire before its device" and
  "retention keeps one anchor" give nothing (both already gone on 2026-12-08), and with no warranty contact
  `devices.last_seen_month` no longer serves contact either. Q3 now asks whether anything else needs it.
- **Ownership admits no field.** Who owns a record decides who controls it, not what it may hold; the test of Q1 stands.

Whether the law of each launch market lets such a record be kept with no end date, and whether a registered helmet's
SHDR is personal data for NeurOne while NeurOne cannot match it to the owner without the owner's secret, is with counsel
(`OI-PRIV-102`; `oi-priv-85-warranty-retention-periods.md` §3a, S2 as replaced 2026-12-24). If counsel says it is not
personal data until a claim, keeping it indefinitely costs less; if it is, these fields are where the cost lands.

*The text of 2026-12-08, replaced:*

> ~~You ruled that SHDR sent while a helmet is registered is NeurOne's alone, kept as long as NeurOne chooses, with no
> return or erasure when the registration ends, and that NeurOne may refuse the owner any other use of it; and that ending
> the registration, the only way to stop reports, erases at once the record tying the helmet's serial number to the owner
> (`docs/reference/data-architecture-detail.md` §5.2; `REQ-WARR-08`). **No question below changes, and no recommendation changes.** What
> changes is the weight of each "keep":~~
>
> - ~~**A field kept is kept for good, beside a name only while the registration lasts.** Before, a fleet row was due to go
>   with "while warranty is active + 5 years" (never built). Now nothing ends it: a usage figure kept is readable beside the
>   owner's name for as long as the registration lives, then stays in the fleet tied to the helmet's serial number only,
>   and is read beside the next owner's name once the helmet is registered again. Q2 B, Q3 B and Q4's keep options cost
>   more than §4 says, because a usage history now passes to the next owner's registration.~~
> - ~~**Q3 A loses one cost and one gain.** With no expiry rule for SHDR, "a child row can no longer expire before its
>   device" no longer applies, and "retention keeps one anchor" no longer gives anything. `devices.last_seen_month` is
>   kept for warranty contact alone, so Q3's question is only whether contact needs it.~~
> - ~~**Q8 is unchanged.** The ruling lets NeurOne refuse the owner other uses of SHDR; Q8 A (the contact role reads a
>   verdict and never tells the owner how much or when the helmet was used) already goes further.~~
> - ~~**Ownership admits no field.** Who owns a record decides who controls it, not what it may hold; the test of Q1 stands.~~
>
> ~~Whether the law of each launch market lets an identifiable record be kept with no end date, or keeps rights for the
> owner that a contract cannot remove, is with counsel (`OI-PRIV-102`; `oi-priv-85-warranty-retention-periods.md` §3a,
> S2 in particular). If counsel says the record is anonymous once the registry lets go of the owner, keeping it
> indefinitely costs less; if not, these fields are where the cost lands.~~

## 3. What was checked (on `main`, 2026-12-06; re-checked 2026-12-25)

Two layers, because they disagree.

| Layer | Source | State |
|-------|--------|-------|
| The fleet schema | `ci/shdr/shdr_fleet_schema.sql`, 22 tables keyed on `warranty_token` when drafted (Rev G) | Not deployed: no project is deployed and no record exists (`NP-FW-EMMC-002` §A, the note before §A.6). **Not reconciled with the firmware rulings since 2026-09-27** when drafted; what has been reconciled since, and what waits on this brief, is §6 |
| What the hub writes to SHDR | `firmware/hub_control/include/np_session_log.h:45`–`:53` (tags `0x80`, `0x82`, `0x83`, `0x86`, `0x87`, `0x88`); `np_session_log.c`; the per-module running totals (`np_module_usage.c`, `REQ-FWHUB-93`); the fleet record (`np_shdr_record.c`, `NP-FW-HUB-001` §6.12, which writes the `devices` row, `session_count` included, and the consumable counts) | Built and host-tested; the record's transfer to the app is not built |
| What SHDR is ruled to carry | `docs/reference/data-architecture-detail.md` §5.1 (its contents lists and boundary resolutions) | The authority per field |

**The cross-cutting finding, which no single column ruling fixes.** Every SHDR record the hub writes carries the device
session count: the session-open marker (`0x86`) and session-end record (`0x80`) once per session, the [PBM](../GLOSSARY.md#pbm) count record
(`0x88`) at every session end whether PBM ran or not, and every fault record (`0x82`, `np_session_log.c:602`). The
schema's per-session tables carry `session_index`, and every row carries an `ingest_month`. Together they give **the
number of sessions in each month for each helmet**: a monthly usage diary, kept for good, which a claim joins to the
claimant's name and which §10.4 (2) and (3) could rejoin without one. Removing `devices.session_count` alone changes
nothing, because the number of `0x80` records in an upload is the number of sessions since the last one. Hence Q2 and Q3.
*(2026-12-25: "which with the join is a named household's" replaced.)*

## 4. Questions

*Revised 2026-12-25 for Q10 A and Q11 B. Each question's text of 2026-12-06 follows it, struck, where it changed.*

**Q1. What does "says nothing about anyone's use" mean for a fleet field?**

The test applies to what the fleet holds, because that is what a claim exposes, and the fleet holds it whether or not a
claim is made.

- **A. Literally:** a field fails if its value changes with use. *Costs:* nearly every field fails (remaining-life
  buckets, trend slopes, faults), predictive maintenance has nothing to learn from, and there is no fault to predict or
  to claim on. Not recommended.
- **B. Condition passes, activity does not (recommended).** As §2 defines them. A count of use passes only once the
  helmet has turned it into condition (Q4). *Costs:* the fleet's figures of exposure become coarse; §5 states each.
- **C. Keep the fields and rely on the claim's purpose limit** (Q8 A: a claim's handling reads the fault and its
  prediction only). *Costs:* the fleet still holds a per-helmet usage diary for good; a claim joins it to a name if the
  purpose limit fails once, and a breach, or a record that holds the [helmet ID](../GLOSSARY.md#helmet-id) beside a person (§10.4 (2), (3)), joins it
  with no claim at all. Q10 A was ruled on the premise that Q2 A and Q4 are kept. Not recommended.
- **D. A field fails only if it can be tied unequivocally to one person** (*added 2026-12-25: the user's reading, given in
  chat; ruled the same day, §11*). People lend helmets, families share one account, and people in one household
  use each other's accounts by mistake, so no data, even from one login, can be trusted to come from one person, and it
  would be surprising to find any field that can be tied to one person unequivocally. So no field should be assumed to
  be one person's. *Gives:* the fleet keeps every field §5 would coarsen or remove, and Phase 2 keeps its per-session
  sequences. *Costs:* nearly every field then passes, so D works as C does, without C's reliance on the purpose limit;
  the residual risk becomes what a claim, a breach, or a record holding the helmet ID beside a person (§10.4) shows of a
  household. The test under D asks a different question from the one Q1 B answers. B asks whether a field describes
  use, by anyone. D asks whether it can be tied to one person. Data protection law asks neither: data about a shared
  helmet can be personal data of each person it reasonably relates to, without certainty about which, and inferred
  health data counts under Washington's My Health My Data Act (counsel, `OI-PRIV-102`; `NP-PRIV-AUDIT-001`). The
  principal drew the opposite conclusion from the same facts on 2026-11-29 (`OI-PRIV-83`: guest mode makes the test
  *stronger*, because a figure may describe several people). Q10 A was ruled on the premise that Q2 A and Q4 are kept,
  and D would answer Q2 B and Q4 "keep". Recommendation was B, because D's premise (no field is one person's)
  is also true of the data B removes, and it is the household, not one person, that a claim names.

> *Struck, 2026-12-06:* ~~**C. Keep the fields and rely on the joining role's purpose and audit.** *Costs:* the role reads every table, and the
> test you set is about content, whoever reads it. Not recommended.~~ ~~(A's cost read "there is no fault to contact an owner about".)~~

**Q2. Does any per-session or per-event record leave the helmet?**

- **A. No (recommended; Q10 A was ruled on this premise).** The hub keeps its per-session SHDR records (`0x80`, `0x86`,
  `0x88`, the per-gap accelerometer rows, the placement events) on the helmet, and the upload carries a latest-state
  snapshot: condition fields, running totals of faults, and the coarsened counts of Q4. This is the shape the principal
  ruled for the per-module totals on 2026-11-23 and 2026-11-24 (§5.1, the per-module running totals row: "one upserted
  record, no per-session row, no session number, no time stamp"), extended to every SHDR record. *Costs:* the fleet loses
  the order of faults relative to sessions and the per-session sequence that the §5.2 Phase 2 model (a fleet-trained
  [LSTM](../GLOSSARY.md#lstm)) would train on; Phase 2 then trains on snapshots of condition, or in the characterisation
  window (Q7). The session-open/end pairing (`OI-FMEA-09`) still detects an unclean end on the helmet; whether a count of
  them reaches the fleet is a §5 row. The fleet record the hub builds (`NP-FW-HUB-001` §6.12) already has this shape: one
  `devices` row and one consumables row per upload.
- **B. Yes, without the session count.** *Costs:* the number of records per upload still counts sessions, and the
  history a claim exposes is then a per-session one. Not recommended.

**Q3. Which month anchors stay?**

With no warranty contact and no expiry rule, the one remaining use of a month anchor is **survival analysis**: Phase 1
(§5.2) needs to know until when a helmet was seen working, or it cannot tell a helmet that failed from one that stopped
reporting. Its age comes from `devices.manufacture_date`.

- **A. Only `devices.last_seen_month`, one value overwritten at each upload (recommended).** Every child table's
  `ingest_month` or `last_seen_month` is removed, and the child rows are kept and deleted with their device row.
  *Gives:* the censoring month survival analysis needs. *Costs:* one value still says the helmet was connected in that
  month, so a claim shows the claimant's household had it powered then, and anyone who copies it each month rebuilds the
  months of use per helmet. The batch writer (`REQ-SHDR-14` (c)) writes the month into every table it fills and would
  write only this one. Taking the quarter instead of the month is a further option, and would be a new
  [unjustified choice](../GLOSSARY.md#unjustified-choice) (`CLAUDE.md` §19).
- **B. Keep every month anchor.** *Costs:* with Q2 B, the monthly diary of §3, kept for good and exposed at a claim;
  with Q2 A, a month per snapshot. Not recommended.

> *Struck, 2026-12-06:* ~~**A. Only `devices.last_seen_month`, one value overwritten at each upload (recommended).** Every child table's
> `ingest_month` or `last_seen_month` is removed and the child rows are kept and deleted with their device row.
> *Gives:* warranty contact can tell a helmet still in service (it needs that), and retention keeps one anchor.
> *Costs:* one value still says the helmet was connected in that month, which in a one-person household says that
> person had it powered that month, and anyone who reads it each month rebuilds the months of use; a child row can no
> longer expire before its device. Taking the quarter instead of the month is a further option, and would be a new
> unjustified choice (`CLAUDE.md` §19).~~ ~~**B. Keep every month anchor.** *Costs:* with Q2 B, the monthly diary of §3; with Q2 A, a month per snapshot. Not
> recommended.~~

**Q4. Counts of use (sessions, insertions, mate cycles, power cycles, time): coarsen or remove?**

*Added 2026-12-25 (the user, in chat; Q4 and Q4a ruled the same day, §11): the bucket sizes are decided after an initial set of data has been collected,
because there is not yet enough known to choose them.* So no edge is proposed here, and none goes in
`docs/status/unjustified-choices.md` until one is chosen. That leaves **Q4a: until the buckets are set, what reaches the
fleet in place of a bucket?**

- **A. Exact counts only from helmets in the characterisation window** (`NP-FW-EMMC-002` §H, `NP-MOD-ID-001` §7), under
  the owner's opt-in and deleted at window close (Q7 A); every other helmet sends no count until the buckets exist
  (recommended). The window exists to collect the evidence that fixes thresholds coarse data cannot (`OI-EMMC2-09`),
  so it is where the initial data set comes from. *Costs:* the data set is the enrolled cohort's, with the selection
  bias §5.2 of `data-architecture-detail.md` records; the general fleet has no exposure figure until then.
- **B. Exact counts from every helmet until the buckets are set**, then buckets. *Costs:* every helmet's exact counts
  are kept for good (`OI-PRIV-101`), so the coarsening later does not take back what the fleet already holds, and a
  claim exposes it; it is Q4 "keep" for the early fleet.
- **C. No count from any helmet until the buckets are set.** *Costs:* no data set to choose the buckets from, unless
  the window supplies one, which is A.

The recommendation (§5, per field; Q10 A was ruled on this premise) is: **remove** a count whose wear is already measured
as condition elsewhere, and **coarsen** the rest **on the helmet** into a few buckets of the part's rated life (for
example the socket's ≥500 mating cycles), so the value moves a handful of times in the part's life. *Costs:* survival
analysis sees exposure only in those bands; the bucket edges are chosen from data (above), and each gets a row in
`docs/status/unjustified-choices.md` if it is chosen without a derivation. Exact counts stay on the helmet, where
the person's app and service can read them.

**Q5. Module identity: keep the raw module [UID](../GLOSSARY.md#uid), or a per-device keyed handle (`module_ref`)?**

The schema's acceptance of the raw UID (`OI-EMMC2-08`, in the schema header and the module identity layer's comment)
rested on *"it links DEVICES, not people; warranty_token→person still requires the consented warranty_db, which the
no-join rule (§3) blocks"*. Under Q10 A the registry again cannot be joined, so outside a claim that sentence is close to
true again. It still fails in two ways: **a claim on one helmet reaches every helmet a module was seen in**, so a claimant
can be shown another household's history through a tile it once used (a tile resold, lent, or moved between a clinic's
helmets); and a [T1](../GLOSSARY.md#t1) tile carried to its owner's [T2](../GLOSSARY.md#t2) still says the person moved to
a medical device (§5.1, the Module UID row). The raw UID is also not to be uploaded until `OI-UPG-07` closes (that row).

- **A. `module_ref` = a keyed hash of the UID under a key the helmet holds (recommended), per helmet.** It is the drop-in
  swap the schema already costs, and `NP-MOD-ID-001` MODID-1 (DRAFT) already names it for the running totals. That
  document scopes the key to an owner's enrolled group of helmets (MODID-2), not to one helmet; under Q10 A a group key
  would tell the fleet which helmets share an owner, a grouping it otherwise lacks, so a group key is a further choice,
  not this recommendation. *Costs:* a module's history no longer follows it between helmets; a clinic's pooled tiles
  restart their record on each move; the `module_life_fleet_lower_bound` view goes.
- **B. Raw UID.** Not recommended, and against the Module UID row until `OI-UPG-07` closes.

> *Struck, 2026-12-06:* ~~That no longer holds: a UID seen under two tokens now links two named owners (a tile resold, lent, or moved between a clinic's
> helmets), and a T1 tile carried to its owner's T2 says the person moved to a medical device (§5.1, the Module UID row).~~
> ~~**A. `module_ref` = a keyed hash of the UID under a device-local key (recommended).**~~ (A's costs are unchanged.)

**Q6. A fault in a part that runs for only one modality says that modality was used. Accept it?**

A stimulation driver fault, a delivery-divergence flag (slot and modality, §5.1, the delivery-divergence row), an intranasal reader fault:
each can occur only while that modality runs, so its presence says someone on the helmet uses that treatment.

- **A. Accept (recommended).** A fault is the device's condition, and predicting it, showing the prediction in the app
  and handling a claim on it are the purpose of the fleet. The notice can say so (§7). *Costs:* a prediction shown in
  the app, to whoever opens it, names the faulty part, and through it a modality; so does a claim.
- **B. Strip the part and modality.** *Costs:* the prediction and the claim no longer say what is failing.

> *Struck, 2026-12-06:* ~~**A. Accept (recommended).** A fault is the device's condition, and contacting the owner about it is the purpose of
> the link. The notice can say so (§7). *Costs:* a contact names the faulty part, and through it a modality.~~ ~~**B.** *Costs:* the prediction and the contact no longer say what is failing.~~

**Q7. The characterisation window (`NP-FW-EMMC-002` §H; `NP-MOD-ID-001` §7).**

Its consent argument is that the warranty owner's opt-in is enough *"because there is no identifiable subject: SHDR
holds no user identifier, the warranty DB (which SHDR cannot join) names the REGISTRANT"* (the schema's
`shdr_accel_characterisation` comment; `NP-MOD-ID-001` §7.5.1). From 2026-11-29 the join was allowed and the argument
failed; under Q10 A it holds again, except for a helmet under a claim while the window is open. The window carries exact
per-channel on-time, sessions per channel, `throttle_count`, the temperature bands and the per-gap impact histogram, all
activity under Q1 B.

- **A. Keep it under the owner's opt-in, with a claim's handling barred from every characterisation table, and the rows
  deleted at window close as §H already requires (recommended).** The data never meets a name, even at a claim, and is
  gone when the question it answers is answered. *Costs:* a claim on a characterised helmet is decided on the model's
  prediction (Q8), not on the window's raw evidence.
- **B. Coarsen the window's content too.** *Costs:* the window exists to validate thresholds that coarse data cannot
  validate (`OI-EMMC2-09`), so B ends its purpose.
- **C. Keep as is.** *Costs:* a claim during the window could read exact use beside the claimant's name, and the owner's
  opt-in covers other people's use. Not recommended.

> *Struck, 2026-12-06:* ~~The join is now allowed.~~ ~~**A. Keep it under the owner's opt-in, with the joining role barred from every characterisation table, and the
> rows deleted at window close as §H already requires (recommended).** The data never meets a name in practice, and is
> gone when the question it answers is answered. *Costs:* a characterised helmet cannot be contacted on the window's raw
> evidence, only on the model's prediction (Q8).~~ ~~**C. Keep as is.** Not recommended: the owner would consent for data about other people's use, linked to the owner's
> name.~~

**Q8. What does a claim's handling read, and what may a prediction returned to the helmet say?**

Under Q10 A there is no warranty-contact process: predictions go back to the helmet with its next upload and are shown
in the app (§10.2 step 5), and a name meets a fleet record only at a claim (§10.2 step 4).

- **A. A claim reads the fault and its prediction, never the usage history (recommended; §10.7 applied it to claims).**
  The fleet side writes its predictions to one table (helmet ID, part, predicted fault, model version), which the
  prediction return reads too. A claim's handling reads only that table, the claim and the registration it opened,
  never the fleet tables. A prediction, shown in the app to whoever opens it, and anything said to a claimant, names the
  part and the predicted fault and **never says how much or when the helmet was used**, because the person who sees it
  may not be the one who used it. *Costs:* support answering a claimant's question cannot quote the fleet record; a
  deeper look is a complaint investigation, a separate stated purpose (`NP-FW-EMMC-002` §A.5, which `OI-PRIV-118` (5)
  rewrites for the ruling).
- **B. A claim's handling reads the fleet tables.** *Costs:* every field ruled under Q1 is then read beside a name at
  every claim; §5 assumes it might be, so A is defence in depth, not a substitute.

> *Struck, 2026-12-06:* ~~**Q8. What does the warranty-contact process read, and what may it tell the owner?**~~
> ~~**A. It reads a verdict, not the data (recommended).** The fleet side writes its predictions to one table (token,
> part, predicted fault, model version); the joining role reads only that table and the registry, never the fleet
> tables. The message names the part and the predicted fault and **never says how much or when the helmet was used**,
> because the owner may not be the one who used it. *Costs:* support answering an owner's question cannot quote the
> fleet record from the contact role; a deeper look is a complaint investigation, a separate stated purpose under
> §A.5.~~ ~~**B. The role reads the fleet tables.** *Costs:* every field ruled under Q1 is then read beside a name; §5 assumes it
> might be, so A is defence in depth, not a substitute.~~

**Q9. What does `support_contact_ok` govern now that predicted faults are not sent as contact?**

`REQ-WARR-01` makes support contact opt-in (default `FALSE`). Its part (c), contact about a predicted warranty fault, has
no process to govern under Q10 A, and `OI-PRIV-118` (1) restates it. What is left is **NeurOne contacting the owner on its
own initiative**. A reply to the owner's own claim or request is not that, and a recall or
[field safety corrective action](../GLOSSARY.md#fsca) is a duty, not a service: the safety-notice list is filled at every
registration whatever `support_contact_ok` says, and broadcast to all of it (`REQ-WARR-09`).

- **A. `support_contact_ok` governs only contact NeurOne starts that is neither a recall or safety notice nor a reply to
  the owner's own claim or request (recommended).** A recall stays outside the opt-in, as `REQ-WARR-09` is built; Quality
  or Regulatory confirms that before T2 (the brief for `OI-PRIV-55` §4 asked the same of [FDA](../GLOSSARY.md#fda)
  correction and removal). *Costs:* none built; one requirement restated.
- **B. It also governs safety notices.** *Costs:* an owner who said no to contact is not told of a recall, which the
  principal's ruling of 2026-12-08 (notice is met by broadcast, website and app update) does not allow.

> *Struck, 2026-12-06:* ~~**Q9. Does `support_contact_ok` govern a field safety notice too?**~~ ~~`REQ-WARR-01` makes support contact opt-in (default `FALSE`), and the alignment work (§7) conditions **contact about a
> predicted warranty fault** on it. A recall or field safety corrective action is a duty, not a service, and §A.5 lists it
> as a separate purpose. **Recommended:** it is outside the opt-in, a question for Quality or Regulatory to confirm before
> T2 (the brief for `OI-PRIV-55` §4 asked the same of FDA correction and removal). Nothing is built for either.~~

## 5. Field by field (recommendations under Q1 B, Q2 A, Q3 A)

"At a claim, it says" is what the field tells whoever reads it beside the claimant's name, which is also what a breach or a
record holding the helmet ID beside a person would tell (§10.4 (2), (3)). *(2026-12-25: the column read ~~"Owner-linked, it
says"~~, read beside the registered owner's name.)* Line numbers are in `ci/shdr/shdr_fleet_schema.sql` Rev G
unless another file is named; "§5.1" is `docs/reference/data-architecture-detail.md`, whose rows are named rather than numbered.

### 5.1 The `devices` row

| Field | At a claim, it says | Recommendation | Reason | Cost |
|-------|-----------------------|----------------|--------|------|
| `warranty_token` (276) | Which registration era of a helmet the row belongs to | **Keep** | The upload's authentication and the key of a helmet era (§10.2 steps 3 and 5), no longer a link to any name. The fleet's helmet ID beside it is `OI-PRIV-118` (3) (Q11 B). *(2026-12-25; read ~~"Whose helmet"~~, ~~"The link you ruled"~~.)* | — |
| `device_model`, `hw_revision`, `factory_id`, `manufacture_date` (month) (279–289) | What was bought and when it was made | **Keep** | Product facts the registry already holds (model, serial); no use | — |
| `session_count` (292) | How many sessions the household ran, and with Q3 B per month. Flagged under WA MHMDA (`NP-PRIV-AUDIT-001`, GitHub #93) | **Remove** from the fleet; the helmet keeps it | Activity; every part that wears has its own record (§5.2 to §5.4 below) | Helmet-level exposure for survival analysis; the per-part buckets stand in |
| `usb_c_insertion_count` (293) | How often the helmet was plugged in. With no battery (`CLAUDE.md` §4.5) every use needs power, so it tracks uses closely | **Coarsen** to a bucket of the receptacle's rated cycles | The receptacle wears per insertion; its warranty question is "near the rating?" | Exact cycles to failure; the rating is not yet cited (a `UC` row with the bucket edges) |
| `supercap_cycle_count` (294) | Power-ups and [LED](../GLOSSARY.md#led) duty transients: use | **Coarsen** to a bucket of rated cycles | `power_telemetry`'s capacitance, ESR and end-of-life flag already give the condition | As above |
| `factory_reset_count` (295) | How often the helmet was wiped, usually at a change of hands | **Keep** | About owners, not use | A wipe can also follow a death or a dispute; one integer, rarely non-zero |
| `device_transferred` (298) | That the row belongs to a previous owner | **Keep**; its meaning changes | It marks an earlier era's rows, so the prediction return gives a new owner only the advice those eras feed, never their records (`OI-PRIV-105` Q5), and a claim's handling can tell the claimant's era from earlier ones. It has no setter (`OI-PRIV-55` brief §7). *(2026-12-25; read ~~"No longer a privacy de-link (the join is allowed); it still keeps an old owner's history out of the new owner's contact."~~)* | — |
| `last_seen_month` (304) | The month the helmet was last connected | **Keep** (Q3 A) | Survival analysis needs the last month a helmet was seen working (Q3). *(2026-12-25; read ~~"Warranty contact needs to know the helmet is in service"~~.)* | §4 Q3 A's residual |

### 5.2 Firmware, OTA, storage and faults

| Field | At a claim, it says | Recommendation | Reason | Cost |
|-------|-----------------------|----------------|--------|------|
| `firmware_history`: versions, `install_method`, `signature_verified` (316–319) | Which firmware runs | **Keep** | Device facts | — |
| `firmware_history.session_at_install`, `ota_events.session_at_attempt` (322, 342) | The session count at an event | **Remove**; order by a per-device install or attempt sequence | Activity | None for ordering |
| `ota_events`: versions, `outcome`, `failure_reason` (337–340) | Whether an update worked | **Keep** | Device facts | — |
| `storage_health`: `pre_eol_info`, `wear_indicator_slc`, `eol_block_flag` (1434–1437) | [eMMC](../GLOSSARY.md#emmc) wear | **Keep**, latest state | Condition | — |
| `storage_health.littlefs_block_utilisation` (1436) | How full storage is. If it covers the [UHDR](../GLOSSARY.md#uhdr) partition, it grows with what people recorded | **Remove**, or restrict to partitions that hold no UHDR | When in doubt, UHDR (`CLAUDE.md` §5.1 rule 1); not checked which partition it measures | One fill figure |
| `fault_log`: `fault_type`, `fault_source`, `fault_cleared` (1415–1417); hub `0x82` type, code, slot | A part failed | **Keep** (Q6 A) | Condition, and what a prediction and a claim are about *(2026-12-25; read ~~"and the purpose of contact"~~)* | Q6 |
| `fault_log.session_index` (1419); `0x82`'s session count (`np_session_log.c:602`) | When, in sessions | **Replace** by a per-device fault sequence | Orders faults among themselves, says nothing of sessions | Faults can no longer be placed among sessions in the fleet |

### 5.3 Sessions (firmware records; no schema table yet)

| Record | At a claim, it says | Recommendation | Reason | Cost |
|--------|-----------------------|----------------|--------|------|
| `0x86` session open, `0x80` session end (count, firmware version), `0x88` PBM counts per session | One record per session: how many sessions, and with Q3 B in which months | **Do not upload** (Q2 A); the helmet keeps them | Activity; §3's finding | Per-session sequences (Q2 A's cost) |
| `0x80.stopped_early` (§5.1, the session-end row) | How often a session on the helmet stopped early: a person's stop, a panic, a cardiac cutoff and a device fault alike | **Remove** from the fleet | Its stated purpose was usage accounting ("a stop changed the hardware's usage"), which leaves with Q1 B; a rate of stops is behaviour | None the fleet uses |
| Unclean ends (an OPEN with no END) | Power loss or [watchdog](../GLOSSARY.md#watchdog), and also a cable pull, which is the accepted safety stop | **Remove** from the fleet | A cable pull is a person's act, and the count cannot tell it from a fault | Fleet view of power-loss rates |
| `0x88`'s throttle, pre-drive refusal and drive-fault counts (`np_session_log.c:515`) | How hard PBM was driven per session | **Running totals** of drive faults only, in the latest-state record; throttle counts only in the window (Q7) | Faults are condition; throttling follows dose | Per-session diagnosis |

### 5.4 Modules, sockets and placement

| Field | At a claim, it says | Recommendation | Reason | Cost |
|-------|-----------------------|----------------|--------|------|
| `module_inventory`: socket, part type, module firmware (422–428); idle tile record `0x87` | What is fitted where | **Keep** | Configuration, not use; already ruled SHDR (F14, §5.1, the socket-lattice row) | — |
| `module_uid` in every table (426, 590, 714, 855, 946, 1053) | Links helmets to each other across helmet IDs; at a claim, reaches another helmet's history (Q5) *(2026-12-25; read ~~"Links helmets, now owners, across devices"~~)* | **`module_ref`** (Q5 A) | The Module UID row of §5.1 already holds raw UIDs back until `OI-UPG-07` | Q5 |
| `placement_index` (432, 625), `module_placement_events` (583–652), `power_cycle_index` (624) | Every insertion and removal, and the number of power-ups: how the helmet is handled and how often it is switched on. A clinic swapping tiles per patient shows its patient flow | **Do not upload** the event log (Q2 A); `NO_RESPONSE` and cluster faults become fault totals | Activity; power cycles track uses (no battery) | Event-level diagnosis of cluster faults moves to the helmet or service |
| `socket_life`: `socket_present_in_shell`, contact trend, flags, `remaining_life_bucket` (486–511) | Socket condition | **Keep** | Condition | — |
| `socket_life.socket_mate_cycles_observed` (492) | Handling | **Coarsen** to a bucket of the ≥500-cycle rating | The rating question is the warranty one; `mate_cycle_limit_flag` is its verdict | Field evidence for `OI-HEXTILE-11` is banded; exact counts go to the window |
| `socket_life.distinct_module_count`, `socket_part_type_wear.distinct_module_count` (497, 548) | How many modules a socket hosted: rotation or swapping habits | **Remove** | Activity | Rotation-versus-failure attribution; window |
| `socket_part_type_wear` (539–564): `mate_cycles`, `occupancy_session_count` per socket per kind | Sessions run with each kind of module in each socket: where on the head, how often | **Remove** from general SHDR; the question (does a kind wear sockets faster) moves to the window | Per-socket use is treatment geography (DOSE-01's reason) | Fleet-wide answer only from enrolled helmets |
| `contact_resistance_delta_per_cycle` (552) | Socket wear per kind | **Window only**, with the table | As above | As above |
| `module_life`: part type, revision, manufacture month, trends, flags, bucket (710–780) | Module condition | **Keep** (keyed by `module_ref`) | Condition. The PD-ratio slope still lacks rule 1's demonstration (F9 residual) | — |
| `module_life.module_session_count`, `module_mate_cycles_observed` (730, 742) | How much each tile was used | **Coarsen** to rated-life buckets | Activity; the trends and bucket carry the condition | Survival analysis per part is banded |
| `module_life.distinct_socket_count` (744) | How often a tile moved | **Remove** | Handling | — |
| `module_rotation_advice` (1046–1106) | Which socket a tile should leave and why: `DERATE_BALANCE` and `THERMAL_BALANCE` mark the sockets that work hardest, which is the montage; `snooze_count` and `outcome` are how a person answered a reminder | **Do not upload**; the advice stays on the helmet, and evaluating the advice model is window work (Q7) | The advice is computed on the helmet from duty, which is UHDR (schema DOSE-01 note), and its sockets carry that duty out; a person's response to reminders is behaviour | The fleet cannot tell whether rotation advice works outside enrolled helmets |
| Per-module running totals (`REQ-FWHUB-93`, §5.1, the per-module running totals row): sessions and time present, sessions and time used, per tile and per [accessory port](../GLOSSARY.md#accessory-port) | How much each tile and each accessory ([VNS](../GLOSSARY.md#vns) clip, intranasal probe, audio cup) was used; lifetime per-tile use at fixed sockets is the habitual montage | **Coarsen** the four exposure totals to rated-life buckets; **keep** the count per fault code and `detail_lost` | You ruled these SHDR on 2026-11-24 because they need no session; they still say how much each part, and so each modality, was used | The warranty-lifetime position per module is banded; exact totals stay on the helmet and go to the window |
| Per-channel on-time and sessions; `throttle_count`; temperature bands (§5.1, the Map 3 dose and emitter row) | Emitter use; total powered seconds (the bands' sum) | **Window only** (Q7 A), as now; when general consent is widened by the §7.4 review gate, bands as **shares** of powered time, never seconds | The sum of the bands is total powered time, a usage figure; the shares describe the environment | Absolute exposure in hot or humid bands |

### 5.5 Per-session telemetry tables in the schema

| Table | At a claim, it says | Recommendation | Reason | Cost |
|-------|-----------------------|----------------|--------|------|
| `pbm_module_telemetry` (848–902) | Per session, per lit socket, per wavelength | **Remove** | Already outside F1, F7, F9 and `REQ-FWHUB-48` (§6); activity | None: the idle tile record carries the slope and flags |
| `module_thermal_telemetry` (941–971) | Per session, per socket, peak scalp-side temperature | **Remove** | Already UHDR by F7 (§6) | None |
| `hub_thermal_telemetry` (981–997) | One row per session | **Latest state**: `ntc_reference_drift_flag` and the hub ageing estimate (`OI-HUB-C24`) | Condition; the per-session row is activity, and the hub [NTC](../GLOSSARY.md#ntc)'s exposure to the head is unmeasured (`OI-NVRAM-24`) | Per-session thermal history |
| `emf_shielding_telemetry` (908–923) | One row per session | **Latest state** plus a trend slope; `fabric_integrity_ok` kept | Condition (Layer 3 permanence, `CLAUDE.md` §4.3); whether a session reading depends on the head is not shown | Per-session attenuation history |
| `power_telemetry` (1118–1139) | Per session: the charger's power level (home charger or power bank, so where the helmet is used), fan speed | **Latest state**: [supercap](../GLOSSARY.md#supercapacitor) capacitance, ESR, end-of-life flag, fan fault, PD negotiation failures as a running total, the lowest PD level seen | Condition; per-session PD level is circumstance of use | Per-session power history |
| `calibration_history` (1192–1205) | Coefficient values; `AUTO` rows per session; `session_at_cal` | **Latest coefficient per key**, `cal_type` kept, `session_at_cal` removed | Condition. Any coefficient an `AUTO` calibration fits on the head needs rule 1's demonstration first | Coefficient history |
| `eeg_impedance_trend` (1212–1224) | Per session, per electrode, through the wearer's scalp | **`replacement_flag` only**, latest state; the slope stays on the helmet | Activity per session; and the impedance runs through the wearer, the reasoning that made the stimulation contact check UHDR (`OI-PRIV-40`). The device-only test through a known load (`OI-FWHUB-36`) is the clean source | The fleet's electrode-wear slope |

### 5.6 Consumables, accessories, IRLT, accelerometer, research

| Field | At a claim, it says | Recommendation | Reason | Cost |
|-------|-----------------------|----------------|--------|------|
| `consumable_counts` (1146–1167): electrode tips, VNS pads, intranasal sleeves, audio cups and meshes | How often the household uses VNS, intranasal PBM and audio | **Remove** from the fleet | Per-modality use is the clearest failure of the test; replacement prompts run on the helmet and app (`CLAUDE.md` §2.3) and need nothing from the fleet | Fleet consumable-life distributions (window); any sales use of the counts, which would be a new purpose anyway |
| `accessory_auth_log` (1174–1185) and the `0x83` event per insertion | Each insertion; the intranasal probe is inserted once per intranasal session, so the count of passes is that modality's use. The schema's `session_index` is already against `REQ-NASAL-16` (§6) | **Do not upload** the events; a **latest-state verdict per accessory port**, written for every port whether or not anything was inserted | Your 2026-11-23 ruling accepted the event because insertion time is not use time; the count of insertions is still use. A record only for ports in use would leak the predicate (`CLAUDE.md` §5.1 rule 2), hence every port | Counterfeit-sleeve counts per helmet |
| `irlt_telemetry` (1388–1401): `irlt_session_count`; `irlt_enabled` | How often retinal [NIR](../GLOSSARY.md#nir) therapy ran; whether it is on | **Remove** the count; **keep** `regulatory_cleared` (a build flag); `irlt_enabled` **removed** unless shown to be a hardware or build fact | Per-modality use. Nothing in the documents says what sets `irlt_enabled` (searched 2026-12-06) | — |
| `shdr_accel_records` (1256–1271) | One row per between-session gap: the gap count is the session count; drop counts by aggregate (`OI-EMMC2-11`) | **One upserted row**: `drop_detected` and `maintenance_alert` as latest state | Activity per gap; also closes `OI-EMMC2-11` outside the window | Per-gap sequence outside the window |
| `shdr_accel_characterisation` (1339–1373) | Per gap, within the window | **Q7** | — | — |
| `anonymization_failed` (ruled allowed, §5.1, the study audit trail row; in no table) | That a research extract ran on the helmet: someone in the household takes part in research | **Never add** | It can be true only when a study ran, so its presence leaks participation, which §5.1, the study audit trail row already keeps out of SHDR | None |
| `CHAR_WINDOW` (§5.1, the `CHAR_WINDOW` row), `NVSTATE` fault slot (the `NVSTATE` row), [fault-latch](../GLOSSARY.md#fault-latch) `{status, count}` (the fault-latch row) | Enrolment state; device faults | **Keep** | The owner's own choice; condition | — |

## 6. Already outside an existing ruling, whatever is decided here

The schema predates the firmware rulings of 2026-09-27 onward. These need no new ruling. *Updated 2026-12-25: the schema
revision of that day (Rev H, `ci/shdr/shdr_fleet_schema.sql`) does what needs no answer from this brief, and says what it
leaves.*

- **Done in Rev H:** `pbm_module_telemetry` and `module_thermal_telemetry`, which held per-session, per-socket values
  that F1, F7, F9 and `REQ-FWHUB-48` put in UHDR or keep out of session data (§5.1, the socket-lattice row), are removed,
  and `ci/test_shdr_schema.py` refuses them back (`LATTICE-01`).
- **Done in Rev H:** `accessory_auth_log.session_index`, against `REQ-NASAL-16` (§5.1, the accessory authentication row),
  is removed, and the gate refuses a session counter in that table (`AUTH-01`).
- **Done in Rev H:** the schema header's rule 3, its `OI-EMMC2-08` mitigation text, the module identity layer's comment
  and the warranty schema's header no longer describe a join, prohibited or allowed: they say the fleet and the registry
  are to share no link at all (Q10 A), that a claim links one helmet, and that nothing of it is built (`OI-PRIV-118`).
- **Not done in Rev H, because it waited on Q5** (*done in revision I the same day, after Q5 A: §11.5*): `module_uid` in `module_inventory`, `module_placement_events`, `module_life` and
  `module_rotation_advice`, against the Module UID row of §5.1 (no module UID uploaded until `OI-UPG-07`). Removing the
  column without a replacement leaves `module_life` and the placement log with no key for a module; the replacement is
  Q5's (`module_ref`, or none). Meanwhile no module UID is uploaded, because the hub's fleet record writes none of these
  tables (`NP-FW-HUB-001` §6.12).
- **Not done, because it waits on Q2 and Q4:** no table holds the per-module running totals or the session-end record
  the firmware writes.
- **Left to `OI-PRIV-118` (3):** the fleet's helmet-ID column (Q11 B's unprinted ID). The schema still keys every table on
  `warranty_token` and holds no helmet ID.

*The text of 2026-12-06, replaced:*

> ~~The schema predates the firmware rulings of 2026-09-27 onward and has not been brought into line. These need no new
> ruling, only the rebuild in §7:~~
>
> - ~~`pbm_module_telemetry` and `module_thermal_telemetry` hold per-session, per-socket values that F1, F7, F9 and
>   `REQ-FWHUB-48` put in UHDR or keep out of session data (§5.1, the socket-lattice row).~~
> - ~~`module_uid` columns in six tables, against the Module UID row of §5.1 (no module UID uploaded until `OI-UPG-07`).~~
> - ~~`accessory_auth_log.session_index`, against `REQ-NASAL-16` (§5.1, the accessory authentication row).~~
> - ~~No table holds the per-module running totals or the session-end record the firmware writes.~~
> - ~~The schema header's rule 3 and `OI-EMMC2-08` mitigation text, and the warranty schema's header, still describe a
>   prohibited join (`ci/shdr/shdr_fleet_schema.sql:143`–`:172`, `:229`–`:232`, `:386`–`:393`; `ci/warranty/warranty_registration_schema.sql:5`).~~

## 7. What is done now, and what follows a ruling

*Revised 2026-12-25; the text of 2026-12-06 follows, struck.*

**Done 2026-12-06, under the ruling of 2026-11-29 that Q10 A withdrew.** The owner notice (`WARRANTY_FLEET_BODY`,
`WARRANTY_FLEET_NOTICE_BODY`, all eleven locales) was changed to say that NeurOne can match a report to the
[warranty registration](../GLOSSARY.md#warranty-registration) and may contact the registered owner about a fault it
predicts; `REQ-SW03-23` and `NP-INFRA-001` §3.2, §3.3 and §3.3a say the same; `NP-INFRA-001` §3.3d records the
warranty-contact process; and `REQ-WARR-01` (c) conditions that contact on `support_contact_ok`. Each now describes a link
that is not to exist. Carrying the ruling into them is `OI-PRIV-118` (1), (4) and (5), not this brief: the notice is to
say that NeurOne cannot tell whose helmet a report comes from unless the owner makes a claim (§10.3), and *"It does not
say who uses the helmet"* stays true either way.

**Done 2026-12-25:** the schema revision of §6, which needs no ruling here.

**After the ruling on Q1 to Q9:** each field's ruling and reason in §5.1 of `data-architecture-detail.md`; a schema
revision that rebuilds the tables to §5, with `ci/test_shdr_schema.py` checks for the shapes (no `session_index`,
`power_cycle_index` or child month anchor; latest-state tables unique per helmet); the module key Q5 chooses; the hub's
SHDR records and fleet record to Q2's shape; `UC` rows for the bucket edges once chosen (Q4); and `OI-EMMC2-08`,
`OI-EMMC2-11` closed or re-scoped by Q5 and §5.6. The predictions table of Q8 A is built with the prediction return
(`OI-PRIV-118` (4)), and the restated `REQ-WARR-01` (c) follows Q9 (`OI-PRIV-118` (1)).

*The text of 2026-12-06, replaced:*

> ~~**Done in the change that adds this brief (it follows a ruling already made):**~~
>
> - ~~The owner notice (`WARRANTY_FLEET_BODY`, `WARRANTY_FLEET_NOTICE_BODY`, all eleven locales, English until translated)
>   now says that NeurOne can match the report to the warranty registration and may use it to contact the registered
>   owner about a fault it predicts, if the owner agreed to be contacted. The sentence *"It holds nothing about any person
>   who uses it"* is replaced by *"It does not say who uses the helmet"*, which is true today; the stronger sentence can
>   return once §5's rulings are built.~~
> - ~~`REQ-SW03-23` (`NP-SW-001`) and `NP-INFRA-001` §3.2, §3.3 and §3.3a say the same; `NP-INFRA-001` §3.3d records the
>   warranty-contact process as designed, not built: outside the ingest, under the §A.5 role, and only for a
>   registration whose `support_contact_ok` is `TRUE`.~~
> - ~~`REQ-WARR-01` (c): contact about a predicted fault only when `support_contact_ok` is `TRUE`. **Nothing conditioned
>   contact on it before:** no contact process exists anywhere in the repository, and the column was checked only for
>   its default (searched 2026-12-06).~~
>
> ~~**After the ruling:** each field's ruling and reason in §5.1 of `data-architecture-detail.md`; a schema revision (H)
> that rebuilds the tables to §5 and §6, with `ci/test_shdr_schema.py` checks for the shapes (no `session_index`,
> `power_cycle_index` or child month anchor; latest-state tables unique per device); the hub's SHDR records to Q2's
> shape; `UC` rows for the bucket edges; the notice's stronger sentence; and `OI-EMMC2-08`, `OI-EMMC2-11` closed or
> re-scoped by Q5 and §5.6.~~

## 8. Assumed, and not checked

- **Nothing is stored yet.** No fleet record exists anywhere (schema Rev D to H), so every recommendation is a design
  change, not a migration.
- **The predictive-maintenance models are not built** (§5.2 of `data-architecture-detail.md`). The costs above are
  what the models would lose, judged from their documented inputs, not measured.
- **Nothing of Q10 A is built** (`OI-PRIV-118`): the commitment, the claim, the prediction return and the unprinted
  helmet ID are designs. The costs above assume they work as §10.2 describes.
- **Rated lives are not all cited.** The socket's ≥500 cycles is (`NP-HW-HEXTILE-001`); the [USB-C](../GLOSSARY.md#usb-c) receptacle's and the
  supercapacitor's are not.
- **Counsel's open questions.** `NP-PRIV-AUDIT-001` asks counsel whether SHDR usage counts are consumer health data
  under Washington's My Health My Data Act, and the update of 2026-07-10 already applies its protections to everyone.
  Q1 B with §5 removes or coarsens every count the audit names, so counsel's answer then bears on far less. `OI-PRIV-102`
  S2 asks whether a registered helmet's SHDR is personal data for NeurOne while it cannot be matched to the owner.
- **Whether the hub's SHDR upload carries anything not listed here.** The tags in `np_session_log.h`, the running totals
  and the fleet record (`np_shdr_record.c`) were read; the upload path itself (`NP-FW-HUB-001` §2) was not traced byte
  by byte.

## 9. What I need back

*Revised 2026-12-25; Q10 and Q11 are answered (§10.7), and Q1, Q4 and Q4a (§11).*

- *Answered 2026-12-25 (§11.5):* each of Q2, Q3 and Q5 to Q9, and each §5 row §11.3 lists. Still needed: Quality's or
  Regulatory's confirmation of Q9's recall reading. Q9 also needs Quality or Regulatory to confirm that a recall
  stays outside the opt-in.
- For §5, "accepted" or the rows you rule differently, with the ruling.
- A sentence of rationale, for the per-field record.
- Anything that would reopen it (for example a regulator requiring exposure figures for a T2 post-market surveillance
  plan that a bucket cannot meet).
- Your name, role and the date.

> *Struck, 2026-12-24:* ~~An answer to Q10 and Q11 (§10.6), then to Q1 to Q9, read with §10 if Q10 is A.~~

## 10. Added 2026-12-24: a proposal that removes the standing link (Q10, Q11)

*Raised by the user in chat on 2026-12-24 and written up here at their request. It is a proposal, not a ruling: nothing
in the repository acts on it.*

### 10.1 The proposal

SHDR stays linked to the helmet alone. The [warranty registration](../GLOSSARY.md#warranty-registration) holds something that ties it to that one helmet,
but that NeurOne cannot use to find the helmet. Only when the owner makes a claim do they supply the missing piece, and
only then does NeurOne link the claim to that helmet's fleet record. **If adopted, no role reads a fleet record beside a
name, except for a helmet whose owner has made a claim.** That is the condition under which every SHDR field was first
accepted (§2), so most of the weight §2 and §2a put on Q1 to Q7 goes.

**It needs no zero-knowledge proof.** A commitment (a hash of the helmet's ID and a long random secret) does what is
asked: the registry can check it once the secret is shown, and learns nothing from it before. Zero-knowledge tools and
anonymous credentials (for example RSA blind signatures, [RFC 9474](../GLOSSARY.md#rfc-9474)) could let an owner prove a helmet is under warranty
without saying which registration is theirs. A claim names the owner anyway, for contact and shipping, so they would add
cryptographic code to build and review (`CLAUDE.md` §22) and buy nothing here.

### 10.2 How it would work

1. **Registration.** The owner's app draws a 256-bit secret `r` from the platform's secure random source and keeps it in
   the owner's sealed store (`REQ-SHDR-10`; `docs/reference/consent-engine.md` §6.0) and its backup. It sends the
   registry the owner's contact details, the warranty terms (model, tier, market, purchase date), the owner's public key
   (already a field, `REQ-WARR-12` (a)) and `c = SHA-256("np-warranty-v1" ‖ helmet ID ‖ r)`. **The registry stores `c`
   and keeps neither the serial number nor the warranty token.** The secret must be long: serial numbers are few enough
   to try every one, so a hash of the serial alone would be reversed in seconds.
2. **Transfer, without the serial.** The helmet keeps a second secret `e` for its current registration, and the registry
   stores `SHA-256(e)`. A later registration made with that helmet presents `e`, and the registry marks the earlier
   registration transferred and removes its owner (`REQ-WARR-07`, `REQ-WARR-08`) without learning which helmet it was.
   A factory reset that loses `e` leaves the earlier registration in place until its own retention date. It cannot be
   claimed without the helmet (step 4), so it gives the earlier owner nothing.
3. **Fleet records unchanged.** The helmet's records carry its ID and warranty token, signed with its own key
   (`OI-PRIV-105` Q3), and the fleet joins a helmet's history by it, with no flow from the registry.
4. **A claim.** The owner's app sends the [helmet ID](../GLOSSARY.md#helmet-id) and `r`, signed with the owner's key. NeurOne recomputes `c` and
   finds the registration. A helmet that still works also signs a fresh challenge with its own key (the key of
   `OI-PRIV-106` (4)); a helmet sent in for repair is checked by hand. The link a claim makes is kept in the claim
   record, and the claim's handling reads the fault and its prediction, never the usage history (Q8 A, applied to
   claims).
5. **Predicted faults reach the owner from the helmet's side.** The fleet writes its predictions against the helmet's
   token. When the app next uploads, the fleet returns that helmet's predictions on the same encrypted exchange, authenticated by the
   token the upload already carries (`X-NP-Device-Token`, `NP-INFRA-001` §3.3; `CLAUDE.md` §23), and the app shows them; the owner decides whether to claim. This replaces the
   warranty-contact process of `NP-INFRA-001` §3.3d. The advice and reminders an earlier era feeds (`OI-PRIV-105`)
   reach a new owner the same way.

### 10.3 What it fixes

- **No standing join.** A breach of either database, an insider, or a demand for the whole fleet cannot join fleet
  records to names. The fields of §5 return to the position they were accepted in, except for a helmet under a claim.
- **The personal-data question gets smaller.** `OI-PRIV-102` records that while a helmet is registered its SHDR is the
  owner's personal data, because since `OI-PRIV-55` it can be matched to the registration. Under the proposal NeurOne
  cannot match it without the owner's secret. Whether that makes it not personal data for NeurOne, in each launch market,
  is counsel's to say (`OI-PRIV-102`); nothing may claim it before.
- **Recalls are unaffected.** The safety-notice list names no helmet (`REQ-WARR-09`), and the app checks a recall
  against the helmet itself (`REQ-WARR-10`). Neither uses the link.
- **The owner notice can say more.** *"It does not say who uses the helmet"* (§7) could become: NeurOne cannot tell whose
  helmet a report comes from unless the owner makes a claim.
- **Q9 narrows.** A predicted fault is shown in the app, not sent to the owner, so `support_contact_ok` no longer gates
  it; the opt-in then covers only NeurOne contacting the owner.

### 10.4 What it does not fix

1. **A claim still links the helmet's whole history to the claimant.** Q8 A is still needed, and so are Q2 (no
   per-session or per-event record leaves the helmet) and Q4 (counts coarsened): the fleet keeps a per-helmet usage
   diary whether or not it is linked, and a claim exposes it.
2. **The printed serial is a weak pseudonym** (Q11). Since `OI-PRIV-105` the serial is the fleet's helmet ID, and it is
   on the label. Any NeurOne record that holds a serial beside a person rejoins the two without the commitment: orders
   from NeurOne's own store if fulfilment records the serial, support tickets, repair intake, injury reports, a claim
   under legal hold (`OI-PRIV-102` lists the last ones). A retailer's sale record does the same for anyone who holds it.
3. **Metadata can link registration to upload.** Registration and the first upload come from the same app, often in the
   same minutes and from the same network address. The fleet edge removes forwarded client addresses from its logs
   and its upstream requests (`NP-PRIV-ANALYSIS-005` F1), but it still sees each connection's address. The two would need separate hosts with no shared logs, and the
   first upload not sent in the session that registers. Neither is designed.

### 10.5 What it reverses, and what it costs

- **`OI-PRIV-55`** (the join allowed and wanted, for warranty contact). Replaced by step 5. Lost: reaching, by email or
  phone, an owner who ignores the app. A helmet whose app never connects sends no SHDR, so there is nothing to predict
  from in that case.
- **`OI-PRIV-101`.** *"Linked to its next registration"* becomes *"linked to no registration"*. `REQ-WARR-08`'s erasure
  of the record tying the serial to the owner has no serial to erase; it still removes the owner.
- **`REQ-WARR-07`, `REQ-WARR-12` and the registry schema.** Transfer is detected by `e`, not by the serial
  (`warranty_registrations.serial_number`); `warranty_token` and `serial_number` leave the registry, a registration
  carries `c` and `SHA-256(e)`, and `ci/test_warranty_nojoin.py` checks that the registry holds neither the token nor
  the serial. The registry is built (`infra/warranty/registry`) but holds no registrations, and no fleet record exists
  (§8), so this is a design change, not a migration.
- **A lost secret.** An owner whose phone and backup are both gone cannot open `c`. They prove the purchase instead (a
  receipt with the serial), which discloses no more than the claim itself.
- **Registrations NeurOne cannot check.** Anyone can register a commitment for a serial read off a label. It gives them
  nothing, because a claim needs `r` and the helmet. Two live commitments for one helmet are found when a claim names it.
- **To build:** the helmet's own key (`OI-PRIV-106` (4), already needed), the commitment code in [Rust](../GLOSSARY.md#rust) in
  `common/npps-core` (`CLAUDE.md` §22), the registry schema and service, the app's registration, claim and prediction
  screens, and the fleet's prediction return.

### 10.6 Questions

**Q10. Remove the standing link between the fleet and the registry?**

- **A. Yes (recommended).** §10.2 as written, with Q2 A, Q4 and Q8 A kept as §4 recommends; Q1's test still applies,
  for claims. `OI-PRIV-55`'s join and the §3.3d contact process are withdrawn.
- **B. No.** The join stays as ruled on 2026-11-29, and Q1 to Q9 are answered as they stand.

**Q11. Under Q10 A, which helmet ID does the fleet key on?**

- **A. The printed serial, with a rule** that no NeurOne system records a serial beside a person except a claim record.
  Keeps `OI-PRIV-105` as ruled. *Costs:* the rule must reach store fulfilment, support and repair, and nothing can stop
  a retailer's record.
- **B. An ID the helmet holds and does not print (recommended):** random, written once at manufacture, kept across a
  factory reset, and never on the label or the box. The app reads it from the helmet for a claim, and repair reads it
  from a returned helmet. Recalls still name serials, because the app checks the helmet itself. *Costs:* reopens
  `OI-PRIV-105` Q1; one more value written at manufacture (beside the one-time tier record of `REQ-UPG-02`).

If you answer Q10 A, §9 needs Q1 to Q9 read with it: Q1 for what a claim may expose, Q3 and Q8 for claims rather than
contact, and Q9 for contact only.

### 10.7 Ruling on Q10 and Q11 (the user, 2026-12-24)

**Q10: A.** The standing link between the fleet and the warranty registry is removed, as §10.2 describes: the registry
holds a commitment to the helmet that only the owner's secret opens, at a claim; transfer is detected by a secret the
helmet keeps; predicted faults go back to the helmet and are shown in the app. The join `OI-PRIV-55` allowed for warranty
contact, and the contact process of `NP-INFRA-001` §3.3d, are withdrawn. Q2 A, Q4 and Q8 A stand as recommended, Q8 A
applied to claims.

**Q11: B.** The fleet keys a helmet's history on an ID the helmet holds and does not print: random, written once at
manufacture, kept across a factory reset, never on the label or the box. This replaces the printed serial as the fleet's
helmet ID (`OI-PRIV-105` Q1, option A, ruled 2026-12-09). Recalls still name serials.

**Rationale:** as recommended, §10.3 and §10.6. Given in chat; no further reason stated. **Reopens if** counsel finds
that a market requires NeurOne to reach a registered owner without the owner's app (for example a recall duty the
website, the safety-notice list and the app's own check do not meet), or the build (`OI-PRIV-118`) finds a step of
§10.2 that cannot be made to work.

**What it does not yet change.** Nothing is built. The built registry (`infra/warranty/registry`), its schema and
`REQ-WARR-01` (c), `REQ-WARR-07`, `REQ-WARR-08` and `REQ-WARR-12` still store the serial and the token; `NP-FW-EMMC-002`
§A, `NP-INFRA-001` §3.2, §3.3, §3.3a and §3.3d, `REQ-SW03-23` and the owner notice in all eleven locales still describe
the link. Each is listed in `OI-PRIV-118`, which carries the ruling into them, and the questions the ruling leaves
open there: how the fleet knows a report comes from a registered helmet when it cannot see the registration (§10.1's
blind signatures would answer that one), what the service depot's look-up and swap use in place of the serial
(`OI-SVC-10`), and how `OI-PRIV-85` S2 is worded for counsel.

## 11. Ruling on Q1 and Q4 (the user, 2026-12-25)

### 11.1 The ruling

**Q1: D.** A fleet field fails the test only if it can be tied unequivocally to one person. People lend helmets, families
share one account, and people in one household use each other's accounts by mistake, so no data, even from one login, can
be trusted to come from one person, and it would be surprising to find any field that can be. So **no fleet field is to be
assumed to be one person's.**

**Q4: as recommended (A).** A count of use whose wear is already measured as condition elsewhere is removed from the
fleet, and every other count of use is coarsened **on the helmet** into a few buckets of the part's rated life. Exact
counts stay on the helmet. **The bucket sizes are chosen after an initial set of data has been collected** (the user,
earlier the same day), so no edge is set now.

**Q4a: A.** Until the buckets are set, exact counts reach the fleet only from helmets enrolled in the characterisation
window (`NP-FW-EMMC-002` §H, `NP-MOD-ID-001` §7), under the owner's opt-in, and are deleted when the window closes; every
other helmet sends no count. *Read as part of "Q4: recommendation accepted", since Q4a sits under Q4 and its
recommendation is A; say if that reading is wrong.*

**Rationale:** Q1, the user's message of 2026-12-25 (§4, Q1 D). Q4 and Q4a, as recommended. Given in chat; no further
reason stated. **Reopens:** Q1, if counsel finds that in a launch market data about a shared helmet is the personal data
of the people it reasonably relates to whatever the attribution (`OI-PRIV-102`), or that WA MHMDA treats inferred use as
consumer health data (`NP-PRIV-AUDIT-001`); Q4a, if the window's cohort cannot supply data enough to choose the buckets.

### 11.2 How the two rulings fit

§4's Q1 D said D "would answer Q2 B and Q4 keep". Q4 was ruled on its own, so it is not answered by D: counts of use
are removed or coarsened whatever D allows. D decides how the test is read for every field Q4 does not cover.

### 11.3 What is still open

- **Q2, Q3, Q5, Q6, Q7, Q8 and Q9**, unchanged. Under D, §5's reason "activity" no longer removes a field by itself, so
  the recommendations that rest only on it (Q2 A, Q3 A) need your answer under D, not under B.
- **The §5 rows recommended "remove" or "do not upload" whose reason is Q1 B's "activity", not Q4.** Under D that reason
  is gone, so each needs a ruling: `socket_life.distinct_module_count` and `socket_part_type_wear.distinct_module_count`;
  `module_life.distinct_socket_count`; `socket_part_type_wear` and its `contact_resistance_delta_per_cycle`;
  `0x80.stopped_early` and the unclean-end count; the `module_placement_events` log; `module_rotation_advice`;
  `consumable_counts`; `irlt_telemetry.irlt_session_count`; the `accessory_auth_log` events; the per-session telemetry
  rows of §5.5 (`hub_thermal_telemetry`, `emf_shielding_telemetry`, `power_telemetry`, `calibration_history`,
  `eeg_impedance_trend`); and `shdr_accel_records`. The rows that rest on another ruling, or on `CLAUDE.md` §5.1's rule 1
  (`storage_health.littlefs_block_utilisation`, `anonymization_failed`), are unchanged by D.

### 11.4 What it changes, and what is not built

Recorded per field in `docs/reference/data-architecture-detail.md` §5.1 (the fleet count rulings). **Q4 by field:**
removed from the fleet, `devices.session_count`; coarsened on the helmet, `devices.usb_c_insertion_count`,
`devices.supercap_cycle_count`, `socket_life.socket_mate_cycles_observed`, `module_life.module_session_count`,
`module_life.module_mate_cycles_observed`, and the four exposure totals of the per-module running totals (sessions and
time present, sessions and time used).

**Nothing is built, and the build is `OI-PRIV-123`.** The hub's fleet record (`NP-FW-HUB-001` §6.12) sends
`devices.session_count` and `devices.usb_c_insertion_count` exactly today, and the ingest orders and deduplicates a
helmet's uploads by that pair (`REQ-SHDR-14` (d)), so removing one and coarsening the other needs a new per-helmet upload
sequence that is not a count of use. The registered tables that would carry the window's exact counts, and the buckets
themselves, do not exist. No hub has sent a record, so nothing already in the fleet is affected.

*Updated 2026-12-31 (`OI-PRIV-125`, the user):* `supercap_cycle_count` gets no bucket, and the edges for parts that last
come from the rated life, not from the window's data (`oi-priv-125-rated-life-buckets.md` §5).

### 11.5 Ruling on everything else (the user, 2026-12-25)

*Given in chat as "Accept all recommended", in answer to the questions as restated that day (Q2, Q3, Q5 to Q9 read under
Q1 D and Q4, and three groups of the §11.3 rows, R1 to R3).* Every recommendation is accepted:

- **Q2: A.** No per-session or per-event record leaves the helmet; the upload carries a latest-state snapshot. Under Q4
  this follows almost directly: one record per session would let the fleet count sessions exactly.
- **Q3: A.** Only `devices.last_seen_month` stays as a month anchor, overwritten at each upload, for survival analysis;
  every child table's month anchor goes.
- **Q5: A.** Modules are identified in the fleet by `module_ref`, a keyed hash of the UID under a key one helmet holds
  (per helmet, not per owner's group); the raw UID never reaches the fleet.
- **Q6: A.** A fault that reveals a modality is kept.
- **Q7: A.** The characterisation window stays under the owner's opt-in, a claim's handling is barred from every
  characterisation table, and the rows are deleted at window close. It now also carries Q4a's exact counts.
- **Q8: A.** A claim's handling reads only the predictions table, the claim and the registration it opened, never the
  fleet tables; a prediction shown in the app, and anything said to a claimant, never says how much or when the helmet
  was used.
- **Q9: A.** `support_contact_ok` governs only contact NeurOne starts that is neither a recall or safety notice nor a reply
  to the owner's own claim or request. **Quality or Regulatory is still asked to confirm** that a recall stays outside it
  (the one question left in this brief).
- **R1, the other counts of use (Q4's rule):** `socket_life.distinct_module_count`,
  `socket_part_type_wear.distinct_module_count` and `module_life.distinct_socket_count` → **removed** (their wear is
  measured by the mating-cycle counts); `consumable_counts` and `irlt_telemetry.irlt_session_count` → **coarsened on the
  helmet**, exact only from window helmets until the buckets are set (Q4a). *This replaces §5.6's "remove" for those two,
  which rested on Q1 B.*
- **R2, the event and per-session logs:** follow Q2 A, as §5 lists them: the placement log, the accessory authentication
  events (a latest-state verdict for every accessory port), `0x80.stopped_early` and the unclean-end count (not
  uploaded), the per-session telemetry tables of §5.5 (latest state as each row says), and `shdr_accel_records` (one
  upserted row).
- **R3:** `module_rotation_advice` is not uploaded, and `socket_part_type_wear` with its
  `contact_resistance_delta_per_cycle` is window only, as §5 recommends. Their reason is not Q1 B's "activity" but
  treatment geography (the schema's `DOSE-01`: per-socket duty and use give the montage, which implies the indication),
  which Q1 D does not reach; §11.3 listed them in error.
- **Every other §5 row** is ruled as §5 recommends.

**Rationale:** as recommended (§4, §5, §11.3), given in chat; no further reason stated. **Reopens:** as §11.1 says for
Q1 and Q4a; Q9 if Quality or Regulatory does not confirm; Q5's per-helmet key if `NP-MOD-ID-001` MODID-2 (a key per
owner's group) is adopted, which would need this ruling revisited.

**What it changes, and what is not built.** Recorded per field in `docs/reference/data-architecture-detail.md` §5.1 (the
fleet field rulings). *Updated 2026-12-25, the same day:* the fleet schema is rebuilt to the rulings (revision I, with
`REQ-SHDR-24` and its gate checks), and the hub's fleet record carries the `devices` row alone. The user then chose
the upload order (a content-change sequence, `record_seq`; schema revision J), so no count of use reaches the fleet.
What is left (the window's tables, the buckets, the hub's `module_ref`, the predictions table) is `OI-PRIV-123`.
*Earlier the same day it read:* ~~Nothing is built: the schema still holds Rev H's tables, the hub writes per-session
records to its SHDR log, and no `module_ref`, predictions table or window table exists.~~ **Building the rulings is `OI-PRIV-123`**,
widened the same day from Q4 to every ruling here: a schema revision to the latest-state shapes, the hub's records and
fleet record, the ingest's upload sequence, the window's tables, and the predictions table (with the prediction return,
`OI-PRIV-118` (4)).


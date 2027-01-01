# Question for the principal: OI-PRIV-105, how the fleet knows one helmet across warranty tokens

**Status:** ANSWERED 2026-12-09 by [the principal](../GLOSSARY.md#the-principal): Q1 **A**, the helmet reports its serial number; Q2 moot under A; Q3 to Q5
as recommended (§9). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1345](https://github.com/stevehickman/NeuroPulse/issues/1345). The ruling this follows, `OI-PRIV-101`, was made in chat
and carried by PR #1313; PR #1318 raised this item.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-105` in `docs/status/pending-decisions.md`). Drafted 2026-12-09.

**To:** the principal, with the Privacy Lead (Q3 to Q5) and Firmware (the costs in §5). Counsel is asked nothing here;
§7 says where this touches counsel's open question (`OI-PRIV-102`).

**Response needed:** an option for Q1, answers to Q2 to Q5, a short rationale, anything that would reopen it, and your
name, role and the date. The answer is then recorded in `NP-FW-EMMC-002` §A.6 and `docs/reference/data-architecture-detail.md`
§5.1 and §5.2, and `OI-PRIV-103` (4) can be built.

Every factual claim below is marked **(checked: source)**, read on `main` at `8d45436c` on 2026-12-09, or **(assumed)**.

## 1. The question

On 2026-12-08 you ruled (`OI-PRIV-101`, item 4) that ending a registration erases the registry's record tying the
helmet's serial number to the owner, that "the [SHDR](../GLOSSARY.md#shdr) keeps the serial number and becomes the helmet's history", and that a
later registration of the helmet is linked to that history. `docs/reference/data-architecture-detail.md` §5.2 now says the
SHDR "stays, keyed by the helmet's serial number and [warranty token](../GLOSSARY.md#warranty-token)" and that "the history follows the helmet"
(checked: §5.2, lines 98 and 99).

The [fleet database](../GLOSSARY.md#fleet-database) cannot do that today. It holds no serial number, and every table is keyed by the warranty token, which a
factory reset replaces. So a resold helmet's history sits under its old token and nothing in the fleet says the new token is
the same helmet.

Plain form: **what should the fleet hold so that it can tell that two warranty tokens belong to one helmet?**

- **Q1.** Which option in §5: A (the helmet reports its serial), B (the registry tells the fleet), or C (the helmet
  reports a random identifier of its own)? D and E are listed and not recommended.
- **Q2.** Your ruling says the link is made "by its serial number". Is the serial number itself required, or is it the
  means to the end that the history follows the helmet? This decides only whether C is open to you.
- **Q3.** Must the fleet trust a link only when the record carrying it is signed by the helmet's own key, the key
  `REQ-WARR-10` (d) already needs for the recall record (`OI-PRIV-106` (2))? Until that key exists, no link would be made.
- **Q4.** The fleet was built to *lose* the link at a reset: `devices.device_transferred` and `NP-FW-EMMC-002` §A.6 exist
  to make a reset helmet a new identity, and `OI-EMMC2-08` is open because module [UIDs](../GLOSSARY.md#uid) would re-link it. Your ruling
  reverses that for resale. May the schema and `OI-EMMC2-08` now say so, so that `OI-EMMC2-08` keeps only the links your
  ruling did not address (a clinic's pooled modules joining its helmets, and a module carried from a [T1](../GLOSSARY.md#t1) to its owner's [T2](../GLOSSARY.md#t2))?
- **Q5.** What does a new owner see of the helmet's earlier eras: only the advice and reminders computed from them, or the
  earlier records too?

## 2. What is known

| # | Fact | Mark |
|---|------|------|
| 1 | Every fleet table is keyed by `warranty_token`; `devices` has it as its primary key and the other 22 tables reference it. No column holds a serial number | checked: `ci/shdr/shdr_fleet_schema.sql` (`devices`, lines 273 to 305; `REFERENCES devices(warranty_token)` throughout) |
| 2 | A factory reset zeroes the SHDR and Config partitions and mints a new token (R-6, R-7, R-9). The new token is not pre-registered | checked: `NP-FW-EMMC-002` §A.6, §B.3 |
| 3 | The reset also restarts what the SHDR partition held, so the helmet's lifetime counters (sessions at least) start again from zero under the new token | checked for the session count (`NP-FW-NVRAM-001`, the Rev 9 note: "completing a reset erases all three partitions", before `np_session_count_load()`); assumed for `usb_c_insertion_count` and `supercap_cycle_count` |
| 4 | The device serial lives in Config today and is moving to a write-protected factory region no reset touches. The region is decided and not specified | checked: `NP-FW-EMMC-002` §B.3 Rev 42 callout; `OI-RESET-07` |
| 5 | The SHDR record the hub stages and the phone uploads has no defined wire format; the ingest refuses every record (`503`) until it has one | checked: `OI-FLEET-02`; `infra/fleet/ingest/src/lib.rs` header |
| 6 | The ingest writes the header's token into every row; the record itself carries no token | checked: `infra/fleet/ingest/src/lib.rs` (`RecordParser`); `OI-FLEET-02` |
| 7 | No SHDR record exists anywhere in the programme, so no fleet data needs migrating and no shipped helmet is affected | checked: schema Rev D and Rev G comments; fact 5 (nothing can be ingested) |
| 8 | `REQ-SHDR-02`: "The record is linked to the device by an opaque warranty token and to nothing else"; the only identity in the request is the token | checked: `docs/reference/data-architecture-detail.md` §5.3 table |
| 9 | `CLAUDE.md` §5.1 lets SHDR be linked to a "device ID + opaque [TRNG](../GLOSSARY.md#trng) warranty token only" | checked: `CLAUDE.md` §5.1 |
| 10 | The registry keeps `serial_number` with each token. A registration for a serial already registered under another token marks the earlier one transferred; that trigger is matched on the serial | checked: `ci/warranty/warranty_registration_schema.sql` (`warranty_registrations`, `np_warranty_transfer()`) |
| 11 | The registry deletes a registration, serial and token included, at its `retain_until` (no open or held claim), or at once on an erasure request with no held claim | checked: `np_warranty_expire()`, `np_warranty_erase()`; `REQ-WARR-05`, `REQ-WARR-06` |
| 12 | The registry has `warranty_token UNIQUE`, so a helmet that was never reset cannot be registered again under the same token | checked: `warranty_registrations` |
| 13 | `devices.device_transferred` has no setter | checked: `OI-PRIV-55` closing note |
| 14 | The join `OI-PRIV-58` records (serial against model, revision, factory and month) narrows a helmet to a cohort, never to one helmet. The serial format is not defined | checked: `OI-PRIV-58`; `OI-EMMC2-08` row in `NP-FW-EMMC-002` |
| 15 | Module UIDs would re-link two tokens of one helmet with about 80-way corroboration, but no module UID is uploaded today, and none may be until `OI-UPG-07` closes | checked: schema Rev D comment; `docs/reference/data-architecture-detail.md` §5.1 (module UID line) |
| 16 | `REQ-WARR-10` (d) already has every recalled helmet send NeurOne a record signed with a key held by that helmet and carrying its serial number, registered or not. The key does not exist yet | checked: `REQ-WARR-10`; `OI-PRIV-106` (2) |
| 17 | `ci/test_warranty_nojoin.py` states that the token is "the sole permitted linkage" between the two databases and that "the no-join rule forbids every OTHER shared identifier". Its checks are name and type matchers: a column named `helmet_serial` in SHDR would pass them | checked: the file's docstring and `PROHIBITED_PII_PATTERNS` |
| 18 | `ci/test_shdr_schema.py` bans personal-data names, clocks, sequences and accelerometer fields, and bounds `module_uid` to 8 bytes (`MODUID-01`). It says nothing about a serial | checked: the file |
| 19 | `NP-FW-EMMC-002` §A.5 (Rev 24) admits a role that reads both databases, or a query joining them, only for a stated purpose with Privacy Lead sign-off | checked: the Rev 24 note |
| 20 | Unregistered helmets send no SHDR, so every token the fleet sees was registered when it reported | checked: `CLAUDE.md` §5.1 (registration and reports are one choice); §5.2 |
| 21 | The serial is printed on the helmet's label and appears in support and sales records | assumed: the serial format and label are not defined |
| 22 | No SHDR record or registration is authenticated by the helmet today: a phone that knows a token can upload under it | checked: the ingest takes the header token as given; assumed that no signature is planned for SHDR outside `OI-PRIV-106` |

## 3. What the link must do

From the ruling and §5.2, and nothing else:

1. **Join every era of one helmet.** Two tokens of one helmet are known to be one helmet, whenever the second is minted,
   however long the helmet sat unregistered between them.
2. **Name no registration and nothing of an earlier owner.** The fleet holds no personal-data column (`NP-FW-EMMC-002`
   §A.4 (4)), and the link itself must not be a registration's identifier.
3. **Survive the registry's deletions.** A registration is deleted at `retain_until` or on erasure (fact 11). The history
   must not depend on a row the registry is obliged to delete.
4. **Not let anyone attach rows to a helmet they do not hold.** [Predictive maintenance](../GLOSSARY.md#predictive-maintenance) raises safety-critical reminders that
   block session start (`CLAUDE.md` §5.2), so a forged history is a safety input, not only a data-quality one.

## 4. Who sees the link

The fleet's readers, and anyone who can combine the fleet with another NeurOne store that holds the same value. Today the
token is the only value the fleet shares with anything (the registry, the complaint record). The options differ mainly in
whether they add a second shared value (A), a cross-project flow (B), or neither (C).

## 5. Options

### 5.1 A: the helmet reports its serial number in SHDR (recommended)

The hub reads the serial from the factory region and writes it into every SHDR record. The fleet stores it once per token,
in `devices`, and groups a helmet's eras by it. The registry is not consulted: the link is made inside the fleet when the
first record under a new token arrives.

- **Firmware:** the SHDR record gains one field, the serial, read from the factory region (`OI-RESET-07`). No change to the
  reset: the token is still replaced (§B.3 R-9). Under Q3, the record is signed with the helmet's key (`OI-PRIV-106` (2)).
- **Protocol:** one field in a format that is not yet written (fact 5), so nothing already built changes.
- **Ingest:** the parser reads the serial and the service writes it into the `devices` row only, as it writes the token into
  every row. A record without a well-formed serial is refused. Under Q3, the service verifies the signature against the
  helmet's public key, which needs a list of public keys by serial from manufacture (assumed: `OI-PRIV-106` will produce one
  for the recall record anyway).
- **Schema:** `devices.helmet_serial` (not unique: one serial, several tokens), length and character set bounded, indexed.
  `device_transferred` retired or redefined as "this token's era has ended". The Rev D and `OI-EMMC2-08` comment blocks
  rewritten to say the de-linking is retired for resale (Q4). The month CHECK on `manufacture_date` loses its `OI-PRIV-58`
  reason, since the fleet then holds the serial itself; it stays, because `REQ-SHDR-11` (b) requires it of every date.
- **§5.1 field ruling needed:** helmet serial number → **SHDR**, as the device ID `CLAUDE.md` §5.1 already permits (fact 9).
  It identifies the unit, says nothing of its condition and nothing about anyone's biology or use. `REQ-SHDR-02` is amended:
  the request carries the token (header) and the serial (in the record, signed), and nothing else. No `CLAUDE.md` change.
- **Gates:** `ci/test_warranty_nojoin.py` changes its premise (fact 17): the serial becomes a second permitted linkage, and a
  new check (call it `NOJOIN-SHDR-03`) allows exactly one serial column, in `devices`, and fails a serial-like column anywhere
  else in either direction. `ci/test_shdr_schema.py` gains a bound on that column like `MODUID-01`. Both need a self-test case.
- **Expired earlier registration:** no effect. The serial is in the earlier era's `devices` row for as long as the fleet keeps
  it, which since `OI-PRIV-101` has no end date. The link holds after the registry has deleted everything.
- **Nothing of an earlier owner:** the link is the serial, which names no registration. The earlier owner's identity was
  removed from the registry at transfer or end (`REQ-WARR-07`, `REQ-WARR-08`), so the earlier token joins only to a registry
  row that names no one, until that row too is deleted. The exception the ruling already carries stands: a claim under legal
  hold keeps the earlier owner's identity for its duration (§5.2, `OI-PRIV-102`), and that is reached through the token, not
  the serial.
- **What it costs:** the fleet then holds a value that other NeurOne records hold too: sales and support records, a claim,
  the recall record (facts 16, 21). Anyone who can read the fleet and one of those can tie a helmet's whole history to
  whoever that record names, for as long as both exist. This is the condition `OI-PRIV-102` already puts to counsel ("the
  erasure leaves the SHDR anonymous only if no other NeurOne record still ties the serial number to the person"); A makes the
  serial a permanent key in the fleet, so the condition never lapses on the fleet's side. And a serial is not secret (fact
  21): without Q3's signature, anyone who knows one can upload rows into that helmet's history.

### 5.2 B: the registry gives the fleet the token lineage

At each new registration, the registry, which already matches the serial to earlier tokens (fact 10), sends the fleet the
pair "new token continues earlier token". The fleet records token-to-token lineage and holds no serial.

- **Firmware and protocol:** none.
- **Ingest:** a second input, from the registry project, not from a helmet. It must carry two tokens and nothing else (no
  serial, no registration id, no date) and be written in the month's batch, so its arrival dates nothing finer than a month
  (`REQ-SHDR-11`, `OI-PRIV-76`).
- **Schema:** fleet `token_lineage (warranty_token, predecessor_token)`, both referencing `devices`. Registry: a table of
  serial-to-token pairs that names no one and outlives `retain_until` and erasure, because otherwise fact 11 deletes the
  pairs the lineage is built from. `REQ-WARR-04` requires every table holding personal data to carry `retain_until`, so that
  table needs a ruling that a pair whose registration has ended is not personal data (counsel's, `OI-PRIV-102`).
- **§5.1 field ruling needed:** none for SHDR (a token is already SHDR's identity). The registry table needs the ruling above.
- **Gates:** `ci/test_warranty_nojoin.py` stays as it is for the schemas (no table names the other's), but the flow is a
  standing cross-project path that §A.5 admits only with a stated purpose and Privacy Lead sign-off (fact 19), and that no
  static gate can see. `ci/test_warranty_schema.py` needs the pair table's exemption from `REQ-WARR-04`.
- **Expired earlier registration:** without the pair table, the link is lost: the registry no longer knows the earlier token
  when the new registration arrives. With it, the link holds.
- **Nothing of an earlier owner:** the message carries only tokens. But the registry, which is the one store that holds
  people, becomes the source of the fleet's identity, and an erasure request then has to decide whether it deletes a pair the
  fleet's history depends on.
- **What it costs:** the most moving parts of any option: a service, a flow between projects with a sign-off, a registry
  table that outlives the registry's own retention rule, and a counsel question. It keeps the serial out of the fleet, which
  is its only advantage over A, and C has that advantage too.

### 5.3 C: the helmet reports a random identifier of its own

At manufacture the helmet draws a 256-bit random value from its TRNG into the factory region, the same region that will hold
the serial (`OI-RESET-07`). It is never read out by the line, never recorded against the serial, and survives every reset.
The hub writes it into every SHDR record, and the fleet groups eras by it.

- **Firmware:** the factory step that writes the region draws the value on the device (assumed feasible: the TRNG is built,
  `NP-FW-EMMC-002` §A.3 Rev 39; the factory step is `OI-UPG-08`'s). The SHDR record gains the field.
- **Protocol and ingest:** as A, with a 32-byte value in place of the serial.
- **Schema:** `devices.helmet_ref BYTEA` with `octet_length = 32`, not unique, indexed; the same comment and flag changes as A.
- **§5.1 field ruling needed:** helmet reference → **SHDR**, a device ID under `CLAUDE.md` §5.1; held nowhere else.
  `REQ-SHDR-02` amended as for A.
- **Gates:** `ci/test_warranty_nojoin.py` keeps its premise: the value is in no other store, so the token stays the only
  value the two databases share. `ci/test_shdr_schema.py` gains a length check like `MODUID-01`.
- **Expired earlier registration:** no effect, as A.
- **Nothing of an earlier owner:** as A, and better: no sales, support or recall record holds the value, so the fleet's
  history can be tied to a person only through a token, and only while the registry still holds that token's row.
- **What it costs:** it is not the serial number your ruling names (Q2). Service cannot find a helmet's history from its label
  alone; it needs the helmet in hand (to read the value) or the current registration (to get the token). If the hub board
  that holds the factory region is replaced at repair and the old board cannot be read, the history stops at the old board
  (assumed: whether the hub board is replaced in the field is not settled here). And Q3's signature cannot use a public-key
  list by serial without tying the value to the serial at manufacture, which would make C into A; it would have to trust a
  helmet's key on first use instead.

### 5.4 D: rely on the module UIDs (not recommended)

Join an old and a new token on the ~80 module UIDs both report (fact 15). No change, except that it needs module UIDs to be
uploaded, which `OI-UPG-07` forbids today. Modules move: a clinic pools them across helmets, a module may be replaced, and a
T1 owner's modules carry over to their T2 (`REQ-UPG-03`). So the join links helmets that are not one helmet and misses
helmets whose modules changed, and every such error is a history attached to the wrong helmet (§3, need 4).

### 5.5 E: keep the warranty token across a reset (not recommended)

Move the token into the factory region so a reset keeps it. The fleet then needs no link at all. But the token is what a phone
presents to upload and, once the registration [API](../GLOSSARY.md#api) exists, what identifies a registration to end it (`np_warranty_end(token)`).
Every earlier owner's phone has read it, so every earlier owner would keep a credential to the helmet's upload stream and,
unless the API demands more, to the new owner's registration. It also reverses `NP-FW-EMMC-002` §A.6 outright and collides
with fact 12.

### 5.6 Summary

| | A serial | B lineage | C own random ID | D module UIDs | E keep token |
|---|---|---|---|---|---|
| Firmware change | one record field (+ signature) | none | factory draw + one field | upload module UIDs | token to factory region |
| Cross-project flow | no | yes, with sign-off | no | no | no |
| New shared value with other stores | yes (the serial) | no | no | module UIDs in claims | token, held by past owners |
| Survives registry deletion | yes | only with a new pair table | yes | while modules stay | yes |
| Forgeable by someone who knows the value | yes without Q3 | no | no (secret like the token) | no | yes (past owners) |
| Matches "by its serial number" | yes | through the registry | no (Q2) | no | no |

## 6. Recommendation

**Q1: A**, because it is what your ruling and §5.2 already describe ("the SHDR keeps the serial number"), it needs no flow
between the projects, it survives every registry deletion, and it costs one field in a record format that is still to be
written. **Q2:** only relevant if you prefer C. **Q3: yes.** The serial is not secret, so a link made on an unsigned serial
lets anyone who reads a label write into that helmet's history, and that history feeds safety-critical reminders. The helmet
key `REQ-WARR-10` needs makes the check cheap, and no helmet ships before that key exists. **Q4: yes**: retire the de-linking
for resale and narrow `OI-EMMC2-08` to pooled modules and the T1 to T2 carry-over. **Q5: advice only.** Earlier eras serve
the new owner's predictive maintenance as the reminders and advice computed from them, never as records or counts, because a
count of sessions before the sale is about how the earlier owner used the helmet.

**When C is the better answer:** if counsel finds under `OI-PRIV-102` that a serial in the fleet keeps the SHDR personal data
after a registration ends, because other NeurOne records hold the serial. C closes that path in the fleet without changing
anything else, and the switch costs nothing as long as the record format (`OI-FLEET-02`) and the factory region
(`OI-RESET-07`) are not yet written. So whichever you choose, **decide it before either of those is specified.**

## 7. What is assumed, what was not checked, and what was found

- **Assumed:** the serial is on the label and in sales and support records (fact 21); the serial format will not be secret;
  `OI-PRIV-106` will produce a list of helmet public keys by serial; the lifetime counters other than the session count also
  live in the SHDR partition and restart at a reset (fact 3). If that last one is right, the fleet must add the eras'
  counters, not compare them, under every option.
- **Not checked:** whether the hub board is replaced in the field (bears on C); whether any NeurOne record other than the
  registry holds the serial with a person (counsel's `OI-PRIV-102`, and nothing here depends on it except the choice between
  A and C).
- **Found while writing, not this item's to fix:** a helmet that is not reset cannot be registered again (fact 12). An owner
  who ends a registration and later registers again, or a buyer of a helmet sold without a reset, is refused by
  `warranty_token UNIQUE`. That belongs to the registration API (`OI-PRIV-104`): either the app forces a reset before a new
  registration, or the registry accepts a token whose earlier registration has ended. The fleet's history is unaffected,
  since the token does not change.
- **Counsel:** nothing is asked here. `OI-PRIV-102` already carries the question that decides whether A's residual matters.

## 8. What to send back

- An option for Q1, and answers to Q2 to Q5.
- A short rationale (`CLAUDE.md` §18).
- What would reopen it: for A, counsel's answer under `OI-PRIV-102`; for C, a need to find history from the label alone.
- Your name, role and the date.

The answer is recorded in `NP-FW-EMMC-002` §A.6 (with the `OI-EMMC2-08` row under Q4), `docs/reference/data-architecture-detail.md`
§5.1 (the field ruling), §5.2 and `REQ-SHDR-02`, and logged in `docs/status/completed-decisions.md`. Building it is
`OI-PRIV-103` (4): the schema, the ingest, the two gates and the record field.

## 9. The answer (the principal, 2026-12-09)

**Q1: A.** In the principal's words: "helmet reports its serial number". The helmet writes its serial number, read from the
factory region, into every SHDR record, and the fleet groups a helmet's eras by it inside the fleet database, with no flow
from the registry (§5.1). This is §6's recommendation.

**Q2:** moot. It decided only whether C was open.

**Q3 to Q5 (the principal, 2026-12-09, "Accept Q3–Q5 as recommended"):**

- **Q3: yes.** The fleet makes a link only on an SHDR record signed with the helmet's own key, the key `REQ-WARR-10` (d)
  needs for the recall record (`OI-PRIV-106` (2)). A record whose serial is unsigned, or whose signature fails, is not used
  to join eras: its rows stay under their token alone. The ingest verifies against the helmet's public key from a list kept
  by serial at manufacture. So the build of the link (`OI-PRIV-103` (4)) waits on that key, and the key gains a second use
  that `OI-PRIV-106` has to provide for.
- **Q4: yes.** The de-linking of a reset is retired for resale. When the link is built, the fleet schema's text says so:
  `devices.device_transferred` is redefined as "this token's era has ended" (or retired), and the Rev D and `OI-EMMC2-08`
  comment blocks stop calling the re-link a defect. `OI-EMMC2-08` keeps only what this ruling did not address: a clinic's
  pooled modules joining its helmets to each other, and a module carried from a T1 to its owner's T2, plus the mate-cycle
  counters it already names.
- **Q5: advice only.** A new owner receives what earlier eras feed into (the reminders and advice predictive maintenance
  computes for the helmet), never the earlier eras' records or counts, because those describe how an earlier owner used the
  helmet.

**Recorded:** `NP-FW-EMMC-002` §A.6 (a callout) and its `OI-EMMC2-08` row; `docs/reference/data-architecture-detail.md`
§5.1 (the field ruling: the helmet serial number is SHDR, as the device ID `CLAUDE.md` §5.1 permits, linked only when
signed) and §5.2; `OI-PRIV-105` closed and `OI-PRIV-103` (4) restated in `docs/status/pending-decisions.md`; the decisions
log.

**The finding of §7** (a helmet that is not reset could not be registered again) was answered the same day by `OI-PRIV-104`
Q3 (option A: the helmet takes a new token on an owner-signed command, without a reset). The fleet links that token to the
helmet's history by its serial, as it does after a reset.

**What would reopen Q1:** counsel
finding under `OI-PRIV-102` that a serial in the fleet keeps the SHDR personal data after a registration ends. C is then the
alternative (§6), and it costs nothing while the record format (`OI-FLEET-02`) and the factory region (`OI-RESET-07`) are
still unwritten.

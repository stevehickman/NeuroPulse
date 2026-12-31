# Question for the principal: OI-PRIV-123, how long a helmet's fleet record may be

**Status:** ANSWERED 2026-12-31 by the user, in chat: Q1 **A** ("One fixed length"), as recommended (§4). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none; the question was answered the day it was raised.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-123` in `docs/status/pending-decisions.md`). Drafted 2026-12-31.

**To:** [the principal](../GLOSSARY.md#the-principal).

**Response needed:** an option for Q1, a short rationale, anything that would reopen it, and your name, role and the date.
The answer is recorded in `NP-FW-HUB-001` §6.12 and `NP-INFRA-001` §3.4, and the waiting tables are then built into the
record.

Every factual claim below is marked **(checked: source)**, read on `main` at `e9ebc83` on 2026-12-31, or **(assumed)**.

## 1. Why it is asked

On 2026-12-26 you chose that the fleet stores each upload as the record it received, so that every upload is one 1 KiB
block "whatever tables it carries" (checked: `docs/status/completed-decisions.md`, staging A). That holds for the record
of that day, 208 bytes: the helmet's identity and the 19 accessory slots. **It does not hold for the tables still to
come,** which that question did not say. A block fits about 475 bytes of record (computed: a record is stored as hex text).

| What the record would carry | Bytes | Needed for |
|---|---|---|
| Today | 208 | — |
| The helmet's faults, one entry per kind, at most 35 | up to about 1,440 | Predicting faults; claims |
| Which module is in each of the 80 sockets | up to 3,043 | Any prediction about a module: the fleet can only name a module it has been told of |
| Later, when a source exists: each socket's and each module's condition, and the helmet's own readings | up to about 11,000 more | Predicting wear |
| From a helmet in the characterisation window only: the exact counts, per helmet, socket and module (`REQ-SHDR-25`) | up to about 8,600 more | Choosing the rated-life buckets (`OI-PRIV-125`) |

(Computed from the record's layout, `NP-FW-HUB-001` §6.12, with every field present and the longest name each can hold.)
So the record grows to about 5 KB soon, about 16 KB in the end, and about 24 KB with the window's counts.

**Why the length matters.** The relay sees each upload's length beside the phone's internet address, though not its
content (checked: `NP-INFRA-001` §3.3b). The fleet's staging also shows each stored upload's length until the month is
written. If the length depends on the content, it says roughly how many modules a helmet has, and shows when that or its
faults change. A helmet in the window would stand out most of all: its record is half as long again.

## 2. Q1. How long is a record?

| Option | What it is | What follows | Cost |
|---|---|---|---|
| **A — one fixed length for every helmet** *(recommended)* | Every upload is filled up to the longest record the helmet's firmware can write, computed at build time and rounded up to 1 KiB: about 5 KiB when faults and modules go in, 16 KiB with every general table, 24 KiB once the window's counts are sent. Helmets outside the window are filled up to that length too | The length says nothing about any helmet, its place in the window included, which is what the 1 KiB block was for. All the tables can be sent | Every upload is as long as the longest. At 24 KiB, 10,000 helmets at 30 uploads a month (`UC-407`'s figure) send about 7 GB a month, and staging holds about 15 GB until the month is written |
| **B — steps of 1 KiB** | Each upload is filled up to the next 1 KiB, as now | All the tables can be sent, in less space | The relay and staging can tell a bare helmet from a full one, to about 13 modules in staging and 26 at the relay, see a change of size, and pick out the helmets in the window |
| **C — keep one 1 KiB block** | The module tables, and all but a few faults, stay on the helmet | Nothing changes for privacy | The fleet never learns which modules a helmet has, so it can predict nothing about a module, the part most likely to wear (assumed). The predictions you ruled on 2026-12-26 for modules could not be made |

**Recommendation: A.** It keeps what you chose in December, that the length tells nothing, and gives up only space. The
length is not a chosen number: it follows from the record's layout.

What would reopen it: a helmet with more than 80 sockets, or a table with no upper limit on its rows. One table has none per
upload today, the window's drop-sensor rows (`shdr_accel_characterisation`), so under A the hub also limits how many of
them one record carries and sends the rest with the next.

## 3. What is not asked

- **What the tables hold.** Your rulings of 2026-12-25 on `OI-PRIV-82` fix that; no table or field is added here.
- **How long a fault stays listed.** Settled by those rulings and built: one entry per kind of fault, until service
  clears it. It counts neither how often it happened nor when (`NP-FW-HUB-001` `REQ-FWHUB-151`).
- **The counts of use** are `OI-PRIV-125`'s.

## 4. Ruling (the user, in chat, 2026-12-31)

**Q1 A:** "One fixed length". Built the same day as `NP-FW-HUB-001` `REQ-FWHUB-152`: every record is 5,120 bytes, computed from
the 4,532 bytes the firmware's longest record now takes with the faults, the module inventory, the storage wear and the
[IRLT](../GLOSSARY.md#irlt) build flag in it. It grows with each table added, for every helmet at once.

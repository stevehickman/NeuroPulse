# Question for the principal: OI-PRIV-110, the warranty term of each configuration

**Status:** PARTLY ANSWERED 2026-12-10 (Q3′ and Q3″, below); what is still open is DRAFT, not sent. **Narrowed 2026-12-10** by [the principal](../GLOSSARY.md#the-principal)'s rulings on `OI-SVC-01` (A2, B1, C4), recorded in
`docs/human-input/oi-svc-01-warranty-and-depot-terms.md` §0: Q1's structure and Q3 are answered there, and Q2, Q4 and Q5
shrink (§0 below). **Q3′ answered 2026-12-10** by the principal (§7a): the period runs from the original purchase date,
which [NeurOne](../GLOSSARY.md#neurone) knows when it ships the helmet, and the first registration proves the registrant is the [warranty owner](../GLOSSARY.md#warranty-owner) by the
purchase transaction ID on the receipt, gift receipts included. **Q3″ answered 2026-12-10** by the user, and clarified the same day (§7b):
every helmet shipped to an end user has a transaction ID on its shipping documents, money or not, and the sale record
holds NeurOne's own shipments and resellers' reported sales; the registry keeps no transaction ID; the ID works once; a
manual override is authorized only by a NeurOne or partner employee, never by a would-be owner, and is recorded naming
that employee (the record is raised as `OI-PRIV-111`); and the ID is on every receipt. **Still open here:** Q2′ (the registry's key), Q4′ (a module bought later) and Q5′ (a service contract and the expiry date); the period itself
is asked once, under `OI-SVC-01` A2, not again here. §10 (C1 to C7) is for privacy and consumer-law counsel, in the same pass as `OI-PRIV-85`. Not a
[controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 asks for one; it is opened when the brief is sent.

**From:** NeurOne Software Engineering (Claude Code session, 2026-12-09), from `OI-PRIV-110` in
`docs/status/pending-decisions.md` (raised 2026-12-09 while writing the `OI-PRIV-104` brief).

**To:** the principal (commercial) for Q2′, Q4′ and Q5′ (§0). **Counsel** for §10: the privacy and consumer-law counsel the principal
chose for `OI-PRIV-85` (its P3, answered 2026-12-08), not yet named or engaged. **Product** with the principal on Q4′,
because what a [T1](../GLOSSARY.md#t1) owner buys when they add to a helmet is Product's (`OI-UPG-04`). **Finance** is told, not asked: the
term enters the cost model through `OI-COST-05` (§4.3).

**Response needed:** for each question an option, the term of each configuration with its source (or the statement that
it is set without one, so it takes a row in `docs/status/unjustified-choices.md`, `CLAUDE.md` §19), a short rationale,
anything that would reopen it, and your name, role and the date. **This brief proposes no term and sets no figure.**

## 0. What the principal has already ruled, and what is left here (added 2026-12-10)

The principal ruled on `OI-SVC-01` on 2026-12-10, after this brief was drafted (`oi-svc-01-warranty-and-depot-terms.md` §0,
merged in #1340; checked on `main` at `1cc667ae`) **[checked]**. Those rulings decide parts of this item. They are not asked again. Sections 1 to 9 below are
kept as the trail, each with a note saying what still stands.

| Here | The ruling under `OI-SVC-01` | What is left |
|---|---|---|
| **Q1** the term of each configuration | **A2: one rule for every configuration.** Where a market has a statutory minimum, the rule is at least that. The period is to be estimated from materials, manufacturing method and expected use, and adjusted once predictive-maintenance data exists. A better warranty for predictive-maintenance subscribers is under consideration | **The period**, still unset: `OI-SVC-01` A2 asks for it, and its §0a says none can be derived yet. This item takes that answer and does not ask again. **[Home Premium](../GLOSSARY.md#home-premium)'s "2yr warranty"** now sits beside a one-rule ruling: either it becomes the rule or the listing changes (`OI-SVC-01` §0a; `UC-276`) |
| **Q2** the mapping to `warranty_tier` | Follows from A2: with one rule, the configuration no longer chooses the term | **Q2′**, §6a: what keys the term in the registry, and what becomes of `warranty_tier` and its default |
| **Q3** purchase or registration | **C4: "The warranty period always runs from the original purchase and does not reset on a swap."** S-A is ruled | **Q3′**, §7a: `purchase_date` is nullable, so a registration without one has no expiry. *Answered 2026-12-10 (§7a): the date is NeurOne's, from the sale, and the first registration is proved by the purchase transaction ID. Its follow-ons, **Q3″** (§7b), were answered the same day; the override's record is `OI-PRIV-111`* |
| **Q3 (b)** a helmet never registered | **B1: a helmet that is not registered "is registered when it is presented for warranty work."** It has a warranty from purchase | Whether warranty work may require registration, which is the [SHDR](../GLOSSARY.md#shdr) contract (`OI-PRIV-101`), stays with counsel (C3) and `OI-SVC-10` point 3 |
| **Q4** an upgrade within a tier | Follows from A2: with one rule, an upgrade does not change the helmet's term, so U-A and U-B give the same answer. C4: a swap does not reset it either | **Q4′**, §8a: whether a module bought later has a period of its own, from its own purchase |
| **Q5** the [T2](../GLOSSARY.md#t2) service contract | **C4: "A contract on a helmet counts as a warranty for swap-out purposes."** | **Q5′**, §9a: whether the contract moves `warranty_expires`, which sets the retention date, or stays a separate entitlement |

## 1. The question

The warranty registry cannot compute when most helmets' warranties expire. `warranty_expires` is required, and the date
the registry may keep a registration until is computed from it (`REQ-WARR-05` (a)). Only Home Premium has a written term.
Five configurations have none, and nothing says which `warranty_tier` value each configuration takes.

- **Q1.** What is the warranty term of each of the six configurations? (§5)
- **Q2.** Which `warranty_tier` value does each configuration take, and are the schema's four values the right set? (§6)
- **Q3.** Does a term start at purchase or at registration? The schema holds both dates. (§7)
- **Q4.** What happens to the term when a helmet is upgraded within its tier? (§8)
- **Q5.** *(Found while writing, not one of the item's four.)* Does the T2 service contract extend the warranty while it is
  paid, and does it cover [Pro Entry](../GLOSSARY.md#pro-entry)? (§9)

Counsel's questions (§10) are the market floors under Q1 and the lawfulness of Q3's options. They are asked, never
answered, here.

## 2. How claims are marked

Every claim below is **[checked]**, with the file it was checked against on `main` at `bb9699b6` (2026-12-09), or
**[assumed]**, which says what the claim rests on. **[proposal]** marks something this brief suggests. Every statement of
law is **background (unconfirmed)**: what a public source appears to say, for counsel to confirm or correct, never a figure
to use.

## 3. What the record says about warranty terms

| Where | What it says | |
|---|---|---|
| `docs/reference/commercial-model.md` §2.1, Home Premium row | "All T1 + EC lens (+$89 value) · 2yr warranty · priority support" | **[checked]** The only warranty term in the document set. No source or reason is written beside it. |
| Same table, the other five rows | No warranty term | **[checked]** |
| Same table, [Pro Full](../GLOSSARY.md#pro-full) row; §2.3 consumables table | "$1,800/yr service"; the T2 service contract is "Same-day loaner, priority support, annual calibration" | **[checked]** Neither says the contract extends the warranty (§9). |
| `CLAUDE.md` §1, tier table | T2 price range "+ $1,800/yr" for the tier, not only Pro Full | **[checked]** |
| `ci/warranty/warranty_registration_schema.sql`, `warranty_registrations` | `warranty_tier` is one of `STANDARD`, `PREMIUM`, `PRO_ENTRY`, `PRO_FULL`, **default `STANDARD`**; `warranty_expires DATE NOT NULL`; `registration_date NOT NULL DEFAULT CURRENT_DATE`; `purchase_date` nullable | **[checked]** |
| Same file, header comment | "Every date below is computed by the database; a value written by hand is replaced." | **[checked]** `warranty_expires` is the exception: nothing computes it, so the registry service would write it by hand. |
| `REQ-WARR-05` (a), `docs/reference/data-architecture-detail.md` §5.7 | `retain_until` is `warranty_expires` plus the market's registration period, recomputed on every write | **[checked]** |
| `NP-FW-EMMC-002` §A.4a (1), (6) | The app sends "the model and warranty tier"; §A.4a item 6 says the term is not settled (`OI-PRIV-110`) | **[checked]** |
| `docs/human-input/oi-priv-104-warranty-registration-api.md` §4.1 | The tier's source (the configuration bought, or a paid warranty) is not written; `DEVICE_TIER` exists but the tier record is not in force (`OI-UPG-08`) | **[checked]** |
| `common/core/src/commonMain/kotlin/life/neurone/core/ble/GattParser.kt` | `DEVICE_TIER` is one byte: unknown, T1 or T2 | **[checked]** It does not carry the configuration. |
| `docs/human-input/oi-priv-85-warranty-retention-periods.md` §1, §8 | "Warranty terms are not fixed in the record"; the warranty is assumed to be NeurOne's commercial guarantee as manufacturer, not a seller's warranty | **[checked]** The assumption is that brief's, marked as such. |
| `docs/status/pending-decisions.md` `OI-SVC-01` | Asks for "the warranty terms per tier and market", the intake form, the partner-app hand-off and the Depot's terms | **[checked]** This brief's answer is the term part of `OI-SVC-01`. |
| `docs/external-facing/service-tier-c-retail-triage.md`, `service-procedure-intake.md` §5 | The warranty terms "have not yet been issued"; "Do not invent a warranty decision" | **[checked]** |
| `docs/np_priv_notice_001.md` §8 | Warranty and account data kept "while account is open + 2 years" | **[checked]** A retention figure, not a term, with no source (`UC-263`, `OI-PRIV-85` R5). |
| `docs/np_ifu_001.md`, the service-network and durability files | No warranty term | **[checked]** by grep for "warrant" |
| Any design life of the helmet | None written. "Device lifetime" appears with no figure (`durability-maintenance.md` §7.2); the only horizons are "over 5 years" for residual T1 service (`service-network.md` §8.2) and [supercapacitor](../GLOSSARY.md#supercapacitor) ageing (§7.2) | **[checked]** by grep |

## 4. What the term drives

### 4.1 How long the registry keeps a person's data

`retain_until = warranty_expires + the market's registration period` **[checked]** (`REQ-WARR-05` (a)). Until a
registration ends or is transferred, the registry holds the owner's name, email and postal address **[checked]**
(`REQ-WARR-07`, `REQ-WARR-08`). So **every month added to a term is a month longer the registry keeps every such owner's
identity**, on top of counsel's period. That is a storage-limitation cost ([GDPR](../GLOSSARY.md#gdpr) and [UK GDPR](../GLOSSARY.md#uk-gdpr) Art. 5(1)(e), [PIPEDA](../GLOSSARY.md#pipeda)
Principle 4.5, as `OI-PRIV-85` §4 lists them) that the privacy notice has to state and justify (`OI-PRIV-85` R5).

### 4.2 How long a helmet reports

A registered helmet reports until its registration ends (`CLAUDE.md` §5.1) **[checked]**. The daily job deletes a
registration once `retain_until` has passed and no claim of it is open or held (`np_warranty_expire()`) **[checked]**, and
the fleet ingest refuses any token not on the registry's live list (`NP-FW-EMMC-002` §A.4a (5)) **[checked]**. So **the term
also bounds how long a registered helmet keeps reporting**: until the warranty expires plus counsel's period, unless the
owner ends it first. **[assumed]**: that a deleted registration's token leaves the live list, which §A.4a (5) implies and
`OI-PRIV-109` will build. A longer term gives the predictive-maintenance models (`CLAUDE.md` §5.2) a longer history per
helmet. It also means a helmet keeps reporting for the length of counsel's period after its warranty has ended, which bears
on the fairness question counsel already has (`OI-PRIV-85` S5).

### 4.3 The warranty reserve and the T1 margins

No warranty reserve, failure rate or claim cost is written anywhere in the record **[checked]** by grep. The cost model
reaches the term in one place: `NP-COST-001` §2 A-3 holds a per-configuration [BOM](../GLOSSARY.md#bom)→[COGS](../GLOSSARY.md#cogs) multiplier that, on that document's
own reading, encodes non-BOM COGS including warranty reserve, and asks Finance to confirm the multipliers still hold
(`OI-COST-05`, `NP-COST-001` §9): **"if it moves it moves up"** **[checked]**. So:

- A term longer than whatever the multipliers assumed raises COGS. What they assumed is not written **[checked]**.
- Every T1 configuration is already gross-margin negative, and break-even binds before margin does (`CLAUDE.md` §2.1,
  `commercial-model.md` §2.1a) **[checked]**. A longer T1 term deepens a loss rather than thinning a margin.
- The effect cannot be sized: no hardware exists, so there is no field failure rate (`CLAUDE.md` status line) **[checked]**.
- Home Premium's multiplier differs from [Home Standard](../GLOSSARY.md#home-standard)'s (`NP-COST-001` §2 A-3 table) **[checked]**. Nothing attributes the
  difference to its warranty **[checked]**, so it is not evidence of what two years costs.
- **[assumed]** A term is not a price under `OI-COST-10`, so it may be decided before `OI-HEXTILE-06`. If you read
  `OI-COST-10` as covering a term, Q1 waits for `OI-HEXTILE-06` and the registry stays unable to take most registrations.

### 4.4 The service network

The first calendar service event in the record is the Tier B [fluxgate](../GLOSSARY.md#fluxgate-magnetometer) calibration at **3 to 5 years**
(`durability-maintenance.md` §7.3) **[checked]**, because its scale-factor drift is not self-detectable. A term that
reaches 3 years raises whether that visit is covered. What the warranty excludes (damage, consumables, calibration) is not
asked here; it is `OI-SVC-01`'s.

## 5. Q1: the term of each configuration

> **Structure answered 2026-12-10:** one rule for every configuration (`OI-SVC-01` A2). The period is asked there, not
> here. The options below are the trail.

The length of each term is yours. The record supports no figure for any configuration but Home Premium, and Home Premium's
two years has no source either (`UC-276`, added with this brief). **One inference:** Home Premium's "2yr warranty" is a
differentiator only if the term of the other T1 configurations is shorter than two years **[assumed]**, read from the §2.1
row. If you set the base T1 term at two years or more, that line of the Home Premium row should change or go, which is
Product's with you.

| | Structure | What it needs | Cost |
|---|---|---|---|
| **T-A** | One term for every configuration except Home Premium, which keeps its longer term | Two figures | Simplest to state and to source. The schema's four values over-describe it (`PRO_ENTRY` and `PRO_FULL` would carry the base term). T2 is sold mostly to clinics (`CLAUDE.md` §6.0), whose terms often differ from a consumer's **[assumed]**; T-A gives them nothing different. |
| **T-B** | One term per tier, with Home Premium's longer term inside T1 (and either one T2 term or one each for Pro Entry and Pro Full) | Three or four figures | Fits the schema's four values if Core, [Home Lite](../GLOSSARY.md#home-lite) and Home Standard share a term (Q2). The tier line is already the regulatory line (`CLAUDE.md` §1), so counsel's floors may differ along it anyway (C5). |
| **T-C** | One term per configuration | Six figures | Needs six tier values (§6, M-B). Every figure needs a source or a register row. A configuration upgrade (Q4) then always moves the term. |
| **T-D** | Any of the above, raised in a market to counsel's floor where one exists (C1, C2) | Per-market figures | Needs a term keyed by tier and market (§6, M-C), as the retention periods already are by market. |

**Common to every option:** a longer term costs §4.1 (retention) and §4.3 (reserve), and lengthens §4.2 (reporting). A
term shorter than a market's floor is counsel's question (C1, C2), not an option to choose.

**Recommendation:** none on the structure or the lengths; the record decides nothing here. **One supported
recommendation on timing:** decide before the first registration is stored. The registry holds no data yet, so a change to
the terms or the tier values costs only code; once rows exist it means migrating them and recomputing their dates
(`OI-PRIV-85` §7) **[checked]**.

## 6. Q2: the mapping from configuration to `warranty_tier`

> **Overtaken 2026-12-10:** with one rule (`OI-SVC-01` A2) the configuration no longer chooses a term. What is left is
> §6a. The options below are the trail; Q2 (b) still applies if the configuration is kept.

Six configurations, four values. The names suggest Core, Home Lite and Home Standard → `STANDARD`, Home Premium →
`PREMIUM`, Pro Entry → `PRO_ENTRY`, Pro Full → `PRO_FULL` **[assumed]** from the names alone; nothing writes it. That
mapping works only if Core, Home Lite and Home Standard share a term, which is Q1.

| | Option | Schema change | Cost |
|---|---|---|---|
| **M-A** | Keep the four values, mapped as above | None | Holds only under T-A or T-B with one term across Core, Home Lite and Home Standard. |
| **M-B** | Six values, one per configuration | The `CHECK` list on `warranty_tier`; its tests | Small while the registry is empty. Needed under T-C. |
| **M-C** | **[proposal]** A terms table, keyed by tier (and by market under T-D), each term with its source beside it, from which the database computes `warranty_expires` | A new table and a trigger like `np_warranty_registration_dates()`; tests like those of `REQ-WARR-05` (f) | Combines with M-A or M-B. Moves the term out of the registry service's code into a row that cannot be written without its source. |

**Two recommendations the record supports** (both **[proposal]**):

1. **M-C, whichever value set you choose.** The schema already says every date is computed by the database and a value
   written by hand is replaced; `warranty_expires` is the one date that breaks that **[checked]**. `REQ-WARR-05` (f) already
   refuses a retention period without its source, for the reasons `CLAUDE.md` §18 and §19 give **[checked]**; a term is
   the other half of the same date.
2. **Drop the `DEFAULT 'STANDARD'`.** A registration that omits its tier silently takes `STANDARD`'s term. For a Home
   Premium owner that shortens the warranty and the retention date both. The registry already fails closed on a market
   with no period (`REQ-WARR-05` (b)) **[checked]**; a missing tier should be refused the same way.

**Q2 (b): what proves the tier.** The helmet cannot say which configuration it was sold as. Every configuration carries the
full L1 carrier and differs by tiles and accessories (`NP-REG-UPG-001` §2.2) **[checked]**, and `DEVICE_TIER` says only T1
or T2 **[checked]**. So the tier comes from the sale: typed by the owner, read from a code in the box, or supplied by the
retailer **[assumed]**. Typed alone, an owner can claim Home Premium. Which of these is Product's and Software's, with
you; it needs an answer before the registration screen is built (`OI-PRIV-103` (1)).

## 6a. Q2′: what keys the term in the registry (open)

With one rule, `warranty_tier` no longer chooses a term, but the schema still writes one of four values at every
registration, `STANDARD` by default (`UC-277`) **[checked]**. A better warranty for predictive-maintenance subscribers, if
adopted (A2), would key on a fact about the registration, not the configuration.

| | Option | Cost |
|---|---|---|
| **K-1** | **[proposal]** A terms table keyed by market: the one rule, raised where counsel names a market's floor (A2), each figure with its source, from which the database computes `warranty_expires` = `purchase_date` + the market's term. `warranty_tier` stays as the configuration sold, read by no date, and loses its default | A table, a trigger like `np_warranty_registration_dates()` and tests like those of `REQ-WARR-05` (f). Q2 (b) (what proves the configuration) still has to be answered for the column to be true |
| **K-2** | As K-1, and `warranty_tier` is removed | The same, less one column. Nothing in the registry would then read the configuration; `device_model` stays. A column nothing reads, beside an owner's identity, is what data minimisation (GDPR Art. 5(1)(c)) asks to drop **[assumed]** that a configuration with an identity is personal data |
| **K-3** | The term stays in the registry service's code, which writes `warranty_expires` | No schema change. It breaks the schema's own rule that every date is computed by the database, and a figure in code carries no source beside it |

**Recommendation:** K-1 or K-2, and either way no `STANDARD` default, for the reasons of §6 (the schema's rule, the
`REQ-WARR-05` (f) pattern, failing closed as `REQ-WARR-05` (b) does). Between K-1 and K-2: none; it turns on whether
anyone needs the configuration sold. A subscriber benefit, if adopted, needs a key of its own, and the CHAR-4 question
`OI-SVC-01` §0a raises comes first.

## 7. Q3: when a term starts

> **Answered 2026-12-10:** S-A, from the original purchase, never reset by a swap (`OI-SVC-01` C4); and a helmet never
> registered has a warranty and is registered when it comes in for warranty work (B1). What is left is §7a. The options
> below are the trail.

| | Option | Cost |
|---|---|---|
| **S-A** | From the purchase date | The usual reading of a warranty **[assumed]**. `purchase_date` is nullable and typed by the owner **[checked]**, so a registration with no purchase date has no expiry: S-A alone needs the purchase date made required, and an unverified typed date still sets the term. |
| **S-B** | From the registration date | Always present and set by the database **[checked]**. A helmet registered late (a clinic's stock, a gift) gets a later expiry, so a longer retention (§4.1) and a longer reporting period (§4.2). It makes the term depend on registering, and registering is the SHDR contract (`OI-PRIV-101`, `CLAUDE.md` §5.1) **[checked]**: see Q3 (b). |
| **S-C** | From the purchase date when given, otherwise the registration date | Works with the schema as built. Two paths to state in the warranty and the notice. A late registrant who gives no purchase date gets S-B's later expiry. |

**Q3 (b): does a helmet that is never registered have a warranty?** Under S-B, coverage exists only from registration.
Since `OI-PRIV-101`, registering means sending the helmet's reports, so S-B would make warranty coverage conditional on
SHDR reporting. Counsel already has the question whether registration may be conditional on reports (`OI-PRIV-85` S3, S5);
S-B adds whether the *warranty* may be (C3). If a never-registered helmet keeps a warranty from purchase, a claim on it
needs proof of purchase and has no registry row, which `OI-PRIV-85` §8 assumes is possible **[checked]** that brief's
assumption.

**Recommendation:** none between S-B and S-C, which turn on C3. S-A alone fails for every registration with no purchase
date, which the schema allows **[checked]**.

## 7a. Q3′: a purchase date for every registration (answered 2026-12-10)

> **Answered 2026-12-10 by the principal**, in these words: "original purchase date is all that matters for the warranty
> period. That should be known by NeurOne when the helmet is shipped. A purchaser registering the helmet may not be the
> original purchaser - and so the purchase date they give may not be the original purchase date. Since the helmet may be a
> gift, the original purchaser may not be the first warranty owner. When the helmet is first registered, the purchase
> transaction ID should be used (specified on the receipt - including gift receipts) to indicate that the party
> registering is the legitimate warranty owner."
>
> So:
> - **The date is NeurOne's, never the registrant's.** `purchase_date` comes from NeurOne's record of the sale, so D-1
>   (the owner types it) and the owner-date fallback of D-3 both fall away. The question of an owner who does not know the
>   date falls away with them.
> - **The purchaser and the first warranty owner may be different people** (a gift).
> - **The first registration carries the purchase transaction ID** from the receipt. A gift receipt shows it too. The ID
>   proves the registrant is the legitimate warranty owner.
>
> The ruling needs things the record does not yet have; they are Q3″, §7b. The options below are the trail.

C4 counts the period from the original purchase, so `warranty_expires`, and with it the retention date, cannot be computed
without a purchase date. `purchase_date` is nullable and typed by the owner **[checked]**. Under B1 a helmet may be
registered only when it comes in for warranty work, possibly long after purchase **[checked]** the ruling.

| | Option | Cost |
|---|---|---|
| **D-1** | **[proposal]** The purchase date is required at registration, as typed by the owner; proof (a receipt) is checked by the Depot when a claim is made | `purchase_date` becomes `NOT NULL`. The registry holds a date nobody has checked, so a wrong one gives a wrong retention date until corrected; a correction recomputes `retain_until` on the same write **[checked]** (the trigger runs on every update) |
| **D-2** | Required, with proof at registration (a receipt uploaded, or the retailer's record) | The registry would hold a receipt or retailer data beside the owner's identity, which is more personal data than it holds now (`REQ-WARR-01` to `-04`), and the app cannot verify a receipt **[assumed]** |
| **D-3** | NeurOne's own sale record where NeurOne sold the helmet; the owner's date otherwise | Two sources to state in the terms. No NeurOne sales system is designed **[assumed]** |

**And when the owner does not know the date:** refuse the registration, or take a conservative date. An early date (for
example the month of manufacture) shortens the warranty; a late one lengthens the retention. No recommendation.

**Recommendation:** ~~D-1.~~ (Not taken: the ruling makes the date NeurOne's.) C4 needs a date for every expiry; A4 already puts every claim decision at the Depot, which is
where proof can be checked; and holding no receipt keeps the registry as small as `REQ-WARR-01` to `-04` make it.

## 7b. Q3″: what the purchase transaction ID needs (answered 2026-12-10; the override's record is `OI-PRIV-111`)

> **Answered 2026-12-10 by the user**, relayed by the session that raised this item, in these words: "(a) all; (b)
> recommendation accepted; (c) only works once ; (d) we need some way to manually override the system. The clerk might
> verify that the party registering is the party who made the purchase. However this is done, we keep a record that it
> was a manual override and who authorized it.; (e) correct"
>
> **Clarified the same day by the user**, on (a) and (d): "(a) even if there is no money exchanged, shipping out a helmet
> to an end user requires a transaction ID - that transaction ID goes on the shipping documents. Date isn't a good
> substitute because we might ship multiples in a day. (d) the party doing an override will be either a NeurOne or
> partner employee, not a warranty owner. Warranty owners can never authorize an override on a helmet they want to be the
> warranty owner of."
>
> How each is read:
> - **(a) Every helmet shipped to an end user has a transaction ID, whether or not money changes hands, and the ID is
>   printed on the shipping documents.** A date is not a substitute, because several helmets can ship on one day.
>   - **R-3 is withdrawn.** It would have run a reseller-sold helmet's period from NeurOne's shipping date to the reseller.
>   - **NeurOne's own sales and shipments (R-1) and resellers' reports (R-2) both feed the sale record.** NeurOne ships
>     a reseller's stock to the reseller, not to an end user, so a reseller-sold helmet's ID is the reseller's and reaches
>     the sale record by the reseller's report **[assumed]**, which is how "all" is read.
>   - **A helmet whose sale was never reported** has no ID in the sale record, so its first registration goes by (d).
>   - **Consequence [assumed]:** a helmet shipped as a swap-out replacement is shipped to an end user, so it gets an ID
>     too. Its period still runs from the original purchase (`OI-SVC-01` C4), so its sale record must carry that purchase's
>     date, not the replacement's shipping date.
> - **(b)** The recommendation, as stated below. The sale side answers only whether the ID matches the serial, and the
>   date. The registry keeps no transaction ID, and the sale side learns nothing about who registered.
> - **(c) T-2.** The ID proves the first registration once, and is then spent. **A later registration** has two routes:
>   transfer (`OI-SVC-10`) or the override in (d). That covers the same owner coming back after an end too. The
>   `OI-PRIV-104` Q3 path (a new token on an admin-signed command) gives a new token. It proves no owner: the end
>   removed the owner key with the identity (`NP-FW-EMMC-002` §A.4a (2)) **[checked]**.
> - **(d) A manual override, authorized only by a NeurOne or service-partner employee**, never by a warranty owner. **A
>   person can never authorize an override on a helmet they want to own.** The employee may verify that the person
>   registering is the person who made the purchase. **The way it is done is left open, and every override is recorded as
>   an override, naming the employee who authorized it.** Where that record lives, what else it may hold and how long it
>   is kept are **not decided**. They are `OI-PRIV-111`, together with these points the ruling does not settle:
>   - an employee who checks the registrant against the purchaser sees both identities together. *(Corrected
>     2026-12-10: this first said it was "the join (b) keeps apart". It is not. (b) governs only what the automated
>     registration call passes between the sale record and the registry; there is no rule that the purchaser and the
>     registrant are never joined, and the principal ruled under `OI-PRIV-111` Q2 that the employee may see both.)*
>   - a gift recipient with no receipt is not the purchaser, so that check cannot pass for them;
>   - which partners' employees may override (the Depot, tier A and B service partners, a tier C desk), and how the
>     employee is identified in the record;
>   - whether the record outlives the registration it authorized, since an end erases the owner's identity at once
>     (`REQ-WARR-08`) **[checked]**;
>   - that nothing in it reaches the SHDR or the fleet (`CLAUDE.md` §5.1, §6.0).
> - **(e)** Confirmed: every receipt shows the transaction ID, gift receipts included, and so do the shipping documents
>   ((a)).
>
> The options below are the trail.

The document set has no purchase transaction ID, no sales system, and no receipt format. The only "transaction IDs" in it
are [PostgreSQL](../GLOSSARY.md#postgresql)'s row `xmin` (`REQ-SHDR-14`), a different thing **[checked]**. The ruling therefore needs five things.

**(a) A sale record for every helmet.** It holds the serial, the purchase date and the transaction ID. "Known when shipped"
holds where NeurOne sells to the purchaser. **If a reseller sells the helmet**, NeurOne ships to the reseller and knows that
shipping date. It does not know the purchaser's date or the reseller's transaction ID **[assumed]**. The document set names
retail partners only as service desks (`service-tier-c-retail-triage.md`) and says nothing about who sells helmets
**[checked]**.

| | Option | Cost |
|---|---|---|
| **R-1** | NeurOne sells every helmet itself | The question does not arise. It fixes the sales channel, which is a commercial choice beyond this item |
| **R-2** | Resellers report each sale to NeurOne under contract: serial, date and their transaction ID | A data feed and a contract term per reseller. The reseller's receipt must show an ID that NeurOne holds |
| ~~**R-3**~~ (withdrawn, §7b) | A reseller-sold helmet's period runs from NeurOne's shipping date to the reseller | No feed. The owner's warranty is shortened by however long the helmet sat in stock. Whether that is lawful is counsel's (C1, C2) |

No recommendation: this is the sales model.

**(b) What passes between the sale record and the registry.** **[proposal]** The registration sends the serial and the
transaction ID. The sale side answers only whether they match, and the purchase date. The registry keeps the date and
not the ID. The sale side learns that the transaction was used for a registration, and nothing about who registered.
**Cost and reason:** in the gift case the purchaser and the warranty owner are different people. Under this rule the
registry never learns who bought the helmet, and the sale record never learns who owns it. Holding the ID beside the
owner's identity would add to what `REQ-WARR-01` to `-04` let the registry hold; that the ID is personal data once the
sale record links it to the purchaser is **[assumed]**. **Recommended.** Whether the ID can be used more than once turns
on (c).

**(c) Registrations after the first.** The ruling covers the first registration. Two kinds come later:
- **Re-registration by the same owner** after an end: under the `OI-PRIV-104` Q3 ruling, a new token on an admin-signed
  command **[checked]**.
- **Registration by a new owner** after the helmet is sold on or given on. That is warranty transfer, which `OI-SVC-10`
  owns **[checked]**.

What proves the right in either case?

| | Option | Cost |
|---|---|---|
| **T-1** | The transaction ID again, each time | Whoever holds the receipt may register, so a helmet sold on with its receipt carries its proof. A copied or photographed receipt proves as much as the original, and a registration can be displaced by anyone who has seen the receipt |
| **T-2** | The ID proves the first registration only; it is then spent. A later registration needs the previous owner's end or transfer (`OI-SVC-10`), or comes in through the Depot under B1 | Closes the copied-receipt path after the first registration. A second-hand buyer whose seller never registered can still use the unspent ID |

No recommendation: this belongs with `OI-SVC-10`'s transfer rules. Both options keep (b).

**(d) No receipt.** If the receipt is lost, or a helmet comes in for warranty work under B1 without one, NeurOne still
knows the date from the serial, so the period is unaffected. Nothing, though, proves that the person presenting the helmet
is its owner.

| | Option | Cost |
|---|---|---|
| **L-1** | The Depot does the work and registers the helmet to the person who presented it | The warranty follows the helmet, not the person. A finder or a thief can register a helmet nobody else has registered |
| **L-2** | The Depot does the work and registers no one | No registration means no reports and no contact for a predicted fault, until someone registers with the ID |
| **L-3** | Other proof: for example, the purchaser confirms through the sale record's contact details | Uses the purchaser's contact details for a purpose the sale did not state **[assumed]**, and fails for a purchaser who cannot be reached |

No recommendation.

**(e) The receipt.** Every receipt shows the transaction ID, gift receipts included. That binds NeurOne's checkout and,
under R-2, each reseller's. It goes with the sales system in (a).

The registration call changes with the ruling. It carries the transaction ID, and the date comes from the sale record, not
from the owner. That call is the one the user ruled on under `OI-PRIV-104` (`NP-FW-EMMC-002` §A.4a, `REQ-SW03-23`)
**[checked]**. With (b) and (c) answered, the change is made there in the same [pull request](../GLOSSARY.md#pull-request) as this answer (§12).

## 8. Q4: an upgrade within a tier

> **Overtaken 2026-12-10:** with one rule (`OI-SVC-01` A2) an upgrade does not change the helmet's term, and a swap does
> not reset it (C4). What is left is §8a. The options below are the trail.

**What an upgrade is.** Within T1, Core → Home Lite → Home Standard adds tiles and changes no base hardware
(`NP-REG-UPG-001` §2.2) **[checked]**. Home Standard → Home Premium differs by the EC lens, the two-year term and priority
support (`commercial-model.md` §2.1) **[checked]**, so that step is partly the purchase of a warranty. Pro Entry → Pro Full
stays inside T2 and adds the [TMS](../GLOSSARY.md#tms) applicator, its supply and software (`service-network.md` §8.2 note) **[checked]**. An
upgrade is a serial event already, because the charger policy auto-includes the new configuration's charger by serial
number (`commercial-model.md` §2.2; `NP-PWRSRC-001` §14.2) **[checked]**. No upgrade crosses T1 to T2; a T2 is a new unit
with its own registration, and modules carry over to it (`CLAUDE.md` §1, `REQ-UPG-03`) **[checked]**.

| | Option | Registry effect | Cost |
|---|---|---|---|
| **U-A** | The helmet keeps the term it was sold with; an added module carries a warranty of its own | None to the registration | The registry has no module rows, so a module's warranty needs its own record. A record keyed by a tile [UID](../GLOSSARY.md#uid) beside the owner's identity would tie module to owner, and a tile UID is SHDR-class (`NP-REG-UPG-001` §7.4 row 7, `OI-UPG-07`) **[checked]**: proof of the module's purchase is the lighter path **[assumed]**. A module that carries over to a new T2 keeps its own warranty under U-A. |
| **U-B** | The helmet takes the new configuration's tier and term, counted from the original start | An update of `warranty_tier` and `warranty_expires`; `retain_until` follows on the same write **[checked]** | One registry write per upgrade, from the serial event. Retention and reporting lengthen only by the difference between the two terms. |
| **U-C** | The helmet takes the new tier and a fresh term from the upgrade date | As U-B | The longest retention and reserve. Buying the cheapest addition restarts the whole helmet's warranty **[assumed]**. |

**Q4 (b): Home Standard → Home Premium.** Does an owner who buys the EC lens later get the two-year term, or is the term
only for a helmet sold as Home Premium? This is Product's with you.

**Recommendation:** none; the record decides nothing here. U-A and U-B need no schema change beyond Q2's.

## 8a. Q4′: a module bought later (open; Product, with you)

With one rule, an upgrade changes nothing for the helmet. Left: a module or accessory bought on its own later (a tile, a
lens, an accessory). The registry has no module rows **[checked]**, so neither option below changes it; proof of the
module's purchase is checked at a claim.

| | Option | Cost |
|---|---|---|
| **M4-1** | The module carries the same rule from its own purchase | A module outlives the helmet's cover, which the Depot must be able to tell from the module's proof of purchase |
| **M4-2** | The module is covered only within the helmet's remaining period | Simple, but a module bought late has little cover. Whether that is lawful is counsel's (C6) |

`OI-SVC-01` §0b (e) recommends covering a NeurOne module from another configuration and excluding a non-NeurOne accessory,
not yet ruled **[checked]**. **Recommendation:** none.

## 9. Q5 (found while writing): the T2 service contract

> **Partly answered 2026-12-10:** a contract counts as a warranty for swaps (`OI-SVC-01` C4). What is left is §9a.

The T2 service contract is "Same-day loaner, priority support, annual calibration" (`commercial-model.md` §2.3)
**[checked]**. It does not say it extends the warranty **[checked]**. `CLAUDE.md` §1 prices it for the tier and §2.1 lists
it on Pro Full only **[checked]**. Its annual calibration visit is also the [ISO 14971](../GLOSSARY.md#iso-14971) re-acknowledgement point
(`NP-PWRSRC-001` D-16) **[checked]**, so it carries a safety role beside its commercial one.

| | Option | Cost |
|---|---|---|
| **K-A** | The contract does not touch the warranty; it buys service only | No registry effect. A Pro Full's term is fixed by Q1. |
| **K-B** | While the contract is paid, the warranty runs with it (a rolling term) | `warranty_expires` moves at each renewal and `retain_until` follows **[checked]**; retention and reporting last as long as the contract plus counsel's period. The registry needs a renewal write, and a lapse must be told to it. |

Also: **does the contract apply to Pro Entry?** "Priority support" on Home Premium is support, not a term **[checked]**
(a separate item in the row), and does not bear on Q1.

**Recommendation:** none.

## 9a. Q5′: the service contract and the expiry date (open)

C4 counts a contract as a warranty for swaps. The registry keeps a registration until `warranty_expires` plus the market's
period (`REQ-WARR-05` (a)) **[checked]**. A Pro helmet past its period but under contract can still be swapped, so its
registration must outlive `warranty_expires` while the contract runs, or the swap has no registration to move to the new
serial (`OI-SVC-01` §0c point 6, `OI-SVC-10`).

| | Option | Cost |
|---|---|---|
| **C-1** | The contract moves `warranty_expires`: at each renewal, the later of the purchase-based expiry and the contract's end | One write per renewal and per lapse; retention follows. `warranty_expires` then means "covered until", which the published terms and the notice must say |
| **C-2** | A contract end date beside `warranty_expires`, with `retain_until` computed from the later of the two | A column, a trigger change and its tests (`REQ-WARR-05` (a) amended). Keeps the warranty's expiry meaning what the terms say |

Either way the contract system, not yet designed, must tell the registry of each renewal and lapse **[assumed]**. Also
still open from §9: **does the contract apply to Pro Entry?** **Recommendation:** none.

## 10. For counsel: the market floors (C1 to C7)

The principal chose privacy and consumer-law counsel for the registry's periods (`OI-PRIV-85` P3) **[checked]**, and the
registration period counsel sets there is counted from the warranty's expiry (R1) **[checked]**. **Recommendation:** send
these with `OI-PRIV-85` §3 to §5, in the same pass, for the same markets: the US, the EU/EEA (all member states at once),
the UK and Canada, both tiers (`OI-PRIV-85` P1, P2) **[checked]**.

| | For counsel | Background (unconfirmed) |
|---|---|---|
| **C1** | In each market, does any law set a minimum length for a **manufacturer's** written warranty or commercial guarantee? *The same question as `OI-SVC-01` A2's floor ("if a market has a statutory minimum, ours is at least that"): send it once, for both.* | **US:** the Magnuson-Moss Warranty Act (15 U.S.C. §2301 ff.) appears to set no minimum length, but requires a written warranty to be designated "full" or "limited". **EU:** Directive (EU) 2019/771 Art. 10 makes the *seller* liable for two years from delivery; Art. 17 binds a commercial guarantor on its own terms, and a producer's guarantee of durability makes the producer directly liable for its period. **UK:** the Consumer Rights Act 2015 rights run against the trader; s.30 makes a guarantee binding. **Canada:** provincial; Québec's Consumer Protection Act has a legal warranty that goods last a reasonable time. |
| **C2** | If NeurOne also sells directly (its own store), it is the seller too (`OI-PRIV-85` §8). Which seller duties then apply, and does any of them set the floor the registry's term must carry? ~~If a reseller sells the helmet, may its period run from NeurOne's shipping date to the reseller (§7b, R-3)?~~ (moot: R-3 withdrawn, §7b.) | `OI-PRIV-85` §4 lists the limitation periods (UK six years, Scotland five; EU national) |
| **C3** | ~~May a term start at registration rather than purchase or delivery?~~ (moot: it runs from purchase, `OI-SVC-01` C4.) May warranty **work** require registering (`OI-SVC-01` B1), now that registering means sending the helmet's reports (`OI-PRIV-101`)? | **US:** the [FTC](../GLOSSARY.md#ftc)'s rule on [warranty registration](../GLOSSARY.md#warranty-registration) cards (16 [CFR](../GLOSSARY.md#cfr) §700.7) appears to bar requiring a returned card as a condition of a *full* warranty, and to require a *limited* warranty that does so to say so clearly. Ties to `OI-PRIV-85` S3 and S5. |
| **C4** | **US:** does the length of the written term limit how long implied warranties last, and does that differ by state? | Magnuson-Moss appears to let a *limited* warranty limit implied warranties to its own duration, if reasonable; some states vary this (California's Song-Beverly Act is often cited) |
| **C5** | Do the answers differ for **T2**, which is often bought by a clinic, a business buyer that consumer law may not reach (`CLAUDE.md` §6.0)? | — |
| **C6** | A module bought later (Q4): does its sale start a legal guarantee of its own, and does it touch the helmet's? | — |
| **C7** | What must the published warranty statement say in each market (for example the EU's statement that the seller's legal remedies are unaffected, Directive 2019/771 Art. 17(2))? Not needed for the registry; needed before the terms are issued (`OI-SVC-01`) | — |

## 11. What is assumed

- That the warranty is NeurOne's commercial guarantee as manufacturer (`OI-PRIV-85` §8's assumption, carried here).
- That a deleted registration's token leaves the live list, so the term bounds reporting (§4.2).
- That a term is not a price under `OI-COST-10` (§4.3).
- That the tier comes from the sale, since the helmet cannot report its configuration (§6, Q2 (b)).
- ~~That Home Premium's two years implies a shorter base T1 term (§5).~~ Overtaken by the one-rule ruling (`OI-SVC-01` A2).
- That a reseller would not know, or tell NeurOne, the purchaser's date or transaction ID unless a contract required it (§7b (a)).
- That a purchase transaction ID becomes personal data once a sale record links it to a purchaser (§7b (b)).

## 12. What happens on an answer

- **The period** comes from `OI-SVC-01` A2. When it is set, it is written with its source beside the schema: in the terms
  table if Q2′ is K-1 or K-2, otherwise in the registry service. A period set without a source takes a row in
  `docs/status/unjustified-choices.md` (`CLAUDE.md` §19). `UC-276` (Home Premium's two years) moves to the "Justified or
  retired" table once the listing is reconciled with the one rule, and `UC-277` (the tier values and the default) once
  Q2′ is answered.
- **Q2′, Q3′ and Q5′ change the schema** (a terms table, `purchase_date NOT NULL` and set from the sale record, never by
  the owner, no `STANDARD` default, possibly a contract end date). Each is built and tested like `REQ-WARR-05`, probably
  as new `REQ-WARR` rows, before the first registration is stored (§5).
- **The Q3′ and Q3″ rulings change the registration call** (`NP-FW-EMMC-002` §A.4a (1), `REQ-SW03-23` (c)). It carries
  the purchase transaction ID, the owner no longer types a date, the registry checks the ID against the sale record once
  and keeps the date, not the ID, and a spent or unmatched ID is refused with the two ways on (transfer, or a recorded
  override by a NeurOne or partner employee). **Written there in the same pull request as the Q3″ answer** (2026-12-10).
  The rulings also need a sale record fed by NeurOne's own shipments and by resellers' reports, and receipts and shipping
  documents that show the ID (Q3″ (a), (e)). Neither is designed, and the sale record is part of this item's close
  condition below. The override's record is `OI-PRIV-111`.
- The Home Premium row of `commercial-model.md` §2.1 is changed if the one rule makes its "2yr warranty" line wrong.
- The term part of `OI-SVC-01` and this item close together. The tier C and Depot documents take the terms when the
  service owner issues them.
- `OI-PRIV-85` R5's notice wording can then state the whole rule: one period from purchase, plus counsel's period.
- **`OI-PRIV-110` closes** when the registry can compute every registration's expiry: the period with its source, the key
  Q2′ chooses, a purchase date on every registration taken from NeurOne's sale record (Q3′ and Q3″ ruled; the sale record
  and the reseller reports that feed it specified), and the contract's effect on the expiry decided (Q5′), all written
  beside the schema. Proving ownership (the override and its record) is `OI-PRIV-111`'s and does not hold this item open.

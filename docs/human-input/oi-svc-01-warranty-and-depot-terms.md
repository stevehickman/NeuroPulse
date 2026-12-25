# Principal and counsel question for review: OI-SVC-01, the warranty terms, the partner-app record and the Depot's shipping, turnaround and loaner terms

**Status:** PARTLY ANSWERED 2026-12-10 by [the principal](../GLOSSARY.md#the-principal) (the service owner). **Ruled:** A1, A4, A6, B1 to B5, C1 to C5 (section 0). **Ruled as a rule, not yet as a figure:** A2 (one rule for every configuration; the period is not set, section 0a). **A3 ruled 2026-12-20** (the recommendations of section 0b accepted as drafted; counsel words them per market, section 0d). **Open:** A5 (the ruling on B1 answers it in effect; one point to confirm), the period itself (A2), each market's statutory minimum (counsel), and the new questions the rulings raise (section 0c, `OI-SVC-10`). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software and Documentation (a Claude Code session, 2026-12-09), for `OI-SVC-01` (owning entry `docs/external-facing/service-procedure-intake.md`).

**To:** the principal (service owner), with Operations for Part C, with consumer-law counsel for Part A (the same counsel, one pass per market, as `OI-PRIV-85`) and with the Privacy Lead for Part B. Names to be assigned.

**Response needed:** for each question, the option chosen or your own, a short rationale (`CLAUDE.md` §18), conditions that would reopen it, and the reviewer's name, role and date.

**Why now:** a retail desk (tier C) can take a helmet in and route it, and then it has nothing to say. It cannot give a warranty decision, a time or a shipping instruction, because the tier C and Depot documents say those "have not yet been issued", and the drafts must not invent them. The intake form and the shape of the hand-off are written now (`service-procedure-intake.md` §3 and §5). This file asks for what they cannot supply.

## 0. Rulings (the principal, 2026-12-10)

Recorded as given. The questions below this section are kept as the trail.

| Q | Ruling |
|---|--------|
| **A1** | **A, only the [warranty owner](../GLOSSARY.md#warranty-owner).** A transfer of ownership includes a transfer of the warranty, so a **transfer process** is needed. It must verify with the prior warranty owner that the new owner is in fact the helmet's new owner. (The process is not designed: `OI-SVC-10`.) |
| **A2** | **One rule for every configuration.** The principal will consider an argument that subscribers to the [predictive maintenance](../GLOSSARY.md#predictive-maintenance) service get a better warranty. If a market has a statutory minimum, ours is at least that. A period estimated from materials, manufacturing method and expected use is to be analysed and proposed (section 0a). Once predictive maintenance gives experience data, the period is adjusted. |
| **A3** | Recommendations asked for (section 0b). |
| **A4** | **A, the Depot only**, at least initially. It may change with experience. |
| **A5** | Not ruled separately. The ruling on B1 covers it: the partner can verify whether a helmet is, or has ever been, registered. See section 0c, point 2. |
| **A6** | **Agreed:** counsel per market writes the terms. |
| **B1** | **C: the warranty owner's registered contact is used; the desk records none.** [Warranty registration](../GLOSSARY.md#warranty-registration) necessarily requires contact information. A helmet that is not registered is registered when it is presented for warranty work. A partner can verify whether a helmet is, or ever has been, registered. |
| **B2** | **Held by NeurOne, displayed in the partner app.** |
| **B3** | Because NeurOne holds the records and shows them in the partner app, they can always be looked up by serial number. When a helmet arrives at a location, entering its serial number in the partner app brings up its service history. The partner app also shows a receiving partner what to expect to receive. |
| **B4** | As recommended: tiers A, B and C see their own cases; the Depot sees all; no one else. Retention is set per market by counsel. |
| **B5** | **Agreed:** the safety report is a flag on the form, not a field. |
| **C1** | **C:** a partner consolidates and ships. |
| **C2** | Helmets are shipped back **in bulk to partners**. Each helmet's warranty record includes its **state when returned**. |
| **C3** | **No turnaround time is promised initially.** It may change with experience. |
| **C4** | **No loaner program.** A helmet under warranty is **swapped for an equivalent** ([T1](../GLOSSARY.md#t1) for T1, [T2](../GLOSSARY.md#t2) for T2); the person backs up the old helmet and restores onto the new one. **The warranty period always runs from the original purchase and does not reset on a swap.** A helmet not under warranty gets no swap and no free loaner. **A contract on a helmet counts as a warranty for swap-out purposes.** |
| **C5** | The helmet is **held unopened until NeurOne authorizes action**. At a minimum, NeurOne records a detailed account from the warranty owner. |

### 0a. A2: what can be derived now, and what cannot

The principal asked for an estimate from materials, manufacturing method and expected use. **None can be made from what the repository holds**, and a figure written here would be a default with no derivation (`CLAUDE.md` §18).

- **No hardware is committed** (`CLAUDE.md`, status line), so there is no [bill of materials](../GLOSSARY.md#bom), no supplier part, no manufacturing method and no test result.
- **What exists are design allowances, each a target for one part:** the zone-module connectors rated for 1,000 insertion cycles, the [eMMC](../GLOSSARY.md#emmc) at 30,000+ program and erase cycles, the [potting](../GLOSSARY.md#potting) at 1,800+ thermal cycles, the [supercapacitor](../GLOSSARY.md#supercapacitor) allowed 50% degradation over 5 years, the aluminium audio bayonet "for device lifetime" (`docs/reference/durability-maintenance.md`). None is a measured life, none states a use rate, and none is a period for the whole helmet. The shortest-lived part sets the helmet's, and which one that is has not been measured.
- **Expected use** is the missing term: sessions per week and minutes per session are protocol-dependent and not stated as a design figure in any document I read.

**Method that would give a derived period once there is data** (for the principal to accept or change):
1. List the wear-out parts (connector cycles, gasket compression set, eMMC write endurance, supercapacitor, optical output, fit-system parts).
2. For each, a life in the units it is rated in, and a use rate in the same units (insertions per year, writes per day, thermal cycles per session). Divide.
3. The warranty period is the **smaller of** the shortest part life with its margin and the point where the early-failure rate has been measured to be low. The early-failure rate comes from first-article and reliability testing (`np_fai_001`) and then from predictive maintenance data, as the principal said.
4. **A statutory minimum is a floor** that counsel states per market. Whatever the derivation gives, the period is at least the highest floor among the four launch markets, or the terms differ by market (a decision the principal has not made; the ruling is one rule for every configuration, so one rule for every market is the plain reading).

**Until step 3 has data, a period is a choice with no derivation.** If the principal sets one before that, it is recorded in `docs/status/unjustified-choices.md` (`CLAUDE.md` §19) with its reason and the cost of changing it (§18, an economic bound). **[Home Premium](../GLOSSARY.md#home-premium)'s "2yr warranty"** in `docs/reference/commercial-model.md` is a retail listing, not a decision, and now sits beside a ruling of one rule for every configuration: either that figure becomes the rule, or the listing changes. That is the principal's call and no document is edited for it here.

**The better warranty for predictive maintenance subscribers** needs care before it is argued. Registering a helmet is already the owner's contract for predictive maintenance, and its price is the [SHDR](../GLOSSARY.md#shdr) (`CLAUDE.md` §5.1, `OI-PRIV-101`), so every registered helmet reports. A second tier would be a benefit for a narrower opt-in, which is the [characterisation cohort](../GLOSSARY.md#characterisation-cohort), and that cohort is bound by non-coercion (CHAR-4): participation buys earlier and better maintenance prediction, never baseline safety (`docs/reference/data-architecture-detail.md` §5.2). A longer warranty for participants is a benefit of a different kind. Whether it counts as the inducement CHAR-4 guards against is the Privacy Lead's and the principal's question, and it is not answered here.

### 0b. A3: recommendations (accepted 2026-12-20, section 0d; counsel words them per market)

Each is a proposal for counsel to word per market. "Case by case at the Depot" follows A4: only the Depot decides.

| Item | Recommendation | Reason |
|------|----------------|--------|
| (a) Damage from a drop or knock | **Decided case by case at the Depot**, after the impact inspection. Not excluded by a blanket rule. | Every drop is already routed to an inspection and no partner may call a helmet safe (`OI-SVC-04`); a blanket exclusion would be decided before anyone knows the cause. |
| (b) Consumables (sleeves, tips, pads, foam) | **Wear is excluded; a defect present on arrival or before its measured replacement point is covered.** | Consumables are replaced on a measurement (`CLAUDE.md` §2.3), so wear is expected; a part failing before its trigger is a defect. |
| (c) Parts an owner swaps alone ([zone module](../GLOSSARY.md#zone-module), lens, hub fan) | **Covered for defect.** Damage caused in swapping is decided at the Depot like any other damage. | Owners do these without a visit by design, so a defect in the part is not the owner's. |
| (d) Opened or repaired outside the network | **Excluded, with counsel to say whether any market limits that exclusion.** | The network exists so that repairs follow a procedure; I have not checked what consumer law allows and this is for counsel. |
| (e) A module or accessory from another configuration | **Covered if it is a NeurOne module or accessory** (modules carry over by design, `REQ-UPG-03`); **a non-NeurOne accessory is excluded.** | A module that fits any unit of its tier is the design. |
| (f) Pro (T2) with and without a contract | **Per C4: a contract counts as a warranty for the swap.** Out of warranty and without a contract: no swap and no loaner. | The principal's ruling. |

### 0c. New questions the rulings raise

These are not asked of anyone yet; they are `OI-SVC-10` (`docs/status/pending-decisions.md`).

1. **The warranty-transfer process** (A1). Verifying with the prior owner needs a channel to a person who may not respond. Ending a registration erases the record tying the serial to its owner (`OI-PRIV-101`), so a transfer must happen before the old owner ends theirs or the link is already gone. What the new owner sees of the old one, and what happens if the prior owner is a clinic that no longer exists, are open.
2. **"Ever been registered"** (B1). A partner learning that a helmet *was* registered needs NeurOne to keep that fact after a registration ends, but ending it erases the owner link by decision. Whether a one-bit "was registered" survives that is a retention question for the Privacy Lead and counsel (`OI-PRIV-85`, `OI-PRIV-105`). The partner should see registered or not, never a name.
3. **Registering at the desk** (B1). Registration is the owner's act and their consent for the helmet (`REQ-SHDR-08`, `CLAUDE.md` §6.0). A desk registering a helmet for a person who has not consented to SHDR upload would put a partner in the owner's place. The ruling says it "needs to be registered when presented"; how, without the desk consenting for them, is not designed.
4. **Looking up any serial** (B3). If any partner can bring up any helmet's service history by its serial, the history of a helmet the partner has never seen is readable. The history holds equipment facts and a complaint about the equipment, no health data, but a serial is printed on the outside of every helmet. Who may look up, whether each look-up is logged, and whether a history shows only after a helmet is scanned in, are open (Security, Privacy Lead).
5. **The owner's detailed account** (C5). Where a person describes harm, the account is information about the person. The defining test puts it in [UHDR](../GLOSSARY.md#uhdr), which NeurOne never accesses, "not for support, engineering, research, or regulatory submission" (`CLAUDE.md` §5.1). The safety-report ruling (`OI-SVC-08`, 2026-12-10) has the partner app take a form with a receipt and NeurOne take the details from the person. **Where that account is kept and who reads it is a conflict with §5.1** that only the principal can settle; it is not made as a detail, and nothing here assumes it. The partner still writes nothing about anyone's health.
6. **The swap** (C4). The new helmet has its own serial and the warranty follows the *original* purchase, so the registration, the owner's consent per helmet and the SHDR link must move to the new serial (`OI-PRIV-105`). A helmet that will not start cannot be backed up at the swap, so the restore relies on the nightly backup the person already has (`CLAUDE.md` §5.1). What is done with the old unit (repaired and resold? with whose warranty?) and whether the person erases it first are open. The reference documents still list a same-day loaner (`docs/reference/commercial-model.md` §2.3, `docs/reference/service-network.md`); the T2 contract's benefits are the principal's commercial decision and are not edited here.
7. **A swap is an "equivalent"** (T1 for T1, T2 for T2). What equivalent means for a configuration (a [Home Standard](../GLOSSARY.md#home-standard) owner who has added modules) needs a rule; modules carry over by the ordinary swap.

### 0d. Rulings of 2026-12-20 (the principal)

Recorded as given. Nothing is built, and no warranty document is written until counsel has worded the terms per market.

| Item | Ruling |
|------|--------|
| **A3** | **The six recommendations of section 0b are accepted as drafted** ((a) to (f)), **counsel to word them per market** (A6). Item (d) keeps its condition that counsel says whether any market limits the exclusion. They take effect as terms only when the warranty document exists. |
| **0c point 1, the transfer process** | **It must also cover a legal name change of the owner and a typo in the registration.** A typo that is never discovered can leave a registration that no one can prove or move, which is the same situation as an owner that no longer exists (a clinic that has closed), so the transfer process has to handle all three: a prior owner who cannot answer, an owner whose name has changed, and a registration entered wrongly. How each is verified is not designed (`OI-SVC-10`); it must not require the desk or the partner to learn a name from the registration (`CLAUDE.md` §5.1). |
| **0c point 3, registering at the desk** | **The desk must get consent to register from the party who brings the helmet in, so a party must be bringing it, and the desk must know whether that party is able to give the consent** (the owner, or someone entitled to act for the owner; a clinic's patient or a courier is not the owner, `CLAUDE.md` §6.0). A helmet with no party present, or whose party cannot consent, is not registered at the desk. How the desk establishes that, and what it keeps, is not designed (`OI-SVC-10`). Consent is the owner's, per helmet (`REQ-SHDR-08`), and the desk never gives it for them. |

### 0e. Ruling of 2026-12-22 (the principal): owner-swapped parts under warranty

Recorded as given. It answers how a part an owner swaps alone (a zone module, a lens, the hub fan) reaches NeurOne (`OI-SVC-04` section 6, point 3) and bears on C1 and C4. Nothing is built.

| Item | Ruling |
|------|--------|
| **The request** | An owner-swapped part can be replaced or returned to NeurOne under warranty for credit. **The owner requests a warranty replacement** from NeurOne. |
| **The shipment** | **The replacement part is sent with a return shipping label for the defective part.** |
| **The charge hold** | **The replacement part is shipped only after a charge hold is placed on the owner's account for the value of the replacement part.** |
| **The release** | **The hold is dropped if NeurOne receives the damaged part within 3 weeks; otherwise the owner's account or credit card is charged.** |

**Not decided, and raised by it (for the principal, counsel and the Privacy Lead):**

1. **The amount.** The hold is "the value of the replacement part", which is a price for a part. A new price is not set before `OI-HEXTILE-06` (`OI-COST-10`, `CLAUDE.md` §2), so no amount is stated anywhere.
2. **What NeurOne holds about payment.** An owner's account or card is personal data. SHDR is linked to the device and the [warranty token](../GLOSSARY.md#warranty-token) only, never to a user's identity (`CLAUDE.md` §5.1), and UHDR is never NeurOne's. So the card details are not kept in either; whether a payment processor holds them and what NeurOne sees is not designed. Registration today holds only the owner's contact (B1), so an "owner's account" that can be charged is new and is the Privacy Lead's to define.
3. **Counsel per market** (A6): card holds and charges, and whether any market limits charging for a part that is returned late.
4. **The 3 weeks.** The figure has no derivation and is registered (`docs/status/unjustified-choices.md`, UC-425).
5. **A returned part that is not covered.** A damaged part is decided case by case at the Depot (A3 (a)). What happens to the hold when the part arrives in time but the claim is refused is not stated.
6. **Who decides before it ships.** The Depot alone decides a claim (A4); the ruling reads as NeurOne deciding at the request and the hold covering the gap until the part returns. Confirm.
7. **A Pro unit under contract** (C4: a contract counts as a warranty for the swap). Whether the hold applies to it is not stated.
8. **"For credit"** is read as the release of the hold. Whether any other credit applies is not stated.
9. **Consumables** are not covered by this: a replaced consumable is not returned unless a manufacturing defect is suspected (`OI-SVC-04`).

### 0f. Ruling of 2026-12-24 (the principal): partners may hold spare modules

Recorded as given, from the `OI-SVC-09` review. **A partner may hold an inventory of spare modules if it chooses to, for faster turnaround. The warranty service has to provide for it: a warranty replacement part goes to the partner when the partner used a part from its own inventory to service a customer.** This amends the 2026-12-10 ruling that replacement modules come through the Depot only (`OI-SVC-07`). Nothing is built.

Not stated, so open:
1. **How the partner reports a spare it used,** and what the warranty service checks before it sends the replacement (the serial of the helmet, the module, the faulty part's return).
2. **Who owns a spare and on what terms it is supplied:** a sale, a loan, or consignment, and what the partner pays for the stock. A price is an `OI-COST-10` matter, and none is set here.
3. **The faulty part's return** from the partner, by the owner-swapped-part rule of 0e (a return label), or another way. Which of them the partner is held to.
4. **Authenticity and type:** a spare must be a genuine NeurOne module of the same type, with its identification intact. Whether the helmet accepts a module it has not met is not defined (`OI-SVC-07`).
5. **Which parts may be stocked.** Pro (T2) units go to the Depot, so no Pro-only module is a partner spare. Whether a consumable may be, and a lens, is not stated.
6. **Counsel per market:** the partner's inventory risk, a partner's obligations as a holder of NeurOne parts, and the warranty terms for a part fitted by the partner.

### 0g. Ruling of 2026-12-24 (the principal): a service request is a warranty claim

Recorded as given, from `OI-SVC-08` Q4. **A service request or a safety report is the same process as a warranty claim. The only difference is who pays for it.** Nothing is built.

Not stated, so open: who pays in each case (the warranty, the owner, NeurOne), and in particular for a report of harm or an unsafe finding; how a report made by a partner for a person who has made no claim enters the claim process; and how the claim process reaches a person who is not the owner. The claim's data is the subject of the `OI-PRIV-82` proposal (PR #1583, not ruled).

### 0h. Rulings of 2026-12-24 (the principal): the seven questions of 0c (`OI-SVC-10`)

**The recommendations were accepted, with one change to the desk's record.** Recorded as given. Nothing is built.

| 0c point | Ruling |
|----------|--------|
| **1, the transfer process** | **One route for the three cases** (a prior owner who cannot answer, a legal name change, a typo), based on proof of purchase and control of the owner's app or email, not on names. A normal transfer is signed by the current owner's app before they end the registration. The other cases go to a manual override by a NeurOne or partner employee on the purchase transaction ID, recorded naming the employee (`OI-PRIV-110`, `OI-PRIV-111`) |
| **2, "ever registered"** | **Nothing about the owner is kept.** The sale record already marks the transaction ID as used, so "was registered" needs no owner link. A partner sees registered or not, never a name. Counsel confirms it does not re-link the person |
| **3, registering at the desk** | **The party states they are the owner or act for the owner, and shows the receipt's transaction ID. The identity of the party is kept for tracing in case of theft or fraud, but only when the party's name does not match the name on the purchase transaction** (the principal's change to the recommendation, which was to keep the employee, date and serial only; the second step is below). Where an employee enters the registration, `OI-PRIV-112` applies |
| **4, looking up a serial** | A look-up shows registered or not, plus equipment service facts, never a name, and only after the helmet is scanned in at the desk. Every look-up is logged with employee and time, and Security reviews the log |
| **5, the owner's account of harm** | **A person's own report to NeurOne is a voluntary complaint record under the quality system, with a notice at the time.** NeurOne never reads it from UHDR on the device, and no protection UHDR has is lowered (`CLAUDE.md` §5.1; `OI-PRIV-86`) |
| **6, the swap** | The registration and per-helmet consent move to the new serial, the owner re-giving consent in their app (`OI-PRIV-105`). A helmet that will not start is restored from the owner's nightly backup. The Depot receives the old unit and never images or keeps its storage (`OI-SVC-03`); any resale uses newly provisioned storage. Whether a resold unit carries a warranty is not assumed |
| **7, "equivalent"** | **The same tier and the same base configuration.** Modules the owner added carry over by the ordinary module swap (`REQ-UPG-03`); only what is broken goes to NeurOne (`OI-SVC-04`), so the owner moves undamaged modules themselves |

**The desk's record of the party: ruled 2026-12-24 (the principal), in a second step.**

| Item | Ruling |
|------|--------|
| **What is recorded** | **Only when the name of the party registering does not match the name on the purchase transaction: the party's name, the type of identity document used, and the ID value** (the number or string on it). **When the names match, no detail is kept** |
| **How long** | **No more than 1 year,** which the principal judged long enough for fraud prevention and detection. The figure has a reason and no derivation, so it has a register row (`UC-458`) |
| **Where it lives** | **In the warranty registration database only.** Not in the partner app, the [fleet database](../GLOSSARY.md#fleet-database), UHDR or any other store |
| **Who reads it** | **Only NeurOne, and only with a court order, for investigative purposes** |
| **What the party is told** | **That the information is kept for 1 year, that it is kept for security and fraud prevention, and that only NeurOne can read it, and only with a court order.** Counsel words the notice per market |

**The eight open points: ruled 2026-12-24 (the principal accepted the recommendations; on point 6, a legal hold may not extend the limit).** Nothing is built.

| # | Point | Ruling |
|---|-------|--------|
| 1 | Gifts and other legitimate mismatches | **The rule stands as ruled:** every mismatch is kept, capped at 1 year, and the data kept is the minimum the rule names. Counsel may limit collecting an ID value in a market |
| 2 | Where the transaction's name comes from, and who compares | **The desk compares the party's name with the name on the receipt the party shows.** Only the result goes to the registry, and on a mismatch the details with it |
| 3 | How the record reaches the registry | **Typed fields in the partner app that post straight to the registry and are cleared on submit.** No paper copy, no photo, the ID value typed and not scanned. The partner app is not built |
| 4 | Detection with no reader | **No automated matching now.** The record serves tracing after the fact; matching is a read, and would need its own ruling |
| 5 | The court order's handling | **One named role receives orders (the principal, as interim). Every read is logged with the order reference. A request without a court order is refused.** Counsel decides what an order must say per market |
| 6 | Deletion at the limit | **An automatic erase at 1 year, set when the record is created, with backups cleared on a bounded schedule. A legal hold may not extend the limit:** a record is erased at 1 year even if an investigation is pending (`UC-458`) |
| 7 | Counsel per market | **Counsel is sent the ruled content:** what is kept, for how long, where, and who may read it. The basis and the notice's wording are counsel's |
| 8 | No join to the fleet database | **The new table is added to the existing no-join gate (`ci/test_warranty_nojoin.py`) when it is built.** The record is never joined to SHDR (`CLAUDE.md` §5.1); `OI-PRIV-82` stays the standing question |

**Still not decided:** the backup schedule's period (none is chosen, so no register row); the court-order role's name once the interim ends; what the order must say per market; what a court order that arrives after the record's erase finds (nothing, by this ruling).

## 1. What is already settled, and what is only stated

**Settled by the design, not reopened here:**

- A desk gives no warranty decision, price or time that NeurOne has not given it (`service-tier-c-retail-triage.md`).
- The owner's health data, backup, recovery code and passphrase are never taken at any place; a storage fault is a hardware swap and the person restores from their own backup (`service-depot.md`; `CLAUDE.md` §5).
- A helmet is marked on the outside with the serial number only, and carries no note about health (`service-depot.md`).
- No service point converts a Home (T1) unit to Pro (T2) (`CLAUDE.md` §1).
- The warranty owner is the entity that registered the helmet, "not assumed to be the user" (`CLAUDE.md` §6.0). A clinic may be the owner.
- T1 and T2 launch in the US, the EU/EEA, the UK and Canada (the principal, 2026-12-08, `OI-PRIV-85` §2).

**Stated somewhere, not decided:**

- `docs/reference/commercial-model.md` lists "2yr warranty" among the contents of Home Premium. No document gives a period for any other configuration, and retail prices are "in force, not a decision" (`CLAUDE.md` §2.1).
- The T2 service contract ($1,800/yr) includes a "same-day loaner", priority support and annual calibration (`commercial-model.md` §2.3 table). The Depot document lists "same-day loaner for a Pro (T2) unit". Both sit beside a Depot that is **mail-in** (`docs/reference/service-network.md`). No document says how a same-day loaner works when the helmet has not arrived.
- The hard clamshell case "doubles as shipping container" (`docs/reference/durability-maintenance.md`).

**Not stated anywhere:** a warranty period for any configuration but Home Premium; what a warranty covers or excludes; who decides a claim; what proves a purchase; a carrier, a label, who pays; a turnaround; any loaner term; the loaner's own rules.

## 2. Part A: the warranty terms (principal, with counsel per market)

**A1. Who may claim?**
- **A. Only the warranty owner**, the entity that registered the helmet (`CLAUDE.md` §6.0). A person holding a helmet it did not register is sent to its owner. Cost: a second-hand buyer, or a clinic's patient, has no claim of their own, and a desk must be able to tell who the owner is without taking an identity.
- **B. Whoever holds the helmet and its serial.** Cost: no check against the registration, and the registration's erasure on ending it (`OI-PRIV-101`) leaves nothing to check against.
- **C. Owner first; a holder after a transfer the owner records.**

**A2. The period, per configuration and per market.** There are six configurations (`commercial-model.md` §2.1) and four markets. Is the period one value for all, one per tier, or one per configuration, and is any market's statutory minimum higher? *No figure is proposed.* Option A: one rule for every configuration. Option B: per tier. Option C: per configuration (Home Premium's "2yr" is then a decision, not a note). Counsel states any market whose consumer law sets a floor.

**A3. What a warranty covers and excludes.** For each, covered, excluded, or decided at the Depot case by case: (a) damage from a drop or knock (the intake procedure already routes every one to an impact inspection, `OI-SVC-04`); (b) consumables, which are [measurement-triggered](../GLOSSARY.md#measurement-triggered) replacements (`CLAUDE.md` §2.3); (c) parts an owner may swap alone (zone modules, lens, hub fan); (d) damage from a repair or open by an unauthorised party; (e) a module or accessory from another configuration; (f) a Pro unit under a service contract and one without.

**A4. Who decides a claim?**
- **A. The Depot only**, after it has the helmet. A tier A or B shop reports what it saw and never says covered or not. This matches every draft now, and keeps the answer in one place.
- **B. Tier A and B decide claims inside their own scope** (a lens, a module), the Depot the rest. Cost: a partner contract term, an audit and a dispute route per partner.

**A5. What proves a purchase and the owner?** Options: the serial checked against the owner's registration only (the desk learns "registered" or "not registered", never a name); a receipt; both. Cost of the first: a helmet bought and never registered has no warranty, which is a term the owner must be told at purchase. The registration is the owner's contract for SHDR upload (`CLAUDE.md` §5.1), so a claim must not force that registration.

**A6. Who writes the terms, and who sees them before a sale?** Counsel per market. The terms are a document for warranty owners (`docs/external-facing/`), so they ship in every package (`docs/external-facing/README.md`); say if a sale may be made before they exist.

## 3. Part B: the intake form and the partner-app record (Privacy Lead, with the principal)

The fields are in `service-procedure-intake.md` §3 and are equipment facts only. These are the parts that need a decision.

**B1. How does NeurOne reach the person?** The desk tells the person "who will contact them and how" and must not promise what NeurOne has not given. No contact detail is on the form today, because a name, phone or email is personal data and the item says equipment facts only.
- **A. The desk records no contact.** The app issues a case reference, the person gives their own contact to NeurOne support, and NeurOne's side joins the case to them. Cost: one more step for the person, and a person who does not call is not reached.
- **B. The desk records a contact in the app** and the app passes it to NeurOne. Cost: a store of personal data at a retail partner's app account, with its own retention (`OI-PRIV-85`).
- **C. The warranty owner's registered contact is used**; the desk records none. Cost: depends on A1 and on an unregistered helmet having none.

**B2. What is the record, and where does it live?** It names a serial, a tier and a complaint about equipment. It is not UHDR by the defining test (it says nothing about the person), and not obviously SHDR (it concerns a visit, not the device's condition). Options: (A) a service record held by NeurOne, linked to the serial only, with a retention set by counsel (`OI-PRIV-85`); (B) held in the partner app only and discarded after hand-off; (C) SHDR. `CLAUDE.md` §5 says when in doubt UHDR, so the reclassification asked for here must come from the Privacy Lead.

**B3. How does the record reach the next place?** The helmet carries only the serial on its outside and no note (`service-depot.md`). Options: (A) the app sends the record to the receiving place's app or to NeurOne, keyed by the serial; (B) a printed copy rides outside the case with no health content; (C) the next place re-takes the fields. Cost of A: a defined transport that must be encrypted (`CLAUDE.md` §23). Cost of C: the person is asked twice.

**B4. Who may read it, and for how long?** Tier A, B and C for their own cases only; the Depot for all; no one else. Retention: set per market by counsel (`OI-PRIV-85` R1 to R6); say whether a service record is inside that pass.

**B5. The safety report is a separate flag, not a field.** The form carries only "a report was made, and the date". The channel and the wording are `OI-SVC-08` and are not asked here.

## 4. Part C: the Depot's shipping, turnaround and T2 loaner terms (Operations, with the principal)

**C1. Who sends the helmet, with what, and who pays?**
- **A. NeurOne sends a prepaid label (and a case, if needed) per case.** Cost: NeurOne carries freight and a lost-parcel risk; the hard case "doubles as shipping container".
- **B. The owner ships at their cost to an address NeurOne gives per case.**
- **C. A partner consolidates and ships**, for its own customers.
- State, for each market, the carrier and the insurance or tracking required. The Depot's address is given per case, never printed in a public document.

**C2. Return shipping.** Same options. A storage fault is a swap and the person restores from their backup, so say whether the returned helmet is shipped as found, as repaired, or as replaced, and what the person is told.

**C3. Turnaround.** Is a time stated at all? Option A: none; the Depot tells the person at receipt. Option B: one target for every case. Option C: one per tier and one for a contract customer. *No figure is proposed.* A time is a promise, and the desks may only repeat one NeurOne has given.

**C4. The T2 loaner.** A same-day loaner, beside a mail-in Depot, needs an answer to each:
- Who gets one: a Pro unit under the $1,800/yr contract only, or any Pro unit?
- Where it is held, and how it reaches a clinic the same day (a stock at the clinic, a stock at the Depot sent before the helmet arrives, or a regional stock).
- It is a Pro unit with its own serial, so a clinic using it is a second warranty owner for it, or the loaner stays NeurOne's. Say which, because the owner's data store never travels (`REQ-SHDR-10`).
- Its state when it leaves and when it returns: no person's data may be on it, and the person's data is on their own device, not the helmet. Say how a returned loaner is checked, and whether any person's data on it is destroyed unread.
- What happens if the loaner is damaged, lost or kept, and how long it may be held.
- Confirm there is **no loaner for a Home (T1) unit** (none is stated).

**C5. What is a Depot "safety question"?** The Depot takes "all unresolved safety questions" and any report of harm (`service-depot.md`); say whether it holds the helmet unopened until NeurOne has taken the person's account (`OI-SVC-08`).

## 5. What is written now, and not waiting on this

- The **intake form** (equipment facts only) and its "never record" rule: `service-procedure-intake.md` §3.
- The **shape of the hand-off**: what the app records, what it hands on, and what must not travel: `service-procedure-intake.md` §5.
- The **request a person or partner makes to the Depot**: `service-depot.md` "How to send a helmet" now names the same fields.

None states a warranty term, a period, a carrier, a time or a loaner rule, and none will until the questions above are answered.

## 6. What is not being asked

- A price for a warranty, a repair, a loaner or shipping (`OI-COST-10` bars a new price).
- The safety-report channel and wording (`OI-SVC-08`), the repair and calibration procedures (`OI-SVC-02` to `OI-SVC-07`), and the review and issue of the drafts (`OI-SVC-09`).
- Any change to a locked decision of `CLAUDE.md`. Part B can reclassify nothing alone: a record that touches UHDR, or lowers a protection UHDR has, is the principal's decision and is not made as a detail (`CLAUDE.md` §5.1).

## 7. What to send back

For each question: the option or your own wording; a short rationale; the conditions that would reopen it; your name, role and date. For A2 and C3, the figure, with its basis (a statute, a contract, a measured Depot capacity), written as a derivation and not as a bare number (`CLAUDE.md` §18). A choice with no basis goes into `docs/status/unjustified-choices.md` (`CLAUDE.md` §19). When answered, the terms go into `service-tier-c-retail-triage.md`, `service-depot.md` and a warranty document in `docs/external-facing/`, and `service-procedure-intake.md` §5 is replaced by them, which closes `OI-SVC-01`.

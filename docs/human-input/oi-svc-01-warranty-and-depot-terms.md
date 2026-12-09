# Principal and counsel question for review: OI-SVC-01, the warranty terms, the partner-app record and the Depot's shipping, turnaround and loaner terms

**Status:** DRAFT, not sent (no addressee named). Not a controlled document; see `docs/human-input/README.md`. Nothing in the repo acts as if any answer here has been given.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326)

**From:** NeurOne Software and Documentation (a Claude Code session, 2026-12-09), for `OI-SVC-01` (owning entry `docs/external-facing/service-procedure-intake.md`).

**To:** the principal (service owner), with Operations for Part C, with consumer-law counsel for Part A (the same counsel, one pass per market, as `OI-PRIV-85`) and with the Privacy Lead for Part B. Names to be assigned.

**Response needed:** for each question, the option chosen or your own, a short rationale (`CLAUDE.md` §18), conditions that would reopen it, and the reviewer's name, role and date.

**Why now:** a retail desk (tier C) can take a helmet in and route it, and then it has nothing to say. It cannot give a warranty decision, a time or a shipping instruction, because the tier C and Depot documents say those "have not yet been issued", and the drafts must not invent them. The intake form and the shape of the hand-off are written now (`service-procedure-intake.md` §3 and §5). This file asks for what they cannot supply.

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

**A3. What a warranty covers and excludes.** For each, covered, excluded, or decided at the Depot case by case: (a) damage from a drop or knock (the intake procedure already routes every one to an impact inspection, `OI-SVC-04`); (b) consumables, which are measurement-triggered replacements (`CLAUDE.md` §2.3); (c) parts an owner may swap alone (zone modules, lens, hub fan); (d) damage from a repair or open by an unauthorised party; (e) a module or accessory from another configuration; (f) a Pro unit under a service contract and one without.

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

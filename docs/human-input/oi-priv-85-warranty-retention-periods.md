# OI-PRIV-85 — the warranty registry's retention periods, per market: the questions for counsel

**Status:** §2 (P1 to P3) ANSWERED 2026-12-08 by [the principal](../GLOSSARY.md#the-principal): [T1](../GLOSSARY.md#t1) and [T2](../GLOSSARY.md#t2) both launch in the US, the EU/EEA, the UK and
Canada; the EU/EEA all at once; privacy and consumer-law counsel answers. §3 to §5 (R1 to R6, K1 to K3) DRAFT, not sent:
they go to that counsel, one pass per market. §3a (S1 to S7, `OI-PRIV-102`) added 2026-12-08 after the principal's
ruling on `OI-PRIV-101`, and reworked the same day when the principal added that ending a registration erases the
owner's link to the [SHDR](../GLOSSARY.md#shdr) (S2 now asks counsel to confirm the principal's position, S7 is new); **revised again 2026-12-24** after the user's
ruling on `OI-PRIV-82` Q10 A and Q11 B (no standing link between the fleet and the registry): S2 replaced, S1 and S7
adjusted, the preamble rewritten. DRAFT, not sent: the same counsel, the same markets, in the same pass. Not a controlled
document; see `docs/human-input/README.md`.

**GitHub issue:** [#1290](https://github.com/stevehickman/NeuroPulse/issues/1290). The decision this follows, `OI-PRIV-54`, was tracked in [#1121](https://github.com/stevehickman/NeuroPulse/issues/1121) (closed).

**From:** Software (Claude Code session, 2026-12-08).

**To:** the principal (§2, answered), then **privacy and consumer-law counsel** through the principal (§3 to §5; P3). No
counsel is named in the record. These questions do not join the RISK-03 regulatory engagement
(`docs/human-input/oi-risk2-04-counsel-engagement.md`, GitHub #5, not yet commissioned): the principal chose counsel
matched to them, a departure from `NP-REG-PBM1064-001` §1's single-engagement rule for these questions only. R3 and R4
(recall duties and the tier) may still need a device-regulatory view; counsel says if so.

**Response needed:** per market, the three figures and their sources in the form of §6, the market unit (§5), and the
name, role and date of whoever answers. Nothing here is an answer. Every "background" entry is **unconfirmed**: what a
public source appears to say, for counsel to confirm or correct, never a figure to use.

## 1. What is decided, and what the figures do

The principal ruled on `OI-PRIV-54` on 2026-11-30 (`docs/human-input/oi-priv-54-warranty-retention-and-erasure.md`, every
recommendation accepted). The rules are built in `ci/warranty/warranty_registration_schema.sql` and tested on a live
[PostgreSQL](../GLOSSARY.md#postgresql) (`REQ-WARR-04` to `REQ-WARR-07`, `docs/reference/data-architecture-detail.md` §5.7):

- **Registration (Q1).** Kept until the warranty expires **plus the market's registration period**, and longer while a
  claim of it is open or under legal hold. The database computes the date; nobody writes it.
- **Claim note (Q2).** A free-text note on a claim is kept until the claim is resolved **plus the market's note period**.
  A claim itself lives as long as its registration.
- **Erasure (Q3).** An owner's request removes the registration, its claims and notes, except a claim under legal hold,
  which keeps itself, its notes and its registration until the hold ends.
- **Transfer (Q4).** When the device is registered under a new token, the previous owner's name, email and address are
  removed; the rest is kept until its date.

**What counsel sets.** For each market, two whole numbers: months after warranty expiry (registration), and days after a
claim's resolution (note). The registry holds one row per market and **refuses any registration in a market with no
row**, so it cannot go into service anywhere until counsel answers. Since this change the row is also refused unless each
figure has its source beside it, counsel's answer on a recall-contact floor is recorded, and who confirmed it and when
are named (`REQ-WARR-05` (f); §6).

**What the registry holds.** Owner: name, email, postal address, serial number, model, registration and purchase dates,
retailer, warranty tier and expiry, and an opt-in flag for support contact (off by default). Claim: a fixed category of
fault (no category describes an injury), status, the day opened and resolved, and a legal-hold flag. Note: free text on a
claim, under its own access role, with no identity in it. No health data is meant to be in it; a note can still hold a
health statement despite the instructions (`OI-PRIV-86`). The [warranty token](../GLOSSARY.md#warranty-token) links a registration to the device's SHDR
(System Health Data Record) in the [fleet database](../GLOSSARY.md#fleet-database); the principal allowed that link for warranty contact (`OI-PRIV-55`).

**What the warranty is.** T1 (NeurOne Home) is sold as a general-wellness product in the US; T2 (NeurOne Pro) is a [510(k)](../GLOSSARY.md#510k)
target. Warranty terms are not fixed in the record (`warranty_tier` is `STANDARD`, `PREMIUM`, `PRO_ENTRY` or `PRO_FULL`;
no duration is stated). [NeurOne](../GLOSSARY.md#neurone) gives the warranty as manufacturer (a commercial guarantee), not as the seller.

## 2. For the principal first: which markets launch

**No document fixes the launch markets.** What the record shows:

| Market | Where it appears | Status in the record |
|---|---|---|
| **United States** | `docs/reference/regulatory-strategy.md` ([FDA](../GLOSSARY.md#fda) general-wellness policy for T1; 510(k) for T2); every privacy analysis | The only market every document assumes |
| **EU / EEA** | `docs/reference/commercial-model.md` §2.2 (the EU charger note); `NP-REG-UPG-001` §6.5 ([EU MDR](../GLOSSARY.md#eu-mdr) Annex XVI may bring T1 into MDR scope, `OI-UPG-02`); privacy analyses' jurisdiction scope ([GDPR](../GLOSSARY.md#gdpr)) | Named, not committed. `NP-PMS-001` §8: EU [CE marking](../GLOSSARY.md#ce-marking) for T2 "not currently in the regulatory strategy" |
| **United Kingdom** | Privacy analyses' jurisdiction scope ([UK GDPR](../GLOSSARY.md#uk-gdpr) and the [DPA 2018](../GLOSSARY.md#data-protection-act-2018)), e.g. `NP-PRIV-ANALYSIS-007` | Named in privacy scope only |
| **Canada** | Privacy analyses' jurisdiction scope ([PIPEDA](../GLOSSARY.md#pipeda) and Quebec Law 25), e.g. `NP-PRIV-ANALYSIS-007` | Named in privacy scope only |

The locales (`locales/`: en, en-GB, es-419, fr, ca, ar, bn, hi, id, ru, zh-Hans) are languages, not markets, and decide
nothing here.

- **P1.** Which of these markets launch T1, which launch T2, and are there others? Counsel answers only for the markets
  named. A market added later is refused by the registry until counsel answers for it too, so a short list now costs
  nothing that cannot be added.
- **P2.** If the EU is in, which member states first? The answer to §5 may make each state a market of its own.
- **P3.** Which counsel: the RISK-03 regulatory engagement (single-engagement rule, `NP-REG-PBM1064-001` §1), or
  privacy and consumer-law counsel for these questions? They are mostly limitation periods, data-protection storage
  limitation and product-safety recall duties, not device regulation.

**Answered 2026-12-08 by the principal:**

- **P1.** **T1 and T2 both launch in all four markets: the United States, the EU/EEA, the United Kingdom and Canada.** No
  other market is named. Counsel answers §3 to §5 for each, for both tiers (R4 asks where the tiers differ).
- **P2.** **The EU/EEA launches all at once**, every member state together, with the EEA states (Iceland, Liechtenstein,
  Norway). Counsel answers per member state, or gives one EU/EEA figure if they accept the longest period across the
  states (K2; §7 option B).
- **P3.** **Privacy and consumer-law counsel answers these questions**, not the RISK-03 regulatory engagement.

**Carried into the regulatory strategy (the principal, 2026-12-08).** T2 in the EU/EEA, the UK and Canada went beyond the
regulatory record, which planned only the FDA 510(k). It is now recorded in `docs/reference/regulatory-strategy.md` (the
route each market has in law, named, not planned, `OI-REGSTRAT-01`) and in `NP-PMS-001` §8 (post-market duties outside
the US, required, not yet specified, `OI-PMS-05`). T1's markets are recorded there too, with whether T1 is a
device outside the US open (`OI-REGSTRAT-02`).

## 3. The questions, the same for every market

Ask each of these for each market of P1, and for T1 and T2 separately where the answer differs (the registry can hold one
pair of figures per market, not per tier; see R4).

| # | Question | Why it matters |
|---|---|---|
| **R1** | **Registration period.** How many months after the warranty expires should NeurOne keep a registration (owner identity, purchase data, warranty dates and claim rows)? What is the longest period within which an owner, or NeurOne, could still bring or need to answer a claim that the registration is evidence for (warranty, consumer guarantee, contract)? | It becomes `registration_months_after_expiry`. Too short loses the record a late claim needs; too long keeps a name and address past need (storage limitation) |
| **R2** | **Note period.** How many days after a claim is resolved (or denied) should its free-text notes be kept? Is there a dispute or complaint window after a decision that the notes are evidence for? | It becomes `note_days_after_resolution`. Notes are the most sensitive content and the rule wants them gone first |
| **R3** | **A recall or safety-notice floor.** Does any law oblige NeurOne to keep an owner's contact details for longer than R1 (or to keep them at all), so that it can reach them with a recall, a field safety notice or a safety warning? If it does: for how long, for which tier, and does the duty require *keeping* the data or only *using* data NeurOne already holds? Does it allow keeping contact details for that purpose only, apart from the warranty record? | A duty to keep sets a floor under R1 (or a separate, narrower record). A duty only to use what is held sets nothing. Recorded as `contact_floor_source`, "none" included. The principal's design (2026-12-08) keeps every past owner's contact details on a list tied to no helmet, broadcasts each notice to all of it and posts it on the website (`REQ-WARR-09`); S7 asks whether that meets the duty |
| **R4** | **Per tier.** Do R1 to R3 differ between T1 (wellness) and T2 (medical device)? | The policy table is keyed by market alone. A different figure per tier needs a second key (§7 has the cost of keys) |
| **R5** | **The notice.** What must the privacy notice say about these periods (the period itself, or the rule with a table by market)? `NP-PRIV-NOTICE-001` §8 now says warranty data is kept "while account is open + 2 years", which matches neither ruling and cites nothing (`UC-263`) | GDPR Art. 13(2)(a) and the [CCPA](../GLOSSARY.md#ccpa) (below) ask for the period or the criteria at collection |
| **R6** | **Legal hold.** Which events should set a claim's legal hold (a dispute, litigation, a regulator's request, a recall in progress)? | The flag exists and stops erasure, transfer and expiry while set; nothing yet says who sets it or when |

**Not asked of counsel:** the rules themselves (decided), the injury route (`OI-PRIV-86`, its own brief), and the warranty
terms (commercial).

## 3a. The fleet record (SHDR) is NeurOne's: what the law leaves the owner (`OI-PRIV-102`)

*Added 2026-12-08, reworked the same day.* **The rule, decided by the principal on 2026-12-08 (`OI-PRIV-101`), is not
asked.** Registering a helmet's warranty is the [warranty owner](../GLOSSARY.md#warranty-owner)'s contract for [predictive maintenance](../GLOSSARY.md#predictive-maintenance), and the price is
the SHDR. A registered helmet sends health reports, and ending the registration is the only way to stop them. What the
helmet sends while registered belongs to NeurOne alone; NeurOne may keep it indefinitely and may refuse the owner any
other use of it. Ending the registration stops further reports, does not return or delete what was sent, and erases the
owner from the registry at once (`REQ-WARR-08`). The owner is told
this before choosing. Recall and safety notices are broadcast to everyone who has ever registered a helmet, from a list
tied to no helmet, and posted on the website; owners work out whether a helmet they hold is covered (`REQ-WARR-09`).
`NP-PRIV-NOTICE-001` §2, §7 and §8 now say so, and add that a right the owner's law gives and an agreement cannot remove
is honoured as that law requires.

**Since 2026-12-24 there is no standing link between the fleet and the registry** (the user's ruling on `OI-PRIV-82`
Q10 A and Q11 B; `docs/human-input/oi-priv-82-shdr-fields-linked-to-named-owner.md` §10; not built, `OI-PRIV-118`). The
registry holds the owner's contact details and the warranty terms, and in place of the helmet's serial number and
warranty token a commitment to the helmet under a random secret that only the owner's app holds. NeurOne can open it
only when the owner makes a claim and sends the secret, and then only for that helmet. The fleet keys each helmet's
history on an ID the helmet holds and does not print (not the serial on the label), and the history stays with the
helmet across owners, linked to no registration. Predicted faults go back to the helmet and are shown in the app;
NeurOne does not contact the owner about them. A transfer is detected by a second secret the helmet keeps, so the
earlier owner is removed without the registry learning which helmet it was.

**What counsel is asked is how the law treats that design, per market:** whether a registered helmet's SHDR is personal
data for NeurOne at all while NeurOne cannot match it to the owner (S2), and what the law leaves the owner where it can
be matched (S1), so the notice can name the rights instead of pointing at them. *Superseded:* the principal's position
of 2026-12-08, that erasing the registry's serial-to-owner record when a registration ends leaves the SHDR anonymous.
Under the ruling the registry never holds that record.

Why it is a question at all: from `OI-PRIV-55` (2026-11-29) until the 2026-12-24 ruling, a fleet record could be matched
to the registration while it lasted, so where the owner is a natural person it was that person's personal data. Under the
ruling NeurOne can match it only with the secret the owner discloses at a claim, or through a record outside the registry
that holds the helmet's fleet ID beside a person; whether that leaves the data personal for NeurOne is S2.
Where the owner is a clinic or institution, the data-protection rights below are not theirs (S4 and S5 may still be).

| # | Question | Why it matters |
|---|---|---|
| **S1** | **Rights that survive the agreement, where SHDR can be matched to the owner.** That is every registered helmet's SHDR if S2 finds it personal data for NeurOne, and otherwise a claimed helmet's SHDR from the claim on. For an owner who is a natural person, which of these can a contract not remove for SHDR matched to them: access, erasure, portability, objection (GDPR and UK GDPR Arts. 15, 17, 20, 21; PIPEDA Principles 4.9 and 4.3.8; CCPA §§1798.105, 1798.110; Washington's [MHMDA](../GLOSSARY.md#mhmd), RCW 70.372, where `devices.session_count` is consumer health data, GitHub #93)? For each that survives, what may NeurOne still refuse (for example Art. 17(3)(e), legal claims)? | The notice now refuses erasure on request and any other use by the owner, saving only rights "an agreement cannot take away". S1 turns that saving into named rights per market |
| **S2** | **Personal data for NeurOne while registered?** *Replaced 2026-12-24, not sent; the earlier question follows, struck.* Under the design above, is a registered helmet's SHDR personal data in NeurOne's hands (GDPR and UK GDPR Art. 4(1) and Recital 26, as the CJEU read them in *Breyer*, C-582/14, and *EDPS v SRB*, C-413/23 P: data is personal for a holder who has means reasonably likely to be used to identify the person; PIPEDA's "serious possibility" test, *Gordon v. Canada (Health)*, 2008 FC 258)? NeurOne holds the owner's identity and a commitment it cannot open, and, in the fleet, the helmet's unprinted ID and its reports. Please weigh what else NeurOne may hold that could tie the helmet to a person without the owner's secret: claim records, which do link a claimed helmet (and for how long a claim may keep that link); a claim under legal hold (`REQ-WARR-08` (b)); order, shipping and support records, which hold the printed serial and not the fleet ID; NeurOne's sale record, which the registry asks to prove a purchase (`REQ-WARR-12` (g)); the complaint record (`OI-PRIV-86`); the time and network address at which a helmet is registered and first uploads (the fleet sits behind a relay that does not pass the address on, `NP-INFRA-001` §3.3b); and the combination join of `OI-PRIV-58`. Which of these must go, or be kept apart, for the answer to be no? Does the answer change when the registration ends (the owner's identity is then erased too)? For a US market, is the SHDR [deidentified](../GLOSSARY.md#de-identification) or pseudonymous (CCPA §1798.140(m) and (aa)), and what public commitment and contractual terms does that need? ~~Anonymous once the registration ends. The principal's position: when the registry erases the record tying the serial number to the owner (`REQ-WARR-08`), the SHDR, keyed by serial number and token only, is no longer personal data, so keeping it indefinitely meets storage limitation (GDPR and UK GDPR Art. 5(1)(e) and Recital 26; PIPEDA Principle 4.5 and the "serious possibility" test of *Gordon v. Canada (Health)*, 2008 FC 258). Please confirm per market, given what else NeurOne may still hold that ties a serial number or token to a person: a claim under legal hold (`REQ-WARR-08` (b)); the rest of an ended registration and its claim notes (`REQ-WARR-07` (c)); order, shipping and support records; the complaint record (`OI-PRIV-86`); and the combination join of `OI-PRIV-58`. Which of these must go, or be cut off from the serial number, for the SHDR to count as anonymous? For a US market, what makes it [deidentified](../GLOSSARY.md#de-identification) (CCPA §1798.140(m): reasonable measures, a public commitment not to re-identify, and contractual terms on recipients)?~~ | If the answer is no, S1's rights reach only a claimed helmet, keeping the SHDR indefinitely meets storage limitation, and the notice can say that NeurOne cannot tell whose helmet a report comes from unless the owner makes a claim. If it is yes, the records counsel names need a rule, or the rights of S1 apply to every registered helmet. ~~If it holds, the ruling and storage limitation fit together and the rights of S1 end with the registration. If a record on the list keeps the link, that record needs a rule, or the SHDR stays personal data for as long as the record lasts~~ |
| **S3** | **The lawful basis.** `NP-PRIV-NOTICE-001` §11 calls the SHDR upload a standalone warranty-owner authorisation (consent, applied everywhere as the MHMDA baseline). The ruling treats it as a contract. Which basis holds per market while the helmet is registered (GDPR Art. 6(1)(b) or (a))? Registration is now conditional on reports: is that allowed where consent is the basis (GDPR Art. 7(4)), or does it need the contract basis, and does it sit with any statutory warranty or consumer guarantee the owner has whether or not they register? Does a withdrawal of consent, where consent is the basis, trigger erasure under Art. 17(1)(b), and does S2's erasure satisfy it? Must the MHMDA authorisation stay, and does its deletion right reach SHDR? | The basis decides whether ending the registration is a withdrawal with erasure behind it or the end of a contract with retention behind it, and whether registration may be tied to reports at all |
| **S4** | **The EU Data Act** ([Regulation (EU) 2023/2854](../GLOSSARY.md#regulation-eu-20232854); public sources say it applies from 12 September 2025, with access-by-design for products placed on the market from 12 September 2026). Is the helmet a connected product and SHDR its product data? If so, may a contract stop the user (the owner, natural person or business) from accessing SHDR or using it for another purpose (Arts. 4 and 5), and does Art. 4(13) to (14) limit NeurOne's own use to what the contract with the user allows? | The ruling's "no other use by the owner" may be a term the Data Act does not allow in the EU/EEA, whoever the owner is |
| **S5** | **Fairness of the term.** Is a term that transfers sole ownership of the data a product generates, with no return or deletion on termination, enforceable against a consumer (Directive 93/13/EEC; the UK Consumer Rights Act 2015 Part 2; Canadian provincial consumer law), and against a business owner (Data Act Art. 13)? Does tying predictive maintenance to it sit with §11's promise that no device function is conditioned on permission to share data? | A term found unfair does not bind the owner, and the notice would then promise more than NeurOne can hold to |
| **S6** | **The notice.** Is `NP-PRIV-NOTICE-001` §2's statement of the trade, with its saving clause, enough per market, or must it name each right S1 keeps and the period or criteria S2 sets? What must the in-app texts carry, before registering and before ending a registration (`REQ-SW03-23` (a), (c))? | Art. 13 and the CCPA ask for this at collection. Nothing is deployed and no owner has registered, so no SHDR was sent under the old terms |
| **S7** | **The past-owner safety-notice list** (`REQ-WARR-09`). It keeps the contact details of everyone who has ever registered a helmet, with no serial, token, model or date, and is used only to broadcast a recall or safety notice to all of them, with the same notice on the website. For how long may it be kept, and on what basis (legal obligation, legitimate interest)? Does a broadcast plus a website posting meet each market's recall or field-safety duty for T1 and for T2, where owners must work out themselves whether a helmet they hold is covered, given that every covered helmet, registered or not, also meets the recall in an app update, which once installed refuses to run the helmet until the recall is addressed (`REQ-WARR-10`, as ruled 2026-12-09: helmets used offline or with a device that is not updated are not reached)? **Decided by the principal (2026-12-08):** a recall may block a helmet out of warranty or one whose owner NeurOne does not know, and such a recall is free; free recalls are reserved for what the law requires and for cases where NeurOne judges the benefit to the customer justifies it; a free recall's remedy may reduce the helmet's functionality (a function turned off for safety, for example); and a helmet under warranty may receive additional or different updates than the standard recall. Counsel is asked whether each part is allowed per market: a mandatory update that reduces a consumer's product (EU Directive (EU) 2019/771 Art. 7(3) and Directive (EU) 2019/770 Art. 19 on updates and modifications; the UK Consumer Rights Act 2015; Canadian provincial consumer law), a different remedy for registered and unregistered owners of the same recalled helmet, and a recall left to NeurOne's judgement where no law requires it. **The principal's position, for counsel to confirm per market and tier:** NeurOne's duty to give notice of a recall is met when it posts the notice on its website, contacts the owners of registered helmets and pushes the software update that carries it (*since 2026-12-24 the registry cannot tell which registrations hold a covered helmet, so "contacts the owners of registered helmets" means a notice to every registered owner, not to those of covered helmets*), because notice is effective when sent, not when received. Does that hold against a field safety notice under EU MDR Art. 89 and its effectiveness check, the UK regime, and Canada's recall rules (SOR/98-282 ss. 63 to 65), and does Canada's duty to keep distribution records (ss. 52 to 56) require a record of which owner holds which helmet, which under the 2026-12-24 ruling the registry never holds? (`NP-PMS-001` §8 lists these duties.) ~~A recall counts as dealt with only when the helmet sends NeurOne a signed record (`REQ-WARR-10` (d)), sent whether or not the helmet is registered: on what basis may that record be sent without the owner's consent?~~ *Replaced 2026-12-09, not sent: the user ruled that a helmet's use never waits on a record to NeurOne, and that the updated app sends NeurOne a record once a recall is dealt with (`REQ-WARR-10` (e)).* **Instead:** when a recall has been dealt with, the app sends NeurOne a record of it (proposed: the helmet's serial number, the recall's identity, how it was dealt with and a month), whether or not the helmet is registered and with no consent gate: on what basis may it be sent without the owner's consent, in each market? Is being on a list of past owners of a neuromodulation device consumer health data (WA MHMDA, RCW 70.372) or special-category data? | The list is what lets the erasure happen at once without losing the ability to reach past owners. If a market needs device-level notification, or limits how long the list is kept, the design goes back to the principal |

**What the answer changes.** The notice's saving clause becomes the rights S1 names, per market. S2 says whether a registered helmet's SHDR is personal data for NeurOne under the design of 2026-12-24, and names the
records that must be kept apart for it not to be (back to the principal if any cannot be). S3 sets the basis the notice states
and may change §11. S4 and S5 may narrow the "no other use" term in the EU/EEA or for consumers, which goes back to the
principal. S7 sets the list's period and says whether the broadcast meets the recall duty. `OI-PRIV-102` closes when each market has its answers and the notice and the owner prompt state them.

## 4. Per market: what public sources appear to say (background only, unconfirmed)

Every entry is the session's reading of a public source or a secondary summary, found by search on 2026-12-08 or taken
from a document in this record. **None is checked against the primary text by anyone qualified.** Counsel is asked to
confirm, correct or replace each, and to name what is missing.

### 4.1 United States

| Bears on | Background (unconfirmed) | For counsel |
|---|---|---|
| R1 | **UCC §2-725**: an action for breach of a contract for sale must be brought within four years after the cause of action accrues; the parties may shorten this to not less than one year; for a warranty that explicitly extends to future performance, the cause accrues when the breach is or should have been discovered. Several states have varied the period. The Magnuson-Moss Warranty Act (15 U.S.C. §2301 ff.) sets no limitation period of its own | Which period governs a manufacturer's written warranty to a consumer, and whether it differs by state; whether the warranty's own terms may shorten it |
| R1 | State product-liability limitation periods and statutes of repose vary by state | Whether a product-liability claim is any reason to keep the *owner's identity* (as opposed to device and design records, which are kept under the [QMS](../GLOSSARY.md#qms)) |
| R1, R5 | **CCPA/CPRA**, Cal. Civ. Code §1798.100(a)(3): a business discloses, at collection, how long it keeps each category of personal information (or the criteria) and keeps it no longer than reasonably necessary. Other state privacy laws have similar terms; consumer health data laws (Washington's My Health My Data Act, named in `NP-SEC-BR-001` §6.5) may reach a note that holds a health statement | Whether a single US period satisfies "reasonably necessary" for owners in every state; what the notice must state |
| R3 (T1) | **Consumer Product Safety Act** §15(b) (report a defect that could create a substantial product hazard); [16 CFR Part 1115](../GLOSSARY.md#16-cfr-part-1115) (reporting and corrective action plans, which can include direct notice to consumers). Whether the [CPSA](../GLOSSARY.md#cpsa) reaches T1 at all is open: 15 U.S.C. §2052(a)(5) excludes devices as defined in [FDCA](../GLOSSARY.md#fdca) §201(h), and a general-wellness product's status is not settled (`docs/human-input/oi-priv-86-injury-report-route.md` §2) | Whether any CPSA duty obliges keeping owner contact, or only using it in a recall |
| R3 (T2) | **[21 CFR Part 7](../GLOSSARY.md#21-cfr-part-7)** (recalls) and **Part 806** (reports of corrections and removals); **Part 821** (device tracking) applies only to devices FDA orders tracked. QMS record retention: the former §820.180(b) read "a period of time equivalent to the design and expected life of the device, but in no case less than 2 years from the date of release for commercial distribution"; the [QMSR](../GLOSSARY.md#qmsr) (in force 2026-02-02) incorporates [ISO 13485:2016](../GLOSSARY.md#iso-13485), whose §4.2.5 governs records; MDR event files are kept two years from the event or the device's expected life, whichever is greater (21 [CFR](../GLOSSARY.md#cfr) §803.18) | Whether any of these obliges NeurOne to keep *end-user* contact details for a 510(k) device that is not tracked, and for how long; whether T2's sale through clinics (the warranty owner may be a clinic, `CLAUDE.md` §6.0) changes the answer |
| Unit | Contract, consumer and limitation law is state law | §5 |

### 4.2 European Union / EEA

| Bears on | Background (unconfirmed) | For counsel |
|---|---|---|
| R1 | **Directive (EU) 2019/771** (sale of goods): the *seller* is liable for a lack of conformity that becomes apparent within two years of delivery (Art. 10(1)); member states may keep or introduce longer periods and set their own limitation periods (Art. 10(3) to (5)); a **commercial guarantee** binds the guarantor on its own terms (Art. 17). General limitation periods are national and differ (for example three years from the end of the year of knowledge in Germany, BGB §§195, 199; five years in France, Code civil Art. 2224) | Which period governs a claim under NeurOne's guarantee as producer, per member state of P2 |
| R1 | **Product liability.** Directive 85/374/EEC (three years from awareness, a ten-year long-stop) governs products placed on the market before 9 December 2026; **Directive (EU) 2024/2853** governs products placed on the market on or after that date (sources differ on "after" or "on or after"): three years from awareness, a ten-year expiry, extended to 25 years for latent personal injury. Every NeurOne unit would fall under the new directive. Transposition is uneven across member states | As in the US row: whether liability exposure is a reason to keep owner identity, or only device and design records |
| R1, R5 | **GDPR** Art. 5(1)(e) (storage limitation), Art. 5(2) (accountability), Art. 13(2)(a) (the period, or the criteria, stated at collection), Art. 17(3)(e) (erasure yields to legal claims) | Whether "warranty expiry plus the period" satisfies Art. 13(2)(a) as a criterion |
| R3 (T1) | **If T1 is in EU MDR scope** (Annex XVI, brain stimulation through the cranium; common specifications in Implementing [Regulation (EU) 2022/2346](../GLOSSARY.md#regulation-eu-20222346); `OI-UPG-02`): MDR Art. 10(8) (technical documentation kept ten years after the last device is placed on the market), Art. 25 (supply-chain identification, which concerns economic operators and health institutions, not consumers), Art. 87 to 89 (vigilance, [field safety corrective actions](../GLOSSARY.md#fsca) and field safety notices). **If not, the [General Product Safety Regulation](../GLOSSARY.md#gpsr) (EU) 2023/988**: Art. 35(1) appears to require economic operators to notify **directly** every affected consumer they can identify of a recall, making use of customer data they hold; Art. 35(4) other channels for the rest; Art. 36 and Implementing [Regulation (EU) 2024/1435](../GLOSSARY.md#regulation-eu-20241435) the recall notice template. Whether the GPSR says anything about product-registration data being used for safety purposes only was not found | Whether either regime obliges *keeping* owner contact past the warranty, or only *using* what is held; whether contact kept for recalls must be separated from warranty data |
| R3 (T2) | T2 is an EU/EEA market (P1). `NP-PMS-001` §8: MDR Art. 83 to 92 (post-market surveillance, [PSUR](../GLOSSARY.md#psur), vigilance, field safety notices), not yet specified (`OI-PMS-05`) | Whether these oblige keeping end-user contact for T2, or only using what is held; whether T2's sale through clinics changes it |
| Unit | Sale-of-goods minimums are harmonised; limitation periods are national; GDPR is one regulation | §5 |

### 4.3 United Kingdom

| Bears on | Background (unconfirmed) | For counsel |
|---|---|---|
| R1 | **England and Wales:** Limitation Act 1980 s.5, six years for a simple contract; the Consumer Rights Act 2015 remedies for goods run within it. **Scotland:** Prescription and Limitation (Scotland) Act 1973, five years. **Northern Ireland:** Limitation (Northern Ireland) Order 1989, six years. Consumer Protection Act 1987 Part I (product liability): three years from knowledge, ten-year long-stop | Whether one UK period (the longest) is acceptable, or the three jurisdictions need their own |
| R1, R5 | **UK GDPR** Art. 5(1)(e), Art. 13(2)(a); the Data Protection Act 2018 | As for the EU |
| R3 | **Great Britain:** the General Product Safety Regulations 2005 (recall and notification duties); the UK [Medical Devices Regulations 2002](../GLOSSARY.md#uk-mdr-2002) if T1 or T2 is a device there. **Northern Ireland:** the EU GPSR and EU MDR apply under the Windsor Framework | Whether either obliges keeping owner contact; whether NI differs from GB |
| Unit | Three legal systems under one [ISO 3166-1](../GLOSSARY.md#iso-3166-1) code (`GB`) | §5 |

### 4.4 Canada

| Bears on | Background (unconfirmed) | For counsel |
|---|---|---|
| R1 | Limitation and consumer-protection law is **provincial**: for example Ontario's Limitations Act, 2002 (a two-year basic period, a fifteen-year ultimate period), British Columbia's Limitation Act (two years), the Civil Code of Québec Art. 2925 (three years) | Which provinces launch, and the period per province |
| R1, R5 | **PIPEDA** Schedule 1 Principle 4.5 (keep personal information only as long as necessary for the purpose, then destroy or anonymise it); **Québec Law 25** (the private-sector act as amended: destroy or anonymise once the purpose is achieved; an explicit retention notice) | Whether a single Canadian period satisfies Principle 4.5 and Québec's act; what Québec's notice needs |
| R3 (T1) | **Canada Consumer Product Safety Act**: s.14 (report an incident to Health Canada within two days of becoming aware, and a written report within ten days for manufacturers and importers); s.13 (keep documents for six years after the end of the year they relate to; which documents, and whether a consumer's identity is among them for a manufacturer, was not confirmed) | Whether s.13 or a recall order obliges keeping end-user contact |
| R3 (T2) | **Medical Devices Regulations** (SOR/98-282): distribution records (ss.52 to 56; the retention reads as the longer of the device's projected useful life and two years, unconfirmed) and recall (ss.63 to 65) | Whether distribution records reach end users, or stop at the first sale |
| Unit | Provincial law, one federal privacy statute, Québec's own | §5 |

## 5. The market unit (`UC-243`)

Today a market is an ISO 3166-1 alpha-2 country code. That was assumed, not derived. §4 already shows three places where it
may not fit: US limitation law is state law; the UK has three legal systems under `GB`; Canadian limitation and consumer
law is provincial. In the other direction, the EU might be treated as one market if counsel prefers one EU period.

- **K1.** For each market of P1, is a country the right unit for these periods? If not, which: a sub-national unit (a US
  state, a UK jurisdiction, a Canadian province) or a bloc (the EU or EEA as one)?
- **K2.** Is it acceptable to use **the longest period across a country's sub-units** for every owner in that country
  (one row per country, no schema change), at the cost of keeping some owners' data longer than their own sub-unit's law
  needs? That cost is the storage-limitation question again (GDPR Art. 5(1)(e), PIPEDA Principle 4.5, the CCPA's
  "reasonably necessary").
- **K3.** **Which market a registration belongs to:** the owner's residence at registration, the place of purchase, or the
  law the warranty's terms choose? If the owner moves, does the market change? Nothing chooses a registration's market
  today, because the registry service that takes registrations is not built.

§7 lays out what each answer costs to build, so the principal can decide as soon as counsel answers.

## 6. What to send back, per market

One row per market (or per sub-unit, if K1 says so), in the form the registry will hold. A row with any cell missing is
refused by the database (`REQ-WARR-05` (f)):

| Cell | Holds | Column |
|---|---|---|
| Market | The unit of §5 (today a two-letter country code) | `market` |
| Registration period | Whole months after warranty expiry (R1, raised to the floor of R3 if one applies) | `registration_months_after_expiry` |
| Its source | The statute, regulation or reasoning it rests on | `registration_period_source` |
| Note period | Whole days after a claim's resolution (R2) | `note_days_after_resolution` |
| Its source | As above | `note_period_source` |
| Recall-contact floor | Counsel's answer to R3 and its source; "none, because …" is an answer and needs its source too | `contact_floor_source` |
| Confirmed by | The counsel engagement, named as an organisation or by NeurOne's reference to the written advice (not a person's private details: the table holds no personal data, `REQ-WARR-04`) | `confirmed_by` |
| Confirmed on | The date of the advice | `confirmed_on` |

Also: the answers to R4 to R6, K1 to K3 and S1 to S7 (§3a), conditions that would reopen any figure (a change in the law, a new
market, the warranty terms changing), and the name, role and date of the person answering.

**What the answer changes.** The rows go into the policy table (a later change to a figure is refused unless its source
and confirmation date change with it). `UC-243` is moved to the register's "Justified or retired" table with counsel's
answer, or the key changes as §7 describes. `NP-PRIV-NOTICE-001` §8's warranty row is rewritten to the rule and the
periods (R5), which retires `UC-263`. `OI-PRIV-85` closes when every launch market has its row and the unit is confirmed.

## 7. What changing the market key would cost

The registry holds no data yet (no service takes registrations), so **every option below costs only code today**. Once
the first registration is stored, changing the key also means migrating rows and recomputing their dates, and deciding a
market for each existing owner. **Decide the unit before the first row.**

Where the key lives now:

| Place | What it holds |
|---|---|
| `warranty_retention_policy.market` | `CHAR(2) PRIMARY KEY CHECK (market ~ '^[A-Z]{2}$')` |
| `warranty_registrations.market` | `CHAR(2) NOT NULL REFERENCES warranty_retention_policy(market) ON DELETE RESTRICT`, indexed |
| `np_warranty_registration_dates()`, `np_warranty_note_retain_until()`, `np_warranty_policy_follow()` | Look up the policy row by exact `market` |
| `ci/test_warranty_schema.py` | Lists `market` in both tables as an allowed free character column (`FREE_CHARACTER_COLUMNS`), relying on the `CHECK` |
| `ci/test_warranty_lifecycle.py` | Fixtures in `GB` and `US`; a refused market `FR` |
| `REQ-WARR-05`, `UC-243` | The requirement and the register row |
| The registry service (not built) | Would set `market` when a registration is taken; nothing does today |

| Option | Schema change | Choosing a registration's market | Other cost |
|---|---|---|---|
| **A. Keep the country; one row per country at the longest sub-unit period (K2 yes)** | None | The owner picks a country (or it is derived from the address); K3 decides which country | Over-retention for owners in shorter sub-units. `UC-243` is justified by counsel's answer. **Cheapest** |
| **B. A bloc as a market (e.g. `EU`)** | None: `EU` passes the current `CHECK` (it is an exceptionally reserved ISO 3166-1 code). A mapping from member state to bloc is needed somewhere | The service maps the owner's country to its bloc | The bloc's period is the longest across its members unless counsel says otherwise; the same over-retention as A, at bloc scale |
| **C. Sub-national codes ([ISO 3166-2](../GLOSSARY.md#iso-3166-2), e.g. `US-CA`, `GB-SCT`, `CA-QC`) beside country codes** | Both `market` columns become `VARCHAR(6)`; the `CHECK` becomes `^[A-Z]{2}(-[A-Z0-9]{1,3})?$`; index unchanged | The owner must give a sub-unit, which the free-text address cannot be trusted to supply: the registration form asks for it (a new field), or derives it from a postal code | One row per sub-unit that launches (50-odd for a US-wide launch). Static gate: update the allowed-pattern note. Lifecycle tests: fixtures in sub-unit codes, and a test that a country-only code is refused where sub-units are required, or accepted where they are not |
| **D. Sub-national codes with a fallback to the country row** | As C, plus the three lookup functions try `US-CA`, then `US` | As C, but a country row covers sub-units counsel does not distinguish | The most flexible and the most to test: a test that the sub-unit row wins over the country row, that a change to either recomputes the right registrations (`np_warranty_policy_follow()` must then follow both), and that removing a country row in use by fallback is refused (today the foreign key enforces that; with a fallback it does not, so a trigger must) |
| **E. A second key for the tier (R4 yes)** | The policy key becomes `(market, tier)`; the registration's foreign key becomes composite on `(market, warranty_tier)` or a tier column mapped from `warranty_tier` | Already known at registration (`warranty_tier`) | Combines with any of A to D |

In every option the new figures still need their sources (`REQ-WARR-05` (f)), and the tests that prove a market with no
row is refused carry over unchanged. **Recommendation, for the principal once counsel answers: A wherever K2 is yes**,
because it changes nothing and the registry is still empty; **C only for a country where counsel says the longest period
is not acceptable**; D only if a country needs both.

## 8. What is assumed, and not checked

- That the warranty is NeurOne's commercial guarantee as manufacturer, with no separate seller warranty held in this
  registry. If NeurOne also sells directly, it is the seller too, and the sale-of-goods periods apply to it directly.
- That a registration is the only evidence of a warranty claim's eligibility NeurOne holds (proof of purchase may also do).
- That nobody needs the owner's identity after the registration period for product liability, which rests on device and
  design records kept under the quality system, not on who owns a unit.
- That a recall duty, where one exists, is met by the contact details held while the registration lives, plus public
  channels after. R3 tests this.

# Question for the principal: OI-PRIV-111, the manual override of a warranty registration and its record

**Status:** ANSWERED 2026-12-10 by [the principal](../GLOSSARY.md#the-principal): every question has a ruling (§11), corrected the same day on Q1, Q2 and Q6 (§11d). The rulings replace §3 to §8's recommendations, which stay as the trail. Recorded in `NP-FW-EMMC-002` §A.4a (7). Parts still meet locked rules and wait on `OI-PRIV-112` (the owner key on an employee-entered registration), `OI-PRIV-113` (card details, a typed justification) and `OI-PRIV-114` (keeping a registration until the owner ends it). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 asks for one; it is opened when the brief is sent.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-111` in `docs/status/pending-decisions.md`, raised 2026-12-10 from the user's Q3″ (d) ruling on `OI-PRIV-110`)

**To:** the principal for Q1 to Q3 and Q5's naming question. The Privacy Lead signs off the record (Q4 to Q6), which is the item's close condition. The service owner confirms which partner tiers authorize (Q1).

**Response needed:** an option for each question, a short rationale (`CLAUDE.md` §18 wants a derivation), anything that would reopen it, and your name, role and the date.

## 1. The question

The purchase transaction ID proves a helmet's first registration once (`OI-PRIV-110` Q3″ (c)). Apart from a transfer from the registered owner (`OI-SVC-10`), a **manual override** is the only way to register a helmet whose ID is:

- lost;
- spent, which includes the same owner registering again after an end;
- not in the sale record, as with a reseller's sale that was never reported.

You ruled that an override exists and that a record is kept "that it was a manual override and who authorized it". You then added that the authorizer is a NeurOne or partner employee, and that no one authorizes an override on a helmet they want to own (`NP-FW-EMMC-002` §A.4a (1)) **[checked]**. The item asks six questions:

- **Q1.** How does the override work, which employees may authorize one, and what do they check? (§3)
- **Q2.** May the employee see the sale record's purchaser beside the person registering? (§4)
- **Q3.** What verifies a gift recipient who has no receipt? (§5)
- **Q4.** Where does the override record live? (§6)
- **Q5.** What may it hold, and how is the employee identified? (§7)
- **Q6.** How long is it kept, and who may read it? (§8)

## 2. How claims are marked

**[checked]**: read in the file cited. **[assumed]**: not found in the document set; stated so it can be corrected.
**[proposal]**: this brief's suggestion, not a ruling.

What the documents already settle, and this brief does not reopen:

- **Registering is the owner's act, from the owner's app, online only.** The call carries the hub's [warranty token](../GLOSSARY.md#warranty-token), the serial, the owner's identity and the owner's public key. Today the purchase transaction ID is checked against the sale record. The registry stores the purchase date and never the ID (`NP-FW-EMMC-002` §A.4a (1), (2), (4)) **[checked]**.
- **A registration is the owner's consent to [SHDR](../GLOSSARY.md#shdr) upload for that helmet** (`REQ-SHDR-08`, `CLAUDE.md` §6.0). A desk that registered for a person would consent in their place, which is `OI-SVC-10` point 3, still open (`docs/human-input/oi-svc-01-warranty-and-depot-terms.md` §0c) **[checked]**.
- **The sale side answers only whether an ID matches, and the date.** It learns nothing about who registered (Q3″ (b)) **[checked]**.
- **No free text sits beside the owner's identity.** Every character column outside the claim notes is enumerated, or is one of the identity and purchase fields §A.4 lists (`REQ-WARR-02` (b)) **[checked]**. **The registry holds no time finer than a day** (`REQ-WARR-03`) **[checked]**.
- **Ending a registration erases the owner's name, email and address at once.** The token, serial, dates and claims stay until `retain_until` (`REQ-WARR-08`) **[checked]**.
- **Nothing about the owner reaches the SHDR or the fleet** (`CLAUDE.md` §5.1, §6.0; `NP-FW-EMMC-002` §A.5) **[checked]**.
- **There is a partner app.** Partners look up a helmet by serial in it, and each tier sees only its own cases while the Depot sees all (`OI-SVC-01` B2 to B4, ruled 2026-12-10) **[checked]**. No partner login is specified (`docs/human-input/oi-svc-08-partner-safety-report.md` §5) **[checked]**. The partner app itself is not built **[checked]**.

## 3. Q1: how the override works, who authorizes it, and what they check

### 3a. The mechanism

| | Option | Cost |
|---|---|---|
| **M-A** | **An override code.** The employee, logged into the partner app on their own account, issues a one-time code bound to the helmet's serial and to a reason (§7). The owner enters it in their own app where the transaction ID would go. The registry accepts it once, for that serial only, before it expires, and records the override | The registration stays the owner's act: their consent, their owner key, their identity typed by them. The partner app needs individual accounts and a code store. The code's expiry is a new figure, chosen when it is built and registered then (`CLAUDE.md` §19) |
| **M-B** | The employee registers the helmet on the person's behalf in the partner app | One step for the person. The partner consents to SHDR upload in the owner's place, which is `OI-SVC-10` point 3. The owner key would not be made in the owner's app (§A.4a (2)), and the partner app would handle the owner's name, email and address |
| **M-C** | NeurOne support marks a serial as cleared, by phone or email, and the owner then registers with no ID | No partner tooling. No one sees the helmet or the evidence. A cleared serial is open to anyone who registers it next |

**[proposal] M-A.** It is the only option that keeps the registration and the consent with the owner, as the owner's app already does for the ID path. The code is just a second kind of proof in the same call.

### 3b. Who authorizes

| | Option | Cost |
|---|---|---|
| **W-A** | NeurOne staff (support and the Depot) and tier A and B partner employees issue codes. **A tier C desk takes the evidence and sends the request through the partner app; NeurOne support issues the code** | B1 still works at a retail desk: an unregistered helmet presented for warranty work is registered then (`OI-SVC-01` B1) **[checked]**. A tier C customer waits for NeurOne |
| **W-B** | Every tier issues codes, tier C included | Fastest at the desk. Tier C has the least training (2 hours initial, `docs/reference/service-network.md` §8.1) **[checked]** and the most staff, so it has the most people able to create a warranty |
| **W-C** | NeurOne staff only | Fewest authorizers. Every override waits on NeurOne, the tier A and B partners included |

**[proposal] W-A.** The partner app enforces two rules in every option:

- **Accounts are individual and never shared.** Otherwise "who authorized it" names a counter, not an employee.
- **A code cannot be redeemed by a registration whose email is the issuing account's own.** That is the mechanical half of "no one authorizes an override on a helmet they want to own". Employees also declare it when they issue a code.

**[assumed]** Partner contracts can require individual accounts. That belongs to the partner login, which is not specified.

### 3c. What the employee checks

| | Option | Cost |
|---|---|---|
| **V-A** | **The person has the helmet and shows evidence of its sale.** Registering already needs the helmet, because the app reads the token from it. The evidence is a receipt, gift receipt, shipping document, invoice, order confirmation or reseller's confirmation that names this helmet's serial or a transaction ID. The employee checks that the evidence names this helmet. Where it carries an ID, the partner app asks the sale side and gets the same answer the registry would: match or not, spent or not, and the date. The person need not be the purchaser | Covers a clinic's staff, a gift and the owner who returns after an end. It does not stop a person who holds both the helmet and someone else's paperwork |
| **V-B** | As V-A, plus **the person is the purchaser**: the name on the evidence matches a photo ID the employee inspects | Closer to your example of the clerk verifying the purchaser. It excludes every registrant who is not the purchaser, though the [warranty owner](../GLOSSARY.md#warranty-owner) is "not assumed to be the user" and may be a clinic (`CLAUDE.md` §6.0) **[checked]**. A clerk also inspects an identity document. Recording nothing about it is a rule the partner must follow, and the design cannot enforce it |

**[proposal] V-A.** Your ruling says the clerk "might" verify the purchaser, which reads as an example, not a requirement **[assumed]**. If you meant a requirement, V-B is the option, and Q3 then needs its own answer.

## 4. Q2: may the employee see the sale record's purchaser?

Checking the person against the sale record's purchaser puts the purchaser's identity beside the registrant's. *(Corrected 2026-12-10: this said it was "the one join Q3″ (b) keeps apart", and J-A and J-B below lean on that. It overstated (b), which governs only what the automated registration call passes: the registry keeps no transaction ID and the sale side learns nothing about who registered. No rule keeps an employee from seeing both; §11d.)*

| | Option | Cost |
|---|---|---|
| **J-A** | **No.** The employee sees the person's own evidence and the sale side's match, spent and date answer, never the sale record's purchaser. The sale side learns only that an ID was checked for an override, as it already learns that an ID was spent | Under V-B the comparison is with the person's paper, not with NeurOne's sale record, so altered paper is caught only if its ID fails to match |
| **J-B** | Yes, for overrides only, with each look-up logged | A stronger check. The purchaser and the registrant are joined for every override, and the sale side learns who registered, which Q3″ (b) ruled out for the ordinary path |

**[proposal] J-A.** The match answer already catches an ID that does not belong to the helmet. *(Its second reason, that J-B weakens a separation ruled for every registration, rested on the overstatement corrected above.)*

## 5. Q3: a gift recipient with no receipt

A gift receipt shows the ID (Q3″ (e)) **[checked]**, so an ordinary gift registers by the ID path with no override. This question covers only a recipient with no receipt and no gift receipt.

| | Option | Cost |
|---|---|---|
| **G-A** | **Any evidence of the sale counts under V-A, whoever holds it.** The giver forwards the receipt or the order confirmation, and the recipient shows it. With no evidence at all, there is no override | The recipient has to ask the giver. A helmet with no evidence stays unregistered, but the recall still reaches it in the app (`REQ-WARR-10`) **[checked]** |
| **G-B** | Possession alone is enough when the sale record shows the serial sold and its ID unspent, so the helmet has never been registered | No paperwork. A stolen helmet that was never registered can be registered by the thief. The purchaser who arrives later with the receipt meets "already registered" and needs a transfer |

**[proposal] G-A.** Under V-B neither option works, because the recipient is not the purchaser.

## 6. Q4: where the record lives

| | Option | Cost |
|---|---|---|
| **R-A** | **A table of its own in the warranty registry** (`warranty_overrides`), keyed to the registration with `ON DELETE CASCADE`. It holds no owner fields | Meets `REQ-WARR-04` by cascade. An end (`REQ-WARR-08`) erases the owner from the registration and leaves the override row, which names no owner, until the registration's `retain_until`. Access can be granted to the table separately from the identities |
| **R-B** | A staff log in the partner app's back end, keyed by the warranty token | A second store tied to registrations by a join key outside the registry, with its own retention to set. Reading it with the registry puts the employee and the owner side by side anyway |
| **R-C** | Columns on the registration row | No new table. The employee's identity sits in the owner's row, and anyone who reads the owner reads the employee |

**[proposal] R-A.** Never the SHDR or the fleet in any option (§2) **[checked]**. The pending code (§3a M-A) lives in the registry too, and is deleted when it is redeemed (its content moves into the override row) or when it expires.

## 7. Q5: what the record holds

Ruled: that the registration was an override, and who authorized it. **[proposal]** The row holds, all enumerated or keys, so `REQ-WARR-02` holds:

| Field | Type | Why |
|---|---|---|
| `override_id` | random `UUID` | Its own key, not sequential (`REQ-WARR-09` (c) uses the same reasoning) |
| `registration_id` | key, `ON DELETE CASCADE` | Which registration it authorized; the serial comes through it, never copied |
| `authorized_on` | `DATE` | `REQ-WARR-03`: a day, not a time |
| `authorizing_staff_id` | `UUID` from the partner directory | Who authorized it (see below) |
| `authorizing_org` | enumerated: NeurOne, or a partner's ID | Which organisation, for the reader rules in §8 |
| `reason` | enumerated: `id_lost`, `id_spent`, `sale_unreported`, `gift_no_receipt` | Shows why the ordinary path failed, without prose |
| `evidence_kind` | enumerated: `receipt`, `gift_receipt`, `shipping_document`, `invoice`, `order_confirmation`, `reseller_confirmation` | What was seen, never a copy of it, its number, or a scan |

It holds nothing about the registrant beyond the registration it points at, no copy of the evidence and no free text.

**How the employee is named.** You ruled the record names the employee **[checked]**.

| | Option | Cost |
|---|---|---|
| **N-A** | A staff ID from NeurOne's partner directory, which resolves to the employee's name and organisation | Names change and repeat, and the directory keeps the history. The registry holds no new character column, so `REQ-WARR-02` (b) stands as written. The directory has to keep its rows as long as any override cites them |
| **N-B** | The employee's name as text in the row | Readable without the directory. A new free character column outside the §A.4 list, so `REQ-WARR-02` (b) needs an amendment, and a name is not unique |

**[proposal] N-A.** Ask the principal whether a directory ID counts as naming the employee.

## 8. Q6: how long it is kept, and who reads it

**[proposal]**

- **Kept as long as the registration it authorized.** It is deleted with the registration by the daily job at `retain_until` (`REQ-WARR-05`), by an erasure (`REQ-WARR-06`), and by cascade in every case. A legal hold on a claim keeps the registration, so it keeps the override row too. No separate period needs to be set, and counsel's per-market periods (`OI-PRIV-85`) govern it through the registration **[assumed]**: whether an override record needs a longer period than its registration, for fraud review, is counsel's question.
- **Readers.**
  - NeurOne warranty staff and the Depot read every row.
  - A partner reads the rows its own employees authorized (the `OI-SVC-01` B4 pattern).
  - The Privacy Lead and auditors read every row.
  - An owner's access request shows that their registration was an override and which organisation authorized it. It does not show the employee, whose identity is not the owner's data.
  - No one else reads the table, and nothing outside the registry project can.

## 9. What changes where, once ruled

- `NP-FW-EMMC-002` §A.4a (1): the override code as a second proof in the registration call, and the refusals it adds (code unknown, expired, used, wrong serial, the issuer's own email).
- `REQ-WARR`: a new row for the override record (place, fields, retention, readers), with a test against the schema like `REQ-WARR-01` to `-11`.
- `REQ-SW03-23` (c): the app accepts an override code where the ID goes, and names the override when an ID is refused (it already names it).
- `ci/warranty/warranty_registration_schema.sql`: the `warranty_overrides` table and the pending-code table. Built under `OI-PRIV-109`'s service, not here.
- The partner app (not built): individual accounts, code issuance and the tier C request.
- `OI-SVC-10` point 3 is answered for the override path only: the desk issues a code, and the owner registers.
- `docs/status/unjustified-choices.md`: a row for the code's expiry when it is chosen.

## 10. What to send back

For each of Q1 (M, W, V), Q2 (J), Q3 (G), Q4 (R), Q5 (the fields, and N) and Q6, pick an option or say what to change. Add a short rationale, anything that would reopen it, and your name, role and the date. The Privacy Lead's sign-off on Q4 to Q6 closes the item with your answers.

## 11. Answers received (the principal, 2026-12-10)

> **The principal's words**, typed in the session that started this one and relayed here unchanged:
>
> "OI-PRIV-111: Q1: Every party (NeurOne or partner employee) using the [warranty registration](../GLOSSARY.md#warranty-registration) system will have a login
> (userid + password). The party must be logged in to process a warranty registration. NeurOne and partners can limit
> which of their logins has override authority. If the party processing the registration has override authority, they may
> override by simply selecting 'Override' as a choice and selecting/entering their reason for the override. Every party
> creating a warranty registration will be linked to that registration via their login, whether an override was used or
> not. Things that can be checked to validate an override choice include matching purchaser details with presented
> identity documents, matching credit card info, and the like. More choices may be added later; Q2: yes - that may be
> what they use to determine an override is warranted; Q3: Some kind of proof from the original purchaser. The original
> purchaser will be able to request an additional gift receipt be generated and forwarded to the recipient; Q4: The
> override record lives in NeurOne's warranty system; Q5: The override record is just a flag on the warranty record and a
> justification. That justificaiton may be one of the ones previously listed in Q1 or a typed in reason. The employee is
> identified by their login information - which is stored for every warranty registration done by an employee; Q6:
> warranty records are kept indefinitely. NeurOne may read all of them. Partners may read those where a partner employee
> processed the warranty registration."

### 11a. How each is read

| Q | Ruling, as read | Where it differs from the recommendation | Status |
|---|---|---|---|
| **Q1** | **Every employee who processes a registration has an individual login** (user ID and password), and NeurOne and each partner choose which of their logins carry override authority. **To override, the employee selects *Override* and gives a justification.** Checks that may support one include purchaser details matched against identity documents, card details matched, and the like, and the list may grow. **Every registration an employee processes links to that employee's login, override or not.** The registration the owner makes from their own app with the transaction ID (`NP-FW-EMMC-002` §A.4a (1)) is read as unchanged, with no employee and no login **[assumed]** | Not M-A (the code), M-B: the employee processes the registration. Not a fixed tier list (W-A): each organisation sets authority per login. The checks include the purchaser match of V-B | Written in §A.4a (7). **Corrected (§11d):** the employee enters what the owner tells them, so the consent stays the owner's. Left: the owner key (§11b, `OI-PRIV-112`) |
| **Q2** | **Yes:** the employee may see the sale record's purchaser details, and that may be how they decide an override is warranted | J-B, without the logging | Written in §A.4a (7). **Corrected (§11d):** no rule keeps the two apart, so nothing collides |
| **Q3** | **Proof from the original purchaser.** The purchaser may ask for an additional gift receipt, which shows the transaction ID (Q3″ (e)), to be generated and forwarded to the recipient | Narrower than G-A: the proof comes from the purchaser | Written in §A.4a (7). Who forwards the receipt is not said: if NeurOne sends it, the sale side learns the recipient's contact, which Q3″ (b) keeps from it **[assumed]**. Left to `OI-PRIV-111` |
| **Q4** | **In NeurOne's warranty system**, read as the warranty registry (`ci/warranty/warranty_registration_schema.sql`), never the SHDR or the fleet | As R-A or R-C; Q5 picks R-C | Written in §A.4a (7) |
| **Q5** | **A flag on the registration and a justification**, either one from the Q1 list or a typed reason. **The employee is identified by their login**, stored for every registration an employee processes | R-C, not R-A's own table; the employee by login, as N-A; a typed reason allowed | Written in §A.4a (7). **The typed reason collides** with `REQ-WARR-02` (§11b, `OI-PRIV-113`) |
| **Q6** | **Warranty records are kept indefinitely.** NeurOne reads them all; a partner reads those its own employees processed | Not tied to the registration's retention | Readers written in §A.4a (7). **Corrected (§11d):** kept until the warranty owner ends the registration. That meets `REQ-WARR-04`, `-05` and `-07` (§11b, `OI-PRIV-114`) |

### 11b. Where a ruling meets a locked rule (as corrected, §11d)

Each item below is raised rather than settled here. **Until it is settled, the locked rule stands** and the ruling's
part that meets it is not in force (`NP-FW-EMMC-002` §A.4a (7)).

- **`OI-PRIV-112`, Q1: the owner key on a registration an employee enters.** The consent no longer collides: the employee
  enters what the warranty owner tells them, the choice to register included, and registering is the owner's consent to
  SHDR upload (`OI-PRIV-101`, `REQ-SHDR-08`) **[checked]**. What the correction does not settle:
  - **The owner key.** It is made in the owner's app and signs an end (`NP-FW-EMMC-002` §A.4a (2)) **[checked]**. A
    registration an employee enters has none, so its owner could end it only by the email link until the app adds one.
  - **The owner's app.** The app learns of the registration, and records the owner's per-helmet consent in the owner's
    store (`REQ-SHDR-08`, `REQ-SHDR-10`), only when the owner connects their own app **[assumed]**.
  - **For the principal to confirm:** that the owner can still register from their own app with the transaction ID
    (§A.4a (1)), beside the employee route. That reading is assumed here.
- **`OI-PRIV-113`, Q1 and Q5: card details, and a typed justification.** *(The purchaser look-up is withdrawn from this item
  by §11d.)*
  - **Card details:** "matching credit card info" brings card data to the person doing the check. Card data falls under
    PCI DSS, which no NeurOne document addresses **[assumed]**, and none of it may reach the registry.
  - **The typed justification:** `REQ-WARR-02` (b) and (c) allow no free character column beside the owner's identity.
    Free text is kept only in `warranty_claim_notes`, behind its own role, because text about a stimulation device
    collects health statements ([GDPR](../GLOSSARY.md#gdpr) Art. 9(1), Art. 5(1)(c)) **[checked]**. A typed reason on the registration row is
    that hole. To decide: the list grows and the typed reason goes, or the typed reason lives apart from the identity as
    a claim note does, behind its own role.
- **`OI-PRIV-114`, Q6: a registration kept until the warranty owner ends it.**
  - **Ending already fits.** An end erases the owner's identity at once (`REQ-WARR-08`, `OI-PRIV-101`), and an erasure
    request is the owner's choice (`REQ-WARR-06`) **[checked]**.
  - **What still collides:**
    - **Retention.** A registration is deleted by the daily job once past `warranty_expires` plus its market's period,
      whether or not the owner ended it (`REQ-WARR-05` (a), (c); `REQ-WARR-04`; the `OI-PRIV-54` rulings) **[checked]**.
      Keeping a live registration until it is ended means a live registration has no `retain_until`. A date then
      applies only from the end, to what `REQ-WARR-08` (c) keeps.
    - **Transfer.** A registration for the same serial under a new token marks the earlier one transferred and removes
      its owner's identity at once (`REQ-WARR-07`) **[checked]**. That ends a registration the owner did not end, and an
      override (§A.4a (7)) can now cause it without the prior owner's say.
  - **What stays counsel's:** whether keeping a live registration with no end date meets each market's storage limit
    (GDPR Art. 5(1)(e)) while it still serves the warranty and the safety notices; and statutory erasure (`OI-PRIV-85`,
    `OI-PRIV-102`) **[checked]**.

### 11c. What `OI-PRIV-111` keeps

`OI-PRIV-111` is narrowed, not closed. It still needs:

- the override's `REQ-WARR` row (place, fields, readers, and the gate test), once `OI-PRIV-113` and `OI-PRIV-114` say what
  the row may hold and for how long;
- the staff login and override authority, designed for the partner app and the registry (the login's strength, such as a
  second factor, is not ruled);
- the gift receipt reissue, including who forwards it;
- the Privacy Lead's sign-off.

### 11d. Corrections (the principal, 2026-12-10)

> **The principal's words**, typed in the session that started this one and relayed here unchanged:
>
> "Q2: There is no rule that the purchaser and registrant are never joined. Why do you think there is? Q6: Correction -
> the records are kept until the warranty owner chooses to terminate the registration; Q1: The employee is merely
> entering what the warranty owner tells them - so if the warranty owner still has the choice about SHDR consent"

- **Q2.** **The principal is right: no such rule exists.** The idea came from this brief and from `oi-priv-110-warranty-terms.md`
  §7b (d), which overstated the Q3″ (b) ruling. (b) is that session's proposal about the automated registration call, which
  the user accepted: the registry keeps no transaction ID, and the sale side learns nothing about who registered. It
  governs that data flow only. **Applied as ruled:** during an override, the employee may see the sale record's purchaser
  details. Both briefs' wording is corrected in place.
- **Q6.** **Records are kept until the warranty owner ends the registration**, in place of "kept indefinitely". §11b
  `OI-PRIV-114` is rewritten around this.
- **Q1.** **Read as:** the employee keys in only what the warranty owner tells them, the choice to register included, and
  so the consent to SHDR upload stays the owner's act. The last sentence of the correction is incomplete as typed, and this
  reading fills it **[assumed]**. `OI-PRIV-112` is narrowed to the owner key and the owner's app.

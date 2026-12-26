# Procedure: warranty intake and triage (tier C)

**Status:** DRAFT, written on 2026-12-09 from the service network design and the documents named below, and **not yet reviewed by the service owner** ([the principal](../GLOSSARY.md#the-principal), CEO). No partner has run it and no helmet hardware is committed, so every step describes the design, not a tested procedure. Where a figure, a tool or an acceptance limit is not defined anywhere, this document says so and sends the helmet on; it never supplies one. Until the service owner issues it, the *interim* routing in the tier document still applies.

**For:** retail service desks. Read `service-tier-c-retail-triage.md` and `service-network-overview.md` first; this document is the step-by-step form of the triage in the first. **You do not repair, open or connect the helmet.**

## 1. Before the person arrives

You need the partner app and your tier C training (2 hours, then 30 minutes online each year). You need no other equipment.

## 2. Steps

1. **Greet and say what you will and will not do.** "I can take the helmet in and send it to the right place. I can't repair it, and I never need your recovery code, passphrase, backup or any health information. Please keep them."
2. **Check whether they need a visit at all.** Owners do these themselves: swapping a [zone module](../GLOSSARY.md#zone-module), mounting a lens on the sliding rail, the hub fan, cleaning. If that is the whole need, help them do it (`zone-module-placement-guide.md`) and stop. **If a part the owner swaps alone is faulty, the owner asks [NeurOne](../GLOSSARY.md#neurone) for a warranty replacement** (it is sent with a return label, after a charge hold that is dropped when the faulty part arrives within 3 weeks; ruled 2026-12-22, `OI-SVC-01`). You do not order, hold or ship one.
3. **Take the serial number** from the helmet (and the hub, if it comes too). Check it matches, and note whether the unit is Home ([T1](../GLOSSARY.md#t1)) or Pro ([T2](../GLOSSARY.md#t2)). If you cannot tell, say so on the record. **Enter the serial in the partner app.** It shows whether the helmet is registered, or ever has been, and its service history (equipment facts only). It does not show who the owner is. *(Ruled 2026-12-10, not built: `OI-SVC-01`.)*
   - **Not registered:** the helmet has to be registered when it is presented for warranty work. Registration is the owner's own act and consent, and the desk never gives that consent for anyone. **The desk may register a helmet only with the consent of the party who brings it in, and only if that party is able to give it** (the owner, or someone entitled to act for the owner; a patient of a clinic, or someone dropping it off for another, may not be). **If the party's name does not match the name on the purchase transaction, the desk takes their name, the type of identity document and its number, for tracing a theft or a fraud** (ruled 2026-12-24); if the names match, nothing is kept. **Tell the party that the information is kept for 1 year, that it is for security and fraud prevention, and that only NeurOne can read it, and only with a court order** (the wording is counsel's, per market). The details go to NeurOne's [warranty registration](../GLOSSARY.md#warranty-registration) and nowhere else, and you do not keep a copy. **Compare the party's name with the name on the receipt they show; enter the details in the app's fields, which go straight to NeurOne, and never write them on paper or photograph them or the document.** How the desk finds out whether the party can consent is not defined yet (`OI-SVC-10`): until then, tell the person it must be done, and route the helmet as in step 8. (Ruled 2026-12-20.)
4. **Take the problem in the person's words, about the equipment only.** Ask what the helmet or the app did: did not start, would not update, a module not recognised, a crack, a rattle, a lens that does not fit. **If the person volunteers anything about their health, their sessions or their settings, do not write it down** and do not ask for more.
5. **Ask once: was it dropped or knocked?** Yes does **not** go to tier B for an inspection: tier B does not inspect a knocked helmet for clearance, and **only what is actually broken is sent to [NeurOne](../GLOSSARY.md#neurone)** (step 8). A Pro (T2) unit or a safety-relevant complaint goes to the Depot (step 8). Do not ask whether it was being worn or whether anyone was hurt; if the person says so, follow section 4.
6. **Look at the outside only.** Note visible damage (cracked shell or lens, loose or missing parts, a damaged cable) in plain words. Do not power it on to test it, do not connect it to your equipment and do not open anything.
7. **Route** with the table in step 8, using the **first** row that fits (the rows are in priority order: a safety-relevant complaint or a Pro (T2) unit goes to the Depot even when the helmet was also dropped or has a lens problem).
8. **Routing table**

| What you found | Send to |
|----------------|---------|
| A safety-relevant complaint, or a report that someone was hurt or felt unwell, on **any** unit (Home or Pro) | Depot, and **tell [NeurOne](../GLOSSARY.md#neurone) support on the same business day**, separately from the helmet (section 4) |
| A Pro (T2) unit, or you cannot tell whether it is Home or Pro | Depot (NeurOne mail-in) |
| Prescription clip, lens, lens fit or lens damage | Tier A |
| Dropped or knocked, and a **detachable part** (one that is user-swappable, optional, or connected through an interface such as [USB](../GLOSSARY.md#usb): a module, a lens, a cable, an accessory) is broken | Depot: **send only the broken part**, not the helmet. A broken shell, hub or other part that does not detach: the helmet goes to the Depot |
| Dropped or knocked, and **nothing is visibly broken** | **The rest of the inspection, including power-up and diagnostics, still has to be run** (ruled 2026-12-22, `OI-SVC-04`); who runs it, the diagnostics and what passes are **not defined yet**. Write down what you see, do not power it on yourself, and tell the person you cannot clear the helmet for use. Ask NeurOne what to do with it |
| Module will not seat or is not identified; update will not complete; helmet will not start | Tier B |
| Storage fault | Depot (a replacement chip is provisioned only at the Depot, `OI-SVC-03`) |
| Anything not listed, or you are not sure | Depot (NeurOne mail-in) |

9. **Pack it for the next place:** the helmet in its hard case with the hub and cables, and the outside marked with the **serial number only**. No note inside that mentions health.
10. **Tell the person what happens next:** who holds the helmet, who will contact them and how. **Do not promise a repair, a price, a warranty decision or a time** unless NeurOne has given you one. Remind them to keep their own backup, recovery code and passphrase. **Do not tell them the helmet is, or is not, safe to use:** you have not tested it and cannot.
11. **Write the record** (section 3) and hand the helmet on.

## 3. The record (the intake form)

The form holds **equipment facts only**. Each field is filled from what you read on the helmet, saw on the outside, or were told about the equipment. Nothing on it is about the person.

| Field | Content | Notes |
|-------|---------|-------|
| Date | The day you took the helmet in | |
| Desk | Your partner and location, as the app names them | Filled by the app |
| Helmet serial | As printed on the helmet | Check it twice |
| Hub serial | If the hub came too, else "not brought" | |
| T1 or T2 | Home (T1), Pro (T2) or "not known" | If you cannot tell, say so |
| Brought with it | Which of these came: hub, cables, hard case, zone modules, lens or prescription clip | Equipment only; no accessory counts or values |
| The problem, about the equipment | One of: did not start, would not update, module not recognised, lens or clip, crack or visible damage, rattle or loose part, other | Then a line in the person's words about what the *helmet or the app* did |
| Dropped or knocked | yes, no, not said | Ask once |
| Visible condition | Plain words, outside only | No power-on test |
| Sent to | Tier A, tier B, or Depot, and by what means (for a knock, the broken part, not the helmet) | From the routing table in section 2 |
| A report was made to NeurOne | yes (date) or no | A flag only; see below |

**Never record** anything about the person's health, sessions, settings or data, and no name, contact detail or other fact about the person that the form does not ask for. The form has no field for a warranty decision, a cost or a time: those are NeurOne's to give (section 5). **The desk records no contact detail.** NeurOne reaches the person through the [warranty owner](../GLOSSARY.md#warranty-owner)'s registered contact (ruled 2026-12-10), so the form has none. 

**A safety report is a flag on the form, never text.** If you passed a report to NeurOne (section 4), write only that you did and the date. The report itself goes to NeurOne separately from the helmet and the form (`service-network-overview.md` rule 5).

## 4. Stop and escalate

- A person asks you to read, restore or look at their data: **say no, and say why** (it is sealed under their own key and you have no way to open it).
- A person describes harm or a safety event involving the helmet (or says someone was hurt or felt unwell), or the complaint is safety-relevant: take the helmet in, route it to the **Depot**, and tell NeurOne support on the **same business day**, separately from the helmet, for a Home (T1) or a Pro (T2) unit alike (`service-network-overview.md` rule 5). **Write nothing about anyone's health**: the serial number and that a report was passed on, only. Do not give the helmet back to the person. The report goes through the form in the partner app, with a phone line as the backup, and NeurOne gives you a receipt that shows in the app. This is the working rule until the contract wording is confirmed and the app form and phone number are issued (`OI-SVC-08`).
- A person asks to convert a Home helmet to Pro: it is not done at any service point. A new Pro unit is bought, and their modules carry over by the ordinary module swap.

## 5. The hand-off, and what is not defined yet

**What the partner app records:** the fields of section 3, and nothing else. NeurOne holds the record; the partner app shows it (ruled 2026-12-10).

**What it hands on, and to whom:** because NeurOne holds the record and shows it in the partner app, the next place finds it by **entering the helmet's serial number**: the service history comes up, and the app shows what that place should expect to receive. The helmet itself carries the serial on its outside and **no note** (step 9). The receiving place adds what it did and found. Tiers A and B see their own cases and the Depot sees all; no one else does.

**What does not travel with it:** a health fact, a session, a setting, a backup, a recovery code, a passphrase, or a copy of any of them; a warranty decision made at a desk.

**Ruled (the principal, 2026-12-10; the drafts follow it, nothing is built):**

- Only the warranty owner may claim. A change of owner transfers the warranty through a process that verifies the new owner with the prior one (not designed yet: `OI-SVC-10`). **The process must also cover an owner's legal name change and a typo in the registration** (an undiscovered typo can leave a registration no one can prove or move, like an owner that has closed). Ruled 2026-12-20; not designed.
- **The Depot alone decides a warranty claim**, at least initially. A tier A, B or C place reports what it saw and never says whether the warranty applies.
- **No turnaround time is promised** initially. Do not give one.
- **A helmet under warranty is swapped for an equivalent one** (Home for Home, Pro for Pro), not lent. The person backs up the old helmet and restores onto the new one. The warranty period runs from the **original purchase** and does not restart. A helmet out of warranty gets no swap and no loan. **A contract on a helmet counts as a warranty for the swap.**
- A helmet reporting harm is **held unopened until NeurOne authorizes action** (`OI-SVC-08`).

**Not defined yet** (`OI-SVC-01`, `OI-SVC-10`; the questions are in `docs/human-input/oi-svc-01-warranty-and-depot-terms.md`). Until NeurOne issues them, say so and do not invent them:

- The **warranty period** and what the warranty covers and excludes (recommendations are drafted and not ruled; counsel states each market's minimum). Do not tell a person how long a warranty lasts or what it covers.
- How a helmet is registered at a desk, and how a warranty is transferred.
- How the helmet reaches the Depot and comes back (a partner consolidates and ships, and helmets return to partners in bulk, each record showing its state when returned; the carrier, packaging and cost are not defined).

Ask NeurOne for them. They are written into `service-tier-c-retail-triage.md` and `service-depot.md`, and this section is replaced by them, when `OI-SVC-01` closes.

# Procedure: warranty intake and triage (tier C)

**Status:** DRAFT, written on 2026-12-09 from the service network design and the documents named below, and **not yet reviewed by the service owner** (the principal, CEO). No partner has run it and no helmet hardware is committed, so every step describes the design, not a tested procedure. Where a figure, a tool or an acceptance limit is not defined anywhere, this document says so and sends the helmet on; it never supplies one. Until the service owner issues it, the *interim* routing in the tier document still applies.

**For:** retail service desks. Read `service-tier-c-retail-triage.md` and `service-network-overview.md` first; this document is the step-by-step form of the triage in the first. **You do not repair, open or connect the helmet.**

## 1. Before the person arrives

You need the partner app and your tier C training (2 hours, then 30 minutes online each year). You need no other equipment.

## 2. Steps

1. **Greet and say what you will and will not do.** "I can take the helmet in and send it to the right place. I can't repair it, and I never need your recovery code, passphrase, backup or any health information. Please keep them."
2. **Check whether they need a visit at all.** Owners do these themselves: swapping a zone module, mounting a lens on the sliding rail, the hub fan, cleaning. If that is the whole need, help them do it (`zone-module-placement-guide.md`) and stop.
3. **Take the serial number** from the helmet (and the hub, if it comes too). Check it matches, and note whether the unit is Home (T1) or Pro (T2). If you cannot tell, say so on the record.
4. **Take the problem in the person's words, about the equipment only.** Ask what the helmet or the app did: did not start, would not update, a module not recognised, a crack, a rattle, a lens that does not fit. **If the person volunteers anything about their health, their sessions or their settings, do not write it down** and do not ask for more.
5. **Ask once: was it dropped or knocked?** Yes goes to tier B for an impact inspection, whatever else is wrong, **unless it is a Pro (T2) unit or the complaint is safety-relevant: those go to the Depot** (step 8). Do not ask whether it was being worn or whether anyone was hurt; if the person says so, follow section 4.
6. **Look at the outside only.** Note visible damage (cracked shell or lens, loose or missing parts, a damaged cable) in plain words. Do not power it on to test it, do not connect it to your equipment and do not open anything.
7. **Route** with the table in step 8, using the **first** row that fits (the rows are in priority order: a safety-relevant complaint or a Pro (T2) unit goes to the Depot even when the helmet was also dropped or has a lens problem).
8. **Routing table**

| What you found | Send to |
|----------------|---------|
| A safety-relevant complaint, or a report that someone was hurt or felt unwell, on **any** unit (Home or Pro) | Depot, and **tell NeurOne support on the same business day**, separately from the helmet (section 4) |
| A Pro (T2) unit, or you cannot tell whether it is Home or Pro | Depot (NeurOne mail-in) |
| Prescription clip, lens, lens fit or lens damage | Tier A |
| Dropped or knocked (any cause) | Tier B, impact inspection |
| Module will not seat or is not identified; update will not complete; helmet will not start; storage fault | Tier B |
| Anything not listed, or you are not sure | Depot (NeurOne mail-in) |

9. **Pack it for the next place:** the helmet in its hard case with the hub and cables, and the outside marked with the **serial number only**. No note inside that mentions health.
10. **Tell the person what happens next:** who holds the helmet, who will contact them and how. **Do not promise a repair, a price, a warranty decision or a time** unless NeurOne has given you one. Remind them to keep their own backup, recovery code and passphrase. **Do not tell them the helmet is, or is not, safe to use:** you have not tested it and cannot.
11. **Write the record** (section 3) and hand the helmet on.

## 3. The record

| Field | Content |
|-------|---------|
| Date | |
| Helmet serial (and hub serial) | |
| T1 or T2, or "not known" | |
| What the person said is wrong (equipment only) | |
| Dropped or knocked: yes, no, not said | |
| Visible condition, in plain words | |
| Sent to (A, B or Depot) and by what means | |
| Safety-relevant report made to NeurOne: yes (date), no | |

**Never record** anything about the person's health, sessions, settings or data.

## 4. Stop and escalate

- A person asks you to read, restore or look at their data: **say no, and say why** (it is sealed under their own key and you have no way to open it).
- A person describes harm or a safety event involving the helmet (or says someone was hurt or felt unwell), or the complaint is safety-relevant: take the helmet in, route it to the **Depot**, and tell NeurOne support on the **same business day**, separately from the helmet, for a Home (T1) or a Pro (T2) unit alike (`service-network-overview.md` rule 5). **Write nothing about anyone's health**: the serial number and that a report was passed on, only. Do not give the helmet back to the person. The report goes through the form in the partner app, with a phone line as the backup, and NeurOne gives you a receipt that shows in the app. This is the working rule until the contract wording is confirmed and the app form and phone number are issued (`OI-SVC-08`).
- A person asks to convert a Home helmet to Pro: it is not done at any service point. A new Pro unit is bought, and their modules carry over by the ordinary module swap.

## 5. Not defined yet

The warranty terms, the intake form, the hand-off steps in the partner app and the Depot's shipping instructions have not been issued (`service-tier-c-retail-triage.md`, `service-depot.md`). Ask NeurOne for them; do not invent a warranty decision.

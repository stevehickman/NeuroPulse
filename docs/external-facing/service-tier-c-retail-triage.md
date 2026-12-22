# Service tier C: retail triage

**Status:** DRAFT, written from the service network design on 2026-12-01 and awaiting review by the service owner, who is [the principal](../GLOSSARY.md#the-principal) (CEO). The scope, training and equipment are the design's; anything marked *interim* is routing guidance, not an approved procedure. Partners should not rely on it until that review is done.

**For:** retail service desks that take [NeurOne](../GLOSSARY.md#neurone) helmets in for warranty and send them on. Read `service-network-overview.md` first for the
rules every tier follows. **You do not repair anything.**

## What you do

| Task | Notes |
|------|-------|
| Warranty intake and triage | Take the helmet in, note the problem, and decide where it goes |
| Route to tier A or tier B | Use the routing table below |
| Consumable sales | Sell the consumables, such as intranasal [hygiene sleeves](../GLOSSARY.md#hygiene-sleeve) |

## What you do **not** do

- You do not open the helmet, swap modules, update firmware or connect it to your own equipment.
- You do not read, copy or ask for a person's data, backup, recovery code or passphrase. You do not look at a person's sessions.
- You do not promise a repair, a price or a timeframe that NeurOne has not given you.

## Before you start

- **Training:** 2 hours initially and 30 minutes online every year.
- **Equipment:** none. You use the partner app only.

## Triage (interim routing guidance, the order to follow)

1. **Take down the helmet's serial number and what the person says is wrong with the helmet**, in their own words. Ask only for what you
   need. If they say someone was hurt or felt unwell, do not write that down: follow step 5.
2. **Ask whether it was dropped or knocked.** If yes, look at the outside only and follow the intake procedure: **send only the part that is broken** to the Depot, not the whole helmet; if nothing is visibly broken, the rest of the inspection, including power-up and diagnostics, still has to be run and who runs it is not defined yet (`OI-SVC-04`), so give no clearance and ask NeurOne.
3. **Route by the problem:**

| Problem | Route to |
|---------|----------|
| Prescription clip, lens, lens fit or lens damage | Tier A |
| Module will not seat or is not identified; update will not complete; helmet will not start | Tier B |
| Storage fault | Depot (NeurOne mail-in) |
| Impact: a broken detachable part | Depot: only that part (`OI-SVC-04`) |
| Anything else, a Pro ([T2](../GLOSSARY.md#t2)) unit, or you are not sure | Depot (NeurOne mail-in) |

4. **Tell the person what happens next**, who holds the helmet, and how they will be contacted. Remind them to keep their own backup and
   recovery code, and never to give them to you.
5. **If the person says someone was hurt or felt unwell, or the complaint is safety-relevant**, pass it to NeurOne support on the **same
   business day**, for a Home ([T1](../GLOSSARY.md#t1)) or a Pro (T2) helmet alike, separately from the helmet. Write nothing about anyone's health; tell
   the person NeurOne will contact them. Do not give the helmet back to them. (Until 2026-12-09 this step named Pro units only.)

Owners can swap [zone modules](../GLOSSARY.md#zone-module), mount lenses on the sliding rail, and clean the hub fan themselves. If that is all the person needs, help them
do it (see `zone-module-placement-guide.md`) instead of taking the helmet in.

## Written procedures

The step-by-step intake is drafted in `service-procedure-intake.md`; it is not issued until the service owner issues it, so the triage above stays in force.

The intake form's fields (equipment facts only) and the hand-off to the next place are drafted in `service-procedure-intake.md` sections 3 and 5, with the rulings of 2026-12-10: the desk records no contact, the partner app looks a helmet up by serial (registered or not, and its service history), the Depot alone decides a warranty claim, no turnaround is promised, and a warranty swap replaces a loaner.
The warranty period and cover, registering a helmet at a desk, and the shipping method have **not yet been issued** to this document (`OI-SVC-01`, `OI-SVC-10`). Until they are, follow the triage above and ask NeurOne. Do not invent a warranty decision.

## Records

Record the serial number, the date, the problem with the helmet as stated, where it was sent, and, if you passed a report to NeurOne
under step 5, that you did and the date. Do **not** record anything about anyone's health, sessions, settings or data.

# The NeurOne service network: which tier does what

**Status:** DRAFT, written from the service network design on 2026-12-01 and awaiting review by the service owner, who is [the principal](../GLOSSARY.md#the-principal) (CEO). The scope, training and equipment are the design's; anything marked *interim* is routing guidance, not an approved procedure. Partners should not rely on it until that review is done.

**For:** [warranty owners](../GLOSSARY.md#warranty-owner), clinics, and the people who work in the service network. Four places can handle a [NeurOne](../GLOSSARY.md#neurone) helmet. Each has its own
document with the procedures that tier follows.

| Tier | Who | Handles | Document |
|------|-----|---------|----------|
| **A: optical centers** | opticians and optical chains | prescription clip fitting and making, lens replacement, secondary calibration | `service-tier-a-optical-centers.md` |
| **B: electronics repair** | electronics repair shops | [zone module](../GLOSSARY.md#zone-module) swap, recovery after a failed firmware update, storage recovery, impact inspection, magnetometer calibration | `service-tier-b-electronics-repair.md` |
| **C: retail triage** | retail service desks | warranty intake, routing to A or B, consumable sales | `service-tier-c-retail-triage.md` |
| **Depot: NeurOne mail-in** | NeurOne | every task, including what no partner does | `service-depot.md` |

## Where to take a problem

| Problem | Go to |
|---------|-------|
| Prescription clip, lens, or lens fit | A |
| A module will not seat, is not identified, or is damaged | B (the owner can swap a module; see `zone-module-placement-guide.md`) |
| The helmet will not start up after a firmware update, or will not update | B |
| The storage fails, or a helmet that holds data will not start | B |
| The helmet was dropped, or took an impact | B |
| The magnetometers need calibrating | Depot (a tier B shop is not issued the test coil, `OI-SVC-05`) |
| You are not sure, or you are at a retail desk | C, which routes you |
| Anything A or B could not finish, or any **Pro** ([T2](../GLOSSARY.md#t2)) problem | Depot |

## Rules that hold in every tier

1. **Nobody at any tier reads a person's health data.** The user's data is sealed under a key only the user holds; NeurOne and its
   partners never have it. Never ask a user for their recovery code, passphrase or backup. A repair does not need them.
2. **No tier changes a helmet's tier.** A Home ([T1](../GLOSSARY.md#t1)) helmet is never converted to Pro (T2), at a partner or at the Depot, and no service
   tool may write a unit's [tier identity](../GLOSSARY.md#tier-identity). Pro is built as Pro. A customer who wants Pro buys a new unit; their modules move over by the
   same module swap they already do themselves.
3. **Owners do these themselves, with no visit:** zone module swaps and configuration upgrades within the same tier, sliding-rail lens
   mounting, the hub fan, and cleaning. Do not take these away from them.
4. **Use what the helmet and the app tell you.** The helmet reports its own condition. A repair that bypasses a safety function (a
   disabled check, a debug protocol) is never acceptable.
5. **Report safety-relevant findings, and anyone being hurt, for every helmet.** For a Home (T1) or a Pro (T2) helmet alike, a partner
   passes a safety-relevant finding, and any report that a person was hurt or felt unwell while or after using the helmet (a burn, heat, a
   rash, pain, a headache, dizziness, a seizure, a change in vision or hearing, a shock or tingling, or anything like these), to NeurOne
   support on the **same business day you learn of it**, separately from the helmet, through the report form in the partner app (the phone line is the backup). NeurOne gives you a **receipt**, a reference number that shows in the app: keep it with the serial number. Do not give the helmet back to the person once a report is made. **Record nothing about anyone's health**: not on the intake form, a
   ticket, a label or an email. Note only the serial number and that a report was passed on, and let NeurOne take the details from the
   person. If you are not sure whether it counts, it counts. (The contract wording that requires this is still to be confirmed, so treat
   it as the working rule. The same business day is the working limit until counsel sets one: it was two business days until 2026-12-10. The app form and the phone number are not yet issued.)
6. **Training is per tier.** You work on a helmet only after the initial training for your tier, and keep your annual refresher current.

## The procedures are still being written

Drafts of the intake, repair and calibration procedures exist (`service-procedure-intake.md`, `service-procedure-repair.md`, `service-procedure-calibration.md`). They are not yet reviewed or issued, they name every figure, tool and limit they cannot supply, and the paragraph below still governs until the service owner issues them.

These documents state each tier's scope, the rules that bind it and the hand-offs. **The step-by-step repair and calibration procedures
for the tasks below have not yet been written down in a form a partner can follow**, and no partner has run them. Each tier document
lists its unwritten procedures. Until one exists, do not improvise it: route the helmet to the next tier, or to the Depot.

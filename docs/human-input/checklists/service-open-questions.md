# Service procedures: every open question in one list

**Status:** DRAFT, a snapshot of 2026-12-13, nothing sent

**From:** Claude Code (service-procedure sessions)

**To:** the principal, who routes each group to its decider (counsel, Hardware and Firmware, Quality)

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326)

Compiled 2026-12-13 from the human-input briefs for OI-SVC-01 to OI-SVC-09 (and OI-SVC-10, OI-SVC-11). Nothing here is a decision; where a brief gives a recommendation it is marked **Rec**. Source file in brackets.

**This is a snapshot.** It was written before any question was answered and placed in the repo on 2026-12-20. The brief named in brackets is the record: when a question is answered there (rule 8 of `docs/human-input/README.md`), the answer is recorded in the owning file and the brief, and this list is not kept in step. Check the brief before acting on a line here.

**Where the briefs are.** All eight are on `main` in `docs/human-input/`: `oi-svc-01` to `oi-svc-05` and `oi-svc-07` to `oi-svc-09`. OI-SVC-06 has no brief of its own.

Totals: **49 numbered items**. By decider: principal 33, counsel 6, Hardware or Firmware 6, Quality 4 (a question with two deciders appears under the first).

---

## A. The principal (service owner)

### Warranty and Depot terms (OI-SVC-01) [oi-svc-01-warranty-and-depot-terms.md]
1. **A2, the warranty period.** The rule is ruled (one for every configuration, at least each market's statutory minimum); the period itself is not set. Only [Home Premium](../../GLOSSARY.md#home-premium) has a written term (2 years). Also blocks OI-PRIV-110.
2. **A3, what the warranty covers.** Six recommendations are drafted, none ruled: (a) drop damage decided case by case at the Depot; (b) consumables: wear excluded, defect covered; (c) parts an owner swaps alone covered for defect; (d) repair outside the network excluded, counsel to check each market; (e) any [NeurOne](../../GLOSSARY.md#neurone) module or accessory covered, non-NeurOne excluded; (f) Pro with a contract counts as warranty for the swap. **Rec:** accept all six as drafted, counsel to word them per market.
3. **A5.** The B1 ruling answers it in effect; one point is still to confirm (the brief does not say which).
4. **Transfer process (OI-SVC-10 point 1).** Verifying with the prior owner needs a channel to someone who may not answer. Ending a registration erases the owner link, so a transfer must happen first. What if the prior owner is a clinic that no longer exists?
5. **"Ever been registered" (point 2).** A partner learning a helmet *was* registered needs a fact kept after the registration ends, against the erase decision. Partner sees registered or not, never a name.
6. **Registering at a desk (point 3).** Registration is the owner's own consent. How can a desk register without consenting for them?
7. **Serial look-up (point 4).** May any partner look up any serial? Logged? Only after the helmet is scanned in? (Security, Privacy Lead.)
8. **Owner's account of harm (point 5).** It is information about the person, which §5.1 puts in [UHDR](../../GLOSSARY.md#uhdr), never accessed by NeurOne. Where is it kept and who reads it? A conflict only [the principal](../../GLOSSARY.md#the-principal) can settle.
9. **The swap (point 6).** Registration, consent and the [SHDR](../../GLOSSARY.md#shdr) link must move to the new serial. What happens to the old unit, and is the person asked to erase it? The same-day loaner is still listed in two reference files.
10. **"Equivalent" (point 7).** What a T1-for-T1 or T2-for-T2 swap means for a configuration with added modules.

### Recovery tool (OI-SVC-02) [branch claude/oi-svc-02-recovery-findings]
11. **Q1, the tool.** Build one (name, platforms, distribution) or specify a generic [DFU](../../GLOSSARY.md#dfu) host tool. No such tool exists; `neurone-dfu` appears in one header comment only. With a generic tool the host side gives no protection, only the signature does.
12. **Q2, the authentication step** the header describes but the code never had. Build it or delete the sentence. Adding authentication only raises protection (§23); confirm that removing the sentence lowers nothing.
13. **Q3, entry for a helmet that still boots.** Reset-button hold, app command, or neither. Nothing in the tree sets the forced-recovery flag, so a technician cannot put a bootable helmet into recovery at all today.
14. **Q4, indication and time.** Nothing drives an indicator in recovery; no duration is stated or measured. Define the indication (needs a hardware owner) and measure on silicon.
15. **Q5, the 5-minute window and the halt.** The figure has no derivation. Should a halted helmet retry? Needs a register row (§18, §19).

### Storage chip (OI-SVC-03) [branch claude/oi-svc-03-emmc-service]
16. **Q1, who provisions a replacement chip.** A: the Depot only. B: tier B swaps, Depot provisions (two trips, helmet cannot boot between). C: tier B swaps and provisions with a signed service authorisation (largest build and key-custody cost). **Rec: A.** A blank chip refuses every image by design, so a shop cannot finish the job today whatever else is decided.
17. **Q2, is a chip swap a transfer?** A: it is a reset, new [warranty token](../../GLOSSARY.md#warranty-token), owner re-registers, history splits. B: the token survives in the protected factory region. **Rec: B**, but the token links SHDR to the owner, so the principal confirms.
18. **Q3, the old chip.** A: destroy at the shop with a record. B: return to the person. C: the Depot takes it. **Rec: A where a shop swaps, C where the Depot does.**

### Impact inspection (OI-SVC-04) [branch claude/oi-svc-04-impact-checklist]
19. **Q1, does tier B inspect at all?** A: inspect and route as drafted (Quality must accept in writing that stack, shell bond and interlock damage are not addressed, an [ISO 14971](../../GLOSSARY.md#iso-14971) matter). B: every reported drop goes to the Depot. C: B now, A once a test or visual sign exists. **Rec: C.** (Quality with the principal.)
20. **Q3, what may a shop open?** A: only what is tool-free by design. B: A plus a named list. **Rec: A.** (Mechanical Engineering says whether a shop may reseat a gasket at all.)
21. **Q6, Pro impact.** What is a safety-relevant impact finding, and does any Pro unit with a reported impact go straight to the Depot unseen? **Rec: A, straight to the Depot.**
22. **Does tier B open the bowls?** Raised by the OI-SVC-07 session; same decision as Q3.

### Magnetometer (OI-SVC-05) [branch claude/oi-svc-05-fluxgate-calibration]
23. **Q1, who holds the task.** A: the Depot only. B: remove it from tier B. C: keep it open. The brief's findings run against equipping a tier B shop (no coil, no reference, a $150-200 kit line, at most one visit per user in five years).
24. **Q2, can the helmet detect drift itself, yes or no?** The record contradicts itself: `durability-maintenance.md` says it can by geomagnetic comparison; `commercial-model.md` §2.3 says it cannot. The comparison also lacks a shielding factor, a field model, axis separation and a threshold. Until decided, C2's "the app flags the need" is unsupported.
25. **Q3, may four follow-up items be raised?** (1) scale-factor record, write command and write authority; (2) shell field-to-sensor transfer and the test field's remanence effect on the [mu-metal](../../GLOSSARY.md#mu-metal); (3) per-axis accuracy target from the loop's error budget; (4) reword C2 and §7.3 to match Q2.

### Review gaps that no open item tracks (OI-SVC-09) [oi-svc-09-issue-checklist.md]
26. **G1** How a desk tells Home from Pro while the [tier identity](../../GLOSSARY.md#tier-identity) is not in force.
27. **G2** Which app a technician uses to read module identification without touching UHDR.
28. **G3** How a technician sees the placement check without starting a protocol (a read-only report, or drop the requirement).
29. **G4** Whether the helmet accepts a module it has not inventoried, and where spares come from.
30. **G6** Keep R4 step 3 (power on a dropped helmet) or route every drop to the Depot. Linked to item 19 and Quality's Q4 in the brief. **Rec in the OI-SVC-04 brief: remove it.**
31. **G8** Remove the calibration task from tier A (recommended by the review; OI-SVC-06 allows it).
32. **G9** Confirm every Pro ([T2](../../GLOSSARY.md#t2)) unit goes to the Depot, so partners do not take on a manufacturer's obligations.
33. **G12** A harm report routes the helmet to the Depot: confirm it is held out of use, and the SHDR consent position for a held helmet.

---

## B. Counsel

34. **OI-SVC-08 Q2.** Does a partner's knowledge count as NeurOne's, and does any reporting clock run from the partner's knowledge? For 21 [CFR](../../GLOSSARY.md#cfr) 803, [EU MDR](../../GLOSSARY.md#eu-mdr) Art. 87-92, [GPSR](../../GLOSSARY.md#gpsr) Art. 20, UK, Canada, [CPSA](../../GLOSSARY.md#cpsa) 15(b). Is the Depot different?
35. **OI-SVC-08 Q3.** What time limits apply for NeurOne to be told, for [T1](../../GLOSSARY.md#t1), in the US, EU/EEA, UK and Canada, with sources? Same question as OI-PMS-06.
36. **OI-SVC-08 Q4.** Is the serial plus "a report was made" enough, or must the partner pass the person's contact? Does passing a contact need its own basis ([GDPR](../../GLOSSARY.md#gdpr), Washington [My Health My Data](../../GLOSSARY.md#mhmd) Act)? Options A serial only (**Rec**), B serial and offered contact, C the person is contacted another way. (Principal and Privacy Lead too.)
37. **OI-SVC-08 Q7.** How long does a partner keep its report record, and what happens to a partner that fails to report (notice, cure period, suspension, termination)? Does failure create liability for NeurOne? (Principal too.)
38. **OI-SVC-01 A3 / A2.** Each market's statutory minimum warranty and which exclusions each market allows.
39. **OI-SVC-10.** The data-rule conflicts in points 2, 3 and 8 above need a privacy and counsel read.

---

## C. Hardware and Firmware

40. **OI-SVC-03 Q4.** Is the [eMMC](../../GLOSSARY.md#emmc) soldered or socketed, and what is opened to reach it? Decides whether tier B can ever do the swap.
41. **OI-SVC-11.** The locked `durability-maintenance.md` §7.1 table still lists the per-module eject lever, the Hirose FH34S 1,000-cycle connector and the lever [ZIF](../../GLOSSARY.md#zif) as current. The hex-tile design retired all three. Mark them retired in place (§18, not deleted); decide whether the gasket's 2.5 x 2.0 mm section is kept. (Hardware and Mechanical Engineering.)
42. **G5, rollback floor on a chip swap.** A new chip starts with no floor, which could reopen a downgrade. A swap must not reset it; the Depot may need to. To add to OI-SVC-03 and OI-SW02-01.
43. **G10.** `service-network.md` §8.1 still says tier B does "eMMC data recovery", against §5.1. Needs a [revision fragment](../../GLOSSARY.md#revision-fragment).
44. **OI-SVC-07, part numbers** wait on tile tooling. Not a question yet.
45. **OI-SVC-02 indication.** Needs the [safety MCU](../../GLOSSARY.md#safety-mcu) or a bootloader [LED](../../GLOSSARY.md#led) driver and a hardware owner (see item 14).

---

## D. Quality

46. **OI-SVC-04 Q2.** Is routing every crack, chip, tear, gap or loose part to the Depot the rule, with no cosmetic class? **Rec: yes** until a limit has a derivation.
47. **OI-SVC-04 Q4.** Does R4 step 3 stay? Powering on a knocked helmet is in no source and no risk file names the hazard it controls. **Rec: remove.**
48. **OI-SVC-04 Q5.** Is any measurement taken at tier B? **Rec: none.**
49. **OI-SVC-08 Q6 follow-up.** Each tier's helmet handling and any time limit, and the partner test and its pass mark, are still to be written.

---

## E. Waiting on a build, not a decision

- Contract clause, phone line number and hours, partner-app form and receipt screens (OI-SVC-08, OI-SVC-01).
- OI-SW02-01 (the recovery path refuses every image until built).
- No hardware is committed, so no procedure can be run at a partner.
- No procedure is issued. OI-SVC-09 stays open until the service owner issues each one.

## Suggested order

1. Items 16, 19, 23 and 24: they decide whether tier B keeps storage, impact and magnetometer work at all, and most other questions fall away if it does not.
2. Items 2 and 1: the warranty period and coverage, which also unblock OI-PRIV-110.
3. Item 8: the one conflict with §5.1.

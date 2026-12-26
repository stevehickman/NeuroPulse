# The full amount: purchases, people and other costs

**Status:** Working draft, 2026-12-26. Nothing has been ordered, hired or sent. Not a controlled document.

**Scope:** What it takes to get one complete, tested T1 (Home) prototype helmet, on the recommended path of [BUDGET.md](BUDGET.md). That file leaves out people and outside costs. This one adds them.

**This is prototype money only.** It says nothing about product cost or retail price. Those are in `NP-COST-001`, and nothing here changes them.

**Files:** [outside-costs.csv](outside-costs.csv) holds every line, with hours and hourly rates apart. Change one, then run `bun hardware/purchasing/outside-costs.ts` to rebuild the tables. `--check` fails if a table is out of date. The timing is in [cash-plan.md](cash-plan.md).

## 1. Summary

<!-- auto:headline -->
**Full amount to plan: about $560,000.** If the main guesses miss separately, expect about $300,000 to $1,120,000.
<!-- /auto -->

<!-- auto:parts -->
| Part | Low | Likely | High | Share of likely |
| --- | --- | --- | --- | --- |
| Purchases, from BUDGET.md | $42,900 | $102,300 | $264,100 | 18 % |
| People, paid by the hour | $88,900 | $337,900 | $1,246,700 | 61 % |
| Other: insurance, ethics review, standards, legal, workspace, tax | $10,100 | $40,800 | $154,500 | 7 % |
| Contingency on people and other | $9,900 | $75,700 | $420,400 | 14 % |
| **Total** | $151,900 | $556,700 | $2,085,600 | 100 % |
<!-- /auto -->

- **People cost about three times as much as the parts.** You have no lab gear and work alone, so most skilled hours must be paid for.
- **Do not plan on either end column.** All low means every guess is low at once, and all high means every guess is high at once. Both are very unlikely.
- **The narrower range** lets hours miss together, because work that runs over usually runs over everywhere. Rates, other lines and purchases miss separately. It is wide because no engineer has looked at the work yet.
- **It is more likely to grow than shrink.** One [study of 35 device proposals](https://www.mddionline.com/contract-manufacturing/hours-budgets-paperwork-what-35-device-proposals-and-70-founder-calls-show) found about half the budgets too small for their scope, some by 3 to 10 times.
- **You do not commit to all of it now.** The first three stages come to about $33,500, and answer the questions most likely to stop or change the design.

**Likely amount by stage**

<!-- auto:stages -->
| Stage | Purchases | People | Other | Contingency | **Likely total** | All low to all high | Likely, all stages so far |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1. Weight test | $200 | $1,200 | $10,300 | $2,300 | **$13,900** | $2,800 to $55,000 | $13,900 |
| 2. LED lab result | $3,400 | $2,900 | $0 | $600 | **$6,900** | $2,200 to $18,000 | $20,900 |
| 3. Three-socket test piece | $5,700 | $4,200 | $1,500 | $1,100 | **$12,600** | $4,200 to $49,500 | $33,500 |
| 4. Electronics start | $3,900 | $21,400 | $2,000 | $4,700 | **$32,000** | $9,500 to $133,200 | $65,500 |
| 5A. Board design and review | $0 | $74,600 | $0 | $14,900 | **$89,500** | $25,500 to $314,600 | $155,000 |
| 5B. Boards made and tested | $23,400 | $62,800 | $3,400 | $13,300 | **$102,900** | $27,300 to $371,500 | $257,900 |
| 6. First full helmet built | $53,600 | $109,700 | $8,000 | $23,500 | **$194,800** | $52,000 to $714,600 | $452,700 |
| 7. Helmet tested | $12,100 | $61,000 | $15,600 | $15,300 | **$104,000** | $28,500 to $429,000 | $556,700 |
| **Total** | $102,300 | $337,900 | $40,800 | $75,700 | **$556,700** | $151,900 to $2,085,600 | $556,700 |
<!-- /auto -->

Stage 5 is split. In 5A the boards are drawn and reviewed, and nothing is bought. In 5B they are made and tested.

**Purchase figures** are copied from section 1 of [BUDGET.md](BUDGET.md) as read on 2026-12-26 at 20:40 UTC. That file is being edited and may shift. The script warns when it does.

## 2. Who can do what

| Work | Sessions here can draft | Needs a qualified person | You could do |
|---|---|---|---|
| Schematics | All of them, with parts lists and simulations | Check every sheet and accept it | Settle open choices |
| Board layout | Simple boards; a partly routed head board | Finish the head board, controllers and tile | No |
| EEG and noise | Circuit drafts and calculations | Shield, grounding, reading the noise results | Run set-ups with guidance |
| Firmware | Most of the code and its tests | Bring-up on real boards, timing, faults that only hardware shows | Load builds, run scripted tests, send back logs |
| Safety code and circuits | Drafts and fault tables | **An independent person must judge it.** Neither a session nor the designer can | Commission it, answer questions |
| Mechanical | Models, drawings, tolerance sums | Check that a shop can make it; correct after the test piece | Assemble, measure with a caliper, judge fit |
| Light | Calculations and test plans | Check the light board; read lab results | Ship samples |
| Building and bench tests | Step-by-step instructions | Fine soldering, 24 V faults, stimulation outputs | Mechanical assembly, simple tests, records |
| Wear studies | Draft plan and consent form | Ethics board, adviser, overseeing doctor | Find volunteers, run sessions as approved |
| Buying and planning | Lists, quote requests, comparisons | - | All of it |

**The hours below already assume that sessions here draft first.** Without that, I would expect roughly twice the design hours. That is judgement: nobody has yet reviewed a drafted board from here.

## 3. Hours

<!-- auto:hours -->
| Who | 1 | 2 | 3 | 4 | 5A | 5B | 6 | 7 | Likely hours | Low to high |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Electrical engineer | 0 | 4 | 0 | 40 | 140 | 110 | 130 | 40 | 464 | 184 to 1,110 |
| Board layout engineer | 0 | 0 | 0 | 0 | 260 | 0 | 180 | 0 | 440 | 190 to 920 |
| Analogue, EEG and radio-noise specialist | 0 | 0 | 0 | 24 | 40 | 24 | 30 | 50 | 168 | 68 to 410 |
| Embedded firmware engineer | 0 | 0 | 0 | 40 | 0 | 240 | 200 | 80 | 560 | 206 to 1,360 |
| Mechanical engineer, CAD | 4 | 0 | 40 | 0 | 40 | 0 | 200 | 20 | 304 | 122 to 738 |
| Optical engineer | 0 | 16 | 0 | 0 | 16 | 10 | 24 | 14 | 80 | 34 to 186 |
| Independent safety reviewer | 0 | 0 | 0 | 32 | 56 | 24 | 40 | 60 | 212 | 90 to 540 |
| Bench technician | 0 | 0 | 8 | 0 | 0 | 120 | 160 | 180 | 468 | 190 to 1,070 |
| Study and regulatory adviser | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 50 | 54 | 22 to 130 |
| **Paid hours** | 8 | 20 | 48 | 136 | 552 | 528 | 964 | 494 | **2,750** | 1,106 to 6,464 |
| Your own hours, not priced | 30 | 30 | 110 | 70 | 70 | 130 | 220 | 160 | 820 | 350 to 1,600 |
<!-- /auto -->

- **All hours are judgement.** No engineer has quoted.
- **One check:** in the study above, eight proposals to go from a concept to a handful of working prototypes took 1,000 to 2,500 hours. This helmet has more kinds of hardware than most, so sitting a little above that is reasonable. The study's 4,000 to 6,000 hours covers idea to production.
- **A warning from the same study:** prototype materials came to about a tenth of the engineering cost. Here they are nearer a third, partly because lab gear is included. That points to the hours being too low rather than too high.
- **Your own hours carry no price.** If they replace paid work elsewhere, count that yourself.

**Every hours line**

<!-- auto:tasks -->
| Line | Stage | Work | Who | Hours: low / likely / high | Basis |
| --- | --- | --- | --- | --- | --- |
| H101 | 1 | Look over the weight-test plan and shell | Mechanical engineer, CAD | 2 / 4 / 8 | Judgement |
| H102 | 1 | Consent form and whether ethics review is needed | Study and regulatory adviser | 2 / 4 / 10 | Judgement |
| H201 | 2 | Check the coupon board and agree the test with the lab | Optical engineer | 8 / 16 / 32 | Judgement |
| H202 | 2 | Check the coupon board's copper and heat path | Electrical engineer | 2 / 4 / 10 | Judgement |
| H301 | 3 | Check drawings before ordering, then correct sizes after the test | Mechanical engineer, CAD | 16 / 40 / 100 | Judgement. 22 part files exist |
| H302 | 3 | Help with force and heat tests | Bench technician | 0 / 8 / 30 | Judgement |
| H401 | 4 | Converter noise test and reading its result | Analogue, EEG and radio-noise specialist | 10 / 24 / 60 | Judgement |
| H402 | 4 | Trial boards and power circuits | Electrical engineer | 16 / 40 / 90 | Judgement |
| H403 | 4 | First code running on the new main processor's kit | Embedded firmware engineer | 16 / 40 / 100 | Judgement. The firmware is not yet ported (OI-FWHUB-55) |
| H404 | 4 | Rule on the safety circuits before they are drawn as final | Independent safety reviewer | 16 / 32 / 80 | Judgement. Review H left six serious faults (N1 to N6) and lists questions for Safety |
| H501 | 5A | Review, correct and accept eight board schematics | Electrical engineer | 60 / 140 / 320 | Judgement. Drafted here first |
| H502 | 5A | Board layouts, first spin: tile, controller, head, off-head, node, EEG, accessories, tester | Board layout engineer | 120 / 260 / 520 | Comparable. One firm's fairly simple example took 64 hours; the head board is much harder |
| H503 | 5A | EEG amplifier, shield and grounding design | Analogue, EEG and radio-noise specialist | 20 / 40 / 90 | Judgement |
| H504 | 5A | Light board and window design check | Optical engineer | 8 / 16 / 40 | Judgement |
| H505 | 5A | Housings and board outlines against each other | Mechanical engineer, CAD | 16 / 40 / 90 | Judgement |
| H506 | 5A | Independent review of the drawn safety circuits, fault by fault | Independent safety reviewer | 24 / 56 / 140 | Judgement. Before any board is ordered |
| H507 | 5B | Bring up and debug the boards | Electrical engineer | 40 / 110 / 260 | Judgement |
| H508 | 5B | Bench noise and EEG chain | Analogue, EEG and radio-noise specialist | 8 / 24 / 60 | Judgement |
| H509 | 5B | Firmware running on the real boards | Embedded firmware engineer | 90 / 240 / 560 | Judgement. Two processors on the head and the tile and controller processors |
| H510 | 5B | Light measurements on six tiles | Optical engineer | 4 / 10 / 24 | Judgement |
| H511 | 5B | Witness the safety cut-off tests | Independent safety reviewer | 10 / 24 / 60 | Judgement |
| H512 | 5B | Hand rework, wiring, test set-ups and bench rows | Bench technician | 50 / 120 / 260 | Judgement. About 60 of the 138 T1 bench rows, 2 hours each |
| H601 | 6 | Second-spin corrections, wiring and fault finding | Electrical engineer | 50 / 130 / 320 | Judgement |
| H602 | 6 | Six more controller outlines, final head board, corrections | Board layout engineer | 70 / 180 / 400 | Judgement |
| H603 | 6 | EEG noise inside the real shield | Analogue, EEG and radio-noise specialist | 10 / 30 / 80 | Judgement |
| H604 | 6 | All modes working together, off-head link, tester | Embedded firmware engineer | 70 / 200 / 500 | Judgement |
| H605 | 6 | Shell, frame, net, goggles, cups, probe, clip: drawings that a shop can make | Mechanical engineer, CAD | 80 / 200 / 480 | Judgement. Goggles and fit parts have no design today |
| H606 | 6 | Goggle and nasal light design check | Optical engineer | 8 / 24 / 60 | Judgement |
| H607 | 6 | Review of changes since stage 5 | Independent safety reviewer | 16 / 40 / 100 | Judgement |
| H608 | 6 | Build, wire and assemble one helmet | Bench technician | 60 / 160 / 360 | Judgement |
| H701 | 7 | Lab days and electrical faults | Electrical engineer | 16 / 40 / 110 | Judgement |
| H702 | 7 | Noise and shielding tests | Analogue, EEG and radio-noise specialist | 20 / 50 / 120 | Judgement |
| H703 | 7 | Fixes found in test | Embedded firmware engineer | 30 / 80 / 200 | Judgement |
| H704 | 7 | Fixes to parts | Mechanical engineer, CAD | 8 / 20 / 60 | Judgement |
| H705 | 7 | Eye-safety test support | Optical engineer | 6 / 14 / 30 | Judgement |
| H706 | 7 | Safety file, final tests and agreement before anyone wears it lit | Independent safety reviewer | 24 / 60 / 160 | Judgement |
| H707 | 7 | Remaining bench rows | Bench technician | 80 / 180 / 420 | Judgement. About 80 of the 138 T1 bench rows, 2 to 2.5 hours each. 37 rows of the whole matrix put faults in on purpose |
| H708 | 7 | Study plan, ethics application, consent and records | Study and regulatory adviser | 20 / 50 / 120 | Judgement |
<!-- /auto -->

## 4. Hourly rates

<!-- auto:rates -->
| Who | Low | Likely | High | Likely cost | Basis |
| --- | --- | --- | --- | --- | --- |
| Electrical engineer | $85 | $130 | $200 | $60,300 | Judgement. Freelancers were seen at $60 to $125 (BUDGET.md section 9), a specialist firm at $150 to $199. Likely is judged |
| Board layout engineer | $90 | $120 | $150 | $52,800 | Search extract. A US layout firm gives $90 to $150 for domestic layout. Likely is its middle |
| Analogue, EEG and radio-noise specialist | $100 | $160 | $250 | $26,900 | Judgement. No rate found for this speciality |
| Embedded firmware engineer | $75 | $130 | $200 | $72,800 | Judgement. Agency posts pay $44 to $74 an hour. A contractor bills more; how much more is judged |
| Mechanical engineer, CAD | $65 | $95 | $150 | $28,900 | Search extract. A 2026 guide gives $65 to $120, another up to $125. High is judged |
| Optical engineer | $75 | $150 | $200 | $12,000 | Search extract. Listings at $75, $90, $150 to $199 and $200 |
| Independent safety reviewer | $150 | $225 | $400 | $47,700 | Search extract. A 2026 guide gives $150 to $400 for medical device consultants, a 2020 survey $75 to $300, one IEC 60601 expert $160 |
| Bench technician | $35 | $55 | $90 | $25,700 | Judgement. No rate looked up |
| Study and regulatory adviser | $150 | $200 | $400 | $10,800 | Search extract. Same guide as the safety reviewer |
<!-- /auto -->

All rates were seen in search results only; no page was opened. Sources: [layout](https://www.optimumdesign.com/blogs-and-articles/pcb-layout-price) · [mechanical](https://www.cadcrowd.com/blog/?p=50394) and [another guide](https://fiverr.com/resources/guides/costs/mechanical-engineering-specialist) · [firmware agency post](https://www.roberthalf.com/us/en/job/germantown-wi/firmware-engineer/04600-0013468265-usen) · [optics firm](https://clutch.co/profile/optics-hire) and [listing](https://www.elance.com/freelancers/~017d4beb24cdc5f8f9) · [device consultants, 2026](https://meddeviceguide.com/blog/top-medical-device-consulting-firms-guide), [2020](https://www.qualio.com/blog/medical-device-consultant-rates) and [one expert](https://www.kolabtree.com/find-an-expert/ali-h.55116).

## 5. Other costs

<!-- auto:other -->
| Line | Stage | Item | Low | Likely | High | Basis |
| --- | --- | --- | --- | --- | --- | --- |
| C101 | 1 | Company set-up, confidentiality and contractor agreements | $300 | $2,500 | $8,000 | Judgement. Contractor papers must pass ownership of the work to you |
| C102 | 1 | Liability insurance, first year | $1,690 | $4,000 | $10,000 | Judgement. Low is The Hartford's figure for a general policy. One guide starts device makers at about $2300. Neither covers a study |
| C103 | 1 | Ethics review of the weight test | $0 | $0 | $3,100 | Search extract. Only if the adviser says it is needed |
| C104 | 1 | Thanks to weight-test volunteers | $0 | $250 | $750 | Judgement |
| C105 | 1 | Provisional patent, if you want one before showing details | $0 | $3,500 | $15,000 | Search extract. Guides give $2000 to $5000, one up to $15000. Zero if already done or not wanted |
| C301 | 3 | Workspace: bench, storage, extraction, locked cupboard, fire safety | $300 | $1,500 | $12,000 | Judgement. Low and likely are a room at home. High is a small rented unit |
| C401 | 4 | Standards documents | $250 | $1,200 | $5,000 | Search extract. See section 5 |
| C402 | 4 | Paid design software | $0 | $300 | $6,000 | Judgement. The plan uses free tools. High is one year of paid board or mechanical software |
| C501 | 5B | Sending boards between people; travel | $100 | $500 | $2,000 | Judgement |
| C601 | 6 | Sending boards between people; travel | $100 | $600 | $2,500 | Judgement |
| C602 | 6 | Liability insurance, second year | $1,690 | $4,000 | $10,000 | Judgement. As the first year |
| C603 | 6 | Accountant and tax advice | $0 | $1,000 | $4,000 | Judgement. Includes the sales tax questions |
| C701 | 7 | Ethics board: first review, changes, close-out | $3,100 | $4,500 | $8,000 | Search extract. One commercial board listed $3100 for a single-site first review, 2025. The rest is judged |
| C702 | 7 | Insurance for a small wear study | $2,000 | $6,000 | $20,000 | Judgement. No premium found anywhere. Often paid in full at the start |
| C703 | 7 | Payments to 10 volunteers for two visits | $500 | $1,000 | $3,000 | Judgement |
| C704 | 7 | Doctor who oversees the study | $0 | $2,500 | $8,000 | Judgement |
| C705 | 7 | Travel to labs; sending units | $100 | $600 | $2,500 | Judgement |
| T1 | All | Washington sales tax on custom firmware | $0 | $6,840 | $25,570 | Search extract. Custom software became taxable on 2025-10-01. Whether device firmware counts, ask an accountant |
| T2 | All | The same on hired bench staff | $0 | $0 | $9,050 | Search extract. Temporary staffing is also taxable since then, if an agency supplies the person |
| **Total** |  |  | $10,120 | $40,790 | $154,470 |  |
<!-- /auto -->

**Basis and links** (search extracts). A star marks a figure whose search summary did not name its page; the link is the most likely one.

| Line | What was seen |
|---|---|
| Ethics board | One commercial board's [2025 schedule](https://research.rutgers.edu/system/files/2025-04/advarra-standard-irb-fee-schedule.pdf): $3,100 for a single-site first review with investigator |
| Need for ethics review | Even a low-risk device study needs an ethics board's approval and written consent ([summary](https://ssri.psu.edu/clinicalresearchguidebook/abbreviated-ide)). Whether a weight test counts is for the adviser |
| Liability insurance | [$1,687 a year](https://www.thehartford.com/business-insurance/clinical-trial-insurance) for a general policy; [from $2,298](https://meddeviceguide.com/blog/medical-device-product-liability-insurance-guide)* for small device makers. Studies need [separate cover](https://www.mddionline.com/business/avoiding-gaps-in-clinical-trials-liability-insurance) |
| Study insurance | No premium found. One guide says it is usually [paid in full at the start](https://johner-institute.com/index.php?id=255) |
| Provisional patent | [Lawyer's fee $2,000 to $5,000](https://ipboutiquelaw.com/cost-provisional-patent-application-2026-guide-dc-usa/)*, up to [$15,000](https://upcounsel.com/provisional-patent-cost)* |
| Sales tax on services | Custom software and temporary staffing are taxed in Washington since 2025-10-01 ([state page](https://dor.wa.gov/NewRetailServices)). No source seen says engineering services are. **Ask an accountant** |
| Workspace | Judgement. A county makerspace at $45 a month is in BUDGET.md section 5 |

**Standards.** Check with the safety reviewer which editions apply before buying. European editions from the Estonian standards body cost far less.

| Standard | About | Price seen |
|---|---|---|
| IEC 60601-1 with both amendments | Electrical safety of medical equipment | [1,960 Swiss francs](https://webstore.iec.ch/en/publication/67497), or [65.88 euros](https://evs.ee/en/evs-en-60601-1-2006-a1-a12-a2-2021-consolidated) as the European edition |
| IEC 62471 | Eye and skin safety of lamps and LEDs | [27.28 euros](https://www.evs.ee/en/evs-en-62471-2008) as the European edition |
| ISO 14971 | Risk management | [$285](https://www.intertekinform.com/en-us/standards/ansi-aami-iso-14971-2019-293_saig_aami_aami_2792028/) or [196 Swiss francs](https://www.iso.org/standard/72704.html) |
| IEC 60601-1-2, 60601-2-10, 60601-2-57, IEC 62304, IEC 62366-1 | Radio noise, nerve stimulators, light therapy, software, usability | No price looked up |

**Not counted**

- Your Claude subscription. I do not know what you pay.
- Your living costs, loan interest and income tax.
- A change of design, such as a fan or two bowls. Contingency is for forgotten items, not for that.
- The support arm, Pro parts and 1064 nm tiles, which are left out by decision or not in the standard fit.

## 6. What moves the total most

<!-- auto:levers -->
| If this happens | Change to the likely total | New total |
| --- | --- | --- |
| Paid hours at the high figure, rates unchanged | +$568,000 | $1,125,000 |
| Paid hours at the low figure, rates unchanged | −$247,000 | $309,000 |
| Every rate at its high figure | +$226,000 | $783,000 |
| Every rate at its low figure | −$145,000 | $412,000 |
| Purchases at the high figure | +$162,000 | $719,000 |
| You do all 468 bench technician hours | −$31,000 | $526,000 |
| Firmware hours halve because sessions here write and debug more of it | −$48,000 | $509,000 |
<!-- /auto -->

**The three assumptions that matter most**

1. **How many paid hours it takes.** It moves the total about as much as everything else together.
2. **That drafts made here save about half the design hours.** If engineers must start again, expect the high side. Test this on one small board first, before paying for eight.
3. **The hourly rates,** above all whether you hire single freelancers or a firm. Many firms charge at or above my high figures.

**Ways to lower it**

- Hire people one stage at a time. Never sign for the whole project.
- Ask the electrical engineer to do bring-up in their own lab. That may also save some of the $10,250 of lab gear in BUDGET.md.
- Do the simple bench rows yourself.
- The cheapest path in BUDGET.md also cuts people's time, mostly in stage 6. It does not give a working helmet.
- **Do not cut the independent safety review.** It is about a tenth of the total.

## 7. After the prototype

**None of this is in the total above.** One line each, with a size only where a source gives one. The star means the same as in section 5.

| Later cost | Size, where a source exists |
|---|---|
| Engineering from prototype to production | The study above: adds from a third to as many hours again |
| Electrical safety testing to IEC 60601-1 | $14,076 to $28,152, from [one lab's blog](https://www.jjrlab.com/news/Electrical-Safety-Test-IEC-60601.html) |
| Radio-noise testing to IEC 60601-1-2 | $9,384 to $18,768, same source |
| Radio approval (FCC) | From about [$1,900](https://markready.pages.dev/guides/fcc-certification-cost)* with an approved radio module; $10,000 to $20,000 for a custom radio |
| Full eye-safety report to IEC 62471 | No price found; by quote |
| Skin-contact material tests | No figure looked up |
| Moulds | See BUDGET.md section 9. Several are needed |
| Quality system and technical file | No figure |
| Approvals in the EU, UK and Canada | No figure; the route is open (`OI-REGSTRAT-02`) |
| FDA registration | [$8,465 a year](https://www.federalregister.gov/documents/2026/07/30/2026-15335/medical-device-user-fee-rates-for-fiscal-year-2027) for 2027. Whether T1 needs it is a regulatory question |
| FDA 510(k) fee, for Pro only | [$28,653, or $7,163](https://www.lexisnexis.com/community/life-sciences/b/blog/posts/mdufa-fy2027-medical-device-fees) for a small business, 2027 |
| Clinical studies, for Pro | [$300,000 to $1.5 million](https://meddeviceguide.com/blog/medical-device-clinical-trial-cost-budget-breakdown-2026-guide) for an early feasibility study |
| Full patents | [$10,000 to $20,000 or more](https://www.upcounsel.com/patent-lawyer-cost)* each |
| First production run, stock, packaging, sales insurance | Not covered here |

## 8. How firm this is

- **Purchases:** as BUDGET.md section 10 says. No quote yet.
- **People:** soft. Four of nine rates have a direct source, one more rests on the same consultant guide, and no hours do. **Two engineers' estimates would improve this more than every parts quote together.**
- **Other costs:** mostly judgement. The ethics fee, standards and patent figures have sources.
- **Web pages could not be opened in this session,** so every figure from the web is a search extract. Check each before relying on it.

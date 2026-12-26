# Cash plan: when the money is needed

**Status:** Working draft, 2026-12-26. Nothing has been ordered or hired. Not a controlled document.

**Basis:** Amounts are the likely figures from [outside-costs.md](outside-costs.md), which adds people and other costs to [BUDGET.md](BUDGET.md). **All elapsed times are judgement** unless a source is named. Nobody has quoted a delivery date.

## 1. Summary

- **About 18 months from start to a tested helmet, from 12 to 30.** That assumes one or two paid people at a time, about 35 paid hours a week on average.
- **The first four stages overlap** and take about four months. They decide whether to go on.
- **The big step is stage 5A.** Before it you have released about $65,500. It adds about $89,500 of design work before any board is ordered.
- **Release money one stage at a time.** The plan covers the full amount, but no stage needs the next one's money.

## 2. Release and loss, stage by stage

<!-- auto:release -->
| Stage | Release, likely | Of which purchases | Lost if you stop at the end of it, likely | All low to all high for the stage |
| --- | --- | --- | --- | --- |
| 1. Weight test | $13,900 | $200 | $13,900 | $2,800 to $55,000 |
| 2. LED lab result | $6,900 | $3,400 | $20,900 | $2,200 to $18,000 |
| 3. Three-socket test piece | $12,600 | $5,700 | $33,500 | $4,200 to $49,500 |
| 4. Electronics start | $32,000 | $3,900 | $65,500 | $9,500 to $133,200 |
| 5A. Board design and review | $89,500 | $0 | $155,000 | $25,500 to $314,600 |
| 5B. Boards made and tested | $102,900 | $23,400 | $257,900 | $27,300 to $371,500 |
| 6. First full helmet built | $194,800 | $53,600 | $452,700 | $52,000 to $714,600 |
| 7. Helmet tested | $104,000 | $12,100 | $556,700 | $28,500 to $429,000 |
<!-- /auto -->

- **"Lost"** is everything spent up to that point. Drawings, code, test results and lab gear keep some use, but resale would return little.
- **If you stop part way through a stage,** you also owe work already ordered. Special-order boards and made parts usually cannot be cancelled.
- **About $10,300 of stage 1 is not the test itself** but company papers, insurance and an optional patent. If only you wear the shell and you hire nobody yet, stage 1 is about $210, and the rest can wait until someone else is involved. Ask an adviser before relying on that.

## 3. What must be true, and what stops it

| Stage | Release it when | Stop or change course if | Weeks: low / likely / high | Starts about week |
|---|---|---|---|---|
| 1. Weight test | You have agreed consent and a stopping rule | Most people cannot wear 2 kg | 3 / 5 / 8 | 0 |
| 2. LED lab result | Luminus can supply the LED, a lab has quoted, and the coupon board is drawn | Under 47 % light per watt: the fan fallback reopens | 7 / 11 / 20 | 0 |
| 3. Three-socket test piece | Tile, frame and test-piece sizes have stopped changing | The catch, splash or heat test fails: back to two bowls | 8 / 13 / 22 | 4 |
| 4. Electronics start | An electrical engineer and a safety reviewer are found | Converter noise cannot be filtered, or Safety refuses the circuits | 5 / 9 / 14 | 5 |
| 5A. Board design and review | Stages 1 to 3 have passed, and the main open choices are settled | The safety review finds a fault that needs a new layout of the electronics | 9 / 14 / 22 | 17 |
| 5B. Boards made and tested | Schematics and layouts are accepted, Safety has agreed, and real quotes are in | A safety cut-off fails, or six lit tiles run too hot | 11 / 16 / 24 | 31 |
| 6. First full helmet | 5B has passed, and stage 6 is priced again from real parts lists | Parts do not go together in the printed shell | 14 / 21 / 36 | 45 |
| 7. Helmet tested | The helmet runs, insurance is in place, the ethics board has approved | Safety does not agree that it may be worn | 8 / 13 / 26 | 65 |

Stage 7 ends at about week 78, or 18 months.

**What overlaps**

- **Stages 1 to 4 run side by side.** None needs another's result to start, but all should finish before 5A spends much.
- **Work ahead of a decision is at risk.** Starting the controller schematic early could save about a month. If the two-bowl fallback is needed, it is lost.
- **Stage 6 mechanical drawings can start late in 5B,** about two weeks early in the table.
- **Apply to the ethics board during stage 6.** Allow one to two months.

**Basis for the times**

| Time | Basis |
|---|---|
| Boards, 3 to 6 weeks each round, made and fitted | Judgement. One US maker lists same day to 5 days for rigid-flex, another 5 to 10 days; checks, parts and fitting add to that ([one](https://advancedpcb.com/en-us), [two](https://www.protoexpress.com/products/flex-and-rigid-flex-pcb)) |
| LEDs | A few days from stock. **One distributor lists a 35-week factory lead time** for some Luminus infrared parts ([Avnet](https://www.avnet.com/americas/manufacturers/m/c/luminus-devices/optoelectronics-infrared-ir-components/), search extract). If the tile LEDs are not in stock, this alone breaks the plan |
| Mu-metal bowl, 3 to 10 weeks | One maker's prototypes take about three weeks (BUDGET.md); another gives more than 8 weeks for custom [chambers](https://magnetic-shield.com/custom-scientific-chambers/) |
| Carbon shell, 6 to 10 weeks with mould | Judgement |
| Cap spring | 1 to 2 weeks, from the shopping list |
| All design and test work | Paid hours in outside-costs.md section 3, at one to two people |

## 4. When you pay

| What | Usual timing | Ask for |
|---|---|---|
| Distributor parts and bare boards | In full with the order | - |
| Assembly | In full or half with the order | Price to stop after bare boards |
| Carbon shell and mu-metal | Often half with the order, half on delivery | Mould priced apart, and who owns it |
| Labs | On booking or before the report; a missed day may be charged | Free move of the date |
| Freelancers | Every week or two, some want a deposit | A fixed price for the first small job, then a cap for each stage |
| Independent safety reviewer | A retainer is possible | A fixed price for each review |
| Liability insurance | Yearly, or monthly at a higher price | Start only when someone else is involved |
| Study insurance | Usually in full at the start | Quote during stage 6 |
| Ethics board | On application | Current fee list |
| Import duty and tax | On delivery, or at the checkout | Who collects it |

These are normal habits of the trade, from general knowledge. No supplier has confirmed any.

**Buy early because they take long**

1. **Tile LEDs,** all of stage 5 and 6, once the lab result passes and if stock is short: about $4,100. You would lose it if the design then changed.
2. **Mu-metal bowl and carbon shell:** agree sizes and price in 5B, order in stage 6 after the parts fit the printed shell.
3. **The people.** Finding a safety reviewer and an EEG specialist may take longer than any part. Start asking now; it costs nothing.

**Keep in hand** the next stage's likely figure, plus about a third, before releasing the present one. That is my judgement, so that a run-over does not leave work half done.

# What the redesign does to the budget

**Status:** Working draft, 2026-12-30. Not a controlled document. All purchases stay on hold; nothing has been ordered.

**In short:** the likely total rises by about $3,000, to $535,000. **That is far less than the budget's own doubt**, which runs from $553,000 to $933,000 between the 10 % and 90 % points. The round amounts can stay.

**What changed:** one flat 45 mm module, 31 sockets, 16 modules and 15 blanks a helmet, 1064 nm out of the home range; and the EEG demonstrator's own parts list. **Prototype money only.** It is not a product cost, and no retail price is set.

**Files:** [BUDGET.md](BUDGET.md) has the new budget. [budget-change.ts](budget-change.ts) makes the tables and chart here, works out the old budget again from the frozen files in `before-45mm/`, and takes `--check`.

## 1. Total

<!-- change:total -->
| Two helmets | Low | Likely | High | 80 % planning figure |
| --- | --- | --- | --- | --- |
| Old | $156,000 | $532,000 | $2,066,000 | $859,000 |
| **New** | **$158,000** | **$535,000** | **$2,068,000** | **$861,000** |
| Change | +$2,200 | +$3,000 | +$2,200 | +$2,000; +$2,000 on average over 6 simulations |
| Purchases only, change | +$2,200 | +$3,000 | +$2,200 |  |
<!-- /change -->

- **Old and new are worked out in the same way:** same stages, rounds, tax, duty, contingency and simulation. The 80 % figure has noise of its own, a thousand or more, so the table also gives the average change.
- **People and other costs do not change.** Every hour is still judgement. Claude redraws the parts, and the checks are the same.

## 2. By stage

![Old and new cost of each stage](budget-change.svg)

<!-- change:stages -->
| Stage | Old: low / likely / high | New: low / likely / high | Change, likely | 80 % figure, old and new |
| --- | --- | --- | --- | --- |
| 1. Early tests | $15,000 / $47,000 / $165,000 | $15,000 / $47,000 / $165,000 | +$200 | $78,000, $78,000 |
| 2. Demonstrator, EEG only | $17,000 / $56,000 / $200,000 | $19,000 / $58,000 / $205,000 | +$1,900 | $87,000, $90,000 |
| 3A-3B. Helmet 1, on the bench | $47,000 / $165,000 / $671,000 | $48,000 / $167,000 / $678,000 | +$2,800 | $273,000, $277,000 |
| 3C. Helmet 1, built | $35,000 / $123,000 / $480,000 | $35,000 / $123,000 / $479,000 | +$100 | $200,000, $199,000 |
| 4. Helmet 2 | $13,000 / $38,000 / $135,000 | $13,000 / $36,000 / $128,000 | −$1,700 | $62,000, $58,000 |
| 5. Testing | $29,000 / $103,000 / $415,000 | $29,000 / $103,000 / $413,000 | −$400 | $172,000, $171,000 |
<!-- /change -->

## 3. By funding round

<!-- change:rounds -->
| Round | Likely, old and new | Amount to raise, old | 80 % figure, new | Change | The same, averaged |
| --- | --- | --- | --- | --- | --- |
| Round 1 | $103,000, $105,000 | $162,000 | **$165,000** | +$3,000 | +$3,100 |
| Round 2 | $165,000, $167,000 | $273,000 | **$277,000** | +$4,000 | +$3,500 |
| Round 3 | $264,000, $262,000 | $430,000 | **$424,000** | −$6,000 | −$5,100 |
| Total | $532,000, $535,000 | $859,000 | **$861,000** | +$2,000 | +$2,000 |
<!-- /change -->

**Recommendation: keep $162,000, $273,000 and $430,000.**

- With the new costs, the old amounts are still enough in 79, 79 and 78 runs of 100, where the target was 80. The old total of $859,000 is enough in 78.
- The new figures of [BUDGET.md](BUDGET.md) are what the scripts give. Use them when the amounts are next set for another reason, such as a first real quote.
- The plan stays at about 30 months, and round 2 still fits inside one first-phase federal grant of up to $305,000. Redrawing the test piece may delay stage 1; nobody has worked out by how much.

## 4. What moved most

<!-- change:lines -->
| What | Lines | Change: low / likely / high | Why |
| --- | --- | --- | --- |
| Controller boards, bare | B505, B605 | +$700 / +$2,300 / +$6,600 | Outlines grew: the seven boxes hold 56 % more area. Scaled from guide prices by the square inch |
| Demonstrator parts | B252, B519, B257, B258, B259, B260, B261 | +$1,350 / +$1,410 / +$2,010 | Its own design is now counted: a ready-made cap at $1,000, net plugs and a lid board, less cheaper converters and no adapter board |
| LEDs | B503, B603, B803 | +$730 / +$1,150 / +$1,820 | 35 and 36 a module, was 28 and 24; but 45 sets, was 53. Price each unchanged |
| Screws, trim, soft edges, foil discs | B629, B829 | +$100 / +$200 / +$400 | Soft temple edges, foil under the heat inserts and board screws are new |
| Test piece and trial shell | B104, B301 | +$80 / +$180 / +$330 | Allowance for 45 mm, drawing pending. Soft edges and pads for the shell |
| Heat posts and inserts | B566, B623, B823, B624, B824 | −$130 / −$180 / −$440 | 18 sets for a helmet, was 22; 33 inserts, was 36 |
| Finish, labels, insulating film | B621, B821, B642, B842 | +$90 / +$160 / +$340 | Two parts of the old design that had no line. Not a result of the redesign |
| Module boards and fitting, bench lots | B501, B502 | +$60 / +$120 / +$300 | Larger boards, 71 LEDs, and the contact board now counted |
| Module housings and blanks | B568, B625, B825, B626, B826 | −$60 / −$100 / −$270 | 18 housings for a helmet, was 22, each 11 % dearer; one more blank |
| Small electronic parts for modules | B504, B604, B804 | +$50 / +$80 / +$130 | Eight strings and transistor pairs on each, but fewer modules |
| Module and blank moulds | B627 | +$30 / +$70 / +$150 | 45 mm, and a forming block for blanks |
| Smaller changes | B507, B562, B607, B619, B622, B819, B822, B262, B263, B646, B846 | −$1,220 / −$3,950 / −$13,240 | Controller parts, printed frame sample |
| **All** |  | **+$1,780** / **+$1,440** / **−$1,860** | Before duty, tax and contingency |
<!-- /change -->

- **The two largest are not firm.** No quote exists for any controller board, and $1.50 to $3.60 for the red LED is judged for more than 50 pieces.
- **A cheaper start:** try a three-socket controller first (55 × 148 mm), not a five-socket one (191 × 148 mm). By area alone that is under a third of the price; set-up charges would narrow the gap.
- **Moved, not added:** two main-processor kits ($366) go from stage 2 to stage 3A, because the demonstrator does not use them. This is why its change was given as +$1,044 for stage 2 alone ([cost.md](../design/demonstrator/cost.md)).
- **Unchanged on purpose:** carbon shell, mu-metal, palladium layer, coils, frame and head board. Their shape changed, but their price ranges are far wider than the effect.

## 5. Not in the budget

Each is a separate choice. Sizes are before duty, tax and contingency.

| Option | Rough size | Basis |
|---|---|---|
| Fan | An allowance of $7,200 likely, up to $41,800, **is** in the budget. A finished fan design is not | "Heat fallback" lines |
| Fill all 31 sockets | About +$4,200 a helmet, less $270 of blanks | 15 more modules at this budget's prices |
| A second module shape | At least +$1,700 for more boards and moulds, before engineers' hours | Lines B501, B601 and B627 again |
| Support arm | $176 to $391 each at 100 units, plus tooling. No prototype price | [support-arm.md](../design/accessories/support-arm/support-arm.md) |
| 1064 nm module | LEDs for one module: $42 to $60 for unproven parts, about €770 for known ones | [module-1064.md](../design/module-1064/module-1064.md) |
| Light in slices; laser applicator (Pro); modules at the sides, back section, shoulder rests | No price found for any of them | Not adopted, not chosen, or set aside |

## 6. Still open

- **Test pieces T1 to T9:** drawing pending at 45 mm. The $1,895 likely is an allowance, the old price plus 6 %.
- **Trial shell not yet worn.** If the lowered temples fail, the controller outlines change, so order no controller board before that. The forehead pads are not drawn.
- **Carts:** the old trial shell file is out. No cart holds a part shaped for the 40 mm module.

# Budget: from today to two tested T1 helmets

**Status:** Working draft, 2026-12-26, repriced on 2026-12-30 for the 45 mm module, 31 sockets and 16 modules. Nothing has been ordered, hired or sent. Not a controlled document. [budget-change.md](budget-change.md) compares the old budget with this one.

**Scope:** Everything that must be paid for, by stage and by funding round, until two complete T1 (Home) helmets are built and tested. Claude does as much of the work as it can.

**This is prototype money only.** It does not pay for one helmet sent to a backer (section 9). It says nothing about product cost or retail price. Product cost is in `NP-COST-001`, and nothing here changes it.

**Files:** [outside-costs.md](outside-costs.md) has the people, hour by hour. [cash-plan.md](cash-plan.md) has the timing. [budget.csv](budget.csv) and [outside-costs.csv](outside-costs.csv) hold every line. After a change, run `bun hardware/purchasing/budget.ts` and then `bun hardware/purchasing/outside-costs.ts`. With `--check` they confirm that every table agrees. Then run `budget-change.ts`, which compares old and new. A "tile" here is a light module.

**Prices:** United States dollars, delivered to Kitsap County, Washington, with duty, sales tax and contingency. **None is a quote.**

## 1. Summary: how much, and in how many rounds

<!-- total:rounds -->
| Round | Stages | Likely cost | **Amount to raise** (80 % figure) | Months: low / likely / high | What it proves | Plausible sources |
| --- | --- | --- | --- | --- | --- | --- |
| **Round 1** | Early tests; Demonstrator, EEG only | $105,000 | **$165,000** | 6 / 9 / 15 | A working EEG kit, on show. The weight, LED and test-piece results. A written legal position | Your own money, family and friends, one or two angels. Not Kickstarter: it needs the working hardware first |
| **Round 2** | Helmet 1, on the bench | $167,000 | **$277,000** | 6 / 9 / 16 | Every board and safety cut-off of helmet 1, working on a bench, with six lit tiles | One federal research grant, up to $305,000 for a first award; or angels |
| **Round 3** | Helmet 1, built; Helmet 2; Testing | $262,000 | **$424,000** | 8 / 12 / 20 | Two complete, tested helmets and a safety file | A second-phase grant, a research partner, or investors |
| **All three** | Two tested helmets | $535,000 | **$861,000** together | 20 / 30 / 51 |  |  |
| Round 4 | Delivery to backers | Not priced | Not priced | - | That it can be made, approved and sent | Investors; a campaign only once counsel clears it |
<!-- /total -->

- **Plan three rounds.** Two is the fewest that makes sense, but then one funder must risk the whole second round on an EEG kit (the split table below).
- **The amount to raise is the figure with about 80 % confidence, and it is judgement.** It comes from my ranges, not from quotes (section 4). Rounds do not add up exactly, because all three are unlikely to run over together.
- **Money for advice comes first.** Step 1A pays for a device lawyer, patent advice and insurance before anything is shown, sold or surveyed. The one-year patent period on the public files may end about 2027-05-05.
- **No round here can honestly be a Kickstarter for the helmet.** Kickstarter asks for working hardware first, and taking pledges for a stimulating helmet may be barred until counsel clears it. The EEG kit from round 1 is the only near-term candidate, and its campaign would pay for its own batch, not for helmets.

![Likely cost and planning figure of each stage](budget-by-stage.svg)

**Stage by stage**

<!-- total:stages -->
| Stage | Low | Likely | 80 % figure | Months alone: low / likely / high | What must be proven to go on | What exists at the end | Lost if stopped then, likely |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **1. Early tests** | $15,000 | $47,000 | **$78,000** | 4 / 5 / 10 | Counsel says what may be shown. The weight limit, LED and test piece give no reason to stop | Written advice, a patent application, a weight result, a lab LED result, a three-socket test piece | $47,000 |
| **2. Demonstrator, EEG only** | $19,000 | $58,000 | **$90,000** | 5 / 7 / 12 | A live, clean EEG signal from our own board and net on the app, checked by a specialist | A kit that works and can be shown | $105,000 |
| **3A-3B. Helmet 1, on the bench** | $48,000 | $167,000 | **$277,000** | 6 / 9 / 16 | Six tiles light, cool and cut off. The boards run. Safety accepts every cut-off | A working bench system: lit tiles in a closed box, all main boards | $272,000 |
| **3C. Helmet 1, built** | $35,000 | $123,000 | **$199,000** | 4 / 6 / 10 | It goes together, and all parts work at once | One complete helmet, not yet cleared for wear | $396,000 |
| **4. Helmet 2** | $13,000 | $36,000 | **$58,000** | 2 / 3 / 5 | The second one behaves like the first | Two complete helmets | $432,000 |
| **5. Testing** | $29,000 | $103,000 | **$171,000** | 3 / 5 / 9 | Lab results pass, and Safety and the ethics board agree to wear | Two tested helmets, a safety file, measured results | $535,000 |
| **Total** | **$158,000** | **$535,000** | **$861,000** | 20 / 30 / 51, with overlap |  |  |  |
| 6. Delivery to backers | Not priced | Not priced | Not priced | - | [BUDGET.md](BUDGET.md) section 9 | A first batch | - |
<!-- /total -->

**If a crowd campaign ever paid for a round**

<!-- total:crowd -->
| If this round were raised by a crowd campaign | Needed for the work | Platform and card fees | Set aside for tax | Pledges needed |
| --- | --- | --- | --- | --- |
| Round 1 | $165,000 | $17,000 | $22,000 | **$215,000** |
| Round 2 | $277,000 | $28,000 | $38,000 | **$360,000** |
| Round 3 | $424,000 | $42,000 | $58,000 | **$552,000** |
<!-- /total -->

- **Fees:** 5 % platform, 3 % and $0.30 a pledge for payment, and 5 % of pledges that fail.
- **Tax is a rough set-aside, not a rate:** half of the money still unspent at the year's end, taxed at 21 % federal company tax, plus 0.5 % state business tax. The 21 % is general knowledge, not looked up. Ask an accountant.
- **Making and sending the rewards comes on top,** and is not in the table.

**Other ways to group the stages**

<!-- total:splits -->
| Way to group the stages | Rounds before delivery | 80 % figure of each | When it fits |
| --- | --- | --- | --- |
| Early tests with the demonstrator, then everything else | 2 | $165,000 + $698,000 | **The fewest that ends in something to show.** Needs one funder to risk the whole of the second round on an EEG kit |
| **Recommended** | 3 | $165,000 + $277,000 + $424,000 | The second round fits inside one first-phase grant, and proves the safety cut-offs before a mould is paid for |
| Early tests alone, then the demonstrator | 4 | $78,000 + $90,000 + $277,000 + $424,000 | You can pay only for the first tests now. Adds a round and about 5 months |
<!-- /total -->

**The price of the risk: two ways to staff the work**

<!-- total:options -->
| Way to staff it | Low | Likely | High | 80 % figure | Paid hours, likely |
| --- | --- | --- | --- | --- | --- |
| **Claude does the most, minimum safe outside help** (recommended) | $158,000 | $535,000 | $2,068,000 | **$861,000** | 1,936 |
| Professional engineers check everything | $213,000 | $770,000 | $2,947,000 | **$1,223,000** | 3,608 |
<!-- /total -->

- **I recommend the first column, at its 80 % figure, for a public budget.** It keeps every safety review, cut-off test, legal and study hour that the second has. The script fails if one of them is made smaller.
- **What you risk by saving the rest:** more wasted boards, more weeks lost, and faults found later. Not less safety review. **No board drafted here has ever been built,** so the first lots in round 1 and round 2 will show whether the saving is real. If they go badly, move to the second column.

## 2. The demonstrator

Kickstarter, a grant reviewer and an investor all ask to see something that works. These are the two smallest honest choices.

<!-- total:demos -->
| Demonstrator | Low | Likely | High | 80 % figure |
| --- | --- | --- | --- | --- |
| **(a) EEG net, our board and the app.** No stimulation, no light | $19,000 | $58,000 | $205,000 | **$90,000** |
| (b) The same, with three to six lit tiles in a closed box on a bench | $41,000 | $128,000 | $474,000 | **$203,000** |
| Either one also needs step 1A first: legal, patent and tax advice, insurance | $9,000 | $30,000 | $97,000 | **$46,000** |
<!-- /total -->

| | (a) EEG kit: **recommended for round 1** | (b) The same, with lit tiles |
|---|---|---|
| What it is | A soft net with 11 electrodes, our own EEG amplifier board, the chip maker's radio kit in one case, a battery, and our app | Adds three to six of our tiles, one controller board and a safety processor kit, in a closed box with a window and a lid switch, run from a bench supply |
| What it may honestly show | A live EEG signal on the app from a person wearing the net. That it is our own board, net and software. Noise and contact figures, once measured. Alpha waves rising with closed eyes, if that is really seen | The same, and tiles that light, stay cool enough and switch off when lifted or too hot. Measured light and temperature |
| What must be said with it | It is not a helmet. The processor boards are bought. It reads; it does not stimulate or improve anything | Tiles are never worn or touched when lit. No dose, benefit or illness is claimed. The light cannot be seen by eye |
| What it must not show | A helmet picture as if it worked, or an illness name | The same, or a person under a lit tile |
| Main danger | Shock through wet electrodes: battery only, and a safety check first | Strong invisible light: laser glasses, closed box, eye-safety check first |

- **Choose (a).** It costs far less, has no light hazard, and is the only one that could itself become a campaign. The lab's LED result in step 1C already tells a funder what (b) would show.
- **(b) is not wasted later.** Its extra cost is step 3A, which helmet 1 needs anyway.
- **It uses a maker's processor kit on purpose.** Our own main board is the riskiest in the project and is not needed to show an EEG signal.
- **Two things the app side still needs:** screens that show the live signal, and an encrypted link, which `CLAUDE.md` §23 requires. Claude can write both. Neither is built.
- **You are the first wearer.** Anyone else waits for the adviser's answer.

## 3. Two helmets: what doubles and what does not

Each helmet has 16 light modules, 15 blanks, goggles, on-ear cups, an ear clip, a nasal probe, an EEG net and an off-head unit.

<!-- auto:second -->
| Kind of cost, stages 3C and 4, before duty and tax | Low | Likely | High |
|---|---|---|---|
| Only for helmet 1 | $6,710 | $14,540 | $35,760 |
| Once for both: moulds, set-up, bare boards in fives, second tries | $10,100 | $23,230 | $59,430 |
| Only for helmet 2 | $8,310 | $17,290 | $41,520 |
<!-- /auto -->

| Doubles | Bought once for both | Dropped from the old "full" path |
|---|---|---|
| Tiles, LEDs, blanks, heat posts, contacts | Shell mould, small moulds, mu-metal tooling | Spectrometer and rented source meter |
| Second shell, mu-metal and palladium layers | Bare boards: the smallest lot is five | Second module tester |
| Frame, wiring, coils, fit parts | Set-up and stencils: both sets of controller boards are fitted in one run | A second full spin of all seven controllers: three are allowed for instead |
| Goggles, cups, probe, clip, net, cable, off-head unit | Lab gear, fixtures, dummy tiles, printed trial shell | A fourth spin of the head board beyond the plan below |

**How many tries are budgeted**

| Board | A practised professional | Here | How |
|---|---|---|---|
| EEG amplifier | 2 | **3** | All in stage 2 |
| Tile | 2 | **3** | Two small lots, then the final lot for both helmets |
| Controller | 2 | **3** | One design twice, then all seven, then three corrected |
| Head board | 3 | **4** | Two flat test boards, then two in final form |
| Off-head, node, accessory | 2 | **3** | Two on the bench, one for the helmets |
| Test piece, frame, net, goggles, probe, clip | 1 | **2 or 3** | One or two to find faults, one to keep |

- **Why one more:** the layouts will be drafted by Claude, and none from here has ever been made. The professional column is my judgement.
- **It may still be too few.** One industry study found 2.9 extra rounds for an average board ([summary](https://iconnect007.com/article/125926/cutting-respins-journey-to-the-singlespin-pcb/125929/design), search extract, 2018).
- **Release helmet 2 only when helmet 1 works.** Its parts are a separate stage, except those that cost almost nothing extra to buy together.

## 4. What moves the total, and how sure it is

<!-- total:sim -->
**The likely figures added up, $535,000, are not a safe budget.** Only about 8 runs in 100 came in at or below that sum, because work runs over far more often than under. The middle result is $728,000.

| Chance that the real cost is no higher | Claude does the most, minimum safe outside help | Professional engineers check everything |
| --- | --- | --- |
| 10 % | $553,000 | $763,000 |
| 50 % | $728,000 | $1,019,000 |
| **80 %, the planning figure** | $861,000 | $1,223,000 |
| 90 % | $933,000 | $1,334,000 |
<!-- /total -->

- **How it is worked out:** 20,000 runs, always with the same starting number, so anyone gets the same answer. Each line is drawn between its low and high figure, most often near the likely one. Hours tend to run over together, and prices to rise together.
- **It is only as good as the ranges,** and they are my judgement. It cannot see a change to two bowls, a refusal by counsel, a refusal by Safety. A part pass or stop of the LED is allowed for (step 1C).

**Purchases that move most,** before duty, tax and contingency

<!-- auto:swing -->
| Rank | Item | Low | Likely | High | Spread | Free enquiry that would firm it |
|---|---|---|---|---|---|---|
| 1 | **Controller boards** | $4,060 | $9,740 | $26,400 | $22,340 | Ask two board makers for a 4-layer rigid-flex board of 191 × 148 mm, five pieces, and for all seven on one panel |
| 2 | **Outside labs** | $5,700 | $13,750 | $27,700 | $22,000 | Ask Element or CKC in Bothell for a day rate, and two light labs for IEC 62471 on a prototype |
| 3 | **Accessories** | $3,340 | $8,430 | $24,200 | $20,860 | Ask one maker each for a flat headphone driver pair and for goggle LEDs. No part exists on paper yet |
| 4 | **Head board** | $3,770 | $7,800 | $17,400 | $13,630 | Ask for an assembly price for one board with a 264-ball processor, two sides, five pieces |
| 5 | **Carbon shell** | $2,100 | $5,700 | $15,500 | $13,400 | Send a sketch to two or three composite shops in western Washington and ask for one shell, mould included |
| 6 | Heat fallback | $0 | $2,900 | $12,300 | $12,300 | None yet. The LED lab result (step 1C) decides whether any of it is needed |
| 7 | Tile LEDs | $5,660 | $8,460 | $15,280 | $9,620 | The Luminus question in the shopping list, with prices at 20, 700, 1,000 and 1,600. Ask Digi-Key for the red LED at 1,700 |
| 8 | EEG net | $1,500 | $4,000 | $9,000 | $7,500 | Ask EasyCap or g.tec for 25 rings and lead wire |
<!-- /auto -->

Every enquiry is free, needs no order, and can be made with a sketch and no project details. **I have sent none.** The letters are in [quote-requests.md](quote-requests.md). **Two engineers' estimates of the hours would help more than all of these together.**

**The 15 largest lines, and what they rest on**

<!-- total:largest -->
| Line | What | Likely cost | Basis |
| --- | --- | --- | --- |
| SAFE | Independent safety reviewer, 292 hours | $65,700 | Rate: Search extract. A 2026 guide gives $150 to $450 for device consultants, a 2020 survey $75 to $300, one IEC 60601 expert $160. Hours: judgement |
| FW | Embedded firmware engineer, 280 hours | $39,200 | Rate: Search extract. US contractors at $90 to $130 and $100 to $180; board bring-up and safety-critical work to $170 or more; a 2020 survey averaged $104. Hours: judgement |
| ELEC | Electrical engineer, 256 hours | $33,300 | Rate: Search extract. Freelancers at $60 to $125 and $60 to $92, firms at $90 to $145 and $150 to $199. Likely is set high on purpose. Hours: judgement |
| TECH | Bench technician, 490 hours | $29,400 | Rate: Search extract. Seattle-area contract postings pay $28 to $55 an hour; one paid directly, or through an agency, costs more. Hours: judgement |
| EEG | Analogue, EEG and radio-noise specialist, 148 hours | $24,400 | Rate: Search extract. Analogue chip designers at $70 to $250, one radio-noise engineer at $150, a 2019 survey of US consultants with a middle of $160. Hours: judgement |
| LAY | Board layout engineer, 124 hours | $14,900 | Rate: Search extract. A US layout firm gives $90 to $150 for domestic layout. Hours: judgement |
| SEC | Outside security reviewer (encryption), 56 hours | $14,000 | Rate: Search extract. No price for this kind of review was found. Senior security specialists at $150 to $300 an hour; freelance cryptographers averaged $79 in 2022; smart-contract audits at $300 to $600. Ask for quotes. Hours: judgement |
| MECH | Mechanical engineer, CAD, 142 hours | $13,500 | Rate: Search extract. A 2026 guide gives $65 to $120, another up to $125. High is judged. Hours: judgement |
| LAW | Lawyer or former FDA reviewer, device and advertising rules, 24 hours | $13,200 | Rate: Search extract. Former FDA reviewers at $375 to $450; one New York firm at $450 to $850. Hours: judgement |
| REG | Study and regulatory adviser, 60 hours | $12,000 | Rate: Search extract. Same guide as the safety reviewer. Hours: judgement |
| OPT | Optical engineer, 64 hours | $9,600 | Rate: Search extract. Listings at $75, $90, $150 to $199 and $200. Hours: judgement |
| B701 | Radio-noise and shielding lab, one day | $7,500 | Search extract. Guides give $1,200 to $2,000 a day at regional labs and $2,000 to $3,500 at full-service ones. Three days: before fixes, after fixes, shielding |
| C702 | Insurance for a small wear study | $6,000 | Judgement. No premium found, after a second search. Often paid in full at the start |
| B605 | Controller boards, one design, bare rigid-flex, lot of five | $5,600 | Comparable. Seven new outlines, then three corrected. Guides: $180 to $350 a panel, $3 to $5 a square inch for four layers. The seven boxes add up to 56 % more area than the old ones. Five of each, so bare boards for helmet 2 come free |
| B617 | Carbon and foam shell, with its mould | $4,500 | Comparable. One maker's guide gives $1,600 to $5,000 for a single prototype part with its mould. Ours is larger, with foam, a lowered temple edge and 31 inserts of 23 mm. The mould serves both helmets |
<!-- /total -->

## 5. Lab gear: buy, rent or send out

<!-- auto:uses -->
Counted from the 142 T1 rows of [bench-matrix.csv](../design/test/bench-matrix.csv).

| Gear | Rows that need it | Choice | Why |
|---|---|---|---|
| Oscilloscope | 44 | Buy | Used at every stage from the demonstrator on |
| Light sensor, sphere or photodiode | 21 | Buy a small kit; lab makes the references | Too many uses to send out. Not needed for the LED test itself |
| Force gauge | 13 | Buy | First needed for the test piece |
| Thermocouples | 13 | Buy | Cheap |
| Current logger | 5 | Buy one bench meter | Rental saves about $500 only if all stimulation tests fit in one week |
| Logic analyser or programmer | 5 | Buy | Also finds faults in bring-up, which the matrix does not count |
| Break-out boards | 5 | Make | Own design |
| Precision or current source | 4 | Buy a signal generator and make a divider | - |
| Electronic load | 4 | Buy | Four uses, and the 24 V converter needs many trials |
| Reference magnetometer, field coil | 5 | Buy a small sensor; lab for shielding | - |
| Micro-ohmmeter | 3 | Rent | Do all uses in one week |
| Insulation or high-ohm meter | 3 | Rent | $28 a day seen; buying a 5 kV one is $1,400 or more |
| Current probe | 2 | Rent if quoted under about $200, else buy | Also used in the converter noise test |
| Thermal camera | 2 | Buy a phone one | Finds board faults too |
| Temperature chamber | 2 | Leave out | Factory test, not needed for two prototypes |
| Spectrometer, radio tester, measuring machine, drop camera | 7 | Outside lab, or leave out | One or two uses each |
<!-- /auto -->

- **This changes one piece of earlier advice.** The shopping list says not to buy the light kit (G1 to G4). That holds for the LED test in stage 2. But light is measured in many later tests, on every tile, the goggles and the nasal probe. So this budget buys the kit in step 3A, after the LED has passed. A lab measures two tiles, and the kit compares the rest with them.
- **Buy the safety glasses before lighting any near-infrared LED at home,** in every case.
- **Ask for four channels when buying the oscilloscope.** The cut-off tests watch several lines at once.
- **Gear bought is counted once,** in the first stage that needs it.

### Help near Kitsap County, Washington

All from search results. None was contacted, and each needs a quote or a check.

| Need | Candidate | What was seen |
|---|---|---|
| Trial shell, 222 × 175.6 × 150.5 mm, about 283 g, PETG, 230 mm bed | Puget Sound Lab, Emrld Labs, Aklipi 3D (Tacoma and Seattle), Print Fusion | No current price. An old peer listing at $0.25 a cm³ gives about $55. Ask each if its printer takes the full size |
| Printer, laser cutter, electronics bench | [Bainbridge Artisan Resource Network](https://bainbridgebarn.org/studios/techlab), in the county | 3D printing, laser cutting and circuitry. $45 a month, or $20 a day for non-members. Tool list not confirmed |
| The same | Seattle Makers; FabLab Tacoma | $125 a month each. The Seattle one was said to include $120 of machine time |
| Radio-noise and shielding lab | [Element](https://www.element.com/locations/the-americas/seattle-bothell-120th) and CKC Laboratories, both in Bothell | Element has a 3 m chamber and is on an FDA list of accredited labs. No day rate |
| Meter calibration | [SIMCO](https://www.simco.com/service-area/seattle-area/bothell/) | Collects and returns round Puget Sound. No price |
| Gear rental | Transcat and others, by post | Weekly and monthly terms. No local rental counter was found |
| Carbon shell | Performance Composites; Protech Composites, in Vancouver, Washington; the University of Washington's mechanical workshops | The university listed about $53 an hour for outside users in 2019. Whether any takes a one-off is not known |

- **Print the trial shell locally.** It saves the import duty and the bulky parcel. Order 3 of the shopping list then holds only the coupon boards.
- **Compare postage with a trip.** A trip across Puget Sound costs a ferry fare or a bridge toll. One [search result](https://www.fox13seattle.com/news/wa-ferry-rate-increase-2025) gave $16.05 for a small car and $11.35 for a passenger's round trip. No bridge toll was found. Ask the printer to post the shell.

## 6. Purchases, step by step

**Where the purchase money goes**

<!-- auto:categories -->
| Category | Low | Likely | High | Share of likely |
|---|---|---|---|---|
| Components and LEDs | $13,210 | $20,900 | $40,200 | 13 % |
| Circuit boards | $10,410 | $24,140 | $61,620 | 15 % |
| Helmet parts | $11,630 | $29,810 | $75,270 | 18 % |
| Accessories | $1,830 | $4,590 | $12,300 | 3 % |
| Lab gear | $7,970 | $11,670 | $18,440 | 7 % |
| Development tools | $1,510 | $2,040 | $3,060 | 1 % |
| Fixtures and tester | $1,140 | $2,740 | $6,880 | 2 % |
| Outside labs | $7,540 | $18,600 | $41,800 | 11 % |
| Shipping, duty and tax | $8,180 | $28,920 | $86,400 | 17 % |
| Contingency | $5,320 | $23,050 | $115,340 | 14 % |
| **Total** | $68,740 | $166,470 | $461,300 | 100 % |
<!-- /auto -->

### Step 1A: advice

<!-- auto:stage1A -->
Nothing is bought in this stage.
<!-- /auto -->

The advice, insurance and patent lines are in [outside-costs.md](outside-costs.md). **Nothing is shown, offered or surveyed before counsel has answered.**

### Step 1B: weight test

<!-- auto:stage1B -->
**Purchases: $190 / $350 / $680 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B101 | Trial shell with lowered temples, printed locally in PETG | 1 | $57 / $100 / $200 | $100 | Comparable. File helmet45/structure/trial-shell45.stl, 222 x 175.6 x 150.5 mm, 222.5 cm3, about 283 g in PETG or 225 g in nylon. Low is an old peer listing at $0.25 a cm3. Takes the place of M3 | - |
| B102 | Postage for the shell, or one trip to fetch it | 1 | $12 / $25 / $45 | $30 | Judgement. A small-car ferry fare of $16.05 a crossing was seen in a search extract, so postage may be cheaper | - |
| B103 | Ballast, padding, edge strip, tape and scale | 1 | $62 / $93 / $133 | $90 | Shopping list | W1, W2, W5, W6, W7, W8 |
| B104 | Soft temple edges, and forehead pads in three thicknesses | 1 | $34 / $74 / $140 | $70 | Shopping list. Part of the first trial shell. The pads are not drawn | M6, M7 |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $30 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC01 | Contingency, steps 1B to 1D | - | 5 / 10 / 20 % | $30 | Judgement. Mostly drawn or listed, but review I found parts missing | - |
<!-- /auto -->

**Only you wear it,** by the [weight-test plan](../design/checks/weight/weight-test-plan.md), with a second adult beside you. Testing anyone else, family included, needs an ethics answer first. **Stop here if** 2 kg is not bearable, or the shell touches an ear. One person cannot show that most people could wear it.

### Step 1C: LED lab result

<!-- auto:stage1C -->
**Purchases: $1,780 / $4,790 / $15,150 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B201 | LEDs for the bench test, two types | 1 | $81 / $113 / $156 | $110 | Shopping list. 20 near-infrared from one reel and 10 red; 10 and 2 are measured | L1, L2 |
| B202 | Shipping and tariff for the LEDs | 1 | $0.00 / $46 / $102 | $50 | Shopping list | S1, S2, S3 |
| B203 | LED coupon panels and stencil | 1 | $18 / $35 / $57 | $40 | Shopping list. Drawn, ready to quote | M1, M2 |
| B204 | Shipping for the coupon parcel alone | 1 | $20 / $35 / $60 | $40 | Judgement. Shell now made locally, so S4 no longer fits | - |
| B205 | Fitting the LEDs to the coupons | 1 | $100 / $250 / $600 | $250 | Judgement. No quote. Ask the coupon maker first | - |
| B207 | Lab measures 12 coupons | 1 | $1,440 / $3,000 / $7,000 | $3,000 | Comparable. 10 near-infrared of one type and 2 red; three coupons again with and without three clear sheets. Guides give $120 to $500 a sample for a simpler LED test, some more. Seven currents and two temperatures cost extra. Hold until the lab states its error at 810 nm | N6 |
| B208 | Clear sheets and their holder, for light lost in the window | 1 | $15 / $32 / $55 | $30 | Shopping list. Without it the pass limit would be wrong | M4, M5 |
| B209 | Heat fallback: a second lab visit, with another LED lot or a coated window | 1 | $0.00 / $800 / $4,500 | $800 | Judgement. The first result is as likely to be a part pass as a go. Likely figure is part of a visit | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $50 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC01 | Contingency, steps 1B to 1D | - | 5 / 10 / 20 % | $440 | Judgement. Mostly drawn or listed, but review I found parts missing | - |
<!-- /auto -->

The figure that decides is P: LED efficiency times the share that the window lets through ([led-bench-test.md](../design/tile/led-bench-test.md)).

| Result | What it means for the money |
|---|---|
| **Go: 52 % or more** | No fan. The fallback money below is not spent |
| **Part: 47 to 52 %** | Hold the tile light board. Choose a cooler room limit, smaller zones, a coated window, or a fan |
| **Stop: under 47 %** | No light board. Go back to the LED, the window or the fan |

**Budget for the fallback; do not hope it away.** A typical LED gives 53.0 %, one point above "go". The lab's own doubt is about 2 points and counts against us, so a part pass is at least as likely as a go. The money is spread over steps 1C, 3A, 3C and 4:

<!-- total:heat -->
| Heat fallback, before duty, tax and contingency | Low: the LED is a clear go | Likely | High: a full redesign of the cooling |
| --- | --- | --- | --- |
| Purchases: second lab visit, fans, covers, larger caps | $0 | $2,900 | $12,300 |
| People: fan path, EEG noise, what happens when a fan stops | $0 | $4,300 | $29,500 |
| **Total** | **$0** | **$7,200** | **$41,800** |
<!-- /total -->

The coupon board is drawn and ready to quote. **Hold the lab order** until the lab states its error at 810 nm as 4 % or better. **A fan adds weight and noise that no design covers yet.**

### Step 1D: three-socket test piece

<!-- auto:stage1D -->
**Purchases: $3,010 / $6,260 / $12,210 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B301 | Three-socket test piece, made parts, with shipping and tariff | 1 | $899 / $1,895 / $3,208 | $1,900 | Shopping list. Drawing pending: the 40 mm drawings are out of date and are being redrawn at 45 mm. An allowance until then: old prices plus about 6 %. Heater layout, Safety's answer on the seat step and the print shop's word on 0.7 mm walls are still open | T1, T2, T3, T4, T5, T6, T7, T8, T9, S7, S8 |
| B302 | Small parts for the test piece, with shipping | 1 | $861 / $1,424 / $2,171 | $1,420 | Shopping list. The cap spring has a new size, 12 inside and 18 outside, and no maker. Counts follow the redrawn test piece | P1, P2, P3, P4, P5, P6, P7, P8, P9, P10, P11, P12, P13, P14, P15, P16, S9 |
| B303 | Second round of test-piece parts | 1 | $200 / $600 / $1,500 | $600 | Judgement. Leaves, lips and pockets are the parts most likely to need a second try | - |
| B304 | Bench power supply and two multimeters, with shipping | 1 | $395 / $531 / $698 | $530 | Shopping list. Used again at every later stage | G5, G6, S10 |
| B305 | Force gauge, caliper, dial gauge and height gauge | 1 | $115 / $363 / $665 | $360 | Shopping list | Q6, Q7 |
| B307 | Thermal grease | 1 | $7.00 / $11 / $16 | $10 | Shopping list | L8 |
| B308 | Splash and swap test rig, home made | 1 | $30 / $70 / $200 | $70 | Judgement. Also serves the helmet splash test | - |
| B306 | Two four-channel thermocouple meters | 1 | $74 / $81 / $90 | $80 | Shopping list | W4, S6 |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $230 | Judgement | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $490 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC01 | Contingency, steps 1B to 1D | - | 5 / 10 / 20 % | $570 | Judgement. Mostly drawn or listed, but review I found parts missing | - |
<!-- /auto -->

**If the catch or splash test fails,** the fallback is two bowls, at about 2.85 kg, and many later sizes change. **If the heat test fails, two bowls do not help:** at 40 mm they gave 4.3 K/W against 4.1 for one shell (review I, T3). The 45 mm module already uses the larger 18 mm cap: 3.26 K/W on paper against a target of 3.28. What is left is a thicker post, a better bond, or less light power. **Not ready to order:** every part is being drawn again at 45 mm, and no 40 mm file may be ordered from; the heater, cooled block and drop guide were never drawn; the 0.2 mm mu-metal sample has no source; the print shop must confirm 0.7 mm walls; Safety must answer on the 0.15 mm seat step (`OI-HEXTILE-28`).

### Step 2: EEG demonstrator

<!-- auto:stage2 -->
**Purchases: $8,150 / $15,060 / $32,160 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B402 | Cables, breadboard, resistors and solder paste | 1 | $59 / $85 / $117 | $90 | Shopping list | C1, C2, C3, C4, L7 |
| B403 | Oscilloscope with short-spring probe | 1 | $439 / $560 / $620 | $560 | Search extract. Four channels. $439 seen at 70 MHz, $528 to $587 at 100 MHz. The shopping list's $350 to $500 is too low for the wanted one | Q1 |
| B406 | Soldering station, magnifier, solder and flux, with shipping | 1 | $145 / $251 / $380 | $250 | Shopping list | Q4, Q5, Q8 |
| B407 | Static-safe mat, hand tools, small vice | 1 | $100 / $200 / $400 | $200 | Judgement | - |
| B408 | Debug probe, STLINK-V3SET | 2 | $36 / $43 / $50 | $90 | Search extract. Two US figures seen on Digi-Key pages | - |
| B410 | Radio-processor board, NUCLEO-WBA55CG | 2 | $55 / $65 / $80 | $130 | Search extract. One in use, one spare. About 55 euros and 48 to 59 pounds seen; no US price | - |
| B251 | Chip maker's EEG amplifier kit, ADS1299EEGFE-PDK | 1 | $239 / $239 / $271 | $240 | Search extract. Digi-Key and Arrow. Firmware and app can start before our board exists, and it is a reference to compare with | - |
| B517 | EEG amplifier board, bare, one spin | 3 | $30 / $60 / $150 | $180 | Judgement. Three spins: two is usual, plus one. Row N1 of the shopping list. The demonstrator board is 116 x 66 mm; the helmet's own, 60 x 18, comes in line B612 | N1 |
| B518 | Fitting parts to two EEG boards, one spin | 3 | $120 / $250 / $500 | $750 | Comparable | - |
| B519 | Parts for one EEG board, ADS1299 and ADS1299-4 | 6 | $131 / $170 / $230 | $1,020 | Search extract. Two boards in each of three spins. $170.34 a board in demonstrator/eeg-board/bom.csv; the second converter has four channels. ADS1299 seen from about $56 to $92.16; the higher one is used | - |
| B253 | EEG net with 11 electrodes | 3 | $300 / $800 / $1,800 | $2,400 | Comparable. Two tries and one to show. A finished gel-free cap kit sells at $999.99; reusable rings at 150 euros for ten | - |
| B254 | Battery pack, USB isolator, printed case, cables and stand | 1 | $80 / $200 / $450 | $200 | Judgement. Alkaline AA cells only, so nothing on the wearer is joined to the mains. The isolator is for the bench | - |
| B526 | EEG rings, sponge, gel and saline, with shipping | 1 | $170 / $323 / $510 | $320 | Shopping list. First wet trials | E3, E4, S11 |
| B257 | Net plug, beads, block and potting, one set | 6 | $85 / $115 / $175 | $690 | Judgement. demonstrator/cost.md. Three nets, the cap's lead, the resistor head, one to soak and cut open. Of $114.65, the plug at $36.52 was seen; it is not kept in stock, 11 weeks | - |
| B258 | Lid board and socket, cell holder, ribbon, leads and screen can, one set | 3 | $65 / $84 / $130 | $250 | Judgement. demonstrator/cost.md. Two boxes and one spare. The socket at $60 is judged from sister forms at $47 and $73 | - |
| B259 | Moulds for beads and block, hose, sleeves, break-away buckles, clip | 1 | $50 / $100 / $250 | $100 | Judgement. demonstrator/cost.md. No quote | - |
| B260 | Ready-made gel-free cap kit | 1 | $1,000 / $1,000 / $1,300 | $1,000 | Search extract. demonstrator/cost.md. One kit seen at $999.99. Accepted 2026-12-27. Bought only when our board is ready: it shows whether a bad signal comes from the board or the net. High is judged | - |
| B261 | Lead from the ready-made cap to our plug | 1 | $25 / $50 / $120 | $50 | Judgement. demonstrator/cost.md. No quote | - |
| B262 | Mu-metal sheet and phantom head for test B38 | 1 | $60 / $150 / $400 | $150 | Judgement. Lets one bench test compare the EEG with and without the magnetic layer, before any formed bowl is priced for real | - |
| B263 | Printed air-opening inserts and a curved patch, for test B40 | 1 | $30 / $90 / $250 | $90 | Judgement. Four plain and coated samples and a plastic that is black in infrared. No quote | - |
| B525 | Signal generator and leads | 1 | $344 / $419 / $510 | $420 | Shopping list. Makes the small EEG test signals through a divider | E1, E2 |
| B527 | Logic analyser, eight channels | 1 | $150 / $499 / $549 | $500 | Search extract. Saleae Logic 8 at $499; low is judged for another make | - |
| B533 | Hot-air and hot-plate rework | 1 | $150 / $300 / $700 | $300 | Judgement | - |
| B535 | 3D printer and plastic | 1 | $300 / $600 / $1,200 | $600 | Judgement. For fixtures, covers, goggles, cups and fit parts | - |
| B543 | Resistor phantoms, dummy net, dummy head | 1 | $80 / $200 / $500 | $200 | Judgement | - |
| B255 | Board parcels | 5 | $35 / $60 / $110 | $300 | Comparable. As rows S4 and S7 | - |
| B256 | Distributor parcels | 5 | $0.00 / $10 / $25 | $50 | Comparable. Digi-Key ground $6.99 | - |
| B708 | Reference magnetic sensor and field coil | 1 | $100 / $300 / $1,500 | $300 | Judgement. No price found. Moved from stage 5 so that bench test B38 can run on the demonstrator board | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $350 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $190 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $1,120 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC02 | Contingency, steps 2 and 3A | - | 10 / 15 / 30 % | $1,960 | Judgement. Small boards with a clear job, not yet drawn. Second and third tries are lines of their own | - |
<!-- /auto -->

**Before anyone wears it:** the safety reviewer accepts the battery supply and single faults. **Stop or redo if** the specialist finds that the trace is noise.

### Step 3A: lit tiles on the bench

<!-- auto:stage3A -->
**Purchases: $10,920 / $23,340 / $58,230 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B401 | Processor and reader boards for the noise test | 1 | $217 / $232 / $251 | $230 | Shopping list | A1, A2 |
| B404 | Current probe | 1 | $600 / $633 / $673 | $630 | Shopping list. Purchase price. Rent only if a quote is under about a third of it | Q2 |
| B405 | Pocket spectrum analyser and loop | 1 | $140 / $239 / $360 | $240 | Shopping list | Q3 |
| B409 | Safety-processor board, NUCLEO-G071RB | 2 | $27 / $28 / $36 | $60 | Search extract. TME, 27.56 dollars | - |
| B411 | Main-processor kit with memory and storage, STM32N6570-DK | 2 | $174 / $183 / $234 | $370 | Search extract. One in use, one spare. Avnet, Digi-Key and Future. Stands in for our own main board. Moved here from stage 2: the demonstrator does not use it. Recommended in demonstrator/cost.md, not yet decided | - |
| B412 | Tile-processor programmer | 1 | $25 / $40 / $90 | $40 | Judgement | - |
| B413 | Maker's trial boards: USB power, 24 V boost, USB isolator, stimulation output | 4 | $60 / $130 / $250 | $520 | Judgement. Tries the riskiest circuits before our own boards | - |
| B501 | Module light, driver and contact boards, small lot, bare, one spin | 2 | $120 / $290 / $800 | $580 | Comparable. Two spins here and a third in stage 3C. Boards are 27 % larger than at 40 mm, and the contact board is now counted. Basic flexible boards from $25 for 5 on the maker's page; ours need thick copper | - |
| B502 | Fitting parts to three or six modules, one spin | 2 | $130 / $270 / $650 | $540 | Comparable. 71 LEDs a module, not 52. Set-up $51 for two sides on JLCPCB's page, plus stencil, feeders and hand work | - |
| B503 | LEDs for one module, 35 near-infrared and 36 red | 9 | $126 / $188 / $340 | $1,690 | Comparable. Three modules in the first spin, six in the second. Same price each as before, checked again 2026-12-30: near-infrared $2.05 to $6.00, likely $2.70, S810 version $2.30 at 1,000; red $1.50 to $3.60, likely $2.60, seen at $3.16 for 50, no price found above 50 | - |
| B504 | Other electronic parts for one module | 9 | $11 / $19 / $34 | $170 | Judgement. From the part list in helmet45/module: eight strings, not six. $2 added 2026-12-31 for the face sensor and its strip, judged. CSD87502Q2 seen at $0.27 for 100; TLV9064 forms at $0.88 to $1.65. The rest is judged. Includes the 70 °C cutoff switch | - |
| B505 | Controller board, first design only, bare rigid-flex, lot of five, one spin | 2 | $280 / $750 / $2,000 | $1,500 | Comparable. Two spins of one design before seven are paid for. Guides: $180 to $350 a panel, $3 to $5 a square inch for four layers. A five-socket outline is 191 x 148 mm, 44 square inches, against 24 before. Starting with a three-socket board, 55 x 148 mm, would cost much less | - |
| B506 | Fitting parts to two controller boards | 2 | $100 / $220 / $450 | $440 | Comparable. As the modules. Two analogue areas on every board; five of the old boards had that too | - |
| B507 | Parts for one controller board | 4 | $29 / $52 / $92 | $210 | Judgement. $6 added 2026-12-31 for the face-sensor channels, judged. Two analogue areas on every board, 14 a helmet, not 12 | - |
| B560 | Socket spring contact | 200 | $0.42 / $0.65 / $1.60 | $130 | Search extract. Sister part $0.418 at 500. Exact part not found in stock | - |
| B566 | Heat insert, turned aluminium | 8 | $5.00 / $10 / $20 | $80 | Comparable. From the old test-piece estimate, for 23 mm in place of 20 | - |
| B567 | Heat post, cap, spring and pad for one module | 6 | $12 / $25 / $60 | $150 | Comparable. From the old test-piece estimate; post 12 and cap 18, was 13 and 15, about the same work. The spring has no maker or quote | - |
| B568 | Housing for one module: body, plate, two leaves, lip, window | 8 | $22 / $50 / $110 | $400 | Comparable. From the old test-piece estimate, at a larger number, plus 11 % for 45 mm | - |
| B561 | Closed, light-tight show box with a window and a lid switch | 1 | $120 / $300 / $700 | $300 | Judgement. Nobody can look into, touch or wear a lit tile | - |
| B562 | Printed part of the frame, six sockets | 1 | $110 / $275 / $660 | $280 | Comparable. From the old test-piece prices, plus 10 % for six 45 mm sockets | - |
| B528 | Electronic load | 1 | $150 / $350 / $499 | $350 | Search extract. Rigol DL3021 at $499; low is judged | - |
| B529 | Second bench power supply | 1 | $285 / $300 / $328 | $300 | Comparable. Same as G5. Head and off-head units are tested together | - |
| B532 | Phone thermal camera | 1 | $199 / $220 / $289 | $220 | Search extract. Topdon TC001, several sellers | - |
| B534 | USB power analyser | 1 | $40 / $80 / $200 | $80 | Judgement | - |
| B537 | Laser safety glasses, two pairs | 1 | $312 / $347 / $390 | $350 | Shopping list. Before anyone lights a near-infrared LED here | G3 |
| B538 | Light meter kit, dark box and heat stage | 1 | $1,748 / $2,542 / $3,513 | $2,540 | Shopping list. Bought here, not for the LED test: 21 bench rows measure light | G1, G2, G4, L6, W3 |
| B541 | Lab calibrates two modules as light references | 1 | $300 / $800 / $2,000 | $800 | Judgement. The cheap meter then compares every tile with these | - |
| B564 | Eye-safety check of the lit tile in its box | 1 | $500 / $1,500 / $4,000 | $1,500 | Judgement. Labs price by quote. Before the box is shown to anyone | - |
| B569 | Heat fallback: fans, ducts, front cover, larger caps and a second light board to try on the bench | 1 | $0.00 / $700 / $2,500 | $700 | Judgement. Bought only after a part pass or a stop | - |
| B542 | Dummy modules, break-out boards and adapters | 1 | $100 / $250 / $600 | $250 | Judgement. Dummies are 45 mm and 22 g | - |
| B544 | Module tester, owner version: board and parts | 1 | $150 / $350 / $700 | $350 | Judgement. One, as a bench fixture. The old full path had two | - |
| B545 | Module tester: housing, lid, reference plug | 1 | $30 / $80 / $250 | $80 | Judgement. The dark box above stands in for the factory version | - |
| B546 | Board parcels | 6 | $35 / $60 / $110 | $360 | Comparable. As rows S4 and S7 | - |
| B547 | Distributor parcels | 4 | $0.00 / $10 / $25 | $40 | Comparable. Digi-Key ground $6.99 | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $1,370 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD02 | Duty on metal parts made in China | - | 35 / 60 / 92.5 % | $140 | Shopping list. JLCPCB's page: 35 to 92.5 % overall | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $520 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $250 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $1,550 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC02 | Contingency, steps 2 and 3A | - | 10 / 15 / 30 % | $3,040 | Judgement. Small boards with a clear job, not yet drawn. Second and third tries are lines of their own | - |
<!-- /auto -->

**Before any tile is lit here:** laser safety glasses, a closed box, and the reviewer's ruling on faults N1 to N6. **Change course if** the main converter's noise cannot be filtered, or six tiles run too hot.

### Step 3B: main boards on the bench

<!-- auto:stage3B -->
**Purchases: $6,440 / $15,610 / $44,220 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B414 | Hardware keys that hold the signing keys | 2 | $30 / $55 / $100 | $110 | Judgement. Two, so that a lost key does not end the project | - |
| B415 | Spare safety processors for one-time memory trials | 10 | $3.00 / $5.00 / $8.00 | $50 | Judgement. Each identity write is permanent and uses up a chip | - |
| B416 | Maker's trial board for the stimulation output | 1 | $60 / $130 / $250 | $130 | Judgement. Tested into resistors, never on a person | - |
| B508 | Head board, flat and oversize for testing, bare, one spin | 2 | $150 / $350 / $900 | $700 | Judgement. Two flat spins here, two in final form later. No schematic exists | - |
| B509 | Fitting parts to two head boards | 2 | $250 / $600 / $1,500 | $1,200 | Comparable. Fine-pitch processor and two sides; X-ray needed. $51 set-up seen for two sides; no X-ray price found | - |
| B510 | Parts for one head board | 4 | $180 / $300 / $500 | $1,200 | Judgement. Processor $21.44 for one, extract. Storage, isolators and output stages are judged | - |
| B511 | Off-head board, bare, one spin | 2 | $30 / $80 / $200 | $160 | Judgement | - |
| B512 | Fitting parts to two off-head boards | 2 | $150 / $300 / $700 | $600 | Comparable | - |
| B513 | Parts for one off-head board | 3 | $90 / $150 / $260 | $450 | Judgement | - |
| B514 | Wiring node and its flex, bare, one spin | 2 | $60 / $150 / $400 | $300 | Judgement. Node is now 60 x 18 mm, was 60 x 20 | - |
| B515 | Fitting parts to two wiring nodes | 2 | $120 / $250 / $500 | $500 | Comparable | - |
| B516 | Parts for one wiring node | 3 | $30 / $60 / $120 | $180 | Judgement | - |
| B520 | Goggle, nasal, ear-clip and plug boards, bare, one spin | 2 | $120 / $300 / $800 | $600 | Judgement | - |
| B521 | Fitting parts to the accessory boards | 2 | $200 / $450 / $1,100 | $900 | Judgement. 216 tiny goggle LEDs | - |
| B522 | Parts for the accessory boards | 2 | $150 / $400 / $1,400 | $800 | Judgement. No goggle LED, nasal light or nasal sensor is chosen | - |
| B523 | Head cable: two plugs and two sockets, 14 contacts | 2 | $160 / $190 / $300 | $380 | Search extract. Bench and helmet 1. One plug about 29 euros, one socket $43.78. The break-away plug moves to the clothing clip; Safety must review it | - |
| B524 | Head cable: wire, shield, clips and making | 2 | $60 / $150 / $400 | $300 | Judgement | - |
| B530 | Bench meter, 6.5 digits, to log stimulation current | 1 | $745 / $800 / $857 | $800 | Search extract. Siglent SDM3065X at two US sellers | - |
| B570 | Board parcels | 6 | $35 / $60 / $110 | $360 | Comparable. As rows S4 and S7 | - |
| B571 | Distributor parcels | 5 | $0.00 / $10 / $25 | $50 | Comparable. Digi-Key ground $6.99 | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $1,860 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $260 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $1,120 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC03 | Contingency, steps 3B and 3C | - | 10 / 20 / 40 % | $2,600 | Judgement. No schematic, and half of the parts have no choice made. Undrawn designs turn out to need parts that nobody listed | - |
<!-- /auto -->

**Before release:** finished schematics, the independent review of the safety circuits, and real quotes. **Stop or redo if** any safety cut-off fails. Stimulation runs into resistors only.

### Step 3C: helmet 1 built

<!-- auto:stage3C -->
**Purchases: $21,660 / $59,910 / $188,910 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B601 | Module boards, final lot of about 40 sets, bare | 1 | $300 / $650 / $1,600 | $650 | Comparable. One lot serves both helmets: 36 sets and a few spare. Third spin. Fewer than the old 50 but 27 % larger, so the same price | - |
| B602 | Fitting parts to 18 modules | 1 | $250 / $500 / $1,200 | $500 | Comparable. Fewer modules, 18 not 22, but 71 LEDs and more driver parts on each: about as many placements in all | - |
| B603 | LEDs for one module, 35 near-infrared and 36 red | 18 | $126 / $188 / $340 | $3,390 | Comparable. 16 fitted and 2 spare. 45 sets in the whole plan: 1,575 near-infrared and 1,620 red LEDs, before spares for soldering. Price as line B503 | - |
| B604 | Other electronic parts for one module | 18 | $11 / $19 / $34 | $340 | Judgement. From the part list in helmet45/module: eight strings, not six. $2 added 2026-12-31 for the face sensor and its strip, judged. CSD87502Q2 seen at $0.27 for 100; TLV9064 forms at $0.88 to $1.65. The rest is judged. Includes the 70 °C cutoff switch | - |
| B605 | Controller boards, one design, bare rigid-flex, lot of five | 10 | $230 / $560 / $1,700 | $5,600 | Comparable. Seven new outlines, then three corrected. Guides: $180 to $350 a panel, $3 to $5 a square inch for four layers. The seven boxes add up to 56 % more area than the old ones. Five of each, so bare boards for helmet 2 come free | - |
| B606 | Fitting parts to controller boards, one design | 10 | $100 / $220 / $450 | $2,200 | Comparable. Two of each are fitted at once, one for each helmet, because set-up is most of the price | - |
| B607 | Parts for one controller board | 17 | $29 / $52 / $92 | $880 | Judgement. $6 added 2026-12-31 for the face-sensor channels, judged. Seven for each helmet and three spare. 14 analogue areas a helmet, not 12 | - |
| B608 | Socket spring contact | 800 | $0.42 / $0.65 / $1.60 | $520 | Search extract. Sister part $0.418 at 500. Exact part not found in stock. 620 a helmet, 40 spare, and losses | - |
| B609 | Head board in its final form, one spin, bare | 2 | $300 / $700 / $1,800 | $1,400 | Judgement. Two halves with a flex joint. Two spins | - |
| B610 | Fitting parts to final head boards, one spin | 2 | $250 / $600 / $1,500 | $1,200 | Comparable | - |
| B611 | Parts for one head board | 4 | $180 / $300 / $500 | $1,200 | Judgement. Two boards in each spin: helmet 1, helmet 2, and two to test to destruction | - |
| B612 | Off-head, node and EEG boards, third spin, bare and two fitted | 1 | $450 / $1,000 / $2,300 | $1,000 | Comparable. Sum of the first-spin lines, with a little less set-up. One for each helmet. Node and EEG board are 60 x 18 mm | - |
| B613 | Parts for one set of off-head, node and EEG boards | 2 | $310 / $460 / $710 | $920 | Comparable. Sum of the first-spin lines | - |
| B614 | Accessory boards, third spin, bare and two fitted | 1 | $300 / $700 / $1,800 | $700 | Judgement | - |
| B615 | Parts for the accessory boards, second set | 2 | $150 / $400 / $1,400 | $800 | Judgement | - |
| B616 | Printed stand-in shell, with holes, for first assembly | 1 | $150 / $300 / $800 | $300 | Comparable. New shape with lowered temples. A smaller nylon box was listed at 96.60 euros. This shell later takes the splash and drop tests | - |
| B617 | Carbon and foam shell, with its mould | 1 | $1,600 / $4,500 / $12,000 | $4,500 | Comparable. One maker's guide gives $1,600 to $5,000 for a single prototype part with its mould. Ours is larger, with foam, a lowered temple edge and 31 inserts of 23 mm. The mould serves both helmets | - |
| B619 | Mu-metal layer, formed and annealed | 0 | $800 / $2,500 / $8,000 | $0 | Judgement. Left out of the home helmet from 2026-12-31, unless bench test B38 says it is needed (PROGRAM_PLAN.md §8). Price kept in case it returns. New shape, about 1,010 cm2. Makers price by quote only. A buying guide gives $300 to $1,200 for a welded box, which is far easier to make | - |
| B620 | Palladium-coated layer | 1 | $200 / $800 / $3,000 | $800 | Judgement. New shape, about 1,080 cm2. Custom coating. Sample first, row P6 | - |
| B621 | Graphite heat spreader, cover film and insulating film | 1 | $75 / $180 / $470 | $180 | Judgement. New shape, about 1,140 cm2. The insulating film inside the shell had no line before | - |
| B622 | Coils, field sensors and their wiring | 0 | $100 / $300 / $900 | $0 | Judgement. Left out of the home helmet from 2026-12-31, unless bench test B38 says it is needed (PROGRAM_PLAN.md §8). Price kept in case it returns. The field to cancel is not set. Coils are not redrawn on the new shape | - |
| B623 | Heat insert, turned aluminium | 33 | $5.00 / $10 / $20 | $330 | Comparable. 31 and two spare, 23 mm. Price as line B566 | - |
| B624 | Heat post, cap, spring and pad for one module | 18 | $12 / $25 / $60 | $450 | Comparable. 16 and two spare. Price as line B567 | - |
| B625 | Housing for one module: body, plate, two leaves, lip, window | 18 | $22 / $50 / $110 | $900 | Comparable. 16 and two spare. Price as line B568 | - |
| B626 | Blank module | 17 | $8.00 / $18 / $45 | $310 | Comparable. 15 and two spare. Formed from thin sheet, not moulded, with two leaves each that the old count left out | - |
| B627 | Small moulds for lips and windows, and a forming block for blanks | 1 | $180 / $420 / $1,050 | $420 | Judgement. At 45 mm. The forming block is new | - |
| B628 | Socket frame, seven pieces, printed in nylon with glass | 2 | $250 / $500 / $1,200 | $1,000 | Comparable. Two sets: one to find the faults, one to keep. New frame, 187 g on paper, was 240 | - |
| B629 | Titanium screws, edge trim, soft temple edges, foil discs, board screws, cable seal, filter plate, hang insert | 1 | $150 / $300 / $650 | $300 | Judgement. New here: two soft temple edges, 31 plated foil discs, which EMC must review, and 62 screws for the controller boards | - |
| B630 | Fit parts: dial, lace, forehead pad, wings, side pads, strap | 1 | $100 / $250 / $700 | $250 | Judgement. A forehead pad in place of the bridge, if the wearing test agrees. Not drawn; 125 g in all | - |
| B631 | Shell wiring and status lights | 1 | $60 / $150 / $400 | $150 | Judgement | - |
| B632 | EEG net with 11 electrodes | 1 | $300 / $800 / $1,800 | $800 | Comparable. Tries are paid for in stage 2. A finished gel-free cap kit sells at $999.99 | - |
| B633 | Off-head housing, fan, filter, heat plate and clip | 1 | $80 / $200 / $500 | $200 | Judgement | - |
| B634 | Head-board cover, shield lid and probe dock | 1 | $40 / $100 / $300 | $100 | Judgement | - |
| B635 | Goggles: lenses, rims, arms, shades, magnets | 2 | $200 / $500 / $1,500 | $1,000 | Judgement. One set to try and one to keep | - |
| B636 | Ear cups: flat drivers, bone elements, microphones, bodies, arms | 1 | $120 / $300 / $900 | $300 | Comparable. Bone element seen at $10 to $17. No bare flat driver found | - |
| B637 | Nasal probe: tips, Y-piece, stops, sleeves, cable | 2 | $60 / $180 / $500 | $360 | Judgement | - |
| B638 | Ear clip: body, contacts, gel pads, cable | 2 | $50 / $150 / $400 | $300 | Judgement | - |
| B639 | Stimulation pads and leads | 1 | $40 / $120 / $300 | $120 | Judgement | - |
| B646 | Air-opening inserts, coated, with gaskets | 6 | $8.00 / $20 / $50 | $120 | Judgement. 4 and two spare. Bought only if test B40 shows a gain. Cutting the four holes is inside the shell line | - |
| B640 | Accessory plugs and sockets, all ports | 1 | $200 / $450 / $1,000 | $450 | Comparable. From the head-cable connector prices | - |
| B641 | Charger, cables, power bank, case and box items | 1 | $90 / $180 / $350 | $180 | Judgement | - |
| B642 | Glue, tape, film, outside finish, labels and other build supplies | 1 | $130 / $300 / $700 | $300 | Judgement. Outside finish and labels had no line before | - |
| B648 | Heat fallback: front cover, fan, duct and larger caps for helmet 1 | 1 | $0.00 / $900 / $3,500 | $900 | Judgement. Low is nothing: the LED is a clear go | - |
| B643 | Second round for parts that do not fit | 1 | $300 / $800 / $2,500 | $800 | Judgement. The first full assembly has never been checked with real parts | - |
| B644 | Parcels of made parts | 7 | $40 / $80 / $180 | $560 | Comparable. As rows S4 and S7 | - |
| B645 | Distributor parcels | 7 | $0.00 / $10 / $25 | $70 | Comparable | - |
| B647 | Contact spacers, 1.0 mm board, about 75 pieces | 1 | $10 / $25 / $60 | $30 | Comparable. 31 for each helmet and spares, one lot | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $4,980 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD02 | Duty on metal parts made in China | - | 35 / 60 / 92.5 % | $470 | Shopping list. JLCPCB's page: 35 to 92.5 % overall | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $1,730 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $680 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $4,290 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC03 | Contingency, steps 3B and 3C | - | 10 / 20 / 40 % | $9,980 | Judgement. No schematic, and half of the parts have no choice made. Undrawn designs turn out to need parts that nobody listed | - |
<!-- /auto -->

**Before release:** price this step again from the real parts lists. Buy the carbon shell and mu-metal layer only after the parts fit in the printed shell.

### Step 4: helmet 2 built

<!-- auto:stage4 -->
**Purchases: $10,020 / $23,960 / $69,230 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B802 | Fitting parts to 18 modules | 1 | $250 / $500 / $1,200 | $500 | Comparable. A second run, after helmet 1 has shown its faults | - |
| B803 | LEDs for one module, 35 near-infrared and 36 red | 18 | $126 / $188 / $340 | $3,390 | Comparable. 16 fitted and 2 spare. Price as line B503 | - |
| B804 | Other electronic parts for one module | 18 | $10 / $17 / $30 | $310 | Judgement. Price as line B504 | - |
| B808 | Socket spring contact | 800 | $0.42 / $0.65 / $1.60 | $520 | Search extract | - |
| B810 | Fitting parts to two more head boards | 1 | $250 / $600 / $1,500 | $600 | Comparable. Bare boards are left from stage 3C. Gives a spare | - |
| B811 | Parts for one head board | 1 | $180 / $300 / $500 | $300 | Judgement | - |
| B812 | One more off-head, node, EEG and accessory set fitted, from spare bare boards | 1 | $300 / $750 / $1,800 | $750 | Comparable. So that helmet 2 is not built without a spare | - |
| B813 | Parts for one set of off-head, node and EEG boards | 1 | $310 / $460 / $710 | $460 | Comparable | - |
| B815 | Parts for the accessory boards, second set | 1 | $150 / $400 / $1,400 | $400 | Judgement | - |
| B618 | Second shell from the same mould | 1 | $500 / $1,200 / $3,500 | $1,200 | Judgement. New shape, as line B617 | - |
| B819 | Second mu-metal layer, same tooling | 0 | $500 / $1,500 / $5,000 | $0 | Judgement. Left out of the home helmet from 2026-12-31, unless bench test B38 says it is needed (PROGRAM_PLAN.md §8). Price kept in case it returns. New shape, as line B619 | - |
| B820 | Palladium-coated layer | 1 | $150 / $500 / $2,000 | $500 | Judgement. New shape, as line B620 | - |
| B821 | Graphite heat spreader, cover film and insulating film | 1 | $75 / $180 / $470 | $180 | Judgement. New shape, about 1,140 cm2. The insulating film inside the shell had no line before | - |
| B822 | Coils, field sensors and their wiring | 0 | $100 / $300 / $900 | $0 | Judgement. Left out of the home helmet from 2026-12-31, unless bench test B38 says it is needed (PROGRAM_PLAN.md §8). Price kept in case it returns. | - |
| B823 | Heat insert, turned aluminium | 33 | $5.00 / $10 / $20 | $330 | Comparable. 31 and two spare, 23 mm. Price as line B566 | - |
| B824 | Heat post, cap, spring and pad for one module | 18 | $12 / $25 / $60 | $450 | Comparable. 16 and two spare. Price as line B567 | - |
| B825 | Housing for one module: body, plate, two leaves, lip, window | 18 | $22 / $50 / $110 | $900 | Comparable. 16 and two spare. Price as line B568 | - |
| B826 | Blank module | 17 | $8.00 / $18 / $45 | $310 | Comparable. 15 and two spare. Formed from thin sheet, not moulded, with two leaves each that the old count left out | - |
| B828 | Socket frame, seven pieces, printed in nylon with glass | 1 | $250 / $500 / $1,200 | $500 | Comparable. New frame, 187 g on paper, was 240 | - |
| B829 | Titanium screws, edge trim, soft temple edges, foil discs, board screws, cable seal, filter plate, hang insert | 1 | $150 / $300 / $650 | $300 | Judgement. New here: two soft temple edges, 31 plated foil discs, which EMC must review, and 62 screws for the controller boards | - |
| B846 | Air-opening inserts, coated, with gaskets | 6 | $8.00 / $20 / $50 | $120 | Judgement. As line B646 | - |
| B830 | Fit parts: dial, lace, forehead pad, wings, side pads, strap | 1 | $100 / $250 / $700 | $250 | Judgement. A forehead pad in place of the bridge, if the wearing test agrees. Not drawn; 125 g in all | - |
| B831 | Shell wiring and status lights | 1 | $60 / $150 / $400 | $150 | Judgement | - |
| B832 | EEG net with 11 electrodes | 1 | $300 / $800 / $1,800 | $800 | Comparable. As line B253 | - |
| B833 | Off-head housing, fan, filter, heat plate and clip | 1 | $80 / $200 / $500 | $200 | Judgement | - |
| B834 | Head-board cover, shield lid and probe dock | 1 | $40 / $100 / $300 | $100 | Judgement | - |
| B835 | Goggles: lenses, rims, arms, shades, magnets | 1 | $200 / $500 / $1,500 | $500 | Judgement | - |
| B836 | Ear cups: flat drivers, bone elements, microphones, bodies, arms | 1 | $120 / $300 / $900 | $300 | Comparable | - |
| B837 | Nasal probe: tips, Y-piece, stops, sleeves, cable | 1 | $60 / $180 / $500 | $180 | Judgement | - |
| B838 | Ear clip: body, contacts, gel pads, cable | 1 | $50 / $150 / $400 | $150 | Judgement | - |
| B839 | Stimulation pads and leads | 1 | $40 / $120 / $300 | $120 | Judgement | - |
| B840 | Accessory plugs and sockets, all ports | 1 | $200 / $450 / $1,000 | $450 | Comparable | - |
| B841 | Charger, cables, power bank, case and box items | 1 | $90 / $180 / $350 | $180 | Judgement | - |
| B842 | Glue, tape, film, outside finish, labels and other build supplies | 1 | $130 / $300 / $700 | $300 | Judgement. Outside finish and labels had no line before | - |
| B850 | Head cable: two plugs and two sockets, 14 contacts | 1 | $160 / $190 / $300 | $190 | Search extract. One plug about 29 euros, one socket $43.78. The break-away plug moves to the clothing clip; Safety must review it | - |
| B851 | Head cable: wire, shield, clips and making | 1 | $60 / $150 / $400 | $150 | Judgement | - |
| B849 | Heat fallback: the same parts for helmet 2 | 1 | $0.00 / $500 / $1,800 | $500 | Judgement | - |
| B843 | Parts changed because of faults seen in helmet 1 | 1 | $150 / $400 / $1,200 | $400 | Judgement | - |
| B844 | Parcels of made parts | 4 | $40 / $80 / $180 | $320 | Comparable | - |
| B845 | Distributor parcels | 4 | $0.00 / $10 / $25 | $40 | Comparable | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $690 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD02 | Duty on metal parts made in China | - | 35 / 60 / 92.5 % | $470 | Shopping list. JLCPCB's page: 35 to 92.5 % overall | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $980 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $480 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $1,870 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC04 | Contingency, step 4 | - | 5 / 10 / 25 % | $2,180 | Judgement. A repeat of something that has been built once | - |
<!-- /auto -->

**Release it when** helmet 1 works as a whole. You can stop with one helmet and still do most of stage 5, but you would not know how one unit differs from the next.

### Step 5: both helmets tested

<!-- auto:stage5 -->
**Purchases: $6,560 / $17,190 / $40,520 (low / likely / high).** People are not in this table.

| Line | Item | Number | Each, low / likely / high | Likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B701 | Radio-noise and shielding lab, one day | 3 | $1,200 / $2,500 / $4,000 | $7,500 | Search extract. Guides give $1,200 to $2,000 a day at regional labs and $2,000 to $3,500 at full-service ones. Three days: before fixes, after fixes, shielding | - |
| B702 | Eye-safety measurement of a lit tile, goggles and nasal probe | 1 | $800 / $2,500 / $6,000 | $2,500 | Judgement. Labs price by quote. Before anyone wears lit goggles | - |
| B703 | Coordinate measurement of the frame | 1 | $150 / $400 / $900 | $400 | Judgement | - |
| B704 | Calibration of the main meters | 1 | $150 / $350 / $800 | $350 | Judgement. A calibration lab that collects round Puget Sound was found | - |
| B712 | Leakage-current and insulation check by a lab, both helmets | 1 | $500 / $1,500 / $4,000 | $1,500 | Judgement. No price found for so small a job. Before anyone wears a powered helmet | - |
| B705 | Drop and splash set: frame, 16 dummy modules, blanks | 1 | $250 / $600 / $1,500 | $600 | Judgement. Goes in the stand-in shell, so the good helmet is not wrecked | - |
| B706 | Rent an insulation tester and a micro-ohmmeter | 1 | $90 / $200 / $450 | $200 | Search extract. One insulation tester at $28 a day | - |
| B707 | Temperature logger for 16 to 20 module faces | 1 | $150 / $350 / $700 | $350 | Judgement | - |
| B709 | Measuring microphone and ear coupler | 1 | $100 / $250 / $900 | $250 | Judgement | - |
| B710 | Boards and parts broken by fault tests | 1 | $200 / $500 / $1,500 | $500 | Judgement. 37 bench rows inject faults on purpose | - |
| B711 | Electrodes, gel, sleeves and pads for test sessions | 2 | $60 / $150 / $400 | $300 | Judgement | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $230 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $40 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $230 | Search extract. From 1 January 2027 it is 9.4 % in the county's towns and 9.3 % elsewhere. The higher is used, as the conservative choice | - |
| BC05 | Contingency, steps 1A and 5 | - | 5 / 15 / 30 % | $2,240 | Judgement. The kind of work is known. What the answers will lead to is not | - |
<!-- /auto -->

**Nobody wears lit goggles or a powered helmet before** the eye-safety measurement, the leakage check, the cut-off tests and Safety's agreement.

## 7. How duty, tax and contingency are worked out

| Item | Rate used | Source |
|---|---|---|
| Sales tax | 9.4 %, on its own line in every step | From 1 January 2027 the rate is 9.4 % in the county's towns and 9.3 % elsewhere: the Washington Department of Revenue's [notice for Kitsap County](https://dor.wa.gov/sites/default/files/2026-11/Q127_Kitsap_County_LLEP.pdf). **9.4 % is used as the conservative choice.** At 9.3 % the whole plan would cost about $100 less. Seen in search extracts only |
| Tax on shipping | Yes, taxed | Washington taxes delivery charges on taxable goods ([WAC 458-20-110](https://regulations.justia.com/states/washington/title-458/chapter-458-20/section-458-20-110/), search extract). If a seller does not collect it, use tax is due |
| Tax on lab work | Not taxed here | Assumed. Ask an accountant; at most about 1 % of the total |
| Duty on boards from China | 12.5 %, 37.5 %, 50 % | Two trade articles from 2026, which disagree ([Altium](https://resources.altium.com/p/tariff-reset-pcb-workarounds), [NextPCB](https://www.nextpcb.com/blog/pcb-manufacturing-tariffs-2026-china-sourcing)) |
| Duty on metal and plastic parts | 35 to 92.5 %; 20 to 50 % | JLCPCB's page; the second is judgement |
| Carrier area charge | None added | FedEx lists $7.00 for a home in a surcharge area from January 2027 ([list](https://www.fedex.com/content/dam/fedex/us-united-states/services/surcharge_and_fee_changes_2027.pdf)). No source showed whether it applies to this area |

**Contingency follows how finished the design is**

<!-- total:maturity -->
| Step | Contingency: low / likely / high | Why |
| --- | --- | --- |
| 1B, 1C, 1D | 5 / 10 / 20 % | Mostly drawn or listed, but review I found parts missing |
| 2, 3A | 10 / 15 / 30 % | Small boards with a clear job, not yet drawn. Second and third tries are lines of their own |
| 3B, 3C | 10 / 20 / 40 % | No schematic, and half of the parts have no choice made. Undrawn designs turn out to need parts that nobody listed |
| 4 | 5 / 10 / 25 % | A repeat of something that has been built once |
| 1A, 5 | 5 / 15 / 30 % | The kind of work is known. What the answers will lead to is not |
<!-- /total -->

- **What it is for:** items nobody has thought of. It is applied to purchases, people and other costs alike.
- **What it is not for:** second and third tries, and hours that run over. Those have their own lines or their own ranges.
- **It does not cover a change to two bowls.** A fan or better cooling has its own lines, called "Heat fallback".
- **For comparison,** a common engineering scale lets an estimate at the earliest stage miss by as much as −50 % to +100 %, and one a little later by −30 % to +50 % ([copy of AACE 18R-97](https://www.slideshare.net/slideshow/1-cost-estimate-classification-system-aacei-rp/170027940), search extract). The boards here are at the earliest stage.

## 8. What is still missing

<!-- auto:gaps -->
Of the 244 kinds of part fitted to a T1 helmet, **81 have no design and 47 have no part chosen or suggested**: 52 % in all.

| Assembly | Kinds of part | No design | No candidate | Those with no candidate |
|---|---|---|---|---|
| Tile | 23 | 9 | 3 | 1064 nm LED (CH_C); Face temperature sensor; Cap spring of the heat post |
| Socket frame | 6 | 4 | 0 | - |
| Cluster controller | 19 | 3 | 3 | Over-temperature test pulls and tap buffer; Buffer amplifier for the face sensors; Multiplexer for the face sensors |
| Shell | 16 | 9 | 3 | Heat spreader overwrap; Status light (green; Airflow sensor |
| Wiring node | 13 | 4 | 5 | Node to EEG board connector; Return-electrode and guard amplifier; Low-noise EEG regulator; EEG clock; Flex and connector |
| EEG net | 11 | 3 | 1 | Electrode gel tips |
| Head board | 52 | 7 | 9 | Main crystal; Motion sensor; Radio switch and run control; Vibration amplifier; Nasal light driver; Heart-sensor and nasal light-sensor amplifiers; Status light driver; AUX converter; Safety rail regulator |
| Off-head unit | 27 | 8 | 5 | Antenna; Off-head temperature sensor and comparator; Fan connector; Air filter; Room temperature and humidity sensor |
| Fit system | 8 | 5 | 0 | - |
| Goggles | 20 | 8 | 3 | Guard lanyard; Goggle red micro-LED; Goggle near-infrared micro-LED |
| Audio cups | 11 | 6 | 3 | Planar magnetic driver; Bone-conduction element; In-cup microphone |
| Nasal probe | 13 | 5 | 5 | Nasal red emitter; Nasal near-infrared emitter; Nasal photodiode; Nasal reference light; Sleeve reader |
| Ear clip | 8 | 4 | 3 | Ear gel pad; Heart sensor light source; Heart sensor photodiode |
| Stimulation pads | 4 | 2 | 0 | - |
| All accessories | 2 | 0 | 1 | Plug identity memory |
| In the box | 8 | 3 | 3 | USB-C charger; Mesh cleaning brush; Cleaning cloths and humidity card |
| Head cable | 3 | 1 | 0 | - |
<!-- /auto -->

**Also missing, and not visible in that table**

| Gap | Effect on the budget |
|---|---|
| No schematic or parts list for any board | Every board line is a guess |
| No file was sent for a quote. Several test-piece items are still not drawn or chosen (shopping list, order 5) | Step 1D prices are ranges, and it must be drawn again at 45 mm |
| The field to be cancelled has no figure | Coil size and drivers |
| Patient isolation and leakage not decided (`OI-PWRSRC-10`) | Head board size and parts |
| EEG chip supply in doubt (`OI-EEGNET-29`) | A change means a new EEG board |
| Fit parts and goggles have no design | All prices are judgement |
| No test fixtures designed (`OI-SIMFW-10` is the nearest item) | Fixture lines are judgement |
| Two processors have no finished firmware (`OI-FWHUB-55` for the main one) | The hours are in outside-costs.md. Steps 2 to 3C need it working |

This table is from the old parts register. The parts of the 45 mm helmet are in [parts45.md](../design/helmet45/parts/parts45.md), with nine new lines, and each is inside a budget line.

**Shopping-list rows and parts not counted**

<!-- auto:notbought -->
| Shopping-list rows | Item | Why it is not counted |
|---|---|---|
| M3 | Trial shell from JLC3DP | A local print replaces it, B101. The old 40 mm file is out of the cart |
| S4, S5 | Shipping and tariff for the shell and coupon parcel | Replaced by the coupon parcel line and this budget's duty lines |
| L3, L4, L5, N2, N3, N4, N5 | Other near-infrared and red LEDs | Dropped: they miss the limit on paper, or do not change the decision |
| - | 1064 nm LED | 1064 nm was left out of the home range on 2026-12-29 |
| N7, N8 | Precision source meter and spectrometer | Extras of the old full path. A lab does this work, and a second helmet does not need them |
| - | Adapter board between the EEG board and the maker's kits, bare and fitted | Not needed: a ribbon joins our board to the maker's kit (demonstrator/cost.md) |
<!-- /auto -->

## 9. What this budget does not cover

**Delivering helmets to backers is not in any figure above.** These are the sizes I could find. They cannot be added up, because most have no price and the first batch has no size.

| Needed before a backer gets a helmet | Size, where a source exists |
|---|---|
| Moulds | A simple aluminium mould starts at [$1,495](https://www.protolabs.com/resources/design-tips/11-tips-to-reduce-injection-molding-costs/); $3,000 to $12,000 is common for a small part, and large steel moulds pass $100,000. The helmet needs several |
| Engineering from prototype to production | A third to as many hours again ([outside-costs.md](outside-costs.md) section 7) |
| Electrical safety certification | $14,076 to $28,152 from one lab |
| Radio-noise and radio approval | $9,384 to $18,768, and about $1,900 to $20,000 |
| Freedom-to-operate opinion: does it use someone else's patent? | At least $10,000, and $20,000 to $30,000 is not unusual ([lawyer's article](https://ipwatchdog.com/2015/06/27/freedom-to-operate-knowing-if-you-will-likely-infringe-a-patent/), 2015) |
| First batch, stock, packing, post, returns, warranty, product insurance | No price found |
| Platform and card fees | About 8 % of money collected, and 5 % of pledges fail |
| Eye-safety report, skin-contact tests, quality system, approvals outside the United States | No price found |

**A Food and Drug Administration (FDA) clearance for the stimulating helmet is outside this budget, and could dwarf it.** If counsel says that T1 is a medical device:

| Item | Size |
|---|---|
| Bringing a low-to-moderate-risk device to market by the 510(k) route | About **$31 million on average**, of which $24 million was linked to FDA. A survey of about 200 companies, paid for by industry groups, from 2010 ([report](https://www.mddionline.com/regulatory-quality/how-much-does-a-510-k-device-cost-about-24-million), search extract). A small firm with a simple device can spend far less; I found no good figure |
| FDA fees | $28,653 for a 510(k), or $7,163 for a small business; $8,465 a year to register (2027) |
| An early feasibility study | $300,000 to $1.5 million |

**Also left out**

| Not included | Why |
|---|---|
| Your own time | Counted in hours, not money ([outside-costs.md](outside-costs.md) section 3) |
| Claude's use | An open figure, taken as your existing subscription. See outside-costs.md section 5 |
| Phone or computer for the app | Assumed that you have one |
| T2 (Pro) parts, the support arm, 1064 nm modules, vibration pad | Left out by decision, or not in the standard fit |
| Light slices, a second module shape, more than 16 modules a helmet, modules at the sides and back, a laser applicator | Not in the design. Rough sizes in [budget-change.md](budget-change.md) section 5 |
| Interest on borrowed money, and gaps while the next round is raised | Unknown |

## 10. How firm this is

<!-- total:sourced -->
| Share of the likely cost with a source | Before | Now |
| --- | --- | --- |
| Counting people as sourced when their hourly rate has a source | 46 % | **86 %** |
| The strict count: people never count, because every number of hours is judged | 12 % | **23 %** |
<!-- /total -->

- **Most of the rise comes from people's rates.** New searches gave prices for electronics, firmware, radio-noise and bench work that were guesses before. The hours are as uncertain as they were.
- **No quote exists,** and no web page could be opened in either session. Every outside price is a search extract.

<!-- auto:basis -->
Purchases only, before duty, tax and contingency.

| Basis | Meaning | Lines | Likely | Share | Share before the rebuild |
|---|---|---|---|---|---|
| Shopping list | Copied from the shopping list, where most are search extracts or estimates | 21 | $9,770 | 8 % | 17 % |
| Search extract | A price or range for the same thing, seen in a search result | 19 | $14,770 | 13 % | 15 % |
| Comparable | Worked out from a similar thing with a price | 59 | $51,210 | 44 % | 26 % |
| Judgement | No price found. A guess with a wide range | 97 | $41,010 | 35 % | 41 % |
<!-- /auto -->

- **Steps 1B and 1D are the firmest.** Step 1C rests on one unknown lab price. Step 3C is the softest.
- **The likely figure is more often too low than too high** for work like this, because forgotten items only add.
- **From the second search:** [radio-noise lab day](https://markready.io/learn/how-to-choose-emc-test-lab), [carbon prototype part](https://www.supreemcarbon.com/article/dry-carbon-parts-cost-breakdown.html), [mu-metal box](https://electronics.alibaba.com/buyingguides/mu-metal-shielding-enclosure-guide), [EEG chip kit](https://azcus.digikey.com/en/products/detail/texas-instruments/ADS1299EEGFE-PDK/3661882), [gel-free EEG cap kit](https://shop.openbci.com/collections/all/eeg), [LED measurement per sample](https://instacertify.com/resources/blogs/lm79-80-testing-complete-guide-led-photometric-lumen) and [a higher figure](https://huo2huo.com/en/buyer-guides/led-supplier-verification), [rigid-flex set-up](https://atlaspcb.com/blog/rigid-flex-pcb-cost-2026-optimization-guide). No price was found for a one-off IEC 62471 test, a study insurance premium or a formed mu-metal bowl.
- **From the third search, 2026-12-30:** [rigid-flex by the square inch](https://www.bestfpc.com/news/the-ultimate-guide-to-flex-pcb-pricing-in-2026.html), [red LED at 50](https://www.xonelec.com/mpn/cree/xplaprls000000h01), [transistor pair](https://punchouttest.digikey.com.mx/en/products/detail/texas-instruments/CSD87502Q2/5808206), [four-in-one amplifier](https://www.lcsc.com/product-image/C2868958.html). The near-infrared LED prices were found again, unchanged. No price was found for the red LED above 50 pieces.
- **Prices found in search:** [ADS1299](https://www.digikey.com.br/en/products/detail/texas-instruments/ADS1299IPAG/3675170), [STM32N657](https://www.digikey.com.br/en/products/detail/stmicroelectronics/STM32N657X0H3Q/25675974), [STM32N6570-DK](https://azcus.digikey.com/en/products/detail/stmicroelectronics/STM32N6570-DK/25724059), [near-infrared LED, S810 version](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-10-IRD-B130H-S810/14318420), [spring contact, sister part](https://www.arrow.com/en/products/0921-0-15-20-76-14-11-0/mill-max), [14-contact socket](https://www.digikey.com.mx/en/products/detail/odu/K11M07-P14LCC0-3970/8133713), [rigid-flex guide](https://atlaspcb.com/blog/rigid-flex-pcb-cost-breakdown-pricing-optimization-2026), [assembly fees](https://jlcpcb.com/help/article/pcb-assembly-price), [logic analyser](https://www.saleae.com/products/logic-8), [bench meter](https://transcat.com/siglent-sdm3065x-6-half-digit-dual-display-multimeter), [electronic load](https://www.arrow.com/en/manufacturers/rigol-technologies-inc/test-and-measurement/electrical-and-electronic-test-equipment), [thermal camera](https://topdon.us/products/tc001), [electrode rings](https://mitsar-eeg.com/?p=5009), [bone element](https://parts-express.com/Dayton-Audio-BCE-1-22-x-14mm-Bone-Conducting-Exciter-240-614), [lab day rate](https://www.mvg-world.com/upload/media/resources_document/0001/01/2d3621fdd3329fc4d3b4a60226239edb3448baad.pdf).

**Corrected from** [I-purchase-changes.md](../design/review/I-purchase-changes.md), 2026-12-26. Its new rows are in the shopping list, and their prices are my estimates.

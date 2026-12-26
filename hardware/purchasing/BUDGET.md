# Prototype budget: from today to one tested T1 helmet

**Status:** Working draft, 2026-12-26. Nothing has been ordered. Not a controlled document.

**Scope:** Everything to buy from today until one T1 (Home) prototype helmet has been built and tested, if you own no lab gear.

**These are prototype purchase prices only.** They say nothing about product cost or retail price. Do not divide them by the number of helmets. Product cost is in `NP-COST-001`, and nothing here changes it.

**Files:** [budget.csv](budget.csv) holds every line. [budget.ts](budget.ts) builds the tables and the chart from it. `bun hardware/purchasing/budget.ts --check` confirms that they agree, that no shopping-list row is counted twice, and that every fitted part has a line. It builds on [SHOPPING-LIST.md](SHOPPING-LIST.md) and does not replace it. Run it again after a change to the shopping list, the parts register or the bench matrix.

**Prices:** United States dollars, delivered to Kitsap County, Washington, with duty, sales tax and contingency.

## 1. One-page summary

<!-- auto:headline -->
**Recommended budget: $102,500, from $43,100 to $264,600.** Every price being low, or every price being high, at once is unlikely. If prices miss separately, expect about $91,000 to $132,000.

Likely cost of the cheapest path: **$37,500**. Of the full path: **$152,800**.
<!-- /auto -->

<!-- auto:paths -->
| Path | What you get | Low | Likely | High |
|---|---|---|---|---|
| Cheapest | Bench system: printed shell, six lit tiles, main boards, one EEG net. **Not a complete helmet** | $16,900 | $37,500 | $87,600 |
| Recommended | One complete helmet with 20 tiles, spares, and a printed second shell for rough tests | $43,100 | $102,500 | $264,600 |
| Full | Two complete helmets, one more spin of the hard boards, more owned gear | $64,200 | $152,800 | $398,500 |
<!-- /auto -->

**Do not release it all at once.** Each stage pays for one decision, and you can stop after any of them.

![Likely spending by stage, with low to high ranges](budget-by-stage.svg)

<!-- auto:gates -->
| Stage | Decision it pays for | Low | Likely | High | Likely, all stages so far |
|---|---|---|---|---|---|
| 1. Weight test | Can people wear 2 kg? | $120 | $210 | $380 | $210 |
| 2. LED lab result | Is the near-infrared LED efficient enough to need no fan? | $1,380 | $3,430 | $7,100 | $3,630 |
| 3. Three-socket test piece | One shell, or back to two bowls? | $2,830 | $5,880 | $10,980 | $9,520 |
| 4. Electronics start | Can the main processor's converter be used near the EEG? | $2,650 | $3,890 | $6,000 | $13,400 |
| 5. Board bring-up | Do the boards, the safety cut-offs and six lit tiles work on the bench? | $11,250 | $23,360 | $51,820 | $36,760 |
| 6. First full helmet built | Does it go together, and do all parts work at once? | $20,220 | $53,590 | $156,610 | $90,350 |
| 7. Helmet tested | Is it safe and good enough to go on? | $4,610 | $12,130 | $31,680 | $102,490 |
| **Total** | | $43,070 | $102,490 | $264,580 | $102,490 |
<!-- /auto -->

- **The first three stages answer the questions most likely to stop or change the design**, for under a tenth of the likely total. Stage 4 can run beside stage 3.
- **Do not release stages 5 to 7 on these figures.** No schematic exists, so they are guesses with wide ranges. Price them again when the parts lists are done.
- **About half the parts have no design or no choice made.** That is the main reason the total can still move (section 8).
- **People's time, engineers, approvals and moulds are not included** (section 9). They may well cost more than everything here.

**Where the money goes, recommended path**

<!-- auto:categories -->
| Category | Low | Likely | High | Share of likely |
|---|---|---|---|---|
| Components and LEDs | $6,350 | $10,030 | $19,100 | 10 % |
| Circuit boards | $6,030 | $13,590 | $34,510 | 13 % |
| Helmet parts | $8,040 | $19,260 | $50,110 | 19 % |
| Accessories | $1,070 | $2,710 | $7,350 | 3 % |
| Lab gear | $6,750 | $10,250 | $16,330 | 10 % |
| Development tools | $970 | $1,400 | $2,180 | 1 % |
| Fixtures and tester | $930 | $2,250 | $5,710 | 2 % |
| Outside labs | $4,500 | $10,800 | $23,300 | 11 % |
| Shipping, duty and tax | $4,800 | $16,140 | $47,380 | 16 % |
| Contingency | $3,610 | $16,070 | $58,600 | 16 % |
| **Total** | $43,070 | $102,490 | $264,580 | 100 % |
<!-- /auto -->

## 2. The three paths

<!-- auto:compare -->
| Stage | Cheapest: low to high | Cheapest, likely | Recommended, likely | Full, likely | Full: low to high |
|---|---|---|---|---|---|
| 1. Weight test | $120 to $380 | $210 | $210 | $210 | $120 to $380 |
| 2. LED lab result | $850 to $4,230 | $2,000 | $3,430 | $3,430 | $1,380 to $7,100 |
| 3. Three-socket test piece | $2,560 to $8,150 | $4,890 | $5,880 | $5,880 | $2,830 to $10,980 |
| 4. Electronics start | $2,200 to $4,650 | $3,130 | $3,890 | $4,340 | $2,870 to $6,900 |
| 5. Board bring-up | $6,630 to $35,170 | $14,980 | $23,360 | $29,330 | $14,870 to $63,040 |
| 6. First full helmet built | $3,970 to $30,340 | $10,660 | $53,590 | $92,480 | $35,270 to $267,480 |
| 7. Helmet tested | $600 to $4,660 | $1,630 | $12,130 | $17,130 | $6,890 to $42,650 |
| **Total** | $16,930 to $87,570 | $37,490 | $102,490 | $152,790 | $64,220 to $398,540 |
<!-- /auto -->

| Path | What it answers | What it leaves open |
|---|---|---|
| Cheapest | Weight, LEDs, catch and seal, heat of the six worst tiles, safety cut-offs, converter noise on the bench | EEG noise inside the real shield, goggles, sound, nasal light, ear clip, field cancellation, and the whole helmet working at once. **It does not give a working T1 helmet** |
| **Recommended** | All of the above, and one complete helmet | How far one helmet differs from the next |
| Full | The same with a second complete helmet | Little more. It mostly saves time if one helmet is damaged |

**How many tries are budgeted**

| Item | Cheapest | Recommended | Full | Why |
|---|---|---|---|---|
| Head board | 2 | 3 | 4 | Hardest board: fine-pitch processor, isolation, every safety line. First on a large flat board for easy probing, then in its real shape, then one correction |
| Controller boards | One design, then a second | One design first, then all seven | As recommended, plus one more round of all seven | All seven share one circuit but have different outlines. Prove the circuit on one before paying for seven |
| Tile, node, EEG, off-head boards | 1 | 2 | 3 | The first shows faults, the second goes in the helmet |
| Goggle, nasal and ear-clip boards | 0 | 2 | 3 | The same |
| Test piece, socket frame | 1 | 2 | 2 and 3 | Leaves, lips and thin walls have never been made |

These counts are judgement. No design history exists to base them on.

## 3. One helmet or two?

**One complete helmet, not two.** Buy a printed second shell and a set of dummy tiles for the rough tests. Board makers' smallest order is about five, so spare bare boards come at almost no cost. The budget fits parts to two or three of each main board.

| Bench rows | What they do to a unit | Covered by |
|---|---|---|
| B28, H11 drop | May wreck it | Printed shell, frame and dummy tiles. This does **not** prove the carbon shell |
| B24, H11 splash | Wets the inside | The same |
| A15, B34 peel; B1, B25, B29, B36, F20, F26 to F29, H2 wear and pull | Uses parts up | Test piece and spare parts |
| D3, H9 over-voltage and shorts; E3 to E11 cut-offs with faults put in | May burn a board | Spare head and off-head boards on the bench |
| B14, B32, B33, H7, H10 noise and heat | Ties up the good helmet for days | The good helmet, one after another |

A second helmet is worth it only if two teams test at once, or if the results must show how much one unit differs from the next.

## 4. The five numbers that move the total most

<!-- auto:swing -->
| Rank | Item | Low | Likely | High | Spread | Free enquiry that would firm it |
|---|---|---|---|---|---|---|
| 1 | **Outside labs** | $3,100 | $7,250 | $15,700 | $12,600 | Ask Element or CKC in Bothell for a day rate, and two light labs for IEC 62471 on a prototype |
| 2 | **Accessories** | $1,900 | $4,780 | $13,500 | $11,600 | Ask one maker each for a flat headphone driver pair and for goggle LEDs. No part exists on paper yet |
| 3 | **Controller boards** | $2,240 | $4,960 | $13,200 | $10,960 | Ask two board makers for a 4-layer rigid-flex board of 118 × 131 mm, five pieces, and for all seven on one panel |
| 4 | **Carbon shell** | $1,500 | $4,000 | $12,000 | $10,500 | Send a sketch to two or three composite shops in western Washington and ask for one shell, mould included |
| 5 | **Head board** | $2,400 | $5,050 | $11,500 | $9,100 | Ask for an assembly price for one board with a 264-ball processor, two sides, five pieces |
| 6 | Mu-metal layer | $800 | $2,500 | $8,000 | $7,200 | Ask Magnetic Shield and MuShield for one formed, annealed bowl |
| 7 | LED lab | $1,300 | $3,300 | $7,000 | $5,700 | Question 11 of the shopping list, to three labs |
| 8 | Tile LEDs | $2,790 | $4,140 | $7,620 | $4,830 | The Luminus question in the shopping list, with prices at 15, 700 and 1,000 |
<!-- /auto -->

Figures are for the recommended path, before duty, tax and contingency. Every enquiry is free, needs no order, and can be made with a sketch and no project details. **I have sent none.** Accessories come second because nothing about them is designed, so a parts list would help more than a quote.

## 5. Lab gear: buy, rent or send out

<!-- auto:uses -->
Counted from the 139 T1 rows of [bench-matrix.csv](../design/test/bench-matrix.csv).

| Gear | Rows that need it | Choice | Why |
|---|---|---|---|
| Oscilloscope | 44 | Buy | Used at every stage from 4 on |
| Light sensor, sphere or photodiode | 21 | Buy a small kit; lab makes the references | Too many uses to send out. Not needed for the LED test itself |
| Force gauge | 13 | Buy | First needed for the test piece |
| Thermocouples | 11 | Buy | Cheap |
| Current logger | 5 | Buy one bench meter | Rental saves about $500 only if all stimulation tests fit in one week |
| Logic analyser or programmer | 5 | Buy | Also finds faults in bring-up, which the matrix does not count |
| Break-out boards | 5 | Make | Own design |
| Precision or current source | 4 | Buy a signal generator and make a divider | - |
| Electronic load | 4 | Buy | Four uses, and the 24 V converter needs many trials |
| Reference magnetometer, field coil | 4 | Buy a small sensor; lab for shielding | - |
| Micro-ohmmeter | 3 | Rent | Do all uses in one week |
| Insulation or high-ohm meter | 3 | Rent | $28 a day seen; buying a 5 kV one is $1,400 or more |
| Current probe | 2 | Rent if quoted under about $200, else buy | Also used in the converter noise test |
| Thermal camera | 2 | Buy a phone one | Finds board faults too |
| Temperature chamber | 2 | Leave out | Factory test, not needed for one prototype |
| Spectrometer, radio tester, measuring machine, drop camera | 7 | Outside lab, or leave out | One or two uses each |
<!-- /auto -->

- **This changes one piece of earlier advice.** The shopping list says not to buy the light kit (G1 to G4). That holds for the LED test in stage 2. But light is measured in many later tests, on every tile, the goggles and the nasal probe. So this budget buys the kit in stage 5, after the LED has passed. A lab measures two tiles, and the kit compares the rest with them.
- **Buy the safety glasses before lighting any near-infrared LED at home,** on every path.
- **Ask for four channels when buying the oscilloscope.** The cut-off tests watch several lines at once.
- **Gear bought is counted once,** in the first stage that needs it.

### Help near Kitsap County, Washington

All from search results. None was contacted, and each needs a quote or a check.

| Need | Candidate | What was seen |
|---|---|---|
| Trial shell, 222 × 176 × 150.5 mm, 228 cm³, PETG | Puget Sound Lab, Emrld Labs, Aklipi 3D (Tacoma and Seattle), Print Fusion | No current price. An old peer listing at $0.25 a cm³ gives about $57. Ask each if its printer takes the full size |
| Printer, laser cutter, electronics bench | [Bainbridge Artisan Resource Network](https://bainbridgebarn.org/studios/techlab), in the county | 3D printing, laser cutting and circuitry. $45 a month, or $20 a day for non-members. Tool list not confirmed |
| The same | Seattle Makers; FabLab Tacoma | $125 a month each. The Seattle one was said to include $120 of machine time |
| Radio-noise and shielding lab | [Element](https://www.element.com/locations/the-americas/seattle-bothell-120th) and CKC Laboratories, both in Bothell | Element has a 3 m chamber and is on an FDA list of accredited labs. No day rate |
| Meter calibration | [SIMCO](https://www.simco.com/service-area/seattle-area/bothell/) | Collects and returns round Puget Sound. No price |
| Gear rental | Transcat and others, by post | Weekly and monthly terms. No local rental counter was found |
| Carbon shell | Performance Composites; Protech Composites, in Vancouver, Washington; the University of Washington's mechanical workshops | The university listed about $53 an hour for outside users in 2019. Whether any takes a one-off is not known |

- **Print the trial shell locally.** It saves the import duty and the bulky parcel. Order 3 of the shopping list then holds only the coupon boards.
- **Compare postage with a trip.** A trip across Puget Sound costs a ferry fare or a bridge toll. One [search result](https://www.fox13seattle.com/news/wa-ferry-rate-increase-2025) gave $16.05 for a small car and $11.35 for a passenger's round trip. No bridge toll was found. Ask the printer to post the shell.

## 6. Each stage, line by line

Three numbers in a cell are for the cheapest, recommended and full paths, or for low, likely and high, as the heading says.

### Stage 1: weight test

<!-- auto:stage1 -->
**Stage total: $120 / $210 / $380 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B101 | Trial shell printed near home, PETG, 228 cm3 | 1 / 1 / 1 | $57 / $100 / $200 | $100 | Comparable. Low is an old peer listing at $0.25 a cm3. Ask three local printers. Takes the place of M3 | - |
| B102 | Postage for the shell, or one trip to fetch it | 1 / 1 / 1 | $12 / $25 / $45 | $30 | Judgement. A small-car ferry fare of $16.05 a crossing was seen in a search extract, so postage may be cheaper | - |
| B103 | Ballast weights, foam discs and strapping | 1 / 1 / 1 | $33 / $46 / $61 | $50 | Shopping list | W1, W2 |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $20 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC01 | Contingency, stages 1 to 4 | - | 5 / 10 / 15 % | $20 | Judgement. Most of these parts are listed and drawn | - |
<!-- /auto -->

**Stop here if** most people cannot wear 2 kg. Agree consent and a stopping rule first. A printed shell with ballast tests weight and balance, not comfort against real tiles.

### Stage 2: LED lab result

<!-- auto:stage2 -->
**Stage total: $1,380 / $3,430 / $7,100 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B201 | LEDs for the bench test, five types | 1 / 1 / 1 | $134 / $169 / $212 | $170 | Shopping list. 15 of each: 10 to test, 2 spare, 3 for soldering losses | L1, L2, L3, L4, L5 |
| B202 | Shipping and tariff for the LEDs | 1 / 1 / 1 | $0.00 / $46 / $102 | $50 | Shopping list | S1, S2, S3 |
| B203 | LED coupon panels and stencil | 1 / 1 / 1 | $33 / $64 / $102 | $60 | Shopping list. Layout not drawn. Its duty is in this budget's own duty lines, not S5 | M1, M2 |
| B204 | Shipping for the coupon parcel alone | 1 / 1 / 1 | $20 / $35 / $60 | $40 | Judgement. Shell now made locally, so S4 no longer fits | - |
| B205 | Fitting the LEDs to the coupons | 1 / 1 / 1 | $100 / $250 / $600 | $250 | Judgement. No quote. Ask the coupon maker first | - |
| B206 | Lab measures 4 coupons | 1 / 0 / 0 | $500 / $1,200 / $2,500 | $0 | Judgement. Range from section 6 of the shopping list | - |
| B207 | Lab measures 12 coupons | 0 / 1 / 1 | $1,000 / $2,500 / $5,000 | $2,500 | Shopping list. No lab publishes a price | N6 |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $50 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC01 | Contingency, stages 1 to 4 | - | 5 / 10 / 15 % | $310 | Judgement. Most of these parts are listed and drawn | - |
<!-- /auto -->

**Change course if** the lab finds under 47 % light per watt. The fan fallback then opens, and tiles, structure and head weight are redone before more is spent.

### Stage 3: three-socket test piece

<!-- auto:stage3 -->
**Stage total: $2,830 / $5,880 / $10,980 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B301 | Three-socket test piece, made parts, with shipping and tariff | 1 / 1 / 1 | $827 / $1,735 / $2,930 | $1,740 | Shopping list. Sizes settled 2026-12-26. Waits only for the purchase hold | T1, T2, T3, T4, T5, T6, T7, T8, T9, S7, S8 |
| B302 | Small parts for the test piece, with shipping | 1 / 1 / 1 | $814 / $1,311 / $1,916 | $1,310 | Shopping list. The cap spring has a specification but no maker | P1, P2, P3, P4, P5, P6, P7, P8, P9, P10, P11, P12, P13, P14, S9 |
| B303 | Second round of test-piece parts | 0 / 1 / 1 | $200 / $600 / $1,500 | $600 | Judgement. Leaves, lips and pockets are the parts most likely to need a second try | - |
| B304 | Bench power supply and two multimeters, with shipping | 1 / 1 / 1 | $395 / $531 / $698 | $530 | Shopping list. Used again at every later stage | G5, G6, S10 |
| B305 | Force gauge, caliper, dial gauge and height gauge | 1 / 1 / 1 | $115 / $363 / $665 | $360 | Shopping list | Q6, Q7 |
| B306 | Four-channel thermocouple meter | 1 / 1 / 1 | $37 / $43 / $50 | $40 | Shopping list | W4, S6 |
| B307 | Thermal grease | 1 / 1 / 1 | $7.00 / $11 / $16 | $10 | Shopping list | L8 |
| B308 | Splash and swap test rig, home made | 1 / 1 / 1 | $30 / $70 / $200 | $70 | Judgement. Also serves the helmet splash test | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $230 | Judgement | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $460 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC01 | Contingency, stages 1 to 4 | - | 5 / 10 / 15 % | $530 | Judgement. Most of these parts are listed and drawn | - |
<!-- /auto -->

**Change course if** the catch, splash or heat test fails. The fallback is two bowls, at about 2.85 kg. Many sizes in stages 5 and 6 would change.

### Stage 4: electronics start

<!-- auto:stage4 -->
**Stage total: $2,650 / $3,890 / $6,000 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B401 | Processor and reader boards for the noise test | 1 / 1 / 1 | $217 / $232 / $251 | $230 | Shopping list | A1, A2 |
| B402 | Cables, breadboard, resistors and solder paste | 1 / 1 / 1 | $59 / $85 / $117 | $90 | Shopping list | C1, C2, C3, C4, L7 |
| B403 | Oscilloscope with short-spring probe | 1 / 1 / 1 | $350 / $418 / $500 | $420 | Shopping list. Choose four channels. A 70 MHz four-channel model was seen at $439, below the 100 MHz wanted; a 100 MHz one at $528 to $587 | Q1 |
| B404 | Current probe | 1 / 1 / 1 | $600 / $633 / $673 | $630 | Shopping list. Purchase price. Rent only if a quote is under about a third of it | Q2 |
| B405 | Pocket spectrum analyser and loop | 1 / 1 / 1 | $140 / $239 / $360 | $240 | Shopping list | Q3 |
| B406 | Soldering station, magnifier, solder and flux, with shipping | 1 / 1 / 1 | $145 / $251 / $380 | $250 | Shopping list | Q4, Q5, Q8 |
| B407 | Static-safe mat, hand tools, small vice | 1 / 1 / 1 | $100 / $200 / $400 | $200 | Judgement | - |
| B408 | Debug probe, STLINK-V3SET | 1 / 2 / 2 | $36 / $43 / $50 | $90 | Search extract. Two US figures seen on Digi-Key pages | - |
| B409 | Safety-processor board, NUCLEO-G071RB | 1 / 2 / 2 | $27 / $28 / $36 | $60 | Search extract. TME, 27.56 dollars | - |
| B410 | Radio-processor board, NUCLEO-WBA55CG | 1 / 1 / 2 | $55 / $65 / $80 | $70 | Search extract. About 55 euros and 48 to 59 pounds seen; no US price | - |
| B411 | Main-processor kit with memory and storage, STM32N6570-DK | 0 / 1 / 1 | $174 / $183 / $234 | $180 | Search extract. Avnet, Digi-Key and Future. Lets the firmware port start before our board exists | - |
| B412 | Tile-processor programmer | 1 / 1 / 1 | $25 / $40 / $90 | $40 | Judgement | - |
| B413 | Maker's trial boards: USB power, 24 V boost, USB isolator, stimulation output | 2 / 4 / 6 | $60 / $130 / $250 | $520 | Judgement. Tries the riskiest circuits before our own boards | - |
| B414 | Hardware keys that hold the signing keys | 1 / 2 / 2 | $30 / $55 / $100 | $110 | Judgement. Two, so that a lost key does not end the project | - |
| B415 | Spare safety processors for one-time memory trials | 3 / 5 / 10 | $3.00 / $5.00 / $8.00 | $30 | Judgement. Each identity write is permanent and uses up a chip | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $90 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $300 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC01 | Contingency, stages 1 to 4 | - | 5 / 10 / 15 % | $350 | Judgement. Most of these parts are listed and drawn | - |
<!-- /auto -->

This stage covers the noise test in `NP-EMC-SMPS-001` up to the steps that need the EEG board, which comes in stage 5. **Change course if** the converter's noise cannot be filtered.

### Stage 5: board bring-up

<!-- auto:stage5 -->
**Stage total: $11,250 / $23,360 / $51,820 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B501 | Tile light and driver boards, first lot, bare | 1 / 1 / 1 | $100 / $250 / $700 | $250 | Comparable. Basic flexible boards from $25 for 5 on the maker's page; ours need thick copper | - |
| B502 | Fitting parts to six tiles | 1 / 1 / 1 | $120 / $250 / $600 | $250 | Comparable. Set-up $51 for two sides on JLCPCB's page, plus stencil, feeders and hand work | - |
| B503 | LEDs for one tile, 28 near-infrared and 24 red | 6 / 6 / 6 | $93 / $138 / $254 | $830 | Comparable. 168 near-infrared and 144 red LEDs in all. Near-infrared $2.05 to $6.00, likely $2.70; red $1.50 to $3.60, likely $2.60. Extract for the S810 version: $2.32 at 100, $2.05 at 500 | - |
| B504 | Other electronic parts for one tile | 6 / 6 / 6 | $8.00 / $14 / $25 | $80 | Judgement. Includes the 70 °C cutoff switch | - |
| B505 | Controller board, first design only, bare rigid-flex, lot of five | 1 / 1 / 2 | $180 / $400 / $1,200 | $400 | Search extract. Three published guides: $180 to $350 a panel, $250 to $400 for five, $600 to $1,200 for up to ten | - |
| B506 | Fitting parts to two controller boards | 1 / 1 / 2 | $100 / $220 / $450 | $220 | Comparable. As the tiles | - |
| B507 | Parts for one controller board | 2 / 2 / 4 | $25 / $45 / $80 | $90 | Judgement | - |
| B508 | Head board, spin 1, flat and oversize for testing, bare | 1 / 1 / 1 | $150 / $350 / $900 | $350 | Judgement. No schematic. Flat board, so no flex joint yet | - |
| B509 | Fitting parts to two head boards | 1 / 1 / 1 | $250 / $600 / $1,500 | $600 | Comparable. Fine-pitch processor and two sides; X-ray needed | - |
| B510 | Parts for one head board | 2 / 2 / 2 | $180 / $300 / $500 | $600 | Judgement. Processor $21.44 for one, extract. Storage, isolators and output stages are judged | - |
| B511 | Off-head board, spin 1, bare | 1 / 1 / 1 | $30 / $80 / $200 | $80 | Judgement | - |
| B512 | Fitting parts to two off-head boards | 1 / 1 / 1 | $150 / $300 / $700 | $300 | Comparable | - |
| B513 | Parts for one off-head board | 2 / 2 / 2 | $90 / $150 / $260 | $300 | Judgement | - |
| B514 | Wiring node and its flex, spin 1, bare | 1 / 1 / 1 | $60 / $150 / $400 | $150 | Judgement | - |
| B515 | Fitting parts to two wiring nodes | 1 / 1 / 1 | $120 / $250 / $500 | $250 | Comparable | - |
| B516 | Parts for one wiring node | 2 / 2 / 2 | $30 / $60 / $120 | $120 | Judgement | - |
| B517 | EEG amplifier board, spin 1, bare | 1 / 1 / 1 | $30 / $60 / $150 | $60 | Judgement. Row N1 of the shopping list | N1 |
| B518 | Fitting parts to two EEG boards | 1 / 1 / 1 | $120 / $250 / $500 | $250 | Comparable | - |
| B519 | Parts for one EEG board, two ADS1299 | 2 / 2 / 2 | $190 / $250 / $330 | $500 | Search extract. ADS1299 seen at $92.16 for one and $76.94 for ten | - |
| B520 | Goggle, nasal, ear-clip and plug boards, spin 1, bare | 0 / 1 / 1 | $120 / $300 / $800 | $300 | Judgement | - |
| B521 | Fitting parts to the accessory boards | 0 / 1 / 1 | $200 / $450 / $1,100 | $450 | Judgement. 216 tiny goggle LEDs | - |
| B522 | Parts for the accessory boards | 0 / 1 / 1 | $150 / $400 / $1,400 | $400 | Judgement. No goggle LED, nasal light or nasal sensor is chosen | - |
| B523 | Head cable: two plugs and two sockets, 14 contacts | 1 / 1 / 2 | $160 / $190 / $300 | $190 | Search extract. One plug about 29 euros, one socket $43.78 | - |
| B524 | Head cable: wire, shield, clips and making | 1 / 1 / 2 | $60 / $150 / $400 | $150 | Judgement | - |
| B525 | Signal generator and leads | 1 / 1 / 1 | $344 / $419 / $510 | $420 | Shopping list. Makes the small EEG test signals through a divider | E1, E2 |
| B526 | EEG rings, sponge, gel and saline, with shipping | 1 / 1 / 1 | $170 / $323 / $510 | $320 | Shopping list. First wet trials | E3, E4, S11 |
| B527 | Logic analyser, eight channels | 1 / 1 / 1 | $150 / $499 / $549 | $500 | Search extract. Saleae Logic 8 at $499; low is judged for another make | - |
| B528 | Electronic load | 1 / 1 / 1 | $150 / $350 / $499 | $350 | Search extract. Rigol DL3021 at $499; low is judged | - |
| B529 | Second bench power supply | 0 / 1 / 1 | $285 / $300 / $328 | $300 | Comparable. Same as G5. Head and off-head units are tested together | - |
| B530 | Bench meter, 6.5 digits, to log stimulation current | 0 / 1 / 1 | $745 / $800 / $857 | $800 | Search extract. Siglent SDM3065X at two US sellers | - |
| B531 | The same meter, rented | 1 / 0 / 0 | $150 / $300 / $600 | $0 | Judgement | - |
| B532 | Phone thermal camera | 0 / 1 / 1 | $199 / $220 / $289 | $220 | Search extract. Topdon TC001, several sellers | - |
| B533 | Hot-air and hot-plate rework | 0 / 1 / 1 | $150 / $300 / $700 | $300 | Judgement | - |
| B534 | USB power analyser | 1 / 1 / 1 | $40 / $80 / $200 | $80 | Judgement | - |
| B535 | 3D printer and plastic | 0 / 1 / 1 | $300 / $600 / $1,200 | $600 | Judgement. For fixtures, covers, goggles, cups and fit parts | - |
| B536 | Makerspace, one month | 4 / 0 / 0 | $45 / $45 / $125 | $0 | Search extract. BARN $45 a month; FabLab Tacoma $125. Tool lists not confirmed | - |
| B537 | Laser safety glasses, two pairs | 1 / 1 / 1 | $312 / $347 / $390 | $350 | Shopping list. Before anyone lights a near-infrared LED here | G3 |
| B538 | Light meter kit, dark box and heat stage | 0 / 1 / 1 | $1,748 / $2,542 / $3,513 | $2,540 | Shopping list. Bought here, not for the LED test: 21 bench rows measure light | G1, G2, G4, L6, W3 |
| B539 | Precision source meter, one week | 0 / 0 / 1 | $400 / $700 / $1,000 | $0 | Shopping list. Row N7 | N7 |
| B540 | Spectrometer | 0 / 0 / 1 | $1,820 / $1,950 / $2,088 | $0 | Shopping list. Row N8 | N8 |
| B541 | Lab calibrates two tiles as light references | 1 / 1 / 1 | $300 / $800 / $2,000 | $800 | Judgement. The cheap meter then compares every tile with these | - |
| B542 | Dummy tiles, break-out boards and adapters | 1 / 1 / 1 | $100 / $250 / $600 | $250 | Judgement | - |
| B543 | Resistor phantoms, dummy net, dummy head | 1 / 1 / 1 | $80 / $200 / $500 | $200 | Judgement | - |
| B544 | Module tester, owner version: board and parts | 0 / 1 / 2 | $150 / $350 / $700 | $350 | Judgement | - |
| B545 | Module tester: housing, lid, reference plug | 0 / 1 / 2 | $30 / $80 / $250 | $80 | Judgement. The dark box above stands in for the factory version | - |
| B546 | Board parcels | 3 / 4 / 5 | $35 / $60 / $110 | $240 | Comparable. As rows S4 and S7 | - |
| B547 | Distributor parcels | 3 / 5 / 8 | $0.00 / $10 / $25 | $50 | Comparable. Digi-Key ground $6.99 | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $1,690 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $250 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $1,600 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC02 | Contingency, stages 5 to 7 | - | 10 / 20 / 30 % | $3,890 | Judgement. Half of the parts have no choice made yet | - |
<!-- /auto -->

**Before release:** finished schematics, an independent review of the safety circuits, and real quotes. **Stop or redo if** any safety cut-off fails, or six lit tiles run too hot.

### Stage 6: first full helmet

<!-- auto:stage6 -->
**Stage total: $20,220 / $53,590 / $156,610 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B601 | Tile boards, final lot for 26 tiles, bare | 0 / 1 / 2 | $200 / $450 / $1,200 | $450 | Comparable | - |
| B602 | Fitting parts to 24 tiles | 0 / 1 / 2 | $250 / $500 / $1,200 | $500 | Comparable | - |
| B603 | LEDs for one tile, 28 near-infrared and 24 red | 0 / 24 / 44 | $93 / $138 / $254 | $3,310 | Comparable. 24 sets, 20 fitted and 4 spare: 672 near-infrared and 576 red LEDs. Full path: 20 sets more for the second helmet | - |
| B604 | Other electronic parts for one tile | 0 / 24 / 44 | $8.00 / $14 / $25 | $340 | Judgement. Includes the 70 °C cutoff switch | - |
| B605 | Controller boards, one design, bare rigid-flex, lot of five | 1 / 7 / 14 | $180 / $400 / $1,200 | $2,800 | Search extract. Seven different outlines. Full path: two spins | - |
| B606 | Fitting parts to controller boards, one design | 1 / 7 / 14 | $100 / $220 / $450 | $1,540 | Comparable | - |
| B607 | Parts for one controller board | 2 / 8 / 16 | $25 / $45 / $80 | $360 | Judgement. Seven and one spare | - |
| B608 | Socket spring contact | 100 / 800 / 1600 | $0.42 / $0.65 / $1.60 | $520 | Search extract. Sister part $0.418 at 500. Exact part not found in stock | - |
| B609 | Head board in its final form, one spin, bare | 1 / 2 / 3 | $300 / $700 / $1,800 | $1,400 | Judgement. Two halves with a flex joint | - |
| B610 | Fitting parts to final head boards, one spin | 1 / 2 / 3 | $250 / $600 / $1,500 | $1,200 | Comparable | - |
| B611 | Parts for one head board | 1 / 3 / 5 | $180 / $300 / $500 | $900 | Judgement | - |
| B612 | Off-head, node and EEG boards, spin 2, bare and fitted | 0 / 1 / 2 | $450 / $1,000 / $2,300 | $1,000 | Comparable. Sum of the first-spin lines, with a little less set-up | - |
| B613 | Parts for one set of off-head, node and EEG boards | 0 / 2 / 4 | $310 / $460 / $710 | $920 | Comparable. Sum of the first-spin lines | - |
| B614 | Accessory boards, spin 2, bare and fitted | 0 / 1 / 2 | $300 / $700 / $1,800 | $700 | Judgement | - |
| B615 | Parts for the accessory boards, second set | 0 / 1 / 2 | $150 / $400 / $1,400 | $400 | Judgement | - |
| B616 | Printed stand-in shell, with holes, for first assembly | 1 / 1 / 1 | $150 / $300 / $800 | $300 | Comparable. A smaller nylon box was listed at 96.60 euros. This shell later takes the splash and drop tests | - |
| B617 | Carbon and foam shell, with its mould | 0 / 1 / 1 | $1,500 / $4,000 / $12,000 | $4,000 | Judgement. No price found for one part. The mould is most of it | - |
| B618 | Second shell from the same mould | 0 / 0 / 1 | $500 / $1,200 / $3,500 | $0 | Judgement | - |
| B619 | Mu-metal layer, formed and annealed | 0 / 1 / 2 | $800 / $2,500 / $8,000 | $2,500 | Judgement. Makers price by quote only. One says a prototype can take about three weeks | - |
| B620 | Palladium-coated layer | 0 / 1 / 1 | $200 / $800 / $3,000 | $800 | Judgement. Custom coating. Sample first, row P6 | - |
| B621 | Graphite heat spreader and cover film | 1 / 1 / 2 | $60 / $150 / $400 | $150 | Judgement | - |
| B622 | Coils, field sensors and their wiring | 0 / 1 / 2 | $100 / $300 / $900 | $300 | Judgement. The field to cancel is not set | - |
| B623 | Heat insert, turned aluminium | 8 / 36 / 70 | $5.00 / $9.00 / $18 | $320 | Comparable. From the test-piece estimate | - |
| B624 | Heat post, cap, spring and pad for one tile | 6 / 24 / 44 | $12 / $25 / $60 | $600 | Comparable. From the test-piece estimate. The spring is specified but has no maker or quote | - |
| B625 | Housing for one tile: body, plate, two leaves, lip, window | 6 / 24 / 46 | $20 / $45 / $100 | $1,080 | Comparable. From the test-piece estimate, at a larger number | - |
| B626 | Blank tile | 8 / 16 / 30 | $8.00 / $18 / $45 | $290 | Comparable. 14 and two spare | - |
| B627 | Small moulds for lips and windows | 1 / 1 / 1 | $150 / $350 / $900 | $350 | Judgement | - |
| B628 | Socket frame, seven pieces, printed in filled nylon | 1 / 2 / 3 | $250 / $500 / $1,200 | $1,000 | Comparable. Two sets: one to find the faults, one to keep | - |
| B629 | Titanium screws, edge trim, cable seal, filter plate, hang insert | 1 / 1 / 2 | $100 / $200 / $450 | $200 | Judgement | - |
| B630 | Fit parts: dial, lace, bridge, wings, pads, strap | 1 / 1 / 2 | $100 / $250 / $700 | $250 | Judgement | - |
| B631 | Shell wiring and status lights | 1 / 1 / 2 | $60 / $150 / $400 | $150 | Judgement | - |
| B632 | EEG net with 11 electrodes | 1 / 2 / 3 | $300 / $700 / $1,800 | $1,400 | Comparable. Reusable rings at 150 euros for ten; holders, mesh, leads and plug are judged | - |
| B633 | Off-head housing, fan, filter, heat plate and clip | 1 / 1 / 2 | $80 / $200 / $500 | $200 | Judgement | - |
| B634 | Head-board cover, shield lid and probe dock | 1 / 1 / 2 | $40 / $100 / $300 | $100 | Judgement | - |
| B635 | Goggles: lenses, rims, arms, shades, magnets | 0 / 2 / 3 | $200 / $500 / $1,500 | $1,000 | Judgement. One set to try and one to keep | - |
| B636 | Ear cups: flat drivers, bone elements, microphones, bodies, arms | 0 / 1 / 2 | $120 / $300 / $900 | $300 | Comparable. Bone element seen at $10 to $17. No bare flat driver found | - |
| B637 | Nasal probe: tips, Y-piece, stops, sleeves, cable | 0 / 2 / 3 | $60 / $180 / $500 | $360 | Judgement | - |
| B638 | Ear clip: body, contacts, gel pads, cable | 0 / 2 / 3 | $50 / $150 / $400 | $300 | Judgement | - |
| B639 | Stimulation pads and leads | 0 / 1 / 2 | $40 / $120 / $300 | $120 | Judgement | - |
| B640 | Accessory plugs and sockets, all ports | 0 / 1 / 2 | $200 / $450 / $1,000 | $450 | Comparable. From the head-cable connector prices | - |
| B641 | Charger, cables, power bank, case and box items | 1 / 1 / 2 | $90 / $180 / $350 | $180 | Judgement | - |
| B642 | Glue, tape, film and other build supplies | 1 / 1 / 2 | $100 / $250 / $600 | $250 | Judgement | - |
| B643 | Second round for parts that do not fit | 0 / 1 / 1 | $300 / $800 / $2,500 | $800 | Judgement. The first full assembly has never been checked with real parts | - |
| B644 | Parcels of made parts | 3 / 6 / 9 | $40 / $80 / $180 | $480 | Comparable. As rows S4 and S7 | - |
| B645 | Distributor parcels | 3 / 6 / 10 | $0.00 / $10 / $25 | $60 | Comparable | - |
| B647 | Contact spacers, 1.0 mm board, about 40 pieces | 1 / 1 / 2 | $10 / $25 / $60 | $30 | Comparable. One for each of 34 sockets, and spares. Simple small boards | - |
| BD01 | Duty on boards made in China | - | 12.5 / 37.5 / 50 % | $3,610 | Search extract. 12.5 % for some plain boards, 37.5 % for most, both from trade articles. High is judged | - |
| BD02 | Duty on metal parts made in China | - | 35 / 60 / 92.5 % | $550 | Shopping list. JLCPCB's page: 35 to 92.5 % overall | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $1,430 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $580 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $3,840 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC02 | Contingency, stages 5 to 7 | - | 10 / 20 / 30 % | $8,930 | Judgement. Half of the parts have no choice made yet | - |
<!-- /auto -->

**Before release:** price this stage again from the real parts lists. Buy the carbon shell and mu-metal layer only after the parts fit in the printed shell.

### Stage 7: helmet tested

<!-- auto:stage7 -->
**Stage total: $4,610 / $12,130 / $31,680 (low / likely / high).**

| Line | Item | Number: cheapest / recommended / full | Each, low / likely / high | Recommended, likely | Basis | Shopping list |
|---|---|---|---|---|---|---|
| B701 | Radio-noise and shielding lab, one day | 0 / 2 / 4 | $1,000 / $2,000 / $4,000 | $4,000 | Search extract. One maker's paper says up to $2,000 a day; another says up to $10,000. Labs in Bothell, by ferry | - |
| B702 | Eye-safety measurement of a lit tile, goggles and nasal probe | 0 / 1 / 1 | $800 / $2,500 / $6,000 | $2,500 | Judgement. Labs price by quote. Before anyone wears lit goggles | - |
| B703 | Coordinate measurement of the frame | 0 / 1 / 1 | $150 / $400 / $900 | $400 | Judgement | - |
| B704 | Calibration of the main meters | 0 / 1 / 1 | $150 / $350 / $800 | $350 | Judgement. A calibration lab that collects round Puget Sound was found | - |
| B705 | Drop and splash set: frame, 20 dummy tiles, blanks | 0 / 1 / 1 | $250 / $600 / $1,500 | $600 | Judgement. Goes in the stand-in shell, so the good helmet is not wrecked | - |
| B706 | Rent an insulation tester and a micro-ohmmeter | 1 / 1 / 1 | $90 / $200 / $450 | $200 | Search extract. One insulation tester at $28 a day | - |
| B707 | Temperature logger for 20 tile faces | 1 / 1 / 1 | $150 / $350 / $700 | $350 | Judgement | - |
| B708 | Reference magnetic sensor and field coil | 0 / 1 / 1 | $100 / $300 / $1,500 | $300 | Judgement. No price found | - |
| B709 | Measuring microphone and ear coupler | 0 / 1 / 1 | $100 / $250 / $900 | $250 | Judgement | - |
| B710 | Boards and parts broken by fault tests | 1 / 1 / 1 | $200 / $500 / $1,500 | $500 | Judgement. 37 bench rows inject faults on purpose | - |
| B711 | Electrodes, gel, sleeves and pads for test sessions | 1 / 1 / 2 | $60 / $150 / $400 | $150 | Judgement | - |
| BD03 | Duty on plastic parts made in China | - | 20 / 37.5 / 50 % | $230 | Judgement | - |
| BD04 | Tariff added by US distributors | - | 0 / 8 / 15 % | $40 | Judgement. Shopping list section 5 allows up to 15 % | - |
| BT01 | Sales tax, Kitsap County, Washington | - | 9.4 / 9.4 / 9.4 % | $250 | Search extract. Rate from 1 January 2027: 9.3 % in the delivery area in 2026, plus the 0.1 point rise in the state's Kitsap County notice. Search extract | - |
| BC02 | Contingency, stages 5 to 7 | - | 10 / 20 / 30 % | $2,020 | Judgement. Half of the parts have no choice made yet | - |
<!-- /auto -->

**Nobody wears lit goggles or a powered helmet before** the eye-safety measurement, the cut-off tests and Safety's agreement.

## 7. How duty, tax and contingency are worked out

| Item | Rate used | Source |
|---|---|---|
| Sales tax | 9.4 % from 1 January 2027, on its own line in every stage | The Washington Department of Revenue's [notice for Kitsap County](https://dor.wa.gov/sites/default/files/2026-11/Q127_Kitsap_County_LLEP.pdf) raises the rate by 0.1 point on that date. A [rate guide](https://salestaxguide.org/washington/kitsap-wa-sales-tax-rates/) lists 9.3 % for towns in 2026, so 9.4 % after it. Outside the towns the notice gives 9.3 %. Both were seen in search extracts only; check the state's rate lookup before a large order |
| Tax on shipping | Yes, taxed | Washington taxes delivery charges on taxable goods ([WAC 458-20-110](https://regulations.justia.com/states/washington/title-458/chapter-458-20/section-458-20-110/), search extract). If a seller does not collect it, use tax is due |
| Tax on lab work | Not taxed here | Assumed. Ask an accountant; at most about 1 % of the total |
| Duty on boards from China | 12.5 %, 37.5 %, 50 % | Two trade articles from 2026, which disagree ([Altium](https://resources.altium.com/p/tariff-reset-pcb-workarounds), [NextPCB](https://www.nextpcb.com/blog/pcb-manufacturing-tariffs-2026-china-sourcing)) |
| Duty on metal and plastic parts | 35 to 92.5 %; 20 to 50 % | JLCPCB's page; the second is judgement |
| Carrier area charge | None added | FedEx lists $7.00 for a home in a surcharge area from January 2027 ([list](https://www.fedex.com/content/dam/fedex/us-united-states/services/surcharge_and_fee_changes_2027.pdf)). No source showed whether it applies to this area |
| Contingency, stages 1 to 4 | 5, 10, 15 % | Judgement. Most of these parts are already listed and drawn |
| Contingency, stages 5 to 7 | 10, 20, 30 % | Judgement. Half the parts have no choice made, and undrawn designs usually turn out to need parts nobody listed |

**What contingency is for:** items nobody has thought of. The planned second and third tries are separate lines. It does not cover a change of design, such as a fan or two bowls.

## 8. What is still missing

<!-- auto:gaps -->
Of the 243 kinds of part fitted to a T1 helmet, **80 have no design and 44 have no part chosen or suggested**: 51 % in all.

| Assembly | Kinds of part | No design | No candidate | Those with no candidate |
|---|---|---|---|---|
| Tile | 23 | 9 | 3 | 1064 nm LED (CH_C); Scalp-facing temperature sensor; Cap spring of the heat post |
| Socket frame | 6 | 4 | 0 | - |
| Cluster controller | 17 | 3 | 1 | Over-temperature test pulls and tap buffer |
| Shell | 16 | 8 | 2 | Heat spreader overwrap; Status light (green |
| Wiring node | 14 | 4 | 6 | Fluxgate converter; Node to EEG board connector; Return-electrode and guard amplifier; Low-noise EEG regulator; EEG clock; Flex and connector |
| EEG net | 11 | 3 | 1 | Electrode gel tips |
| Head board | 53 | 7 | 9 | Main crystal; Motion sensor; Radio switch and run control; Vibration amplifier; Nasal light driver; Heart-sensor and nasal light-sensor amplifiers; Status light driver; AUX converter; Safety rail regulator |
| Off-head unit | 26 | 8 | 4 | Antenna; Off-head temperature sensor and comparator; Fan connector; Air filter |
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
| No schematic or parts list for any board | Every board line in stages 5 and 6 is a guess |
| The coupon panel is not drawn (M1) | Stage 2 cannot be ordered |
| No file was sent for a quote. Several test-piece items are still not drawn or chosen (shopping list, order 5) | Stage 3 prices are ranges, though its sizes are settled |
| The field to be cancelled has no figure | Coil size and drivers |
| Patient isolation and leakage not decided (`OI-PWRSRC-10`) | Head board size and parts |
| EEG chip supply in doubt (`OI-EEGNET-29`) | A change means a new EEG board |
| Fit parts and goggles have no design | All prices are judgement |
| No test fixtures designed (`OI-SIMFW-10` is the nearest item) | Fixture lines are judgement |
| Two processors have no finished firmware (`OI-FWHUB-55` for the main one) | No cost here, but the stage 5 and 6 decisions need it working |

**Shopping-list rows and parts not counted**

<!-- auto:notbought -->
| Shopping-list rows | Item | Why it is not counted |
|---|---|---|
| M3 | Trial shell from JLC3DP | A local print replaces it, B101 |
| S4, S5 | Shipping and tariff for the shell and coupon parcel | Replaced by the coupon parcel line and this budget's duty lines |
| N2, N3, N4, N5 | Other near-infrared LEDs | Only if the Luminus LED fails or cannot be had |
| - | 1064 nm LED and scalp-facing temperature sensor | Not in the standard 20 tiles; no part or decision exists |
<!-- /auto -->

## 9. What this budget does not cover

| Not included | Size, where a source exists |
|---|---|
| Your own time and any staff | No figure |
| Electronics, layout, mechanical and firmware engineers | About $60 to $125 an hour for United States freelancers, from [marketplace](https://www.upwork.com/hire/pcb-layout-freelancers/us/) listings and a [guide](https://fiverr.com/resources/guides/costs/electronics-design-engineer). No hours estimated. **Probably the largest missing cost** |
| Independent safety review | No figure |
| Approvals and formal certification tests, including electrical safety and radio | No dollar price found; labs quote. The lab days in stage 7 are early checks, not certification |
| Moulds and tooling | A simple aluminium mould starts at [$1,495](https://www.protolabs.com/resources/design-tips/11-tips-to-reduce-injection-molding-costs/); $3,000 to $12,000 is common for a small part, and large steel moulds pass $100,000. The helmet needs several |
| Production, stock and packaging | Outside this file |
| Studies with volunteers: ethics review, payment, insurance | No figure |
| Standards documents, patents, legal advice, liability insurance | No figure |
| T2 (Pro) parts, the support arm, a head fan, 1064 nm tiles, vibration pad | Left out by decision, or not in the standard fit |
| Workspace, computer, paid design software | Not counted |

## 10. How firm this is

<!-- auto:basis -->
Before duty, tax and contingency.

| Basis | Meaning | Lines | Likely | Share |
|---|---|---|---|---|
| Shopping list | Copied from the shopping list, where most are search extracts or estimates | 21 | $12,310 | 17 % |
| Search extract | A price or range for the same thing, seen in a search result | 15 | $10,870 | 15 % |
| Comparable | Worked out from a similar thing with a price | 31 | $18,870 | 26 % |
| Judgement | No price found. A guess with a wide range | 64 | $29,180 | 41 % |
<!-- /auto -->

- **Nothing here is a quote.** Most prices were seen in search results, not on the seller's page. Check each before buying.
- **Stages 1 and 4 are the firmest.** Stage 2 rests on one unknown lab price. Stage 6 is the softest.
- **The likely figure is more often too low than too high** for work like this, because forgotten items only add. That is my judgement.
- **The narrower range in the summary assumes that prices miss separately.** They may not. If all board work costs more than I think, the result moves toward the high figure.
- **Prices found in search:** [ADS1299](https://www.digikey.com.br/en/products/detail/texas-instruments/ADS1299IPAG/3675170), [STM32N657](https://www.digikey.com.br/en/products/detail/stmicroelectronics/STM32N657X0H3Q/25675974), [STM32N6570-DK](https://azcus.digikey.com/en/products/detail/stmicroelectronics/STM32N6570-DK/25724059), [near-infrared LED, S810 version](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-10-IRD-B130H-S810/14318420), [spring contact, sister part](https://www.arrow.com/en/products/0921-0-15-20-76-14-11-0/mill-max), [14-contact socket](https://www.digikey.com.mx/en/products/detail/odu/K11M07-P14LCC0-3970/8133713), [rigid-flex guide](https://atlaspcb.com/blog/rigid-flex-pcb-cost-breakdown-pricing-optimization-2026), [assembly fees](https://jlcpcb.com/help/article/pcb-assembly-price), [logic analyser](https://www.saleae.com/products/logic-8), [bench meter](https://transcat.com/siglent-sdm3065x-6-half-digit-dual-display-multimeter), [electronic load](https://www.arrow.com/en/manufacturers/rigol-technologies-inc/test-and-measurement/electrical-and-electronic-test-equipment), [thermal camera](https://topdon.us/products/tc001), [electrode rings](https://mitsar-eeg.com/?p=5009), [bone element](https://parts-express.com/Dayton-Audio-BCE-1-22-x-14mm-Bone-Conducting-Exciter-240-614), [lab day rate](https://www.mvg-world.com/upload/media/resources_document/0001/01/2d3621fdd3329fc4d3b4a60226239edb3448baad.pdf).

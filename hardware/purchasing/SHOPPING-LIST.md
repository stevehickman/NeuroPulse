# Shopping list: prototype and test parts

**Status:** Working draft, 2026-12-26. Nothing has been ordered.

**ON HOLD (the principal, 2026-12-26):** buy nothing until the list is complete through a working prototype and a budget is set from it. "BUY NOW" below means only that the item will not change.

**Whole budget, through one tested helmet:** [BUDGET.md](BUDGET.md). It counts each row below once, or says why it is left out.

**Scope:** Parts and equipment for prototypes and bench tests only. **These are prototype purchase prices, not product cost.** `NP-COST-001` is not affected.

**Files:** [shopping-list.csv](shopping-list.csv) holds every row. [totals.ts](totals.ts) builds the tables and totals here from it; `bun hardware/purchasing/totals.ts --check` confirms they agree. The `cart-*.csv` files hold quantity, part number and reference for each vendor.

**Prices:** United States dollars, delivered in the United States. **Sales tax is excluded.** Most prices come from search results, not from the seller's own page. Section 8 says how firm they are.

## 1. Summary

<!-- auto:summary -->
**Buy now: $557 to $1,110, delivered. Everything on the list: $6,608 to $14,311.**

| Status | Total, US dollars |
|---|---|
| BUY NOW | $557 to $1,110 |
| WAIT | $2,155 to $5,866 |
| CHECK IF YOU HAVE IT | $3,295 to $6,661 |
| RENT/OUTSOURCE | $600 to $673 |
| **Everything, if you own none of it** | **$6,608 to $14,311** |
<!-- /auto -->

- **Orders 1 to 4 come first, once the hold is lifted.** Order 2 disappears if Digi-Key can supply the Luminus LED.
- **Send the Luminus message in section 2 first.** That LED decides whether the helmet needs a fan. No seller was found for its exact number.
- **Do not power a near-infrared LED until the safety glasses have arrived** (G3). The light cannot be seen.
- **The test piece now waits only for the purchase hold,** apart from the items listed under order 5. Its sizes were settled on 2026-12-26.
- **The LED rows here are for the bench test only.** The standard 20 tiles need 560 near-infrared and 480 red LEDs, or 672 and 576 with four spare tiles. [BUDGET.md](BUDGET.md) counts those in stages 5 and 6.
- **Fill in what you already have.** The "check" rows are lab gear and may cost you nothing.
- **The LEDs cannot be judged without light-measuring gear.** That is not in the buy-now total. If you have none, start with the small kit in order 7, and allow $500 to $2,500 more for a lab check. Do not buy a full light lab (section 6).

<!-- auto:orders -->
| Order | With | Total, US dollars | Of which buy now |
|---|---|---|---|
| 1 | Digi-Key, electronic parts | $387 to $585 | $321 to $452 |
| 2 | Luminus near-infrared LED, by quote | $38 to $130 | $38 to $130 |
| 3 | JLCPCB group, coupon boards and trial shell | $161 to $457 | $161 to $457 |
| 4 | Local shops and one meter | $85 to $146 | $38 to $71 |
| 5 | JLCPCB group, three-socket test piece | $827 to $2,930 | Nothing |
| 6 | Small parts for the test piece | $814 to $1,916 | Nothing |
| 7 | Reduced LED light-measurement kit | $2,432 to $4,548 | Nothing |
| 8 | Other lab equipment | $1,350 to $2,578 | Nothing |
| 9 | EEG items | $514 to $1,020 | Nothing |
<!-- /auto -->

**What the statuses mean**

| Status | Meaning |
|---|---|
| BUY NOW | Will not change, whatever the design work finds |
| WAIT | Held for the reason named in the row: the purchase hold, an open design point, or both |
| CHECK IF YOU HAVE IT | Lab gear, tools or supplies. Buy only what is missing |
| RENT/OUTSOURCE | Used briefly. Buying is the last choice |

### The plan with no lab gear

The principal has none of the lab gear (2026-12-26). **This plan replaces the order numbers above.** Totals add the rows named. "Quote" means that no price is known.

| Step | Buy | Rows | US dollars |
|---|---|---|---|
| 1. Free, now | Send questions 1, 7 and 11: Luminus, the coupon boards **with LEDs fitted**, and two or three photometry labs | - | $0 |
| 2. Weight test | Trial shell and weights, with shipping and tariff | M3, S4, S5, W1, W2 | $161 to $416 |
| 3. LED test, done by a lab | LEDs, then coupon boards, then the lab | L1 to L5, S1 to S3; M1, M2; N6 | $1,167 to $5,415, plus fitting the LEDs (quote) |
| 4. Test piece | Orders 5 and 6, and the gear to test it | Orders 5, 6; G5, G6, Q6, Q7, W4 | $2,168 to $6,179 |
| 5. Converter noise test | Boards and gear. Rent or borrow what is used once | A1, A2, C1; G5, G6, Q1 to Q5, Q8 | $1,842 to $2,819 |

- **Do not buy the light kit (G1 to G4).** The kit, its extras and the lab check it is likely to need come to $3,138 to $7,495. A lab alone costs $1,000 to $5,000, needs no glasses or soldering, and gives a result that can settle the pass limit.
- **Hold the Nucleo boards** until step 5, unless the firmware port needs one sooner.
- **Buy the supply and meters (G5, G6) once.** Steps 4 and 5 both count them, so the two together cost $375 to $628 less than their sum.
- **Shipping and tariff in step 2** were worked out for a parcel that also holds the coupon boards. The shell alone should cost a little less.

## 2. Questions to ask vendors before ordering

### Question 1: the Luminus voltage group

**Why it matters.** The LED comes in two voltage groups. For the same light, the lower one uses about 6 % less power, taking the middle of each group.

**Why you cannot simply order it.** The maker's datasheet (PDS-003127 Rev 05, read 2026-12-26) says individual voltage groups cannot be ordered. The part number fixes only the least light, group V, 565 mW. A large buyer may still be able to agree it, so ask.

| Group, at 350 mA and 25 °C | Volts |
|---|---|
| V9, the one we want | 2.8 to 3.0 |
| Va | 3.0 to 3.2 |

**Send this to Luminus or its distributor:**

> We would like 15 samples of SST-10-IRD-B130H-V810, with larger quantities possible later. Please could you tell us:
>
> 1. Can we order voltage group V9 only (2.8 to 3.0 V at 350 mA), for samples and for production? At what minimum quantity, price and lead time?
> 2. Which voltage group and flux group is the stock you have now, as shown on the reel label? Can all our samples come from one V9 reel?
> 3. Can we order a higher minimum flux group than V, from W to Z?
> 4. About what share of production falls in V9?
> 5. Can you send efficiency or forward voltage and light output data at 5 to 120 mA, with the LED warm (60 and 80 °C)?
>
> Please also give the price and delivery time for 15 pieces on cut tape.

**If the answer to 1 is no, order anyway.** Record the voltage and flux group on whatever arrives.

### Other questions

| # | Ask | About | Question |
|---|---|---|---|
| 2 | Digi-Key | Nucleo board (A1) | Which silicon revision are the boards in stock? It may not be X (`OI-FWHUB-56`). What is the price at 3 and at 10? |
| 3 | ST | Nucleo board (A1) | How should the board be changed for its external-supply setting? ST's own manual warns that it can be damaged as shipped |
| 4 | Digi-Key | ams red LED (L3) | Can 15 pieces on cut tape ship without a maker-approved quote or full-reel minimum? |
| 5 | Ushio America | SMBB830D-1100 and SMT830 (N2, N3) | Are both still made? What are the minimum quantity, price and lead time for 12? Send only if the Luminus LED fails |
| 6 | Mill-Max | Contact pin (P1) | Is spring 72 in stock? What is the minimum quantity, and the price for 70? Can you send samples? |
| 7 | JLCPCB | Coupon panel (M1) | What does it cost with 20 small designs on one panel, in aluminium core and in copper core? |
| 8 | JLCPCB group | Test piece (T1 to T9) | Can 0.7 mm walls and 0.5 mm gaps be held? Is 4 mm PETG sheet stocked, and can a skirt be milled on it? Can a 0.4 mm board have an aluminium core? What tariff applies to the aluminium parts? Can everything go in one parcel? |
| 9 | Spring maker | Cap spring (P8) | 3.0 N at 3.0 mm high; outside at most 14.8 mm, inside at least 13.4; about 0.6 N/mm; at most 1.5 mm when closed; not magnetic. Can this be made as a stacked wave spring? What do 10 cost? |
| 10 | Thorlabs | Light sensor (G1, G2) | How accurate is the sensor at 660 and 810 nm with a wide-angle LED in its opening, not a laser beam? Which meter fits it? |
| 11 | Photometry lab | LED measurement (N6) | Can you measure a single LED on a board at 810 nm, held at 25 and 60 °C? What accuracy, and what price for 12? |

## 3. Orders to place now

### Order 1: Digi-Key

<!-- auto:order1 -->
**Order total: $387 to $585.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| A1 | [Processor test board](https://www.digikey.com/en/products/detail/stmicroelectronics/NUCLEO-N657X0-Q/25724056) | STMicroelectronics **NUCLEO-N657X0-Q** STM32N657X0 Nucleo-144 board | 3 / 3 | $68.85 to $80.00 | $207 to $240 | Search extract. Digi-Key Bulgaria 244, Australia 937; Avnet US 26 at $68.85. No US Digi-Key price seen | Third board is the spare. Meter check before first power-on. Substitute: None | BUY NOW |
| A2 | [Reader board with headers](https://www.digikey.com/en/products/detail/raspberry-pi/SC0917/16608257) | Raspberry Pi **SC0917** (2648-SC0917-ND) Pico H | 2 / 2 | $5.00 to $5.50 | $10 to $11 | Search extract. 0 on the Mexico page; US stock not seen | Not needed until the EEG board exists, but $10 now saves a shipment. Substitute: Pico with loose headers | BUY NOW |
| L2 | [Red LED, first choice](https://www.digikey.com/en/products/detail/cree-led/XPLAPR-LS-0000-00H01/25891528) | Cree LED **XPLAPR-LS-0000-00H01** XP-L Photo Red S Line, 3.45 mm | 12 / 15 | $3.12 to $3.60 | $47 to $54 | Search extract. 940 on the US highlight page; 400 on the German page; 8 weeks if out | Cut tape from 1. Five extra for soldering losses. Substitute: None of equal efficiency seen | BUY NOW |
| L3 | [Red LED, second source](https://www.digikey.com/en/products/detail/ams-osram-usa-inc/GH-CSSRM6-24-VAA3-1-1-700-R33/24767014) | ams OSRAM **GH CSSRM6.24-VAA3-1-1-700-R33** OSLON Square Hyper Red, 3.0 mm; not below 100 mA | 12 / 15 | $1.22 to $1.75 | $18 to $26 | Search extract. Conflicting: 1,004 on one page, back order on another | The Swiss page says the maker must approve a quote. If so, drop it. Substitute: GH CSSRM6.24-V8A2-1-1 | BUY NOW |
| L4 | [Red LED, third source](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-20-DR-B120H-AA660/16611106) | Luminus **SST-20-DR-B120H-AA660** SST-20-DR Gen 3, 660 nm. The older B120-V660 is obsolete | 12 / 15 | $1.80 to $2.40 | $27 to $36 | Search extract. 86 (UK) and 540 (Finland); 5 weeks | US price not seen; judged from 1.71 to 1.74 euros. Substitute: None needed | BUY NOW |
| L5 | [Red LED, baseline](https://azcus.digikey.com/en/products/detail/cree-led/JE2835AHR-N-0001A0000-N0000001/16671675) | Cree LED **JE2835AHR-N-0001A0000-N0000001** (2138-JE2835AHR-N-0001A0000-N0000001CT-ND) 2835 body, fits the present board | 12 / 15 | $0.29 to $0.35 | $4 to $5 | Search extract. 46,060 on the highlight page | Cut tape from 1. Avoid the $7 reeling fee. Substitute: Luminus MP-2835-1100-DR | BUY NOW |
| L6 | Power resistor to heat the stage | Arcol or equal 10 ohm, 50 W, aluminium case | 2 / 2 | $4.00 to $9.00 | $8 to $18 | Estimate | Any make. Bolts to the block. Substitute: Any 25 to 50 W aluminium-cased part | BUY NOW |
| L7 | Solder paste, small jar | Any No-clean tin-silver-copper, type 3 or 4 | 1 / 1 | $14.00 to $28.00 | $14 to $28 | Estimate | Check the expiry date. Substitute: Any lead-free paste | CHECK IF YOU HAVE IT |
| L8 | Thermal grease, small tube | Any About 3 W/m·K or better | 1 / 1 | $7.00 to $16.00 | $7 to $16 | Estimate | One tube serves both tests. Substitute: Any | CHECK IF YOU HAVE IT |
| C1 | USB-C data cable | Any USB-C, data | 3 / 3 | $5.00 to $9.00 | $15 to $27 | Estimate | Substitute: Any data cable | CHECK IF YOU HAVE IT |
| C2 | Micro-USB data cable | Any Micro-USB, data | 2 / 2 | $3.00 to $6.00 | $6 to $12 | Estimate | Many are charge-only. Substitute: Any data cable | CHECK IF YOU HAVE IT |
| C3 | Breadboard and jumper wires | Any Male and female jumpers | 1 / 1 | $12.00 to $25.00 | $12 to $25 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| C4 | Resistor set with zero-ohm links | Any 0603 or 0805 | 1 / 1 | $12.00 to $25.00 | $12 to $25 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| S1 | [Shipping, ground](https://www.digikey.com/en/help/same-day-shipping) | - | 1 / 1 | $0.00 to $6.99 | $0 to $7 | Search extract | $6.99 ground, $4.99 by post. A free level of $50 was seen on an undated page | BUY NOW |
| S2 | [Import tariff shown in the cart](https://www.digikey.com/en/resources/tariff-resources) | - | 1 / 1 | $0.00 to $55.00 | $0 to $55 | Estimate | 0 to about 15 % of goods, assumed. The cart shows the true figure | BUY NOW |
<!-- /auto -->

### Order 2: the Luminus near-infrared LED

<!-- auto:order2 -->
**Order total: $38 to $130.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| L1 | [Near-infrared LED, first choice](https://download.luminus.com/datasheets/Luminus_SST-10-IRD-BxxH_810_Datasheet.pdf) | Luminus **SST-10-IRD-B130H-V810** 810 nm, 130 degrees, at least 565 mW at 350 mA, 2.8 to 3.2 V | 12 / 15 | $2.50 to $6.00 | $38 to $90 | Estimate. No seller found for this exact number | See 'Questions to ask vendors', question 1. Record voltage and flux group from the label. If Digi-Key has it, add it to order 1. Substitute: SST-10-IRD-B90H-V810 (90 degrees), same chip and flux group | BUY NOW |
| S3 | Shipping and tariff | - | 1 / 1 | $0.00 to $40.00 | $0 to $40 | Estimate | Nothing extra if it joins order 1 | BUY NOW |
<!-- /auto -->

### Order 3: JLCPCB group, one parcel

**Draw the coupon panel first.** Its layout does not exist yet. The trial shell file is ready, and must not wait long: it is the cheapest test of the helmet's weight.

<!-- auto:order3 -->
**Order total: $161 to $457.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| M1 | [LED coupon panel](https://jlcpcb.com/) | JLCPCB **COUPON-PANEL** One panel of 20 coupons, 20 x 20 mm, two for each of 8 LED types and 4 spare; aluminium core, 1.6 mm; four-wire pads | 5 / 10 | $3.00 to $9.00 | $30 to $90 | Estimate. 2 to 3 days to make | Page read: metal core from $4 for 5. Several designs on a panel cost more. LAYOUT NOT DRAWN YET. Substitute: Copper core: quote, likely several times more | BUY NOW |
| M2 | [Solder stencil](https://jlcpcb.com/) | JLCPCB **COUPON-STENCIL** For one coupon panel | 1 / 1 | $3.00 to $12.00 | $3 to $12 | Page read | From $3 on the maker's page; high figure is an estimate. Substitute: Paste by hand | BUY NOW |
| M3 | [Trial shell](https://jlcpcb.com/) | JLC3DP **large-trial-shell.stl** 222 x 176 x 150 mm, 3 mm wall, 228 cm3, nylon PA12 (MJF or SLS) | 1 / 1 | $60.00 to $150.00 | $60 to $150 | Estimate | A December 2025 notice gave $0.275 a gram for MJF PA12, or about $63. File: hardware/design/cad/large/. Substitute: Printed at home in PETG for about $6 of plastic | BUY NOW |
| S4 | [Shipping, one combined parcel](https://jlcpcb.com/help/article/combine-shipping-service) | - | 1 / 1 | $35.00 to $75.00 | $35 to $75 | Estimate | The shell is light but bulky, so size sets the charge | BUY NOW |
| S5 | [US tariff, collected by the maker](https://jlcpcb.com/help/article/us-tariff-policy-faq) | - | 1 / 1 | $33.00 to $130.00 | $33 to $130 | Estimate | About 35 % of goods and more on metal. Page says 35 to 92.5 % overall | BUY NOW |
<!-- /auto -->

**One coupon panel serves every LED.** Each 100 × 80 mm panel holds two coupons for each of eight LED types, and four spares. Five panels give ten of each; ten panels allow for spoiled boards. Use aluminium core, not the copper core in the test plan. The LED's own voltage tells us its temperature, so the board's extra heat resistance matters little. Leave blank general-purpose pads for LED types not yet chosen.

### Order 4: local shops

<!-- auto:order4 -->
**Order total: $85 to $146.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| W1 | [Ballast, steel stick-on weights](https://www.walmart.com/ip/1087034294) | Any 1/4 oz pieces, lead-free, 9 lb (4.1 kg) box | 1 / 1 | $22.99 to $35.99 | $23 to $36 | Search extract | The heaviest step needs about 2.6 kg. Bought locally, no shipping. Substitute: Steel shot in bags, taped on | BUY NOW |
| W2 | Foam sheet for 50 and 56 mm discs, strapping, padding | Any About 20 mm foam | 1 / 1 | $10.00 to $25.00 | $10 to $25 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| W3 | Aluminium block for the heat stage | Any About 100 x 100 x 12 mm | 1 / 1 | $15.00 to $35.00 | $15 to $35 | Estimate | Drill for resistors and a thermocouple. Substitute: Old heat sink with a flat face | BUY NOW |
| W4 | [Four-channel thermocouple meter](https://perfectprime.com/products/tc9815) | Perfect-Prime **TC9815** Type K; comes with four 90 cm probes | 1 / 1 | $36.99 to $39.99 | $37 to $40 | Search extract | Substitute: Any type K meter with two channels or more | CHECK IF YOU HAVE IT |
| S6 | Shipping for the meter | - | 1 / 1 | $0.00 to $10.00 | $0 to $10 | Estimate | - | CHECK IF YOU HAVE IT |
<!-- /auto -->

## 4. Orders to place later

### Order 5: JLCPCB group, three-socket test piece

**Sizes were settled on 2026-12-26, so this waits for the purchase hold.** Order it all in one parcel. The number of each part is in [test-piece.md](../design/cad/test-piece/test-piece.md) §3.

**Still open before ordering**

| Item | What is missing |
|---|---|
| Cap spring (P8) | A part. The specification is set |
| Film heater (T7) | A drawing of its track |
| Lip mould (T9), cooled block and drop guide (P14) | A drawing |
| Carbon sandwich and graphite film (P6, P7) | A maker |
| Three print strips, 60 × 10 × 0.7 mm | A file; they are a few grams, so no row is needed |

<!-- auto:order5 -->
**Order total: $827 to $2,930.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| T1 | SLS nylon parts of the test piece | JLC3DP **test-piece SLS set** Frame, base, 4 tile bodies, blank cover, 3 landing discs, pull plate, push tool: about 175 cm3, SLS PA12 | 1 / 1 | $50.00 to $160.00 | $50 to $160 | Estimate | 0.7 mm walls and 0.5 mm gaps: ask the maker to confirm. Substitute: MJF PA12 | WAIT: Purchase hold; size settled |
| T2 | [Spring leaves, milled acetal](https://jlccnc.com/help/article/cnc-machining-ordering-guidelines) | JLCCNC **leaf-nominal x10, leaf-soft x6, leaf-stiff x6** 22 pieces, three designs, from 12 mm plate, 0.5 mm least wall | 1 / 1 | $200.00 to $600.00 | $200 to $600 | Estimate | Quantities over 20 go to manual quote. Must not be printed. Substitute: None | WAIT: Purchase hold; size settled |
| T3 | Aluminium parts | JLCCNC **tile-plate, post, post-cap, spring-collar, heat-insert** 6082 or 6061, 3 of each, 15 pieces. Post 13 across, 13.7 long; cap 15 across | 1 / 1 | $200.00 to $550.00 | $200 to $550 | Estimate | Aluminium carries the highest US tariff. Substitute: 6061 for 6082 | WAIT: Purchase hold; size settled |
| T4 | Window blanks | JLCCNC **window-blank x3** Milled PETG with a skirt, from 4 mm sheet | 1 / 1 | $75.00 to $230.00 | $75 to $230 | Estimate | Not every maker stocks PETG. Substitute: Polycarbonate, for fit only | WAIT: Purchase hold; size settled |
| T5 | Squeeze blade | JLCCNC **squeeze-blade** Steel, 8 x 10 x 18 mm | 1 / 1 | $20.00 to $60.00 | $20 to $60 | Estimate | Substitute: Aluminium | WAIT: Purchase hold; size settled |
| T6 | [Bare contact and target boards](https://jlcpcb.com/) | JLCPCB **contact-board, target-sheet** 0.8 mm board and thin 0.35 mm board; 5 of each is the least | 1 / 1 | $12.00 to $50.00 | $12 to $50 | Estimate | The thin one can be a flexible board | WAIT: Purchase hold; size settled |
| T7 | [Film heater, made as a flexible circuit](https://jlcpcb.com/) | JLCPCB **heater-flex** 33 mm hexagon, at most 2.0 mm thick, about 20 ohm copper track, 3 W at about 8 V | 3 / 5 | $3.00 to $10.00 | $15 to $50 | Estimate | Page read: flexible boards from $2 for 5. Layout not drawn. A bought 25.4 mm square is about 1 mm too big for the hexagon, and costs $76 to $160. Substitute: Resistance wire glued in a zigzag | WAIT: Purchase hold; heater layout not drawn |
| T8 | Light board blanks and contact spacers | JLCPCB **light-board, contact-spacer** Light board 0.4 mm, 3 needed, one of them with an aluminium core; spacer 1.0 mm FR4, 3 needed; 5 of each is the least | 1 / 1 | $20.00 to $90.00 | $20 to $90 | Estimate | Three board types. Ask if a 0.4 mm aluminium core can be made. Substitute: 0.4 mm aluminium sheet with a film, for the heated tile | WAIT: Purchase hold; size settled |
| T9 | Mould for the seal lips | JLC3DP Printed, for five lips of 40 Shore A silicone | 1 / 1 | $10.00 to $50.00 | $10 to $50 | Estimate | Smooth resin suits it better than nylon | WAIT: Purchase hold; mould not drawn |
| S7 | Shipping, one combined parcel | - | 1 / 1 | $35.00 to $90.00 | $35 to $90 | Estimate | - | WAIT: Purchase hold |
| S8 | [US tariff, collected by the maker](https://jlcpcb.com/help/article/us-tariff-policy-faq) | - | 1 / 1 | $190.00 to $1000.00 | $190 to $1,000 | Estimate | 35 % at least; aluminium and steel up to 92.5 % | WAIT: Purchase hold |
<!-- /auto -->

### Order 6: small parts for the test piece

Place this with order 5. It needs about five sellers, because no one of them carries everything.

<!-- auto:order6 -->
**Order total: $814 to $1,916.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| P1 | [Spring contact pin](https://www.mill-max.com/products/datasheet/0921-1-15-20-72-14-11-0) | Mill-Max **0921-1-15-20-72-14-11-0** Low-force spring 72, 1.40 mm stroke, 1.27 usable here | 60 / 70 | $0.50 to $1.60 | $35 to $112 | Estimate. No seller found for this exact number. The -75 sister is $0.48 at 100 on Digi-Key Mexico, in dollars | Ask for stock and minimum quantity. Substitute: 0921-1-15-20-75-14-11-0 for fit only: its spring is stiffer, so the force tests would be wrong | WAIT: Purchase hold; size settled |
| P2 | [Fine thermocouples](https://www.digikey.com/en/products/detail/omega/5TC-TT-K-36-36/25640674) | Omega **5TC-TT-K-36-36** Type K, 36 AWG, 0.9 m; believed to be a pack of five | 3 / 3 | $115.51 to $130.00 | $347 to $390 | Search extract. 80 in stock | Glass-braid types are likely too thick for the 0.8 mm holes. Substitute: Make them from a reel of 36 AWG wire, about $60 to $100 | WAIT: Purchase hold; size settled |
| P3 | [Thermal pad](https://www.digikey.com/en/products/detail/t-global-technology/TG-A6200-100-100-0-5/10464935) | t-Global **TG-A6200-100-100-0.5** 0.5 mm, 6.2 W/m·K, 100 x 100 mm | 1 / 1 | $8.00 to $11.00 | $8 to $11 | Search extract. 291 on the Canadian page | Judged from 11.07 Canadian dollars. One sheet gives over 30 discs. Substitute: Any 6 W/m·K pad | WAIT: Purchase hold; size settled |
| P4 | [Thermal epoxy](https://www.digikey.com/en/products/detail/mg-chemicals/8329TCS-6ML/6035512) | MG Chemicals **8329TCS-6ML** Two-part, 1.4 W/m·K, 6 ml | 1 / 1 | $26.45 to $38.04 | $26 to $38 | Search extract | Substitute: Any thermal epoxy of 1 W/m·K or better | WAIT: Purchase hold; size settled |
| P5 | [Mu-metal foil](https://www.digikey.com/en/products/detail/mumetal/MU004-8/13160834) | MuMETAL **MU004-8** 8 x 12 in, 0.004 in (0.10 mm). Use two layers to stand for the 0.2 mm sheet | 1 / 1 | $42.00 to $55.00 | $42 to $55 | Search extract | Judged from 41.82 euros | WAIT: Purchase hold; size settled |
| P6 | Palladium cloth sample | To be chosen Three 34 mm discs | 1 / 1 | $0.00 to $120.00 | $0 to $120 | Estimate. Quote | Ask for a free sample. Substitute: Nickel-copper cloth, for heat only | WAIT: Purchase hold; maker not chosen |
| P7 | Carbon and foam sandwich, and graphite film | To be chosen Three 34 mm discs of each | 1 / 1 | $50.00 to $190.00 | $50 to $190 | Estimate. Quote | Substitute: Solid carbon sheet | WAIT: Purchase hold; maker not chosen |
| P8 | [Cap spring](https://www.centuryspring.com/manufacturing-services/prototyping-and-rapid-prototyping) | Custom **CAP-SPRING** 3.0 N at 3.0 mm; outside at most 14.8, inside at least 13.4; about 0.6 N/mm; solid at most 1.5; free height about 8 mm | 3 / 10 | $10.00 to $50.00 | $100 to $500 | Estimate. 1 to 2 weeks | No stock part found. A round-wire coil would have only one or two turns and tilt. Ask for a stacked wave spring. Substitute: Weights on the cap, for the heat test alone | WAIT: Purchase hold; no part chosen, see question 9 |
| P9 | [Screws, nuts, inserts and pins](https://www.mcmaster.com/products/inserts/threaded-insert-type~heat-set/) | Any 20 M1.6 x 3 and 12 M2 x 6 countersunk, 6 M3 x 10, 6 M3 heat-set inserts for 4.0 holes, M2 nuts, 2 M6 nuts, 3 pins 1.2 x 14.8 | 1 / 1 | $50.00 to $100.00 | $50 to $100 | Estimate | Seven small packs. Substitute: Any | WAIT: Purchase hold; size settled |
| P10 | [Silicone, 40 Shore A](https://sculpturesupply.com/products/smooth-sil-940) | Smooth-On **Smooth-Sil 940** Two-part casting silicone, trial or quart size, for five seal lips | 1 / 1 | $40.00 to $65.00 | $40 to $65 | Search extract | Quart $53.95. Cast in a printed mould. Substitute: Mold Star or similar, 40 Shore A | WAIT: Purchase hold; size settled |
| P11 | [Tungsten putty ballast](https://maximum-velocity.com/product/tungsten-putty-1-ounce) | Maximum Velocity 1 oz; 13.8 g needed in all, 4.6 g a tile | 1 / 1 | $6.25 to $14.95 | $6 to $15 | Search extract | Confirm density is 9 g/cm3 or more. Substitute: Tungsten sheet | WAIT: Purchase hold; size settled |
| P12 | Wig, dye, sealing coat, small glue | Any | 1 / 1 | $40.00 to $90.00 | $40 to $90 | Estimate | Substitute: Any | WAIT: Purchase hold; size settled |
| P13 | Recorder and drop sensor | Any Pico H to record 20 contact lines; shock sensor board of 200 g or more | 1 / 1 | $20.00 to $50.00 | $20 to $50 | Estimate | Tests 7 and 9 of test-piece.md. The Pico H is the same as A2. Substitute: Any 20-line logic recorder | WAIT: Purchase hold |
| P14 | Cooled block for the heat test, and drop guide | Any Small aluminium block with an ice bath or fan; tube or rail to guide the drop | 1 / 1 | $20.00 to $60.00 | $20 to $60 | Estimate | Tests 9 and 14 of test-piece.md. Not drawn | WAIT: Purchase hold; not drawn |
| S9 | Shipping and tariffs, four small parcels | - | 1 / 1 | $30.00 to $120.00 | $30 to $120 | Estimate | - | WAIT: Purchase hold |
<!-- /auto -->

### Order 9: EEG items

<!-- auto:order9 -->
**Order total: $514 to $1,020.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| E1 | [Signal generator](https://www.tequipment.net/Siglent/SDG1032X-Plus/Function-Generator/?b=y) | Siglent **SDG1032X** 30 MHz, two channels | 1 / 1 | $330.00 to $480.00 | $330 to $480 | Estimate. Quote | Not needed for the first two steps of the noise test. Substitute: Rent for a week | WAIT: EEG chip decision, OI-EEGNET-29 |
| E2 | Coaxial cable with clips | Any BNC to clips | 2 / 2 | $7.00 to $15.00 | $14 to $30 | Estimate | Substitute: Any | WAIT: EEG chip decision, OI-EEGNET-29 |
| E3 | [EEG electrode rings, 3 mm high](https://www.gtec.at/product/gladybird-passive-tms-eeg-electrodes/) | g.tec **g.LADYbird passive** Sintered silver chloride ring, 18 mm across, 8 mm opening | 4 / 4 | $25.00 to $80.00 | $100 to $320 | Estimate. Quote | Two sites, reference and ground. Substitute: EasyCap sintered ring | WAIT: Decision D14; insert design; consent |
| E4 | Sponge, solid gel and saline | Any Punched to 8 mm | 1 / 1 | $30.00 to $80.00 | $30 to $80 | Estimate | Tab hydrogel electrodes seen at $42 for 100. Substitute: Any | WAIT: Decision D14; insert design; consent |
| S11 | Shipping and duty | - | 1 / 1 | $40.00 to $110.00 | $40 to $110 | Estimate | g.tec ships from Austria | WAIT |
<!-- /auto -->

## 5. Which vendors cost least

### Electronic parts: orders 1 and 2

<!-- auto:plans -->
Buy-now parts only. The last column adds a tariff of up to 15 %, assumed.

| Plan | Parts | Shipping | Delivered | Comment |
|---|---|---|---|---|
| **Everything at Digi-Key** | $359 to $481 | $0 to $7 | $359 to $560 | **Cheapest and one parcel**, if it can supply the SST-10-IRD-B130H-V810 |
| Digi-Key, and the Luminus LED elsewhere | $359 to $481 | $0 to $25 | $359 to $578 | What orders 1 and 2 assume |
| Everything at Mouser | $359 to $481 | $0 to $12 | $359 to $565 | No Mouser price was found for most of these parts, so prices are assumed equal |
| Split between Digi-Key, Mouser and Avnet | $359 to $481 | $10 to $45 | $369 to $598 | Three parcels. Avnet's $68.85 Nucleo saves less than its shipping |
<!-- /auto -->

**Choose Digi-Key for everything it has.** Part prices differ little, so a second parcel costs more than it saves. Move to a split only if Digi-Key is out of stock.

- **Minimum order:** none was found at Digi-Key or Mouser for stocked parts.
- **Free shipping:** sources disagree. Digi-Key's page shows $6.99 ground; an undated page says free over $50. For Mouser, $60, $90 and $100 were all seen. The totals allow for paying.
- **Tariffs:** Digi-Key and Mouser add them by part, in the cart. The totals allow up to about 15 % of goods.

### Made parts: orders 3 and 5

All figures are estimates. No file was uploaded for a quote.

<!-- auto:made -->
| Plan | Order 3 | Order 5 | Parcels | Comment |
|---|---|---|---|---|
| **JLCPCB, JLC3DP and JLCCNC together** | $161 to $457 | $827 to $2,930 | 1 each | **Recommended.** Their pages say orders can share one parcel. Tariff included |
| PCBWay, everything | $200 to $550 | $950 to $3,000 | 1 each | Same tariffs. A $25 minimum applies to small parts |
| Xometry or Protolabs, with boards from a US maker | $450 to $1,200 | $2,000 to $6,000 | 2 each | No import tariff if made here. Faster. Confirm where the parts are made |
| Craftcloud for prints, others elsewhere | $250 to $600 | $1,000 to $3,300 | 2 to 3 each | Good for one print, weak for a mixed set |
| Local printer for the shell, JLCPCB for boards | $200 to $520 | Not suitable | 2 | Best if you or a friend has a large printer: about $6 of plastic |
<!-- /auto -->

**A second order is cheaper in one case:** if someone can print the shell locally for under about $80, take it out of order 3. Its size sets most of the shipping charge.

## 6. Lab equipment choices

### Measuring the LEDs

The main question is light per watt of the near-infrared LED when warm. The [test plan](../design/tile/led-bench-test.md) sets the pass limit at 55 % and the fail limit at 47 %, as revised on 2026-12-26. The datasheet predicts 59 % typical and 45 % at worst.

**Expect a close result.** The typical figure is only 4 points above the limit, and the reduced kit has a doubt of about 4 points. The kit can tell a bad LED (45 %) from a typical one. It may not settle a pass alone, so allow for the lab check.

| Choice | Cost | Accuracy | Verdict |
|---|---|---|---|
| **Reduced kit (order 7)** | Order 7 total, below | About ±7 % of reading, assumed | **Do this first** |
| Reduced kit, and a lab measures 4 of the same coupons | Add $500 to $2,500 | About ±3 to 5 %, assumed | **Likely needed**, to settle the pass limit |
| Lab measures 12 coupons (N6) | $1,000 to $5,000 | Lab's stated figure | Good if you never need the kit again |
| Rent a source meter, buy a spectrometer, use the reduced kit | Add $2,200 to $3,100 | Better current, adds spectrum | Later |
| Buy the full bench in the test plan, new | $25,000 to $50,000 | About ±3 to 5 % | No |
| Buy the full bench used | $12,000 to $25,000 | Unknown until recalibrated | No |

The full bench is an estimate built on three prices seen: a sphere alone from about $6,000, a new Keithley 2450 at $7,140 to $7,880, and a spectrometer at $1,820 to $2,088.

**The reduced first test**

1. Solder three coupons each of the Luminus, Cree XP-L, ams and Cree 2835 LEDs.
2. Bolt a coupon to the heated aluminium block. Hold it at 25, then 60 °C, using a thermocouple.
3. Drive it from the bench supply through a resistor. Read voltage at the LED's own sense wires.
4. Place the LED in the opening of the sphere sensor. Read light at 20, 90, 120 and 350 mA. The ams part may not run below 100 mA.
5. Divide light by electrical power.

**What is lost against the test plan's limits**

| Point | Effect |
|---|---|
| Doubt of about ±7 % | ±4 points at the 55 % limit. **Call it a pass at 59 % or more, and a fail under 44 %.** Between them, send the same coupons to a lab |
| Three samples, not ten | Cannot show what 90 % of a lot will do. It gives a direction, not a formal pass |
| Steady light, no 20 ms pulses | The LED warms itself. Correct with its voltage, measured first at 1 mA through a resistor |
| No spectrum | Wavelength is only recorded, not judged, in the plan. The sensor's setting then rests on the datasheet value |
| No 1,000 hour test, evenness scan or hair test | Do these after the first result. They need an oven and a scanning stage, not priced here |

The ±7 % combines about 3 to 5 % for the sensor and 5 % for light missed at the opening. Both are assumed. Ask Thorlabs (question 10).

<!-- auto:order7 -->
**Order total: $2,432 to $4,548.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| G1 | [Integrating sphere power sensor](https://www.thorlabs.com) | Thorlabs **S142C** Silicon; 350 to 1100 nm and a 12 mm opening are not confirmed | 1 / 1 | $1200.00 to $1800.00 | $1,200 to $1,800 | Estimate. Quote | Its 5 mm sister S140C is $1,325 at a reseller. The LED must sit in the opening. Substitute: S140C loses light from a wide-angle LED | CHECK IF YOU HAVE IT |
| G2 | [Power meter for the sensor](https://www.ebay.com/p/1242078464) | Thorlabs Any meter that takes the sensor | 1 / 1 | $500.00 to $1600.00 | $500 to $1,600 | Estimate. Quote | The PM100D is obsolete; used units were seen at $1,140 to $2,305. Substitute: USB interface in place of a console | CHECK IF YOU HAVE IT |
| G3 | [Safety glasses](https://thorlabs.com/catalogPages/v20/1235.pdf) | Thorlabs **LG4** 625 to 850 nm OD 4 or more | 2 / 2 | $156.10 to $195.00 | $312 to $390 | Search extract | Price is from an old catalogue. NEEDED BEFORE ANY NEAR-INFRARED LED IS LIT. Substitute: Other glasses rated for 650 to 850 nm | CHECK IF YOU HAVE IT |
| G4 | Light-tight box with a lid switch | Any Microswitch cuts the LED supply | 1 / 1 | $25.00 to $60.00 | $25 to $60 | Estimate | - | CHECK IF YOU HAVE IT |
| G5 | [Bench power supply](https://transcat.com/siglent-spd1305x-single-output-power-supply) | Siglent **SPD1305X** 30 V, 5 A, 1 mA steps | 1 / 1 | $285.00 to $328.00 | $285 to $328 | Search extract | 5 V for the boards, constant current for the LEDs. Substitute: Any 30 V, 3 A supply | CHECK IF YOU HAVE IT |
| G6 | Two multimeters | Any 0.1 mV and 0.1 mA steps | 2 / 2 | $45.00 to $150.00 | $90 to $300 | Estimate | One reads volts at the LED, one reads current. Substitute: Any 6,000-count meter | CHECK IF YOU HAVE IT |
| S10 | Shipping | - | 1 / 1 | $20.00 to $70.00 | $20 to $70 | Estimate | - | CHECK IF YOU HAVE IT |
<!-- /auto -->

### Other equipment

<!-- auto:order8 -->
**Order total: $1,350 to $2,578.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| Q1 | Oscilloscope with short-spring probe | Any 100 MHz or more, 20 MHz limit | 1 / 1 | $350.00 to $500.00 | $350 to $500 | Estimate | The $439 Rigol DHO804 is 70 MHz, below the stated need. Substitute: Borrow | CHECK IF YOU HAVE IT |
| Q2 | [Current probe](https://www.sainsmart.com/products/micsig-cp503b-current-probe) | Micsig **CP503B** DC to 50 MHz, 5 and 30 A, BNC | 1 / 1 | $599.99 to $673.19 | $600 to $673 | Search extract | This is the purchase price. Rental is by quote only. Used once, so borrow or rent if you can. Substitute: Rent a Tektronix TCP0030A | RENT/OUTSOURCE |
| Q3 | [Pocket spectrum analyser and home-made loop](https://www.elektor.com/products/tinysa-ultra-zs407-spectrum-analyzer) | tinySA **Ultra+ ZS407** 0.1 MHz to 6 GHz | 1 / 1 | $140.00 to $360.00 | $140 to $360 | Search extract | Shows the frequency and its spread. Too crude for the later radio test. Substitute: Siglent SSA3021X, $1,395 or more, with SRF5030T probes, $535 | CHECK IF YOU HAVE IT |
| Q4 | Soldering station and magnifier | Any Fine tip | 1 / 1 | $100.00 to $250.00 | $100 to $250 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| Q5 | Solder, flux, braid, fine wire | Any | 1 / 1 | $25.00 to $50.00 | $25 to $50 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| Q6 | [Digital force gauge, 50 N](https://www.zoro.com/pce-instruments-digital-force-gauge-05-to-50-n-pce-fm-50n/i/G504852409) | PCE **PCE-FM 50N** 0.01 N steps | 1 / 1 | $70.00 to $515.00 | $70 to $515 | Search extract | $489 at Zoro. The low figure is an estimate for a hobby gauge. Substitute: Hobby gauge checked with known weights | CHECK IF YOU HAVE IT |
| Q7 | Caliper, dial gauge, 40.0 mm gauge | Any 0.01 mm steps | 1 / 1 | $45.00 to $150.00 | $45 to $150 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| Q8 | Shipping | - | 1 / 1 | $20.00 to $80.00 | $20 to $80 | Estimate | - | CHECK IF YOU HAVE IT |
<!-- /auto -->

- **Current probe:** the costliest single item for the noise test, and used for one step. Borrow or rent it.
- **Signal generator:** wait. The first two noise steps do not need it.
- **Renting:** Transcat, TestEquity and Electro Rent offer it. None publishes a price. Ask for one week, with shipping both ways.

## 7. Parts that could not be bought, or not priced

<!-- auto:notcounted -->
| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| N1 | EEG test board | Own design Two boards and a battery supply | 2 / 2 | Quote | - | Estimate | Cannot be priced until it is designed. Substitute: TI ADS1299EEGFE-PDK is not recommended | WAIT: EEG chip decision, OI-EEGNET-29 |
| N2 | [Near-infrared LED, large](https://www.ushio.eu/?p=22902) | Ushio **SMBB830D-1100** 830 nm, 5 x 5.2 mm | 12 / 12 | Quote | - | Search extract. No seller or price found | Too big for the light board. Buy only if the Luminus part fails. Substitute: OSA OCI-490-20 at about $20 | WAIT: Luminus result |
| N3 | [Near-infrared LED, baseline](https://www.ushio.eu/?p=22902) | Ushio **SMT830** 830 nm, fits the present board | 12 / 12 | Quote | - | Search extract. No seller or price found | Its datasheet already shows 34 %, far below the limit. Substitute: None | WAIT: Luminus result |
| N4 | [Near-infrared LED, small chip](https://www.digikey.hk/en/products/detail/luminus-devices-inc/SST-06-IRD-B80-Q810/10521407) | Luminus **SST-06-IRD-B80-Q810** 810 nm | 12 / 0 | Quote | - | Search extract. Obsolete; $32.84 shown | Do not buy. 45 % is below the fail limit. Substitute: SST-10-IRD | WAIT: Nothing: drop it |
| N5 | [Near-infrared LED, older flux group](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-10-IRD-B130H-S810/14318420) | Luminus **SST-10-IRD-B130H-S810** 810 nm, only 475 mW guaranteed | 12 / 0 | $4.00 to $4.16 | - | Search extract. 2,344 seen on one page, obsolete on another | At 475 mW and 3.0 V it gives 45 %, so a poor result would prove nothing about the V group. Substitute: SST-10-IRD-B90H-S810: more stock, same weak guarantee | WAIT: Only if L1 cannot be had |
| N6 | [Photometry lab measures 12 coupons](https://www.intertek.com/lighting/photometric-radiometric-testing/) | Light, volts and spectrum at 660 and 810 nm, coupon at 25 and 60 C | 1 / 1 | $1000.00 to $5000.00 | $1,000 to $5,000 | Estimate. Quote | No lab publishes a price. Many only measure visible light | RENT/OUTSOURCE: Coupons built |
| N7 | [Precision source meter](https://www.transcat.com/keithley-2450-for-rent-interactive-digital-sourcemeter) | Keithley **2450** Four-wire, 1 A | 1 / 1 | $400.00 to $1000.00 | $400 to $1,000 | Estimate. Quote | Rental for one month. New $7,140 to $7,880; used from $5,895. Substitute: Bench supply and two meters | RENT/OUTSOURCE |
| N8 | [Spectrometer](https://www.edmundoptics.com/p/ocean-st-nir-microspectrometer/56522/) | Ocean Optics **ST-NIR** 645 to 1085 nm, 3.7 nm resolution as listed | 1 / 1 | $1820.00 to $2088.38 | $1,820 to $2,088 | Search extract | One unit covers 660 and 810 nm, but misses the 1 nm in the plan. Substitute: Ask the lab for one spectrum of each type | RENT/OUTSOURCE |
<!-- /auto -->

- **Support arm:** nothing to buy. It is a concept only, by the principal's decision.
- **Cap spring (P8):** no stock part was found. The space is only 0.7 mm wide all round, and the spring must close to 1.5 mm. A stacked wave spring is likeliest; three small springs would need a design change.
- **Shell layers (P6, P7):** the makers are not chosen.
- **Cut-cable and flat-plate tests:** the weight report names them, but neither has a design to buy for.

## 8. Assumptions and how firm the prices are

<!-- auto:firm -->
| Evidence for the price | Lines | High figure, US dollars |
|---|---|---|
| Seller's page opened and read | 1 | $12 |
| Seen in a search result only | 20 | $3,296 |
| Estimate, or a quote is needed | 52 | $11,003 |
<!-- /auto -->

- **Digi-Key pages refuse automated reading.** Their prices come from search extracts, some from other countries' pages. Stock figures disagreed between pages.
- **An estimate is a judgement, not an offer.** Check every price in the cart.
- **Tariffs change often.** JLCPCB's page gives 35 to 92.5 % in all, highest on metal, as read on 2026-12-26.
- **Five extra LEDs of each type** cover soldering losses. The test plan asks for 12.
- **Weight test:** agree consent and a stopping rule before anyone wears the shell.
- **Mains and heat:** a bench supply powers the heated block. Never leave it unattended.

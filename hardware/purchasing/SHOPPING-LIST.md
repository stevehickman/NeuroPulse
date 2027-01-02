# Shopping list: prototype and test parts

**Status:** Working draft, 2026-12-26, updated 2026-12-30 for the 45 mm module. Nothing has been ordered.

**ON HOLD (the principal, 2026-12-26):** buy nothing until the list is complete through a working prototype and a budget is set from it. "BUY NOW" below means only that the item will not change.

**Whole budget, through two tested helmets:** [BUDGET.md](BUDGET.md). It counts each row below once, or says why it is left out.

**Scope:** Parts and equipment for prototypes and bench tests only. **These are prototype purchase prices, not product cost.** `NP-COST-001` is not affected.

**Files:** [shopping-list.csv](shopping-list.csv) holds every row. [totals.ts](totals.ts) builds the tables and totals here from it; `bun hardware/purchasing/totals.ts --check` confirms they agree. The `cart-*.csv` files hold quantity, part number and reference for each vendor.

**Prices:** United States dollars, delivered in the United States. **Sales tax is excluded.** Most prices come from search results, not from the seller's own page. Section 8 says how firm they are.

## 1. Summary

<!-- auto:summary -->
**Buy now: $425 to $880, delivered. Everything on the list: $6,732 to $14,958.**

| Status | Total, US dollars |
|---|---|
| BUY NOW | $425 to $880 |
| WAIT | $2,368 to $6,689 |
| CHECK IF YOU HAVE IT | $3,339 to $6,716 |
| RENT/OUTSOURCE | $600 to $673 |
| **Everything, if you own none of it** | **$6,732 to $14,958** |
<!-- /auto -->

- **Orders 1 to 4 come first, once the hold is lifted.** Order 2 disappears if Digi-Key can supply the Luminus LED.
- **Send the Luminus message in section 2 first.** That LED decides whether the helmet needs a fan. No seller was found for its exact number.
- **Do not power a near-infrared LED until the safety glasses have arrived** (G3). The light cannot be seen.
- **The test piece has to be drawn again at 45 mm.** Its rows (T1 to T9, P5 to P9, P11) are allowances until then. **Do not order from any 40 mm drawing.**
- **The old trial shell is out of the cart.** The new one (M3), its soft edges (M6) and three forehead pads (M7) are planned items.
- **The LED rows here are for the bench test only.** The standard 16 modules need 560 near-infrared and 576 red LEDs, or 630 and 648 with two spare modules. [BUDGET.md](BUDGET.md) counts the LEDs of two helmets, in steps 3A, 3C and 4.
- **Corrected on 2026-12-26** from [I-purchase-changes.md](../design/review/I-purchase-changes.md): one near-infrared LED type instead of several, the notched shell, and the missing test-piece parts. Prices of the new rows are my estimates.
- **Fill in what you already have.** The "check" rows are lab gear and may cost you nothing.
- **The LEDs cannot be judged without light-measuring gear.** That is not in the buy-now total. If you have none, start with the small kit in order 7, and allow $500 to $2,500 more for a lab check. Do not buy a full light lab (section 6).

<!-- auto:orders -->
| Order | With | Total, US dollars | Of which buy now |
|---|---|---|---|
| 1 | Digi-Key, electronic parts | $322 to $500 | $256 to $367 |
| 2 | Luminus near-infrared LED, by quote | $50 to $160 | $50 to $160 |
| 3 | JLCPCB group, coupon boards and trial shell | $153 to $515 | $59 to $225 |
| 4 | Local shops and one meter | $151 to $258 | $60 to $128 |
| 5 | JLCPCB group, three-socket test piece | $899 to $3,208 | Nothing |
| 6 | Small parts for the test piece | $861 to $2,171 | Nothing |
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
| 2. Weight test | Trial shell, soft edges, pads, weights, padding and scale. Bought locally; postage of the shell not counted | M3, M6, M7, W1, W2, W5 to W8 | $156 to $423 |
| 3. LED test, done by a lab | LEDs, then coupon boards, then the lab | L1, L2, S1 to S5; M1, M2, M4, M5; N6 | $1,140 to $5,483, plus fitting the LEDs (quote) |
| 4. Test piece, allowance until it is drawn at 45 mm | Orders 5 and 6, and the gear to test it | Orders 5, 6; G5, G6, Q6, Q7, W4 | $2,324 to $6,752 |
| 5. Converter noise test | Boards and gear. Rent or borrow what is used once | A1, A2, C1; G5, G6, Q1 to Q5, Q8 | $1,842 to $2,819 |

- **Do not buy the light kit (G1 to G4).** The kit, its extras and the lab check it is likely to need come to $3,138 to $7,495. A lab alone costs $1,000 to $5,000, needs no glasses or soldering, and gives a result that can settle the pass limit.
- **Hold the Nucleo boards** until step 5, unless the firmware port needs one sooner.
- **Buy the supply and meters (G5, G6) once.** Steps 4 and 5 both count them, so the two together cost $375 to $628 less than their sum.

## 2. Questions to ask vendors before ordering

### Question 1: the Luminus voltage group

**Why it matters.** The LED comes in two voltage groups. For the same light, the lower one uses about 6 % less power, taking the middle of each group.

**Why you cannot simply order it.** The maker's datasheet (PDS-003127 Rev 05, read 2026-12-26) says individual voltage groups cannot be ordered. The part number fixes only the least light, group V, 565 mW. A large buyer may still be able to agree it, so ask.

| Group, at 350 mA and 25 °C | Volts |
|---|---|
| V9, the one we want | 2.8 to 3.0 |
| Va | 3.0 to 3.2 |

**Send this to Luminus or its distributor:**

> We would like 20 samples, all from one reel, of SST-10-IRD-B130H-V810, with larger quantities possible later. Please could you tell us:
>
> 1. Can we order voltage group V9 only (2.8 to 3.0 V at 350 mA), for samples and for production? At what minimum quantity, price and lead time?
> 2. Which voltage group and flux group is the stock you have now, as shown on the reel label? Can all our samples come from one V9 reel?
> 3. Can we order a higher minimum flux group than V, from W to Z?
> 4. About what share of production falls in V9?
> 5. Can you send efficiency or forward voltage and light output data at 5 to 120 mA, with the LED warm (60 and 80 °C)?
>
> Please also give the price and delivery time for 20 pieces on cut tape.

**If the answer to 1 is no, order anyway.** Record the voltage and flux group on whatever arrives.

### Other questions

| # | Ask | About | Question |
|---|---|---|---|
| 2 | Digi-Key | Nucleo board (A1) | Which silicon revision are the boards in stock? It may not be X (`OI-FWHUB-56`). What is the price at 3 and at 10? |
| 3 | ST | Nucleo board (A1) | How should the board be changed for its external-supply setting? ST's own manual warns that it can be damaged as shipped |
| 4 | Digi-Key | ams red LED (L3) | No longer needed: L3 is dropped |
| 5 | Ushio America | SMBB830D-1100 and SMT830 (N2, N3) | No longer needed: both are dropped |
| 6 | Mill-Max | Contact pin (P1) | Is spring 72 in stock? What is the minimum quantity, and the price for 70? Can you send samples? |
| 7 | JLCPCB | Coupon panel (M1) | What does the drawn panel cost: 100 × 90 mm, 20 coupons, aluminium core, V-scored? |
| 8 | JLCPCB group | Test piece (T1 to T9) | Wait for the 45 mm drawings. Can 0.7 mm walls and 0.5 mm gaps be held? Is 4 mm PETG sheet stocked, and can a skirt be milled on it? Can 0.4 mm aluminium sheet be cut to outline? What tariff applies to the aluminium parts? Can everything go in one parcel? |
| 9 | Spring maker | Cap spring (P8) | Wait for the 45 mm drawing. 3.0 N on a 12 mm post in an 18 mm cap; outside at most about 17.8 mm, inside at least about 12.4; not magnetic. Working and closed heights to follow. Can this be made as a stacked wave spring? What do 10 cost? |
| 10 | Thorlabs | Light sensor (G1, G2) | How accurate is the sensor at 660 and 810 nm with a wide-angle LED in its opening, not a laser beam? Which meter fits it? |
| 11 | Photometry lab | LED measurement (N6) | Send message 8 of [quote-requests.md](quote-requests.md). Its key point: is your error at 810 nm 4 % or better, in writing? |

## 3. Orders to place now

### Order 1: Digi-Key

<!-- auto:order1 -->
**Order total: $322 to $500.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| A1 | [Processor test board](https://www.digikey.com/en/products/detail/stmicroelectronics/NUCLEO-N657X0-Q/25724056) | STMicroelectronics **NUCLEO-N657X0-Q** STM32N657X0 Nucleo-144 board | 3 / 3 | $68.85 to $80.00 | $207 to $240 | Search extract. Digi-Key Bulgaria 244, Australia 937; Avnet US 26 at $68.85. No US Digi-Key price seen | Third board is the spare. Meter check before first power-on. Substitute: None | BUY NOW |
| A2 | [Reader board with headers](https://www.digikey.com/en/products/detail/raspberry-pi/SC0917/16608257) | Raspberry Pi **SC0917** (2648-SC0917-ND) Pico H | 2 / 2 | $5.00 to $5.50 | $10 to $11 | Search extract. 0 on the Mexico page; US stock not seen | Not needed until the EEG board exists, but $10 now saves a shipment. Substitute: Pico with loose headers | BUY NOW |
| L2 | [Red LED, first choice](https://www.digikey.com/en/products/detail/cree-led/XPLAPR-LS-0000-00H01/25891528) | Cree LED **XPLAPR-LS-0000-00H01** XP-L Photo Red S Line, 3.45 mm | 2 / 10 | $3.12 to $3.60 | $31 to $36 | Search extract. 940 on the US highlight page; 400 on the German page; 8 weeks if out | Two are measured. Extra for soldering losses. Substitute: None of equal efficiency seen | BUY NOW |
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
**Order total: $50 to $160.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| L1 | [Near-infrared LED, first choice](https://download.luminus.com/datasheets/Luminus_SST-10-IRD-BxxH_810_Datasheet.pdf) | Luminus **SST-10-IRD-B130H-V810** 810 nm, 130 degrees, at least 565 mW at 350 mA, 2.8 to 3.2 V | 10 / 20 | $2.50 to $6.00 | $50 to $120 | Estimate. No seller found for this exact number | All from one reel or lot; record lot, voltage and flux group. Ten are measured. See 'Questions to ask vendors', question 1. If Digi-Key has it, add it to order 1. Substitute: SST-10-IRD-B90H-V810 (90 degrees), same chip and flux group | BUY NOW |
| S3 | Shipping and tariff | - | 1 / 1 | $0.00 to $40.00 | $0 to $40 | Estimate | Nothing extra if it joins order 1 | BUY NOW |
<!-- /auto -->

### Order 3: JLCPCB group, one parcel

**The coupon panel is drawn** (`hardware/design/tile/coupon/gerbers/`). The shell is no longer in this parcel: print `trial-shell45.stl` locally, and never the two older files.

<!-- auto:order3 -->
**Order total: $153 to $515.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| M1 | [LED coupon panel](https://jlcpcb.com/) | JLCPCB **COUPON-PANEL** Panel 100 x 90 mm: 20 coupons, 14 near-infrared and 6 red; one copper layer, aluminium core 1.6 mm, white mask, V-scored; four-wire pads | 1 / 5 | $3.00 to $9.00 | $15 to $45 | Estimate. 2 to 3 days to make | Layout is drawn: hardware/design/tile/coupon/gerbers/. Page read: metal core from $4 for 5. Several designs on a panel cost more. Substitute: None needed | BUY NOW |
| M2 | [Solder stencil](https://jlcpcb.com/) | JLCPCB **COUPON-STENCIL** 0.12 mm thick, from the panel's F.Paste file | 1 / 1 | $3.00 to $12.00 | $3 to $12 | Page read | From $3 on the maker's page; high figure is an estimate. Substitute: Paste by hand | BUY NOW |
| M4 | Clear sheet, 0.5 mm: polycarbonate, acrylic, silicone | Any One small sheet of each | 1 / 1 | $10.00 to $30.00 | $10 to $30 | Estimate | - | BUY NOW |
| M5 | Holder that keeps the sheet 0.25 mm over the LED, with a white ring | Any | 1 / 1 | $5.00 to $25.00 | $5 to $25 | Estimate | - | BUY NOW |
| M3 | [Trial shell](https://jlcpcb.com/) | JLC3DP **trial-shell45.stl** Lowered temples, seat for a forehead pad, socket outlines outside. 222 x 175.6 x 150.5 mm, 3 mm wall, 222.5 cm3, about 283 g in PETG or 225 g in nylon. Needs a 230 mm bed | 1 / 1 | $60.00 to $150.00 | $60 to $150 | Estimate | Planned, not in a cart. Files: hardware/design/helmet45/structure/. Never order the two older files. At the $0.275 a gram seen for nylon it is about $62. Substitute: Printed at home in PETG for about $6 of plastic | WAIT: Purchase hold |
| M6 | Soft temple edges for the trial shell | Any **trial-shell45-soft-edge.stl** Two strips, 40 mm long, 6 mm high with an 8 mm lap, 1.11 cm3 each. Soft silicone or TPU, about 40 Shore A | 1 / 1 | $10.00 to $50.00 | $10 to $50 | Estimate | One pair. Judged as a small flexible print at a shop minimum. Substitute: Cast in silicone | WAIT: Purchase hold |
| M7 | Forehead pads: foam in three thicknesses, with a thin opaque silicone lip | Any 10, 20 and 30 mm thick, one of each, 12 mm high band, on the 194 mm seat of the shell | 3 / 3 | $8.00 to $30.00 | $24 to $90 | Estimate | Made by hand from soft skin-safe foam and thin silicone sheet. Not drawn; judged | WAIT: Purchase hold |
| S4 | [Shipping for the coupon parcel](https://jlcpcb.com/help/article/combine-shipping-service) | - | 1 / 1 | $20.00 to $60.00 | $20 to $60 | Estimate | The shell is no longer in this parcel. Same range as budget line B204 | BUY NOW |
| S5 | [US tariff, collected by the maker](https://jlcpcb.com/help/article/us-tariff-policy-faq) | - | 1 / 1 | $6.00 to $53.00 | $6 to $53 | Estimate | 35 to 92.5 % of the coupon panels and stencil only. The shell is no longer in this parcel | BUY NOW |
<!-- /auto -->

**One panel is enough.** It holds 14 near-infrared and 6 red coupons, and 12 are measured. Five panels are the least sold. The core is aluminium: the LED's own voltage tells us its temperature, so the board's extra heat resistance matters little.

### Order 4: local shops

<!-- auto:order4 -->
**Order total: $151 to $258.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| W1 | [Ballast, steel stick-on weights](https://www.walmart.com/ip/1087034294) | Any 1/4 oz pieces, lead-free, 9 lb (4.1 kg) box | 1 / 1 | $22.99 to $35.99 | $23 to $36 | Search extract | The proposed plan for the new shell needs up to 245 pieces at 2.0 kg; the box holds about 575. Bought locally, no shipping. Substitute: Steel shot in bags, taped on | BUY NOW |
| W2 | Foam sheet for the 50 and 56 mm ear cup discs | Any About 20 mm foam | 1 / 1 | $5.00 to $15.00 | $5 to $15 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| W5 | Foam sheet for fit padding | Any 3, 5 and 8 mm, one of each, about A4, soft, skin safe | 1 / 1 | $12.00 to $30.00 | $12 to $30 | Estimate | - | BUY NOW |
| W6 | Rubber or foam edge strip | Any 1 m | 1 / 1 | $5.00 to $12.00 | $5 to $12 | Estimate | - | BUY NOW |
| W7 | Wide cloth tape or net | Any One roll | 1 / 1 | $5.00 to $15.00 | $5 to $15 | Estimate | - | BUY NOW |
| W8 | Kitchen scale to 3 kg | Any | 1 / 1 | $12.00 to $25.00 | $12 to $25 | Estimate | - | CHECK IF YOU HAVE IT |
| W3 | Aluminium block for the heat stage | Any About 100 x 100 x 12 mm | 1 / 1 | $15.00 to $35.00 | $15 to $35 | Estimate | Drill for resistors and a thermocouple. Substitute: Old heat sink with a flat face | BUY NOW |
| W4 | [Four-channel thermocouple meter](https://perfectprime.com/products/tc9815) | Perfect-Prime **TC9815** Type K; comes with four 90 cm probes | 2 / 2 | $36.99 to $39.99 | $74 to $80 | Search extract | One reads four points. Two read a whole tile. Substitute: Any type K meter with two channels or more | CHECK IF YOU HAVE IT |
| S6 | Shipping for the meter | - | 1 / 1 | $0.00 to $10.00 | $0 to $10 | Estimate | - | CHECK IF YOU HAVE IT |
<!-- /auto -->

## 4. Orders to place later

### Order 5: JLCPCB group, three-socket test piece

**Drawing pending.** The sizes settled on 2026-12-26 were for the 40 mm module and are out of date. Prices are allowances. Order it all in one parcel, once it is drawn at 45 mm and the hold is lifted. The number of each part in [test-piece.md](../design/cad/test-piece/test-piece.md) §3 is a guide only.

**Still open before ordering**

| Item | What is missing |
|---|---|
| Every made part (T1 to T9) | A drawing at 45 mm |
| Cap spring (P8) | A part, and its new heights |
| Film heater (T7) | A drawing of its track |
| Cooled block (P14) and drop guide (P15) | A drawing |
| Mu-metal offcut, 0.2 mm (P5) | A source |
| 0.7 mm printed walls (T1) | The print shop's word that it can hold them |
| Seat step of 0.15 mm | Safety's answer (`OI-HEXTILE-28`) |
| Carbon sandwich and graphite film (P6, P7) | A maker |

<!-- auto:order5 -->
**Order total: $899 to $3,208.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| T1 | SLS nylon parts of the test piece | JLC3DP **test-piece SLS set** To be drawn again: frame, base, bodies and blank for the 45 mm module, 14 mm deep | 1 / 1 | $57.00 to $183.00 | $57 to $183 | Estimate | Allowance, not a quote: old range plus 11 %, for a wider and shallower part. Do not print the 40 mm files. 0.7 mm walls and 0.5 mm gaps: ask the maker to confirm. Substitute: MJF PA12 | WAIT: Drawing pending at 45 mm; purchase hold |
| T2 | [Spring leaves, milled acetal](https://jlccnc.com/help/article/cnc-machining-ordering-guidelines) | JLCCNC **leaf, three designs** To be drawn again. About 22 pieces, leaf 12 mm wide, on a longer side; three designs still wanted | 1 / 1 | $200.00 to $600.00 | $200 to $600 | Estimate | Allowance, not a quote: same number and width, so the old range. Over 20 pieces goes to a manual quote. Must not be printed. Substitute: None | WAIT: Drawing pending at 45 mm; purchase hold |
| T3 | Aluminium parts | JLCCNC **tile-plate, post, post-cap, spring-collar, heat-insert** To be drawn again, 3 of each, 15 pieces. Post 12, cap 18, insert 23, plate 45 mm and tapered 1.7 to 0.4 | 1 / 1 | $210.00 to $600.00 | $210 to $600 | Estimate | Allowance, not a quote: old range plus 5 to 9 % for larger blanks and the tapered plate. Aluminium carries the highest US tariff. Substitute: 6061 for 6082 | WAIT: Drawing pending at 45 mm; purchase hold |
| T4 | Window blanks | JLCCNC **window-blank x3** To be drawn again at 45 mm. Milled PETG with a skirt at each catch, from 4 mm sheet | 1 / 1 | $80.00 to $250.00 | $80 to $250 | Estimate | Allowance, not a quote: old range plus 7 to 9 %. Not every maker stocks PETG. Substitute: Polycarbonate, for fit only | WAIT: Drawing pending at 45 mm; purchase hold |
| T5 | Squeeze blade | JLCCNC **squeeze-blade** Steel, 8 x 10 x 18 mm | 1 / 1 | $20.00 to $60.00 | $20 to $60 | Estimate | The blade may still fit. Check it against the new catch pocket. Substitute: Aluminium | WAIT: Drawing pending at 45 mm; purchase hold |
| T6 | [Bare contact and target boards](https://jlcpcb.com/) | JLCPCB **contact-board, target-sheet** To be drawn again: contact field moved out, 45 mm outline. 5 of each is the least | 1 / 1 | $12.00 to $50.00 | $12 to $50 | Estimate | Allowance, not a quote: small boards at the least charge, so the old range. The thin one can be a flexible board | WAIT: Drawing pending at 45 mm; purchase hold |
| T7 | [Film heater, made as a flexible circuit](https://jlcpcb.com/) | JLCPCB **heater-flex** Hexagon for the 45 mm plate, at most 2.0 mm thick, about 20 ohm copper track. The power is to be set again | 3 / 5 | $3.00 to $10.00 | $15 to $50 | Estimate | Layout not drawn. Flexible boards from $2 for 5. A bought 25.4 mm square, $76 to $160, now fits more easily. Substitute: Resistance wire glued in a zigzag | WAIT: Drawing pending at 45 mm; purchase hold |
| T8 | Light plates and contact spacers | JLCPCB **light-board, contact-spacer** To be drawn again: light plate 45 mm, 0.4 mm aluminium, 3 alike. Spacer: 1.0 mm FR4, about 18.2 x 8.6 mm, 3 needed, 5 made | 1 / 1 | $45.00 to $165.00 | $45 to $165 | Estimate | Allowance, not a quote: old range plus 10 %. The plates go with T3. Substitute: None | WAIT: Drawing pending at 45 mm; purchase hold |
| T9 | Mould for the seal lips | JLC3DP **lip mould, lower and upper** To be drawn again for the 45 mm outline. Smooth resin, for five lips of 40 Shore A silicone | 1 / 1 | $25.00 to $80.00 | $25 to $80 | Estimate | Allowance, not a quote: old range plus 14 to 25 % for the longer lip | WAIT: Drawing pending at 45 mm; purchase hold |
| S7 | Shipping, one combined parcel | - | 1 / 1 | $35.00 to $90.00 | $35 to $90 | Estimate | - | WAIT: Drawing pending at 45 mm; purchase hold |
| S8 | [US tariff, collected by the maker](https://jlcpcb.com/help/article/us-tariff-policy-faq) | - | 1 / 1 | $200.00 to $1080.00 | $200 to $1,080 | Estimate | 35 % at least; aluminium and steel up to 92.5 %. Raised with the parts | WAIT: Drawing pending at 45 mm; purchase hold |
<!-- /auto -->

### Order 6: small parts for the test piece

Place this with order 5. It needs about five sellers, because no one of them carries everything.

<!-- auto:order6 -->
**Order total: $861 to $2,171.**

| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| P1 | [Spring contact pin](https://www.mill-max.com/products/datasheet/0921-1-15-20-72-14-11-0) | Mill-Max **0921-1-15-20-72-14-11-0** Low-force spring 72, 1.40 mm stroke, 1.27 usable here | 60 / 70 | $0.50 to $1.60 | $35 to $112 | Estimate. No seller found for this exact number. The -75 sister is $0.48 at 100 on Digi-Key Mexico, in dollars | Ask for stock and minimum quantity, and for a pin with 1.40 mm or more of usable travel, about 6.3 mm or less overall. Substitute: 0921-1-15-20-75-14-11-0 for fit only: its spring is stiffer, so the force tests would be wrong | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P2 | [Fine thermocouples](https://www.digikey.com/en/products/detail/omega/5TC-TT-K-36-36/25640674) | Omega **5TC-TT-K-36-36** Type K, 36 AWG, 0.9 m; believed to be a pack of five | 3 / 3 | $115.51 to $130.00 | $347 to $390 | Search extract. 80 in stock | Six points a tile: three packs test two tiles at once, four test all three. Glass-braid types are likely too thick for the 0.8 mm holes. Substitute: Make them from a reel of 36 AWG wire, about $60 to $100 | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P3 | [Thermal pad](https://www.digikey.com/en/products/detail/t-global-technology/TG-A6200-100-100-0-5/10464935) | t-Global **TG-A6200-100-100-0.5** 0.5 mm, 6.2 W/m·K, 100 x 100 mm | 1 / 1 | $8.00 to $11.00 | $8 to $11 | Search extract. 291 on the Canadian page | Judged from 11.07 Canadian dollars. One sheet gives over 20 discs of 18 mm. Substitute: Any 6 W/m·K pad | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P4 | [Thermal epoxy](https://www.digikey.com/en/products/detail/mg-chemicals/8329TCS-6ML/6035512) | MG Chemicals **8329TCS-6ML** Two-part, 1.4 W/m·K, 6 ml | 1 / 1 | $26.45 to $38.04 | $26 to $38 | Search extract | Substitute: Any thermal epoxy of 1 W/m·K or better | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P5 | Mu-metal, 0.2 mm annealed, between plastic films | Shield maker, offcut Three discs of 34 mm (old size, the insert is now 23), 0.5 mm thick in all | 3 / 1 | $30.00 to $120.00 | $30 to $120 | Estimate. Quote | Two layers of 0.10 mm foil add a joint and are not the same | WAIT: Purchase hold; offcut to be found; disc size pending |
| P6 | Palladium cloth sample | To be chosen Three 34 mm (old size, the insert is now 23) discs | 1 / 1 | $0.00 to $120.00 | $0 to $120 | Estimate. Quote | Ask for a free sample. Substitute: Nickel-copper cloth, for heat only | WAIT: Purchase hold; maker not chosen; disc size pending |
| P7 | Carbon and foam sandwich, and graphite film | To be chosen Three 34 mm (old size, the insert is now 23) discs of each | 1 / 1 | $50.00 to $190.00 | $50 to $190 | Estimate. Quote | Substitute: Solid carbon sheet | WAIT: Purchase hold; maker not chosen; disc size pending |
| P8 | [Cap spring](https://www.centuryspring.com/manufacturing-services/prototyping-and-rapid-prototyping) | Custom **CAP-SPRING** 3.0 N, on a 12 mm post in an 18 mm cap. Outside at most about 17.8 and inside at least about 12.4, by the old clearances; free and closed heights to be set again | 3 / 10 | $10.00 to $50.00 | $100 to $500 | Estimate. 1 to 2 weeks | No stock part found. The room beside the post is wider than before, 3 mm in place of 1, so a stock spring is more likely. Substitute: Weights on the cap, for the heat test alone | WAIT: Purchase hold; drawing pending at 45 mm; no part chosen, see question 9 |
| P9 | [Screws, nuts, inserts and pins](https://www.mcmaster.com/products/inserts/threaded-insert-type~heat-set/) | Any 20 M1.6 x 3 and 12 M2 x 6 countersunk, 6 M3 x 10, 6 M3 heat-set inserts for 4.0 holes, M2 nuts, 2 M6 nuts, 3 pins 1.2 x 14.8, 3 M3 x 12 with nuts | 1 / 1 | $52.00 to $105.00 | $52 to $105 | Estimate | Seven small packs. Substitute: Any | WAIT: Purchase hold; counts follow the redrawn test piece |
| P10 | [Silicone, 40 Shore A, with mould release and resin sealer](https://sculpturesupply.com/products/smooth-sil-940) | Smooth-On **Smooth-Sil 940** Two-part casting silicone, trial or quart size, for five seal lips | 1 / 1 | $55.00 to $100.00 | $55 to $100 | Estimate | Quart $53.95. Some resins stop silicone from setting, so seal the mould. Substitute: Mold Star or similar, 40 Shore A | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P11 | [Tungsten putty ballast](https://maximum-velocity.com/product/tungsten-putty-1-ounce) | Maximum Velocity 1 oz. Brings three dummy modules to 22 g each; the amount needed follows the new bodies | 1 / 1 | $6.25 to $14.95 | $6 to $15 | Search extract | Confirm density is 9 g/cm3 or more. Substitute: Tungsten sheet | WAIT: Purchase hold; drawing pending at 45 mm |
| P12 | Wig, dye, sealing coat, small glue, head form, plastic strips 2.3 mm high | Any | 1 / 1 | $55.00 to $125.00 | $55 to $125 | Estimate | Substitute: Any | WAIT: Purchase hold; test piece to be redrawn at 45 mm |
| P13 | Recorder and drop sensor | Any Recorder of 20 lines at once, 10 us or faster, with 20 pull-ups; shock sensor of 200 g or more, 1 kHz or faster | 1 / 1 | $30.00 to $90.00 | $30 to $90 | Estimate | Tests 7 and 9 of test-piece.md. Check that the Pico H has enough pins. Substitute: Any 20-line logic recorder | WAIT: Purchase hold |
| P14 | Cooled aluminium block, 30 mm face | Any With an ice bath or fan | 1 / 1 | $10.00 to $45.00 | $10 to $45 | Estimate | Test 14 of test-piece.md. Not drawn | WAIT: Purchase hold; not drawn |
| P15 | Drop guide of 1 m with a hard stop | Any | 1 / 1 | $15.00 to $50.00 | $15 to $50 | Estimate | - | WAIT: Purchase hold; not drawn |
| P16 | Copper shim, 0.15, 0.20 and 0.25 mm | Any One small sheet of each, for 2 mm discs | 1 / 1 | $12.00 to $40.00 | $12 to $40 | Estimate | - | WAIT: Purchase hold |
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
| **Everything at Digi-Key** | $306 to $425 | $0 to $7 | $306 to $496 | **Cheapest and one parcel**, if it can supply the SST-10-IRD-B130H-V810 |
| Digi-Key, and the Luminus LED elsewhere | $306 to $425 | $0 to $25 | $306 to $514 | What orders 1 and 2 assume |
| Everything at Mouser | $306 to $425 | $0 to $12 | $306 to $501 | No Mouser price was found for most of these parts, so prices are assumed equal |
| Split between Digi-Key, Mouser and Avnet | $306 to $425 | $10 to $45 | $316 to $534 | Three parcels. Avnet's $68.85 Nucleo saves less than its shipping |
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
| **JLCPCB, JLC3DP and JLCCNC together** | $153 to $515 | $899 to $3,208 | 1 each | **Recommended.** Their pages say orders can share one parcel. Tariff included |
| PCBWay, everything | $200 to $550 | $950 to $3,000 | 1 each | Same tariffs. A $25 minimum applies to small parts |
| Xometry or Protolabs, with boards from a US maker | $450 to $1,200 | $2,000 to $6,000 | 2 each | No import tariff if made here. Faster. Confirm where the parts are made |
| Craftcloud for prints, others elsewhere | $250 to $600 | $1,000 to $3,300 | 2 to 3 each | Good for one print, weak for a mixed set |
| Local printer for the shell, JLCPCB for boards | $200 to $520 | Not suitable | 2 | Best if you or a friend has a large printer: about $6 of plastic |
<!-- /auto -->

**The shell is now planned as a local print,** so order 3 no longer needs to ship it.

## 6. Lab equipment choices

### Measuring the LEDs

The main question is P: the light per watt of the warm near-infrared LED, times the share that the window lets through. The [test plan](../design/tile/led-bench-test.md) says go at 52 % or more, stop under 47 %, and a part pass between.

**Expect a close result.** A typical LED behind a window that passes 90 % gives 53.0 %, one point above "go". Even a lab with an error of 4 % has a doubt of 2 points, and doubt counts against us. So a part pass is as likely as a go. The reduced kit has a doubt of nearly 4 points and cannot settle it.

| Choice | Cost | Accuracy | Verdict |
|---|---|---|---|
| **Reduced kit (order 7)** | Order 7 total, below | About ±7 % of reading, assumed | A quick look only. It cannot decide |
| Reduced kit, and a lab measures 4 of the same coupons | Add $500 to $2,500 | About ±3 to 5 %, assumed | Costs more than the lab alone |
| Lab measures 12 coupons (N6) | $1,000 to $5,000 | Lab's stated figure | **Do this** |
| Rent a source meter, buy a spectrometer, use the reduced kit | Add $2,200 to $3,100 | Better current, adds spectrum | Later |
| Buy the full bench in the test plan, new | $25,000 to $50,000 | About ±3 to 5 % | No |
| Buy the full bench used | $12,000 to $25,000 | Unknown until recalibrated | No |

The full bench is an estimate built on three prices seen: a sphere alone from about $6,000, a new Keithley 2450 at $7,140 to $7,880, and a spectrometer at $1,820 to $2,088.

**The reduced first test**

1. Solder three coupons each of the Luminus and Cree XP-L LEDs.
2. Bolt a coupon to the heated aluminium block. Hold it at 25, then 60 °C, using a thermocouple.
3. Drive it from the bench supply through a resistor. Read voltage at the LED's own sense wires.
4. Place the LED in the opening of the sphere sensor. Read light at 20, 90, 120 and 350 mA.
5. Divide light by electrical power.

**What is lost against the test plan's limits**

| Point | Effect |
|---|---|
| Doubt of about ±7 % | Nearly ±4 points at the 52 % limit. Only 56 % or more is a clear go, and only under 43 % a clear stop |
| Three samples, not ten | Gives a direction, not a decision |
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
| Q7 | Caliper, dial gauge, 45.0 mm gauge | Any 0.01 mm steps | 1 / 1 | $45.00 to $150.00 | $45 to $150 | Estimate | Substitute: Any | CHECK IF YOU HAVE IT |
| Q8 | Shipping | - | 1 / 1 | $20.00 to $80.00 | $20 to $80 | Estimate | - | CHECK IF YOU HAVE IT |
<!-- /auto -->

- **Current probe:** the costliest single item for the noise test, and used for one step. Borrow or rent it.
- **Signal generator:** wait. The first two noise steps do not need it.
- **Renting:** Transcat, TestEquity and Electro Rent offer it. None publishes a price. Ask for one week, with shipping both ways.

## 7. Parts that could not be bought, or not priced

<!-- auto:notcounted -->
| Ref | Item | Part number and key facts | Need / buy | Each, US dollars | Line total | Evidence, stock | Notes and substitute | Status |
|---|---|---|---|---|---|---|---|---|
| L3 | [Red LED, second source](https://www.digikey.com/en/products/detail/ams-osram-usa-inc/GH-CSSRM6-24-VAA3-1-1-700-R33/24767014) | ams OSRAM **GH CSSRM6.24-VAA3-1-1-700-R33** OSLON Square Hyper Red, 3.0 mm; not below 100 mA | 0 / 0 | $1.22 to $1.75 | - | Search extract. Conflicting: 1,004 on one page, back order on another | The Swiss page says the maker must approve a quote. If so, drop it. Substitute: GH CSSRM6.24-V8A2-1-1 | WAIT: Nothing: dropped, it does not change the decision |
| L4 | [Red LED, third source](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-20-DR-B120H-AA660/16611106) | Luminus **SST-20-DR-B120H-AA660** SST-20-DR Gen 3, 660 nm. The older B120-V660 is obsolete | 0 / 0 | $1.80 to $2.40 | - | Search extract. 86 (UK) and 540 (Finland); 5 weeks | US price not seen; judged from 1.71 to 1.74 euros. Substitute: None needed | WAIT: Nothing: dropped, it does not change the decision |
| L5 | [Red LED, baseline](https://azcus.digikey.com/en/products/detail/cree-led/JE2835AHR-N-0001A0000-N0000001/16671675) | Cree LED **JE2835AHR-N-0001A0000-N0000001** (2138-JE2835AHR-N-0001A0000-N0000001CT-ND) 2835 body, fits the present board | 0 / 0 | $0.29 to $0.35 | - | Search extract. 46,060 on the highlight page | Cut tape from 1. Avoid the $7 reeling fee. Substitute: Luminus MP-2835-1100-DR | WAIT: Nothing: dropped, it does not change the decision |
| N1 | EEG test board | Own design Two boards and a battery supply | 2 / 2 | Quote | - | Estimate | Cannot be priced until it is designed. Substitute: TI ADS1299EEGFE-PDK is not recommended | WAIT: EEG chip decision, OI-EEGNET-29 |
| N2 | [Near-infrared LED, large](https://www.ushio.eu/?p=22902) | Ushio **SMBB830D-1100** 830 nm, 5 x 5.2 mm | 0 / 0 | Quote | - | Search extract. No seller or price found | Too big for the light board. Buy only if the Luminus part fails. Substitute: OSA OCI-490-20 at about $20 | WAIT: Nothing: dropped, it misses the limit on paper |
| N3 | [Near-infrared LED, baseline](https://www.ushio.eu/?p=22902) | Ushio **SMT830** 830 nm, fits the present board | 0 / 0 | Quote | - | Search extract. No seller or price found | Its datasheet already shows 34 %, far below the limit. Substitute: None | WAIT: Nothing: dropped, it misses the limit on paper |
| N4 | [Near-infrared LED, small chip](https://www.digikey.hk/en/products/detail/luminus-devices-inc/SST-06-IRD-B80-Q810/10521407) | Luminus **SST-06-IRD-B80-Q810** 810 nm | 0 / 0 | Quote | - | Search extract. Obsolete; $32.84 shown | Do not buy. 45 % is below the fail limit. Substitute: SST-10-IRD | WAIT: Nothing: dropped, it misses the limit on paper |
| N5 | [Near-infrared LED, older flux group](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-10-IRD-B130H-S810/14318420) | Luminus **SST-10-IRD-B130H-S810** 810 nm, only 475 mW guaranteed | 0 / 0 | $4.00 to $4.16 | - | Search extract. 2,344 seen on one page, obsolete on another | At 475 mW and 3.0 V it gives 45 %, so a poor result would prove nothing about the V group. Substitute: SST-10-IRD-B90H-S810: more stock, same weak guarantee | WAIT: Nothing: dropped, it misses the limit on paper |
| N6 | [Photometry lab measures 12 coupons, 10 near-infrared and 2 red](https://www.intertek.com/lighting/photometric-radiometric-testing/) | Light, volts and spectrum at 660 and 810 nm; 5, 10, 20, 40, 90, 120 and 350 mA; coupon at 25 and 60 C; three coupons with and without each clear sheet | 1 / 1 | $1000.00 to $5000.00 | $1,000 to $5,000 | Estimate. Quote | No lab publishes a price. Many only measure visible light | RENT/OUTSOURCE: The lab's written error at 810 nm, 4 % or better; coupons built |
| N7 | [Precision source meter](https://www.transcat.com/keithley-2450-for-rent-interactive-digital-sourcemeter) | Keithley **2450** Four-wire, 1 A | 1 / 1 | $400.00 to $1000.00 | $400 to $1,000 | Estimate. Quote | Rental for one month. New $7,140 to $7,880; used from $5,895. Substitute: Bench supply and two meters | RENT/OUTSOURCE |
| N8 | [Spectrometer](https://www.edmundoptics.com/p/ocean-st-nir-microspectrometer/56522/) | Ocean Optics **ST-NIR** 645 to 1085 nm, 3.7 nm resolution as listed | 1 / 1 | $1820.00 to $2088.38 | $1,820 to $2,088 | Search extract | One unit covers 660 and 810 nm, but misses the 1 nm in the plan. Substitute: Ask the lab for one spectrum of each type | RENT/OUTSOURCE |
<!-- /auto -->

- **Support arm:** nothing to buy. It is a concept only, by the principal's decision.
- **Cap spring (P8):** no stock part was found. At 45 mm the room is about 3 mm all round the post, not 0.7 to 1, so a stock spring is more likely than before. Search again once it is drawn.
- **Shell layers (P6, P7):** the makers are not chosen.
- **Cut-cable and flat-plate tests:** the weight report names them, but neither has a design to buy for.

## 8. Assumptions and how firm the prices are

<!-- auto:firm -->
| Evidence for the price | Lines | High figure, US dollars |
|---|---|---|
| Seller's page opened and read | 1 | $12 |
| Seen in a search result only | 15 | $3,130 |
| Estimate, or a quote is needed | 64 | $11,816 |
<!-- /auto -->

- **Digi-Key pages refuse automated reading.** Their prices come from search extracts, some from other countries' pages. Stock figures disagreed between pages.
- **An estimate is a judgement, not an offer.** Check every price in the cart.
- **Tariffs change often.** JLCPCB's page gives 35 to 92.5 % in all, highest on metal, as read on 2026-12-26.
- **Extra LEDs** cover soldering losses: 20 near-infrared for 10 measured, 10 red for 2.
- **Weight test:** an informal test on yourself only. Testing other people needs an ethics answer first.
- **Mains and heat:** a bench supply powers the heated block. Never leave it unattended.

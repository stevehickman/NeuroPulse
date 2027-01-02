# Quote requests, ready to send

**Status:** Working draft, 2026-12-26, sizes updated 2026-12-30 for the 45 mm module. **None has been sent.** Every quote is free and commits you to nothing. Not a controlled document.

**Purpose:** Replace guesses in [BUDGET.md](BUDGET.md) and [outside-costs.md](outside-costs.md) with real prices.

## 1. Before you send anything

- **The messages leave out** the project, product, company and your name on purpose. Sign with your own name and give only what a price needs.
- **Do not attach files from this repository as they are.** Many say "helmet" or show the whole design. Redraw a plain sketch from the sizes given here.
- **The trial-shell file is safe to send, once renamed.** Its hidden title line reads "Trial, mm, x fwd y LEFT z up. Not to be made before purchases are released". It names no product, but clear it after the release, or a shop may ask. Save a copy under a plain name such as `open-bowl.stl`. **Do not use the two older shell files.**
- **Confidentiality agreement:** use one before showing drawings that reveal how the parts work together. A price from sizes alone does not need one.
- **Patent:** if you may want one, ask a patent lawyer before showing details to anyone, even under an agreement.
- **Every vendor below is unverified.** I saw each in search results only and contacted none. Links go to pages the search returned.

## 2. Order

Listed by how much each narrows the total. The spread is the high price less the low one. It comes from BUDGET.md section 4 and outside-costs.md, before tax and duty.

| # | Ask | Spread it narrows | When to send | Agreement first? |
|---|---|---|---|---|
| 1 | Electronics and firmware engineers | Largest by far. All people together: $64,000 to $997,000 | Now | Yes, before drawings |
| 2 | Independent safety reviewer | Part of the same | Now | Yes, before drawings |
| 3 | Test lab day rate, and IEC 62471 | $22,000 | Now, for budget prices | No |
| 4 | Rigid-flex controller boards | $22,340, now the largest among purchases | Now for a rough price; again with real files | No for sizes; yes for files |
| 5 | Carbon shell | $13,400 | Now for a rough price | Yes, before the drawing |
| 6 | Head board assembly | $13,630 | Now for a rough price; again with a parts list | No for numbers; yes for files |
| 7 | Mu-metal bowl | $11,700 | Now for a rough price | No for sizes |
| 8 | LED photometry lab | $5,560 | **First of all: step 1C waits for it** | No |
| 9 | Luminus LEDs, and the red LED | $9,620 | **First of all: step 1C waits for it** | No |
| 10 | Trial shell print | $140 | **First of all: step 1B waits for it** | No |

**Send 8, 9 and 10 first,** because work waits for them. Send 1 to 7 in the same week, because they firm the total. Requests 1 and 2 are not in the original list of eight; I added them because people are the largest unknown.

## 3. The messages

### 1. Electronics and firmware engineers

**Attach:** nothing at first.

> Hello. I am looking for a freelance engineer or small firm to review, finish and test a set of circuit boards for two working prototypes. Draft schematics will be ready before you start.
>
> The set is about eight board designs: one main board with a 264-ball processor and a separate safety processor, a small rigid-flex controller, an LED driver, a low-noise biopotential amplifier, and a few small boards. Power comes from USB-C, with a 24 V rail. Firmware exists in part and must be moved to an STM32N6 processor.
>
> Please could you tell me:
>
> 1. Your hourly rate for schematic review, for layout, for bring-up and for firmware
> 2. Rough hours for one complicated board and one simple board, from draft schematic to working board
> 3. Whether you have worked with medical or body-worn electronics
> 4. Whether you have your own bench, and could do bring-up there
> 5. Whether you would first do one small board at a fixed price
> 6. When you could start, and whether you would sign a confidentiality agreement that passes ownership of the work to me

**Who to ask:** freelancer sites such as [Upwork](https://www.upwork.com/hire/hw-prototyping-freelancers/us/); [Optimum Design Associates](https://www.optimumdesign.com/blogs-and-articles/pcb-layout-price) for layout; [Sierra Circuits](https://www.protoexpress.com/products/pcb-design-services) for layout. Ask at least three.

### 2. Independent safety reviewer

**Attach:** nothing at first.

> Hello. I need an independent engineer to review the safety circuits of one USB-C powered prototype with skin electrodes and LEDs worn on the body. You would not have designed any of it.
>
> The work has three parts: a review of the circuits before layout, about 40 to 90 hours; witnessing cut-off tests on the bench, about 25 hours; and a final review before any person wears it powered, about 60 hours. I would like your own view of those hours.
>
> Please could you tell me:
>
> 1. Your hourly rate, and a fixed price for the first review
> 2. Your experience with IEC 60601-1, ISO 14971 and IEC 62471
> 3. Which standards I should buy, and in which edition
> 4. Whether you carry professional liability insurance
> 5. When you could start, and whether you would sign a confidentiality agreement

**Who to ask:** [Intertek](https://intertek.com/consulting/medical/risk-management), [NAMSA](https://namsa.com/?p=33946), [Emergo by UL](https://www.emergobyul.com/services/worldwide/iso-14971-consulting), or a single expert through [Kolabtree](https://www.kolabtree.com/).

### 3. Test lab: day rate, and light safety

Two messages, because few labs do both.

**3a. Radio noise and shielding. Attach:** nothing.

> Hello. I would like a budget price for early, informal tests on one electronic prototype, not a certification.
>
> The unit is about 27 × 22 × 18 cm, under 3 kg, on a cable to a small power unit. It runs from USB-C at up to 65 W and has Bluetooth and Wi-Fi.
>
> 1. What do you charge for a half day and a full day in a 3 m chamber, with an operator, for radiated and conducted emissions?
> 2. Could you scan immunity informally on the same day?
> 3. Could you measure how much a conductive shell weakens low-frequency magnetic fields and radio fields, with a small probe inside?
> 4. May I be present and make changes between runs? What if I must move the date?

**Who to ask:** [Element, Bothell](https://www.element.com/locations/the-americas/seattle-bothell-120th); [CKC Laboratories, Bothell](https://ckc.com/).

**3b. Light safety. Attach:** nothing.

> Hello. I would like a price for IEC 62471 measurements on prototype LED sources, for guidance only. No certificate is needed.
>
> - Source A: a flat LED array about 40 mm across, 660 nm and 810 nm, up to 400 mW/cm² peak and 200 mW/cm² average at the surface, viewed close up
> - Source B: a small visible and near-infrared LED array meant to be viewed by the eye at close range
> - Source C: a very small red and near-infrared source, about 16 × 6 mm
>
> 1. What does each source cost, and what do all three cost together?
> 2. Do you measure prototypes at a distance the user would really have, not only at 200 mm?
> 3. Do you cover pulsed light and the near-infrared limits for the eye and skin?
> 4. What do you need from me: fixture, power supply, control software?

**Who to ask:** [Exponent](https://www.exponent.com/article/exponents-menlo-park-lab-expands-iso-17025-accreditation-scope); [UL Solutions](https://www.ul.com/services/optical-radiation-testing-and-evaluation-services); [Nemko](https://www.nemko.com/industries/lighting-equipment/photobiological-safety).

**Sizes from:** [structure45.md](../design/helmet45/structure/structure45.md) §1 and [module.md](../design/helmet45/module/module.md) §1; [board-envelopes.md](../design/interfaces/board-envelopes.md) §4; `CLAUDE.md` §3 and §4.5.

### 4. Rigid-flex controller boards

**Attach:** a plain outline of one board: five hexagon plates joined by narrow strips, with sizes only. Not the repository drawing, which shows all seven.

> Hello. I would like a budget price for a prototype rigid-flex board. Files are not ready yet.
>
> - 4 layers, 0.80 ± 0.08 mm thick at the rigid parts, 0.20 mm at the flex
> - Overall about 191 × 148 mm: five rigid hexagons, each 39 mm across the flats, joined by flex strips 10 mm wide
> - One 19.4 mm hole in each hexagon
> - Bent once at installation, inside radius 12.5 mm
> - Copper weight open: please price 1 oz and 2 oz
> - Parts on one side of two of the hexagons, none taller than 2.9 mm near the middle and 1.5 mm at the corners
>
> Please price:
>
> 1. Five pieces of one design, bare
> 2. Seven different designs of the same construction, five pieces each: two of 191 × 148 mm, two of 173 × 142, one of 196 × 104, one of 55 × 148 and one of 56 × 163. They do not fill their boxes: together they cover 367 cm², and may nest
> 3. The same seven designs together on one panel, if you can do that
> 4. Assembly of two pieces of each design
> 5. Set-up charges, delivery time, and the country where they are made

**Who to ask:** [Sierra Circuits](https://www.protoexpress.com/products/flex-and-rigid-flex-pcb); [Advanced PCB](https://advancedpcb.com/en-us); [All Flex Solutions](https://medteclive.com/en/c/all-your-flexible-solutions-all-in-one-place.51965); [PCBWay](https://www.pcbway.com/rigidflex.html), made in China, so duty applies.

**Sizes from:** [structure45.md](../design/helmet45/structure/structure45.md) §3; the layers, thickness and bend are from board-envelopes.md §2. **Outlines change if the lowered temples fail on the trial shell.** Ask also for a price of the 55 × 148 mm board alone: it has three hexagons and both analogue areas, and would be a cheaper first design to try.

### 5. Carbon shell

**Attach:** a hand sketch of an open bowl with a notch on each side and a short flap in front of each notch. No drawing of this part exists yet.

> Hello. I would like a budget price for one carbon sandwich shell, with its mould. A second from the same mould is an option.
>
> - An open bowl, about 265 × 219 mm outside and 171 mm deep, with a gently domed top
> - Walls: 0.75 mm carbon, 1.0 mm foam, 0.75 mm carbon
> - Solid carbon for the last 10 mm at the rim
> - Two rounded notches in the rim, 57 mm high, one on each side, and in front of each a flap 24 mm deep and 44 mm wide
> - Inside surface matters: ± 0.3 mm or better if you can. Outside can be plain
> - 12 small threaded inserts in the rim, 31 round aluminium inserts 23 mm across through the wall, and one threaded insert at the top with a solid patch round it
>
> Please tell me:
>
> 1. The price of the mould, of the first shell, and of a second
> 2. The price without the 31 inserts, if I bond them myself
> 3. Whether a printed mould would do for one or two shells
> 4. What file you need, and the delivery time
> 5. Whether you would sign a confidentiality agreement before I send the drawing

**Who to ask:** [Protech Composites](https://www.commercialuavnews.com/supplier-directory/protech-composites-inc), Vancouver, Washington; [Performance Composites](https://performancecomposites.com/?p=3502); [Goodwinds Composites](https://www.unmannedsystemstechnology.com/wp-content/uploads/2026/10/Goodwinds-Composites-Capabilities-2026.pdf); [University of Washington mechanical shops](https://www.me.washington.edu/files/students/instructional_shops/MEPrototypeShopsFactSheet2019v2.pdf), if they take outside work.

**Sizes from:** [structure45.md](../design/helmet45/structure/structure45.md) §1 and §4: 266 × 220 × 171 mm outside, less the 0.4 mm heat layer. The 57 mm notch is from [decisions-needed.md](../design/interfaces/decisions-needed.md) D4. The tolerance is that of the older stack in [radial-stack.md](../design/interfaces/radial-stack.md) §2. **D7 to D9 are open and would change these sizes by 1 to 3 mm.**

### 6. Head board assembly

**Attach:** nothing. There is no parts list yet.

> Hello. I would like a budget price to assemble a small prototype lot. Files are not ready yet.
>
> - Board about 96 × 62 mm, 1.0 mm thick, parts on both sides. A later version is two halves of 48 × 62 mm joined by flex
> - One 264-ball BGA, 14 × 14 mm, and other fine-pitch parts
> - Tallest part 14 mm on top and 4 mm below
> - Please assume about 100 different parts and 400 placements, and tell me how the price changes with each
>
> Please price:
>
> 1. Two boards and five boards, with parts bought by you, and with parts sent by me
> 2. X-ray of the BGA, and its rework if a joint fails
> 3. Stencil and set-up charges
> 4. The bare board as well: 6 and 8 layers, five pieces
> 5. How many spare small parts you need, and the delivery time

**Who to ask:** [Screaming Circuits](https://startpage.mapquest.com/us/oregon/screaming-circuits-365767266), Oregon; [Advanced PCB](https://advancedpcb.com/en-us/solutions/pcb-assembly/); [MacroFab](https://macrofab.com/pcba/capabilities); [JLCPCB](https://jlcpcb.com/solutions/pcb-prototype-assembly), made in China.

**Sizes from:** board-envelopes.md §4; processor package from [parts-register.csv](../design/parts/parts-register.csv) PR-0091, still provisional. **The 100 parts, 400 placements and layer counts are my placeholders.**

### 7. Mu-metal bowl

**Do not send for now.** The home helmet is planned without this layer (2026-12-31). It returns only if bench test B38 says so.

**Attach:** a hand sketch of the bowl and its two notches.

> Hello. I would like a budget price for one formed and annealed high-permeability shield.
>
> - An open bowl, about 259 × 213 mm inside and 160 to 170 mm deep, oval, with a gently domed top
> - 0.2 mm thick if possible
> - About 1,010 cm² of metal. Two rounded notches in the rim, one on each side, and a short flap in front of each, cut before the anneal
> - One piece, with no slits or seams if possible
>
> Please tell me:
>
> 1. Can this be made in one piece at 0.2 mm? If not, at what thickness, or in how many pieces?
> 2. The price of one and of two, with tooling shown apart
> 3. The anneal you use, and whether you measure the shielding afterwards
> 4. How it must be handled and packed so that it keeps its properties
> 5. Delivery time

**Who to ask:** [Magnetic Shield Corporation](https://magnetic-shield.com/products/custom-fabrication-quote); [MuShield](https://buyersguide.laserfocusworld.com/home/company/14134904/the-mushield-co-inc); [Magnetic Shields USA](https://www.thomasnet.com/company/magnetic-shields-usa-31011747/profile).

**Sizes from:** structure.md §6 and §7, with the new lower edge and area of the 45 mm helmet; worked out from the 216 × 170 × 146 mm inside plus 21.6 mm each side. The metal stops about 9 mm short of the shell's edge. **Question 1 may change the design:** nobody has shown that this shape can be formed at 0.2 mm.

### 8. LED photometry lab

**Attach:** nothing.

> Hello. We have 12 LED coupons, 20 × 20 mm, aluminium core, one LED on each: ten of one type at 810 nm and two of one type at 660 nm. Each has four-wire pads. The LEDs have a 130° beam.
>
> Please quote for total radiant flux and forward voltage of each coupon in an integrating sphere:
>
> 1. at 5, 10, 20, 40, 90, 120 and 350 mA, four-wire;
> 2. with the coupon held at 25 °C and at 60 °C;
> 3. with a pulse of about 20 ms, and again when steady;
> 4. for three coupons at 90 mA, with and without each of three clear sheets 0.5 mm thick that we supply, in a holder that we supply;
> 5. one spectrum of each type at 90 mA, at 25 °C and 60 °C.
>
> Please tell us: Is your sphere calibrated at 660 nm and at 810 nm, and traceable to what? What is your expanded uncertainty at 810 nm at 5 mA and at 90 mA? We need 4 % of reading or better at 90 mA. Can you hold the coupon temperature inside the sphere? Can you give the raw data? What are the price and the lead time, and what would the price be for near-infrared alone?

**Who to ask:** [Lighting Research Center](https://www.lrc.rpi.edu/programs/solidstate/testlabs.asp), which lists infrared; [LightLab International, Allentown](https://ledsmagazine.com/directory/test-measurement/third-party-testing-services/company/14055106/lightlab-international-allentown-llc); [Intertek](https://www.intertek.com/lighting/photometric-radiometric-testing/); [TÜV SÜD America](https://www.tuvsud.com/en-us/industries/consumer-products-and-retail/lighting/testing/lm79).

**Text from:** [led-bench-test.md](../design/tile/led-bench-test.md) §5. It decides at 52 % and 47 %, so accuracy matters more than price. **Do not order from a lab that cannot promise 4 % at 810 nm.** Do not tell the lab the limits.

### 9. Luminus LEDs

**Attach:** nothing.

> Hello. I would like 20 samples of SST-10-IRD-B130H-V810, all from one reel or lot, with larger quantities possible later. Please could you tell me:
>
> 1. Can I order voltage group V9 only (2.8 to 3.0 V at 350 mA)? At what minimum quantity, price and lead time?
> 2. Which voltage and flux group is the stock you have now, as shown on the reel label? Can all samples come from one V9 reel?
> 3. Can I order a higher minimum flux group than V, from W to Z?
> 4. About what share of production falls in V9?
> 5. Can you send forward voltage and light output data at 5 to 120 mA, with the LED warm (60 and 80 °C)?
> 6. What are the prices and lead times for 20, 700, 1,000 and 1,600 pieces on cut tape or reel?
> 7. Is this part planned to stay in production?

**Who to ask:** Luminus Devices sales, by the phone number on the [datasheet](https://download.luminus.com/datasheets/Luminus_SST-10-IRD-BxxH_810_Datasheet.pdf); [Avnet](https://www.avnet.com/americas/manufacturers/m/c/luminus-devices/optoelectronics-infrared-ir-components/); [Digi-Key](https://www.digikey.com/en/products/detail/luminus-devices-inc/SST-10-IRD-B130H-S810/14318420), whose page shows the older S group.

**Text from:** question 1 of [SHOPPING-LIST.md](SHOPPING-LIST.md) section 2, with questions 6 and 7 added.

**Ask Digi-Key the same for the red LED,** XPLAPR-LS-0000-00H01: price and lead time for 50, 700, 1,000 and 1,700 pieces. No price above 50 was found, and it is now the larger number of the two.

### 10. Trial shell print

**Attach:** `trial-shell45.stl` and `trial-shell45-soft-edge.stl` from `hardware/design/helmet45/structure/`, saved again under a plain name as section 1 explains.

> Hello. Could you print one open bowl for me?
>
> - 222 × 175.6 × 150.5 mm, 3 mm walls, with a notch on each side and thin raised lines outside. About 283 g in PETG, which I would prefer. Any colour
> - Printed crown down, with supports on the outside only. It needs a bed of about 230 mm
> - Inside smooth and edges sanded, because it will touch skin and hair
> - No tight tolerances: ± 0.5 mm is fine
> - Also two soft strips, about 1 cm³ each, in flexible material of about 40 Shore A
>
> 1. Does your printer take this in one piece, that way up?
> 2. What does it cost, with postage inside Washington state?
> 3. When could it be ready?

**Who to ask:** the local printers named in BUDGET.md section 5; [Bainbridge Artisan Resource Network](https://bainbridgebarn.org/studios/techlab); [Hubs](https://www.hubs.com/3d-printing/location/seattle-wa/) or [Xometry](https://www.xometry.com/capabilities/3d-printing-service/fused-deposition-modeling/) if none can.

**Sizes from:** [structure45.md](../design/helmet45/structure/structure45.md) §6 and BUDGET.md line B101. The three forehead pads are cut by hand from foam. The notches are in the file, so cut nothing.

## 4. When an answer comes

1. Note the vendor, date, price, quantity, delivery time, and what is left out.
2. For parts, change the line in `budget.csv`. For people, change the rate or hours in [outside-costs.csv](outside-costs.csv).
3. Compare at least two quotes before choosing. Say no thank you to the others; it costs nothing.
4. **Do not accept, upload files to a shop's site or make an account** until you release that stage's money.

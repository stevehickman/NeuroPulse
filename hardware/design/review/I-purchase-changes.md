# Purchase changes after the check before spending

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** [I-before-spending.md](I-before-spending.md) and the corrected files for [stage 1](../checks/weight/weight-test-plan.md), [stage 2](../tile/led-bench-test.md) and [stage 3](../cad/test-piece/test-piece.md). Row numbers are those of `hardware/purchasing/shopping-list.csv` on that date. That list is not edited here. "New" rows need a number.

No price below comes from a seller. Cost words say only which way a line moves.

## 1. Stage 1: weight test

| Row | Change | Quantity | Reason |
|---|---|---|---|
| M3 | File is `hardware/design/cad/large/large-trial-shell-notched.stl`. 222 × 175.4 × 150.5 mm, 219 cm³, 3 mm wall. Print crown down, supports outside | 1 | W1, W7: the ear notch is now in the file. **Do not order the old file** |
| M3 | "Weight test on volunteers" becomes "informal self-test" | | W2: testing other people needs an ethics review first |
| W1 | Text: heaviest step needs 1.69 kg, 238 quarter-ounce pieces. The 9 lb box still covers it | 1 | W2, W4: the 2.3 and 2.8 kg steps are dropped |
| W2 | Split. Keep the 20 mm foam for the ear cup discs only | 1 | W3 |
| New | Foam sheet of 3, 5 and 8 mm for padding, soft, skin safe | 1 of each, about A4 | W3: the gap round the head averages 7.9 mm |
| New | Rubber or foam edge strip | 1 m | W3: covers the plastic edge at ears and neck |
| New | Wide cloth tape or net | 1 roll | W4: no ballast piece may fall in a face |
| New, if not owned | Kitchen scale to 3 kg | 1 | W5: weigh each step and check the balance |

## 2. Stage 2: LED test

| Row | Change | Quantity | Reason |
|---|---|---|---|
| L1 | Buy more, all from **one reel or lot**; record the lot, flux and voltage group | 20 (10 tested) | L2: the rule needs 10 of one type |
| L2 | Buy fewer | 10 (2 tested) | L2 |
| L3, L4, L5 | Drop | 0 | L4: they do not change the decision |
| N2, N3, N4, N5 | Drop | 0 | L4: they miss the limit on paper |
| M1 | Layout is drawn: `hardware/design/tile/coupon/gerbers/`. Panel 100 × 90 mm, 20 coupons (14 near-infrared, 6 red), one copper layer, aluminium core 1.6 mm, white mask, V-scored | 5, the least sold | L5 |
| M2 | Stencil from the panel's F.Paste file, 0.12 mm thick | 1 | L5 |
| New | Clear sheet, 0.5 mm: polycarbonate, acrylic, silicone | 1 small sheet of each | L1: light lost in the window was left out |
| New | Holder that keeps the sheet 0.25 mm over the LED, with a white ring | 1 | L1 |
| N6, B207 | 12 coupons are **10 near-infrared of one type and 2 red**. Currents 5, 10, 20, 40, 90, 120 and 350 mA, at 25 and 60 °C, with and without each sheet. Use the text in [led-bench-test.md](../tile/led-bench-test.md) | 1 | L2, L3. **Hold until the lab confirms its error at 810 nm is 4 % or better** |
| Mock-up and later stages | Hold if the result is "part pass" or "stop" | | L3: the result now decides something |

## 3. Stage 3: test piece

| Row | Change | Quantity | Reason |
|---|---|---|---|
| T1 | Add three test strips, 60 × 10 × 0.7 mm, laid in the frame's direction. Set is now about 178 cm³ | 1 set | T1: file now exists, `test-strip` |
| T2 | New leaf files. The finger lip moved, so **do not use files saved earlier** | 10, 6 and 6 | T5: gap over the window 0.30, was 0.10 |
| T4 | No change: milled from **4 mm** sheet | 3 | T1. The 1 mm sheet and "window-heater" in older lists are wrong |
| T6 | No change: target sheet 0.35 mm with copper | 3 (5 made) | T1. An older list says 0.29 |
| T7 | All three tiles get a heater | 3 (5 made) | T4. **Layout still not drawn** |
| T8, light board | Three alike, **0.4 mm aluminium sheet** cut to outline, not circuit board. Better placed with T3 | 3 | T4: a plain board adds about 1.4 K/W and fails the test by itself |
| T8, spacer | 1.0 mm circuit board | 3 (5 made) | T1 |
| T9 | Mould is drawn: `lip-mould-lower` and `lip-mould-upper`, smooth resin, 64 mm across | 1 of each | T1 |
| P5 | **0.2 mm** annealed mu-metal between plastic films, 0.5 mm in all. The 0.10 mm foil, doubled, adds a joint and is not the same | 3 discs of 34 mm | T1. Ask the shield maker for an offcut |
| P1 | No change. Also **ask the makers for a pin with 1.40 mm or more of usable travel, about 6.3 mm or less overall** | 60 (70) | T2: would allow the full 0.30 seat step |
| P2 | Six points a tile. Three packs of five test two tiles at once | 3 packs, or 4 for all three | T4 |
| W4 | One meter reads four points. A second reads a whole tile | 1, better 2 | T4 |
| P9 | Add three M3 × 12 screws and nuts for the mould | 3 | T1 |
| P10 | Add mould release and a sealer for the resin | 1 | T1: some resins stop silicone from setting |
| P11 | Text: 12.6 g in all, 4.2 g a tile | 1 oz | The aluminium light board weighs more |
| P12 | Add a head form, and plastic strips 2.3 mm high | 1 | Tests 10 to 12 |
| P13 | Recorder must read **20 lines at once**, 10 µs or faster, with 20 pull-ups. Check that the Pico H has enough pins. Shock sensor 200 g or more, 1 kHz or faster | 1 of each | T1 |
| P14 | Split into two lines: cooled aluminium block, 30 mm face; drop guide of 1 m with a hard stop | 1 of each | T1. Neither is drawn |
| New | Copper shim, 0.15, 0.20 and 0.25 mm, for 2 mm discs | 1 small sheet of each | T2: sets the seat pad's step |

## 4. What must be settled before each order

| Stage | Before buying |
|---|---|
| 1 | Nothing. The shop should confirm its bed takes the shell |
| 2, parts | Nothing |
| 2, lab | The lab's written error at 810 nm and at low current |
| 3 | Print shop confirms 0.7 mm walls. Safety answers on the 0.15 mm seat step (`OI-HEXTILE-28`). Heater drawn. Shield samples found |

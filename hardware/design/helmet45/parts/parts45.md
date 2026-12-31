# Parts for one 45 mm helmet

**Status:** Working draft, 2026-12-30. Not a controlled document. No prices. (J) marks judgement.

**Files:** [parts45.ts](parts45.ts) reads the [old register](../../parts/parts-register.csv), the new [module](../module/module.md) and [structure](../structure/structure45.md), and the purchasing files. It writes [helmet45-parts.csv](helmet45-parts.csv), [purchase-lines.csv](purchase-lines.csv) and `parts45.json`. It takes `--check`, and it changes none of the files it reads.

## 1. Result

- **251 lines make one helmet with its accessories and box:** 189 the same as in the old register, 52 changed, 9 new, 1 removed.
- 65 more lines of the old register are not in one helmet: tester, T2, options and parts no longer fitted. They are not repeated. The mu-metal and coil lines left on 2026-12-31, until bench test B38.
- **"Same" means that this redesign does not touch the line.** Many of those have no chosen part yet. Twelve have no quantity (§4).
- **78 purchase lines need attention:** 67 are out of date and 11 want a check.
- **The LED coupon and the contact sample stay valid. The test pieces and the trial shell do not.**

## 2. What changes most

Standard fit: 16 modules and 15 blanks. The CSV also gives the count with all 31 filled. Spares stand in their own column and are not in any count.

| Part | Old | New | Why |
|---|---|---|---|
| Modules / blanks | 20 / 14 | 16 / 15 | 31 sockets of 45 mm |
| Near-infrared LED | 560 | 560 | 35 a module, was 28. Same by chance |
| Red LED | 480 | 576 | 36 a module, was 24 |
| 1064 nm LED | not set | 0 | Out of the plan |
| Regulator amplifier chips | 120 single | 32 of four | 8 strings a module, 128 in all |
| Regulator transistors, two in one | inside another line | 64 | New line |
| Sockets, spacers, heat inserts | 34 | 31 | Insert is 23 mm, was 20 |
| Spring contacts | 680 | 620 | Same pin, 20 a socket |
| Heat posts, caps, pads | 20 | 16 | Post 12, cap 18; was 13 and 15 |
| Catch leaves | 40 | 62 | The old count left out the blanks' leaves |
| Analogue areas on the controllers | 12 | 14 | Two on every board, for the 50 mm trace rule |
| Controller boards | 7 | 7 | All seven outlines are new |
| Wiring node, EEG board | 60 x 20 | 60 x 18 | The rear strip is lower |
| Forehead bridge | 1 | 1 | Now a pad with a lip, if the wearing test agrees |

**New lines:** transistor pairs, sense resistors, voltage reference, flat link, contact board, 24 V capacitors, plated foil at each insert, soft temple edges, controller board screws. The first six were partly hidden inside other lines before.

## 3. Purchase lines out of date

For the budget session. The budget session has since updated `hardware/purchasing`; this list is against the files as they stood before, kept in `purchasing/before-45mm`. Each line, with what it says and what is true now, is in [purchase-lines.csv](purchase-lines.csv).

| Lines | What is out of date |
|---|---|
| `shopping-list.csv` M3; `cart-jlc-now.csv` M3; `budget.csv` B101; quote request 10 | Trial shell file, size, weight. **Take M3 out of the cart before it is sent** |
| T1 to T4, T6 to T9; B301 | Test piece drawn for 40 mm and 16 deep |
| P8, P11, Q7; B302, B305 | Cap spring sizes; dummy modules 22 g, not 19; gauge 45.0 mm, not 40.0 |
| B501 to B504, B542, B562, B566 to B568 | Module boards, LEDs (35 and 36), other parts, dummies, frame sample, insert, post, housing |
| B505, B605; quote request 4 | Controller outlines |
| B514, B517, B612 | Node and EEG board 60 x 18 |
| B601 to B604, B624, B625; B802 to B804, B824, B825 | 18 modules a helmet with spares, not 22; about 36 bare boards, not 50 |
| B623, B626, B647; B823, B826 | 33 inserts, 17 formed blanks, 31 spacers a helmet |
| B616 to B621, B628 to B630; B819 to B821, B828 to B830; quote requests 5 and 7 | Every shell layer, the frame, trim and fit parts |
| B627 | Lip and window moulds |

**Only a check:** T5, P5 to P7, P9, B303, B506, B507, B606, B607, B622.

## 4. The first purchases

| Item | Still valid? | Note |
|---|---|---|
| LED coupon panel, stencil, LEDs (M1, M2, L1, L2) | **Yes** | Each coupon holds one LED, whatever the module |
| Clear sheets and holder (M4, M5) | **Yes** | The window is still 0.5 mm |
| Contact sample (P1) | **Yes** | Same pin, same spring |
| Test pieces (T1 to T9, P8, P11) | **No** | Must be drawn again at 45 mm |
| Trial shell (M3) | **No** | Use [trial-shell45.stl](../structure/trial-shell45.stl) and its soft edges |
| Ballast, foam, tape, scale (W rows) | **Yes** | Only the number of pieces changes |
| Processor and reader boards (A1, A2) | **Yes** | Not touched |
| Pad, epoxy, fine thermocouples (P2 to P4) | **Yes** | For the heat test, once it is redrawn |
| Instruments | **Yes** | Except the 40.0 mm gauge |

**No quantity in the old register or here:** scalp-facing sensor, field sensors, non-magnetic screws, gel tips, antenna, motion sensor, stimulation output disconnect, side pads, strap, hygiene sleeves, lead strain relief, electrode caps.

## 5. For the unjustified-choices register, and weak points

- **Values without a source:** spares (2 modules, 2 blanks, 40 contacts, 8 leaves, 2 inserts, 3 screws), 62 controller board screws, about 32 small parts a module, 18 modules a helmet for buying.
- The cable lines assume that the break-away plug sits at the clothing clip. **Safety must review that.** EMC must review the plated foil.
- Goggle joints, ear cup mounts, temple wings and coils must follow the new edge. They are marked changed, but nobody has drawn them.
- The purchase quantities in the CSV follow the module count. They are not quotes.

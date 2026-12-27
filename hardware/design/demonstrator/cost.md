# EEG demonstrator: cost against the budget

**Status:** Working draft B, 2026-12-27. The budget file was not changed. Not a controlled document.

**Scope:** Stage 2 lines of [budget.csv](../../purchasing/budget.csv) that this design changes. US dollars, likely figures, before tax.

## 1. Lines

| Line | Item | Now | Proposed | Change | Why |
|---|---|---|---|---|---|
| B411 | Two STM32N6570-DK kits | $366 | $0 | **-$366** | Not used here. Move to the stage where that work starts |
| B252 | Adapter boards | $200 | $0 | **-$200** | A ribbon joins our board to the kit |
| B519 | Parts for six EEG boards | $1,500 | $1,010 | **-$490** | $168.56 a board ([bom.csv](eeg-board/bom.csv)). The second converter has four channels |
| New | Parts for six net plugs | $0 | $435 | **+$435** | $72.28 each: three nets, the cap's lead, the resistor head, one spare |
| New | Lid socket, cell holder and fuse, three sets | $0 | $240 | **+$240** | $78.99 each: two boxes, one spare |
| New | Plug boards, potting, screen cans, ribbon, break-away buckles | $0 | $150 | **+$150** | Judgement |
| New | Ready-made gel-free cap kit | $0 | $1,000 | **+$1,000** | Decision 3. OpenBCI kit seen at $999.99 |
| New | Lead from that cap to our plug | $0 | $50 | **+$50** | Judgement |
| B254 | Battery, isolator, case, cables | $200 | $200 | $0 | Now AA cells, their charger and a case. The isolator is for the bench only |
| B410, B251, B517, B518, B253, B526, B543 | Radio kits, maker's kit, boards, fitting, nets, rings, phantoms | $4,222 | $4,222 | $0 | Still needed |
| | **Total change** | | | **+$819** | -$231 without the cap |

- **Draft A said +$34.** The safer plug and socket cost about $785 more.
- **Stage 2 purchases would rise from about $13,100 to about $13,900.** The planning figure of $61,000 has not been worked out again. It should hold, as the change is small against its reserve.

## 2. Choices that change it

| Choice | Change |
|---|---|
| A second full ADS1299 in place of the four-channel part | +$41 a board, **+$247 for six** |
| No ready-made cap | -$1,050, and one plug fewer |
| ODU's break-away form or a special keying | **Not known.** Ask for a quote. A minimum order could cost more than the parts |

## 3. How firm it is

- **Seen in search extracts or at a distributor:** the two converters, amplifier, regulators, plug and socket, headers, the plug's resistors, fuse F0 and the cap. The plug showed 4 in stock and 11 weeks for more. **Six are needed.**
- **Judgement:** most small parts, about $15 of the $169.
- **ADS1299 prices differ by seller,** from about $56 to $92. The higher one is used.
- **People's hours stay as budgeted.** The specialist's 44 hours and the reviewer's 20 hours are the two that decide whether it may be worn.
- **The bare-board line (B517) should cover 116 × 66 mm.** Get a quote.

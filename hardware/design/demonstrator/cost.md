# EEG demonstrator: cost against the budget

**Status:** Working draft D, 2026-12-27. These changes went into the budget on 2026-12-30. Not a controlled document.

**Scope:** Stage 2 lines of [budget.csv](../../purchasing/budget.csv) that this design changes. US dollars, likely figures, before tax.

## 1. Lines

| Line | Item | Now | Proposed | Change | Why |
|---|---|---|---|---|---|
| B411 | Two STM32N6570-DK kits | $366 | $0 | **-$366** | Not used here. Move to the stage where that work starts. **Recommended, not decided yet** |
| B252 | Adapter boards | $200 | $0 | **-$200** | A ribbon joins our board to the kit |
| B519 | Parts for six EEG boards | $1,500 | $1,020 | **-$480** | $170.34 a board ([bom.csv](eeg-board/bom.csv)). The second converter has four channels |
| New | Plug, beads, block and potting, six sets | $0 | $690 | **+$690** | $114.65 each: three nets, the cap's lead, the resistor head, one to soak and cut open |
| New | Lid board and socket, cell holder, ribbon, leads, screen can, three sets | $0 | $250 | **+$250** | $83.83 each: two boxes, one spare |
| New | Moulds for beads and block, hose, sleeves, break-away buckles, clip | $0 | $100 | **+$100** | Judgement |
| New | Ready-made gel-free cap kit | $0 | $1,000 | **+$1,000** | Accepted 2026-12-27, bought only when the board is ready. OpenBCI kit seen at $999.99 |
| New | Lead from that cap to our plug | $0 | $50 | **+$50** | Judgement |
| B254 | Battery, isolator, case, cables | $200 | $200 | $0 | Now alkaline AA cells and a case. No charger. The isolator is for the bench only |
| B410, B251, B517, B518, B253, B526, B543 | Radio kits, maker's kit, boards, fitting, nets, rings, phantoms | $4,222 | $4,222 | $0 | Still needed |
| | **Total change** | | | **+$1,044** | -$6 without the cap |

- **All purchases are on hold.** Nothing here is released for ordering.
- **Draft B said +$819, draft A +$34.** Draft D costs the same as C, and about $225 more than B: 33 more resistors a net, eleven beads, the potting and a set to destroy. Parts missing from draft B's list are now in it.
- **Stage 2 purchases would rise from about $13,100 to about $14,150.** The planning figure is now $87,000. It holds the outside review of our encryption (2026-12-28), but not yet this file's $1,044. It should hold, as the change is small against its reserve.

## 2. Choices that change it

| Choice | Change |
|---|---|
| A second full ADS1299 in place of the four-channel part | +$41 a board, **+$247 for six** |
| No ready-made cap | -$1,050, and one plug set fewer, $115 |
| A special keying, or a socket form other than the one priced | **Not known.** Ask for a quote. A minimum order could cost more than the parts |

## 3. How firm it is

- **Seen in search extracts or at a distributor:** the two converters, amplifier, regulators, net plug ($36.52), headers, the net's resistors, cell holder, fuse F0 and the cap. **The plug is not kept in stock: 11 weeks. Six are needed.**
- **Judged:** the ODU socket at $60. Only sister forms were seen, at $47 and $73. Bare bead, block and lid boards, and the epoxy at $20.
- **Judgement:** most small parts, about $15 of the $170.
- **ADS1299 prices differ by seller,** from about $56 to $92. The higher one is used.
- **People's hours stay as budgeted.** The specialist's 44 hours and the reviewer's 20 hours are the two that decide whether it may be worn.
- **The bare-board line (B517) should cover 116 × 66 mm. The small boards are counted above.** Get a quote.

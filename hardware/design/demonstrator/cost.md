# EEG demonstrator: cost against the budget

**Status:** Working draft, 2026-12-27. The budget file was not changed. Not a controlled document.

**Scope:** Stage 2 lines of [budget.csv](../../purchasing/budget.csv) that this design changes. US dollars, likely figures, before tax.

| Line | Item | Now | Proposed | Change | Why |
|---|---|---|---|---|---|
| B411 | Two STM32N6570-DK kits | $366 | $0 | **-$366** | Not used here. Move to the stage where that work starts |
| B252 | Adapter boards | $200 | $0 | **-$200** | Our board plugs straight into the kit |
| B519 | Parts for six EEG boards | $1,500 | $1,050 | **-$450** | $175 a board ([bom.csv](eeg-board/bom.csv)). The second converter has four channels |
| New | Ready-made gel-free cap kit | $0 | $1,000 | **+$1,000** | Decision 3. OpenBCI kit seen at $999.99 |
| New | Lead from that cap to our socket | $0 | $50 | **+$50** | Judgement |
| B254 | Battery, isolator, case, cables | $200 | $200 | $0 | Now AA cells, their charger, a holder, a USB extension and a case. The isolator is for the bench only |
| B410, B251, B517, B518, B253, B526, B543 | Radio kits, maker's kit, boards, fitting, nets, rings, phantoms | $4,222 | $4,222 | $0 | Still needed |
| | **Total change** | | | **+$34** | -$1,016 without the cap |

- **Stage 2 stays at about $13,100 of purchases** and $40,000 in all. The planning figure of $61,000 needs no change.
- **The parts figure rests on few prices.** The two converters, the reference amplifier and the cap were seen in search extracts. Most small parts are judgement, about $29 of the $175.
- **People's hours stay as budgeted.** The specialist's 44 hours and the reviewer's 20 hours are the two that decide whether it may be worn.
- **The board is larger than a usual kit shield:** 118 × 62 mm. The bare-board line (B517) should still cover it. Get a quote.

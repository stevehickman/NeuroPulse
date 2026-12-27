# Electrode net

**Status:** Working draft B, 2026-12-27. Drawn, not made. Not a controlled document.

**Scope:** The soft net of the [demonstrator](../demonstrator.md): places, electrode, leads, sizes, how to make it, and the ready-made choice.

## 1. Places

![Net from above](../figures/net-top.svg)

- **Nine sites:** Fp1, Fp2, F3, F4, C3, C4, P3, P4, Oz. These are the project's own nine.
- **Reference:** FCz (`REQ-NET-19`).
- **Bias electrode:** on bare skin behind the right ear, on the ear strap. Judgement. It was at Fpz, only 4 mm of skin away from Fp1 and Fp2, where salt water would have joined them.
- **Nearest pair now:** Fp1 and Fp2, 30 mm of skin between their holders in the small size. `net.py` stops if any pair has less than 20 mm (judgement).
- **Alignment:** bridge of the nose, bump at the back of the head, and the notch before each ear. Aim within 10 mm, the project's design target.

## 2. Electrode and holder

![Electrode](../figures/electrode.svg)

- **A sintered silver and silver-chloride ring, 3 mm high, with a salt-water sponge in its middle.** About 4 mm in all, before the strap.
- **Why wet:** no electrode was found that is about 4 mm high, passes through hair and needs no gel ([mechanical-candidates.md](../../parts/mechanical-candidates.md) §2.3).
- **It is untested on hair.** Test it first, with solid gel as the second choice. Expect to wet it again during a long showing.
- **Fp1, Fp2 and the bias electrode** use the same ring, so that all electrodes are of one kind. Mixed metals drift apart.
- **Holder:** cast silicone, about 30 Shore A, 22 mm wide. The metal and the lead are covered everywhere but the face.
- **Salt barrier:** a raised silicone lip around each sponge. Squeeze the sponge until it no longer drips.
- **Force:** start at 80 g. The project's range is 80 to 120 g, and 120 g on this ring can press at about 67 mmHg. Check with a small luggage scale. Look at the skin after 10 and 30 minutes.
- **The sponge is 6 mm across** and could be swallowed. It is held under the lip. Count eleven after each use.

## 3. Leads and plug

- Eleven stranded, fluoropolymer-insulated leads. They run along the straps to the back, then 600 mm in one bundle.
- **Never a closed loop.** Each site lead runs beside the reference lead where it can, for loops under 2 cm² (`REQ-NET-13`). **No guard wire runs in the bundle.** It would be a second way from the box to the skin side.
- **Plug:** ODU MEDI-SNAP, 16 contacts, set back and touch-proof by the maker's description. Pin order of [electrical.md](../../interfaces/electrical.md) §4.1. Pins 1 and 16 are joined in the plug, so that the box knows it is home. Pin 15 carries the bias monitor, not an identity (`OI-EEGNET-11`).
- **It is a family used on medical equipment.** Ask ODU for a keying that no common equipment uses, and look at everything in the room where it is worn. If it were pushed into something else, the 300 kΩ still stand between.
- **It must pull out** if the bundle catches: 10 to 20 N (judgement). ODU describes a break-away form. **The part number is not confirmed. The priced one is push-pull and does not let go by itself.** Until the right one is in hand, the bundle needs a break-away link that is potted and set back on both sides.
- **The safety resistors are in the plug:** 36 pieces on a small board, potted in one rigid block that lies over the lid screws ([board.md](../eeg-board/board.md)). Every net and every adapter lead has its own. **There is no plug without resistors, tests included.**
- The no-magnetic-metal rule (`REQ-NET-04`) is a helmet need. It does not bind this net.

## 4. Sizes

Three sizes for 520 to 620 mm round the head, the project's range. Each covers about 6 %, taken up by stretch.

| Size | Head circumference | Oz to FCz strap, laid flat |
|---|---|---|
| Small | 520 to 551 mm | 165 mm |
| Medium | 551 to 585 mm | 175 mm |
| Large | 585 to 620 mm | 187 mm |

- All strap lengths are in [strap-lengths.csv](strap-lengths.csv), from `net.py`.
- **They assume a round head.** Real heads are longer than wide. Make a paper pattern on the wearer first.
- **Make one size first:** the wearer's. The budget's three nets are two tries and one to show.

## 5. Making it by hand

| Step | How | Check |
|---|---|---|
| 1 | Print a two-part mould for the holder | A ring sits flush |
| 2 | Solder a lead to each bought ring, or buy rings with leads. Cover the joint with epoxy | Under 5 Ω, and it survives a gentle pull |
| 3 | Cast the ring and lead in skin-rated silicone | No metal showing but the face |
| 4 | Cut 10 mm elastic to the table. Mark on a paper pattern | Within 3 mm |
| 5 | Sew holders to the strap, then the ear tabs and chin strap. The strap closes with a break-away buckle, as on lanyards | Fits the dummy head. Buckle opens at 10 to 20 N |
| 6 | Lay in the leads with slack at each crossing. Fit the plug board, measure all 36 resistors, pot it, measure again | 300 kΩ in each line, 400 kΩ from the bias lead to pins 9 and 15, none to another |
| 7 | Wet, wear on the dummy head, measure leakage | At least 10 MΩ dry, 100 kΩ wet (`REQ-NET-09`) |

**Not known:** whether the chosen silicone, epoxy, sponge and elastic agree with skin. Ask for the makers' skin-contact papers. Choose latex-free elastic.

## 6. Make or buy

| | Our net | Ready-made gel-free cap | Loose cup electrodes and paste |
|---|---|---|---|
| Cost | About $800 each (budget) | $999.99 seen (OpenBCI kit) | From about $45 for a set |
| Ready | After several tries | On delivery | On delivery |
| Our sites | All | Most caps have them. Check FCz. The bias goes behind the ear | Any |
| Height | About 4 mm | Taller | Low |
| Proves our net | Yes | No | No |
| Use | The showing | **First wear.** It shows whether a fault is the board or the net | Spare |

**Recommendation: buy the cap for the first wear, then change to our net.** Its lead ends in our own plug, **with the same potted resistors**. The safety reviewer must check that lead too.

## 7. Cleaning

**Draft steps. The ring maker's sheet comes first, and the reviewer approves the final text.** Makers differ: some allow a short soak in weak bleach, others only wiping.

| When | Do |
|---|---|
| Before use | Look for cracks, bare metal and green or white crust. Look at the skin: none broken or sore |
| Each wearer | **One wearer for each net.** New sponges every time |
| Straight after use | Unplug first. Throw the sponges away. Rinse rings and holders in clean water, never the plug |
| Then | Mild soap, soft brush, rinse in distilled water. Disinfect only as the ring maker allows. No metal tool on the rings |
| Dry | In air, plug hanging above the net, so that no water runs into it. Not on a heater |
| Before the next use | Dry leakage check and the contact zero ([test-plan.md](../test-plan.md) §2). A plug that got wet is not used until its chains are measured again |

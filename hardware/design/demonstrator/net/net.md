# Electrode net

**Status:** Working draft, 2026-12-27. Drawn, not made. Not a controlled document.

**Scope:** The soft net of the [demonstrator](../demonstrator.md): places, electrode, leads, sizes, how to make it, and the ready-made choice.

## 1. Places

![Net from above](../figures/net-top.svg)

- **Nine sites:** Fp1, Fp2, F3, F4, C3, C4, P3, P4, Oz. These are the project's own nine.
- **Reference:** FCz (`REQ-NET-19`).
- **Bias electrode:** Fpz, on the forehead. Judgement: bare skin gives a steady contact. The project had left it open.
- **Alignment:** bridge of the nose, bump at the back of the head, and the notch before each ear. Aim within 10 mm, the project's design target.

## 2. Electrode and holder

![Electrode](../figures/electrode.svg)

- **A sintered silver and silver-chloride ring, 3 mm high, with a salt-water sponge in its middle.** About 4 mm in all, before the strap.
- **Why wet:** no electrode was found that is about 4 mm high, passes through hair and needs no gel ([mechanical-candidates.md](../../parts/mechanical-candidates.md) §2.3).
- **It is untested on hair.** Test it first, with solid gel as the second choice. Expect to wet it again during a long showing.
- **Fp1, Fp2 and Fpz** use the same ring, so that all electrodes are of one kind. Mixed metals drift apart.
- **Holder:** cast silicone, about 30 Shore A, 22 mm wide. The metal and the lead are covered everywhere but the face.
- **Force:** the project aims at 80 to 120 g at each electrode. Check with a small luggage scale under the strap.

## 3. Leads and plug

- Eleven stranded, fluoropolymer-insulated leads. They run along the straps to the back, then 600 mm in one bundle.
- **Never a closed loop.** Each site lead runs beside the reference lead where it can, for loops under 2 cm² (`REQ-NET-13`). A guard wire runs in the bundle.
- **Plug:** 16-way, pin order of [electrical.md](../../interfaces/electrical.md) §4.1. Pins 1 and 16 are joined in the plug, so that the box knows it is home. Pin 15 stays empty (`OI-EEGNET-11`).
- **It must pull out easily** if the bundle catches. The box end has no latch.
- **No resistors in the net.** They are on the board, where they can be measured.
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
| 5 | Sew holders to the strap, then the ear tabs and chin strap | Fits the dummy head |
| 6 | Lay in the leads with slack at each crossing. Crimp the plug | Every lead reads through, none to another |
| 7 | Wet, wear on the dummy head, measure leakage | At least 10 MΩ dry, 100 kΩ wet (`REQ-NET-09`) |

**Not known:** whether the chosen silicone, epoxy and elastic agree with skin. Ask for the makers' skin-contact papers.

## 6. Make or buy

| | Our net | Ready-made gel-free cap | Loose cup electrodes and paste |
|---|---|---|---|
| Cost | About $800 each (budget) | $999.99 seen (OpenBCI kit) | From about $45 for a set |
| Ready | After several tries | On delivery | On delivery |
| Our sites | All | Most caps have them. Check FCz and Fpz | Any |
| Height | About 4 mm | Taller | Low |
| Proves our net | Yes | No | No |
| Use | The showing | **First wear.** It shows whether a fault is the board or the net | Spare |

**Recommendation: buy the cap for the first wear, then change to our net.** It needs a lead to our plug, and the safety reviewer must check that lead too.

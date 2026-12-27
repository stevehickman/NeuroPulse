# Electrode net

**Status:** Working draft D, 2026-12-27. Drawn, not made. Not a controlled document.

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
- **Decided 2026-12-27:** electrodes wet with salt water are accepted for the demonstrator.
- **It is untested on hair.** Test it first, with solid gel as the second choice. Expect to wet it again during a long showing.
- **Fp1, Fp2 and the bias electrode** use the same ring, so that all electrodes are of one kind. Mixed metals drift apart.
- **Holder:** cast silicone, about 30 Shore A, 22 mm wide. The metal and the lead are covered everywhere but the face.
- **Salt barrier:** a raised silicone lip around each sponge. Squeeze the sponge until it no longer drips.
- **Force:** start at 80 g. The project's range is 80 to 120 g, and 120 g on this ring can press at about 67 mmHg. Check with a small luggage scale. Look at the skin after 10 and 30 minutes.
- **The sponge is 6 mm across** and could be swallowed. It is held under the lip. Count eleven after each use.

## 3. Leads and plug

- Eleven stranded leads with a **PVC or polyurethane jacket**. They run along the straps to the back, then 600 mm in one bundle. Draft B had fluoropolymer jackets, and epoxy does not stick to those. Silicone jackets are ruled out for the same reason.
- **Never a closed loop.** Each site lead runs beside the reference lead where it can, for loops under 2 cm² (`REQ-NET-13`). **No guard or screen wire runs in the bundle or the tail.** It would be a second way from the box to the skin side.

![From skin to box](../figures/chain.svg)

**The safety resistors sit in two sealed places** ([safety.md](../safety.md) §2):

| Place | What | Sealing |
|---|---|---|
| **Beads**, at the lower end of the bundle | Eleven, one in each lead. Three 100 kΩ on a 26 × 5 mm board, in its own tube of about 7 × 30 mm | Epoxy, tube, and a glue-lined sleeve over each lead entry. 19 mm of board between skin copper and tail copper. A leak in one bead cannot reach the next |
| **Tail**, 150 mm | Eleven leads in one bundle, in a loop | Its low point lies below the block, so drops fall off there. **Two clips hold it to the clothes, one on each side of the loop.** A swinging tail makes false slow waves |
| **Block, 60 mm of cable and plug rear: one sealed piece** | 36 resistors on a 42 × 40 mm board in a plastic shell. Then 60 mm of cable to the plug | Epoxy in the shell. 24 mm between tail copper and box copper. **One thick polyurethane hose, about 2 mm of wall, covers everything from the shell to the plug's body.** Its two ends are filled with the same epoxy. So are the plug's solder cups |

**The 60 mm of cable has no resistor after it.** So the hose is the third seal. A stretch without resistors cannot be avoided, as the block does not fit in the plug. A block fixed straight to the plug would pull it out by its weight.

| If hose and cable are worn through and wet | Worst current in one electrode |
|---|---|
| Healthy box | 4.4 µA |
| Then anything fails in the box | **61 to 161 µA, over the limit**, for 100 to 1 kΩ of wet path |

- **Look at the hose before each use.** Any cut, kink or loose end: do not wear it.
- **If the bundle is soaked, not just damp: stop and take the net off.** A film of salt water along the outside can reach the plug without breaking a seal.
- **Pot one test piece from every batch of epoxy,** as one hand pours all places. Soak that piece.

- **Potting: MG Chemicals 832HD, a two-part epoxy.** From search extracts, to be confirmed on the maker's sheet: volume resistivity 1.4 × 10¹³ Ω·cm, 15.8 kV/mm, and the maker claims protection against salt water. **Its water uptake was not found** (0.3 % is seen for the sister 832HT).
- **Cure without bubbles:** warm the resin, pour in two layers, use a vacuum if there is one. Roughen and clean each jacket where it enters.
- **Proof comes from a test, not from the sheet:** soak, bend, measure and cut open one bead and one whole block piece, with its hose and plug rear (test-plan step 1b).
- **The block is clipped to the clothes.** Its weight then never hangs on the plug.
- **There is no plug without beads and block, tests included.** Each net and each adapter lead has its own.

**Plug:** ODU MEDI-SNAP A52MC7-016MFG0-0000, 16 contacts, a break-away form. Pin order of [electrical.md](../../interfaces/electrical.md) §4.1. Pins 1 and 16 are joined in the plug, so that the box knows it is home. Pin 15 carries the bias monitor, not an identity (`OI-EEGNET-11`).

| Seen in search extracts | Not known: ask ODU |
|---|---|
| Real part, active, $36.52 for one, not kept in stock, 11 weeks | Does it fit G52MC7-P16LFG0-0071 or G42MC7-P16LFG0-0071? Sister sockets are listed for both break-away and push-pull |
| Size 2, 16 male pins to solder, free-hanging | How deep do the pins sit when it is out? Can a finger or flat metal touch them? |
| Listed as break-away and as "disposable" | Pull-out force, straight and from the side. How many matings does "disposable" allow? |
| IP64, and "2 MOPP" (two means of patient protection) | At which voltage, and only when mated? |
| Keying C, 60 degrees. Eight colour codes exist | Which keying do common medical devices not use? Is it sold in ones? |
| Socket with solder tails | Can it stand on a board? Cable size, strain relief, price, smallest order, dates |

- **Aim: it lets go at 10 to 20 N** (judgement). If ODU's figure differs, or the parts do not fit, the bundle needs a separate break-away link between beads and block. It must be set back on both sides.
- **It is a family used on medical equipment.** Look at everything in the room where it is worn.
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
| 6 | Lay in the leads with slack at each crossing. Fit the bead boards and the block board. Measure all 69 resistors, pot, measure again | 600 kΩ in each line, 700 kΩ from the bias lead to pins 9 and 15 by meter, none to another |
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

**Decided 2026-12-27: buy the cap for the first wear, then change to our net.** It is bought only when the board is ready. Its lead ends in our own plug, **with the same beads and block**. The safety reviewer must check that lead too.

## 7. Cleaning

**Draft steps. The ring maker's sheet comes first, and the reviewer approves the final text.** Makers differ: some allow a short soak in weak bleach, others only wiping.

| When | Do |
|---|---|
| Before use | Look for cracks, bare metal and green or white crust. Look at the skin: none broken or sore |
| Each wearer | **One wearer for each net.** New sponges every time |
| Straight after use | Unplug first. Throw the sponges away. Rinse rings and holders in clean water, never the beads, the block or the plug |
| Then | Mild soap, soft brush, rinse in distilled water. Disinfect only as the ring maker allows. No metal tool on the rings |
| Dry | In air, plug hanging above the net, so that no water runs into it. Not on a heater |
| Before the next use | Dry leakage check and the contact zero ([test-plan.md](../test-plan.md) §2). Beads or a block that got wet are not used until their chains are measured again |

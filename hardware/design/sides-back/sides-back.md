# Side modules, a removable neck piece, and shoulder rests

**Status:** Working draft, 2026-12-29. Not a controlled document.

**Basis:** "Reaching the sides and back" in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8; the areas and heads of [brain-cover.md](../brain-cover/brain-cover.md); the standard 40 mm hexagon, 14 mm deep, in its standard socket.

**Files:** [geo.ts](geo.ts) holds the geometry. [sides-back.ts](sides-back.ts) makes [sides-back.json](sides-back.json) in about a minute. [draw.ts](draw.ts) makes the drawings. The last two take `--check`.

**Everything here is calculated. Nothing has been measured.** It is geometry: it says where light could meet brain, not that it does any good there. No safety limit is changed. Heights are mm above the shell's ear canals. Areas are for both sides together. (J) marks my judgement.

## 1. Results

![What each idea adds and weighs](comparison.svg)

| Idea | Brain-facing area gained, small / median / large head, cm² | Mass | Recommendation |
|---|---|---|---|
| Side modules, best place on the ear mount | 3 / 8 / 11 over the ears; 1 / 1 / 13 behind them | +50 to +120 g | **Drop for now** |
| Removable neck piece, two modules | 0 / 4 / 17 | +220 g | **Optional at most, for large heads. Do not build it yet** |
| Shoulder rests | 0 | About +200 g (J) | **Drop.** The principal's doubt is right |
| Do nothing | 0 | 0 | **This is what I would do now** |

- **The areas in brain-cover.md do not turn into covered area.** 46 cm² lies beside the ears of a large head and 41 needs a removable back. Whole 40 mm modules, their walls and a joint leave 11 to 17 cm² of either.
- **For scale:** today's 34 modules cover 466, 476 and 476 cm² of a target of 699, 757 and 814. So 17 cm² is two points in a hundred, on the largest heads only.
- **Lowering the temples** adds 9 to 12 cm² on every head for about 24 g of shell. It is the better buy.
- **The helmet is already over its ceiling:** 2,090 g with 14 mm modules, goggles and ear cups.
- **Little light gets in at the sides.** In the one intact head measured, 0.9 % of 830 nm light passed the temple, and under 0.002 % of red.

## 2. Side modules

![One module on the ear mount](side-module.svg)

**Yes, the standard module fits the mount.** The arm carries one standard socket in a small cover instead of an ear cup, or beside it. Every module type still fits. The trouble is room, not the joint.

### Where it can sit

The body must stay 5 mm outside the helmet's rim: pocket wall, cover and air (J).

| Place | Small | Median | Large | What is in the way |
|---|---|---|---|---|
| **Over the ear,** target beside the ear | 3 | 8 | 11 | The ear covers 61 to 81 % of it. The face stands about 20 mm off the skin |
| The same, extra brain behind the ear itself | 13 | 18 | 17 | Not in the target. Light must pass the ear first |
| **Behind the ear** | 1 | 1 | 13 | On a small or median head only neck muscle lies there |
| In front, with the lowered temple | 0 | 0 | 1 | The temple step already takes the area |
| In front, if the temple is not lowered | 2 | 8 | 14 | Cheekbone, jaw joint and jaw muscle |
| Above the ear, clear of it | 0 | 0 | 0 | About 13 mm is free between ear and rim on a median head |

These are the best places for each head. One fixed place, set for the large head, gives a median head 6 cm² over the ear and 1 behind it.

### Light

| Place | What is known |
|---|---|
| Above and in front | 0.9 % at 830 nm and under 0.002 % at 633 nm, one fixed cadaver head [1]. Scalp hair takes 20 to 50 % more [2, extract] |
| Behind the ear | **No measurement found.** The nearest are the temple's 0.9 % and the back's 11.7 %. The bone is thick and full of air cells |
| Over the ear | **No measurement found** through the ear. The 20 mm gap alone cuts the light that lands from 80 % at 4 mm to 35 % (calculated for two equal discs) |
| Under the ear | Muscle. In living neck muscle light falls about tenfold in 10 mm at 830 nm (calculated from [3]) |

**The cerebellum:** only the place behind the ear faces it, and only on large heads.

### Heat

The limit at the skin stays 42 °C. A module in the helmet uses the whole shell to shed heat. A module on an arm has only its own cover, about 65 cm².

| Room | Power that brings the face to 42 °C | Cover area needed for the usual 1.3 W |
|---|---|---|
| 25 °C | 0.9 W | 109 cm² |
| 30 °C | 0.6 W | 189 cm² |

This takes 10 W/m²K to still air (J) and no margin. So a side module would run at half to two thirds power, or need a cover two to three times larger. Over the ear it also warms closed air around the ear. A fan there is not wanted.

### Power, data and stopping the light

- **The mount needs contacts.** It has none today; `OI-AUDIOHW-05` covers the mount itself. Leads needed: 24 V and return, 3.3 V and return, two data, sync, alert, the hub's enable, the safety permit and the over-temperature signal. About 12.
- **An ear cup is outside the safety chain because it gives no light.** `REQ-AUDIO-12` of [NP-HW-AUDIO-001](../../../docs/np_hw_audio_001.md) says a light on it needs a safety-processor enable. So the module needs its own carrier and board, sharing only the mount.
- **Use the helmet's own gate** ([electrical.md](../interfaces/electrical.md) §2.2): seats closed, permit from the safety processor, and hub enable, all three in hardware. An empty socket or a carrier off its mount opens the seat loop, and the light goes out with no software.
- **Two sides need two boards. One position is free.** The wiring has eight and seven are used. A ninth needs more wires and safety pins.
- **A new hazard:** a lit module on an arm can swing toward an eye. The seat loop cannot see that. Safety would have to decide how to prove the carrier lies against the head. The eye limits stay as they are.

### Sound, ear clip and EEG

- **Over the ear, the cup must go.** Bone conduction remains. 13 of the 68 protocol files use the cups, and those that need a separate tone in each ear cannot run. In-ear phones were turned down on 2026-12-29.
- **Behind the ear, the cup stays,** but the bone element sits close by on the same bone. Both must fit without touching.
- **The ear clip** sits under a module over the ear. A press on it changes its contact, and its cable needs a way out. It has no drawn shape yet (`OI-VNSCLIP-03`).
- **EEG:** the module's switched current runs beside the electrodes at the side of the head, outside the helmet's shield. EMC must look at it with `OI-EMCCAV-18`.

### Mass

One side weighs about **60 g** (likely 45 to 80, J): module and post 20, socket and board 8, cover and heat plate 16, arm and mount 10, pad and lead 7. A pair behind the ears adds 120 g. A pair over the ears adds 50 g net, because cups go and bone elements stay. The neck load hardly changes (section 5).

## 3. A removable part at the back

![Neck piece](back-section.svg)

### What it can carry

| Layout | Modules | Small | Median | Large | Catch |
|---|---|---|---|---|---|
| **All 34 stay, two modules below them** | +2 | 0 | 4 | 17 | Lower edge at −30 |
| All 34 stay, four below | +4 | 0 | 4 | 25 | Lower edge at −45, deep in the neck |
| Joint moved up, edge at −15 | 5 for 4 | **−32** | **−5** | 12 | Loses area on most heads |
| Joint moved up, edge at −25 | 6 for 4 | −28 | 0 | 19 | The same |
| Today's rear rim left alone | +4 | 0 | 0 | 10 | Lower edge at −60 |

- **A joint costs a strip 12 mm wide:** 5 mm of rim on each side and 2 mm between. That is why moving it up loses area.
- **The best layout needs today's rear rim cut 19 to 21 mm higher at the middle.** The dial, net plug and cable entry use that strip now. So the option would change every helmet, not only those that have it.
- **It pays only on large heads.** The sum for other sizes, two modules:

| Head size, percentile | 50 | 60 | 70 | 80 | 90 | 95 |
|---|---|---|---|---|---|---|
| Gain, cm² | 4 | 6 | 8 | 10 | 14 | 17 |

**Light.** The back of the head passed most: 11.7 % at 830 nm and 0.7 % at 633 nm [1]. The paper does not say where on the back, or whether muscle was there. The depth to the cerebellum hardly grows 10 mm below the bump, 14.6 against 14.7 mm at 30 mm to the side [4]. But if 7 mm of that is muscle, a fifth of the light is left, about 2 %. **Nobody has measured this place.**

### How it could be made

| Version | For | Against |
|---|---|---|
| **Detachable, two side catches** | Helmet goes on as today. Can stay off. Shield can be joined | A second part to fit behind the neck, unseen |
| Hinged at one side | Cannot be lost. One hand | Hinge sits near the ear and clip. Swings out while the helmet goes on. The seal at the hinge is hard to close |
| Sliding up | Neat | Needs 30 mm of clear height just where the lowest modules and dial are. **No room** |
| Soft curtain | Lets the head in, bends at the neck. No joint | Sockets need a stiff seat. Mu-metal cannot flex. Heat posts have no shell to touch |

**Detachable is the only one I would draw further.** Details:

- **Putting it on, alone:** helmet on, dial tight, then lift the piece behind the neck until two guide pins find their holes, and squeeze both catches. The catches must be reachable with elbows down. Long hair and collars get trapped here first. Only people can test this.
- **Contacts:** one board, on the free eighth position. It has the same 14 lines as the others. Contacts close last and open first.
- **If it opens in a session:** its seat loop opens and its two modules go dark in hardware. The rest could carry on, but the open shield would spoil the EEG. I would stop the session and say why. Safety decides.
- **Shield:** the joint is 215 mm long. A gap that long lets radio waves through best near 700 MHz, inside the 420 MHz to 3 GHz band that matters. So it needs a conducting seal along its whole length. The mu-metal is also broken there. The one-shell design was chosen partly to have no such seam. EMC must agree.
- **Light leak:** two solid edges and an opaque lip. The lower edge cannot seal on hair, but no eye is near.
- **EEG net:** its plug, and any lead to the back of the head, must pass above the joint. The net itself is not touched.
- **Dial, cable and safety processor** stay on the helmet, above the joint. A part that can come loose must not hold them.
- **Bone conduction:** the two modules lie 24 mm to each side of the middle, well clear of it. With four modules, the outer two come close.
- **Heat:** its shell is about 69 cm², so its two modules shed heat poorly unless the seal also carries heat. Expect the same cut in power as for a side module.

### Room at the neck

| Lower edge | Head can tip back before the edge is 40 mm above the neck's base: small / median / large |
|---|---|
| 0, as today | 58° / 64° / 66° |
| −30, two modules | 30° / 44° / 51° |
| −45, four modules | 15° / 31° / 40° |

**It weighs about 220 g:** modules and sockets 56, shell 57, two edges 46, catches, contacts and seal 43, and 15 g that the helmet always carries. Likely 160 to 300 (J).

## 4. Shoulder rests

**The rests must push up on a head that moves.** That is the whole difficulty.

| Head movement | How far the rear edge moves over the shoulders |
|---|---|
| Turn 30° | 47 mm |
| Turn 70° | 104 mm |
| Nod 20° | 28 to 51 mm, by which neck joint bends |

A rigid rest would hold the helmet still while the head turns inside it. That shifts every module and pulls the EEG net. So the rest must slide and have a soft spring over 50 mm or more.

**10 N of lift, with the head at 0, 20 and 40° forward**

| | Load on the neck | Bending at the skull joint, N·m | At the neck's base, N·m |
|---|---|---|---|
| Neck piece, no rests | 2.31 kg | 0.00 / 0.66 / 1.24 | −0.24 / 1.32 / 2.72 |
| **Rests on the neck piece, at the rear** | 1.49 kg | **0.58 / 1.24 / 1.74** | 0.43 / 1.66 / 2.70 |
| Rests beside the neck, under the balance point | 1.49 kg | −0.12 / 0.55 / 1.17 | −0.27 / 0.98 / 2.12 |
| Rests carried but not touching | 2.51 kg | −0.13 / 0.49 / 1.06 | −0.39 / 1.21 / 2.67 |

- **Pushing up at the back tips the helmet forward.** It takes 0.8 kg off the neck, but nearly doubles the bending at 20° that the neck muscles must hold. That is the load we most want to cut.
- **Beside the neck it does help.** But a yoke there closes the ear notches and limits turning, as [support-arm.md](../accessories/support-arm/support-arm.md) §2 already found.
- **What the head feels:** 4 N of rubbing at the edge, a drag of 0.36 N·m on every turn, at a friction of 0.4 (J). A shrug pushes the helmet up.
- **Break-even is 2 N.** Below that lift, 200 g of rests weigh more than they take off. They lose contact whenever the wearer leans.
- **Pressure is no problem:** 1.5 kPa on two 40 cm² pads. Skin blood flow is said to stop near 4 kPa [5, extract].
- **Standing or walking:** shoulders and head move apart, so the rests push and drop at each step. In a fall they give the shoulder a way to strike the helmet. **Seated use only.** Nothing on the helmet can enforce that.
- **Sizes:** the height from shoulder to ear differs between people by several centimetres (J). That means a slide, a lock and a setting for each person.

| Compared with | Load left on a still neck | Mass on the head | Head free to turn? |
|---|---|---|---|
| Shoulder rests, beside the neck | 1.49 kg | +200 g | No |
| Support arm, the fallback | 0.85 kg, for 2.15 kg | 0 | Yes |
| **Leaning back 30° on a head rest** | The rest carries the bending, with about 11 N | 0 | Partly |

**A head rest needs no part from us.** At 15° back the head and helmet almost balance on the neck. At 30° the load down the neck falls from 65 to 56 N, head included. The rest presses on the dial and cable area, so that area should be smooth. The evidence is thin: one seat study at 40° found no clear change in muscle activity with a head rest, though without a helmet [6, extract]. A neck piece makes leaning back harder.

## 5. Mass and neck load together

Median head, 20 modules in the helmet, with 14 mm modules. The moment is what the neck must hold for the helmet alone.

| | Mass, g | Skull joint at 0 / 20 / 40°, N·m | Neck's base, N·m |
|---|---|---|---|
| Nothing added | 2,090 | 0.16 / 0.82 / 1.37 | −0.05 / 1.41 / 2.71 |
| Side modules behind the ears, cups kept | 2,210 | 0.11 / 0.76 / 1.33 | −0.11 / 1.40 / 2.74 |
| Side modules over the ears, no cups | 2,140 | 0.15 / 0.82 / 1.39 | −0.06 / 1.44 / 2.76 |
| Neck piece, two modules | 2,310 | 0.00 / 0.66 / 1.24 | −0.24 / 1.32 / 2.72 |
| Neck piece and side modules behind the ears | 2,430 | −0.05 / 0.61 / 1.20 | −0.30 / 1.31 / 2.75 |

**Yes, weight at the back helps the forward lean at the skull joint,** by 0.13 N·m at 40°. At the neck's base it changes nothing when leaning, and the neck still carries 220 g more. It is not a reason to fit the piece.

## 6. The ideas side by side

"Light" is the area times the share that got through one measured head at 830 nm. It is only a way to rank them. 1.0 means as much as 1 cm² with nothing in the way.

| | Side modules, over the ears | Side modules, behind the ears | Neck piece, two modules | Shoulder rests |
|---|---|---|---|---|
| Area, small / median / large, cm² | 3 / 8 / 11, plus 13 / 18 / 17 behind the ear | 1 / 1 / 13 | 0 / 4 / 17 | None |
| Light, median and large | 0.1 and 0.1, ear not counted | 0.01 to 0.1, and 0.1 to 1.5 | 0.1 to 0.5, and 0.4 to 2.0 | None |
| Red light | About none | Not known | Less than a tenth of the 830 nm share | None |
| Mass, g | +50 | +120 | +220 | +200 (J) |
| Neck at 40°, skull joint, N·m | +0.02 | −0.04 | −0.13 | +0.50 at the back, −0.07 beside the neck |
| New parts | 2 carriers, 2 boards, contacts in the mount, 2 more modules | The same | Shell part with every shield layer, joint, 2 catches, seal, 1 board, contacts, 2 modules | Pads, springs, slides, locks |
| Cost direction | Up | Up | **Up most:** a second shell tool | Up a little |
| Main risks | Heat at the ear, loss of sound, light near an eye | Heat, swinging arm, bone element | Shield seam, fit behind the neck, catch opening | Shifts the modules, pushes the helmet forward, falls |
| **Verdict** | **Drop for now** | **Drop** | **Optional at most; not now** | **Drop** |

## 7. What would change my mind

1. **A light measurement.** Light through the skull behind the ear, through the outer ear, and just below the bump at the back, with muscle in place. If the last is near 12 %, the neck piece deserves a drawing. If it is near 2 %, close the idea.
2. **The large trial shell.** Tape on a card neck piece with its edge at −30 and let people with large heads tip back, turn and fit it alone. This costs almost nothing.
3. **A smaller module.** Room, not brain, is the limit beside the ear. The study of two shapes ([two-shapes/](../two-shapes/)) may say whether one is worth having. One shape stands until then.

## 8. Decisions for the principal

| # | Decision | My recommendation |
|---|---|---|
| 1 | Drop side modules on the ear mount for now? | Yes |
| 2 | Leave the rear rim as it is, and design no neck piece until light below the bump is measured? | Yes. It also saves moving the dial, plug and cable for every helmet |
| 3 | Drop shoulder rests? | Yes. Advise a chair with a head rest; keep the support arm as the fallback |
| 4 | Keep the back of the shell smooth, so that it can lie on a head rest? | Yes |

## 9. How far to trust this

| Point | Confidence |
|---|---|
| Areas | Fair, about ± 5 cm² on a large head. The brain edge is known to ± 5 mm. The target here reads 1 to 4 cm² above brain-cover.md's, because it uses the stored 2° table |
| That whole modules catch far less than the free area | Good |
| Packing | Good but not proven best. A few places were tried by program, not all |
| Light | **Low.** One head, one reading at each place |
| Heat | Fair, ± 30 % |
| Masses | Estimates. No part is drawn |
| Rests | The direction is sure. The sizes are sums on a stiff model |

**No source, for the register before a controlled document uses them:** 5 mm round a carrier, 12 mm joint, the ear's box, 10 W/m²K, cover thickness, catch, contact and seal masses, 200 g of rests, 10 N of lift, friction 0.4, pad size.

**Conflicts found**

1. The best neck piece needs the strip now given to the dial, net plug and cable.
2. A joint brings back the shield seam that the one-shell choice removed.
3. Three added parts, two sides and a neck piece, need ten board positions. There are eight.
4. A light on the ear cup itself would bring the cup into the safety chain (`REQ-AUDIO-12`).

## 10. Sources

"Extract" means I read only a search summary. The others were read through a page summary.

1. Jagdeo 2012, one intact fixed head: <https://pmc.ncbi.nlm.nih.gov/articles/PMC3471828/>. Shares are readings divided by the reading in air
2. Hair, 2023 review: <https://www.frontiersin.org/journals/neuroscience/articles/10.3389/fnins.2023.1086208/full>, as cited in brain-cover.md
3. Neck muscle in 22 healthy people: absorption 0.23 to 0.24 and scattering 7.3 per cm at 830 nm: <https://pmc.ncbi.nlm.nih.gov/articles/PMC4731400/>. It is the muscle at the side of the neck, not the back. The tenfold figure is my sum from these
4. Hardwick 2014, 100 adults, MRI: <https://pmc.ncbi.nlm.nih.gov/articles/PMC4180011/>
5. Shoulder strap pressure and a 30 mm Hg threshold: named in a search extract that did not say which study. Find it before use
6. Lounge seat, 21 people, back at 40°: search extract; the study was not named. Find it before use

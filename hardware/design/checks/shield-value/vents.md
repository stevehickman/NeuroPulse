# Air openings that stop light

**Working draft, 2026-12-31. Calculated, nothing measured. The openings are now in the design, see below.** Asked by the principal: can the openings be angled or curved so that light does not get through but air does? Script [vents.ts](vents.ts), figures [vents.json](vents.json).

**Answer: yes. One smooth bend is enough.** It lets through about 1 part in 2,300 of the light, and about 70 % of the air.

**The openings were then designed: [vents45.md](../../helmet45/vents/vents45.md).** With the real inserts the gain in heat is smaller than below. That file holds the current figures.

![Openings in section](vents.svg)

| Shape | Depth | Light through, black walls | Black plastic that shines in infrared | Air, against no obstruction |
|---|---|---|---|---|
| Straight hole | 2.9 mm | 32 % | 40 % | 83 % |
| Slanted 45° | 2.9 mm | 20 % | 26 % | 80 % |
| One bend, sharp | 6 mm | 0.07 % | 2.4 % | 69 % |
| **One bend, smooth curve** | **6 mm** | **0.04 %** | **1.7 %** | **71 %** |
| Two bends, smooth curve | 9 mm | 0.001 % | 0.2 % | 65 % |

Slots 2 mm wide, 10 cm² of openings on the windward side and 10 cm² on the lee side, breeze of 1.5 m/s. The air column is flow against a gap with no openings to pass.

- **A slant alone is not enough** in a shell this thin: light still finds a straight line through.
- **After one bend there is no straight line at all.** What gets out has bounced off a wall at least once.
- **The black must be black in infrared.** Many black plastics reflect near-infrared light, and then about 40 times more gets out. Carbon-filled plastic is usually safe. Measure a sample at 660, 810 and 850 nm.
- **Heat:** with a room fan at 1.5 m/s the helmet sheds 30.4 W, against 27.5 W with a closed shell. Six protocols fit at 24.4 °C, five at 30 °C. Without a fan the openings add little, as before.
- **10 cm² a side is enough at 1.5 m/s.** Doubling it adds 0.5 W and no protocol. A close fan on high (2.5 m/s) is the exception: 8 protocols with 20 cm², 6 with 10.

## Proposed shape, replaced by vents45.md

- **Two snap-in black inserts,** front and rear, each about 14 cm² of surface with 10 cm² open, 6 mm deep. The shell is 2.9 mm thick there, so the insert stands about 3 mm proud outside. None of it goes into the crowded space behind the modules.
- **Slots open downward** on the outside, to shed drips and overhead light.
- **They come out with a tool,** for cleaning. No finger edge, so they cannot catch on a sleeve.
- **Radio shielding must be carried across each opening:** cells about 2 × 8 mm with a conductive coating under the black, joined to the palladium cloth. By the usual short-pipe rule that is about 30 dB, calculated only. EMC must review it. The cross walls slow the air a little; that is not counted.
- **Strength:** two holes in the carbon need the shell check run again.

## Cleaning, dust and splashes

**The principal, 2026-12-31: this belongs in the user manual, under maintenance and cleaning.** The manual is `NP-IFU-001`, and the place is its §2.12, "How to clean each part". Nothing is added there until the openings are adopted, because their shape sets the method. What the text must cover:

1. Switch off and take the helmet off first.
2. Take the inserts out, and how: brush, rinse, dry fully, refit.
3. Never rinse the helmet itself, or use it with an insert out.
4. What to do after a splash.

**Two limits on what a manual can do.** Light, water and electricity near a person still need a design that is safe if nobody cleans it, so Safety reviews splashes as a hazard too. And a clogged opening only cuts the airflow: the airflow sensors outside would not see it, so the temperature in the modules must still stop the light, as it does today.

## Not known

- Slot and bend losses are book values (J). Light is traced through a long slot; the ends of each slot are ignored.
- How much a breeze through the shell stirs the EEG leads. Test it with B39.
- A printed sample settles light and airflow cheaply. **Purchases are on hold,** so none is ordered.

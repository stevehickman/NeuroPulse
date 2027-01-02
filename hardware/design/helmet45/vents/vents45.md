# The four air openings of the 45 mm helmet

**Status:** Working draft, 2026-12-31. Calculated; nothing is printed, blown or lit. Not a controlled document.

**Basis:** the principal, 2026-12-31, "Add the openings". The slot is the smooth single bend of [vents.md](../../checks/shield-value/vents.md). **Files:** [insert.py](insert.py) makes [insert.step](insert.step), [insert.stl](insert.stl) and [insert.json](insert.json); then [vents45.ts](vents45.ts) makes [vents45.json](vents45.json) and the map. Heat is in [shield-value.json](../../checks/shield-value/shield-value.json), `designedOpenings`. **(J)** marks a judgement.

## 1. Results

- **Four holes, 40 mm across, with one insert that fits all four.** Two at the front, two at the upper rear.
- **They clear everything.** 3.7 mm or more to the nearest heat landing; 40 mm or more to screws, the hang point and the head board.
- **The gain is smaller than first said.** The sixth protocol fits at 24.4 °C (76 °F) from a breeze of 1.6 m/s, against 1.9 m/s with a closed shell. At 1.5 m/s it misses the limit by 0.3 °C.
- **They add about 15 g.**
- **In still air they neither help nor harm.** What the air carries off, the four holes lose in shell area.

![Map of the openings](vents45.svg)

![The insert](insert.png)

## 2. Heat

| Air at the head | Closed shell sheds | With openings | Protocols that fit, 24.4 / 30 °C, closed | With openings | Worst LEDs, closed | With openings |
|---|---|---|---|---|---|---|
| Still | 17.2 W | 17.0 W | 5 / 3 | 5 / 3 | 2 / 0 | 2 / 0 |
| 0.8 m/s | 23.2 W | 23.2 W | 5 / 5 | 5 / 5 | 5 / 0 | 5 / 0 |
| 1.5 m/s | 27.5 W | 29.0 W | 5 / 5 | 5 / 5 | 5 / 2 | 5 / 2 |
| 2.5 m/s | 32.1 W | 35.6 W | 6 / 5 | 6 / 5 | 5 / 3 | **5 / 5** |

**Why less than the study said.** The study assumed 10 cm² of clear slot on each side and no loss of shell. The real inserts give 8.3 cm², the holes take 4.6 % of the outside surface, and heat must go round each hole, which adds 0.15 K/W beside it. Slots 3 mm wide, or six or eight openings, were tried and do not change the result.

**What is worth having:** with a close fan in a 30 °C room, five protocols fit even with the worst LEDs, not three. That is margin, not a new protocol.

## 3. The places

Millimetres; x forward, y right, height up from the ear canals; on the outside of the shell. The exact vectors are in [vents45.json](vents45.json).

| Opening | x, y, height | Faces up by | Nearest heat landings, edge to edge | Water must climb |
|---|---|---|---|---|
| Front, left and right | 80, ∓74, 110 | 30° | 3.7 to 5.2 mm | 1.3 mm |
| Rear, left and right | −60, ∓58, 140 | 48° | 5.8 to 7.6 mm | None |

The front pair looks forward and out, toward a fan in front. The rear pair is high, where the air leaves. A fan behind works the same way in reverse.

## 4. The insert

- **Size:** 47 mm across the flange, slots 2 mm clear and 6 mm deep, 32 cells of 8 mm or less, 4.15 cm² clear. About 6 g.
- **It stands 2.6 mm proud in the middle and 4.3 mm at the edge of its flat top,** then slopes away. No finger edge, so nothing catches on a sleeve.
- **It locks by a turn of 20°,** with three lugs under the carbon. **The module tool turns it:** two notches fit its blades. No new tool.
- **A soft gasket** under the flange takes up the curve of the shell, which differs a little from front to rear, and seals drips round the edge.
- **Material:** carbon-filled plastic that is black in infrared, with a conductive coating joined to the palladium cloth.

## 5. The shell

- Foam gives way to a ring of solid carbon, 4 mm wide, round each hole. Three notches let the lugs through. The heat film and palladium cloth are cut and sealed at the hole.
- **Strength, by hand only:** a 45 N push moves the shell 0.01 mm and gives about 41 MPa at the edge of a hole, against about 300. The factor of four at the edge is my judgement. The shell maker or a proper model has to confirm it, drop included.
- **Build order:** the first shell gets solid carbon patches in the four places and **no holes**. They are cut only if test B40 shows a real gain (the principal, 2026-12-31, "Test before cutting"). Cutting later is easy; closing a hole is not.

## 6. For review

1. **Safety:** splashes. The rear pair faces up, and there a drip can run in. The electronics are behind it. The manual alone cannot control that.
2. **EMC:** four breaks in the cloth, with the insert's coating across them.
3. **Shell maker:** strength and the notches.
4. **Goggles, cups and hair** near the front pair: check on the trial shell. **The trial shell is not changed;** a printed insert can be taped on.

Cleaning goes in the user manual, `NP-IFU-001` §2.12, once this shape is adopted.

## 7. Values without a source

Hole 40 mm; 3 mm least gap to a landing; 0.3 mm play; 20° turn; gasket 0.6 mm; 4 mm ring; shell curve 110 mm; stress factor of four; bend losses; 57 mm between landings, taken as 56.
